"""Prepare a local DSHK grip-pose asset from audited Redux game assets.

No archive extraction, networking, game process access, or installation. Input
motion/skeleton bytes remain the user's game data. Version/rig/curve layouts
are deliberately restricted to the measured Legacy format. The output pose is
in the gun's rest-model chart; rendering applies its actual animated skinning
matrix, so controller requests cannot pull a hand off a clamped handle.
"""
import argparse
import hashlib
import json
import math
from pathlib import Path
import re
import struct

import numpy as np

from audit_native_gas_mask_asset import chunks
from prepare_native_hand_articulation import local_matrix


def require(condition, message):
    if not condition:
        raise ValueError(message)


def globals_from_locals(bones, locals_):
    require([b['index'] for b in bones] == list(range(len(bones))), 'Unordered rig')
    names = {b['name']: b['index'] for b in bones}
    require(len(names) == len(bones), 'Duplicate bone name')
    result, visiting = {}, set()
    def at(index):
        if index not in result:
            require(index not in visiting, 'Cyclic bone parents')
            visiting.add(index)
            parent = bones[index]['parent']
            require(not parent or parent in names, 'Missing bone parent')
            result[index] = (at(names[parent]) if parent else np.eye(4)) @ locals_[index]
            visiting.remove(index)
        return result[index]
    return [at(i) for i in range(len(bones))]


def first_pose(motion, bones):
    parts = chunks(motion)
    require({0, 1, 9}.issubset(parts), 'Missing motion chunks')
    version, uid, count = struct.unpack_from('<IIH', parts[0])
    require((version, uid, count) == (15, 4034360282, 56), 'Unsupported motion rig/version')
    require(len(bones) == count, 'Rig size mismatch')
    raw = parts[9]
    require(len(raw) >= 32 and len(parts[1]) >= 46, 'Truncated motion metadata')
    mask = struct.unpack_from('>4I', raw)
    animated = [i for i in range(count) if mask[i // 32] & (1 << (i % 32))]
    require(sum(x.bit_count() for x in mask) == len(animated), 'Out-of-rig motion mask')
    locators, transforms, size = struct.unpack_from('>HHI', raw, 16)
    require(locators <= 4 and transforms == 0 and size == len(raw), 'Unsupported motion table')
    swap = len(animated) * 2 + locators * 3
    entries = (len(animated) + locators) * 3
    require(32 + entries * 4 <= len(raw), 'Truncated motion offsets')
    offsets = [struct.unpack_from(('>' if i < swap else '<') + 'I', raw, 32 + 4*i)[0]
               for i in range(entries)]
    first = struct.unpack_from('<I', parts[1], 42)[0]
    require(min(offsets) == first and first >= 32 + entries*4
            and all(first <= o <= len(raw)-4 for o in offsets), 'Invalid motion offset')
    native_scale = np.float32(struct.unpack('<f', bytes.fromhex('c707b537'))[0])

    def curve(slot, dimensions):
        offset = offsets[slot]
        endian = '>' if slot < swap else '<'
        header = struct.unpack_from(endian+'I', raw, offset)[0]
        points, width, kind = header & 0xffff, (header >> 24) & 15, (header >> 16) & 15
        require(width == dimensions, 'Curve dimension mismatch')
        if kind == 7:
            require(points == 0, 'Nonempty absent curve')
            return None
        if kind == 2:
            require(points == 1 and offset + 4 + width*4 <= len(raw), 'Invalid constant curve')
            value = np.array(struct.unpack_from(endian+str(width)+'f', raw, offset+4))
        else:
            require(kind == 5 and dimensions == 4 and 0 < points <= 10000,
                    'Unsupported curve kind')
            require(offset + 8 + points*8 <= len(raw), 'Truncated packed quaternion')
            timing_scale = struct.unpack_from(endian+'f', raw, offset+4)[0]
            require(math.isfinite(timing_scale) and timing_scale > 0, 'Invalid timing scale')
            timings = struct.unpack_from(endian+str(points)+'H', raw, offset+8)
            require(timings[0] == 0 and all(a < b for a, b in zip(timings, timings[1:])),
                    'First key missing or unordered')
            packed = struct.unpack_from(endian+'3h', raw, offset+8+points*2)
            xyz = (np.array(packed, dtype=np.float32) * native_scale).astype(np.float64)
            missing = math.sqrt(max(0., 1.-float(xyz @ xyz))) * (-1 if packed[2] & 1 else 1)
            permutation = (packed[1] & 1) | 2*(packed[0] & 1)
            value = np.insert(xyz, permutation, missing)
        require(np.isfinite(value).all(), 'Nonfinite curve')
        return value

    locals_ = [local_matrix(b) for b in bones]
    for position, index in enumerate(animated):
        rotation, translation, scale = [curve(position*3+c, 4 if c == 0 else 3) for c in range(3)]
        require(rotation is not None and translation is not None and scale is None,
                'DSHK pose requires rigid rotation/translation tracks')
        require(abs(np.linalg.norm(rotation)-1.) < 1.e-4, 'Nonunit authored quaternion')
        rotation /= np.linalg.norm(rotation)
        locals_[index] = local_matrix(dict(rotation4=rotation, translation3=translation))
    return globals_from_locals(bones, locals_)


def prepare(motion, report, mount_header):
    require(hashlib.sha256(motion).hexdigest() ==
            'e087f8c8b18cd312010e15537cbc67c9721237fa6541ccde073b74f213844cc5',
            'Expected the measured Legacy dshk_idle_front_0 motion; other clips are not grip poses')
    bones = report['skeleton']['bones']
    require(bones[19]['name'] == 'bip01_l_hand' and bones[43]['name'] == 'bip01_r_hand',
            'Unexpected palm indices')
    binds = globals_from_locals(bones, [local_matrix(b) for b in bones])
    posed = first_pose(motion, bones)
    skins = [a @ np.linalg.inv(b) for a, b in zip(posed, binds)]
    # Reuse the one source of the existing geometry-audited grasp chart.
    frames = re.search(r'frames\[2\]\[12\]\s*=\s*\{(.*?)\n\s*\};', mount_header, re.S)
    require(frames is not None, 'Missing audited controller mount')
    numbers = [float(v) for v in re.findall(r'([-+]?(?:\d*\.\d+|\d+)(?:[eE][-+]?\d+)?)f', frames[1])]
    require(len(numbers) == 24, 'Controller mount layout changed')
    grips = []
    for side, index in enumerate((19, 43)):
        mount = np.eye(4)
        mount[:3] = np.array(numbers[side*12:(side+1)*12]).reshape(3, 4)
        grips.append(skins[index] @ mount)
    raw = struct.pack('<4sIII', b'MTP1', 1, 56, 2)
    raw += np.asarray([g[:3] for g in grips], dtype='<f4').tobytes()
    raw += np.asarray([s[:3] for s in skins], dtype='<f4').tobytes()
    return raw, grips


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--motion', type=Path, required=True)
    parser.add_argument('--hand-rig', type=Path, required=True)
    parser.add_argument('--output', type=Path, required=True)
    args = parser.parse_args()
    require(not args.output.exists(), 'Output exists; preserve the prior asset')
    motion = args.motion.read_bytes()
    report = json.loads(args.hand_rig.read_text())
    header = Path(__file__).resolve().parents[1] / 'ThirdParty/3Dmigoto/DirectX11/ControllerHandMount.h'
    raw, grips = prepare(motion, report, header.read_text())
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_bytes(raw)
    receipt = dict(schema=1, evidence='Source-backed authored first-key asset; runtime acceptance is separate.',
                   motion_sha256=hashlib.sha256(motion).hexdigest(),
                   rig_sha256=hashlib.sha256(args.hand_rig.read_bytes()).hexdigest(),
                   mount_sha256=hashlib.sha256(header.read_bytes()).hexdigest(),
                   output_sha256=hashlib.sha256(raw).hexdigest(), bytes=len(raw),
                   model_grips=[g[:3].tolist() for g in grips])
    args.output.with_suffix('.json').write_text(json.dumps(receipt, indent=2)+'\n')
    print('Prepared', len(raw), 'bytes;', receipt['output_sha256'])


if __name__ == '__main__':
    main()

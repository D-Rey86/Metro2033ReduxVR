"""Prepare exact Legacy Bastard feed-strip geometry and native count poses.

The input capture must come from the owned native HUD-return measurement.
Generated geometry and poses are private game-derived data, not distributable
source assets. No animation, round spacing, or hand placement is synthesized.
"""
import argparse
import hashlib
import json
from pathlib import Path
import struct

import numpy as np

from audit_native_gas_mask_asset import require
from audit_native_hand_rig import mesh

MODEL_SHA = 'f10c0388130db2a3de5b218ba0584c56e1da136da60e509652dad50becaa0ef9'
EXE_SHA = '183ef65212e351c55a2832c3f3c8b04616b153697913d33b1e27683163f14e15'
BODY = [0, 1, 2, 3, 4, 5, 36, 37, 38, 39, 40, 41]


def fnv(data):
    value = 14695981039346656037
    for byte in data:
        value = ((value ^ byte) * 1099511628211) & 0xffffffffffffffff
    return value


def prepare(model, rig, capture, executable, output):
    raw = model.read_bytes()
    require(hashlib.sha256(raw).hexdigest() == MODEL_SHA, 'Supported Legacy Bastard mesh')
    require(hashlib.sha256(executable.read_bytes()).hexdigest() == EXE_SHA, 'Supported Legacy executable')
    skeleton = json.loads(rig.read_text())
    require(skeleton['count'] == 42 and skeleton['bones'][5]['name'] == 'bone_magazin', 'Qualified Bastard skeleton')
    require(all(b['parent'] == 'bone_magazin' for b in skeleton['bones'][6:36]), 'Cartridge subtree')
    parts, streams = mesh(raw, skeleton)
    body = next(p for p in parts if p['index_count'] == 16251)
    require([b['skeleton_index'] for b in body['palette']] == BODY, 'Qualified body palette')
    vertices, indices = streams[body['part']]
    selected = []
    for triangle in struct.iter_unpack('<3H', indices):
        support = set()
        for index in triangle:
            vertex = vertices[index*32:(index+1)*32]
            for bone, weight in zip(vertex[20:24], vertex[24:28]):
                if weight:
                    require(bone % 3 == 0 and bone//3 < len(BODY), 'Compact bone index')
                    support.add(BODY[bone//3])
        require(support and (support == {5} or 5 not in support), 'Magazine and receiver share triangle')
        if support == {5}:
            selected.extend(triangle)
    require(len(selected) == 1068, 'Qualified strip-shell index count')
    shell = struct.pack('<1068H', *selected)
    rows = json.loads(capture.read_text())
    require(not rows['running'] and rows['amount'] == 31, 'Capture finished')
    require(rows['before'] == rows['after'], 'Native ammo unchanged after restoring visual count')
    require([r['amount'] for r in rows['records']] == list(range(31)), 'All native count poses')
    poses = np.zeros((31, 31, 3, 4), dtype='<f4')
    for count, row in enumerate(rows['records']):
        require(row['ammo'] == rows['before'], 'Visual sampling changed ammo')
        skin = np.tile(np.eye(4), (42, 1, 1))
        skin[:, :3] = np.asarray(row['palette']).reshape(42, 3, 4)
        require(np.isfinite(skin).all(), 'Finite native skin')
        visible = [b for b in range(6, 36) if np.any(skin[b, :3])]
        require(len(visible) == count, 'Native round visibility matches count')
        strip_from_root = np.linalg.inv(skin[5])
        for bone in [5] + visible:
            poses[count, bone-5] = (strip_from_root @ skin[bone])[:3]
        require(np.max(np.abs(poses[count, 0] - np.eye(4)[:3])) < 1e-5, 'Strip chart round-trip')
    payload = poses.tobytes()
    header = b'MRSTRIP1' + struct.pack('<Q', fnv(payload)) + MODEL_SHA.encode() + EXE_SHA.encode()
    require(len(header) == 144 and len(payload) == 46128, 'Qualified pose dimensions')
    manifest = dict(modelSha256=MODEL_SHA, exeSha256=EXE_SHA,
                    captureSha256=hashlib.sha256(capture.read_bytes()).hexdigest(),
                    counts=31, bones=31, baselineAmmo=rows['before'],
                    shellIndices=len(selected), shellTriangles=len(selected)//3,
                    nativeVertexCount=len(vertices)//32,
                    shellSha256=hashlib.sha256(shell).hexdigest(), shellFnv=hex(fnv(shell)),
                    posesSha256=hashlib.sha256(header+payload).hexdigest(), posesFnv=hex(fnv(payload)),
                    policy='Exact native strip-shell indices and per-count cartridge skins, in bone-5 skin chart; no fixed receiver triangles')
    output.mkdir(parents=True, exist_ok=False)
    (output/'strip-indices.bin').write_bytes(shell)
    (output/'strip-poses.bin').write_bytes(header+payload)
    (output/'manifest.json').write_text(json.dumps(manifest, indent=2))
    return manifest


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    for name in ('model', 'rig', 'capture', 'executable', 'output'):
        p.add_argument('--'+name, type=Path, required=True)
    a = p.parse_args()
    print(json.dumps(prepare(a.model, a.rig, a.capture, a.executable, a.output), indent=2))

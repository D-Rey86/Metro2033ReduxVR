"""Export private ARM1 bind data for the measured normal sleeve/hand contract.

Contains authored skeleton data only. A native reference pose, controller frame,
shoulder fit, and render-stage qualification remain separate runtime inputs.
"""
import argparse
import hashlib
import json
import struct
from pathlib import Path

import numpy as np
from audit_native_hand_rig import mesh, skeleton
from prepare_native_arm_rig import prepare


def fnv(data):
    value = 14695981039346656037
    for byte in data:
        value = ((value ^ byte) * 1099511628211) & ((1 << 64) - 1)
    return value


def encode(report, streams):
    rig = prepare(report)
    parts = {part['part']: part for part in rig['parts']}
    audited_parts = {part['part']: part for part in report['mesh']['parts']}
    if report['skeleton']['count'] != 56 or set(parts) != {0, 1}:
        raise ValueError('Normal rig contract required')
    expected = (0x284370619E3D2907, 0x2C4CE141EDE7FAC7)
    for part, count in ((0, 6576), (1, 12132)):
        vb, ib = streams[part]
        if parts[part]['index_count'] != count or parts[part]['other_weighted_arm_rows']:
            raise ValueError('Unsupported geometry or direct arm weights')
        if hashlib.sha256(vb).hexdigest() != audited_parts[part]['vertices_sha256'] or hashlib.sha256(ib).hexdigest() != audited_parts[part]['indices_sha256']:
            raise ValueError('Geometry differs from audit')
        if fnv(ib + vb) != expected[part]:
            raise ValueError('Geometry has not been qualified for this adapter')
    if parts[1]['palm_rows'] != dict(l=51, r=105):
        raise ValueError('Unsupported hand palm mapping')
    ordered = []
    hinges, palms, palm_local, clavicles = [], [], [], []
    for side in ('l', 'r'):
        arm = rig['arms'][side]
        by_name = {channel['name']: channel for channel in arm['channels']}
        for suffix in ('_foretwist', '_foretwist1', 'uparmtwist', 'uparmtwist1'):
            ordered.append(by_name[f'bip01_{side}{suffix}'])
        def matrix(name):
            result = np.eye(4)
            result[:3] = arm['bind_joints'][name]
            return result
        lower, upper, palm = (matrix(arm['chain'][i]) for i in (2, 1, 3))
        for channel, joint in ((ordered[-4], lower), (ordered[-2], upper)):
            twist = np.eye(4)
            twist[:3] = channel['bind_global']
            hinges.append((np.linalg.inv(twist) @ joint)[:3])
        palms.append(palm[:3])
        palm_local.append((np.linalg.inv(lower) @ palm)[:3])
        clavicles.append(matrix(arm['chain'][0])[:3])
    names = [channel['name'] for channel in ordered]
    sleeve = parts[0]['channels']
    if len(sleeve) != 8 or [channel['name'] for channel in sleeve] != names or [channel['base_row'] for channel in sleeve] != list(range(0, 24, 3)):
        raise ValueError('Unsupported sleeve palette layout')
    expected_hands = [(names[0], 45), (names[1], 48), (names[4], 99), (names[5], 102)]
    if [(channel['name'], channel['base_row']) for channel in parts[1]['channels']] != expected_hands:
        raise ValueError('Unsupported cuff palette layout')
    values = []
    arrays = ([channel['bind_global'] for channel in ordered],
              [channel['inverse_bind_global'] for channel in ordered],
              hinges, palms, palm_local, clavicles)
    for group in arrays:
        for frame in group:
            values.extend(np.asarray(frame).ravel())
    values.extend(rig['arms'][side]['upper_length'] for side in ('l', 'r'))
    values.extend(rig['arms'][side]['lower_length'] for side in ('l', 'r'))
    if len(values) != 316 or not np.isfinite(values).all():
        raise ValueError('Invalid ARM1 payload')
    data = (struct.pack('<4s5I2Q', b'ARM1', 1, 56, 6576, 12132, len(values), *expected)
            + bytes.fromhex(rig['mesh_sha256']) + bytes.fromhex(rig['skeleton_sha256'])
            + struct.pack('<316f', *values))
    return data + struct.pack('<Q', fnv(data))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--report', type=Path, required=True)
    parser.add_argument('--out', type=Path, required=True)
    args = parser.parse_args()
    if args.out.exists():
        raise ValueError('Preserve previous asset')
    report = json.loads(args.report.read_bytes())
    sources = {}
    for kind in ('mesh', 'skeleton'):
        sources[kind] = Path(report[kind]['path']).read_bytes()
        if hashlib.sha256(sources[kind]).hexdigest() != report[kind]['sha256']:
            raise ValueError('Source identity differs from audit')
    _, streams = mesh(sources['mesh'], skeleton(sources['skeleton']))
    data = encode(report, streams)
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_bytes(data)
    print('ARM1 bytes:', len(data), 'SHA256:', hashlib.sha256(data).hexdigest())


if __name__ == '__main__':
    main()

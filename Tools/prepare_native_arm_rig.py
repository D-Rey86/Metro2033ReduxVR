"""Export measured arm bind frames and weighted channels from an audited asset.

Output is private game-derived data. No shoulder calibration, IK target policy,
twist coefficients, runtime owner, or rendered-arm acceptance is inferred here.
"""
import argparse
import hashlib
import json
from pathlib import Path

import numpy as np
from prepare_native_hand_articulation import local_matrix


def prepare(report):
    bones = report['skeleton']['bones']
    if not 0 < len(bones) <= 512:
        raise ValueError('Unsupported bone count')
    names = {b['name']: b for b in bones}
    if len(names) != len(bones):
        raise ValueError('Duplicate bone identity')
    bind, visiting = {}, set()

    def evaluate(name):
        if not name:
            return np.eye(4)
        if name not in names or name in visiting:
            raise ValueError('Missing or cyclic bind parent')
        if name not in bind:
            visiting.add(name)
            values = np.asarray(names[name]['rotation4'], dtype=float)
            translation = np.asarray(names[name]['translation3'], dtype=float)
            if values.shape != (4,) or translation.shape != (3,) or not np.isfinite(values).all() or not np.isfinite(translation).all() or abs(float(values @ values) - 1) > 1e-4:
                raise ValueError('Invalid bind record')
            bind[name] = evaluate(names[name]['parent']) @ local_matrix(names[name])
            visiting.remove(name)
            m = bind[name]
            if not np.isfinite(m).all() or np.max(np.abs(m[:3, :3].T @ m[:3, :3] - np.eye(3))) > 1e-5 or abs(np.linalg.det(m[:3, :3]) - 1) > 1e-5:
                raise ValueError('Non-rigid bind frame')
        return bind[name]

    for name in names:
        evaluate(name)
    arms = {}
    for side in ('l', 'r'):
        chain = [f'bip01_{side}_{part}' for part in ('clavicle', 'upperarm', 'forearm', 'hand')]
        if not all(name in names for name in chain):
            raise ValueError('Missing anatomical chain')
        if any(names[child]['parent'] != parent for parent, child in zip(chain, chain[1:])):
            raise ValueError('Unsupported anatomical hierarchy')
        upper, lower = (float(np.linalg.norm(names[chain[i]]['translation3'])) for i in (2, 3))
        if not upper > 0 or not lower > 0:
            raise ValueError('Degenerate segment')
        channels = []
        roots = [f'bip01_{side}uparmtwist', f'bip01_{side}_foretwist']
        for segment, hinge, root in zip(('upper', 'lower'), chain[1:3], roots):
            if root not in names or names[root]['parent'] != hinge:
                raise ValueError('Missing twist root')
            descendants = [b['name'] for b in bones if b['name'].startswith(root)]
            for name in descendants:
                cursor, seen = name, set()
                while cursor != hinge:
                    if cursor not in names or cursor in seen:
                        raise ValueError('Twist leaves its anatomical segment')
                    seen.add(cursor)
                    cursor = names[cursor]['parent']
                local = np.linalg.inv(bind[hinge]) @ bind[name]
                channels.append(dict(name=name, segment=segment,
                    bind_global=bind[name][:3].tolist(), inverse_bind_global=np.linalg.inv(bind[name])[:3].tolist(),
                    relative_to_hinge=local[:3].tolist(),
                    distance_from_hinge=float(np.linalg.norm(local[:3, 3]))))
        arms[side] = dict(chain=chain, upper_length=upper, lower_length=lower,
            bind_joints={name: bind[name][:3].tolist() for name in chain}, channels=channels)
    parts = []
    all_channels = {c['name'] for a in arms.values() for c in a['channels']}
    direct_arm_joints = {name for arm in arms.values() for name in arm['chain'][:-1]}
    for part in report['mesh']['parts']:
        rows = part['palette']
        if len({r['name'] for r in rows}) != len(rows) or len({r['base_row'] for r in rows}) != len(rows):
            raise ValueError('Duplicate compact palette mapping')
        for row in rows:
            if row['name'] not in bind or row['base_row'] != row['compact_slot'] * 3 or row['first_float4'] != row['base_row'] + 1:
                raise ValueError('Unsupported compact row mapping')
        parts.append(dict(part=part['part'], index_count=part['index_count'],
            vertices_sha256=part['vertices_sha256'], indices_sha256=part['indices_sha256'],
            channels=[row for row in rows if row['name'] in all_channels],
            other_weighted_arm_rows=[row for row in rows if row['name'] in direct_arm_joints and row['weighted_vertex_mentions'] > 0],
            palm_rows={side: next((r['base_row'] for r in rows if r['name'] == arms[side]['chain'][-1]), None) for side in arms}))
    return dict(schema=1, convention='Column-vector global = parent * local; native XYZW transposed; skin = posed_global * inverse_bind_global',
        skeleton_sha256=report['skeleton']['sha256'], mesh_sha256=report['mesh']['sha256'],
        arms=arms, parts=parts, limits=__doc__)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--report', type=Path, required=True)
    parser.add_argument('--out', type=Path, required=True)
    args = parser.parse_args()
    if args.out.exists():
        raise ValueError('Preserve previous evidence')
    data = args.report.read_bytes()
    result = prepare(json.loads(data))
    result['report_sha256'] = hashlib.sha256(data).hexdigest()
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_text(json.dumps(result, indent=2) + '\n')
    print('Measured arm rig:', len(result['parts']), 'parts;', sum(len(a['channels']) for a in result['arms'].values()), 'twist channels')


if __name__ == '__main__':
    main()

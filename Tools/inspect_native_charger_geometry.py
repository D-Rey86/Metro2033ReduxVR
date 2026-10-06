"""Offline native charger assembly inspection, never a runtime replacement mesh.

Positions follow the five captured VS programs, including the body's nested
weight branches and byte-addressed palette rows. No bone/triangle filtering.
Output stays in captured view space; Blender may rotate the whole scene for
inspection but must not independently reposition any component.
"""
import argparse
import hashlib
import json
import re
from pathlib import Path

import numpy as np

from audit_native_charger_capture import audit
from audit_native_visual_shaders import audit as audit_shaders


def fields(path, slot):
    result = {}
    for index, semantic, values in re.findall(
            rf'^vb{slot}\[(\d+)\]\+\d+ (\w+): (.+)$', path.read_text(), re.M):
        result.setdefault(int(index), {})[semantic] = [float(x) for x in values.split(',')]
    if sorted(result) != list(range(len(result))):
        raise ValueError(f'Non-contiguous vertex dump: {path}')
    return list(result.values())


def constants(path):
    entries = re.findall(r'^cb\d+\[(\d+)\]\.([xyzw]): (.+)$', path.read_text(), re.M)
    result = np.full((max(int(i) for i, _, _ in entries) + 1, 4), np.nan)
    for row, component, value in entries:
        result[int(row), 'xyzw'.index(component)] = float(value)
    if not np.isfinite(result).all():
        raise ValueError(f'Incomplete/nonfinite constants: {path}')
    return result


def skin_matrix(bones, weights, palette):
    # VS 03065006306540D5: z always, y when positive, x/w only
    # inside BOTH y>0 and x>0. Bone values are row offsets, not indices*3.
    active = [2]
    if weights[1] > 0:
        active.append(1)
        if weights[0] > 0:
            active.extend((0, 3))
    result = np.zeros((3, 4))
    for slot in active:
        row = int(bones[slot]) + 1
        if row < 1 or row + 3 > len(palette):
            raise ValueError('Bone palette overrun')
        result += weights[slot] * palette[row:row + 3]
    return result, [int(bones[s]) for s in active if weights[s] > 0]


def inspect(capture, shaders):
    audit_shaders(shaders)
    passes = audit(capture)
    assembly, evidence = [], {}

    def source(pattern):
        matches = list(capture.glob(pattern))
        if len(matches) != 1:
            raise ValueError(f'Expected exactly one file: {pattern}')
        path = matches[0]
        evidence[path.name] = hashlib.sha256(path.read_bytes()).hexdigest()
        return path

    for item in passes:
        draw = item['draw']
        vs, ps = item['shaders']['VS'], item['shaders']['PS']
        suffix = f'*-vs={vs}-ps={ps}.txt'
        vertices = fields(source(f'{draw:06}-vb0={suffix}'), 0)
        instance = fields(source(f'{draw:06}-vb1={suffix}'), 1)
        if len(instance) != 1:
            raise ValueError('Expected one instance')
        transform = np.array([instance[0][name] for name in ('xform', 'xform1', 'xform2')])
        ib = source(f'{draw:06}-ib={suffix}').read_text()
        faces = [[int(v) for v in line.split()] for line in ib.splitlines()
                 if re.fullmatch(r'\d+ \d+ \d+', line)]
        if len(faces) * 3 != item['indices'] or len(vertices) != item['vertices']:
            raise ValueError('Incomplete geometry')
        if min(min(f) for f in faces) < 0 or max(max(f) for f in faces) >= len(vertices):
            raise ValueError('Indices outside captured vertex range')
        palette = constants(source(f'{draw:06}-vs-cb8{suffix}')) if item['pass'] == 'body' else None
        positions, normals, uvs, bone_rows = [], [], [], set()
        rigid_root_vertices = set()
        for index, vertex in enumerate(vertices):
            p = np.array([*(np.array(vertex['POSITION'][:3]) * (3 / 8192)), 1.0])
            n = np.array(vertex['NORMAL'][:3])[::-1] * 2 - 1
            if palette is not None:
                matrix, used = skin_matrix(vertex['BONES'], vertex['WEIGHTS'], palette)
                bone_rows.update(used)
                if used == [36] and vertex['WEIGHTS'][2] == 1:
                    rigid_root_vertices.add(index)
                p = np.array([*(matrix @ p), 1.0])
                n = matrix[:, :3] @ n
            positions.append((transform @ p).tolist())
            n = transform[:, :3] @ n
            if np.linalg.norm(n) == 0:
                raise ValueError('Zero normal')
            normals.append((n / np.linalg.norm(n)).tolist())
            uvs.append((np.array(vertex['TEXCOORD']) / 2048).tolist())
        material = source(f'{draw:06}-ps-t0=*-vs={vs}-ps={ps}.dds')
        positions_array = np.array(positions)
        if not np.isfinite(positions_array).all():
            raise ValueError('Invalid positions')
        assembly.append({**item, 'positions': positions, 'normals': normals, 'uvs': uvs,
                         'faces': faces, 'base_texture': str(material.resolve()),
                         'bounds': [positions_array.min(axis=0).tolist(), positions_array.max(axis=0).tolist()],
                         'bone_rows': sorted(bone_rows),
                         'old_root_only_triangles': sum(all(v in rigid_root_vertices for v in f) for f in faces)})
    return {'purpose': 'Geometry inspection only; native material rendering is NOT reproduced',
            'capture': str(capture.resolve()), 'source_sha256': evidence, 'passes': assembly}


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('capture', type=Path)
    parser.add_argument('shaders', type=Path)
    parser.add_argument('output', type=Path)
    args = parser.parse_args()
    result = inspect(args.capture, args.shaders)
    args.output.parent.mkdir(parents=True, exist_ok=True)
    # Generated inspection artifact, not a source/code edit or game asset.
    args.output.write_text(json.dumps(result, indent=2))
    for part in result['passes']:
        print(part['pass'], 'triangles:', len(part['faces']), 'bone rows:', part['bone_rows'],
              'old root-only triangles:', part['old_root_only_triangles'], 'bounds:', part['bounds'])

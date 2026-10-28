"""Extract only native magazine-subtree triangles for private reload replay.

The output is game-derived and must be generated from the local game files;
do not redistribute it. Packed vertices, weights and their indices are exact.
"""
from pathlib import Path
import argparse, hashlib, json, struct
from audit_native_gas_mask_asset import audit, require


def prepare(model, output):
    report, streams = audit(model)
    require(report['sha256'] == 'dbaefd7e6389920d8d4ef7e9f45cf6e8c781971ede26f8e58f2558de53a4bed8',
            'Supported Legacy Kalash model')
    part = next(p for p in report['parts'] if p['index_count'] == 19221)
    require(part['bone_ids'] == [0, 1, 47, 48, 50, 51], 'Native compact body palette')
    raw = streams[part['key']]
    vertices = raw['vertices.bin']
    indices = struct.unpack('<19221H', raw['indices-u16.bin'])
    selected = []
    moving_bones = {47, 48}
    for start in range(0, len(indices), 3):
        triangle = indices[start:start+3]
        bones = set()
        for index in triangle:
            vertex = vertices[index*32:(index+1)*32]
            for bone, weight in zip(vertex[20:24], vertex[24:28]):
                if weight:
                    require(bone % 3 == 0 and bone//3 < len(part['bone_ids']), 'Native bone index')
                    bones.add(part['bone_ids'][bone//3])
        require(bones and (bones <= moving_bones or not bones & moving_bones),
                'Triangle mixes magazine and receiver')
        if bones <= moving_bones:
            selected.extend(triangle)
    require(selected and len(selected) < len(indices), 'Magazine-only body triangles')
    data = struct.pack('<%dH' % len(selected), *selected)
    output.mkdir(parents=True, exist_ok=False)
    (output/'spring-indices.bin').write_bytes(data)
    manifest = {'modelSha256': report['sha256'], 'sourceIndexCount': len(indices),
                'indexCount': len(selected), 'triangles': len(selected)//3,
                'nativeVertexCount': part['vertex_count'],
                'usedVertices': len(set(selected)), 'sha256': hashlib.sha256(data).hexdigest(),
                'policy': 'Exact source indices; excludes receiver-only triangles; no vertex rewrite'}
    (output/'manifest.json').write_text(json.dumps(manifest, indent=2))
    return manifest


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--model', type=Path, required=True)
    parser.add_argument('--output', type=Path, required=True)
    args = parser.parse_args()
    print(json.dumps(prepare(args.model, args.output), indent=2))

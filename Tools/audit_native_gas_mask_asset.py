"""Inventory a Redux mask's raw LOD0 geometry without Blender or runtime changes.

Skeleton metadata is preserved in the input but not interpreted. Output streams
retain original packed coordinates, weights, normals and UVs: this is an evidence
bundle for matching native draws, NOT a ready-to-render or posed equipment asset.
"""
import argparse
import hashlib
import json
import struct
from pathlib import Path


def require(condition, message):
    if not condition:
        raise ValueError(message)


def chunks(data):
    result = {}
    offset = 0
    while offset < len(data):
        require(offset + 8 <= len(data), "Truncated chunk header")
        kind, size = struct.unpack_from('<II', data, offset)
        end = offset + 8 + size
        require(end <= len(data), "Truncated chunk payload")
        require(kind not in result, f"Duplicate chunk {kind}")
        result[kind] = data[offset + 8:end]
        offset = end
    return result


def digest(data):
    return hashlib.sha256(data).hexdigest()


def audit(path, lod_index=0):
    raw = path.read_bytes()
    top = chunks(raw)
    require(len(top[1]) == 64 and top[1][0] in (22, 23),
            "Only the measured Redux version-22/23 layouts are supported")
    version = top[1][0]
    require(top[1][1] in (2, 3, 4, 13), "Expected skeleton model or direct mesh")
    if top[1][1] == 4:
        require(lod_index == 0, "Direct mesh has only one LOD")
        require(9 in top, "Direct skinned mesh lacks parts")
        lods = {0: top[9]}
        groups = [(0, {1: top[1], 9: top[9]})]
    else:
        lods = chunks(top[15])
        require(set(lods) == {0, 1, 2}, "Unexpected LOD container")
        require(lod_index in lods, "Missing requested LOD")
        groups = [(group_id, chunks(group)) for group_id, group in chunks(lods[lod_index]).items()]
    report = {'schema': 1, 'source': str(path.resolve()), 'sha256': digest(raw),
              'evidence': 'STATIC archive bytes; no runtime shader/state proof',
              'coordinate_policy': 'Packed native integers, no Blender transform or rescaling',
              'top_chunks': {str(k): {'bytes': len(v), 'sha256': digest(v)} for k, v in top.items()},
              'lod_payload_bytes': {str(k): len(v) for k, v in lods.items()}, 'parts': []}
    streams = {}
    for group_id, hierarchy in groups:
        require(hierarchy[1][1] == 4, "Expected skinned hierarchy")
        for part_id, payload in chunks(hierarchy[9]).items():
            part = chunks(payload)
            require(part[1][0:2] == bytes((version, 5)), "Unexpected part version/type")
            fields = []
            material = part[2]
            offset = 0
            for _ in range(4):
                end = material.index(b'\0', offset)
                fields.append(material[offset:end].decode('utf-8'))
                offset = end + 1
            require(len(material) - offset in (2, 4), "Unexpected material flags")
            flags = list(struct.unpack('<' + 'H' * ((len(material) - offset) // 2), material[offset:]))
            skin = part[5]
            bone_count = skin[0]
            bone_ids = list(skin[1:1 + bone_count])
            offset = 1 + bone_count + bone_count * 60  # 3x3, position, half-size
            require(offset + 4 <= len(skin), "Truncated bone bounds")
            vertex_count, = struct.unpack_from('<I', skin, offset)
            vertex_bytes = skin[offset + 4:]
            require(len(vertex_bytes) == vertex_count * 32, "Unexpected vertex payload size")
            faces, shadow_faces = struct.unpack_from('<HH', part[4])
            require(len(part[4]) == 4 + 6 * (faces + shadow_faces), "Unexpected index payload size")
            index_bytes = part[4][4:4 + faces * 6]
            indices = struct.unpack('<' + 'H' * (faces * 3), index_bytes)
            require(indices and max(indices) < vertex_count, "Index outside vertex stream")
            used_bones = set()
            weight_sums = set()
            bounds = [[], [], []]
            for i in range(vertex_count):
                record = vertex_bytes[i * 32:(i + 1) * 32]
                xyz = struct.unpack_from('<3h', record)
                for axis in range(3):
                    bounds[axis].append(xyz[axis])
                weight_sums.add(sum(record[24:28]))
                used_bones.update(b for b, w in zip(record[20:24], record[24:28]) if w)
            key = f'group-{group_id}-part-{part_id}'
            shadow_bytes = part[4][4 + faces * 6:]
            shadow_indices = struct.unpack('<' + 'H' * (shadow_faces * 3), shadow_bytes)
            require(not shadow_indices or max(shadow_indices) < vertex_count,
                    "Shadow index outside vertex stream")
            streams[key] = {'vertices.bin': vertex_bytes, 'indices-u16.bin': index_bytes,
                            'shadow-indices-u16.bin': shadow_bytes,
                            'skin-metadata.bin': skin[:offset + 4], 'material.bin': material,
                            'header.bin': part[1]}
            report['parts'].append({'key': key, 'texture': fields[0], 'shader': fields[1],
                'material': fields[2], 'name': fields[3], 'flags': flags,
                'vertex_count': vertex_count, 'triangle_count': faces, 'index_count': faces * 3,
                'shadow_triangle_count': shadow_faces, 'bone_ids': bone_ids,
                'weighted_bone_bytes': sorted(used_bones), 'weight_sums': sorted(weight_sums),
                'packed_bounds': [[min(a) for a in bounds], [max(a) for a in bounds]],
                'streams': {name: {'bytes': len(data), 'sha256': digest(data)}
                            for name, data in streams[key].items()}})
    require(report['parts'], "No requested LOD geometry")
    return report, streams


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('model', type=Path)
    parser.add_argument('--output', type=Path, required=True)
    args = parser.parse_args()
    report, streams = audit(args.model)
    require(not args.output.exists(), "Output already exists; preserve prior evidence")
    args.output.mkdir(parents=True)
    for key, files in streams.items():
        folder = args.output / key
        folder.mkdir()
        for name, data in files.items():
            (folder / name).write_bytes(data)
    (args.output / 'manifest.json').write_text(json.dumps(report, indent=2))
    for part in report['parts']:
        print(part['key'], part['vertex_count'], part['index_count'], part['shader'],
              'bones=', part['weighted_bone_bytes'], 'weights=', part['weight_sums'])


if __name__ == '__main__':
    main()

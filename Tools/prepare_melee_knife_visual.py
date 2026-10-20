"""Prepare one private, game-derived regular melee knife using the existing pass.

Inputs must come from the owner's supported archive extraction and installed
opaque equipment package. No redistribution authorization is implied.
"""
import argparse
import hashlib
import json
import shutil
import struct
from pathlib import Path
from audit_native_gas_mask_asset import audit


def prepare(model, holder, output):
    assert not output.exists(), 'Preserve previous asset package'
    report, streams = audit(model)
    assert report['sha256'].upper() == 'C166751726F88905D7DD7A8E622C58BD783F84A84FD7CC99B1674F41754B7390'
    parts = report['parts']
    assert [(p['vertex_count'], p['index_count']) for p in parts] == [(1793, 5232), (64, 204)]
    assert all(p['bone_ids'] == [0] and p['weight_sums'] == [255]
               and p['texture'].replace('\\', '/') == 'wpn34/wpn34_4knifes' for p in parts)
    # Two opaque parts share the same original texture atlas and rigid bone.
    # Retain all triangles, including the wooden grip, in the existing one draw.
    vertices, indices = bytearray(), []
    for part in parts:
        raw = streams[part['key']]
        offset = len(vertices)//32
        indices.extend(i+offset for i in struct.unpack('<%dH' % part['index_count'], raw['indices-u16.bin']))
        vertices.extend(raw['vertices.bin'])
    handle_raw = streams[parts[1]['key']]['vertices.bin']
    handle = [struct.unpack_from('<3h', handle_raw, i) for i in range(0, len(handle_raw), 32)]
    centre = [(min(p[a] for p in handle)+max(p[a] for p in handle))/2 for a in range(3)]
    assert centre == [206.5, -.5, 5.5], centre
    assert [min(p[a] for p in handle) for a in range(3)] == [58, -26, -42]
    assert [max(p[a] for p in handle) for a in range(3)] == [355, 25, 53]
    assert len(vertices) == 1857*32 and len(indices) == 5436
    for i in range(1857):
        vertices[i*32+20:i*32+24] = bytes(4)
    body = output/'body'
    body.mkdir(parents=True)
    (body/'vertices.bin').write_bytes(vertices)
    (body/'indices.bin').write_bytes(struct.pack('<5436I', *indices))
    for name in ('vertex-shader.bin', 'cb5.bin', 'cb8.bin'):
        shutil.copy2(holder/'body'/name, body/name)
    for name in ('albedo.dds', 'bump.dds'):
        shutil.copy2(holder/name, output/name)
    receipt = dict(source=str(model), source_sha256=report['sha256'], texture=parts[0]['texture'],
                   vertices=1857, indices=5436, parts=[p['key'] for p in parts],
                   handle_centre_packed=centre, packed_unit=3/8192,
                   grip_policy='Rigid authored-axis registration and exact wooden-grip centre matched to the accepted closed knife grip; saved stored handle centre preserved.',
                   limitation='Original opaque geometry and textures through the existing equipment material adapter. Headset appearance pending.',
                   files={str(p.relative_to(output)): hashlib.sha256(p.read_bytes()).hexdigest() for p in output.rglob('*') if p.is_file()})
    (output/'manifest.json').write_text(json.dumps(receipt, indent=2)+'\n')
    return receipt


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ('model', 'holder', 'output'):
        parser.add_argument(name, type=Path)
    args = parser.parse_args()
    prepare(args.model, args.holder, args.output)
    print('Private regular knife asset prepared; runtime appearance unverified.')

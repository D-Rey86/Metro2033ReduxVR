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
    assert report['sha256'].upper() == 'C3E64C3FF9825E81BA30D2785BF43B3B27930D773FAAB435B7316B4676A391D7'
    part, = report['parts']
    assert (part['vertex_count'], part['index_count'], part['bone_ids'], part['weight_sums']) == (66, 180, [0], [255])
    assert part['texture'].replace('\\', '/') == 'wpn/wpn_atach'
    raw = streams[part['key']]
    vertices = bytearray(raw['vertices.bin'])
    points = [struct.unpack_from('<3h', vertices, i) for i in range(0, len(vertices), 32)]
    handle = [p for p in points if p[2] <= -116]
    centre = [(min(p[a] for p in handle)+max(p[a] for p in handle))/2 for a in range(3)]
    assert centre == [-.5, 4., -300.], centre
    for i in range(66):
        vertices[i*32+20:i*32+24] = bytes(4)
    body = output/'body'
    body.mkdir(parents=True)
    (body/'vertices.bin').write_bytes(vertices)
    (body/'indices.bin').write_bytes(struct.pack('<180I', *struct.unpack('<180H', raw['indices-u16.bin'])))
    for name in ('vertex-shader.bin', 'cb5.bin', 'cb8.bin'):
        shutil.copy2(holder/'body'/name, body/name)
    for name in ('albedo.dds', 'bump.dds'):
        shutil.copy2(holder/name, output/name)
    receipt = dict(source=str(model), source_sha256=report['sha256'], texture=part['texture'],
                   handle_centre_packed=centre, packed_unit=3/8192,
                   grip_policy='Same authored blade axes and exact handle-centre registration to the accepted closed knife grip.',
                   limitation='Rigid world knife_lowsg, not an extracted high-detail HUD knife. Headset appearance pending.',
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

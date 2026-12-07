"""Prepare private rigid stored throwables from audited native archive bytes.

Never modifies archives/the game or overwrites evidence. Redistribution of the
game-derived output is outside this tool. Stored body/casing parts use the
existing opaque equipment adapter; additive overlays and the held lighter are
explicitly excluded. Ignition glow is not part of a stored prop.
"""
import argparse
import hashlib
import json
import shutil
import struct
from pathlib import Path
from audit_native_gas_mask_asset import audit, require
from prepare_gas_mask_visual import dds


def raw_bc1(source, target):
    low = source.with_suffix('.512').read_bytes()
    sizes = [max(1, (512 >> i) // 4)**2 * 8 for i in range(10)]
    require(len(low) == sum(sizes), 'Not the measured complete BC1 512 mip chain')
    high_path = source.with_suffix('.1024')
    high = high_path.read_bytes() if high_path.exists() else b''
    require(not high or len(high) == 524288, 'Unexpected BC1 1024 top mip')
    size, levels = (1024, 11) if high else (512, 10)
    header = [124, 0xA1007, size, size, (size // 4)**2 * 8, 0, levels] + [0]*11
    header += [32, 4, int.from_bytes(b'DXT1', 'little'), 0, 0, 0, 0, 0]
    header += [0x401008, 0, 0, 0, 0]
    require(len(header) == 31, 'DDS layout')
    target.write_bytes(b'DDS ' + struct.pack('<31I', *header) + high + low)


def texture(source, target):
    if source.with_suffix('.512c').exists():
        dds(source, target)
    else:
        raw_bc1(source, target)


def prepare(models, textures, aliases, bootstrap, output):
    output.mkdir(parents=True, exist_ok=False)
    definitions = [
        ('knife', 'dynamic/hud/weapon/knives/att_knife.model', 'wpn34/wpn34_4knifes', 223, 807),
        ('grenade', 'dynamic/hud/weapon/bomb/att_bomb_low.model', 'wpn/wpn_bomb', 966, 3846),
        ('sticky', 'dynamic/hud/weapon/bomb/predohranitel/bomb_shipy.mesh', 'wpn/wpn_bomb', 966, 3846),
        ('sticky-spikes', 'dynamic/hud/weapon/bomb/att_bomb_hard.model', 'wpn/wpn_zazig', 320, 1152),
        ('incendiary', 'dynamic/hud/weapon/bomb/att_bomb_flame.model', 'wpn34/wpn34_bomb_molotov', 1092, 4290),
        ('knife-holder', 'dynamic/objects/equipment/attaches/att_knives0_01.model', 'wpn/wpn_atach', 108, 204),
        ('grenade-holder', 'dynamic/objects/equipment/attaches/stalker_grenade_holder.model', 'act34/act34_ataches01', 362, 792),
    ]
    records = []
    for name, relative, stem, vertices, indices in definitions:
        model = models / relative
        report, streams = audit(model)
        part = report['parts'][1 if name == 'sticky-spikes' else 0]
        selected = report['parts'][:2] if name == 'incendiary' else [part]
        require(sum(p['vertex_count'] for p in selected) == vertices
                and sum(p['index_count'] for p in selected) == indices
                and all(p['texture'].replace('\\', '/') == stem and p['weight_sums'] == [255] for p in selected),
                'Unexpected native stored-body parts')
        if name == 'incendiary':
            require(selected[0]['bone_ids'] == selected[1]['bone_ids'] == [1]
                    and selected[1]['shader'] == 'geometry\\selflight2h', 'Unexpected incendiary casing')
        vb, ib = bytearray(), []
        for p in selected:
            raw = streams[p['key']]
            offset = len(vb)//32
            ib.extend(i+offset for i in struct.unpack('<%dH' % p['index_count'], raw['indices-u16.bin']))
            vb.extend(raw['vertices.bin'])
        # All positions are preserved in their original common bind coordinate
        # frame. A stored rigid prop uses identity skinning, not its HUD animation.
        for i in range(vertices):
            vb[i*32+20:i*32+24] = bytes(4)
            if name == 'sticky-spikes':
                # Preserve the calibrated centre of the previous HUD casing.
                x,y,z = struct.unpack_from('<3h', vb, i*32)
                struct.pack_into('<3h', vb, i*32, x+178, y, z+4)
        folder = output/name
        body = folder/'body'
        body.mkdir(parents=True)
        (body/'vertices.bin').write_bytes(vb)
        (body/'indices.bin').write_bytes(struct.pack('<%dI' % indices, *ib))
        for file in ('vertex-shader.bin', 'cb5.bin', 'cb8.bin'):
            shutil.copy2(bootstrap/'body'/file, body/file)
        source = textures/stem
        meta = source.with_suffix('.bin').read_bytes()
        require(meta[0] == 16, 'Unexpected native texture metadata')
        end = meta.index(b'\0', 1)
        bump = meta[1:end].decode('utf-8').replace('\\', '/')
        bump_source = textures/bump
        if not bump_source.with_suffix('.512c').exists() and not bump_source.with_suffix('.512').exists():
            bump_source = aliases/bump
        texture(source, folder/'albedo.dds')
        texture(bump_source, folder/'bump.dds')
        records.append(dict(name=name, source=str(model), source_sha256=report['sha256'],
                            parts=[p['key'] for p in selected], vertices=vertices, indices=indices, bounds=part['packed_bounds'],
                            bump=bump, excluded=[p['key']+': '+p['shader'] for p in report['parts'][len(selected):]],
                            material_policy='Stored, unlit casing uses the existing opaque equipment adapter; no ignition glow.'))
    receipt = dict(schema=1, native_position_scale=3/8192, assets=records,
                   changes='Only palette rows remapped to rigid identity zero; packed position/normals/UV unchanged.',
                   scope='Static package qualification. Appearance and reach still require runtime validation.',
                   files={str(f.relative_to(output)):hashlib.sha256(f.read_bytes()).hexdigest()
                          for f in output.rglob('*') if f.is_file()})
    (output/'manifest.json').write_text(json.dumps(receipt, indent=2)+'\n')
    return receipt


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    for name in ('models', 'textures', 'aliases', 'bootstrap', 'output'):
        p.add_argument(name, type=Path)
    a = p.parse_args()
    receipt = prepare(a.models, a.textures, a.aliases, a.bootstrap, a.output)
    print('Prepared', len(receipt['assets']), 'private rigid equipment assets; runtime qualification pending')

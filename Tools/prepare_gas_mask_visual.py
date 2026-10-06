"""Prepare local-only native mask geometry and DDS textures; no game writes."""
import argparse
import hashlib
import json
import shutil
import struct
from pathlib import Path
import texture2ddecoder


def dds(source, target):
    # This decoder returns the top level of each Crunch file. Preserve both
    # available levels without falsely labelling the 512 payload a full chain.
    low = texture2ddecoder.unpack_crunch(source.with_suffix('.512c').read_bytes())
    high_path = source.with_suffix('.1024c')
    high = texture2ddecoder.unpack_crunch(high_path.read_bytes()) if high_path.exists() else b''
    block = 8 if len(low) == 131072 else 16
    assert len(low) == 128 * 128 * block
    assert not high or len(high) == 256 * 256 * block
    size, levels = (1024, 2) if high else (512, 1)
    header = [124, 0xA1007, size, size, (size // 4)**2 * block, 0, levels] + [0]*11
    header += [32, 4, int.from_bytes(b'DXT1' if block == 8 else b'DXT5', 'little'), 0, 0, 0, 0, 0]
    header += [0x401008, 0, 0, 0, 0]
    assert len(header) == 31
    target.write_bytes(b'DDS ' + struct.pack('<31I', *header) + high + low)


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('inventory', type=Path)
    p.add_argument('charger', type=Path)
    p.add_argument('output', type=Path)
    a = p.parse_args()
    a.output.mkdir(parents=True, exist_ok=False)
    audit = a.inventory / 'native-audit-complete'
    manifest = json.loads((audit/'manifest.json').read_text())
    for part, name, prototype in [(0, 'body', 'body'), (6, 'glass', 'detail-99')]:
        dest = a.output/name
        dest.mkdir()
        raw = audit/f'group-0-part-{part}'
        vb, ib = (raw/'vertices.bin').read_bytes(), (raw/'indices-u16.bin').read_bytes()
        count = manifest['parts'][part]['vertex_count']
        assert len(vb) == count*32
        indices = struct.unpack('<%dH' % (len(ib)//2), ib)
        assert max(indices) < count
        (dest/'vertices.bin').write_bytes(vb)
        (dest/'indices.bin').write_bytes(struct.pack('<%dI' % len(indices), *indices))
        shutil.copyfile(a.charger/prototype/'vertex-shader.bin', dest/'vertex-shader.bin')
        if part == 0:
            shutil.copyfile(a.charger/prototype/'cb5.bin', dest/'cb5.bin')
            # Rigid bone zero, using the existing native VS's documented palette layout.
            palette = bytearray(3856)
            struct.pack_into('<4I', palette, 0, 4, 4, 4, 4)
            struct.pack_into('<12f', palette, 16, 1,0,0,0, 0,1,0,0, 0,0,1,0)
            (dest/'cb8.bin').write_bytes(palette)
    textures = a.inventory/'extracted/content/textures'
    dds(textures/'act/act_gasmask', a.output/'albedo.dds')
    dds(textures/'act/act_gasmask_bump', a.output/'bump.dds')
    # Part 6's original UI texture is shattered even on the healthy model.
    # Use the extracted intact gas-mask lens until carried damage is supported.
    dds(textures/'act/act_gasmask_glass', a.output/'glass.dds')
    dds(textures/'ui/ui_gmaska_glass_03', a.output/'glass-cracked.dds')
    bounds = manifest['parts'][0]['packed_bounds']
    report = dict(source=manifest['source'], source_sha256=manifest['sha256'],
                  native_position_scale=3/8192, bounds_m=[[v*3/8192 for v in row] for row in bounds],
                  visible_parts=[0,6], glass_texture='act/act_gasmask_glass (intact; replaces shattered ui_gmaska_glass_04)',
                  cracked_texture='ui/ui_gmaska_glass_03 (cracks without a punched-out hole)',
                  excluded_parts='Invisible helper and damage overlays; native damage selection remains future work.',
                  rendering='Existing native opaque fresnel and transparent environment shader adapters; material appearance requires VR acceptance.',
                  files={str(f.relative_to(a.output)):hashlib.sha256(f.read_bytes()).hexdigest()
                         for f in a.output.rglob('*') if f.is_file()})
    (a.output/'manifest.json').write_text(json.dumps(report, indent=2)+'\n')
    print(json.dumps(report, indent=2))


if __name__ == '__main__':
    main()

"""Build private reload visuals; game-derived magazine bytes are never distributed.

The pouch is an original open canvas sleeve. Its opening accommodates the
audited magazine turned across the waist. Both reuse the native opaque pass.
"""
import argparse
import hashlib
import json
import math
import shutil
import struct
from pathlib import Path
from PIL import Image
from audit_native_gas_mask_asset import audit, require
from prepare_throwable_visuals import texture


def pouch():
    vertices, indices = bytearray(), []
    # Four outer rings, four inner rings; all edges are fabric, the top is open.
    rings = [(.069, .021, -.087), (.069, .021, -.080),
             (.069, .021, .028), (.069, .021, .035),
             (.067, .019, -.085), (.067, .019, -.080),
             (.067, .019, .028), (.067, .019, .035)]
    for ring, (hx, hz, y) in enumerate(rings):
        for i in range(32):
            a = 2 * math.pi * i / 32
            # Rounded rectangular cross-section, retaining the clear opening.
            cx, cz = math.cos(a), math.sin(a)
            x = hx * math.copysign(abs(cx)**.25, cx)
            z = hz * math.copysign(abs(cz)**.25, cz)
            nx, nz = cx / hx, cz / hz
            length = math.hypot(nx, nz)
            nx, nz = nx/length, nz/length
            if ring >= 4:
                nx, nz = -nx, -nz
            raw = bytearray(32)
            struct.pack_into('<4h', raw, 0, round(x*8192/3), round(y*8192/3), round(z*8192/3), 0)
            # The native vertex shader decodes normal.zyx, and starts its
            # skinning sum at weights.z. A lone weights.x is skipped when y=0.
            raw[8:12] = bytes([round((nz+1)*127.5), 128, round((nx+1)*127.5), 255])
            raw[12:16] = bytes([128, 255, 128, 255])
            raw[16:20] = bytes([round((nz+1)*127.5), 128, round((1-nx)*127.5), 255])
            raw[26] = 255
            struct.pack_into('<2h', raw, 28, i*2048//32, round((y+.087)/.122*2048))
            vertices.extend(raw)
    def join(a, b, reverse=False):
        for i in range(32):
            j = (i+1) % 32
            q = [a*32+i, b*32+i, a*32+j, a*32+j, b*32+i, b*32+j]
            if reverse:
                q = [q[n] for n in [0, 2, 1, 3, 5, 4]]
            indices.extend(q)
    for i in range(3):
        join(i, i+1)
        join(i+4, i+5, True)
    join(3, 7)
    join(4, 0)
    bottom = bytearray(vertices[4*32*32:4*32*32+32])
    struct.pack_into('<h', bottom, 0, 0)
    struct.pack_into('<h', bottom, 4, 0)
    bottom[8:12] = bytes([128, 255, 128, 255])
    vertices.extend(bottom)
    for i in range(32):
        indices.extend([256, 128+(i+1) % 32, 128+i])
    struct.pack_into('<h', bottom, 2, round(-.087*8192/3))
    bottom[8:12] = bytes([128, 0, 128, 255])
    vertices.extend(bottom)
    for i in range(32):
        indices.extend([257, i, (i+1) % 32])
    require(len(vertices) == 258*32 and len(indices) == 1728, 'Pouch geometry contract')
    return vertices, indices


def prepare(model, textures, bootstrap, output):
    output.mkdir(parents=True, exist_ok=False)
    report, streams = audit(model)
    part = report['parts'][0]
    require(report['sha256'] == 'd3ca3c2a047f169ee976a45dce16543b7611510a8de52351f6092518fe66c9d4'
            and len(report['parts']) == 1 and part['vertex_count'] == 676
            and part['index_count'] == 2184 and part['bone_ids'] == [0], 'Supported magazine contract')
    magazine = bytearray(streams[part['key']]['vertices.bin'])
    for i in range(676):
        magazine[i*32+20:i*32+24] = bytes(4)
    pieces = {'magazine': (magazine, struct.unpack('<2184H', streams[part['key']]['indices-u16.bin'])),
              'pouch': pouch()}
    for name, (vb, ib) in pieces.items():
        body = output/name/'body'
        body.mkdir(parents=True)
        (body/'vertices.bin').write_bytes(vb)
        (body/'indices.bin').write_bytes(struct.pack('<%dI' % len(ib), *ib))
        for file in ['vertex-shader.bin', 'cb5.bin', 'cb8.bin']:
            shutil.copyfile(bootstrap/'body'/file, body/file)
    stem = textures/'wpn34/wpn34_ak'
    meta = stem.with_suffix('.bin').read_bytes()
    require(meta[0] == 16, 'Native texture metadata')
    bump = meta[1:meta.index(b'\0', 1)].decode().replace('\\', '/')
    texture(stem, output/'magazine/albedo.dds')
    texture(textures/bump, output/'magazine/bump.dds')
    canvas = Image.new('RGBA', (128, 128))
    pixels = canvas.load()
    for y in range(128):
        for x in range(128):
            weave = ((x % 4 < 2) != (y % 4 < 2))*5 + ((x*13+y*7) % 7)-3
            seam = 7 if y in (3, 4, 122, 123) and x % 8 < 5 else 0
            pixels[x, y] = (74+weave+seam, 79+weave+seam, 48+weave+seam, 255)
    canvas.save(output/'pouch/albedo.dds')
    Image.new('RGBA', (4, 4), (128, 128, 255, 128)).save(output/'pouch/bump.dds')
    files = {str(p.relative_to(output)): hashlib.sha256(p.read_bytes()).hexdigest()
             for p in output.rglob('*') if p.is_file()}
    (output/'manifest.json').write_text(json.dumps({'magazineSource': report['sha256'],
        'pouch': 'Original olive canvas open-top sleeve', 'files': files}, indent=2))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--magazine-model', type=Path, required=True)
    parser.add_argument('--textures', type=Path, required=True)
    parser.add_argument('--bootstrap', type=Path, required=True)
    parser.add_argument('--output', type=Path, required=True)
    args = parser.parse_args()
    prepare(args.magazine_model, args.textures, args.bootstrap, args.output)

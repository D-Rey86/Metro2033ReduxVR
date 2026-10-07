"""Read-only comparison of captured charger assets; no startup-ready claim.

Checks all native input layouts, approved static surface constants and top mip
identity between the original DDS capture and the full-mip development archives.
All eight bindings must match. Reports exact duplicate archives for future reuse.
"""
import argparse
import hashlib
import json
import math
import re
import struct
from pathlib import Path

PARTS = ('body', 'detail-99', 'detail-180-a', 'detail-84', 'detail-180-b', 'detail-180-c')
DRAWS = (14, 237, 238, 239, 240, 245)


def runtime_inputs(approved):
    """The production coordinator needs these even after cached asset loading.

    They are canonical transforms, not disposable capture diagnostics. A static
    pass establishes file/affine validity only, never live rendering readiness.
    """
    records, instances = [], []
    for part in PARTS:
        relative = f'{part}/instance.bin'
        data = (approved / relative).read_bytes()
        require(len(data) == 64, f'{relative}: expected canonical 64-byte instance')
        values = struct.unpack('<16f', data)
        require(all(math.isfinite(v) for v in values), f'{relative}: nonfinite instance')
        instances.append(values)
        records.append(dict(path=relative, bytes=len(data), sha256=hashlib.sha256(data).hexdigest()))
    relative = 'body/cb8.bin'
    data = (approved / relative).read_bytes()
    require(len(data) >= 640 and len(data) % 16 == 0, f'{relative}: incomplete native palette')
    palette = struct.unpack('<160f', data[:640])
    require(all(math.isfinite(v) for v in palette), f'{relative}: nonfinite palette')
    parent, root = instances[0], palette[148:160]
    linear = [[sum(parent[r * 4 + k] * root[k * 4 + c] for k in range(3))
               for c in range(3)] for r in range(3)]
    a, b, c = linear
    determinant = a[0] * (b[1] * c[2] - b[2] * c[1]) - a[1] * (b[0] * c[2] - b[2] * c[0]) + a[2] * (b[0] * c[1] - b[1] * c[0])
    require(math.isfinite(determinant) and abs(determinant) > 1e-8, 'Singular canonical capture-from-root')
    records.append(dict(path=relative, bytes=len(data), sha256=hashlib.sha256(data).hexdigest()))
    return dict(schema=1, runtime_inputs_valid=True, render_ready=False, files=records)


def require(condition, message):
    if not condition:
        raise ValueError(message)


def one(folder, pattern):
    files = list(folder.glob(pattern))
    require(len(files) == 1, f'Expected one file: {folder / pattern}; got {len(files)}')
    return files[0]


def material(data):
    require(len(data) >= 40, 'Truncated material header')
    magic, version, size, w, h, mips, fmt, view, first, count = struct.unpack_from('<10I', data)
    require((magic, version, size) == (0x31414D43, 1, 40), 'Unknown material schema')
    require(0 < w <= 4096 and 0 < h <= 4096, 'Invalid extent')
    require(0 < mips <= max(w, h).bit_length(), 'Invalid mip count')
    require(fmt in (71, 72, 74, 75, 77, 78) and fmt == view, 'Unsupported typed format')
    require(first == 0 and count == mips, 'This comparison requires a full-chain view')
    block = 8 if fmt in (71, 72) else 16
    sizes = [max(1, ((w >> i) + 3) // 4) * max(1, ((h >> i) + 3) // 4) * block
             for i in range(mips)]
    require(len(data) == 40 + sum(sizes), 'Material payload length mismatch')
    return {'width': w, 'height': h, 'mips': mips, 'format': fmt}, data[40:40 + sizes[0]]


def dds_top(data):
    require(len(data) >= 128 and data[:4] == b'DDS ', 'Not a DDS file')
    header = struct.unpack_from('<31I', data, 4)
    require(header[0] == 124 and header[18] == 32, 'Invalid DDS header')
    require(header[19] & 4 and header[20] in (0x31545844, 0x33545844, 0x35545844),
            'Only legacy DXT1/3/5 DDS supported')
    require(header[27] == 0 and header[5] == 0, 'DDS array/cube/volume unsupported')
    h, w = header[2:4]
    require(w > 0 and h > 0, 'Invalid DDS extent')
    fmt = {0x31545844: 71, 0x33545844: 74, 0x35545844: 77}[header[20]]
    block = 8 if fmt == 71 else 16
    size = max(1, (w + 3) // 4) * max(1, (h + 3) // 4) * block
    require(len(data) >= 128 + size, 'Truncated DDS mip')
    return {'width': w, 'height': h, 'format': fmt}, data[128:128 + size]


def audit(capture, archives, approved):
    layouts, textures, groups = [], [], {}
    for slot, (part, draw) in enumerate(zip(PARTS, DRAWS)):
        vb = one(capture, f'{draw:06}-vb0=*.txt').read_text()
        elements = re.findall(r'element\[\d+\]:\n((?:  [^\n]+\n)+)', vb)
        require(len(elements) == 11, f'{part}: unexpected input layout')
        layout = [dict(re.findall(r'  (\w+): ([^\n]+)', element)) for element in elements]
        require(re.search(r'^stride: 32$', vb, re.M), f'{part}: wrong vertex stride')
        layouts.append(layout)
        for binding in range(3 if slot == 0 else 1):
            path = archives / f'native_charger_material_{slot}_{binding}.bin'
            archive = path.read_bytes()
            desc, top = material(archive)
            original_path = one(capture, f'{draw:06}-ps-t{binding}=*.dds')
            old, original_top = dds_top(original_path.read_bytes())
            require(all(desc[k] == v for k, v in old.items()), f'{part}/t{binding}: metadata differs')
            require(top == original_top, f'{part}/t{binding}: top mip differs')
            digest = hashlib.sha256(archive).hexdigest()
            groups.setdefault(digest, []).append(f'{part}/t{binding}')
            textures.append(dict(part=part, binding=binding, **desc, sha256=digest,
                                 original_top_identical=True, bytes=len(archive)))
    require(all(layout == layouts[0] for layout in layouts), 'Native layouts differ across parts')
    constants = []
    for stage in ('vs', 'ps'):
        raw = one(capture, f'000014-{stage}-cb5=*.txt').read_text()
        floats = re.findall(r'^cb5\[(\d+)\]\.([xyzw]): (.+)$', raw, re.M)
        require([(int(row), component) for row, component, _ in floats]
                == [(row, component) for row in range(4) for component in 'xyzw'],
                f'Invalid {stage} cb5 component order')
        values = [float(value) for _, _, value in floats]
        require(len(values) == 16, f'Invalid {stage} cb5')
        constants.append(struct.pack('<16f', *values))
    require(constants[0] == constants[1] == (approved / 'body/cb5.bin').read_bytes(),
            'Approved VS5 differs from original PS5: do not reuse')
    return {'schema': 1, 'render_ready': False, 'input_layouts_identical': True,
            'input_layout': layouts[0], 'body_static_ps5_matches_approved_vs5': True,
            'bindings': textures, 'unique_archives': list(groups.values()),
            'total_payload_bytes': sum(t['bytes'] - 40 for t in textures),
            'unique_payload_bytes': sum(next(t['bytes'] - 40 for t in textures if t['sha256'] == digest)
                                        for digest in groups)}


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--capture', type=Path)
    parser.add_argument('--materials', type=Path)
    parser.add_argument('--approved', required=True, type=Path)
    parser.add_argument('--runtime-only', action='store_true')
    args = parser.parse_args()
    if args.runtime_only:
        print(json.dumps(runtime_inputs(args.approved), indent=2))
    else:
        if not args.capture or not args.materials:
            parser.error('--capture and --materials are required unless --runtime-only')
        result = audit(args.capture, args.materials, args.approved)
        result['runtime_inputs'] = runtime_inputs(args.approved)
        print(json.dumps(result, indent=2))

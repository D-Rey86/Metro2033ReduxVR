"""Read-only field differences for version1/1252-byte Windows pipeline recipes."""
import argparse
import json
import struct
from pathlib import Path


def fields(data):
    if len(data) != 1252 or struct.unpack_from('<3I', data) != (0x31525043, 1, 1252):
        raise ValueError('Unsupported pipeline recipe ABI')
    result = {}

    def add(name, offset, fmt='I'):
        result[name] = struct.unpack_from('<' + fmt, data, offset)[0]

    for i, name in enumerate(('magic', 'version', 'bytes', 'slot', 'frame', 'rasterPresent',
                              'blendPresent', 'depthPresent', 'samplerPresent')):
        add(name, i * 4)
    for i, (name, kind) in enumerate((('fill', 'I'), ('cull', 'I'), ('frontCCW', 'I'),
                                     ('bias', 'i'), ('clamp', 'f'), ('slope', 'f'),
                                     ('depthClip', 'I'), ('scissor', 'I'), ('multisample', 'I'), ('aaLine', 'I'))):
        add('raster.' + name, 36 + i * 4, kind)
    add('blend.alphaCoverage', 76)
    add('blend.independent', 80)
    for target in range(8):
        for i, name in enumerate(('enabled', 'src', 'dest', 'op', 'srcAlpha', 'destAlpha', 'alphaOp')):
            add(f'blend[{target}].{name}', 84 + target * 32 + i * 4)
        add(f'blend[{target}].writeMask', 112 + target * 32, 'B')
        result[f'blend[{target}].padding'] = data[113 + target * 32:116 + target * 32].hex()
    for i, name in enumerate(('enabled', 'writeMask', 'func', 'stencilEnabled')):
        add('depth.' + name, 340 + i * 4)
    add('depth.stencilReadMask', 356, 'B')
    add('depth.stencilWriteMask', 357, 'B')
    result['depth.padding'] = data[358:360].hex()
    for face in range(2):
        for i, name in enumerate(('fail', 'depthFail', 'pass', 'func')):
            add(f'stencil[{face}].{name}', 360 + face * 16 + i * 4)
    for i in range(4):
        add(f'blendFactor[{i}]', 392 + i * 4, 'f')
    add('sampleMask', 408)
    add('stencilRef', 412)
    for sampler in range(16):
        names = ('filter', 'u', 'v', 'w', 'lodBias', 'anisotropy', 'comparison',
                 'border0', 'border1', 'border2', 'border3', 'minLOD', 'maxLOD')
        for i, name in enumerate(names):
            add(f'sampler[{sampler}].{name}', 416 + sampler * 52 + i * 4,
                'f' if i == 4 or i >= 7 else 'I')
    add('samplerMask', 1248)
    return result


def compare(a, b):
    left, right = fields(a), fields(b)
    return {key: [left[key], right[key]] for key in left if key != 'frame' and left[key] != right[key]}


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('baseline', type=Path)
    parser.add_argument('candidates', type=Path, nargs='+')
    args = parser.parse_args()
    baseline = args.baseline.read_bytes()
    print(json.dumps({str(path): compare(baseline, path.read_bytes()) for path in args.candidates}, indent=2))

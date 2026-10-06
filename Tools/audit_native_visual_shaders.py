"""Read shader capture declarations; verify the exact charger dependency set."""
import argparse
import json
import re
from pathlib import Path

EXPECTED = {
    '03065006306540D5': ([1,5,8], {}, []),
    '61DA6143D63DCAD3': ([1], {}, []),
    '93EF04911A6F1F6D': ([1], {}, []),
    'D305D102367F6D79': ([1,5], {}, []),
    '79A506AC688D896A': ([1], {}, []),
    'C60F5D5B4F618297': ([1,5], {0:'2d',1:'2d',2:'2d',3:'cube'}, [1,5]),
    '631AAC8352FD0AEE': ([1,2], {0:'2d',1:'cube'}, [2,5]),
    'AE44CA1E2081CDAE': ([2], {0:'2d',1:'cube'}, [2,6]),
    '62476B887061B62E': ([2,3,12], {0:'2d',1:'2d',2:'2d'}, [2,6,7]),
    'AAC376CA15A8A7B4': ([], {0:'2d'}, [1]),
}


def audit(folder):
    result = {}
    for shader, expected in EXPECTED.items():
        prefix = folder / f'vr_native_visual_shader_{shader}'
        assert prefix.with_suffix('.bin').read_bytes()[:4] == b'DXBC'
        text = prefix.with_suffix('.txt').read_text()
        constants = [int(x) for x in re.findall(r'^dcl_constantbuffer CB(\d+)\[', text, re.M)]
        textures = {int(slot): dimension for dimension, slot in re.findall(
            r'^dcl_resource_texture(\w+) .* t(\d+)$', text, re.M)}
        samplers = [int(x) for x in re.findall(r'^dcl_sampler s(\d+),', text, re.M)]
        assert (constants, textures, samplers) == expected, f'Unexpected bindings: {shader}'
        names = re.findall(r'^// (\w+)\s+(texture|cbuffer|sampler)\s+\S+\s+\S+\s+(\d+)\s+1$', text, re.M)
        result[shader] = {'constant_slots': constants, 'textures': textures,
                          'sampler_slots': samplers,
                          'bindings': [{'name': n, 'kind': k, 'slot': int(s)} for n,k,s in names]}
    return result


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('folder', type=Path)
    args = parser.parse_args()
    print(json.dumps(audit(args.folder), indent=2))

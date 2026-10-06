"""Read-only audit of the six charger passes in a 3Dmigoto frame log.

Prints evidence; does not load/inject the game or modify the capture. Draw
identity requires the exact index count AND shader pair, not proximity alone.
"""
import argparse
import json
import re
from pathlib import Path

EXPECTED = {
    (14544, '03065006306540d5', 'c60f5d5b4f618297'): 'body',
    (99, '61da6143d63dcad3', '631aac8352fd0aee'): 'detail-99',
    (180, '93ef04911a6f1f6d', 'ae44ca1e2081cdae'): 'detail-180-a',
    (84, 'd305d102367f6d79', '62476b887061b62e'): 'detail-84',
    (180, '61da6143d63dcad3', '631aac8352fd0aee'): 'detail-180-b',
    (180, '79a506ac688d896a', 'aac376ca15a8a7b4'): 'detail-180-c',
}


def audit(folder):
    shaders = {}
    target = None
    topology = None
    passes = []
    for line in (folder / 'log.txt').read_text(errors='replace').splitlines():
        match = re.match(r'(\d+) (.*)', line)
        if not match:
            continue
        draw, event = int(match[1]), match[2]
        shader = re.match(r'(VS|PS|HS|DS|GS)SetShader\(', event)
        if shader:
            digest = re.search(r'hash=([0-9a-f]+)', event)
            shaders[shader[1]] = digest[1] if digest else None
        if event.startswith('OMSetRenderTargets('):
            target = {
                'changed_at_draw': draw,
                'count': int(re.search(r'NumViews:(\d+)', event)[1]),
                'depth_view': re.search(r'pDepthStencilView:(0x[0-9a-fA-F]+)', event)[1],
            }
        if event.startswith('IASetPrimitiveTopology('):
            topology = int(re.search(r'Topology:(\d+)', event)[1])
        call = re.match(r'DrawIndexedInstanced\(IndexCountPerInstance:(\d+), InstanceCount:(\d+),', event)
        if not call:
            continue
        key = (int(call[1]), shaders.get('VS'), shaders.get('PS'))
        if key not in EXPECTED:
            continue
        assert int(call[2]) == 1, 'Unexpected instancing; do not apply old replay assumptions'
        vb = next(folder.glob(f'{draw:06}-vb0=*-vs={key[1]}-ps={key[2]}.txt'))
        ib = next(folder.glob(f'{draw:06}-ib=*-vs={key[1]}-ps={key[2]}.txt'))
        vb_text, ib_text = vb.read_text(), ib.read_text()
        vertex_count = int(re.search(r'^vertex count: (\d+)', vb_text, re.M)[1])
        index_count = int(re.search(r'^index count: (\d+)', ib_text, re.M)[1])
        assert index_count == key[0]
        assert re.search(r'^topology: trianglelist$', ib_text, re.M)
        assert topology == 4
        assert not shaders.get('HS') and not shaders.get('DS')
        passes.append({'pass': EXPECTED[key], 'draw': draw,
                       'indices': index_count, 'vertices': vertex_count,
                       'topology': 'trianglelist', 'shaders': dict(shaders),
                       'outputs': dict(target) if target else None})
    assert set(p['pass'] for p in passes) == set(EXPECTED.values()), 'Incomplete capture'
    return passes


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('capture', type=Path)
    args = parser.parse_args()
    print(json.dumps(audit(args.capture), indent=2))

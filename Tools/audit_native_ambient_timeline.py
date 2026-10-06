"""Read-only validation of temporary CPU lighting timelines; not GPU proof."""
import argparse
import json
import math
import struct
from pathlib import Path


def decode(words, count):
    if len(words) != count or any(type(w) is not int or not 0 <= w <= 0xffffffff for w in words):
        raise ValueError('Invalid constant words')
    values = struct.unpack('<' + 'f' * count, struct.pack('<' + 'I' * count, *words))
    if not all(math.isfinite(v) for v in values):
        raise ValueError('Nonfinite constants')
    return values


def audit(data):
    if data['schema'] != 1 or data['source'] != 'existing_cpu_snapshots' or data['expired']:
        raise ValueError('Unexpected source/schema or timeout')
    segments = data['segments']
    if len(segments) != 2 or [s['charger_out'] for s in segments] != [True, False]:
        raise ValueError('Missing/incorrect states')
    summaries = []
    for s in segments:
        entries = s['entries']
        if not s['finished'] or s['overflow'] or s['state_changed'] or not 0 < len(entries) <= 256:
            raise ValueError('Incomplete/ambiguous segment')
        runs = []
        for ordinal, e in enumerate(entries):
            if e['ordinal'] != ordinal:
                raise ValueError('Missing/out-of-order draw')
            for prefix in ('ambient', 'light'):
                if (not e[prefix + '_valid'] or e[prefix + '_frame'] != s['frame']
                        or int(e[prefix + '_buffer'], 16) == 0):
                    raise ValueError('Missing/stale CPU snapshot')
            ambient = decode(e['ambient_words'], 4)
            decode(e['light_words'], 8)
            if not runs or runs[-1]['ambient'] != ambient:
                runs.append(dict(first=ordinal, last=ordinal, vs=e['vs'], ps=e['ps'], ambient=ambient))
            else:
                runs[-1]['last'] = ordinal
        nonzero = [e['ordinal'] for e in entries if any(decode(e['light_words'], 8)[4:7])]
        summaries.append(dict(charger_out=s['charger_out'], frame=s['frame'], draws=len(entries),
                              runs=runs, nonzero_direct_light_draws=nonzero))
    native = [e for e in segments[0]['entries'] if e['vs'] == 'D305D102367F6D79'
              and e['ps'] == '62476B887061B62E' and e['indices'] == 84 and e['instances'] == 1]
    if not native:
        raise ValueError('Native glow reference missing')
    reference = native[0]['ambient_words']
    matches = [e['ordinal'] for e in segments[1]['entries'] if e['ambient_words'] == reference]
    return dict(segments=summaries, holstered_matches_native_ambient=matches,
                native_glow_nonzero_direct_light=any(any(decode(e['light_words'], 8)[4:7]) for e in native),
                limitation='CPU Map/Unmap snapshots only; no proof of untracked writes or other scenes')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('capture', type=Path)
    args = parser.parse_args()
    print(json.dumps(audit(json.loads(args.capture.read_text())), indent=2))

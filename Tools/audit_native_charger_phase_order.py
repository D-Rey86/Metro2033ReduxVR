"""Audit complete logical draw timelines; never selects a runtime render hook."""
import argparse
import json
import struct
from pathlib import Path

from audit_native_ambient_timeline import decode


def route(e):
    n = e['output_count']
    if not 0 <= n <= 8 or len(e['rtv']) != 8:
        raise ValueError('Invalid output shape')
    return (n, *e['rtv'][:n], e['depth'])


def audit(data):
    if data['schema'] != 1 or data['source'] != 'logical_binding_cpu_snapshots' or data['expired']:
        raise ValueError('Wrong schema/source or expired capture')
    segments = data['segments']
    if len(segments) != 2 or [s['charger_out'] for s in segments] != [True, False]:
        raise ValueError('Missing reference or away segment')
    native = {}
    for s in segments:
        if not s['finished'] or s['overflow'] or s['state_changed'] or not s['entries']:
            raise ValueError('Incomplete or unstable frame')
        for n, e in enumerate(s['entries']):
            if e['ordinal'] != n:
                raise ValueError('Noncontiguous draw order')
            route(e)
            decode(e['ambient_words'], 4)
            decode(e['light_words'], 8)
            slot = e['native_slot']
            if slot >= 0:
                if not s['charger_out'] or slot > 5 or slot in native:
                    raise ValueError('Unexpected/duplicate native slot')
                native[slot] = e
    if set(native) != set(range(6)):
        raise ValueError('Incomplete six-pass reference')
    reference = {slot: route(e) for slot, e in native.items()}
    result = []
    for s in segments:
        runs = []
        for e in s['entries']:
            key = route(e)
            if not runs or runs[-1]['route'] != key:
                runs.append(dict(route=key, first=e['ordinal'], last=e['ordinal'],
                                 native_slots=[], ambient_runs=[], stale_light_draws=0,
                                 first_shader=[e['vs'], e['ps']], last_shader=[e['vs'], e['ps']]))
            run = runs[-1]
            run['last'] = e['ordinal']
            run['last_shader'] = [e['vs'], e['ps']]
            if e['native_slot'] >= 0:
                run['native_slots'].append(e['native_slot'])
            fresh = (e['ambient_valid'] and e['light_valid']
                     and e['ambient_frame'] == s['frame'] and e['light_frame'] == s['frame']
                     and int(e['ambient_buffer'], 16) and int(e['light_buffer'], 16))
            run['stale_light_draws'] += int(not fresh)
            ambient = list(decode(e['ambient_words'], 4)) if fresh else None
            if not run['ambient_runs'] or run['ambient_runs'][-1]['value'] != ambient:
                run['ambient_runs'].append(dict(first=e['ordinal'], last=e['ordinal'], value=ambient))
            else:
                run['ambient_runs'][-1]['last'] = e['ordinal']
        for run in runs:
            run['matching_native_routes'] = [k for k, v in reference.items() if v == run['route']]
        result.append(dict(charger_out=s['charger_out'], frame=s['frame'], draws=len(s['entries']),
                           total_output_runs=len(runs), matching_runs=[r for r in runs if r['matching_native_routes']]))
    return dict(segments=result, native_draw_ordinals={k: e['ordinal'] for k, e in native.items()},
                limitation='Logical view pointers and existing CPU snapshots only. No subresource lifetime, GPU write completeness, nonzero-light coverage or final replay proof.')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('capture', type=Path)
    parser.add_argument('--boundary-fixtures', type=Path)
    parser.add_argument('--output', type=Path)
    args = parser.parse_args()
    data = json.loads(args.capture.read_text())
    result = audit(data)
    if args.boundary_fixtures:
        reference = {e['native_slot']: route(e) for e in data['segments'][0]['entries'] if e['native_slot'] >= 0}
        stage_routes = {reference[0]: 1, reference[1]: 2, reference[5]: 3}
        if len(stage_routes) != 3 or any(reference[s] != reference[1] for s in (2, 3, 4)):
            raise ValueError('Unexpected native route partition')
        words = []
        for s in data['segments']:
            words.append(len(s['entries']))
            words.extend(stage_routes.get(route(e), 0) for e in s['entries'])
        args.boundary_fixtures.write_bytes(struct.pack('<'+'I'*len(words), *words))
    text = json.dumps(result, indent=2)
    if args.output: args.output.write_text(text)
    print(text)

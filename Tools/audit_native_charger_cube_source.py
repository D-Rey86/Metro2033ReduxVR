"""Explain a bounded identity capture without authorizing texture reuse."""
import argparse
import json
from pathlib import Path


def audit(data):
    if data['schema'] != 1 or data['no_replay'] is not True:
        raise ValueError('Expected no-replay identity observation')
    if data['consumer_scope'] != 'DrawIndexedInstanced':
        raise ValueError('Unexpected consumer scope')
    exits = data['exits']
    if [e['phase'] for e in exits] != [1, 2, 3]:
        raise ValueError('Missing stage records')
    cube = data['learned_cube']
    c = data['transparent_consumers']
    nonzero = bool(int(cube['view'], 16) and int(cube['resource'], 16))
    sampled = bool(exits[1]['frame'] and c['frame'] == exits[1]['frame'] and c['count'] > 0)
    stable = sampled and c['changes'] == 0 and c['nulls'] == 0
    matches = nonzero and stable and c['first'] == c['last'] == cube['view']
    return dict(
        learned_view_is_cube=nonzero and cube['dimension'] in (9, 10),
        same_frame_consumers_observed=sampled,
        consumers_stable=stable,
        consumers_match_learned_cube=matches,
        body_exit_matches=nonzero and exits[0]['texture']['view'] == cube['view'],
        transparent_exit_matches=nonzero and exits[1]['texture']['view'] == cube['view'],
        limitation='Identity observations only; no texture-content lifetime, all-draw coverage, scene-transition safety or rendered waist proof.')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('capture', type=Path)
    args = parser.parse_args()
    print(json.dumps(audit(json.loads(args.capture.read_text())), indent=2))

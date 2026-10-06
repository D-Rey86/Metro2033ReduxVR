"""Validate the bounded native/phase-exit GPU readback against CPU snapshots."""
import argparse
import json
from pathlib import Path


def audit(data):
    if data['schema'] != 1 or data['purpose'] != 'native_glow_and_transparent_exit_gpu_validation':
        raise ValueError('Unexpected capture')
    samples = data['samples']
    if len(samples) != 3 or [s['kind'] for s in samples] != [0, 1, 2] or not all(s['taken'] for s in samples):
        raise ValueError('Missing native/out-exit/away-exit sample')
    if samples[0]['frame'] != samples[1]['frame'] or samples[2]['frame'] <= samples[1]['frame']:
        raise ValueError('Samples do not belong to intended frames')
    result = []
    for s in samples:
        rows = {}
        if len(s['rtv']) != 8 or len(s['textures']) != 4:
            raise ValueError('Invalid binding arrays')
        if [c['slot'] for c in s['constants']] != [3, 12]:
            raise ValueError('Missing constants')
        for c in s['constants']:
            if c['hr'] != 0 or c['first_constant'] != 0 or c['num_constants'] < 5:
                raise ValueError('Readback/range unsupported')
            if len(c['cpu']) != 20 or len(c['gpu']) != 20:
                raise ValueError('Truncated words')
            relevant = slice(16, 20) if c['slot'] == 3 else slice(0, 8)
            rows[c['slot']] = dict(
                current_cpu=bool(c['cpu_valid'] and c['cpu_frame'] == s['frame']),
                same_buffer=int(c['cpu_buffer'], 16) == int(c['gpu_buffer'], 16) != 0,
                relevant_words_match=c['cpu'][relevant] == c['gpu'][relevant],
                gpu_words=c['gpu'][relevant])
        result.append(dict(kind=s['kind'], frame=s['frame'], constants=rows,
                           same_output_as_native=(s['rtv'] == samples[0]['rtv'] and s['depth'] == samples[0]['depth'])))
    return dict(samples=result,
                out_boundary_matches_native_ambient=result[0]['constants'][3]['gpu_words'] == result[1]['constants'][3]['gpu_words'],
                out_boundary_matches_native_light=result[0]['constants'][12]['gpu_words'] == result[1]['constants'][12]['gpu_words'],
                limitation='Three sampled points only, not a guarantee for every scene or native replay readiness.')


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('capture', type=Path)
    args = p.parse_args()
    print(json.dumps(audit(json.loads(args.capture.read_text())), indent=2))

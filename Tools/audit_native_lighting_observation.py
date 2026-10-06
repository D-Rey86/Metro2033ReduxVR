"""Validate and summarize the bounded live lighting observation, read-only."""
import argparse
import json
import math
import struct
from pathlib import Path


def floats(record, slot):
    matches = [cb for cb in record['constants'] if cb['slot'] == slot]
    if len(matches) != 1:
        raise ValueError(f'Missing/duplicate constant slot {slot}')
    cb = matches[0]
    if cb['hr'] != 0 or cb['bytes'] != 4 * len(cb['words']):
        raise ValueError(f'Failed/truncated constant readback in slot {slot}')
    # Binding offsets/counts are in 16-byte constants; 4096 is the normal
    # full-buffer range reported by D3D11. Clip to actual resource byte size.
    start = cb['first'] * 4
    end = min(len(cb['words']), start + cb['count'] * 4)
    words = cb['words'][start:end]
    values = struct.unpack(f'<{len(words)}f', struct.pack(f'<{len(words)}I', *words))
    if not all(math.isfinite(v) for v in values):
        raise ValueError(f'Nonfinite constants in slot {slot}')
    return values


def audit(path):
    records = [json.loads(line) for line in path.read_text().splitlines() if line.strip()]
    if len(records) != 15:
        raise ValueError(f'Expected 15 bounded records, got {len(records)}')
    grouped = {kind: [r for r in records if r['kind'] == kind] for kind in range(5)}
    for kind, rows in grouped.items():
        if len(rows) != 3 or [r['sample'] for r in rows] != [0, 1, 2]:
            raise ValueError(f'Incomplete/out-of-order kind {kind}')
        if any(r['charger_out'] != (kind < 2) for r in rows):
            raise ValueError(f'Incorrect charger state in kind {kind}')
        if any(b['ms'] - a['ms'] < 1500 for a, b in zip(rows, rows[1:])):
            raise ValueError(f'Sampling interval violated in kind {kind}')
    if any(r.get('schema', 1) >= 2 for r in records):
        if not all(r.get('schema') == 2 for r in records):
            raise ValueError('Mixed capture schemas')
        for native_kind, away_kind in ((0, 2), (1, 3)):
            native_routes = {(r['rtv'][0], r['dsv']) for r in grouped[native_kind]}
            if any(int(depth, 16) == 0 for _, depth in native_routes):
                raise ValueError('Native phase missing depth')
            if any((r['rtv'][0], r['dsv']) not in native_routes for r in grouped[away_kind]):
                raise ValueError(f'Holstered kind {away_kind} did not match native RTV+DSV')
    summaries = []
    for r in records:
        screen, misc, light = (floats(r, slot) for slot in (2, 3, 12))
        if len(screen) < 12 or len(misc) < 20 or len(light) < 8:
            raise ValueError('Required shader fields absent')
        summaries.append({'kind': r['kind'], 'frame': r['frame'], 'ps': r['ps'],
                          'light_position_attenuation': light[:4], 'light_rgba': light[4:8],
                          'ambient': misc[16:20], 'environment_color': screen[8:12],
                          'textures': r['textures']})
    cubes = [r['textures'][3] for r in grouped[0] + grouped[4]]
    return {'records': len(records), 'successful_constant_readbacks': len(records) * 3,
            'body_and_holstered_hands_same_cube': all(
                c and c['dimension'] == 9 and c['resource'] == cubes[0]['resource'] for c in cubes),
            'native_glow_ps': sorted({r['ps'] for r in grouped[1]}),
            'holstered_matching_target_ps': sorted({r['ps'] for r in grouped[3]}),
            'native_glow_depth_views': sorted({r['dsv'] for r in grouped[1]}),
            'holstered_matching_target_depth_views': sorted({r['dsv'] for r in grouped[3]}),
            'holstered_samples_match_native_glow_depth': all(
                r['dsv'] in {n['dsv'] for n in grouped[1]} for r in grouped[3]),
            'holstered_ambient_matches_observed_native_glow': all(
                floats(r, 3)[16:20] in {floats(n, 3)[16:20] for n in grouped[1]}
                for r in grouped[3]),
            'samples': summaries}


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('capture', type=Path)
    args = parser.parse_args()
    print(json.dumps(audit(args.capture), indent=2))

"""Qualify actual shader consumers in complete saved frames, not sticky bindings.

Logical CPU identity evidence only. No content lifetime or cross-scene guarantee.
"""
import argparse
import hashlib
import json
from pathlib import Path

from audit_native_charger_phase_order import audit as validate_timeline, route
from audit_native_visual_shaders import audit as validate_shaders

SOURCES = {
    'body_cube': (0, 3, ('C60F5D5B4F618297',)),
    'reflection_cube': (1, 1, ('631AAC8352FD0AEE', 'AE44CA1E2081CDAE')),
    'projected_light': (3, 1, ('62476B887061B62E',)),
}


def audit(data):
    validate_timeline(data)
    native = {e['native_slot']: e for e in data['segments'][0]['entries'] if e['native_slot'] >= 0}
    result = []
    for segment in data['segments']:
        sources = {}
        for name, (reference_slot, texture_slot, shaders) in SOURCES.items():
            reference = native[reference_slot]
            consumers = [e for e in segment['entries']
                         if e['ps'] in shaders and route(e) == route(reference)]
            views = [e['textures'][texture_slot] for e in consumers]
            nonnull = bool(views) and all(int(v, 16) != 0 for v in views)
            stable = nonnull and len(set(views)) == 1
            record = dict(count=len(consumers), ordinals=[e['ordinal'] for e in consumers],
                          draw_types=sorted({e['type'] for e in consumers}),
                          unique_views=sorted(set(views)), nonnull=nonnull, stable=stable,
                          matches_native_reference=stable and views[0] == reference['textures'][texture_slot])
            if name == 'projected_light':
                fresh = bool(consumers) and all(e['ambient_valid'] and e['light_valid']
                    and e['ambient_frame'] == segment['frame'] and e['light_frame'] == segment['frame']
                    and int(e['ambient_buffer'], 16) and int(e['light_buffer'], 16) for e in consumers)
                signatures = {(e['ambient_buffer'], e['light_buffer'],
                               tuple(e['ambient_words']), tuple(e['light_words'])) for e in consumers}
                record['constants_fresh'] = fresh
                record['constants_consistent_between_consumers'] = bool(consumers) and len(signatures) == 1
                record['nonzero_direct_rgb_observed'] = any(
                    any((word & 0x7fffffff) != 0 for word in e['light_words'][4:7]) for e in consumers)
            sources[name] = record
        result.append(dict(frame=segment['frame'], charger_out=segment['charger_out'], sources=sources))
    return dict(segments=result, limitation='Complete logical draw records, shader and route identities only. '
                'No actual GPU content freshness, nonzero-light generalization, scene-transition or replay approval.')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('capture', type=Path)
    parser.add_argument('--shaders', type=Path, required=True)
    parser.add_argument('--output', type=Path, required=True)
    args = parser.parse_args()
    validate_shaders(args.shaders)
    raw = args.capture.read_bytes()
    report = audit(json.loads(raw))
    report['capture_sha256'] = hashlib.sha256(raw).hexdigest()
    report['shader_dependencies_validated'] = True
    with args.output.open('x', encoding='utf-8') as output:
        json.dump(report, output, indent=2)
    print(json.dumps(report, indent=2))

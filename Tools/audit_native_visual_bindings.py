"""Read-only relationship audit of the bounded native charger binding capture.

Addresses are compared within this run only; never emitted as runtime rules.
Descriptor/pointer identity does not establish contents or update freshness.
"""
import argparse
import json
from pathlib import Path


def audit(records):
    assert len(records) == 9, 'Need six native and three away records'
    native = {r['pass']: r for r in records if r['pass'] >= 0}
    away = [r for r in records if r['pass'] == -1]
    assert set(native) == set(range(6)) and len(away) == 3
    assert all(len(r['outputs']) == 8 and len(r['pixel_textures']) == 4
               and len(r['pixel_constants']) == 14 for r in records)
    body = native[0]
    body_outputs = [v for v in body['outputs'] if v]
    assert len(body_outputs) == 3
    color = native[1]['outputs'][0]
    for slot in (1, 2, 3, 4):
        assert [v for v in native[slot]['outputs'] if v] == [color]
    assert color['resource'] not in {v['resource'] for v in body_outputs}
    assert [v for v in native[5]['outputs'] if v] == [body_outputs[1]], 'Final pass is not color'
    cube = body['pixel_textures'][3]
    assert cube['view_dimension'] == 9
    assert cube['resource']['array'] == 6 and cube['resource']['misc'] & 4
    for slot in (1, 2, 4):
        assert native[slot]['pixel_textures'][1]['resource']['resource'] == cube['resource']['resource']
    depth = native[3]['pixel_textures'][2]
    assert depth['resource']['resource'] == body['depth']['resource']
    assert depth['view_dimension'] == 5, 'Stereo depth array view expected in this capture'
    assert native[3]['depth']['view'] != body['depth']['view']
    assert native[3]['depth']['resource'] == body['depth']['resource']
    assert all(r['outputs'] == body['outputs'] for r in away)
    # Same CB object does NOT mean same light values or eye-space transform.
    stable_slots = [slot for slot in range(14) if len({r['pixel_constants'][slot]['buffer'] for r in records}) == 1]
    return {'native_pass_order': [r['pass'] for r in records if r['pass'] >= 0],
            'body_output_formats': [v['format'] for v in body_outputs],
            'transparent_output_format': color['format'],
            'final_pass_targets_body_output_slot': 1,
            'cube_faces': cube['resource']['array'], 'cube_mips': cube['resource']['mips'],
            'depth_shared_resource_distinct_views': True,
            'away_output_identity_matches_body': True,
            'away_t3_is_not_captured_cube': all(r['pixel_textures'][3]['resource']['resource'] != cube['resource']['resource'] for r in away),
            'stable_cb_identity_slots_NOT_freshness_proof': stable_slots,
            'first_body_texture_sizes': [(t['resource']['width'], t['resource']['height']) for t in body['pixel_textures']],
            'limits': 'No pixel data, full view slice descriptors, CB values, resource-update history, or streaming readiness.'}


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('capture', type=Path)
    args = parser.parse_args()
    print(json.dumps(audit([json.loads(line) for line in args.capture.read_text().splitlines()]), indent=2))

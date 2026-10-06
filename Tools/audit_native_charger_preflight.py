"""Report integration readiness, without mistaking no-draw preflight for visuals."""
import argparse
import json
from pathlib import Path


def audit(d):
    if d['schema'] != 1 or d['no_replay'] is not True:
        raise ValueError('Unexpected preflight report')
    checks = dict(all_six_acquired=d['acquired'] == 63, routes=d['routes'] is True,
                  assembly=d['assembly'] is True, all_boundaries_seen=d['attempted'] == 14,
                  all_passes_validate=d['valid'] == 14 and d['pass_masks'] == [1, 30, 32],
                  current_camera=d['camera'] == 14,
                  transparent_screen_buffer=bool(d['screen_identity'] & 4),
                  body_and_transparent_cube_binding=(d['cube_current_binding'] & 6) == 6,
                  same_view_generation=d['generation'] != 0 and d['generation'] == d['current_generation'])
    return dict(checks=checks, structural_preflight_passed=all(checks.values()),
                limitation='No replay occurred. Identity instance is only a validation placeholder. Projected-light/material freshness, placement, actual stereo visuals and nonzero light handling are not certified.')


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('report', type=Path)
    args = p.parse_args()
    print(json.dumps(audit(json.loads(args.report.read_text())), indent=2))

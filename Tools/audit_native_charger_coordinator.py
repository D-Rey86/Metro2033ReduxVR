"""Validate a bounded coordinator receipt; never certify headset appearance."""
import argparse
import json
from pathlib import Path


def audit(data, rendered=False):
    if data.get('schema') != 2 or data.get('no_replay') is not (not rendered):
        raise ValueError('Wrong receipt schema/mode')
    if (data['acquired'], data['ready'], data['attempted'], data['valid']) != (63, True, 14, 14):
        raise ValueError('Incomplete acquisition, readiness or phase validation')
    if data['pass_masks'] != [1, 30, 32]:
        raise ValueError('Missing pass')
    if not data['generation'] or data['generation'] != data['current_generation']:
        raise ValueError('Generation changed')
    count = data['complete_frames']
    if count <= 0 or data['failed_phases'] != 0 or not data['last_complete_frame']:
        raise ValueError('No complete ordered frame or a phase failed')
    draws = data['draws']
    if len(draws) != 3:
        raise ValueError('Wrong phase count')
    if rendered:
        # Snapshot may occur partway through the following frame. Require at
        # least every complete frame's BOTH-eye draws, never a mask alone.
        if any(n < factor * count or n % factor for n, factor in zip(draws, (2, 8, 2))):
            raise ValueError('Insufficient or incomplete stereo draws')
    elif draws != [0, 0, 0]:
        raise ValueError('Preflight unexpectedly drew')
    return dict(complete_frames=count, draws=draws, rendered=rendered,
                limitation='Bounded runtime coordinator/state evidence only. '
                'No visible waist pixels, motion, nonzero-light, performance or headset acceptance.')


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('receipt', type=Path)
    p.add_argument('--rendered', action='store_true')
    args = p.parse_args()
    print(json.dumps(audit(json.loads(args.receipt.read_text()), args.rendered), indent=2))

"""Compare native needle to native housing, cancelling their common pose."""
import argparse
import json
import struct
from pathlib import Path
import numpy as np


def matrix(words):
    if len(words) != 12:
        raise ValueError('Truncated bone matrix')
    values = struct.unpack('<12f', struct.pack('<12I', *words))
    if not np.isfinite(values).all():
        raise ValueError('Nonfinite bone matrix')
    result = np.eye(4)
    result[:3] = np.array(values).reshape(3,4)
    if abs(np.linalg.det(result[:3,:3])) < 1e-8:
        raise ValueError('Singular bone transform')
    return result


def audit(data):
    if (data['schema'], data['source'], data['needle_offset'], data['root_offset']) != (
            1, 'pre_patch_cpu_bone_palette', 12, 36):
        raise ValueError('Unsupported observation source')
    samples = data['samples']
    if not 2 <= len(samples) <= 320:
        raise ValueError('Insufficient or unbounded samples')
    rows, rejected = [], 0
    previous = -1
    for s in samples:
        if s['ms'] <= previous:
            raise ValueError('Non-increasing time')
        previous = s['ms']
        if not s['valid'] or s['frame'] != s['source_frame'] or int(s['buffer'],16) == 0:
            rejected += 1
            continue
        root, needle = matrix(s['root_words']), matrix(s['needle_words'])
        relative = np.linalg.solve(root, needle)
        # Measure the transformation itself; no inferred charge percentage.
        trigger = s.get('trigger_down')
        if trigger is not None and not isinstance(trigger, bool):
            raise ValueError('Invalid trigger state')
        rows.append({'ms':s['ms'], 'relative':relative[:3].tolist(), 'trigger_down':trigger})
    if len(rows) < 2:
        raise ValueError('Insufficient fresh samples')
    reference = np.array(rows[0]['relative'])
    deltas = [float(np.max(np.abs(np.array(r['relative'])-reference))) for r in rows]
    return dict(valid_samples=len(rows), rejected_samples=rejected, duration_ms=rows[-1]['ms']-rows[0]['ms'],
                max_relative_matrix_change=max(deltas), samples=rows,
                limitation='Motion is not a calibrated charge percentage; correlate with visible native gauge and pumping')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('capture', type=Path)
    args = parser.parse_args()
    print(json.dumps(audit(json.loads(args.capture.read_text())), indent=2))

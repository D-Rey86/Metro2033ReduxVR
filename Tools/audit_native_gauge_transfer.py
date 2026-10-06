"""Offline native needle transfer validation; never edits game assets or code.

The native and approved mesh retain identical packed bone-local vertices.
Only the common housing transform changes: approvedRoot * inverse(liveRoot)
* liveNeedle. This is not a charge-percentage reconstruction or an animation
driver for a holstered native object whose skeleton is no longer updated.
"""
import argparse
import json
import struct
from pathlib import Path
import numpy as np
from audit_native_gauge_motion import audit, matrix


def transfer(palette, root, needle):
    palette = np.asarray(palette)
    if palette.ndim != 2 or palette.shape[1] != 4 or len(palette) < 40:
        raise ValueError('Truncated palette')
    if not np.isfinite(palette).all():
        raise ValueError('Nonfinite palette')
    if abs(np.linalg.det(root[:3, :3])) < 1e-8:
        raise ValueError('Singular root')
    canonical = np.eye(4)
    canonical[:3] = palette[37:40]
    relative = np.linalg.solve(root, needle)
    if not np.isfinite(relative).all():
        raise ValueError('Nonfinite relative pose')
    result = palette.copy()
    result[13:16] = (canonical @ relative)[:3]
    return result


def run(capture, asset, cpp_fixtures=None):
    data = json.loads(capture.read_text())
    observed = audit(data)
    palette = np.frombuffer((asset / 'cb8.bin').read_bytes(), dtype='<f4').reshape(-1, 4)
    raw = (asset / 'vertices.bin').read_bytes()
    if len(raw) % 32:
        raise ValueError('Truncated packed vertices')
    vertices = [struct.unpack('<4h4B4B4B4B4B2h', raw[i:i+32]) for i in range(0, len(raw), 32)]
    needle_ids = [i for i, v in enumerate(vertices) if v[18] == 12 and v[20:24] == (0, 0, 255, 0)]
    if len(needle_ids) != 31:
        raise ValueError('Approved native needle identity mismatch')
    positions = np.array([[*(np.array(vertices[i][:3]) * (3/8192)), 1] for i in needle_ids])
    canonical = np.eye(4); canonical[:3] = palette[37:40]
    untouched = np.ones(len(palette), dtype=bool); untouched[13:16] = False
    worst = 0.0
    groups = []
    fixtures = []
    for sample, measured in zip([s for s in data['samples'] if s['valid']
                                and s['frame'] == s['source_frame'] and int(s['buffer'], 16)],
                               observed['samples']):
        root, needle = matrix(sample['root_words']), matrix(sample['needle_words'])
        result = transfer(palette, root, needle)
        fixtures.append(np.concatenate((canonical[:3].ravel(), root[:3].ravel(),
                                        needle[:3].ravel(), result[13:16].ravel())).astype('<f4').tobytes())
        assert result[untouched].tobytes() == palette[untouched].tobytes()
        reconstructed = result[13:16] @ positions.T
        native_in_approved_housing = (canonical @ np.linalg.solve(root, needle) @ positions.T)[:3]
        worst = max(worst, float(np.max(np.abs(reconstructed-native_in_approved_housing))))
        if not groups or groups[-1]['trigger_down'] != measured['trigger_down']:
            groups.append(dict(trigger_down=measured['trigger_down'], start_ms=measured['ms'],
                               end_ms=measured['ms'], first=measured['relative'], last=measured['relative']))
        groups[-1]['end_ms'] = measured['ms']; groups[-1]['last'] = measured['relative']
    if cpp_fixtures:
        cpp_fixtures.write_bytes(struct.pack('<I',len(fixtures))+b''.join(fixtures))
    return dict(valid_samples=observed['valid_samples'], rejected_samples=observed['rejected_samples'],
                duration_ms=observed['duration_ms'], native_needle_vertices=len(needle_ids),
                max_vertex_transfer_roundoff=worst, nonneedle_palette_bytes_unchanged=True,
                input_intervals=groups, limitation='Offline only; no runtime renderer or holstered charge source established.')


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('capture', type=Path); p.add_argument('asset', type=Path)
    p.add_argument('--output', type=Path)
    p.add_argument('--cpp-fixtures', type=Path)
    args = p.parse_args()
    result = run(args.capture, args.asset, args.cpp_fixtures)
    if args.output:
        args.output.write_text(json.dumps(result, indent=2))
    print(json.dumps({k:v for k,v in result.items() if k != 'input_intervals'}, indent=2))

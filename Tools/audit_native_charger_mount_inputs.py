"""Check measured mount and live camera composition; no renderer deployment."""
import argparse
import json
from pathlib import Path
import numpy as np
from audit_native_charger_mount import measure


def affine(values):
    result = np.eye(4)
    result[:3] = np.asarray(values, dtype=float).reshape(3, 4)
    if not np.isfinite(result).all(): raise ValueError('Nonfinite affine')
    return result


def audit(data):
    if data['schema'] != 2 or data['no_replay'] is not True or not data['generation']:
        raise ValueError('Wrong capture contract')
    if data['generation'] != data['current_generation']:
        raise ValueError('Generation changed')
    if [p['phase'] for p in data['phases']] != [1, 2]: raise ValueError('Missing phases')
    measured, _, _, geometry = measure()
    # Remove the existing grab translation from the measured body mount. The
    # live VRPose helper already includes that anchor (and any current pull).
    anchor = np.eye(4);anchor[:3, 3] = [.05, -.66, .18]
    anchor_from_capture = np.linalg.inv(anchor) @ measured
    output = []
    fixtures = []
    for phase in data['phases']:
        if not phase['valid'] or phase['frame'] != phase['camera_frame'] or phase['grabbed']:
            raise ValueError('Unqualified camera/mount sample')
        mount = affine(phase['mount'])
        np.testing.assert_allclose(mount[:3, :3].T @ mount[:3, :3], np.eye(3), atol=2e-5)
        corrections = [affine(e['correction']) for e in phase['eyes']]
        if len(corrections) != 2: raise ValueError('Need both eyes')
        for correction in corrections:
            np.testing.assert_allclose(correction[:3, :3].T @ correction[:3, :3], np.eye(3), atol=2e-5)
        desired = mount @ anchor_from_capture
        offsets = [np.asarray(e['eye_offset'], dtype=float).reshape(3) for e in phase['eyes']]
        if not all(np.isfinite(offset).all() for offset in offsets): raise ValueError('Nonfinite eye offset')
        first_eye = np.eye(4);first_eye[:3, 3] = -offsets[0]
        # Mirrors the known-good weapon path: ONE first-eye inverse, not a
        # separately cancelled instance for each eye (which destroys stereo).
        # The waist helper is HEAD-centered. The working weapon's desired pose
        # already subtracts its first-eye offset; reproduce that missing step.
        parent = np.linalg.inv(corrections[0]) @ first_eye @ desired
        errors = []
        for eye, correction in zip(phase['eyes'], corrections):
            projection = np.asarray(eye['projection']).reshape(4, 4)
            camera = np.asarray(eye['camera_projection']).reshape(4, 4)
            if not np.isfinite(projection).all() or not np.isfinite(camera).all():
                raise ValueError('Nonfinite projection')
            error = float(np.max(np.abs(camera - projection @ correction)))
            np.testing.assert_allclose(camera, projection @ correction, atol=2e-5, rtol=2e-5)
            errors.append(error)
            np.testing.assert_allclose(camera @ parent,
                projection @ correction @ np.linalg.inv(corrections[0]) @ first_eye @ desired,
                atol=3e-5, rtol=3e-5)
            fixtures.append(np.concatenate((parent[:3].ravel(), camera.ravel())))
        relative = corrections[1] @ np.linalg.inv(corrections[0])
        np.testing.assert_allclose(relative[:3, :3], np.eye(3), atol=2e-5)
        np.testing.assert_allclose(relative[:3, 3], offsets[0]-offsets[1], atol=2e-5)
        # Independent center check: each eye must see the HEAD-centered target
        # shifted by that eye's negative offset, not a first-eye-centered target.
        for eye, correction, offset in zip(phase['eyes'], corrections, offsets):
            eye_view = np.eye(4);eye_view[:3, 3] = -offset
            np.testing.assert_allclose(correction @ parent, eye_view @ desired, atol=3e-5, rtol=3e-5)
        if np.linalg.norm(relative[:3, 3]) < 1e-5: raise ValueError('No stereo baseline observed')
        output.append(dict(phase=phase['phase'], frame=phase['frame'],
                           camera_composition_max_errors=errors,
                           relative_eye=relative.tolist(), shared_instance_parent=parent[:3].tolist()))
    return dict(phases=output, anchor_definition=geometry['anchor_definition'],
                limitation='Measured stationary synthetic headset and existing unit-scale mesh mount only. '
                'No waist draw, motion, scale-setting, lighting or headset acceptance.'), fixtures


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('capture', type=Path)
    p.add_argument('--output', type=Path, required=True)
    p.add_argument('--fixtures', type=Path, required=True)
    args = p.parse_args()
    result, fixtures = audit(json.loads(args.capture.read_text()))
    with args.fixtures.open('xb') as f: f.write(np.asarray(fixtures, dtype='<f4').tobytes())
    with args.output.open('x') as f: json.dump(result, f, indent=2)
    print(json.dumps(result, indent=2))

"""Reproduce the fixed right syringe grip from the accepted left grip.

Requires a private decoded native rig report. Reads only; no game or asset edits.
This verifies anatomical correspondence and constants, not headset comfort.
"""
import argparse
import json
from pathlib import Path
import re

import numpy as np
from prepare_native_hand_articulation import local_matrix


def audit(report_path):
    root = Path(__file__).resolve().parents[1]
    source = (root / "ThirdParty/3Dmigoto/DirectX11/HackerContext.cpp").read_text()
    source = source.replace('#include "PreferredLeftHandPoseRows.inl"',
        (root / "ThirdParty/3Dmigoto/DirectX11/PreferredLeftHandPoseRows.inl").read_text())
    bases = list(map(int, re.findall(r"\d+", re.search(r"gameplayLeftBones\[\] = \{(.*?)\};", source, re.S)[1])))
    numbers = re.findall(r"([-+]?\d*\.\d+(?:e[-+]?\d+)?)f", re.search(
        r"kEmbeddedPreferredLeftBoneRows\[.*?= \{(.*?)\n\t\};", source, re.S)[1])
    palette = dict(zip(bases, np.array(numbers, dtype=float).reshape(-1, 3, 4)))
    left_skin = np.eye(4)
    left_skin[:3] = palette[51]
    geometry = (root / "ThirdParty/3Dmigoto/DirectX11/HealingGeometry.h").read_text()
    body = re.search(r"inline const float\* ModelFromGrip\(\).*?static const float m\[12\]=\{(.*?)\};", geometry, re.S)[1]
    clearance = float(re.search(r"constexpr float clearance=([.\d]+)f;", geometry)[1])
    # Only the known arithmetic literal grammar, never eval source text.
    values = []
    for expression in body.split(','):
        terms = expression.strip().split('*clearance')
        literals = re.findall(r"[+-]?(?:\d*\.\d+|\d+)f", terms[0])
        values.append(float(literals[0][:-1]) + (float(literals[1][:-1])*clearance if len(terms) == 2 else 0))
    left_grip = np.eye(4)
    left_grip[:3] = np.array(values).reshape(3, 4)
    reflection = np.diag([-1., 1., 1., 1.])
    expected = reflection @ np.linalg.inv(left_skin) @ left_grip @ reflection
    header = (root / "ThirdParty/3Dmigoto/DirectX11/HealingRightGrip.h").read_text()
    literals = re.search(r"static const float m\[12\]=\{(.*?)\};", header, re.S)[1]
    actual = np.array([float(v.rstrip('f')) for v in literals.split(',')]).reshape(3, 4)
    error = float(np.max(abs(actual-expected[:3])))
    assert error < 1e-7, error
    assert abs(np.linalg.det(actual[:, :3])-1) < 1e-6
    assert np.max(abs(actual[:, :3].T @ actual[:, :3]-np.eye(3))) < 1e-6
    report = json.loads(report_path.read_text())
    names = {bone['name']: bone for bone in report['skeleton']['bones']}
    world = {}

    def pose(name):
        if not name:
            return np.eye(4)
        if name not in world:
            world[name] = pose(names[name]['parent']) @ local_matrix(names[name])
        return world[name]

    errors = []
    for name in names:
        if name.startswith('bip01_l_') and ('finger' in name or name.endswith('hand')):
            right = name.replace('_l_', '_r_')
            errors.append(float(np.linalg.norm(pose(right)[:3, 3]-pose(name)[:3, 3]*[-1, 1, 1])))
    assert len(errors) == 16 and max(errors) < 3e-6
    # Returning the right attachment through both reflections reconstructs the
    # accepted left grip, including its user-accepted clearance and needle axis.
    right = np.eye(4)
    right[:3] = actual
    roundtrip = left_skin @ reflection @ right @ reflection
    assert np.max(abs(roundtrip-left_grip)) < 1e-7
    return dict(right_bind_grip=actual.tolist(), source_report=str(report_path),
                max_constant_error=error, named_anatomical_pairs=len(errors),
                max_mirrored_joint_error_metres=max(errors),
                determinant=float(np.linalg.det(actual[:, :3])),
                scope="Offline anatomical correspondence; physical fit is not established")


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--rig-report', required=True, type=Path)
    args = parser.parse_args()
    print(json.dumps(audit(args.rig_report), indent=2))

"""Check the anatomical frame against independent native finger landmarks.

Input rigs/component measurements and the output receipt are private artifacts.
This checks chart semantics and geometry, not physical headset acceptance.
"""
import argparse
import hashlib
import json
from pathlib import Path
import re

import numpy as np


def affine(rows):
    result = np.eye(4)
    result[:3] = np.asarray(rows).reshape(3, 4)
    return result


def unit(vector):
    return vector / np.linalg.norm(vector)


def angle(first, second):
    return float(np.degrees(np.arccos(np.clip(unit(first) @ unit(second), -1, 1))))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--rigs", type=Path, required=True)
    parser.add_argument("--components", type=Path, required=True)
    parser.add_argument("--out", type=Path, required=True)
    args = parser.parse_args()
    assert not args.out.exists(), "Preserve earlier receipts"
    repo = Path(__file__).resolve().parents[1]
    source = repo / "ThirdParty/3Dmigoto/DirectX11/ControllerHandMount.h"
    block = source.read_text().split("frames[2][12] = {", 1)[1].split("};", 1)[0]
    number = r"[-+]?(?:\d*\.\d+|\d+\.?)(?:[eE][-+]?\d+)?"
    values = [float(v) for v in re.findall(number + r"(?=f)", block)]
    assert len(values) == 24
    mounts = [affine(values[:12]), affine(values[12:])]
    results = []
    for hand, mount in zip(("left", "right"), mounts):
        path = args.rigs / hand / "rig.json"
        rig = json.loads(path.read_text())
        positions = {}
        for joint in rig["joints"]:
            positions[joint["name"]] = np.linalg.inv(affine(joint["inverse_bind_global"]))[:3, 3]
        stem = "bip01_" + hand[0] + "_finger"
        # Four metacarpal bases independently establish the longitudinal and
        # lateral hand directions; these do not come from the mount under test.
        wrist = affine(rig["bind_palm"])[:3, 3]
        forward = unit(np.mean([positions[stem + str(d)] for d in range(1, 5)], axis=0) - wrist)
        thumb_side = unit(positions[stem + "1"] - positions[stem + "4"])
        palm_normal = unit(np.cross(forward, thumb_side))
        if hand == "left":
            palm_normal = -palm_normal
        inverse = np.linalg.inv(mount)[:3, :3]
        errors = {
            "forwardDegrees": angle(inverse @ forward, [0, 0, -1]),
            "thumbSideDegrees": angle(inverse @ thumb_side, [0, 1, 0]),
            "palmNormalDegrees": angle(inverse @ palm_normal, [1 if hand == "left" else -1, 0, 0]),
        }
        assert max(errors.values()) < 15, (hand, errors)
        results.append({"hand": hand, **errors, "rigSha256": hashlib.sha256(path.read_bytes()).hexdigest()})

    # Negative control: pairing this same anatomy with HandGrip must disagree
    # with the driver's independently measured hand-model chart on Touch/Index.
    # Controller/world orientation cancels; no controller-specific tune is used.
    components = json.loads(args.components.read_text())
    controls = []
    for model in components["models"]:
        if model["name"] not in ("oculus_quest_plus_controller_left", "oculus_quest_plus_controller_right",
                                  "valve_controller_knu_1_0_left", "valve_controller_knu_1_0_right"):
            continue
        charts = {c["name"]: affine(c["local"]) for c in model["components"] if c["valid"]}
        if not {"handgrip", "openxr_handmodel"}.issubset(charts):
            continue
        relative = np.linalg.inv(charts["openxr_handmodel"]) @ charts["handgrip"]
        mismatch = angle(relative[:3, :3] @ np.array([0, 0, -1]), [0, 0, -1])
        assert mismatch > 30, (model["name"], mismatch)
        controls.append({"model": model["name"], "wrongGripForwardDegrees": mismatch})
    assert len(controls) >= 4
    args.out.write_text(json.dumps({"anatomicalLandmarks": results, "negativeControls": controls,
                                   "mountSourceSha256": hashlib.sha256(source.read_bytes()).hexdigest(),
                                   "limits": "Independent geometry/chart check; not physical headset acceptance."}, indent=2))
    print(json.dumps({"passed": True, "landmarks": results, "negativeControls": controls}, indent=2))


if __name__ == "__main__":
    main()

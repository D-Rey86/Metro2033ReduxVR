"""Compare shipping defaults to the exact files used by the accepted installation."""
from pathlib import Path
import re
import struct

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "ThirdParty/3Dmigoto/DirectX11"
FIXTURES = ROOT / "Tools/fixtures"


def floats(text):
    return [float(x) for x in re.findall(r"[-+]?(?:\d+\.\d*|\.\d+|\d+)(?:e[-+]?\d+)?", text, re.I)]


def exact(actual, expected):
    assert len(actual) == len(expected), (len(actual), len(expected))
    assert struct.pack(f"<{len(actual)}f", *actual) == struct.pack(f"<{len(expected)}f", *expected)


def approved_rows(name, header, count, width):
    lines = (FIXTURES / name).read_text().splitlines()
    assert lines[0] == header and len(lines) == count + 1
    result = []
    for i, line in enumerate(lines[1:]):
        row = floats(line)
        assert row[0] == i and len(row) == width + 1
        result.extend(row[1:])
    return result


layout = (SOURCE / "EquipmentLayout.h").read_text()
table = layout.split("static const float defaults[Count][12]={", 1)[1].split("};", 1)[0]
saved = (FIXTURES / "approved_vr_equipment_layout_2026-10-21.txt").read_text().splitlines()
assert saved[0] == "METRO_BODY_LAYOUT 3" and len(saved) == 10
rows = [floats(line) for line in saved[1:]]
assert all(len(row) == 27 and row[0] == i for i, row in enumerate(rows))
exact(floats(table)[:108], [v for row in rows for v in row[1:13]])
# The independent C++ layout test also checks target/segment/local arm matrices.
legacy_position = (SOURCE / "VRPose.cpp").read_text()
position = legacy_position.split("static float sLeftHandAdjust[3] = {", 1)[1].split("};", 1)[0]
rotation = legacy_position.split("static float sLeftHandRotationAdjust[3] = {", 1)[1].split("};", 1)[0]
exact(floats(position) + floats(rotation), floats((FIXTURES / "approved_vr_left_hand_offset_2026-10-21.txt").read_text()))
fit = (SOURCE / "HandArmFit.h").read_text().split("inline Offset Default()", 1)[1].split("}", 1)[0]
exact(floats(fit), floats((FIXTURES / "approved_vr_ik_shoulder_fit_2026-10-21.txt").read_text().splitlines()[1]))
# The accepted manual-reload release appended AmmoPouch after MeleeKnife
# (6d3bf0a). Keep the older fixture exact and check both appended defaults.
assert len(floats(table)) == 132
exact(floats(table)[108:], [1,0,0,.28,0,1,0,-.70,0,0,1,.04,
                          1,0,0,-.16,0,1,0,-.55,0,0,1,.17])
grab = (SOURCE / "EquipmentGrabGeometry.h").read_text()
table = grab.split("Settings() : scale", 1)[1].split("{}", 1)[0]
exact(floats(table), approved_rows("approved_vr_equipment_grab_sizes.txt", "METRO_GRAB_SIZES 1", 5, 3) + [1.0] * 18)
pose = (SOURCE / "VRPose.cpp").read_text()
position = pose.split("sVariantChargerRightPosition[2][3] = {", 1)[1].split("};", 1)[0]
rotation = pose.split("sVariantChargerRightRotation[2][3] = {", 1)[1].split("};", 1)[0]
exact(floats(position)[3:] + floats(rotation)[3:],
      floats((FIXTURES / "approved_vr_charger_right_hand_late_offset.txt").read_text()))
for name in ("kChargerCalibrationEnabled", "kChargerRightHandCalibrationEnabled",
             "kWeaponCalibrationEnabled", "kPrologueLighterCalibrationEnabled",
             "kNonWeaponCalibrationEnabled"):
    assert f"static const bool {name} = false;" in pose, name
print("PASS: 132 body placement, shoulder/legacy hand fit, 33 grab size and 6 late charger-hand floats match accepted defaults exactly; temporary setup chords locked")

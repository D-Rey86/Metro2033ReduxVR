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
saved = (FIXTURES / "approved_vr_equipment_layout_2026-12-05.txt").read_text().splitlines()
assert saved[0] == "METRO_BODY_LAYOUT 7" and len(saved) == 13
rows = [floats(line) for line in saved[1:]]
assert all(len(row) == 39 and row[0] == i for i, row in enumerate(rows))
# The 2026-12-07 saved layout superseded only the chest filter mount.
rows[2][1:13] = [
    0.876204133, 0.419760376, -0.236782253, -0.18628113,
    -0.429922462, 0.902814627, 0.00957620144, -0.340395808,
    0.217789724, 0.0934081003, 0.971514463, 0.0130661093,
]
exact(floats(table), [v for row in rows for v in row[1:13]])
# The independent C++ layout test also checks target/segment/local arm matrices.
pose = (SOURCE / "VRPose.cpp").read_text(encoding="utf-8")
position = pose.split("static float sLeftHandAdjust[3] = {", 1)[1].split("};", 1)[0]
rotation = pose.split("static float sLeftHandRotationAdjust[3] = {", 1)[1].split("};", 1)[0]
exact(floats(position) + floats(rotation), floats((FIXTURES / "approved_vr_left_hand_offset_2026-10-21.txt").read_text()))
fit = (SOURCE / "HandArmFit.h").read_text().split("inline Offset Default()", 1)[1].split("}", 1)[0]
exact(floats(fit), floats((FIXTURES / "approved_vr_ik_shoulder_fit_2026-10-21.txt").read_text().splitlines()[1]))
grab = (SOURCE / "EquipmentGrabGeometry.h").read_text()
table = grab.split("Settings() : scale", 1)[1].split("{}", 1)[0]
exact(floats(table), approved_rows("approved_vr_equipment_grab_sizes.txt", "METRO_GRAB_SIZES 1", 5, 3) + [1.0] * 18)
position = pose.split("sVariantChargerRightPosition[2][3] = {", 1)[1].split("};", 1)[0]
rotation = pose.split("sVariantChargerRightRotation[2][3] = {", 1)[1].split("};", 1)[0]
exact(floats(position)[3:] + floats(rotation)[3:],
      floats((FIXTURES / "approved_vr_charger_right_hand_late_offset.txt").read_text()))
for name in ("kChargerCalibrationEnabled", "kChargerRightHandCalibrationEnabled",
             "kWeaponCalibrationEnabled", "kPrologueLighterCalibrationEnabled",
             "kNonWeaponCalibrationEnabled"):
    assert f"static const bool {name} = false;" in pose, name
print("PASS: 144 body placement, shoulder/legacy hand fit, 33 grab size and 6 late charger-hand floats match accepted defaults exactly; temporary setup chords locked")

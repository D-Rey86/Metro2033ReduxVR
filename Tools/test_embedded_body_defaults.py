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
exact(floats(table)[:108], approved_rows("approved_vr_equipment_layout_2026-10-09.txt", "METRO_BODY_LAYOUT 2", 9, 12))
assert len(floats(table)) == 120
grab = (SOURCE / "EquipmentGrabGeometry.h").read_text()
table = grab.split("Settings() : scale", 1)[1].split("{}", 1)[0]
exact(floats(table), approved_rows("approved_vr_equipment_grab_sizes.txt", "METRO_GRAB_SIZES 1", 5, 3) + [1.0] * 15)
pose = (SOURCE / "VRPose.cpp").read_text()
position = pose.split("sVariantChargerRightPosition[2][3] = {", 1)[1].split("};", 1)[0]
rotation = pose.split("sVariantChargerRightRotation[2][3] = {", 1)[1].split("};", 1)[0]
exact(floats(position)[3:] + floats(rotation)[3:],
      floats((FIXTURES / "approved_vr_charger_right_hand_late_offset.txt").read_text()))
for name in ("kChargerCalibrationEnabled", "kChargerRightHandCalibrationEnabled",
             "kWeaponCalibrationEnabled", "kPrologueLighterCalibrationEnabled",
             "kNonWeaponCalibrationEnabled"):
    assert f"static const bool {name} = false;" in pose, name
print("PASS: 108 body placement, 27 grab size and 6 late charger-hand floats match accepted defaults exactly; temporary setup chords locked")

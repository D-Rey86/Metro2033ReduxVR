"""Check the built equipment candidate's release/development boundary, not gameplay."""
import argparse
from pathlib import Path


def audit(path):
    data = path.read_bytes()
    forbidden = (
        "vm_vs_%016llX.txt",
        "trace frame=%u tid=%lu step=%s",
        "trace armed: %s",
        "metro-harness-v1",
        "SHOULDER CALIBRATION",
        "vr_ik_shoulder_fit.txt",
        "METRO_IK_SHOULDER_FIT",
        "VisualGestures/healing-trace.bin",
        "VisualGestures/healing-crash-%lu.bin",
        "charger_cancel_events.tsv",
        "measure_charger_handle_contact.txt",
        "test_charger_controller_attachment.txt",
        "test_native_charger_cold.txt",
        "test_native_charger_lifecycle.txt",
        "test_equipment_depth.txt",
        "test_repaired_native_charger.txt",
        "native_charger_cold_init.json",
        "native_charger_held_handoff.json",
        "native_charger_coordinator.json",
        "native_charger_scene_%u_epoch.json",
        "native_repaired_charger_status.json",
        "observe_native_charger_live_sources.txt",
        "pneumatic_probe_request.txt",
        "pneumatic_probe_result.txt",
        "pneumatic_capture_request.txt",
        "pneumatic_palette_request.txt",
        "pneumatic_palettes.bin",
        "helsing_probe_request.txt",
        "helsing_probe_result.txt",
        "helsing_capture_request.txt",
        "helsing_emissive_request.txt",
        "HelsingEmissive-200",
        "helsing-palette-%u.bin",
        "HelsingMesh-%u",
        "helsing_rigid_request.txt",
        "helsing-rigid.bin",
        "pump-attachments-%u.bin",
        "pump-auto-attachments.bin",
        "pump-auto-emitter.bin",
        "pump-auto-housing.bin",
        "laser-face-observe.bin",
        "VRPose charger: right-hand adjustment mode",
        "VRPose charger: assembly adjustment mode",
        "VRPose weapon: adjust mode",
    )
    def contains(text):
        return text.encode("ascii") in data or text.encode("utf-16le") in data
    present = [name for name in forbidden if contains(name)]
    if present:
        raise ValueError(f"Development-only names retained: {present}")
    # Positive control: stripping the whole feature is not successful cleanup.
    for required in ("equipment-depth-detail.bin", "cached-native-charger\\materials",
                     "VisualGestures/arm_rig_normal.bin", "VisualGestures/native-hands/",
                     "native-throwables", "native-melee-knife"):
        if not contains(required):
            raise ValueError(f"Equipment runtime resource missing from binary: {required}")
    return len(forbidden)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dll", type=Path)
    args = parser.parse_args()
    count = audit(args.dll)
    print(f"PASS: {count} development-only names absent; equipment resources present. "
          "Binary boundary only, not runtime or visual acceptance.")

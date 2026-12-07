"""Check the built equipment candidate's release/development boundary, not gameplay."""
import argparse
import ctypes
from ctypes import wintypes
import hashlib
from pathlib import Path
import re


def audit_reload_resources(path, manifest):
    # Inspect the resources without loading the proxy or calling DllMain.
    api = ctypes.WinDLL("kernel32", use_last_error=True)
    def bind(name, result, *params):
        function = getattr(api, name)
        function.restype, function.argtypes = result, params
        return function
    pointer = ctypes.c_void_p
    load = bind("LoadLibraryExW", pointer, wintypes.LPCWSTR, pointer, wintypes.DWORD)
    find = bind("FindResourceW", pointer, pointer, wintypes.LPCWSTR, pointer)
    resource = bind("LoadResource", pointer, pointer, pointer)
    lock = bind("LockResource", pointer, pointer)
    size = bind("SizeofResource", wintypes.DWORD, pointer, pointer)
    free = bind("FreeLibrary", wintypes.BOOL, pointer)
    image = load(str(path.resolve()), None, 0x20 | 0x40)
    if not image:
        raise ctypes.WinError(ctypes.get_last_error())
    count = 0
    try:
        for row in manifest.read_text(encoding="ascii").splitlines():
            if not row or row.startswith("#"):
                continue
            expected, relative = row.split("  ")
            handle = find(image, "MR_" + re.sub(r"[/.-]", "_", relative.upper()), 10)
            payload = lock(resource(image, handle)) if handle else None
            if not payload or hashlib.sha256(ctypes.string_at(payload, size(image, handle))).hexdigest() != expected:
                raise ValueError(f"Missing or altered embedded reload resource: {relative}")
            count += 1
    finally:
        free(image)
    if not count:
        raise ValueError("No embedded reload resources checked")
    return count


def audit(path):
    data = path.read_bytes()
    forbidden = (
        "vm_vs_%016llX.txt",
        "trace frame=%u tid=%lu step=%s",
        "trace armed: %s",
        "metro-harness-v1",
        "MetroManualReloadTrial",
        "MetroManualReloadVisualTrial",
        "SHOULDER CALIBRATION",
        "vr_ik_shoulder_fit.txt",
        "METRO_IK_SHOULDER_FIT",
        "vr_perf.txt",
        "vr_perf_lite.txt",
        "vr_perf_hud.txt",
        "vr_pin_hot_threads.txt",
        "vr_vis_light_fov_off.txt",
        "vr_vis_occlusion_bypass_off.txt",
        "vr_vis_object_bypass_on.txt",
        "vr_vis_cluster_bypass_on.txt",
        "vr_control_state_candidates.txt",
        "vr_ads_watch_candidates.txt",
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
    parser.add_argument("--reload-manifest", type=Path)
    args = parser.parse_args()
    count = audit(args.dll)
    print(f"PASS: {count} development-only names absent; equipment resources present. "
          "Binary boundary only, not runtime or visual acceptance.")
    if args.reload_manifest:
        count = audit_reload_resources(args.dll, args.reload_manifest)
        print(f"PASS: {count} embedded reload resources match their SHA-256 manifest.")

# MR41 — preserve both-eye UI after swap-chain recovery

This candidate repairs a reproduced resource-lifecycle bug. Ghost/reflection
imagery and Dustin's original worn-headset FPS regression remain unresolved.

## Measured cause

Exact MR40 under the private Null runtime, using the Steam executable and its
current save, reproduced the pause menu in the LEFT eye only after desktop
focus loss/minimization and restoration. The main menu had remained visible in
both eyes, so main-menu-only testing did not qualify the gameplay HUD route.

PDB-derived read-only inspection established that the cached high-resolution
eye textures and RTVs survived, while `StereoTwin::TwinRTV(left)` and
`TwinResource(leftTexture)` returned null. The window restoration had called
`ResetVRDeviceState(false)` through the swap-chain reset, which clears the twin
maps. `CaptureHighResolutionScene` normally recreates outputs only if their
size/format changes; retained outputs therefore skipped registration. The
scene conversion explicitly fills both retained eyes, but late UI and the
reticle's `BeginTwinPass` require the erased mapping.

A one-shot control invoked the existing high-resolution release function on
the rendering thread immediately before the next scene capture, verifying
that the outputs were not currently bound. Existing creation code recreated
and registered the pair. The SAME paused scene then displayed its menu in
BOTH eyes, without restarting the game or changing native game state.

Ignored evidence under `Builds/image-diagnosis-20261102`:

- `broken-resource-proof.json`: retained RTVs/textures and missing mappings.
- `pause-pre-alt-pair.jpg`: one-eye MR40 pause menu (after first menu recovery).
- `pause-repaired-pair.jpg`: both-eye menu following the one-shot control.
- Observer log: sibling `manual-reload-prototype-20261027/image-resource-proof-20261102.jsonl`.

## Change

`VRPose::InvalidateHighResolutionScene()` releases the existing high-resolution
outputs using their existing cleanup. `ResetVRDeviceState` calls it whenever
stereo bindings/maps are reset, including a new swap chain on the same device.
The next normal scene capture recreates and registers its pair. This does not
add per-frame scans, readbacks, cameras, surfaces, or logging. Target recreation
occurs only at the reset event. Source-before snapshots preserve the MR40 WIP.

## Verification so far

- All 69 C++ suites pass.
- Fresh enabled and disabled Release x64 builds pass, test harness excluded.
- Compiled MR41 was installed in Steam with a hash-verified MR40 DLL/PDB/config
  backup; menu and graphics configs were unchanged.
- MR41 fresh pause menu: both eyes captured.
- Alt-Tab minimized the gameplay window; authorized native Windows calls restored
  it. The observer recorded `ResetVRDeviceState(false)`, all high-resolution
  cached pointers becoming null, then first-capture recreation with exact matching
  resource/view partners. Pause menu remained present in both captured eyes.
- The reticle uses the same repaired BeginTwinPass lookup; actual close-up reticle
  pixels and equipment-menu activation are not yet separately qualified. An
  equipment probe did not show the menu; the background helper's legacy-state
  read reported trigger zero while a hold was requested. Do not claim that
  probe validated the equipment menu or change input code speculatively.
- No worn-headset acceptance or hardware FPS fix is claimed.

MR41 DLL SHA256: `2df4de088e3a4d30cebb0db1f791db565ed0f9ea4f8774103407e34e3cc0d402`.
PDB: `8ee116a212ac569364af108edf3e35bfbc14bfad0566022c79d64b015d5109b8`.
Sealed outputs: `mr41-final`; NEVER install `mr41-disabled` for manual reloading.
MR40 backup: `before-mr41-install`; receipt: `MR41-trial-installed.json`.

The autonomous fixture is closed. All34 protected hashes match; the KAT overlay
suspension was restored. MR41 remains installed/enabled in Steam. See the latest
continuation of `IMAGE_DIAGNOSIS_2026-11-02.md` for the separate unresolved ghost
image investigation and normal-runtime HmdNotFound(108) connection blocker.

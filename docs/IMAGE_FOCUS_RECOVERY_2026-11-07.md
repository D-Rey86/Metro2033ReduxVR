# Legacy focus recovery — November 7, 2026

Branch: `codex/legacy-misc-fixes`, based on the November 6 manual reload release
on local `main`. Next-Gen remains parked. This candidate includes the previously
accepted Dead City knockdown hurt-overlay fix without further changes to it.

The later [turret handoff](TURRET_GRAB_INVESTIGATION_2026-11-07.md) records the
currently installed turret candidate and preserved process. The hashes below
identify the accepted focus baseline; they are not the latest installed DLL.

## Measured cause and correction

Dustin confirmed the intermittent translucent double image was visible inside
the headset, especially after losing desktop focus and returning. A private
Legacy simulator reproduced it using a copy of his Polis checkpoint. Actual
submitted eye images contained the artifact; it was not limited to OBS's
blended desktop mirror.

At 2x scene scale, startup creates a 5120 x 2842 scene with 1280 x 710 quarter
targets. After focus restoration, the previous build recreated the native
quarter targets at 640 x 360 while still enlarging the full scene. Metro's DOF
downsample pixel shader uses fixed four-texel steps. It therefore sampled only
the upper-left 2560 x 1440 portion of the scene; the final composite stretched
that branch over the full view. Unpremultiplied DOF RGB correlated with that
crop at 0.9692/0.9779 for the two eyes, versus 0.1159/0.0724 for the full view.

The process-wide first-allocation activation flag was not invalidated alongside
the other VR swap-chain state. A bounded external control rearmed that flag
once during the failing reset and restored the correct allocation sequence.
The production change now calls `InvalidateVRSceneResolution()` from
`ResetVRDeviceState()`. The first subsequent scene-depth allocation reruns the
existing native resolution setter before the dependent targets are allocated.

This adds one atomic exchange per reset. It adds no render callback work,
surfaces, shaders, vendor API, headset-specific projection, or new resolution
policy. It preserves the existing runtime-derived eye submission size and
scene-resolution policy. Correct quarter targets have the same dimensions as
a fresh process at that scale.

## Verification

- Both x64 Release variants built: manual reload enabled and compiled out.
- All 88 C++ tests passed. The release binary audit found all 46 prohibited
  development markers absent and verified all 47 embedded reload resources.
- The compiled enabled candidate passed two full focus-loss/restoration cycles
  at 2x: full scene 5120 x 2842, DOF/bloom 1280 x 710 after both resets.
- A separate 1x process passed the same reset: scene 2560 x 1421, quarter
  targets 640 x 355. Both paths submitted two accepted eye images at the
  simulator runtime's recommended 3160 x 3360 resolution.
- Inspected actual left/right submitted images after restoration: the enlarged
  translucent duplicate was absent and stereo disparity remained. At 2x,
  recreated eye textures and views retained their correct twin mappings.
- No physical headset acceptance of this exact build yet. Other GPU vendors,
  all graphics presets, live SSAA changes, and every scene were not runtime
  tested. Static tests are not visual proof.

Local, ignored evidence is under `Builds/image-focus-followup-20261106`:
`candidate-focus-status.json`, `candidate-1x-status.json`,
`stage-captures/combine-inputs` (bad baseline),
`stage-captures/candidate-real-return-1`, `stage-captures/candidate-return-2`,
`stage-captures/candidate-1x-return`, and `candidate-contact.jpg`.
`candidate-correlation.json` explains why the corrected, mostly transparent
near-DOF branch is not a useful correlation metric. Early stage captures used
incorrect shader-hash offsets; do not use their labels as shader evidence.
The listed combine captures use the corrected offsets.

## Installed build and rollback

Both ordinary Steam and `D:/Metro2033VR-Experiments/Legacy` contain:

- DLL SHA-256:
  `6ad33ba784a6072995d48e5e8ac83401d138aab30e23b3bee258814dcafaeddb`
- PDB SHA-256:
  `ae91f3d83855df2d9e40cadf6519a968b1d5d526e2fd318ebd06a07fa8ac5861`
- Legacy executable SHA-256:
  `183ef65212e351c55a2832c3f3c8b04616b153697913d33b1e27683163f14e15`

The isolated launcher pin matches the candidate. Existing personal resolution,
reload, calibration, and graphics settings were retained. Installation and
rollback receipts are `installed.json` and `rollback.json` in the evidence
directory. The previous accepted DLL is
`a5a6648b5aa7287b9310ee7eef19930619ed5edd5343f310eb5a3dcc1afb3e8b`;
its PDB is `de16b726253e70593ebc7cf50b44ddfd22c8b188ec5f1b56d9dec7e1140a7106`.

With Metro closed, verify installed files against `installed.json`, verify
each backup against its rollback hash, then restore only the four DLL/PDB
files and isolated launcher JSON listed in `rollback.json`. Never restore
personal saves or runtime settings as part of this rollback.

The final private game and simulator sessions ended normally after capture. The
private game's original DLL/PDB/settings were restored. Normal OpenVR registry,
SteamVR settings, installed baseline DLLs and Documents saves matched all 32
pre-simulator protected hashes before deployment. All 82 protected settings,
assets and save entries matched across installation. The simulator driver,
profile redirection, Frida observers and GPU readbacks are private test tools;
none is in the installed release DLL. No publication or merge was performed.

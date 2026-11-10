# Trolley loading and rigid hands — November 8, 2026

Candidate20 now supersedes the installation described here. See the
[video settings handoff](VIDEO_SETTINGS_COMPATIBILITY_2026-11-08.md) for current
hashes, the Medium protection and candidate14 rollback. These trolley fixes
are retained.

## Installed candidate14

Dustin accepted candidate12's trolley controls, then reported loading-screen
cropping and hands drifting off the handles while the trolley moves in
`Video Project 120.mp4`. Candidate14 fixes both causes and is installed in ordinary
Steam and isolated Legacy. No settings switch is needed. Nothing was published.

| File | SHA256 |
| --- | --- |
| d3d11.dll | `12f16843dcda754c1b441abd9cd107b864a78fffad6cfe57b4b153af0b9cf111` |
| d3d11.pdb | `856179e15e3c03c43e55bcbe1c0c8ff5f790fc66ef260351161540f89965024e` |
| Unchanged metro.exe | `183ef65212e351c55a2832c3f3c8b04616b153697913d33b1e27683163f14e15` |

Installations: `H:\Games\Steam\steamapps\common\Metro 2033 Redux` and
`D:\Metro2033VR-Experiments\Legacy`. The isolated launcher pin is
`D:\Metro2033VR-Experiments\legacy-launcher.json`.

Private evidence root: `Builds/trolley-followup-20261108` (R below).
`R/installed14.json` records the installation; all 37 freshly captured protected
save/settings/asset hashes matched before and after installation. Personal saves,
calibration, settings and Steam's offline mode were not replaced. The isolated
game and private null-HMD SteamVR session were closed after verification. Preserve
any subsequent session Dustin starts.

## Root causes and changes

### Loading panel

The existing cinema hold required ten loading-panel frames without a G-buffer.
The exact candidate12 reload produced only eight such frames. When scene rendering
returned, cinema ended even though the loading panel remained visible. The panel
then entered the gameplay UI projection and cropped. `R/simultaneous12-reload.json`
records cinema entering at frame22579 and incorrectly ending at22587.

`VRPose.cpp::UpdateCinemaFrame` now recognizes a short load after either the main
menu or gameplay has appeared. It retains cinema until the panel disappears. The
longer startup discriminator remains before those states, preserving the prompt
over the initial stereo fly-through. The existing native UI projection and cinema
surface are reused; no new camera, texture, projection constants or surface.

Candidate13 initially admitted short loads only after gameplay. Runtime checking
caught a six-frame first-load panel while gameplay was still false. Its isolated
installation was restored to candidate12 before changing the condition. The
native menu trace established that the main menu had already appeared in this
case, unlike the startup fly-through (`R/compat13.txt`). Candidate13 was never
installed in ordinary Steam.

### Moving trolley hands

Hands used the entity's current simulation transform, while Metro rendered the gun
from its earlier published render transform. Actual GPU instance and bone-palette
captures showed approximately 14–20cm separation during motion. The gun's bone16
palette matched the CPU skin; its world transform was the disagreement. Pre/post
draw captures and CPU-shadow/GPU comparisons excluded a mod rewrite of that gun
instance. Applying an arbitrary frame delay would not establish the right snapshot.

Native producer `metro.exe+D7B0` was traced to the render packet at entity+`0x88`.
It publishes up to three fixed entries, each with current/previous 48-byte row-major
world affines. Entry visual references are at packet+`0x120+i*8`, count at`0x138`;
the correct entry matches entity+`0x100`. The current affine, rather than its previous
affine, matched the GPU gun draw within 0.0000376 matrix-element error.

`MountedTurretNative::RenderWorldFromPose` reads that exact current affine and
combines it with the existing handle-parent skin. It rejects invalid packets,
counts, visual mismatches or non-rigid transforms. `RefreshDraw` uses it only for
the qualified locally controlled trolley and shares the result across both hands
and eyes. Stationary turret rendering, physical aiming, collision and shot direction
retain their previous simulation-space paths. Authored grip poses are unchanged.

The render path adds only bounded native-field reads (at most three entries) and
matrix validation. No global searches, allocations, device enumeration, physics
queries, GPU readback, logging or extra rendering resources were added. GPU readback
was confined to private external capture scripts, not the installed DLL. There are
no GPU-vendor, headset-FOV or fixed eye-resolution assumptions in these changes.

## Verification

Both enabled and manual-reload-compiled-out x64 Release builds passed. All 90 C++
suites, Python checks and Steam/Epic discovery checks passed (`R/tests14.log`). The
native adapter fixture includes a rotated/translated second render entry, verifies
both hand parents follow it while the simulation transform changes, and checks
invalid packet rejection. Existing stationary/shot/control regressions passed.
The release audit found all 46 forbidden development markers absent and all 48
embedded reload resource hashes matching (`R/audit14.log`). `git diff --check` passed.

The exact candidate14 DLL ran against the isolated copied trolley checkpoint:

- First-load cinema remained held after the level resumed rendering, while gameplay
  was still false. Startup fly-through remained outside cinema.
- The cached reload again had only eight scene-less frames (5681–5689). Cinema now
  stayed held, including after resume, and released at8777 when the panel's last draw
  was four frames old. See `R/cinema14-complete.json` and `R/compat14.txt`.
- GPU draw comparison included 26 hand samples while the gun travelled 11.924m.
  Both hands' final clip-space parent matrices matched the native gun/bone16 draw;
  maximum element error was 0.00007435, consistent with floating-point rounding.
  `R/final14-moving.json` and `R/alignment14-moving.json` retain the data. Separate
  stationary capture maximum was 0.00006576. These comparisons qualify the local
  gun among otherwise identical NPC meshes; they do not claim independent captures
  of every stereo eye.
- `R/exercise14.json` records 108 controller samples: two-hand elevation movement,
  eight native shots, opposite platform turns, neutral stop, ignored left-stick
  platform input and tracking-loss/recovery hand masks. No grip press was required.

Runtime render/state evidence supports both fixes. The simulator's saved view
points upward and its game-window capture does not include the compositor's cinema
overlay, so no physical-headset visual acceptance is claimed. Dustin's next normal
play session remains the appearance check. No FPS/frame-time comparison or separate
AMD/other-headset run was performed; capture overhead is not release performance.

## Rollback

When no game is running, restore the verified candidate12 DLL/PDB pair from
`R/baseline12` (isolated baseline) or `R/install-backup-14` (Steam baseline).
Copies are also parked beside each installation as
`d3d11.dll.trolley12-preserved-20261108` and the corresponding PDB.
Restore the candidate12 isolated launcher pin from either backup directory.

- Candidate12 DLL: `b21e6cf9d7c78e3549158f2bb586ce6286e76b54d6b8fc75941ac38f514ad485`
- Candidate12 PDB: `ae185705cca914b3dd8aa9fc16aeb804d4c09d71b784ca8d81136af3a229a66b`

Earlier accepted stationary/focus/hurt builds and Next-Gen remain preserved. Never
choose an ignored build by timestamp. Continue on `codex/legacy-misc-fixes` and read
the [trolley control handoff](TROLLEY_TURRET_2026-11-07.md) for the unchanged controls.

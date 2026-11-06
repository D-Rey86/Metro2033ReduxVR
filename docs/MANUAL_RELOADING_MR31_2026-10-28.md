# MR31: fixed magazine grip and render-phase attachment join

Follow-up: [MR32](MANUAL_RELOADING_MR32_2026-10-28.md) is now installed. Dustin
authorized resuming the private simulator diagnosis; MR31 was launched and its
live results are recorded there. The not-yet-launched/pause statements below
describe the original MR31 handoff, not the current authorization or installation.

At its original handoff, MR31 was installed with manual reload enabled in the
isolated Legacy copy.
Work remains on `codex/manual-reloading`; Next-Gen remains parked. Dustin removed
the mandatory design-approval rule. Existing requirements remain: free carry,
harmless five-second cosmetic drops, reserve conservation, calibrated left-waist
pouch and automatic 6 cm / 60 degree seating.

## Changes and evidence

Dustin's video and report establish that MR30 can seat the fresh magazine after
he turns it around. Acquisition stored the pickup orientation and offset
verbatim. MR31 gives original and fresh magazines one fixed left-hand grasp,
preserving native mesh scale. Feed lips point toward the index finger. Carrying
still has no path, distance or orientation constraint.

The grasp and finger pose were fitted against the existing native hand curves
and actual magazine geometry. The initial axis placement intersected the palm
and was rejected. A shell-only fit intersected exposed cartridges at some ammo
counts and was also rejected. The final fit includes the shell and the union of
native springs/cartridges for counts 0 through 30. Exact C++ hand poses and full
triangle separation checks pass without intersections at every count. Minimum
measured shell convex-hull clearance is about 0.6 mm. This verifies the normal
hand geometry used for the fit, not headset feel or every outfit. No optimizer
or geometry search runs in the game: it uses a fixed transform and the existing
cached hand rig. Other hand interactions keep their existing poses.

Unchanged MR30 reproduced an intermittent native magazine-hide failure during
controlled head turns in the private null-HMD simulator. The same native shaders,
viewport and current qualified gun draw remained present. The live HUD attachment
world record could lag the render skeleton, causing the strict parent-matrix
join to reject the actual native magazine. Failures included rotation as well
as translation; widening a positional tolerance would not address the cause.

MR31 learns the fixed magazine-to-joint chart from an already qualified native
rigid draw. Subsequent placement and native-hide checks use bone 49 from the
matching render skeleton. The binding resets with the existing owner/asset
profile. Shader, viewmodel, native owner, same-frame and strict matrix checks
remain. There is no blanket hiding by index count or changed NPC draw policy.
All 199 recorded native head-turn samples pass through production float math
using the original tolerances, including MR30's recorded failures.

The independently rendered fresh magazine continued submitting successfully
during the bounded MR30 trace. That does not establish visual stability. The
reported rapid flicker has not been independently reproduced or fully diagnosed;
MR31 must not be described as a proven fix for that report.

## Verification and installed state

- Release x64 with manual reload enabled and compiled out both pass: zero errors,
  21 existing missing-library-PDB warnings; no test harness.
- All 69 C++ executable suites pass with final source. New cases cover canonical
  original/fresh acquisition across pickup angles/scales and a recorded head-turn
  failure with unchanged strict identity tolerances.
- The separate 199-frame production-float replay and exact normal-hand/shell/
  loaded-contents triangle checks for all 31 counts pass.
- Fresh-pose assets and the native rendering pipeline are unchanged. MR30's
  native shader/GPU-palette checks remain evidence for those components, not a
  new live MR31 rendering test.
- No camera, render target, physics query, device enumeration, per-frame logging
  or geometry scan was added. Joint reads/pose math are bounded; the chart is
  learned once per profile. Hardware frame times remain unmeasured.

Installed directory: `D:/Metro2033VR-Experiments/Legacy`.

- DLL: `88675fc924b26dd439ea0a787bc68eac3f9251b33c317965e9f313aa6e06ea7d`.
- PDB: `c523b9329b56b3c99d68fdc8f4dd6772146130d8d84d8bc0179dac02415bf5c7`.
- Public Legacy launcher pins this DLL; `manual_reload=1` remains enabled.
- Reversible MR30 recovery: ignored
  `Builds/manual-reload-prototype-20261028/before-mr31-install`, including the
  DLL/PDB, launcher, settings/calibration and manual-reload assets. Earlier
  MR29, MR09 and C25 recovery remains preserved.
- Current receipts: `MR31-installed.json` and `MR31-final-preservation.json`
  in that ignored October 28 folder.

MR30 diagnosis used a separate profile and the private null-HMD runtime. The
synthetic head rotation affected only the owned process's OpenVR pose inputs;
observers and controller leases were removed afterward. Owned game/SteamVR
processes are closed. The original 32-file Legacy profile and normal SteamVR
settings matched prelaunch hashes after closure. Settings, calibration, assets,
profile and normal runtime also matched during installation.

Dustin is using the computer and explicitly requested a pause before another
game launch. MR31 has **not been launched**. Do not open apps, take desktop
control or launch game/runtime until he authorizes resuming. Headset appearance,
grip feel and reported flicker remain pending. Preserve any subsequent user test
session. Static and recorded-trace checks are not live visual acceptance.

## Private evidence

`Builds/manual-reload-prototype-20261028/mr31-investigation` holds supplied video
metadata/contact sheets, unchanged MR30 carry/fresh/head-turn traces, render-phase
diagnosis, `replay-joint.out`, rejected fit/geometry checks, the final
`canonical-grip-loaded-shell-verification.json`,
`canonical-grip-all-count-verification.json`, final grip preview, preservation
hashes, owned-process closure receipt and final C++ suite log. The sealed final
candidate is `mr31-final`; `mr31-handling-input` is an earlier uninstalled
intermediate build and must not be deployed.

# Single headset capture preparation — November 1, 2026

## Latest uninstrumented MR40 feedback

Dustin reports normal FPS, the image issue present, and inability to cock the
gun after swapping the magazine. Steam DLL was rechecked against both sealed
MR40 and `fps-diagnosis-20261101/before/0/d3d11.dll`: all three hashes match.
Manual reload remains enabled. No running Metro process existed at this check;
no live loaded-module identity or native chamber-state trace was collected.
Do not infer an empty/chambered state from his wording. Source allows bolt grab
only in `Phase::NeedsCycle`; a chambered tactical reload does not enter that
state. This is a possible discriminator, not an established explanation of his
failed cocking attempt. No fix or app/runtime operation was performed.

## Current: MR40 available without diagnostics, at Dustin's request

The second physical run completed on exact MR40, with 11 successful eye pairs,
runtime/profiler logs and unchanged game/config hashes. Dustin reports normal
FPS. His image-issue outcome for that run remains unspecified. Metro had already
exited when inspected; an attempted live loaded-module audit therefore collected
no module list. Do not claim one exists. The saved DLL backup from the original
bad-session investigation (`fps-diagnosis-20261101/before/0/d3d11.dll`) matches
MR40 exactly. This establishes file identity, not identical runtime conditions
or a diagnosis. Evidence: `one-run-20261101/headset-mr40-both`.

MR39 was restored after this diagnostic trial as previously planned. Dustin then
objected that this prevented him testing the charging-handle build without the
profiler/capture. MR40 has now been reinstalled in **Steam only**, exact DLL
`36bdc2c90e53d0b7c1e78137036ba46a0b7824e48824906c77e73ad417acf705`, with
NO `vr_perf*.txt` markers, no recorder processes/armed watcher, and unchanged
menu/graphics settings. No app/game/runtime was launched or closed for this
installation. Isolated Legacy remains MR39. Preserve his subsequent trial;
**do not automatically restore MR39 again**.

Receipt: `Builds/one-run-20261101/MR40-uninstrumented-installed.json`.
Reversible MR39 DLL/PDB/config backup: `mr40-uninstrumented-before`.
No FPS or ghost fix has been implemented. Dustin clarifies that restarting
SteamVR multiple times did not fix the original slowdown. Profiling masking a
timing issue is only a possibility, not measured evidence or a diagnosis.
Do not ask for another headset run; his direct-test choice is his own.

Everything below is historical; this installation state takes precedence.

## Latest correction: BOTH-issue MR40 run pending

The first physical run used MR39. Dustin reports **normal FPS and no image
issue**. That run archived successfully (13 eye pairs, five menu overlays after
the overlay appeared, runtime/profiler logs); files are under
`Builds/one-run-20261101/headset-single-run`. This is a clean baseline, not a
diagnosis of the withdrawn build. The earlier preparation incorrectly scoped
the one-run requirement to ghosting; acknowledge that error, do not reinterpret
Dustin's request or call the FPS cause settled.

Dustin explicitly authorizes ONE additional run to investigate BOTH symptoms.
Steam now temporarily has the exact sealed MR40 DLL/PDB. This is reinstatement
of the reported bad build solely for measurement, not a fix or renewed release
acceptance. Isolated Legacy stays MR39. No graphics/runtime/menu configuration
was changed, and no game/runtime was launched/closed for this preparation.
The active normal SteamVR session is preserved. Await new readiness confirmation
before starting Metro through Steam.

`collect.py` now requires `--build MR40` or `--build MR39` and rejects an
incorrect installed hash before creating output/markers. Wrong-build rejection,
correct-build arming and no-launch marker cleanup were verified for both exact
binaries without opening a game. `record.exe` is unchanged from the validated
simulator and physical baseline recorder. Use a new directory:

```powershell
python Builds/one-run-20261101/collect.py --game 'H:/Games/Steam/steamapps/common/Metro 2033 Redux' --build MR40 --name headset-mr40-both --seconds 240
```

Run hidden without VR_PATHREG_OVERRIDE, verify `armed`, build MR40 and hash
`36bdc2c90e53d0b7c1e78137036ba46a0b7824e48824906c77e73ad417acf705`, then
launch Steam App 286690 after readiness. Both timing and eye capture run in
that same session. The user can quit normally after observing intro/menu;
capture ends early on game exit. Do not claim either symptom is guaranteed to
reproduce. Do not request another physical run.

After the game closes and evidence is archived, restore verified MR39 using
`python Builds/one-run-20261101/mr40_trial.py restore`. The helper refuses an
active game or unexpected installed hashes. MR39 DLL/PDB/settings backup and
manifest: `mr40-trial-before`; deployment receipt: `mr40-trial-installed.json`.
Only DLL/PDB are restored; runtime, saves and user settings stay untouched.
The KAT overlay suspension was already restored successfully at the first run:
`overlay-restored.json`. Do not resume it again.

Everything below describes the superseded MR39 preparation.

Dustin permits ONE physical headset run, not a repeated-test loop. Do not spend
that run on unvalidated tools or ask him to keep the headset awake unattended.
The severe intro/menu slowdown was removed by restoring MR39; translucent scene
imagery remains unresolved. No fix or root cause is established here.

Both installed copies remain exact MR39, SHA256
`8766b39bc4bc09c04c9689a2061c9d713c449cf55f343abaf07f7566ff8347fa`.
MR40 source remains in the working tree; do not redeploy its output accidentally.

## Prepared recorder

Ignored `Builds/one-run-20261101/collect.py` and `record.exe` provide bounded
diagnostic collection, using the existing MR39 VRPerf marker. No replacement
mod DLL, rendering fix, tracking modification, input generation, or game launch.
The Python watcher validates the exact MR39 DLL and executable path, refuses an
existing game by default, arms profiling, then waits for the ordinary Steam game.

- Existing game profiler: CPU stages, hook categories, GPU passes, readbacks,
  submission/wait timing, runtime timing, thread sampling. No HUD requested.
- External background OpenVR client: actual model/driver, recommended target,
  full precision per-eye projections/transforms, compositor timing and render
  poses. Recorded frame identities are unique; current scene PID is included.
- Every three seconds: lossless left/right compositor mirror images and the
  Metro menu overlay RGBA, with capture time intervals and focus PIDs.
  Eye snapshots are sequential, not a simultaneous stereo exposure. The mirror
  may include compositor overlays; it is not the uncomposited submitted texture
  nor proof of the final Galaxy headset stream/optical image.
- GPU readback/image write windows are explicitly logged. Compression is deferred
  until game exit. Capture diagnostics have a cost; exclude their windows when
  interpreting performance. Do not claim the profiler is cost free.
- Default maximum recording duration 180 seconds. Both helpers stop if the game
  exits or a STOP file appears. They never close the game. Profiler marker is
  removed afterward; profiler remains active in that process until normal exit.
- Game profiler uses files that cannot be copied while the game holds them open.
  The watcher waits for the owner to exit normally, then archives logs and
  losslessly compresses images. It does not terminate a user session.
- No-launch timeout removes the owned marker. Original markers are refused and
  preserved. Outputs stay under the evidence directory on D:, not the game drive.

## Validation and boundaries

Private Null runtime at recommended 3160x3360, mirror 4740x5040, exact MR39.
The first validation exposed Windows file-sharing/buffering issues in the new
recorder; corrected before physical handoff. `selfcheck2` saved 15 successful
eye/overlay sets. Final `selfcheck3` saved four sets, 749 unique runtime frame
records, zero recorder errors, complete profiler and runtime log archives, and
identical before/after game DLL/exe/config hashes. Images were decoded and a
title-scene mirror visually inspected. No ghost reproduction or fix is claimed.
The combined profiler archive contains 9,576 frames; after its first 30 seconds,
wall median is 16.673 ms and p95 17.886 ms. This validates the recorder in Null,
not the withdrawn MR40 build on Dustin's headset. No matched overhead claim.
Final no-launch timeout cleanup also passed.

`preservation-after.json` verifies all 34 N2 protected profile/runtime/launcher
hashes match. Game/owned launcher and private runtime have been closed. No game,
runtime or recorder should be assumed active; enumerate again before acting.

## Next physical run

Wait for Dustin's explicit headset/readiness confirmation. Do not launch first.
Then arm the watcher BEFORE launching Metro through Steam, using normal runtime:

```powershell
python Builds/one-run-20261101/collect.py --game 'H:/Games/Steam/steamapps/common/Metro 2033 Redux' --name headset-single-run --seconds 180
```

Use a new output name if it already exists. Run hidden with output/error files;
verify the `armed` event before launch. Do not inherit VR_PATHREG_OVERRIDE.
He should observe the intro/main menu and slowly look around for about a minute,
then exit normally. No Alt-Tab or mid-run reporting needed. Preserve the session
until he exits; analyze the retained evidence instead of requesting another run.
Capture cannot guarantee the issue appears or uniquely identifies its cause.

The previously authorized temporary KAT overlay suspension is still owned:
PID 20876, UTC creation ticks 639291554879413073, receipt
`Builds/startup-diagnosis-20261101/paused-overlay.json`. It prevented a runtime
relaunch loop during private diagnosis. Restore this exact suspended process
when normal-runtime startup is authorized by readiness; resumption may start
SteamVR. Do not change KAT settings, restart its main app, or resume a reused PID.
This is cleanup, not evidence KAT caused either rendering defect.

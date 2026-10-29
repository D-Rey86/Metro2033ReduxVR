# MR32: preserve native hiding during preview-count transitions

MR32 is installed and manual reload is enabled in the isolated Legacy copy at
`D:/Metro2033VR-Experiments/Legacy`. Work remains on `codex/manual-reloading`.
It includes MR31's measured fixed magazine grasp and render-skeleton attachment
join. Next-Gen remains parked. The mandatory design-approval rule stays removed.

## Diagnosis and change

Dustin authorized resuming the private simulator diagnosis after closing his
SteamVR session. MR31 passed original/fresh pickup, free carry, head turns and
automatic seating. The native ammo total remained 47 through a tactical reload
with exactly two adapter transfers. Actual normal-hand palettes matched the
offline fixed-grip skin matrices exactly in all 54 sampled palettes.

A separate one-frame ghost remained when dropping a partly loaded original
magazine. In the recorded MR31 failure, frame 75865, the requested supply preview
count was 30 while native visibility still described 29 cartridges. All six
native palettes matched the current CPU skeleton exactly. Collision-envelope
acquisition rejected the mismatched count, preventing the render frame from
being published. Native rigid hiding then rejected the previous frame.

MR32 separates this collision readiness from continued visual ownership of an
already detached magazine. It retains all owner, shader, skeleton, same-frame
and strict matrix checks. A pending envelope may preserve hiding only with a
previously learned attachment binding and a busy held/empty reload. It does not
publish a new interaction-ready render frame until the envelope is coherent.
The existing held-collision provider still rejects count mismatches; no stale
bounds are exposed as matching the new count. Normal attached/Ready and bolt
qualification retain their existing gating.

The corresponding MR32 transition, frame 7101, reproduced requested 30 versus
visible 29. All six palette patches and the native rigid hide succeeded in that
same frame. Collision readiness remained false and the interaction-ready frame
remained 7100 until coherent data arrived.

## Verification and limits

- All 69 C++ executable suites pass. Release x64 with manual reload enabled and
  compiled out both builds with zero errors and 21 existing library-PDB warnings;
  neither includes the test harness.
- MR32 original/fresh carry, 16 head-turn sweeps, hand rotation and automatic
  seating pass with total ammo conserved: 29/1/17 becomes 30/1/16.
- Twenty bounded traces contain 1,186 frame groups and 1,180 native rigid calls,
  with no native-hide failures, failed magazine replay submissions or probe errors.
- Native shots in the private fixture reduced stock to four reserve rounds.
  A fresh four-round magazine remained stable across 489 traced held frames:
  complete pouch/held component submissions every frame, one unchanged appearance
  hash and no replay failures. Twelve alternating-eye captures with head and
  hand movement show the magazine consistently. MR31 also had ten stable sampled
  full-magazine eye captures. These bounded results have not reliably reproduced
  Dustin's rapid flicker report; that issue remains open.
- A switch-away control could not run because this save contains only a Kalash;
  both other native slots are empty. No weapon was injected. The bounded helper
  exited neutral and its observers detached. Switch-away is not newly accepted.
- No camera, render target, physics query, allocation, asset, shader, diagnostic
  logging or device enumeration was added to the production frame path. MR32 adds
  a stored readiness flag and bounded conditions. Hardware frame-time consistency,
  physical headset appearance and grip feel remain unverified.

## Installation and preservation

- DLL: `ac91cef6572387e9cf85d4b1618631c09f4653b8ed5e543e4c0d34e5b02415b7`.
- PDB: `6c7c9c73788e886e85f5c965ccc72f209d5f24e3f0ff050a6f46c69a7c302b42`.
- The public isolated Legacy launcher pins that DLL; `manual_reload=1` remains.
- MR31 recovery is in ignored `Builds/manual-reload-prototype-20261028/before-mr32`:
  DLL/PDB, launcher, settings and unchanged manual-reload assets. Earlier MR30,
  MR29, MR09 and C25 recovery remains preserved.
- Owned diagnostic game/private SteamVR processes are closed and controller
  helpers/observers removed. Original Legacy profile files and normal OpenVR /
  SteamVR settings match the prelaunch hashes. Settings/calibration and all
  manual-reload asset hashes remain unchanged.
- At Dustin's request, only the owned Metro process's CoreAudio sessions were
  muted. Readback verified all six sessions; other applications were unchanged.

The ordinary Steam installation was checked separately: its executable is now
Legacy (`183ef652...f14e15`) and its mod DLL remains C25 (`929aa58a...5c281`).
Those files were not changed. Steam launching itself does not account for a
different reload implementation; the installed mod build and settings do.
The isolated launcher supplies a separate profile and, for these diagnostics,
a process-local private-runtime override. The public Legacy shortcut uses the
selected runtime without that diagnostic override.

Current receipts are `MR32-installed.json` and `MR32-final-preservation.json`
in the ignored October 28 folder. `mr31-live-20261028` contains the MR31 live
diagnosis; `mr32-live-20261028` contains candidate traces, typed PDB layouts,
eye captures, comparison analyses and process-closure receipts. Sealed production
outputs are `mr32-final` and `mr32-feature-off`. No publication was performed.

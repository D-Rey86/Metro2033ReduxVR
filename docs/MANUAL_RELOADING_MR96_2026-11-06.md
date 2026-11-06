# MR96 — Abzats locking-lever wrist control

Installed in Steam primary and isolated Legacy. DLL and canonical launcher pin:
`44e495432475206a2ef377be13dc361ee5a1d700d83c473fd25f891dd1552a69`.
Branch remains `codex/manual-reloading`; no commit or publication.

## Request and diagnosis

Dustin's `Video Project 111.mp4` shows the Abzats rear locking lever becoming
finicky depending on hand placement. MR95 drove that lever from the polar angle
of the hand's position around the hinge. Controller orientation was unused.
It retained the arbitrary acquired hand offset and faded the displayed hand
back to its unconstrained pose at 4–8 cm separation. A wrist turn in place could
therefore produce little or no lever movement.

MR96 changes only the Abzats latch interaction. Acquisition blends the displayed
hand into a fitted lever grip over the existing 90 ms interval. The hand stays
rigidly attached while held. The measured hinge follows incremental wrist twist,
with the input axis transformed through the acquisition-to-snapped-hand offset.
This keeps the same hand-local turn meaningful at different acquisition angles.
Relative receiver coordinates cancel common gun/hand turning. Small incremental
turns accumulate through the existing closed deadzone; hard stops discard excess
travel. The existing cover interlock and closure-gated native ammunition commit
remain in force. Release frees the hand.

The cover, Tikhar, magazines, pumps, R3 actions, guidance state machine and native
reload accounting are unchanged. No additional camera, surface, physics query,
asset, per-frame allocation, logging or global search was added. The extra fixed
matrix/quaternion arithmetic runs only while holding this lever. Finger curls
reuse the existing held-reload hand-pose path.

## Hand fitting and checks

The saved native capture `abzats-cover-grasp.jsonl` includes the original lever
movement. Artyom uses his right hand for it while his left supports the barrel.
The first left-hand fit incorrectly retained the right-hand approach: it cleared
the lever but intersected the rear receiver/grip. That candidate was rejected
before installation or gameplay; MR95 remained installed. Its files are retained
as `withdrawn-check1-*` for evidence, not deployment.

The corrected seed reflects the measured right-hand contact into a left-hand
approach at the lever. Surface fitting uses the exact six-outfit hand union and
the native lever mesh. The production C++ finger solver verifies the resulting
source-precision curls. Minimum separating-plane clearance from the lever's
convex hull is 0.6956 mm; thumb/index distal contact gaps are approximately
0.90/2.38 mm. Geometry previews were inspected. Thirteen sampled positions over
the measured 120-degree travel have zero hand/fixed-receiver triangle overlaps.
These are offline geometry checks, not live visual acceptance.

Both final Release configurations passed with the test harness disabled. All
87 C++ suites passed. Added Abzats cases cover nine acquisition position/orientation
combinations, gradual stationary wrist turns, deliberate hand translation, common
receiver motion, rigid displayed attachment and release. The existing complete
Abzats state sequence still verifies cover order, extraction, free carry/drop,
fresh insertion, closure and ammunition conservation. Existing other-weapon
suites passed. Final source changes are limited to three implementation files
and the Abzats test, plus this documentation and AGENTS closeout.

## Runtime limitation

The authorized private simulator was used with copied profiles. The old Abzats
full checkpoint returned to the menu on unchanged MR95 and on the intermediate
MR96 candidate. Its matching native chapter-player fixture also did not reach a
playable Abzats. Frontline created a player but did not reach the active weapon
state during this attempt. No live lever cycle or stereo hand acceptance is
claimed. The final snapped-input-axis correction passed C++ checks but was not
verified on a live Abzats. Physical headset feel and normal-resolution performance
remain unverified. Do not describe the checkpoint issue as a diagnosed mod fix;
its root cause was not established, and no loading/rendering code was changed.

The isolated trial briefly toggled native Ranger mode in the disposable process;
it was restored OFF and read back before ordinary native Quit. No original save
or user difficulty setting was changed. All owned games, feeders, observers and
private SteamVR are closed. No SteamVR version, runtime preference or KAT setting
was changed.

## Installation and recovery

Evidence and reversible MR95 backup: `Builds/reload-mechanism-grab-20261105`.
Only `mr96-final-enabled` is the deployed output; check1/check2 are not final.
`baseline.json` and `mr95-backup/` retain both prior DLL/PDB pairs, launcher pin,
settings and original save hashes. `mr95-source/` matches the MR95 source seal.
`mr96-installed.json`, `mr96-protected.json`, `mr96-build-source-seal.json` and
`mr96-source-seal.json` record the installation and source. Thirty-one protected
settings/save entries match the fresh task baseline. Manual reload remains ON in
both installs. Dustin's Reload Help setting remains ON in Steam and OFF in the
isolated copy. Preserve any subsequent user testing session.

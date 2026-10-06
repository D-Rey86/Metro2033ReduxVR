# Waist orientation: pre-implementation audit (2026-09-27)

## Follow timing correction — 2026-09-27

User described shared body-follow behavior as "perfect" but rotation as choppy.
Preserved EEA53223015375218FD72B916DACAEF1FD67864DE185D5D02832370895E284ED and
pre-edit sources in Builds/equipment-yaw-clock-20260927/ before changes.

Identified adapter clock quantization, not a transform discrepancy. A native
180-sample QPC-paced 90Hz probe on this PC measured 52 zero-duration
GetTickCount64 steps, with other steps 15/16ms. QPC intervals were
11.0808..11.1414ms (mean 11.1111ms); tick mean absolute timing error 6.4198ms.
The source uses that elapsed duration directly in exponential yaw advancement;
zero duration mathematically freezes an active-follow frame. Initial Sleep(1)
probe ran at ~64Hz and was not used as 90Hz evidence; final probe uses a bounded
two-second busy wait, never added to the game. Probe source retained in archive.

Changed ONLY equipment elapsed-time source to QueryPerformanceCounter with
cached QueryPerformanceFrequency. No timer-resolution changes, spin waits,
capture/logging or GPU operations in runtime. Shared rotation, 45/25-degree
hysteresis, response, placement, input and visual transforms unchanged.
22,023 CPU tests pass, including explicit zero-dt freeze versus accurate elapsed
advancement at 72/90/120/144Hz. This proves the clock defect and math correction,
NOT that all perceived choppiness is resolved; headset turn check still required.


## Current implementation — shared orientation candidate, 2026-09-27

Installed with Metro closed; candidate/archive/game DLL hashes match:
EEA53223015375218FD72B916DACAEF1FD67864DE185D5D02832370895E284ED.
Normal SteamVR untouched; attachment marker retained; harness activation absent.
No in-game run or headset approval yet for this orientation candidate.

Supersedes the offline-only status below. The user approved the raised charger
height/pickup (anchor .05,-.58,.18m), and requested a shared body rotation for all
equipment. Baseline 0AA5008EFC455EDB0F18569D56F211FB3E76708A43921007976BF9E014EACA12
and pre-edit sources preserved under Builds/shared-equipment-body-20260927/.

The existing controller-attachment preview marker now enables a shared cached
EquipmentSnapshot, published once per input frame after the existing controller
poll. Charger rendering and acquisition use the same Frame::ItemTransform.
All existing body-local charger/filter/mask acquisition zones use the same frame;
mouth/face/temple actions remain head-relative. Future visible items can use
GetEquipmentBodyVisualTransform with their item-local offsets. No equipment
selection is removed in this change; direct visible-object hit testing is separate.

Initial UX policy (not measured torso tracking): start follow at 45 degrees,
stop at 25, exponential response 6/s, elapsed step capped at 50ms after stalls.
Yaw uses horizontal head-forward projection, immune to combined pitch/roll.
Within approximately six degrees of vertical, retain the previous equipment
heading; initial/recentered acquisition waits for a defined heading. Origin still
follows HMD translation: this is NOT tracked pelvis position or lean compensation.
Software turn rotates the camera/player mapping already, so no extra raw-space
stick yaw is added. Recenter, scene invalidation, tracking loss, mod menu and
gamepad mode invalidate the frame. A fresh frame reseeds from head yaw.

Charger pull uses fixed acquisition axes and raw controller displacement.
Head/body yaw or translation cannot manufacture pull distance. Epoch loss,
tracking loss or controller-role replacement cancels the pull until release.
Existing grab bounds, .18m pull/.10m direction thresholds, dispatch ordering,
charger pump/gauge animation, camera, weapons, watch and laser code unchanged.

Performance audit: reuse existing compositor poses and input role result; no
new runtime queries, pose-array copies, allocations, GPU passes/readbacks or
per-frame logs. Small locked snapshots/trigonometry added; no measured frame-time
comparison or AMD/headset compatibility claim. Existing renderer costs remain.

Verification: 21,995 body/ownership/adapter checks, 2,696 stereo mount/attachment
checks, 3,760,128 charger input policy checks plus repeat/unknown cases, 559 laser
space checks and 112 native body-turn checks passed. These are CPU checks, NOT
live visual approval. Development DLL builds. Required user check: stationary
torso/glances, large turns and stick turn, pickup after turning, use/return, and
existing mask/filter reach. No repetitive isolated game run: its fixed-forward
HMD cannot establish physical yaw comfort. Five-minute pilot limit still applies.

User amended the weekly-usage stop threshold to 5% remaining for continued work.

## Historical audit

## Outcome

Latest user calibration preference (2026-09-27): defer until all equipment is ready;
enter a VR-menu Calibrate mode, then grip/drag each item into position, potentially
using right grip. Keep calibration interaction distinct from normal item use and
save item-local offsets in the shared body frame. Automatic-startup charger now
appearance-approved, slightly low; no new offset selected.

Independent equipment yaw is possible without changing the camera. It is not a
mesh repair or an actual tracked torso pose. User subsequently APPROVED common
orientation for all capsule equipment and replacing selection gestures with direct
grabs. EquipmentBodyFrame.h now implements the offline foundation (7,012 checks),
but no runtime orientation change has been integrated or deployed. Current build
and the separate renderer-diagnostic request are recorded at the top of
NATIVE_VISUAL_REPLAY_ISOLATION.md; appearance approval is not runtime acceptance.

## Proven source behavior

- VRPose.cpp:GetHolsteredChargerVisualTransform uses the normalized horizontal
  projection of the HMD right axis. Anchor is (0.05,-0.66,0.18) metres, plus pull.
  Thus the current waist frame turns directly with headset yaw.
- GetLeftHandBodyLocalMeters uses the same construction for charger AND filter.
  IsLeftHandNearWaist separately duplicates this construction for gas-mask hip.
- Charger acquisition bounds are x[-.12,.22], y[-1,-.32], z[0,.55]. Mask bounds
  are x[-.60,-.18], y[-1,-.45], z[-.32,.32]. Filter bounds are x[-.38,.22],
  y[-.34,-.10], z[-.58,.12]. Filter/charger already have a small overlapping
  vertical interval; do not describe all original volumes as disjoint.
- UpdateControllerInput gives charger first priority, then mask, then filter,
  then flashlight. Changing only charger coordinates can steal mask presses.
- UpdateNativeChargerGesture subtracts start and current body-local positions,
  completing at distance >=.18m and either upward or forward delta >=.10m.
- HackerDXGI calls UpdateVRPose before UpdateControllerInput, followed by motion
  aiming and camera override. An equipment frame must not change camera, game
  body-heading, weapon/watch/laser transforms or calibration implementations.
- Both recenter paths increment sControllerRecenterGeneration. Tracking-origin
  recenter deliberately retains game body heading to avoid a historical shot-ray
  regression. Do not repurpose that heading for physical torso estimation.

## Exact geometric counterexamples

Calculated from the current bounds and thresholds, not observed headset bugs:

1. A charger-frame hand at (-.10,-.66,.30)m is inside the charger volume. With a
   20-degree relative yaw, its coordinates in the old headset frame can become
   (-.1965753,-.66,.2477058). That point is inside the existing mask volume and
   outside the original charger volume. Charger-first arbitration would newly
   intercept this mask press if only the charger frame changed. Twenty degrees
   is a counterexample, NOT a selected follow threshold.
2. Holding a hand stationary at initial (.20,-.66,.05)m while its measurement
   axes rotate 60 degrees can produce dx=-.1433013, dz=.1482051, distance=.2061553m.
   These satisfy the existing pull-completion test without a physical hand pull.
   A new yaw state must not merely be substituted into that subtraction.

Horizontal mapping used: x'=cos(a)*x-sin(a)*z;
z'=sin(a)*x+cos(a)*z. These examples require no game or GPU assumptions.

## Approved direction; integration still pending

One consistent body-equipment frame for every capsule item is now authorized.
Direct grabs of visible objects replace selection gestures. Mouth/temple actions,
if retained, are distinct from equipment selection. Do not use charger-only
exclusion against old mask/filter zones: that would clip the new grab region.
Retire old selection dispatch as functional physical replacements become available.
Do not silently disable equipment that has no replacement yet.

Implemented offline: frame orientation follows only angular excess beyond an
explicit deadband; all item anchors use the same invertible tracking transform.
Frame origin is still supplied by the adapter: head-based translation is a proxy,
not proven capsule/pelvis tracking. No comfort angle has been selected for release.
Direct Grip consumes a caller-supplied item hit, owns one item until release, and
requires release after invalidation. It does not implement geometry hit testing,
native action dispatch, hand attachment, animation or throw/stow behavior. Its
optional displacement uses frozen grab axes and tracking-space hand differences;
there is NO old pull threshold in this direct-selection policy.

After scope approval, design and test the equipment frame independently first:

- A shared cached snapshot for visual and acquisition paths, updated once per
  valid pose; no extra pose polling, render surfaces, object searches or logging.
- Explicit follow/deadband policy, with tuning labeled a UX choice rather than a
  measured torso orientation. Actual torso rotation is not known from HMD alone.
- Grab-time measurement frame preventing axis motion from manufacturing a pull;
  handle tracking loss, recenter, loading, menu and held-button cancellation.
- Preserve software-turn semantics in tracking coordinates; verify lifecycle and
  renderer/input snapshot ownership before integration.
- Test wraparound, pitch/roll degeneracy, invalid poses, recenter, different update
  rates, gesture arbitration and stationary-hand head motion. Existing camera,
  watch, laser, native charger pumping and gauge paths must stay unchanged.
- The current fixed-forward synthetic headset cannot certify waist motion or
  comfort. User headset review is still required after a supported candidate.

Separate prerequisite: diagnose 56 phase rejections in the latest appearance-
approved preview receipt. Do not combine a rendering-source guess with yaw work.

2026-09-30: User requested more head-turn freedom. Shared follow thresholds now 55/35 degrees (formerly 45/25); response remains 6/s. Build and body-policy checks passed; headset comfort acceptance pending. Package: Builds/equipment-defaults-follow-20260930.

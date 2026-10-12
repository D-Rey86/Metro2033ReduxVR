# Controller grip attachment investigation

Status: experimental implementation on `codex/controller-grip-attachments`, based
on `e2ae95c`. The pose producer and hand consumer remain separate, default-off
build options. Grip-local calibration has passed private Index/Vive qualification;
the startup/recenter gate correction has passed the private Vive recenter replay.
c47-controller-grip-cache-recovery-01 passed the private rotation/recenter
replay and is installed for a later physical hand-fit check. The separate c48
native weapon-draw investigation is archived and its private source removed.
Dustin requested a pause; no game/private runtime remains. This is **not a
completed public hand/weapon alignment release**.

Dustin reported that c42 moved the right hand off his controller. Its private
rotation qualification did not establish physical alignment. c41 remains the
last user-accepted build; c42 must not be described as user-accepted.

## Cause and coordinate contract

Existing placement reads raw OpenVR device transforms and captures a rotation
anchor after tracking settles. The normal left hand also captures an authored
controller-local basis. Those startup orientations and personal calibration
defaults participate in placement. Correcting an orbit around the controller
does not establish a common anatomical controller reference.

The new producer resolves named render-model components through
`GetComponentStateForDevicePath`, using `/user/hand/left` and `/user/hand/right`.
No action manifest, bindings or inputs are changed. The runtime's
`mTrackingToComponentLocal` is the attachment frame. `handgrip`, `openxr_grip`,
`openxr_handmodel` and `tip` remain distinct charts; there is no implicit aim/raw
fallback pretending to be a grip pose. Unsupported mappings retain legacy
rendering.

The installed SteamVR census contained 46 models with static `handgrip`
components, 30 with `openxr_grip`, and 38 with `openxr_handmodel`. The hand trial
uses `handgrip` explicitly. This is local runtime coverage, not proof that every
public controller driver supplies an equivalent component.

The native anatomical mount derives from the audited normal hand bind rigs in
`Builds/hand-analog-grip-20261006/authored-endpoints-01`. Native +X follows the
fingers; the thumb side is right +Y/left -Y; native closed-finger tracks establish
+Z as the palm-facing side. SteamVR's hand convention uses fingers -Z and palms
inward. The model/tracking chart contains one handedness reflection. Runtime
device and component poses must remain proper rigid transforms.

The reference point is the existing geometry-audited syringe/throwable grip,
mirrored for the left hand. A posed palm skin transforms the measured bind mount.
Scale is applied around that grip point. Head and controller transforms come
from the same existing render-pose array; the shared first-eye correction is
undone once. No startup orientation defines the trial's final mount.

Sources: [Valve hand skeleton](https://github.com/ValveSoftware/openvr/wiki/Hand-Skeleton),
[render-model attachment contract](https://github.com/ValveSoftware/openvr/wiki/Render-Model-Reference),
[UEVR OpenVR runtime](https://github.com/praydog/UEVR/blob/master/src/mods/vr/runtimes/OpenVR.cpp).

## Trials and evidence

Heavy artifacts and fresh 44-file baseline receipt:
`H:/MetroVR-private-work/controller-grip-20261012`.
Retail executable SHA256:
`183EF65212E351C55A2832C3F3C8B04616B153697913D33B1E27683163F14E15`.

- c43-grip-pose-producer-02 DLL:
  `DD73E0B1D1EC2661BBD659D1E0412018AB500D3BE69929C7F2AEFCE5938C97A1`.
  Private Touch profile, 547 rows/4,376 pose comparisons. Raw device times
  measured component agrees with published poses within 5.44e-8. No visual
  consumer in this artifact.
- c44-controller-grip-hands-01 DLL:
  `90BACF3C72154309E43ADCED7B9A440E1B0DA5797E26ADA1D0775901E28C40AB`.
  Hand grip points reached the requested frame, but the unposed watch parent
  produced a visual wrist regression. Rejected and baseline restored before
  further code changes.
- c44-controller-grip-hands-02 DLL:
  `DF1F95DFAB18E666FD1C00E36B754340AC7BEE6415A8C0C7D77585E7C790FBDC`.
  PDB: `ABDD70794ED5A6EAEFA3A5BDB50C5979CCFF1049DEFA16AF1AFD2F9C54BF9F51`.
  Source hashes in the candidate directory bind the production source to this
  artifact. Both new flags, articulated hands, shared body grabbing, holstering
  and physical-throwable infrastructure enabled; test harness/native throw trial
  disabled.

The watch regression was traced to a chart mismatch, not corrected with an
offset guess. The established hand and watch parents have identical linear
parts and pin posed/bind wrist landmarks to the same target. Therefore the
watch's exact relative parent is `[I, posedWrist - bindWrist]`. The corrected
consumer preserves that relationship under the new absolute hand parent.

`hand-touch4402-qualification.json`: 677 stable rows across neutral and
plus/minus 0.6-radian yaw, pitch and roll. Input-transition rows are excluded by
controller-pose equality, not by observed output. Maximum grip-point error is
1.13e-7 metres left, 7.74e-8 right. Controller grip-relative parent variation is
below 1.55e-7. Watch relative-parent error is below 7.44e-8; final watch relative
variation is below 1.83e-7. Both-eye captures were inspected.

Right-hand body pickup/carry/rotation/cancel checks passed for knife, regular
grenade and syringe. The grenade armed, its native fuse remained visible during
rotation/movement, and cancellation consumed no stock. Syringe ownership used
the right-hand route and its count remained five. The first syringe probe
targeted the lighter slot due to an observer-script enum error; correcting the
script to `EquipmentLayout::Syringes` resolved it without production changes.
These checks do not qualify injection, actual throwing, every left-hand item,
or every level profile.

Pure tests: 24,000 grip/chart/startup/tracking cases using 320 measured runtime
component fixtures; 6,426 anatomical mount/scale/skin/first-eye/watch cases.
These do not establish physical headset fit or GPU performance.

Private Metro exited through Quit Game. The owned private runtime was checked
against its null HMD identity and stopped. All 44 fresh baseline files were
restored and hash-verified, including saves, normal runtime settings, calibration,
layout, eight held-item rigs and installed DLL/PDB. No private session remains.
`restoration.json` records this state. Do not restore user settings from older
task receipts.

## Scope and remaining work

The trial covers normal and audited late-visible free hands. It retains legacy
paths for charger, journal, prologue, other late-game skeletons, gamepad mode,
left-handed mode, invalid tracking and missing/malformed components. Those paths
have not all been requalified. Since c46, a completely validated normal left-hand
grip mount bypasses the legacy startup-settlement gate; unsupported paths retain
their previous admission conditions.

The anatomical default does not apply old head/raw-controller hand offsets.
c45 added grip-local menu calibration and separate versioned persistence.
Existing calibration files remain preserved and are never reinterpreted.

Weapons have not been migrated. Their existing raw-controller aim tilt and
barrel biases remain intact. Replacing only their rendering pose would risk
misaligning sights, shots, laser and muzzle effects. Derive model grip and barrel
frames per admitted weapon profile, then make rendering and shot direction
consume the same measured transform before enabling that consumer.

A real-controller census and physical fit check are compatibility checks, not
prerequisites for independent implementation. Dustin corrected the decision to
stop for Galaxy XR input: the design must be universal and authorized unattended
work must continue. There are no Galaxy XR-specific default offsets. Private
profiles cannot certify a real driver, but calibration, startup/recenter behavior,
other controller profiles and weapon investigation can proceed without him.

Continue qualification of additional skeleton/controller paths and migrate guns
with shared sight/shot transforms. Real physical fit checks
remain part of eventual release qualification across available hardware. Keep
AMD/NVIDIA compatibility and frame-time consistency checks in that qualification.

## Runtime cost

Role indices reuse existing controller-state polls. Model properties/component
states resolve once and are invalidated on device/model events. Temporarily
unavailable properties retry no more than once per second. Per-frame publication
uses fixed-size stack matrices and a small SRW-locked snapshot. Consumers reuse
existing palette readbacks. No new GPU readback, camera, query, render target,
object scan, heap allocation, manifest mutation or per-frame log was added.
Actual frame-time cost has not yet been measured on real VR hardware.

## Continuing work after the hardware-gate correction

ControllerGripCalibration.h now supplies identity defaults and cached grip-local
corrections for either hand. Separate versioned storage rejects old raw/head-space
files, future versions, truncation and nonfinite/out-of-range data. Applying one
hand saves only its committed preview, preserving the other hand's unsaved state.
Atomic file replacement and a separate save lock keep disk writes out of the
render snapshot lock. Initial loading runs on the existing input path once.

The advanced menu keeps weapon calibration while armed and presents the free
right-hand controls while the qualified grip hand is rendered. Left-hand controls
use grip-local storage only on the qualified new path; unsupported legacy paths
retain their own files. Both new pose and hand flags remain default-off.

24,000 additional controller-profile/local-calibration cases and storage rejection
cases passed. c45-controller-grip-calibration-02 built with 57 source hashes.
DLL: 3A2F3903E0842834D161C265E4B1FB4C4F66369D2CA4D59AE24EF453631B3A58.
PDB: D48EB7A5CD87DBF65D209DA1BC1CB10A14A8E84AAB5D28A3ACDB2ECB06F1EB00.
The qualification results below supersede this candidate's initial in-progress
status; they do not establish real hardware physical fit or public acceptance.
The extended baseline-calibration-receipt.json covers 46 paths including both
new calibration filenames and preserves the original 44-file snapshot.

### Calibration/profile qualification before the startup correction

c45-02 passed the private Index default and calibrated rotation runs (618 and
617 stable rows); maximum grip errors stayed below 1.22e-7 metres and mount
variation below 1.76e-7. The menu presented RIGHT HAND OFFSET while holstered
and WEAPON OFFSET after drawing the weapon. One-hand Apply did not commit the
other hand's preview. Menu capture used the existing OpenVR overlay image API,
not a new game rendering resource.

After a process/runtime restart into the Vive render-model profile with digital
grip input, both saved previews/committed offsets loaded exactly. 617 stable
rotation rows stayed below 1.19e-7 metres grip error and 1.95e-7 mount variation;
watch relative variation stayed below 1.49e-7. Stock remained 3/2/0/4 throwables
and five syringes. This is profile/API qualification, not real hardware latency
or physical-fit acceptance.

The recenter input experiment then proved a remaining legacy gate: origin changed
to 1 while both new grip samples were valid at frame 105320. The right hand
published origin 1 immediately; the left kept origin 0/frame 105315 through
frame 105329, reaching origin 1/frame 105333 roughly 0.16 seconds after reset.
RecenterAiming clears sLeftHandAnchored and sLeftHandSettle; the left renderer
requires GetLeftHandRotationDelta and GetLeftHandTranslationDelta even on its
new absolute grip path. GetLeftHandRotationDelta returns false for its first
30 settlement polls. This gate is unnecessary once the component, palm model
mount and coherent head pose are qualified.

The baseline was restored before changing that gate. Owned Metro exited through
Quit Game and the owned private runtime stopped. All 44 original existing files
were restored/hash verified. The generated v1 calibration file was preserved
in H:/MetroVR-private-work/controller-grip-20261012/archived-calibration4502.txt;
both new calibration filenames are absent from the game folder as before the
experiment. restoration4502.json records the 46 protected paths and zero sessions.

### Qualified startup/recenter gate correction

c46-controller-grip-startup-02 DLL:
5D3E7084A357A555BA68A69F1CEF37ABAFCD503C4B971561247CC2FE09D4504F.
PDB: 7C47CC6F8AA00F16286FC56E3CC50070AFEC54195B9E91B35E80C156DB65D3FE.
All 57 compiled production source hashes matched. The complete absolute grip
parent is validated before bypassing the left legacy settlement gate. Legacy
basis capture still requires its original valid deltas, so an early canonical
frame cannot contaminate later fallback rendering.

In recenter-vive4602.jsonl (1,351 read-only rows), both hands published origin 1
at frame 109910, the first observed frame with the new origin. No row contained
a valid new-origin grip with an old-origin hand. Maximum hand-pose age afterward
was one frame. This replaces c45's approximately 0.16-second left-hand delay.
The separate freshness report includes all transition rows; the transform
analysis does not hide a delayed publication by rejecting stale samples.

Across 1,348 stable recenter rows, grip-point error was below 1.04e-7 metres,
mount variation below 1.36e-7, watch hierarchy error below 3.81e-8, and final
watch-relative variation below 9.43e-8. The preceding default rotation replay
passed 545 stable rows; both-eye captures show the hands and retained wrist
watch. Native stock stayed 3/2/0/4 throwables. These are private API/chart
measurements, not real-controller latency, physical fit, or GPU performance
acceptance. Gun migration and unsupported/special skeleton coverage remain.

### Actual controller metadata and bounded cache recovery

Dustin supplied the optional normal-runtime Ready on October 12. The read-only
components-galaxy-normal01.json census completed in under a second without
inputs, events, bindings, manifest changes, game launch, or runtime restart.
His connection presents oculus_quest_plus_controller_left/right and oculus_touch
controller type. Both roles supply valid static handgrip, OpenXR grip, handmodel
and aim components. Eight measured matrices passed 600 composition/startup/
tracking/chart cases. No brand-specific offset was copied into defaults.
The normal-runtime census resolves static handgrip components on 48 model names,
including Touch, Index, Vive, PSVR2, Pico and Focus3 aliases. That is metadata
coverage, not physical acceptance for every controller or third-party driver.

The exact production provider, compiled against a deterministic API boundary,
reproduced a cache defect before source mutation: advertised component queries
returning false once never recovered without an unrelated device event. The
provider now retries unresolved advertised queries at most once per second,
preserves other resolved static components during those retries, and clears
all old charts on device/model invalidation. 29 cache/recovery/origin/tracking
checks and 10,000 steady frames pass; resolved frames perform no new component
query or property enumeration. Malformed/dynamic data still rejects explicitly.
The runtime-boundary fixture is Tools/test_controller_grip_runtime.cpp.

c47-controller-grip-cache-recovery-01 DLL:
710143B25A728AD811BFD4FD530E44E8E563D24A9FD06E0E6B7F970430E19E3C.
PDB: 621D47A3B2A4761BC562F86A4ACD50EFCD3B965410F15D4623C83F28EF6FD409.
Build succeeded with all 57 compiled source hashes matching. Its live Metro
qualification is still in progress; transient driver behavior is modeled at
the exact API boundary, not claimed as a reproduced Galaxy XR hardware fault.

Subsequent c47 live qualification passed 536 stable rotation rows: grip error
below 1.13e-7 metres, mount variation below 1.55e-7 and final watch-relative
variation below 1.83e-7. Stock remained 3/2/0/4 plus five syringes. Both-eye
captures were inspected. The new normal-runtime census supplied 336 static
component fixtures and passed 25,200 composition/chart cases.

The 1,349-row c47 recenter recording published both new-origin hands at frame
81415, the first new-origin input frame. One read caught that input frame before
its hand draw (previous hand frame 81413/origin 0); the following observation
already contained hand frame 81415/origin 1. Preserve that transition row in the
freshness report: publication is not atomic across all input/render structures.
There was no sustained settlement delay. 1,345 stable rows retained grip/mount/
watch invariants. This is a render-frame result, not sub-frame latency proof.

c47 Metro exited gracefully and all 46 latest-baseline paths were restored and
hash verified before private c48 instrumentation (restoration4701.json). The
owned private runtime was retained for the next experiment. The exploratory
post-frame palette-map reads are not authoritative draw captures: Metro reuses
the game palette for other objects, and the private left-hand palette's untouched
right region is a raw pose, not proof of what the native right draw consumed.
c48 copies the existing raw/uploaded CPU caches and native instance at the actual
admitted right-hand and exact SMG/revolver body draws, at most 256 records. It
does not change attachment arithmetic or add GPU readbacks. Its temporary source
and probe are preserved on H: and must be removed from production afterward.

The c46 default-off build/link also passed (DLL 3485C994741F324879690BC29E740ED235855AE1FB07D4D1FC4BE41E7E8F3446).
The later cache edit is confined to the excluded feature include.

When Dustin opened normal SteamVR, private clients refused its non-null HMD;
no simulated input was sent. Metro/private runtime had exited. Both game
binaries were restored/hash verified, and all protected game/save/calibration
paths matched the baseline. The only changed original path was his current
normal steamvr.vrsettings; it was preserved. After his runtime closed, a fresh
baseline-after-user-normal-receipt01.json retained that settings revision before
starting the next authorized private experiment. Never restore the older normal
settings over his newer state. Current owned runtime/process records are in
owned-vive4701-processes.json and launch-vive4701-game.json.

### Paused checkpoint after the bounded weapon capture

weapon-draw-vive4801-smg.bin contains 128 paired right-hand/SMG frames. The hand
is drawn first in each pair. Both native instance matrices match; all raw and
uploaded 3,856-byte palettes are current at the exact draw, and their copied
values match. The gun-root-relative anatomical grip varies up to 4.89e-4 in
rotation coefficients and 1.56e-4 metres in translation during this idle sample.
This establishes a current-frame common-parent opportunity; it does not establish
an exact static grip offset or qualification across other guns/animations.
No gun attachment, shot direction or effect arithmetic was changed.

The diagnostic Metro exited gracefully; exact owned private runtime processes
were stopped. The request marker was preserved by archival. All 47 latest
baseline paths were restored/hash verified (restoration4801.json); the 16 private
source insertions were removed, restoring HackerContext.cpp byte-exact. Then
qualified c47 DLL/PDB were installed for the later physical hand check. The
installation receipt verifies only those two binary paths differ. Existing
saves/calibration/layout/rigs and newer normal SteamVR settings remain unchanged.
No game/runtime remains. Dustin said "I'll do it later. Pause for now"; work is
paused until he asks to resume. Gun integration and remaining qualification are
still outstanding; no universal public-release acceptance is claimed.

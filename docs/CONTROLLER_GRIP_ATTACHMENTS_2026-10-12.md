# C104 update (2026-10-15)

Dustin's -5.40 degree common gun pitch is now embedded for users without an
override. Existing absolute saved corrections remain unchanged. The supplied
27-second video confirms a right sleeve dropout while the hand/weapon remain.
Dustin says all outfits are affected; no IK fix is claimed. New private reach
checks did not reproduce it; normal-VR capture is pending. See the current
`docs/AI_HANDOFF.md` for artifact hashes, precise evidence limits and capture.

---

# C103 checkpoint: common gun aim frame; right-arm reproduction pending (2026-10-15)

This supersedes the C98 gun-alignment claims below. Dustin rejected C98 because
switched guns did not point straight and reported the right arm disappearing
at extreme wrist rotations. Do not call C98 accepted or universally correct.
Current branch remains `codex/shared-gun-alignment`; accepted IK baseline is
`50db42c83365a8298e00f62e21be13d6911d0ebc` (C92).

## Measured cause and resulting contract

- Rested native gun instance parents share view axes, but posed palms have
  different rotations between guns. C98 mapped those different palm rotations
  onto one controller palm, thereby rotating each gun differently. Its numerical
  tests checked that mapping, which was the wrong invariant for gun alignment.
- C103 reads the cached named Aim/tip orientation and puts its origin at the
  calibrated HandModel palm. Missing HandModel uses the named OpenXR grip, then
  handgrip origin; hand calibration is never reinterpreted in those other spaces.
  Native palm translation locates the authored grip point. Native palm rotation
  no longer defines the gun's aiming zero. There are no controller-name angle
  guesses, captured startup angles or new per-gun placement tables.
- Existing support steering still rotates around the primary grasp point.
  Support acquisition now also uses the named grasp fallback when a controller
  has no HandModel component. Existing contact dimensions/latch/release remain.
- ALL GUNS OFFSET/APPLY ALL GUNS now stores one aim-local correction about that
  grasp point in `vr_weapon_aim_v1.txt`, strict `METRO_WEAPONAIM 1` format.
  C98's palm-local file is incompatible and is left untouched, not migrated.
  Legacy per-gun and accepted hand/body/watch/shoulder files remain unchanged.
  Left-handed mode still retains the existing legacy base placement; its shared
  trim now uses the weapon hand's named aim frame. No new native left-handed
  mount or claim of full left-handed arsenal qualification is made here.

## Artifact and qualification

Evidence root: `C:/Users/Dustin/.codex/tmp/metro-gun-switch-roll-20261015/`.
Installed candidate: `candidates/c103-shared-grasp-support-05/`.
DLL SHA256: `C4EE364B346630127658E90E22A1984F6715DA5FD88206719DD5417F820C64FF`.
PDB SHA256: `E4C8DED2A56206B5120A3AC2070CDE5BF5D15CB1947C45E8AF07776BC69DBBD8`.
Release x64; shared/physical/IK/controller-grip/controller-hand features enabled;
throw trial, harness and diagnostics disabled. All 93 sealed build inputs match.

- Mount tests pass 9,953,190 checks over 96 runtime aim fixtures and 202,176
  barrel/support/scale cases. They compare the actual barrel axes and test
  independence from arbitrary native palm rotations, support and first-eye
  correction. Embedded legacy checks pass 11 profiles/82 meshes/hand/watch/journal.
- Private runtime testing covered SMG, revolver, Shambler, and D6/Helsing; Normal,
  Opening, Armory and Late outfits across this candidate series. C103 final DLL
  specifically passed Opening and Normal plus both metadata routes (Touch-like
  palm metadata and legacy Vive-like handgrip+tip without HandModel).
- Final Touch-profile C103 read-only samples: SMG 164, revolver 270, settled
  Shambler 105, roll sweep 334. Actual submitted gun parent, not only computed
  affine, agrees with the target after first-eye correction. Maximum settled
  rendered-angle discrepancy is below 0.000015 degrees; both IK masks remain 3.
- Shambler equip capture deliberately includes its native roughly 5-degree
  transient tilt at seconds 2-6. The strict constant-barrel check flags those
  animation rows. They are not counted as settled alignment passes; subsequent
  idle capture passes independently. Native equip animation was not flattened.
- C103 legacy profile: idle 66, support/fire/release 203, near-face wrist poses
  470, Opening 265 qualified snapshots. Actual rendered direction is checked.
  Two-hand acquisition, steering and release were observed; firing produced
  the native muzzle flash. Early Frontline authored-animation-only C101 capture
  is excluded; C102 after the opening completed has 96 qualified Armory samples.
- These are private runtime and numeric results, not a guarantee of every
  physical controller driver, all weapon variants, visual comfort or AMD/NVIDIA
  performance. No new GPU readback/camera/physics query, object scan or per-frame
  logging was introduced in production. No new hardware performance claim.

## Right arm: unresolved human reproduction

No IK solver, twist policy, fit, shoulder or watch source changed in this work.
Private armed/holstered wrist sweeps, full roll, combined axes, near-face poses,
and final C103 roll samples did not reproduce a tracked arm-only disappearance.
An offline probe using the actual solver/twist and captured reference passed
52,920 poses per side; that alone does not prove runtime visual correctness.
Forced right tracking loss hides the entire right hand AND arm, then restores
both when valid; it is not evidence for the reported arm-only failure.
Do not weaken tracking/ownership gates or invent a twist adjustment from this.

`capture_hardware.ps1 -Seconds 60` in the evidence root is ready, exact-C103
hash guarded, read-only, and smoke-tested against the final private process.
It records raw controller validity, named attachment frames, native gun parent,
IK ready/target/twist and outfit state without launching/controlling the game.
Next requires Dustin physically reproducing the disappearance in normal VR.
An async question asking armed/holstered state and chapter is still pending.
Do not promise the arm issue fixed or universal physical correctness beforehand.

## Preservation

Fresh `baseline.json` protects 61 entries, including current user saves; do not
restore the older shared-guns task's entire baseline over newer user data.
`final-install-restoration.json` verifies 59 protected nonbinary entries and
C103 installed binaries; all private Metro/SteamVR processes are closed.
The temporary shared trim was archived, so the user starts at the new identity
weapon correction. C92 accepted-IK rollback remains in the previous evidence
root (`29-d3d11.dll`, `30-d3d11.pdb`); fresh C98 backup is in this task root.
Closed large logs/captures/intermediates are compressed with SHA256/round-trip
receipts. Only regenerable retired link caches were discarded with a manifest.
No GitHub publication was performed. Gun reminder remains paused.

---

# Shared gun calibration integrated (2026-10-15)

C98 is installed on `codex/shared-gun-alignment`, after Dustin accepted C92 IK.
The archived native gun investigation is now integrated into the armed rendering
path. The older "not integrated" statements below are historical. Hand alignment
remains accepted; physical gun fit/aim is awaiting the normal headset test.

## Using the calibration

With a gun drawn, open the VR menu (hold both stick clicks for one second),
select **Advanced**, and adjust **ALL GUNS OFFSET** using the existing stick
controls. **APPLY ALL GUNS** saves the six values for every gun. Switching guns
never selects a separate calibration. Values preview immediately; Apply commits
them. **RESET ADVANCED** clears previews; Apply is still needed to save offsets.
When holstered, this column returns to the separate **RIGHT HAND OFFSET**.
The left hand controls remain independent.

The new file is `vr_weapon_palm_v1.txt`, with `METRO_WEAPONPALM 1` followed by XYZ
metres and pitch/yaw/roll radians. Identity defaults are embedded. The parser
rejects malformed, non-finite, out-of-range, future-version and old-chart data
before accepting any value. Apply writes a temporary file, closes it, then
atomically replaces the committed file; unsuccessful writes do not commit the
cached saved state. Existing `vr_weapon_calibrations.txt` remains unchanged for
legacy placement, mesh membership and compatibility. Its personal offsets are
not used to define the admitted native palm mount.

## Why one calibration works

The old weapon path combined raw-device/startup orientation, a fixed aim tilt
and large individual gun offsets. Simply sharing those offsets would not share
the anatomical grip: captured native SMG, revolver and Shambler palms differ.

For each admitted native hand draw, the existing CPU palette and instance
shadow provide its unmodified posed palm. Normal/Armory/Late/Opening use right
palm rows 105/111/126/117 respectively. Geometry routing admits the appropriate
outfit before private hand palettes or IK are applied. The gun parent maps this
native view-from-palm into the same `openxr_handmodel` chart accepted for hands:

`headPalm = inverse(trackingHead) * trackingHandModel * handLocal * gunLocal`

The native palm inverse gives the weapon affine. The model/tracking reflection
is applied once, then tracking world scale, scaling about the palm, and the
existing support rotation. The shared first-eye offset is subtracted before
view correction is cancelled, exactly as in the accepted hand mount. All gun
pieces use that parent. The existing effects consumers receive its final
WeaponParams; canonical reticle and redirected projectile direction use the
same linear transform. Existing projectile-origin and spread behavior remains.

Support acquisition uses the mounted palm and actual barrel axes instead of the
old fixed controller tilt. It retains the prior 8-42 cm forward / 10 cm side/up
half-width box. Once acquired, the established support-vector constraint stays
latched until release. The shared correction does not move free hands, held
equipment, authored performances or gamepad viewmodels. If named palm data is
absent, the legacy base remains and receives the shared local correction through
the available weapon-hand frame. Left-handed mode retains its existing base
and uses the left weapon hand for that correction. These compatibility paths
are not a new universal native left-handed mount qualification.

## Qualification and limits

The exact final DLL is
`7C9D206647A4801153CCCD3D775E30F51A1DF0A77C22084CB6155EC1967909E9`.
Evidence root: `C:/Users/Dustin/.codex/tmp/metro-shared-guns-20261015/`.
`c98-qualified.json` and `c98-final-cross-gun-calibration.json` record:

- Final-artifact SMG, revolver and Shambler each reach the common palm with the
  same saved X +4 mm / yaw +0.4-degree adjustment, including after restarting.
- Normal, Armory/Frontline, Opening/Prologue and Late/D6 outfit paths pass. The
  D6 checkpoint includes the Helsing; Frontline includes the native rifle.
  Authored ladders/get-up phases remain native and are excluded from gun-pose
  measurements until control returns.
- 876 consistent frame/controller/native-palm/dispatch samples pass. Numerical
  agreement below 1.4e-7 m proves composition, not real controller fit.
- Three-axis controller rotation was checked in C95; the same mounting math is
  retained in C98. C98 support acquisition/steering/release, native muzzle flash,
  IK-off, preview reset and full feature-off compilation were checked. The
  independent holstered hand menu was checked in C95 and its code is unchanged. Physical iron-sight accuracy remains for the user.

The implementation uses runtime metadata, not a Samsung or other device-name
whitelist. Testing 80 runtime palm transforms is not evidence that every public
PCVR driver publishes the same semantic chart. Missing metadata keeps the
compatibility path. No new NVIDIA/AMD-specific rendering resource or API was
added; actual AMD hardware and a complete playthrough of every gun/attachment
were not available. No formal performance acceptance is claimed. The hot path
adds cached CPU matrix work and reuses existing palette/shadow/dispatch data;
there are no new GPU readbacks, cameras, physics queries or per-frame allocations.

The immediate C92 rollback, latest saves and settings were preserved. All 55
baseline paths were restored before installation; only DLL/PDB differ at finish.
The private test adjustment was removed, so the first normal session starts at
neutral shared gun calibration. Game and owned private SteamVR are closed.

## Reproducing the numeric test

From the repository root in a Visual Studio x64 tools shell:

```
cl /nologo /std:c++17 /EHsc /O2 /W4 /WX /Fe:weapon-mount-test.exe Tools/test_controller_weapon_mount.cpp
weapon-mount-test.exe
```

The two small fixtures in `Tools/fixtures/` contain numeric transforms only:
`weapon_native_palms_20261015.bin` has a little-endian uint32 count (3), followed
by three row-major float32 3x4 native palms from the stable C93 SMG/revolver/
Shambler captures. SHA256:
`2289B067145833FB9AEF4FEE308E8171BE4002FA60EC28B4ACD94DA36CE22A85`.
`runtime_attachment_components_20261012.bin` has count 336, then records of uint32
Space and twelve float32 component values. The test selects its 80 HandModel
records; the other named spaces remain distinct. SHA256:
`B1FC2323962DE8E200202923F6E8B5E2493025B2220A48ACA83BB7D1C676712F`.
No mesh, texture, save, serial number or user binding data is included.

The test also accepts two alternate fixture paths. It covers noncommuting
rotations, shared local trim, support steering/contact rejection, world/mesh
scales, first-eye composition and strict save parsing: 168,480 cases and
4,418,307 checks. This and the runtime captures support the implementation;
Dustin's physical controller feedback remains the next acceptance step.

---

# Controller grip attachment investigation

Status (2026-10-13): c47 was rejected by Dustin's physical test: holding the
controllers straight pointed both hands upward. The c49 palm-frame correction
and c50 menu correction passed private qualification. Dustin accepted c50-02
hand position/rotation: "Yep that's perfect." The pose/hand build options remain
separate and default-off. No completed universal hand/weapon release is claimed.
The archived c48 native gun investigation has not been integrated.

Dustin reported that c42 moved the right hand off his controller. Its private
rotation qualification did not establish physical alignment. c41 was the prior
accepted build; c50-02 is now the accepted hand baseline. c42 was not accepted.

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
components, 30 with `openxr_grip`, and 38 with `openxr_handmodel`. The rejected c43-c47 hand trial
used `handgrip` explicitly; c49 uses `openxr_handmodel`. This is local runtime coverage, not proof that every
public controller driver supplies an equivalent component.

The native anatomical mount derives from the audited normal hand bind rigs in
`Builds/hand-analog-grip-20261006/authored-endpoints-01`. Native +X follows the
fingers; the thumb side is right +Y/left -Y; native closed-finger tracks establish
+Z as the palm-facing side. The hand-model/palm convention uses extended index -Z and palms
inward. Pairing this basis with a grip frame was the c47 semantic error. The model/tracking chart contains one handedness reflection. Runtime
device and component poses must remain proper rigid transforms.

The reference point is the existing geometry-audited syringe/throwable grip,
mirrored for the left hand. A posed palm skin transforms the measured bind mount.
Scale is applied around that grip point. Head and controller transforms come
from the same existing render-pose array; the shared first-eye correction is
undone once. No startup orientation defines the trial's final mount.

Sources: [Valve hand skeleton](https://github.com/ValveSoftware/openvr/wiki/Hand-Skeleton),
[render-model attachment contract](https://github.com/ValveSoftware/openvr/wiki/Render-Model-Reference),
[UEVR OpenVR runtime](https://github.com/praydog/UEVR/blob/master/src/mods/vr/runtimes/OpenVR.cpp).

## Historical trials and evidence

The c44-c47 numerical checks below establish consistency with the supplied
frame, not correct physical anatomy. Their handgrip selection was rejected.
See the October 13 correction at the end before using these as qualification.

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

## October 13: grip axis incorrectly used as the extended-finger axis

Dustin's screenshot and physical report reject c47's default rotation. SOURCE:
`GetControllerHandGripPoseHeadRelative` explicitly read `Space::HandGrip` while
`ControllerHandMount` paired it with fingers -Z. SPEC: the OpenXR grip -Z follows
the tube through curled fingers, whereas palm/hand-model -Z follows the extended
index. Valve maps `openxr_handmodel` to palm_ext; their SDK describes this pose as
suitable for hand visuals. Grip and hand anatomy are different charts.

The measured Quest Plus matrices differ by 44.437 degrees in pitch. Index's
measured forward-axis discrepancy is 55.474 degrees. Neither difference is
baked into the mod. c49's hand consumer explicitly reads the already cached
`Space::HandModel` for either role. Missing palm metadata retains the existing
legacy path, rather than pretending a grip or aim frame is a palm. This means
unsupported drivers are not yet certified for automatic default alignment.

Independent native metacarpal landmarks confirm the existing bind: longitudinal,
thumb-side and palm-normal directions agree with the hand-model axes within
1.86, 6.35 and 5.92 degrees respectively. The original arithmetic tests could
not detect the wrong input chart. `Tools/test_controller_hand_reference.py`
now checks real native landmarks and includes the wrong-grip negative controls.
No model rotation or geometry-specific constant was adjusted in this correction.

Calibration now uses `vr_controller_hand_palm_v2.txt`, magic `METRO_HANDPALM 2`.
Valid old `METRO_HANDGRIP 1` files are deliberately rejected and preserved;
old local axes must not be reinterpreted as palm-local. Legacy offsets/layout
and all eight held-item rigs remain independent. A new identity default is
used when the palm file is absent. Pure storage/matrix tests passed 25,200 cases;
35 provider boundary checks include missing palm, recenter and 20,000 cached
steady frames. The existing 6,426 scale/skin/first-eye/watch tests also passed.

Only six of the 57 compiled source hashes changed from c47: two hand call sites,
the public hand-pose accessor and declaration, two calibration files, and the
hand-mount comment. Producer/cache, input, inventory, native weapon transform,
articulation and held-item geometry are unchanged. No new runtime component
query, per-frame allocation, GPU resource/readback or release diagnostic was
added. The default-off build compiled/linked successfully as well.

c49-controller-palm-reference-01 DLL:
`68560A01C1C1874D1BFCD234E78208B52D8672F8CF860E82CF1FB9178BAFF501`.
PDB: `ABE3EEBD2C9405AF314B8A260878A23E4867750FB129A8BD9CEE41E9E40D389E`.
Evidence: `H:/MetroVR-private-work/controller-palm-20261013`.
A fresh 49-path receipt preserves Dustin's current saves/configuration, including
his October 13 normal SteamVR settings. `verified-baseline-receipt.json` uses
those current files plus the last accepted c41 binaries. The initial rejected
c47 DLL/PDB are archived separately in `baseline`; do not call them accepted.

The private rotation client places the measured hand-model frame at identity
and +/-0.6 radian yaw/pitch/roll by inverting each driver's own static component,
including its translation. It uses the existing guarded null-HMD simulator API,
never actual controllers. Touch: 567 rows/557 stable; maximum palm position error
1.41e-7 m, model mount variation 1.72e-7, watch relative error 8.87e-8. Full palm
orientation (converted from the published syringe reference through its own
bind) agrees within 2.66e-7. Do not equate the syringe reference's axes directly
with hand-model axes: their rotations intentionally differ.

Touch recenter: 1,346 rows; first new-origin input and both hand publications
frame 53063. One external row caught input before the hand draw; no sustained
settlement delay. Right knife/grenade/syringe pickup/carry/rotation/cancel passed,
native fuse visible during the 12-second armed hold, stock stayed 3/2/0/4 and
syringes five. The syringe route is slot0, not a Boolean. Both-eye captures were
inspected. Physical fit, other skeleton paths and real hardware frame time are
still downstream checks, not established by these private observations.


Index c49: 567 rows/558 stable; palm position error <=1.17e-7m, mount variation
<=1.85e-7, watch relative error8.61e-8/final variation1.98e-7. Both-eye captures
passed. Its menu test independently reproduced an older input bug: three right-
grip tab changes left the right palm-local X preview at.002m despite no stick
adjustment. The fallback scanned axes2..4 without filtering scalar axis types.

c50 adds `ControllerMenuAxes::Types` and changes only VRPose.cpp fromc49.
Only joystick/trackpad secondary axes may feed horizontal menu navigation;
axis0 remains authoritative. The mask resolves while the motion-controller menu
owns input, reuses the finger producer's axis2 property result, and stays cached.
Controller replacement and tracked property events invalidate it; transient
failures retry no faster than1Hz. The private Index driver's axis3/4 are
UnknownProperty(error4), so c50-02 caches their absence rather than retrying
permanent missing controls. The measured developer census is axis-types-
index5001.txt.19 pure cases include scalar grip/trigger rejection, alternate
vector axes, absence, transient recovery and controller replacement, with20,000
steady frames without extra metadata queries. No gameplay grip binding changed.
c50-01 is an intermediate cached-absence prototype, not the final candidate.


### Final c50-02 qualification and installation

The final build is `c50-controller-palm-menu-axes-02`:
DLL `8914DA8B0967A321F629B80C9C2FF6A3F82A05B65AD1C63E2D99108B073D73DF`,
PDB `80A2634AB640A04855610473298A38231CBCC333FCCD7BDECD4253E91F43FE9B`.
Of the 58 compiled source hashes, only VRPose.cpp differs from c49 plus the new
menu header. Rendering, mounts and held-item geometry remain the qualified c49
sources (`source-scope5002.json`). The final hand-flags-default-off build also
linked successfully: DLL `0CB0446793AF0D27DEB0913539EC2E53A008FB80D576D3285AF439B9668E3C52`.

Private Index gameplay proves three right-grip tab changes leave both palm-local
previews at zero. Deliberate .002m right and left X changes Apply independently,
persist as `METRO_HANDPALM 2`, and survive another tab cycle without adjustment.
The cached secondary-axis mask remains known=28, vectors=0, dirty=false and
retryAfter=0. No repeated metadata query is needed for the absent optional axes.
See `menu-index5002-qualification.json` and its raw recordings.

With both .002m local corrections applied, 567 rotation rows/558 stable retain
palm position error <=1.23e-7m, mount variation <=1.86e-7 and watch final relative
variation <=2.04e-7. Both-eye captures were inspected. A separate 196-row grip
sweep proves gradual finger curls through 0/.25/.5/.75/1 in both hands, returning
to open. Stock remains 3/2/0/4 plus five syringes with no held item. The menu's
temporarily blocked healing observer reports zero; it returns to five once the
menu closes. This is observer state, not consumed inventory.

Metro exited through its native Pause/Quit confirmation. Only the exact owned
null-HMD runtime processes were stopped. `restoration-index5002.json` verifies
all 49 fresh protected user paths against the latest accepted baseline; generated
private palm calibration was reversibly archived, not deleted. Final installation
receipt `installed-candidate5002.json` verifies only DLL/PDB changed and the new
palm calibration is absent. Saves, normal SteamVR settings, legacy calibration,
body layout and eight held-item rigs are unchanged. No game/runtime remains.

The candidate is ready for Dustin to check the default hand position and rotation
with real controllers before calibration. Physical palm fit remains unaccepted;
private anatomical/frame checks cannot substitute for it. Missing HandModel
retains legacy behavior. Armed gun placement/aim/effects, other skeleton routes,
all-controller release coverage and real AMD/NVIDIA frame times are not qualified
by these observations. The broader native gun investigation remains archived.


### Physical acceptance: October 13

Dustin replied "Yep that's perfect" after the installed default hand position and
rotation check. c50-02 is the verified hand baseline for his physical setup.
`user-accepted-c50-02.json` preserves this acceptance with the verified binary
hashes and source commits 6c94a90/d64746b. Earlier pending-fit statements above
are historical. Preserve the candidate and take a fresh user-file baseline before
another experiment; do not restore pre-test saves/settings over later changes.
This acceptance does not certify every driver or include armed gun migration.

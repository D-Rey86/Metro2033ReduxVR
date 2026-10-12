# Controller grip attachment investigation

Status: experimental foundation on `codex/controller-grip-attachments`, based on
`e2ae95c`. The new pose producer and hand consumer are separate, default-off
build options. The current installed DLL was restored to the exact pre-task
c42 build. This is **not a completed public hand/weapon alignment release**.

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
have not been requalified in this trial. The normal left consumer still enters
through the existing startup-settlement gate, so initial frames may use legacy
placement even though its settled trial mount is independent of that anchor.

The trial intentionally evaluates the anatomical default without applying old
head/raw-controller hand offsets. It does **not** yet provide grip-local menu
calibration. Existing calibration files are preserved. Do not silently reinterpret
them as grip-local offsets or advertise the old menu as effective for this trial.

Weapons have not been migrated. Their existing raw-controller aim tilt and
barrel biases remain intact. Replacing only their rendering pose would risk
misaligning sights, shots, laser and muzzle effects. Derive model grip and barrel
frames per admitted weapon profile, then make rendering and shot direction
consume the same measured transform before enabling that consumer.

Next required evidence is a read-only census with Dustin's actual Galaxy XR
controllers awake on his normal runtime, followed by a supervised physical fit
check of a concrete trial. Private Touch render-model simulation cannot certify
the Galaxy XR driver's grip frame. The probe needs normal SteamVR already
running and Metro closed; it neither launches a runtime nor sends inputs.

After physical frame confirmation: implement separate, versioned grip-local
calibration with identity defaults and explicit menu save; complete startup and
recenter tests; qualify the additional skeleton/controller paths; migrate guns
with shared sight/shot transforms. Keep AMD/NVIDIA compatibility and frame-time
consistency checks in the release qualification.

## Runtime cost

Role indices reuse existing controller-state polls. Model properties/component
states resolve once and are invalidated on device/model events. Temporarily
unavailable properties retry no more than once per second. Per-frame publication
uses fixed-size stack matrices and a small SRW-locked snapshot. Consumers reuse
existing palette readbacks. No new GPU readback, camera, query, render target,
object scan, heap allocation, manifest mutation or per-frame log was added.
Actual frame-time cost has not yet been measured on real VR hardware.

# Physical throwable development, October 9

Work is authorized on `codex/ik-hands-collision`: gameplay pickup and physical
throwing for the knife holder and three grenade types, using either free hand.
Dustin authorized unattended game/private SteamVR launches and desktop control.
He is away and following progress remotely; do not require physical gestures
for native contract investigation.

## Installed state

The installed build remains accepted C33, DLL SHA256
`72AE63BEF5A3072B48FB2AB5EB809B05E5A23325797C08F604A1C5112A67AF87`.
No new throwing candidate is installed. Preserve all nine approved equipment
mounts and `Tools/fixtures/approved_vr_equipment_layout_2026-10-09.txt`.
The new decision core is not yet connected to gameplay or held-item rendering.
Its passing tests do not establish headset or native runtime correctness.

Private evidence is under `Builds/physical-throwables-20261009/`; native image
bytes, probes, captures and runtime settings remain ignored. `baseline/receipt.json`
preserves 36 current files. `before-direct-corrected/receipt.json` preserves
the later experiment baseline. Both failed direct and position experiments were
followed by stopping only the owned game and comparing the preserved files.
Neither comparison found file changes. Normal SteamVR paths/settings, installed
DLL/PDB, profile and equipment layout were retained.

## Implemented decision and motion core

`PhysicalThrowables.h` contains a fixed-size physical motion history, configurable
analog grip hysteresis with digital fallback, one-owner acquisition/arming/return,
immutable release snapshots and exact request acknowledgements. It reserves one
displayed item without writing inventory. Native consumption receipts prevent
double subtraction. Preheld presses, input source changes and tracking loss must
not create accidental pickup or throws; pending native releases retain ownership
until acknowledged. Velocity includes the angular contribution at the grip point.
No production pressure threshold, velocity cap or sampling window is chosen yet.

`Tools/test_physical_throwables.cpp` passed 990 checks. All 46 C++ suites passed
in `core-tests-03.log`. Coverage includes both hands/all four items, reservation,
fresh grenade arming, simultaneous grip/trigger release, interruptions, stale
acknowledgements, 72/90/120 Hz and uneven timestamp trajectories. These are
decision/math checks, not runtime, visual, collision or throwing-feel acceptance.

## Measured native contracts

All RVAs apply only to the supported executable SHA256
`183EF65212E351C55A2832C3F3C8B04616B153697913D33B1E27683163F14E15`.
Always resolve current player/equipment/objects and validate ownership; pointers
in private receipts belong to their recorded process only.

- Cached interfaces are full objects plus `0x430`. Knife interface count/getter
  are `+0x31C`/`0x1EA308`; grenade count/getter are `+0x6EC`/`0x1EA318`.
  Supported native types are knife 14, regular 3, sticky 9, incendiary 13.
- Equipment preparation `0x4FA900` plus the normal `0x502E00` commit animates
  and automatically throws. Its type argument alone does not select the thrown
  type: the new trace requested 13 and threw regular 3. Do not use this path as
  the production held-item acquisition or assume it selects the body item.
- Grenade scheduler entry is `0x35F8D0`, callback `0x35FB40`, helper `0x35FCA0`.
  `0x35F930` is a fragment, not a callable function entry. Genuine callback
  `grenade-callback-01.jsonl` established the receiver, vectors and stack flags.
  Its release helper's output slot starts with the receiver, not null.
- The first direct helper experiment failed at `0xC68`: its release output
  slot was null. The helper uses the existing slot for the clone-disabled path;
  static flow and the genuine callback identify the missing initialization.
  After restoring the baseline, `direct-corrected-01.jsonl` initialized the slot
  with the prepared object and obtained native type-13 launch with one count
  consumed, without the native animation scheduler. This does not yet prove all
  grenade fuse, collision, damage, restriction and cleanup behavior.
- Shared native ammo component `0x2626E0` performs consumption/owner setup.
  Component offsets are grenade full `+0xA50`, knife full `+0x680`.
  Shared physics launch is `0x263BD0`; its component `+0xA8` points to the full
  object, full `+0x118` retains the owner reference, and full `+0x318` is physics.
  This is a candidate seam after original native collision/filter initialization.
- `controlled-velocity-01.jsonl` changed only the exact newly prepared player
  incendiary object's velocity via physics vtable `+0x40`, native `0x753350`.
  Requested `[1,2,3]` became `[1,1.8365,3]`, then `[1,1.6730,3]`, etc., with
  native gravity and moving object positions. Immediate getter readback was zero;
  later simulation samples are the evidence. This supports linear velocity
  control, not arbitrary pose, angular velocity or production coordinate conversion.
- Knife preparation `0x4FAC40` plus normal commit was traced again with a
  private in-memory count fixture. Callback `0x366700` consumed once through
  `0x2626E0` and subsequently reached the same physics launcher. Its strength is
  the eleventh argument (float at entry stack `+0x58`). Preserve reference and
  recovery setup in that callback; do not substitute a bare count decrement.

## Rejected position assumption

Do not interpret native `0x753240`'s return as a three-float position vector.
`controlled-position-01.jsonl` exposed invalid values under that interpretation.
The owned session was stopped immediately; `after-position-probe-changes.json`
records no preserved-file changes. Trace the underlying method and return format
before another position experiment. `0x753040` forwards a three-float input through
body transforms; its full world-position contract remains unproven. Likewise,
vtable `+0x50`/`0x7532C0` is not a proven angular velocity setter.

## Desktop and private launch recovery

The private runtime uses the null HMD and exact MetroSim controller pair, with a
child-process `VR_PATHREG_OVERRIDE`. No normal registry change is needed.
The desktop helper reported `foreground window did not report a process id`.
Read-only WTS/user32 inspection instead found session 1 active/unlocked and Metro
foreground. A bounded XInput trace showed A (`0x1000`) delivered to Metro's native
poller; the mirror confirmed Continue then loading then gameplay. No mod binding
change was needed for this recovery.

After resetting the JavaScript helper session, a fresh startup capture reported
`Direct3D11CaptureFramePool.CreateFreeThreaded ... 0x887A0005`. Text-only
`sky.get_window_state` exposed the actual safe-mode dialog, including Yes/No.
Element clicking failed because coordinate geometry was unavailable; after
refreshing that observation, `sky.press_key` with `Alt_L+n` selected No. The window
changed and fresh SteamVR mirror showed normal startup. Thus native dialogs can
be handled through observed accessibility plus keyboard controls while screenshot
capture is unavailable. Do not fabricate coordinates, repeatedly retry stale
window objects, or bypass the supported computer-use API.

## Outstanding work

Complete position/orientation/physics contracts, all-type native lifecycle and
restriction/ownership controls, knife direct release/recovery, measured held grips,
controller-to-native coordinate conversion, body pickup arbitration and rendering.
Then build and privately verify the runtime adapter before installing a candidate.
The physical session should assess fit and throw feel after the mechanics work;
do not ask Dustin to supply facts that native/private traces can establish.

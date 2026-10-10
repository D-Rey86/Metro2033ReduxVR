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

## Historical native investigation (knife assumptions superseded October 10)

The initial type14 knife identification below was incorrect: it is the claymore
mine. Actual knife type0/count6EC/callback2FE3B0 is established by native inventory
UI and normal throws recorded October 10 below. Historical probes and filenames
are retained as evidence; they do not validate throwing knives.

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

Further investigation: `position-contract-02.jsonl` resolves the underlying
getter to native `0x74BDD0`. Its active-body branch returns a pointer to a local
stack result (`0x74BEE8`), which is already overwritten after the Frida call
bridge returns. Do not read that pointer as persistent data. A second diagnostic
used the proven full-object matrix translation rather than this getter:
`controlled-position-measured-02.jsonl` requested a 0.5-unit vertical shift via
`0x753040`, but subsequent positions did not show that shift. Its rotating
input/paired getter are consistent with angular motion; treating `+0x58` as a
world-position setter is rejected. That owned session was stopped and
`after-position-measured-changes.json` again found no preserved-file changes.

Static flow identifies the actual shared full-object pose setter: regular,
incendiary and knife vtable `+0x190` resolve to `0x233830`, which invokes
`0x7187D0` to update the native matrix and then forwards full `+0xC0` to physics
vtable `+0x118`. Trace this original consumer inside `0x263BD0` next. Do not
apply the rejected `+0x58` position interpretation in an adapter or another probe.

`controlled-native-pose-01.jsonl` subsequently passed the measured full-object
consumer test: within the exact new player incendiary object's original
`0x263BD0` call, `0x233830` received a copy of its original matrix with only Y
translation raised 0.5. Full-object translation immediately matched the requested
3.0147166, remained 3.0147161 in the first simulation sample, then rose to 3.0878935
under the controlled velocity. This proves that pose consumer and its physics
propagation for this object. The diagnostic offset is not a held-grip transform
or production tuning. Collision sweep placement, all types and lifecycle controls
still need verification before integration.

`knife-direct-pose-01.jsonl` then called the measured `0x366700` callback directly
with its observed strength 1, without scheduling an animation. A private empty
knife stock fixture was set to two; native release consumed exactly one and
reached `0x263BD0`. The same transform consumer accepted Y 1.3147170 and subsequent
physics samples retained that offset and followed `[1,2,3]` with gravity. This
proves the direct knife callback and initial controlled launch, not recovery or
hit damage.

`regular-direct-lifecycle-01.jsonl` released a regular grenade, consumed one,
showed gravity/bounces and settling on the environment, then a native fuse state
transition and object release around five seconds. Ignore its later raw reads
after vtable identity changed; those are not live-object evidence. Subsequent
probes must stop sampling when the recorded vtable/lifetime stops matching.
`regular-stationary-damage-01.jsonl` released the remaining regular grenade with
zero controlled linear velocity. Native player health changed from 1 to 0.001
around the fuse completion, stock stayed decremented exactly once and the target
lost its live vtable identity. This demonstrates native damage following direct
release in this private scene; it does not establish every enemy/surface case.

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

### Internal C34 native-boundary trial

`PhysicalThrowableNative.inl` is an opt-in native queue/receipt adapter, gated by
`MetroPhysicalThrowables`; body acquisition/rendering are not connected yet.
Native requests run through the existing input dispatcher, preserve original
pose producers/collision sweep and apply linear velocity only to the exact
requested new player object. The knife producer's sweep-disabled behavior is
retained pending a separate proof. Native stock is never set by this adapter.
The private `MetroPhysicalNativeTrial` linker setting retains cold queue/result
functions for direct boundary tests; ordinary builds do not enable it.

Builds 01/02 compiled; all 46 suites passed again in
`core-and-adapter-tests-04.log`. Trial 02 safely stayed uninitialized: its clone
helper byte guard omitted the measured `0x40` prefix before `push rdi`.
`c34-initialization-01.json` captures exact live bytes and zero hook pointers.
No requests ran. C33 DLL/PDB were restored and
`after-native-adapter-01-changes.json` reports no changes across the 36 preserved
files. The guard was corrected from this evidence, not from mnemonic encoding.

Trial 03 compiled, DLL SHA256
`1FBC574B626BD41590E42981D94A3B205CDD92E61A51863B1D6E71186073DE92`,
PDB `67B42C04DEEA7BF80CF7DB2C51AE3B4C3B3D75A4C7105C130A52AFEE168B6E08`.
It was temporarily installed for private tests and has now been removed.
`before-native-adapter-03/receipt.json` preserves the accepted C33 files.
Restore matching C33 DLL/PDB after this internal trial; do not present this
boundary-only build as a playable body-grab/throwing prototype.

The last private owned game launch is recorded in `launch-06.json`; private runtime
registry is `runtime-01/openvrpaths.vrpath`. Always resolve actual current PIDs
and module bases from these records/live inspection, not old probe pointers.

Trial 03 initialized once Metro began polling its controller input. Earlier
title-screen readiness zero was not an initialization failure; after input,
`cpp-native-ready-after-input-03.jsonl` recorded ready 1. In
`cpp-native-protocol-03.jsonl`, wrong-player and empty-knife requests returned
rejected receipts without consuming stock; NaN pose was refused at submission.
Regular and incendiary requests each consumed once, launched, returned the exact
request receipt and showed movement from the requested world point. Reposting
the completed request ID was refused. `cpp-native-other-types-03.jsonl` used
explicit private knife/sticky stock fixtures: both native types launched at the
requested point, consumed exactly one and returned successful receipts.

The attempted gun/NPC control in `cpp-native-gun-control-03.jsonl` observed no
shared projectile-factory calls; it is inconclusive and is not regression proof.
There is still no controller acquisition, held mesh or production world mapping
connected to this boundary. No playable throwing prototype is installed.
The owned trial game was stopped, matching C33 DLL/PDB restored and
`after-native-adapter-03-changes.json` found no differences across all 36 preserved
files. C33 remains the installed accepted baseline.

Complete position/orientation/physics contracts, all-type native lifecycle and
restriction/ownership controls, knife direct release/recovery, measured held grips,
controller-to-native coordinate conversion, body pickup arbitration and rendering.
Then build and privately verify the runtime adapter before installing a candidate.
The physical session should assess fit and throw feel after the mechanics work;
do not ask Dustin to supply facts that native/private traces can establish.

## Resumed work: submitted-hand to world mapping

Dustin asked why work stopped after the status answer. No user action was needed;
continue the authorized integration instead of treating status requests as a stop.

`PhysicalThrowableSpace.h` now derives a rigid native Matrix16 from the same
submitted item, first-eye view and viewmodel correction used by the renderer:
`inverse(V_new) * correction * submitted`, with
`correction = V_new * inverse(V_old)`. Material instance row four is excluded.
Reflected/scaled/non-finite results are refused transactionally. Instantaneous
physical tracking velocity follows the existing inverse-head/Z-reflection and
inverse-view rotation, scaling metres/second into game units/second. It does not
differentiate world positions or add camera locomotion/recenter motion.

SOURCE: `HackerContext.cpp` publishes the paired matrices in
`PatchMappedVRCameraData`, and left/right submitted parents are the actual draw
parents. STATIC: 2,763 coordinate checks exercise translated/rotated cameras,
asymmetric eyes, transpose/storage/handedness, scaling, physical displacement
versus mapped velocity, and transactional rejection. All 47 C++ suites pass in
`space-core-tests-05.log`. Native adapter reuses the same pose validator with
unchanged thresholds. No body/controller/held-render integration is connected yet.

LIVE: accepted C33 was launched privately (`launch-07.json`, owned PID 39812 at
launch), with fresh 36-file preservation in `before-render-space-01`. Exact C33
PDB discovery identifies camera Globals member offsets and submitted-hand
functions/parents; no guessed struct offsets enter the observations. Bounded
read-only probes record right-hand parent plus the accepted syringe reference
frame, and the actual left-hand completed parent. Private controls holster and
move/rotate the hands. `Tools/audit_physical_throwable_space.py` compares the
rendered conversion with the independently observed original native camera.
Right: 80 samples, maximum world error 2.806956e-6 and orthogonality error
1.157448e-6. Left: 78 samples, maximum world error 2.800610e-6,
orthogonality error 4.174554e-7 and head-chart error 1.102626e-7. Both maintain
proper rigid bases. Receipts: `right-space-audit-02.json`,
`left-space-audit-01.json`; source captures remain in the private task folder.
This establishes the sampled mapping, not grenade/knife grip fit. Null-HMD live
observations do not prove physical headset movement/crouching; those are covered
only by coordinate math here and still need integrated runtime checks.

A stale private shoulder-client wake check required a left thumbstick click
that it never sent. `space-client.cpp` instead verifies the commanded pressure
on both exact private controller roles, as the already working menu client does.
No production binding changed. Safe-mode dialogs and Continue/loading menus were
handled autonomously. The first right-hand trace saw no free-hand publish before
holstering; subsequent positive controls supplied the hand observations above.

Internal enabled build `c34-render-space-04` compiled, DLL
`38BA12CB80E954A18E4C449B4792D7243B8AA715BDFA0F6126661134E1B39AC0`, PDB
`9E413638A096251A7E3AE42799D21CB09271ED98C573C6B1E7CAC08429C22EAF`.
It has NOT been installed. C33 remains installed; the owned private C33 game is
currently running for further investigations. Resolve actual process state
before continuing; do not stop a user-created session. Body acquisition,
measured item grips, held rendering and integrated release remain required.

### Compiled hand-frame cache (internal trial 05)

`PhysicalThrowableHandFrame.h` now keeps the submitted parent, native world
parent and physical tracking parent together with render frame/generation,
controller device, recenter and body epoch. Item-specific measured grips can
compose the same child for rendering, native release and physical motion origin.
It rejects reflected/scaled native poses and malformed tracking-head frames.
Native model basis offsets are converted to physical metres with the same
world scale as translation. Stale/future frames, another device/origin/epoch or
scene generation do not match; failures revoke a new capture and leave item
outputs untouched. Geometry/grip authoring is deliberately still separate.

The opt-in adapter publishes from the actual submitted left instance and the
existing right palm publication. Both reuse their already acquired equipment
snapshot. A hand publishes once per render frame; no extra cameras, render
textures, device enumeration, physics queries, formatted logging or heap work
were introduced. The cold reader qualifies current tracking and context. The
first-eye view/correction pair stays together. All new publication is under
METRO_PHYSICAL_THROWABLES; disabled builds retain the previous call signatures.
This is a source-level cost audit, not a measured frame-time comparison.

The first test compile had an undeclared local buffer in the new test, corrected
before deployment. `hand-frame-tests-07.log`: 9,730 coordinate/cache checks and
all 47 C++ suites pass. Enabled and disabled Release builds both succeed.
Internal enabled `c34-hand-frame-05` DLL
EA20F1E59974B019CC1ED4FC0010E42E5FEDA1CDF28ABAA963B7621B9D17C6A5,
PDB 65BFBE79D395AB7B84AE1C89CFB877DCDF580DD4736705B9750D2C3F2960A379.
Disabled DLL 3099B97479DD27007B946EBC2B65734B9F6B1E4BE9A6FBF9793830D8FF660EF0.

The owned C33 launch-07 was stopped; `after-render-space-01-changes.json` found
all 36 preserved files unchanged. Fresh preservation is `before-hand-frame-05`.
Trial 05 was installed only for private launch-08, owned PID60516 at launch.
PDB introspection confirms HandFrame size184, array368 and every sampled member
offset (including Globals, equipment snapshot and world-scale settings).
`compiled-hand-frame-05.jsonl` provides 140 stationary positive controls.
The initial observation window did not overlap the later movement commands;
its fixed poses are not movement proof. A coordinated bounded rerun,
`compiled-hand-frame-moving-05.jsonl`, captured 273 valid samples: 136 left
with four distinct parent origins and 137 right with six. Body epoch stayed8245,
both exact private devices and current frame/generation matched throughout.
The audit compares compiled world/tracking parents against independent camera
and head-chart calculations: maximum cached world error1.246836e-5 (float32
world coordinates near147), physical chart error4.299151e-8, native camera
route error2.817511e-6. Proper bases persist under the sampled controller
movement/yaw. These are null-HMD private observations; no headset feel claim.

After the successful internal trial, only the owned game was stopped, matching
C33 DLL/PDB restored, and `after-hand-frame-05-changes.json` again records no
changes across all 36 preserved files. No game is currently running from these
trials. Private SteamVR may still run; normal runtime registry/settings are
unchanged. No grabbable/throwable interaction is installed yet.

Grip investigation has begun from the current authored HFP2 finger endpoint,
not just the older syringe reference. Private measured/posed native mesh:
`authored-closed-left-grip-surfaces-01.npz/.png`; knife handle projections:
`knife-handle-sections-01.png`; exact packed bounds/cross sections for all four:
`packed-item-grip-sections-01.json`. These contain native asset derivatives and
remain ignored. They do not establish a finished held grip. Matplotlib was
installed only in the existing private probe environment to plot the geometry.
Continue the measured grip, pickup/input arbitration, held rendering and native
release integration. Also finish knife swept-origin/recovery, native lifecycle
and gun/NPC controls. No user action is currently needed.

### Native world-model root investigation, draw trial 01

Static world asset leads differ from stored HUD assets. World knife has66
vertices/180 indices, packed Z bounds[-484,483], versus stored HUD223 vertices
and Z[-335,334]. Its embedded root quaternion is approximately[.7071067,0,0,
.7071068]. Regular/incendiary world model wrappers alias the same external
wpn_bomb_predohranitel mesh/skeleton; that version20 bon_root has the same
quarter-turn quaternion. Sticky world model contains two parts and raw axes
which differ from the stored HUD mesh. These are static leads; actual projectile
asset selection, posed geometry and render-root correspondence still need live
proof. Do not send the HUD mesh frame to physics merely because it is rigid.

Private draw capture uses PDB-resolved DrawIndexed, cached m_W and viewport/RT
qualification, a sparse native Frida CModule callback and a private one-shot
D3D11 constant-buffer readback helper. Official Frida CModule documentation and
Gum invocation-context declarations were checked. Preflight01 failed before any
release because bundled CModule has no math.h; a basic absolute-value function
resolved the instrument compile and preflight02 passed. This changes only the
ignored diagnostic script, not game/mod code. Readback helper SHA256
4447F25A4976FAFDBDFB0E784DF5466ADAF88CE663B1A08F9A330B7B8449786C.

Fresh baseline: before-native-draw-01; owned launch-09 PID58736. The probe queued
a regular grenade at the accepted right-syringe reference point obtained from
the compiled hand frame. This reference is a DIAGNOSTIC POINT, not a proposed
grenade grip. Native receipt confirms consumed1/launched1, stock2->1. However,
its post-launch owner-reference dereference raised a Frida access violation
at0: full+118 is cleared by then. The adapter checks owner BEFORE the original
physics launch; that verified contract must not be extrapolated into a retained
post-launch reference. Future observers qualify the single adapter target and
successful launch/consumption, plus live vtable/type, without dereferencing a
cleared reference. Trial01 collected no matching draw/readback. Its draw calls
counter is a positive instrumentation control, not world-root proof. Observation
errors must never be presented as a successful visual capture.

The owned trial game was stopped and matching C33 DLL/PDB immediately restored.
after-native-draw-01-changes.json reports all36 preserved files unchanged.
Continue with the corrected observer and the actual draw/storage path; a nearby
transform adjustment is not warranted. Both DrawIndexed and DrawIndexedInstanced
exist in the exact PDB. No user action is needed.

### Native draw trial 02: bounded observer correction

The corrected observer uses the adapter's single consumed/launched object and
live vtable/type, without relying on the cleared owner reference. Both indexed
entry points were observed. Private launch-10 PID3216 produced no observer
errors: regular stock2->1, consumed1/launched1/rejected0, post-launch ownerNULL.
However, 802225 observed draw calls yielded zero m_W proximity matches and no
readback. This does NOT prove an invisible projectile or a model-root mapping.
The cached object constant may not identify an instanced model; inspect actual
IA/constant inputs and geometry identity next. Do not widen transform tolerance.

Only the owned game was stopped. C33 DLL/PDB restored; all36 preserved files
unchanged (after-native-draw-02-changes.json). No user action is needed.


### Paused at Dustin's request, 2026-10-09

Native geometry trial03 observed 808511 indexed calls, including540 calls with
indexCount1146. Its rectangular viewport/RT0 filter rejected all candidates;
there was no GPU capture. Regular native receipt consumed1/launched1, stock2->1.
C33 restored; after-native-geometry-03-changes.json is empty across all36 files.

Trial04 removed that unproven render-pass filter from the PRIVATE observer and
included viewport/RT metadata plus actual IA geometry. The observer stalled in
GPU readback before returning any capture or final receipt. Its prior trace
records queue acceptance and a typed target object; no geometry result exists.
Only the owned game PID39056 was terminated immediately. The first restoration
copy found a transient DLL handle while Frida was detaching; once the trace
exited, C33 DLL/PDB restored successfully. after-native-geometry-04-changes.json
is empty across all36 files, and both exact accepted hashes were rechecked.
Do not claim a model-root proof, invisible projectile or diagnosed cause of the
readback stall. Continue with existing CPU upload/shadow observations instead
of performing synchronous GPU readback from the Frida callback.

Dustin requested a safe pause to use the computer. No Metro trial is running.
The two identified owned private runtime processes43848/43968 were stopped;
vrmonitor38040 belongs to a separate KATGatewayOverlay launch and was preserved.
Normal runtime registry/settings, saves, calibrated layout and accepted build
remain intact. No user action is required by the feature investigation itself.
Pickup/held rendering/controller release integration is STILL NOT installed.
Resume only when Dustin asks; return to desktop-use permission checks while he
is actively using the computer.


### Resumed: diagnostic global-write fault identified

Dustin explicitly resumed unattended work with desktop/game permission. Fresh
before-native-cpu-05 preserves36 current files; private runtime launcher31236
owns server31140/compositor20104/monitor15240. Exact null-HMD/MetroSim roles and
private log path verified; normal registry/settings are unchanged.

The CPU observer's read-only gameplay baseline in owned launch13 PID32192
returned an empty trace and Metro exited. No native release was queued by this
baseline. C33 restored and after-native-cpu-05-changes.json is empty. Investigation
then found writable CModule globals in both geometry04 (lastFrame/inFrame) and
CPU05 (copies/nextCopy/lastFrame/inFrame). Frida explicitly requires writable
state to be extern Memory.alloc symbols. The earlier phrase 'GPU readback stall'
was an observation/inference, NOT a demonstrated driver/readback cause. The
first matching draw attempted a forbidden write before calling the readback.
Do not repeat that explanation as fact.

Independent isolated instrumentation_host.exe control04 reproduces an access
violation from incrementing a declared CModule global, and the same increment
succeeds with an externally allocated counter=1. Controls01/02 failed only in
diagnostic address-range reporting; control03 caught the write fault then its
optional range report failed. Control04 avoids the unsupported range assumption
and contains both outcomes with no script error. Official primary source:
https://frida.re/docs/javascript-api/#cmodule (all data read-only / extern state).
Private cmodule-memory-control-04.jsonl preserves actual messages.

CPU06 moves ALL writable CModule arrays/counters to explicitly allocated symbols
and validates every relevant writer and the sizeof(Copy)==272 contract before
attaching. Uses actual G->frame_no, not a stale m_W observation frame. CPU uploads
are qualified by bound buffer and same/previous frame. This is instrument repair,
not a grenade/knife grip adjustment. World render-root proof remains pending.
Fresh before-native-cpu-06 and owned launch14 PID22608 are the next trial.


CPU06 actual game preflight passes. Bounded read-only baseline collects18 draw
records and660870 indexed calls. Controlled regular release then collects18
records with consumed1/launched1/rejected0, stock2->1 and742424 calls. Both have
exactly the same three1146-index start/base/instance-count keys. Their object
matrices are identity or distant instance origins; they do NOT establish the
projectile model. The candidate identification is rejected. Only owned launch14
was stopped; C33 DLL/PDB restored and all36 files unchanged (after-native-cpu-06).
Next CPU07 scans actual proper rigid object/instance/root-bone transforms for
the typed native object's live position, including every instance in batches
up to1024. Nearest candidates are diagnostic observations, never pose adjustments.
Fresh before-native-cpu-07; owned launch15 PID39104.


### Native lifecycle control08: same-source release is normal

CPU07 confirms the queued regular target is the exact cached source full actor.
It did NOT establish model absence:32 nearest samples filled during early render
passes and stopped further search. No candidate was within the1mm match bound
before that cap. Do not turn limited coverage into an invisibility claim. Only
owned launch15 stopped; C33 restored; all36 files unchanged.

The next control uses accepted C33, native equipment prepare(1,type3) and
commit(0,255,1,0,1,0,0), with no pose/velocity changes. Fresh before-normal-lifecycle-08;
owned launch16 PID16664. An atomic externally allocated native observer avoids
nested JS interception gaps; its160-byte events copy receiver/ownership/cache
identity and matrix at the actual helper and launcher. Host preflight08 failed
because curated glib.h lacks g_atomic_int_set; actual builtins expose add.
Using atomic add for reservation/publication passes isolated host preflight10
and actual game preflight08 before any preparation.

native-normal-lifecycle-08.jsonl records prepareAccepted1. Both helper passes
(clone/resolve flags1 then0) use and return the original cached type3 actor.
Native launch returns1; source matches cached actor during launch. At3500ms
stock2->1 and the equipment cache points to a DIFFERENT actor. Thus same-source
release is NORMAL, and does not justify rejecting it or inventing a cloning fix.
The prepared control is a native equipment path; it is not a headset throw.
No second throw or world-render-root correspondence is proven by this control.
Only owned launch16 stopped; all36 files remain unchanged.

Live instruction read equipment-query-read-09.jsonl /004f7b30-live-09.asm identifies
manager vtable108 target4F7B30: it scans the manager's F0/FA list, compares interface
AA type, excludes the input interface, and returns another interface only if its
vtable48 predicate succeeds. This is resolution of another same-type item, not
an allocation/clone operation. The helper explicitly falls back to its source.
Direct PE .text bytes are protected/encrypted and produced invalid instructions;
use verified live instruction bytes, not that failed offline disassembly.
Also live full-actor vtable478 target6A6880 takes TWO Vec3 outputs: it is not the
unary getter called on the other secondary interface by the helper. Never call
it with a guessed cloning ABI (none was called).


### Wrist spin coordinate conversion implemented

PhysicalThrowableSpace.h adds TrackingAngularVelocityToWorld. Angular velocity
is an axial vector: the existing tracking->native chart has one reflection,
so its spin conversion is the negative of the linear-vector rotation. Angular
speed remains radians/second; neither world scale nor camera translation is a
spin multiplier. The function reuses validated rigid head/view rotations and
preserves output on failure. It adds no renderer/native callback work while
unused; the release frontend and native angular setter are not wired yet.

An independent Rodrigues rotating-point fixture compares native omega x native
lever with transformed central point displacement, across24 rotated camera/head
pairs and scales0.5/1/2. Camera translation invariance and failure behavior also
pass. The first compile caught a shadowed test-local name under/WX; renamed
before any deployment. angular-space-12.exe:10243 total coordinate/cache/spin
checks pass. This is mathematical/static evidence, not an in-headset spin test.
Native 263BD0 assembly passes its original fourth spin-vector argument to
physics vtable58 after vtable40 linear velocity; a controlled runtime axis test
is still required before changing native angular velocity.

Next private CPU10 observer has no draw-time JS callback or sample cap on
search. A coherent560-byte minimum snapshot is guarded by an externally
allocated atomic lock; it copies the native pose and exact raw object, instance,
bone and resulting root together. Actual preflight10 passes. Owned launch17
PID39176 / fresh before-native-cpu-10 uses immutable internal frame05 build.

CPU10 completed native regular release (consumed1/launched1/rejected0,2->1),
634853 direct indexed callbacks and166 sub-millimeter root comparisons, but
no minimum record. This is an observer failure, not absent grenade geometry.
Owned launch17 stopped; all36 baseline file comparisons empty; C33 restored.

Harmless host controls11-13 isolate another Frida/TinyCC external-data issue:
a floating comparison directly against an extern float generates COMISS
against the import/GOT slot rather than the pointee. Reading the extern into
a local first produces the correct comparison. control13 records both code
bytes and results: direct/arg reject4000 vs1e20; local/argLocal accept and
store4000. No game code changed for this finding. CPU11 uses a local minimum.
Full extracted observer fixture cpu-minimum-host-fixture-11 saves coherent
far distance4, exact distance0/nativeX2/rootX2/frame123, preserves the better
snapshot after a worse candidate, and counts1 exact match.
Owned launch18 PID31200 uses the same immutable frame05 DLL/PDB, fresh
before-native-cpu-11 baseline, private registry only. Runtime test pending.

### Regular native render correspondence and consecutive releases

CPU11 (launch18) saves the real426-index instanced draw: translation error0,
maximum basis error1.49e-8 against the live typed projectile C0. CPU12 repeats
on request2 in the same session: source pointer changes after request1, counts
2->1->0, each consumed1/launched1/rejected0. Second draw translation error0,
basis3.28e-6. No same-source rejection/clone fix is justified. Launch18 stopped
and all36 before-native-cpu-11 baseline comparisons empty.

Geometry12 performed the one-shot native draw-thread readback, but a misplaced
JS emission callback omitted its output; do not count missing evidence as a
failed GPU read. Corrected13 (owned launch19 PID7428, fresh before-native-geometry-13)
saves the coherent426-index draw with exactly identical native/render transform
(all12 floats), plus852 index bytes/26848 vertex bytes. Native C++ readback
returns HRESULT0 for both and performs one index/vertex pair only. No JS draw
callback, writable CModule internal globals, or GPU work in production was added.

All85 referenced packed position/normal/UV records (first20 bytes) exactly
match the existing regular HUD-body package; none match the external390-vertex
world-model lead. Palette bases0/3 are the captured near-identity skin rows.
This distinguishes the actual source used by the tested helper route from static
asset-name assumptions. regular-render-geometry-proof-13.json records hashes
and scope. Further item/held grip and release frontend verification remains.

### Release context and truthful terminal receipts (source/private candidate06)

ReleaseFrame stamps the hand, source frame, recenter, device, body epoch and
render generation. Queue and input-thread dispatch both require a current cached
hand matching that stamp and a current/previous release frame. A newly valid hand
cannot revive an old release; no runtime searches or extra graphics/physics work.
The immutable accepted pose is retained. The internal request ABI is now128
bytes; frame05/old96-byte probe addresses must never be used against candidate06.

Source audit identifies a terminal failure: previous launch flag meant velocity
setter success, so original native success with a different setter could enter
waiting forever. LaunchAttempted is published after original launch and velocity
work finish; native launch success and velocity application have separate flags.
The receipt reports launched accurately and rejected on launch/velocity failure,
with actual consumption retained and no refund/inventory setter. Waiting also
completes when a known original launch attempt rejected. Deferred work without a
launch attempt remains pending; lifecycle/cancellation audit is still incomplete.

release-frame-14:11683 mathematical/cache/context checks pass. New Windows native
boundary fixture includes the actual adapter source:50 checks cover queue
identity/loss/age, original success/rejection, unsupported velocity setter, exact
consumption, one-time acknowledgements, monotonic requests and unrelated native
components reaching original functions with no override. These are mocked native
contracts, not runtime/HMD correctness. Full release candidate c34-release-frame-06
build passes. DLL EDDE72D32CE47B1569CD309EA6C144E2922766E5DD1BD02327E69603744F253C,
PDB84479AA3BCD9F2312EBC71763F14FDEB96DA4B50D814CAE483486DDF263A469E.
Geometry launch19 PID7428 stopped; all36 baseline comparisons empty; C33 restored.
Next: actual stale-request rejection and valid-release regression on candidate06.

### Candidate06 runtime guards and native incendiary release

Owned launch20 PID3172 / fresh before-release-frame-14 runs candidate06.
release-frame-runtime-14.jsonl rejects six request changes (origin/device/hand/
body epoch/view generation/expired frame), phase stays0 and stock2 stays2.
Valid request1 then consumes2->1 and launches with LaunchAttempted1/
VelocityApplied1/rejected0. Regular native/render root translation discrepancy
~3e-6; no runtime regression in that release. Physical grip frontend remains absent.

incendiary-render-15 request2 consumes fire4->3, regular stock unchanged1;
launch/consume/attempt/velocity all1, rejected0. Typed full vtableA85180 also
supports type13. Minimum POSITION match is index60 camera-facing raw object,
with different rotation: a particle match does not prove the solid mesh frame.
Do not assume regular geometry/skin correspondence for the incendiary yet.

The zero-velocity diagnostic dropped fire near the simulated player. Native
fire damage killed him; inc-context-screen-18.bmp directly shows the death menu.
Attempts16/18 return queue0 without consuming stock. Read-only context17 proves
current body snapshots both hand-valid0 while an old valid hand cache remains
from frame26275 vs41234+; actual FrameValid0 and sequence stays2. This is
expected cancellation, not a new pose/queue defect. Simulator warmup also
observes temporarily invalid roles, but waking roles cannot restore a dead
player. No speculative code adjustment was made. Reloading the owned private
checkpoint; then repeat a short native timeline with orientation-aware roots.

Incendiary21 after checkpoint reload accepts request3, consumes fire4->3 and
retains regular2. Actual native C0 timeline falls fromY2.515 to0.865 over679ms,
then stops; native environment contact remains active. Position+three10cm lever
metric avoids the initial camera-facing particle but finds only a different
1248-index effect at a different transform. Solid mesh correspondence remains
unproven; investigate additional render entry points/native visibility rather
than adjusting a guessed root. Launch20 stopped and C33 restored; all36 baseline
comparisons empty (after-release-frame-14-changes.json).

### Coherent anatomical reference and offline grip measurements

HandFrame now additionally stores the existing per-publication syringe/palm
model reference. Normal left uses the accepted measured left reference; right
uses the renderer's already-computed modelGrip, including native palm skinning.
ItemFromReference composes a measured relative item grip with that same snapshot
for rendering, native physics and physical motion origin. Missing/non-rigid
references cannot attach an item; parent publication remains usable. No new
search/device query/resource/physics work. HandFrame ABI is now232 (was184);
request stays128. Existing frame05/06 probes MUST use their original frame ABI.
12231 coordinate/frame/reference checks and50 native boundary fixture checks pass.
Full c34-hand-reference-07 builds: DLL5CA1D92B183F19182B2EBD901178B7BF183CF51390F984D189AAE7E79474CDD7,
PDB1CFF17DBF62F386990F6D2414E6B8A4C13625CF14C9335663D7522344E1F2A28.
Not installed or runtime-verified yet. Source/API changes remain uncommitted.

Private hand-cylinder20 measures real posed mesh triangle-plane intersections
through four finger centres over all21 HFP2 oracle curls. Empty full fist
clearance radius~12.9mm; curl.65 finger slices permit~26.4mm. Actual regular
barrel's constant-width band[-.065918,.069946] has radius24.138mm, so uniform
.65 candidate23 looked viable from those four slices. Whole-hand triangle
clipping24 rejects it:53 thumb vertices penetrate, maximum envelope overlap14mm,
closest triangle783 / distal thumb bone6. It was NEVER deployed.

Actual C++ HandArticulation::Runtime CLI25 poses independent thumb curls0..65
with fingers.65. Even thumb0 overlaps the barrel envelope6.5mm; scalar curl
alone cannot solve this held pose. A measured held thumb-abduction endpoint/
kinematic fit is needed, with whole-hand verification and visual preview.
Do not shift the grip nearby speculatively. Reference-cache source is neutral
plumbing, not the rejected grip/pose candidate. All assets/results remain private.

### Measured grenade thumb/root candidate and complete mesh checks

Private CLI25 uses the ACTUAL HandArticulation::Runtime/HandFingerPose code to
produce requested thumb/finger palettes. Candidate27 solves the smallest rigid
thumb-root rotation (4.05deg) with finger curl.65 and preserves root translation
and all link lengths. Its vertex/body-envelope check passes, but complete mesh
SAT30 finds15 thumb intersections with the grenade's raised collar atZ.069946
through.094116. Full-hand cylinder29 had positive.196mm clearance only in the
central barrel band, so it did not prove the complete prop. Candidate27 rejected
and never installed.

New evidence identifies the missing collar, rather than a guessed nearby
translation. Solver32 retains the measured grip centre/axis, includes entire
thumb triangle clipping against both barrel and collar envelopes (with exact
XY centre), and solves4.756deg root rotation. It maintains.5mm whole-thumb
envelope clearance in both bands. Full ACTUAL hand/grenade triangle SAT34:
23852 broad-phase pairs, ZERO intersections over complete prop (lids/fuse too).
Preview35 shows a wrapped finger grip and thumb outside the case; wrist spikes
in the plot are only the triangle crop, not a shipped mesh modification.
This remains a static private candidate, not HMD/runtime acceptance. SciPy1.18.1
installed only in ignored probe-env for the one-time constrained fit; no runtime
solver/dependency/physics work was added. Dynamic curls and mirrored right
geometry still require verification before source pose constants/deployment.

Owned launch21 PID38024 now runs hand-reference07, fresh before-hand-reference-26
baseline. Exact PDB query28 verifies HandFrame232 / modelFromReference180 /
referenceValid228. Sparse native publisher comparison33 is prepared; not yet run.
Native request stays128. C33 remains restoration baseline.

### Actual right reference and native spawn adjustment diagnosis

hand-reference-runtime-37 saves10 native publisher records with referenceValid1,
device2 and EXACT equality of input modelGrip and cached modelFromReference.
Current normal right reference equals the old right-bind diagnostic in this
scene; do not claim that this sample proves a previously wrong/unposed point.
It establishes coherent caching and allows other native palm poses to be reused.

Pose probe38 had a JS parse error before loading; corrected39 runs. Producer
360150 is called INSIDE the deferred phase3 launcher, componentA50 and actor
match exactly, and its post-hook output equals the requested pose. Initial actor
C0 rotation matches but translation resets to camera[-45.15997,2.51472,147.04283].
Second regular control40 at controller(.25,.10,-.10) also resets translation to
that camera. Both receipts consumed/launched1. This is not a missing producer
hook, caller transform mismatch, or an evidenced positional setter defect.

Live native assembly263BD0 proves original camera->requested-point collision
query728960; on true it REPLACES translation with original camera position.
Bounded live reads41/42 decode728960/7289D0 and predicate66960/66B00. The default
predicate66960 excludes the ignored actor (after native owner normalization).
Ray query43 rejected a stale cached hand while controllers were idle; game44
mirror shows ALIVE gameplay with no hands, not death. No code adjustment was
made. Continuous private hold-pose wakes/retains roles for controlled tests.

Ray actor45, request3 fire: original query start/dir/length (.39298m), flags60000,
group2, ignoredActor is projectile, and predicate ALLOWS the exact player pointer
as a candidate. Query result1 then firstNativePose translation is camera.
Other two candidates remain allowed. This directly identifies player inclusion
as the next discriminator. Scoped prototype will exclude exact player ONLY
inside our already-owned263E22 camera->hand query; preserve other original
filters and every ordinary native throw. No production filter change yet.

### Paused at Dustin's request, 2026-10-09

Owned launch21 PID38024 stopped and accepted C33 DLL/PDB restored. Owned private
SteamVR processes20104/15240/31140 stopped after verifying exact executable paths
and recorded parent IDs. All36 baseline files match; ignored receipt
pause-baseline-comparison.json is []. Normal runtime settings, saves and nine
calibrated item defaults match the preserved baseline.

Prepared trace_player_filter_prototype_47.js was NOT run. No production player
collision-filter change or held grenade grip constants were deployed. Body
pickup, held visuals/input routing and controller-driven throwing remain
unfinished. Resume only after Dustin explicitly requests it; the next controlled
experiment is the scoped exact-player predicate exclusion, with a fresh private
candidate07 process and continuously valid controller pose. See the paused
AI_HANDOFF.md override for restored hashes and constraints.
### October 10: player self-collision proved and scoped source fix validated

Dustin resumed with explicit unattended desktop/game/private-runtime permission.
Prototype47 ran on candidate07 PID19156. Receipt
player-filter-prototype-20261010-11.jsonl proves exact player candidate allowed
originally, temporary exclusion changed native ray result to0, initial actor pose
matched the requested hand pose, and consumed/launched1/rejected0. Game stopped;
C33 DLL/PDB restored and all36 baseline files matched. First restoration copy
raced process exit; verified process absent before retry, then comparison was[].

Live bytes read12 confirm predicate66960's false tail, query7289D0 prologue and
previous decoder contract. Source now hooks query7289D0 with exact byte guards.
Only a same-thread owned-player original launch sets a temporary sweep scope.
Caller7289BD, exact original predicate66960 and ignored projectile identity must
match. A stack-local callback retains original projectile exclusion, then calls
that SAME native predicate with player as ignored actor, retaining native owner/
child normalization. Original synchronous ray, geometry, flags and result remain
authoritative. No additional query, allocation, scans or per-frame diagnostics.
Unselected queries pay a TLS scope check and call the original trampoline.
Scope restores via __finally including native exceptions; nested previous scope
is preserved. Boundary fixture95 checks includes wrong caller/object/predicate,
player/owned-child exclusion, unrelated actor preservation, short circuit,
thread isolation and exception cleanup. Full candidate08 production build passed.

Candidate c34-player-sweep-08:
DLL2A12E3EF459118F609CC79D3271C5C7CF07458F2E4D1F3D9EFF2B9184F2B7A4B
PDB380F0081C070BB1A64D552C4BA5EC83A3C09BE009195B87694545538FEBCB96A
Exact symbols08 and PDB type query confirm HandFrame232/Request128 unchanged.
Owned launch PID32624, before-player-sweep-20261010-14/receipt.json baseline.
Loading mirror persisted temporarily; read-only frame21 advanced14152->14200
in800ms, nativeReady1. Query observer23 saw794 calls/794 returns in800ms; this
is an invocation/termination observation, not a performance comparison. A fresh
supported desktop focus restore24 showed alive gameplay. No speculative loading
code change was made; query hook was already passing unrelated native calls.

player-sweep-source-20261010-26.jsonl validates actual compiled source, with NO
Frida predicate mutation. Both native predicates accept the other actor; native
player-ignore predicate returns0 for exact player. Ray result0, initial translation
[-45.3857651,2.40687275,146.7398071] versus requested
[-45.3857762,2.40687343,146.7398493] (native float propagation noise).
Receipt accepted1/id4/consumed1/launched1/rejected0. This proves regular hand-side
spawn and consumption in this scene. Environment-blocked placement, other types,
ordinary throw positive controls, performance comparison and actual held frontend
remain to verify. No claim of playable grenade/knife grabbing or human acceptance.
October10 controls28/29: low regular hand point produced requestedY.806874 and
native ray0; that endpoint did not establish an obstruction and is INCONCLUSIVE
for blocked placement. Do not equate a prior resting actor originY.865 with a
measured floor surface. Regular request5 consumed/launched1, pose matched.
Environment control29 changed ONLY the length of the owned incendiary native ray
from.784495 to10 in ignored private Frida code. Native ray returned1 and original
launcher retained camera translation; no predicate callbacks were needed before
that hit. Receipt request6 consumed/launched1/rejected0. This proves the native
blocking path remains active under the scoped hook, not an authored10m range or
human placement test. Controller hold had expired by submission29; actual recorded
requestY1.956514 (not the earlier low point) is authoritative. Diagnostic length
is never a production parameter. All scripts detached. Owned game32624 stopped;
C33 DLL/PDB restored, all36 baseline files match (after-player-sweep-source-20261010-29.json=[]).
Next knife diagnostic must preserve original recovery callback while testing
setting its measured producer sweep output to1. Original365FA0 tail366180 writes
0 toR8. Existing native common query can then be reused, not a new bespoke query.
October10 knife prototype42: in owned candidate08 PID21964, valid free-right
hand plus private empty-stock fixture0->2; normal callback366700 consumed once.
Frida changed ONLY the exact owned knife producer sweep output0->1. Existing
native common query returned0, original projectile predicate then player predicate
retained other actor and excluded exact player. Initial native pose matched hand
request; receipt id1/consumed1/launched1/rejected0. Empty probes39/40 were NOT
negative gameplay evidence: fresh mirror40 showed gun following the right pose;
no free-right HandFrame existed. Holstered41 before the successful42 probe.

Knife obstruction control43 (same actor path, request2) extended only the owned
native query length1.74915->10 in ignored private code. Query1 and original camera
fallback demonstrate native blocked placement also works for knife. Not a
production10m range. Callback/recovery setup remain original native366700.
Owned21964 stopped, C33 DLL/PDB restored, all36 baseline files match receipt
(after-knife-sweep-prototype-20261010-43.json=[]), including stock fixture not
persisting into profile files. Private hold helper72083 finished/reset.

Source now enables *sweep=1 only for our owned knife component680 after copying
the immutable validated hand pose; unrelated knife producer still writes0.
Grenade flags remain original. Boundary101 checks include both producer paths,
unrelated knife and exact copied pose. Full candidate09 built:
DLL7DB53D885D905555752A783BD6CD66FA34110FD159120D32C9E62461C8FF838A
PDB3A6D605D4B9DED05E08F00ECD3EB0AEEC2F151599502F8ADA032F7D30A112407
Exact symbols09 and HandFrame232/Request128 recorded. Next live script44 only
OBSERVES sweep output (no Frida write); private stock fixture stays isolated.
Knife recovery/contact/mesh correspondence and frontend remain unfinished.
October10 compiled knife source53 passed on candidate09 PID28064. NO Frida
sweep override: sourceKnifeSweep1, exact player exclusion via original predicate,
query0 and initial pose matches requested hand point; id1/consumed1/launched1/
rejected0. Private stock fixture0->2 only in owned process. Ordinary producer
paths are separately covered by source fixture101; native ordinary-throw positive
control remains to do.

Knife geometry54 request2 consumed/launched1/rejected0. Native full actor VT is
A8E420. Best actual native render is kind2/index2016/instances3; root translation
matches full+C0 with squared difference2.88e-13; basis error ~2.6e-5 across native
physics/render observation. This establishes render/physics frame correspondence,
not mesh identity. One-shot ReadIAIndex succeeded HRESULT0, R16,4032 bytes, IB
ByteWidth21390336. GeometryMeta stopped at stage1 before vertices; existing
range/base/count guards prevented vertex capture. Indices were not emitted by
old stage2-only serializer, so do NOT guess which guard failed or change limits.
Next instrument must emit stage1 indices and guard metadata, then diagnose exact
range/base/count before selecting a bounded readback. Render counters635452 /
184 matches /24 minimum captures are instrumentation coverage, not release FPS.
No GPU diagnostic is in production code. Owned28064 stopped after native/source
proof; C33 DLL/PDB restored, all36 files match after-knife-source-20261010-54.json=[];
hold helper94058 finished/reset. Current private runtime remains owned.
October10 range64 directly identifies the geometry guard: index2016, first916380,
base206874, lo0/hi2371, contiguous2372, guard status2 (exceeded1024). Existing
65536-byte vertex capacity is smaller than2372*32=75904. The attempted partial
serializer still read meta3=0 at stage1 (instead of index metadata10=4032), so raw
unique indices were not preserved; diagnosis65 explicitly records that limitation.
No production model/pose change was made. Native rendering minimum distance0 and
normal consumption succeeded again. Owned26348 stopped, C33 restored, all36
baseline files match after-knife-range-20261010-65.json=[]. Hold55602 finished.

Next private probe66 reads only measured max2372 vertices (75904bytes), retains
all other bounds/type guards, fixes partial index serializer to metadata10. No
arbitrary guard increase or production readback. Candidate09 unchanged, owned
new launch PID10264, before-knife-measured-20261010-66/receipt.json. Exact symbols09.
Safe-mode prompt declined through supported Sky. Await fresh menu observations,
then holster/wake and hold-pose60 while trace_knife_geometry_measured_20261010_66.js
runs4seconds with NEW receipt. Mesh identity/format remains unproved until then.
CRITICAL October10 correction: mesh75 succeeded (IB4032bytes, VB75904bytes,
stride32,423 referenced vertices), but ZERO match the holder's att_knife223.
Preview76 shows rectangular device geometry, not an identified knife. All16
knife-named candidate model parts match0 (77); broader exact20-byte search over
291 archived models (22MB) identifies durshlag.model, and audit80 matches ALL423
records to that asset's part0, texture wpn34/wpn34_claymore_mine. Therefore the
path previously called knife (type14 /365FA0 /366700 /4FAC40) is NOT qualified as
throwing knife. The mine evidence supersedes earlier knife launch/recovery/mesh
claims; do not connect body pickup to it or deploy a guessed replacement type.
Need corroborate exact native type/class/normal knife action, while excluding
capture/shadow ambiguity. Current shader physics/root correspondence alone does
not establish object semantic identity. The scoped collision fix is proven for
regular grenade; alleged knife tests establish that tested native path only.

Owned10264 stopped; C33 DLL/PDB restored; all36 files match after-knife-measured-
20261010-75.json=[]; hold13119 finished. Current owned baseline C33 launch37172,
before-real-knife-census-20261010-81/receipt.json; no candidate DLL installed.
Read-only inventory/class census82 prepared (MSVC installed rttidata.h signature1
relative COL checked, bounds/pSelf/name checks; absent RTTI yieldsnull). No calls
or stock changes. Progress menus to gameplay, then run82 and existing inventory
census to identify supported interfaces. Normal native UI/action trace is next.
User action is not needed; continue under explicit authorization.
October10 actual knife qualification: accepted C33 launch37172, no candidate
hooks. Inventory89/90 reads all cached typed interfaces and valid direct getters;
RTTI absent (null), not guessed. Native wheel91 shows knife3, regular2, sticky0,
incendiary4. Type0 count3, type14 count0, type17 count3. Normal selected-secondary
native action55 press/release92 invokes consumption2626E0 caller2FE3EE, fullactor
TYPE0 / VT A94F20 / componentA50, original shared launch263BD0; type0 decreases
3->2, other grenade and mine counters unchanged. Thus actual knife is TYPE0,
not14. Getter1EA318/iface6EC, cached interfaceVT A961C0 established.

Read93 resolves true knife pose producer2FE670, componentVT A94E60, and eligible
fullVT+2C0=2FE390. Live decoder94 confirms2FE390 addsA50 and jumps2628D0 (native
eligibility), callback entry2FE3B0. Complete2FE3B0 body consumes through2626E0 with
owner source+118, retains native recovery/shared-reference setup, and does not use
its RDX/R8/R9 pointer arguments. It reads argument10 skip (entrySP+50) and
argument11 strength (entrySP+58). Normal callback95 captures stack integer args5
through10 all0, strength-1, type0 source; pose2FE670 runs from263D14 and preserves
common original sweep flag1. Normal native launch consumes2->1. Native action
return0 in95 is NOT interpreted as rejection: callback/consumption actually occur.
Source cache replacement after first release observed fullpointerchange as normal.

C33 owned37172 stopped; all36 baseline files unchanged (after-real-knife-census-
20261010-95.json=[]). Source now CORRECTS type0/callback2FE3B0/pose2FE670/eligible
2FE390/componentA50/strength-1, retains original sweep (removes mine-specific
forcing), and body-holder stock reads iface6EC via1EA318 andVT A961C0. All grenade
IDs/getters unchanged. Fixture105 checks pass; full candidate10 build passed.
DLL6D0B2DFA0A0BB72913D29E103B7639D8679B4C49D293D3B08A8C2F3D7958D46F
PDBBAE6E20A2E50B67B00568D1D3B44F305C16EB66AFB843D1E029104562AD4E988
Exact PDB10 confirms HandFrame232/Request128 unchanged. Before isolated deployment,
user was told actual mapping/counter/callback now corrected and test/build evidence.
Owned corrected candidate10 PID32204 ACTIVE, baseline before-real-knife-source-
20261010-96/receipt.json. Source script96 uses real existing knife stock, NO fixture
or Frida pose/filter edits, request1. Safe mode declined; advance observed menus,
holster and hold-pose60 then run96 for2seconds. True knife mesh correspondence still
needs qualification; earlier mine captures are not knife geometry. No frontend yet.
October10 corrected candidate10 live105 FAILED: actual type0 stock3; request1
accepted, consumed1 but terminal receipt launched0/rejected1 before the normal
deferred launch. Later launch/pose hooks see phase0/object0 because receipt was
already taken. This is not successful hand placement. Owned32204 stopped, C33
DLL/PDB restored, all36 files match after-real-knife-source-20261010-105.json=[].
Private hold24200 completed/reset. No source hypothesis change following failure.
Repeated SAME candidate10 owned35736 for exact fault trace, fresh baseline106;
probe106 observes exception/Complete caller and callback entry/return, returns
false from exception handler (does not swallow). Startup safe mode declined.

Exact fault107 establishes callback2FE3B0 depends on animation/HUD full+5A8.
At entry5A8=NULL with equipment holstered; native AV instruction2FE4A6 reads
[RDI+100] with RDI0 (readaddress100), after stock consume/native throw enqueue.
Callback fails before its recovery2910D0 section. Adapter catches and clears
request; native later launches. Do NOT call animation callback directly from
holstered equipment. Restore owned35736 succeeded, all36 files match after107=[].
No source fix deployed. Need lower native lifecycle/recovery seam traced.
Offline disk disassembly119 is packed/encrypted nonsense; DO NOT use as evidence.
Owned accepted C33 lifecycle launch PID740 ACTIVE, baseline120/receipt.json;
safe mode declined. Read live helper2910D0/nativeknife2FE000 and common263620/
2639C0 via read_real_knife_lifecycle_20261010_121.js, then normalcallback lifecycle
trace with preparation pointers/recovery/ref and native component state.

Normal actualknife lifecycle133: callbackHUDnonnull, consume3->2/pending1/owner
reference, notification2910D0, callbackreturnpending1, deferred2639C0 native
launch1 then active1/pending0. Live134: cachedreplacement hasHUDnull/count2.
Knife componentVT20=1D5104 ret0; fullVT7C0 and playerVT700=1D6568 returnreceiver.
Live135 playerVTE50=286560 delegates23F440 and updates owner16C4 deadline; native
notification2910D0 passes actual fullactor to it. PlayerVT10C0=294890 no-op;
VT10C8=1FE770 nativeevent record. Do not call2910D0 recovery without proof.

Isolated lower137 with HUDnull uses ONLY native2626E0(component,ownerref,-1,0)
and2910D0(full4F0,selfrefpointer,ownerrefpointer). Source count2->1/pending1/
ownerref established, normal deferred2639C0 launch1, sweep1 remains, active1/
pending0; no exceptions, no Frida pose/count writes. This validates safe gameplay
seams independently of animation callback. It does NOT prove pickup recovery or
hand placement/render. Owned accepted740 stopped; all36 baseline files match
after-real-knife-lower-20261010-137.json=[].

Source now uses verified native consume/enqueue + notification in knife branch,
prevalidates self-reference and player event target1FE770 before consumption.
Preserves normal player event sourceID from nativeD076A4/type0/arg4=4/arg5=1;
skips only HUD/model callback work. Component eligibility already validates
idle/notpending/notactive. Matching source10 native owner scope/pose hooks retained.
Boundary105 passes. Full candidate11 built but byteguard audit caught missing
REX40 in notify entry: candidate11 NEVER DEPLOYED. Exact live122 bytes40 56 48
83 EC20 49 8B00 now guarded, fresh candidate12 BUILDING, session83189. Need exact
symbolmaps12/live hand-placement/stock/player event/deferredreceipt proof.

Corrected source12 actualknife live139 PASSES: realstock3->2, HUDnull, native
notify phase2/pending1, nativeplayer event type0/ID1142688/4/1. Deferredlaunch
phase3 keepsownership, actual2FE670 producer retains sweep1 and requested pose.
Originalnative query camera->hand length.392983 flags60000/group2: otheractor
allowed, sameoriginalpredicateplayerexclusion0, queryresult0 (no fallback).
First nativepose agrees within floatprecision; receipt consumed1/launched1/
rejected0. No exceptions/noFrida pose/sweep/filter changes. Source now proven
for actualtype0knife handplacement/stock/native deferredlaunch, not justmine.

Actualknife geometry150 request2 also receiptconsumed1/launched1/rejected0.
Type0/fullVT A94F20, firstnativepose atrequestedhand. Draw141indices/2instances,
223vertexrange/32stride, rootexactnativepose (distanceSquared0), first3bone
matricesidentity. GPUone-shot index282bytes/VB7136bytes succeeded. Independent
audit151:39unique referenced vertices ALL39 packed20-byte records and sameindex
positions match accepted223vertex knife/body mesh; ENTIRE7136-byte nativeVB
SHA256 equals acceptedholderVB 66aaefddf63285d624c35ee028d9619c8187f3d0512fd9cd70
ca9206fcc299e0. This proves actualknife meshcorrespondence in thisnativepass;
otherpass/LOD behavior, recoverability/contact and authoredheldgrip separate.
No new GPUreadback/diagnostics enterproduction.
Owned36684 stopped; C33DLL/PDB restored, all36 baselinefilesmatch after-real-
knife-lower-source-20261010-151.json=[]. Privatehold31076 finished/reset.
Candidate12 DLLAF97562821F0D579B49AA09B5BC8D9FEAC628E4B5B844B12600B3FAC529FEBC2
PDB4FF0BA609E7B5C2D725C83F3AD27A7D0823B37E8AACE1A43C7DFA1C1BDCA8991.
Source fixes actualknife nativeID/counter/callback dependency and preserves
existing grenadepaths and nativeplayer/collision behavior. No bodypickup/held
render/controller releasefrontend yet. Continueall4 measuredgrips/lifecycle/spin
controls and implementation; no useraction needed.

Angular159 nativeZinput[0,0,2] measured15 pose samples/232ms wall/234nativeclock
delta. Source12 regularrelease regression also passes consumed1/launched1/
rejected0 and nativequeryplayerexclusion/query0. Probecommands only nativeVT58
753040 afterphase4, no inventoryfixture/poseparamwrite. Actorfalls2.40687->2.16895
without lateral translation. Observedrotation axis aligns NEGATIVEinitialmodelX
(dot.99999977), notworldZ orinitialmodelZ; fittedspeed2.0917rad/wallsec. Thisone
axisdoesNOTestablishgeneralbindingorunits. Native7530A0 rotatesinputusing body
quat->matrix69B30 before childVT58 (74BBB0), whose chaincalls physicsactorVT140.
Needmeasurethatmatrix/actualchildinput thenindependentaxes/zero toqualifyunits.

Innerchildhookattachedinsidecallbackbutno explicitflushbeforeimmediateNativeFunction
call; missinghookoutputis NOT proofbodycallabsent. OfficialFridaJSAPI documents
explicitInterceptor.flush for suchcases; defaultNativeFunction alreadyallows
Interceptorcallbacks, do NOT assume defaultsuppresses them or add trapsallwithout
need. Preservefirsttrace; add observers/flush to exactSAMEinput in freshbaseline.
Owned35364 stopped,C33DLL/PDBrestored,all36filesmatch after-angular-z...159.json=[].
Privatehold20281completed/reset. No productionangularcodechanged.

Angularoriginal182 succeeds source12regularreceipt/query. Original753040 input
[0,0,7], bodyquat[fromnormalnativegetGlobalPose-likeout] matrix69B30 captured at
753138; child74BBB0 input[5.869148,1.975227,3.263679] equals B*[0,0,7]within2.4e-7.
BodyB differsmodelR/bodyZ=-modelX. Originalcallobserved innativeenginecontext;
bridge-reentrantNativeFunctiondiagnostic168 hadnoinnercallbacksdespiteflush,
soNO assumptionsaboutmissingcalls/defaulttraps. Owned15160 stopped,C33restored,
all36matchafter182=[]. ControlledworldZprototype195 (owned33004) now overrides
onlyownedchild74BBB0/caller7531E3 parameter[0,0,2] inside ORIGINAL angularfacade
call/lock, no second setter. NeedglobalZaxis/unitproof beforeproductionwiring.
Angular159 leading2.09fit contaminatedbyalreadyintegratednative7 spinfirststep
(.1156945=7/60*.9916667), thennew2steps(.0330555=2/60*.9916667)decayratio.9916667.

Rightofflinegrip191 FAILS192:165triintersections/index tipbone69. Rootcause197:
unposednative/defaultrightfingerclosedcurveat.65 isNOTmirrorofleftcurve; thumb0
mirroragrees1e-7 butfourfingerrotation/translationstronglydiffer. DoNOTshiftprop.
Part0handextract174 INVALID(no rightfingerbones); propercombinedhands part1
contains1177verts perhand/bones0..105. Correct180rightNPZ usesactualpart1.
183leftpalmskinmatchesacceptedpreferredleft1.6e-8, rightpalmskinisdifferent.
198rawmesh0exactmirrorpositions duequantization:1114/1177nearestmatches differ
onlypackedX-1quant(3/8192), otherswristasymmetry. No handmeshtranslationguessed.

FreshC++helper189 supportsactualnativepalm51/105; freshleft196 paletteEXACTequals
old25thumb0/fingers.65 baseline. Held-onlyrightprofile202 retargetsmeasuredleft
heldpalette32 through actualrightinversebind/parent matrices, retainsEXACTnative
rightjointroottranslations (maxprepreservationerror.471micrometre). No default
freehandrigtouched. Staticactualrightwholemesh204:3077broadpairs/0triintersections
with SAME proptransform191; fixesmeasuredcurvecause, no proptranslationadjustment.
Held-onlyleftprofile206 endpoints reproduceleft32; roottranslationerror.266um.
Heldthumbcontrol1 keepsmeasuredcontactposture; fourfingercontrolsgradual0..1.
42exactC++profileposes/fullactualhand+regulargrenademesh checks208:21samplesper
handall0intersections. This isofflinefinite-sampleproof, NOT runtimecomfort or
allintermediatecontinuoussweepproof. Profilesprivateonly, notdeployed. Private
plot-env Matplotlib/NumPyadded becausebundled/defaultPythonlackplotlibrary; no
release dependency. sourceactualknife9e06658 remainsunchanged.

October10 world-angular qualification and source candidate13:
- Actual knife WORLD-X216:14samples, axiserror2.46e-6; firststep.03288899,
  native decayratio.98666682 (knife differs from grenade). Receipt1/1/0,
  actualknife stock3->2, original sweep/player exclusion preserved, no exceptions.
- Regular WORLD-Y244:14samples, axiserror3.68e-6, firststep.03305567,
  decayratio.99166814; receipt1/1/0. Regular zero256:14samples,
  maxrotation1.79e-7 radians; receipt1/1/0. Private overrides reused ORIGINAL
  angular child call under existing facade lock; no second setter or query.
- Owned36964/29816/14376 stopped; C33DLL/PDB restored; all36 files match
  respective baseline231/245/257=[]. Normal runtime/settings/saves preserved.
- Source adapter now appends world angularVelocity[3] at request offset128:
  Request144, HandFrame232 unchanged. Two exact-byte-guarded hooks retain original
  facade753040/child74BBB0; TLS scope admits ONLY original launcher263FDF,
  owned physics object, child caller7531E3. Original body iteration/orientation
  lookup/locks remain; only owned child input replaced. Missing application
  rejects terminalreceipt. No per-frame allocations/logging/extra physics queries.
- 134 boundarychecks pass; fullprivate candidate13 builds DLL
  C5AF2C890A0163FE693AEB1A80B5CCD787B8A2814366F1FC044842D5FBA9FC42,
  PDB7295C59E87BC4FC6E6242B016B88DC7E6EA8933B94A68321EAAF2584D75835F7.
  NativeSymbols13 fresh/request144. LIVE SOURCE PROOF STILL PENDING.
- Offline knife profiles222 normalbothhands pressure224 all42samples0hits.
  Fixed actualknife transform217/pairedrightreflection223, leftnativecurve
  thumb1/fingers.9 retargeted to actual rightbind, exactroottranslations retained.
- Alternate family exactnamedbind remap240 fourprofiles succeeds. Actualalternate
  fullmesh pressure247:regularbothhands42samples0hits; knifebothhands fullgrip
 12hits each (allprevious40samples0). Diagnosis258 examples middle fingertip
  bip01_[lr]_finger22 intersects knife triangles. Profiles remain private;
  no deployment/approximate prop shifts. Need measured alternate fingercontact
  endpoint correction and renewed fullgeometry/runtime proof.
- Frontend bodypickup/heldrender/controllerthrow, sticky/fire grips, lifecycle
  interruption/recovery verification remain unfinished. No useraction needed.

Alternate knife contact correction266 changes ONLY middle digit2 closed locals to measured pressure.95 endpoint247; exact native translations preserved (max .201um). New actualalternate wholemesh42samples267 ALL0hits. Props unchanged/default free rigs untouched. Still private/offline.
Source13 firstlive272 FAILED angularapplication (flag0/native15spin persists, receipt consumed1/launch1/reject1). Owned32824 stopped/C33restored/all36match273=[]. No speculative code change. SAMEcandidate13 diagnostic274 measures caller passed to selection and child hook before altering source; Frida observer effects must be distinguished. Owned37996 currently active/private.

Source13 cleanobserver288 PASSES realknife: actualcaller263FDF/selection1, ORIGINAL childinput[2,0,0], angularApplied1/receipt1/1/0, 14samplesworldaxiserror2.96e-6/firststep.03288902/knife decay.98666613. No Frida angularparam writes. Earlier272/285 failure was observer _ReturnAddress contamination; doNOTrelaxcaller guard. Owned6752 stopped/C33restored/all36match299=[].
Independent foreignnested fixture firstfailed98: unselected facade inherited outerAngularScope. Source now temporarily clears onlythat nestedforeignscope and restores onnormal/exception return; nullscopeunselectedfastpath retained. 141checks/fullcandidate14pass. DLL93E3F4CC6E2ABBBD0601ABD8E1A2E1DB550EB4F53D3A5C6BBF3B1A3F9C6925AB PDB30D152FC1F6C129879306381B7A915E4636E83DC752D719D98DC53FABF0A060A. Exact14maps/Request144. Privateowned25708 active for knifeX/regularY/firezero native stock regressions. No sourcecommit/deploymentto user baselineyet.

Candidate14knife306/regular307 LIVE PASS angularApplied1/receipt1/1/0/nativeplacement+sweep/playerexclude preserved; axiserrors3.50e-6/2.97e-6, exact measured nativeknife/grenadedamping preserved. Fire308 ALSO receipt1/1/0/angularApplied1/world0 with14pose samples. Then18 firstchance systemexceptions outsideMetro codeafterreceipt. NOT proven crash/regression; need fullmodule/code/backtrace and baselinecomparison. Owned25708 stopped/C33restored/all36match313=[]. Samecandidate14fireONLY315 owned38268 active; request1/actualtype13stock4/nootherthrows; bounded8sec detailedExceptions + KernelBase.RaiseException codes/flags/trace, no sourcechanges. Need gameplay/focus/holster/holdtrace thenmirroraliveandbaselinecleanup.

Fire-only324 rootcause qualified: sourceAngularApplied1/receipt1/1/0. KernelBase.RaiseException code40010006/flags0/2params originates OutputDebugStringA; matching firstchance exceptions typeSYSTEM/moduleKERNELBASE, phase0(aftercompletedreceipt), not accessviolations. Installed Windows SDKwinnt.h2624/ntstatus.h1390 define DBG_PRINTEXCEPTION_C=40010006. Freshmirror325 shows NORMALdeathmenu/nativefire burned simulatedplayer; process respondingTrue. Diagnostictraceunload delayed untilownedprocessstop; no gamecrash observed. Owned38268 stopped/C33DLL/PDBrestored/all36baseline matches328=[]. No fix or settingschange needed. Candidate14 nativeangular path verified actualknife/regular/fire. Sticky unavailable(count0) stillunverified, as are frontend/grips/lifecycle/recovery. Saveadaptercheckpoint, continueauthorizedwork.

Normal lifetime337 partial observer trace: consumeEnter/return and deferredEnter/return all thread16412, stock3->2, C9 0->1->0, C8 0->1. Selfcell targetobject+A0/count8 before/count9 afterconsume/count12 at deferred. Ownerfull118/componentB0 share sameplayer+A0 target afterconsume (224->225->227/228 refs). No sharedref mutation. Launchreceipt1/1/0 stillpasses.
Probe attached alleged fullDelete VT0, which is actually2320 movrax,rcx/ret identityfunction; label INVALID, no destructionproof. Frida cannotintercept4byte stub and raisedprobe error; laterloopcomponentmetadata skipped. Restoredowned8756/all36match342=[]. Neverassume vtable0 destructor. NativeA820 initializer allocates viaA7C0, setsCelltarget=slot/count8=1;63D8C0 recyclescell to pool. Need allocator stride/invalidation/destruction qualification beforeproduction lifetimecode. New344 samecandidate14 owned29528 active, observes ONLYcomponent20 anddumpfull40/component20vtableentries/bytes/read-onlyhelpers. rawDWORD12 deliberatelyunqualified, not flags.

Lifetime tables349: actual scalar deletion routine fullVT10=1CBEC8, component cleanup1BFD38, base2A3150->25D160->230C80; component20=1D5104 ret0 and is not cleanup. Attaching that3byte stub failed; original native normal release still completed1/1/0. Native consume/deferred all thread38336, stock3->2, C9 0->1->0. Restored355 all36=[].
Read-only live code359/362 decoded360/364 qualifies ownerref release lockxadd/recycle and allocator cell stride16 (A780). No release/refcount mutation. Restored363 all36=[]. On-disk lifetime-code356 outputs INVALID because executable code is protected; live-vtable356 and reference-live357 remain valid. A740 starts midinstruction, don't interpret prefix.
Private365 cancellation fixture changes only measured native deferred R9 argument1->0 for exact owned realknife phase3/pending1/caller2FCE72. This exercises original documented no-launch branch without manual stock/refcount writes; source unchanged. Capture finalphase/consumed/attempted/launched plus230C80 nativebase code. Owned38536 active, baseline365, latest366 logos. No cancellation fix has been deployed.

Native cancellation370 reproduces adapter bug: private exact owned helper R9=0, native C9 cleared1->0, stock3->2, active0, final adapterphase3/consumed1/attempted0/launched0 after1.3sec. No stock/refcount/pose/spin writes. Owned38536 stopped and accepted C33 restored/all36match376=[].
Source fix: original2639C0 deferred helper observed return marks finished only exact owned pending request. Both launch and no-launch arguments pass unchanged; completion avoids post-native actor dereference, preserves native consumed result without refund/timeout. Eight-hook install includes exact live prologue guard/rollback. Native callback identity snapshot and final request/object recheck under existing SRW lock prevent older return from finishing newer request; lock never spans original native call, unrelated path does not acquire it. Queue clears completionflag. Waiting dispatcher recognizes native finished-without-attempt as rejected terminalreceipt.
Fixture378:192checks pass, including normalrelease, no-launch cancellation, absentpending, unrelatedcomponent, nativeexception propagation and acknowledgement/new-request before old callback return using same actor. Full isolated candidate15 build started, runtime proof still pending. No frontend pickup/render/controllerrelease implemented yet. Source baseline0efe77c retained.

Candidate15 fullbuild192checks passes but firstlive380 diagnostic failedbefore queue (NULL bodyangular trampoline), so runtime launch/cancel evidence absent. Rootcause exact native deferredprologue guard omitted REX40. Live122 rawbytes are40 53 48 83 EC20 80 B9 C9000000 00; current source corrected13byteguard, no relaxed match. Owned37344 stopped/C33DLL/PDB/all36 restored392=[]. Candidate16 c34-native-cancel-guard-16 fullbuild in progress,192checks393pass. Need fresh16 exactsymbols/request144 and matching probes, assertNativeReady1 before attaching. No functional source cancellation proof or userbuild installedyet. No sourcecommit.

Candidate16 buildFAILED C1088 compiler intermediate write: Cdrive free2.65MB. No Metro active and acceptedbaseline restored392. Sourceguardcorrection unchanged192checks393. LosslessNTFS compression compact/C/I/Q ONLY ignoredphysical-throwables BMP captures in progress, preserving content and paths. Cfree already1.35GB duringcompression. Compiler temporaryfiles redirected via child-shell TEMP/TMP to freshowned H:/MetroVR-private-work/body-throwables-20261009/compiler-temp-cancel17. Newcandidate17 c34-native-cancel-guard-17 buildstarted; failed16 preserved, never deploy16. No sourcechangesduringbuild.

Candidate17 fullbuild PASSES,192checks393. DLL8E243AE26D56EDA8658C375611482678130758D802A22B1CA9E9396425F7C1A8 PDB647FF78619F7F893102EB0CAA55215D4A5018CCEF749346DAD28F5549EC9E6D4. Exact17maps/Request144 prepared394, probeassertReady1/bodytrampnonnull beforeattach. Owned31024 active/baseline394/safemode declined, runtimeproofpending. NTFScompression completed443privateBMPs 10.13GB->5.37GB, Cfree4.74GB; paths/content retained, no deletes/globalsettings. CompilerTEMP/TMP childonlyHtemp17.

Cleanup complete403 at explicit userpause: Cfree 21419376640 bytes, ~19.95GiB/~21.42GB. LosslessNTFS BMP/BIN/PDB compression only; no files deleted/moved. All36protected currentfiles+backups matched recorded hashes aftercompression. OwnedMetro31024 closed/C33 restored; candidate17 runtimeproof pending. Pause allwork until userresumes.

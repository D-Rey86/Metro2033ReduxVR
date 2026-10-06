# Native visual-item replay: isolation work in progress

## Held geometry route approved — 2026-09-28

User reported "Seems to be good" after the requested held-rendering headset
check. Installed DLL and archived geometry-candidate DLL both verified SHA256
`1C68F5021CE9124BCE146328CDFA0F26B5A2658CA3E7D77CD925BE9107D08217`.
This is the NEW approved baseline, superseding678 for future experiments.
DLL/PDB remain archived as `Builds/charger-fallback-20260928/`
`d3d11.geometry-candidate.*`; accepted-source/ preserves relevant source.
The older d3d11.approved.dll in that folder is678, not the new baseline.
No additional deployment or game run made on acceptance.

Charger can move out of active feature work. Deferred: level availability
(including Lost Tunnels), intermittent cancellation investigation unless it
recurs, and later shared equipment placement calibration. The new route removes
the identified held per-part material fallback failure; user acceptance does not
claim every possible engine/device failure was exercised.

## Held geometry-only candidate — 2026-09-28 (awaiting headset acceptance)

User deferred intermittent cancel/regrab issue and authorized fallback work.
Restored VRPose.cpp EXACTLY from approved678 source snapshot using scoped patch;
SHA256 of both source files is7D5E5206F2D8CA79347584F63E01A5680EF90C5AE8F03B9A5EE792D2CD795265.
Deferred cancellation reader/recovery and diagnostic code NOT in this candidate.
Saved instrumented source under charger-reliability/failed-source before restoring.
Unused lifecycle header/tests and opt-in trace build property remain historical;
do not infer active runtime behavior from their presence.

Installed DLL SHA256
`1C68F5021CE9124BCE146328CDFA0F26B5A2658CA3E7D77CD925BE9107D08217`.
Archive: `Builds/charger-fallback-20260928/d3d11.geometry-candidate.dll` and matching
PDB. Verified approved678 backup `d3d11.approved.dll` in same directory; before/
contains pre-change renderer sources. Metro was closed; SteamVR untouched.
Restore approved DLL immediately if headset test fails, before another adjustment.

Root cause addressed: old held ReplayStereo validated current material/lighting
inputs separately at each of six draws, so late failure returned a part to legacy
pose after earlier parts were already custom. Cannot undo those submitted draws.
New route uses native live material/camera/outputs with only private geometry,
instance pose, and non-live VS constants replaced. No held ReplayStereo material
preflight, private context-state swap, or per-part lighting qualification remains.
At native body draw, coordinator freezes one rigid-hand parent, all six canonical
instances, and preflights all six immutable Geometry references. Decision is once
per frame; failed readiness retains legacy route for that entire frame. Later
known parts use that committed geometry/pose without material-dependent fallback.
Generation mismatch still refuses cross-scene ownership. Existing native stereo
BeginTwinPass/EndTwinPass handles live camera and render targets for each eye.

Route is before legacy sPendingWeaponVB/SubstituteLeftHandChargerInstance gate,
so those per-part substitution failures cannot split a committed assembly.
Preserves exact native shader/count, viewmodel, layout, gameplay, hidden-mesh and
feature guards. Geometry.Submit saves/restores VB0/VB1/IB and non-live VS constants
INCLUDING constant buffer ranges; writes only existing private instance buffer.
No new textures/cameras/readbacks/physics/native-buffer writes/per-frame logging.
Extra COM references retain already owned buffers, not duplicate GPU allocations.
Native body animation upload/needle/root transfer and waist replay are unchanged.
Binding costs changed; no live frame-time comparison or universal vendor claim.

Verification: all23 C++ programs passed; real D3D tests on WARP AND local hardware:
1067 context ownership,107 pipeline/archive,784 pixel/stereo/phase,264 routes,
64 live-texture checks per backend. Real cold charger asset suite1331 checks per
backend, including six geometry substitutions preserving sentinel CB ranges,
other native bindings, and existing measured pump/gauge animation fixtures.
Release build passed (existing third-party PDB warnings); binary audit14 excluded
development names plus positive equipment resources. No live game run this turn.
Synthetic GPU tests are not headset acceptance or proof of all rare engine cases.

User check requested: grab, rotate wrist, pump while watching gauge, stow/regrab;
look for missing/misaligned parts, lighting changes, double vision, or regression
in hand attachment. No placement, handle, body yaw, input, watch or laser changes.
Do not declare release-complete before that check. Native level availability and
intermittent cancellation remain explicitly deferred.

## Diagnostic did not reproduce lockout — 2026-09-28

User reports diagnostic test worked correctly. Read all55 trace events from
F9DB473E5A1118E5F4D977BF551DC7B02AC5D8746F39630A963D67B24B917BC7.
Preserved receipt at `Builds/charger-reliability-20260928/`
`cancel-events-successful-reproduction-attempt.tsv`. With Metro closed, restored
approved678AAEC2 DLL and verified hash. Diagnostic DLL no longer installed.

Observed: cancellations at frames3076 and3237 occurred in PullingOut(state1),
without native dispatch, followed by Idle/state0 eligible presses at3163 and3288
(flags101, nativeFF, valid previous-frame contact). The latter led to native draw
at3314. Thus both cancelled sessions rearmed successfully. Subsequent native
stow/reset and pickup cycles also succeeded. At4045 and4117, flags32868 indicate
contact geometry rejection only (contact failure128 shifted8 plus normal
gameplay/body/native-known flags100), not a stuck state or stale contact. At4191
contact passed again and draw dispatched at4245. These later misses do NOT
establish the cause of the user's prior lockout; do not widen the handle.

Earlier conclusion that baseline A/B conclusively isolated a candidate bug was
too strong: reported failure remains real but is intermittent/unexplained; the
same candidate logic with event instrumentation passed. No speculative code fix,
release promotion, or request for another identical test. Candidate source still
unapproved; keep approved installed build while deciding next evidence-gathering
step. Refused-draw recovery and whole-item fallback still not release-complete.

## Baseline regrab confirmed; diagnostic reproduction — 2026-09-28

User confirms cancel/regrab works with approved678AAEC2 restored. Candidate
regression is established by this A/B; exact blocking condition not yet proven.
Do not fix by guessing which state failed to clear. Failed source preserved in
`Builds/charger-reliability-20260928/failed-source/`.

Built and installed a diagnostic reproduction of failed candidate with
`MetroChargerCancelTrace=true` (Release/x64, MetroVisualEquipment=true,
MetroTestHarness=false). Archived DLL/PDB: `d3d11.cancel-trace.*` in same directory.
This deliberately retains the failing logic, NOT a new attempted fix. No native
state writes or widened handle; contact predicate only gains reason reporting.
Metro closed during installation; SteamVR untouched. All23 tests and build pass;
does not establish diagnosis or runtime correctness. Approved678 backup retained.

Temporary trace `game/VisualGestures/charger_cancel_events.tsv` records at most96
events; starts on first event in each process. Only press/release, eligibility,
attachment reset, native stow, dispatch, and native recovery. No per-frame logs.
Macro is opt-in for VRPose.cpp only; release binary audit now rejects trace name.
Trace columns include gesture state (0idle,1pulling,2completed), attachment bits
(1session,2valid,4sawOut,8dispatched), visual state, native/request bytes, and last
contact validity/frame. Eligibility flags:1nearHandle,2nearWeapon,4gameplay,8menu,
16gamepad,32bodyPose,64nativeKnown,128nativeOut. Higher bits are contact failure
shifted8:1snapshot,2invalidContact,4staleContact,8epoch,16recenter,32device,
64transform,128geometric overlap failure. Other event flags are event-specific.

Requested sequence: normal grab/pump/stow once, short pull/release, try grab twice,
then exit. Read trace and restore approved DLL before further experiments. If
trace does not reproduce, report that rather than asserting a cause. No renderer
fallback work mixed in. Source still contains unapproved candidate lifecycle.

## Cancellation candidate failed — rolled back 2026-09-28

User reports an incomplete pull returns the charger to the waist, but subsequent
pickup fails. Normal complete pickup/stow allowed another pickup before that.
Do NOT treat cancellation candidate6E5AEB7A as approved. With Metro confirmed
closed, restored archived approved678AAEC2 DLL to the game. Candidate source and
archived DLL/PDB retained for investigation; no replacement fix deployed.

Code comparison: UpdateNativeChargerGesture release branch sets state=Idle,
ownsPress=false, visualState=0 and pull offset=0 in BOTH builds. Before-threshold
release resets attachment in both. New Pickup observer is armed only after native
action dispatch (threshold completion), not on initial acquisition. Thus the
report alone does not establish an uncleared gesture state or the new pending
state reader as the cause. Need distinguish true pre-threshold cancellation from
native dispatch/recovery and check exact approved-build behavior. Requested one
baseline comparison: cancel a short pull then attempt pickup again. No nearby
transform/state adjustment without that evidence. If baseline also fails, inspect
press/contact eligibility and native state with bounded event-only diagnostics;
do not enable broad per-frame logging or expand handle volume speculatively.

## Cancellation recovery candidate — 2026-09-28 (awaiting headset check)

Installed release candidate SHA256
`6E5AEB7AD709AC141D8CE694954CEF37A3404551C7AB550718F60B407DB7BE6C`.
Metro was closed; normal SteamVR left untouched. DLL/PDB archived as
`Builds/charger-reliability-20260928/d3d11.cancellation-candidate.*`.
Approved baseline remains `d3d11.approved.dll` in that directory (SHA678 above).
If the candidate regresses, restore that approved DLL with Metro closed before
trying another change. No assets, markers, placement, or configuration changed.

Root cause: the void player wrapper +288EE0 returning is not native acceptance.
Previously a completed pickup that never reached native-out could retain its
controller attachment indefinitely. Reset also left the hidden-visual state and
pull offset behind. New read-only lifecycle policy arms only after our action
dispatch and releases when current charger is FF and requested charger is FF/5,
or equipment ownership changes. Requested=1 remains pending without a timeout;
unknown reads/values do not invent cancellation. Native active/transition states
remain unchanged. Reset clears attachment, observation, visual state, and offset.
Existing once-per-frame native state read is reused under the attachment lock;
no additional query, native write, hook, diagnostic output, allocation, or scan.

Evidence from the authoritative memory-layout game reference:
- +4FA8E0 writes equipment+6CA=1 and returns acceptance; +4FA7D2 cancels to FF.
- +4FA87A writes requested holster=5; current state is active-slot+1A.
- +4FE470 copies active state to stack+50; +4FE4E6 separately copies equipment+6B0
  to rbp+140 using +506A30, which copies field+1A (+506A9B/+506A9F).
- +500C1C tests desired draw=1; +500C69/+500D05 tries the native draw transition.
  A delay does not imply rejection; pending draw must be retained.
- +500F95/+50103B and +4F6EEF clear requested state on completed stow.
The new reader validates producer/consumer instruction signatures once at runtime;
unsupported signatures leave the recovery disabled. No void-return reinterpretation.

Verification: release build succeeded (existing NktHookLib PDB warnings); all23
C++ test programs passed, including662148 lifecycle policy checks. Release binary
audit passed13 development-only-name exclusions and positive equipment resources.
Compared source to the approved snapshot: changes confined to attachment lifecycle,
native state observation, and its test. No new live run or visual acceptance yet.
Ask user for normal grab, several pumps, stow/regrab, and release an incomplete
pull. A naturally refused draw should return to waist; that failure case remains
unverified in-game until observed. Do not claim the policy tests prove it.

Whole-item rendering fallback remains OPEN and deliberately not combined with
this candidate. Held replacement happens at six separate native draws across
three render phases. ReplayStereo preflights both eyes atomically per part, not
the entire assembly; a later part can fail after earlier custom parts are drawn.
A next-frame fallback latch cannot undo those draws. Need either a proven
pose-consistent native fallback or an all-assembly submission strategy, preserving
fresh phase-specific lighting/depth and the approved rigid hand attachment. No
speculative fallback transform or renderer modification made. Level availability
and calibration menu remain deferred as requested.

## Approved release cleanup baseline — 2026-09-28

User confirmed "Yep, looks good" after the marker-free release build headset
check. Approved SHA678AAEC2D6B758F469427AEDA27FD29B129FABD0E1A326BCCD4E4989DF00FCE7.
Preserved DLL and relevant source before reliability work in
Builds/charger-reliability-20260928/. Prior pending-acceptance notes below are
historical. Cancellation/refused-action recovery and whole-item fallback remain
the current work; no model, placement or handle-volume change requested.
User authorized proceeding. Latest usage check reset to0% used; retain latest
explicit1%-remaining stop threshold, do not reset credits on user's behalf.

## Release-mode live check — 2026-09-28

FINAL CLEANUP: Metro and all isolated SteamVR processes confirmed exited via
SteamVR's normal Quit confirmation (Alt-F4 alone did not close Metro). Restarted
normal SteamVR with all VR override environment variables removed from child.
All27 backed-up saves and normal registry/settings/mod calibration hash-identical
after exit; no save/config restoration needed. Leave release candidate678AAEC2
installed for the requested headset smoke check, with test markers retired.
Rollback if that check fails: close Metro, restore d3d11.approved.dll and copy
the five files in retired-markers back into game/VisualGestures. No assets removed.

User authorized exclusive PC use for testing. Candidate678AAEC2... installed;
five test markers moved recoverably to Builds/charger-release-cleanup-20260928/
retired-markers. Approved02B6B695 DLL remains d3d11.approved.dll in same archive.
Normal SteamVR closed normally; reused validated private charger-pose-harness
runtime-profile/driver-v17. Release DLL has NO harness server. Direct child-only
VR_PATHREG_OVERRIDE/SteamAppId launch PID70472; observed startup, declined safe
mode to retain settings, used bounded right-A pulses for Continue/Dead City.
No synthetic grab or native action dispatched in this run.

LIVE evidence: Tools/inspect_equipment_runtime.cpp uses matching PDB (age79),
read-only OpenProcess/ReadProcessMemory + DbgHelp symbol loading; no injection,
debugger attachment, target write, pause, or new in-game diagnostics. External
tool compiled /W4 /WX; local Debuggers/x64 dbghelp copied alongside it. Initial
deferred-PDB check fixed by forcing symbol load; local statics require exact
ChargerCoordinatorProbe function scope, NOT one of its generated destructors.
It samples existing Boundary gate twice, accepts identical reads, and identifies
expected_=4, started_=true, blocked_=false as three completed replay phases.
This follows actual assembly.Replay success in render mode, not just permission.

runtime-three-minute.txt:100 stable samples,48 completed phase states,
elapsed256687ms since coordinator start (filename understates actual elapsed).
runtime-after-limit.txt:100 stable samples,48 completed phase states,
elapsed320156ms (5m20s). Thus three-phase stereo replay continues beyond the
old300000ms limit. Explicit production mode render=true, enabled=true,
ready=true, assetReady=true, depthReady=true; diagnostics counters zero by design.
The reads are non-pausing samples, not atomic snapshots of all globals and not
continuous every-frame proof. Full mirror images show progressing gameplay but
the fixed synthetic HMD does not frame waist: no headset visual/interaction or
performance acceptance claimed. Did NOT change approved placement to frame it.

At pre-exit comparison all backed-up save files, normal OpenVR registry,
SteamVR settings and vr_menu_settings.txt were byte-identical. Normal-runtime
restoration/final exit verification recorded below when complete. Candidate
needs headset smoke test before acceptance; cancellation/whole-item fallback
remain open exactly as in the first-stage record below. Last usage98%/2% left.

## Release cleanup first stage — 2026-09-28 (NOT deployed)

User requests continued cleanup until input is needed or usage reaches 1% left.
Last check 95% used/5% left. Approved installed build remains 02B6B695...;
preserved with source snapshots in Builds/charger-release-cleanup-20260928/before
and d3d11.approved.dll. No game launch, runtime interruption or deployment yet.
Asked permission to temporarily close currently running normal SteamVR for an
isolated longer test; awaiting user answer. Computer-use skill and Playbook
local Metro handoff inspected; no UI input issued (only app inventory).

Implemented an explicit MSBuild MetroVisualEquipment=true mode, independent of
MetroTestHarness. Default build settings NOT promoted yet. Production candidate
built with MetroTestHarness=false / MetroVisualEquipment=true; archived as
d3d11.release-candidate.dll (SHA256
678AAEC2D6B758F469427AEDA27FD29B129FABD0E1A326BCCD4E4989DF00FCE7).
Shared feature guards cover input, renderer,
hand-contact publication, depth range and camera freshness. Harness command
server remains separately compiled only by MetroTestHarness.

Production mode enables approved cold asset loading, attachment, foreground
depth and repaired native body without five test-marker files. No coordinator
expiry (development observation/pilot timers preserved). Startup/pipeline/live
source probes excluded, bounded grab trace optimized out, coordinator report
IO/counters and redundant diagnostic preflight disabled. Removed diagnostic
geometry-log map lookup outside its disabled logging guard. Geometry, grab
selection, mounts, animation transfer, gauge, native pumping, camera/watch/laser,
and per-part fallback decisions otherwise unchanged. Existing functional
validation and scene invalidation remain active. Not a claim all unrelated
historical mod diagnostics have been removed.

Validation: Release/x64 build passed, all22 Tools/run_cpp_tests.ps1 suites passed,
including63850 handle,4309 mount,22023 body ownership,2032 lifecycle and3760128
native input checks. Tools/audit_equipment_release_binary.py passes:13 test
marker/report/server names absent with positive equipment-resource controls.
No runtime, long-session, hardware-performance or headset acceptance yet.

Cancellation investigation (STATIC only): private GameReferences/metro_dumped.bin
memory-layout image, capstone RVA288EE0..288F96: wrapper calls equipment vtable48
action4C/flags1, saves AL into EBX and branches on acceptance before applying
listener side effects. Existing void wrapper invocation-success is NOT acceptance.
RVA4F8D30 dispatcher has earlier global/equipment rejection; 4FA7EC..4FA8F1 handler
can return0 or set equipment6CA pending state1/5 and return1. Therefore reading
only active slot11A immediately after call or adding a timeout cannot prove
refusal/cancellation. No new hook, inferred pending-state fix or timeout deployed.
Need validated observation of dispatch result plus later native pending-state
resolution; old runtime-confirmed byte receipts cover wrapper/handler but not a
new acceptance observer. Renderer still replaces per exact native part; each
ReplayStereo validates both eyes before drawing, but later parts/phases can fail
after earlier parts were already drawn. Whole-assembly recovery remains OPEN.
Do not call this stage finished release cleanup or mark those edge cases solved.

## Lateral pickup policy correction — 2026-09-28

ACCEPTED: user reports "Ok that's better" after testing lateral correction.
Installed DLL verified SHA256
02B6B695A424068BD5B2B9432F46DECF34367354D08E66B254CB74F22496F471.
This is the new approved baseline; archived d3d11.candidate.dll below matches.
Accepted-run capture saved as contact.accepted.jsonl. Temporary contact marker
moved out of the game into measure_charger_handle_contact.retired.txt in the
same archive (recoverable); diagnostics disabled on next game launch.
No further source or DLL change for acceptance. Historical pending-test and
rollback instructions below describe the pre-acceptance stage only.

User reports FC725 still grabs too far left/right. Archived that DLL, source,
and all eight bounded press/hand records under Builds/charger-handle-lateral-20260928.
Restored approved 9CB022 DLL before modifying the candidate. Root cause in
selection policy: SAT contact permits the hand-box centre to lie outside the
handle's ends while its volume overlaps. No evidence of a placement regression.
The trace lacks eye0 and exact query outcome; do not claim an exact reconstruction
of each captured successful pickup from it.

Added CanGrab: measured contact-box centre must lie between the unexpanded
handle-local X end planes, AND existing full SAT contact must pass. This centre
is a geometric hand-box reference, not an anatomical palm/grip point. No fitted
offset, smaller collider, angular gate, or target padding. Both exact ends and
all tested wrist rotations remain eligible. This intentionally disallows
edge-only sideways grabs to leave room for neighbouring equipment.

63,850 CPU checks pass, including 2,304 wrist orientations, exact endpoints,
1mm outside each lateral endpoint despite volume overlap, other-face air gaps,
and invalid transforms. Release x64 harness build passed (existing NktHook PDB
warnings). Installed candidate archived as d3d11.candidate.dll in that folder.
Runtime feel is NOT yet accepted. User should check each end/middle and misses
beside the handle. Only initial pickup policy changed from FC725: placement,
rigid held attachment, hand/weapon depth, animation, watch, laser, holster and
legacy nonpreview paths unchanged. No new GPU work, allocations, scans, logs,
or device queries. Existing bounded eight-attempt contact marker remains for
this check; retire after acceptance. If rejected restore 9CB022 from
Builds/charger-handle-contact-20260927/d3d11.before.dll immediately.
User explicitly authorizes continuing this fix even below 5% remaining usage.

## Authoritative endpoint clarification — 2026-09-27

MEASURED HAND / HANDLE PICKUP CANDIDATE INSTALLED:
FC725AAA8FC31F029A2FFBABA4123F8245A3AD72E108876490AA89C0306A8126.
User accepted inward placement9CB022, wants pickup reduced to fixed handle for
future adjacent waist items. Baseline9CB022 DLL + changed source backups stored
Builds/charger-handle-contact-20260927/before and d3d11.before.dll. Restore it
immediately if candidate fails, before another adjustment. Current source is
NOT the old failed raw-controller point test.

Target: exact previously measured 187-vertex fixed-loop envelope, unchanged
13.1104x6.0791x0.9521cm, NO target padding. Hand: an oriented CONTACT BOX, not
triangle-accurate collision, fitted to1109 palm/finger vertices of the normal
left-hand mesh posed with embedded preferred palette. Bind-wrist plane
x=-.77399553541 (existing measured wrist coefficients) excludes sleeve-side
vertices. Box full extents18.6706x13.3705x8.87572cm. This is a conservative hand
collider; it can include air between fingers/curved surfaces. Do not describe
it as exact mesh contact or confuse hand size with enlarging the item target.

Tools/audit_hand_contact_geometry.py decodes normal-hand-reference binary assets
in C:/Projects/Metro2033ReduxVR, matches independent runtime centroid coefficients
within1e-6, derives PCA axes and verifies all selected vertices within header's
box. Snapshot output geometry-audit.txt in candidate archive. Uses numpy only.
No scipy dependency. Header ChargerHandleGrab.h uses15 separating axes and exact
current relative transform; supports arbitrary wrist rotation and rejects gaps.

Renderer publishes controller-local calibrated hand basis from its completed
desiredInstance and existing same-frame EquipmentSnapshot; input applies that
basis with CURRENT cached controller/HMD/body poses. Accept current/previous
render frame only, matching body epoch/recenter/controller identity. This avoids
using the old raw controller origin or a personal fitted grip offset. Eye0
placement is accounted for: native hand inverseC versus equipment inverseC*(-E0)
means visual hand centre includes E0 in the common head-centred contact frame.
Frame/calibration packet invalidation rejects unknown/stale contacts.

Only initial pickup while native charger away and attachment preview enabled
uses new test. Already-out broad holster gesture, classic nonpreview path,
weapon guard, pull threshold, current(.05,-.50,.08) placement, rigid rendered-hand
parent, pump/gauge, depth, watch, laser unchanged. Normal/default pose and mapped
late-visible hand supported. Other skeletons/custom preferred-pose overrides
fail closed; no guessed collider or broad fallback. This limitation was stated
before deploy. No claim that all game levels/custom poses now support pickup.

29288 CPU tests passed: full envelope corners, all15 axes across2304 wrist
rotations,1mm air gaps beyond all faces including rotated hand radius, invalid
transforms, current controller/calibration/eye/handle composition. Geometry audit
passed. Release/x64/MetroTestHarness=true build passed, existing warnings only.
No live headset correctness yet. No GPU changes, captures, extra render passes,
pose polling, device enumeration or runtime mesh scans. Numeric matrix caching
per rendered hand; collider intersection only on grip edge.

Existing bounded contact marker re-enabled for at most8 grip/hand pairs so a
failure provides evidence without another dedicated run. Previous game jsonl
preserved as contact.previous.jsonl; retire marker after user check. User test:
grab each end/middle of loop with changed wrist rotations; try body plate/empty
space with hand clearly away from handle; normal lift/pump/holster once.

INWARD PLACEMENT CANDIDATE: user accepted rigid-hand/height build162861
("that's better"), then requested10cm closer to body. Changed ONLY shared anchor
Z .18->.08 metres; anchor now(.05,-.50,.08). Height, orientation, rigid rendered
hand attachment, depth, pickup box, pump/gauge unchanged. Anchor remains inside
existing pickup volume. Source diff verified as constant+comment only; build
Release/x64/MetroTestHarness=true passed. Installed with Metro closed and hashes
matched:9CB0226653517AE1E0705EF6B36A7EDA53C7AF06BB8C01B6F51F230411587FE8.
Baseline162861 and prior VRPose.cpp preserved in Builds/charger-inward-20260927/;
candidate archived there. No new runtime test or visual acceptance claimed.

HEIGHT + RIGID HAND CANDIDATE INSTALLED:162861013A223DE989A4D24E831345D7614FB6706DA162D75AADE9BC64805E57.
User accepted depth candidate BBDC appearance ("looks fine"), requested another
8cm raise and reported charger movement within hand during hand movement.
Clarification: stationary hand doesn't show movement; user explicitly requests
"static"/"rigid" attachment instead of further observation-only tests.

Preserved BBDC DLL and VRPose/HackerContext/coordinator sources under
Builds/charger-height-and-held-audit-20260927/. New shared anchor (.05,-.50,.18)
is exactly8cm above previous -.58 and still within unchanged broad pickup box.
Changed runtime attachment parent from independently reconstructed controller
placement to completed rendered left-hand basis plus submitted wrist pivot.
Source difference: raw-controller item adapter subtracts eye0 before inverseC;
completed left hand uses inverseC with its separate calibrated wrist transform.
Do NOT assert a measured numerical cause of user's slip: no movement capture
was collected. The new invariant is a rigid child of the exact rendered hand,
not a guessed controller offset or smoothing parameter.

RenderedHandAttachment in NativeVisualMount.h captures inverse(hand)*itemParent
at first fresh rendered pickup, preserving that frame's item pose. Subsequent
frames use hand*fixedRelativeParent. One parent cached per frame/generation for
all6parts/both eyes, including pre-native pull and native replacement. Hand frame
uses completed rotation and submitted wrist pivot, NOT remote animated mesh
origin. Reset on inactive attachment/scene loss. Missing fresh hand before first
part rejects custom replay instead of using a stale hand; native replacement
then falls back to untouched native draw. No native hand/watch/calibration writes.
Pump/gauge relative-bone transfer unchanged. Broad pickup remains unchanged.

Mount tests4309 passed CPU: preserve pickup, rotated/translated hand with separate
head-space offset, constant hand-local transform, all-parts same-frame cache,
stale hand rejection/reset, existing stereo/controller math. MSBuild x64 Release
MetroTestHarness=true passed (existing NktHook PDB warnings). Installed with Metro
closed, hash verified; normal SteamVR and previous depth shader/marker untouched.
No runtime visual acceptance yet. Proposed held-alignment measurement code was
removed BEFORE deployment; no marker or capture created. No new diagnostics,
readbacks, device queries, draw calls, surfaces or allocations in the hot path.
If candidate fails, restore BBDC baseline immediately before further changes.
Next user check: height, rotate/move held charger without pumping, then pump and
holster normally. Check static grip and unchanged pump/gauge behavior.

DEPTH CANDIDATE INSTALLED — headset acceptance pending. User reauthorized
continuing below15% to5% and has a reset available. Do not use/reset credits.
Installed with Metro closed; normal SteamVR untouched. DLL SHA256:
BBDC132B475DF018B27B330A75A1D7908B20FF7B9C85AC233F628B66078AF202.
Archive Builds/charger-depth-audit-20260927/d3d11.candidate.dll matches installed.
Verified baseline23D647 is d3d11.before.dll in same folder; restore immediately
if visual candidate fails. New marker VisualGestures/test_equipment_depth.txt;
private asset equipment-depth-detail.bin SHA256
EA54C0BDD171E1ECEAE4DF6968E1EF38D0AC08CE0E41F90070C836E739AA83DD.

Implementation: EquipmentDepthRange.h records the actual numeric depth range
at successful native left-hand pose submission, qualified by same frame and
StereoTwin generation. Conflicting/nonfinite/world/stale observations rejected.
At body phase, freeze that range for all six waist replay parts. Missing range
or failed private shader setup retains old world replay. Native held replacement
does NOT opt in. No hand transform, calibration, watch, gun, input, pickup-region,
body-yaw, geometry or world-depth writes changed. This is occlusion, not collision
or finger wrapping. Equipment now shares native foreground behavior against walls.

The 84-index private PS uses one added MAD_SAT before depth linearization:
normalizedDepth=saturate((sampledDepth-MinDepth)/(MaxDepth-MinDepth)). World
samples beyond foreground range become far, avoiding the coefficient-only alpha
failure. Original PS/cb2 remain untouched. CB13 private16-byte mapping uploaded
only on range change, not every frame/eye. Shader/CB created once at asset load.
No new surfaces, cameras, draws, searches, physics queries or runtime readbacks.
Private context restoration tested; native/held replay after variant tested.
One bounded log receipt after successful three-phase replay:
"Equipment depth: shared hand range ...; private detail shader active".
Actual live range/receipt has NOT yet been observed; no automated Metro run made.

Offline generator Tools/build_equipment_depth_shader.cpp uses existing Migoto
assembler on the original62476B887061B62E binary; refuses unexpected instruction
matches/occupied CB13. Stored output tested with original captured shader.
Tools/test_native_visual_pass.cpp passed1121 checks BOTH WARP and local hardware:
LESSEQUAL foreground/front-behind/world ordering; actual PS alpha and nonzero RGB;
both stereo layouts; nonzero minimum; wrong/stale/conflicting range; return to
original shader; caller CB13/PS/viewport restored. R24 quantization amplifies alpha
precision at range .04; this fixture's derivative bounds oneLSB <4.7e-5, so only
compressed-alpha fixture uses5e-5 tolerance (default1e-5 elsewhere). All six real
pipeline recipes have zero raster depth/slope bias; depth sampler7 point-filtered.
MSBuild Release/x64/MetroTestHarness=true passed (existing missing NktHook PDB
warnings). No all-headset, AMD/NVIDIA pair, frame-time or visual acceptance claim.

NEXT USER CHECK: move left hand across/in front/behind fixed loop without grip;
does handle cover portions behind it rather than entire hand always foreground?
Then one normal grab/pump/holster cycle; check charger details/lighting remain
normal and watch/weapon unchanged. Broad pickup remains baseline; handle-only
contact alignment is still separate unfinished work, not enabled by this change.

DEPTH INVESTIGATION (no candidate deployed): baseline installed remains 23D647,
also preserved in Builds/charger-depth-audit-20260927/d3d11.before.dll. No runtime
source changes made. Extended Tools/test_native_visual_pass.cpp only; its prior
version is archived alongside that DLL. WARP passes 843 checks using the actual
captured 62476B887061B62E pixel shader, including separate-eye and array layouts.
Hardware run and headset acceptance NOT performed for this extension.

Saved FrameAnalysis-NativeCharger-20260926-021412-300 draw239 PS cb2 confirms
depth_xform=(-9.98461533,10,65,0), identical buffer hash1a7328c6 at native hand
draw12 and charger body14. Earlier FrameAnalysis-2026-09-26-010315 draw228 has
the same depth coefficients. Captured pipeline recipes all enable LESS_EQUAL;
only body writes depth. Thus this is not an ALWAYS-depth-state problem.

New actual-shader GPU fixture proves a viewport-only change is unsafe: with
viewZ=1m and background1.25m, alpha=.5 in world depth, but becomes0 when sampled
depth is compressed to0..04 without changing interpretation. Dividing cb2's A
coefficient by.04 restores .5 for foreground depth but incorrectly makes alpha0
at a WORLD-depth pixel. Do not deploy either simplistic change. Need explicit
mixed foreground/world depth handling for this one private detail shader as
well as matching hand/equipment depth ordering. Native shader's depth sample is
followed by mad(A,depth,B), reciprocal, subtract viewZ, then saturated fade.
No private shader patch or foreground mapping implemented yet. Do not alter
global native hand/world depth, calibrated hand placement, or pickup bounds.

Potential next investigation: private replay-only depth-sample unmapping with
foreground-range handling; qualify exact live hand depth range, projection and
per-phase ordering. Existing source documents MaxDepth .04, world1; saved
FrameAnalysis log records RSSetViewports calls but NOT actual viewport values.
Do not call those logs independent numeric viewport confirmation. Preserve
held-native replacement behavior and depth-sensitive lighting/transparency.

Latest account check:87% weekly used (13% remaining). Latest user-provided
AGENTS instructions specify stopping below15%; older conversation permitted5%.
Clarify continued authorization before further work under the renewed15% rule.

VIDEO FOLLOW-UP: reviewed sampled frames from user video
C:/Users/Dustin/Videos/2026-09-27 22-05-45.mp4 (30.56s), with detailed frames at
11.5/16.5/19.1s. Hand moves across charger but appears foreground over overlapping
charger surfaces. User identifies intentional hands/weapons-over-world behavior
and may add collision later (NOT authorization to implement collision now).
HackerContext.cpp IsViewmodelPass documents native viewmodel depth compression
to MaxDepth .04 versus world 1.0; cached waist replay currently inherits each
world-phase sRSViewport. This supports a depth-domain mismatch, not a positional
constraint stopping the hand. Exact per-part depth-state fix remains unqualified.
Keep global hand/weapon foreground behavior; investigate shared equipment/hand
depth ordering separately from the measured raw-origin pickup mismatch. Do NOT
move calibrated hands to solve occlusion, globally disable wall protection, or
claim physical collision is required for correct equipment overlap. No DLL or
gameplay code changed for this video review. Installed baseline remains 23D647.

CONTACT CAPTURE RECEIVED: six press/hand pairs, same frames 2128/2174/2224/
2366/2416/2469, same body epoch1128, normal skeleton0, worldScale1, all
weapon_guard=false. Archived charger-contact-measurement-20260927/
charger_handle_contact.user.jsonl. Restored installed 23D647 clock baseline and
retired measurement marker after game closed; no new pickup fix deployed.

Transforming recorded desired hand landmarks through the exact recorded head
and shared body matrices gives these anchor-relative ranges (metres): raw
controller x .09075.. .12591, y -.09350..-.07793, z .02750.. .07817; visible
hand centroid x .01333.. .02559, y .01010.. .01366, z -.01213..-.00334.
Thus raw-controller point is outside handle at all six user grip attempts while
visible hand centroid remains near it across both wrist orientations. Wrist is
approximately .11m above anchor; it is not the grip centre. This confirms the
point-selection mismatch, NOT a universal palm/contact offset or volume.

User additionally reports hand stays "over" waist charger, never around it.
User clarified "Whole hand stays above it", not merely fingers failing to wrap.
Need short overlap/movement video to distinguish hand position from depth/draw
ordering; the six stationary press samples cannot resolve that distinction.
Source confirms normal hand uses frozen preferred
pose, not handle-responsive finger animation. Do not move calibrated hands or
call a centroid a palm to fix an ambiguous symptom. User requires entire handle
available at ANY hand rotation, not calibration to the two captured poses.

Geometry source located (read-only): C:/Projects/Metro2033ReduxVR/Builds/
normal-hand-reference and Tools/extract_normal_hand_reference.py; original
12,132 hand draw in GameReferences/watch_capture.rdc. Normal hand anatomy
coefficients/desired transform in HackerContext::BeginLeftHandBonePalette.
Potential next work: measured hand contact shape, rotating with submitted hand,
against unchanged handle bounds. No arbitrary radius/offset yet authorized as
a measured solution; fixed-grasp animation is a separate appearance requirement.

LATEST: bounded contact measurement build prepared on restored 23D647 behavior,
NOT another hit-target candidate. Hand source trace shows desired wrist = raw
controller + rotated saved wrist offset; posed hand centroid is elsewhere again.
Do not treat controller origin, wrist, whole-hand centroid and palm contact as
interchangeable. Failed handle test provided no measured press coordinates.

Marker VisualGestures/measure_charger_handle_contact.txt enables at most eight
grip-edge samples per process. VisualGestures/charger_handle_contact.jsonl pairs
press snapshots (raw controller/head/shared body/anchor/scale/weapon guard) with
same-frame solved hand receipts (desired matrix, posed wrist/centroid, saved
offset, skeleton). Only record hand after the private rigid instance is uploaded;
reuse existing CPU values. No geometry, placement, input or watch behavior writes,
extra pose polls, palette evaluation or GPU readbacks. Bounded file writes on
press/its hand receipt only; no continuous trace. Missing hand receipt is explicit
absence of evidence, not zero-valued hand position. Remove marker after capture.

Gate tests pass: cap eight, reject wrong frame, reject duplicate hand receipts.
Build passed. Baseline and sources preserved in
Builds/charger-contact-measurement-20260927/. Required user measurement: normal
charger-usable gameplay (not Lost Tunnels), six brief grip taps with the visible
hand naturally at the fixed loop handle, release between taps, no lifting/pumping.
First three usual wrist angle, next three slightly rotated wrist while reaching
the same part of the handle. Normal broad pickup remains working. Do not fit an
offset blindly from these samples; distinguish actual hand landmarks, intended
contact uncertainty, source alignment and point-vs-volume interaction.
Installed with Metro closed, marker enabled, candidate/game hashes match:
E2CDF36935BDE08AE8B28C99DBD043CA9FD8B435F2FA2C19545B8A364AC94E38.
Awaiting user contact capture; no live measurement results yet. Normal runtime
and harness activation unchanged.

CURRENT: handle-only candidate FAILED headset usability: user cannot grab it.
Immediately restored installed 23D647C4545864C2101D568FCE8B54E9FB5C54E163D59F03F3675C77C61F9C6B
with Metro closed; hash verified. VRPose.cpp integration reverted exactly to its
pre-experiment source (no diff against charger-handle-grab-20260927/before).
Offline header/tests and failed archived DLL retained as evidence, not enabled.
No wider/offset guess deployed. The failed test used a POINT at the raw controller
origin inside a 9.52mm-deep handle envelope, not a calibrated hand/grip contact
volume. Offline tests proved envelope math only, not hand alignment/usability.
Need measured controller-to-grip/contact alignment and contact semantics before
the next handle-only candidate. No press-position trace was available from the
usual d3d11 log in this run; do not assert the exact missed axis or offset.

LATEST: handle-only initial pickup candidate.
Installed candidate SHA256 15E9DA9A00A031BE3E29E853A0824A6CF59AEA0874BD067257D32A0A585B5958
with Metro closed; archive and installed hashes match. Build/tests passed,
headset qualification pending. Normal SteamVR and markers unchanged.

User requested no grab area wider
than the fixed loop. ChargerHandleGrab.h uses the measured 187-vertex original
root-weighted loop bounds from native-charger-waist-mount-20260927/mount-audit.json.
Approved body vertex hash reverified as 99e467e941fa52a69bd2a792eec5223de2159271ad5f5aa01768e452ba1fe096.
Renderer anchorFromRoot maps these to anchor-local bounds
[-.062255859375,-.060791015625,-.0047607421875] through
[.06884765625,0,.0047607421875] metres. Envelope includes loop opening, not
triangle-perfect surface collision. No padding/controller radius/palm offset.
Uses existing controller tracking point in the SAME shared body frame/anchor as
the visual; alignment with perceived hand grip remains a headset-test question.

Only initial pickup changes; native-out waist click for holstering, existing pull
threshold, pumping, gauge, body yaw/timing and other equipment paths unchanged.
New bounds lie inside old charger waist volume and outside mask/filter volumes.
2,902 tests pass: six outside faces, exact bounds, 361 body headings, old waist
false positives and invalid input. No new queries, scans, allocation or GPU work;
one finite check and six bound comparisons on initial grip press.
23D647 clock build and source backed up in Builds/charger-handle-grab-20260927/.
Headset check must verify handle pickup succeeds and beside/below it cannot pick
up; no runtime/visual success claimed from CPU tests. Availability and residual
slow-turn choppiness remain deferred; five-minute preview limitation unchanged.

DEFERRED by user: charger availability/ownership gating. Lost Tunnels is a
confirmed user-reported reproduction: waist charger appears; grabbing it does
not switch the right hand from the gun to the native charger-use hand. User
reports charger use is not permitted there. Current QueryNativeChargerOut only
distinguishes drawn/put-away; it does not establish ownership or permission.
Future fix must identify authoritative availability and gate visibility AND
acquisition; do not guess level exclusions. No code/deployment change for this
report. Current QPC candidate improves turning, but user still reports mild
choppiness during slow turns; smoothness is not fully resolved.

LATEST follow-up: user approves shared body orientation behavior but reports
choppy turning. Measured GetTickCount64 quantization (52/180 zero-dt frames at
90Hz) and changed only equipment elapsed clock to QPC. Full evidence in
WAIST_BODY_ORIENTATION_AUDIT.md. Pre-change EEA532 build/source preserved in
Builds/equipment-yaw-clock-20260927/. Follow policy and geometry unchanged.
Installed QPC candidate 23D647C4545864C2101D568FCE8B54E9FB5C54E163D59F03F3675C77C61F9C6B
with Metro closed; archive and game DLL hashes match. Build/tests passed;
headset turn-smoothness comparison pending. No extra game run performed.

LATEST: user confirmed raised height/pickup "worked really well"; this does not
independently approve the entire held pump/gauge cycle. Shared equipment yaw is
now integrated as a headset-test candidate. See WAIST_BODY_ORIENTATION_AUDIT.md
for policy, affected paths, tests and remaining visual qualification. Baseline
0AA5008EFC455EDB0F18569D56F211FB3E76708A43921007976BF9E014EACA12 and pre-edit
sources saved in Builds/shared-equipment-body-20260927/. No model/lighting edits.
Installed orientation candidate EEA53223015375218FD72B916DACAEF1FD67864DE185D5D02832370895E284ED
with Metro closed; normal runtime untouched, harness disabled. Headset check pending.

CURRENT height adjustment: user found charger too low/hard to grab. Raised the
shared rendering/acquisition anchor8cm, from(.05,-.66,.18) to(.05,-.58,.18)m.
Both sites now consume sChargerWaistAnchor, preventing a pickup-position snap.
Existing grab bounds remain unchanged: new height is inside[-1,-.32], so there
is no need to expand charger input into the filter zone. Held calibration,
animation, action thresholds and other equipment untouched. Incremental build
passed and installed with Metro closed; no extra game run. Previous candidate
and source saved under Builds/charger-height-20260927/. User confirmed the raised
placement/pickup works well. Older pending-height notes are superseded.

### Isolated in-game handoff exercised — 2026-09-27 evening

CURRENT INSTALLATION: after restoring/validating normal runtime, exact7F6F1D
candidate reinstalled for the user's required headset appearance check. Attachment
marker enabled; harness marker remains retired/disabled. Old held report archived
so the next report is fresh. Normal vrserver verified without MetroSim loaded.
Accepted rollback remains pre-game/d3d11.baseline.dll (2A0FAA). Five-minute cold
preview limit still applies. User check: fresh Continue, grab/lift from waist,
move/rotate the left hand, pump several times, then holster. Evaluate one visible
charger, complete parts/working gauge, and hand alignment. No visual approval yet.

Candidate7F6F1DFD15F53FA634327663961BB8030B8289D2F5F4A5E937AE01FBB2DA58F2,
PID60316/session345762218. One focused Dead City run; no user action needed.
New isolated simulator v17 supports bounded position/yaw leases (<=1s, finite
and range checked, common monotonic sequence, independent input/pose expiry).
Offline control tests pass; live OpenVR pose-selftest proves movement/rotation
readback and automatic return to the fixed fixture. Normal driver untouched.

After observed intro/Continue/loading prompts and confirmed gameplay image,
client charger-grab moved the left controller into the existing waist volume,
pressed grip, lifted25cm, and released. Native state became out=true without a
harness draw request (command_id0). All leases expired with neutral buttons.
Harness then requested holster; native result passed/out=false. Fresh
native_charger_held_handoff.json reports attempts[834,834,834,834,834,834] and
replaced_stereo_parts[834,834,834,834,834,834]: every recorded native part attempt
was replaced in both eyes. This is LIVE execution/freshness evidence, not pixels.
Pump input was NOT exercised. The fixed mirror view does not adequately show the
whole charger; held.bmp does NOT establish appearance, gauge visibility, hand
alignment or seamless pickup. Do not claim these were visually approved.

Artifacts: Builds/charger-pose-harness-20260927/ (candidate, launch receipt,
captured reports, images, pre-game backups, v17 build and isolated runtime-profile).
Two temporary activation markers moved to this archive, not deleted. Metro and
private runtime closed; restored accepted2A0FAA DLL and restarted normal SteamVR.
All27 backed-up save/profile files, normal OpenVR registry, normal SteamVR settings,
and vr_menu_settings.txt hash-identical after the run. No save restoration needed.
Next specific gap is visual framing/hand alignment and pumping on this route;
do not rerun the same handoff-count check without a new question.

### Latest: held-use route connected, not runtime-qualified or deployed

Supersedes the pickup-only limitation below. Same opt-in attachment marker.
VRPose retains the acquired attachment through native draw/use and grip release;
known out->away returns it to the mount. Cancelled pre-threshold pickup, failed
native action invocation, invalid tracking, controller-role device change,
recenter, mod menu/gamepad mode, and scene invalidation revoke the attachment.
Input updates reuse the role lookup and cached frame poses; no new pose query.
Normal gesture thresholds/action dispatch and native pumping remain unchanged.

At each exact native charger part draw, after existing hand substitution and eye0
restore, the coordinator can draw that SAME cached part in BOTH eyes at the shared
attachment. Body uses the current-frame transferred native bones; all six use
canonical instances under one parent. Live PS constants/textures come from that
exact native draw, with registered eye-specific depth. Native draw is skipped
ONLY after synchronous ReplayStereo success; failed preflight keeps native.
No blanket suppression, no extra draw on success, no GPU readback added. Existing
native hand substitution/readbacks still run before this opt-in route; performance
improvement/removal of that work is NOT claimed.

Remaining risks before deployment: runtime camera/frame publication and native
source availability are unverified; per-part fallback could visually split the
assembly if only some replacements succeed; native animated hand placement may
not match the new acquired item pose. A successfully invoked native action that
never transitions to out still needs an authoritative cancellation signal (no
guessed timeout added). Existing body_cube_missing is not resolved. Direct visible
item hit-testing/shared torso orientation are still separate unfinished work.

Evidence: development DLL builds; targeted real-D3D Pass suite619 checks each on
WARP/local hardware, including both-eye prevalidation and state restoration.
This verifies the reused primitive, NOT the new gameplay adapter. No game run,
new marker or deployment. Candidate and pre-edit sources archived in
Builds/charger-held-handoff-20260927/. Installed headset baseline remains2A0FAA.

### Latest development connection (not deployed)

Opt-in METRO_TEST_HARNESS marker:
VisualGestures/test_charger_controller_attachment.txt. Marker is NOT installed.
VRPose now acquires the attachment when the existing charger pull is armed,
using the head/controller poses already read by the input path. During that pull
it publishes a locked, current-frame head-space transform; the coordinator uses
that one transform for all six cached parts. No render-side pose queries, extra
device enumeration or changes to gesture thresholds/action dispatch. Pose epoch
uses controller recenter generation; stale frame or recenter rejects attachment.
TrackingItemToHead handles the existing game-Z convention and translation scale.

The exact native body observation hook (entry to DrawIndexedInstanced, before
native hand/eye patching) now requests its existing CPU b8 snapshot and uploads
current-frame animation into the cached model once per frame, only with known
charger-out state and matching configured view generation. Missing snapshots do
NOT trigger readback. Scene invalidation restores the immutable rest palette.
All of this is gated by the same opt-in marker; no new observer report/logging.

Important: this is pickup/animation plumbing, NOT the completed use handoff.
Existing Completed/state2 still hides the proxy and native use is untouched.
Native suppression is deliberately NOT enabled. Gameplay hook timing, frame
publication and visual continuity have not been runtime-verified; do not claim
the CPU tests prove them. Full use needs a qualified held replacement route.

Verification: development DLL compiled (existing C4250/NktHookLib PDB warnings);
2696 targeted mount/attachment/head-space checks pass. No extra game run or
deployment. Candidate SHA CF86E7E27D8AD8423487B53EE062E1A8A060C4128F22806C004F520ADBF36212.
Installed baseline stays2A0FAA; pre-edit sources saved under
Builds/charger-grab-integration-20260927/before/.

Controller attachment follow-up: NativeVisualMount.h::ControllerAttachment now
captures inverse(controllerTrackingAtGrab)*itemTrackingAtGrab once, then composes
the current controller with that fixed offset. No guessed grip rotation or snap;
scene/recenter epoch mismatch rejects the pose, explicit reset releases it.
This is a CPU foundation, NOT yet wired into VRPose/input or enabled in-game.
Targeted test_native_visual_mount passes1650 checks including acquisition
continuity, translated/rotated carrying, stereo composition and invalidation.
Pre-edit files archived in Builds/charger-controller-attachment-20260927/before/.
No game run, deployment or installed DLL change in this step.

Integration constraints established from source: SubstituteLeftHandChargerInstance
uses the completed native hand delta for the body but orthonormalizes that delta
and independently centres the five rigid details. Do not reuse its final body
matrix as a common parent for cached detail instances: those compensations are
not one common transform. The persistent asset should instead use one acquired
tracking-space anchor for ALL six parts, with private body bone animation.
The existing coordinator/Assembly validates each of three phases independently,
not the entire future frame atomically. Body success alone must NOT suppress all
six native parts. Visibility handoff still requires a qualified replacement route;
no global suppression flag was added. Existing body_cube_missing remains open.

Use ONE continuously visible repaired charger: waist -> controller-held -> pump
with the real working gauge -> waist. Native charging logic/animation may run
underneath, but hiding the waist item and showing a separate native held item is
NOT the agreed final interaction. Older hide/switch plans below are superseded.
Keep the currently accepted build until this route is qualified; do not suppress
native rendering prematurely. Shared body orientation applies to all equipment;
grip-and-drag menu calibration comes after equipment integration.

Persistent animation connection: CachedCharger now retains its immutable authored
3856-byte body palette and can transfer measured native bones into its own GPU
palette, shared by both eyes. Source-frame mismatch is rejected; exact body and
scene identity still MUST be established by the future caller. No runtime hook
is enabled yet. Native animation evidence already exists (257 fresh captured
poses), so this step needs no additional game capture. Grip placement, six-part
held rendering, and duplicate-native suppression remain integration work.

Verification: cached-asset targeted suite passes1115 checks each on WARP/local
hardware, including all257 measured pose uploads, stale/malformed input rejection,
explicit rest reset, and preserved surrounding context bindings. Body transfer
reference suite passes248273 checks against the existing captured fixtures.
Windows max macro collision exposed by the new include was fixed with the
standard parenthesized numeric_limits call (no global macro change).
These are API/state/math checks, NOT rendered animation or headset acceptance.
No game run, full mod rebuild, deployment, native suppression or input change.
Installed DLL still2A0FAA; matching headset-approved archive verified before edits.
Pre-edit sources saved in Builds/charger-persistent-animation-20260927/before/.
Next: qualify the native pre-patch palette at the exact body draw against the
current scene, connect the held controller transform for all six parts, and only
then gate native visibility on complete replacement readiness. Do not use GPU
palette readback or assume a draw-observed palette remains live after holstering.

## CURRENT: headset startup/reload/native-use accepted — 2026-09-27

User confirms all requested checks worked: startup, Load Last Checkpoint, native
draw/pump/holster and waist return. Installed SHA remains
2A0FAA859FC4F49F8B57BC0D19E16C01F577FBF3F922F09B14B30378E190FA3D.
DLL, active test markers and fresh receipts preserved in
Builds/charger-scene-lifecycle-20260927/headset-approved/. Latest headset-accepted
functional/appearance baseline, NOT a diagnostic-clean release.

Fresh receipts: scene0 epoch4/gen50/frame1370,93 complete stereo frames;
scene1 epoch6/gen50/frame3053,86 complete stereo frames. Changed epochs with same
generation demonstrate reconfiguration beyond startup; exact invalidation cause
is not recorded. Each also has3 body-phase rejections, body_cube_missing only
(first frames1319/3018). No replay_failed or other reason recorded. Strict
zero-failure audit does NOT pass. Do not claim harmlessness or a fix without
source/freshness evidence. Preserve user-visible acceptance separately from that
remaining investigation. No code/deployment changes on this confirmation.
Five-minute preview limit remains; body orientation/grab integration still pending.

## NEXT USER CHECK: lifecycle reload not yet exercised — 2026-09-27 evening

Session CLOSED; normal SteamVR restarted, no MetroSim driver. All backed-up saves,
normal runtime config/registry and vr_menu_settings hash-identical. Installed candidate
2A0FAA retained for bounded user check; test_native_charger_cold and lifecycle markers
active, existing repair marker untouched; harness marker retired. Automated receipts
archived and moved out of game to runtime/retired-receipts so next files are fresh.
Five-minute test window begins at cold initialization; no release package changed.

PID68236 candidate2A0FAA passed initial render audit90 complete frames,180/720/180
draws, zero failures, epoch4/generation50. Initial receipt was written behind the
loading panel; subsequent image confirmed actual gameplay. It is not reload proof.
New external-client pause-menu chord (LT+right stick, finite leases) opened native
pause menu and verified neutral on both controllers. Ordinary left-down pulses and
keyboard3/Down did NOT change selection. Do not blindly repeat or mislabel this as
renderer failure. Checkpoint reload was NOT issued. No native charger action sent.

Source issue identified: gameplay flag latches permanently; mod-menu flag is not
native pause. Native pause/loading coverage remains a separate unproven integration
gate. Do not claim general menu/load safety from SceneLifecycle CPU checks.

Candidate prepared for user fresh-start + checkpoint reload + native charger use
within five minutes. Preserve approved775755 backup; no placement/control changes.
Runtime archive contains raw images/receipts; pause-client/ contains bounded command
client, W4/WX build passes. No full suite rerun for diagnostic-only changes.

## LIVE TEST: lifecycle candidate — 2026-09-27 evening

User explicitly approved temporary SteamVR closure/PC use. Private session PID68236,
candidate2A0FAA859FC4F49F8B57BC0D19E16C01F577FBF3F922F09B14B30378E190FA3D;
runtime/ under Builds/charger-scene-lifecycle-20260927 contains launch receipt,
pre-session profile/settings and candidate. Approved775755 backup in parent.
Opt-in test_native_charger_lifecycle extends only this test to300s, at most8 separate
per-epoch receipts, counters reset on invalidation. Cold renderer and harness markers
enabled. Restore approved DLL, retire lifecycle/harness markers and restart normal
SteamVR before handoff. Normal build output currently dev, not for packaging.

Source caveat discovered while preparing reload: IsGameplayModeActive is a permanent
startup latch, NOT native pause/load state. VRMenu::IsOpen is the mod menu. Therefore
do not claim native menu transitions trigger SceneLifecycle just from those names.
This session measures actual reload generation/epoch behavior; existing pause/loading
signals are separately available in VRPose but are not yet used by coordinator.

## CURRENT: user approved cold-start appearance; lifecycle work in source — 2026-09-27

User confirms fresh-load charger looks right, slightly low. Preserve placement as
approved baseline until per-item calibration; do not change offset opportunistically.
Future calibration preference: VR-menu Calibrate mode, directly grip/drag each item
to desired position (right grip suggested, not final binding). Defer implementation
until all equipment is ready; stored offsets should remain relative to common body
frame. This is separate from normal equipment-use grabbing.

Preserved exact installed775755 approved DLL/marker and pre-change coordinator in
Builds/charger-scene-lifecycle-20260927. Installed game remains unchanged. Added
SceneLifecycle policy and cold-development coordinator integration: invalidate scene
references/phase gate on gameplay eligibility or view-registry generation change,
retain device assets, wait past transition frame, and allow one complete route
configuration attempt per epoch. Failed configuration stays closed until actual
invalidation. No device-recreation support claimed. No timeout/input/anchor change.
2032 CPU lifecycle checks cover stable frames, menu re-entry, same-frame generation
change, stale/duplicate completion, failed configuration, zero generation and wrap.
Runtime reload/appearance acceptance is pending; do not label this deployed or proven.

Efficiency request: reuse established evidence, focus regression checks on changed
paths, avoid redundant captures and builds, batch headset requests where practical.

## CURRENT HANDOFF: cold-start render passed, awaiting headset appearance — 2026-09-27

Cold-render PID10476 completed and CLOSED. At startup without a native charger
action: init frame3849, result00000000,31ms; strict rendered audit passes61 complete
frames, draws122/488/122, zero failures, masks1/30/32, generation50. Archived fresh
metro_harness.json proves command_id0, idle, charger_out false. The subsequent
native out5s/away5s cycle passed. This proves submitted stereo draws, NOT visible
waist pixels, headset comfort, nonzero lighting, other scenes or performance.
Forward-view simulated capture loading.bmp is actually gameplay (hands/watch/world).

Installed for user inspection: unchanged775755E0846521B256C9767DBC089DA710A0B7D13272162E58A3984CBBAC1D92.
Only test_native_charger_cold.txt and existing test_repaired_native_charger.txt
active. Harness marker retired to cold-render/; no simulated controls in normal
runtime. Prior174E4A and original coordinator marker preserved in cold-render/.
All backed-up save/profile files, normal OpenVR registry, SteamVR settings and mod
menu settings hash-identical. Normal SteamVR restarted without override variables.

User test: fresh boot -> Continue -> look down promptly BEFORE ever drawing the
charger. It should be at the approved waist position, fixed loop up. Pilot expires
90 seconds after gameplay starts; disappearing at expiry is expected. Ask whether
it appears immediately and matches prior approved appearance, both eyes/lighting.
No direct body grab or new body-yaw behavior is implemented by this change.

Normal build rebuilt MetroTestHarness=false, passes20 retired-report marker checks,
metro-harness-v1 absent; SHA3087D54619723B4F0152874D02F04B09834CFB7FC35F5FFB4D2D02B4F772AA14,
archived d3d11.normal-release.dll. Installed candidate deliberately remains dev-only
for bounded visual acceptance. No release package updated. VRPose hash unchanged
A75A37EDD0A8CE4ABD54B0B7A3455BCF46CC9AF1E248DE43CE53D21D6105F21B.

Still required before shipping: generation/scene lifecycle, settings/headset/GPU
coverage, asset validation/sharing and startup timing (31/62ms measured one-time
loads, not hitch acceptance), recurring-path performance audit, full body/grab
integration, animated functional gauge. Do not infer those from this startup test.

## CURRENT: body mismatch resolved by measured timeline; cold render next — 2026-09-27

Timeline PID46808 completed and closed. Five snapshots written (seen/written31).
Only sample0 differs: no explicit raster state, while the saved body has fill3,
cull3, depthClip1. Samples at1/2/3/4 seconds match the saved recipe exactly apart
from frame number. Thus the first-draw comparison was testing a transient state;
no recipe or renderer adjustment is needed for the settled body. Other five parts
already matched exactly. Archive pipeline-timeline/, cycle passed.
Restored174E4A and saved marker before preparing the next experiment.

Cold-render isolated session uses unchanged775755 build, only test_native_charger_cold
and harness markers. Baseline and original marker preserved in cold-render/.
Require fresh cold-init/render receipts, strict rendered audit and command_id0
before any native action. No headset visual acceptance claimed. Normal runtime
is still closed during testing; restore before handoff.

## CURRENT BLOCKER: initial native body recipe differs — 2026-09-27

Pipeline-check PID42496 completed and CLOSED; native cycle passed, receipt seen63,
base_only63, matched62 at frame8693. Only slot0/body differs. Existing check omitted
field-level evidence, so no cause or harmlessness claimed. Restored174E4A/saved
renderer marker, retired check/harness markers immediately after closure. No cold
render candidate deployed. Source now has explicit test_native_charger_cold marker
support, but DO NOT activate until body mismatch is explained.

Added opt-in trace_native_charger_pipeline.txt: read-only body snapshots at first
draw then1/2/3/4seconds, five create-new native_charger_pipeline_body_N.bin files and
native_charger_pipeline_body_timeline.json. Purpose is record differing fields and
time dependence; no guessed pipeline adjustment. Preparing new isolated trace.

## CURRENT: cold preflight passed; pipeline compatibility test starting — 2026-09-27

Cold preflight PID57356 completed: load result00000000, asset_ready true,62ms once
at frame4493. Existing strict schema2 auditor passes90 complete frames, zero failed
phases, masks1/30/32, no replay. Fresh harness status command_id0, idle, charger_out
false proves no semantic action issued during this run. Actual gameplay screenshot
archived. This proves cold resource/scene-input preflight, not rendered waist pixels.
Session closed; restored174E4A and marker, retired cold/harness markers.

Pipeline compatibility run preparing with candidate
C88FBBACFD77AAA79892ED2EF1747F9881BCC84042C04FD0DF299BDEF16FBF6C;
archive pipeline-check/. Only check_native_charger_pipeline.txt + harness enabled.
Run native cycle and require native_charger_pipeline_check.json seen/base_only/
matched all63. New BasePipelineOnly rejects D3D11.1/11.3 logic ops, forced samples,
conservative raster not represented by base recipes. Standalone107 recipe/material
checks each WARP/local GPU pass; new unsupported-state negative tests included.
No rendering enabled. Restore174E4A/saved renderer marker after this run, retire only
new check/harness markers. Normal runtime remains closed; normal rebuild still due.

### Historical cold preflight setup

Private session PID57356, candidate8E58E5E34890060B98239BA92EAAF1283486C73B305C92486EE1C5E632383853.
Archive cold-preflight/ under Builds/charger-startup-resources-20260927. Installed
observe_native_charger_cold.txt FORCES rendering/export off; harness marker present.
No native charger action should be issued for this test: load gameplay and collect
native_charger_cold_init.json + native_charger_cold_preflight.json + failure sidecar.
Cached resources live in NEW VisualGestures/cached-native-charger, approved geometry
untouched. Prior174E4A DLL and renderer marker saved in cold-preflight/. Must close
owned private session, restore them and retire new markers before normal play.

CachedCharger loader reconstructs private pipeline state from archived six recipes,
native shaders and full material mip chains, initializes measured CB sizes with
required live writes, uses existing Pass::Capture inside private Scope. No game
draw/targets/camera/lighting captured. Offline267 checks each WARP/local hardware
pass, including partial sixth-pass failure, unchanged caller state and fail-closed
missing live inputs. No in-game visual or timing acceptance yet; base recipe
extended-state compatibility remains a gate before rendering is enabled.

Dev coordinator cold mode learns shared-shader roles in one frame/generation,
then uses existing Routes descriptor/stereo validation, assembly/live-light guards,
approved canonical instance/anchor and bounded preflight. Old acquisition marker
path remains; VRPose/native input is untouched. Normal build rebuild still required.

## CURRENT: startup-route observation passed; session closed — 2026-09-27

PID2196 session completed, native cycle passed. routes/native_charger_startup.json
has native_mask7, generation50 unchanged; all three pre-native shared-shader roles
matched native output/depth/camera identities EXACTLY, zero conflicts/bad counts.
Body9183 draws/2989 frames; transparent17913/2990; normal119394/2990. First samples
frame4325, last pre-native7316, first native7318. This demonstrates availability in
the tested Dead City scene, not universal scene/settings or automatic-render proof.
Closed private runtime/game, restored174E4A and saved renderer marker, retired
startup/harness markers. All backed-up profile/runtime/mod settings unchanged.
Normal runtime remains closed during continuing development. No new renderer deployed.

### Historical session setup

Private Metro PID2196 was run with no replay/coordinator marker. Installed
read-only startup observer31CE939D034644A972A0EC96CDC83DB7EFCA8F40D45F06F2B6ED652C6E3E922B.
Only observe_native_charger_startup.txt and existing harness marker enabled for this
experiment; approved repair assets unchanged. Archive routes/ under startup-resources.
Question: do ordinary shared-shader draws expose exact body/transparent/normal
output, depth and camera bindings BEFORE first native charger draw? Three bounded
samples; conflicts/count mismatch/generation changes are explicit rejection evidence.
Native draws0/3/5 are positive controls, not initialization. One report at all controls
or60s, no render/resource copies. Finish menu/load, observe gameplay, then native
cycle; inspect fresh native_charger_startup.json. Restore routes/d3d11.before.dll,
saved renderer marker and retire only new markers after normal session closure.

Read-only audit_charger_startup_assets.py proves all eight top mips identical to
the original DDS capture, all six layouts identical, and original body VS5/PS5
equal to approved body/cb5.bin. Four unique full archives (9,961,552 payload bytes)
cover eight bindings (18,350,240 bytes if duplicated). Three parser test groups pass.
This establishes reuse candidates, not implemented sharing or startup rendering.

## CURRENT: both automated startup-resource captures completed — 2026-09-27

Second session completed and CLOSED. Material export acquired all eight bindings
in frame14550, masks[7,1,1,1,1,1]. No-draw coordinator preflight:90 complete frames,
zero failed phases, generation50. Artifacts are in
Builds/charger-startup-resources-20260927/materials/captured; launch/cycle receipts
are in its parent. Exact full-mip GPU recreation and byte-for-byte export roundtrip
passed together with the six real pipeline recipes:211 checks each on WARP and
local hardware. This is resource validation, NOT automatic-startup visual proof.

Material dimensions/mips: body t0 2048/12 BC1, t1 2048/12 BC3, t2 512/10 BC1;
detail99 and180b t0 2048/12 BC1; detail180a,84,180c t0 1024/11 BC3.
All views cover the entire chain. Earlier smaller binding observations do not
establish why sizes changed; do not claim a proven texture-streaming cause.

Restored installed174E4A preview and original test_native_charger_coordinator.txt.
Harness/observe/material-export markers retired to materials/*.retired; pipeline
export marker already retired. Game and private SteamVR closed. Normal SteamVR
still closed pending completion of autonomous work; restore normal availability
before handoff. All backed-up profile files, normal OpenVR registry, SteamVR and
mod settings unchanged. Normal build output rebuilt with MetroTestHarness=false;
metro-harness-v1 marker absent. No source changes to VRPose/watch/laser/native input.

Next gates: independent scene-route discovery and cold asset initialization.
Neither is implemented. Export files deliberately cannot be overwritten in place.
The session chronology below is historical, superseded by this current block.

## Historical: pipeline captured; material session preparation — 2026-09-27

User said keep going after the runtime-access question; assistant explicitly stated
this was taken as permission to temporarily close normal SteamVR. Closed idle normal
runtime through UI. Current backups: Builds/charger-startup-resources-20260927/pre-session
(entire profile, normal openvrpaths, steamvr settings and mod settings).

Pipeline-only automated session PID67360: observed startup/Continue/loading/gameplay,
native out5/away5 cycle passed, acquired all6 pipeline recipes in frame9497. Receipt
captured=63,written=63,1252bytes each; coordinator no-draw preflight90 complete frames,
zero failed phases, generation50. Artifacts in captured/, export-launch.json and
export-cycle.json. Each real recipe recreated exactly on WARP/local hardware;
121 checks per device before later material tests were added. Native stencilRef=1
for body,0 for other passes; sampler masks22/24/44/c4/24/2 hex, sample masksffffffff.
Closed private runtime/game through SteamVR confirmation, restored174E4A preview,
retired only new test markers, restored prior renderer marker. All backed-up profile
files, normal runtime paths/settings and mod settings unchanged after first run.

Subsequently implemented NativeVisualMaterialArchive.h: bounded BC1/2/3-family,
Texture2D-only, full-mip export retaining exact SRV format/range, rejecting scene
targets/cubes, create-new files, immutable reconstruction. This uses cold opt-in GPU
readback ONLY during development acquisition, never release/per-frame replay.
95 standalone pipeline/material checks pass per WARP/local GPU including all-mip
byte roundtrip. Added --recipes and --materials modes to validation executable.
Existing pixel/routes/ownership/live-texture suites pass. Normal output rebuilt
with harness false, but final marker verification still due after this session.

SECOND session currently RUNNING PID23164 in private runtime, collecting material
archives via explicit export_native_charger_materials.txt + observe coordinator +
harness marker. Installed development DLL:
1D76B828AC85D93AECED013C63B0BFECFC9AA702E234533B75653D561F8CB967
archived under Builds/charger-startup-resources-20260927/materials/d3d11.material-export.dll.
Pipeline export marker is absent; prior pipeline files must not be overwritten.
NativeChargerCoordinatorProbe now separately writes8 material archives and a masks
receipt (required[7,1,1,1,1,1]). New candidate has not yet completed in-game capture.
Current screen has passed safe-mode No and intro skip; loading/gameplay still to do.
Finish capture/validation, close private runtime, restore174E4A from d3d11.before.dll
and original renderer marker, retire ONLY observe/harness/material markers, compare
backups, then restore normal runtime availability. Do not leave dev session installed.

## CURRENT WORK: automatic startup prerequisites; awaiting runtime access — 2026-09-27

User requested continued work after questioning draw/holster initialization. Traced
AcquisitionProbe::Capture and Pass::Capture: startup currently depends on six
native draws for shaders/input layout, material textures, CB sizes/ranges/static
constants, samplers, raster/blend/depth state, and separate current scene routes.
Saved geometry is not a complete renderer. Do not fake automatic availability by
forcing a native draw/holster or freezing scene lighting/camera/targets into an asset.

Implemented NativeVisualPipelineRecipe.h development exporter and tests: exact
base D3D11 raster/blend/depth/sampler descriptors, null/default flags, blend factors,
sample mask and stencil ref; no COM pointers or scene surfaces. Fixed-size CPU
queries only during the one-time six-pass acquisition; no GPU readback or repeated
file writes. Binary is a versioned Windows/SDK diagnostic, NOT a validated portable
release asset. Extended state interfaces and import validation remain future work.
37 tests each on WARP/local hardware cover default/nondefault state, masks, read-only
capture, invalid/deferred inputs and create-new binary file roundtrip/refusal to
overwrite. Existing1067 ownership/739 pixel/264 route/64 texture tests also pass on
both devices. 20 retired-camera-report gate passes; compile Release/x64 succeeds.

Dev coordinator additionally recognizes export_native_charger_pipeline.txt ONLY
alongside existing observe/render coordinator activation. On complete acquisition,
writes native_charger_pipeline_0.bin through _5.bin (CREATE_NEW) and receipt
native_charger_pipeline_export.json. Require captured=63,written=63, same frame and
slot identities. render_ready=false explicitly means this export is NOT startup
initialization. Six passes come from the existing same-frame AcquisitionProbe.

Candidate NOT DEPLOYED:
Builds/charger-startup-resources-20260927/d3d11.pipeline-export.dll
SHA256 B03F0077A47E6DEFF834727306BACE286A3643C3A9E22B87D50A18DEDFA7C259.
Pre-change installed174E4A diagnostic copied as d3d11.before.dll; prior coordinator
and test runner backed up, new source snapshots archived. Installed DLL remains
174E4A...; no new marker, game run, save/calibration or SteamVR changes this turn.
Normal output rebuilt with MetroTestHarness=false; harness ASCII marker absent.

Next capture is mechanical and can use Playbook's isolated null-HMD harness. Normal
SteamVR PID63736/vrmonitor20828 are still running. Asked user asynchronously for
permission to close that session temporarily; do not assume approval from lack of
reply. Once authorized, follow existing private-runtime safeguards, retain saves/
settings and use observed UI/harness to acquire recipes without headset action.
Prefer observe-only coordinator marker; no visual test is needed to export state.
Never replace normal runtime settings or globally register the synthetic driver.

Additional archive finding: original frame audit still identifies six expected
passes at draws14,237,238,239,240,245. Original body DDS files have lengths2097280,
4194432,131200 (t0/t1/t2); later binding observation reports512x512/64x64/64x64 live
resources. Content equivalence is NOT established. Do not use old archived textures
as startup replacements merely because shader and slot names match. Native input
layout, shaders and approved geometry archives are available; full pipeline state,
material equivalence and native-draw-independent scene route discovery remain gates.

## LATEST RESULT: diagnostic headset run passed its bounded interval — 2026-09-27

User completed requested capture. Fresh schema2 receipt passes strict auditor:
103 complete frames, draws[206,824,206], zero failed phases, generation50 unchanged,
last complete frame3902. Sidecar at3903 has zero phase/part/reason counts. Archived
both under Builds/charger-failure-reasons-20260927/headset-run-1. This does NOT
identify why the previous run had56 failures, prove a fix, or audit the whole run;
report still covers only the early away>=2.5sec interval. Metro closed at inspection.
Installed diagnostic remains174E4A...; no deployment change this result turn.

User questioned manual draw/holster activation. Clarified it is acquisition of
native rendering resources for the current bounded pilot, NOT intended finished
behavior. Goal is automatic body-item availability after gameplay load. That
requires a validated resource initialization/lifecycle path; do not claim saved
geometry alone replaces currently captured native shaders/materials/state.

## CURRENT: diagnostic-only headset candidate installed — 2026-09-27

User approved ONE shared body orientation for ALL capsule equipment, and replacing
equipment-selection gestures with direct item grabs. Do not implement parallel
gesture/direct-grab dispatch or remove working access before replacements exist.

New EquipmentBodyFrame.h is an OFFLINE policy foundation only; not included by
VRPose or deployed into gameplay. 7,012 checks cover common coordinates, angular
deadband/wrap/recenter, direct grip ownership, cancellation/release-to-rearm and
stationary-hand head movement. Angle30deg is a test fixture, not a shipped setting.
All19 C++ suites pass. Model, placement, camera, watch, laser, native charger input
and gauge are unchanged. VRPose.cpp retains SHA256 A75A37EDD0A8CE4ABD54B0B7A3455BCF46CC9AF1E248DE43CE53D21D6105F21B.

Before connecting the new policy, collect the reason for prior headset phase
rejections. NativeChargerCoordinatorProbe.inl now adds fixed-size counters only:
camera/mount, missing/conflicting screen, missing/stale/changed lighting, missing
qualified textures, replay failure or unclassified preflight; per-phase and
per-part rejection totals. Existing validation/renderer/mount are unchanged;
NO guard weakened. No new readback, GPU resource or per-frame file logging.
Additional comparisons occur on already-conflicting lighting snapshots only.

Installed diagnostic DLL SHA256:
174E4A8212ED79E724010011423BE6E854C8067825634C5AC0B7CF7AAE612226
Archive: Builds/charger-failure-reasons-20260927/d3d11.failure-reasons.dll and source.
Verified CBB7F baseline copied to that directory before replacement. Metro closed;
normal SteamVR PID63736 left alone. Coordinator marker restored; harness command
activation marker remains ABSENT. Repair marker/assets, saves and calibration
untouched. Previous receipt archived as previous-headset-render.json, so game-folder
receipts from the next run are fresh. Approved appearance preview remains in its
separate archive. This diagnostic is NOT a fix or a new runtime acceptance claim.

Need user: launch normal headset/game, Continue, draw REGULAR charger, hold5sec
without pumping, holster, immediately look down/slowly turn head, wait5sec and exit.
No special light or video required unless appearance changes. Bounded renderer
still expires90sec after initial native draw. Both reports are written ONCE at
away>=2.5sec (or expiry), not a whole-session audit:
VisualGestures/native_charger_coordinator_render.json (unchanged strict schema2),
VisualGestures/native_charger_coordinator_failures.json (new sidecar schema1).
Reason counts can overlap; sum of phase_failures must equal failed_phases.
No-failure sidecar does not explain the previous run; do not declare root cause
without a discriminating result. Restore CBB7F after rejected diagnostic and retain
receipts; diagnose source ownership rather than relaxing guards.

Verification: 19 C++ suites;3 coordinator auditor tests; measured watch-reference
gate;20 retired-camera-report binary gate; WARP/local GPU1067 replay ownership,
739 native-depth pixel/stereo,264 route and64 texture checks per device. None is
in-game/headset proof. Playbook companion identifies the synthetic HMD as fixed-
forward with no pose replay; previous fixed-head game run passed, unlike headset
receipt. Normal release OUTPUT rebuilt without harness (not installed):
4F2FFF395A76340DFB0D43074BF2458FB4FFA0663F5B45977AE46E67187F7D43;
ASCII metro-harness-v1 absent. Weekly usage42% remains at start of turn.

## CURRENT: appearance approved; runtime receipt rejected; baseline restored — 2026-09-27

User confirms seeing the waist charger and says it looked good. This supersedes
the pending appearance review below, but is not approval of completed interaction.
Exact approved preview DCADD8C201EC720B9D11139570BD1EF635D7692DA3883B95C7B7CE6DEF8779CF,
VRPose.cpp/.h, HackerContext.cpp, coordinator source and fresh headset receipt are
preserved under Builds/charger-approved-headset-20260927. Do not alter the approved
mesh/anchor in response to the yaw-following discussion.

The fresh receipt has 63 complete frames, draws [238,504,126], stable generation50,
and **56 failed phases**. The existing rendered-receipt auditor rejects it. The
receipt does not identify the rejection reason; do not infer lighting conflict or
weaken source guards. Prior fixed-head autonomous zero-failure result remains
historical, not evidence that this headset run passed. Source needs bounded failure
reason accounting before another renderer candidate; investigate independently of
body-heading policy.

Following the rollback rule, Metro was confirmed closed and exact CBB7F392D40D63C51866E2A0B7B677666EFB0475D11F1D0612A0046095685648
playable baseline restored and verified. Only coordinator activation marker was
moved to the archive as test_native_charger_coordinator.retired.txt. Approved body
repair assets/marker, saves, calibration and normal SteamVR remain untouched.
No source behavior changes or new experimental DLL deployed this turn.

User authorized investigating less head-following. Source audit found that a
charger-only delayed-yaw frame conflicts with existing mask priority/volumes;
globally changing GetLeftHandBodyLocalMeters also changes filter behavior. See
WAIST_BODY_ORIENTATION_AUDIT.md for exact counterexamples and proposed scope.
Need user choice before changing established mask/filter acquisition behavior.

## CURRENT: SAME preview restored for activation test — 2026-09-27

User clarified they only looked at waist, without drawing the native charger.
Therefore the earlier missing activation report does not demonstrate placement
failure. At explicit user request reinstalled exact DCADD8C201EC720B9D11139570BD1EF635D7692DA3883B95C7B7CE6DEF8779CF
from Builds/native-live-texture-20260927/d3d11.coordinator-render.dll, with
test_native_charger_coordinator.txt restored. No code or transform change.
Metro was closed; normal SteamVR left untouched. Harness marker remains absent,
approved repaired-body marker retained, no old render report in game folder.
Accepted CBB7F rollback remains archived. Await user: draw REGULAR charger, hold
out5sec without pumping, holster, then inspect waist. Pilot expires90sec after
first native draw. Appearance remains unverified.

## CURRENT: headset preview NOT VISIBLE; baseline restored — 2026-09-27

User reports "I don't see it." No new native_charger_coordinator_render.json
exists. native_repaired_charger_status.json is still from autonomous13:36 run,
not user's13:45 run. Compatibility log confirms actual headset initialization
and gameplay; installed preview hash was exactDCADD8C... . These facts do NOT
prove why activation failed or that the user missed any instruction. No placement
adjustment or replacement candidate is justified. Need clarify whether the native
held charger visibly came out/was held5sec/holstered during this run.

Metro already closed. Archived log/settings/stale held-status and rejected DLL at
Builds/charger-headset-not-visible-20260927. Restored installed exact CBB7F baseline
and moved ONLY coordinator test marker into archive. Retained approved repair
marker/assets. User's normal SteamVR session left untouched. Source unchanged;
no guessed fix deployed. Prior autonomous draw-count pass is NOT headset approval.

## CURRENT: isolated waist renderer smoke test passed; HEADSET REVIEW NEXT — 2026-09-27

Final handoff state: Metro/private SteamVR CLOSED. Installed DLL is the explicitly
marked DCADD8C... preview below; coordinator test marker and approved repaired-body
marker retained. Harness activation marker archived as
enable_metro_test_harness.coordinator-retired.txt, so normal headset play has no
external command consumer enabled. Automated render report moved out of the game
to coordinator-render.original.json, ensuring the next report is the user's run.
Normal build output rebuilt WITHOUT harness: B83D8C34A7A4764E60883ABFCFFE76E6C25DF3F5AB03004F218FA77259E379B4
(not deployed). Accepted rollback DLL CBB7F... remains intact. All27 backed-up
saves match live files; normal OpenVR registry,SteamVR settings,and calibration
hashes unchanged. No further automatic game session is running.

Combined no-draw coordinator passed in actual Metro, PID33264: all63 acquisition
bits, ready=true, attempted/valid14, part masks[1,30,32], same frame9536/gen50.
Then explicit bounded rendering pilot DCADD8C201EC720B9D11139570BD1EF635D7692DA3883B95C7B7CE6DEF8779CF
passed in PID52080:90 complete ordered frames; draws[180,720,180] (both eyes for
all six parts), zero failed phases, generation50 unchanged, frame12761. Native
out5/away5 harness cycle passed. Schema2 receipt auditor passes;3 parser tests.
Reports and exact candidate/source archived under Builds/native-live-texture-20260927:
coordinator-preflight.json, coordinator-render.json, render-cycle.json,
d3d11.coordinator-render.dll, NativeChargerCoordinatorProbe.render.inl.

Both direct eye mirror captures remain visible/world-rendered. The synthetic HMD
faces forward: the waist geometry is OUTSIDE its framing. This does NOT prove
visible waist pixels, material appearance, stereo comfort, motion, performance,
nonzero-light equivalence, scene-transition handling, or another vendor/headset.
Do not call draw counts visual approval. No more fixed-forward repeat required.

Pilot scope: existing approved geometry unchanged; canonical per-part instances
and root palette; measured fixed-loop-up anchor; head-centered shared stereo
parent; current qualified cube/projected texture consumers; existing CPU camera/
ambient/light snapshots; existing stereo targets/depth; private cloned inputs.
No changes to native held charger, pumping, live gauge, watch, laser or calibration.
No new camera, output texture, recurring readback or per-frame file logging. Cold
acquisition allocates/clones once; hot paths use fixed arrays and cached references.
Snapshot source checks are per qualified consumer; gameplay state/time once/frame.
This is a DEV pilot, not a release-performance result or finished interaction.

Activation: VisualGestures/test_native_charger_coordinator.txt. It acquires after
the native charger has been out for3 seconds, draws while known holstered after
1 second, suppresses unknown/menu/grabbed/out/stale routes, and shuts off90 seconds
after first native draw. Unit world_scale=1 only; other scale settings fail closed.
One early report at away2.5 seconds: native_charger_coordinator_render.json. It is
an early interval receipt, NOT a whole90-second or later-headset audit. View registry
generation change invalidates without reacquisition. Full grab/use/gauge coupling
of the waist representation remains later work. Do not expand it before appearance
approval. Keep repaired held-body marker and approved asset folder unchanged.

Headset check: normal headset/game launch, Continue same Dead City save; draw native
charger and idle5sec without pumping, holster, look down at waist, slowly turn/tilt.
Check fixed loop up, entire model/materials, both-eye agreement, positional stability,
and unchanged world/hands/watch. It intentionally disappears at90sec. User judges
appearance; no request to locate a special lamp/fire. If rejected, close game,
restore exact CBB7F baseline from this archive, retire ONLY coordinator marker,
archive the new report/video, investigate evidence rather than nearby transforms.

18 C++ suites pass;8 source/mount Python tests; WARP/local hardware1067 ownership,
739 native-depth pixels,264 routes,64 live textures;708598 native vertex checks per
device. Normal-watch and20 retired-camera-report gates pass. None proves headset
appearance. Normal build is rebuilt with MetroTestHarness=false before handoff;
the explicitly installed preview is the archived dev candidate, not normal output.

## CURRENT: head-centered mount measured; integrated preflight next — 2026-09-27

Fresh autonomous cycle PID44432 passed. Schema2 mount inputs frame19271 recorded
actual eye offsets as well as both correction/projection/CB matrices. Auditor
passes independent head-center checks; relative eyes retain 62.9997mm separation.
Use ONE shared parent `inverse(C0) * Translate(-eyeOffset0) * mount * anchor`.
The waist helper is head-centered; unlike the working weapon desired pose it
does not already subtract eye0. The v1 derivation omitted that subtraction and
was rejected BEFORE any rendering. Its prior GPU math pass is NOT placement
approval. Correct v2 fixtures pass 708598 native-shader checks on WARP and local
hardware, all six parts/all vertices. Actual camera composition residual <6e-8.
Evidence: Builds/native-live-texture-20260927/mount-inputs-v2.json,
mount-v2-audit.json, projection-v2-fixtures.bin, projected-v2-shader-tests.log.
This remains stationary synthetic-headset/unit-scale evidence, not motion,
other-scale, nonzero-light or in-headset appearance approval.

Added allocation-free NativeVisualMount.h with transactional finite/inverse
validation and asymmetric-eye/shared-parent tests; all18 C++ suites pass.
NativeChargerCoordinatorProbe.inl combines canonical approved instances/root,
measured fixed-loop anchor, qualified current texture consumers, CPU ambient/
light snapshots, current camera, registered routes, six-pass preflight and phase
ordering. Development-only and NO Replay call. Its live test is pending. This
probe's new CPU light input path still needs native equivalence evidence before
any rendering; existing zero-direct-light captures cannot prove nonzero lighting.

Private runtime closed after v2 capture, accepted installed CBB7F DLL restored;
observer/harness markers archived as *.v2-retired.txt. Mesh, held-item route,
VRPose, calibration, watch and laser code unchanged in this work. No waist draw
has been enabled. Source has development-only observers; build output may be a
diagnostic, never deploy it as an accepted release.

## CURRENT: qualified live texture sources passed — 2026-09-27

Autonomous null-HMD test passed native out5/away5 cycle. Live report frame10562,
generation50 unchanged, mask6: body2/reflection47/projected6 qualified consumers.
All selected views match native references. Crucially projected-light exit t1 was
the CUBE, not projected texture; qualified source retained the correct2D view.
This directly verifies why arbitrary phase-exit bindings cannot supply that input.
Report and cycle archived in Builds/native-live-texture-20260927. No replay occurred.
Runtime closed, installed CBB7F baseline restored, both observer/harness markers
archived recoverably. Source observer remains compiled ONLY with METRO_TEST_HARNESS.
No further same-source capture needed; next work is measured mount/camera composition
and integrating guarded sources into the six-pass coordinator. In-place writes,
nonzero lighting and scene changes remain unproven; no waist visual acceptance yet.

Preserved CBB7F accepted DLL and exact HackerContext before source under
Builds/native-live-texture-20260927. Added NativeVisualLiveTexture.h: COM lifetime,
device/dimension checks, explicit frame/phase/generation, rejects missing/conflicting
qualified consumers, same-stamp Begin cannot erase a conflict. No native writes,
GPU copies or readbacks; descriptor checks only on view identity changes. Caller
still owns shader qualification and content/write freshness.64 checks pass on WARP
and local hardware; existing1067 ownership/739 native-depth pixels/264 routes pass.

New audit of existing complete frames2360/3507 validates captured shader dependencies:
body cube3/2 consumers, reflection48/47, projected-light5/6. All respective views
match native references; projected consumers share current CPU CB snapshots but
direct-light RGB remains zero. Includes DrawIndexed AND DrawIndexedInstanced;
the previous live reflection observer covered only the latter. Four auditor tests
pass. This is recorded identity evidence, not content lifetime or other scenes.

Installed development-only no-replay observer BABF1DB204850F1B33A853E62E408B950279D58B0CE941D1171AA2CA92BECF67
with existing harness for an autonomous null-HMD cycle. Marker
VisualGestures/observe_native_charger_live_sources.txt; report
VisualGestures/native_charger_live_sources.json. Source and DLL archived above.
Observe-only shader/phase-qualified inputs; no changes to geometry, interaction,
native constants or camera. VRPose remains A75A37... (existing dev harness guards).
All17 C++ suites,5 Python harness tests, watch/camera gates pass. LIVE result above.
After experiment archive report, close runtime, restore CBB7F baseline and archive
ONLY new observer/harness markers; retain approved repairs/assets. Do not deploy
diagnostic build output as release. Waist renderer remains disabled.

## CURRENT: cube-source capture passed; accepted baseline restored — 2026-09-27

User completed targeted run. Both reports archived under
Builds/native-charger-cube-source-20260927/captured/. Frame3197: all41 recorded
transparent reflection consumers use view000002BD35248A68, no changes/nulls,
same as learned native body cube and both body/transparent exits. Resource
000002BD3A28F320, dimension9 (TEXTURECUBE), format71. Normal-stage t1 is a
different dimension5/depth view, irrelevant to its shader's dependencies.
Preflight acquired63, routes/assembly true, attempted/valid/camera/screen14,
cube mask6, pass masks[1,30,32], generation50 unchanged. Both auditors pass.

This confirms source identity for THIS run, not the cause of the earlier failed
run: its exit-binding mismatch did not reproduce and its report lacks identities.
Do not erase that failure, weaken its audit, infer universal last-binding validity,
or claim frozen texture lifetime/scene changes/waist rendering are certified.
No more identical capture requested. Next integration must qualify texture
consumers and invalidate missing/changed sources rather than blindly sampling
the last t1 at stage exit. Projected-light source lifetime and composition of
measured parent/eye instance transforms remain explicit integration work.

Restored installed DLL EXACTCBB7F392D40D63C51866E2A0B7B677666EFB0475D11F1D0612A0046095685648
and HackerContext.cpp EXACT8D7C3256A4F03FEC542206B6C91CBA28F91000967542F619E16CD5B1BFEDE97B
via apply_patch. Removed ONLY observe_native_charger_cube_source.txt. Diagnostic
source/DLL/reports remain recoverable in archive. Repaired geometry marker/assets
retained. VRPose EXACT5DCD5512205D95B5922703AAF28420E313C6504F8ECAC9679A4988858F185B71.
Build output is still diagnostic3D53C...; do NOT deploy it as accepted baseline.
No new test installed or currently requested. Waist renderer remains disabled.

## Previous: targeted cube-source observation deployment — completed

User completed preflight. Archived report in
Builds/native-charger-preflight-20260927/captured/native_charger_preflight.json.
acquired63, routes/assembly true, attempted/valid/camera/screen14, pass masks
[1,30,32], generation50 stable. Cube-current-binding mask2: body matches but
transparent exit does not. No replay occurred. Do NOT bypass this evidence gap
or call the entire preflight successful. Restored installed CBB7F... baseline,
source EXACT8D7C3256... and removed preflight marker before next investigation.
VRPose remains EXACT5DCD551...; repaired-body marker/assets retained.

Existing complete timeline proves PS t1 changes roles throughout transparent
stage. Native glow uses a different t1 than reflection passes. Native reflection
shaders AE44CA1E2081CDAE/631AAC8352FD0AEE have48 out and47 away consumers, all
matching learned body cube in that OLD capture. This does NOT identify the last
binding in the NEW failed capture; its report contains masks, not identities.
Do not assume frozen capture is valid across scenes or select last arbitrary t1.

New observation preserves the same no-draw preflight, adds learned cube and
three exit view/resource identities, SRV dimension/format, exit shader/frame,
and same-frame reflection-consumer first/last/count/changes/nulls. Consumer scope
is explicitly DrawIndexedInstanced, not all draw types. No policy change, no
texture reuse decision, no replay, GPU readback, new surfaces or input changes.
Descriptor queries only at acquisition and three sampled exits; per-draw CPU
counting bounded by original timeout/one-report disable. New marker/report:
VisualGestures/observe_native_charger_cube_source.txt,
VisualGestures/native_charger_cube_source.json (plus original preflight report).
Archive baseline/source under Builds/native-charger-cube-source-20260927.
After test archive BOTH reports, restore that baseline/source via apply_patch,
remove ONLY new observer marker, retain repaired charger assets/marker. Treat
current build output as diagnostic. Auditor deliberately does not certify
content lifetime, scene transitions or waist appearance.

Release build, four cube-report tests, four original preflight tests, normal watch
reference and native camera binary gates passed. Known NktHookLib PDB warnings
only. Archived observation source/DLL. USER: charger out5sec without pumping,
put away, gameplay5sec, exit. No fire/flashlight needed. New cube report absent
before deployment; previous preflight report preserved in prior capture archive.
Installed diagnostic SHA256:
`3D53C634F58F33B23667A8AA3D1784B88AFF59685D61B06073FB011AE592682E`.

## Previous: six-pass integration preflight deployment — completed

Continued after successful GPU boundary proof. Implemented NativeVisualLiveConstant:
read-only live GPU CB binding, descriptor/device validation on identity change,
explicit frame/generation stamp and whole-buffer range checks. Avoids staging,
GPU copies and native-buffer writes for current cb_screen/light inputs. Caller
still must prove the source belongs to the intended phase; stamps are not magic
freshness detection. Pass accepts CPU OR validated GPU input, not both, checks
both eyes before drawing, restores private bindings between mixed GPU/CPU eyes
and drops borrowed bindings before leaving private state. Existing CPU/ranged
path retains its original binding behavior. No new steady-state allocations.

Added NativeVisualAssembly six-pass coordinator: exact1body/4transparent/1normal
partition and independent Pass identities, same context/generation, entire-stage
two-eye preflight before first draw. Missing LAST transparent input produces no
draws. Actual GPU pipeline statistics confirm four valid transparent passes draw
24 vertices total (4*2eyes*3testvertices), preflight adds0. Not native visual proof.
AcquisitionProbe.ForReplay exposes passes only after complete63-mask acquisition.
WARP and local hardware tests:739 pixel/stereo/phase/native-depth,1067 ownership,
264 routes,249 acquisition each.15 C++ suites,4 preflight report tests,watch/camera
gates and Release build pass (known missing-PDB warnings). Before-edit Pass/test
snapshots in Builds/native-live-constant-input-20260927.

Installed NO-DRAW integration preflight, SHA256:
`2CEAA39FDB8AF51CF0DCD79A46943BC43519276106E3FEB4A8F55D007ECFF35D`.
Archive Builds/native-charger-preflight-20260927 contains baselineCBB7F...,
HackerContext.before.cpp8D7C3256..., observation source/DLL. VRPose5DCD551 unchanged.
Only temporary acquisition/OM-boundary hooks plus one timestamp after camera
Unmap. Captures6 native passes together after3sec out, reuses registered stereo
views (no extra surfaces), validates three holstered stage boundaries once each.
Fresh camera timestamp and native camera/screen/cube identities are reported.
Copies private assets/materials once; may hitch. No staging readbacks, renderer
draws, native-buffer mutation, input changes or model edits. An identity instance
is explicitly ONLY a structural placeholder, NOT the waist transform.

It calls Assembly.Preflight, NEVER Assembly.Replay. Reports at2.5sec holstered
even if acquisition/validation failed, or90sec timeout from first native body.
Expected acquired63, routes/assemblytrue, attempted/valid/camera14, pass_masks
[1,30,32], unchanged view generation. Screen bit4 and cube bits2+4 are separate
identity evidence, not implied by Pass shape validation. Projected-light texture
is held from native acquisition; its lifetime/content freshness is NOT proven
by preflight. No claim of production lifetime coverage or rendered waist quality.
Audit: Tools/audit_native_charger_preflight.py preserves these distinctions.

Marker: VisualGestures/observe_native_charger_preflight.txt.
Report: VisualGestures/native_charger_preflight.json (absent before install).
USER: charger out5sec without pumping, put away, gameplay5sec, exit. No special
lighting or shortcuts. No waist object yet; working held charger remains enabled.
After capture archive report, restore CBB7F... DLL; remove ONLY preflight marker
and temporary three includes, declaration/state, helper, Unmap timestamp and
draw/OM hooks via apply_patch against before.cpp; verify8D7C3256... . Retain new
offline components, accepted repairs marker/assets, and input/watch/laser fixes.
Do not deploy current diagnostic build output as the clean baseline.

## Previous GPU boundary check passed; baseline restored before preflight

User done. All3 GPU samples succeeded: native glow and transparent exit frame1970,
away exit frame3627. All actual outputs match native; PS3/12 buffer identities,
current CPU frame and relevant GPU words agree in ALL samples. Same-frame exit
ambient/light exactly match native. Away light position differs, ambient same;
RGB still zero. This verifies these sampled GPU/CPU/phase inputs, NOT arbitrary
nonzero-light scenes or complete renderer readiness. No further repeat of this
lighting capture is needed without a new concrete evidence gap.

Archived report at Builds/native-charger-boundary-gpu-20260927/captured/
native_charger_boundary_gpu.json. Removed temporary include/declaration/helper/
native-glow/OM hooks via apply_patch; source restored EXACT8D7C3256... . Installed
DLL restored EXACTCBB7F... . Removed only boundary GPU marker; repaired geometry
marker retained. The removed diagnostic can be recovered from archived observer
sources/DLL; report preserved. VRPose remains5DCD551... . Build output still
contains diagnostic9D1EE...; DO NOT deploy it as baseline without rebuilding.

Implemented allocation-free NativeVisualBoundary.h ordering gate OFFLINE:
qualified body -> transparent -> normal phase exits, distinct from generic RTV
count matching. Requires complete eligible frame, prior draw, explicit successful
both-eye completion; blocks duplicate/missing/out-of-order phases, generation
change, lost eligibility, failed replay and unsolicited completion. Caller must
still qualify current resources/eye inputs and flush existing stereo work.
Does not select shaders, freeze light constants, or invoke game replay itself.
Exported both actual 7541/7613 draw sequences to boundaries.bin; gate passes all
three boundaries in each (15188 checks including synthetic failure cases).
Archive phase-audit.json beside the full phase-order report for reproducibility.
Next: live input ownership/refresh and six-pass runtime coordinator integration;
waist replay remains disabled, and approved model and held charger are unchanged.

## Previous phase-order / GPU boundary observer deployment — completed

User completed phase-order test. Archived10.6MB report in
Builds/native-charger-phase-order-20260927/captured/native_charger_phase_order.json.
Frame2360 out:7541 draws; frame3507 away:7613. Both complete, no overflow,
state change or expiry. Six reference slots at782,7461,7462,7463,7464,7520.
Matching exact output/depth runs: out body780..3650,transparent7099..7464,
normal7465..7520; away body747..3667,transparent7145..7516,normal7517..7573.
Native transparent and normal details finish their respective output runs.
Transparent ambient changes at7106(out)/7151(away) from(31,35,38)/255 to
(231,243,247)/255,w1; late values persist through both ends and match native.
Native direct-light RGB remains zero. Body's stale PS3/12 snapshots are NOT
a body-material failure: that shader does not consume those slots.
Do not hardcode ambient, ordinals, or last shader identities from this run.

Removed phase-order hooks/marker and restored exact source8D7C3256.../DLLCBB7F...
BEFORE preparing next observer. Working input source5DCD551... unchanged.

New bounded GPU validation samples native glow after3sec, transparent-stage exit
in SAME out frame, then that exit after1sec known away. Out exit is observed in
OMSetRenderTargets after existing FlushSecondEye, before target tracking/binds
change. Redundant same-target binds do not consume a sample. This is evidence
collection, NOT a waist draw/insertion policy. Native reference is pre-draw,
boundary reference is actual raw-context state after flushing queued eye work;
the purpose is to detect discrepancies rather than assume these equal trackers.
Reads actual bound PS3/12 buffers (up to4096B each; first80B recorded) and compares
logical CPU snapshots. Records buffer identity, CB range, targets/depth/SRVs.
Nonzero CB ranges fail explicitly. At most6 small synchronous readbacks total
plus one JSON write; may hitch. No native resource writes or rendering changes.
90sec bound after learning; missing sample remains explicit, no silent retry.

All14 C++ suites,26 GPU/plan checks each WARP/local hardware,4 parser tests,
watch/camera gates and Release build pass (existing missing-PDB warnings).
These tests verify observer behavior, not the game's boundary readiness.
Installed DLL: `9D1EE005DD958323DF318338209B2436EDDB4ACB0768409FB88D750155F673C0`.
Archive: Builds/native-charger-boundary-gpu-20260927, baseline DLLCBB7F...,
before source8D7C3256..., observation source/DLL. Approved geometry unchanged.
Marker: VisualGestures/observe_native_charger_boundary_gpu.txt.
Report: VisualGestures/native_charger_boundary_gpu.json (absent before install).
User: draw, idle5sec WITHOUT pumping, holster, gameplay5sec, exit. No special
lighting/key combination. No waist item expected; accepted held charger remains.
After run archive report, restore CBB7F... DLL and remove ONLY new marker and
temporary include/declaration/helper/native-glow/OM hooks via apply_patch against
before.cpp; verify8D7C3256... . KEEP test_repaired_native_charger.txt and input fix.
Audit with Tools/audit_native_charger_boundary_gpu.py. Do not deploy observer
build output as clean baseline. No cross-vendor/runtime-rendering claim.

## Previous bounded draw-order observer — completed

Continue-until-user-needed work reached an evidence gap: previous captures
qualify output identities and show late ambient changes, but no universal first
late shader. They do not show the complete ordering of body/transparent/normal
output runs while holstered. Do not guess a draw trigger or deploy waist replay.

Installed observation-only DLL:
`D363E9D2AF3085F49B51CE82399EBA2B2714A6DB555312F146DFA524E5DF3118`.
Preserved accepted CBB7F... DLL and exact 8D7C3256... HackerContext source in
Builds/native-charger-phase-order-20260927/d3d11.baseline.dll and
HackerContext.before.cpp. Observer source and DLL archived beside them.
VRPose unchanged5DCD551...; repaired body marker/assets remain enabled.

New NativeChargerPhaseObservation.h waits for all6 native passes in ONE frame,
then schedules one complete out frame after3sec; discards early holster before
out scheduling. After reference finishes, waits1sec continuously known away and
schedules one complete away frame. Redraw/unknown cancels away timer. Reports
empty/overflow/interrupted frames and90sec timeout rather than silently retrying.
State is the existing once-per-frame charger query, not within-frame telemetry.
Captures up to8192 hooked logical draws per segment: output/depth/SRV identities,
shader pair, native slot, PS3 ambient/PS12 light CPU words and validity/frame.
No GPU calls/readbacks/state writes; existing logical trackers used because raw
context can still contain private stereo bindings. Two fixed arrays, no collecting
allocations; one report write can briefly hitch. After completion only disabled
guard remains. Remove all temporary hooks/marker after capture, not release code.
Logical pointer identities do not establish subresource lifetime or full GPU
write provenance. This test is NOT a waist-rendering candidate.

All13 C++ suites (21 observer checks),5 report-audit tests, normal-watch reference,
native camera gate and Release build pass. Only expected NktHookLib PDB warnings.
No input/watch/laser/model/held-rendering changes; no cross-device runtime claim.
Tools/audit_native_charger_phase_order.py groups exact logical output runs and
lighting changes, rejects missing six-pass reference and partial/unstable data.

Marker: VisualGestures/observe_native_charger_phase_order.txt.
Report: VisualGestures/native_charger_phase_order.json (absent before deployment).
USER: draw charger, leave it out about5sec WITHOUT pumping, put it away, stay in
gameplay5sec, exit. No fire/lamp/key chord or fixed pumping duration required.
Afterward archive report and restore accepted CBB7F... DLL with game closed;
remove ONLY phase-order marker and temporary include/declaration/helper/two draw
hooks using apply_patch against saved before.cpp; verify source8D7C3256... .
KEEP test_repaired_native_charger.txt, approved assets and accepted input fix.
Do not deploy diagnostic build output as the clean baseline.

## Accepted repaired geometry in native held-charger route — 2026-09-27

User reports "Yeah, seems to be working" after the held-charger visual test.
CBB7F392D40D63C51866E2A0B7B677666EFB0475D11F1D0612A0046095685648 is now the
accepted baseline for subsequent experiments. Preserve its enabling marker
VisualGestures/test_repaired_native_charger.txt and approved geometry assets.
Status confirms geometry_ready and replacement_draw_issued,5193 vertices/15147
indices. Acceptance is for this user's test, not exhaustive device/level QA.
EB9AC8... is historical fallback, NOT the default baseline for future experiments.

WAIST PLACEMENT REQUIREMENT: user wants the charger HANDLE FACING UP, so it can
be reached and grabbed from above. Establish the handle direction from approved
geometry and the actual body attachment coordinate frame before implementing;
do not guess Euler angles. Waist placement/rendering is not yet enabled.

2026-09-27 offline mounting progress: user clarified FIXED LOOP, not pump lever.
Tools/audit_native_charger_mount.py identifies its original root-36 welded
component (187 vertex records, seed312), anchored at the actual curved crossbar's
outermost vertex (-.139892578125,-.0091552734375,.10107421875). Local -X goes up;
gauge overlays independently establish +Y facing outward (planarity<1e-6,
normal Y>.99); local -Z goes body-right. Proper rotation, no scale/mirror or
per-component repositioning. Anchor uses existing (.05,-.66,.18) grab reference
for the OFFLINE fixture, not an accepted in-game position or changed input zone.
The existing body frame is HMD-relative, not a pelvis-tracked player capsule.

Generated mount-audit.json, mount-parents.bin and inspected handle-up-geometry.png
under Builds/native-charger-waist-mount-20260927. Six eye/head poses plus three
previous native/reparent poses pass 495522 actual native vertex-shader checks
EACH on WARP/local hardware, including unchanged fourth-row material payload.
All six parts stay aligned; max original position error2.50e-7 native units,
repair quantization error.000259035. No Blender/model/game-source/DLL changes.
Test scripts accept -MountFixtures to reproduce. This is placement math only,
NOT native waist rendering/materials/depth or cross-vendor headset acceptance.
Next integration remains current-frame output phase/live lighting/resource
lifetime qualification. Do not re-enable rejected DrawHolsteredNativeChargerReplay.

V2 capture SUCCESS for active animation:258 samples/257 fresh,29.937sec,
4 accepted native pump serial changes, one no-pump early session discarded.
Timed out at30sec BEFORE holstering; no away frames, so do not claim new lifetime
evidence after holster. Six native passes identified throughout fresh samples.
Root-relative motion significant only at offsets12 (needle,max0.8919) and15
(lever-shaped mesh,max0.4570); other groups<=2.04e-7. Bone-group geometry image
reviewed; offset15 has167 vertices/158 triangles. Report, animation-audit.json
and C++ body fixtures archived under prior v2/captured directory.

Restored EB9AC8... DLL,924713... HackerContext,5DCD551... VRPose and pre-counter
VRPose.h via apply_patch; observer marker removed. Added allocation-free
TransferChargerBody: one root inverse for all bones, transactional private
publication, root/header/unused bytes unchanged.257 measured poses pass248273
C++ checks; all12 standard suites pass. No model edits or speculative animation.

New candidate proves approved geometry WITH existing native animation/lighting
while held, NOT waist replay. NativeChargerGeometry.h loads immutable VB0/IB
once (5193 vertices/15147 indices), validates size/index bounds/device/context.
Only exact native body routed through chargerSubstituted uses replacement; both
existing eye calls share helper. Original draw identity/count stay intact for
all routing/calibration logic. Scope saves/restores VB0 stride/offset and IB
format/offset around one replacement draw. Slot1/native b8/shaders/materials/
targets/depth/eye routing untouched. Other five native charger component passes
untouched. Failure falls back to original draw. No extra draw, readback, camera,
per-frame allocation/file I/O. Body adds201 approved repair triangles; one-time
asset load may hitch. Cross-eye bindings restored before next existing eye setup.

Evidence before deployment: approved game VB/IB hashes match exported assets
99E467... / B5E3C0...; original records retained and repairs root36 weighted.
Native shader tests175892 checks EACH WARP/local hardware: all5193 body vertices,
five detail passes, native+two-eye transforms. Geometry scope tests cover invalid
size/null/wrong topology and restoration of nonzero offsets/16-bit original IB,
unchanged native instance/palette. Watch/camera/build pass. GPU tests are not
headset/material acceptance; no direct AMD hardware claim.

Baseline/candidate/source archived in Builds/native-charger-repaired-inhand-20260927.
Installed candidate SHA256:
`CBB7F392D40D63C51866E2A0B7B677666EFB0475D11F1D0612A0046095685648`.
Marker VisualGestures/test_repaired_native_charger.txt. Tiny status report
native_repaired_charger_status.json records load success and first replacement
draw issued (not proof visual correctness); at most2 writes, not a frame trace.
Accepted VRPose input fix remains5DCD551... . No Blender/model file edited.
User test: inspect held charger front/back/cylinder, pump while below full, check
handle and gauge movement, both-eye alignment, holster normally. No timing,
lighting requirement or keyboard shortcut. No waist item expected in this build.
The visual candidate above was accepted. Preserve CBB7F... plus its marker as
baseline before further experiments. Use archived EB9AC8... only if new evidence
identifies a regression in this accepted geometry change; retain input fix and
approved mesh files. Earlier pending-test wording above describes deployment.

## Previous corrected animation recorder v2 — historical

User explicitly confirms following original sequence exactly: draw,wait2,pumps
with pauses,wait2,holster,wait5,exit. Do not attribute the short report to user
error or assume input regression. Exact early event is NOT identified. Code
review establishes recorder flaws: Frame armed before gameplay filtering; first
away transition irrevocably completed even without pump evidence; away timer
did not cancel on redraw. These can consume the one-shot capture prematurely.

Baseline EB9AC8... was restored before changes. V2 gates known state on active
gameplay/no VR menu, discards no-pump sessions and no-pump timeouts, cancels away
timer on out/unknown, requires an accepted native pump before completion. Reuses
existing charger-only callback: calls original exactly once, preserves return,
increments diagnostic atomic serial ONLY when action29/flags1 returns handled.
No release policy/input mapping/state mutation/new native detour. Frame captures
serial independently of10Hz trigger samples, so a short press cannot disappear
between samples. Schema2 adds pump_observed,discarded_no_pump_sessions,timed_out,
per-sample pump_serial. Still320 sample cap/10Hz/30sec accepted session/3sec tail.

Offline tests cover captured short no-pump pattern followed by proper session,
missed trigger level but native pump serial, redraw canceling old tail, unknown
startup states, no-pump timeout, freshness and bounds. All11 C++ suites/watch/
camera gates/build pass. These validate recorder behavior, not live capture.
Archives: Builds/native-charger-animation-observation-v2-20260926, includes exact
baseline DLL,HackerContext.before.cpp,VRPose.before.cpp,VRPose.before.h and observer
sources/DLL. Marker observe_native_charger_animation_v2.txt; report
native_charger_animation_v2.json in game VisualGestures. Old report untouched.
Installed v2 SHA256:
`DBC7835543601687A8258A134539E1BA95D1224712077EAE305EBDC8162E78E2`.

After run archive new report and restore EB9AC8... DLL. Remove marker and restore
ONLY temporary recorder changes in HackerContext and pump serial additions in
VRPose.cpp/.h with apply_patch against saved before files. Verify HackerContext
924713...,VRPose5DCD551...; retain accepted charger fix and offline/private code.
Repeat same draw/wait2/pumps/wait2/holster/gameplay5/exit test below full. No
additional button chords, longer pumping or special lighting requested.

## Previous short capture / baseline restoration

User reports test done. Archived native_charger_animation.json under
Builds/native-charger-animation-observation-20260926/captured. Report contains
42 samples spanning4500ms, only99 out frames (~1.6sec),172 away frames;
98 out-body frames,3 away-body frames at transition. Six-pass mask63 through
1641ms then no identified charger passes at1750ms or later. All sampled trigger
states false. Sixteen valid full palettes include draw/holster transition, NOT
a demonstrated pumping sequence. 10Hz samples can miss quick presses; do not
conclude the user never pumped or that the accepted input fix regressed.

This run supports loss of the identified draw-based animation source after
holstering, not engine skeleton update cessation. Intended pump segment was
not captured. Need clarify whether an earlier brief draw preceded the test,
or whether charger closed unexpectedly. Do not deploy changed arming logic
or another input fix before clarifying the sequence.

Restored EB9AC8... installed baseline, removed observer marker and all temporary
HackerContext instrumentation via apply_patch; verified924713... source and
unchanged5DCD551... VRPose; watch check passes. Offline gauge/private upload code
retained. Build output remains diagnostic DCC0...; do not install as baseline.

## Previous body animation / post-holster availability observer deployment

Added NativeVisualGauge.h: fixed-cost, allocation-free general affine transfer
approvedRoot*inverse(liveRoot)*liveNeedle into private rows13..15 only. Validates
finite inputs/inverse/output and publishes atomically; caller must validate
object/generation/freshness. All240 real samples match Python reference within
2e-6;232826 C++ checks including unchanged nonneedle data, invalid inputs and
nonuniform affine transform. Eleven standard C++ suites pass. Not wired into
game rendering yet; native palette/geometry untouched.

Pass::UploadSharedVSConstant supports one update of an owned non-eye VS constant
buffer for both eyes, validates exact captured context/slot/size, rejects eye-
dependent slots. Cached context identity avoids repeated device discovery. Real
D3D stereo pixel tests show private change affects both eyes and independent
clone remains unchanged. WARP and local hardware:479 pixel tests,1067 ownership
tests,264 routing tests each. No claim of direct AMD hardware validation.

Next evidence required: all13 body bone transforms during pumping (not just
needle/root), and identified native draw availability after holster. Temporary
observer records first40 palette rows incl header (covers body offsets0..36),
10Hz/max320 samples,30sec cap or3sec after first known holster. All native pass
identities aggregated per frame; out/away body-frame counts measured separately.
Only identified body draw + current CPU snapshot validates a palette. Reused
buffer writes without such draw are NOT charger-animation availability evidence.
Fixed recorder; no new camera/GPU readback/scene search/draw or input changes.
Known/out queried through existing frame cache, clock once/frame, shader hashes
only for candidate index counts, palette copies at most10Hz. One report at end.

Baseline EB9AC8... and before/observer sources/DLL archived in
Builds/native-charger-animation-observation-20260926. VRPose stays5DCD551...;
HackerContext baseline924713... . New helper/upload code remains isolated;
diagnostic is the only new live behavior. Recorder freshness/timing/aggregation/
bounds tests, normal-watch/camera guards and Release build pass.
Marker: VisualGestures/observe_native_charger_animation.txt.
Report: VisualGestures/native_charger_animation.json. Schema1 source
Installed observer SHA256:
`DCC0DA30F43FA68D0DBF36DAB0D8DAD520A317F1102F2326E46D3F5C30FABEB0`.
identified_native_body_pre_patch_cpu; samples hold frame/source_frame, known,
out,trigger_down,pass_mask,valid,palette_words[160] (empty for invalid samples).
10Hz trigger samples can miss short button edges; not an input-action trace.

User test: draw below full, idle2sec, a few independent pumps with short pauses
(stop at full), idle2sec, holster, remain in gameplay5sec, exit. No lighting/key.
After capture archive report, restore EB9AC8... DLL, remove only observer marker
and temporary HackerContext include/forward/helper/draw call with apply_patch,
verify924713... hash. Keep tested offline/private code and accepted VRPose fix.
If experiment fails, restore baseline before any next adjustment. No model edits.

## Previous native gauge motion confirmation / cleanup

User: "the needle does visibly change as I charge." Captured240 valid/fresh
samples,0 rejected,26,281ms, one palette buffer. Native needle relative to root
has stable progressive resting orientations across six complete pump intervals.
Approximate orientation changes from initial resting pose after pauses:
0,12.05,24.71,37.73,50.76,63.48,75.60 degrees (NOT charge percentages or limits).
This is not merely common hand/head movement or a stroke returning to origin.
Final sampled trigger interval has no further movement; do not infer full charge
from that alone. User's visual report confirms charging changes native needle.

Read-only audit_native_gauge_transfer.py validates approvedRoot * inverse(liveRoot)
* liveNeedle on all240 samples and31 original needle vertices. Other palette
bytes remain identical, including repaired housing root. Maximum float32 vertex
transfer roundoff3.002e-8 native units. Three independent transfer tests and seven
motion tests pass; watch reference passes. This is OFFLINE validation only, not
an implemented runtime gauge or headset visual acceptance. No model edits.
Report and transfer-audit.json archived in Builds/native-charger-gauge-postfix-
20260926/captured. Direct native pose reuse avoids inventing charge percentages.

Restored installed EB9AC8... accepted charger-fix DLL and exact924713... clean
HackerContext source with apply_patch; removed only postfix marker. VRPose still
5DCD551... . Build output remains diagnostic DEBB...; rebuild before deploying.
Next: integrate measured needle transfer into private body palette, then verify
native animation lifetime/availability when native charger is hidden/holstered.
Other pump bones and all six render passes still need coherent live animation
and render-phase/lighting integration. Do not claim whole-charger functionality.

## Previous post-fix native gauge observer — historical

Resume interrupted native needle measurement now that charger release is fixed.
No model changes, synthetic needle or guessed charge percentage. Earlier26
samples prove relative needle movement, not whether it follows charge or only
the pump stroke. Capture resting intervals between separate pumps to distinguish.

Baseline EB9AC8... (accepted charger input fix) and before/observer sources/DLLs
archived under Builds/native-charger-gauge-postfix-20260926. VRPose untouched:
5DCD5512205D95B5922703AAF28420E313C6504F8ECAC9679A4988858F185B71.
HackerContext before hash924713... . Reused prior bounded observer: 10Hz,30sec
maximum, ends on first holster, current-frame pre-patch CPU needle/root rows;
no GPU readback, render changes or new animation hooks. Added trigger_down
sample from cached IsFiring state (10Hz samples may miss very short presses;
not an authoritative button-edge stream). Existing schema1 records without
that additive field remain readable and explicitly report trigger unknown.

Marker VisualGestures/observe_native_gauge_postfix.txt; report
VisualGestures/native_gauge_motion_postfix.json. Old reports untouched.
Installed observer SHA256:
`DEBB84762D7F2F7137C6070AC13A95E1C8102709F89FA4175A348D62B16E1B0B`.
Ten C++ regressions,7 gauge math/validation tests, recorder tests, normal-watch
reference, camera gate and Release build pass. These are not visual acceptance.
User: first draw below full, idle about3sec, several individual pumps separated
by brief pauses, stop at full (no fixed pump duration), idle3sec, holster, exit;
report whether native needle changes as equipment charges. No special light/key.

After capture: archive report, restore EB9AC8... baseline (NOT B000...), remove
only postfix marker and temporary HackerContext include/forward/helper/draw call
via apply_patch; verify clean924713... hash. Keep accepted VRPose unchanged.
Do not install diagnostic build output as clean baseline. Approved mesh untouched.

## Charger release fix user-confirmed; working baseline — 2026-09-26

User reports "That seems to have fixed it" after the candidate test. Accept the
early-holster fix for this tested run; individual holster/weapon sanity checks
were not separately described, and broad device/level coverage is not claimed.
Installed DLL matches archived EB9AC8... candidate. Preserve this build and its
VRPose.candidate.cpp as the baseline for subsequent visual-item/gauge experiments,
not the older B000... build, which would remove the accepted charger fix.

Native trace CONFIRMED the auto-holster path. Captured18 events, no overflow:
4375ms action29/flags1 listener3->4, input-mode0/dismiss1, equipment state1 and
pending1 unchanged; 4703ms action29/flags2 listener4->2, dismiss1->0 and equipment
state/pending1->5 within the native callback. No mod holster request. At5047ms
equipment255. Report archived under Builds/charger-native-release-trace-20260926/
captured. Game log named d3d11_log.txt was absent; report is preserved.

Restored B000... DLL and exact A1A806... VRPose baseline before implementation;
removed observer marker and ALL temporary trace hooks/call sites. No new input
mapping, latched button, animation replacement, or global action filtering.
Candidate hooks only native charger callback348B70. For motion-controller VR,
action29/flags exactly2, listener state3/4, native input-mode0/dismiss1, returns
the original false result WITHOUT its generic auto-holster side effect. Native
callback has no release bookkeeping on this path. All other inputs invoke
original callback unchanged. Gamepad mode bypasses correction; unreadable values
fail open. OS mouse up and native queues unchanged, allowing independent pumps.
Full242-byte native identity guard retained. Cache module/global-slot address,
read current global object on each applicable release; no stale object cache.
No per-frame scan/allocation/log, GPU/resource/render work, or diagnostic capture.

Ten optimized C++ suites pass (3,760,128 charger policy combinations plus repeated
press/release and unknown-value checks); watch/camera guards and Release build
pass. Source comparison against baseline shows only hook/include/install plus
blank-line change; existing weapon/watch/laser logic unchanged. Native callback
guard matches audited engine image. These do NOT establish runtime correctness.
Baseline/candidate source and DLL retained in Builds/charger-release-fix-20260926.
Installed candidate SHA256:
`EB9AC8D6656161574FB44A1D9A6580AE9B3F32639ED96D01260E05C3DEC055C0`.
If a subsequent visual/gauge experiment fails, restore EB9AC8... immediately
before another change. B000... remains the pre-fix fallback only if new evidence
implicates the charger-input correction itself.
Custom waist render/gauge work remains pending; approved mesh untouched.

## Previous native charger release observer — historical

User clarified normal behavior is ONE pump per trigger press, never continuous
pumping while held. Release must allow the next independent press. Do not latch
fire, repeat pumps, or globally suppress releases. No fix implemented yet.

Completed first trace archived in Builds/charger-release-trace-20260926/captured:
trigger down at2922ms sends mouse DOWN, release at7438ms sends mouse UP and queues
action29/source0xF0/flags0/alternate0. Equipment state1 ->5 at7453ms ->255 at7781ms.
No waist grip or direct mod charger toggle. The hook at3E8340 observes RELEASE
queue only (entry+10=1); press uses3E82B0 (entry+10=0). Absence of a press event
at this hook is NOT evidence Metro failed to receive the press.

Found old decrypted memory-layout image in private GameReferences/metro_dumped.bin
(index by RVA, NOT PE raw offsets). Latest live288EE0 (183 bytes) and4FA730
(188 bytes) dumps match it byte-for-byte. Name table CD5100/BE5670 proves
action29=wpn_fire. Equipment dispatcher4F8D30 sends29 to default, not4FA730.
Unwind entries split functions:4FA730 continues at4FA7EC; do not treat captured
first unwind range as entire function.

Important native path in348B70..348C62: action29 with flags bit1, listener state
3/4 and successful object vtable+2B0 test starts pump state4 and returns true.
An unhandled input reaches348C03: if byte[global(D01E38)+11C]==0 AND
listener[3D]!=0 AND listener[8] is3/4, resolve player then call288EE0 at348C55.
That native toggle invokes equipment action4C. This explains release closure
as a hypothesis; actual live listener values and before/after pending state
must confirm it. Input-mode field semantics not globally proven; do not patch it.

Restored clean B000... DLL after first run, then installed observation-only DLL
F84F7BD9C72320417899F7C063E091CC44ADF68FBC3719678B9B552EA2301C19.
Baseline and candidate archived under Builds/charger-native-release-trace-20260926.
Original pre-trace source remains Builds/charger-release-trace-20260926/VRPose.before.cpp
(A1A806...); current source retains first trace instrumentation plus new listener
observer. HackerContext still clean924713... . NO geometry/render/watch edits.

Marker: game VisualGestures/observe_charger_native_release.txt.
Report: same directory charger_native_release_trace.json. Old marker removed.
Original kinds1-5 retained; kinds6/7 = native listener before/after, a=action,
b=flags,c=listener[8],d=inputModeByte | (listener[3D]<<8), -1 unreadable.
Kinds8/9 = associated equipment before/after, a=action,b=flags,c=equipment state,
d=equipment[6CA] pending state (-1 unreadable). Callback forwards all arguments
exactly once and returns native result unchanged. No input filtering/state writes.
New hook requires all242 audited function bytes to match before installation;
retries while encrypted. Same fixed1024 ring,30sec cap after drawing,500ms tail.
After completion, hook only forwards and checks disabled flag until process exit.

All nine C++ suites, watch reference, camera gate and Release x64 build pass;
full242-byte guard independently compared to image; global RIP target verified.
These are static/build checks, not runtime confirmation. User: below full, draw,
press/hold briefly/release right trigger once, wait3sec, exit. No keyboard chord,
lighting requirement,10sec pumping, or continuous-hold assumption.
After capture archive report/log, restore B000... DLL and remove only this marker.
Remove ALL temporary VRPose trace edits with apply_patch and verify A1A806...
before production work. Do not install diagnostic build output as baseline.

## Previous trigger-release input trace — historical

User clarified charger remains out WHILE holding right trigger and closes upon
release, still below full, also reported by other players. This is not simply
one-pump animation. Right trigger maps to left mouse down/up; inspected source
does not explicitly queue charger holster on that release. Left-grip waist
holster is a separate path. Both predate visual-item changes. Do not guess a
fix by latching fire, blocking all release events or rewriting global inputs.

Installed diagnostic DLL SHA256
`57AE2F0ED67022E6D549B783545525AA64FAF250CE427D47D8ACE6755B6B4824`.
Archives and exact baseline under `Builds/charger-release-trace-20260926`.
Pre-trace VRPose.cpp hash A1A8060D822FEF22D48C9FFF6F9DBEA92E649857FBE0C77DF8C12F61DE653B22;
HackerContext remains clean 924713... . Marker game VisualGestures/
observe_charger_release.txt; output charger_release_trace.json in same folder.

Existing native action hook logs pre/post queue events; SendMouseButton logs
requested edges; native charger dispatch logs direct toggle requests; input
poll logs controller/charger state changes. Fixed 1024-event ring, explicit
overflow, starts on known out-state, stops 500ms after first holster or 30sec.
All event writes serialized via SRW lock; no per-event file I/O or new detour.
One report and two bounded native-handler code dumps at completion. The on-disk
EXE bytes at 288EE0/4FA730 are encrypted and cannot be used as native disassembly.
Runtime unwind-validated dumps named charger_release_handler_00288EE0.bin and
charger_release_handler_004FA730.bin, <=16KB each; may be absent if validation
fails. No inputs suppressed/added or native state modified by diagnostic.

Event schema: kind1 a=raw bits(trigger1,leftGrip2,rightGrip4), b=equipment byte
or -1 unknown, c=last published pad buttons, d=known/out; kind2/3 pre/post native
action queue a=action b=source c=flags d=alternate; kind4 mouse request a=right
button? b=down?; kind5 pending direct charger toggle dispatched. Times relative
to arm, ms. This is requested input, not proof OS delivery succeeded. Queue
events are not proof that engine synchronously completes an action.

Recorder timing/tail/timeout/ring/JSON tests pass /W4 /WX; all nine C++ suites,
watch reference, native camera gate and Release x64 build pass. No runtime fix
claimed. User: below full, draw charger, briefly hold right trigger, release
before full, wait three seconds, exit. No ten-second pumping requirement.
After run archive trace/dumps then restore B000... baseline, remove marker and
temporary VRPose include/prototypes/call sites/helper block with apply_patch;
preserve all preexisting VRPose work and verify original hash. No HackerContext
hook removal needed. Current build output is diagnostic, not baseline.

## Gauge observer removed; early-holster issue takes priority

User reports charger pumps once then goes away; normal pumping stops at full,
so ten seconds of pumping is not a valid required test. Investigate closure
before further gauge tests. No speculative input fix applied. Pending user
clarification: below-full on closure, pump button, held vs pressed/released.
Right-trigger mouse input and front-waist left-grip holster existed at daf677b;
visual-item additions do not introduce either path. This is not proof of cause.

Archived `Builds/native-charger-gauge-observation-20260926/captured/native_gauge_motion.early-holster.json`:
26 valid current-frame samples, 2734ms, relative needle/root matrix maximum
change 0.265937845. Independent native needle motion observed, not calibrated
charge percentage or established cause of closure. Restore completed: installed
B000B03014C24B241ED0E4D92FAAEA170C3A8A989885856058E56A112E71BAD7;
source 924713E8CD70E0993E421B99C5D1A22722F45B90077F9C327022C9086193F56D.
Only gauge marker and temporary include/declaration/helper/hook removed;
reports retained. Do not deploy gauge observer build output as clean baseline.

## Previous gauge motion observer deployment — historical

Read-only packed mesh audit `Tools/audit_charger_bone_geometry.py` identifies
the native gauge needle: 31 original body vertices, 17 wholly weighted triangles,
each weight z=255 / bone row-offset 12 (palette rows 13-15 including header).
Diagnostic context plot places this geometry on the native gauge face. Housing
root offset 36 uses rows 37-39. All appended repairs retain root36 weights;
native needle weights remain intact. No Blender/model changes. Plots and group
data are in `Builds/native-charger-gauge-audit-20260926`, NOT runtime assets.
Static geometry proves independently skinned needle, not live charge linkage.

Installed gauge-only observer DLL SHA256
`C96FEDF83B3E4DAD16350630AF2F4C59F9664C8037F6F31059E8CCD76C04CD9D`.
Exact B000... baseline, before/observer source and header archived in
`Builds/native-charger-gauge-observation-20260926`. Marker game
`VisualGestures/observe_native_gauge.txt`; report `VisualGestures/native_gauge_motion.json`.
Captures needle/root rows at most 10Hz for at most 30 seconds, completes on
holster or timeout, no GPU readback/render changes. Uses existing pre-patch
CPU palette snapshots; records missing/stale samples explicitly (first may miss).
Registers requested palette in existing snapshot cache; that registration can
remain until exit, no changes to shared bone patching or watch/laser math.
One small JSON write at completion. No per-sample file I/O or logging.

User test: preferably charge below full BEFORE first drawing charger; leave
out idle five seconds, pump normally ten seconds, idle five seconds, holster,
exit, report whether native needle visibly moved. Full gauge may not provide
useful motion. No keyboard shortcut or special lighting. Report analysis solves
root^-1 * needle to remove common pose; it does not invent a charge percentage.
Four Python tests verify pose cancellation, independent motion, stale rejection
and singular rejection. C++ recorder timing/holster/timeout/bounds/serialization
tests pass /W4 /WX; Release x64, nine existing C++ suites, watch and camera gates
pass. Those checks do not prove runtime animation or visual correctness.

After run: archive report, restore hash-verified B000... with game closed,
remove only gauge marker plus temporary include/forward/helper/single draw hook
using apply_patch. Clean HackerContext hash is 924713... in before.cpp. Do not
deploy current build output as baseline without rebuilding. Working gauge is
required; preferred path is native animation, not a synthetic needle.

## Six-pass acquisition passed; clean baseline restored before gauge test

Live report archived at `Builds/native-private-acquisition-20260926/captured/native_private_acquisition.json`:
frame 1948, seen_mask=63, ready_mask=63, all six HRESULTs S_OK. Actual Metro
pipeline acquisition with approved geometry succeeded; this is NOT replay,
lighting, gauge animation or headset visual acceptance. Installed DLL restored
and verified as B000B03014C24B241ED0E4D92FAAEA170C3A8A989885856058E56A112E71BAD7.
Temporary acquisition marker removed; approved assets and report preserved.
Temporary source hooks removed with apply_patch; exact clean source hash
924713E8CD70E0993E421B99C5D1A22722F45B90077F9C327022C9086193F56D restored.
Normal-watch reference check passes. Build output still contains observer;
do not deploy it as a clean build without rebuilding.

User clarified working gauge is REQUIRED for a functional single-charger
feature, not optional polish. Gauge must indicate actual game equipment charge
while using the charger. Do not present a static gauge or cosmetic pumping as
a completed functional charger. Current acquisition uses a canonical frozen
bone palette, with no live gauge driver. Native weights/visible gauge geometry
do not establish which bone/material drives the needle; trace and verify that
mechanism against real charge state before implementation/acceptance. Repaired
geometry remains unchanged; no Blender approval implied for future edits.

## Previous private six-pass acquisition deployment

Fire/flashlight capture completed: archived as
`Builds/native-ambient-timeline-20260926/captured/native_ambient_timeline.fire-flashlight.json`.
29 out-state draws in frame 3343, 25 holstered draws in frame 3732. All current,
valid CPU snapshots; no overflow/state change/timeout. Still zero direct RGB.
Both later ambient runs match native glow. Crucially, out-state transition
begins under VS 2403427473C35A13 / PS 74E951E588F5E7C3, not the previously
observed particle pair; do NOT make that earlier pair a universal phase trigger.
Five audit tests pass including this counterexample. Lighting observer removed,
B000... baseline restored and hash-checked before the next experiment.

New `NativeVisualAcquisition.h` uses the independently owned Pass implementation
to acquire all six native shader/pipeline/material sets in one frame, after
three seconds with charger out. It loads the approved compact 32-byte mesh,
32-bit indices and canonical VS b5/b8 where used; exact masks come from audited
native shader declarations. Body index count is 15147 including approved repairs.
All candidate passes have private geometry/constants/instance storage and static
2D material copies; scene inputs are explicitly live dependencies, not frozen
cube/depth/projected-light copies. No Replay call exists in this integration.
Partial acquisition is reported, not retried or presented as a complete asset.
The captured resources do NOT establish full stereo rendering readiness or
material-streaming lifetime, and the file loader is a bounded prototype.

Installed DLL SHA256 `0CB6C0FCB72E3B50C4892F7503C069FE9584062B82FF1C11378FD9EE36BA4222`.
Backup/source/header snapshots: `Builds/native-private-acquisition-20260926`.
Marker: game `VisualGestures/observe_native_private_acquisition.txt`.
Report: game `VisualGestures/native_private_acquisition.json`.
Approved assets copied byte-for-byte into game `VisualGestures/approved-native-charger`;
approved Blender hash remains 62E768... unchanged. Existing old proxy stays disabled.
User step: hold native charger out ten seconds, then exit. No special lighting,
shortcut or waist visual expected; resource copying may produce one hitch.

Before deployment: Release x64 built successfully; 249 acquisition checks pass
on WARP and local hardware (synthetic bound shaders, actual approved mesh input;
not native visual validation). Checks include six-pass success, binding restoration,
missing assets, partial/mixed-frame and duplicate rejection, report serialization.
Existing 1067 ownership / 541 pixel / 264 route tests per backend, all nine C++
suites, watch reference and native camera/play gates pass. No cross-vendor claim.

After next run: archive report, restore exact B000... baseline with game closed,
remove only acquisition marker and temporary include/forward/helper/single draw
hook using apply_patch. Original source hash 924713... in before.cpp. Preserve
approved assets for subsequent integration. Do not re-enable rejected old replay.

## Previous status: lighting-condition capture requested — 2026-09-26

Reinstalled the exact previously tested observation-only DLL
`4E80E673B00DF36B6C7CD02AE78384B40B8FA6FD290C03B3C30DFD7CD70F9829`.
No source rendering integration or lighting correction added. Clean source
still 924713...; installed observer corresponds to archived
`Builds/native-ambient-timeline-20260926/HackerContext.observation.cpp`, not
the current source. Exact B000... baseline remains preserved beside it.
Old game report was moved into `captured/native_ambient_timeline.first-run-original.json`
after verifying it matched the archived report, so a stale report cannot be
mistaken for this run. Marker rearmed; same output filename as below.

Source trace: PatchMappedDeferredLightCB can convert b12 position before
Unmap snapshots it; native glow uses that position, attenuation, color and
projected-light texture. Last capture's direct RGB is zero in all 57 draws.
It therefore does not validate nonzero direct-light placement, despite the
successful ambient match. Audit now explicitly reports native and phase
nonzero direct-light coverage; four audit tests pass. Existing native PS
fixtures exercise nonzero RGB but not game-side light-space provenance.

Needed user action: move near a visible lamp/fire, turn flashlight on BEFORE
drawing charger, keep charger out five seconds, holster ten seconds, exit.
This is an evidence-gathering condition, not a guarantee the engine supplies
nonzero direct RGB. Do not force values or double-correct existing snapshots.
After run, archive under a new filename (preserve first capture for tests),
restore B000... baseline, remove marker. Source is already clean, so do not
reapply hook removal or overwrite current unrelated work.

## Ambient timeline completed; clean baseline restored — 2026-09-26

Current installed DLL is clean baseline SHA256
`B000B03014C24B241ED0E4D92FAAEA170C3A8A989885856058E56A112E71BAD7`.
Temporary marker removed (report preserved), source hooks removed with
apply_patch, source hash exactly restored to `924713E8CD70E0993E421B99C5D1A22722F45B90077F9C327022C9086193F56D`.
Observer binary remains archived, not installed. No Blender/model changes.

Report archived in `Builds/native-ambient-timeline-20260926/captured/native_ambient_timeline.json`.
Frame 1977 charger-out: 26 draws; frame 3507 holstered: 31 draws. Both finished,
no overflow, state change or timeout. All 57 entries have valid current-frame
ambient/light CPU snapshots. Both sequences change at ordinal 5, shared
particle VS C2C5A41658A61FBA / PS CC6B75435B2C136E, from `(12,15,18)/255,w=.5`
to `(20,27,33)/255,w=1`. Native glow ordinal 24 uses the latter. Holstered
ordinals 5-30 match its ambient words exactly. Direct light RGB is zero in
both segments; light position differs, so do not reuse old light constants.

This establishes a matching later ambient source while holstered in this
scene, not a universal shader trigger or permission to hardcode these values.
Matching output targets alone does not identify lighting phase. Runtime
integration still needs phase/lifetime qualification and current lighting
acquisition; do not gate universally on this particle draw being present.
CPU snapshots do not prove absence of untracked buffer writes. Three audit
tests pass (capture, corrupt/stale rejection, nonmatching ambient reporting),
normal-watch reference passes. No new game run required for this audit.

## Previous observer deployment — historical details

Observer DLL SHA256 `4E80E673B00DF36B6C7CD02AE78384B40B8FA6FD290C03B3C30DFD7CD70F9829`.
This deployment is now completed and restored as described above. No model,
render state, gameplay, watch, laser or interaction changes. Observer learns
native glow RTV+nonnull DSV, waits three seconds and schedules the next complete
frame in each charger state. Records all hooked draws with those outputs,
including multi-instance particle batches; limits each segment to 256 entries.
Reports overflow, empty frames, mid-frame charger state changes and timeout.
Uses actual bound PS buffer identities and existing Map/Unmap CPU snapshots,
not GPU readback. Snapshot validity and source frame are retained; same-frame
data is not proof against an untracked UpdateSubresource write. No runtime
lighting selection is implemented from this evidence yet.

Marker: game `VisualGestures/observe_native_ambient_timeline.txt`.
Output: game `VisualGestures/native_ambient_timeline.json`.
Collection stops after both frames or a 120-second timeout from learning.
One JSON write afterward may hitch; there are no new GPU copies or maps.
Request: same save, charger out five seconds, put away ten seconds, exit.

Preserved source, observer DLL and exact B000B030... clean baseline are in
`Builds/native-ambient-timeline-20260926`. After the run, archive JSON, restore
`d3d11.baseline.dll` with game closed and verify hash, remove only the observer
marker and temporary include/declaration/helper/two draw hooks. Clean source
hash before observer: `924713E8CD70E0993E421B99C5D1A22722F45B90077F9C327022C9086193F56D`.

Validation: full Release x64 build passed (existing missing-PDB warnings).
New CPU recorder timing/bounds/empty-frame/expiry/serialization tests pass
under /W4 /WX. All nine existing C++ suites, normal-watch reference and native
camera/play gates pass. Rendering tests: 1067 ownership, 541 pixel/material/
native-shader and 264 route checks per WARP and local hardware backend.
These are offline checks, not runtime visual or cross-vendor certification.

## Current interaction preference — deferred until rendering is ready

User prefers investigating one continuously visible repaired charger moving
from waist to hand, receiving Metro's live animation/charging action, then
returning to the waist. This is a future target, not authorization to replace
the animation/gameplay system now. User explicitly said to keep it in mind
until that stage and continue current work without another run if possible.
Earlier hide/show handoff remains a fallback, not the preferred end experience.
Preserved native bone weights support investigation, not proof of animation
handoff. New repair patches currently use root-36 weights; moving-surface
attachment must be checked before claiming native-animation compatibility.

## Ambient transition traced / native RGB tests — 2026-09-26

Saved-frame audit now reports ambient runs and the draw call beginning each:
draws 215-219 use `(12,15,18)/255` and w=0.5. At draw 220 it changes to
`(20,27,33)/255` and w=1, persisting through native glow draw 239. Draw 220
is a 21-instance, six-index particle batch under VS C2C5A41658A61FBA / PS
CC6B75435B2C136E, a family already recognized by existing particle/laser code.
This transition precedes the charger and spans unrelated shaders; it is not
evidence for charger-specific constant values. Do not classify all particles
as charger/laser or change their rendering based on this evidence. The audit
reports recorded sequencing, not the engine's unobserved reason for the change.

Extended actual captured PS 62476B887061B62E execution tests beyond depth-alpha
to RGB. A controlled normal cancels the shader highlight offset, giving a
measurable `RGB = 2*(ambient + direct contribution)` fixture. Supplies distinct
per-eye b3/b12 values and swaps ambient values between eyes; tests both measured
ambient rows, ambient.w-only change, and nonzero colored direct lights with
known attenuation/normal. All RGBA channels agree with independent expected
values for both separate textures and array-slice depth views. Missing live
light data rejects replay before drawing either eye.

541 pixel/observation/material/native-shader checks, 1067 ownership and 264
routing checks pass on each of WARP/local hardware with `-NativeDepthShader`.
Three frame-log parser tests pass; diff check clean. These tests prove live
uploads and native shader calculations for controlled fixtures, NOT gameplay
lighting provenance, cross-vendor hardware coverage, or final visual quality.
No constant values from these fixtures were hardcoded into gameplay.

Pre-test sources preserved under `Builds/native-ambient-validation-20260926`.
Installed DLL still exact B000... clean baseline, no game source hooks or model
changes this turn. Remaining: choose/prove current late-phase lighting source
and complete runtime acquisition/render integration; early phase constants must
not be relabeled as the native glow's constants simply because outputs match.

## Corrected phase capture completed, baseline restored — 2026-09-26

All 15 schema-2 records and 45 constant-buffer reads succeeded. Archived at
`Builds/native-lighting-phase-observation-20260926/captured/native_visual_lighting_phase.jsonl`.
The audit passes sample order/spacing, state, readback sizes and exact native/
holstered RTV+DSV matching. The observation source is archived alongside the
pre-observer source and clean backup.

Corrected capture findings:

- All three holstered transparent records now have the native glow's exact
  nonnull DSV and color RTV. Shader is 15E9432033F7BF1C, not the earlier
  fullscreen CD76545398CFFD9D shader selected by v1. This establishes that the
  matching output/depth phase is present while holstered in this tested save.
- Holstered transparent ambient is still `(0.047058828, 0.058823533,
  0.070588239, 0.5)`; native glow ambient is `(0.078431375, 0.105882362,
  0.129411772, 1)`. Thus even matching RTV+DSV does NOT identify interchangeable
  per-draw ambient constants. Do not substitute arbitrary phase-entry ambient
  or hardcode the captured active values as a universal lighting solution.
- Dynamic-light color is zero in all 15 records. This supports zero direct
  contribution in this run, not forcing zero elsewhere. Environment color
  is unchanged across categories; hand/body cube identity matches again.
- Native frames 1953/2088/2218; holstered frames 3737/3871/3996. These are
  separated samples, not a same-frame comparison or cross-scene proof.

Restored installed clean DLL after closed-game/hash checks, SHA256
`B000B03014C24B241ED0E4D92FAAEA170C3A8A989885856058E56A112E71BAD7`.
Removed v2 capture marker, include/declaration/helper and both hooks. Current
HackerContext.cpp is exactly the pre-observer source, SHA256
`924713E8CD70E0993E421B99C5D1A22722F45B90077F9C327022C9086193F56D`.
Reports preserved; offline observer header remains test-only. Build output can
still be the observer and must not be deployed without rebuilding. No new
waist-item candidate enabled and no further user run requested at this step.
Next investigation is the native per-object/viewmodel ambient source and its
appropriate treatment for the waist representation; output availability is no
longer the unresolved question for this save.

## Prior: corrected phase capture installed — 2026-09-26

User authorized continuing. Installed observation-only v2 DLL SHA256
`1F47C4746AA61999FA4E6582C4D7F72F453FD4D6C91C2820E59DC409255BC992`.
This supersedes installed-baseline statements in historical entries below.
Backup and pre-observer HackerContext source are under
`Builds/native-lighting-phase-observation-20260926`; backup DLL verified B000...
before deployment with Metro closed.

The first capture proved that RTV-only selection chose an earlier fullscreen
pass with NULL depth. V2 learns nonnull native body/glow DSVs and requires exact
RTV+DSV matching for the corresponding holstered records. Wrong/missing depth
does not consume a sample. Same bounded 15 records, 1.5s/category interval,
120s expiry, no input/geometry/pipeline mutations. GPU readbacks may hitch;
disclosed to user. Report adds schema=2. Audit rejects mixed schema, missing
native depth and holstered routes not matching native RTV+DSV identities.

Marker: game `VisualGestures/observe_native_visual_lighting_phase.txt`.
Report: game `VisualGestures/native_visual_lighting_phase.jsonl`.
Old capture/report remains intact. This is not a new waist-item build.

Build succeeds; nine C++ regression suites, watch/native-camera guards, diff
check pass. WARP/hardware each: 1067 ownership, 421 pixel/observation/material,
264 route checks (optional captured depth PS not requested in this run).
Verified all 15 fixture records/45 readbacks. Select tests reject NULL and
wrong-depth views, accept the exact learned views. No runtime correctness claim.

User test: load same save, native charger out five seconds, holster then move/
look normally ten seconds, exit and report Done. No key chord. After completion
archive report and observation source, restore exact B000... baseline while
Metro closed, delete v2 marker, remove temporary include/declaration/helper and
two hooks, and compare source with backup. Do not deploy a glow rendering guess
if the expected holstered records are missing. Offline headers may remain for
tests; no observation hook should remain in release source.

## Material streaming replacement implemented offline — 2026-09-26

`NativeVisualPass::RefreshMaterials` now updates privately owned material
snapshots when an identified native pass supplies different SRVs or an explicit
content revision. All changed slots are copied before publication in the
isolated pass state. Failure retains the previous complete set; unchanged
identities/revisions return S_FALSE without texture allocation/copy. Geometry,
pose/constants, samplers, and interrupted rendering bindings remain unchanged.
The method rejects missing/extra slots, scene RT/depth/UAV inputs, foreign
devices/contexts, deferred contexts and backwards same-source revisions.
COM device identity comparisons use the common ID3D11Device interface.

Revisions must come from actual resource-write tracking when integration is
implemented; equal pointers do not establish unchanged contents. The method
does not infer full texture quality from a fixed size, poll every frame, or
implement game acquisition/write tracking itself. It supports the observed
low-to-high SRV replacement without freezing first-visible quality. It is not
yet called by the game. Retained source SRVs identify the current material
generation and are released when replaced or the pass is destroyed.

Native replay suite with captured depth PS passes on WARP/local hardware:
1067 ownership, 435 pixel/observation/material, 264 routing checks per backend.
Tests render two multiplicative materials in both eyes, replace a small texture
with a larger one, exercise revision-driven in-place writes, failed multi-slot
publication, foreign/deferred contexts, immutable copies, and unchanged caller
bindings. These are offline GPU tests, not final Metro appearance/performance.
Pre-change sources: `Builds/native-material-refresh-20260926`.

Further glow-timing diagnosis: the holstered RTV-matching capture records have
NO DSV, while every native glow record has the same nonnull DSV. The old full
frame places the matching CD76545398CFFD9D fullscreen shader at draw 214,
immediately before DSV rebinding and transparent setup at draw 215. Existing
`Routes::Match` already requires matching depth, so it rejects this earlier
pass; added explicit null-DSV rejection coverage for both stereo layouts/eyes.
The metadata collector matched RTV only, hence it did not sample the intended
holstered RTV+DSV phase. This does not prove those later phase constants are
available while holstered; that narrower evidence is still missing. No shader
hash alone or hardcoded zero-light substitution is enabled as a workaround.

Installed baseline remains B000... and approved geometry unchanged. No new
game candidate or capture deployed this turn.

## Lighting capture completed and baseline restored — 2026-09-26

All 15 records (three of each kind) and all 45 GPU constant readbacks succeeded.
Archived report: `Builds/native-lighting-observation-20260926/captured/native_visual_lighting.jsonl`.
Reproduce validation/decoding with `Tools/audit_native_lighting_observation.py`.
It checks sample order/spacing, charger state, readback success/size, CB binding
ranges and finite decoded values. Source observation copy is archived too.

Findings:

- Body t3 and holstered ordinary-hand t3 are the SAME true cube resource in
  all six samples. Supports refreshing from the recognized hand draw in this
  tested save. Does not prove other skeletons/scenes or permanent lifetime.
- Body materials change between native frames 2035 and 2169: base 512->2048,
  bump 64->2048, detail 64->512, with changed resource identities. Frame 2302
  matches the larger sizes. Freezing first-visible materials would visibly
  retain lower-resolution inputs; acquisition needs streaming replacement.
- Native glow PS 62476B887061B62E has zero dynamic-light RGB and ambient
  `(0.07843138, 0.1058824, 0.1294118, 1)` in all three samples.
- Holstered matching-target records instead come from PS CD76545398CFFD9D
  (non-indexed draw). Ambient is `(0.04705883, 0.05882353, 0.07058824, 0.5)`;
  two of three samples have NONZERO dynamic-light colors and different light
  positions/attenuation. Thus target identity alone is demonstrably NOT a
  valid glow-phase classifier or a source of interchangeable constants.
  `NativeVisualRoutes` validates output routing only; do not treat Match as
  proof that temporal replay timing or current light constants are correct.
- Environment-color constants are equal in this run across categories. That
  is not evidence that ambient/light constants are also interchangeable.

Restored exact installed clean watch/laser DLL after checking Metro was closed
and verifying both backup and installed observer hashes. Installed SHA256 now
`B000B03014C24B241ED0E4D92FAAEA170C3A8A989885856058E56A112E71BAD7`.
Removed capture marker and temporary source include/declaration/helper/two hooks.
HackerContext.cpp matches the pre-observer source SHA256 exactly:
`924713E8CD70E0993E421B99C5D1A22722F45B90077F9C327022C9086193F56D`.
Header remains offline-test-only. Report retained both in archive and game.
Build output may still contain the archived observer; do NOT redeploy it.
No further user run needed for this collection; no waist-model candidate enabled.

## Prior pending user capture — lighting, 2026-09-26

User authorized preparing the holstered-lighting capture. Observation-only
build installed (Metro closed, baseline and destination hashes verified):
`C87222A77E0D66C4AA9B504E094874885575405535E22884AED4897EEC926A73`.
This supersedes installed-baseline statements in the historical sections below.

Backup/source snapshot and observer DLL:
`Builds/native-lighting-observation-20260926`. Baseline DLL SHA256 remains
`B000B03014C24B241ED0E4D92FAAEA170C3A8A989885856058E56A112E71BAD7`.
Marker: game `VisualGestures/observe_native_visual_lighting.txt`.
Report: game `VisualGestures/native_visual_lighting.jsonl`.

New temporary `NativeVisualLightingObservation.h` records at most three
samples per kind, 1.5 seconds apart: native body, native glow, holstered body
target, holstered transparent target, recognized holstered hand draw. Learns
targets from exact native shader/count matches. Stops at 15 records or 120
seconds after first native body. Generic BeforeDraw plus early instanced-draw
entry cover both normal and special viewmodel paths; duplicate calls are gated.
The marker is checked once. No replay, input, transform or pipeline Set calls.
Reads bound PS b2/b3/b12 via private staging buffers (<=4096 bytes each), and
records raw uint words, binding ranges, shader hashes, actual outputs and SRVs.
These bounded synchronous readbacks MAY cause brief hitches; user was told.
This is diagnostic-only and must not ship in release builds.

Release build succeeds; nine existing C++ suites and watch/native-camera guards
pass. D3D suites WARP/hardware: 1067 ownership, 265 pixel/observation, 260 route
checks each. All 15 fixture records and 45 constant readbacks verified; original
output and CB bindings unchanged. Static checks do not prove game collection.
No approved geometry or existing gameplay logic changed.

User sequence: load the affected save, take charger out normally for five
seconds, holster and play/look/turn normally for ten seconds, then exit game.
No keyboard shortcut or manual capture step. Native appearance should be
unchanged; this does not enable a waist item. On completion, archive the report,
restore baseline DLL while Metro is closed, remove capture marker and temporary
include/declaration/helper/two hooks. Preserve unrelated source changes; compare
against `HackerContext.before.cpp`. Analyze missing kinds/readback failures
explicitly rather than assuming the holstered phase or light source exists.

## Prior status

Not a playable replacement yet. The approved repairs have been converted and
tested through native vertex shaders; live phase/material routing is pending.
Binding observation completed: all nine records archived and observer removed.
Installed game is restored to the exact clean watch/laser baseline
`B000B03014C24B241ED0E4D92FAAEA170C3A8A989885856058E56A112E71BAD7`.
The incomplete proxy and rejected replay entry points remain disabled. Evidence
and rollback files are under `Builds/native-visual-binding-observation-20260926`.

## Binding observation results — 2026-09-26

All six native passes were recorded at frame 1860, in order 0/1/4/3/2/5;
three away-state snapshots followed at frames 3396/3426/3456. Archived report:
`Builds/native-visual-binding-observation-20260926/captured/native_visual_bindings.jsonl`.
Reproducible checks: `Tools/audit_native_visual_bindings.py`.

Proven relationships (addresses compared within the capture, NOT runtime IDs):

- Body writes three outputs, formats 10/31/29. Passes 1/2/3/4 write a distinct
  format-10 output. Pass 5 writes exactly body output SLOT 1 (format 31), NOT
  the transparent/color target. Body PS emits normals in output 1; pass-5 PS
  remaps sampled RG channels to signed values. This is a normal-buffer pass.
- Body depth and detail depth have different views of the SAME resource.
  The 84-index pass samples that same depth resource through a stereo array
  SRV (dimension 5). Prior notes about different depth views do not imply
  different underlying textures. Full view flags/slice fields were not logged.
- Body t3 and reflection detail t1 share a genuine cube SRV (dimension 9),
  six faces, 512x512, ten mips, cube misc flag. The earlier single-face DDS
  does not represent that complete resource. Away-state t3 instead refers
  to a different 1280x710 stereo 2D-array resource: cannot borrow current t3.
- Away snapshots retain the body's exact output identities, establishing an
  available body-output phase in this run, not a complete runtime classifier.
- All PS CB object identities remain stable across these nine records. This
  does NOT establish constant values, update freshness, correct current light,
  or the required per-eye coordinate conversion.
- First recorded body material sizes are 512x512 / 64x64 / 64x64, smaller than
  the earlier full-resolution atlas/bump/detail dumps. This may reflect streaming
  or texture quality; metadata alone cannot distinguish them. Do not freeze
  first-visible low-resolution inputs as proof of final material readiness.
- Recorded pass order differs from the older frame-analysis pass ordering.
  Do not assume numeric slot order is the native transparency order.

No new visual build deployed. Restored DLL after checking Metro was closed
and both source/destination hashes; removed marker and temporary include,
helper and draw hook. HackerContext.cpp now exactly matches its pre-observer
backup (SHA256 924713E8CD70E0993E421B99C5D1A22722F45B90077F9C327022C9086193F56D).
The recorder header remains available only to offline tests. The original
report is preserved; only the capture marker was deleted. No further user
run requested for this completed collection step.

## Approved geometry / native input integration — 2026-09-26

The user approved the repaired Blender candidate (SHA256
`62e768285c4d67e71ca849f6787b653f4a576499224c359818ea843576d287f9`)
and authorized integration. `Tools/export_approved_charger_native.py` reads
that file without changing it and appends the five repairs to the native body
in Metro's 32-byte vertex layout. All original vertex records, index ordering
and all five separate detail/material passes remain intact. Original body
skinning remains authored across all 13 palette row offsets. New patches use
the measured inverse body/root-36 transform and the native root-36 weighting.
New per-vertex material/AO bytes inherit the nearest original root-weighted
vertex; those are not claimed to be native-authored values for the new surfaces.

Outputs under `Builds/native-charger-approved-runtime-20260926` include compact
per-pass VB/IB, canonical pose/camera/surface constants, native VS bytecode,
reference positions/normals/UVs and a provenance manifest. Body is now 5,193
vertices / 15,147 indices (4,848 original + 201 repair triangles). No extra
body repair draw is required. Geometry totals 236,728 bytes across six passes,
excluding textures/constants. Native packed-position rounding moves repair
vertices by at most 0.258935 mm; originals are not requantized/transformed.

`Tools/run_native_charger_shader_tests.ps1 -Hardware` executes the actual
captured Metro VS programs with stream output, checking all asset vertices in
the native pose and two asymmetric eye-parent transforms. 175,882 checks pass
on WARP and 175,882 on local hardware. Original position discrepancy is at most
0.000000084 m; repair discrepancy at most 0.000258931 m. Normals (body), UVs,
index ranges and all six pass counts are checked. This is substantially more
than CPU inspection, but is NOT pixel-material, live phase or headset proof.

`NativeVisualPass::Capture` now accepts acquisition-only `CaptureOverrides`
for repaired compact VB/IB and canonical constant buffers. Originals are never
rebound/written; owned snapshots survive overwriting the asset buffers. Rejects
partial geometry, ring-buffer offsets on compact meshes, undeclared CB slots,
wrong bind flags and cross-device inputs. No new work/allocation is added to
`ReplayStereo`. WARP/local hardware tests: 1,067 ownership assertions and 142
pixel/phase/override/observation checks each. Nine existing C++ suites and
watch/native-camera guards pass. The new renderer still has no game call site.

## Pending bounded binding observation

The saved body t3 DDS is a single 512x512 BC1 2D image, while original PS
declarations sample a cube. That file does not prove the actual runtime SRV
dimension or provide the full cube. No fabricated cube or frozen scene-light
substitution is deployed. Need actual runtime descriptors before material
routing can be established.

Temporary `NativeVisualBindingObservation.h` and a narrow DrawIndexedInstanced
hook record six exact shader/count matches plus three viewmodel snapshots
after holstering, 30 frames apart. Records contain output/depth identities and
descriptions, four pixel SRV dimensions/resource descriptions, PS CB identities
and ranges, blend state. No Set/Map/CopyResource/draw calls, buffer/image reads,
or changes to input/transforms. File writes and descriptor queries are bounded
to nine records; marker checked once. Tests verify record bounds and unchanged
caller bindings. Pointer snapshots are evidence, NOT permission to reuse a
different draw's dynamic light.

Installed while Metro was closed after exact baseline hash check. Marker:
`VisualGestures/observe_native_visual_bindings.txt`. Output:
`VisualGestures/native_visual_bindings.jsonl`. User run: use native charger for
about five seconds, holster, play normally for five seconds, exit. No button
chord/full-frame capture. Then archive report, restore baseline DLL, remove
marker plus temporary include/helper/hook (pre-observer HackerContext.cpp is
archived). Preserve unrelated watch/laser changes. Do not leave instrumentation
in release or claim the waist item/grab handoff is already implemented.

## Updated interaction target — 2026-09-26

The user now explicitly prefers a visual body-slot handoff: grab the waist
charger, hide the waist representation, invoke Metro's native charger, and
restore the body item after native holstering. Multiple body-mounted items are
planned. A continuous single physical charger through both render paths is
not required. This supersedes the earlier insistence on one seamless object
and the assumption that the 0.18 m pull must remain the final interaction.

Do not remove existing gestures until visible-item selection, grip ownership,
authoritative native activation/holstering, cancellation/failure recovery and
overlapping item zones are implemented and tested. None of those interaction
changes are deployed by the offline inspection work below.

## Complete geometry inspection — 2026-09-26

`Tools/inspect_native_charger_geometry.py` reads the verified six-pass capture
and shader declarations, applies the native VS position/normal skinning, and
preserves every triangle. Body skinning uses byte-valued palette row offsets,
the shader's z/y/x/w order and nested positive-weight branches, not a generic
four-weight approximation. All passes retain their measured native instance
transforms. Four unit tests cover row addressing, branches, weighted rows and
palette bounds. This CPU reconstruction has not been compared against native
GPU stream-output positions; small floating-point differences are possible.

Measured complete body: 4,590 vertices, 4,848 triangles, active palette row
offsets 0 through 36 in steps of 3. The former rigid-row-36-only criterion keeps
2,806 triangles and drops 2,042 (42.1%). Details contain 33/60/28/60/60 triangles;
the 180-a and 180-c passes share position bounds, consistent with layered
materials rather than separate physical parts.

Generated evidence in `Builds/native-charger-inspection-20260926`:

- `assembly.json`: all positions/normals/UVs/faces, bounds and source hashes.
- `native-charger-geometry-inspection.blend`: complete body plus all five
  separately named detail passes and packed base textures.
- `body-basecolor-front.png`, `body-basecolor-three-quarter.png`,
  `body-basecolor-back.png`: inspected renders of the unfiltered body.

Blender is an OFFLINE inspection tool here, not a runtime replacement/export.
No repair, cap, decimation or component repositioning was applied. The pump,
cylinder and gauge face are visible in the body preview. The captured cable
and mechanism pose is retained. Layered detail passes are individually hidden
by default, not discarded: drawing all as opaque Blender shells would not
reproduce native blending. Preview shading uses base color and neutral studio
lighting only, not Metro bump/detail/reflection/depth/light shaders. These are
geometry-review images, not approval evidence for finished in-game materials.

The user must be given the inspection file/images before any Blender-derived
game candidate. Installed clean baseline hash remains unchanged.

## Additional capture evidence

### Additive housing repair review — 2026-09-26

User requested real missing surfaces be closed (especially the cylinder in
their Blender screenshot), with inspection before in-game use. Created a
SEPARATE candidate at
`Builds/charger-housing-repair-review-20260926/charger-housings-repaired-review.blend`.
Original inspection file and all 4,848 original body triangles are unchanged.

`Tools/analyze_charger_open_boundaries.py` welds a disposable copy at 1 micron
to separate UV/normal seams from real boundaries. It records 83 boundary loops;
these are NOT all unwanted holes (some are fastener bases, stamped profiles,
vents, or material-pass interfaces). No blanket fill/solidify was applied.

`Tools/repair_charger_housings.py` adds five separately toggleable patches:

- Main cylinder curved rear shell: bridges 15 matching authored end-rim pairs,
  28 triangles. Preserves the curved cross section rather than a flat cap.
- Coil missing curved winding surface: boundary-preserving Coons patch using
  both 11-point end profiles and both 7-point axial seams, 120 triangles.
- Lower instrument bracket rear cover: 13 triangles.
- Upper instrument housing rear cover: 12 triangles.
- Round gauge casing rear disk: 28 triangles.

Total 201 added triangles. Caps preserve concave outlines. All 121 repaired
perimeter edges pass the two-incident-face check after joining/welding ONLY
a diagnostic copy. Source vertices/faces are checked unchanged. Reopened saved
blend verifies original body count, five repairs, triangle total and packed
textures. Rendered front/rear/rear-quarter views were inspected. First cover UV
rectangle included unrelated circular atlas markings; final reviewed UVs use
an inspected plain worn-metal patch instead. Native atlas reused, not AI art.

Handle clearances, vents, moving joints and stamped-metal open profiles remain;
this is not a claim that the whole multipart object is a watertight solid.
Base-color studio previews still do not reproduce native lighting/materials.
The repaired file is awaiting user appearance approval. No repair is installed
in the game, and original native replay would not include these extra surfaces
without an additional integrated geometry path. Installed baseline hash B000...
remains verified unchanged.

`Tools/audit_native_charger_capture.py` reads the existing
`FrameAnalysis-NativeCharger-20260926-021412-300` capture without modifying it.
Exact count/shader-pair matching confirms:

| Draw | Indices | Vertices | Active output count | Last output change |
| --- | ---: | ---: | ---: | ---: |
| 14 | 14544 | 4590 | 3 | 12 |
| 237 | 99 | 35 | 1 | 215 |
| 238 | 180 | 46 | 1 | 215 |
| 239 | 84 | 30 | 1 | 215 |
| 240 | 180 | 64 | 1 | 215 |
| 245 | 180 | 46 | 1 | 241 |

All six use triangle-list topology with no active hull/domain shader in this
capture. The body and detail groups have different depth views. Another output
rebinding occurs before the last detail. Consequently, preserving resources
alone is insufficient: replaying all six into one arbitrary live output setup
is wrong. Output count alone is NOT a sufficient runtime phase classifier.
Do not assume identical output count means identical render target or phase.

Some submissions are material passes over shared geometry, not necessarily
distinct physical parts. Preserve ordered material passes, including repeated
geometry, while excluding the separate 12132-index hand draw.

## Implemented and actually tested

`NativeVisualReplayState.h` provides a new independently created context state
per pass, an immediate-context restoration scope, and owned GPU-to-GPU input
buffer snapshots. It rejects unsupported/deferred/cross-device use and respects
single-threaded device creation flags. Buffer snapshots reject SRV/UAV/SO and
misc-flag buffer layouts until those have a separate audited policy. It does not
guess how to clone textures, shader-resource views, or arbitrary pipeline state.

`Tools/run_native_visual_replay_tests.ps1 -Hardware` compiled and executed 1067
real D3D11 assertions on WARP and 1067 on the local hardware driver. Tests cover
six distinct states, pass-specific frozen CB contents after the source changes,
private instance-buffer binding, original CB/VB/IB contents and bindings,
stride/offset/topology restoration, and deferred-context rejection. Both normal
and single-threaded device configurations are exercised. Initial harness failure
was a test attempting deferred-context creation on a single-threaded device;
the corrected test verifies the documented rejection instead.

These are real API/resource tests, NOT a Metro render/visual/performance test,
and not evidence of cross-vendor headset acceptance. The helper is not yet
called by the game wrapper. No per-frame work is added to the installed mod.

## Work required before another native charger candidate

### Per-pass implementation and pixel tests (subsequent work)

`NativeVisualPass.h` now captures a restricted VS/PS triangle-list pipeline with
private geometry/index/constant buffers, copied static 2D material textures,
immutable shader/sampler/layout/raster/blend/depth state, and an independent
64-byte instance buffer. Explicit masks exclude unused stale bindings. Constants
designated live are required for both eyes; live scene SRVs and current outputs
are supplied per eye and unbound afterward. Exact caller-supplied phase identity
and output count are validated before any draw. That is a contract, not a claim
that Metro's live phase classifier has already been implemented.

It fails closed on unsupported stages/formats, overlapping static/live masks,
missing per-eye constants, nonzero instance start, and out-of-range index spans.
Failed acquisition is one-shot; discard the pass rather than publishing partial
state. Texture/buffer copies occur only on acquisition, not replay. Full game
vertex/index buffers are currently copied, so acquisition memory still needs
measurement and compact-range/deduplication work before game integration.

Actual pixel tests add 104 passing checks each on WARP and local hardware:
captured rendering survives overwriting original geometry, indices, constants
and material texture; both eyes render their own expected colors; three-target
body and one-target detail contracts reject wrong phases; interrupted output,
viewport and CB bindings restore. These use synthetic shaders/geometry, NOT the
native Metro charger, and do not establish its visual quality.

Another verified old-replay error: the native instance buffer's fourth row is
material payload, not homogeneous coordinates. In the saved body instance it
contains approximately `(.00097656,.00097656,.00097656,.437476)`. The body VS
reads `v10.w` into an output varying. Generic 4x4 composition injects this payload
into transformed rows. New `ReparentInstance` composes only the affine 3x4 and
preserves all four payload values, with a compiled regression test.

### Narrow shader observation installed

Existing frame-analysis captures omit original pixel-shader bytecode. The body
VS disassembly is available, but that alone cannot classify all native lighting
and material dependencies. A one-session opt-in observer in `HackerDevice.cpp`
saves the ten exact known VS/PS bytecodes and assembly at shader creation. No
draw/capture/replay hooks or shader replacement behavior are changed. Marker is
checked once; writes are interlocked and bounded to ten shader pairs. No frame
readback, keyboard chord, or full-frame dump. Remove this observer/marker after
collecting the necessary shader data; it is not release instrumentation.

Installed observation DLL SHA256:
`EF863FFD967A91A6ACE90CA32F360BFDA27E593C66E31750DA9EA12EB6F7049E`.
Exact clean baseline preserved in
`Builds/native-visual-shader-observation-20260926/d3d11.baseline.dll`.
Release build, nine C++ suites, reference/native-camera guards, diff check and
both D3D test suites pass. New pass implementation is still not game-connected.
Next: launch same save, use normal charger action, leave visible briefly, exit;
archive `vr_native_visual_shader_*.bin/.txt`, restore clean baseline and remove
observer before integrating a native pass. No gameplay workaround is requested.

### Shader observation completed — 2026-09-26

All ten original shader binaries and disassemblies were successfully archived
under `Builds/native-visual-shader-observation-20260926/captured` with the run
log. `Tools/audit_native_visual_shaders.py` verifies DXBC headers and exact
declared constant-buffer, texture-dimension and sampler-slot sets.

The shader-creation observer is removed from source and the game-root marker
is removed. The installed DLL is restored to the exact clean watch/laser
baseline, SHA256
`B000B03014C24B241ED0E4D92FAAEA170C3A8A989885856058E56A112E71BAD7`.
Captured files remain preserved; no new visual replay is deployed.

Native PS dependencies establish several integration requirements:

- Body `C60F5D5B4F618297`: base/bump/detail 2D materials at t0–t2,
  cube environment map at t3, inverse-view constants in CB1, surface CB5.
- `631AAC8352FD0AEE` and `AE44CA1E2081CDAE`: base texture at t0,
  cube environment at t1 and environment-color constants in CB2. The former
  also reads inverse-view constants in CB1.
- 84-index pass `62476B887061B62E`: base texture t0, projected-light t1,
  scene depth t2, screen/depth constants CB2, ambient CB3, dynamic-light
  position/color CB12. Reparenting geometry alone cannot establish correct
  lighting. The origin and space of this light must be traced before replay;
  neither freezing it nor borrowing an unrelated current light is justified.
- `AAC376CA15A8A7B4`: base texture only, without pixel-stage constants.

These are shader declarations/use, not proof that runtime routing or native
visual appearance is correct. The static 2D-only copy path does not cover
cube reflections, and scene-depth/light dependencies need explicit policies.

The user requires inspection and approval of any future Blender result before
it is included in an in-game test. No Blender work was performed for this
shader observation. A complete native appearance remains the quality target;
the rejected incomplete proxy is not an acceptable substitute.

### Remaining integration work

1. Explicit per-pass pipeline/resource acquisition, including all needed shader
   constants, exact geometry ranges, immutable material ownership, and a policy
   distinguishing static material textures from live scene inputs. Never retain
   mutable game buffers as a frozen asset.
2. Body/detail phase identification using proven current outputs and native
   pipeline evidence, not just a draw count or a cached capture-time RTV.
3. Explicit left/right eye camera constants and current targets, without
   generic twin-pass calls that consume the interrupted draw's software caches.
4. Atomic six-pass readiness and compatible animation snapshot; complete bone
   palette, no root-bone triangle filtering, private instance buffers only.
5. Headless render/pixel and binding-restoration tests for complete replay, then
   a bounded observation-only check of actual Metro resource/phase identities.
   Validate full geometry/materials before proposing an in-game visual test.

The user permits outside applications where useful. Existing capture data,
RenderDoc inspection, and Blender inspection/back-face repair are options.
Do not substitute an incomplete mesh or claim that this foundation already
implements seamless waist-to-active charger use.

## Output routing implementation — 2026-09-26

`NativeVisualRoutes.h` now validates and retains explicit two-eye routes for
body, transparent color, and normal-only output. This follows the archived
binding observation: the final detail writes body target 1, not transparent
color. It does not infer phase from target count alone.

Configuration validates device, format, extent, single sample, and individual
subresource identity. It supports separate eye textures and single-slice array
views, rejects overlapping eye outputs (including cross-eye color/body aliases),
and requires the sampled depth and read-only detail DSV to expose the same
subresource. Invalid replacement or a generation mismatch fails closed.
Descriptor queries and reference acquisition are configuration-only; matching
does no allocation, registry lookup, GPU readback, or resource creation.

`Tools/run_native_visual_replay_tests.ps1 -Hardware` passes 1,067 ownership,
142 synthetic rendering, and 260 routing checks on each of WARP and the local
hardware device. Routing tests use actual GPU clears and readback to verify
which eye/target changes, including both supported stereo layouts. These are
NOT native-material rendering, headset testing, or NVIDIA/AMD coverage.

The routing module is not connected to the game. Output identities alone do
not establish frame timing or phase completion. Integration still needs current
scene lighting/camera constants, material freshness, native pass acquisition
and ordering, and shader/SRV-dimension compatibility for sampled array depth.
StereoTwin already supplies individual slices and preserves DSV flags; reuse
those existing resources, but do not assume original Texture2D declarations
match a Texture2DArray SRV without testing the actual shader path. Do not enable
the old replay to bridge this gap.

No installed DLL or approved Blender geometry changed. Verified hashes remain
`B000B03014C24B241ED0E4D92FAAEA170C3A8A989885856058E56A112E71BAD7`
and `62E768285C4D67E71CA849F6787B653F4A576499224C359818EA843576D287F9`,
respectively. There is no new game candidate to test at this checkpoint.

## Stereo depth sampling verified offline — 2026-09-26

Extended `Tools/test_native_visual_pass.cpp` with depth-readback fixtures for
separate eye textures and one-slice views of a two-slice texture. Each eye is
cleared to a different R24 depth value (0.25 / 0.75), then sampled while that
same subresource is bound through a read-only-depth DSV. Both a synthetic
Texture2D shader and captured native PS `62476B887061B62E` read the correct
eye using the existing view layout. No shader modification, extra depth
resource, or copy is needed for this tested sampling contract.

The native shader fixture supplies controlled interpolants and CB2/3/12.
It verifies the shader's depth-fade alpha against
`saturate(2 * (1 / depth - 1))`: 1 and approximately 2/3. This is actual
captured pixel bytecode execution, not a reconstruction of that shader.
RGB lighting, live CB freshness, projection consistency in Metro, and headset
appearance are NOT established by this fixture.

Reproduce the native test with:

```powershell
./Tools/run_native_visual_replay_tests.ps1 -Hardware -NativeDepthShader Builds/native-visual-shader-observation-20260926/captured/vr_native_visual_shader_62476B887061B62E.bin
```

Results per backend: 1,067 ownership, 209 pixel/stereo/phase, 260 routing checks,
all passing on WARP and local hardware. Without the optional captured binary,
the portable suite runs 187 pixel checks and explicitly reports that only
synthetic depth was tested. Watch-reference and native-camera static guards
also pass; these are not substitutes for runtime acceptance.

Source tracing confirms a remaining light-identity hazard: `sPS12Snapshots`
stores the latest write to Metro's recycled cb_light; `Unmap` snapshots it
AFTER `PatchMappedDeferredLightCB`. Neither buffer identity nor a same-frame
timestamp proves which light those bytes represent, or that they remain in
the source coordinate space. Do not reparent those constants by the charger
transform or apply camera correction twice. The working laser logic and all
game hooks remain unchanged. Before integration, associate light inputs with
the relevant native pass and establish how those inputs stay valid while the
native charger is hidden.

Pre-experiment test/header copies are in
`Builds/native-depth-validation-20260926`. Approved Blender SHA256 remains
`62E768285C4D67E71CA849F6787B653F4A576499224C359818EA843576D287F9`;
installed clean DLL remains
`B000B03014C24B241ED0E4D92FAAEA170C3A8A989885856058E56A112E71BAD7`.
The release BUILD OUTPUT still has the old metadata-observer hash F755...;
it is not the installed DLL and must not be copied into the game as a candidate.

## Captured lighting provenance — 2026-09-26

Added read-only `Tools/audit_native_visual_lighting.py` and three parser tests
(`Tools/test_native_visual_lighting_audit.py`). Audited the existing complete
`FrameAnalysis-NativeCharger-20260926-021412-300` frame rather than introducing
another instrumented game build.

New evidence from actual constant-buffer dumps:

- Transparent target setup begins at draw 215; charger glow is draw 239.
  All 25 recorded draws 215 through 239 have identical PS b12 dump contents.
  The used dynamic-light color row is exactly zero. Ambient at b3 row 4 is
  `(0.0784313753, 0.105882362, 0.129411772, 1)`.
- The candidate b12 resource has its last recorded Unmap at draw 215, not at
  the charger draw. Its link to b12 comes from a unique metadata-hash match;
  initial PS constant-buffer binding is absent from the log. The byte-for-byte
  equality across the 25 dumps is stronger evidence than that inferred link.
- Native shader disassembly shows dynamic RGB multiplied by b12 row 1, then
  ambient added. With this captured zero-color input, finite dynamic-light
  calculations contribute no RGB. This does NOT authorize forcing zero for
  other frames, omitting the native pass, or freezing ambient from this save.
- Body draw 14 t3 and reflection draws 237/238/240 t1 bind the same resource.
  The ordinary hand draw 13 explicitly binds that same resource at t3 before
  the charger body. This is a possible refresh source to investigate while the
  charger is hidden, not proof of availability in every arm/sleeve/load state.
  The audit distinguishes explicit binds from sticky unused bindings; 174
  other draws retaining it are NOT 174 proven shader consumers.

The earlier 00:57 and 01:03 frame directories do not contain the complete
geometry/capture set required by this audit, so they do not supply a second
independent validation. No runtime classifier or light substitution was enabled.
Next live evidence must establish phase inputs while the charger is holstered,
and whether the hand/environment source remains valid across native activation
and scene changes. A single visible-charger frame cannot answer those questions.

No approved model, game source hook, shared watch/laser path or installed DLL
was changed by this audit. The last verified installed baseline is preserved.

## API references

- [Microsoft: SwapDeviceContextState](https://learn.microsoft.com/en-us/windows/win32/api/d3d11_1/nf-d3d11_1-id3d11devicecontext1-swapdevicecontextstate)
- [Microsoft: CreateDeviceContextState](https://learn.microsoft.com/en-us/windows/win32/api/d3d11_1/nf-d3d11_1-id3d11device1-createdevicecontextstate)
- [Microsoft: CreateGeometryShaderWithStreamOutput](https://learn.microsoft.com/en-us/windows/win32/api/d3d11/nf-d3d11-id3d11device-creategeometryshaderwithstreamoutput)

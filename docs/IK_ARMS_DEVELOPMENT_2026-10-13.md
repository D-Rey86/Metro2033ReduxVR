# IK arms development

Work is active on `codex/ik-arms`, from user-accepted hand commits
6c94a90/d64746b and acceptance checkpoint 09afb9f. Dustin authorized unattended
computer, game and private SteamVR use until his participation is required.
Do not stop solely for optional hardware data. No publication is authorized.

## Measured neutral reference and shared torso bridge

Private c57 replaces the bind T-pose bend reference with measured native c54
frame12147. Both parts have matching parents/shared channels; upper/lower lengths
agree with the audited rig. The source palm relative to the recovered lower
frame is measured from that same paired hand palette, rather than borrowed from
the bind wrist. Fifteen independently rotated/translated native chains recover
their original channels and shared cuff targets; 135 independent Rodrigues cases
pass 23,912 checks against this reference, including wrap and invalid-history gates.
Candidate DLL `37D82227D8C1DAA6558E5F5E2A79A355355F17FEA1B633767D125020F32CE056`.
The private replay recorded786 consistent completed states during the sweep and
16 both-eye images. Inspected neutral/roll images show downward elbow bend and
connected cuffs/watch. The fixture holds the HandModel origin; its anatomical
wrist offset rotates with it. Recorded position/upper variation also includes
expired/default stimulus transitions; it is not a fixed anatomical-wrist test.
These results still use asymmetric diagnostic shoulders, not a physical torso fit.
`restoration-geometry04.json` verifies all49 protected paths after graceful exit
and exact owned-runtime shutdown; only accepted c50 DLL/PDB required restoration.

Offline exact normal sleeve topology has no cross-side vertices/triangles:
right indices0..3287 and left3288..6575. The private side-range receipt preserves
mesh/stream hashes. Independent per-side rendering remains unqualified.

`GetEquipmentBodyVisualTransform` includes the saved charger's placement and
cannot anchor shoulders directly. `HandArmBodyFrame.h` and the new unused cached
`GetArmBodyFrameHeadRelative` adapter expose the existing inferred torso heading
independently of item layouts. No new orientation owner, device polling or searches
are added. 5,344 pure checks cover independently projected points, head yaw/pitch/
roll, torso yaw, different origins, world scale and atomic invalid-frame rejection.
The adapter compiles in full DX11 c58 and has a bounded private runtime check:
781/781 recorded same-frame states complete; body-local shoulders stay fixed,
the body-to-view shoulder residual is1.0876e-8, and the head-body frame is rigid.
The experiment symmetrizes the audited bind half-width (.1849787357) and infers
centre height/depth by converting the measured native shoulder midpoint through
the actual view/body chart at the first valid frame. This produced Y=-.14407076,
Z=-.022907915 on the private fixture; it is an inferred default, not wearer anatomy.
Sixteen both-eye images show connected cuffs/watch with this common torso frame.
195 recenter samples stay complete as generation0->1 and body epoch4374->4375;
the adapter clears twist before solving the changed epoch, but no transient
invalid-history interval was sampled. Stationary null-HMD tests do not qualify
physical head motion, shoulder comfort or performance.
Candidate c58 DLL `CB7148686A5B9D00A797A4F84D89550EBAC22134D0E9D55ACA01A309E1042109`.
`restoration-geometry05.json` verifies49 protected paths after graceful private
exit and exact owned-runtime shutdown; only DLL/PDB restored to accepted c50.
All3 audited HUD skeletons have a neck root but no head/camera bone; they do not
measure an eye-to-neck offset. Physical shoulder positions remain inferred unless
calibrated. Continue independent implementation; no human currently needed.

The next pure reach helper uses the audited clavicle segment to move the shoulder
only when the two-link arm is outside its reach annulus. It preserves clavicle
length and selects the nearest feasible shoulder; the tracked wrist never moves.
2,000 independent sphere-circle comparisons exposed387 strict two-link clamps
from roundoff <=4.4409e-16 at the exact reach boundary. A coordinate-scaled IEEE
precision inset resolves that coupled boundary without a pose calibration or
limb stretch. 38,250 checks cover coupled non-clamping solves, nearest shoulders,
minimum reach, unreachable targets and atomic invalid input. Runtime/per-side
skin integration remains pending; do not infer visible reach acceptance.

## Forearm pronation and tracking recovery checkpoint

Private c56 (DLL `0B93123B4A835D06A7EC5D1A5A77815AB1D94D4CC3CDECAB2E817CD5A80BE270`)
projects wrist residual onto the solved lower-arm axis, unwraps per-side angles,
and distributes twist by measured joint distance along that segment. This is an
explicit linear policy, not a claim about native animation coefficients. Shared
cuff targets preserve upper targets and leave palm/finger rows unchanged.
54 independent Rodrigues controls pass 9,575 checks including ambiguous
half-turn handling, invalid history, pivots and atomic rejection.
Sixteen both-eye rotation images remain private; inspected cuffs stay connected.
`geometry03-touch-lifecycle01.json` contains 1,079 consistent completed states;
its sampled angles do not establish temporal coverage of every image stage.
`geometry03-recenter01.json` records generation 0 -> 1, history clearing and
recovery (196 samples, 59 invalid histories, 137 completed targets).

The old simulator rejected tracking commands before changing tracking; that
attempt does not count as tracking qualification. A new private Touch driver
adds independently leased validity (<=1 second, automatically restores valid),
without changing pose/input leases or device connectivity. Policy tests pass,
and the SDK observes valid/invalid/valid for each connected controller.
`geometry03-tracking04-analysis.json` records 392 consistent game states, 307
completed targets, two invalid intervals with history cleared, recovery after
each, and both cuff counters advancing. The SDK fixture derives neutral palm
poses from the actual HandModel component; it never guesses controller offsets.

Both c56 sessions exited gracefully. Exact owned runtimes stopped; markers were
archived. `restoration-geometry03.json` and `restoration-tracking04.json` verify
all 49 fresh protected paths; only DLL/PDB needed restoration to accepted c50.
Temporary rendering source remains private and the original source is restored.
No normal game/runtime settings or saves were changed. These tests qualify the
fixed-reference normal empty-hand fixture, not natural shoulders, armed arms,
other rigs, scaling, physical comfort, performance, or all-controller support.
Independent work continues with torso/shoulder and elbow placement; no human
participation is currently needed.

## Verified baseline and experiment boundary

Accepted hand candidate: c50-controller-palm-menu-axes-02, DLL
`8914DA8B0967A321F629B80C9C2FF6A3F82A05B65AD1C63E2D99108B073D73DF`.
Fresh 49-path baseline and source archive at 09afb9f are preserved under
`H:/MetroVR-private-work/ik-arms-20261013`. This captures current saves/settings
after Dustin's acceptance, rather than restoring older pre-test files.

The previously developed `HandArmIK.h` is geometry only. It does not bind the
native sleeves or provide shoulder/torso placement. Neither new foundation below
is currently wired into production rendering. Accepted hands and guns stay intact.
Temporary diagnostic source is private on H: and removed byte-exact after builds.

Playbook routes read: HAND-021, coherent-arm-pivots/hinge-versus-twist, and the
torso endpoint-is-not-the-mesh/shoulder/efficient-IK sections. Endpoint agreement
alone does not qualify weighted sleeve deformation. No Ghidra/RenderDoc/CE tools
are exposed in this session; existing bounded offline and CPU draw observers are
the available fallback, not evidence that a native evaluator does not exist.

## Native evaluator leads and actual draw contract

Bounded flow from the real 0x24bd30 prologue resolves 2,709 bytes, 27 calls and
all direct reachable branches (native-attach-flow01). The earlier unwind region
at 0x24bd3c is a fragment. The loc_ik_attach branch resolves an attachment name
through skeleton tables, retrieves a bone transform, composes a parent and returns
a transform. It is not a proven tracked-target setter. ik_chains/ik_locks_ex
remain loader/evaluator leads; no guessed native function has been called.

Private c51 palette observer DLL
`BD35AFADE6C4F154F7A6BC376A88F77F586D6133A821BF1A9B12ADC16CC8794E`
records a maximum of 256 rows at actual admitted arm/hand draws. The hidden sleeve
requests the existing Unmap CPU palette copy; no new GPU readback, render resource,
input, instance or bone write is performed by this observer.

Live Dead City `arm-draw-touch5101.bin` contains 128 paired frames 16018..16145,
6576-index native sleeves and 12132-index hands. Raw palettes are current and
3,856 bytes; both native instance parents and all four shared forearm bones agree
exactly. Reconstructed child translations differ from the audited asset by at
most 9.20e-7 native units; direct segment lengths also match within 2e-6.
VS 79BA9F1ECFAF0CA1 is shared; sleeves PS BC31139F95CF5B4C and hands
PS 32B3ADE9DE302235 distinguish the captured parts. This is stronger than an
index-count-only identification, but not a complete owner proof for all scenes.

The normal rig has upper/lower lengths approximately .34107/.27870 native units.
Four weighted twist channels per side carry the sleeves; two also carry the cuffs
in the hand mesh with different compact palette rows. Native twist midpoint
rotations differ from their root; uniform rigid rotation is insufficient.
Live gun animation places left/right shoulders asymmetrically. Copying those
positions as a permanent VR torso calibration would inherit weapon animation.
Shoulder ownership and neutral head/neck placement still require qualification.

c51 exited gracefully through Pause/Quit. Its exact owned null-HMD runtime was
stopped. Marker was archived; restoration-probe01.json verifies all fresh 49
paths and restores the accepted c50-02 binaries. Only DLL/PDB required restoration.

## Measured rig export and skinning foundation

`Tools/prepare_native_arm_rig.py` exports measured bind/inverse-bind frames,
segment lengths, hinge-relative twist positions and each part's compact palette
rows. It rejects malformed/non-rigid/cyclic binds and ambiguous row identities;
generated game-derived output stays private. It supplies no guessed twist weights
or shoulder calibration. The focused synthetic decoder controls pass.

`HandArmSkinning.h` applies supplied joint targets as
`skin = targetGlobal * inverseBindGlobal`. It stages at most 16 channels before
changing any row, rejects invalid/duplicate/out-of-bounds channels, and preserves
unselected palette bytes. There is no allocation, input enumeration, graphics
resource, physics query or global search. A future paired sleeve/hand consumer
must supply one shared joint target through each part's measured row mapping.

The focused C++ test passes 130 boundary controls, or 87,433 checks including
90 independent NumPy cases from actual native palettes/binds across both parts.
These tests do not prove runtime skin appearance or an IK integration. New solver
and exporter tools are saved independently of runtime integration.

## Active sleeve isolation experiment

c52-ik-arm-weight-isolation-01 is a private diagnostic, DLL
`4230FEE322A013F420B3FE5EFE3DA7E314E288EB9DC508C98BE585B46388A54A`,
PDB `6CF63ECD26D50694C56D1B777F32417E8E6430B79E996B3AF47A68F7BB279287`.
It reveals only the observed normal sleeve shader/count/layout path, retaining
native instances and skin. Stages 1..8 perturb one measured weighted joint by
.6 radians around its live longitudinal axis/pivot. This is a discriminating
variable, not an anatomical correction or release candidate. It reuses the
existing private left-hand palette buffer with exact-size validation and restores
the original b8 binding after both eyes. Native hand/gun placement is unchanged.

Private control: H:/MetroVR-private-work/ik-arms-20261013/isolation-control.txt,
unsigned stage 0..8; other values disable the experiment. It requires the
arm-probe-PID marker to enable CPU capture for the hidden sleeve. Polling and
all diagnostics are private only and must not enter production.
The private Metro PID38988 exited gracefully and its exact owned Touch runtime
was stopped. launch-isolation01.json and owned-isolation01-runtime.json identify
that completed session. All eight stages and unchanged
native control were acknowledged by a read-only stage observer, and both-eye
captures were recorded (isolation01-capture-receipt.json). Actual VR images show
native sleeves and localized deformation of the expected weighted regions;
the right upper-arm contribution is partly outside the FOV. This is weighted
channel evidence, not a complete mesh/IK/shoulder acceptance. The deliberately
unchanged native sleeve placement does not join the controller-anchored hands.

Native app-window images and the OpenVR mirror showed different scenes during
startup. Repeated Main-window observations were not authoritative for the current
VR load; the mirror eventually reached Dead City and its gameplay continuation.
No protected save changed. Do not call the earlier intro observation a started
new game. isolation-surface-note01.json preserves this observer discrepancy.
All 18 audited rigs were exported offline. Extra direct weighted arm rows are
reported separately: a future adapter must address them or reject that family;
the twist-only normal adapter cannot qualify cinematic/clothing rigs by count.
The marker was archived, and restoration-isolation01.json verifies all 49 fresh
user paths. Only DLL/PDB required restoration; accepted c50-02 is installed again.
No game/private runtime remains. Continue the authorized IK work; no human input
is currently required. The next private experiment is controller-wrist targeting
with measured segment lengths and explicit native shoulder inputs, before the
separate body/torso anchor policy. It is not yet compiled or integrated.

## Remaining implementation gates

c53-ik-wrist-target-observer-01 completed a read-only actual-draw comparison.
DLL `EE40F05D80FDE5F453D0FE1994DD5A9581082B7D286609E0FACD763ADEE6AA46`,
PDB `CF372A5D3BC07B49B21155FE62733609D36DFFA37AF02FDC37B49E0669E1CCE9`.
256 samples (128 per side), frames 23595..25500, had same-frame uploaded palettes,
empty native primary and no recent weapon body. The simplified target
`HeadParent(HandModel, BindFromGrip) * bindPalm`, composed into the submitted
view chart, matches actual `submittedParent * posedPalmSkin * bindPalm`.
Maximum position residual: left 1.693e-7, right 1.335e-7 native units; maximum
rotation coefficient residual: left 2.385e-7, right 1.193e-7. Seven distinct hand-model rotations were recorded: neutral plus +/-0.6 radians
yaw, pitch and roll, each with 15..20 left-side samples. Matrix inspection confirms
all requested orientations. G frame numbers and compositor mirror frame numbers
are different counters; comparing their numeric values had incorrectly suggested
the buffer filled before the sweep. This covers the private orientation sweep,
not physical controller/torso acceptance.
`arm-target-touch5301-analysis.json` and both target/native binary receipts live
under the private IK root. The session PID3040 exited gracefully; its owned
runtime stopped, marker archived, and restoration-target01.json verifies all
49 user paths. Only DLL/PDB needed restoration. Accepted c50-02 is installed.

c54-ik-arm-geometry-01 is now being built privately. Its normal-only adapter
uses explicit live native shoulders/poles, measured segment lengths and the
c53-proven wrist target. It computes one common view-space target per weighted
joint, rebased separately through native sleeve and accepted hand instances.
Only eight sleeve/four cuff rows are modified; palms/fingers remain unchanged.
Unreachable targets reject the entire arm experiment, preserving hands. This is
swing geometry only, with no natural torso/pronation/release acceptance.
Exact normal mesh FNV controls were derived from audited asset streams; the
private draw uses the existing bounded geometry verifier. Public integration
must cache stable identities without per-frame string keys/readback.
Nineteen actual native-pose controls pass native target/skin reconstruction,
shared cuff rebasing through a different parent, exact unselected bytes and
atomic unreachable rejection. Runtime/pixels remain to be measured.

c54 runtime disproved the live-sleeve-before-hand acquisition assumption.
DLL `674A82FB0B6F8265EACDF02790A3145471EA90F0B72A9993C9176DFE6C174548`,
PDB `2BB4843814C1144642E36F9E70C5872EABA5F02D6D457D3012787DD96E6175F2`.
The 128 paired same-frame source records show kind1 hands BEFORE kind0 sleeves,
sharing one b8 buffer which receives different compact palettes. Sleeve solves
run, but both cuff apply counters remain zero: the same-frame gate rejects a
solve that does not exist until after the hand draw. Do not relax this gate or
silently substitute previous-frame joints. Native viewer-visible sleeve checks
are therefore not proof of coherent paired IK. This private hypothesis is being
restored immediately before another experiment.
Next isolate geometry from live palette acquisition: a prepared measured bind
rig and explicit measured diagnostic shoulder/pole inputs can produce one
independent same-frame target before either draw. Natural body-frame anchoring,
pronation and authored-scene policy remain separate qualification gates. Never
promote static native gun-animation shoulders as universal VR torso defaults.

c54 is restored: PID37164 exited gracefully, exact owned private runtime stopped,
marker archived. restoration-geometry01.json verifies all49 fresh user paths;
only DLL/PDB restored to accepted c50-02. Diagnostic source is byte-exact removed.
c55-ik-arm-fixed-geometry-01 is building a private reference-rig geometry test.
An independently prepared bind rig plus explicit measured diagnostic shoulders
creates the shared pose before either draw. geometry02-anchor-evidence.json
identifies the exact c54 source frame and observed shoulder positions. These
fixed view-space anchors are diagnostic inputs, not VR torso defaults. The
reference/pivot tests now also translate both shoulders and endpoints independently
of the source pose and check the resulting complete targets. All19 native cases
pass, including shared cuff rebasing and atomic unreachable rejection.
geometry02-control.txt value1 enables; other values disable within250ms. Unlike
the latched CPU-probe marker, this control actually disables the geometry adapter.
Runtime appearance and natural body/pronation policies remain unqualified.

c55 private geometry now passes the limited connection gate. DLL
`964D41E1C2192E63BAAB2A92890E8D1CC3EB59AF4E3734EC4604549C02BC9821`,
PDB `059B86E87BE9B00E2F69D31787CB6F3B075A162B2553082473CFC07F345CD023`.
Both cuff counters apply in normal empty-hand gameplay (right twice because of
the native split). Sixteen both-eye images cover neutral and +/-0.6 yaw/pitch/roll
at an explicitly reachable private palm fixture, plus raised/forward poses.
Images show sleeves meeting both hands; the accepted watch remains on the wrist.
No pronation distribution is applied yet, so some wrist rotations look stiff.
Private hand-client14 derives raw driver pose from the live HandModel component;
it uses the same exact Null HMD/device guards and <=1000ms leases as client13.
Only stimulus positions changed to palm +/-.15,-.12,-.5 for this geometry test.
396 consistent completed same-frame targets were recorded AFTER the sweep,
not as a complete temporal/orientation sample. geometry02-checkpoint.json records
that scope; no body-fit, release, AMD/NVIDIA or performance acceptance follows.
geometry02-control was set to0 before graceful private-session cleanup.
Next qualify forearm pronation from the wrist residual about the solved lower
axis, explicit distance-based weighting, and per-side continuity/reset policy.
Keep the verified swing/reference/palms and all protected baseline paths intact.

Dustin requested a reminder after completed/accepted IK to improve the guns'
controller position and rotation. The accepted c50 hands did not migrate guns.
Thread heartbeat `gun-alignment-after-ik` is quiet until that completion and
reminds once, then pauses. Gun migration is not part of the current IK experiment.

The next pure bridge, `HandArmRetarget.h`, aligns both anatomical segment frames
from one completed native pose to supplied IK endpoints, moving each pivot and
endpoint together. It preserves segment lengths and rejects clamped tracking
targets rather than moving the accepted hands. Twist extraction explicitly rejects
the ambiguous perpendicular half-turn; unwrapping is supplied separately for a
future per-side cache. 70,046 checks include 2,000 independently forward-built
translated/rotated chains. This bridge is not yet runtime-integrated.

Additional STATIC bone getter flow: 0xA7010 retrieves a cached 48-byte transform
from a 144-byte bone record at receiver+50 when the index is below count byte+89;
other ranges go through evaluation/resource data. 0xA6C20 confirms that cache
consumer. The skeleton accessor 0x6ACE30 reads receiver+100 and tail-dispatches
through virtual slot18. That concrete receiver/interface/target is unresolved;
none has been called. Static cache vocabulary does not establish its runtime
owner, freshness, shoulder datum or a safe native IK target API.

Primary prior art checked directly:
[MGS5VR arm IK](https://github.com/nikamigaming-create/MGS5VR/blob/a51c4b9660f18addc71f06208fcd357d5ad58b15/src/arm_ik.cpp).
Its rig-specific corrective coefficients and shoulder offsets were not copied.

1. Qualify live weighted swing/twist channels and actual mesh identity. Keep
   shared cuff/sleeve targets coherent and palms/fingers/controller contacts fixed.
2. Establish a body-frame shoulder model using measured native rig dimensions,
   explicit inference/calibration, recenter/tracking resets and reach policy.
   Reuse existing pose/body snapshots; do not add another device poll/body-yaw owner.
3. Connect a bounded per-side, once-per-frame solve to the exact normal renderer;
   preserve gamepad, equipment, authored scenes, unsupported rigs and tracking loss.
4. Private replay/visual regression checks, then a physical arm comfort check.
   Extend clothing/prologue/late rigs only from their own audited contracts.
5. Arm-mounted equipment and world collision are later work. No performance,
   all-controller or AMD/NVIDIA acceptance is inferred from pure or null-HMD tests.

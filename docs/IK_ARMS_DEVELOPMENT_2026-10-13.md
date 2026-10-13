# IK arms development

Work is active on `codex/ik-arms`, from user-accepted hand commits
6c94a90/d64746b and acceptance checkpoint 09afb9f. Dustin authorized unattended
computer, game and private SteamVR use until his participation is required.
Do not stop solely for optional hardware data. No publication is authorized.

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

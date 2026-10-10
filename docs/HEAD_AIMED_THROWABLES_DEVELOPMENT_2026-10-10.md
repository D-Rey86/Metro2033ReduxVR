# Head-aimed body throwables

Dustin authorized this simpler direction after preserving the physical throwing
investigation at commit `3e05ef4`, branch
`codex/physical-throwables-checkpoint-20261010`. Work continues on
`codex/head-aimed-body-throwables`. The previous pause is revoked by the October 10
instruction to start this direction while Dustin is away; private game/runtime
control is explicitly authorized.

First milestone: grab the representative knife or regular grenade from its
approved calibrated mount with either available hand, show it in a measured hand
grip, animate fingers with existing controller pressure, reserve its display count
and return it without consuming native inventory. Validate that interaction in
game before working on release.

Second milestone: deliberately arm a grenade with a fresh trigger press and throw
on grip release toward the head's aim using native throwing strength. Hand swings
provide the gesture, not a newly tuned direction or strength estimator. Preserve
native inventory, projectile physics, damage, fuse and recovery behavior. Grip
release is the deciding action; do not auto-throw on an arbitrary swing threshold.

Reuse existing controller snapshots, equipment arbitration, measured hand
publications, body mounts, cached native item meshes and the opaque equipment
render pass. No extra camera, physics query, device enumeration or per-frame
allocation/logging. Other equipment keeps acquisition priority. Native physical
motion/history/spin code remains available for a future optional mode.

Regular and knife holding geometry/profile measurements are retained privately.
Sticky/incendiary holding and native release qualification remain subsequent work.
Static geometry and simulated runtime checks do not establish headset comfort.

Pickup candidate01 compiled with native dispatch disabled. 37 focused checks pass;
measured package fits native mesh transforms to retained holding geometry with
maximum error7.78e-16 and eight normal/alternate hand profiles. Shader resources,
body calibration and hand publications reused; stock read cache shared once per
frame under SRW protection. Existing equipment retains priority; supported
pickup0/1 only. Release currently returns/cancels the visual reservation without
native consumption. DLL4D311B9384BC854C99605C0C5DAAA67C49B97C9D26764F7D5B1BB9C49A83C718,
PDB1EEFFC7AF86D1C5C0718F5E1069E663D603146AAE5CF54186CE9D7A3DD256D41.
Owned private Metro20232/runtime launcher25428/server17668/compositor35600/monitor14756.
Baseline44protectedfiles baseline-grab01/receipt.json, including8newprofile paths.
Fresh read-only observer and exact candidate01 maps in head-aimed-throwables build
folder. No user-testable acceptance claim.

Private left regular pickup/lift/return succeeds (left-regular-pickup01.jsonl).
Stock remains [3,2,0,4], native dispatcher remains uninstalled, holding transitions
from free to hand0/item1 and back to free; held render follows controller.
Hand-only control omits only the prop and retains the sharp close-up cuts.
Its actual CPU finger/palm rows are byte-identical to offline regular-left
pressure208/20. Candidate was restored: all44 protected paths match baseline,
trial profiles preserved in the candidate's rejected-live-hand-assets directory.
Baseline C33 comparison at identical controller(-.18,-.12,-.3), full pressure,
shows the same cut wrist/finger geometry. Moving only controller Z to-.6 yields
an intact free hand. This is existing near-camera clipping, not evidence of a
new held-profile deformation. Compare candidate at the same farther position
before accepting its visual. No production transform/profile correction made.

Second private launch Metro2664 on the same owned private runtime, baseline-grab02.
Both regular grenade and knife acquire and follow each hand (grab02-*-held.png).
Actual right trace confirms free/knife/free/grenade/free, stock[3,2,0,4] unchanged,
nativeInstalled0 throughout. Left proof spans both acquisitions and knife return;
left regular return also proven by first launch. Partial pressure.45 keeps held
ownership and changes the actual right finger palette (right-pressure01.jsonl:
curls1 to.45, finger-matrix max delta.8069509); left partial images show loosened
fingers. Sharp cuts disappear at farther controller placement as in baseline.
This qualifies normal-skeleton private grab/hold/return for knife/regular in both
hands. It does not qualify HMD comfort, alternate skeletons, sticky/incendiary,
native throwing, or performance comparison. All body calibration defaults retained.

Pickup milestone committed25876e8. Head-aim candidate01 builds successfully:
DLL00372F4745488C088BDDF696E9A448DC6635CE5EED7477A9318AAA758B865D5B,
PDB134D9E36DA7C1435E8D7F0AA2165D0F89D6D3B024283253078B4981B54D790BF.
223 native boundary checks and12903 space/publication checks pass; these include
the unchanged physical mode and owned-only native aim outputs. No live acceptance
yet. Native player vtable470 resolves2774A0; bounded actual outputs confirm
position, forward and right vectors. Their axes match the completed eye view.
The new mode installs four transaction/aim hooks, omits pose, velocity, sweep and
angular overrides and lets Metro preserve its original throwing behavior.
It freezes only head axes at grip release; hand swings provide the gesture without
estimating speed/strength. Native position remains unchanged. Fresh trigger arms
grenades, trigger synthesis is suppressed while that hand owns the throwable.
Native receipts release reservation once; no manual stock writes/refunds.
Head axes reuse the already-computed inverse view inside the same HandFrame
publication. HandFrame now272 bytes, worldFromHeadRotation232; request ABI144
unchanged. Exact candidate01 maps/types in symbols-head01/types-head01.
Verified private pickup baseline saved on H before further experiments:
before-head-provider01/receipt.json (44paths). Compiler artifacts stay on H;
50ignored capture/baseline files losslessly compressed, C free17.67GiB.

Head candidate01 live private Metro34256, before-head-release01/receipt.json on H.
Four native hooks installed, headOnly1. Right knife put-back and unarmed regular
release return to free with stock[3,2,0,4] unchanged and no launch calls.
Right armed regular request1 consumes2->1 and launches once. Left armed regular
request2 consumes1->0; left/right knife requests3/4 consume3->2->1. Every native
launch returns1, receipt flags consumed1/launched1, phase returns0, hand becomes
free. Original native setter753350 called directly from263FD2; regular speed31
and knife speed70 (native units), with original small direction spread around
frozen head forward. No velocity/angular/pose/sweep override is installed in this
mode. Native object position stays at original provider camera; this is standard
head-aimed game throwing, not the preserved physical hand-origin mode.
Left trigger arming did not open the equipment wheel; both grip-release paths
recover. Evidence head01-return-proof, head01-right-grenade-release,
head01-left-grenade-knives JSONL and held/released mirrors. Controller replay and
normal skeleton only: no HMD comfort or alternate-skeleton acceptance claim.

Native cancellation fixture request5 changes only the already-measured deferred
helper's launch argument1->0 (caller2FCE72, pendingC9==1). It retains original
returnStock1/lifetime3000. Native consumes the last knife, returns without launch,
adapter finished1/attempted0/launched0, phase3->0 and hand returns to free. No
manual refund or post-return actor dereference. This qualifies no-launch recovery
in this normal private scene; actual scene teardown remains a distinct test.

All-grenade candidate02 extends pickup/held rendering to sticky/incendiary using
the existing grenade finger profiles. Real authored-origin alignment is measured
from shared packed mesh positions: sticky[178,0,4] and fire[0,0,4] native vertex
units. Correspondence counts507/648 and396/688; remaining geometry is checked
directly, not assumed identical. Complete native prop/hand triangle SAT over
168 pressure/hand/normal-alternate samples has ZERO intersections. Existing
knife/regular reference transforms and pickup bounds are byte-identical to f0eb80a.
81 focused grab/profile-map checks pass; full candidate02 build succeeds.
DLL398057CEEFB2AD09E9E0C3D533E9D968AC1E8DD2313C3FF094E937BA3F8743ED,
PDBC09B61A2AB4B3871E924BAAE383667AED6F077E6BB0DE6B9F87D1B3175AD7793.
No variant runtime acceptance yet. Maps symbols-all02/types-all02. Native request
and hand ABIs unchanged from head01. Eight existing rig files reused; no new
camera/RT/physics query/device enumeration or per-frame allocation/logging.

Candidate02 runtime correctly acquires fire item3 with both hands, keeps stock4,
and returns without launch. Held poses return valid, profiles15/15, but prop is
invisible. Both held mirrors confirm missing mesh. FAILED visual admission;
owned Metro39724 stopped, f0eb80a head01 DLL/PDB restored, ALL44 paths match
before-head-all02 baseline. Root cause: BodyThrowableRender still admitted
heldThrowableItem<2 from the first milestone. Replaced with actual holders array
size4; remaining drawing already selects each cached mesh/texture by actual item.
No grip transform adjustment. Candidate03 is rebuilding; do not deploy02 again.

Candidate03 contains the held-render admission fix and is archived without runtime
qualification. Measured all02 body snapshot shows sticky/fire hand-contact volumes
both overlap at either mesh centre, for both hands. Mount-origin distances at the
sticky centre are sticky .087649m versus fire .064035m: old ranking selects fire.
BodyThrowableGrab now ranks squared distance to the actual PickupBounds centre.
Geometry, hand volumes, equipment priority and stock eligibility are unchanged.
89 focused checks pass; full candidate04 build passes with unchanged272-byte frame.
DLL79ECCA7185F2FBC7E442C7A5E08CBBD23737721CB2EB8EF2EE1EA35D31D95BAF,
PDBB1078C78ED573E4CC8004D8986534394E42502E5FC0A8137B4E69618898ED2A3.
Owned private Metro31552 launched under before-head-all04/receipt.json (44 paths).
Variant runtime verification is in progress; no acceptance claim yet.

Candidate04 private game proves held fire/sticky meshes visible in BOTH hands.
Fire return tests keep stock4 and generate zero launches. Fire armed releases
requests1/2 consume4->3->2, native returns1 both; sticky fixture grants2 temporary
process-local units, requests3/4 consume2->1->0 with correct item2 despite adjacent
positive fire stock. All native receipts consume1/launch1/phase3->0/free hand.
Native velocities remain31 from original263FD2, directed around frozenhead forward.
Evidence all04-fire-return01/fire-release01/sticky-release01 JSONL and held mirrors.
The nearby explosions kill the private player after both sticky launches. Fixture
cleanup detects equipment/interface identity changed and correctly refuses a stale
write (fixtureRestoreError), rather than claiming restoration. All granted units
were already consumed; fresh observer proves stock[3,2,0,2], no pending/held state.
Reloading checkpoint to qualify recovery; protected saves will be restored before
ending private tests. No fixture is part of production code.

Recovery qualification: private death/checkpoint reload changes epoch3167->3169
and restores stock[3,2,0,4]; free hands reacquire knife/regular and knife releases.
Actual VR menu L3+R3 while holding knife cancels reservation, item disappears,
stock unchanged, no native launch; closing menu recovers body epoch3406 and
requires a fresh grip. all04-menu-cancel03 proves this with an actual menu mirror.
Earlier Escape/right-application-menu attempts did NOT open pause (keyboard poll
and application-menu is crouch); those traces are not cancellation proof.

Tracking invalidation could not be replayed: this private driver has no tracking
command. The unsupported test request aborts, then its input lease expires and
normally releases knife. This is a harness limitation, NOT proof of tracking-loss
recovery; decision-core invalid-hand coverage exists, actual device loss remains
for headset testing. Initial yaw test used degrees but protocol uses radians and
rejected it; no production change followed either invalid test. Correct 1.5707963
radian controller yaw test succeeds using left fire item3, request10, one native
consumption, return1, direction dot frozen head .999968387. Controller rotation
does not steer the simplified native release. Head rotation math is separately
covered by12903 coordinate tests.

Performance source audit: pickup SAT/centre rank only on fresh acquisition or
held release; idle hands do no item transforms/SAT. Profile loading is cached,
stock read once per frame, existing rendered hand contacts/head axes and opaque
pass are reused. No added camera/render texture/physics query/global object scan,
input-device enumeration, dynamic allocations or formatted per-frame diagnostics.
Idle receipt poll uses a cheap try-lock; no measured headset frame-time claim.
Owned Metro31552 closed after verification; protected-file restoration and final
candidate installation are pending. Eight hand rigs remain unchanged.

Final installation: all44 baseline paths restored first (zero mismatches), then
candidate04 DLL/PDB installed. Final expected44 paths match (candidate DLL/PDB,
original saves/settings/calibration and eight unchanged rigs). Receipts
all04-restored-receipt.json/all04-final-installed-receipt.json. Owned private
Metro31552 and SteamVR17668/35600/14756 stopped; no normal runtime started.
All46 build-source hashes still match candidate04. Source audit and diff checks
pass. User-facing controls/limits: HEAD_AIMED_THROWABLES_TESTING_2026-10-10.md.
Next dependency is real headset/controller acceptance, including tracking loss,
release feel and held positions; alternate skeleton live acceptance remains.

Dustin accepted the overall head-aimed throwing feel but reports syringe priority
at knife pouch and absent throwable sizing wireframes. Measured/source fixes and
installed candidate02 qualifications are in KNIFE_PICKUP_CALIBRATION_FIX_2026-10-10.md.
Native launch remains unchanged; real-controller acceptance of this fix is pending.

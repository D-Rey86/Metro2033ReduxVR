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

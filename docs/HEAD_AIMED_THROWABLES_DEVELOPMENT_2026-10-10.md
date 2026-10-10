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

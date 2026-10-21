# Grenade and throwing knife VR implementation plan

The intended interaction is to reach for an item on the body, squeeze grip to
take it, move the hand naturally, and release grip to let it fly. Throw direction
and strength should follow the releasing hand. A grenade adds a deliberate
arming action. Metro should continue to own inventory, projectile physics,
collisions, damage, fuse behavior and recoverable items.

This is a design and investigation plan. C28 syringe placement is now user
accepted. Holstering, shared body pickup, fixed hand grips and gradual fingers
provide useful foundations; physical grenade/knife release remains new work.

## Proposed player interaction

| Action | Throwing knife | Grenade |
| --- | --- | --- |
| Find an item | Reach to its belt holder; a short haptic cue identifies an available pickup | Same, with a distinct holder |
| Pick up | Press and hold that hand's grip; knife seats in a measured handle grip | Press and hold grip; grenade seats in the palm |
| Prepare | Ready to throw after acquisition | Press that hand's trigger once to arm; sound, visible change and a short pulse confirm it |
| Throw | Swing or flick and release grip | After arming, swing or toss and release grip |
| Gentle release | Low-speed release drops the knife when the native drop path is proven | An armed grenade drops with little initial speed and retains its native fuse |
| Put away | Return to the matching holder and release grip | Return an unarmed grenade to its matching holder and release grip |

The trigger used for arming must be released after acquisition before a new
press counts. This avoids the pre-held-trigger problem found during syringe
testing. Grip release alone controls launch; there is no separate throw button
or fixed throw strength.

Trigger arming is the first proposed control because it works with one free
hand. A later physical pin pull can let the other free hand grasp a measured pin
region and pull, feeding the same arming state. It should remain optional so a
player can use a grenade while the other hand holds a gun.

Arming does not automatically imply cooking. The native investigation must
establish when each grenade's fuse starts. The first implementation should keep
Metro's established fuse timing. Cooking becomes available only if a live fuse
and in-hand behavior can be reproduced through a verified native path.

Either free hand should acquire and release items with symmetric controls.
The right hand becomes available through the existing weapon holster. The left
may be available while the right holds a gun, but concurrent gun use must be
verified against Metro's equipment transitions. Start with one active throwable
for the player; simultaneous throwable ownership and hand transfers are later
features, not assumptions about the existing shared-grab system.

## Body holders and held appearance

Use separate holders on the lower front belt, with knives initially on one side
and grenades on the other. These are proposed locations. Final placement follows
a reach test and a conflict check against the gas mask, filter, syringe row,
charger and shoulder holster. Both hands can reach both holders. Seated play,
crouching and turning need coverage; body rotation follows the existing inferred
body frame rather than every head glance.

Each holder declares its pose, allowed hands, accepted item types, available
stock and pickup volume. A fresh grip press inside the volume acquires an item;
holding grip while passing through must not take another. Reach cues occur only
when stock exists and the reaching hand can acquire it. Multiple grenade types
need distinguishable models/holders or an explicit selector, after a native
item census establishes the actual variants.

Knife handles and grenades use measured fixed grips in each hand, following the
successful syringe approach. Fingers form an appropriate holding pose while the
item is retained. Relaxing an analog grip moves the fingers gradually; the item
remains attached until the release threshold is crossed. Separate acquisition
and release thresholds prevent pressure jitter. Digital-only grip controllers
use their button edges. Controller bindings are resolved by capability and hand,
with no Galaxy XR-specific dependency.

Full IK arms and arm-mounted holders are not prerequisites. Keep holder data
independent of the body anchor so an arm anchor can be added after stable IK.

## Native behavior investigation

Before building the throwing adapter, record a census of all grenade and knife
types using their native identities. For each, trace selection, acquisition,
arming, cancellation, inventory changes, spawn, launch, physics, impact and
recovery. Distinguish animation-only stages from events that create or consume
an actual item.

Prove these contracts on the supported Metro executable:

1. Which request legitimately selects/prepares the item, and which event
   releases it. Identify whether a required animation currently delays release.
2. Where the authoritative projectile is created and where position, rotation,
   linear velocity and angular velocity become effective. Identify subsequent
   native writers that could overwrite a proposed launch change.
3. When inventory is consumed and how cancellation or failed launch behaves.
   Respect that transaction rather than manually decrementing an unrelated count.
4. Which native object owns grenade arming/fuse and knife damage/recovery.
5. How player ownership, item identity and request identity distinguish this
   launch from gunfire, NPC throws and unrelated world objects.

The existing shared ProjectileCreate hook redirects eligible shots toward the
VR gun. It is a navigation lead, not a proven throwable interface. A throwable
must use a separately verified adapter and arbitration so neither hook rewrites
the other's origin or direction. Helsing-specific layouts/setters likewise do
not establish a grenade or knife contract.

The first live proof is one native item launched from a chosen hand pose with
known velocity, one stock consumption and correct native impact behavior.
Compare against an ordinary native throw and include NPC/gunfire controls.
Preserve the accepted build before each experiment. Use exact process/module
identity and bounded diagnostics; never ship temporary probes in the release.

## Release motion and timing

Maintain a small fixed-size history per controller, filled once per input frame
from the existing pose/input funnel. Store timestamps, grip state, pose and
source validity. This history must be replayable in the private runtime. OpenVR
also supplies linear and angular velocity, which can serve as a measured
comparison source; there is no need for extra device enumeration.

Estimate motion over a short time window in milliseconds, rather than a fixed
number of frames. Compare a recent weighted estimate, the last valid release
sample and runtime-reported velocity using recorded gestures before choosing
the estimator and constants. Do not blindly select the highest speed anywhere
in a long history: it can turn a slowed or cancelled throw into a hard launch.

The release snapshot contains item identity, owning hand, final displayed item
pose, measured linear/angular motion, timestamp, tracking epoch and recenter
generation. It is immutable after release. Native spawn may occur later, but
must use that snapshot rather than the hand's later position. A bounded native
request remains pending until acknowledged; it cannot create two projectiles.
If native animation prevents prompt hand release, trace its actual release event
and bypass only the proved delay, retaining required native preparation.

The visible item detaches at the release edge and transitions to the native
projectile without a jump, duplicate or disappearing interval. The projectile
origin is the item's physical release pose, not the headset or gun muzzle.

Measure throwing intent in a continuous physical tracking frame. Stick movement,
snap turns, recentering and scripted camera motion must not add hand speed.
Transform the resulting motion into the native simulation's axes, distance and
time units. Add locomotion/vehicle velocity only according to proven native
inheritance, exactly once. Room movement that genuinely moves the hand is kept.

For a grip offset from the controller origin, account for the rotational
contribution to item velocity: linear hand velocity plus angular velocity crossed
with the item offset. Alternatively, measure the item's transformed position
history directly; do not add the rotational contribution a second time. Angular
velocity conversion must respect handedness as well as coordinate axes.

Slow release produces a drop or short toss. Fast release produces a stronger
throw, with continuous response between them. Tune any strength gain from
measured throws; keep it configurable for limited arm reach. Reject invalid
samples and discontinuities, and cap impossible spikes. There should be no
mandatory full-arm windup.

Knives require a separate orientation decision after native impact tracing:
preserve native blade/flight behavior first, then expose more physical spin only
if it remains usable. Grenades can inherit natural hand rotation where their
native rigid body supports it. Automatic target attraction is outside the first
version; an optional aiming aid can be considered after ordinary throwing works.

These are proposed engineering choices informed by Valve's
[throwable release implementation](https://github.com/ValveSoftware/steamvr_unity_plugin/blob/master/Assets/SteamVR/InteractionSystem/Core/Scripts/Throwable.cs),
which supports linear/angular release and several estimation styles, and the
[OpenVR pose structure](https://github.com/ValveSoftware/openvr/blob/master/headers/openvr.h),
which provides tracking-space motion. Neither establishes Metro's native ABI.

## Inventory and interrupted holds

Reserve one available item for the acquiring hand. Body visuals reflect the
reservation without double-subtracting any count already changed by Metro.
One successful native launch consumes one item; native recovery supplies any
later inventory increase. A failed launch needs an acknowledged native rollback
or retained pending item, never a fabricated refund or duplicate.

A tracking loss, controller disconnect, menu transition, death or recenter is a
broken hold, not a deliberate grip release. Clear its motion history and launch
no high-speed projectile. Recovery must require fresh valid input. Unarmed
objects can return through the verified cancellation path. Already armed live
grenades retain native fuse and disposal behavior; do not silently disarm or
refund them on tracking loss. Define that fallback after tracing native behavior.

Persistent drops and re-grabbing depend on real native world objects. They must
be verified before promising native VR-style dropping. Returning an unarmed
item to its holder also requires verified native cancellation; outside-holder
release behavior remains a native-contract gate. No arbitrary deletion or
refund is acceptable.

## Collision and performance

After release, use native projectile collision and physics. Whole-hand/world
collision is a separate milestone. The initial held model may use the existing
stable kinematic hand attachment; document that it can still pass through walls
until the shared collision work is complete.

Release through or inside a wall needs its own proof. Prefer Metro's existing
launch collision checks. If insufficient, use a verified release-time sweep
with the actual item bounds, reusing existing results where possible. Do not
push the projectile forward by a guessed distance or through an obstacle.

No additional camera, render target, mesh scan or per-frame physics query is
required for the basic throwing pipeline. Use cached poses, native item data and
bounded histories. Compare frame times and allocation pressure against the
accepted baseline on the same scene; validate NVIDIA/AMD and multiple controller
profiles before release.

## Implementation milestones

| Order | Deliverable | Exit proof |
| --- | --- | --- |
| 1 | Native throwable census and launch contract | One identified item launches from a controlled hand pose/velocity, consumes once, and preserves native collision/damage; gun/NPC controls pass |
| 2 | Knife release decision core and replay | Drops, tosses and throws behave consistently across timing variations; interrupted tracking and turns cannot create launches |
| 3 | Knife body holder and fixed grips | Either free hand takes one item from a fresh press; stock, put-away and held fit work in native gameplay |
| 4 | Physical knife launch integration | Real release matches displayed hand pose, follows measured motion, and preserves native hit/recovery behavior |
| 5 | One grenade type with arming and release | Deliberate arming, fuse timing, cancellation and one-item launch are verified; slow armed release behaves correctly |
| 6 | Other grenade types and interaction refinements | Every census row passes its own native behavior checks; optional physical pin pull uses the same arming state |
| 7 | Comfort, compatibility and release cleanup | Headset throwing feels predictable; performance/regression checks pass; diagnostics removed and rollback retained |

Knives are the first candidate because they avoid fuse management. If the native
census proves another throwable has a clearer launch contract, begin the shared
motion proof there and retain the same milestones. Do not commit to implementing
a knife through a guessed gun/arrow interface merely to keep this order.

## Acceptance tests and user involvement

Offline replay covers mirrored hands, slow drops, underhand/overhand/side throws,
wrist flicks, starts/stops/reversals, duplicate release edges and inventory
acknowledgement. Replay the same time-based trajectories at72/90/120Hz and with
uneven frame times. Include tracking loss, pause, recenter, snap turn, controller
swap, invalid stock and simultaneous pickup attempts.

Private SteamVR tests can prove native launch, counts, damage/fuse, recovery,
ownership and regressions without Dustin performing gestures. They cannot prove
inside-out tracking quality during a real overhead throw, release pressure
comfort or whether trajectories feel natural.

The first physical session should be a working knife prototype: several gentle
and hard throws with both hands, while still, walking and crouched. The second
checks grenade arming, underhand/overhand tosses, gentle release and put-away.
Use those recordings to tune release timing and strength rather than repeated
speculative builds. Before a supervised launch, follow Dustin's headset/runtime
readiness rule and preserve the active session after reports.

Regression coverage includes shoulder draw/holster, syringe grips/injection,
mask/filter, charger/lighter, weapon fire/ADS/reload/support/pumps, menus,
scripted restrictions, save/load, NPC projectiles and world-scale conversion.

Playbook references used for the plan: INPUT-010 (physical versus locomotion
motion), INPUT-012 (acquisition, caps and interrupted release), HAND-004
(replayable motion core), HAND-012 (held-object authority), HAND-013 (holder
pose/hand/accept-list). The local reference is under
`C:/Projects/Tools/vr-modding-playbook`; Metro measurements take precedence.

Next authorized work is planning only. No throwable code, binding, installed
build or game/runtime session changes are part of this document.

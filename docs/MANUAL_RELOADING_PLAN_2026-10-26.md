# Manual reloading: research and implementation plan

Date: October 26, 2026. Branch: `codex/manual-reloading`.
Starting revision: `ce65ed4`, the Legacy maintenance branch after C25 closeout.

October 27 implementation follow-up: the research milestone below has been
followed by the MR09 Kalash prototype, with physical simulator transactions and
stereo draw verification. Read
[the implementation record](MANUAL_RELOADING_IMPLEMENTATION_2026-10-27.md)
for current build, installation and acceptance status. Physical-headset feel
remains unaccepted; other weapon families have not been implemented.

This is a research/design deliverable, not an implemented or accepted feature.
The initial October 26 work was offline. On October 27, Dustin authorized an
isolated Legacy C25/private-simulator investigation; ordinary native reloads
were measured, followed by private native-control probes, without installing a
physical manual-reload candidate. Next-Gen remains
parked. The C25 recovery pair remains the
implementation baseline; ignored shared build outputs are not deployment inputs.

Follow-up: [the first native reload investigation](NATIVE_RELOAD_INVESTIGATION_2026-10-26.md)
now includes STATIC tracing, LIVE Duplet/Bastard/Kalash observations, and
private Kalash controls that loaded/unloaded native ammunition while idle.
Native accounting remains authoritative. Narrow automatic-request arbitration,
empty loading and the native magazine/skin relationship now have live controls.
A complete physical transaction and physical feel remain unproven; the earlier
offline launch restriction was explicitly superseded.

## Recommendation

Build **guided physical reloading over Metro's verified native weapon actions**.
The player manipulates actual visible parts, brings compatible ammunition from
a body holder, seats it, and operates the measured mechanism when required.
Small, deliberate capture regions and stable constraints should make the action
reliable without requiring exact controller alignment or physical controller
contact. Metro should retain ownership of ammunition, firing, weapon upgrades,
damage and saves wherever its native interfaces permit.

Use a shared interaction/state framework with measured profiles for individual
weapons and mechanism families. Do not turn every weapon into a magazine rifle,
globally pause animations, refill an ammo field after a gesture, or play a whole
flat reload after the player already performed it. A fully physical reload is
the target; a gesture that starts the existing animation is a separate assisted
mode, not proof that the target is implemented.

The first technical milestone is **the native reload contract**, followed by a visible
magazine prototype. It must establish where an action can wait for the player's
hand, when ammunition changes, and how it can be interrupted safely. If the
native game has no suitable staged interface, that is a design finding requiring
an explicitly scoped adapter, not permission to guess at state bytes.

## What other mods establish

The following are author documentation and source observations. They establish
patterns and known failure cases, not independent headset acceptance of those
mods or proof that their methods already work in Metro. No external code was
copied into the mod.

| Reference | Evidence inspected | Lesson for Metro |
| --- | --- | --- |
| Half-Life 2: VR Mod | [Official manual](https://halflife2vr.com/manual/#reloading) | It separates magazine ejection, body ammo acquisition, insertion, and weapon-specific chambering. It also offers a quick mode. Preserve clear stages and an accessible native/assisted option. Its recoverable ejected-ammo policy is a gameplay choice, not a policy Metro must inherit. |
| Talemann's RE4VR | [Reload source](https://github.com/Talemann1982/RE4VR/blob/8227c99018739086aeda0060ff3de2bbac325b9c/src/mods/vr/games/RE4VRReloadMain.cpp) | Its code distinguishes tactical reload cycling, rotary mechanisms, break actions, engine-owned slide closure, and magazine joints with different parents. Weapon category alone does not establish mechanism or transform ownership. |
| Cyberpunk VR Port | [Unity profile](https://github.com/dariulone/cyberpunk-vr-port/blob/9aa2601073dd27886cdb873be1e26112e2a6889b/mods/cet/CyberpunkVRPort_Reload/reload/weapons/constitutional_unity.lua) | Weapon-local insertion axes, measured travel, staged finger poses, and different catch/release ranges support controlled insertion. The profile distinguishes animation measurements from ergonomic adjustments. Do not copy its distances or thresholds into Metro. |
| Cyberpunk VR Port | [Shared reload implementation](https://github.com/dariulone/cyberpunk-vr-port/blob/9aa2601073dd27886cdb873be1e26112e2a6889b/mods/cet/CyberpunkVRPort_Reload/reload/reload.lua) | It explicitly yields visual, hand and ammo ownership to an ordinary game reload. Its comments describe a prior endless reload caused by both systems owning the action. Native and physical reloads need a single owner and a complete handoff. |
| ArcVR, maintained fork | [Reload implementation](https://github.com/Abyss-c0re/vrmod_arcvr/blob/d4134bc74de608ba84864573240c725376dc96ea/lua/weapons/arcticvr_base/cl_reload.lua) | It checks magazine compatibility and handles internal magazines, individual chambers and detachable magazines separately. Geometry becoming visible and ammunition becoming authoritative must be coordinated. This is a fork's implementation, not a claim about all original ArcVR versions. |

RE4VR's [author changelog](https://re4vr.com/info.html) also reports a fixed
post-save-load bug in which newly grabbed magazines disappeared or snapped into
the gun and prevented further reloads. This directly motivates checkpoint,
weapon-identity and ownership invalidation tests from the first Metro prototype.

Public source snapshots and SHA256 receipts are retained locally under ignored
`Builds/manual-reloading-research-20261026/sources.json`. The main inspected
revisions are RE4VR `8227c990`, Cyberpunk `9aa26010`, and ArcVR fork `d4134bc7`.
The local VR Modding Playbook's targeted physical-reload and weapon-census routes
were also consulted. Public claims here are grounded in the linked public
sources and this project's own files; private fleet evidence is not reproduced.

## Metro foundations and their actual limits

| Existing system | Evidence | Safe reuse and limitation |
| --- | --- | --- |
| Exact active weapon and native dispatch | `PneumaticPumpInput.inl`, `WeaponHolsterNative.inl` | Existing guarded player/equipment resolution and the native input thread are useful navigation and dispatch patterns. Pump/holster event IDs do not establish reload event IDs. |
| Physical Tikhar/Helsing mechanisms | `PneumaticPumpInput.inl`, `PNEUMATIC_PUMP_2026-10-01.md`, `HELSING_PUMP_2026-10-02.md` | Measured motion drives selected parts while native events own pressure. Reuse the architecture; ammo reloading is a different contract. |
| Controller and body poses | `VRPose.cpp` equipment snapshot, `CONTROLLER_GRIP_ATTACHMENTS_2026-10-12.md` | Shared poses, generations, named grip frames, world scale and analog/digital support exist. Reload processing should consume these once per frame. |
| Visible hands and fingers | `HandFingerPose.h`, `HandArticulationRuntime.h`, `NativeWeaponPalmRender.inl` | Existing articulated hands and native grip references can supply constrained part-grab poses. Reload-specific poses still require measurement and headset review. |
| Body mounts and ownership | `EQUIPMENT_MOUNTS_2026-10-20.md`, shared body/throwable code | Reuse body anchoring, placement, grip edges and hand exclusion. A new ammo holder must be integrated explicitly; adding an enum value alone may break persisted layout compatibility. |
| Native model decoding | `Tools/prepare_weapon_collision_geometry.py` and its private catalogue receipt | Offline extraction already handles skin weights, linked meshes and LODs. Bone-influence collision bounds are not a ready-made detached magazine mesh or reload trajectory. |
| Stable gun and attachment presentation | `NativeWeaponLocomotion.inl`, pump palette/rigid-instance routes in `HackerContext.cpp` | Existing work distinguishes weapon/hand animation graphs, skinned parts and separate rigid attachments. Every affected reload draw and parent chain still needs provenance. |
| C25 collision/depth | `HANDOFF_WEAPON_COLLISION_RELEASE_2026-10-24.md` | Preserve world-depth behavior, rig collision and knife/NPC policy. Self-contact with a magwell is different from world blocking. |
| Ammo display | `VRPose.cpp`, comment beside the retired hunts in `RedirectShot` | It reuses native HUD rendering. `ConfirmedAmmoAddress`/reserve hunt declarations are historical tooling, not a current authoritative ammo API. The old hunts were retired after a performance regression. |

Metro has no public weapon SDK in this project. Current source and saved
evidence establish native pumping, weapon selection and firing. October 27 live
traces additionally establish Duplet/Bastard/Kalash transfer callbacks, separate
chamber accounting, and native interruption after magazine unloading.
**They do not yet establish a reusable staged reload API, chamber rules for every
weapon, or a safe reload-animation hold.** Do not generalize those two measured
specimens into contracts for every gun.

## Intended player experience

Use the non-VR Legacy version of Metro 2033 Redux as the reference for each
weapon. Before implementing a weapon, observe its native reload with ammo
remaining and again when empty. Record which parts Artyom operates, in what
order, what happens to the ammunition already in the gun, and when the gun
can fire again. Match those details in VR as closely as possible, including
when the native reload calls for cocking. Where the animation leaves a detail
unclear, check the game's weapon state and ammo counts.

Keep the approved VR handling for detachable magazines. Once grabbed, the
magazine follows the hand freely until dropped or seated. A compatible
magazine snaps into place near the magwell. The native animation guides
placement and appearance without requiring the player to trace its exact
path or perform a rock-out or rock-in gesture.

For the Duplet, the target is open, eject the appropriate spent cases, insert
shells into eligible chambers, close, and fire. An unfired chamber should remain
available according to native behavior. For the revolver and Shambler, establish
the actual cylinder/loading/ejection sequence before selecting individual-round,
loader or assisted behavior. Pneumatic ammo loading must coexist with existing
pressure pumping; those are separate resources and separate interactions.

Recommended ergonomics:

- Use the visible palm and item grasp frames, not a controller origin floating
  beside them. Blend fingers into the appropriate grip without moving the
  dominant gun hand out of its accepted calibration.
- Begin with a body-mounted, repositionable ammo holder that supplies the
  equipped weapon's selected ammo type. Select its default position by checking
  existing mask, filter, syringe, charger, knife and grenade mounts. Do not
  silently relocate accepted equipment to make room.
- Require deliberate acquisition. Passing through a target while already
  holding grip must not steal a magazine, shell or pump handle. Once acquired,
  keep the same owner until release/completion; do not reselect targets each
  frame. Use separate acquire/release thresholds and digital-button fallback.
- Use magazine-mouth contact, correct orientation and forward progress to
  acquire an insertion guide. Once captured, constrain only the mechanism's
  measured degrees of freedom. Permit a wider escape region and deliberate
  withdrawal. A near miss or side swipe must not seat ammunition.
- Give short cues for available pickup, seated ammo and a completed mechanism.
  No vibration on every overlapping frame. A quiet optional context cue can
  explain an empty supply or blocked action without a permanent floating HUD.
- Avoid extra timed holds, minimum swing speeds and sharp wrist-flick tests.
  Slow deliberate handling must work. The physical action should carry the
  reload; native timing requirements must be measured before removing any.
- Limit hand snapping and avoid overlapping the physical controllers. An
  ergonomic capture envelope may intentionally exceed the mesh; document it as
  UX tuning and validate it in VR rather than presenting it as measured geometry.
- Preserve continuity as the support hand lets go, operates a part and returns.
  Removing support must not reset the gun to another alignment or let the reload
  hand steer the muzzle through the ordinary two-hand solver. Reacquisition must
  use the existing accepted support contract and a coherent current pose.

Preserve Metro's ammo economy by default. Recommend retaining unused rounds
when a partial magazine is stowed or recovered; accidental release should have
a bounded recovery/return path rather than silently destroying scarce ammo.
Do not make persistent physical magazine inventory or ground scavenging a
prerequisite for this feature. Exact stow/drop behavior must follow the native
accounting contract and be stated to the player. Finite, temporary props can
provide visual feedback without adding a new save format for loose magazines.

Military-grade rounds require particular care: they can affect the player's
economy as well as weapon supply. Ammo-type changes must never convert rounds,
spend currency twice, or change the type of a held magazine after acquisition.
Preserve native prompts, pickup/hold-use behavior and ammo selection; the
current Use/Reload input cannot simply be swallowed globally.

### Possible future VR Menu option: cocking guide

When enabled, highlight the specific part the player needs to operate to cock
the current weapon, such as the Kalash charging handle. Show the highlight
only while the weapon actually requires that action. For example, an empty
Kalash reload would highlight the handle after the magazine seats and clear
the highlight once the bolt has been cycled. A tactical reload with a round
still chambered would show no highlight.

## Proposed implementation boundaries

These names describe new components; they do not claim existing APIs.

1. **Native reload adapter:** validated executable/class/function contracts,
   coherent active weapon and ammo snapshot, command queue consumed in the
   qualified owned gun's native HUD update, and acknowledgements of actual
   native outcomes. The input callback migrates between worker IDs; do not
   assume a fixed OS thread or mutate ammunition from a rendering callback.
2. **Interaction state:** fixed-capacity per-weapon records and one transaction
   for the currently manipulated ammo unit. Separate physical state, native
   state and visual state; an animation pose must never stand in for ammo proof.
3. **Mechanism profiles:** stable native identity, model/attachment signature,
   compatible ammo, capacity/upgrade rules, grab volumes, moving bones/draws,
   hinge/axis/path, travel, seat point, cycle policy, poses and native actions.
4. **Rendering adapter:** reuse native palette shadows, instance transforms and
   existing equipment rendering. Isolate or extract the game's own relevant
   geometry offline where it cannot be moved independently. One held item
   should have one visible owner; suppress its seated copy only in the exact
   qualified player/weapon draw. Restore every modified draw state for both eyes.
5. **Ownership arbitration:** current scripted/menu/native restrictions first;
   an existing hand-held item retains ownership; an eligible explicit mechanism
   grab precedes broad support-grip acquisition. Resolve spatial ambiguity among
   reload parts, pumps and body gear once, then latch the winner.

Weapon-local coordinates should use the **final visible, collision-corrected
gun pose**. The magwell must not follow one root while the gun follows another.
Keep hand-held ammo in the same frame/pose domain as the hand. Do not add a
world entity and compensate with guessed player-velocity prediction. If a
separate native entity becomes necessary, first measure its update/render
phase relationship against the hand during movement and frame-time changes.

Use a measured path appropriate to each mechanism: axial, hinged, rocked or
rotary. The catch, travel endpoint and release envelope are per-profile data.
Common solver code should not accumulate name-based special cases. Geometric
similarity is not sufficient to inherit another weapon's ammo or event contract.

### Preferred seam after the first live controls

The Kalash probes now support investigating **native transfers while idle**
before attempting to freeze an animation graph. The class-qualified method
loaded exactly seven rounds from reserve while idle, preserved a chambered round,
and unloaded exactly those seven again. Normal firing/automatic reload worked
afterward. This is a narrow private control result, not physical-feature acceptance.

Private control 22 suppressed only the observed automatic Kalash requests and
left the empty gun idle after the gate was removed. Control 24 proved ordinary
native reload afterward. A production adapter still needs all eligibility,
interruption and other-weapon paths. Do not use a raw return address as the automatic
origin: the observed native path tail-jumps to the request, and instrumentation
can expose its return trampoline. Use a verified native call scope/policy.
The earlier instruction-pointer-redirection probe failed and was removed.

Control 23 established that empty native loading **does chamber immediately**:
seven requested rounds became six in the magazine and one in the chamber.
Investigate deferring its
single authoritative commit until the physical bolt step while retaining a
reserved, visually seated unit. This deferred-commit policy remains a hypothesis, not
permission to write a chamber byte. Tactical insertion can follow its measured
preserved-chamber contract. Separate visible part progression from native ammo
acknowledgement and explicitly block firing where the physical mechanism is not
ready. An unqualified state always yields to native reload.

Controls 26/27 successfully unloaded and refilled the idle gun from its owned
HUD update, restoring the original ammo total. Prefer that phase over the
earlier input-dispatch experiment; reuse C25's existing HUD wrapper if qualified.
Resolve commands by owner/generation and acknowledge count/type outcomes.
The worker can change, and a native stock store alone supplies no cross-weapon
reservation lock.

Control 33 further qualified a six-stage native idle sequence: select military,
unload/reconcile, load seven, select normal, unload/reconcile, load thirty.
It restored the exact starting type/counts and conserved each ammo pool.
Selection actions use a class override and directly target the timed graph;
gating only the base automatic request would miss them. Retain native type
eligibility and scope selection arbitration explicitly. Native type switching
unloads the chamber, and the stock identity changes; do not preserve a chamber
or reuse a stale reserve pointer through that operation. Pending selection
also needs an explicit firing policy before a physical prototype is enabled.

The failed predecessor probe was restored before this control. Frida's return
listener recursion guard bypasses nested hooks, so an injected call there could
not qualify a nested target replacement. The successful probe used ordinary
native input execution for selection and HUD-phase commands for transfers.
Do not carry the instrumentation-specific input rewrite into release code.

### Measured Kalash visual route

The primary model is `dynamic/hud/weapon/ak/ak`; its separate magazine child is
`att/att_magazin_1`, one bone and 2,184 LOD0 indices. Bone 49 `pul32` in the
rifle owns cartridge bones 2–46 and spring bones 47/48. Bolt 51 is separate.
The current archive bytes match the retained extracts. A packed-weight audit
found no vertices or triangles mixing the moving spring subtree with fixed
receiver bones. This supports a targeted pose/attachment delta instead of
replacing the rifle mesh or moving only the magazine body.

A 221-sample ordinary-reload capture at the actual rifle draw found a constant
relationship between its current bone-49 skin transform and the magazine's
native parent (maximum element range 0.00001472 native units). The qualifying
skin matrix is at `record+48`; the other two matrices in the native bone record
did not retain that invariant. Use one coherent render-phase snapshot for the
child and the moving rifle subtree. An earlier HUD-phase snapshot drifted as
native attachment updates completed separately.

The first visual prototype must qualify palette/draw/visibility ownership for
the cartridge and spring parts, then apply one measured delta to those parts
and the rigid magazine. It must preserve the optic, bolt and receiver; hiding
the complete main rifle draw would also hide fixed geometry. Reuse existing
CPU shadows, per-eye transforms and depth/collision resources. No extra camera,
GPU readback or independent geometry scan belongs in a per-frame reload path.
The current private generic controller fixture has no usable named grip/aim
components; it cannot establish final hand alignment. Qualify that fixture
before treating a simulator visual as VR-placement evidence.

### Native state and ammunition transaction

Trace normal empty and partial reloads before adding commands. Record the
request, state transitions, visual event timeline, authoritative loaded/reserve
counts, native ammo type, weapon identity and the actual transfer side effects.
Prove both a producer and consumer for any field we intend to trust.

The transaction must have a unique session/weapon generation and one completion
identity. Request submission is not completion. A delayed callback, duplicate
input, both-eye rendering or timeout must not insert a second magazine or spend
another round. A timed-out request cannot be retried until native state proves
whether the first request took effect.

Reserve, loaded ammo, chamber contents and a physically carried unit must have
non-overlapping accounting categories. First establish whether Metro's displayed
reserve already includes loaded ammo and whether the chamber is distinct at
all. Do not invent a capacity-plus-one rule or a persistent chambered round.
Use native consumption/transfer actions where available. A reservation must
either leave native stock untouched until commit or represent a proven native
extraction, never both. Revalidate stock/type/weapon before committing.

The observed Bastard unload already credits its remaining magazine rounds to
native reserve (also measured on Kalash). Therefore a held old magazine cannot simultaneously count as a
second authoritative supply. Before supporting its reinsertion, qualify a
native bounded-load request and an explicit transient reservation/reconciliation
policy by ammo type. Stowing or cancelling must not credit those rounds again.
A fresh visual magazine must not spend the same reserved rounds concurrently.
This is a design consequence of the live accounting; bounded hand-driven loading
and persistent physical magazine inventory are not yet implemented.

A promising policy leaves reserved rounds in native stock until the bounded
commit. On save/load, clearing transient props/reservations then cannot refund
or discard those rounds. This still requires measured arbitration for every
consumer permitted while that reservation is alive: another gun can use the
same pool. Start with **one carried unit for the active weapon**, stowing it and
releasing its transient reservation on weapon switch or native menu/scripted
ownership. This narrows the first prototype's sharing problem without making
persistent magazines or global inventory hooks prerequisites. Reconcile actual
native pool changes before commit and acknowledge the actual amount transferred;
never fill from a stale visual count. Investigate
clamping qualified native load amounts against reservations, rather than
subtracting a reservation from a stock getter whose writer might then erase
those rounds. Ammo-type changes, native pickups/purchases and scripted stock
changes must reconcile explicitly. This policy has not been implemented or
qualified by the one-shot native controls.

Invariants: manipulation conserves rounds by ammo type; only an accepted shot,
documented native discard, pickup, purchase or other native inventory operation
changes totals. Cancel before transfer spends nothing. Cancel after transfer
reconciles from native state without refunding twice. A visual prop cannot be
spent by two weapons. Stock/type changes during a held reload reconcile or
cancel safely rather than silently completing with stale data.

Do not assume every reload has independently callable steps. Prefer native
staged actions if proven. If Metro commits through a single animation event,
investigate a narrowly scoped hold/release boundary that preserves event order
and cannot replay the transfer. If the game represents only a counter, a full
physical treatment needs explicitly owned transient state and a proven atomic
native commit. No direct counter patch or global animation freeze is an
acceptable substitute. Record the selected seam and rejected alternatives.

Named event `finish` and native HUD completion are separate observed boundaries.
Suppressing an ammo event alone could let the HUD/state machine finish and accept
firing or an automatic reload while a physical step remains incomplete. Qualify
their coordination together. Retain owned phase/tag identity rather than a raw
animation-event pointer or hook context after its callback returns. The live
callbacks span multiple threads and event arguments may point to temporary data.

For a magazine profile, the physical phases can be ready, extracting, empty,
carrying, guided insertion, seated, and cycling. These are mod interaction
phases, not invented native state IDs. A shell profile instead tracks its open
mechanism and independently eligible chambers. Both consume the same native
acknowledgement/transaction contract. A state transition may change visible
parts immediately, but it may enable firing only after the verified native
condition is satisfied. Preserve native automatic-fire behavior when permitted;
after an input-blocking interruption, do not synthesize a fresh trigger press
from one held through the interruption.

### Interruptions and recovery

October 27 measurements refine the proposed transaction contract. Bastard's
native `menyaem_patrony` unload returns remaining magazine rounds to reserve;
`finish` draws the next load. Switching away between these leaves the chamber
loaded and the magazine empty, including after re-equipping. Duplet instead
loads individual sides and can deliver repeated completion callbacks without
further transfer. A physical adapter must acknowledge these different native
operations instead of treating a visible insertion as one universal refill.

Automatic reload also requires explicit arbitration. Bastard uses a native
empty-count/reserve/configuration handler which requests state 49; Duplet has
an override targeting state 9 and then its per-side states. Scope any future
interception to the qualified active player/weapon and transaction, preserving
NPC behavior and shared configuration. Native tactical/empty chamber accounting
differs even on the observed Bastard (31 versus 30 total with sufficient stock).
These are live accounting findings, not permission to synthesize those counts.

The state machine must define behavior at every stage, including ammo already
committed, not just an idle cleanup function:

| Event | Required behavior |
| --- | --- |
| Release before extraction/seat | Let go or withdraw; no automatic completion or ammo loss. |
| Pause or temporary tracking loss | Stop accepting gestures; preserve native committed state. Resume only after coherent poses and deliberate input rearming. No queued stale action on resume. |
| Holster or weapon switch | Retain only proven native per-weapon state; stow/reconcile a carried unit and release hand/visual ownership. Re-equipping cannot strand the gun. |
| Native button/assisted reload | Reconcile the transaction and yield fully before native reload takes over. Do not drive its graph concurrently. |
| Death, checkpoint/scene load, weapon destruction | Drop stale references and requests by generation; rebuild from the new native state without writing old inventory back. |
| Scripted weapon use, town, ladder or other restriction | Honor measured native eligibility and yield to authored ownership. Do not broadly disable scripts to retain a reload. |
| Unsupported weapon/profile/signature | Keep native reload available and report a bounded compatibility reason. No guessed profile. |

On a transient interruption, retaining an incomplete physical step is desirable
only when the native state can represent it safely. Otherwise reconcile/stow
through a proven path. Never restore an old whole save or calibration snapshot
over the player's later progress to repair a transaction.

## Work sequence and evidence gates

| Stage | Deliverable | Gate before proceeding |
| --- | --- | --- |
| 0. Seal baseline and census | Exact C25 DLL/PDB/asset/source receipts; complete native weapon roster with provenance; available isolated Legacy saves | Verify the executable, profile and candidate provenance. See `WEAPON_CENSUS.md`; asset presence is not campaign availability. |
| 1. Trace one ordinary reload | Read-only empty/tactical/interrupt timelines; ammo ownership and action ABI; skinned/rigid/attachment map | Identify the exact transfer and completion boundaries and one safe interruption route. No guessed native commands. |
| 2. Prove native control | One requested reload stage/completion and cancellation, through the existing native dispatcher | Correct accounting and ordinary firing/native reload/NPC controls; release timing and no replay/double transfer. |
| 3. Complete one physical weapon | Removal, compatible ammo pickup, guided seat, required cycling, handoff back to support | Both-eye appearance, moving/crouched/wall cases, all interruption stages, conservation and bounded performance pass. |
| 4. Prove a different topology | Duplet shell/chamber handling, then revolver/Shambler mechanism as established | Framework handles partial loading and independent chambers without copying magazine assumptions. |
| 5. Expand and polish | Other magazine guns, upgrades/attachments, pneumatic ammo, supported special weapons | Each profile has its own contract/geometry evidence and regression receipt; unsupported paths retain native reload. |
| 6. Release candidate | Mode/settings integration, packaging, source/build seals and reversible installation | All required checks pass; known limits are explicit; headset acceptance remains distinct from automated evidence. |

**Provisional first full weapon: Kalash.** It exercises the common magazine
workflow and existing code/history already covers its visual placement. This
choice is conditional on a suitable existing Legacy save and the Stage 1 seam;
its curved magazine/latch path must be measured. Bastard is an alternative if
its saved evidence and native contract make the first proof stronger. Do not
play through the campaign just to obtain a particular test gun or invent a
general magazine system from the first one. Census the complete roster first.

Follow with the Duplet because it forces the design to handle a fundamentally
different reload and partially loaded state. Then cover revolver/Shambler,
remaining detachable feeds, and Tikhar/Helsing ammunition separately from
their pressure pumps. Extra assets or scripted weapons receive an explicit
classification rather than an assumption that all are available in 2033.

The discovery session should answer one falsifiable question per probe. Use
the existing simulator and Playbook/native tools once runtime access is
authorized, preserving the exact baseline before each experiment. If a
hypothesis fails, restore the baseline and inspect the discriminating evidence
before changing another nearby value. October 27 permission explicitly authorizes the isolated game/runtime and
autonomous desktop work; the initial planning-only launch restriction is historical.

## Performance, compatibility and acceptance

One input-frame update owns transitions; rendering consumes an immutable
snapshot and never spends ammo or advances a mechanism per eye. Reuse cached
poses, body frames, native identities, render shadows and fixed-capacity stores.
Resolve model/attachment data at load/equip or invalidation. Use analytic local
tests for part contacts, not a fresh physics ray for each part every frame.

World collision should reuse the existing rig solve and budget wherever its
geometry is valid for the held ammo. A hand's clearance alone does not prove a
long magazine's clearance. Prove the envelope and sharing before enabling it;
do not silently increase the C25 budget or let a constrained hand make the gun
ignore a wall. Local insertion constraints must not affect unrelated world/NPC
queries. No new camera, render texture, readback, unbounded prop population,
per-frame scan, input enumeration, formatted logging or file polling is planned.

Use the current OpenVR named component/grip contract with digital and analog
input. Keep geometry in defined metric/model spaces with the existing world
scale path. Other headsets, controller sizes and bindings must not inherit a
Galaxy XR-only offset. Preserve the runtime-recommended eye resolution and
existing render path. No NVIDIA-only reload mechanism is needed; validate on
NVIDIA and AMD when hardware is available and state unavailable coverage.

Required checks should include:

- **Deterministic interaction replay:** slow/fast and rotating insertion,
  withdraw/reinsert, wrong ammo, no stock, full weapon, held input, duplicate
  events, pose invalidation and long frames. Run at 72/80/90/120/144 Hz plus
  irregular frame intervals. Thresholds are distances/angles, not frame counts.
- **Actual native accounting:** empty and partial reloads, both ammo types,
  stock below capacity, interruption before/after every commit, firing during
  permitted states, upgrade changes, pickups, holster/re-equip and checkpoint
  load. Compare native quantities and outcomes rather than a mirrored test model.
- **Both-eye visual review:** held/seated copies, fingers, sleeves, watch,
  magazine/shells, sights/laser/scope/glass and shadows through the complete
  action. Include all four existing outfit families and depth/world contact.
- **Regression controls:** one/two-hand aim and firing, recoil, attachments,
  C25 scenery/character collision, physical knife and normal melee, pumps,
  body gear, grenade/lighter/fuse interactions, menus, journal, scripted scenes,
  gamepad/native reload, recenter, seated/crouched and nondefault world scale.
- **Matched performance:** exact baseline/candidate under identical conditions,
  clean diagnostics-free captures, idle cost as well as repeated reloads,
  CPU/GPU frame-time tails, allocation pressure and query counts. Scope each
  acceptance claim to the hardware and scenes actually measured.

Release modes should clearly distinguish **Manual**, **Assisted** and the
existing **Native** reload. Manual is the intended feature; assisted mode can
reduce precision/steps without becoming an automatic recovery surprise.
Initial development is opt-in and unsupported weapons retain the native route.
Do not switch existing users' gameplay mode until the manual feature is accepted.

Before any future candidate deployment, state proven evidence, assumptions,
regression risks and recovery. Install a verified implementation candidate with
a fresh reversible backup as required by the permanent installation policy;
this research-only branch has no candidate to install. Codex owns autonomous
runtime reproduction by default when access is available. If Dustin explicitly
offers to test, implement/check/install and hand over promptly; do not continue
operating his test session. Only physical headset review can establish the final
comfort, precision tolerance and handling feel.

## Outstanding questions that determine feasibility

1. Which remaining weapons share the observed contracts? Duplet per-side loading
   and Bastard's separate unload/refill already prove that the answer varies.
2. How are chamber/magazine contents and military-grade rounds saved across
   every supported variant? Separate live chamber accounting is now established
   for the observed Bastard and Kalash, including tactical/empty differences.
3. Which visual parts can be independently driven, which require isolation,
   and which rigid attachments/late passes follow a different parent? Kalash's
   rigid magazine and spring/cartridge subtree now have native asset/skin joins;
   final shader/visibility ownership and detached presentation remain open.
4. Can the native action wait at safe boundaries without side effects or
   event replay? Native Kalash transfers while idle and a late unload after selection are
   measured. Narrow automatic-request gating, empty loading and owned HUD-phase
   transfers now have controls. A complete hand-driven transaction and per-stage
   save/load/concurrency behavior remain open.
5. Which eligible weapons/variants are actually present in supported Legacy
   gameplay and which existing saves provide clean controls?

Those questions require targeted native/asset investigation before implementation.
They are not requests for Dustin to reproduce a known issue, nor evidence that
he needs to test before useful implementation work can begin.

## Foundation milestone and next implementation boundary

The initial research/native-foundation investigation is complete for a **scoped
Kalash prototype**, with Duplet/Bastard controls demonstrating why profiles
must differ. Native idle transfers, empty chambering, type reconciliation,
selection/automatic arbitration and native magazine geometry now have measured
leads. This is sufficient to implement the next bounded prototype without
asking Dustin to reproduce these native behaviors.

The next implementation should first bind the Kalash render parts and moving
subtree to one coherent final gun pose, preserve stock native presentation
when disabled, and add a request/acknowledgement queue in the qualified HUD
phase. Then add one carried unit, guided manipulation, explicit firing/type
ownership and interruption cleanup. Qualify real named controller components
in the private simulator before geometry/alignment acceptance. Install only a
sealed opt-in candidate after the applicable native/runtime/regression checks;
physical comfort remains a later headset acceptance gate. No such candidate
has been built or installed by this investigation.

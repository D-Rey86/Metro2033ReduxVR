# Physical melee knife prototype — 2026-10-20

Continues accepted C119 (`3c316b7`) on `codex/physical-melee-knife`.
This is an ordinary physical knife prototype. Enemy damage, enemy reactions
and silent rear takedowns are **not verified**. There is no new unaware/rear
instant-kill classification or animation-free stealth finisher yet.

## User validation update

On 2026-10-20 Dustin reported that physical melee works well and that stealth
takedowns also work. This is real-user validation beyond the earlier private
floor tests. The existing native path supplied that behavior; no custom rear
instant-kill classifier was added. The initial unverified status below records
the implementation-time evidence, not a rejection of this later result.

Dustin supplied an image of Artyom's knuckle-guard trench knife and asked about
model alternatives. Current visual uses the 66-vertex `wpn_knife.model` world
mesh. Local assets also include `att_knife.model` (throwing knife) and an NPC
attachment; neither has been established as the pictured first-person trench
knife. Do not claim a matching detailed replacement has been identified yet.

## Use

- The regular melee knife starts at the right thigh, separate from the
  throwing-knife holder. Existing nine equipment placements remain unchanged.
- Hold grip with either available hand to pick it up; release to stow it.
  Holster the gun before using the right hand. A left-hand knife can coexist
  with the right-hand gun.
- Swing or stab physically. Slow down briefly between strikes to re-arm.
  One native impact is allowed per stroke, with a short controller pulse.
  No trigger or right-stick press is needed for a physical strike.
- Body tab Equipment Placement moves the knife using either controller, with
  the existing PLACE ON choices for Body, Left Arm and Right Arm. It uses the
  same segment attachment, rendered palm contact and save rules as other items.
- Normal right-stick melee remains available when the physical knife is not
  held. Menus, calibration, scripted hand sequences and invalid pose identities
  cancel physical holding/motion and require a new grip press.

## Implementation and native evidence

The locally extracted `wpn_knife.model` supplies the regular knife geometry
(66 vertices, 180 indices). Its authored handle centre is aligned to the
accepted closed knife grip for each hand. The held render and blade sweep use
the same completed anatomical hand frame. Generated game assets remain private;
`Tools/prepare_melee_knife_visual.py` and the packaging manifest are public.

Motion is measured in tracking metres with absolute and head-relative movement
gates. Walking, stick turning, head-only motion, discontinuities, recentering,
stale frames and duplicate frames cannot create strokes. Five bounded blade
samples submit native collision travel only during a qualifying stroke.
No actor searches, health writes, inventory spending, new camera/target,
readback, per-frame allocation or release diagnostics were added.

The native ordinary-knife callback at metro RVA `2FABF0` was traced through
modifier getter `2B0660` and projectile queue `3D7FF0`. The physical path calls
the existing original queue trampoline, bypassing the gun aim redirect, with
the real knife owner, weapon, ammo and damage metadata. It does not start the
player swipe animation. Constructor `3D6970`, coordinate conversion `3D7890`
and impact `3D9360` identify only these owned short rays and suppress repeated
impacts within a stroke. Ordinary gun/NPC rays pass through unchanged.

**Coordinate investigation correction:** C120's first private rejection called
the rays misplaced near the origin. That diagnosis was wrong. Constructor
`3D6970` stores local-player bullets in weapon-local space; `3D7890` converts
them to world space before collision. The rendered hand/world transform was
already correct. C121 follows both native stages; it does not adjust accepted
hand, gun or IK alignment to compensate. Keep the original rejection receipt
and its correction together.

Supported metro.exe SHA256:
`183EF65212E351C55A2832C3F3C8B04616B153697913D33B1E27683163F14E15`.
Native object relationships and hook instruction prefixes are checked before
use; an unsupported producer fails closed.

## Verification and limits

- All 55 C++ programs passed. The new melee suite has 1,583 checks, including
  physical movement at 72/90/120/144 Hz, ownership, cancellation, old layout
  migration and grab-size compatibility. Existing nine placements and gun
  profiles remain exact. Release binary/source audits passed.
- Private SteamVR/MetroSim Release tests verified pickup and stow in both
  hands, closed hand poses, placement, saving onto the left forearm and
  reloading that attachment across a full game restart.
- C121-03 pickup from that reloaded arm mount and two floor strikes passed:
  235 native collision callbacks, four incoming impacts, two forwarded native
  impacts, no observer errors. Contacts were beside the actual blade, without
  starting a player swipe animation. Throwable stock remained unchanged.
- One C121-03 startup exited unexpectedly after the first loading transition.
  The verified C119 binary was restored immediately. No WER/crash dump was
  available. An unchanged candidate retry loaded, survived the tests above,
  and was exited through the native menu. The original exit remains
  unexplained; do not describe startup stability as exhaustively proven.
- Real enemy damage, material/actor coverage, stealth eligibility, rear kills,
  real-headset feel, all outfits and AMD/performance comparisons remain
  unverified. Floor impacts prove the native collision path, not enemy damage
  or stealth correctness. The low-detail native world mesh needs headset review.

Tonight's useful test is pickup/placement, an ordinary enemy slash or stab,
and the same contact from behind an unaware enemy. Report whether damage and
enemy reactions occur and whether the held grip/strike distance feel right.
The special stealth outcome is still a separate implementation step.

## Installed build and recovery

Candidate: `Builds/physical-melee-20261020/candidates/c121-melee-world-identity-03`.
DLL SHA256:
`0108F1D6A4A986F087E4EE3CBFCCA7410A2C531AA6F58766A3FED91BE687AA62`.
PDB SHA256:
`CC490119EBCD292B4A6D1A9E9D237373EDAAD035D0B137098008DF69F4DE5F97`.

Fresh task baseline, private traces, captures, source seal, test logs and asset
receipt are under `Builds/physical-melee-20261020`. Restore user saves, settings,
original v3 placements and normal OpenVR profiles from this task's baseline,
keeping the C121 paired DLL/PDB and generated melee assets installed. Private
arm placement is archived separately; it is not a new default. New explicit
placement saves write v4 (ten slots); v1/v2/v3 remain readable. Grab-size v3
adds the slot while preserving v1/v2 values.

## Numbered Blender model comparison

On request, prepared `Builds/knife-asset-inventory-20261020/Knife_Comparison.blend`
with 16 numbered collections and five packed albedo textures; reopened and
preview verified. The private README lists all archive paths. 01 is the current
world visual, 02 is the conventional `wpn_knive_01` equipment knife, 05 is the
first-person throwing knife. Includes static/dynamic utensils and a bonus axe
from the knife-prop folder. No pictured knuckle-guard trench knife was identified
in the standalone filename search; embedded player meshes are outside this
inventory. No game model was changed. Await selection before integration.

## Correction: actual trench knife found under macheta

Dustin supplied a downloaded `macheta.obj` / `wpn_sekach` model. Searching those
names found Redux `dynamic/hud/weapon/macheta/macheta.model` and
`dynamic/wpn/wpn_macheta.model`, both with 1,812 triangles and the requested
knuckle-guard design. The prior standalone knife-name inventory missed them.
A four-choice textured review is saved under
`Builds/trench-knife-inspection-20261020/Downloaded_Knife_Review.blend`: download
01, native first-person 02, native world 03, Miller attachment 04. Three packed
albedos and four collections verified by reopening. No source/model/game
replacement made yet. Download license document absent; private inspection
is not evidence of public redistribution rights. Native game extraction is
available for the selected design.

## C122 selected first-person visual installed

Dustin approved first-person choice 02. The installed melee visual now uses
`dynamic/hud/weapon/macheta/macheta.model`, source SHA256
`C166751726F88905D7DD7A8E622C58BD783F84A84FD7CC99B1674F41754B7390`.
Both opaque parts remain, combined into one existing equipment draw: 1857
vertices / 5436 indices, original wpn34_4knifes atlas and bump. No downloaded
model was included. Full native coordinates and both material surfaces retained;
the established equipment shader adapter is used, not native shader parity.

The wooden-grip part bounds are (58,-26,-42)..(355,25,53), in packed units.
Its exact centre is registered to the previously accepted closed-hand palm
centre. Its stored mount handle centre is unchanged, so saved body/arm placements
do not move the grip. Grab bounds use this actual wooden grip rather than the
blade or guard. Blade travel endpoints are native (-1,-.5,-20) and (-821,0,55),
scaled by 3/8192; existing motion/damage/stealth logic is unchanged.

All 55 C++ suites pass, including 1619 melee checks and new independent
palm/mount-centre and wood-bounds contracts. Hardware and WARP resource/state
checks pass (257 each); release binary/source audits pass. Offline full-close
left hand has 109 triangle intersection pairs with the thicker handle/guard;
render inspection shows the guard on the finger side, but finger fit is not
perfect. Existing profiles were preserved. User was informed before deployment.
No game/runtime launch was done; new visual and reach need headset review.

Candidate, exact installed hashes, fresh paired C121 backup plus its old assets,
source seal, grip measurements/previews and installation receipt are under
`Builds/first-person-melee-20261020`. Never mix old/new DLL and geometry packages.
User layout/settings remained hash-identical.

# VR hands, IK and physical equipment release closeout

> October 24 follow-up: [accepted weapon collision / C25 closeout](HANDOFF_WEAPON_COLLISION_RELEASE_2026-10-24.md)
> supersedes this document's installed-build and missing-collision statements.
> The October 6-21 integration details below remain historical context.

This is the current handoff for the integrated October 6–21 work. It supersedes
older **installed-state**, default-off, missing-feature and pending-calibration
statements in the subsystem notes. Those notes remain evidence/history, not
instructions to restore an old build. Dustin authorized cleanup, embedding,
handoff, local commit and merge. No push, upload or public release was requested.

## Current installation and recovery

- Checkout: `D:/Projects/Metro2033ReduxVR-Public`. The earlier C: location was
  migrated; do not create another checkout or restore files into an old C: copy.
- Game: `H:/Games/Steam/steamapps/common/Metro 2033 Redux`.
- Native executable: Windows x64 Steam 1.0.0.3, SHA-256
  `183EF65212E351C55A2832C3F3C8B04616B153697913D33B1E27683163F14E15`.
- Clean installed C127: `Builds/release-closeout-20261021/candidates/c127-release-closeout-02`.
- DLL: `F8564143ECFD52B6ECA703B8F59AA945A07EB9DA5336227DA8A83BCD569BCCC0`.
- PDB: `A68753E7AE8C5457E8DA4E8D4BBEB936138DECC95AA96542F710C93E57513997`.
- Previous installed C126: DLL
  `A07D4970C20565C82190ED2E26C694E1066B073A4B2DFF2BE77403A0DB349CD7`, PDB
  `FAAB58383CA988DD0060431F705D05AE2729A16A4797957E714C94276452961A`.

The closeout folder preserves a fresh 43-file pre-cleanup snapshot, C126 pair,
source snapshot, asset hashes, build source seal, tests and archive manifests.
`installed.json` records the installed pair, 31 unchanged protected files and
155 unchanged required runtime resources. Twenty-six redundant calibration,
backup, shader-dump, old log and unused prototype/metadata files were archived
reversibly. No save, normal controller binding or personal menu setting was reset.

**Normal SteamVR was started during this background task and remains the user's
session.** Its live LastKnown/DesktopUI/GpuSpeed/dashboard settings changed on
their own. They were preserved; the older snapshot was not restored. No game or
private runtime was launched for cleanup. Do not close that session on the basis
of this handoff. The cleaned build has not received a separate headset test.

For regression recovery, close Metro and use the reviewed
`Builds/release-closeout-20261021/restore-closeout.ps1`. It restores the C126 pair
and five saved calibration overrides, refuses to overwrite newer differing files, and does not
restore saves or SteamVR settings. Restoring only the old DLL without its removed
calibration overrides would lose the user's former effective defaults. Do not
rerun an older task's complete save/settings restoration over later user progress.

Final local source/merge identifiers are recorded in that folder's
`git-closeout.json`. The branch is `codex/weapon-locomotion-bob`; its history
includes the prior hand, holster, throwable, IK, arm-equipment and melee branches.

## Integrated behavior and acceptance

### Hands and controller alignment

Free hands have articulated fingers and authored open/closed endpoints. Grip
pressure closes them proportionally when a populated analog grip signal exists;
digital-only or unpopulated bindings retain a usable digital fallback. Trigger
input controls the index finger. Held equipment uses its measured finger/grip
pose rather than a generic fist.

Hands use cached runtime named attachment/palm components instead of startup
orientation anchors and personal offsets being treated as hardware alignment.
The corrected hand frame was physically accepted by Dustin. Gun alignment is a
separate common aim-frame correction about the grasp point, using each weapon's
native grip reference. The Advanced menu adjusts all guns together. The accepted
common pitch is -5.40 degrees; its exact saved float32 radians are embedded.
Calibration remains available for personal fit. Named components and fallbacks
are shared across controllers; this is not proof every PCVR driver is correct.

See [analog hands](HANDOFF_ANALOG_HANDS_2026-10-06.md),
[free right hand](FREE_RIGHT_HAND_ROTATION_2026-10-11.md), and
[controller and gun frames](CONTROLLER_GRIP_ATTACHMENTS_2026-10-12.md).

### Holstering and either-hand equipment

Right grip near the right side of the head/shoulder holsters or draws the native
weapon. Entering the eligible region gives a haptic indication. The old right-grip
grenade/knife selection was freed. Holstering provides a normal right hand outside
towns. Mask, filter, syringe, throwables and melee can use an available right hand;
an equipped gun continues to own that hand. The syringe has a fixed anatomical
right-hand grip with its needle pointing down, and can inject into the left hand.
Native injury/inventory restrictions remain.

Charger and lighter retain their specialized native hand/action ownership.
The right hand charges the left-held charger. The lighter remains visible and
usable through weapon holstering; the empty-primary native lighter path was
fixed separately. Moving an item's stored mount does not redefine its native
operating hand.

See [holster/shared grabs](WEAPON_HOLSTER_DEVELOPMENT_2026-10-07.md) and the later
accepted C117/C119 records in `AI_HANDOFF.md`.

### Grenades, throwing knives and fuse effects

Stored grenades are individual representative models with native stock counts
on their sides; knives use one representative holder. There is no grenade pouch
or one model per inventory unit. An available hand grips the item, carries it
while grip is held, and releases it using the accepted head-aimed native throw.
The arm performs the throw gesture; Metro supplies strength, arc, spread and
projectile physics. This is not the earlier custom velocity/spin implementation.
That investigation is preserved at `3e05ef4` on
`codex/physical-throwables-checkpoint-20261010`.

A grenade can be prepared with the holding hand's trigger or by touching its
wick to the sustained lighter flame. Trigger preparation remains available.
Full wick/flame contact, stock reservation, cancellation and release share the
existing native transaction. The visible burning fuse is an armed-state cue;
the native grenade is not cooked in the hand. Unprepared returns and menu
cancellation do not spend inventory.

The held fuse uses Metro's native effect. Only the flat component Dustin circled
was removed; the retained spark tuft is centered on the measured wick tip and
the other requested particles remain. C125 distinguishes the actual current
lighter core/glow/transition uploads from grenade/world particles, keeping
sparks on the wick while the lighter is out. Dustin accepted that separation.

See [head-aimed throwing](HEAD_AIMED_THROWABLES_DEVELOPMENT_2026-10-10.md),
[palm pickup correction](KNIFE_PICKUP_CALIBRATION_FIX_2026-10-10.md),
[native fuse components](NATIVE_FUSE_COMPONENT_PLACEMENT_2026-10-11.md),
[lighter ignition](LIGHTER_GRENADE_IGNITION_2026-10-20.md), and
[particle separation](LIGHTER_WICK_PARTICLE_ROUTING_2026-10-21.md).

### IK arms, outfits, watch and attached equipment

IK covers native normal, prologue/heavy, post-Armory and Ranger outfits with
their own sleeves/gloves. Both shoulders share the accepted paired fit; the
prologue has its additional backward trim. The reach solver preserves the hand
target, uses the measured clavicle range, and stretches segments when necessary.
Twist singularities retain continuity. The separately traced right-arm dropout
was caused by a legacy support transform mismatch; its captured-pose fix was
physically accepted. Do not replace it with a tracking-loss explanation.

The watch follows the sleeve/forearm mount rather than independent wrist flex.
The Ranger casing has its measured outward clearance. Menu and pause visual
continuity, including the holstered right-hand palette, were corrected. Actions
remain blocked while menus/calibration own input.

Knives default to the accepted left forearm position and follow a completed arm
frame captured before wrist pronation. Rolling the controller does not spin the
holder around the arm. Body > Equipment Placement can move supported items
between Body, Left Arm and Right Arm. Select PLACE ON, enable placement, close
the menu, pick with either grip, move/rotate, then press the same grip again to
save. Arm destinations choose the closest upper/forearm segment. Grabs, visuals,
counts and outlines share the mount. IK-off retains the body fallback.

See [IK development](IK_ARMS_DEVELOPMENT_2026-10-13.md),
[outfit/reach/watch checks](IK_ARMS_TEST_2026-10-14.md),
[arm knives](LEFT_ARM_KNIVES_2026-10-17.md), and
[general equipment mounts](EQUIPMENT_MOUNTS_2026-10-20.md).

### Regular melee knife

The regular knife is separate from throwing knives and defaults to the right
thigh. Either free hand can grip it; release stows it. Physical swings/stabs
submit the native collision/damage path with one hit per qualified stroke and
bounded re-arm/cancellation. Native right-stick melee remains a fallback.
Dustin reported that physical melee and stealth takedowns work. There is no
new custom enemy-awareness or unconditional rear instant-kill classifier.

The selected first-person trench knife is the game's native `macheta` mesh,
with wooden handle and knuckle guard. The downloaded model helped identify it;
the downloaded OBJ is not the installed asset. The measured handle grip, blade
sweep and pickup bounds use the actual larger mesh. Held finger/guard clipping
was disclosed in the C122 notes and remains a possible refinement.
See [melee evidence and later acceptance](PHYSICAL_MELEE_KNIFE_2026-10-20.md) and
the C122 entry in `AI_HANDOFF.md` for the superseding mesh selection.

### Weapon locomotion bob

C126 added one shared native HUD adapter that quiets the named `move_speed`
input in both gun and native-hand visual graphs through deferred skin evaluation.
The native producer republishes actual movement next update. It does not change
player movement, controller poses or individual weapon calibration. Three guns,
switching and Duplet fire/reload were privately checked. Other idle/action and
transition motion remains. Dustin authorized release closeout; no separate
physical-headset bob recording is claimed. See
[weapon locomotion evidence](WEAPON_LOCOMOTION_BOB_2026-10-21.md).

## Cleanup, embedding and reproducibility

The temporary shoulder drag UI, input owner, file loading/saving and reset API
were retired. The paired fit is compiled in; the supported Body shoulder-height
trim remains. Equipment placement, grab-area sizing, common gun adjustment and
personal hand adjustments are product controls and remain available.

Exact installed syringe/lighter body matrices, the stored lighter arm chart and
the older left-hand fallback are now embedded. Shoulder fit, left-arm knife and
other stored placements already matched; the common gun angle was encoded as
the exact saved radians to avoid a four-ULP conversion difference. Compiled tests
compare actual default body targets/segments/arm matrices and the rebuilt gun
correction with independent recorded files. Removing the now-redundant overrides
does not add a second correction or erase personalization from `vr_menu_settings`.
The melee slot retains its existing default because the recorded v3 layout has
nine items and predates that slot. Future user changes still save normally.

Plain x64 Release/Zip Release enables the accepted articulated hands, named
controller poses, grip hands, IK, holster, shared grabs, physical/head-aimed
throwables and equipment. Harness, IK diagnostics, healing/pickup/crash traces,
gas-mask capture and native throw trial remain off. Compiler metadata confirms
the same nine feature defines as installed C126 without manual feature flags.
The binary audit now rejects 41 diagnostic markers, including temporary shoulder
controls and healing traces. Normal actionable compatibility warnings remain.

No core IK/aim/throw/melee/fuse arithmetic was redesigned for cleanup. Removed
shoulder drag work is absent from the frequent path. No new camera, target,
surface, readback, physics query, device search or per-frame diagnostic was added.
No new FPS/frame-time or hardware comparison is claimed.

Packaging now explicitly lists **155 equipment resources**, including six
canonical charger instances, hand/finger rigs, the IK rig and throwable/count
resources previously missing from the list. `Packaging/Build-Package.ps1` stages
166 payload files including the wrapper/dependencies and six shader replacements.
It excludes personal settings, calibration files, reports and captures. The
unused grenade-holder prototype and three metadata JSON files are archived.
All 155 actual required files are unchanged. The earlier October 5 cleanup
mistakenly archived charger instances: do not repeat that mistake.

Game-derived assets stay outside Git. The optional custom healing audio has its
own archive/catalogue receipt and is not folded into this package. A local
staging package and installer tests do not authorize distribution or establish
a clean-machine runtime test.

## Verification and remaining limits

- Clean Release x64, sealed sources, matching DLL/PDB and 41-marker binary audit.
- All 58 C++ programs plus the self-contained Python/source/discovery suite pass.
  The gun mount suite covers 96 aim fixtures, 202,176 cases and 9,953,213 checks.
  Exact saved defaults and v1/v2/v3/v4 layout precedence are covered separately.
- Charger canonical input audit passes; this is asset validity, not render proof.
- Local package hashes and installer/install/uninstall simulation are recorded in
  the closeout folder. The package is private staging, not a published release.
- Cleanup itself was not game/headset-tested. Prior subsystem acceptance and
  private runtime measurements remain scoped to their recorded scenes/builds.
- AMD, all headset/driver combinations, all chapters/attachments, left-handed
  gameplay, nondefault world/weapon scale and extreme reach/garment clearance
  do not have exhaustive acceptance. Preserve the existing gates/fallbacks.
- Hand/weapon environment collision was discussed but was not implemented here.
  Existing viewmodel depth behavior remains. Full velocity-driven throwing is
  preserved research, not the selected live interaction.

Future work should begin from this installation and `main`, preserve a fresh
baseline, and use the subsystem evidence rather than reviving rejected transforms
or asking Dustin to repeat already accepted tests without a concrete need.

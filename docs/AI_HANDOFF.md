## Maintainer support and tooling

Start with the [portable maintainer and AI support handoff](MAINTAINER_SUPPORT_HANDOFF_2026-12-07.md)
for Beta 2 player triage, release fingerprints, source navigation, verification,
local recovery, and build and packaging procedures.
Its [Current local work](MAINTAINER_SUPPORT_HANDOFF_2026-12-07.md#current-local-work)
section tracks the Beta 2 fixes branch, installed candidate, rollback, and open
verification. Update that section as each work session progresses.

## Current Legacy baseline — December 7, 2026

Start with [the Beta 2 handoff](HANDOFF_BETA_2_2026-12-07.md) and the
[December 6 integration](HANDOFF_PRE_RELEASE_BUGS_2026-12-06.md) for the
release state, embedded assets, packaging, verification, and rollback.

## Historical Legacy baseline — November 10, 2026

Start with [the consolidated miscellaneous-fixes closeout](HANDOFF_LEGACY_MISC_RELEASE_2026-11-10.md)
and [the final charger/filter correction](LEFT_HANDED_CHARGER_FILTER_2026-11-10.md).
The closeout records the full chat, installed correction-05, diagnostic cleanup,
embedded defaults, local branch integration, rollback and verification limits.
VR prompts remain a disabled prototype; other Quality presets and live handedness
are deferred. Older installed/session statements below are historical.

## Previous Legacy baseline — November 6, 2026

Start with [the manual reload release handoff](HANDOFF_MANUAL_RELOAD_RELEASE_2026-11-06.md).
Local `main` now includes the manual reload work and associated Legacy fixes.
The notes below are historical. Next-Gen remains parked.

## Current direction — Legacy active; Next-Gen parked, 2026-10-26

Start with [the Legacy continuation and Next-Gen preservation handoff](HANDOFF_LEGACY_ACTIVE_NEXTGEN_PARKED_2026-10-26.md).
Dustin parked Next-Gen indefinitely and asked to continue Legacy. The active
Legacy branch is `codex/legacy-maintenance`, based on the C25 `main` release.
Next-Gen source/evidence are preserved separately; do not resume without a new
explicit request. NG55 failed brief physical-headset rendering acceptance with
blur and substantial pop-in/out. Earlier claims that rendering was complete
overstated simulator evidence. Preserve the user's testing session.

## Accepted C24 / C25 weapon collision release closeout — 2026-10-24

Start with [the detailed October 24 release handoff](HANDOFF_WEAPON_COLLISION_RELEASE_2026-10-24.md).
Dustin accepted C24's collision and minor-swing knife feel. C25 preserves that
gameplay and removes shader dumps and temporary present-step traces. Its exact
binary hashes, tests, cleanup/archive receipts, rollback and local Git merge
record are documented there. No push/publication is authorized. Older installed
states below are historical. SteamVR remains Dustin's session; do not reset it.

Knife contact requires only 1 cm of physical arm travel, with no minimum speed;
withdrawal is not a new stab. The lower-crate cooked-mesh supplement, scoped
native triangle correction, sliding budget scheduling, world depth and bounded
sleeve twist remain. Required geometry/assets are packaged; accepted calibration
defaults are embedded and verified. Private native probes never ship.

Permanent testing ownership is saved in Dustin's global AGENTS.md: reproduce
and test autonomously by default; he tests only when he explicitly offers.
When he offers, implement, automate relevant checks, install with a backup and
hand off promptly. Preserve his active test session. Do not ask him to reproduce
known failures or keep running simulator acceptance after implementation.

## Previous C18 knife entry, sleeve twist and overlap recovery - 2026-10-23

Read [the current collision handoff](HANDOFF_WEAPON_COLLISION_TEST_2026-10-22.md)
first. C18 is installed and enabled on `codex/weapon-collision`; it supersedes
the C16/C127 installed-state statements below. The knife-holding hand/grip/blade
ignore verified NPCs while retaining scenery collision. Bounded sleeve twist
prevents accumulated winding; a measured, budgeted native MTD retry addresses
zero-depth overlap traps. The lower-crate mesh implementation is retained.
Release/alternate builds, the full source test suite, actual native filter and
damage controls, both-arm/both-eye wrist checks, scenery contact/withdrawal and
clean timing controls passed. See the handoff for exact evidence and limits.
The test game and isolated runtime are closed, normal settings/saves preserved,
and C18 remains installed for physical Galaxy XR/SteamVR acceptance. No push or
publication was performed. Private evidence/backups are under
`Builds/stealth-knife-arm-20261023`; do not load older-RVA diagnostic hooks into C18.

## Previous C16 weapon collision follow-up - 2026-10-23

Read [the collision handoff](HANDOFF_WEAPON_COLLISION_TEST_2026-10-22.md) first
for the current installed build, lower-crate diagnosis, cache/fallback fixes,
clean runtime checks, blade damage evidence, performance limits and rollback.
C16 supersedes the C127 installed-state statements below. The source remains on
`codex/weapon-collision`; this is a local candidate, with no push/publication.
Physical Galaxy XR/SteamVR acceptance remains necessary. Normal settings/saves
are preserved; private simulator runtime and test game are closed at closeout.

## C127 release closeout — 2026-10-21

Start [the integrated handoff](HANDOFF_VR_INTERACTIONS_RELEASE_2026-10-21.md).
It covers the October 6–21 hands, holster/shared grabs, head-aimed throwables,
native fuse/lighter ignition, outfit IK/watch, shared gun alignment/right-arm
dropout fix, arm equipment, first-person melee knife and weapon-bob work.
Older installed-state/default-off/pending-calibration notes below are history.

Dustin authorized cleanup, embedding, handoff, local commit and merge. Installed
clean Release C127 from Builds/release-closeout-20261021/candidates/c127-release-closeout-02:
DLL F8564143ECFD52B6ECA703B8F59AA945A07EB9DA5336227DA8A83BCD569BCCC0;
PDB A68753E7AE8C5457E8DA4E8D4BBEB936138DECC95AA96542F710C93E57513997.
Temporary shoulder dragging/file override/API removed; supported equipment,
grab-area, height-trim and hand/common-gun controls retained. Current effective
body/arm, legacy hand, paired shoulder and exact gun angle defaults embedded.
Plain Release/Zip Release now enables the same nine feature defines as C126;
diagnostics, captures, native trial and harness stay off. No core runtime
geometry/aim/throw/melee/fuse redesign or new performance claim.

All58 C++ programs, self-contained Python/source/discovery suite, 41-marker
binary audit and local installer simulations pass. Required runtime manifest
expanded from95 to155 files, including the six canonical charger instances;
166-file payload excludes captures/personal settings. Assets are hash-unchanged.
Fresh43-file/source baseline and26 reversible archived files are in the closeout
folder. C126 rollback helper restores only its binary pair/five saved calibration
overrides and protects newer files; never restore an old task's saves.

No game/private runtime launched for cleanup; it has no separate headset retest.
The user's normal SteamVR started during background work and was preserved,
including its changing live settings. Do not close it. Saves/menu settings were
not reset. Final local commits/merge and private package metadata are recorded in
git-closeout.json in the closeout folder. No publishing/push was authorized.

## C126 installed: universal weapon movement animation suppression — 2026-10-21

Dustin accepted C125 and asked to remove walking/running gun bob. One guarded
native HUD update adapter quiets the named move_speed input in both gun and
native hand visual graphs through deferred skin evaluation. The native producer
republishes actual movement next update. No per-weapon offset, controller profile,
gameplay velocity, calibration, IK, equipment or particle change. Two cached
asset parameter records; no per-frame scans/allocations/logging/GPU work.

Release/source seal, all56 existing C++ suites and36-marker release audit pass.
Fresh private installed C126 observations: real movement, incoming speed up to
6.86375 and visual output0 on Duplet/Bastard/revolver after inventory switches.
Duplet fire/reload confirmed by ammo21->20, loaded2. Native movement cycle
removed in sampled steady traces; idle/action/transition motion is retained.
Other outfits/all attachments were not runtime-retested; headset acceptance
pending. Do not call static checks or the sampled CPU composition headset proof.

Installed Builds/weapon-locomotion-bob-20261021/candidates/c126-native-visual-movement-01.
DLL A07D4970C20565C82190ED2E26C694E1066B073A4B2DFF2BE77403A0DB349CD7.
PDB FAAB58383CA988DD0060431F705D05AE2729A16A4797957E714C94276452961A.
Fresh C125 backup and41 protected files restored/hash-verified; owned private
Metro/SteamVR closed, normal registry/settings restored. Candidate left installed
and enabled. See WEAPON_LOCOMOTION_BOB_2026-10-21.md and task receipts for exact
native boundary, excluded tests and rollback. No publishing.

## C125 lighter / grenade particle separation — 2026-10-21

Dustin reported grenade sparks moved to the lighter when it was out. Reproduced
on C124: shader/layout/viewmodel-pass identity falsely admitted fuse/world
particles to the lighter pivot. C125 qualifies the CURRENT CB10 CPU upload's
atlas/flags/velocity before reparenting. Measured lighter core/glow/transition
retained; grenade sparks/smoke and world effects use normal native stereo.
No wick, hand, IK, gun, layout, native fuse or throw transform changed.
All56 C++ suites,507 ignition/routing checks, sealed release build and36-name
audit pass. Fresh private Metro: both items out, trigger ignition, separated
hand movement, wick sparks and independent lighter flame pass. Material trace
confirms correct selection. Contact ignition with trigger0 and cancellation
pass; stock unchanged. Private left-role-loss runs excluded from coexistence
claim; restart recovered roles, no mod/normal-driver input change.
Candidate Builds/lighter-wick-render-20261021/candidates/c125-lighter-particle-routing-01.
DLL37E26EA80393611B2DCC5BD41B6C84B79B9D8745DC3E9A45514DEC789F04B11A.
See LIGHTER_WICK_PARTICLE_ROUTING_2026-10-21.md and task receipts for installation,
protected-file restoration and remaining headset acceptance. C124 history below.

## C124 lighter contact correction — 2026-10-21

C123 endpoint/dwell design failed Dustin's expected interaction. He clarified
any flame part touching any wick part should ignite. New C124 full wick envelope
versus native animated flame quad, first-contact ignition; trigger retained.
Measured native particle layout/profile; CPU mirrors original VS and accepted GS
pivot. No new GPU readbacks/resources/physics queries. All56 suites,444 ignition
checks, native VS hardware+WARP2304-coordinate comparison(error0), release audit
and source seal pass. Private Metro regular-grenade mid-wick contact armed with
right trigger0; old endpoints9.15cm apart. Far did not arm. Pause cancelled with
no stock loss. Trigger/native release still succeeds, stock decrements once.
Sticky/incendiary geometry automated only; headset acceptance pending.
Candidate c124-full-wick-flame-03 in Builds/lighter-grenade-ignition-20261020.
DLL4BC0DDFD5B3C787C17751E381794D223223610C9AE7803857BFA7B35927A66C0.
See LIGHTER_GRENADE_IGNITION_2026-10-20.md and task receipts for final installation,
protected-file restoration and runtime ownership. C123 notes below are historical.

## C123 installed: lighter can ignite held grenades (2026-10-20)

Dustin accepted C122 (first-person trench knife works great), then requested
lighting grenades with the lighter while retaining right-trigger ignition.
Branch codex/lighter-grenade-ignition. Added short physical contact (3cm/150ms)
from the actual sustained lighter core's rendered/calibrated flame base to
the same distal wick tips used by the native held-fuse visual. Lighter left,
grenade right; regular/sticky/incendiary. Body-stored items cannot light.
Both methods use the existing Arm event/haptic/native visual and release path.
No simulated trigger edges, additional queries/readbacks or native actor/timer
changes. All56 C++ suites pass (ignition1436 checks), source/release audit pass.

Installed Builds/lighter-grenade-ignition-20261020/candidates/c123-lighter-fuse-ignition-01.
DLL 3442EC75F1770FDDCCDE6D4425485B77A7349E2FBB978D250961AE87C4DEFAFE;
PDB FAE58C3DCF0C939BB45109674B35309E8B88DEE7F924688C76A05769108DD7C7.
Fresh C122 backup and settings manifest in same folder; installed.json confirms
paired install and eight settings files unchanged. Existing SteamVR preserved,
Metro not launched. ACTUAL new lighter contact is not runtime/headset verified;
user testing is the next dependency. Preserve the active session on feedback.
See LIGHTER_GRENADE_IGNITION_2026-10-20.md for source/coordinates and limits.

## C122 installed: selected first-person trench knife (2026-10-20)

Dustin approved choice 02, first-person macheta. Installed candidate
Builds/first-person-melee-20261020/candidates/c122-first-person-trench-knife-01.
DLL 8C70349160D17DAACFD381BA59009346A9F0EF00B417BF54221026841FD3E571;
PDB 55F7F1E40394AF6C0A1EE23F67C9938BD4CF457F00114C728F3138288083836C.
Both native opaque LOD0 parts retained: 1857 vertices, 5436 indices, one existing
equipment draw; original shared knife atlas and bump. Exact wooden-grip part
centre (206.5,-.5,5.5) registered to the accepted palm centre. Stored handle
centre remains (0,299.5,4.5)*3/8192, preserving saved body/arm placement. Pickup
bounds now surround the actual wooden grip; sweep uses the actual longer blade.
Native melee, stealth path, motion thresholds, holding state and finger profiles
are byte-unchanged. New native frame orientation accounts for blade direction -X.

All55 C++ suites pass (melee1619 checks); D3D hardware and WARP asset load/state
checks257 each; release binary36-name audit passes. Offline closed-hand renders
inspected. The thicker handle/guard has intersections with the existing held
finger mesh (109 triangle pairs in full-close LEFT static check); no zero-clipping
claim. Guard is on finger side; the alternative 180-degree orientation was
measured and rejected. Finger-pose refinement and actual headset appearance
remain to test; no game or SteamVR launched during this change. User was told
about the finger intersections before installation.

Fresh paired C121 binary, all old melee assets and user configuration preserved
in Builds/first-person-melee-20261020/baseline.json + baseline/. Installation
receipt installed.json verifies every copied file and unchanged settings/layout.
Do not roll back DLL without matching its asset geometry; counts changed.
Native game-derived outputs remain private. Do not use the downloaded OBJ.

## Trench knife found under macheta — supersedes knife-only inventory (2026-10-20)

Dustin selected a downloaded Sketchfab OBJ under Downloads/knife-metro-2033-redux.
Its object/texture names wpn_sekach and macheta led to the actual Redux models:
content/meshes/dynamic/hud/weapon/macheta/macheta.model (1857 vertices in two
parts, 1812 triangles) and dynamic/wpn/wpn_macheta.model (1865 vertices, 1812
triangles). Both visibly have the requested wooden grip and knuckle guard.
The earlier filename inventory missed these because it searched knife/knive,
not macheta. Do not claim that the pictured design is absent from Redux.

Private Blender review: Builds/trench-knife-inspection-20261020/Downloaded_Knife_Review.blend
and preview.png. 01=download, 02=native first-person, 03=native world, 04=Miller
attachment. Original textured geometry, equal-size display only; all three
albedos packed and reopen verified. Download OBJ: 1075 vertices / 1812 triangles,
missing MTL; supplied albedo assigned explicitly. Bump is not recreated.
The design matches visually; no exact vertex/topology-equivalence claim.
Download archive includes no license file; no public redistribution approved.
Native sources/extraction receipts/audits are local. No game changes yet;
existing instruction is to inspect/approve Blender results before integration.
Next integrate the selected trench knife with measured handle/grip, correct
blade sweep/contact bounds and unchanged accepted melee/stealth behavior.

## Knife Blender comparison ready — 2026-10-20

User requested the same numbered Blender selection as the gas masks. Prepared
Builds/knife-asset-inventory-20261020/Knife_Comparison.blend, comparison_preview.png
and README.md. 16 numbered collections: 15 knife/holder entries plus one axe.
All five original albedo textures packed; reopen verified. 01=current world
melee visual, 02=wpn_knive_01 combat knife, 05=first-person throwing knife.
No standalone entry matches the supplied knuckle-guard trench knife. Full
filename-based inventory does not rule out geometry embedded in other models.
Display rotations/scales are inspection-only; no game changes or model swap.
Reusable builder: Tools/preview_knife_models_blender.py. Await user selection.

## Latest user result — 2026-10-20

Dustin confirms physical melee and stealth takedowns work well. Preserve the
installed C121 behavior. Current question is whether the pictured knuckle-guard
trench knife exists as an alternative visual. No model swap is authorized or
installed in this follow-up; existing visual is the low-detail world knife.
The earlier pending-validation text below predates this user result.

# C121 physical melee knife prototype installed (2026-10-20)

Continues accepted C119 on `codex/physical-melee-knife`. Regular melee knife
at the right thigh, either free hand holds grip to draw, release to stow.
Existing Body placement can move it to the body/either arm. Physical strikes
submit the real native ordinary knife collision/damage path without starting
the swipe animation. One impact per stroke; slow briefly between strikes.

**Enemy damage and animation-free rear stealth kills are not proven.** No new
unaware/rear takedown classification is implemented. Dustin will test enemies
later tonight; ordinary damage/reactions and grip feel are the next dependency.
Do not describe floor tests as an enemy or stealth test.

Details, usage, measured native coordinate staging, one unexplained first
startup exit, limits and recovery:
[PHYSICAL_MELEE_KNIFE_2026-10-20.md](PHYSICAL_MELEE_KNIFE_2026-10-20.md).
All 55 C++ suites passed. Private runtime verified either-hand body pickup,
placement onto left forearm and reload, pickup from that arm, and two floor
swings producing exactly two native impacts without a player swipe animation.
No controller/vendor transforms or accepted IK/gun alignment were changed.

Final candidate: Builds/physical-melee-20261020/candidates/c121-melee-world-identity-03.
DLL SHA256: 0108F1D6A4A986F087E4EE3CBFCCA7410A2C531AA6F58766A3FED91BE687AA62.
Fresh C119 backup and protected save/settings manifest: same task folder
runtime-baseline.json. restore.ps1 preserves candidate DLL/PDB while restoring
all original user state; restored.json is the completion receipt. Temporary
private v4 arm layout is archived, not a new default. Original v3 user layout
retains its nine exact placements and initializes only the new regular knife.
Game-derived payload stays local. No publication/push.

---

# C119 installed: equipment on body or either arm (2026-10-20)

Dustin accepted C117 holstered lighter use, then authorized movable equipment
between the body and either arm. Continued from be2565d on
`codex/equipment-arm-targets`. Usage, persistence, measured render-lifetime root
cause, installed hashes and validation limits:
[EQUIPMENT_MOUNTS_2026-10-20.md](EQUIPMENT_MOUNTS_2026-10-20.md).

Body tab: PLACE ON = Keep Current Mount / Body / Left Arm / Right Arm. Enable
Equipment Placement, close menu, either grip picks up, move/rotate, fresh press
of that same grip saves. Arm destinations choose the closest upper/forearm
segment of the selected side. Existing layouts and accepted knife placement are
preserved; unified v3 storage is written only on explicit save/reset. Models,
contacts, counts and outlines share the mount. IK-off retains body fallback.

All 54 C++ programs pass; attachment suite 83,915 checks; expanded layout suite
124,764 comparisons. Private Release runtime verified body/arm and arm/arm
transfers with both controllers, native lighter grab/stow from right arm while
holstered, right-hand knife pickup from left arm, menu cancellation and identical
layout reload across a full Metro restart. C119 fixes a measured shared-cache
invalidation when opening the VR menu while holstered. Headset feel, garment
clearance and all-outfit/hardware coverage remain unverified.

Installed: Builds/equipment-arm-targets-20261020/candidates/c119-equipment-scene-lifetime-01.
DLL SHA256: 7BD761185A87555D88A0E23B67C61EC14B3769CBB978403F125178A951106DA9.
IK/shared grabs/physical throwables enabled; diagnostics/native trial/harness OFF.
Runtime source seal matches installed build. Private Metro/SteamVR closed;
42 original settings/save paths restored and hash-verified from this task's fresh
baseline. Original user placements restored; Equipment Placement initially OFF.
No push/publication. Ready for Dustin to use the placement menu normally.

---


# C113 installed: body lighter remains visible when holstered (2026-10-19)

Dustin accepted C112's stable arm knives, then reported that holstering the gun
hides the body lighter. Continued codex/left-arm-knife-holder from 82f11f2.
No push/publication. The accepted knife default/stabilization, IK, watch, gun
alignment and other equipment render paths are unchanged.

Installed Release x64 candidate:
Builds/lighter-holster-20261019/candidates/c113-lighter-holster-02
DLL SHA256: 9A952F1CAA66744844E494585B65A7A4F6BF0F66E8C8D875D9B5FAD812129327
PDB SHA256: 784F94FC7BFD89515B3D7B0E4F62A612704DB33F9F5B36FC20FA955A0FAFDBD6
Same enabled feature flags as C112; native trial/diagnostics/harness OFF.

Root cause (SOURCE + LIVE): ReadLighterOut rejected kind>3. Holstering correctly
sets completed and pending primary kind/state to FFFF/FF, so the lighter became
unknown and GetLighterVisualTransform hid the closed copy. Confirmed on the exact
C112 baseline: armed kind/state 1/1, known=1/out=0; holstered both FFFF/FF,
known=0/out=0. This was an existing visibility omission, not a knife regression.

LighterVisual::EmptyPrimaryStowed now recognises only the fully completed AND
pending FFFF/FF records. ReadLighterOut returns known stowed for that case, while
separately returning itemAvailable=false. Both input admission and queued action
dispatch still require a native item. This preserves the existing inability to
open a lighter with an empty primary slot; the user requested visibility, not a
new holstered-lighter interaction. Invalid and transition records still fail.
Equipped and journal lookups, native action restrictions and recent-native-draw
suppression are unchanged. No renderer, transform, resource, search, allocation,
per-frame diagnostic or GPU readback changes.

Verification:
- CPU: 256 existing lighter ownership/menu/journal checks plus 29 empty-slot /
  transition checks; existing 80 shared input and 22 visual-boundary checks pass.
- Release x64 builds; all sealed runtime source hashes match installed candidate.
- LIVE private null-HMD/MetroSim, fresh current Lost Tunnels checkpoint, normal
  outfit: C113 known=1/out=0 before AND after holstering. Reviewed matched body
  views: the closed lighter is now present when holstered.
- Drawing -> native left-body lighter acquisition -> open lighter/flame -> torso
  stow -> second holster all pass. 220 coherent open-state samples in the bounded
  grab trace. No visual/headset-feel claim beyond private compositor images.

Private Metro and SteamVR closed. Fresh pre-test saves, user calibrations and
normal OpenVR/SteamVR settings restored and hash-verified; candidate remains
installed. Builds/lighter-holster-20261019/runtime-baseline preserves the previous
working DLL/PDB and current user state. See restored.json/final-verification.json
for protected path count, runtime-results.json for native state observations and
LIGHTER_VISUAL_EQUIPMENT_2026-09-29.md for the maintained feature notes.

Next: Dustin can launch normally to confirm body visibility in his headset.

---

# C112 installed: approved knife default and stable arm mount (2026-10-19)

Dustin approved the currently saved arm knife placement as the embedded default
and requested that controller/wrist rotation stop rolling the holder around the
arm. Continued codex/left-arm-knife-holder from 4b041a1a47c26387480d636b685da9e913d93311.
No publication or push. No changes to guns, watch or IK skinning.

Installed Release x64: Builds/arm-knife-default-20261019/candidates/c112-stable-arm-default-01.
DLL SHA256: 32B77CDAE141E3A738D9425A5DC10A3A47070585570B7CC1015157D1A39E2BCB
PDB SHA256: FCE5B99D45E57C6BDD3646B383548BA67E2961DF18C8D787A9B188115A2AF972
IK and the existing shared/physical throwable features remain enabled; native
throw trial, IK diagnostics and test harness remain OFF.

Root cause (SOURCE): NativeArmEquipment used targets[1], the middle forearm
deformer AFTER ArmForearmTwist06 distributed wrist pronation. Its orientation
and off-axis attachment position therefore rolled with the hand. NativeArmSolve
now captures the two LEFT equipment targets immediately after SolveSide and
before ApplySide. Publication remains gated by current-frame readyMask and
successful hand skinning. It still uses the same elbow/wrist endpoints, stretch,
epoch, reference, outfit and recenter identity. All render/count/grab/calibration
consumers continue to share this one mount. Sleeve/watch keep twisted targets.
This is an arm frame without wrist roll, not a fixed point on twisting cloth.
Existing v1 local coordinates are retained, with no guessed controller trim or
latched initial-controller pose. Cloth clearance remains user-calibratable.

ArmEquipmentDefault.h embeds the user's exact 12 saved float32 coefficients on
Forearm (segment 1), approved fixture Tools/fixtures/approved_vr_knife_arm_mount_2026-10-19.txt.
Missing files and Reset Placement use this default. The user's actual file is
preserved byte-for-byte; no private placement is left installed.

Verification (STATIC/CPU): ten focused C++ suites passed. The new shipping-solver
and pronation test passed 23,524 checks, including full wrist rolls at three arm
positions and bit-exact default comparison with the freshly backed-up user file.
All 98 sealed build source paths matched at completion. Existing external
NktHookLib debug-PDB link warnings only; Release x64 built successfully.

Verification (LIVE private Metro Dungeon/Late outfit, null HMD and MetroSim):
- Full wrist roll, controller translation adjusted from the measured anatomical
  wrist offset to keep the wrist stationary: 846 coherent samples; zero wrong
  equipment frames. Holder tracking position span <=5.97e-8 m; basis maximum
  component change 3.28e-7. Sleeve vs mount twist varied 6.58..173.42 degrees.
- Right-hand knife pickup/hold/throw: 361 held samples, both arms ready in all;
  native knife stock 5 -> 4, exactly one consumption.
- Holstered right-hand Equipment Placement: 244 owned samples with both arms
  ready; status 17 acquisition -> 18 saved. Reset Placement wrote the exact
  approved default. VR menu and native pause both had readyMask=3.
- Reviewed rendered wrist-roll, held knife and menu views. No headset comfort,
  cloth clearance or physical-controller validation claim is made.

Private Metro and SteamVR closed. All 42 protected non-binary paths match the
FRESH Oct 19 baseline (saves, calibration, normal OpenVR/SteamVR settings, etc.).
Candidate DLL/PDB remain installed. Receipts and read-only traces are in the
ignored Builds/arm-knife-default-20261019 directory; runtime-check.py records
fixed-wrist invariance and source/binary hashes remain there. The previous
working DLL/PDB and fresh current settings are in runtime-baseline/.

Next: Dustin's headset review of the stabilized mount and cloth clearance.
No further computer intervention is required before he launches normally.

---

# C111 installed: knife pickup, holstered calibration and menu arms (2026-10-18)

Dustin's 2026-10-17 23-56-29 recording showed four failures: knife acquisition,
missing IK sleeves in the VR menu, distorted holstered right hand during Equipment
Placement, and distorted right arm in native pause. Reproduced in his current
Dungeon checkpoint, native Late family 2. Continued codex/left-arm-knife-holder
from C108/e206ceb25b77b3d08e64bd0033a4ec386a8ef80a. No push/publication.

C111 Release x64 is installed in H:/Games/Steam/steamapps/common/Metro 2033 Redux.
DLL SHA256: 5F446592DBE2E7091BE2F7150C5990226001CD6EF5471B9B71214939E96E9031
PDB SHA256: 452DB67D9E971711609DC2100F393372C60865C487398883B8AC5F25AB0E87CF
IK remains enabled. Private Metro and SteamVR were closed. All 40 protected
non-binary paths match the NEW pre-test baseline, including the current Dungeon
autosave, personal calibration and normal OpenVR/SteamVR configuration. Private
arm fits were archived, so the user's original absent-file/default state remains.
Headset retest is pending; no further recording is required for that retest.

Evidence/rollback root, ignored and on D:
D:/Projects/Metro2033ReduxVR-Public/Builds/arm-knife-regressions-20261018/
runtime-baseline.json + runtime-baseline/ are the NEW October 18 baseline.
restore.ps1/restored.json protect the user files; do not rerun over a newer user
session. restore-baseline-build.ps1 restores the pre-task C108 DLL/PDB only, with
the game closed. candidates/c111-menu-knives-release-01 has the build, sealed
97 runtime source/rig hashes and logs. runtime-results.json summarizes checks.

Measured causes and fixes:
- NativeArmRequest and NativeArmSolve explicitly disabled IK for VRMenu::IsOpen.
  UpdateEquipmentBodyFrame also invalidated its body snapshot and epoch there.
  All three now continue current-frame visual publication in that menu. Existing
  gameplay/main-menu/authored/tracking/scale gates remain; no old-frame rendering
  fallback or relaxed rigidity check was introduced. Equipment actions still
  have their existing menu/calibration exclusions.
- GetFreeHandFingerCurls excluded VR menu, pause and equipment calibration. The
  late right-hand route depends on its successful anatomical palette remap, so
  that exclusion reverted the visible hand/parent and stopped publishing current
  contact bounds. Visual finger posing now continues in those modes, while
  charger/journal/authored ownership and input freshness retain their gates.
- A separate early return in ApplyFreeHandFingerPose applied the held throwable
  palette before setting sLateVisibleFreeRightFrame. Actual right knife pickup
  lasted one frame, then lost its physical reference and cancelled. C110's
  compile-time diagnostic cancellation record proved enabled=1, grip=1 but
  right hand valid/free=0. Free and holding rigs now use one common successful
  application/marker path. The marker still requires a valid remap and asset.
- The optional cancellation trace is behind METRO_IK_DIAGNOSTICS. That flag,
  native trial and harness are OFF in C111; the trace symbol is absent. No new
  release logging, device search, physics query, surface or GPU readback.

Runtime evidence (private simulated controllers, actual game/rendering):
- C108 baseline-placement-step00.png reproduces the holstered Late arm distortion.
  C109-holstered-placement and C109-open-menu show the corrected pose and sleeves;
  c109-pause02 also verifies native pause with actual pause state=1.
- C110 proves holstered right-grip arm placement acquisition, movement/rotation,
  and save (owner 1, statuses 17 then 18). An initial malformed numeric fixture
  was rejected and is NOT evidence of an interaction failure.
- FINAL C111 in Dungeon: c111-throw.jsonl has 320 held right-knife samples; all
  have both IK arms ready and a valid right reference. Move/hold/release consumed
  exactly one native knife: stock [5,5,5,5] -> [4,5,5,5], native consume ack=1.
  c111-throw-step02.png visibly shows the knife held in the right hand.
- FINAL C111 holstered placement: c111-placement.jsonl has 615 coherent samples,
  all with current right remap; owner 1 in 322 samples, followed by saved status
  18. c111-placed-fit.txt archives the actual saved arm-relative position/rotation.
- FINAL C111 Late VR menu and pause: readyMask=3, same-frame right remap, menu
  open=1 / native pause=1 respectively; c111-menu and c111-pause-view pixels agree.
- FINAL C111 normal outfit, Dead City: normal-menu and normal-pause have family=0,
  readyMask=3 and stagedFrame=flushedFrame=solve frame. Captures visibly retain
  both sleeves and the gun in the separate normal deferred rendering path.
- Startup data behind a loading screen and shoulder requests before gameplay
  entry were not counted as visible gameplay proof. Steam -applaunch 286690 was
  needed this session: direct EXE launches exited 53. Private vrserver log confirms
  the Steam game connected to the private MetroSim profile. No normal bindings
  or controller-specific offsets were changed.

Static verification: full Release build, ten existing focused C++ suites, native
articulation runtime endpoint/isolation tests, 6,426 controller-hand mount cases,
three late-palette remap tests, binary audit (36 development names absent),
git diff --check and unchanged 97-file source/rig seal passed. Existing linker
missing-PDB warnings only. Static checks are not runtime/headset proof.

Not claimed: physical-controller/headset acceptance, exhaustive whole-game or
Armory/Opening visual retests, GPU frame-time qualification. Accepted hand/gun
mount transforms, -5.40 shared gun pitch, shoulder defaults, watch, throws and
grenade/body layout are unchanged. Retest the reported four behaviors normally;
Equipment Placement must be OFF for ordinary knife acquisition/throwing.

---

# C108 installed: left IK arm knife holder and arm-relative calibration (2026-10-17)

Task: move the existing knife/holder to the left arm and let Dustin reposition it
along/around that arm in the VR menu. Local branch: codex/left-arm-knife-holder,
based on accepted C106 HEAD e526a5aeaf9833fe524884cf537bf0b445ad89c6.
User authorized game and private SteamVR. No publication or push performed.

C108 Release x64 is installed in H:/Games/Steam/steamapps/common/Metro 2033 Redux.
DLL SHA256: 7F74D1D147E24A0E762824D3FF0870744F92E74D94E26ED2E94B54D7B5F36C17
PDB SHA256: 9F4E70E34120C920F48C2F3E04619DB8A238C1DC1DCDF18631EC604ABAF227A0
IK Arms is still enabled; the new attachment follows that setting automatically.
Private Metro and SteamVR were closed. All 40 protected non-binary paths match
the fresh pre-test baseline, including current saves, settings and normal OpenVR
configuration. Only DLL/PDB differ. Private arm calibration files were archived
and removed, so Dustin gets the embedded forearm default on his next launch.

Working evidence/rollback root (ignored, on the new drive):
D:/Projects/Metro2033ReduxVR-Public/Builds/left-arm-knives-20261017/
Accepted C106 DLL/PDB: baseline/. Fresh current saves/settings: runtime-baseline/
and runtime-baseline.json. Do not restore those over a later user session.
Final source/binary seal: candidates/c108-left-arm-knives-release-01/.
restored.json confirms the 40 exact restoration checks. No physical hardware
capture or user action is needed to finish installation; headset comfort and
preferred holder placement remain Dustin's check.

Use VR menu > Body > Equipment Placement, close the menu, release both grips,
touch the holder and press either grip once, release, move/rotate the controller,
then press the same grip again to attach/save. The nearest left forearm or upper
arm segment is chosen automatically. The right hand is easiest for the left arm.
Disable calibration afterward. Holster the gun for normal right-hand pickup.
See docs/LEFT_ARM_KNIVES_2026-10-17.md for persistence and reset behavior.

Implementation:
- NativeArmEquipment.inl publishes the actual completed, current-frame left
  targets[3] upper-arm and targets[1] foretwist1 transforms after successful native
  hand skinning. It reuses the exact sleeve StretchAtPivot operation.
- ArmEquipmentMount.h keeps item orientation rigid and transforms attachment
  position through the deformed bone. It inverses that exact chart when placing.
  Six-degree-of-freedom dragging captures the picking controller offset once;
  moving/stretching the arm underneath it does not move it off that controller.
- ArmEquipmentSpace.h preserves the tracking-from-native-model reflection and
  the first-eye offset exactly. Never normalize that reflected frame as a grip.
- ArmEquipmentStorage.inl keeps render/input snapshots behind a small SRW lock.
  Rendered item/box/count placement requires current-frame bones. Input accepts
  the last completed frame with the existing age <= 1 contract. Reference,
  context/generation, body epoch and recenter changes invalidate it.
- Arm placement is a separate validated version-1 vr_knife_arm_mount.txt file;
  explicit input placement saves atomically with a .bak. No render file access.
  The body-local knife row remains intact for IK-off use. Grenades/other gear,
  held throwable paths, throws, accepted hands/guns/IK fits/watch are unchanged.
- Missing knife poses are per-slot invalidity, not a reason to suppress all
  grenades/held objects. Cached holder data also keys on arm publication revision.
- No new camera/surface, physics query, GPU readback, device search or per-frame
  log. The existing native equipment replay and contextual counter are reused.
  The bind-derived default uses measured native sleeve and holder support bounds
  with 2 mm clearance; calibration allows further adjustment for preferred fit.

Verification (static checks are not headset acceptance):
- Release full integration compiled with articulated/shared/holster/physical/IK
  and grip-pose paths enabled; native trial, IK diagnostics and harness disabled.
  Sources were sealed before/after build. Only existing NktHookLib missing-PDB
  linker warnings. C107 first integrated candidate; C108 adds only menu guidance.
- New compiled math test: 73,091 checks, including full rotations, both segments,
  stretch up to 1.35, chart round trips, either grip, moving arm during a drag,
  owner non-steal, invalid data and six independent interruption causes.
- Ten focused C++ suites pass: arm mount, throwable display, shared body input,
  shared body grab, equipment layout, grab sizes, arm retarget, physical throwable
  state, throwable space, native visual boundary. Native rig Python tests (5)
  and embedded accepted-default checks pass. Two preexisting tests still assumed
  five equipment rows; updated them to the already accepted nine-item fixture
  and actual Count, preserving legacy five-row load coverage.
- C107 actual Lost Tunnels gameplay: right grip moved the arm holder to the
  upper arm and saved it; right-hand pickup after holstering held actual knife
  item 0 in 291 captured samples. All 753 fresh arm snapshots exactly matched
  the renderer's two solved bones. C108 reload retained that saved upper fit.
- C108 prologue after its authored intro: 620/620 fresh snapshots exactly match
  both actual bones. Visible upper-arm fit and Reset Placement restoring the
  forearm mount verified. Early intro/behind-loading captures are not treated as
  visible gameplay proof; strict freshness hides stale attachments.
- C108 Ranger: after the car/intro, three visible movement poses show the knife
  and holder on its own sleeve (late-view03-*.png); late-now03.json is fresh,
  family 2. Earlier behind-loading telemetry is retained separately. Calibration
  contact was unavailable during native authored hand ownership; not a passed
  calibration test or grounds to invent a replacement hand contact.
- C108 normal Dead City gameplay: 614/614 fresh snapshots exactly match actual
  bones. final-boxes01-*.png shows the knife grab outline moving with the holder.
  final-level-cancel-result.json proves an acquired owner 1 drag became owner -1,
  status 20 on menu open, with saved file unchanged. Use level-head fixtures when
  targeting a measured static world point: simulated head poses expire after
  1 second, and a stale target is not evidence of an attachment failure.
- Not claimed: physical-controller/headset comfort, whole-game visual coverage,
  Armory-specific visual acceptance, or AMD/NVIDIA frame-time qualification.

The C106 right-arm disappearance fix, shared gun alignment and -5.40 degree pitch
remain accepted baseline behavior. Do not reopen those investigations for this
feature without new evidence. No game-derived geometry/traces added to Git.

---

# C106 accepted: right arm disappearance resolved (2026-10-15)

Dustin tested the installed C106 and confirmed: "That fixed it, the right arm
isn't disappearing anymore." The reported right wrist/forearm separation dropout
is now verified resolved by the user's headset test. This supersedes the pending
retest and capture instructions below. No additional recording is required.
Preserve the active game and SteamVR session; no restart or settings changes.
Source fix: 1284dbe on codex/shared-gun-alignment. Installed binary hashes and
captured-pose evidence remain documented below. This confirmation concerns the
reported arm disappearance; it does not claim a new exhaustive two-hand visual
or all-controller hardware test.

# C106 installed: actual right-sleeve dropout diagnosed; headset retest pending

The normal-runtime C104 hardware recording reproduced Dustin's right-only sleeve
failure with both controllers tracked: 268 left-only arm snapshots and 203 with
both arms ready. All 471 qualified samples had inactive support and identical
cached one-hand/supported rotations. The shared gun path nevertheless multiplied
R by transpose(R). The legacy anchor's small numerical scale/shear meant this
was not identity and contaminated the right hand parent. The strict arm checks
rejected 263 parents and five later twist residuals. Left and tracking were valid.
This supersedes the unresolved synthetic investigation below.

ControllerWeaponMount::SupportRotationDelta now returns exact identity without
support. With support it cancels the complete base using its inverse and extracts
a normalized rotation, retaining the existing support latch and strict IK gates.
No controller-specific offsets, diagnostic release paths, or GPU changes added.
The accepted shared -5.40 degree pitch and user calibration remain unchanged.

Verification: compiled replay reproduces all 268 old failures and passes all 471
corrected records. Orientation and parent values are measured; missing acquisition
translations prevent claiming a bit-exact GPU positional fixture. New support math
suite: 495,621 checks. Existing gun math: 9,953,208 checks. Embedded calibration
profiles: 11 profiles / 82 meshes pass. Static replay is not headset acceptance.

C106 Release x64 installed after Dustin confirmed Metro closed. SteamVR remained
running. 93 sealed source inputs match and 59 current nonbinary user files stayed
unchanged. DLL SHA256:
6234C7D29A9F2B2432DDACEE312489CECBE6503062957F3CDCB3971B0B633624
PDB SHA256:
BD7CC8155A2001FC3B424811FDA36CA2025D60B80B5C322A5AFA6D8F732734A2

Evidence and read-only C106 retest wrapper:
C:/Users/Dustin/.codex/tmp/metro-real-wrist-rejection-20261015/
The wrapper is capture_hardware.ps1 (60 seconds default); it checks the actual
loaded DLL hash and exact executable and never starts or controls the game.
Original trace: ../metro-gun-switch-roll-20261015/hardware-arms-20261015-223641.jsonl.
Candidate: ../metro-gun-switch-roll-20261015/candidates/c106-rigid-support-cancellation-01/.
Rollback binaries: ../metro-gun-switch-roll-20261015/candidates/c104-default-pitch-01/.
Do not restore old saves/settings. Preserve the active session during retesting.
Next: Dustin loads normal gameplay and reproduces the separation movement with
C106. Capture on Ready, evaluate right/left readiness and visual outcome. Verify
two-hand support during runtime retest; its math passes but visual validation is
still pending. No additional speculative arm adjustments are justified.

# Coupled wrist/reach/head tests completed; right sleeve fault still unresolved

Dustin clarified that the failure accompanies wrist-to-forearm separation,
not an isolated wrist roll, and that the left arm does not fail. Do not ask
him to repeat a rotation-only test or attribute the report to tracking loss.

Autonomous private tests now exercise coupled controller translation and wrist
flexion, with the raw controller movement mirrored on the left. A new isolated
tracker supplies head movement through Valve's documented TrackingOverrides
mechanism (https://github.com/ValveSoftware/openvr/wiki/TrackingOverrides).
The SDK verified HMD pitch -0.7 radians (row1 0,0.764842212,0.64421767), and
verified automatic return to identity after its one-second input lease expires.
This supersedes the previous failed chaperone attempt: actual looking down,
leaning and yawing WERE exercised in these runs, without mod-side pose injection.
Normal SteamVR paths/settings were not changed. Private profile is in C: temp.

Private diagnostic C105 added only rejection-stage/input measurements and solve/
twist stages, gated by METRO_IK_DIAGNOSTICS. It retained the existing IK math.
It is NOT the installed release or a fix. Candidate is preserved at
C:/Users/Dustin/.codex/tmp/metro-gun-switch-roll-20261015/candidates/c105-wrist-gates-private-01/.
DLL SHA256 8A9818C2BCF1863D5228128ACD2C5E4A22E30FF24700B57D99071B50DB3E895C.

Evidence root: C:/Users/Dustin/.codex/tmp/metro-wrist-attachment-20261015/.
- Dead City: 12 coupled reach/flexion paths, 1,212 requested steps, 2,424 SDK
  controller records. 1,258 active stable observations, all arm mask 3.
- Dead City plus real simulated HMD motion: same controller paths, 3,636 SDK
  head/controller records. 1,172 active stable observations, all arm mask 3.
- Actual preserved user autosave is Lost Tunnels, not Dead City. A fresh launch
  of it exercised three repeated smaller wrist bends/reaches while looking down:
  303 steps, 909 SDK records, 63 in-motion lossless PNGs. 1,231 active stable
  observations, all mask 3. All three exposure-enhanced contact sheets reviewed.
  Some extreme poses leave the camera view; they are not disappearance evidence.
- All SDK records report valid poses. The first two runs each have 12 selected
  mid-motion images reviewed; this is not continuous visibility proof. The third
  records every fifth input step, not every rendered frame.
- No solve/twist/skin rejection was observed. Recorded BeginFrame and missing
  current-palette rejections are acquisition/menu events; retained counters alone
  must not be confused with the current pose's failure. No case reproduced the
  user's right-only visible-hand/missing-sleeve transition.
- Forearm twist accumulated multiple turns on BOTH sides of the broad cyclic
  paths. This is not established as the reported cause; no clamp was deployed.
- An offline post-twist attachment-landmark probe on the acquired Normal rig
  stayed within 6.7e-8 m for both sides over two turns. This is one kinematic
  landmark, NOT a proof that all skinned cuff vertices remain visually attached.

See movement-results.json, compressed traces, *-observed.csv, SDK images,
private-measurement.patch and symbols-c105.txt. The standalone private helpers
and head driver are retained outside the repository. Source modifications for
measurement were restored byte-for-byte; no production arm changes remain.

C104 is restored and verified installed (F5052DC1F4A67268A4D0A1EFA13ED0B6ABCF19474609E830F33EF510AC6E9737).
All 61 fresh protected baseline entries match, including saves, settings,
normal runtime files and the accepted -5.40 gun pitch. Only this task's owned
private game/runtime were closed. Restoration receipt records process absence.

The remaining discriminating step requires Dustin to reproduce the actual fault
in normal gameplay while the existing C104 read-only observer captures 60 seconds.
T/capture_hardware.ps1 means the metro-gun-switch-roll-20261015 temp root.
It uses symbols-c104-detailed.txt and the installed C104 hash, never launches,
controls, or writes the game. Read readiness/draw state at the visible dropout
before choosing a functional change. Do not reinstall C105 over an active user
session, loosen sanity gates, or claim these synthetic passes fixed his video.

---

# C104: accepted shared gun pitch; video-confirmed arm dropout pending diagnosis

Dustin accepted improved gun alignment and requested -5.40 degrees pitch as the
embedded default. C104 installs that common aim-local pitch for a missing or
invalid override file. Valid `METRO_WEAPONAIM 1` values remain absolute and
replace the default, including explicit zero. The user's existing saved
`0 0 0 -0.0942477509 0 0` file is preserved byte-for-byte. No per-gun changes.
State constructs preview and committed from the same rebuilt default matrix.

C104 is installed on `codex/shared-gun-alignment`.
DLL SHA256: `F5052DC1F4A67268A4D0A1EFA13ED0B6ABCF19474609E830F33EF510AC6E9737`.
PDB SHA256: `25D34CDD3A5A140F9F10EA041260585D98E946B822146B8EBB8E367D649FBC61`.
Artifact: `C:/Users/Dustin/.codex/tmp/metro-gun-switch-roll-20261015/candidates/c104-default-pitch-01/`.
Release flags match C103; all 93 sealed build inputs match. Mount/default/
absolute-file-override tests pass 9,953,208 checks. Embedded legacy profiles,
82 meshes, left hand, watch and journal checks pass. Runtime visual behavior
with a missing calibration file has not yet been separately qualified; tests
prove the default state and saved override semantics. No IK source changed.

## Video establishes the symptom, not its internal cause

Source: `C:/Users/Dustin/Videos/2026-10-15 12-38-47.mp4` (27.082 seconds, 60 fps).
The right sleeve abruptly vanishes around 8.7 and 17.6 seconds while the right
hand and weapon remain rendered. Dustin confirms ALL outfits are affected.
Do not attribute this report to tracking loss or restrict investigation to a
single outfit. A first visual guess of late-game Ranger was not established;
the private D6 checkpoint has gloves whereas this video shows bare hands, so
it is NOT an exact visual scene/outfit match. Looking down/reaching plus wrist
motion are useful discriminators that the earlier level-head/rotation-only
private tests did not cover. Exposure-enhanced copies are inspection aids;
the supplied video remains unchanged.

Evidence root: `C:/Users/Dustin/.codex/tmp/metro-wrist-video-20261015/`.
- Original C103 DLL with the user's actual -5.40 file was tested in private D6.
  Abrupt reach-grid test: 1,255 stable states, family2/readyMask3/drawMask3.
  It induced up to -1,110 degrees of unwrapped twist, but its discontinuous
  input path does not establish a real failure mechanism. No fix from this.
- Smoothly interpolated reach/orientation test: 1,289 states, family2/mask3/
  drawMask3, right twist -133.64 to 241.08 degrees. Eight selected neutral-wrist
  images across reach positions did not reproduce a sleeve dropout. Do not
  call internal masks proof of visual correctness at all intervening poses.
- Offline actual-rig solve/twist/skin probes covered 500,000 poses per captured
  reference, Normal and D6. Only near-zero shoulder-coincident targets failed
  (less than 10 micrometres), not a match for the reported extended arm. These
  used no previous twist and do not prove temporal continuity or GPU visibility.
- Private standing-basis/head-pitch experiment was rejected by the chaperone
  API (no calibrated null universe). No live basis change was accepted. Head
  angle is still an UNTESTED runtime discriminator, not a passed check.

A normal-VR read-only capture of the actual failing pose is now required to
separate solve/skin rejection from a submitted-but-invisible sleeve. The async
request asks Dustin to load gameplay and reply Ready for 60 seconds. It is not
a tracking-loss test. Do not ask for more permission or change his active
session. The full (not compact private-only) observer now records arm sleeve
staging, combined draw mask, targets/twist, parent, raw and named input poses.
`capture_hardware.ps1` in the previous evidence root has the exact C104 hash and
new `symbols-c104-detailed.txt`; 47 required symbols were validated. It never
launches or controls the game. Run it when Dustin says Ready, then inspect the
frames corresponding to sleeve dropout. No speculative IK clamp or gate
relaxation has been deployed.

All 61 fresh baseline entries were restored before C104 installation; 59
nonbinary entries then verified unchanged, including the new saved gun pitch.
Only the owned private game/runtime were closed. Normal SteamVR had already
closed independently before private startup; no normal session was terminated.
The original C103 binaries remain preserved. See installation-and-arm-evidence
and restoration receipts in the current evidence root. No GitHub publication.

---

# Full controller-origin wrist rotations checked (2026-10-15)

Dustin asked for a complete wrist rotation before requiring a human capture.
Private SteamVR testing now covers raw-controller-origin rotation, with the
right tracked origin fixed and left controller still. Both armed and holstered
Normal/Dead City paths used the unchanged installed C103 DLL. For each state,
roll, pitch and yaw run 0 -> +360 -> -360 -> 0 in 10-degree steps (435 poses).
The helper wraps Euler representation to the private driver's legal +/-pi;
observed SDK matrices, not only requested angles, verify the full rotations.
All 870 observed SDK poses are valid/connected; max matrix error 1.23e-7 and
fixed tracked-origin error 2e-8 m. This does not substitute for every human pose.

Armed capture has 2,271 stable samples; holstered has 2,311. Both have arm mask 3,
right submitted parent, sleeve staging and sleeve flush current throughout.
Four selected extreme-angle images per state were visually reviewed and retain
the right sleeve. Seven positive-angle images per state were saved; there is
no continuous video or negative-angle image evidence. The reported defect is
still NOT reproduced or fixed. No new production code, DLL or angle clamp was
introduced. Do not attribute Dustin's valid-tracking report to tracking loss.

Evidence: `C:/Users/Dustin/.codex/tmp/metro-gun-switch-roll-20261015/wrist-origin-20261015/`.
See `full-origin-results.json`, helper source/logs and `full-rotations-restored.json`.
Parent-directory `c103-origin-*` logs/captures are compressed with SHA/round-trip
receipts. The initial helper attempt stopped after +180 when its unwrapped
Euler request was rejected by the private protocol; it is excluded from full
rotation results. A missing local SDK DLL was corrected before successful runs.
All 61 protected baseline entries are restored; owned private game/runtime are
closed. C103 remains installed. Actual failing pose/outfit is still needed.

---

# Right-arm clarification from Dustin (2026-10-15)

Dustin confirms the right arm disappears when he rotates his right wrist too
far, while controller tracking remains valid. Treat this as the reported
rotation-dependent arm defect. The earlier forced tracking-loss experiment
is not an explanation for it. Saved private roll images retain the right
sleeve and do not reproduce his failing pose. Code review includes the IK
solve, twist, skin and sleeve-submission gates; no cause is proven and no
additional DLL or speculative fix was installed. Normal-VR capture of the
failing pose is still required. Exact-C103 read-only capture remains ready.

---

# C103 checkpoint: common gun aim frame; right-arm reproduction pending (2026-10-15)

This supersedes the C98 gun-alignment claims below. Dustin rejected C98 because
switched guns did not point straight and reported the right arm disappearing
at extreme wrist rotations. Do not call C98 accepted or universally correct.
Current branch remains `codex/shared-gun-alignment`; accepted IK baseline is
`50db42c83365a8298e00f62e21be13d6911d0ebc` (C92).

## Measured cause and resulting contract

- Rested native gun instance parents share view axes, but posed palms have
  different rotations between guns. C98 mapped those different palm rotations
  onto one controller palm, thereby rotating each gun differently. Its numerical
  tests checked that mapping, which was the wrong invariant for gun alignment.
- C103 reads the cached named Aim/tip orientation and puts its origin at the
  calibrated HandModel palm. Missing HandModel uses the named OpenXR grip, then
  handgrip origin; hand calibration is never reinterpreted in those other spaces.
  Native palm translation locates the authored grip point. Native palm rotation
  no longer defines the gun's aiming zero. There are no controller-name angle
  guesses, captured startup angles or new per-gun placement tables.
- Existing support steering still rotates around the primary grasp point.
  Support acquisition now also uses the named grasp fallback when a controller
  has no HandModel component. Existing contact dimensions/latch/release remain.
- ALL GUNS OFFSET/APPLY ALL GUNS now stores one aim-local correction about that
  grasp point in `vr_weapon_aim_v1.txt`, strict `METRO_WEAPONAIM 1` format.
  C98's palm-local file is incompatible and is left untouched, not migrated.
  Legacy per-gun and accepted hand/body/watch/shoulder files remain unchanged.
  Left-handed mode still retains the existing legacy base placement; its shared
  trim now uses the weapon hand's named aim frame. No new native left-handed
  mount or claim of full left-handed arsenal qualification is made here.

## Artifact and qualification

Evidence root: `C:/Users/Dustin/.codex/tmp/metro-gun-switch-roll-20261015/`.
Installed candidate: `candidates/c103-shared-grasp-support-05/`.
DLL SHA256: `C4EE364B346630127658E90E22A1984F6715DA5FD88206719DD5417F820C64FF`.
PDB SHA256: `E4C8DED2A56206B5120A3AC2070CDE5BF5D15CB1947C45E8AF07776BC69DBBD8`.
Release x64; shared/physical/IK/controller-grip/controller-hand features enabled;
throw trial, harness and diagnostics disabled. All 93 sealed build inputs match.

- Mount tests pass 9,953,190 checks over 96 runtime aim fixtures and 202,176
  barrel/support/scale cases. They compare the actual barrel axes and test
  independence from arbitrary native palm rotations, support and first-eye
  correction. Embedded legacy checks pass 11 profiles/82 meshes/hand/watch/journal.
- Private runtime testing covered SMG, revolver, Shambler, and D6/Helsing; Normal,
  Opening, Armory and Late outfits across this candidate series. C103 final DLL
  specifically passed Opening and Normal plus both metadata routes (Touch-like
  palm metadata and legacy Vive-like handgrip+tip without HandModel).
- Final Touch-profile C103 read-only samples: SMG 164, revolver 270, settled
  Shambler 105, roll sweep 334. Actual submitted gun parent, not only computed
  affine, agrees with the target after first-eye correction. Maximum settled
  rendered-angle discrepancy is below 0.000015 degrees; both IK masks remain 3.
- Shambler equip capture deliberately includes its native roughly 5-degree
  transient tilt at seconds 2-6. The strict constant-barrel check flags those
  animation rows. They are not counted as settled alignment passes; subsequent
  idle capture passes independently. Native equip animation was not flattened.
- C103 legacy profile: idle 66, support/fire/release 203, near-face wrist poses
  470, Opening 265 qualified snapshots. Actual rendered direction is checked.
  Two-hand acquisition, steering and release were observed; firing produced
  the native muzzle flash. Early Frontline authored-animation-only C101 capture
  is excluded; C102 after the opening completed has 96 qualified Armory samples.
- These are private runtime and numeric results, not a guarantee of every
  physical controller driver, all weapon variants, visual comfort or AMD/NVIDIA
  performance. No new GPU readback/camera/physics query, object scan or per-frame
  logging was introduced in production. No new hardware performance claim.

## Right arm: unresolved human reproduction

No IK solver, twist policy, fit, shoulder or watch source changed in this work.
Private armed/holstered wrist sweeps, full roll, combined axes, near-face poses,
and final C103 roll samples did not reproduce a tracked arm-only disappearance.
An offline probe using the actual solver/twist and captured reference passed
52,920 poses per side; that alone does not prove runtime visual correctness.
Forced right tracking loss hides the entire right hand AND arm, then restores
both when valid; it is not evidence for the reported arm-only failure.
Do not weaken tracking/ownership gates or invent a twist adjustment from this.

`capture_hardware.ps1 -Seconds 60` in the evidence root is ready, exact-C103
hash guarded, read-only, and smoke-tested against the final private process.
It records raw controller validity, named attachment frames, native gun parent,
IK ready/target/twist and outfit state without launching/controlling the game.
Next requires Dustin physically reproducing the disappearance in normal VR.
An async question asking armed/holstered state and chapter is still pending.
Do not promise the arm issue fixed or universal physical correctness beforehand.

## Preservation

Fresh `baseline.json` protects 61 entries, including current user saves; do not
restore the older shared-guns task's entire baseline over newer user data.
`final-install-restoration.json` verifies 59 protected nonbinary entries and
C103 installed binaries; all private Metro/SteamVR processes are closed.
The temporary shared trim was archived, so the user starts at the new identity
weapon correction. C92 accepted-IK rollback remains in the previous evidence
root (`29-d3d11.dll`, `30-d3d11.pdb`); fresh C98 backup is in this task root.
Closed large logs/captures/intermediates are compressed with SHA256/round-trip
receipts. Only regenerable retired link caches were discarded with a manifest.
No GitHub publication was performed. Gun reminder remains paused.

---

# C98 checkpoint: one gun calibration after accepted IK (2026-10-15)

Dustin accepted C92 IK ("The IK feels good now") and authorized autonomous gun
alignment and computer/private-SteamVR tests. Current branch:
`codex/shared-gun-alignment`, based on `50db42c83365a8298e00f62e21be13d6911d0ebc`.
C98 is installed; physical gun grip/aim feel still needs Dustin's headset check.
The `gun-alignment-after-ik` reminder is PAUSED; gun work has already started.
The historical pending-IK/gun-work instructions below are superseded.

## Behavior and scope

- Armed Advanced menu now has **ALL GUNS OFFSET / APPLY ALL GUNS**. One palm-local
  position/rotation preview and committed value is stored atomically in
  `vr_weapon_palm_v1.txt` (`METRO_WEAPONPALM 1`). Defaults are identity. Existing
  per-gun/head/hand formats are never reinterpreted. Holstered **RIGHT HAND
  OFFSET** and the accepted hand/shoulder/watch files remain independent.
- Exact native hand draws supply the authored weapon grip before private bones
  or IK are applied. Its posed palm is mapped to the accepted runtime
  `openxr_handmodel` chart plus the one gun adjustment. No startup orientation,
  controller-name offsets or new per-gun placement profiles define this path.
  Normal, Armory, Opening and Late outfits supply their own native palm rows.
- The existing gun affine/first-eye correction/effects path and canonical
  reticle/projectile direction consume the same mount. First-eye offset is
  subtracted exactly as in the accepted hand path. The support-grab box now
  follows this gun pose; its dimensions and latched steering/release remain.
- Gamepad, equipment and authored hand ownership retain their paths. Missing
  palm metadata and left-handed mode retain legacy base placement with the
  common trim; left-handed trim uses the weapon hand. No new left-handed native
  mount, projectile-origin rewrite or complete arsenal/controller qualification
  is claimed. Full details and headset steps are in
  `docs/CONTROLLER_GRIP_ATTACHMENTS_2026-10-12.md`.

## Exact artifact and evidence

Evidence: `C:/Users/Dustin/.codex/tmp/metro-shared-guns-20261015/`.

- C98 DLL SHA256: `7C9D206647A4801153CCCD3D775E30F51A1DF0A77C22084CB6155EC1967909E9`.
- PDB: `EBE15E77DBA28A3EDB4985929F2FF1CB2075B16C703D52DF912D540FD855D410`.
- Release x64; shared/physical/IK and controller grip/hand features enabled;
  diagnostics, native throw trial and harness disabled. All 93 sealed build
  inputs matched before installation. Full feature-off build also passed.
- `c98-qualified.json`: 876 consistent controller/native-palm/dispatch samples
  across final-artifact SMG, revolver, Shambler, all four outfit families,
  shared trim after restart, support steering, firing and IK-off. Internal
  numerical agreement is below 1.4e-7 m; this is arithmetic consistency, not
  physical tracking accuracy. Both-eye captures and final gun contact sheet
  were inspected. First Frontline/Opening captures during authored animations
  are excluded, not counted as passes.
- Shared X +4 mm / yaw +0.4 degrees stayed identical across three different
  native grips and a restart. Reset Advanced cleared preview without saving.
  C95 holster/draw retained separate hand settings; that menu code is unchanged. Native muzzle flash was
  captured while firing; old RedirectShot counters are inactive in the current
  constructor route and were not used to qualify shooting accuracy.
- `Tools/test_controller_weapon_mount.cpp` passes 4,418,307 checks over 168,480
  anatomy/support/scale cases with 80 runtime palm fixtures. Small numeric
  fixtures are checked in. Existing embedded fallback profile/mesh checks pass.
- No new cameras, draw surfaces, GPU readbacks, physics queries or per-frame
  allocations/logging were added. Native palm capture and affine construction
  are cached. No formal C92/C98 performance comparison or new AMD/headset
  acceptance is claimed.
- C94 was withdrawn for missing first-eye subtraction; C92 was restored before
  repair. C97 failed compilation on Windows' `near` macro and was not deployed.
  Earlier C93/C95 measurements support the diagnosis, not final-artifact claims.

## Preservation / next action

Fresh immediate baseline is C92 and Dustin's current state, protected in
`baseline.json` (55 paths). `c98-final-clean-restored.json` verifies all 55 before
install; `installed-final.json` verifies DLL/PDB only changed, with 53 other
save/settings/runtime paths unchanged, including absence of the new test trim.
Exact C92 rollback binaries and C98 outputs remain uncompressed. Closed test
objects/captures/retired symbols were losslessly archived with decoded hashes;
no user saves, source or release rollback was removed.

Owned games exited through native Quit. Only private runtime PIDs with matching
executable and start-time receipts were stopped. Game/private runtime are
closed; no normal runtime was initially active or started at finish. One exit
capture was truncated after native Quit; process absence was independently
verified. Test code/SDK helpers are external to the release DLL.

Next: Dustin tests normal controllers, holds several guns naturally, and if
needed adjusts **ALL GUNS OFFSET**, then **APPLY ALL GUNS** once. Do not alter
accepted IK/hand fit or create fresh per-gun controller guesses. Local commit
only; no push/publication authorized.

---

# C92 checkpoint: prologue shoulder fit and Ranger watch clearance (2026-10-14)

C92 supersedes the C88 installation below. Dustin requested both prologue
shoulders farther back and authorized autonomous game/private-SteamVR work.
Installed on `codex/ik-arms`; headset fit/feel and final IK acceptance remain
pending. Keep the gun-alignment reminder quiet until IK is accepted. No gun
changes were made.

## Final scope and evidence

- `NativeArmSolve.inl`: Opening family adds -0.03 m body depth to both anchors.
  Height, width, shared saved fit and all other outfits retain their values.
  This is the requested outfit fit adjustment, not a change to hand targets,
  controller transforms or native arm lengths. C91 prologue runtime used the
  identical Solve source now built into C92: 155 consistent family3/mask3
  samples, equal shoulder height/depth, maximum requested-depth error 1.37e-8 m.
  Both-eye paired extension review retained both arms and attached shoulders.
- `NativeArmWatch.inl`: only Late/Ranger Spartan watch receives 11.067085 mm
  along its rotating native face normal after the existing forearm mount and
  stretch fit. All casing/display pieces share the existing rigid matrix.
  Other outfits, analog/prologue watches, IK-off and fallback routes are
  unchanged. No searches, resources, physics queries, allocations or temporary
  runtime diagnostics were added; the hot-path addition is a family check and
  three multiply-adds.
- Clearance was measured against the exact 1904-vertex / 6108-index digital
  `timer_detector.model` casing, SHA256
  `7878a88553ae076ca59553c4877abf3e9db98a036faf33cec5d9b25f563a5e09`.
  CPU reconstruction uses actual emitted IK matrices, packed mesh weights,
  inverse binds and stretch axes. Clipping projected casing/sleeve triangle
  pairs required at most 10.700874 mm over 135 current-frame C87 rotation
  samples. One packed coordinate quantum (12/32768 m) supplies contact margin.
  Synthetic lower-segment stretch 2/3 checks required less clearance; these
  analytic checks are not headset qualification.
- Final C92 D6 gameplay rotation and extension captures were reviewed. Exact
  emitted geometry contact results and frame/family/mask guards are summarized
  in `c92-qualified.json`; the tested casing remains outside the sleeve.
  The first extension attempt followed filter suffocation and is explicitly
  excluded; the checkpoint was reloaded for the successful live extension.
  Prior all-outfit/IK-off/math/performance results below belong to C88/C87,
  not a new complete C92 whole-game or AMD qualification.
- Prologue static-pose investigation found a pre-existing legacy hand-mount
  route versus the normalized normal/late route; equal-controller wrist
  targets differ by several cm despite equal native segment lengths. The
  private solver can fully extend prologue arms. A physical bend root cause
  was not proven; Dustin chose the shoulder fit trim. Do not silently change
  accepted hand/gun alignment based on this observation.

## Installation and preservation

Evidence root: `C:/Users/Dustin/.codex/tmp/metro-ik-outfit-fit-20261014/`.
Fresh immediate baseline is **C88**, including the user's latest saves;
`baseline.json` protects 52 paths. `candidates/c88-baseline/` retains exact
DLL/PDB uncompressed. Do not overwrite a later user session from any backup
without preserving its newer state.

- C92 DLL SHA256: `11D03C67DDDD7B48BF36A5A52605AC422C0CAC5C85466633A443CB385E014948`.
- C92 PDB SHA256: `528176692657C445AB7FB9F6647B30E0ED1B72A41A9D679B9AA33D8B681CA011`.
- Release x64, shared/physical/IK enabled, diagnostics disabled. All 88 sealed
  source/build inputs matched before final installation. Build passed with
  existing third-party missing-PDB warnings.
- `c92-final-clean-restored.json` verifies all 52 baseline paths before final
  install; `installed-final.json` verifies DLL/PDB only changed and 50 other
  saves/settings/fit/hand/gun/equipment/rig/global-runtime paths are unchanged.
  The restoration script's legacy `candidate: c84-02` text is stale: its actual
  manifest and restored binary hashes are this fresh C88 baseline.
- Owned Metro PID22612 exited through native Quit. A final mirror capture
  raced process shutdown; PID absence is independently verified in
  `c92-native-quit-verified.json`. Only private runtime PIDs38968/39956/44052
  were stopped after exact executable/start-time checks. Game/private runtime
  are closed; no normal runtime was initially running or started at finish.
- C89's early watch plane estimate was withdrawn and C88 restored. C90 link
  failed from disk exhaustion and was never deployed. C91 qualified only the
  prologue trim. Early analog-casing/bounding-plane estimates do not support
  the final digital watch clearance. Closed intermediate objects, symbols and
  captures were losslessly archived with decoded SHA verification; full BMP
  pixels/header reconstruction is retained where converted to PNG. Current
  candidate and immediate rollback binaries remain available uncompressed.
- Headset guide: `docs/IK_ARMS_TEST_2026-10-14.md`. Local commit only; no push
  or publication. The next meaningful user action is checking prologue full
  extension and Ranger watch readability on the normal headset/runtime.

---

# C88 checkpoint: native outfits and continuous IK (2026-10-14)

This supersedes the C84 checkpoint below. Dustin explicitly authorized autonomous
computer/game/private-SteamVR use while away, and requires each area to retain
its own outfit. C88 is installed on branch `codex/ik-arms`, awaiting physical
headset validation and acceptance. Do not start gun alignment or notify the
gun-alignment reminder until IK is accepted.

## Installed state and preservation

- Release x64 C88 DLL SHA256: `74D9262F9E622D974F9FA5EA1A9A340E595C0BB2A791388468DD09259BB3EF88`.
- PDB: `4850AC681AB4448AE975D3B3C71AB2191600E64ACEEF764357FD085A67578F16`.
- Shared/physical/IK build flags true; temporary diagnostics false. 88 build
  input hashes matched before installation. C88 differs from qualified C87
  solely by Body menu help text: NATIVE OUTFITS / DEFAULT SCALE.
- Exact original C84-02 DLL/PDB and all 52 protected paths are preserved under
  `C:/Users/Dustin/.codex/tmp/metro-ik-full-rigs-20261014/` (called evidence root
  below). `c88-final-check-restored.json` verifies restoration; `installed-final.json`
  verifies only DLL/PDB differ and 50 other paths match. Saves, fit, menu, hand,
  gun, equipment, grab settings, rig and global SteamVR/OpenVR configs preserved.
- Owned Metro PID45004 quit through native menu. Only owned private SteamVR
  PIDs7220/18916/7824 were stopped after exact path/start-time checks; receipt
  `c88-owned-runtime-closed.json`. No normal runtime was initially running; no
  normal runtime started at finish. User apps were left alone.
- Shared fit already saved as `-0.111468792 -0.200684905` metres. Embedded in
  HandArmFit::Default; reset/missing/invalid sidecar uses it. Existing -3 cm menu
  trim remains additional. Sidecar SHA256 unchanged:
  `E296C6BDB1703B9DDF669D697E0A8170D99C5FE63FF1113FAD082820AC02A1DE`.

## Diagnosed causes and final implementation

Old fixed-length reach rejection and undefined 180-degree perpendicular twist
could reject an entire arm. Follow first retains existing anatomical Solve;
when insufficient, it keeps the root on the measured clavicle sphere and scales
arm segments longitudinally to the unchanged wrist target. Positive-affine
skinning is atomic; scale-one retains the rigid path. ContinuousTwist unwraps
valid angles and holds previous/neutral twist at the undefined swing. StablePole
uses a least-parallel body axis only when the existing pole degenerates.

C85 unbounded root-follow failed visual review: shoulder moved 0.648828448 m,
leaving a detached sleeve. It was immediately restored before the C86 anchored
extension implementation. Failed source/build/captures remain in evidence root.
Do not revive that root-shift policy. Extreme simulated reaches can stretch
fabric substantially; headset anatomy/feel is still unqualified.

HandArmFamily descriptors admit only measured exact meshes. All four outfits
share the same measured 56-bone skeleton (SHA256
`e9ec16a851e659e7f3b7428e816b2fc379be8aaf589b00f2c84aecb0c35c2d0d`),
so the existing optional ARM1 binds are reusable. Clothing geometry/materials
always come from the current native outfit, never copied from the normal suit.

| Outfit | Native index count / FNV64 | Palm palette rows |
| --- | --- | --- |
| normal basic_suit | 12132 / 2C4CE141EDE7FAC7 | 51 / 105 |
| post-Armory stealth_suit | 21762 / C6FF578B96246D37 | 51 / 111 |
| Ranger ranger_suit | 17784 / 17EBD84F84E8390F | 57 / 126 |
| prologue hud_hand_heavy | 21252 / 25D0965A8E14E2FA | 54 / 117 |

The heavy_suit asset sharing the prologue count is a different mesh; do not
admit by count alone. Normal paired sleeves retain their existing replay.
Combined outfits replay only measured omitted sleeve ranges within the current
native hand draw scope, with original VB/IB/material/shaders/stereo resources
and a cached 3856-byte bone CB. Per-side/per-frame claims prevent duplicates.
Palm/finger rows, including prologue boundary weights, remain untouched.
Measured upper/forearm/clavicle channels are mapped per outfit. Family/context/
stereo-generation changes invalidate reference/fit/twist/watch caches; normal
hidden candidates do not replace the visible full outfit. Native scripted hand
assembly guards and charger/journal/gamepad/unsupported fallbacks remain.

Spartan watch mounting follows forearm extension as a rigid attachment for
normal/post-Armory/Ranger. Prologue/analog watch routes remain legacy. Hand/gun/
item/controller-parent transforms are not recalibrated here. Default world and
weapon scales and right-handed motion-controller mode remain the qualification
scope. The local optional ARM1 asset is unchanged; missing asset retains old
hands. Release installer/asset-path hardening is still future work.

## Evidence and limits

Evidence root contains family-audit.json, sleeve-range-audit.json,
runtime-qualification.json, default-fit-qualification.json,
performance-qualification.json, c88-source-delta.json, source snapshots and
exact builds/PDBs. Owned BMP captures were losslessly gzip-compressed with
decoded SHA verification and contained paths to avoid filling either drive.
Review sheets label any brightness multiplier; original pixels are preserved.

- Pure tests: 112821 visible reach/twist/default; 93829 native-reference;
  309 fit; 14032 IK; 38250 original reach; 70046 retarget; 130 skinning;
  5344 body; 5964 attachments; 71 eligibility; 27501 rig-data checks passed.
- Actual measured fixture tests: 3017 core stretch/twist/skin; 58103 mapped
  outfit acquire/solve/palette-preservation checks passed.
- Both-eye private reach/rotation reviews: normal C86 544/661 states;
  post-Armory Front Line C87 685/679; Ranger Driving to Sparta 680/685;
  prologue C87 687/683. Each qualifying stream retained family and readyMask3.
  Initial Ranger reach during authored climb/fade was excluded from visual
  qualification; repeat began after normal control returned. Alley was also
  post-Armory, not Ranger. Authored fades/climbs are not rendering failures.
- Embedded fit tested with sidecar absent: 292 states, max error 7.51e-9 m,
  resting shoulder height/depth difference exactly zero. No file recreated;
  original fit restored. Dynamic clavicle movement can differ by hand pose.
- Measured clavicle radius error <=5.05e-8 m; Spartan forearm-watch composition
  error <=9.53e-8 across eligible stretch/rotation streams.
- Holstered both-eye normal check and IK-off legacy control passed. C88 final
  gameplay both eyes and Body help text visually checked. All-body-equipment
  consumption was not rerun; untouched palm/finger/item paths and atomic
  unselected-row checks support preservation, not full gameplay qualification.
- Exact C84/C87 Dead City compact-pose sampled timing: 1074/1077 records,
  scene GPU mean 11.2313/11.0867 ms and p95 13.8197/13.4358 ms; interval p99
  15.8870/16.1771 ms. No clear GPU slowdown, no universal improvement claim.
  Two C84 runs excluded (loading/unsettled scene). Null-profile dropped-frame
  counters do not qualify real headset pacing. No AMD/headset allocation
  profiling claim. Added warm-frame math uses fixed stack and caches, with no
  searches, heap allocations, extra cameras, physics queries or release logs.
- Chapter checks used separate launches. Same-process transitions invalidate
  caches in source but were not separately runtime-qualified. Whole game and
  hardware performance remain unqualified; do not call IK accepted yet.

Next human dependency is headset appearance/feel validation using
`docs/IK_ARMS_TEST_2026-10-14.md`. Preserve any newer testing session before
rollback. No publication authorized or performed.

---

## Current checkpoint 2026-10-14 - C84 temporary shoulder calibration installed

Supersedes C83 installed-state notes below. Dustin says the shoulders still feel
too high and forward and requested temporary calibration. He explicitly chose
direct human testing instead of private SteamVR: prepare the trial and let him
use it. Do not run private tests or close/reset his active session in response
to results. Normal SteamVR PIDs 39464/17472/39988 were left open throughout.

Installed c84-shoulder-fit-02, branch codex/ik-arms (local, no push/publication):
DLL 3AA3B243B14CC0E70E9E2A3C551C58FBE47B8AAC97889F7E9915A2AC30BA3CFC
PDB B37247B24DBE585B1C3BE550922937FBAD8B7C51E8DD8488F643146CBA15739A
Private root C:/Users/Dustin/.codex/tmp/metro-ik-shoulder-calibration-20261014
baseline.json protects 52 paths and preserves immediate C83 rollback, including
fit-file and temporary-file absences. installed-trial.json verifies only DLL/PDB
changed; 50 other protected paths retain their pre-install state. Do not restore
baseline runtime/settings files over later user changes. No game was launched.

VR menu > Body > Shoulder Calibration enables equipment calibration kind 2.
Close menu, release both grips, then hold either grip anywhere and move that
controller up/down or forward/back; both shoulders preview the same translation.
Release commits an atomic sidecar file vr_ik_shoulder_fit.txt. Disable the mode
in Body afterward to resume normal grabs/holstering. Mode is off at startup;
saved personal fit loads once on the input path. Existing height slider is an
additional trim. Reset Body Settings clears the fit and turns IK off. Native
shoulder spacing is unchanged; this is a height/depth fit, not body tracking.

HandArmFit uses frozen acquisition torso axes and tracking-space displacement.
Head motion cannot manufacture a drag offset. One controller owns the drag;
simultaneous grips cannot steal it. A menu, pose/device/recenter/epoch loss or
scripted assembly cancels unsaved preview and requires both grips released.
Existing equipment-calibration ownership blocks holster/equipment/two-hand
grip actions. The equipment/grab calibration mode transitions remain separate.
Atomic fit save failure restores the saved preview; invalid fit file uses zero
personal offset. Sidecar offsets are finite and bounded to +/-0.5 m each.

Arm body inference adds the cached height/depth offset once before composing
shoulders and clavicles. No submitted hand/gun transforms, watch attachment,
equipment layouts, controller profiles, rendering resources or device queries
were changed. Added frame-path work is bounded math and a two-float lock copy;
file I/O occurs only once at load or explicit release/reset, with no diagnostics.

Validation: shipping Release x64 build with IK diagnostics disabled, matching
input and installed binary hashes; 309 /W4 /WX /O2 policy/file checks cover both
hands, yawed torso charts, head-motion invariance, arbitration, tracking/epoch/
menu invalidation, bounds/NaN, strict file parse and precision round-trip.
No live-game, visual/menu or headset correctness is claimed. Source layout
audit moved all nine Body rows above the existing footer; candidate01 compiled
but its bottom reset row overlapped the footer in source coordinates, so it was
never installed. Candidate02 corrects only those row coordinates. User runtime
testing is the next dependency. Do not claim IK complete/accepted yet; keep the
gun-alignment reminder quiet until that condition is met. Guide:
docs/IK_ARMS_TEST_2026-10-14.md.

## Current checkpoint 2026-10-14 - C83 lower shoulders and native sleeve watch installed

This supersedes historical C79 active-state/permission notes below. Dustin
authorized autonomous computer/game/private SteamVR work and clarified that
the watch belongs over the clothes and must follow the forearm, not wrist bend.
C83-01 is installed with IK enabled and shoulder height -3 cm. Body menu now
provides a saved Shoulder Height (cm) control, range -15..15, step 1 cm.
Headset fit/readability acceptance is pending; IK is not release-complete.
Owned Metro/private SteamVR are closed. Do not disturb a later user test session.
Keep gun-alignment-after-ik quiet until IK is completed AND accepted.

Installed DLL 9B68DE725326CFB4FA082F07756D2F97C07F801CC72E00B7D1BA4E70EF93C7CC
PDB 6A410BC079FEA05B20B04D5AB4DFAC9F7226DE477EB4D44448A02C527B47A368
ARM1 asset unchanged: 279FE7166463798FEBDCA9A379F5C473833CF389BE8A35A0732F1114822659CC
Private evidence: C:/Users/Dustin/.codex/tmp/metro-ik-refinement-20261014
Immediate C79 rollback: baseline.json (50 paths), not older baseline-release32.
c83-final-restored.json verifies 50 restored paths before final installation.
installed-c83.json verifies 47 unchanged paths; only DLL/PDB/menu differ.
Menu retains the exact baseline bytes with one new shoulder-height key added.
Saves/calibration/layout/grab sizes/normal SteamVR/gun alignment are preserved.
See docs/IK_ARMS_TEST_2026-10-14.md for the short remaining headset check.

NativeArmWatch pairs the unmodified Spartan casing and native arm reference in
the same frame/context/stereo generation. It caches inverse(native mid-forearm)
* native casing, then composes that attachment with the current solved forearm.
No baked game-derived matrix, guessed clearance or controller-specific offset.
The existing casing/display/child-piece matrix sharing is retained. Analog,
prologue, IK-off and unsupported paths retain the old watch behavior. Legacy
hand-relative calibration is not applied to the IK sleeve mount; its file is
preserved for fallback. Context/generation invalidation clears the cache.
No new GPU readback, device queries, physics queries, cameras, render surfaces,
heap allocation, formatted logging or diagnostics in the per-frame addition.

C80's first hand-relative transfer/clearance experiment visibly floated off the
sleeve. It was rejected and baseline restored immediately, before new tracing.
C81's probe used stale draw ranges and did not capture the mesh; that result is
invalid and is not evidence of an asset/bone mismatch. C82 actual-draw tracing
matched the native timer_detector VB/IB exactly; casing bone slot 1 is identity,
and its instance matrix supplies the native attachment. Eight-pose measured
watch-face/sleeve clearance remained positive (minimum approximately 1.24 mm).
These private probes/assets are not included in C83/public source.

C83 shipping build (MetroIKDiagnostics=false) passed 5964 /W4 /WX attachment
math/invalid-input checks. Both-eye armed eight-stage yaw/pitch/roll/neutral
captures and the holstered neutral pair were reviewed. A loose observer first
reported one composition outlier (max 2.18e-5); its sampling guards did not cover
the complete matrices/metaframes. No runtime code or threshold changed.
A stricter read-only observer rechecked those fields: 871 consistent states,
858 valid current-frame watch states, max composition error 7.77e-8 with the
original 5e-6 threshold. The sampling-race interpretation is an inference;
these CPU reads are not atomic GPU draw proof. Both-eye pixels also passed.
Holstered check: 119 mask-3 states, 117 valid watch comparisons, max error
4.46e-8, holster-owned/free-hand flags both 1. Shoulder delta was -0.03 m.
Menu -3 -> -2 saved and produced 115 valid states at -0.02 m, then restored -3.
IK-off control retained the legacy bare hands/watch. All eight Body rows fit.

All candidate input hashes matched before the sole subsequent source metadata
change: restoring DirectX11.vcxproj's original UTF-8 BOM, XML otherwise byte
identical (c83-project-bom-only.json). No runtime source changes after tests.
Closed captures/build objects are losslessly gzip archived with decoded SHA
verification; original removals are limited to this owned private work folder.
Private source snapshots, rollback, binary candidates and receipts are retained.
Normal suit/default scale/right-handed qualification only; real-headset frame
pacing, other rigs/scales and AMD hardware are not proven by these checks.
Asset working-directory/installer hardening remains future release work.
No gun transform changes, new interaction mechanics, push or publication.

## Current checkpoint 2026-10-14 - first normal-suit IK headset trial installed

Dustin authorized autonomous IK work and private SteamVR/computer use. This
checkpoint supersedes the historical active-session and pause blocks below.
The owned private sessions are closed. C79-01 is installed and ik_arms=1 is
enabled for the first headset trial. IK is NOT accepted or release-complete;
next dependency is Dustin's physical shoulder/elbow fit and frame-pacing review.
See docs/IK_ARMS_TEST_2026-10-14.md. Branch codex/ik-arms; no publication/push.
Keep gun-alignment-after-ik quiet until IK is completed AND accepted. No gun
transform work was performed. The accepted C50 hand alignment remains intact.

Installed c79-ik-default-scale-roundtrip-01:
DLL BF26868F9382DCDDCFD43E6BCFC5EDAEE5EA8C8436B6260F5A19B3DB1EEFB6D5
PDB C6B6675AEB9483D38FC2EE7471B5706DBD32F1576DE7C97045F07F43EC3F9F62
ARM1 asset 279FE7166463798FEBDCA9A379F5C473833CF389BE8A35A0732F1114822659CC
Private root H:/MetroVR-private-work/ik-arms-20261013. installed-c79-test32.json
records the exact installation. baseline-release32.json preserves the accepted
DLL/PDB/settings and all49 protected paths. Restoration verified49 before final
installation, which changes only DLL/PDB/menu settings plus the previously
absent optional asset. Saves/calibration/layout/normal SteamVR remain exact.
Do not overwrite the installation merely because Dustin reports test results.

Public integration now includes NativeArm modules, opt-in MetroIKArms, separate
MetroIKDiagnostics, saved Body-menu switch (factory default off), cached typed
geometry fingerprints, independent IK palette requests, owned compact sleeve
geometry and native tessellation. Existing stereo surfaces/cameras are reused.
Shipping builds have no IK counter writes/capture traces/formatted logging.
Only cuff deformers are edited; palms/fingers and submitted parents are retained.
Normal suit/default weapon and tracking scale/right-handed 6DoF are qualified.
Other rigs/scales and scripted/journal/charger paths retain existing behavior.
Local rig path is still relative to game CWD; installer/path hardening and other
rigs/scales remain future release work. No claim of full-game/AMD qualification.

C77 shipping build qualified menu enable/off, native pair ready1/pairs1, both-eye
armed rotation8 stages, held neutral434 allmask3, independent tracking353 masks
1/2/3, knife pickup/return both hands and right grenade pickup/return. Stock
3/2/0/4 and five syringes unchanged. Right syringe acquisition70 states held0 /
right route4; its sampled view matched IK-off control. Do not overstate syringe
visual coverage or untested charger/journal/fuse actions from this session.
C77->C79 changed only default-scale eligibility/project include. C77 failed
world-scale UI roundtrip: 1 -> 1.05 -> 0.9999999403953552, strict ==1 blocked IK.
Restored49 before repairing. HandArmEligibility admits only eight float epsilons
of arithmetic residue; tracking scale/transforms are not normalized or changed.
71 /W4 /WX checks passed, including bounded UI routes and nondefault/NaN/Inf
rejection. C79 compiled, all82 source hashes matched. Actual game32 negative at
1.0499999523162842 has no IK; return at 0.9999999403953552 shows both arms /mask3,
pair1/ready1. Holstered/recenter375 states:374 mask3, one transition0; epoch
19615->19616. Recenter fixture also opened native pause; Resume and both-eye
captures reviewed afterward. Do not describe read-only samples as atomic draws.

performance28-analysis.json: accepted C50 vs C77, same private runtime and fixed
supersample1, mirror2268x2520, confirmed Dead City. Initial loading-screen timing
samples excluded. Held on/off pairs: median scene GPU12.071 vs11.402 ms and
12.023 vs11.626 ms; p95/p99 stored in receipt. Private measurements suggest
0.4-0.7ms added GPU time, not a real-headset frame-time acceptance result. No
additional D3D device/stress test ran during these paired samples.

Earlier C75 concurrent standalone hardware test returned DXGI_DEVICE_REMOVED
and NVIDIA event153/TDR. Restored49 immediately. Exact baseline and candidate
NativeVisualPass each passed784 standalone hardware checks with Metro closed;
clean candidate also passed784 WARP /W4 /WX. Concurrent cause remains unproven.
C26 startup was killed by SteamVR auto Room Setup (vrserver log explicit Quit
and kill of PID13000), not an observed game crash; restored49, then started the
runtime before Metro. Long session SDK left-role loss recovered with bounded
low-pressure digital activity (wake-left-click then wake-both). No game fix or
normal binding/settings change was made for that private harness condition.

All experiment sources/evidence are preserved. Closed captures/objects and
c71-c75 DLL/PDBs were losslessly SHA-verified and compressed. Their hashes.json
still names originals: decompress before reusing old candidate paths. H capture
receipts lossless-bmp-archive09.jsonl/relocation28.jsonl and candidate/object
receipts record recovery. Later captures are under
C:/Users/Dustin/.codex/tmp/metro-ik-capture-staging28, also losslessly archived.
Temporary-tool path repair is recorded in node-temp-repair24.json. Automatic
approval review blocked deletion of unused EMPTY temp folders (blocked by policy);
those were left in place, with no bypass. No user videos or active apps removed.

Older checkpoint blocks below are historical, not the current state.

## Resumed 2026-10-14 - C75 private menu qualification active

Dustin authorized resuming all IK work and computer/private SteamVR use until
his input is necessary. Do not treat older pause blocks below as current.
No gun transform changes; gun-alignment-after-ik reminder remains pending.

Current owned Metro PID38956: c75-ik-menu-acquisition-readiness-01, DLL
68BC9EAA7ADF89A6CA30F1D8EF56029F697A3D0257E4D7C19EDE673B3C553306;
PDB379ABB3767962D12D3BE34FE4547D15F7BE8E33B220522C03D63F84D921EEA6A.
Private receipts launch-settings23.json/owned-settings23-runtime.json and
NEW baseline-settings23.json preserve today's settings (normal SteamVR
settings differed from yesterday, so never restore yesterday's baseline).
Optional game VisualGestures/arm_rig_normal.bin was originally absent and is
owned by owned-settings23-asset.json. Archive this exact SHA-guarded fixture
before cleanup, then restore_settings23.ps1 -Experiment settings23 -Marker
arm-probe verifies49 protected paths. No PID marker needed for C75.
Public runtime/menu sources currently restored to accepted baseline; C75
integration and source hashes preserved privately on H. Branch codex/ik-arms.

C74-01 compile failed because private tessellation NativeVisualPass header
was not staged; no deploy. C74-02 built, toggled/saved/default-off correctly
but reference rejected64 pairs. Restored exact current49 baseline after
graceful exit (restoration-settings22.json); only DLL/PDB/menu settings changed.
Root SOURCE: UpdateEquipmentBodyFrame resets its snapshot while VRMenu open;
old acquisition counted unavailable torso frames against64 failure budget.
Captured native pair has equal parent/forearms, segment error<=1.23e-6.
C75 gates IK while VRMenu open and defers body-unavailable attempts without
counting rejection. No change to arm dimensions, transform or pole policy.

C75 default-off79 states, no draws. Enable WHILE menu open99 states:
ready0/pairs0/rejections0. Close menu117 states allmask3, firstpair ready1,
pairs1/rejections0/gen50. Armed rotation809 states allmask3, actual parent*
palm skin*bind palm vs IK wrist max1.43691e-7, replay drawdelta2863, all8
stages both eyes reviewed (settings23-armed-sweep01 contact sheets).
Menu-off-again99 states mode0/drawdelta0 (readyMask diagnostic remains stale
when disabled; use mode/draw gate). Shoulder tap .22,-.18,-.08 holstered gun.
Menu re-enable73 holstered states allmask3. Holstered rotation reader/fixture
ACTIVE now, settings23-holstered-sweep01. Do not overlap a second SDK input.

NativeVisualPass private-owned18 header passed784 WARP pixel/stereo/phase
checks. Test compile suppressed only diagnostic local-shadow warning C4456;
remove diagnostics before production header (do not copy temporary traces).
Desktop node_repl cannot start: failed to write kernel assets, path not found;
one retry/reset recovery failed. SDK menu/replay/capture controls work and are
being used instead. No user needed for current qualification.

Private sources arm_request22, geometry_core22, forearm_twist22, geometry23,
owned22, reference_acquire23, HackerContext-settings23, VRMenu-settings22,
build_settings23. Mesh admission now reused once per normal draw rather than
once per split hand range; still audit string-key global matcher cost before
release. Remove file probes/counters/captures; public production integration,
equipment/fallback/performance checks, physical fit and wider rigs remain.
Not user-ready, not IK-complete or accepted. Older blocks below are history.

## Paused at Dustin's request - C73 qualified privately, accepted build restored

2026-10-13. Development is PAUSED. Do not resume game tests or implementation
until Dustin asks. Metro PID32460 exited gracefully via Quit Game. Exact owned
private runtime processes were stopped. restoration-live21.json verifies all
49 protected files against the baseline; only d3d11.dll/PDB needed restoration.
The installed build is Dustin's accepted C50-02; saves, settings, calibration,
body layouts and global OpenVR configuration matched their saved baseline.

Branch codex/ik-arms; latest committed helper/test checkpoint 887f4e1.
Private C73 uses qualified live native hand/sleeve reference and cached ARM1
bind data, with same-acquisition-frame body datum. Reference acquired on its
first pair, ready1/pairs1/rejections0/gen50. Capture-only79 states had mask0
and no replay draw; armed174 states all mask3. Holstered rotation fixture683
states all mask3, wrist agreement max8.9814e-08, replay draw delta2099. Both
eyes reviewed. Tracking392 states:305 mask3/44 mask1/43 mask2, masks match
tracked hands throughout, explicit lost/restored each hand passed. Recenter
235 states all mask3, epochs12305 to12306 without reference reacquisition.
Evidence remains under H:/MetroVR-private-work/ik-arms-20261013/live21-*.

C74 configuration work is PRESERVED, UNBUILT AND UNDEPLOYED. Exact edited menu
files saved as VRMenu-settings22.cpp/.h under that H private directory before
restoring both public menu files to HEAD (clean diff). Private request22,
geometry22, owned22, geometry_core22, forearm_twist22, HackerContext-settings22
and build_settings22 retain the proposed settings-driven/default-off menu
integration. Before resuming: audit those edits, share native geometry
admission and remove release diagnostics; do not deploy the unbuilt files.

Remaining: release integration, equipment regressions, broader rigs/scales,
physical shoulder/elbow fit and comfort, and hardware frame-time qualification.
Only normal suit/default scales/private six-DOF behavior qualified so far.
IK is not complete or installed for user testing. Gun transforms remain legacy;
remind Dustin to improve gun position/rotation after IK is completed and accepted
(existing gun-alignment-after-ik heartbeat). Older blocks below are history.

## Active c73 private PID32460 startup, no marker yet

C73-live-native-reference-02 built/installed for owned private runtime.
DLLAE094B06E4A7CE299200C0C674DEE4104B3223A85E332B1378830565E692B6E1,
PDBAA5CF58240DBD208B68499BC2474B19497D00EA83E03598186FB1EB216FA6684.
Public source/header restored byteexact. Owned runtime receipt/live launch
H private launch-live21.json/owned-live21-runtime.json; gamePID32460.
Sky globalikLiveWindow21 current returnedwindow1983909916.
Startup: observed mainContinue, justsentSDKconfirm(live21-continue01.bmp).
NEXT captureloadingPROMPT, observebeforeconfirm, enterDeadCity, create
arm-probe-32460.txt onlyaftergameplay. Geometry0/deferred1 capture-only.
PDBlive21-symbols.txt ready; inspect_live21.exe includesArmReference21 and
CoreRef776-byte struct. observe_live21.py guardsnewhash and addsacquisition
ready/pairs/rejections/acquiredFrame/generation. New acquisitionframe may
be optimizedout; inspectsymbol availability, don'tinventmissingmeasurements.

No human needed. Continue live-referencequalification/render stereo both
armed/holstered plus tracking/recenter. Public helper/tests36,997x2passed;
not yetcommitted. See topdevelopmentdoc for freshC72 evidence androotchoice.
C72 closed/restored49; ownRoomSetupauto-exitedduringc73startup.
Noactivebuild/archive/reader. Never claimphysicalfit, allrigs/scales or
release/performancecomplete. Keepgunslegacy, reminderalreadyactive.

## Current c72 restored; c73 live-reference02 building

2026-10-13. c72 gamePID35684 exited gracefully and restoration-current20.json
verified all49 protected paths, only DLL/PDB changed. No owned game/runtime now.
C72 cached ARM1 asset rendered normal armed/holstered sleeves/cuffs both eyes.
current20-qualification01.json: capture79 mask0; armed174 (172mask3,2warmup0)
drawDelta530; holstered175 allmask3 drawDelta536. Phased reader fields are NOT
an atomic replay record; source vs prepared gaps armed0=167/+1=5 due next source
callback preceding next hand target; holsteredall0. Don't infer stale draws.
Third-party KAT wrist overlay appeared in c72 captures; preserved app/settings.

New public HandArmNativeReference.h/Tools test uncommitted: pure same-frame
frame/generation/shared-parent, rigid palette, sharedforearm, segment agreement
acquisition.36997 NumPy matrix/covariance/atomic rejection checks passed both
historical128pairs and freshc72 native128pairs. Fresh source current20-native-
reference01.bin SHA aafe1004e8d5165cbb16925fb615cac1e4e682a45e0d382d2260126cec9e8bdb,
frames15309..15436 flags0/sizes3856/rawFrameCurrent/parentbyteexact. No gameplay
input/source writes for probe. Native elbowpose varies greatly withanimation;
shoulder positions same within~1e-5. Separate live retarget source from stable
VR bend policy; never let first animation choose elbowpose.

Private c73-ik-live-native-reference-02 BUILD RUNNING (exec session latest).
01 failedcompile unqualified Vector bodypole include before using directive;
fixed qualifiedHandArmRetarget::Vector, neverdeployed. Source/header tryfinally
restore byteexact. Files H private core21/forearmtwist21/geometry21/acquire21/
HackerContext-live21.cpp/build_live21.ps1. Removes historical964-float pose
dependency: pairlive original palettes once under exact geometry/shader guards,
prepare reference with public helper, capture shoulder datum from SAME acquisition
frame/shared body view, keep existing measured neutral elbowpolicy explicitly
in body_pole21 (private) rather than live animated upperdirection. Context/view
generation invalidation resets acquisition and64failurebudget. Prototype only;
notruntimequalified, bodyfitstillinferred and needsphysicalvalidation.

NEXT finishbuild, verifypublicsource restoration, preparePDB inspector accepting
ArmReference21 namespace, freshobserver/guards, private mode1acquisition then
normalarmed/holstered both-eye tests and tracking/recenter. No human neededyet.
Remaining release cleanup/config/menu/physicalfit/scales/rigs/equipment/perf.
Keep gunslegacy; reminderalreadyactiveafterIKcompleteaccepted.

IMPORTANT continueautonomously but DO NOT spend tensofminutes conceptual
ruminating between tools (this turn did; avoid repeating). Take concrete bounded
steps and provide commentary within60sec. No subagents authorized.

## Active c72 private asset/current-source runtime verification

2026-10-13. c72-ik-current-native-sleeve-barrier-01 compiled, installed only
for owned private test. Read launch-current20.json for exact PID (latest).
Ownership owned-current20-runtime.json. DLL
E0A02D82C58E9EC6786FEBE7469DF53B4D3A9669C17A63365552FCF072657107;
PDB6C80A18BEDBE1C925F5EFDCD65F1A52010BB372F40883358C98CB06FEBC665F6.
Geometry0/deferred1 capture-only, arm-probe PID marker NOT CREATED YET.
Public HackerContext.cpp/NativeVisualPass.h restored byte-exact after build.

c70 fully verified private normal-rig stereo/rotation/tracking/recenter and
closed/restored49. New ARM1 public loader/exporter committed bdc98a9; source
bind arrays match c70 float32 bit-exact;27501 malformed/cache checks and
57581 asset-backed core oracle checks. c71 asset-only compiled neverdeployed.
c72 uses core19/forearm_twist19/geometry19 plus arm_owned20: adds current
native sleeve qualification before any replay, called once after whichever
(current hands or native sleeve) arrives last. Adds measured HS/DS/GS guards.
Verify both orders and cache-fallback before claim. Private historicalnative
reference remains; no release IK/missing menu/fit/equipment/scales/performance.

No human input needed. Continue autonomously. Gun reminder remains scheduled
after genuinely finished/accepted IK; do not alter guns in IKtask.
All closed c51..c70 object775files losslessarchive reclaimed1.981GiB, decoded
SHA verified inlossless-object-archive20.jsonl. c71/c72 objects untouched.
430 BMParchives verifybyteexact receipts; PNGs kept. No user captures touched.

## Current checkpoint: c70 closed/restored, normal-rig private IK works

2026-10-13. c70-owned-current-hand-sleeves-02 private qualification complete;
owned PID37516 exited gracefully and restoration-owned18.json verified all49
protected paths, only DLL/PDB changed. No game or owned private runtime remains.
Both armed/holstered sleeve/cuffs render with current same-frame hands in stereo.
See top IK_ARMS_DEVELOPMENT_2026-10-13.md and H private owned18-qualification01.

NEXT: release asset cache/lifecycle and diagnostic removal; physical fit/calibration,
non-default scales, other rigs/equipment, measured performance. No human input
needed yet. Keep working autonomously. Do not claim completed/accepted IK.
At extreme .9m forward replay, right target exceeds measured native arm/clavicle
reach and sleeve is correctly omitted; preserves hand, but fit/reach is unfinished.
Stable armed AB02 verifies gun unchanged; AB01 during native animation doesn't.

Public VRPose getter optional trackedHands change now qualified by independent
384-state tracking loss/recovery and293-state recenter fixture. Private c70
core/integration files remain H arm_owned18.inl/arm_geometry18.inl/NativeVisualPass-
owned18.h/HackerContext-owned18.cpp. No production rendering hook added.
Gun alignment reminder quiet heartbeat already created; keep gunslegacy now.

## Active private IK continuation: owned current-hand sleeve prototype (c70)

2026-10-13. c69 read-only material probe completed and restored all 49 protected paths; only DLL/PDB changed. Measured VS/PS/DS b5 is the same 64-byte source in both hand/sleeve and armed/holstered passes. Native instance last16 material bytes agree within each frame but vary over time. Preserve current values.

Private c70-ik-owned-current-hand-sleeves-02 compiled. DLL A9CED91A61042CF8B41B8A8194F7404A8F9BE0E2C4EFBBABCBAC4A9C4712D906; PDB 05BC5A7E18E4BBA1951CFC5116217D79393A5BAF049FCE0EE9F1811F9E994A7B. Public source/header restored byte exact. Owned game PID37516; private runtime ownership owned-owned18-runtime.json. launch-owned18.json. Geometry control0, deferred1 capture-only. No human needed.

Prototype arm_owned18 captures compact exact sleeve resources once; current normal hand pass prepares cameras/outputs/surface/material row. Identity instance and all eight weighted IK bones remove native draw-order dependency. Private b8 reused for cuff hand slices, then final sleeve palette; no writes to accepted mLeftHandBonesCB. Eye1 IK binding occurs after original frozen-left/pump setup. c70-01 failed compile (local variable scope), never deployed; fixed scope in02. Runtime/visual verification pending.

Latest user asks reminder to improve guns position/rotation after IK; quiet heartbeat already active; keep legacy guns untouched in this task.

ACTIVE c69 PRIVATE surface17 session PID40824.
DLL50A4F3B50807737F4E6F0D0754EE7BA48B52DD76FAB4BF6FBD1EB579B26FFA0D,
PDB46AF9D7DD2D3702102249B21BCB917A7B5C3F25A77F4F29F56424ADCA35CED48.
launch-surface17.json,owned-surface17-runtime.json; exactNull+simdriverguardpassed.
SourceContext7ABB/Pass42DF public originals restoredafterbuild. controlsgeometry0,
deferred0,surface17-control0. inspect_surface17 freshPDB surface17-symbols.txt,
SurfaceProbe17::states size11280 address7ffa16e19fe0 (onlyforPID40824).
Currenttitle acknowledged viaSDK: surface17-title01.bmp. AwaitfreshmainContinue,
loadobservedDeadCity. Then surfacecontrol1 armed16records phase1read_surface17.py;
holsterobserved then surface2phase2. NO arm-probe marker needed yet. NoIKdraw.
GlobalSky initialized; ikSurfaceWindow17 selectedcurrentownedMetro, idfromSky
latestlist. UseSDK guardedclient18 (or19AB) profilesameRuntimeTouchTracking02.
No activebuild,archive,observerprocesses. H3.50GiB C8.90GiB free.
order16 holstered128nativepairshandsbeforecloth andinstanceMaterialrowidentical;
armedc61opposite. Ownership-nativeordering dependency proven, cachedownedGeometry
full8boneoverwrite staticallyproved. MeasureVS/PS/DSsurfaceCB5beforeadaptation.
Restorehelper09 Experiment surface17 Marker arm-probe (absentokay) onlyafterowned
MetroGRACEFULexit; thenonlyexactownedruntime and49protectedbaselinepaths.
ContinueauthorizedIKautonomously; no humaninputneeded;gunalignmentreminderactive.

HISTORICAL CHECKPOINT (superseded):
CURRENT order16 closed/restored49; c69 surface17 observation build passed.
order16 native holstered128pairs allhands(kind1)beforesleeve(kind0), flags0,
instancevalid1 both, expectednativeVS/PS. Rawinstance64bytes exactlyequalwithin
all128pairs INCLUDINGmaterialrow4. ARM armedorderc61was[0,1]; nowoppositeproven.
readonlyorder16-holstered-native01.bin SHA0caf1274c2aea4d16ebdc324e393b5e852ef01b4f1f6fdf5efbfda28bbced991.
Baseline49 restoredonlyDLL/PDB restoration-order16.json. Noarmdraws in order16.
Staticasset+independentnumpy proof: normalCloth1202verts/6576indices usesEXACT8
weightedslots0..7, ALLoverwritten bycurrentIK targets. Thus deform can use owned
identityinstance with currenttargets*inverseBind; no previoushandtarget needed.
owned-sleeve-space-proof17 747644weightedvertexframes, parentcancellationerror0
onrecordednativeparents. This ismath/staticproof only, NOnewrenderer yet. Must
measurenativecbSurface beforeadoptingcache/currenthand materialrow reuse.
c69 adds boundedreadOnlysurface_probe17.inl: SurfaceProbe17::states[2], each
5640bytes,16records352bytes meta16uint/source4Q/nativeparent16float/VSPSDSb5
64byteseach. 30gameframeinterval perkind. phase1armed/2holstered from Hsurface17-
control.txt; noNativebuffer/state/inputwrites, noarm/replaydraws, notrelease.
DLL50A4F3B50807737F4E6F0D0754EE7BA48B52DD76FAB4BF6FBD1EB579B26FFA0D,
PDB46AF9D7DD2D3702102249B21BCB917A7B5C3F25A77F4F29F56424ADCA35CED48.
PublicContext7ABB andPass42DF restoredoriginal afterfullcompile. Nextguarded
private surface17launch, geometry0/deferred0/surface0; loadobservedarmedDeadCity,
surfacecontrol1 thenfreshinspect_surface17.exe PDBsurface17-symbols.txt,
read_surface17.py --pid --phase1 --name fresh; thenholsterobserve,surface2,phase2.
Noarm-probe markerneeded forsurfaceReader. ConfirmCB5stage/parts/constantschanges
before anyrenderer adaptation. Existingnormal armfeature notcomplete; continue
independent work, nohumanneeded. Gun alignment deferredreminderactive.

HISTORICAL CHECKPOINT (superseded):
CURRENT c68 closed/restored49 after armed success and holstered failure.
Compact native acquisition S_OK: compactStep6, vertex38464/index13152, capture5,
frame gate63; mode1 79statesmask0draw0 then mode2+geometry1. Armed sweep622states
allmask3, actualparent*palmskin*bindPalm vsIKwrist max1.2997408238568653e-7;
replaydrawdelta1916,6346solves each. 16bothEyeimages compact15-armed-sweep01,
initialbothEyes clippedwrists, stages0/3/5 examinedcuffsconnected. AsymmetrybareR
alsoappears c58holstered (geometry05 stage0); not by itself newregression.
ControlledSDKoff/on/off identicalneutralfixture compact15-armed-ab01 shows gun
andpalms unchangedwhilecuffs/sleeves connect. Previous between-session/early
capture gunorientationdifferences are NOT evidence of IKchangingguns.
Holstered nativegrip tap succeeds, candidatefails:59statesmask0,Stage63 andstages
advancecurrentframes butFlushframe/ArmGeometryframe stayold, attempts/solvesflat.
Disabled0, gracefulownedexit, restoration-compact15 all49onlyDLL/PDB. No tracking/
reach qualification yet, no release IK. Suspect nativeordering orhandparentgate,
NOT proven until freshholstered ArmProbe trace. Do not simplyrelaxframeguards.
Next reuse exactc68 (no rebuild) freshprivate order16 session, controls1/geometry0.
LoadobservedarmedDeadCity thenholsterBEFOREcreatingPIDarm-probe marker; ArmProbe
state mustremainemptyuntilholstered. Freshinspect_buffertrace13 PDBorder16-symbols,
read_arm_probe16.py 256x4304rawrecords validatesc68hash/exe. nativeorder/parents/raw
palettes identify scheduling. Need autonomousworkcontinue, no humaninputneeded.
SDKclient18 adds onlyone neutralfixture; client19 AB3stages togglesownHcontrols
withRAIIoffcleanup, posezero/griptrigger0, exactNull+simdriverguards retained.
PublicContext7ABB andPass42DF baseline restoredaftercompile; VRPoseoptionaltracking
metadata anddocs remainuncommitted. Gunalignment deferredreminderstillactive.

HISTORICAL CHECKPOINT (superseded):
CURRENT c67 closed/restored49; c68 corrected compact acquisition fullbuildpassed.
IMPORTANT correction: normal-geometry-fnv01 bytes51616 is COMBINED13152index+
38464vertex bytes; min0/max1201 prove1202vertices x32. c67 guard usedcombinedsize
asvertexsize, rejectedcompactStep14=2 beforehash/remap/create. Noarm/replaydraws.
Deferred0 immediate; restoredonlyDLL/PDB, all49verified restoration-compact14.json.
arm_deferred15.inl changes exact measuredsize38464 only; no otherguard relaxed.
c68 DLL2447322B2055CF4D6F7DC2516FB56A17CBF2B30B7DC207E443995DF4F0FBC55B,
PDB1BDD1919B40966FB0D61A828C3C4EB3E86FA6EE42E06A4A4A8141533F839A9C9.
Context7ABB andPass42DF publicoriginal restoredaftercompile. Freshprivate runtime
launch next, mode1captureonly geometry0, freshPIDmarkerafterarmedDeadCityobserved.
inspect_buffertrace13.exe freshPDB compact15-symbols.txt; observe_compact15.py.
Then compactstep6/FNV/nativecapturestep5/stages+qualified prerequisite; onlythen
mode2+geometry1 and immediatebothEyevisualinspection. Still autonomousworkneeded.

HISTORICAL CHECKPOINT (superseded):
CURRENT c66 closed/restored49; c67 compact native sleeve build complete.
Root cause measured: sleeve vertex pool91980800 exceeds64MiB CloneInputBuffer
cap. stage201E_INVALIDARG; allcontext/device/VB/IB owners same. c66 noarmdraw.
Accepted baseline restored (restoration-buffertrace13.json), onlyDLL/PDB.
Private arm_deferred14.inl copies exact51616 vertex/13152index bytes at once,
checks nativeFNV284370619E3D2907 before rebase; existing CaptureOverrides zero
start/base, preserved indexordering/material/tessellation/instance0. No guards
relaxed. c67 DLL2A0F65768993DBECA3829C8015FB4943D93ABB2088212CCA6E1484B2DC99E605,
PDB27D600FE363C9AF56F4B95117A32C1D8FDF019BBFE92D340197B1558CC7B5CA6.
HackerContext-compact14.cpp/private NativeVisualPass-buffertrace13.h temporary
compile only; public Context7ABB and Pass42DF original hashes restored. Reader
observe_compact14.py uses fresh compact14-symbols.txt. inspect_buffertrace13.exe
supports new compactStep14/hash/bytes fields via namespace. Runtime notstarted
yet; do guarded private launch/install, mode1 geometry0, freshPID marker ONLY
in observed armed Dead City. First acquisition counters, then independent arms
and bothEyes mode2 only onpasssuccess. No humaninputneeded; continueIKautonomous.
Gun alignment separately deferred reminderactive. H5.00GiB C9.08 afterc66.

HISTORICAL CHECKPOINT (superseded):
CURRENT c66 PRIVATE buffer acquisition observation session active, supersedes c65.
PID23400 launch-buffertrace13.json / owned-buffertrace13-runtime.json.
DLL2AC4C259E57B178FA6C44E7B1040E133AEE6639940DAC1B4AC39A33FC6959A7B,
PDB684A25B8610A2FD4815F57E1963D2FE50CE6146A205C3A7315DC27B7E9CB9DE3.
Public HackerContext7ABB... and NativeVisualPass42DF... restored byte-exact after
fullcompile. Header NativeVisualPass-buffertrace13.h same c65 acquisition policy,
records ib/vb descriptors [bytes,usage,bind,cpu,misc,stride] and exact canonical/
context/vb/ib device pointers. NativeVisualReplay::bufferTrace13 size88; step200
rangeguard,201VBclone,202IBclone,203instancecreation; own captureStep12 records
immediatefailure. inspect_buffertrace13.exe into buffertrace13-symbols.txt; reader
observe_buffertrace13.py exacthash/symbolguards. Headeronly one-shot metadata,
no per-frame logging, nativewrites, arm/replaydraws. deferred09-control1 observation,
geometry06-control0. Marker VisualGestures/arm-probe-23400.txt NOT created yet.
Currentgame startup. Observe title/menu/Continue/loading/world thenmarker+counters
and exact bufferTrace13. Do not change clone/ownership/range guards until measured.
c65 failed E_INVALIDARG80070057 after tessellation guard, step2 beforebuffer/instance
acquisition completion; 119states mask0/gates3/draw0. Disabled immediately, owned
session gracefulclosed, all49 restored verified onlyDLL/PDB restoration-tessellation12.
Native tessellation already exactlymeasured c64, do notundoHS/DS. c66 preservesit.
Need continue autonomousIK, no humaninputneeded. Main pending: native deferred
sleevevisual+armed/holsteredbothEyes, perSidetracking/reach, releaseasset/cache/menu/
scales/equipmentboundsaudit/performance. Gun alignment deferredreminderactive.
H4.51GiB free, C9.13 beforec66. Oldowned BMPs gzipbyteexact receipts preserved.
Use restore_owned09.ps1 only afterdisabled diagnostics+GRACEFULownedMetroexit,
Experimentbuffertrace13 Markerarm-probe; exactprivate SDK/Path/StartTime guards,
archivesPIDmarker and49hashrestoration; preservespreviousreceipts with newreverify.

HISTORICAL CHECKPOINT (superseded):
CURRENT c65 PRIVATE native tessellation replay capture-only session ACTIVE.
PID5864 launch-tessellation12.json / owned-tessellation12-runtime.json.
DLL59003DB09E5D84250E54DAEBDE9C61E13D50D9489C267B67494608FBDE807711,
PDB7347E08AF05C742C2AD4419CB8EF164DC23CDDD58908400035195D8D71A9898C.
Public HackerContext and NativeVisualPass restored byte-exact after fullbuild.
Private NativeVisualPass-tessellation12.h extends audited3-control-point HS/DS:
HS no resources, DS cb1/5,t0,s1. Private DS inputs owned, per-eye DS camera bytes,
current surface snapshot; DS material reuses PS clone when nativeSRVidentitysame.
No native resources written. Default VS/PS replay paths unchanged. arm_deferred12
replaces09, geometry09 currentstage prerequisite retained. deferred09-control1,
geometry06-control0: capture-only, NO arm/replay draws. Enablemode2 only after
captureResult0, lastGate63, stages/qualified advancing and no baseline visual
change. Then geometry06-control1, deferred09-control2, private rotation/body
tracking/reach fixtures; if failure disable0, gracefulownedexit+all49restore.
observe_tessellation12.py exacthash and tessellation12-symbols.txt resolvesfields
including captureStep12 (own immediate NativeVisualReplay::acquisitionStep12).
Inspector inspect_deferred09.exe resolves allArmDeferred/Geometry fields for5864.
Marker VisualGestures/arm-probe-5864.txt NOT created yet. Currentgame startup.

c64 complete scoped diagnosis: Pipeline11frame26398 topology35 (3CPpatchlist),
sequence2/checksumverified. Actual+tracked VS/PS/HS/DS/GS ANDbuffers allidentical.
VS79BA9F1ECFAF0CA1 PSBC31139F95CF5B4C HS8BF3CC0AC76E07C4 DS5F26ACBF2EE1482C,
GSnull. Native tessellation ACTIVE, helper triangle-only rejectioncorrect, no
stale pipeline. Keep native hull/domain; never cleartessellation/video settings.
Scope proof pipeline11-analysis.json. c64 closed, all49 restored (first output
receipt accidentally overwritten by second verification; exact firstrestore
results recovered from tooltranscript inrestoration-pipeline11-first-transcript.json;
restoration-pipeline11.json is second49verification empty restoredlist).
restore_owned09.ps1 now preserves earlierreceipts viafresh reverifyfilename.
No human needed. Continue IK: native deferred visual+armed/holsteredbothEye,
perSide tracking/reach, releaseassets/cache/menu/scales/equipment/performance.
Currentbodygrabbounds include wristforeRows45/48 and102, audit beforeacceptance.
Gun alignment reminder afteracceptedIK active; do notmigrate guns duringIK.

HISTORICAL CHECKPOINT (superseded):
CURRENT c64 pipeline observation-only session active, supersedes c63 block.
PID38360 launch-pipeline11.json / owned-pipeline11-runtime.json.
DLL5969BBF4F08E24F07DECF08BBA5300F3C2228EE352F276C363CC5E5C9A8953FA,
PDB175C8B2885D8F82FD13DE9596694FC5CBD507E5401A02ACC4985AE0FD41588E2.
Public HackerContext and NativeVisualPass byte-exact baseline restored afterbuild.
HackerContext-pipeline11.cpp + arm_deferred11.inl use same c62 guard/policy/no draw;
one-shot Pipeline11 static size280 records exact native topology, source-scoped
capture rejection tag, actual/tracked shaders/pointers/hashes and IA/CB buffers.
pipelineSequence11 / pipelineChecksum11 prove complete CPU record. inspect_trace10
resolves all ArmDeferred09 fields into pipeline11-symbols.txt. observe_pipeline11.py
reads arm+deferred counters. NativeVisualPass-trace10.h unchanged guard includes
volatile acquisitionTrace10; global textureShape10 can come from OTHER equipment
acquisition, must not infer sleeve texture failure. Scoped pipeline11.rejectionTag
captures exact immediate own failure. c63 globaltag365hex = firstguardHS+DS bound,
GSnull. Exact primitive topology and actual vs tracked state still unmeasured.
Need diagnose stale versus active pipeline before any adaptation. No IK/replay
mode2 enabled. geometry06-control0, deferred09-control1. Marker38360 not yetcreated;
currentgame startup. Observed source hashes original7ABB... and42DF... afterbuild.
c63 gracefully exited, all49 restore-owned09 Experimenttrace10 receipt onlyDLL/PDB.
Current independent tasks remain: correct deferred pass+armed/holsteredbothEye,
trackingperSide/reach, releaseassets/cache/menu/scales/equipment/performance.
No human input needed. Continue autonomously under existing userpermission.
Gun alignment afteracceptedIK reminder remainsactive, do not work on it now.

HISTORICAL CHECKPOINT (superseded):
CURRENT c63 trace-only private session active, supersedes c62 block below.
PID31656 launch-trace10.json / owned-trace10-runtime.json; DLL63133516816501DB4CD5A8E3D3DE66327C8012E27F01E27E277D05F0082E67CC,
PDB1F38BEA61E5AC6434BDFB5C70AF79840C7F0FABADCFEADFE85A0A6C4457FA426.
Public HackerContext / NativeVisualPass restored byte-exact after full build.
NativeVisualPass-trace10.h identical guards + acquisitionTrace10 tags and failed
textureShape10 only. No policy change or IK/replay rendering. deferred09-control1,
geometry06-control0. c62 capture rejected E_NOTIMPL80004001 with stages/qualified/
draws all0; controls0, owned cleanup, all49 restoration-deferred09.json onlyDLL/PDB.
Find exact trace tag before adapting any unsupported pipeline/resource. Reader
observe_trace10.py exacthash/symbols guarded; inspect_trace10.exe additionally
reads NativeVisualReplay::acquisitionTrace10 and textureShape10. Trace symbols
resolved in trace10-symbols.txt for31656. Arm marker not created yet. At main
transition after title confirm. No human input needed; continue autonomous IK.
Reusable restore_owned09.ps1 takes Experiment trace10 / Marker arm-probe after
GRACEFUL owned game exit and diagnostics disable; exactruntimePath/StartTime and
SDKNullsim guard then49hashrestore/archiveMarker. Do not forcekill game.
H6.19GiB free after owned losslessBMP archival and c63 build; ~2.81GiB reclaimed.

HISTORICAL CHECKPOINT (superseded):
CURRENT PRIVATE c62 ACTIVE: deferred native sleeve capture-only qualification.
Game PID25372, launch-deferred09.json / owned-deferred09-runtime.json.
DLL F8799DDECE331E308066E7C6F1DDE48E766F13D35892AEFE1916268A004BB8C3,
PDB D4F642CEAD393FD412C6C2EE70D0EF7852481A1FE291CBCF1B33B25AF4A9B05F.
Public HackerContext and NativeVisualPass restored byte-exact after full build.
arm_deferred09.inl private Stage captures exact native sleeve inputs via existing
Pass; snapshots current parent/palette/cameras and copies surface constants into
owned buffers; existing stereo MRT/depth reused. deferred09-control=1 observes,
geometry06-control=0 leaves arms unchanged. Mode2 renders only after native
hands complete. Enable rendering only after capture/late stereo guards pass.
ArmGeometry09 requires current staged sleeve, actual submitted palm targets,
per-side readyMask. Private Pass adds bounded draw range + owned constant copy.
observe_deferred09.py reads both arm fields and deferred counters guarded exact
DLL/exe/PDB. deferred09-symbols.txt current PID resolved before gameplay.
Marker VisualGestures/arm-probe-25372.txt NOT created yet at this checkpoint.
Current game is at DeadCity loading; observe prompt, advance then armed world.

c60 passed: 64 CPU/GPU parents, max2.98e-8, rotation/material exact. Session
closed; all49 restoration-parent07.json. c61 passed 691 mask3 states, endpoint
parent*skin*bind max1.449e-7, 2165 solves each, but sleeves missing. Root cause:
all128 paired capture rows are [sleeve,hands], so current-hand goals arrive too
late for original sleeve draw. Disabled immediately, session closed, all49
restoration-geometry08.json; only DLL/PDB changed. Need deferred sleeve visual,
then independent tracking/reach, release cache/assets/menu/scales/performance.
201 owned raw BMPs losslessly gzip archived, exact decompressed SHA verified,
~2.81GiB reclaimed on H; original receipt lossless-bmp-archive09.jsonl. PNGs remain.
Do not stop: user authorized autonomous IK; no human input needed yet. Gun
alignment remains deferred reminder gun-alignment-after-ik after accepted IK.

HISTORICAL PRIOR CHECKPOINT (superseded):
CURRENT PRIVATE c60 ACTIVE: armed compute-parent observation ONLY, no IK hooks.
DLLBE8B8B71B4C62E9C545C29EA06FA8D6EE34DAE38AF47C95C59222E301D905F1C,
PDB2C6BAD4B02214278FCB4659550B88951AE62E0CB468607325C15F038DAF83B08.
launch-parent07.json / owned-parent07-runtime.json identify exact session.
HackerContext original restored after full DX11 build. Probe7 reuses existing
64-byte staging: at most64 readbacks,30 game frames apart, no gun/hand/game/input
writes. Activate VisualGestures/arm-parent-probe-PID.txt only in armed gameplay.
Resolve ArmParentProbe07::state size22024 into parent07-symbol.txt. Reader
read_arm_parent07.py bounded45sec, row344,count64 exacthash/exe/PDB guards.
Needs SDK rotation sweep to compare actual GPU output to current CPU shadow +
ApplyWeaponParamsCPU with exact dispatchParams; do not correct capture until measured.

c59 PID33748 hypothesis FAILED: Armed right-parent copied only on CPU branch;
normal armed hand uses kWeaponComputeDispatch GPU branch. Current-frame predicate
correctly refuses stale parent.778 records,masks0/1,rightattempts/solves0;
left2397 matchingattempt/solve. Failed candidate disabled immediately; exited
gracefully, exact runtime stopped, marker archived, restoration-geometry06.json
verifies49 accepted baseline paths; only DLL/PDB restored to c50.
Uncommitted public VRPose getter optional trackedHands metadata (same existing
snapshot). Before06 cpp/h snapshots preserved; compiledc59 and trackedHands3
runtime records agree. No production IK rendering hooks committed.
Privatecore06 caches measuredsource once, solves one sideactualParent*palmSkin*
bind, boundedclavicle, single-side skin/twist;57581 controls pass. Audited sleeve
right0/3288,left3288/3288; mask3usesfullnativecall,onlyonevaliduseshalf. Eye0/eye1
armedpalette explicitlybound/restored inprivatec59 butarmedruntimeNOTqualified.
Core/helper/source/candidate allH. SDK17 ik-reach nine boundeddepthstages ready,
not usedyet. No human needed. Continue compute-parent trace then integration,
per-side tracking/reach, scaling/rig/performance and physicalcomfort later.

CURRENT SESSION CLOSED: c58 PID39672 exited gracefully, exact owned runtime
including private Room Setup stopped; marker archived. restoration-geometry05.json
verifies all49; only DLL/PDB restored to accepted c50. geometry05-control.txt=0.
No active game/runtime/reader/compiler. HackerContext original byte-exact restored.
Public shared body getter + HandArmBodyFrame now compile/full DX11 and qualify
781/781 completed states, zero body-local shoulder drift, view projection error
1.0876e-8. Real head motion/physical fit/performance remain unqualified. Source
VRPose cpp/h before05 snapshots preserved. Getter currently unused in production.
C58 symmetric bind halfwidth.1849787357 + native-centre height/depth converted
via actual body/view at first valid frame: Y-.14407076/Z-.022907915. Explicit
inference, not measured wearer anatomy.16 both-eye images; neutral/roll cuffs
and watch connected. Recenter195 states all complete, generations0/1 body epochs
4374/4375. No invalid-history interval sampled; do not claim observed clearing.

New pure HandArmReach.h/test_hand_arm_reach.cpp, not runtime-integrated:
clavicle sphere / arm reach annulus, closest rest shoulder, preserve measured
clavicle length and never hand target.2k circle oracles exposed387 coupled strict
clamps from rounding<=4.4409e-16. Coordinate-scaled IEEE inset fixed that root
cause;38250 tests pass including coupled non-clamping. No visual acceptance yet.

Next per-side goals from ACTUAL submitted parent * actual bound palm skin * bind
palm. This is c53-proven equivalent for normal free hands; armed right must use
unchanged actual gun/right parent, never migrate gun to HandModel (reminderafterIK).
Compute each side after its hand draw-parent/palette are finalized, then sleeve
runs independently: normal right0/3288,left3288/3288 offline verified. Trace armed
draw order/current raw/uploads; do not use prior-frame endpoints if not ready.
Expose cached body validHands with epoch to gate each side from existing snapshot,
no extra input poll. Preserve pump/native scene/charger/journal/clothing owners.
Private source tables/helpers stayH; don't publish game-derived data. Need remove
per-frame formatted FNV identity / private probes before a normal play-test build.
Keep working; no human currently needed. Scale/rig/performance work remains.

CURRENT SESSION CLOSED: c57 Metro4332 exited gracefully, exact owned runtime
including private Room Setup stopped, marker archived. restoration-geometry04.json
verifies all49 fresh protected paths; only DLL/PDB restored to accepted c50.
geometry04-control.txt=0; no active game/runtime/reader/compiler. Original
HackerContext source restored byte-exact. Private source/candidate/images on H.
C57 measured native-reference replay:786 same-frame completed states,16 both-eye
captures; neutral/roll inspected cuffs/watch connected, elbows bend downward.
Source neutral reference c54frame12147;15 transported recovery controls,
135 independent twist controls23912 checks. Asymmetric diagnostic shoulders
still not physical/universal torso fit. Anatomical wrist offset rotates while
HandModel origin is held; position variation includes default/expired fixture.
Normal sleeve offline index ranges: right0/3288, left3288/3288, no cross-side
vertices/triangles, exact mesh/stream hashes in normal-sleeve-side-ranges04.json.
New public pure HandArmBodyFrame.h + UNUSED VRPose GetArmBodyFrameHeadRelative
getter avoids item-layout contamination and shares existing cached body yaw.
Pure5344 checks pass; full DX11 compile and runtime getter qualification pending.
Sources VRPose.cpp/h preserved before changes as body-frame-before05-* on H.
No new input polling/orientation owner/global searches. No shoulder defaults yet.
Next qualify shared body frame, measured native-view->head/body conversion and
explicit inferred/calibratable shoulder fit, then per-side reach/armed/scales.
No human needed. Keep working; do not finish at this checkpoint.

# CURRENT ACTIVE IK: c56 twist/reset qualified; next natural shoulders/elbows

Unattended authorization continues. Do not stop for optional human data. Gun
alignment reminder heartbeat gun-alignment-after-ik remains quiet until IK
completed and accepted; guns are separate follow-up. Branch codex/ik-arms.
No human currently needed. Independent torso/armed/scale/rig/performance work remains.

CURRENT SESSION CLOSED: c56 PID32728 old Touch and PID35980 tracking Touch both
exited gracefully. Exact owned runtimes (including new private Room Setup) stopped.
Markers archived. restoration-geometry03.json and restoration-tracking04.json
verify all49 fresh protected paths; only DLL/PDB restored to accepted c50-02.
Original source byte-exact restored. geometry03-control.txt=0. No active game,
runtime, reader/compiler. Private helpers/candidates/images remain on H.

c56 DLL0B93123B4A835D06A7EC5D1A5A77815AB1D94D4CC3CDECAB2E817CD5A80BE270.
54 independent Rodrigues controls pass9575 checks, ambiguous half-turn previous
history handling/atomic invalid history included. 16 both-eye rotation images,
1079 consistent completed sweep states (not every image state temporally),
recenter generation0->1 clearing/recovery:196 states/59 invalid/137 completed.
New independently leased tracking-validity simulator driver DLL34D606D367861E75650D50F6AD3D40A5CCC8E32146CE589F4545FC99F49B6436;
offline controls + standalone SDK valid/invalid/valid both connected hands pass.
geometry03-tracking04-analysis.json:392 states,307 completed, two invalid
intervals/history clears/recoveries, both cuff counters advance. Old driver
rejected tracking before any loss; that earlier attempt is NOT qualification.

hand-client16 private fixture derives neutral palms +/-.15,-.12,-.5 using actual
HandModel component inverse; tracking ticks in left/right receipts. Read-only
observer requires exactDLL/exe/PDB and stable same-frame header; all bounded.
New runtime-touch-tracking02 prepared and preserved, normal global config unchanged.
geometry03-symbols.txt now PID35980 addresses; session-specific copies preserved.
Re-resolve PDB addresses on next launch. Fresh protected baseline remains c50.

Native geometry root remains asymmetric fixed DIAGNOSTIC shoulders, bind bend
produces unnaturally wide elbows. No universal torso/head-neck offset qualified.
All3 audited skeletons include neck but NO head/camera; bind root != headset datum.
Next bake measured native neutral arm/palm reference to remove bind T-pose bend,
then establish explicit torso shoulder model with existing cached equipment frame.
Armed guns must remain unchanged, scale1-only limitation needs engineering, cached
identity/performance/prologue/equipment paths need regression gates before release.
Static getter/accessor leads remain unresolved; don't call guessed native setters.
Do not end work at this checkpoint. See IK_ARMS_DEVELOPMENT_2026-10-13.md.

# Prior checkpoint (historical)

# ACTIVE: October 13 IK arms

Dustin authorized starting IK arms with unattended computer/game/private SteamVR
access; continue until his participation is needed. Branch codex/ik-arms from
09afb9f. Owner docs/IK_ARMS_DEVELOPMENT_2026-10-13.md is the current checkpoint.
Accepted hand baseline c50-02 is preserved in fresh 49-path baseline under
H:/MetroVR-private-work/ik-arms-20261013. Native c51 capture passed 128 paired
sleeve/hand frames; c51 restored all protected paths. New measured rig exporter
and atomic skin writer pass focused controls plus 90 native oracle cases.
They are not integrated into runtime IK; do not call the feature complete.

PRIVATE EXPERIMENTS COMPLETE: c51 native draw copy, c52 sleeve weight sweep,
and c53 actual accepted wrist-target comparison. C53 max position residual
1.693e-7 native units (128 samples per hand), seven sampled rotations.
Matrix audit confirms neutral and +/-0.6 yaw/pitch/roll; G/compositor counters differ. c54 failed coherent cuffs: native hands draw before sleeves on shared b8;
same-frame gate correctly leaves cuff counters zero. All49 restored to c50,
PID37164/private runtime closed. c55 fixed measured reference geometry is building.
No human participation needed. See current owner for exact experiment gates.
Both-eye images and acknowledged stages show localized native sleeve deformation;
right upper-arm visibility is partial. C52 Metro exited gracefully, exact owned
runtime stopped, marker archived, all49 current user paths verified/restored.
Accepted c50-02 is installed again. No active game/runtime/reader/compiler.
Temporary source was removed byte-exact after building and is preserved on H:.
Do not commit diagnostic includes/markers or game-derived arrays.

CONTINUE: connect a measured two-segment solve to verified wrist targets in a
private normal/free-hand prototype, preserving palms/fingers/controller contacts.
Use explicit native shoulder inputs first to isolate geometry from body inference;
then qualify a shared body-frame shoulder/reach model. No human participation is
currently needed; don't stop for optional hardware data. Gun-alignment-after-IK thread heartbeat is active: remind once after completed/accepted
IK, then pause. User requested guns position/rotation improvement after IK.
No goal or
publication was created. See owner for exact receipts and remaining gates.

---

# October 13: hand position and rotation accepted by Dustin

Dustin replied "Yep that's perfect" to the installed c50-02 hand check.
This is now the last user-accepted hand baseline, superseding c41 for this scope.
user-accepted-c50-02.json records the reply, scope, source commits and verified
installed DLL/PDB hashes in H:/MetroVR-private-work/controller-palm-20261013.
Preserve this build before future experiments. Take a fresh save/settings baseline;
previous restoration receipts describe pre-test files, not current user state.
Do not change or close Dustin's active testing session because of this feedback.
No further physical hand-fit test is required for his setup. Other drivers and
armed gun migration remain outside this acceptance.

## Installation checkpoint before Dustin's acceptance (historical)

Dustin resumed: "Continue. You have permission to do whatever you need. Do
whatever you can without me because I'll be unavailable for awhile."
The prior PAUSED section below is historical; do not treat it as current.

c47 was physically rejected: straight controllers rendered both hands upward.
Cause: its hand consumer paired the fingers -Z model basis with HandGrip rather
than HandModel/palm. Runtime Quest Plus charts differ by 44.437deg; Index 55.474deg.
No angle is baked into the fix. c49 reads Space::HandModel, retains legacy when
missing, and stores METRO_HANDPALM 2 offsets in vr_controller_hand_palm_v2.txt.
Source committed 6c94a90. No armed gun change. Physical fit remains unaccepted.

Evidence: H:/MetroVR-private-work/controller-palm-20261013. Fresh 49-path baseline
preserves Oct13 saves and current normal SteamVR settings (9522186A...), not the
older Oct12 receipt. baseline-receipt.json archives rejected c47; verified-
baseline-receipt.json uses the same current user files plus accepted c41.
Final private Metro exited gracefully and its owned runtime stopped. All 49
protected paths were restored and verified before installing c50-02. Only
DLL/PDB now differ; saves, settings, legacy calibration/layout and held-item
rigs are preserved. No game, runtime, reader or compiler remains active.

c49 private Touch rotation 567 rows/557 stable and Index 567/558 stable passed;
full palm orientation is checked by converting the existing syringe reference
through its own bind, not comparing syringe orientation directly to palm axes.
Touch recenter 1,346 rows: first new input/both hands frame 53063, one mixed
pre-draw external row; no sustained settlement wait. Right knife/grenade/syringe
pickup/carry/rotate/cancel passed, 12sec armed native fuse; stock 3/2/0/4 plus
five syringes unchanged. Geometry negative controls detect the old wrong chart.
Pure mount 6,426, calibration 25,200, provider 35 checks plus 20,000 steady frames
passed; default-off build passed.

Index menu testing exposed a second root cause: changing tabs with right grip
nudged right preview X .002m. The fallback scanned axes2..4 without type checks,
including scalar grip. c50 caches vector metadata, reuses finger axis2 data,
accepts only trackpad/joystick fallback, invalidates on device/property events
and retries transient failures <=1Hz. Absent optional properties are cached None.
Menu-closed frames add no query; stable menu frames stay cached. Only VRPose.cpp
and new ControllerMenuAxes.h differ from c49 production sources.
19 pure menu/scalar/vector/cache/retry cases and 20,000 steady frames passed.

Final c50-02 Index testing proved tab grip leaves both previews unchanged,
independent right/left Apply persists exact .002m test offsets, and another tab
cycle adds no adjustment. Those private offsets were archived during restoration;
vr_controller_hand_palm_v2.txt is absent for Dustin's fresh default test.
567 rotation rows/558 stable passed with both local offsets applied. Both-eye
captures were inspected; both grips produced gradual 0/.25/.5/.75/1 curls.
Stock stayed 3/2/0/4 and five syringes after the menu closed. The cached healing
count reads zero while the menu blocks its update, not an inventory loss.
Final candidate and hand-flags-default-off builds linked successfully.

INSTALLED: c50-controller-palm-menu-axes-02.
DLL 8914DA8B0967A321F629B80C9C2FF6A3F82A05B65AD1C63E2D99108B073D73DF.
PDB 80A2634AB640A04855610473298A38231CBCC333FCCD7BDECD4253E91F43FE9B.
Receipts: installed-candidate5002.json, restoration-index5002.json,
menu-index5002-qualification.json, curls-index5002-qualification.json,
poses-index5002-analysis.json and source-scope5002.json in the evidence root.
No private diagnostics or extra GPU resources are in this candidate.

Next required check: Dustin's actual-controller hand position AND rotation,
before changing calibration. Private tests prove frame composition and tested
paths, not physical palm fit, all-driver compatibility or hardware frame time.
Do not promise all controllers align automatically: missing HandModel retains
legacy. Armed gun placement/aim/effects are still legacy; archived c48 research
is preserved, not integrated. No new goal, automation or publication.

---

# PAUSED at Dustin's request (2026-10-12)

Dustin: "I'll do it later. Pause for now." Stop task work until he resumes.
No Metro/private SteamVR/compiler remains. No automation/active goal was created.
The optional actual-controller probe is complete. The physical hand test is
pending for later; do not launch apps or restart his testing session on your own.

Branch: codex/controller-grip-attachments (production commit84a402f).
Owner: docs/CONTROLLER_GRIP_ATTACHMENTS_2026-10-12.md.
Evidence: H:/MetroVR-private-work/controller-grip-20261012.

INSTALLED for later physical testing: c47-controller-grip-cache-recovery-01.
DLL710143B25A728AD811BFD4FD530E44E8E563D24A9FD06E0E6B7F970430E19E3C.
PDB621D47A3B2A4761BC562F86A4ACD50EFCD3B965410F15D4623C83F28EF6FD409.
Only DLL/PDB differ from the latest47-path baseline. Saves, legacy calibration,
layout, eight held-item rigs and newer normal SteamVR settings are preserved.
New grip v1/temp and private capture marker are absent. The candidate changes
qualified free hands/left normal hand, NOT armed gun placement. Physical fit
has not been accepted. c42 was pre-task installed but rejected for physical fit;
c41 remains last user-accepted. The new features stay default-off in project.

Actual Galaxy XR connection presents Touch/Quest Plus render models with valid
static grip data on both roles. Eight actual matrices passed600 checks; the48-
model census supplied336 static fixtures and passed25,200 composition cases.
Private Touch/Index/Vive mounts passed. c45 calibration passed independent-hand
Apply, free/armed menu routing, restart persistence and digital grip support.
c46 corrected the left startup/recenter gate, preserving legacy basis capture.
c47 fixes advertised component queries latching after one startup failure;
29 exact-provider boundary checks and10,000 steady frames passed. c46's default-
off build/link passed; subsequent provider include is excluded in that mode.

c47 live rotation:536 stable rows, grip error<1.13e-7m; watch/captures passed.
Stock3/2/0/4 throwables and5 syringes unchanged. Recenter published both hands at
first new-origin render frame81415. One external row caught input before that
hand draw (old81413); next observation had81415. Do not claim zero mixed-phase
rows or sub-frame latency proof. No sustained old settlement delay remained.

Native gun investigation is preserved, not yet integrated. c48 bounded draw
capture contains128 paired right-hand12132/SMG16251 frames. Hand draw precedes
gun in every pair; both native instances match, raw/uploaded3856-byte palettes
are current and identical at these draws. The gun-root-relative anatomical grip
varies up to4.89e-4 in rotation coefficients/1.56e-4m in translation during this
idle sample. Do not replace it with an unmeasured static offset. Draw-time data:
weapon-draw-vive4801-smg.bin, provenance .json, analysis-arrays.npz. After-frame
map reads are exploratory: Metro reuses the game palette, and the private left
CB right region alone is not authority for the native right draw.

c48 diagnostic DLL87681C4924128BCBB6C99BBB2B5D184B87064D4A86423FA7D8EF0D8FA09DB7B8
and PDB26269F0DAA8967EC80C553870C8697DE012A6200D7EDD411439F3C005DEAC215 are archived
in candidates/c48-native-controller-weapon-probe-01. Its16 temporary source
insertions were removed; HackerContext.cpp restored exactly toA67F6AF696AAC6F756836CC6F04B214D7DBA78C126B5660E3F35B2EDCE905443.
Private inl/reconstructable source remain on H:, never committed to production.
Metro exited through Quit Game; exact owned runtime processes stopped. Marker
was archived reversibly. restoration4801.json verified47 baseline paths before
installing qualified c47; hand-candidate-installed-after4801.json verifies that
only the installed binaries then changed. No private capture remains enabled.

USE baseline-weapon-probe4801-receipt.json (or baseline-after-user-normal-
receipt01.json for46 original paths) for any later rollback. These preserve
Dustin's newer normal steamvr.vrsettings after his normal controller measurement;
never restore older normal settings over it. Preserve generated files by archival.
All heavy artifacts/build objects on H: (~17.9GiB free at last check).

ON RESUME: continue universal PCVR architecture, not a Galaxy-specific tune.
Read physical-test feedback if supplied. Independent native gun work must not
stop for optional hardware input. Next: current-frame common attachment derived
from native hand parent/palm and measured controller grip; keep gun rendering,
canonical barrel/reticle/shot direction and effects on the same transform;
preserve two-hand support and separate calibration semantics. No gun consumer
or ControllerWeaponMount.h has been implemented yet. Special skeleton/fallback,
real hardware physical fit and AMD/NVIDIA frame-time qualification remain.
Dustin's earlier broad permission applied to active task work, but the explicit
pause currently supersedes it. Do not resume until asked.

Historical records follow; their "latest" labels reflect earlier tasks.

# Latest result: holstered right-hand mount follows controller rotation

c42-free-right-hand-mount-01 is INSTALLED and qualified in private Metro.
Dustin accepted the c41 grenade fuse appearance; those sources are unchanged.
The independent right hand had a saved palm mounting offset fixed in head
coordinates while its parent rotated. A measured replay established the cause.
The offset now rotates by the existing physical delta before view cancellation,
preserving the exact neutral pose. Charger and weapon placement remain unchanged.

DLL SHA256: 942B2F9953CDEBF7FBF0E80F7EF2F77205CD87E6239E14E882B93CF638912EDD
PDB SHA256: EB31B9D7EBBFFA17A10FCA4A96D6CD24A31B30446E3DC51DDDC159FEA6CF5696
Branch: codex/head-aimed-body-throwables
Owner: docs/FREE_RIGHT_HAND_ROTATION_2026-10-11.md
Evidence/rollback: H:/MetroVR-private-work/body-throwables-20261009/native-fuse-20261011/hand-pivot01
Fresh baseline-receipt.json covers 44 files and the accepted c41 DLL/PDB.

Normalized controller-relative mount drift: baseline .125328 m; candidate
2.00e-7 m over +/-0.6-radian yaw/pitch/roll. Both neutral hand transforms match
exactly; left hand unchanged. Both-eye captures inspected. Right knife, regular
grenade and syringe pickup/carry/rotation/cancel passed; grenade arming/fuse,
analog curls and shoulder drawing/reholstering passed without stock consumption.
Eight targeted C++ tests pass. Live scope is current normal-hand profile, 1.0x;
physical headset feel and other level/hardware coverage are not claimed.

All 52 compiled source hashes match; only HackerContext.cpp and new
FreeHandPlacement.h differ from c41. No new queries, reads, allocations or
release diagnostics. Private Metro exited through Quit Game; owned private
SteamVR stopped. All 44 baseline files restored/hash verified, then qualified
DLL/PDB installed. Only those two protected files differ. No game/runtime remains.
Saves, normal settings, layout/calibration and eight hand rigs are unchanged.
Next: Dustin's normal-headset check of free right-hand rotation. Preserve that
active session until he requests a restart/close. Heavy artifacts remain on H:.

# Latest result: flat held-fuse layer removed; smoke preserved

c41-native-fuse-no-flat-01 is INSTALLED and qualified in private gameplay.
Dustin clarified that everything should remain except the red-circled flat layer.
The complete native smoke group is preserved; the held renderer excludes only
weapons\group_items\fitil_iskry_02_sm. The retained main spark tuft is centered
on the measured wick point, as originally requested. Native shared definitions,
world/thrown effects, input, inventory and damage behavior are unchanged.

DLL SHA256: 5E5FE1C67BA4033C78A515233C3B4249B7540E543B43F1A4B3B932F8CC8C3AAC
PDB SHA256: 74F2631A860555BC15524331F4AC955F6605AD7B4F62A7FCD95FEE70403AAF12
Branch: codex/head-aimed-body-throwables
Owner: docs/NATIVE_FUSE_COMPONENT_PLACEMENT_2026-10-11.md
Evidence: H:/MetroVR-private-work/body-throwables-20261009/native-fuse-20261011/removal01
Fresh rollback: removal01/baseline-receipt.json (44 protected files).
Final restoration and installed-file receipts are in that same directory.

All three grenade types passed in both hands, including native consumption.
A 17.016-second armed hold passed native cycle restarts, movement, 45-degree yaw,
both-eye captures and cancellation without consumption. 498 prepared samples
were visible/unblocked; all recorded retained-center-to-wick chart errors were zero.
A bounded native submit observer proved preserved smoke/main-spark submissions
and zero excluded flat-child submissions. It detached before cleanup. Only the
NativeThrowableFuse.inl build source differs from verified c40-03; all 51 source
hashes still match the installed candidate. No extra global particle hook,
camera, render target, physics or device query was added to release.

Private Metro exited through native Quit Game. The owned private runtime is
closed. Original saves, normal runtime settings, calibration/layout and eight
hand rigs are restored/hash verified; only qualified DLL/PDB differ. No normal
headset session was opened. Headset visual acceptance is the next user check.
Preserve that active user test session until Dustin asks for a change/restart.
Build objects, native game assets, captures and fixtures remain private on H:.

# Latest result: native grenade fuse effects installed

c40-native-held-fuse-03 is INSTALLED and privately qualified. This supersedes
c39's rejected procedural sparks. Regular, sticky and incendiary grenades use
the game's native weapons\fitil and weapons\fitil_smoke in either hand.
The cue follows the measured fuse tip, survives long holds by reusing native
visual cycles, and clears on cancellation/release. No damage/cooking timer or
inventory change is added by the cue.

DLL SHA256: 3894A908D202D9E6C3DC8E620CF66A76A39598C60E489FE9654B7843C459884E
PDB SHA256: 04E26969DE48CDC758328388A355890FE4E15681292FDB52E520CA07F309668A
Branch: codex/head-aimed-body-throwables
Owner: docs/NATIVE_HELD_FUSE_2026-10-10.md
Evidence: H:/MetroVR-private-work/body-throwables-20261009/native-fuse-20261010
Rollback: before-native-fuse40-runtime01/receipt.json (44 protected paths).
All saves, normal SteamVR/OpenVR settings, calibration/layout and eight hand
rigs were restored and hash verified; only qualified DLL/PDB differ. All owned
private Metro/SteamVR processes are closed. Normal headset visual acceptance
is the next user check. No normal/supervised VR session was launched.

Short native throws passed all three grenade types in both hands. The final
build also passed a 16.985-second armed hold, controller translation and
45-degree rotation, both-eye captures, and pause cancellation without stock
consumption. Native wrappers are reused across visual cycles. c40-02 expired
its native effects during long holds and was immediately rolled back; do not
install it. Use actual recorded item enums when classifying replay artifacts.
One right sticky target selected a nearby regular grenade while stock remained;
the separate actual right sticky check passed. Pickup code is unchanged.

Heavy build objects/captures stayed on H:. Automatic approval review rejected
deleting disposable c40 intermediates with "blocked by policy"; they remain.
Do not delete the snapshots, candidate DLL/PDBs or native RE/runtime receipts.

# Latest result: revised reference-style fuse sparks installed

Dustin approved normal/private runtime switch: "We can try it and see how it looks."
c39-reference-spark-streaks-02 INSTALLED after Dead City private gameplay tests.
DLL 3D73738D7C66E4920B75C672B330704FE81F8B0D77CAC5AEF4324D7A83093A03.
PDB 48E31DA971C9D82847F9CD4B34CFCB429022500705F60C16FA3634888F863AEF.
Original yellow core + 25 irregular 3D spark ribbons, no copied video artwork.
Both eyes/both hands/all three grenade types captured; regular and sticky
state traces prove prepared-only cue and one native consumption per throw.
Incendiary both hands captured; stock4->2, but right throw lacks full trace.
Timed right incendiary pause cancellation hides cue/item; stock unchanged.
GPU/WARP stereo/alpha/context and calibration/count tests already passed;
50 production source hashes verified again before final installation.
First launch exited before prepared FX; c38 restored immediately, then c38
and exact c39 retry stayed running. Cause unproven; no guessed startup fix.
All owned Metro/private SteamVR processes closed. Restored/verified44 protected
paths before installing only c39 DLL/PDB. Saves, user settings, normal SteamVR/
OpenVR registry, layout/calibration and eight hand rigs match pre-test baseline.
Evidence H:/MetroVR-private-work/body-throwables-20261009/fuse-reference-20261010:
restored-baseline44.json, final-protected44.json, candidate-throws01.jsonl,
candidate-sticky-cancel01.jsonl, candidate-cancel02.jsonl, stereo BMPs.
Sticky fixture private/process-local only: independent reader proves0->2->1->0;
redirected fixture callback log empty, not evidence. No fixture installed.
See GRENADE_SPARK_REFERENCE_2026-10-10.md for evidence and qualification limits.
Preserved rollback c38 / source9d6d570; artwork source committed583f770.
Await Dustin's normal headset visual acceptance. No active user test session;
do not launch a supervised normal VR game without headset/runtime Ready.
No AMD hardware or whole-game frame-time result claimed. No subagents.

---

# Latest work: reference-style fuse sparks candidate, not installed

Dustin says c38 is visible but visually poor; supplied watermarked fuse-sparks
MP4 as reference. Original procedural revision: yellow core, 25 irregular
3D spark ribbons. No stock video/asset reused. c39-reference-spark-streaks-02
BUILT, not installed/live qualified. GPU/WARP stereo/alpha/context and existing
calibration/count rendering pass; full build50source hashes.
DLL 3D73738D7C66E4920B75C672B330704FE81F8B0D77CAC5AEF4324D7A83093A03.
PDB 48E31DA971C9D82847F9CD4B34CFCB429022500705F60C16FA3634888F863AEF.
Installed c38 unchanged: 8B5EB9D214CBDF6818218C3FB422D5A09933D2C1CACCE0B3A804FF719242EE17.
Prior source baseline9d6d570 retained. No input, timing, mount or hand changes.
Evidence H:/MetroVR-private-work/body-throwables-20261009/fuse-reference-20261010;
fuse-preview-03.gif actual standalone shader, magnified, not in-game proof.
See GRENADE_SPARK_REFERENCE_2026-10-10.md for measured reference and iterations.
Normal SteamVR server39636/compositor39976 is open, no Metro. PRESERVE it.
Asked asynchronously whether Dustin authorizes closing it for private runtime
qualification. Await approval; do not install/launch or close normal session
without it. All prior c38 private processes were closed/restored last turn.

---
# Latest result: prepared grenade fuse cue installed

Dustin accepted c37 pickup improvement, then requested visible fuse feedback
and authorized private game/SteamVR work. Original procedural ember + five
sparks at measured native mesh fuse ends, regular/sticky/incendiary either hand.
Uses existing Armed state. No cooking timer or projectile FX change; native
throw/inventory/timing, all hand transforms and calibration remain unchanged.

INSTALLED c38-prepared-fuse-cue-01:
DLL 8B5EB9D214CBDF6818218C3FB422D5A09933D2C1CACCE0B3A804FF719242EE17.
PDB B6652438AB52CDBCDB7D152C7AB7F225E3F261D5A688857703EACD99B9D52003.
Full build50sourcehashes, GPU/WARP fuse/stereo/alpha/context tests and existing
ownership990/pickup89/routing80/healing163+633/calibration/count tests pass.
Actual Dead City private tests: all3types/bothhands cue, persists after trigger
release, one consumption/throw. Timed pause cancellation hides cue/held item,
stock unchanged. Earlier externally timed Escape missed window; excluded.
Sticky process-local fixture2 consumed; refused delayed restore after interface
changed; current stock0. No fixture in installed build.
All owned Metro/private SteamVR processes closed. 44 protected paths verified
baseline plus testedDLL/PDB only; saves/settings/layout/calibration/8rigs intact.
Evidence H:/MetroVR-private-work/body-throwables-20261009/fuse-cue-20261010.
Baseline before-fuse-cue01/receipt.json and accepted source3d98ab4 retained.
See GRENADE_FUSE_CUE_2026-10-10.md. Need Dustin's headset visibility/comfort
acceptance; private nullHMD does not establish that. No active test session.

---
Previous records follow.

# Current result: knife/syringe arbitration fixed on both hands

Dustin authorized private desktop/runtime tests with "Go ahead." c35 source
root traced from supplied video; no guessed hand offset was applied.
1. Right early arbitration required current mask publication before its update:
   snapshot51303 / mask51302 excluded knife before geometry, selected syringe.
   Accept same/immediately preceding publication only in early arbitration;
   exact current state remains required for actual acquisition.
2. Left non-face syringe fallback bypassed arbitration. Apply existing nearer
   throwable comparison once to that fresh fallback press; retain owned syringes.

INSTALLED c37-input-arbitration-both-hands-01:
DLL E3B6A0EFCF7E7FF20D000D82578FDBF8FBBE1AA5259B5ADFD795CFDF91F22F37.
PDB CBA0D6844503CEF213632F96F23EC366903DA3A641CDD8B7E0750C8AC8894BE1.
Full build49source hashes, normal/shared healing163/633, actual availability30,
body89 and shared-route80 pass. Only2 production input INLs change; calibration,
hand/held transforms, rigs, renderer and native throwing remain identical.
Final actual-gameplay private test: knife both hands, syringe both hands at own
mount, return clears, stock [3,2,0,4] and5syringes unchanged;491 coherent samples.
Left knife lift mesh also reviewed. All owned Metro/private SteamVR processes
closed. All44 protected paths match original baseline plus new DLL/PDB only.

Evidence on H:/MetroVR-private-work/body-throwables-20261009/palm-contact-video-20261010:
c37-final-verification.json, c37-final-live-both-hands30.jsonl,
c37-left-lift-visual31-held.bmp and final-protected-paths.json.
Exact-PDB read-only reader: Builds/head-aimed-throwables-20261010/read_palm_route_c37.py.
Baselines before-palm-contact-runtime01 (c35), before-palm-both-hands-runtime03
and before-palm-headless-runtime04 (c36), before-palm-final-runtime05 (c37).
One run invalidated by NVIDIA LiveKernelEvent141/compositor restart: restored
verified baseline immediately, then retried. Additional loading-screen and idle
left-controller attempts explicitly excluded. Confirm real scene pixels AND
controller delivery; valid actor/body caches alone can exist during loading.

Need Dustin's normal-headset test of original palm-centred knife reach, both
hands (right gun holstered), and syringe selection at its own mount. Private
null-HMD tests do not establish real head-motion/visual alignment from the video.
If an offset persists, read actual poses/frames during that reach. Do not fit an
approximate transform from2D footage. Preserve any user-started testing session.
See KNIFE_PICKUP_CALIBRATION_FIX_2026-10-10.md for detailed measured evidence.

---
Historical pre-investigation state follows (superseded).

# Current investigation: palm / wrist knife contact

Dustin supplied 2026-10-10 16-30-26.mp4 in C:/Users/Dustin/Videos.
Clip shows right-hand palm crossing knife, successful pickups after farther
reach; he reports wrist contact required despite palm calibration outline.
No proven cause or production changes. Installed fix02 A787A2F1... remains.
Read-only exact-PDB collector prepared/syntax checked:
Builds/head-aimed-throwables-20261010/read_palm_contact_live01.py.
Use --pid CURRENT --seconds60 --out FRESH absoluteJSONL path onH.
It uses only ReadProcessMemory, verifies executable/DLL hashes, collects snapshots,
contact/hand frames, grip state/curls and calibration/camera fields20Hz.
PDB maps/frame extracts: H:/MetroVR-private-work/body-throwables-20261009/palm-contact-video-20261010.
WorldScaleSettings888710+12; Gview3096, correction3208, eyes3568, frame4860.
Normal gameplay Ready requested asynchronously; no reply yet, no Metro active.
Preserve normal SteamVR session; noUI/newlaunch without user readiness.
Video alone cannot determine3D contact or grip timing; do not guess anoffset.
See latestfollowup in KNIFE_PICKUP_CALIBRATION_FIX_2026-10-10.md.

---
Previous records below.

# Latest candidate — knife pickup and grab calibration fix

Dustin tested candidate04: throwing works well, but syringe wins knife pickup;
left only grabs low on pouch, right cannot. Throwable wireframes absent.
Diagnosed measured pouch/hand/syringe overlap plus fixed legacy5 sizing/render
limits. Candidate c35-knife-calibration-fix-02 is INSTALLED, not live-VR-accepted.
DLLA787A2F1FDB80544FD49B68C12E8C895716F000A68A03F716260126A758E326C.
Baseline44 paths at H:/MetroVR-private-work/body-throwables-20261009/knife-calibration-fix01/receipt.json.
Final expected44 paths match (onlyDLL/PDBreplaced). Native throwing and allheld
transforms/rigs unchanged. Syringe/throwable overlap chooses closer eligible
centre, knife pickup includes exact rendered pouch, broad face sphere cannot
steal throwable contact. Mask/filter contact/retained ownership preserved.
Calibration supports9 types, either hand,15box capacity, V1->V2size migration.
150277geometry/storage,89body,80shared-route checks and hardware/WARP stereo
renderer checks pass; fullbuild49sourcehashes match. Live VR still needed.
No Metro launched, normal SteamVRserver3480 preserved; Dustin is present so
follow desktop-presence and supervised-launch readiness rules. Do not stop/reset
his session based on results. See KNIFE_PICKUP_CALIBRATION_FIX_2026-10-10.md.
Dustin may place knives on arms after IK; future preference, no IK work started.

---
Superseded runtime records below.

# Installed test build — October 10

No Metro or private SteamVR process remains. Candidate04 is installed:
DLL79ECCA7185F2FBC7E442C7A5E08CBBD23737721CB2EB8EF2EE1EA35D31D95BAF.
All44 expected protected paths match after restoring baseline first, then only
installing candidate DLL/PDB. Saves, settings, calibration and eight rigs preserved.
Body grabbing/held rendering/head-aimed native throwing now privately verified
for knife, regular, sticky and incendiary with BOTH hands. Sticky test inventory
was process-local and consumed; no production inventory setter. Actual VR menu
cancellation, death/checkpoint reload, knife/regular regressions and90degcontroller
head-directed release are proven. Unsupported tracking test is explicitly invalid,
not a production failure or tracking-loss acceptance. See latestdevelopmentdoc.
User-facing instructions: HEAD_AIMED_THROWABLES_TESTING_2026-10-10.md.
Next real dependency: Dustin's normal headset/controller acceptance and tracking
loss, plus alternate-skeleton live acceptance. Do not open a supervised VR run
until he says headset/runtime ready. Oldphysicalwork saved3e05ef4/archivebranch.
Current codex/head-aimed-body-throwables; no subagents; no push/public release.

---
Superseded runtime records below.

# Latest runtime state — October 10, candidate04

Dustin is away and authorized autonomous private game/runtime work. No user dependency.
Previous physical work is preserved at 3e05ef4 on codex/physical-throwables-checkpoint-20261010.
Current branch codex/head-aimed-body-throwables; verified milestones25876e8/f0eb80a.
Owned private Metro31552 is loading candidate04, DLL79ECCA7185F2FBC7E442C7A5E08CBBD23737721CB2EB8EF2EE1EA35D31D95BAF.
Private server17668/compositor35600/monitor14756. Restore44 protected paths using
H:/MetroVR-private-work/body-throwables-20261009/before-head-all04/receipt.json if any hypothesis fails.
Baseline is verified head01. Candidate02 failed held fire rendering and was fully restored.
Candidate03 render fix archived; candidate04 also corrects measured overlap ranking from
mount origin to actual mesh centre. 89 focused checks/full build pass. Variant live proof pending.
Head01 proves both-hand knife/regular grab/hold/return/armed release, one native consumption
per launch and normal-scene no-launch cancellation recovery. Sticky/fire and scene transition
remain. Do not claim static geometry proves live visual correctness. Exact all04 symbol/types
and observer scripts under Builds/head-aimed-throwables-20261010.
Use existing guarded controller helpers and Computer Use skill. Eight hand rigs unchanged.
No global runtime/settings changes; temporary outputs/objects on H; bounded C captures.
See HEAD_AIMED_THROWABLES_DEVELOPMENT_2026-10-10.md for current evidence.

---
Historical notes below may describe superseded runtime states.

# Active head-aimed body throwables — October 10

Dustin resumed and explicitly authorized allcomputer/game/privateSteamVR work while
away. Previouspause revoked. Newdirection: grab/hold/return first, then griprelease
throw towardhead usingnative strength. Fullphysicalwork savedcommit3e05ef4,
branchcodex/physical-throwables-checkpoint-20261010; newworkingbranch
codex/head-aimed-body-throwables. See HEAD_AIMED_THROWABLES_DEVELOPMENT_2026-10-10.md.
No user dependency. Keepworking; no subagents.

Current owned private Metro34256 runs c35-head-aimed-release-01, native head-only dispatch.
Private SteamVR server17668/compositor35600/monitor14756, launcher25428.
Preserve44protected paths H:/MetroVR-private-work/body-throwables-20261009/before-head-release01/receipt.json.
Verified pickup DLL/PDB remain in before-head-provider01 and c35-body-grab-hold-01.
KeepCdrivebreathingroom (~17.67GiB); compilerTEMP/TMP
childonlyHprivatecompiler-temp; boundedcaptures only. Do notgeneratehundredsofBMPs.

Firstmilestone integrated: usePhysicalThrowables::Interaction decisioncore
withoutnativelaunch, exactmeasuredregular/knifeholdingprofiles+reference transforms,
actualhand/itemboundsSAT, existingstockcache/opaqueitemrenderpass. Eitherfreehand,
rightonlywhenholstered; oldequipmentkeepspriority. Contextlossreturns reservation.
Private normal-skeleton runtime proves bothhands knife/regular grab/hold/return,
stock unchanged [3,2,0,4], controller-followed props, pressure1 to.45 animates fingers.
Actual finger/palm rows equal measured offline palettes. First apparent sharp cuts
were reproduced on verified C33 at identical closecontrollerpose; fartherZ-.6
renders intact. No production transform/profile correction. First trial restored
all44 paths, then exactsamecandidate tested at fartherposition under freshbaseline.
Native head-only release now verified knife/regular BOTH hands: four requests,
four native launches, four single stock decrements; return/unarmed release consumes
nothing. Native position, strength, spread, inherited velocity and spin retained.
Only owned native provider forward/right replaced with frozen completed-eye axes.
223boundary/12903space checks pass; four hooks installed, no physical motion overrides.
HandFrame272bytes/axes232; native request144unchanged. symbols-head01/types-head01.
Sticky/incendiary, alternate-skeleton runtime, headset comfort and cancellation/
scene recovery checks remain. Keepworking; no user dependency yet.
Archivedcancellationcandidate17 static192/fullbuildpass, liveproofpending; donot
presentasaccepted. Currentcodepreservedincheckpoint; newmodefirstmustnotinstall
nativephysical hooks until release-enabled milestone. Nativeassetfilesnevercommit.
---
# Current physical throwable development — October 10

Continue the authorized grenade/knife work. Dustin gave permission to use the
computer, launch Metro and use private SteamVR until an actual user dependency.
Do not stop at a checkpoint or request permission already given. No subagents.

## Installed state and latest source

No Metro process is active. Installed DLL/PDB are the accepted C33 equipment
baseline, not the throwing prototype. All 36 protected runtime/settings/save
files match the last experiment baseline (`after-fire-exception-20261010-328.json`).
Private SteamVR processes 13208/13708/37048/3508 remain; normal runtime paths and
settings were not modified. Branch `codex/ik-hands-collision`; previous verified
source `9e06658` fixes the actual knife endpoint. New angular adapter checkpoint
is ready to commit, with 141 boundary checks, full build and live evidence below.

C33 installed DLL: 72AE63BEF5A3072B48FB2AB5EB809B05E5A23325797C08F604A1C5112A67AF87
PDB: 4B9AD8093E9336B0CE856829CABB317912BBC8DDEA226DFBD391E2AE2175D706

Candidate14: `H:/MetroVR-private-work/body-throwables-20261009/candidates/c34-world-angular-isolation-14`
DLL: 93E3F4CC6E2ABBBD0601ABD8E1A2E1DB550EB4F53D3A5C6BBF3B1A3F9C6925AB
PDB: 30D152FC1F6C129879306381B7A915E4636E83DC752D719D98DC53FABF0A060A
Exact maps: `c34-native-symbols-14.txt/.json`, `c34-hand-reference-symbols-14.txt`.
Request ABI is now **144 bytes** (world angular velocity at128); HandFrame stays232.
Never reuse the older request128/PDB scripts against this candidate.

## Verified native boundary

All evidence is under ignored `Builds/physical-throwables-20261009`.
Actual native item types: knife0, regular3, sticky9, incendiary13. Type14 is a
claymore mine; older alleged knife tests are invalidated in the development doc.
Real knife fullVT A94F20/componentA50/getter1EA318/count interface6EC. Its animation
callback dereferences an absent holstered HUD. Verified lower path2626E0 consumes
and queues native deferred launch;2910D0 is player notification, not proven
recovery. Native player event1FE770/identifierD076A4 is retained. Source12/139
and geometry150/151 proved real knife release and exact body/native VB matching.

Angular facade753040 rotates input through body orientation, which differs from
model orientation. World setter74BBB0 is called under the original facade lock.
Source now scopes original facade caller263FDF to owned physics, and original
child caller7531E3 receives immutable world radians/second. Original iteration,
orientation lookup, locking and native damping remain. No extra physics query,
body transform query, allocation or production logging. Nested unrelated facade
calls suspend the override and restore the outer scope even after exceptions.
Missing velocity/angular application yields a truthful rejected terminal receipt.

Candidate14 live regressions306/307/308 passed native receipt consumed1/launched1/
rejected0 and angularApplied1 with actual stock: knife worldX2, regular worldY2,
incendiary zero. Axis errors3.50e-6/2.97e-6; zero rotation2.62e-7. Knife damping
.9866664 differs from grenade .9916664 and remains native. Original sweep1,
player exclusion and native environment queries remain intact. No Frida angular
parameter writes were used in these source tests. Sticky stock0 remains untested.

**Observer trap:** Frida interception on handlers that use `_ReturnAddress`
rewrites that address into instrumentation memory. Failed272/285 were this observer
effect. Clean288 uses inner `PhysicalNativeAngularCall`, explicit selection args,
and original body setter trampoline; it passes. Never relax the caller guard.

Incendiary SYSTEM exceptions after receipt are **debug output notifications**:
fire-only324 captured24 RaiseException code40010006/flags0/2params from
OutputDebugStringA, not access violations. Windows SDK defines DBG_PRINTEXCEPTION_C.
Freshmirror325 showed the normal death menu because the zero-velocity fire burned
the simulated player. Game remained responsive. Trace unloading delayed until
owned game stop. All36 files restored328=[]; no speculative fix required.

## Held grip evidence — private, not deployed

Normal left/right hand geometry is combined part1,1177 vertices each, palms51/105,
first finger rows0/54. Part0 right extraction174 was invalid. Normal right default
closed curve is not a mirror of left; held-only retargeting uses measured actual
right bind, preserves exact native joint translations and leaves free hands alone.
Regular profiles left206/right202: both hands42 pressure samples208, zero triangle
intersections. Knife profiles222: actual knife geometry217/right223, both hands42
samples224, zero intersections. Thumb stays at contact control1; four fingers
vary with pressure. Calling all five controls0 triggers the existing all-open
shortcut, so do not use that for held contact.

Alternate family is `rig-inventory/ranger_suit.json`, meshpart0, palms57/126,
first finger rows3/72. Existing remap tool verifies exact named global binds.
Four remaps240 preserve endpoints and palm transforms. Regular alternate pressure247
passes42 samples. Knife initially had12 intersections at full pressure per hand,
all middle fingertip finger22 (diagnosis258). Held-only correction266 uses the
measured collision-free pressure.95 endpoint for that middle finger only; exact
joint translations retained, other fingers and prop unchanged. Full actual mesh
42 pressure samples267 now all zero. Runtime appearance and comfort unverified.

Use reference-relative item constants, not fixed left/right model coordinates.
HandFrame publishes the measured reference from that same render frame. Earlier
left grip measurement23/32/34, right mirrored prop191/204 and reference audit183
explain these transforms; detailed historical notes remain in the development doc
and private `ai-handoff-history-20261010-329.txt`. No native assets are committed.

## Remaining work / next actions

1. Save the angular source checkpoint; continue native lifecycle audit. Phase3
   raw-object ownership, no-attempt cancellation, scene teardown and acknowledgement
   concurrency remain unqualified. Measure native shared reference and pendingC9
   behavior; do not add guessed timeouts/refcounts.2639C0 clearsC9 after launch returns.
2. Qualify sticky release and actual sticky/fire solid mesh correspondence. Regular
   and actual knife native/body geometry are qualified; fire particle matches are
   not a solid mesh proof. Stock fixtures must be private, guarded and restored;
   production must never manually decrement inventory or manufacture projectiles.
3. Package measured held profiles/reference transforms, implement body pickup,
   held item rendering and controller release, then runtime regressions. These
   frontend paths are **not implemented**, so this feature is not user-testable yet.
   Reuse existing controller snapshots, hand publications, native equipment camera,
   cached throwable assets and rendering resources. No global per-frame searches,
   extra cameras/readbacks/queries, allocations or release diagnostics.
4. Verify native contact/recoverability, failures/tracking loss/recenter/menus,
   either hand ownership and existing equipment/holster paths. Keep all9 approved
   equipment mounts/calibration defaults. Human throw feel comes after a usable build.

Pure PhysicalThrowables decision/history/space core already has990 checks and
prior full46-suite pass. Analog thresholds/window/caps still need measured
integration choices; capability-based input must support other controllers.

## Private runtime/tool reminders

PowerShell process-child env only:
VR_PATHREG_OVERRIDE=C:/Projects/Metro2033ReduxVR-Public/Builds/physical-throwables-20261009/runtime-01/openvrpaths.vrpath

`launch_world_angular14.ps1 -Baseline FRESH -Receipt FRESH.json` preserves36 files,
requires C33 and no existing Metro, installs immutable matching candidate and
launches owned hidden process. Stop only owned exactPID/exe, wait exit, restore
matching DLL/PDB from baseline receipt and compare all36 files before next experiment.

Computer-use skill already read/applied. Windows UI uses deferred node_repl +
`globalThis.sky=(await import('@oai/sky')).sky`. Fresh list_windows selects exact
Metro. get_window returns an ARRAY in this runtime; select its sole element before
activate/state. Safe-mode observed modal: Alt_L+n. Refresh root windows afterward.
No PowerShell SendInput. WGC can fail; fresh OpenVR mirrors are supported.

Private `space-client.exe` refuses non-nullHMD/non-MetroSim controllers. capture
left NEW.bmp; menu-input confirm NEW.bmp only after observed appropriate screen.
shoulder-tap .22 -.1 .08 NEW.bmp only with active gun; inspect holster result.
hold-pose right .25 .10 -.10 60 holds for60 seconds, returns after10 seconds;
run bounded trace immediately. Exact hand/device/frame/PDB guards remain necessary.
trace_native.py --pid OWNED --script BASENAME.js --seconds<=60 --out Builds/.../NEW.jsonl
Do not use a bare output name or wrong request ABI. Empty traces are not negative proof.

Builds use isolated build_candidate.ps1, postbuild deployment disabled; exact PDB
inspection helpers regenerate maps. Ignored probe-env holds Frida/SciPy;
plot-env holds plotting packages only. No release dependency changes.

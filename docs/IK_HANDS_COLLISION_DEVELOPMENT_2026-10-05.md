# Articulated hands, weapon drawing, IK arms and world collision

For current installed hand status and the user-confirmed analog update, see
[Analog hands handoff](HANDOFF_ANALOG_HANDS_2026-10-06.md). The opening status
below describes the historical first investigation. The later interaction-design
direction appears at the end of this document.

Status: first offline investigation completed on `codex/ik-hands-collision`.
The user authorized starting these features while they use the computer. This
session used source, existing captures and read-only asset/binary inspection.
It did not launch Metro or SteamVR, attach to a process, install a candidate,
change settings/saves, or claim a new headset acceptance result.

The release closeout handoff remains authoritative for the installed mod:
[HANDOFF_VISUAL_GESTURES_RELEASE_2026-10-05.md](HANDOFF_VISUAL_GESTURES_RELEASE_2026-10-05.md).
The new features are not implemented in the release DLL.

## Baseline and private evidence

Source base is `99b98345705ca875b7538b6043a2d11945fff495`. The initial working
tree was clean. Installed DLL/PDB and supported executable hashes match the
closeout handoff. The preserved headset-verified parent DLL also matches its
185C hash. A tracked-source archive and baseline receipt are in the ignored
`Builds/ik-hands-collision-20261005/baseline/` directory.

Historical research was relocated from the old checkout to the user's research
archive. The original normal-hand vertex/index/palette capture and the existing
memory-layout executable image were recovered read-only and copied into the new
private evidence directory. The image hash is
`92C596E7800196FC87A72660C5C8D78BE0FF3DE861140075DCF2C49406F2FA8E`.
It is an old captured image, not a new runtime observation. RVA indexing is
essential; the on-disk Steam executable is not interchangeable with that image.

The previously reviewed archive decoder was used only for its catalogue and
extraction functions, without its GUI or write/packing functions. All newly
extracted game-derived assets, raw disassembly, rig mappings and capture copies
remain under ignored `Builds`. They must not be committed or published.

## Established findings and limits

**SOURCE:** The existing rendering path splits native hand geometry, replaces
private bone palettes, and supplies controller-relative hand instances. It
already distinguishes an independent right empty hand from the weapon, charger
and journal routes. Scripted-hand ownership is a separate native contract.
The ordinary left hand and several empty-hand routes currently substitute
embedded poses; combat retains native weapon/right-hand animation.

**STATIC / historical capture comparison:** `basic_suit.mesh` part 1 has 2,354
vertices and 12,132 indices. Both streams are byte-identical to the historical
runtime normal-hand capture, including the packed bone and weight bytes. This
closes the asset-to-capture identity question for that part; it does not prove
that an arbitrary future draw belongs to the player.

**STATIC:** Three version-20 skeleton files and 18 hand/arm mesh assets were
inventoried. The normal rig has 56 bone records; the two cinematic rigs have
96. The normal rig has three records per numbered finger chain and the
cinematic rigs have four. Both sides have explicit clavicle -> upperarm ->
forearm -> hand parent chains, plus twist bones. Bone translation norms were
recorded in native units, without assuming a metre conversion or quaternion
component convention. Complete hierarchy and matrices are private evidence.

The GPU bone byte is a compact **part-palette row offset**, not a global
skeleton index. Map byte / 3 through the mesh's bone table to the skeleton
record. The constant-buffer entry starts at float4 row `byte + 1`. Normal
and prologue parts compact their tables differently. Reusing the same rows
because two meshes look similar is unsafe.

The measured skeleton layout is a version byte followed by bounded chunks:
chunk 1 contains a 20-byte header, the counted 38-byte bone records, and
remaining metadata; chunk 2 contains a counted NUL-terminated string table.
A first 37-byte record-width hypothesis failed its index validity control.
Exact bytes at the following record boundary established a two-byte final
field. The corrected decoder validates all three assets, finite/unit rotation
values, record markers, unique names, complete acyclic parents, and arm/finger
chains. The remaining metadata stays uninterpreted; do not mistake this parser
for a complete animation decoder or native evaluation contract.

**STATIC leads:** Named native references include `loc_ik_attach_left/right`,
their second attachment variants, `ik_chains`, `ik_locks_ex`, holster animation
names, and scripted arm/disarm names. These are navigation leads. A name,
registration region or unwind fragment does not prove a callable IK or
equip/holster entry point. One selected unwind region does not fully decode;
the receipt reports that explicitly.

The installed physics DLL reports version 3.3.1.0. The supported executable
imports `PxGetPhysics`, geometry raycasts/sweeps, and a mesh sweep. Bounded
caller inventories were saved. Geometry-against-geometry queries do not by
themselves establish a live world-scene query, filtering, locking, thread
ownership, or hit-record ABI. The accepted character-controller roomscale
path is not a generic hand-collision interface.

**SOURCE:** Right grip currently forwards the secondary action. A future
weapon-grab gesture needs explicit context/ownership, rather than globally
repurposing that button. Existing gameplay/menu/calibration/script restrictions
and native action dispatch must remain authoritative. Recent rendered weapon
presence is useful for rendering, but cannot confirm an equip transaction.

Hand landmarks/contact boxes, watch parents, equipment grasps, support gripping
and pumping depend on current posed geometry. Finger animation must preserve
the calibrated wrist/palm reference and deliberately update affected contact
geometry. Native reload, charger, journal and scripted ownership must yield
and restore cleanly; a blanket palette override would regress them.

## Implementation order and proof gates

1. **Articulated free hands.** Finish tracing native pose evaluation and bind
   transforms; reproduce a known captured pose and prove identity with the
   feature disabled. Establish observed open/closed poses and interpolate in
   the correct local joint space, preserving bone lengths and wrist placement.
   Use the existing input sample: digital grip has animated endpoints, and
   proportional input is optional where a verified controller source supports
   it. Finger visuals must not consume existing actions by themselves.
2. **Weapon draw/holster gestures.** Trace the actual native equip/holster
   producer and state consumer, selected slot, transaction completion and
   restrictions. Keep an empty right hand when genuinely unequipped, and
   request drawing through the native action boundary. Define the holster
   location and gesture after those contracts are established. Validate the
   gun, aim, attachments, firing and inventory against the same native state.
3. **Arms.** Establish whether the existing native IK facilities serve the
   player viewmodel. Prefer that evaluator when it has the needed contract.
   Otherwise implement a measured, bounded arm solve with body/shoulder anchors,
   rig lengths, twist distribution and singularity-safe elbows. Prove mesh
   coverage and shoulder placement before restoring sleeves. Yield during
   authored content and handle tracking loss, recentering and skeleton changes.
4. **World collision and world depth.** First prove a native scene-query
   interface and its world coordinate conversion, ownership, masks and thread.
   Begin with static blocking geometry and measured hand/weapon proxy shapes.
   Cover translation, rotation, starting overlaps and recovery. Resolve the
   requested pose once and share the result with hands, arms, weapon, sights,
   muzzle/projectiles, laser and interactions. Late pose updates must not undo
   contact resolution. Match world projection/depth before removing the native
   foreground depth treatment; changing viewport MaxDepth alone is insufficient.
   Moving props, physical pushing and melee behavior are later, separate work.

Stages can share the offline mapping and ownership work, but integration follows
these gates. Do not introduce guessed joint transforms, per-level exception
lists, or full physics constraints before establishing the needed contracts.

## Performance and compatibility

Use the existing frame input/pose/body snapshots and stable cached native
objects. Resolve skeleton maps on resource/scene changes, not per eye or frame.
Keep joint arrays and query result storage bounded and reusable. Collision
queries must be justified and budgeted; neither hand physics nor IK needs an
extra camera or render surface. Avoid GPU readback for collision or articulation.

Build-time/source and deterministic numerical checks establish only their
stated contracts. Later runtime work needs actual visual/interaction checks
across the normal, prologue, clothing-change and late visible-arm families,
plus cutscenes, reloads, equipment, aiming and scene/tracking transitions.
Measure frame-time consistency/allocation pressure against the exact baseline.
AMD/NVIDIA and controller/headset coverage remain unproven for the new features.

The user's rule to stop below 15% weekly usage remaining still applies. The
initial usage check reported 60% remaining. Follow the current user restriction
on game/SteamVR launch; this document does not authorize reopening them.

## Offline tooling and validation

- `Tools/audit_native_hand_rig.py`: bounded skeleton/mesh decoder, exact compact
  palette mapping, hierarchy inventory and optional historical capture match.
- `Tools/test_native_hand_rig.py`: five test groups covering forward parent
  references, compact/global index confusion, missing/cyclic parents, invalid
  rotations/markers/version/truncation, bad palette rows/indices/weights. Added
  to the standard Python test list; the focused test was run and passed.
- `Tools/inspect_native_vr_hand_contract.py`: bounded, instruction-boundary-
  checked native string and requested-IAT reference inventory. It reports
  disassembly coverage and preserves prior output directories.

Passed in this session: focused decoder tests, all 18 mesh inventories, all
three skeleton decodes, and exact normal-hand vertex/index capture comparison.
Native inventories are STATIC candidate reports, not runtime tests. No release
DLL build, deployment, whole-suite rerun or new headset test was performed.

## October 6 interaction-design direction

After accepting the analog hands, the user proposed body-mounted grenades and
throwing knives, physical throwing, weapon holstering outside towns to expose
the normal right hand, either-hand body pickups, and eventual arm-mounted items
to reduce torso clutter. These are desired features, not implemented behavior.

Source review confirms right grip currently publishes the native secondary
action, while several body gestures and calibrated contacts explicitly assume
the left hand. Generalization therefore needs a shared item/hand ownership
contract, not duplicated gestures or an unconditional removal of right grip.
One hand must own an acquired item; simultaneous grabs must not consume two
inventory items. Native eligibility, inventory counts, equipment transitions,
authored animations and existing support/pump controls remain authoritative.

Recommended implementation order:

1. Prove native weapon draw/holster completion and combat empty-right-hand
   rendering, preserving firing, aiming, attachments, reloads and scripted states.
   The user explicitly prioritized this: a free right hand is needed to test
   shared grabbing outside towns. This is the next implementation milestone.
2. Establish shared hand/item ownership and generalize body pickup admission.
   Validate each item's actual native held-hand/animation path before promising
   that every item can operate in either hand.
3. Trace knife/grenade acquisition, arming, inventory consumption, projectile
   creation and release. Physical release should use the acquiring hand's world
   pose and measured motion, with frame-rate-independent sampling and tracking
   validity. Retain Metro's projectile identity, collision, damage and fuse rules.
   The Helsing arrow's existing native launch correction is a navigation lead;
   its object layout and setters are not evidence for a grenade/knife ABI.
4. Remove the old gameplay right-grip throw mapping only after its replacement
   is verified. Grip then grabs/releases an eligible item or curls a free hand,
   with existing menu/support/equipment ownership taking priority.
5. Integrate measured IK arms and then evaluate arm mounts. Arm equipment must
   follow the solved arm pose and preserve watch, sleeves and cross-hand reach.
   Initial item placement remains a proposed layout pending physical feedback.

This sequence adds throwable-specific engine investigation to the existing
weapon/arm/collision proof gates. Physical throwing can be investigated before
full arms are visible; arm mounts depend on stable solved arms. No new runtime
candidate or input remapping was deployed for this design discussion.

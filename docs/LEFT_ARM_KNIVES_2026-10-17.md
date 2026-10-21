# Left arm knife holder

As of C119, all equipment can move between the body and either arm. See
[Equipment mounts](EQUIPMENT_MOUNTS_2026-10-20.md) for the **PLACE ON** selector
and unified version-3 storage. The left-arm knife placement below remains the
default; the separate arm file is now a legacy import.

The knife and its existing holder attach to the solved left IK arm. The nearby
count, pickup volume and grab calibration follow the same mount. The object stays
rigid when the sleeve stretches, and wrist bending does not detach it from the
forearm. The existing grenade positions and throwing behavior are retained.

To reposition it:

1. Keep **VR menu > Body > IK Arms** enabled. Enable **Equipment Placement**.
2. Close the menu and release both grips. Touch the holder and press either grip
   once, then release. The right controller is easiest for your left arm.
3. Move and rotate the controller to place the holder along or around the left
   forearm or upper arm. Move the left arm too if that makes placement easier.
4. Press the same grip again to attach and save. The nearest arm segment is
   selected automatically. Disable Equipment Placement to resume normal grabbing.

For normal right-hand pickup, holster the gun first. The existing grip/trigger
and throwing controls remain the same. Counts still appear only near the holder.

The saved offset is relative to the selected arm segment, not the head or torso.
Opening a menu, recentering, losing the required tracking or changing the native
rig cancels an unfinished placement. It does not save that interrupted position.
**Reset Placement** restores the embedded forearm mount along with the existing
body defaults. Placement does not automatically fit the holder to the cloth;
adjust its distance from the sleeve as well as its angle if needed.

`vr_knife_arm_mount.txt` stores the optional arm placement. The existing nine-item
`vr_equipment_layout.txt` retains its body-local knife row, used when IK is off.
The new arm file is versioned and validated; saving preserves a `.bak` copy and
replaces the file atomically. Missing files use the embedded default.

Implementation uses the current native IK upper-arm/forearm transforms and the
existing sleeve stretch operation. Rendered attachments require a current-frame
arm sample. Input uses the last completed sample with the existing one-frame
freshness limit. Outfit, reference, recenter and scene-generation changes
invalidate the sample. Missing knife poses do not suppress grenades or a held item.

No controller-model offsets, extra camera, render surface, physics query, GPU
readback or per-frame diagnostic logging are added. Existing equipment assets,
stereo rendering and input poses are reused. The embedded default is Dustin's
saved forearm placement approved on October 19, including its full local rotation.

Verification and exact installed hashes are recorded in the current
`docs/AI_HANDOFF.md`. Synthetic runtime checks establish attachment and input
behavior; physical headset comfort and preferred placement remain Dustin's check.

The October 18 C111 update fixes late-outfit right-hand knife retention and
holstered Equipment Placement. Free and held poses now retain the same current
anatomical attachment publication. IK sleeves and the free-hand pose also remain
active in the VR and native pause menus; those menus still block equipment actions.
Private in-game checks verified right-hand pickup, sustained holding, native throw
consumption, arm-relative placement/save, and normal/Late outfit menu rendering.

The October 19 C112 update separates equipment from sleeve pronation. It captures
the completed position-driven IK targets before wrist twist is applied, then uses
those targets and the existing stretch operation for the holder, pickup volume,
count and placement calibration. Moving the arm still transports the holder;
rolling the wrist no longer spins it around the arm. The sleeve and watch retain
their original twist animation. Saved placements keep their local coordinates;
their attachment frame now excludes wrist roll, so they no longer describe a
fixed point on the twisting cloth. Clearance remains part of placement calibration.

Private Dungeon checks held the actual anatomical wrist fixed through a full
controller roll: the holder's tracking-space position varied by less than
0.000001 metres and its basis by less than 0.000001 per component, while the sleeve
twist changed. Right-hand pickup/hold/throw, placement/save, reset to the embedded
default, VR-menu arms and native-pause arms passed. These are synthetic runtime
checks; headset feel and preferred cloth clearance still need Dustin's review.

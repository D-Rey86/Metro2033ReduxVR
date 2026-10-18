# Left arm knife holder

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
stereo rendering and input poses are reused. Default placement is constructed
once from the audited native bind rig and measured sleeve/holder bounds.

Verification and exact installed hashes are recorded in the current
`docs/AI_HANDOFF.md`. Synthetic runtime checks establish attachment and input
behavior; physical headset comfort and preferred placement remain Dustin's check.

The October 18 C111 update fixes late-outfit right-hand knife retention and
holstered Equipment Placement. Free and held poses now retain the same current
anatomical attachment publication. IK sleeves and the free-hand pose also remain
active in the VR and native pause menus; those menus still block equipment actions.
Private in-game checks verified right-hand pickup, sustained holding, native throw
consumption, arm-relative placement/save, and normal/Late outfit menu rendering.

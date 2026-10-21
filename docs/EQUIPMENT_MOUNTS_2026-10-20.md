# C119: equipment on the body or either arm

All nine movable slots support Body / Left Arm / Right Arm: charger, mask,
filter, syringe row, lighter, knife holder and each grenade type. The syringe
row remains one group. Inventory, counts and native held-item actions retain
their existing behavior.

## Use

1. Open the VR menu's **Body** tab. Set **PLACE ON** to **BODY**, **LEFT ARM** or
   **RIGHT ARM**.
2. Enable **EQUIPMENT PLACEMENT**, then close the menu.
3. Press either grip beside the item, release, move/rotate it, then press that
   same grip again to save. Place beside the desired upper arm or forearm; the
   nearest segment of the selected side becomes its parent.
4. Turn Equipment Placement off when finished. Choose another destination before
   starting the next transfer.

Initial **KEEP CURRENT MOUNT** preserves each item's existing parent during
adjustment. Explicit destination selection avoids accidental attachment to a
nearby arm. Opening a menu cancels an unsaved drag; the other controller cannot
take over or save it. Placement with either controller does not alter existing
native use restrictions, such as the lighter's left-hand action.

Arm mounting requires IK. Position/stretch follows the same completed native
solve as the sleeves, before wrist pronation. Wrist roll does not spin the
holders around the arm. Cloth clearance is user-adjustable; there is no automatic
garment fit. IK-off rendering uses each item's retained body placement.

## Implementation and persistence

`vr_equipment_layout.txt` version 3 stores each item's body fallback, parent and
segment-local arm transform. Entire-layout validation, `.bak` preservation and
atomic replacement protect saves. Missing/v1/v2 layouts keep accepted defaults
and import the legacy `vr_knife_arm_mount.txt`. Version 3 wins thereafter.
Loading alone does not rewrite files. Reset Placement restores the accepted body
defaults and left-arm knife default.

One mount supplies models, pickup contacts, nearby counts, grab outlines and
calibration. Both arm publishers retain frame, torso epoch, recenter, renderer
generation and outfit/reference identity. Missing/stale arm samples suppress
only their item. Menus, tracking/device changes, recenter and native reference
changes cancel unsaved placement. The solver, hand/watch/gun transforms remain
unchanged. Fixed-size state and existing poses/resources are reused, with no new
camera, render target, physics query, device enumeration, rig scan, GPU readback
or per-frame diagnostic logging. File I/O occurs on load or explicit save/reset.

Private C118 tests exposed a shared-cache lifetime issue: opening the VR menu
retired equipment camera/material bindings. With a holstered weapon there was
no native gun draw to reacquire them. Read-only diagnostics measured
`ready=false` and `sceneUpdate.replay=false` despite valid current native context
and poses. C119 separates VR-overlay visibility from native-world lifetime.
The overlay still hides equipment; gameplay exit, state loss and view-generation
changes still invalidate scene resources. Temporary diagnostics were removed
before Release compilation.

## Evidence and limits

- All 54 C++ test programs pass. Attachment suite: 83,915 checks across every
  slot, source/destination pair, controller and segment, including moving arms,
  rigid carry, interruption and malformed persistence.
- Expanded isolated layout suite: 124,764 comparisons, including legacy knife
  migration, v3 precedence, retained body poses, atomic save/reload and backup.
- Private SteamVR/MetroSim, Lost Tunnels, Release C119: filter right arm to body
  with left grip; body to left arm and left arm to right arm with right grip.
  Saved native state and compositor images reviewed.
- Lighter body to right arm with left grip; native left-hand pickup/flame and
  stow while holstered pass. Native right-hand knife pickup from the accepted
  left-arm holder and sustained holding pass without inventory consumption.
- Holstered VR-menu/calibration open/close preserves visible equipment. Menu
  interruption restores saved state. Full Metro restart reloads the identical
  936-byte saved layout and publishes both valid native arm samples.
- Release boundary audit excludes development features. Sealed runtime sources
  match the installed binary. No diagnostics/native trial/test harness enabled.

Physical headset comfort, preferred placement and garment clearance await
Dustin's review. These private checks do not prove every outfit/controller/GPU
combination or establish a measured performance comparison.

Installed Release x64:
`Builds/equipment-arm-targets-20261020/candidates/c119-equipment-scene-lifetime-01`.
DLL SHA256: `7BD761185A87555D88A0E23B67C61EC14B3769CBB978403F125178A951106DA9`.
PDB SHA256: `644675457D356021CEAC96E690A70E8BE82CE473F91F87DCBC50232237D59177`.

Fresh accepted C117 build/settings/saves are protected under this task's
`runtime-baseline`. After private testing, 42 original nonbinary paths were
restored and hash-verified, including Dustin's original v2 body layout and knife
fit. C119 remains installed, IK enabled, placement initially off. Private Metro
and SteamVR were closed. See `restored.json` and `final-verification.json` in the
task build directory. Branch `codex/equipment-arm-targets`; no publication/push.

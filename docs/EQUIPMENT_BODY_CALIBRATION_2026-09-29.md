# Temporary body equipment calibration — 2026-09-29

The closed lighter was accepted by the user before this change. Preserved baseline
DLL/PDB and touched source: Builds/equipment-calibration-20260929/baseline.
Baseline DLL: 13D74696B71F9439258EC956F873FDB25BF126F82E0E60298653E3FC3E0F555B.
Candidate DLL: 7B55A8CE9A1505EE8CB54B3ACD5E2DA8BEC11021A7C35A2C1AACBCC13D1B649E.

## Use
- VR menu > Controls > Body Equipment Calibration. Enable, then close the menu.
- Stow the native lighter/charger and close the journal before enabling.
- Press left grip beside charger handle, mask, filter, lighter, or syringe row.
  Release grip, move/rotate the controller, press again to place and save.
- The five syringes move as one row. All five and the mask are shown during
  calibration regardless of inventory/worn state; this is only a visual preview.
- Turn calibration off in the same menu to resume normal gameplay. Calibration
  starts OFF every launch; saved placements still load. Gameplay controller
  actions/movement are neutral while calibration is on. The VR menu still works.
- Opening the menu, losing tracking, recentering or swapping the controller cancels
  an unfinished drag and restores its last saved placement.
- Reset Body Equipment restores the accepted default layout, and saves it.
- Saved file beside Metro: vr_equipment_layout.txt (five body-local rigid matrices).
  vr_equipment_layout.bak preserves the previous save. Atomic replacement of a
  complete temporary file; failed save restores previous layout in memory.

## Implementation and regression boundary
EquipmentLayout.h contains pure rigid layout/drag math. Shared EquipmentMount
wrapper replaces body-only transforms in every renderer, contact test and
charger/mask/filter acquisition path. Syringe child spacing rotates with the row;
its fixed hand pose is unchanged. Filter timer follows the same existing parent.
Held-item renderer, models, textures, native callbacks, healing audio, filter
replacement thresholds and body orientation policy are unchanged.

Calibration uses the current cached controller/body snapshot, retains the exact
pickup transform, converts through the current body frame when placing, and
cancels on tracking epoch/device/recenter loss. Contact uses the existing rendered
palm tests. Overlapping candidates choose the closest mount to the palm centre.
Normal equipment actions and weapon grip acquisition are blocked for calibration,
including the final press until release. Reuses existing menu input-neutralization.

No added camera, render target, physics query, object/device search, or per-frame
allocation/logging. No input pose enumeration. Layout loads once; file writes and
backup only on explicit placement/reset. Calibration-off input returns after a
small atomic check. Extra visual copies use the existing cached asset passes.
No vendor-specific graphics or headset assumptions added. Hardware performance
and headset visual alignment have not been measured for this candidate.

## Verification
- Release build successful; only pre-existing C4250/LNK4099 warnings.
- Release audit: 14 development-only names absent, required resources present.
- 42,216 matrix component comparisons: default equality across body headings,
  arbitrary two-axis controller rotations, preserved pickup offset, moving torso,
  other mounts unchanged, row spacing rotation. Fresh press/cancel/recenter checks.
- Actual file save/reload/backup and malformed-file rejection checks passed.
- Actual existing filter input 83, healing input 163, lighter ownership 256 checks
  passed. Filter/healing harnesses now use the real default EquipmentLayout adapter.
- Game was closed for installation; matching installed SHA256 verified.
- New VR menu layout, picking and placement in headset remain unverified. Do not
  call static tests runtime/visual acceptance. No game/runtime was launched.

## Accepted calibration defaults — 2026-09-30
User confirmed calibration worked well and requested their saved values as the
public default, retaining menu calibration for others. Embedded all 60 floats
from their vr_equipment_layout.txt unchanged in EquipmentLayout::Layout::Reset.
The original Anchor references remain unchanged because they define mesh/row
child offsets. No pose math, input, rendering or calibration-menu behavior changed.
Missing/invalid file and Reset Body Equipment now select the accepted layout;
valid external per-user files still override it. Mode still starts off.

Baseline DLL/PDB/header/test and exact accepted layout preserved in
Builds/equipment-defaults-20260930/baseline; candidate hash in installation.json.
Verified every embedded float bit-for-bit against the preserved file, missing-file
and reset paths, plus 42,336 component comparisons and existing layout/persistence
checks. Release build and 14-name binary audit passed. Installed with Metro closed;
DLL hash verified and user's layout file unchanged. No new runtime test: this is
an exact data-only promotion of the user-accepted runtime layout.

2026-09-30: Equipment placement and grab-area controls now live in the BODY tab. HEAD TURN FREEDOM controls follow start angle (25-80 degrees, 5-degree steps; default 55), saved automatically as equipment_turn_degrees in vr_menu_settings.txt. Equipment settles 20 degrees inside this threshold. RESET BODY TURNING preserves custom placement and grab sizes; their separate reset buttons use the approved defaults. Installed package: Builds/body-menu-20260930; headset visual check pending.

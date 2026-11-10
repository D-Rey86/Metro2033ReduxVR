# Left-handed controls and viewmodels

Legacy development continues on `codex/legacy-misc-fixes`. **Left-Handed Mode** is in the VR menu under **Controls**. Hold both thumbsticks for one second to open the menu. The handedness change takes effect on the next Metro launch so a controller role cannot change during an equipment interaction. The default is right-handed. **Swap Analog Sticks** independently selects the physical movement and turning sticks. Trolley steering uses the selected turning stick.

The left hand takes the weapon role, including aiming, firing, shoulder holstering, the melee knife grip flip and the mounted gun trigger. The right hand takes the support role. The VR menu continues to use the physical controls shown in its footer. Native gamepad rumble still uses the physical left and right motor assignments.

The current setting is stored as `left_dominant_controls`. Older profiles can contain `left_handed_mode` from a retired aim-only experiment. The left-handed body layout starts from the mirrored defaults and saves separately in `vr_equipment_layout_left.txt`. Palm calibration continues to follow the physical controller.

## Implementation

- Controller lookup assigns logical weapon and support roles at input and pose acquisition. Render placement uses the existing tracked devices, headset views and projection data.
- The weapon mount reflects the authored model around its measured palm point. Hands use their measured palm or wrist anchors. The IK solver works in the authored torso chart, and the completed hands and sleeves use matching culling in both eyes. The watch keeps its face readable on the opposite wrist.
- Turret contact and hand placement use the two measured handle frames. Held hands retain their native finger poses in the moving gun's frame.
- Reload guides and held items retain their reflected visual transforms. Magazine drops and collision queries convert these to proper physics rotations with corresponding reflected geometry.
- The raster state cache preserves the original descriptor, including the extended D3D11 variants where present. It restores the original state after the mirrored draw. This path uses the existing stereo passes and resources.

## Verification evidence

Private evidence is under `Builds/left-handed-20261109`. The isolated tests used copied saves and process-local tracked-controller inputs. The user’s existing SteamVR session supplied the runtime. The traces qualify input, submitted geometry and native game behavior in the captured scenes. Physical headset appearance, every weapon and outfit combination, and other GPU models require separate acceptance.

- The full public source suite passed, including reflected hand and weapon mounts, separated layout persistence, turret grip geometry, reload guide interpolation, magazine drop poses and native throwable release frames. Release x64 built with manual reload enabled and disabled.
- The release binary audit found 46 development-only markers absent and all 48 embedded reload resources matched the manifest.
- Lost Tunnel traces captured the opposite controller roles, dominant aim and fire, left shoulder holstering, and left-hand knife pickup, flip and release. Both hand ranges and the sleeve replay used the flipped raster state in both eyes. See `mirror-02-input.json`, `mirror02-knife-runtime.json` and `stereo03-native-first.json`.
- The trolley trace recorded both hands attached throughout aiming and rotation, about 20 degrees of pitch change, four native shots from the left trigger and no shots from the right trigger. The physical right stick turned the platform about 96 degrees with the default stick assignment. See `stereo03-trolley-runtime.json`.
- The final candidate menu trace used the physical grips, sticks and A button. Changing stick assignment saved independently. Changing handedness saved the requested value while the running session retained its current roles. See `candidate05-left-menu.json`.
- The exact candidate exercised both handedness settings in Lost Tunnel. Each dominant trigger controlled firing, both stick assignments routed movement to the selected physical stick, and each native motor request reached its own physical controller. The Duplet breech opened and closed from the dominant stick click in each mode. The left-handed run also completed native shoulder holstering and the knife grip flip. See `candidate05-right-runtime.json`, `candidate05-right-activate-left.json` and `candidate05-left-acceptance-runtime.json`.
- The exact candidate trolley trace verified automatic grip placement, native left-trigger firing, left-stick steering with **Swap Analog Sticks** enabled, and removal and recovery of the left hand during simulated tracking loss. The four recorded native shots were within 0.17 degrees of the contemporary muzzle direction. See `candidate05-trolley-runtime.json`.
- With the isolated game focused, the left trigger fired the Duplet and the right support hand took a shell from the pouch and seated it. Native inventory changed from one loaded shell and 58 in reserve to two loaded shells and 57 in reserve. The breech closed afterward. See `candidate05-left-duplet-runtime.json`.

## Installation and rollback

See the [weapon visibility follow-up](LEFT_HANDED_WEAPON_VISIBILITY_2026-11-09.md)
for the current install and this status build's rollback files.

The handedness status build was installed in ordinary Steam Legacy and the
isolated Legacy installation. It shows the active weapon hand separately
from the saved setting and adds an `active_weapon_hand` line to the
compatibility log at startup. The settings were preserved, including the
enabled left-handed preference in ordinary Steam Legacy.

Release x64 builds, the public source suite, the release asset audit and a
two-process menu settings test passed. The latter exercised both startup
hands and verified that a menu toggle persists without changing the running
session's roles. The gameplay evidence above is from the preceding candidate
05. The status build changes the menu text and startup log.

| File | SHA-256 |
| --- | --- |
| `d3d11.dll` | `fb14bc20ea13917c208bc4558d316aa52046224efdbd3fa68b32a7246214dde7` |
| `d3d11.pdb` | `07aec893063a85f8c71a3eb8be48816b6736093fd01b81d44c7f672ca2039e6f` |
| `metro.exe` | `183ef65212e351c55a2832c3f3c8b04616b153697913d33b1e27683163f14e15` |

`installed-handedness-status-07.json` records the exact install paths and
file seals. `handedness-status-07-rollback` holds candidate 05's paired DLL,
PDB and launcher pin. `baseline` holds the earlier seated, collision and
haptics build and its settings backups. To roll back, restore the paired DLL
and PDB and the corresponding launcher pin with Metro closed. Preserve
settings the player has changed since installation.

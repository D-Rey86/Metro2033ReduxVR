# Metro 2033 Redux VR beta guide

Use the beta ZIP for installation. It contains `Install.cmd`, `Uninstall.cmd`,
the `Payload` folder, `payload-manifest.json`, and license notices.

## Requirements

- Metro 2033 Redux x64 Legacy 1.0.0.3 from Steam or GOG on Windows 10 or 11
- SteamVR or a compatible OpenXR runtime configured for your headset
- a tracked headset with two motion controllers or an Xbox-compatible gamepad

The installer and launcher require the verified Legacy executable for your store. Next-Gen and the Epic Games Store version are unsupported.

### Select Legacy in Steam

In your Steam Library, right-click **Metro 2033 Redux** and choose
**Properties → Game Versions & Betas** (or **Betas**). Select
**metro_2033_redux_legacy** under **Selected Game Version** or **Beta
Participation**, then wait for the download to finish. If the VR launcher blocks
a launch, **Open Steam Library** opens Metro's Library page so you can change
the selection there.

### Select Legacy in GOG GALAXY

Open **Metro 2033 Redux** in your GOG GALAXY library. In the menu beside
**Play**, open **Manage installation → Configure → Installation** and select
**metro_2033_redux_legacy** from **Beta channels**. Confirm and wait for the
download. The launcher's **Open GOG rollback guide** button opens [GOG's channel selection guide](https://docs.gog.com/gc-beta-channels/).

## Install the beta

1. Close Metro. If you already have an installer-managed copy of the mod, remove
   it with the previous package's `Uninstall.cmd` before upgrading. If you
   installed by hand, use your previous package's manual removal instructions.
   For a fresh game installation, launch Legacy once to create its profile,
   then close it.
2. Extract the complete beta ZIP with **Extract All** in File Explorer.
   Open the extracted folder and double-click `Install.cmd`.
3. Open **Metro 2033 Redux VR.exe** in the game folder. Choose **SteamVR** or
   **OpenXR**, set your VR options, and click **Play**. For OpenXR, set the
   active runtime in your headset software before launching. Both choices use
   the same saves for that store installation. Later launches use the last
   saved runtime choice. The initial choice is SteamVR.

If the installer asks for a folder, open **Manage → Browse local files** in
Steam or **Manage installation → Show folder** in GOG GALAXY. Copy the path of
the folder containing `metro.exe` from File Explorer and paste it into the
installer. The installer skips unavailable drives listed by either store.

The installer verifies the payload, backs up the files it replaces, and
records the installation. It sets Medium quality, Very High tessellation,
VSync Off, SSAA Off, and 16× texture filtering in the active Metro profile.
The profile is under `%LOCALAPPDATA%\4A Games\Metro 2033`.

### Optional Metro OFXR frame generation

If the package includes a `Payload/MetroOFXR` folder, the launcher offers
**OFXR frame generation**. Select **OpenXR** and **True Stereo**, enable it, and
click **Play**. The launcher saves the choice for future
launches. Turn the checkbox off before the next launch to disable the
bundled layer.

Metro OFXR uses its own settings in `MetroOFXR/ofxr_bridge.ini` beside the
game. NVIDIA optical flow is selected by default, with FidelityFX used when
the NVIDIA engine is unavailable. To select FidelityFX directly, close Metro
and change `backend=nvidia` to `backend=fidelityfx` in that file. The bundled
layer runs inside Metro's OpenXR process and takes precedence over a
registered OFXR layer there. Its implementation is based on OFXR V439
release 34 and preserves the 16-bit eye output at higher render scales.

## Manual installation

1. Download this beta ZIP and prepare Steam or GOG **Legacy 1.0.0.3** and
   your headset runtime as described above. Close Metro and remove any
   previous mod installation. For a fresh game installation, run Legacy once
   to create its profile and close it again.
2. In File Explorer, open the folder containing `metro.exe` through
   **Manage → Browse local files** in Steam or **Manage installation → Show
   folder** in GOG GALAXY. Extract the beta ZIP. Back up any game-folder files
   that match the names and relative paths in `Payload` to a separate folder.
3. Back up your active `user.cfg` before changing video settings. Enter
   `%LOCALAPPDATA%\4A Games\Metro 2033` in File Explorer. GOG uses `user.cfg`
   in that folder. Steam uses `user.cfg` in the subfolder for your Steam account.
4. Copy the **contents** of `Payload` into the folder beside `metro.exe`,
   keeping every included subfolder and its files together. Open
   **Metro 2033 Redux VR.exe** there and click **Play** for the first launch.
   The launcher prepares the VR Menu and Firing Range for your copy of Legacy.
   In Metro's
   video options, use **Medium** quality, **Very High** tessellation,
   **VSync Off**, **SSAA Off**, and **16×** texture filtering for the tested baseline.
5. To undo a manual install, close Metro. Use the extracted `Payload` as
   the file list. Remove the files the mod added and restore your backed-up
   originals to their previous paths. Restore your backed-up `user.cfg` if
   you want to revert your video settings. To clear the mod's saved options,
   remove `metro2033vr-runtime.ini` and `vr_menu_settings.txt` beside `metro.exe`
   if the mod created them for this installation.

For manual OFXR setup, copy the included `MetroOFXR` folder from `Payload`
beside `metro.exe` with the rest of the package. To set the choice with a text
editor, add `EnableMetroOFXR=1` under `[Metro2033ReduxVR]` in
`metro2033vr-runtime.ini` and set `Runtime=OpenXR` in the same section.
Use `EnableMetroOFXR=0` to disable the bundled layer. The matching layer and
source are included in the same mod ZIP when OFXR is offered.

## VR controls

Open **Options → VR Menu** from the title screen or pause menu. Open it from
pause to use the in-game placement and preview controls. Restart Metro to
apply settings marked **Requires Restart**.

With motion controllers, the dominant hand aims and fires. The support hand
is your other hand. To switch sides, choose the dominant hand in the launcher,
or change **Controls → Left Dominant** and restart. By default, the left stick
moves and the right stick turns. **Swap Sticks** exchanges those roles and their
clicks. Click the movement stick to sprint. Use **Seated Mode** for a seated setup.

Set **Smooth Turn Sensitivity** under **Controls**. It ranges from 10% to
200% and defaults to 50%.
**Snap Angle** sets the size of each snap turn.

Enable **Auto Holster** under **Controls** to stow a gun when you release the
weapon hand's Grip. Hold Grip when drawing from the shoulder or hip and
release it to stow. Releasing the support hand ends bracing. Auto Holster is
off by default.

In left-dominant mode, **Controls → Original Left-Hand Gun Models** keeps
the Kalash, Kalash 2012, and Revolver in their original model orientation.
The left controller still aims and fires. The option is off by default and
takes effect after restarting Metro.

For an Xbox-compatible gamepad, select **Gamepad head aim** in the launcher,
or enable **Controls → Gamepad Mode** and restart Metro. Look to aim, use the
right stick to turn, and use Metro's gamepad controls for movement, aiming down
sights, reloads, and interactions. Use **Controls → Recenter** to set a new
headset reference.

### Motion controllers

- Tap **Grip** with an empty hand to use an interaction prompt. Physical
  grabs and equipment gestures get first use of the input.
- Hold the support-hand **Trigger** and click the turning stick to
  pause. Use the weapon hand's secondary face button to go back in menus.
- With Touch controllers, use the physical right **A** to jump and **B** to
  toggle crouch with either dominant hand. In left-dominant gameplay with
  **Manual Reload** on, tap **X** to drop a detachable magazine or hold it
  to reload. **Y** cycles weapons. You can also crouch physically.
- Under **Controls → Jump / Crouch**, select **Right Stick Up / Down** to
  use up to jump and down to toggle crouch with the standard stick layout.
  With **Swap Sticks** enabled, jump and crouch follow the turning stick to
  the left controller.
  Hold the support-hand Trigger for the existing equipment commands.
- Hold the physical right controller's dedicated **Menu** input to recenter
  when the runtime exposes it. The headset runtime's recenter function and
  **Controls → Recenter** are also available.

### Pickups and world interactions

Under **Controls**, both **World Items** and **Dropped Weapon Ammo** offer
**Immersive** (default) and **Quick Grip**.

- **World items.** With Immersive selected, hold **Grip** on a loose supply,
  bring it to your chest, and release to collect it. Release it away from your
  body to set it down. To pick up at a distance, look or point at a supply
  until the prompt appears, then tap **Grip** with an empty hand. **Quick
  Grip** uses the aimed tap for supplies.
- **Dropped weapons.** Look at a dropped gun and tap **Grip** with an empty
  hand to collect ammo up to your reserve capacity. With Immersive ammo
  pickup, you can also collect ammo by physically grabbing the gun. With
  **Immersive Pickups** enabled, hold the dropped gun beside either shoulder
  and release **Grip** to swap it for the equipped gun or the last-drawn gun
  if you are holstered.
- **Bodies.** Look at a body and tap **Grip** with an empty hand to take
  available ammo. With **Immersive Pickups** enabled, hold **Grip** on the
  torso or a limb to drag a body. Grip with both hands to steady a lift.
- **Containers.** Hold **Grip** on the edge of a supported lid or door and
  move your hand to open or close it. For a locked safe, collect its key
  and use the safe's **Grip** prompt.

### VR gestures and equipment

| Action | Gesture |
| --- | --- |
| Backpack and journal | Reach over your support-side shoulder with an empty hand, hold **Grip**, and pull the backpack forward. Read the objective on the pack or take the journal with a free hand. |
| Gas mask | Hold **Grip** on the mask on your backpack and bring it to your face. To remove a worn mask, grip it at your face and pull it away. Wipe across the worn mask with an empty hand to clear it. |
| New filter | Hold **Grip** on a spare filter on the backpack or your chest. Bring it to the worn mask and twist your wrist while holding Grip. Check the watch for the new filter time. |
| Charger | Grip the charger on the backpack with your dominant hand to take the pump grip. Squeeze that hand's **Trigger** to pump. To transfer it, grip the fixed carrying loop with the support hand before releasing the pump grip. To pump again, grip the levers with the dominant hand. Release both grips to stow it. |
| Syringe | Grip a syringe from your chest. Touch it to your body or other arm and press that hand's **Trigger**. |
| Flashlight | Tap **Trigger** with an empty hand beside your temple. |
| Night vision | Once you have the goggles, hold the support-hand **Trigger** in front of your face. Pull down to put them on or up to remove them. |
| Lighter | Grip the equipped lighter with a free hand to take it out. |
| Draw or holster | To stow your gun, tap **Grip** with the weapon hand at its holster or over an empty shoulder. There’s extra reach toward the outside and back of either eligible shoulder when stowing. To draw or switch, tap **Grip** at an occupied holster. The revolver draws from your dominant-side hip. |
| Aim and scope zoom | Raise the gun and line up the sights. For a supported 2× or 4× optic, align the scope with your aiming eye to zoom. **Controls → Force Scope ADS** controls whether zoom also uses Metro's aim-down-sights pose. |
| Brace a long gun | Place your free hand under the front of the gun and hold **Grip** to steady it. |

- With three long guns and the backpack weapon present, hold the pack in your
  support hand and click **Grip** at the stored weapon's grip with your weapon
  hand. With a gun drawn, this swaps the two guns. An empty weapon hand can
  draw the stored gun.
- To move a grenade between the pack and a body slot, hold the pack out, grip
  the grenade with your free hand, and release it at the destination slot.
  To throw a stored grenade or knife, hold **Grip** to carry it, look toward
  the target, and release Grip during the throw. Ignite a grenade with the
  holding hand's **Trigger** or by touching its wick to the lighter flame.
- To keep your spare filter within reach while carrying a gun, pull the pack
  forward, grip the filter with your free hand, and release it at the chest
  cue. To move it back, hold the pack out and release the filter at its
  backpack mount. The placement saves when the transfer completes.
- Grip the regular melee knife with a free hand, swing or stab, and release
  Grip to stow it. Tap the weapon-hand **Trigger** to flip its grip when held
  in that hand.
- To move worn gear, choose a destination with **Body → Item Placement** and
  enable **Move Body Items**. Return to gameplay, grip the item with either
  hand, move or rotate it into place, then click the same grip again to save.
  Arm mounts use **IK Arms**, enabled by default. Use **Resize Body Grab
  Areas** to adjust reach and **Advanced** to preview and save weapon or
  support-hand fit.
- In **Advanced**, choose **Save Weapon Fit** to keep position and rotation
  changes after restart. The menu reports whether the save succeeded. For a
  pose-based adjustment, choose **Align Gun to Controller** with a gun drawn.
  Aim the virtual gun where you want it, press **A** to freeze it, then move
  your weapon-hand controller into a comfortable grip and press **A** again
  to save the fit for all guns.

### Controller and vest haptics

Controller vibrations provide feedback for recoil, nearby blasts, damage,
landings, contact, grabs, and successful reload or equipment actions. Recoil
is strongest in the weapon hand.

For an optional bHaptics TactSuit, pair your vest and keep bHaptics Player
running. In **Controls**, enable **bHaptics Vest** and adjust **Vest Strength**.
The vest is off by default.

## Manual reloading

**Manual Reload** is on by default. Enable **Reload Help** under **Reload** to
see the next physical step when a reload action is available. Press **X** for
a button reload in right-dominant gameplay. In left-dominant gameplay on
Touch controllers, tap the left **X** and release it to drop a detachable
magazine, or hold **X** for about 0.4 seconds to reload. For automatic reload
on empty, switch off **Manual Reload** and restart Metro.

- Pull the magazine free or click the turning stick where the gun
  supports it. For a fresh magazine or round, hold **Grip** over your free
  hand's shoulder.
- On the Bastard, Kalash, Kalash 2012, and VSV, hold the free hand's **Trigger**
  as you grip over that shoulder to select military-grade ammo.
- Click the turning stick to open or close the Revolver cylinder or
  Duplet barrels. The Revolver and Duplet also support flick closing. Insert
  each shell separately in the quad-barrel Duplet.
- On the Tikhar, Helsing, or Flamethrower, hold the support-hand **Trigger**
  at the pump handle and move it through a stroke. On the Hellbreath, hold
  the support-hand **Trigger** at the charging bars and press and release that
  hand's **Grip** for each charge.

## Firing Range

With motion controllers active, choose **Chapters → Firing Range** from the
title screen. Tap **Grip** with an empty hand at **Loadout** on the bench.
Choose a weapon, compatible attachments, and ammo actions. **Refill Reserve**
and **Empty Weapon** are useful for practicing reloads. To return to the title
screen, open **Options → VR Menu → Reload** and select the **Firing Range**
row marked **Exit**. Practice leaves your campaign progress in place.

## Uninstall

Close Metro and double-click `Uninstall.cmd` from the same extracted package.
The uninstaller removes unchanged mod files, restores backed-up originals and
reverts graphics settings it applied. It reports files or settings it kept
because they changed after installation. It shows where the backup was
retained. For a manual install, follow the rollback steps above.

## Reporting

Use **Report Issues** in the launcher. Include the beta version, storefront,
headset, controllers, connection method, GPU and driver, runtime, refresh
rate, render mode and resolution scale, and the checkpoint and steps to
reproduce the issue. Attach `vr_compatibility_log.txt` from the game folder.
If the issue spans two launches, include `vr_compatibility_previous.txt` too.

For a more detailed report, choose **Diagnostics** before starting each run.

| Issue | Diagnostic mode | File |
| --- | --- | --- |
| Launch, headset, or GPU | **Headset and GPU compatibility** | `compatibility-detail.txt` |
| Chugging or dropped frames | **Frame pacing** | `frame-pacing.csv` |
| Controls or tracking | **Input and tracking** | `input-tracking.csv` |

For frame pacing, pause and choose **Options → VR Menu → Controls →
Capture Now**, then resume for five seconds. For input and tracking, choose
**Controls → Start Capture**, resume and reproduce the issue, then return to
**Controls → Stop Capture**. Wait for **Saved** before sending the CSV.
An attempt marked **No gameplay captured** produces no new CSV.
Use **Open Diagnostics Folder** in the launcher to find the report. Save a
copy of the report and compatibility log before the next run if you are
comparing settings or runtimes. A short headset clip helps with visual issues.
Review logs and captures for private information before sharing them.

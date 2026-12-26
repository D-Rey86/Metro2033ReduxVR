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

## Manage the mod from the launcher

If your launcher has an **Update** or **Check for updates** button, open it
while Metro is closed. It checks GitHub automatically, including public betas.
**Update available** appears under the title when a newer release is ready.
Check the installed and available versions at the bottom of the main window.

- **Update** downloads the newer version. **Reinstall** downloads your current
  version again, which can repair missing files. Both require internet access.
- **Uninstall** works offline and keeps your mod settings and calibration.
  To remove those too, use the ZIP's uninstaller and choose to remove settings.
- Confirm the game folder before continuing. The launcher checks the downloaded
  ZIP and extracted files before replacing anything. It closes during replacement.
  Wait for the completion message before opening the launcher again. Backups
  are under `Metro2033ReduxVR_Backups` in the game folder.
- If GitHub is unavailable, you can still play. Manual installs and local builds
  are protected from automatic changes. Use the corresponding manual steps below
  if you copied the files yourself.

If your launcher has no update button, including Beta 8 and earlier, use the
ZIP steps below to get a launcher with these controls.

## Install the beta

1. On a fresh game installation, start Legacy once to create its profile.
   Close Metro and its VR launcher. Use **Extract All** on the new beta ZIP
   in File Explorer and open the extracted folder.
2. **Updating?** If you used the installer, double-click `Uninstall.cmd`
   in this **newly extracted folder**. The installer leaves a record named
   `Metro2033ReduxVR.install.json` beside `metro.exe`. The uninstaller reads
   that record. Both commands stay in the extracted folder, so you can
   update without keeping the old ZIP. Press **Enter** when asked whether
   to remove settings to keep your calibration. Wait for removal to finish.
   If you installed manually, follow that version's manual removal steps
   instead. Skip removal on a first install.
3. Double-click `Install.cmd` in the same extracted folder. If you have
   multiple copies of Metro, choose the same game folder for both steps.
4. Run **Metro 2033 Redux VR.exe** beside **metro.exe**. In Steam, use
   **Manage → Browse local files** to find it. In GOG GALAXY, use **Manage
   installation → Show folder**. The copy in the extracted **Payload** folder
   is for installation. Create shortcuts from the installed copy.
   Choose **SteamVR** or
   **OpenXR**, set your VR options, and click **Play**. For OpenXR, set the
   active runtime in your headset software before launching. Both choices use
   the same saves for that store installation. Later launches use the last
   saved runtime choice. The initial choice is SteamVR.

If the installer asks for a folder, open **Manage → Browse local files** in
Steam or **Manage installation → Show folder** in GOG GALAXY. Copy the path of
the folder containing `metro.exe` from File Explorer and paste it into the
installer. The installer skips unavailable drives listed by either store.

The installer verifies the payload, backs up the files it replaces, and
records the installation. It sets Medium quality, Very High tessellation and
VSync Off in the active Metro profile. It leaves your SSAA and texture
filtering choices unchanged. The profile is under `%LOCALAPPDATA%\4A Games\Metro 2033`.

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

1. Download the Metro2033ReduxVR-v0.1.0-beta.13.zip release and prepare Steam or GOG **Legacy 1.0.0.3** and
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
   In Metro's video options, use **Medium** quality, **Very High** tessellation,
   and **VSync Off**. SSAA and texture filtering are up to you; higher SSAA
   costs more GPU time.
5. To undo a manual install, close Metro. Use the extracted `Payload` as
   the file list. Remove the files the mod added and restore your backed-up
   originals to their previous paths. Restore your backed-up `user.cfg` if
   you want to revert your video settings. To clear the mod's saved options,
   remove `metro2033vr-runtime.ini` and `vr_menu_settings.txt` beside `metro.exe`
   if the mod created them for this installation.
   To keep your adjustments, back up the files beginning with `vr_` beside
   `metro.exe` before removing or replacing the mod. In particular,
   `vr_hand_fit_v1.txt` holds your left and right hand adjustments.
   Keep any older `vr_empty_hand_fit_v1.txt` and `vr_weapon_aim_v1.txt` files
   alongside it. They supply your starting poses and stay unchanged. To
   return to Beta 8, remove the newer mod files, reinstall the Beta 8 ZIP
   and restore your backed-up settings. Beta 8 ignores the new file.

For manual OFXR setup, copy the included `MetroOFXR` folder from `Payload`
beside `metro.exe` with the rest of the package. To set the choice with a text
editor, add `EnableMetroOFXR=1` under `[Metro2033ReduxVR]` in
`metro2033vr-runtime.ini` and set `Runtime=OpenXR` in the same section.
Use `EnableMetroOFXR=0` to disable the bundled layer. The matching layer and
source are included in the same mod ZIP when OFXR is offered.

## VR controls

Open **Options → VR Menu** from the title screen or pause menu. Highlight a
setting to see what it does below the line under **Back**. You can read the
description without changing the value. Open the menu from pause to use the
in-game placement and preview controls. Restart Metro to
apply settings marked **Requires Restart**.
A **!** marks a change waiting for restart. If you see **Save Failed**, check
that Metro can write to its installation folder and try changing the setting
again. At the main menu, the camera turns and tilts as you move between
options. You can turn your head to look around throughout the transition.
This works independently of the Scripted Scene View setting.

In the **VR Menu**, tap up or down to move one row, or hold to keep
scrolling. Tap left or right for a single slider step, or hold to adjust
continuously. Release to stop. Switches change once per press.

With motion controllers, the dominant hand aims and fires. The support hand
is your other hand. To switch sides, choose the dominant hand in the launcher,
or change **Controls → Left Dominant** and restart. By default, the left stick
moves and the right stick turns. **Swap Sticks** exchanges those roles and their
clicks. Click the movement stick to sprint. Use **Seated Mode** for a seated setup.

With motion controllers, open **VR Settings → Controls → Height Adjustment**
to raise or lower your view in seated or standing play. Move left or right in
1 cm steps, from −30 to +30 cm. The setting is saved automatically. Set it
to **0 cm** to restore the original height. Nearby surfaces can limit the
adjustment. Scripted cameras keep their own height.

**Crouch Height** adds a separate adjustment when you use the crouch button.
Choose −40 to +20 cm in 1 cm steps. Try −10 cm if floor pickups are hard to
reach. This moves your view and hands together and leaves physical crouching
unchanged. Set it to **0 cm** to keep the standard crouch depth.

In **Trolley Combat**, turn both hands together as if you were rotating the
mounted gun. You can look around freely while keeping your hands still.
The turn stick still works and takes priority while you use it. For stick-only
steering, switch off **VR Menu → Controls → Trolley Body Turn**. It starts on.

**Trolley Turn Sensitivity** controls how quickly the seat follows your hands.
The default **100%** responds on the next game update. Lower it in 5% steps
to a minimum of **10%** for smoother motion. A 30° turn still moves the seat
30° at every setting. You can turn through a full circle in either direction.

Use **Controls → Trolley Stick Speed** to adjust the mounted gun's turn stick
independently, even with body turning off. The default **100%** keeps the
original speed. Try **50%** for finer aim or **150%** for quicker turns.
The range is 10% to 200% in 5% steps. On-foot turning stays the same.

Under **Controls → Recoil Control**, **Two-Handed** (default) halves weapon
kick while your support hand grips the weapon. **Aim Down Sights** halves
kick when you raise the sights to your eye, even one-handed. In this mode,
holding the gun low with both hands gives full kick. Accuracy stays the same.

Enable **Controls → Cosmetic Two-Hand Grip** to keep the support hand visible
while the dominant controller alone sets the direction. The option is off by
default. The Revolver always uses the cosmetic grip. You can bring your hands
side by side to engage it.

Choose **Picture → Scripted Scene View** for story sequences.

- **Original** keeps the previous scripted camera behavior.
- **Free Look** keeps the horizon level when you face forward. Turn your
  head to follow the action. Some scenes set your forward direction once
  as they start or cut to another shot.
- **Follow Cam** (default) follows Metro’s scripted turns and tilts. You can still
  look around. Choose Free Look if automatic camera motion feels uncomfortable.

Turn on **Picture → Hide Scripted Arms and Guns** to hide your character’s
arms and weapons during story scenes. It defaults to off and works with
either dominant hand. Your normal hands return when you regain control.
Some objects still move with the story animation. For example, the journal
briefly floats off the desk at the start of Exhibition with this option on.

**Picture → Brightness** and Metro’s Gamma slider adjust the same setting.
Use **UI → Reflex Brightness** to adjust the red marker. The marker can
disappear when it moves outside the visible glass.

Set **Smooth Turn Sensitivity** under **Controls**. It ranges from 10% to
200% and defaults to 50%.
**Snap Angle** sets the size of each snap turn.

**Controls → Head Bob** adjusts the movement Metro adds to each footstep.
Choose Off, 25%, 50%, 75% or 100% (default). Try 50% for gentler movement.
Your own head movements still track at full scale.

Enable **Auto Holster** under **Controls** to stow a gun when you release the
weapon hand's Grip. Hold Grip when drawing from the shoulder or hip and
release it to stow. Releasing the support hand ends bracing. Auto Holster is
off by default.

In left-dominant mode, **Controls → Original Left-Hand Gun Models** keeps
the Kalash, Kalash 2012, AKSU and VSV in their original model orientation.
The Revolver stays mirrored with either setting.
The left controller still aims and fires. The option is off by default and
takes effect after restarting Metro.

For an Xbox-compatible gamepad, select **Gamepad head aim** in the launcher,
or enable **Controls → Gamepad Mode** and restart Metro. Look to aim, use the
right stick to turn, and use Metro's gamepad controls for movement, aiming down
sights, reloads, and interactions. Use **Controls → Recenter** to set a new
headset reference.

### Welcome screen

Press **A** on the right controller to continue. Gamepad **A**
and **Enter** in the game window also work. The automatic Firing Range
restarts skip this screen.

**Disable Depth of Field** is on by default. Uncheck it before launching
to restore Metro's original focus blur.

**Run in Background** is on by default. Metro keeps running when you switch
to another desktop window. If you selected fullscreen in Metro, the VR mod
uses a borderless window that fills the monitor. Ordinary windows stay windowed.
Pause manually before switching away during combat. Uncheck this option before
pressing Play to restore Metro's original display behavior and automatic pause.

Motion controls use Metro’s **Preset 1** mapping for crouch and menu
navigation. Metro can still display your saved preset. **Gamepad Head Aim**
uses your selected preset. You can keep your existing hand calibration.

To skip the startup video, check **Skip intro** in the VR launcher before
pressing **Play**. This option starts off. The welcome screen and story
videos still play.

### In-game tips

Open **Options → VR Menu → Tips** at the main menu or while paused.
Move the left stick up or down to browse. The page on the right changes
as you move. Press **B** to return. The first two pages show motion controller
bindings for right-hand and left-hand play. Reading them never changes your
settings. The other pages cover gestures, equipment, movement and setup.

### Motion controllers

- For a scripted **Grip** prompt, press, hold or tap either grip as shown.
  Physical grabs and equipment gestures still take priority. For dialogue,
  use the left or right grip named beside your choice.
- At a vendor, select an item and press **X** on the left controller to sell
  or **A** on the right controller to buy. Both layouts use the same buttons.
- To pause, hold the support-hand **Trigger** and click the turning stick.
  In left-dominant mode, hold the right **Trigger** and click the left
  stick instead. Use the weapon hand's secondary face button to go back in
  menus. On OpenXR, the physical left **Menu** button also toggles pause
  when the runtime passes it through. Use the trigger and stick shortcut
  if SteamVR reserves that button.
- With A/B face buttons, use the physical right **A** to jump and **B** to
  toggle crouch with either dominant hand. In left-dominant gameplay with
  **Manual Reload** on, tap **X** to drop a detachable magazine or toggle the
  Revolver or Duplet open or closed. Hold **X** to reload. **Y** cycles weapons. You can also crouch physically.
- Under **Controls → Jump / Crouch**, select **Right Stick Up / Down** to
  use up to jump and down to toggle crouch with the standard stick layout.
  With **Swap Sticks** enabled, jump and crouch follow the turning stick to
  the left controller.
  Use the physical gestures below for the lighter, flashlight and filters.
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
| Backpack and journal | Reach over your support-side shoulder with an empty hand, hold **Grip**, and pull the backpack forward. Tap **Trigger** on the hand holding the pack to switch between objectives on page 1 and reserve ammo on page 2. The journal remembers the last page you viewed, even when you stow the backpack. Restarting the game returns it to objectives. The underline marks the active ammo type. To read up close, take the journal with a free hand and use that hand’s **Trigger** to turn the page. |
| Gas mask | Hold **Grip** on the mask on your backpack and bring it to your face. To take it off, hold **Grip** at your face with either free hand and pull about 9 cm. Keep holding to carry it. Bring it back to your face to put it on again, or release to stow it. Wipe across the worn mask with an empty hand to clear it. Wearing the mask with no filter time left does not protect you from toxic air. |
| New filter | Hold **Grip** on a spare filter on the backpack or your chest. Bring it to the worn mask and twist your wrist while holding Grip. Check the watch for the new filter time. |
| Charger | Grip the charger on the backpack with your **right** hand to take the pump grip, in both right- and left-handed mode. The charger stays visible at full charge so you can read the gauge. Squeeze the right **Trigger** to pump one-handed. To transfer it, grip the fixed carrying loop with the left hand before releasing the pump grip. To pump again, grip the levers with the right hand. Release both grips to stow it. |
| Syringe | Grip a syringe from your chest. Touch it to your body or other arm and press that hand's **Trigger**. |
| Flashlight | Tap **Trigger** with an empty hand beside your temple. |
| Night vision | Once you have the goggles, hold the support-hand **Trigger** in front of your face. Pull down to put them on or up to remove them. |
| Lighter | Grip the equipped lighter with a free hand to take it out. |
| Draw or holster | To stow your gun, tap **Grip** with the weapon hand at its holster or over an empty shoulder. There’s extra reach toward the outside and back of either eligible shoulder when stowing. To draw or switch, tap **Grip** at an occupied holster. The revolver draws from your dominant-side hip. |
| Scope zoom | Supported 2× and 4× scopes automatically magnify the view inside the lens. The surrounding scene stays at normal size. The lens enlarges the existing eye image, so raising it does not require another scene render. |
| Brace a long gun | Place your free hand under the front of the gun and hold **Grip** to steady it. |

- With three long guns and the backpack weapon present, hold the pack in your
  support hand and click **Grip** at the stored weapon's grip with your weapon
  hand. With a gun drawn, this swaps the two guns. An empty weapon hand can
  draw the stored gun.
- To move a grenade between the pack and a body slot, hold the pack out, grip
  the grenade with your free hand, and release it at the destination slot.
  To throw a stored grenade or knife, hold **Grip** to carry it, look toward
  the target, and release Grip during the throw. The throwing knife count
  appears on the handle or the empty holder. Ignite a grenade with the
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
  Areas** to adjust reach and **Calibration** to preview and adjust either
  physical hand, empty or armed.
- **Body → Show Grab Areas** (off by default, saved, no restart) outlines in
  play the exact areas the game tests for each worn item, including the gas
  mask, filter, grenades and journal on a held backpack, plus white boxes for
  your hands. An item is grabbed where your hand's box overlaps its outline.
- In **Picture**, start with all sizes at **1.00 X**. Raise **World Scale**
  to make the surroundings look larger or lower it to make them look smaller
  (0.50–2.00 X).
- **Gun Size** changes the held weapon around its grip. **Hand Size** changes
  both hands and arms. Each goes from 0.75 to 1.25 X in 0.05 steps. Keep
  the sizes close for a natural grip. At opposite extremes fingers can
  overlap the grip or leave a gap.
- At **Gun Size** 1.00 X, the standard Kalash is 12% larger and the Tikhar
  10% smaller than before. The AKSU and Kalash 2012 are unchanged.
- **Hand and Gun Size** shows the average and moves both by the same amount.
  For example, one step takes 0.90 hands and a 1.10 gun to 0.95 and 1.15.
  When either reaches a limit, use the individual controls to adjust further.
  An existing combined setting initializes both sizes. Saved calibrations
  and gear placements stay unchanged.
- During play, open **Calibration** and choose **Calibrate Left Hand** or
  **Calibrate Right Hand**. Hold that hand in view, empty or holding a gun
  one-handed. Press **A** to freeze the model. Move your controller to line
  up with the frozen palm or grip. Press **A** again to save or **B** to
  cancel. Before freezing, move the left stick up or down to switch hands.
  The blue outline follows your controller. The gold mark shows the grip
  center. The guide is generic and may differ from your controller's shape.
- Each adjustment follows the physical hand, even if you change dominance.
  One fit applies to the empty hand and to every gun held in that hand.
  Beta 8 players keep their existing starting poses. If these differed,
  the difference remains. **Reset Hand Fit** restores both hands to the
  built-in starting poses. Equipment placement stays under **Body**.
- For small changes, use the six sliders per hand or **Preview Hand Fit**.
  Changes save after a second or when leaving the preview. If **Save Failed**
  appears, press **A** on an affected slider to retry.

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
controllers with X/Y buttons, tap the left **X** and release it to drop a detachable
magazine or toggle the Revolver or Duplet open or closed. Hold **X** for
about 0.4 seconds to reload. For automatic reload on empty, switch off
**Manual Reload** and restart Metro.

- Pull the magazine free or click the turning stick. The stick click works
  in both layouts. On left-dominant layouts with X/Y you can also tap **X**.
  For a fresh magazine or round, hold the support hand's **Grip** at the ammo pouch.
- To grab magazines, rounds and reload mechanisms with the support hand's
  **Trigger**, turn on **Reload → Trigger Reload Grabs**. Release Trigger to
  let go. This takes effect immediately. The weapon hand still fires normally.
- On the Bastard, Kalash, Kalash 2012, and VSV, hold the free hand's **Trigger**
  as you grip at the pouch to select military-grade ammo. With Trigger Reload
  Grabs on, hold **Grip** first and squeeze **Trigger** on the same hand.
- Use the turning stick click or the same left-dominant **X** tap to open
  or close the Revolver cylinder or Duplet barrels. To disable hand opening
  and flick closing, turn on **Controls → Button-Only Open / Close**.
  This includes the quad-barrel Duplet. You still insert rounds or shells
  by hand. Turn the option off to restore the gestures.
- On the Tikhar, Helsing, or Flamethrower, hold the support-hand **Trigger**
  at the pump handle and move it through a stroke. On the Hellbreath, hold
  the support-hand **Trigger** at the charging bars and press and release that
  hand's **Grip** for each charge.

## Firing Range

With motion controllers active, choose **Chapters → Firing Range** from the
title screen. This keeps Metro running. If that route fails, use
**Options → VR Menu → Reload → Firing Range** at the title screen.
The row marked **Restart** closes Metro and opens practice with a temporary
profile. Exiting this way restarts Metro again at the regular title screen.

Tap **Grip** with an empty hand at **Loadout** on the bench.
Choose a weapon, compatible attachments, and ammo actions. **Refill Reserve**
and **Empty Weapon** are useful for practicing reloads. To return to the title
screen, open **Options → VR Menu → Reload** and select the **Firing Range**
row marked **Exit**. Practice leaves your campaign progress in place.
Settings marked **Requires Restart** that you change here carry over to the
next launch. The range always uses manual reload, even when you have chosen
automatic reload for your campaign.

## Uninstall

Close Metro and the VR launcher. Double-click `Uninstall.cmd` in the
extracted beta folder. If you deleted it, extract the current beta ZIP again.
The uninstaller removes unchanged mod files, restores backed-up originals and
reverts graphics settings it applied. It reports files or settings it kept
because they changed after installation. It shows where the backup was
retained. For a manual install, follow the rollback steps above.

The uninstaller then lists the settings, calibration, equipment layout, logs
and diagnostics the mod saved beside `metro.exe` and asks whether to remove
them. Press Enter to keep them, so your VR menu choices and calibration carry
over to the next install. Type `Y` for a completely clean reinstall, which is
useful when troubleshooting. Removed files are moved into the retained backup
folder, so they can be copied back. Metro's own saves and video settings are
never removed. For scripted use, pass `-RemoveSettings` or `-KeepSettings`;
`-NonInteractive` on its own keeps them.

## Reporting

**Send Logs** in the launcher sends a diagnostic ZIP to the mod author’s
Google Drive when you choose **Send**. The report includes the name you
enter, logs, settings, recent diagnostic captures, a game folder listing
and mod file information. The launcher removes common personal identifiers
from text files. A copy stays in the game’s `vr_reports` folder. Include
the reference code when you describe the problem. If the upload fails,
you can review the local ZIP and attach it yourself.

For performance issues, describe where the slowdown happens, what you were
doing, and whether you saw it in the headset, desktop mirror or both. Include
the connection method if you know it. **Send Logs** already includes available
CPU, GPU, driver, memory, Windows, runtime and graphics settings. You can use
**Report Issues** to share the reference code and steps to reproduce it.

After a crash, reopen the launcher and choose **Send Logs**. Include the
approximate time and what you were doing. No diagnostic mode needs to be
enabled in advance. The report includes recent crash details when available.
Once VR initializes, the mod automatically tries to save the latest unhandled
crash to `MetroVR-last.dmp` beside `metro.exe` (up to 4 MB). It sends nothing
on its own. Windows can miss crashes. Early crashes, freezes and forced
exits may leave no dump.

If **Include minidump** shows a time that matches your crash, you can check
it to share extra debugging information. It starts unchecked. A dump may
contain private information from memory, including file paths. Only share
a `-private.zip` privately. If the server cannot accept the dump, the
launcher sends the text report and shows where to find the private ZIP.
To remove local copies, delete `MetroVR-last.dmp` in the game folder and
the corresponding ZIP in `vr_reports`.

The mod also keeps two local files beside the game. The launcher
does not include them in reports. Match their timestamps to the crash before
using them. Delete either file to remove it.

- `MetroVR-last-events.txt` holds up to 512 recent changes from the last
  30 seconds, including health, loading screens, controller resets, turret
  controls and equipment. A loading screen can mean a checkpoint, a saved
  game or a chapter change. Health can be unavailable during a transition.
- `MetroVR-debug.dmp` holds thread stacks and registers from across the
  process (up to 16 MB). Treat it as private. It can contain personal data.

For a more detailed report, choose **Diagnostics** before starting each run.

| Issue | Diagnostic mode | File |
| --- | --- | --- |
| Doubled or reversed views | **Stereo alignment** | `stereo-left.jpg`, `stereo-right.jpg`, `stereo.txt` |
| Launch, headset, or GPU | **Headset and GPU compatibility** | `compatibility-detail.txt` |
| Chugging or dropped frames | **Frame pacing** | `frame-pacing.csv` and `frame-summary.txt` |
| Controls or tracking | **Input and tracking** | `input-tracking.csv` |

For **Frame pacing**, choose **Options → VR Menu → Controls → Capture Now**.
At the main menu recording starts immediately. For gameplay, choose it from
pause and resume play. Stay where the problem occurs for ten seconds. Wait
for **Saved**, exit and choose **Send Logs**. This includes the latest recording
and a summary with frame times and hardware load. A new capture replaces it.

For input and tracking, choose
**Controls → Start Capture**, resume and reproduce the issue, then return to
**Controls → Stop Capture**. Wait for **Saved** before sending the CSV.
An attempt marked **No gameplay captured** produces no new CSV.
For **Stereo alignment**, wait at the main menu for a few seconds, then exit.
A brief pause while the game saves both eye images is normal. The next stereo
capture replaces the previous pair. **Send Logs** includes the text details
only. Review the two JPGs and share both with `stereo.txt` if requested.

Use **Open Diagnostics Folder** in the launcher to find the report. Save a
copy of the report and compatibility log before the next run if you are
comparing settings or runtimes. A short headset clip helps with visual issues.
Review logs and captures for private information before sharing them.

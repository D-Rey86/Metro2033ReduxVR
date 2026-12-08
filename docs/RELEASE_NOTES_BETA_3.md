# Metro 2033 Redux VR 0.1.0 Beta 3

Download **Metro2033ReduxVR-v0.1.0-beta.3.zip** from the release assets. It contains the launcher, mod, matching source, installer, and everything needed for manual setup.

## Changes since Beta 2

- **Shoulder holsters are easier to reach.** The stow area extends farther around the outside and back of the shoulder. You can also stow a held gun over an empty shoulder.
- **Auto Holster** is available under **Controls** and defaults to Off. Enable it to stow your gun when you release the weapon-hand Grip. Releasing the support hand only ends bracing.
- **Spare filters can move between the backpack and chest during play.** Hold the pack out, grip the filter, and release it at the chest or backpack cue. The chest position has been refitted, and you can reach the filter with your free hand while your weapon hand is occupied.
- **Walking forward with a gun drawn** no longer sends the lighter shortcut when the stick is assigned to movement.
- **Stick clicks follow Swap Sticks.** In either handedness, the movement-stick click sprints. The turning-stick click handles the existing manual reload and pause actions for that context.
- **Left-dominant X reloads are quicker to choose.** With Manual Reload enabled and a compatible detachable magazine, tap physical **X** to drop the magazine or hold **X** for automatic reload.
- **Original Left-Hand Gun Models** is optional under **Controls**. Enable it to keep the Kalash, Kalash 2012, and Revolver in their original model orientation in Left Dominant mode. Restart Metro to apply it.
- **Weapon fit saves reliably across launches.** **Save Weapon Fit** shows whether saving succeeded. **Align Gun to Controller**, previously called Match Controller Pose, saves a common fit for your guns.
- **Scripted scenes keep the original VR camera behavior.** The experimental **Head Look** and **2D Screen** options are disabled for this beta.

## Requirements

- **Metro 2033 Redux x64 Legacy 1.0.0.3** on Steam or GOG. On Steam, open **Properties → Game Versions & Betas** (or **Betas**). In GOG GALAXY, open **Manage installation → Configure → Installation → Beta channels**. Select `metro_2033_redux_legacy` and wait for the download to finish.
- Windows 10 or 11 and a working SteamVR or OpenXR runtime. Use tracked controllers for physical interactions or an Xbox-compatible controller for gamepad head aim.

## Install or upgrade

1. Close Metro. For an installer-managed copy, run **Uninstall.cmd** from the previous release. If you installed it by hand, follow that release's manual removal steps. On a fresh Legacy installation, launch the game once to create its profile, then close it.
2. Extract the entire Beta 3 ZIP with File Explorer and double-click **Install.cmd**. If prompted, select the folder containing `metro.exe`. Steam's **Manage → Browse local files** and GOG GALAXY's **Manage installation → Show folder** open that folder.
3. In the game folder, open **Metro 2033 Redux VR.exe**, select **SteamVR** or **OpenXR**, then select **Play**. For OpenXR, select your headset's active OpenXR runtime before launching.

Use the Beta 3 **Uninstall.cmd** to remove an installer-managed Beta 3 copy.

## Manual installation and removal

1. Extract the entire **Metro2033ReduxVR-v0.1.0-beta.3.zip** with File Explorer. Set your store to **Legacy 1.0.0.3**, close Metro, and remove the previous mod version.
2. Use your store's local-files command to find the folder containing `metro.exe`. In a separate backup folder, save any existing game files whose names and relative paths match entries in the ZIP's `Payload` folder.
3. Back up your active `user.cfg` before changing Metro's graphics settings. Open `%LOCALAPPDATA%\4A Games\Metro 2033` in File Explorer. GOG uses `user.cfg` in that folder. Steam uses the file in your Steam account's subfolder.
4. Copy everything **inside** `Payload` into the folder containing `metro.exe`, keeping the subfolders intact. The launcher and runtime DLLs go beside `metro.exe`. Keep shader, visual equipment, and optional OFXR files in their supplied subfolders.
5. Open **Metro 2033 Redux VR.exe** in that folder, select your runtime, and select **Play**. The launcher prepares the VR Menu and Firing Range. In Metro's video settings, use **Medium** quality, **Very High** tessellation, **VSync Off**, **SSAA Off**, and **16×** texture filtering for the tested baseline.
6. To remove the mod manually, close Metro. Use the extracted `Payload` as the list of installed files. Remove the files you added, restore any originals you backed up, and restore `user.cfg` if you want to undo graphics changes. Keep `metro2033vr-runtime.ini` and `vr_menu_settings.txt` if you want to retain your mod preferences.

## Known issues and reporting

The reported SteamVR black screen after the intro, desktop mirror crop, and ultrawide verification remain open. Compatibility still varies across headsets, runtimes, and GPUs.

Use **Report Issues** in the launcher. Include your store, headset, connection method, GPU, VR runtime, render mode, level or checkpoint, and what happened. Attach `vr_compatibility_log.txt` from the game folder.

For input issues, choose **Diagnostics → Input and tracking** before launching. In Metro, use **Options → VR Menu → Controls → Start Capture**, resume and reproduce the issue, then return to **Stop Capture**. After it says **Saved**, use **Open Diagnostics Folder** in the launcher to find `input-tracking.csv`. For stutter, choose **Frame pacing**, select **Capture Now** in the VR Menu, then resume play for five seconds to collect `frame-pacing.csv`.

See the [full VR controls and installation guide](https://github.com/D-Rey86/Metro2033ReduxVR/blob/v0.1.0-beta.3/Packaging/Tester/README.md).

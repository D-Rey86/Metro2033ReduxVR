# Metro 2033 Redux VR 0.1.0 Beta 4

Download **Metro2033ReduxVR-v0.1.0-beta.4.zip** from the release assets. It contains the launcher, mod, matching source, installer, and everything needed for manual setup.

## Changes since Beta 3

- **Support-hand reloading works while you hold the weapon-hand Grip.** You no longer need to let go of the gun to pull a magazine or rounds out of it, take ammo from the pouch, or pump with your support hand. Two-handed bracing and Auto Holster behave as before.

## Requirements

- **Metro 2033 Redux x64 Legacy 1.0.0.3** on Steam or GOG. On Steam, open **Properties → Game Versions & Betas** (or **Betas**). In GOG GALAXY, open **Manage installation → Configure → Installation → Beta channels**. Select `metro_2033_redux_legacy` and wait for the download to finish.
- Windows 10 or 11 and a working SteamVR or OpenXR runtime. Use tracked controllers for physical interactions or an Xbox-compatible controller for gamepad head aim.

## Install or upgrade

1. Close Metro. For an installer-managed copy, run **Uninstall.cmd** from the previous release. If you installed it by hand, follow that release's manual removal steps. On a fresh Legacy installation, launch the game once to create its profile, then close it.
2. Extract the entire Beta 4 ZIP with File Explorer and double-click **Install.cmd**. If prompted, select the folder containing `metro.exe`. Steam's **Manage → Browse local files** and GOG GALAXY's **Manage installation → Show folder** open that folder.
3. In the game folder, open **Metro 2033 Redux VR.exe**, select **SteamVR** or **OpenXR**, then select **Play**. For OpenXR, select your headset's active OpenXR runtime before launching.

Use the Beta 4 **Uninstall.cmd** to remove an installer-managed Beta 4 copy.

## Manual installation and removal

1. Extract the entire **Metro2033ReduxVR-v0.1.0-beta.4.zip** with File Explorer. Set your store to **Legacy 1.0.0.3**, close Metro, and remove the previous mod version.
2. Use your store's local-files command to find the folder containing `metro.exe`. In a separate backup folder, save any existing game files whose names and relative paths match entries in the ZIP's `Payload` folder.
3. Back up your active `user.cfg` before changing Metro's graphics settings. Open `%LOCALAPPDATA%\4A Games\Metro 2033` in File Explorer. GOG uses `user.cfg` in that folder. Steam uses the file in your Steam account's subfolder.
4. Copy everything **inside** `Payload` into the folder containing `metro.exe`, keeping the subfolders intact. The launcher and runtime DLLs go beside `metro.exe`. Keep shader, visual equipment, and optional OFXR files in their supplied subfolders.
5. Open **Metro 2033 Redux VR.exe** in that folder, select your runtime, and select **Play**. The launcher prepares the VR Menu and Firing Range. In Metro's video settings, use **Medium** quality, **Very High** tessellation, **VSync Off**, **SSAA Off**, and **16×** texture filtering for the tested baseline.
6. To remove the mod manually, close Metro. Use the extracted `Payload` as the list of installed files. Remove the files you added, restore any originals you backed up, and restore `user.cfg` if you want to undo graphics changes. Keep `metro2033vr-runtime.ini` and `vr_menu_settings.txt` if you want to retain your mod preferences.

## Known issues and reporting

The reported SteamVR black screen after the intro, desktop mirror crop, and ultrawide verification remain open. Compatibility still varies across headsets, runtimes, and GPUs.

Use **Report Issues** in the launcher. Include your store, headset, connection method, GPU, VR runtime, render mode, level or checkpoint, and what happened. Attach `vr_compatibility_log.txt` from the game folder.

For input issues, choose **Diagnostics → Input and tracking** before launching. In Metro, use **Options → VR Menu → Controls → Start Capture**, resume and reproduce the issue, then return to **Stop Capture**. After it says **Saved**, use **Open Diagnostics Folder** in the launcher to find `input-tracking.csv`. For stutter, choose **Frame pacing**, select **Capture Now** in the VR Menu, then resume play for five seconds to collect `frame-pacing.csv`.

See the [full VR controls and installation guide](https://github.com/D-Rey86/Metro2033ReduxVR/blob/v0.1.0-beta.4/Packaging/Tester/README.md).

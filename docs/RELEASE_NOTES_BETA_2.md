# Metro 2033 Redux VR 0.1.0 Beta 2

This update changes campaign firing, two-handed weapon handling, and VR menu controls. Download **Metro2033ReduxVR-v0.1.0-beta.2.zip** from the GitHub release assets. The ZIP contains the mod, launcher, installer, manual setup files, source, and third-party notices.

## Changes

- **Campaign firing** now uses the same virtual gamepad trigger as the Firing Range. This addresses reports that a gun could fire in the range but would fail to fire in the campaign prologue.
- **Two-handed weapons** can be braced with the support hand while you hold Grip on the weapon hand.
- **Launch focus** passes from the launcher to Metro once when the launcher is still the active window. This applies to Steam and GOG.
- **VR Menu adjustments** accept left and right on the physical right thumbstick. Under **Controls**, **Smooth Turn Sensitivity** ranges from **10% to 200%** and defaults to **50%** for a fresh profile or after restoring control defaults. **Snap Angle** still sets snap-turn size.
- **Jump and crouch** use physical **A/B** on Touch controllers in left-dominant gameplay. In that layout, the left **X** handles face-button reload actions and the left **Y** cycles weapons. The optional **Jump / Crouch** setting assigns jump and crouch to up and down on the turning stick. It uses the right stick with the standard layout and the left stick when **Swap Sticks** is enabled.
- **Left-handed backpack carry** places the right support hand farther along the handle to clear the mounted journal. The journal can still be removed and held.
- **VR tutorial cards** now stay visible for 12 seconds, up from 7.5 seconds.
- **Input and tracking diagnostics** now have **Start Capture** and **Stop Capture**. The menu reports **Saved** after it writes a capture containing gameplay. An attempt that only samples the menu reports **No gameplay captured**.

## Requirements

- **Metro 2033 Redux x64 Legacy 1.0.0.3** on Steam or GOG. In Steam, open **Properties → Game Versions & Betas** (or **Betas**) and select `metro_2033_redux_legacy`. In GOG GALAXY, open **Manage installation → Configure → Installation → Beta channels** and select `metro_2033_redux_legacy`.
- Windows 10 or 11 and a working SteamVR or OpenXR setup. Use tracked motion controllers for physical controls or an Xbox-compatible controller for gamepad head aim.

## Install or upgrade

1. Close Metro. For an installer-managed Beta 1 install, run **Uninstall.cmd** from the previous package. For a manual install, follow its manual removal steps. On a fresh Legacy installation, run the game once to create its profile and close it.
2. Extract the entire Beta 2 ZIP with File Explorer. Double-click **Install.cmd** in the extracted folder. If prompted for the game folder, choose the folder that contains `metro.exe`. Steam's **Manage → Browse local files** and GOG GALAXY's **Manage installation → Show folder** open that folder.
3. In the game folder, open **Metro 2033 Redux VR.exe**, choose **SteamVR** or **OpenXR**, and select **Play**. For OpenXR, select your headset's OpenXR runtime before launching.

Use the Beta 2 **Uninstall.cmd** to remove an installer-managed Beta 2 copy.

## Manual installation

1. Extract the entire Beta 2 ZIP with File Explorer. Select **Legacy 1.0.0.3** for your store, close Metro, and remove the previous mod installation.
2. Find the folder containing `metro.exe` using your storefront's local-files command. Back up any existing game-folder files that match the names and relative paths in the ZIP's **Payload** folder. Keep those backups in a separate folder with the same subfolder layout.
3. If you change Metro's graphics settings, back up the active `user.cfg` first. In File Explorer, open `%LOCALAPPDATA%\4A Games\Metro 2033`. GOG uses the file in that folder. Steam uses the file in the account-number subfolder.
4. Copy the **contents** of **Payload** into the folder containing `metro.exe`, preserving the subfolders. The launcher and the runtime DLLs go beside `metro.exe`. Shader, equipment, and optional frame-generation files go in their supplied subfolders. The launcher prepares the menu and Firing Range indexes when you select **Play**.
5. Open **Metro 2033 Redux VR.exe**, select the runtime, and choose **Play**. The tested graphics baseline uses **Medium** quality, **Very High** tessellation, **VSync Off**, **SSAA Off**, and **16×** texture filtering.
6. To undo the manual installation, close Metro, use **Payload** as the list of files to remove, and restore your backups to their original paths. Restore the backed-up `user.cfg` to undo graphics changes. The files `metro2033vr-runtime.ini` and `vr_menu_settings.txt` hold your mod preferences.

## Verification and reporting

Campaign firing passed simulated prologue runs on both stores, in SteamVR and OpenXR, with True Stereo and AER. A physical headset pass on VDXR is still pending. The reported SteamVR black screen after the intro, desktop mirror crop, and ultrawide verification remain open beta items.

Use **Report Issues** in the launcher. Include your storefront, headset, connection method, GPU, VR runtime, render mode, level or checkpoint, and the steps that triggered the issue. Attach `vr_compatibility_log.txt` from the game folder.

For controller issues, select **Diagnostics → Input and tracking** before starting Metro. Pause and select **Options → VR Menu → Controls → Start Capture**, resume and reproduce the issue, then return to the same row and select **Stop Capture**. After **Saved** appears, use **Open Diagnostics Folder** in the launcher to find `input-tracking.csv`. For stutter, select **Frame pacing** before launch, use **Capture Now**, and resume for five seconds to collect `frame-pacing.csv`.

See the [full VR controls and installation guide](https://github.com/D-Rey86/Metro2033ReduxVR/blob/v0.1.0-beta.2/Packaging/Tester/README.md).

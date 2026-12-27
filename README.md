# Metro 2033 Redux VR

An experimental 6DOF VR mod for **Metro 2033 Redux Legacy** on Windows. It adds stereoscopic rendering, room-scale head tracking, motion-controller aiming, physical weapon and equipment interactions, and an in-headset settings menu.

## Download and install

**[Download Metro 2033 Redux VR Beta 14](https://github.com/D-Rey86/Metro2033ReduxVR/releases/download/v0.1.0-beta.14/Metro2033ReduxVR-v0.1.0-beta.14.zip)** · [Release notes](https://github.com/D-Rey86/Metro2033ReduxVR/releases/tag/v0.1.0-beta.14)

You need **Metro 2033 Redux Legacy 1.0.0.3** on **Steam or GOG**, **Windows 10 or 11**, and a working **SteamVR or OpenXR** setup. Select `metro_2033_redux_legacy` in your store before installing. [Steam and GOG setup instructions](Packaging/Tester/README.md#requirements)

1. Close Metro and its VR launcher. In File Explorer, use **Extract All** on the new ZIP. Open the extracted folder.
2. **Updating an installer-managed copy?** Run **Uninstall.cmd** from this **new** folder first. Press **Enter** when asked about removing settings to keep your calibration. If you installed manually, follow the old version’s manual removal steps instead.
3. Run **Install.cmd** from the new folder. If prompted, choose the folder containing `metro.exe`. Use the same game folder for removal and installation.
4. Open **Metro 2033 Redux VR.exe** in the game folder, choose **SteamVR** or **OpenXR**, and select **Play**. If you choose OpenXR, set your headset's active OpenXR runtime before starting the game.

For setup without the installer, use the [manual File Explorer installation and removal instructions](Packaging/Tester/README.md#manual-installation).

## New in Beta 14

The flashlight charger�s gauge stays attached when you change **World Scale**. If you used 100% as a workaround, you can return to your preferred scale. [Beta 14 release notes](docs/RELEASE_NOTES_BETA_14.md)

## New in Beta 13

Use **VR Settings → Controls** to adjust your height in seated or standing play. **Crouch Height** lets you reach lower when using the crouch button without changing your standing height. The Tikhar’s reload target now follows its visible tube when you adjust your height. [Beta 13 release notes](docs/RELEASE_NOTES_BETA_13.md)

## Beta 12

The [Beta 12 release notes](docs/RELEASE_NOTES_BETA_12.md) cover Radeon performance improvements, stereo alignment with Run in Background, scripted hands, wrist alignment and fixes for crouching, jumping and menu navigation.

## New in Beta 11

The [Beta 11 release notes](docs/RELEASE_NOTES_BETA_11.md) cover selectable recoil, hand and equipment fixes, background play, depth of field, setup and diagnostics.

## New in Beta 10

- Turn the Trolley Combat seat with both hands. Adjust hand response and stick speed independently.
- Set world, hand and gun size, grab equipment more reliably and pull the mask directly into either hand.
- Use either grip for scripted prompts, choose Trigger for manual reload grabs and skip the intro from the launcher.

Read the [Beta 10 release notes](docs/RELEASE_NOTES_BETA_10.md), [controls guide](Packaging/Tester/README.md#vr-controls) and [launcher instructions](Packaging/Tester/README.md#manage-the-mod-from-the-launcher).

## Features

- 41 in-game Tips pages with controller diagrams in the main and pause menus
- adjustable Head Bob, Free Look and Follow Cam for scripted scenes
- optional cosmetic two-hand grips and a second Firing Range route through the VR Menu
- automatic picture-in-picture zoom inside 2× and 4× lenses
- adjustable reflex brightness and a **Show Grab Areas** option for checking hand placement

- SteamVR and OpenXR headset tracking with True Stereo and AER rendering
- room-scale head translation and controller-driven weapon aiming
- locomotion, snap/smooth turning, recentering, and configurable world scale
- VR presentation for the main menu, HUD, journal, watch, lighter, charger, weapons, hands, and scopes
- proportional grip/trigger fingers, Controller Calibration for both hands and automatic fit saving
- shoulder holstering and drawing, optional Auto Holster, and spare filters that can move between the backpack and chest during play
- left-dominant controls, optional original models for the Kalash, Kalash 2012, AKSU and VSV, and a Swap Sticks setting that also swaps stick clicks
- manual reload, weapon fit that saves across restarts, native outfit IK arms, and a sleeve-mounted watch
- seated mode with stabilized elbow bending, optional hand/weapon collision with scene-depth occlusion, and native gamepad vibration routed to VR controllers
- two-hand stationary and trolley turret aiming with rigid handle poses
- movable equipment on the body or either arm, with either-controller placement
- head-aimed native grenade/knife throws, wick ignition by trigger or lighter, and physical melee
- world collision for hands/weapons and full-blade knife contact with a minor arm gesture
- tap the weapon-hand trigger while holding the regular melee knife to switch between normal and reverse grips, with fitted finger poses around its wooden handle
- adjustable render resolution and frame-pacing controls
- motion-controller practice in **Chapters → Firing Range** and optional
  gamepad head aim for the campaign

Open **Options → VR Menu** from the title screen or pause menu. See the [VR controls guide](Packaging/Tester/README.md#vr-controls) for gestures, weapon fit, reloads, and bHaptics setup.

## Beta limitations

- The installer and launcher require the verified Legacy executable for your store. Next-Gen and the Epic Games Store version are unsupported.
- Metro's master Quality preset is locked to **Medium** in VR. SSAA and texture filtering remain adjustable. Higher SSAA increases GPU cost. See the [beta guide's video settings](Packaging/Tester/README.md#install-the-beta).
- SteamVR has a reported black screen after the intro on some setups. Desktop mirror cropping and ultrawide verification remain open. Performance varies by headset, runtime, and GPU. NVIDIA has received the most testing.
- Free Look may reveal open model edges or let the action move out of view. AER can show a brief brightness difference between eyes during lightning. See the [Beta 9 limitations](docs/RELEASE_NOTES_BETA_9.md#known-limitations).

## Reporting issues

Use **Report Issues** in the launcher. You can also choose **Send Logs**, describe the problem and include the reference code in your report. Include your storefront, headset and connection method, GPU, VR runtime, render mode, checkpoint, and what happened. Attach `vr_compatibility_log.txt` from the game folder. See the [reporting guide](Packaging/Tester/README.md#reporting) for input and frame-pacing captures.

## Building

The project currently targets Windows x64 and Visual Studio 2022 with the Desktop development with C++ workload and a Windows SDK. Open [StereovisionHacks.sln](ThirdParty/3Dmigoto/StereovisionHacks.sln), select `Release | x64`, and build the `DirectX11` project.

The output is written under `ThirdParty/3Dmigoto/builds/x64/Release/`. Detailed instructions and packaging boundaries are in [BUILDING.md](BUILDING.md).

## Contributing

The repository contains the mod source. You need your own copy of Metro 2033 Redux to use or develop the mod. Use a separate game directory to test development builds. For current maintenance and rollback details, start with the [maintainer and AI handoff](docs/AI_HANDOFF.md). See the [contribution guide](CONTRIBUTING.md), [architecture](docs/ARCHITECTURE.md), and [development history](docs/DEVELOPMENT_LOG.md) for engineering context.

## License and attribution

The modified 3Dmigoto-derived code is distributed under GPL-3.0. OpenVR and OpenXR retain their own licenses. See [LICENSE](LICENSE) and [THIRD-PARTY-NOTICES.md](THIRD-PARTY-NOTICES.md).

Metro 2033 Redux and the 4A Engine are property of their respective owners. This independent fan project has no affiliation with or endorsement from 4A Games, Deep Silver, Valve, or Khronos.

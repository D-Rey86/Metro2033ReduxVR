# Metro 2033 Redux VR 0.1.0 Beta 5

## What changed

- **2× and 4× scopes** magnify only the image inside the lens. The surrounding scene stays at normal size. This is automatic. The old zoom mode, forced ADS, sharp view and sensitivity settings are gone.
- **Reflex and night vision** no longer trigger the magnified view. The red ring now shares the HUD marker’s projection and stays within the glass. Night vision uses each eye’s view as you turn. Adjust the red marker under **VR Menu → UI → Reflex Brightness**.
- **Calibration** saves automatically. New players get the revised default fit. Existing saved fits take priority.
- **Controls** include an extra pause shortcut on the physical left Menu button with compatible OpenXR runtimes. The trigger and stick shortcut still works. Left-dominant menu navigation and pause handling have been corrected.
- **Equipment** includes a fix for the Dead City mask returning to the backpack when filter time runs out. You can put it back on, but you still need filter time to breathe in toxic areas. **Body → Show Grab Areas** displays the hand and item boundaries used for pickups.
- **Campaign and practice** fixes cover the Hunter journal, Prologue box and lockers, door opening, Armory equipment handoff and Firing Range loading on SteamVR OpenXR.
- **Video settings** link Gamma to VR Brightness. The installer sets Medium quality, Very High tessellation and VSync Off. Your SSAA and texture filtering choices are preserved.
- **Launcher and removal** add optional **Send Logs** reporting and a choice to keep or remove VR settings during uninstall.

## Installing or upgrading

Use the Windows x64 Legacy version 1.0.0.3 from Steam or GOG with SteamVR or OpenXR. Next-Gen and Epic are unsupported.

Close Metro. Remove the old mod using its own Uninstall.cmd or its manual removal instructions. Keep your settings to retain your calibration. Extract the entire Beta 5 ZIP, run Install.cmd, then open **Metro 2033 Redux VR.exe** in the game folder. The included README covers manual installation, removal and troubleshooting.

## Known limitations

The desktop mirror can crop the image. Ultrawide display coverage is incomplete. Some SteamVR setups have reported a black screen after the intro. Rendering the extra lens view can cost frame time. Headset and driver behavior varies.

For support, use **Report Issues** in the launcher. Include the headset, GPU, storefront, runtime, render mode and steps to reproduce. If you choose **Send Logs**, include the reference code.

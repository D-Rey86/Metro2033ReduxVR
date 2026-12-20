# Metro 2033 Redux VR Beta 11

For Metro 2033 Redux Legacy on Steam and GOG. Back up your settings and close the game and launcher. If you used the installer, extract the entire new ZIP, run its **Uninstall.cmd** and press Enter to keep settings, then run **Install.cmd**. For manual updates follow the included README. Open the launcher beside `metro.exe` in the installed game folder.

## Weapons and controls

- Firing now kicks the tracked gun around the grip. Single rounds follow the barrel without random hip spread. Shotguns keep their pellet spread. The Helsing and Flamethrower retain their previous behavior.
- **VR Menu → Controls → Recoil Control** defaults to **Two-Handed**. A support grip halves weapon kick. Choose **Aim Down Sights** instead to halve kick when aiming near your eye, even one-handed. The modes do not stack.
- Improved alignment between the empty dominant hand and the hand holding a weapon. Existing imported hand profiles are preserved. Calibration now names the physical buttons. Release the menu button, press right A to freeze the model, align the selected hand, then press right A again to save or right B to cancel.
- Removed obsolete motion-controller stick shortcuts that could use a medkit or activate equipment during combat. Physical equipment gestures and menu navigation still work.

## Display and setup

- **Run in Background** is on by default. Metro can keep running while another window has focus. Pause before switching away during combat. With this option on, fullscreen uses a borderless window. An ordinary window stays windowed.
- **Disable Depth of Field** is on by default. Uncheck it in the launcher to restore the game's focus blur.
- The pause notebook stays where you opened it when you look around. Changing World Scale preserves standing eye height where there is room. The stowed charger stays visible on the backpack at other scales.
- The launcher gives setup guidance if opened in the extracted Payload folder. Legacy detection uses the local game files when storefront metadata is missing.

## Reporting problems

**Send Logs** now includes CPU, memory, Windows and other available hardware details. You still choose when to send a report.

- For slowdowns, select **Diagnostics → Frame pacing** before launching. Use **Options → VR Menu → Controls → Capture Now** at the main menu or from pause. Stay at the menu or resume play for ten seconds. Wait for **Saved** and use **Send Logs**. Mention where the problem happened.
- For mismatched eye images, select **Diagnostics → Stereo alignment** before launching. Wait at the main menu for the capture. A brief hitch is possible. Review the two JPGs in the diagnostics folder and share them separately if comfortable. Send Logs includes text details only for this capture.

The new diagnostics help identify stalls. They do not guarantee higher FPS. SteamVR startup and eye alignment reports remain under investigation.

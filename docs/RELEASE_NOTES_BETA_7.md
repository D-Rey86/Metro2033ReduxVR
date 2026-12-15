# Metro 2033 Redux VR 0.1.0 Beta 7

## Menus and comfort

- Look around freely as the main menu camera moves between options. Follow Cam is also the default for scripted scenes on new setups. Existing choices are preserved.
- Related VR Menu settings sit together. Highlight a setting to read its description below Back. Restart notices now scale with the page so they stay clear of the selected value.
- Settings that require a restart are saved more reliably, including when entering or leaving the Firing Range.
- Open **VR Menu → Tips** for updated calibration and journal instructions. The last of 41 pages explains the launcher diagnostics and how to send logs.

## Backpack and controls

- Page 1 of the backpack journal shows objectives. Page 2 shows reserve ammo and underlines the active type. Press Trigger on the hand holding the backpack or journal to switch. The journal remembers your page when stowed and starts on objectives after a game restart.
- **Controller Calibration** supports both hands. A generic controller outline shows the tracked grip. Fine adjustments save automatically. The redundant Save rows are gone, and a retry appears if saving fails.
- **Controls → Button-Only Open / Close** lets you disable gesture opening and closing. It starts off.
- You can get closer to open lockers and the red box with hand collision disabled. Returning from calibration also clears a stale pause state that could leave hand tracking stuck.
- The launcher now shows the beta version and explains what changing Swap Sticks will do, independently of the dominant hand. The donation link reads **Support My Work**.

## Rendering and gameplay

- Magnified scopes now use the faster rendering path automatically. Reusing each eye’s image avoids a second scene render, with less fine detail inside the lens. The Sharp selector has been removed.
- Fixed the dark circle that could appear over distant scenery through a magnified lens with night vision on.
- Corrected a timing mismatch between controller tracking and the moving camera during mounted trolley combat.

## Crash reports

After a crash, reopen the launcher and choose **Send Logs**. Include the time and what was happening. No diagnostic mode needs to be enabled beforehand. Once VR initializes, the mod tries to save the latest unhandled crash locally. The text report includes a summary when available. Some crashes leave no dump.

**Include minidump** starts unchecked. A dump can contain private memory. If the server accepts only text, the launcher sends the text and shows you where it saved the private ZIP. Share that file privately only.

## Installing or upgrading

Use Windows 10 or 11 x64, Steam or GOG **Legacy 1.0.0.3**, and SteamVR or OpenXR. Next-Gen and Epic are unsupported. Close Metro. Remove the previous version using its own uninstaller or manual instructions. Keep your settings to retain calibration. Extract the whole Beta 7 ZIP, run **Install.cmd**, then open **Metro 2033 Redux VR.exe** beside the game executable. The included README covers manual setup, backups and removal.

## Known limitations

- The desktop mirror may crop the image. Ultrawide display checks remain incomplete. Some SteamVR players have reported a black screen after the intro.
- Free Look can expose model edges or put scripted action outside your view. Try Follow Cam or Original.
- AER can show a brief brightness difference between eyes during lightning. Snap turning between eye renders can hold the last complete view for up to two additional display frames.
- OFXR can introduce ghosting or input delay. Compare the same scene with it on and off. Results vary by hardware and runtime.
- Intermittent reports involving the first scripted trolley ride, pickups, physical turning while walking and crashes near Dry Station remain under investigation. Include the reference code from **Send Logs** when reporting an issue.

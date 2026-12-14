# Metro 2033 Redux VR 0.1.0 Beta 6

Open **Options → VR Menu** from the main menu or while paused. Start with **Tips** for controls and gestures, or go to **Controls → Head Bob** to reduce movement while walking.

## Camera and comfort

- **Picture → Scripted Scene View** adds two choices. **Free Look** keeps the horizon level and lets you decide where to look. **Follow Cam** follows Metro’s turns and tilts while you can still turn your head. **Original** keeps the previous view.
- Free Look now handles the change from photos to the bed in Hunter, the scripted descent in Cursed, the Prologue car and the Depository entrance. The extra hands during Hunter’s photos are hidden. Returning to gameplay uses the gameplay heading while Metro finishes blending the cameras.
- **Head Bob** offers Off, 25%, 50%, 75% and 100%. The default is 100%. This adjusts the movement added by footsteps and leaves headset tracking alone.
- Snap turning addresses the extra movement after stick release. AER keeps the eyes together across a turn. The bundled OFXR layer starts a fresh pair of frames after a snap to avoid interpolating across it.
- The sharp picture in a magnified lens fades in and out as you line up your eye. When neither eye has a view through the lens, the mod can skip the extra render.

## Menus and launcher

- A sharper welcome screen before the intro points to the VR Menu, Tips and Firing Range. Press **A** to continue. Gamepad A and Enter also work. The main menu now uses the same locked view on the first visit and on return.
- **Tips** has 40 pages, starting with right- and left-handed controller diagrams. It covers gestures, inventory swaps, calibration and other VR features. The last page explains OFXR frame generation. **Advanced** is now **Calibration**.
- **Send Logs** accepts an optional issue description. It travels in the ZIP inside report-info.txt. Include where you were, what happened and how to reproduce it. Leave out personal information.
- The launcher adds **Support Me** and **Patreon** links.

## Firing Range and Exhibition

- **Chapters → Firing Range** keeps Metro running. For a second way in, use **Options → VR Menu → Reload → Firing Range → Restart** at the main menu with motion controllers. This uses a temporary practice profile. Selecting **Exit** from practice restarts Metro back to the regular title screen when you used this route.
- The cursor stays visible over the loadout box at close range.
- In Exhibition, the offered medkit is easier to take. Training now supports holstering, drawing, two-hand poses, manual revolver reloads and the reload helper. Visiting Exhibition should no longer disable the helper or manual reloading when you return to the Firing Range.

## Hand interactions

- Support grips and manual interaction areas are more forgiving, including the Shambler slide. The revolver accepts a side-by-side grip. Its support hand is cosmetic.
- **Controls → Cosmetic Two-Hand Grip** offers the same choice for other weapons. Leave it off to retain the usual two-hand aiming.
- With left-dominant controls and a separate X binding, a tap performs the manual reload action and a hold requests an automatic reload. Stick-click support remains available. At vendors, physical left **X** sells and right **A** buys in either layout.
- **Original Left-Hand Gun Models** now covers the AKSU and VSV alongside the Kalash and Kalash 2012. The revolver stays mirrored. Corrected held ammunition orientation and a misplaced Shambler shell after a left-handed reload.

## Installing or upgrading

Use Windows 10 or 11 x64 with **Metro 2033 Redux Legacy 1.0.0.3** from Steam or GOG and SteamVR or OpenXR. Next-Gen and Epic are unsupported. Close Metro, remove the previous version using its own uninstaller or manual removal instructions, and keep your settings to retain calibration. Extract the whole Beta 6 ZIP and run Install.cmd. Open **Metro 2033 Redux VR.exe** beside metro.exe. The included README covers manual installation, backups and removal.

## Known limitations

- Free Look can expose the edge of a character model or place the action outside your view during scripted sequences. Try Follow Cam or Original if you prefer Metro to direct your view.
- AER can show a brief brightness difference between eyes during lightning. A snap between eye renders can hold the last complete view for up to two additional display frames. True Stereo is another option.
- OFXR can introduce ghosting or input delay. Compare the same scene with it on and off. Hardware and runtime support varies.
- Desktop mirror cropping and incomplete ultrawide verification carry over from Beta 5. Some SteamVR users have reported a black screen after the intro.

Use **Report Issues** in the launcher for support. If you send logs, include the reference code with your report.

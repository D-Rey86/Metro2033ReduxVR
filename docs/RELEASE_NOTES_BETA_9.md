# Metro 2033 Redux VR 0.1.0 Beta 9

## What's new

- **One calibration per hand.** In Calibration, choose Calibrate Left Hand or Calibrate Right Hand. Use an empty hand or hold a gun one-handed. Press A to freeze, align your controller, then press A to save or B to cancel. Each hand has its own preview adjustments and six sliders. Changing dominance keeps the adjustment with the physical hand.
- **Shooting.** Corrected shots that started near the camera, including close-range revolver shots without a laser. Hip fire, sighted aim, laser and crosshair alignment now account for the fitted weapon and movement. Weapons still have their own spread, recoil and projectile behavior. Nearby cover can block the gun even when you can see over it.
- **Firing effects.** Corrected misplaced flash and smoke on supported weapons. Both layers of the Bastard's cooling smoke now follow the front of the gun as it moves. Impact sparks and ambient effects stay in the scene.
- **Faster VR Menu controls.** In Options → VR Menu, hold up or down to scroll and left or right to adjust numeric sliders. Tap for one step. Holding sideways on a switch or action won't repeat it.
- **Launcher updates.** The retail launcher checks GitHub on opening and shows **Update available** on the main page. Update and Reinstall download a verified package. Uninstall works offline and keeps your settings. You can still play offline. Manual and local development installations are protected.

## Install or upgrade

Use Windows 10 or 11, Steam or GOG Metro 2033 Redux **Legacy 1.0.0.3** and a working SteamVR or OpenXR setup. Download **Metro2033ReduxVR-v0.1.0-beta.9.zip** from the release assets. The ZIP includes the mod dependencies, source, licenses and a README with complete manual setup and removal steps.

Close Metro and the launcher. Use **Extract All** and check that both **Install.cmd** and **Uninstall.cmd** are present. Keep the extracted folder.

- For a first install, run **Install.cmd**.
- From Beta 8 or earlier, run **Uninstall.cmd** from the **newly extracted Beta 9 folder** for an installer-managed copy. Press **Enter** to keep settings. Then run **Install.cmd** for the same game folder. The previous launcher cannot fetch this update.
- For a manual copy, follow the old version's manual removal steps first. Back up your settings before replacing files.

Open **Metro 2033 Redux VR.exe** beside the game. Existing Beta 8 gun and empty-hand starting poses are preserved, including any difference between them. **Reset Hand Fit** restores the built-in starting poses for both hands. Back up your fits before resetting.

## Known limitations

- A shared adjustment does not remove differences in the game's grips or animations. Shotgun pellets and other dispersed shots can land outside the center of the reticle.
- The final VR Menu build still needs a headset check. The last simulator run timed out before reaching the title. Earlier menu runs passed on OpenXR. Sustained cooling smoke on a discrete Radeon also remains unverified.
- The desktop mirror may crop the image. Ultrawide display checks remain incomplete. Some SteamVR players have reported a black screen after the intro.
- Free Look can expose model edges or put scripted action outside your view. Try Follow Cam or Original.
- AER can show a brief brightness difference between eyes during lightning. Snap turning between eye renders can hold the last complete view for up to two additional display frames.
- OFXR can introduce ghosting or input delay. Compare the same scene with it on and off.
- Intermittent reports involving the first scripted trolley ride, pickups, physical turning while walking and crashes near Dry Station remain under investigation. Include the reference code from **Send Logs** when reporting an issue.

# Metro 2033 Redux VR test package

This directory is the installer template used in generated test packages. A packaged release also contains a generated `Payload/` directory, `payload-manifest.json`, and license files. Those generated files are deliberately absent from source control.

## Requirements

- Steam version of Metro 2033 Redux x64 on Windows 10 or 11
- SteamVR/OpenVR configured and working before Metro starts
- a tracked headset and two motion controllers

The installer accepts only the verified Steam Metro executable version 1.0.0.3 with SHA-256 `183EF65212E351C55A2832C3F3C8B04616B153697913D33B1E27683163F14E15`. The Epic Games Store executable has been tested and is not compatible with this build.

## Install a generated package

1. Extract the complete ZIP to a normal folder; do not run it inside the ZIP.
2. Close Metro 2033 Redux.
3. Double-click `Install.cmd`.
4. Start SteamVR, then launch Metro normally.

The installer verifies the payload, backs up every replaced file, records the installation, and applies the renderer combination used to validate the VR mod: Medium quality, Very High tessellation, VSync Off, SSAA Off, and 16x texture filtering. It updates the active profile under `%LOCALAPPDATA%\4A Games\Metro 2033`, not a stale game-folder copy. Steam's most-recent profile can be derived before `user.cfg` exists. The installer does not replace saves or personal VR settings, and it refuses unrecognized or Epic executables.

## VR Controls

- Open the VR menu by holding both L3 and R3.
- Holding the right menu button recenters the VR view, controller reference,
  and IK shoulders.
- Holding the left trigger opens the equipment menu; the right analog stick functions as the D-pad while it is open.
- Holding the left trigger also makes L3 open the journal and R3 open the pause menu.
- Holding up on the right thumbstick brings out the lighter.
- Holding down on the right thumbstick uses a med kit.

## Physical equipment and arms

- Right grip beside the right side of your head/shoulder holsters or draws the gun;
  a short vibration indicates the eligible region.
- Grip a stored grenade or knife with an available hand and keep grip held to carry.
  Prepare a grenade with that hand's trigger or touch its wick to the lighter flame.
  Look at the target, make a throwing motion and release grip. Metro supplies the
  head-directed arc and strength; these throws do not use custom arm-speed ballistics.
- The regular melee knife is separate from throwing knives. Grip it with a free
  hand, swing/stab physically, and release to stow. Holster before using the right hand.
- Body > Equipment Placement supports either controller and the PLACE ON choices
  Keep Current Mount, Body, Left Arm and Right Arm. Close the menu, grip to pick up,
  move/rotate, then press the same grip again to save. Arm mounts require IK arms.
- Body > IK Arms is enabled by default. The shoulder-height trim remains available;
  the temporary shoulder-drag calibration has been retired. Advanced hand and common
  gun calibration remain available, and gun adjustments apply across the arsenal.
- Charger/lighter operations retain their native hand roles. Placement with either
  controller does not change an item's native operating hand.

## Manual reloading

Manual reloading defaults on. The VR menu's **Reload** tab also offers
**Reload Help**. Press R3 to start help and follow the highlighted steps.
Use **Manual Reloading** to return to native button and automatic reload,
then restart Metro to apply the change.

- Pull the magazine free or use R3 where the gun permits. Grab a fresh
  magazine from the left-waist pouch and bring it close to the slot.
  Use **Body > Equipment Placement** to move the pouch.
- For Bastard, Kalash, Kalash 2012 and VSV, hold the left trigger at the
  pouch and grip to select military-grade ammo. A short haptic tick and
  brass cartridges identify it. A plain grip selects regular ammo.
- R3 toggles the Revolver cylinder and Duplet barrels. Load from the pouch.
  The Revolver also closes with a quick rightward arm flick and stop.

See the source repository's November 6 manual reload handoff for the weapon
mechanisms, verified game version, coverage, and recovery.

## VR Gestures

> [!WARNING]
> These gestures may not work reliably because they were not fully polished.

- Turn on the flashlight by pressing the left grip near the left side of your head.
- Bring out the gas mask by moving the left controller to the left side of your waist and holding the left grip, then bring the controller to your face while continuing to hold the grip.
- Replace the filter by moving the left controller to your chest and pressing the left grip, then bring the controller to your mouth while holding the grip and make a twisting motion. This should reset the filter time.
- Bring out the charger by moving the left controller to your waist and pressing the left grip. While holding the grip, pull the controller away from you.
- Reduce recoil by bringing the gun up to your eye.
- Use the 2x and 4x scopes by bringing the gun up to your eye.

If controller actions do not match, select Controller Preset 3 in Metro's controller options and restart the game.

## Uninstall

Close Metro and double-click `Uninstall.cmd` from the same extracted package. The uninstaller removes files that still match the installed release and restores each prior Metro graphics setting. If a setting or installed file was changed afterward, the uninstaller leaves that newer value in place and reports it.

## Reporting

Review logs for private path/system information before posting them. Include `d3d11_log.txt`, `vr_compatibility_log.txt`, hardware/runtime details, exact reproduction steps, and a short through-the-lens video for visual problems. Do not post unreviewed crash dumps publicly.

See `TESTING-NOTES.md` for the regression checklist.

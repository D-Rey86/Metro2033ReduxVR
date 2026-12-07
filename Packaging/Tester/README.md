# Metro 2033 Redux VR test package

This directory is the installer template used in generated test packages. A packaged release also contains a generated `Payload/` directory, `payload-manifest.json`, and license files. Those generated files are deliberately absent from source control.

## Requirements

- Metro 2033 Redux x64 Legacy 1.0.0.3 from Steam or GOG on Windows 10 or 11
- SteamVR or a compatible OpenXR runtime configured for your headset
- a tracked headset and two motion controllers

The installer and launcher require the verified Legacy executable for your store. Next-Gen and the Epic Games Store version are unsupported.

### Select Legacy in Steam

In your Steam Library, right-click **Metro 2033 Redux** and choose
**Properties → Game Versions & Betas** (or **Betas**). Select
**metro_2033_redux_legacy** under **Selected Game Version** or **Beta
Participation**, then wait for the download to finish. If the VR launcher blocks
a launch, **Open Steam Library** opens Metro's Library page so you can change
the selection there.

### Select Legacy in GOG GALAXY

Open **Metro 2033 Redux** in your GOG GALAXY library. In the menu beside
**Play**, open **Manage installation → Configure → Installation** and select
**metro_2033_redux_legacy** from **Beta channels**. Confirm and wait for the
download. The launcher's **Open GOG rollback guide** button opens [GOG's channel selection guide](https://docs.gog.com/gc-beta-channels/).

## Install a generated package

1. Extract the complete ZIP to a normal folder; do not run it inside the ZIP.
2. Close Metro 2033 Redux.
3. Double-click `Install.cmd`.
4. If the package includes the VR launcher, open **Metro 2033 Redux VR.exe** in the game folder. Choose **SteamVR** or **OpenXR**, set your VR options, and click **Play**. Both runtimes use the same saves for that installation. For packages without the launcher, start SteamVR and launch Metro through your store.

The installer verifies the payload, backs up every replaced file, records the installation, and applies the renderer combination used to validate the VR mod: Medium quality, Very High tessellation, VSync Off, SSAA Off, and 16x texture filtering. It updates the active profile under `%LOCALAPPDATA%\4A Games\Metro 2033`, not a stale game-folder copy. Steam's most-recent profile can be derived before `user.cfg` exists. The installer does not replace saves or personal VR settings, and it refuses unrecognized or Epic executables.

For OpenXR, set your headset software as the active OpenXR runtime and connect your headset before starting Metro. The launcher displays the active runtime. Launching the game directly uses the last selected mode. The initial mode is SteamVR.

### Optional Metro OFXR frame generation

If the package includes a `Payload/MetroOFXR` folder, the launcher offers
**OFXR frame generation**. Select **OpenXR** and **True Stereo**, enable it, and
click **Play**. The launcher saves the choice for future
launches. Turn the checkbox off before the next launch to disable the
bundled layer.

Metro OFXR uses its own settings in `MetroOFXR/ofxr_bridge.ini` beside the
game. NVIDIA optical flow is selected by default, with FidelityFX used when
the NVIDIA engine is unavailable. To select FidelityFX directly, close Metro
and change `backend=nvidia` to `backend=fidelityfx` in that file. The bundled
layer runs inside Metro's OpenXR process and takes precedence over a
registered OFXR layer there. Its implementation is based on OFXR V439
release 34 and preserves the 16-bit eye output at higher render scales.

## Manual installation

1. Install Metro 2033 Redux x64 **Legacy 1.0.0.3** from Steam or GOG as described above and the runtime for your headset. Use the matching mod ZIP for that game version. The ZIP contains the mod's runtime libraries.
2. Close the game. Open its folder in File Explorer through **Manage → Browse local files** in Steam or **Manage installation → Show folder** in GOG GALAXY. Back up any files that share names and relative paths with files in the ZIP's `Payload` folder. Back up your active `user.cfg` from `%LOCALAPPDATA%\4A Games\Metro 2033` if you intend to change the game's graphics settings.
3. Extract the ZIP. Copy the **contents** of `Payload` beside `metro.exe` and merge the included folders with their matching folders. Keep any backups outside the game folder.
4. Use the launcher as described above. For the factory-tested video setup, set **Quality** to Medium, **Tessellation** to Very High, **VSync** to Off, **SSAA** to Off and **Texture Filtering** to 16× in the game's video options.
5. To reverse the manual install, close Metro, remove the files added from `Payload`, and copy the backed-up originals to their previous paths. If created, `metro2033vr-runtime.ini` can be removed to clear the last runtime choice. Restore your backed-up `user.cfg` if you changed graphics settings and want to revert them.

For manual OFXR setup, copy the included `MetroOFXR` folder from `Payload`
beside `metro.exe` with the rest of the package. To set the choice with a text
editor, add `EnableMetroOFXR=1` under `[Metro2033ReduxVR]` in
`metro2033vr-runtime.ini` and set `Runtime=OpenXR` in the same section.
Use `EnableMetroOFXR=0` to disable the bundled layer. The matching layer and
source are included in the same mod ZIP.

## VR Controls

For an Xbox-compatible gamepad, select **Gamepad head aim** in the launcher.
You can also set it under **VR Menu > Controls** and restart Metro. Look to
aim, use the right stick to turn horizontally, and use Metro's gamepad layout
for movement, aiming down sights, reloading, and interactions. Hold both stick
clicks to open the VR menu. Use LB and RB to change tabs, A to apply, and B to
close it. **Controls > Recenter View** sets a new headset reference.

### Motion controllers

- Open the VR menu by holding both L3 and R3.
- Squeeze either grip with an empty hand to use a door, pick up an item, or
  perform another action shown by Metro's interaction prompt. Physical grabs
  and equipment gestures take priority for that hand.
- **VR Menu > Controls > World Items** defaults to **Immersive**. Grip
  a medkit, filter, gas mask, loose ammo, bolt, grenade, throwing knife,
  diary page, or safe key and release it in front of your torso to collect it.
  Release away from your body to set the item down. A collected safe key
  lets you open its matching safe with Grip. Metro checks whether a gas mask
  is an upgrade before swapping it. If the physical grab does not take,
  aim at the supply and briefly squeeze and release Grip with an empty hand.
- Choose **Click Grip** to collect supplies with an empty-hand squeeze.
  **Both** lets you reach and grip to carry an item or look at it and squeeze
  Grip with your empty hand away from the item to collect it.
- In **Immersive** or **Both**, reach toward a dead human's belt to reveal
  a loot pouch. Grip it and release it in front of your torso to collect what
  Metro can transfer. Release away from your torso to leave the loot on the
  body. Dropped guns can be picked up separately.
- With **Immersive Pickups** enabled, grip a limb or the torso of a human
  ragdoll to drag the body. Use both empty hands on separate parts of the
  body to steady it while lifting, and release the grips to let it fall.
  Reachable world pickups and ragdolls take priority over worn equipment.
- Use B or tap a controller's dedicated application-menu button to crouch
  lower for floor pickups.
- With **Immersive Pickups** enabled, bring a held world firearm back beside
  either shoulder and release Grip to swap it with the gun you have drawn.
  With your weapons holstered, this replaces the last gun you drew. The
  previous gun drops nearby and can be picked up again. With a gun drawn,
  you can also hold the new gun in your free hand and click the dominant Grip
  to swap it in.
- In **VR Menu > Controls > Weapon Ammo**, **Immersive** is the default.
  Grip a dropped gun to pick it up and collect its loaded ammo, including
  chambered rounds, up to your reserve capacity. You can set the gun down
  or deliberately swap it into your loadout.
- **Click Grip** lets you aim at a dropped gun and squeeze Grip with an empty hand
  to take the ammo. Reaching out and gripping the gun carries it. **Both**
  enables ammo collection by aiming or physically grabbing the gun. All three
  modes use the shoulder gesture to swap guns. Ammo that exceeds your
  reserve capacity stays in the gun.
- Each **Immersive** setting hides its own contextual pickup prompts.
- Hold the right controller's dedicated menu button to recenter the VR view,
  controller reference, and IK shoulders when the runtime exposes that input.
  Metro also follows recenter events from the VR runtime. B goes back in menus.
- Hold the support-hand trigger and press L3 to open the journal or R3 to open the pause menu.
- Holding up on the right thumbstick brings out the lighter.
- Holding down on the right thumbstick uses a med kit.

## Physical equipment and arms

- VR hand and weapon collision passes through dead human bodies.
- Right grip beside the right side of your head/shoulder holsters or draws the gun;
  a short vibration indicates the eligible region.
- With three long guns, the third weapon slot starts on the backpack. Hold the
  pack in your support hand, bring your weapon hand to the stored gun's grip,
  and click grip to trade the two guns. The gun you draw takes the other gun's
  shoulder mount. An empty weapon hand draws without changing mounts. Left-handed
  mode mirrors these controls.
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

## Controller haptics

- Recoil follows the weapon hand and varies by gun. A hand bracing the gun
  also feels a smaller pulse.
- Nearby grenade blasts send a pulse to both controllers that fades with
  distance. The game’s built-in rumble still carries its scripted effects.
- Taking damage gives both controllers a short jolt that gets stronger with
  the severity of the hit. The included OpenXR bridge sends variable intensity
  to the controllers.
- Physical grabs, successful inventory transfers, and shoulder swaps give
  distinct ticks in the hand that performed the action. A dry trigger gives a
  small click. A firm collision gives one tap, and sliding contact stays quiet.
- Hard landings and sharp increases in Metro's authored two-motor vibration
  give a brief jolt in both hands.
- A successful gas-mask filter twist or syringe injection gives a brief cue
  in the hand that performed it. The pumping hand gets a light tick whenever
  a charger or weapon pump stroke adds charge or pressure.

## Manual reloading

Manual reloading defaults on. The VR menu's **Reload** tab also offers
**Reload Help**. Press R3 to start help and follow the highlighted steps.
Press X for a button reload even while **Manual Reloading** is enabled.
In left-handed mode, use the primary face button on the right controller.
To enable automatic reloads when the gun is empty, turn off **Manual Reloading**
and restart Metro.

- Pull the magazine free or use R3 where the gun permits. With your free
  hand, reach over the shoulder on that side and squeeze Grip for a fresh
  magazine or round. Use the left shoulder in right-handed mode and the
  right shoulder in left-handed mode.
- For Bastard, Kalash, Kalash 2012 and VSV, hold the free hand's trigger
  as you grip over that shoulder to select military-grade ammo. A short
  haptic tick and brass cartridges identify it. Grip alone selects regular ammo.
- R3 toggles the Revolver cylinder and Duplet barrels. The Revolver also
  closes with a quick arm flick toward the weapon-hand side and stop.
- Hold the support-hand trigger over the pump on the Tikhar, Helsing, or
  Flamethrower and move the handle through a stroke. Grip still holds the
  foregrip. On the Hellbreath, rest your support hand on the charging bars
  and hold its trigger to grab them. Press and release Grip on that same
  hand for each charge. Release the trigger to let go.

See the source repository's November 6 manual reload handoff for the weapon
mechanisms, verified game version, coverage, and recovery.

## VR Gestures

> [!WARNING]
> These gestures may not work reliably because they were not fully polished.

- Tap Trigger with an empty support hand beside your temple to toggle the
  flashlight. To toggle night vision, hold Trigger in front of your face and
  pull that hand down as if lowering the goggles.
- For a distant world pickup, look at the item or point an empty hand at it until the pickup prompt appears, then tap Grip with an empty hand.
- Bring out the gas mask by moving the left controller to the left side of your waist and holding the left grip, then bring the controller to your face while continuing to hold the grip.
- Replace the filter by moving the left controller to your chest and pressing the left grip, then bring the controller to your mouth while holding the grip and make a twisting motion. This should reset the filter time.
- Bring out the charger by moving the left controller to your waist and pressing the left grip. While holding the grip, pull the controller away from you.
- Reduce recoil by bringing the gun up to your eye.
- Use the 2x and 4x scopes by bringing the gun up to your eye.

If controller actions do not match, select Controller Preset 3 in Metro's controller options and restart the game.

## Uninstall

Close Metro and double-click `Uninstall.cmd` from the same extracted package. The uninstaller removes files that still match the installed release and restores each prior Metro graphics setting. If a setting or installed file was changed afterward, the uninstaller leaves that newer value in place and reports it.

## Reporting

Include `vr_compatibility_log.txt` from the game folder and the steps that reproduced the issue. The log records the VR provider, headset model reported by that provider, controller assignments, GPU and driver details, render sizes and formats, and graphics errors. Metro keeps one previous log in `vr_compatibility_previous.txt`. Include both when a problem involves restarting Metro, such as entering Firing Range from Chapters.

For more detail, choose a mode under **Diagnostics** in the VR launcher before starting Metro. **Headset and GPU compatibility** captures startup. For **Frame pacing** or **Input and tracking**, reproduce the issue, choose **Options → VR Menu → Controls → Capture Now**, and resume for five seconds. Use **Open Diagnostics Folder** to review the reports. **Report Issues** in the top-right corner of the launcher opens the reporting form.

For frame pacing issues, put empty `vr_perf.txt` and `vr_perf_lite.txt` files beside `d3d11.dll` before launching. Reproduce the issue briefly, then remove both files. The reports are under `vr_perf`. For visual issues, include a short headset capture if available. Review `d3d11_log.txt`, OpenComposite logs, and crash dumps for private information before sharing them.

See `TESTING-NOTES.md` for the regression checklist.

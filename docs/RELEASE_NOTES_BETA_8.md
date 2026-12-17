# Metro 2033 Redux VR 0.1.0 Beta 8

## Performance and visibility

Beta 8 reduces repeated rendering work, especially in True Stereo. The changes apply automatically and keep your existing graphics settings.

- The renderer remembers verified arm meshes across eye changes and reuses matching data when drawing the second eye. It checks the contents before skipping a repeated upload.
- The game uses the view reported for **both eyes** to decide how much scenery it needs at the sides. It keeps extra room for head movement and camera shake. If it cannot safely narrow the view, it keeps the wider coverage.
- Some detailed surfaces in Dead City now skip tessellation for patches completely outside the current eye’s view. Patches that might be visible keep their normal level of detail.

The changes reduced work on the NVIDIA and integrated AMD hardware tested. The effect on frame rate depends on the scene, GPU and runtime. We have no measured result for the RX 7900 XT.

## Controller calibration

**The gun, empty left hand and empty right hand now have separate adjustments.** Each has three position sliders and three rotation sliders. You can adjust a hand without changing a gun fit you already like.

- To fix just the empty right hand, holster the gun. Open **Options → VR Menu → Calibration → Controller Calibration** from pause. Use the left stick up or down to select **Empty Right Hand**. Hold the hand in view, press **A** to freeze it, line up your controller with the frozen palm, then press **A** again to save. **B** cancels. The same steps work for the left hand.
- If the wrist looks right while holding a gun but changes when you holster it, hold the gun one-handed and choose **Match Empty Hand to Gun**. Press **A** to save. This matches the current wrist position and angle once. It leaves the gun and the other hand alone. You can fine-tune the result afterward.
- Empty-hand adjustments follow the physical left and right controllers when you change dominant hands. The shared gun adjustment follows the dominant controller. Existing offsets are preserved when upgrading with settings kept.
- The blue controller guide now points along the grip, with the thumbstick on the correct side for each hand. The gold mark shows the grip center. The outline is a generic reference and can differ from the exact shape of your controller. Drivers that expose only a raw device pose retain the previous guide orientation.

## In-game fixes

- Tracked hip fire follows the visible laser more closely when you change hand height. The correction also covers the Helsing’s separate release animation. Normal spread, nearby cover and sighted behavior still apply.
- The charger stays in your hand even when the battery is full, so you can read the gauge before putting it away.
- The main menu hides the extra arms, seated body and moving desk knife. Your hands remain visible during play and when pausing.

## Installing or upgrading

Use Windows 10 or 11 x64, Steam or GOG **Legacy 1.0.0.3**, and SteamVR or OpenXR. Next-Gen and Epic are unsupported. Close Metro and its launcher. Use **Extract All** on **Metro2033ReduxVR-v0.1.0-beta.8.zip** in File Explorer.

If you used the installer previously, run **Uninstall.cmd** from the **newly extracted Beta 8 folder**. Press **Enter** when asked about removing settings to keep your calibration. If you installed manually, use that version's manual removal instructions instead.

Run **Install.cmd** from the extracted Beta 8 folder, then open **Metro 2033 Redux VR.exe** beside the game executable. The included README covers manual setup, backups and removal. No separate mod dependency download is needed.

## Known limitations

- The desktop mirror may crop the image. Ultrawide display checks remain incomplete. Some SteamVR players have reported a black screen after the intro.
- A wrist match uses one specific grip. Different grips, animations and two-handed poses can still move your wrist. Match again if you change your gun adjustment.
- Free Look can expose model edges or put scripted action outside your view. Try Follow Cam or Original.
- AER can show a brief brightness difference between eyes during lightning. Snap turning between eye renders can hold the last complete view for up to two additional display frames.
- OFXR can introduce ghosting or input delay. Compare the same scene with it on and off.
- Intermittent reports involving the first scripted trolley ride, pickups, physical turning while walking and crashes near Dry Station remain under investigation. Include the reference code from **Send Logs** when reporting an issue.

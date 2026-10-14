# IK shoulder and sleeve-watch headset check

## Temporary shoulder fitting trial (C84)

Dustin requested a personal calibration after the C83 shoulders still felt too
high and forward, and chose to test it himself rather than run private SteamVR.
C84-02 is installed; normal SteamVR was left open. The production build and
309 shoulder-fit policy/file checks passed. This mode has not yet been checked
in the game or headset.

1. Leave **IK Arms (Experimental)** enabled. In **VR menu > Body**, enable
   **Shoulder Calibration**, then close the menu.
2. Release both grips first. Hold either grip anywhere and move that controller
   down/up or backward/forward. Both shoulder anchors move by that displacement;
   you do not need to reach a shoulder grab point. Controller rotation and
   sideways movement do not change this fit.
3. Release the grip to save. Repeat as needed, then return to the Body tab and
   turn **Shoulder Calibration** off to restore normal grip actions.

While fitting, the existing calibration owner consumes grip input, including
equipment grabs, two-handed gun support and holstering. One controller owns a
drag until release; another held grip cannot take over. Opening a menu, losing
tracking, changing controller identity or recentering cancels an unfinished
drag. Release both grips before trying again. Completed placements persist in
`vr_ik_shoulder_fit.txt`, separately from hand/gun/equipment calibration.

The existing Shoulder Height slider remains a trim added to this personal fit.
**Reset Body Settings** also clears the personal shoulder fit and turns IK off;
enable IK again afterward if using that reset. Calibration mode starts off on
each game launch; the saved fit is loaded once on the input path. It applies
only through the already-qualified IK path. Native shoulder spacing is retained.

Immediate rollback is the exact C83 DLL/PDB in the private
`metro-ik-shoulder-calibration-20261014/baseline.json` (52 protected paths).
Installation changed only DLL/PDB; 50 other protected paths were unchanged.
Do not restore over a later user testing session or erase its saved fit.

## Previous C83 refinements

The C83 refinement is installed with IK enabled. Shoulders start 3 cm below the
previous fit. **VR menu > Body > Shoulder Height (cm)** adjusts this in 1 cm
steps and saves it; negative values lower the shoulders. Reset Body restores
-3 cm and turns experimental IK off.

The normal-suit Spartan watch now follows the forearm sleeve, using the game's
native attachment measured alongside the arm rig. It does not bend with the
hand at the wrist. The casing, face, display and small hardware share that
attachment. Existing hand-relative watch calibration is retained for the
legacy rendering path; it is not applied to this sleeve attachment.

When convenient:

1. Start normal SteamVR and Metro and load Continue. Keep World Scale at 1.00
   and weapon size at its default for this trial.
2. Check shoulder height while reaching forward, up and across your chest.
   Adjust the new Body slider if needed.
3. Turn the left forearm toward you to read the watch, then bend and rotate the
   wrist. Check that the watch remains over the clothes without floating or
   disappearing into them. Check with the gun drawn and holstered.
4. Report the fit, watch readability and any noticeable change in frame pacing.

Private SteamVR motion captures were reviewed in both eyes. Runtime matrix
checks confirmed the forearm attachment and the -3 cm/-2 cm menu adjustments;
the IK-off control retained the legacy hands/watch. These checks do not replace
physical headset validation. IK remains experimental and is not release-complete.

This trial qualifies the normal suit/default scale in right-handed motion
controller mode. Analog/prologue watches and unsupported rigs/scales retain
the existing path. The optional local rig is `VisualGestures/arm_rig_normal.bin`;
launch with the usual Steam game working directory. Release asset-path and
installer hardening remain future work.

The immediate rollback is C79, preserved with 50 protected paths in the private
`metro-ik-refinement-20261014/baseline.json`. The C83 installation changes only
DLL/PDB and adds `ik_shoulder_height_cm=-3.00` to the preserved menu settings.
Saves, controller calibration, equipment placement, grab sizes, gun alignment,
the rig asset and normal SteamVR configuration are preserved.

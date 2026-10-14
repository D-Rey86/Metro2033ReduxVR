# First IK arm headset test

The normal-suit IK trial is installed and enabled for Dustin. This is awaiting
headset validation, not a completed release. The accepted hand alignment and
finger controls remain authoritative; the arms follow the submitted wrists.

1. Start normal SteamVR and Metro, then load the existing Dead City Continue.
2. Keep World Scale at 1.00 and weapon size at its default for this first test.
   The switch is **VR menu > Body > IK Arms (Experimental)**. It is enabled in
   the installed test settings; resetting Body settings turns it off.
3. Move each hand forward, sideways, upward and across your chest. Rotate the
   wrists, and turn your head while keeping the controllers still. Look for
   detached cuffs, sudden elbow flips, or shoulders that feel misplaced.
4. Holster/draw at the right shoulder, and pick up a knife or grenade with
   either free hand. Check that the sleeves remain attached through the motion.
5. Report how the shoulder/elbow placement feels and whether frame pacing feels
   worse than with the IK switch off. Private SteamVR cannot validate these
   physical-fit and headset-performance questions.

This trial qualifies the normal suit at default scale in right-handed motion
controller mode. Other rigs/scales and charger, journal and scripted assemblies
retain the existing rendering path. Broader rig support and arm-mounted item
placement remain later work. The local optional rig file is
`VisualGestures/arm_rig_normal.bin`; launch with the usual Steam game working
directory. Release asset-path/installer hardening remains to be completed.

The rollback baseline is preserved privately as `baseline-release32.json`.
No saves, controller calibration, equipment placement, grab sizes, normal
SteamVR registry/configuration, or gun alignment were changed by installation.
The installation changes the DLL/PDB, enables `ik_arms`, and adds the optional
normal-arm rig asset.

# Native outfit IK headset check (C92)

C92 is installed. IK uses the game's own normal, post-Armory, Ranger and prologue
clothing and gloves. It retains the accepted hand placement and does not change
gun alignment. The private game and private SteamVR are closed.

Your saved shoulder calibration already contained one shared height/depth pair:
`-0.111468792 -0.200684905` metres. Both sides use those values; they are now
embedded in the DLL as the default. Native shoulder spacing remains intact.
The preserved Shoulder Height slider adds its existing -3 cm trim. A valid
`vr_ik_shoulder_fit.txt` still overrides the embedded fit.

The prologue adds a further **3 cm backward** to both shoulder anchors, as
requested after the C88 headset check. Height and spacing stay matched; the
normal, Armory and Ranger shoulder fits retain their previous values. This
outfit trim is separate from the shared calibration file.

The Ranger Spartan watch has an additional **11.07 mm outward** along its
native face normal, measured against its own sleeve and digital casing
triangles. The complete casing/display remains rigid on the forearm. Other
outfits and legacy/analog watch routes retain their existing mounts.

The reach solver keeps the shoulder on its measured clavicle range, then
extends the arm segments when that range cannot reach the controller. It keeps
the hand target fixed. Rotation through the previously undefined twist pose
retains a continuous twist instead of rejecting the arm. Artificial reaches
beyond native arm length can visibly lengthen the sleeve; headset comfort and
appearance still need your assessment.

When convenient:

1. Start normal SteamVR and Metro, load Continue, and leave **VR menu > Body >
   IK Arms (Experimental)** enabled. Use default weapon size and World Scale 1.
2. Check the shoulder fit with the gun drawn and holstered. Reach forward, up
   and across your chest, then straighten each arm and slowly rotate each hand.
   Check for disappearing arms, detached shoulders or objectionable stretching.
3. If convenient, load checkpoints with the other outfits. Front Line uses the
   post-Armory suit, Driving to Sparta uses the Ranger suit, and the prologue
   uses its heavy outfit. Each should show its own clothes and gloves.
4. Check watch readability while rotating the forearm and bending the wrist.
   The Spartan watch follows the sleeve in normal/post-Armory/Ranger paths.
   Prologue and analog watches retain their existing attachment path.
5. Report any disappearance, wrong outfit, fit issue or noticeable frame pacing
   change, with the chapter and whether the weapon was drawn or holstered.

Shoulder Calibration moves both shoulders together. Enable it in Body, close
the menu, release both grips, hold either grip and translate the controller
up/down or forward/backward. Release to save, then disable calibration to resume
normal grip actions. Opening menus, tracking loss or recentering cancels an
unfinished drag. Reset Body restores the embedded shoulder fit and -3 cm trim,
and turns experimental IK off; enable IK again afterward if wanted.

The C88/C87 checks covered all four outfits, including extension and
rotations. This C92 update additionally passed the prologue shoulder-depth
check and final Ranger watch rotation/extension checks. Measured casing/sleeve
clearance remained positive in the tested final poses. The prior no-sidecar
test confirmed the embedded fit and equal resting shoulder height/depth. IK-off retained the
legacy hands/watch. A sampled C84/C87 comparison showed no clear GPU slowdown;
this is not physical headset, whole-game or AMD performance qualification.

IK remains experimental in right-handed motion-controller mode at default
scales. Unsupported rigs/states and authored ownership keep existing fallback
behavior. The optional local `VisualGestures/arm_rig_normal.bin` is still needed;
launch with the normal Steam game working directory. Installer/asset-path
hardening remains future work.

All saves, settings, controller calibration, equipment placement, grab sizes,
the shoulder fit file, rig asset and normal SteamVR configuration were restored
and verified. Installation changed only DLL/PDB: 50 other protected paths match
the pre-test baseline. Exact immediate C88 rollback, your latest pre-test
saves and C92 evidence are retained in
`C:/Users/Dustin/.codex/tmp/metro-ik-outfit-fit-20261014/`. Earlier C84 rollback
and C88 qualification evidence remain in
`C:/Users/Dustin/.codex/tmp/metro-ik-full-rigs-20261014/`. Do not restore those
files over a later user session without preserving its newer state.

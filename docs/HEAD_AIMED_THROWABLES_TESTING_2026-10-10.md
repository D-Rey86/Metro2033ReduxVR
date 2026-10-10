# Head-aimed body throwing test build

The installed October 10 candidate supports the throwing knife, regular grenade,
sticky grenade and incendiary grenade at the existing calibrated body locations.
The previous physical velocity/spin work remains saved on
`codex/physical-throwables-checkpoint-20261010` at `3e05ef4`.

## Controls

1. Reach to an item and press grip with either free hand. Holster the weapon
   before using the right hand. Keep grip held to carry the item.
2. For a grenade, pull that hand's trigger after grabbing it to prepare the throw.
   This does not start cooking the grenade in the hand.
3. Look toward the target, make your throwing motion and release grip. Metro
   supplies the throw strength, arc, spread and projectile physics. Direction
   comes from the head at release; arm speed does not set strength in this mode.
4. Return a knife by releasing at its holder. Releasing an unprepared grenade
   returns it without consumption, including away from the body.

Pickup and preparation give a short haptic pulse. Fingers follow grip pressure
when the controller provides an analog signal. One item is reserved while held;
native inventory is consumed only by Metro's release transaction. Nearby holder
counts reflect that reservation without double-subtracting the thrown item.

## Verified in the private runtime

Both hands can grab, display and return knife/regular grenade. Both hands launch
all four item types with one native inventory decrement per launch. Sticky
tests use temporary inventory in the isolated process because the saved
checkpoint has none. Correct grenade selection is verified with neighbouring
grenade stock present. Incendiary return consumes nothing.

The VR menu cancels an unsubmitted hold without throwing or consuming it.
Checkpoint reload recovers free-hand pickup. Native no-launch cancellation is
also verified in a normal gameplay scene. A controller rotated 90 degrees still
throws toward the head. Holster/draw and the prior knife/regular grips remain
working in the tested scene.

## Headset checks still needed

Test the reach positions, held appearance, trigger preparation and grip release
on the normal headset/controllers. Check that the native head-directed arc feels
comfortable and that opening the VR menu or losing controller tracking produces
no accidental throw. Actual tracking loss is unverified: the isolated driver
does not support that input, although the decision core has invalid-hand checks.

Normal hand meshes are verified live. Alternate hand meshes have complete
offline geometry checks but still need live acceptance in the relevant scene.
The existing left-handed gameplay mode remains outside this prototype's scope.
No claim is made about measured headset performance or NVIDIA/AMD hardware tests.

Your saves, normal SteamVR settings and calibration were restored after private
testing. Start your normal runtime for the headset test. If Metro asks about safe
mode after the private test exit, choose **No** to retain the normal settings.

Installed DLL SHA256:
`A787A2F1FDB80544FD49B68C12E8C895716F000A68A03F716260126A758E326C`.

The development evidence and remaining limits are recorded in
`HEAD_AIMED_THROWABLES_DEVELOPMENT_2026-10-10.md`.

The knife pouch and all four throwable grab areas now participate in grab-area
calibration, with either grip selecting/saving the size. The latest pickup/
calibration candidate still needs live VR acceptance; details are in
KNIFE_PICKUP_CALIBRATION_FIX_2026-10-10.md.

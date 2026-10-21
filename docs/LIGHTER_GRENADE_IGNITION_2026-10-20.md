# Lighter ignition alongside the trigger

Dustin accepted C122's first-person trench knife and requested lighting held
grenades with the lighter while retaining trigger ignition. Work continues on
`codex/lighter-grenade-ignition`; no game assets or placements change.

## Use

Holster the weapon, take the native lighter in the left hand and a grenade in
the right. Bring the lit flame to the wick briefly (150 ms, 3 cm tolerance).
The ordinary, sticky and incendiary grenades use the same existing Arm event,
native fuse effect and haptic pulse as a trigger press. The trigger remains
available. Throwing/releasing, inventory consumption, head-directed throwing
and native timing remain unchanged. Grenades stored on the body cannot ignite.
The native lighter is still left-handed; this does not add a right-hand lighter.

## Coordinate and state evidence

The established lighter renderer identifies the sustained core with its exact
viewmodel VS/PS hashes (`E1FDE311D1E35018` / `252FCE3C8790BFBC`). After its existing
calibrated pivot succeeds for eye zero, it publishes the actual
`preCorrectedDesired` flame-base point. The existing submitted-to-tracking chart
applies correction, eye offset, world scale, Z reflection and head pose once.
No new GPU readback, camera, render target, collider or physics query is added.

The held grenade uses its completed anatomical hand/reference and the same
measured distal wick centres as the accepted native fuse visual. These centres
are shared through `ThrowableFuseGeometry.h`; the native visual keeps its
original arithmetic/order. Comparison uses physical tracking metres.

Ignition requires the same player, body epoch, recenter, view generation and
controller identities, with a current rendered flame (at most one frame and
75 ms old). Only an unarmed grenade still gripped in the available right hand
can accept it. Journal/menu/calibration, ownership loss, stale source, leaving
contact, discontinuities and source changes reset contact. Repeated input calls
within one render frame cannot advance dwell or produce repeated Arm events.
External ignition is separate from trigger state; it never forges button edges.

The idle input path resets a small fixed state and returns before pose/contact
work. Active contact uses fixed arrays and cached poses. Publication and reading
use a short SRW lock. No allocations, device enumeration, hierarchy/object scans,
per-frame logging or additional render work are added.

## Verification and installed candidate

All 56 C++ suites pass, including 1,436 new ignition checks at 72/90/120/144 Hz,
interruption and identity changes, repeated frames, nontrivial render-chart
round trips, wick coordinates and the actual throwable decision core. Existing
trigger, release, acknowledgement, melee and equipment tests remain passing.
The source seal and 36-name release binary audit pass.

These are automated/code checks. **Actual lighter-to-fuse contact in Metro and
headset feel have not been tested for this build.** The visible flame-base
publication uses the established renderer; its in-game handoff remains to be
validated by Dustin. No Metro/private runtime launch was performed, and the
existing SteamVR session was preserved. Do not call the new interaction runtime
verified until that test succeeds.

Installed candidate:
`Builds/lighter-grenade-ignition-20261020/candidates/c123-lighter-fuse-ignition-01`.
DLL SHA256:
`3442EC75F1770FDDCCDE6D4425485B77A7349E2FBB978D250961AE87C4DEFAFE`.
PDB SHA256:
`FAE58C3DCF0C939BB45109674B35309E8B88DEE7F924688C76A05769108DD7C7`.

Fresh C122 paired binary/settings backups, source hashes, build/test logs and
`installed.json` are under the same task folder. Installation verified both
binary hashes and all eight protected settings files unchanged. Native assets,
including the approved first-person trench knife, remain unchanged. Restore
the paired baseline DLL/PDB if the new interaction fails; retain any newer user
settings or active test session.

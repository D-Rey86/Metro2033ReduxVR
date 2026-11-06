# MR63: R3 magazine release and disabled two-hand support

MR63 is installed/enabled in Steam (primary) and isolated Legacy for Dustin's
requested test. No game, simulator or SteamVR was opened. Preserve his testing
session and wait for feedback; do not start further autonomous acceptance runs.

Dustin asked whether installed magazines were verified grabbable in Frontline.
They were not verified on every gun in VR. Existing offline/native contracts and
geometry checks did not establish that acceptance. The shared input attempts
manual reload first, then previously authorized two-hand support if it did not
consume the grip. That identifies why a rejected grab became support, but the
specific Frontline rejection gate remains unproven. Do not claim it is fixed.

The current two-hand acquisition and pose constraint are disabled. Bare R3 now
queues the existing qualified native magazine unload, then uses its verified
receipt to create the normal harmless five-second cosmetic drop at the actual
installed magazine's world pose. Unused ammunition remains in reserve. It never
teleports to or claims the support hand. The original physical magazine grab,
free carry, pouch pickup, insertion and charging controls remain available.
Physical knife attacks are retained. The feature-disabled build retains native
R3 melee; the manual-reload build reserves bare R3 for magazine release.

R3 requires a fresh press, qualified settled gun and completed stereo/content
samples. Firing, menu/calibration/holster states and modifier+R3 / L3+R3 menu
chords block it; holding a blocked click never defers an eject. Right grip and
support-hand location/ownership do not themselves prevent the button request.
Existing tracked controller samples are still needed for qualification. Covers
and breeches must first be opened on Abzats/Tikhar. Loose-round cylinders and
break-action guns keep their measured controls, rather than ejecting a magazine
they do not have. A magazine awaiting charging cannot be re-ejected in that
existing transaction phase.

All 85 C++ suites passed, including new tests for release from a remote installed
pose, conserved ammo, one unload per press, empty magazines, failure receipts,
blocked presses, owner changes, cover guards and fresh pickup afterward. Both
final Release configurations built with test harness excluded. These are offline
checks, not runtime/visual acceptance of R3 or Frontline grabbing. No gameplay or
simulator acceptance was run because Dustin explicitly offered to test.

Only five MR62 source files changed: ManualReloadHandling.h,
ManualReloadInput.inl, ManualReloadRender.inl, VRPose.cpp and the handling test.
The native accounting adapter, loose-round implementations, assets, calibration,
render pipelines and UI fixes are retained. The existing matrix/drop resources
are reused; no camera, texture, surface, physics query, device enumeration or
per-frame diagnostic was added. Physical frame times are unmeasured.

DLL SHA256: `2dee37280543785ccd6bc6635ad18988d9d3363300f645e3cfad0acc69f9c135`.
Both installs and the launcher pin match. 53 assets/game and 108 prior installed
asset/settings files are unchanged. All 293 currently protected files match the
pre-install snapshot. SteamVR settings had changed since the historical MR62
receipt; those current user bytes were preserved, not restored. No runtime,
KAT, graphics setting or save was modified by this installation.

Recovery: `Builds/reload-expansion-20261103/before-mr63-install/manifest.json`
restores MR62 DLL/PDB/launcher; exact source is in `before-mr63-source`.
Current receipts: `mr63-installed.json`, `mr63-source-seal.json`, `mr63-seal.json`,
`mr63-current-protected.json`, `cpp-mr63-second.log`. Deployable output is only
`mr63-final-release-enabled`; earlier MR63 build outputs predate the final
L3+R3 chord guard. Nothing committed, pushed or published.

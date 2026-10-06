# Body equipment camera ownership repair

October 1, 2026. Release candidate installed; physical-headset acceptance at the
affected Lost Tunnels spot remains pending. Helsing is still deferred.

The reported directional and location-dependent disappearance affected opaque
body equipment while the mask lenses survived. Looking down only made the
equipment easier to observe; it was not required to trigger the failure.

## Measured cause

The first CPU trace showed valid assets, render gates, stereo surfaces, environment
textures and foreground depth ranges. Expanding level material hashes was not
justified. The GPU trace then caught zero clipper output on 1,415 of 1,524 mask-body
samples per eye. Body and lens instance transforms were identical, but their
camera projections differed; 983 exact frame pairs had zero body pixels while the
lenses still rendered. GPU image snapshots confirmed both the missing and visible
opaque body. This was clipping, rather than a depth-test-only failure.

The subsequent camera-write trace identified the update. Metro reuses
`cb_main_matrices1` for a reflected camera immediately before exiting the opaque
phase. Its ordinary perspective projection qualifies as a main camera, but the
unmodified view has negative determinant: a reflection reverses handedness. The
equipment renderer borrowed the latest packet at phase exit. Its body mount had
already been formed in the normal view basis. The transparent phase later restored
the normal camera, allowing the mask lenses to survive.

Of 363 recorded opaque phase exits, 286 ended with that reflected view. Selecting
the latest positive-determinant main-camera packet kept a current-frame packet at
every exit and matched the actual native body material draw's projection **exactly
for both eyes in all 333 frames containing that matching draw**. A main-perspective
check alone would not solve this problem.

## Change

`NativeEquipmentCamera.h` owns fixed CPU copies of the existing left/right VS
camera bytes, right-eye PS camera bytes, and paired view correction. The existing
camera-write hook captures only normal main-perspective packets. Reflected and
secondary writes continue through Metro's existing rendering path and cannot
replace the equipment snapshot. Consumers validate the exact source buffer,
current game frame, and stereo surface generation.

All five body equipment renderers use this shared snapshot. The charger's parent
is also composed with its captured normal correction, because its parent is
computed at the opaque exit. Other equipment retains its accepted pose and grab
paths. Native scene/reflection/stereo camera behavior, pipeline, depth ranges,
assets, gestures, and Tikhar pump code are unchanged relative to the verified
pump baseline. There are no level-name rules or new shader hashes.

The extra work is a determinant/finite check and fixed CPU copies at qualified
camera writes. There are no dynamic allocations, object searches, extra GPU
resources, draws, queries, readbacks, or release diagnostics. The selection uses
native matrix handedness, independent of headset projection and GPU vendor.
Frame-time impact and AMD hardware were not separately benchmarked in this run.

## Validation and rollback

- Release x64 solution build passed with production equipment flags and all
  diagnostic flags disabled.
- `Tools/test_native_equipment_camera.cpp` passed reflection preservation,
  both-eye/PS preservation, stale frame, source change, surface generation,
  invalid correction, secondary camera and partial-packet checks.
- The same production class replayed the real camera trace: 363 current packets,
  333 native stereo comparisons, zero mismatches.
- The visual replay test runner passed the camera policy tests and 2,286 existing
  WARP ownership, pipeline, pixel/stereo, route and live-texture checks.
- Private release runtime: equipment visible in inspected directions; two CPU
  captures covered 242 distinct game frames, with valid poses and no blocked
  mask/filter/healing/lighter gates. Both-eye images were retained. This checks the
  ordinary runtime path; the private fixture did not reproduce the reflected
  camera transition. Final visual verification needs the user's affected spot.
- All 41 backed-up current save/settings/evidence-file hashes were restored after
  private testing. Metro and SteamVR were closed. Normal SteamVR was not reopened.

Installed candidate DLL SHA256:
`3C32656141CC3ECEAF5F633E43170BB10458B67030F85506035489C30CEEC1B1`.
Package: `Builds/body-visibility-20261001/candidate/`, matching PDB age 166.

Last user-verified Tikhar baseline SHA256:
`5953C868398ACF1C7E4CEE5703107DD81FEFC2F4795F6137CDB46A1EE530CAF5`.
Rollback DLL/PDB and the six preceding affected sources are in
`Builds/body-visibility-20261001/candidate-baseline/`. The new header is additive.
Do not deploy the older diagnostic packages. Private captures remain ignored under
`Builds/body-visibility-20261001/`; do not publish them or reset the dirty checkout.

User headset acceptance on 2026-10-02: "That fixed it." This candidate is now
the verified baseline for the Helsing pump work.

If the candidate fails visual verification, restore that verified DLL/PDB before
another experiment and inspect the new evidence. No commit or push was made.

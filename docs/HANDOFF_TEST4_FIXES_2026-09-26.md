# Metro 2033 Redux VR — Test 4 fixes handoff

Date: 2026-09-26

## Purpose and current baseline

This handoff closes the post-release Test 4 work performed on
`codex/test4-fixes` from public Test 4 commit
`8aae3115571ef5e4e044fa8115681255aee6760c`. The accepted implementation commit
is `f7b3645` (`Fix Test 4 roomscale crouch and interaction issues`), followed by
this documentation closeout. The branch is intended to be merged into `main`
after this handoff is committed.

Read the historical Test 4 baseline first when release context or PR2 policy is
needed:

- `docs/HANDOFF_TEST4_TROUBLESHOOTING_2026-09-22.md`
- `docs/HANDOFF_PR2_PERFORMANCE_2026-09-21.md`
- `docs/DEVELOPMENT_LOG.md`

The accepted and installed release-cleanup DLL is:

`787C4D0F0D2BE06F2CDB74572B8ED21F4DFEF91DF29F2B4841A5BD43E822151A`

Verified installed location:

`H:\Games\Steam\steamapps\common\Metro 2033 Redux\d3d11.dll`

Preserved candidate, symbols, source patch, test instructions and exact
headset-accepted rollback:

`Builds/physical-crouch-release-cleanup-v18-20260925`

The user performed the final v18 smoke test on 2026-09-26 and confirmed it
looks good. This is the current verified runtime baseline.

## Completed and headset-verified work

### Collision-aware roomscale body following

Test 4 rendered HMD translation but left Metro's authoritative character
controller at its original horizontal position. Physical steps could therefore
separate the visible head from the collision body and make nearby interaction
and doorway behavior unreliable.

The accepted implementation is in
`ThirdParty/3Dmigoto/DirectX11/VRPose.cpp`:

- It hooks Metro's two verified local-player character-controller submission
  paths only after their Steam executable signatures match.
- Horizontal HMD displacement is submitted through Metro's native character
  controller. It does not write the camera or player transform directly.
- The hook measures the displacement physics actually accepted and subtracts
  only that accepted amount from rendered HMD translation.
- A 0.04 m local head-freedom radius avoids constant capsule micro-movement.
- Requested movement is capped at 4 m/s and uses the existing update delta.
- Collision-rejected displacement is retained as a blocked residual. Moving
  physically away from the obstacle unwinds that residual before it can pull
  the capsule in the opposite direction.
- Existing thumbstick movement is unchanged. The physical correction is a
  separate native controller submission.
- The roomscale path yields during menus, pause, native/authored cameras,
  scripted player cameras and authored viewmodel ownership. It preserves its
  accepted anchor across the yield so scripted scenes do not shift by the
  player's previous roomscale travel.
- Recenter rebases the tracking-space anchor rather than mixing two tracking
  origins.

The user tested ordinary movement and later scripted scenes and reported that
they worked correctly. Stairs were not found during the original test, so broad
stairs/ladders coverage still depends on future community testing.

### Scripted-scene roomscale ownership

Early roomscale candidates moved authored scenes or retained state after
loading. The accepted path uses the existing authored-camera and scripted
ownership signals and resets the local scripted classifier once per exact
loading-panel transition. The user later reported scripted scenes working
correctly in the tested levels.

Do not replace this with a broad “camera looks scripted” heuristic. The existing
ownership checks were developed to avoid regressions in vendors, towns, menus,
movies and ordinary gameplay.

### Stable controller X interaction prompt

Metro projects contextual prompt elements toward the world object before
submitting generic UI quads. In VR, the hand/pickup icon and controller glyph
therefore moved with head direction and could sit at the edge or bottom of the
view. Earlier broad shader matches also caught unrelated UI and did not cover
all interaction types.

The accepted implementation is in
`ThirdParty/3Dmigoto/DirectX11/HackerContext.cpp/.h`:

- The controller X glyph is identified by its exact generic-text shader and
  measured atlas cell, independent of the preceding hand or pickup icon.
- This makes the same X route apply to all object types that Metro activates
  with X instead of maintaining a list per interaction type.
- The contextual icon route retains its narrower measured atlas-cell check.
- The matched quad is rebuilt on the established headset UI plane and shifted
  in authored HUD pixel space. Size and stereo depth remain unchanged.
- The accepted placement is below and right of screen center, matching the
  user's supplied good VR screenshot rather than placing the prompt directly in
  the middle of the view.
- Eye handling uses the existing UI twin path; no camera, render texture or
  extra surface was added.

The user confirmed the X glyph works across the tested interaction types. The
other hand and pickup-type icons can still vary because Metro uses multiple icon
families. Refining those icons is deferred; do not create per-item fixes unless
runtime evidence proves there is no shared classifier.

### Physical crouch with native gameplay state

The requested behavior was physical HMD crouching that enters Metro's real
crouch state for stealth and the reduced collision capsule. A visual-only body
or camera drop is insufficient.

Accepted behavior in `VRPose.cpp`:

- Physical height pulses the native right-controller B crouch action. Right B
  is Metro's crouch toggle; right-stick click remains melee.
- Standing height is learned from the tracked HMD and only adjusted upward
  while standing, so a slow crouch cannot drag the baseline downward.
- Engage threshold: 0.30 m below the standing baseline.
- Release threshold: 0.18 m below the standing baseline.
- Both transitions require 150 ms of stable posture.
- A native button pulse lasts six input polls and never merges with a held
  manual B press.
- Manual B takes ownership of native crouch and retains Metro's normal camera
  behavior.
- Physical crouch is suppressed during pause/menu and authored-camera yield.

The native state supplies stealth and collision, but Metro also lowers its own
camera. Adding real HMD movement on top caused a double vertical movement. The
accepted compensation:

- Reuses the already selected local character controller Y as the body
  reference.
- Learns standing native eye height relative to that controller.
- While physical crouch owns the native state, cancels only Metro's measured
  camera-height animation before adding real HMD translation.
- Keeps the correction through Metro's stand-up animation until the native eye
  height returns within 0.01 m.
- Preserves stairs, lifts and ordinary body-height changes because the reference
  is camera height relative to the controller, not a fixed world Y.
- Yields to authored cameras and publishes zero correction for manual crouch.

Measured in the accepted run:

- Standing native eye height: approximately 1.800 m.
- Crouched native eye height: approximately 1.260 m.
- Applied correction: approximately +0.540 m.

### Loading-transition crouch synchronization

Candidate v15 worked in ordinary levels but failed after a chapter transition.
Metro reset its native stance to standing while the DLL retained
`assumedGameCrouched=true`. The log proved the exact reversed sequence: physical
crouch produced `pulse=0`, then physically standing produced `pulse=6` and
crouched the game.

The accepted fix uses the same exact loading-panel boundary already used by the
scripted-camera reset:

- The render/culling thread increments an atomic reset generation and
  invalidates old camera/controller measurements.
- The input thread observes that generation and clears posture, assumed native
  crouch, dwell candidate, pending pulse, manual-edge bookkeeping and physical
  ownership.
- The HMD standing-height baseline is retained because loading does not change
  tracking space.
- If gameplay resumes while the player is still physically crouched, native
  crouch waits for a valid standing camera measurement instead of guessing the
  compensation.

The user confirmed physical crouch works in the prologue and other tested
levels after this change.

### Crouched projectile-origin alignment

After physical crouch and camera compensation worked, later-level shots landed
incorrectly only while crouched; standing restored accuracy. The prologue did
not show the failure.

The active player projectile-origin helper already added tracked HMD
translation to Metro's native projectile origin, but it did not include the new
native-crouch camera cancellation. Later-level redirected projectiles therefore
originated about 0.54 m below the rendered weapon/eye while physical crouch was
active.

The accepted v17/v18 implementation:

- Publishes the render path's already calculated crouch correction as one
  atomic scalar.
- Adds it only in the existing positively redirected player projectile-origin
  helper, including the Helsing-specific origin path.
- Performs one atomic read and one scalar addition in the shot hook.
- Does not change projectile direction, dispersion, collision, native stance,
  NPC-only behavior, controller aim or rendering.
- Publishes zero while standing, during manual crouch and during authored-camera
  yield.

The user confirmed v17 fixed crouched shot accuracy. v18 removed temporary
diagnostics without changing this behavior, and the user accepted v18.

### Watch and laser observations

The user initially reported a missing middle-game watch and a laser that moved
with or attached to the head during physical crouching. The user clarified that
the laser behavior had existed before physical-crouch work. Bounded watch/laser
route diagnostics were added to v16, but no watch or laser rendering behavior
was changed. In the v16 and v17 validation runs both worked correctly.

The temporary watch and laser diagnostics were removed from v18. Treat either
issue as intermittent and preserve v18 before any future investigation. Do not
attribute the successful run to an unmade watch/laser fix.

### Trolley firing report

The original post-Test-4 report was loss of firing after a scripted trolley
scene while weapon switching still worked. Repeated trigger presses produced no
animation or ammo change. The user later could not reproduce it, including
after subsequent scripted-scene fixes, so it remains pinned without a specific
code change. Do not create a speculative input reset without a reproducible run
and state evidence.

## DLL embedding and runtime dependencies

No new external runtime dependency is required by the accepted work.

Compiled into `d3d11.dll`:

- Native movement hook signatures/addresses and roomscale thresholds.
- Physical crouch thresholds, dwell, pulse length, state transition logic and
  camera/projectile correction.
- Loading-transition reset logic.
- Interaction prompt shader/atlas identities and accepted HUD targets.

The source audit found no new calibration, capture, marker or loose data file
read by these paths. Existing optional weapon/hand calibration overrides and
developer marker files predate this branch and remain governed by the prior
release handoffs. The embedded-calibration test still verifies the established
weapon, hand, watch and journal defaults. Nothing from the accepted Test 4 work
needs to be copied beside the DLL beyond the normal release payload.

## Performance and compatibility

The accepted work was designed for headset refresh-rate paths:

- Stable controller hooks, state and measurements are cached.
- No global object search, hierarchy scan, input-device enumeration, LINQ,
  allocation, string formatting or logging was added per frame.
- Roomscale reuses the existing tracked pose and the selected native character
  controller; it adds one collision-aware native controller submission only
  when physical displacement exceeds the freedom radius.
- Crouch camera/controller comparison is calculated once per game frame and
  reused across repeated camera-buffer writes.
- Projectile alignment reuses that cached scalar.
- Interaction prompt classification uses existing draw state and small vertex
  shadow data. It adds no physics query, camera, render target, GPU readback or
  visual surface.
- Temporary watch/laser diagnostics are absent from v18.

The native hooks refuse installation when the expected Steam executable bytes
do not match. The public installer still rejects the unverified Epic executable.
The implementation is graphics-vendor neutral and does not add NVIDIA- or
AMD-specific behavior. Runtime coverage was on the user's Quest 3 / SteamVR
setup; other headsets, runtimes, GPUs and CPUs still need community coverage.

The user wondered whether roomscale reduced framerate but explicitly was not
sure. No controlled same-location A/B established a performance regression.
Do not state that performance improved or regressed without an exact v18 versus
rollback comparison under matching conditions, including frame-time consistency
and allocation pressure.

## Verification completed

For the final v18 source/binary:

- `Release | x64` build succeeded with the legacy third-party linker
  warnings.
- All eight compiled C++ tests passed.
- Full self-contained public-source test suite passed.
- Embedded release calibrations passed: 11 weapon profiles, 82 viewmodel meshes,
  left hand, watch and journal.
- Monitor-independent resolution, OpenVR frame pacing/resolution, decal,
  store discovery and VR menu integration guards passed through
  `Tools/run_tests.ps1`.
- `Tools/verify_native_camera_play_build.ps1` passed.
- `Tools/verify_town_camera_ownership.ps1` passed.
- `Tools/verify_vr_menu_revamp.ps1` passed.
- `git diff --check` passed.
- The temporary `VRPose watch route:` and `VRPose laser route:` diagnostic
  strings are absent.
- Installed DLL and archived v18 candidate hashes match.
- User confirmed v18 looks good in the headset.

Static tests did not substitute for the headset checks. Rejected candidates are
documented in `docs/DEVELOPMENT_LOG.md` and their archive READMEs.

## Exact rollback chain and evidence

Accepted release cleanup v18:

- SHA-256:
  `787C4D0F0D2BE06F2CDB74572B8ED21F4DFEF91DF29F2B4841A5BD43E822151A`
- Archive: `Builds/physical-crouch-release-cleanup-v18-20260925`

Headset-accepted crouched-shot candidate v17:

- SHA-256:
  `FE6FB5A565EC63B5F7B86C4E7B0C9AA685C59BC44A861857CA44B6BC3386F1FF`
- Archive: `Builds/physical-crouch-projectile-origin-v17-20260925`

Transition-fixed diagnostic candidate v16:

- SHA-256:
  `EB6D641100035E999CA48FA9201697F57AE2ACC4F24041EF836BD1892FABED0B`
- Archive: `Builds/physical-crouch-load-reset-watch-laser-diag-v16-20260925`

Rejected camera-compensation v15:

- SHA-256:
  `28E52925383F64074BCEA94F6DDAC6E1B8FF3C73BD4FC149B0AB1D31D94FA1D4`
- Archive: `Builds/physical-crouch-camera-comp-v15-20260925`
- Rejected for loading-transition state desynchronization; its measured camera
  compensation itself was retained and later accepted.

Verified global-interaction-X v12 rollback:

- SHA-256:
  `40410BB5E4FFE01A36C807472BC44275044D1E4ACDA224F88915AEF4FD4482B1`
- Archive: `Builds/global-interaction-x-v12-20260925`

Public Test 4 baseline:

- Source commit: `8aae3115571ef5e4e044fa8115681255aee6760c`
- Shipped DLL SHA-256:
  `C76FD38D68366474027F5CD3E0CB49880A4035F476230BEE1A38B9D54EEF1790`

Runtime support report from the accepted investigation:

`H:\Games\Steam\steamapps\common\Metro 2033 Redux\vr_compatibility_log.txt`

`Builds/` is intentionally ignored by Git. Preserve these local archives when
moving or cleaning the workspace; their hashes and purpose are recorded here so
the exact binaries can be identified.

## Remaining work and cautions

- Other contextual hand/pickup icons are not globally stabilized. The X glyph
  is the accepted common interaction indicator.
- The trolley post-script firing issue is not reproducible and remains pinned.
- Watch and laser symptoms were intermittent; v18 is the known-good baseline.
- Stairs, ladders and broad collision geometry did not receive exhaustive
  roomscale coverage.
- No controlled performance A/B was completed for roomscale/crouch.
- Physical crouch thresholds are compiled defaults and have no menu adjustment.
  Do not expose tuning until multiple body heights and tracking origins show a
  real need.
- Native addresses/signatures target the verified Steam Metro 2033 Redux
  executable. Never broaden installation to another executable based only on
  storefront name.

For any regression, restore the exact v18 DLL first, reproduce from a clean
launch, preserve the affected log/video, and isolate one subsystem at a time.
Do not combine nearby camera, weapon, input and UI adjustments in one candidate.

## Suggested next-chat prompt

> Continue from `docs/HANDOFF_TEST4_FIXES_2026-09-26.md`. Treat installed DLL
> `787C4D0F...` as the headset-accepted baseline. Read the relevant source and
> development-log history before changing behavior. Preserve collision-aware
> roomscale, native physical crouch, loading reset, camera/projectile correction,
> scripted ownership, global interaction X, PR2 culling policy and safe scene
> folding. Diagnose new reports to a measured runtime boundary, archive exact
> candidates and roll back immediately after a failed hypothesis.

## Repository state at closeout

- `codex/test4-fixes` was fast-forward merged into local `main` on 2026-09-26.
- Implementation commit: `f7b3645`.
- Detailed handoff commit merged with the branch: `bcec9a8`.
- Local `main` contains both commits and the worktree was clean after the merge.
- `origin/main` remains at public Test 4 commit `8aae311`; no push or remote
  release action was performed.
- The installed game DLL still matches accepted v18 SHA-256
  `787C4D0F0D2BE06F2CDB74572B8ED21F4DFEF91DF29F2B4841A5BD43E822151A`.

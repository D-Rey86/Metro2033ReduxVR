# Roadmap

## Next version

- [x] Add bounded crash history and extra thread context for Beta 10.
  [Measurements and limits](docs/HANDOFF_BETA_10_2026-12-18.md#crash-recorder).
- [ ] Investigate the next checkpoint crash with matching event history and symbols.
  Check recorder cost on discrete AMD hardware when available.
- [ ] Carry forward desktop mirror fitting and the standard, low and ultrawide
  display comparison. Keep headset settings and SSAA fixed across restarts.

- [x] Give Metro's game window a one-time focus handoff at launch. Wait for the
  game window to appear, then request foreground focus if the launcher still
  has it. Verify that campaign firing works on Steam and GOG without clicking
  the game window, and that switching to another app during or after startup
  leaves focus with that app. Window focus is a plausible cause of the beta
  firing report and still needs confirmation.

- [x] Add Start and Stop for input captures in the VR Menu. Start from the
  menu, resume gameplay to reproduce the issue, then return to the menu and
  stop the capture. Show **Saved** only after successfully writing a capture
  with gameplay samples. Show **No gameplay captured** if a manual stop or
  timeout collects none. Verify that a normal capture includes trigger input
  and that stopping or timing out while paused never reports **Saved**. Keep
  the existing bounded capture history.

- [ ] Route the campaign's motion-controller fire input through the same
  virtual gamepad trigger as the Firing Range. Two players who reported
  campaign firing failures confirmed they could shoot in the range. Verify
  the change at a loaded prologue checkpoint, including OpenXR with VDXR.
  Check that holstering, menus, and weapon-specific trigger actions still
  behave correctly. The candidate fired at the loaded prologue checkpoint in
  all eight simulated Steam/GOG, SteamVR/OpenXR, and True Stereo/AER
  combinations. The physical VDXR run is pending.

- [x] Allow the support hand to grip a weapon while the weapon-hand Grip
  button is held during normal gameplay. This is the right Grip button in
  right-dominant mode. Verify that the support hand attaches and that the gun
  fires with both hands on it, while preserving existing Grip interactions.

- [ ] Investigate the reported black screen after the intro with the SteamVR
  option. Check whether the game reaches the title menu and submits both eyes
  after switching away from the intro image.

- [x] Add **Smooth Turn Sensitivity** under **Options → VR Menu → Controls**.
  Default to 50%, with a minimum of 10%. Keep snap
  turns governed by **Snap Angle**. Verify that the sensitivity adjustment
  behaves consistently in True Stereo and AER.

- [x] Resolve the left-handed jump and crouch conflict with default sticks.
  On Touch controllers, left-dominant controls map jump and crouch to physical
  X/Y while the left thumbstick still handles movement. Evaluate keeping these
  actions on physical A/B and account for the weapon-cycle binding on B.
  Verify that a player can keep moving with the left stick while jumping over
  a gap, and check both stick layouts and existing menu controls.

- [x] Add an opt-in turning stick up/down binding for jump and crouch under
  **Options → VR Menu → Controls**. Use the right stick with default sticks
  and the left stick with Swap Sticks. Verify movement and equipment commands.

- [x] Fix the backpack hold in left-handed mode. The right support hand and
  arm can cover the tablet while holding the backpack. Verify that the tablet
  is readable while mounted and that it can still be removed and read in hand
  as it can in the current beta.

- [x] Keep tutorial windows visible longer. Players reported that some
  tutorials disappeared before they could finish reading. Verify that the
  longer instructions can be read comfortably at a normal pace in VR.

## After the upcoming release

- [ ] Investigate accumulated camera offset during roomscale play. Check whether
  game movement can be counted as blocked headset movement. Explore limiting
  new lean to the part of physical movement that collision actually blocked.
  Verify walking, wall leaning, crouching, stairs, slopes, moving platforms
  and scripted scenes without forced recentering. The checkpoint reset covers
  reloads. The link to the Lost Tunnels jump remains unconfirmed.

## Highest priority

1. Profile the stereo render path on representative NVIDIA and AMD systems.
2. Design and validate a correct stereo optimization, ideally single-pass where the engine and shaders permit it, without reintroducing shader flicker or eye divergence.
3. Reproduce and fix headset/runtime-specific background flicker and menu double vision using captures from affected systems.
4. Validate additional storefront executable builds and make unsupported hashes fail clearly.

## Compatibility and polish

- establish an AMD test matrix and diagnostic workflow
- improve automatic compatibility reporting while keeping logs privacy-conscious
- verify resolution behavior across common headset aspect ratios
- investigate the localized sewer-water lower-view clipping
- investigate gun-range-only projectile/aim disagreement if it reproduces outside that area
- expand clean-install and uninstall tests

## Release readiness

- repeatable CI build and focused unit/static tests
- documented release packaging from a clean checkout
- signed or reproducibly hashed public binaries
- broader checkpoint regression pass
- a versioned first public test release after compatibility blockers are understood


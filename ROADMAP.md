# Roadmap

See the [Beta 13 handoff](docs/HANDOFF_BETA_13_2026-12-25.md) for the height controls, reload tests and rollback.

## Height and interaction

- [x] Add independent height and button-crouch adjustments for motion controls.
- [x] Correct the Tikhar reload target and check fixed controller paths across the arsenal.
- [ ] Check floor pickup comfort on a physical headset during seated and standing play.

## Earlier releases

See the [Beta 12 handoff](docs/HANDOFF_BETA_12_2026-12-23.md) for test results, performance comparisons and rollback instructions.

## Performance

- [x] Reduce repeated CPU reads of write-combined graphics buffers. A Radeon tester reported stable 96 FPS in the opening sequence on the private comparison build.
- [ ] Compare the integrated build against Beta 11 and the private AMD-FPS3 result on discrete Radeon hardware. Check AER lighting, sustained frame times and NVIDIA headroom in matched scenes.
- [ ] Finish [diagnostics coverage](#performance-diagnostics) on physical runtimes. Automatic hardware reporting and menu or gameplay capture are in the local build.
- [ ] Investigate severe low FPS reported on Virtual Desktop. Dustin recovered 90 FPS after switching access points. The other player's cause remains unknown.
- [ ] Measure stereo rendering costs on NVIDIA and AMD, including stalls while reading the previous frame's depth. Revisit shared work between eyes only if geometry stays consistent and neither eye flickers. Keep the rejected depth experiment out of builds.

## Display and compatibility

- [ ] Investigate the SteamVR black screen after the intro. Check whether the title menu loads and both eyes receive frames.
- [ ] Investigate background flicker and double vision in menus on affected headsets. Use the new Stereo alignment capture to compare both eyes.
- [ ] Finish checking Run in Background when switching apps or minimizing Metro. Dustin confirmed the borderless fix improved focus behavior. Check Steam and SteamVR coverage, mouse alignment and monitor scaling. Track low FPS while focused separately.
- [ ] Fix desktop mirror cropping. Fit one complete eye and the menus without stretching. Compare standard, very low and ultrawide desktop resolutions with headset settings, VR resolution scale and SSAA held constant. Check sharpness and menu size across headset aspect ratios.
- [ ] Investigate water clipping at the bottom of the view in the sewers.
- [ ] Check additional storefront builds and report actual compatibility problems clearly. A new version or unknown executable hash alone should never block a player.

## Scripted scenes

- [ ] Watch for other scripted scenes with frozen hands gripping an invisible gun at the bottom of the view. Beta 12 local simulator checks passed in both eyes for the armored car rescue and Tower knockdown sequence. Check any new reports against those captures, preserving the intended animations and normal hand tracking after the scene.

## Waiting for evidence

- [ ] Investigate the next checkpoint reload crash using Beta 10's crash history and matching symbols. Measure recorder overhead on a discrete AMD GPU when available.
- [ ] Follow up on the small Duplet center-pellet shift during rapid fire and occasional outer pellet redirected to center. Compare against the previous build before attributing either to the recoil trial. Revisit the older range aim report if it occurs in campaign play.

## Deferred until after release

- [ ] Investigate accumulated camera offset during roomscale play. Check whether
  game movement can be counted as blocked headset movement. Explore limiting
  new lean to the part of physical movement that collision actually blocked.
  Verify walking, wall leaning, crouching, stairs, slopes, moving platforms
  and scripted scenes without forced recentering. The checkpoint reset covers
  reloads. The link to the Lost Tunnels jump remains unconfirmed.

## Release tooling

- [ ] Document how to package a release from a clean source checkout.
- [ ] Make public binaries independently verifiable through signing or reproducible build hashes.

## Performance diagnostics

The local build adds CPU, memory, Windows and power settings to the normal
hardware report. Frame pacing records ten seconds from the title menu or
after resuming play. Send Logs includes the latest summary and frame data.
See the [test record](docs/PERFORMANCE_DIAGNOSTICS_2026-12-19.md).

- [ ] Check SteamVR compositor fields, physical VDXR and discrete AMD. Compare
  startup, allocations, median, p95, p99 and worst frames with capture off
  and on for both render modes on each storefront. Keep the same scene, SSAA,
  eye size and refresh rate. Investigate repeatable slowdowns before shipping.
- [ ] Check which headsets and connection types can be identified without
  a special capture. Keep unavailable fields explicit. A loaded DLL alone
  cannot establish that a layer or frame generation was active.
- [ ] Where reliable signals exist, include chapter names, actual render
  target sizes during live SSAA changes, and GPU work split by eye. Current
  timings separate CPU draw dispatch and a whole-frame GPU timestamp span.
  Keep polling asynchronous and avoid additional normal-play profiling.

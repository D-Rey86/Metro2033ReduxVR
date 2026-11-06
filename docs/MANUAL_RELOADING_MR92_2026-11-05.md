# Manual reload follow-up — November 5, MR92

## Scope and diagnosis

The new Downloads/VSV.mp4 shows the **Kalash 2012**, identifiable by its long top-mounted magazine. Its previous grasp fitted the underside, requiring the palm-up approach shown in the second half of the video. The new grasp reverses the magazine cross-section about the measured longitudinal axis and fits the top face to the actual hand geometry. All six outfit meshes participate in the fit. The final C++-posed surface clearance is 0.69646 mm; contact gaps are 0.699–4.095 mm. The old rejected mirrored-native-grasp trial was never installed.

The latest Lost Tunnels autosave reproduces the Bastard failure with an empty magazine and 61 reserve rounds. MR90 qualified the body and casings (mask 3), but rejected the all-zero cartridge-tip palette. The trace contains 202 rejected tip draws; the tip pass precedes the body. The previous zero-palette fallback required an already-qualified body in the same frame. An independently published, current-frame owned HUD transform now qualifies this Bastard-only case, including measured float roundoff through the existing ViewParentTolerance helper. Owner, lifetime, frame, shaders, native profile and instance checks remain. The ordinary same-frame path retains its original behavior and BeginFrame's family-specific tolerances.

The Tikhar already had a full tube-length palm-distance test, but fingers could touch it while the palm remained outside the 28 mm radius. It now also uses the existing, qualified rendered hand contact box against the complete tube bounds. This needs no new collision query, geometry walk, controller enumeration, GPU resource or release diagnostic. Fully opened tube pickup takes priority over the enclosing breech; the access requirements and pump path remain.

R3 now toggles the Revolver cylinder and Duplet action closed as well as open. Button closure uses the same measured native closing curves as the existing wrist flick. Held buttons do not repeat. Held ammo, transactions and physical mechanism ownership still block the button; blocked presses are consumed rather than deferred. Physical opening/closure and wrist flicks remain.

## Verification and limitations

- Both final Release variants build, with the test harness disabled.
- All 86 C++ suites passed for the final source. Break-action tests exercise open/close, held buttons, blocked edges and interruptions. Tikhar tests exercise front/middle/rear tube contact and misses.
- MR91 private VR reproduced and fixed empty Bastard R3 and physical grabbing on fresh loads of the user's copied Lost Tunnels save. The empty magazine could be moved freely before dropping.
- MR91 private VR toggled Revolver and Duplet open/closed twice each, with no repeat while held and unchanged ammunition.
- MR91 private VR acquired the fully rotated Tikhar tube using hand contact while the palm was approximately 46.6 mm outside the tube. Middle and one end passed. Other endpoint runs were interrupted or used an invalid inherited fixture; they are not acceptance evidence.
- MR91 Tower verified Kalash 2012 pouch pickup, seating, and R3 release, conserving 18 total rounds. The top-face hand placement was captured and inspected. Physical wrist comfort remains unverified.
- Direct-loading Tower bypasses the ordinary startup UI transition. The private fixture signaled the existing startup-exit flag once after validating the owned null runtime and loaded game, then unloaded that helper before reload checks. This is not a test of normal Steam startup.
- MR91 was withdrawn during final review: its existing zero-palette branch unnecessarily tightened parent validation. MR90 was immediately restored. MR92 keeps the original branch unchanged and retains only the new Bastard fallback. Do not reinstall MR91.

## Revolver display remains unresolved

No further Revolver palette/geometry change was made. On the user's copied Lost Tunnels save, MR90 loaded 3→6, 0→6 after six actual shots, and 4→6 after two shots. Both eyes had the expected live palette count. All six loaded transforms agreed to a maximum matrix-coefficient difference of approximately 6e-8 in the captured complete palettes, and eye-texture captures showed six cartridge bases. Some bases were much darker under the scene lighting, but this does **not** establish that lighting explains Dustin's report. Do not claim the recurring two-missing-round issue is fixed or disproven. A fresh physical-session failure capture or a live trace of that failure is still needed to distinguish it from the successful cases.

## Evidence and recovery

Task directory: `Builds/reload-second-followup-20261105`.
`baseline.json` protects the two installs, canonical launcher and 27 source-profile files. `mr90-source.json` and `mr90-source/` preserve the exact pre-task source. `mr90-install/` holds reversible installation backups. `before-mr92-source/` preserves the withdrawn MR91 changes.

Important fixture correction: a chapter `.player` file begins with `artm` and is not a complete `DEZP` checkpoint. Do not rename these files to create `gameload` fixtures. The inherited `vr_lab_pumptikhar` fixture has this problem; it can fall back into authored chapter sequences and invalidate later tests. The Lost Tunnels fixture used for the Bastard and Revolver is the user's full copied `2033_auto_save`, not the `.player` file. Original saves were never modified.

There are no publication, commit, SteamVR version, KAT configuration or OpenXR changes. Runtime captures/probes are confined to ignored local evidence and are not release diagnostics.

## Final installed state

MR92 is installed and enabled in Steam primary and isolated Legacy. The DLL and canonical launcher pin are `85ab25218b7a6d1dccdbf630179f810218e2e497123347ffb57631656f290189`. The MR90 rollback is preserved in `mr90-install/`, and `mr92-installed.json` records the installation.

The exact MR92 repeat gameplay check was **incomplete**. An initial launcher retry reused an IPC directory and failed its control server. A fresh channel launched the final DLL with the private null runtime, but the intro/menu fixture did not create a player after named loads. Frame counters advanced and native quit completed. No reload acceptance is claimed for that final session. Its snapshot is `mr92-final-startup-limit.json`. The only production difference from the runtime-tested MR91 source is the restoration of the original same-frame zero-palette return; the new Bastard fallback, grip, Tikhar contact and R3 toggle are unchanged. The final source passed both Release builds and all 86 suites.

All 31 protected settings/save entries match the baseline (27 source-profile files and four installed settings files). No manual reload asset was changed by this task. All owned games, control helpers, feeder and private SteamVR processes are closed. Physical wrist comfort and the recurring Revolver failure remain unverified. The remaining Revolver blocker is obtaining a failing live palette/eye capture: the available video report is insufficient to distinguish absent geometry from its lighting/material or view-dependent presentation, while the copied-save tests have consistently rendered six rounds. A future trace should capture the failure itself, not repeat the successful simulator case.

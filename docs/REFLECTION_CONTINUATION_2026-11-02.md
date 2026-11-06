# Reflection investigation continuation — November 2

Dustin resumed the investigation and renewed autonomous game/runtime permission.
He dates the issue's origin to another modder's PR merge months earlier. He has
not offered more physical headset testing. Do not require him to keep it awake.

Steam is restored to MR41, DLL SHA256
`2df4de088e3a4d30cebb0db1f791db565ed0f9ea4f8774103407e34e3cc0d402`.
The temporary sealed MR40 comparison is closed; restoration receipt is ignored
`Builds/reflection-resume-20261102/mr41-restored-after-control.json`.
Isolated Legacy remains MR39. Graphics profile is byte-identical original Medium1.
No new production code or speculative graphics fix was deployed in this continuation.

## Findings and limits

- Original [PR2](https://github.com/D-Rey86/Metro2033ReduxVR/pull/2) distinguishes
  corrected floor reflections from a remaining light-culling artifact near some
  lights. These are author reports, not identification of Dustin's current issue.
- Complete current Medium title-to-menu traces never used either exact pixel
  shader targeted by the old bloom/reflection correction. Original Medium shader
  bytecode captures contain no `m_screen` use. High2 also did not use those two
  shaders; Very High3 creation captured both. Those reference comparisons do not
  establish that Dustin changed his settings. Original Medium was restored.
- Private runtime now reports the recorded Galaxy asymmetric projection tangents
  and eye translations through OpenVR's documented driver-host APIs. Changes are
  restricted to an ignored diagnostic driver fork and private path registry.
  Recommended size3160x3360. Null distortion/streaming differs from real hardware;
  this is not full hardware parity. Direct full eye textures avoid the Null mirror's
  black right strip after projection updates.
- Replayed1286 connected HMD samples from the later MR40 physical recording,
  including its initial head height/rotation from native frame1. Both MR41 and
  exact MR40 completed the native title-to-menu sequence. Direct eye textures and
  mirror captures did not confidently match the November1 video artifact. That
  recorded pose trace is not from the original bad video. No performance conclusion
  follows from instrumented GPU readbacks.
- MR40 Alt-Tab recovery again retained both eye outputs while losing their twin
  map entries. This independently supports MR41's lifecycle repair. It does not
  prove that lifecycle bug caused translucent imagery. Reticle/equipment grabbing
  acceptance remains separate.
- A bounded matched-flare-shader suppression removed the floating orange orb and
  lamp glow, then restored them.198 draws were changed; positive control passed.
  The remaining scene did not confidently match the reported artifact. This
  identifies that orb's shader family, not the user's issue. No flare code changed.
- Existing flare fix's8-quad ceiling misses measured10–14-quad native batches.
  Earlier geometry tracing found coincident lamp layers and displaced ghost quads
  in a10-quad batch. The first-quad-is-lamp assumption and larger-batch semantics
  still require measurement before changing production handling.

## Additional measurements and capture preparation

The fresh MR41 trace measured the flare input declaration directly:
POSITION `R32G32B32_FLOAT` at0, COLOR `R8G8B8A8_UNORM` at12, TEXCOORD
`R32G32_FLOAT` at16, all slot0/stride24. Nine synthetic head orientations
were exercised through the title-to-menu transition. The sampled2–8-quad
batches include both retained coincident lamp layers and suppressed displaced
ghosts. Identical atlas UV regions occur in both roles, so a texture-region-only
filter would be unsafe. The larger-batch gap is still not tied to Dustin's video.
Evidence: `flare-layout-poses.json`, `flare-layout-summary.json`,
`flare-quad-analysis.json`, `flare-layout-poses-contact.jpg`.

Actual native flare draws in both RTV array slices retain DepthEnable1,
DepthFunc4 (`LessEqual`) and DepthBias-16384. Thus the earlier headset-accepted
flare depth rule remains active in this measured route. Do not replace it on
the assumption the PR removed it. Metadata: `stage-captures/private-metadata`.

RenderDoc launch compatibility was attempted, then abandoned. Project history
already records that limitation; these attempts should have been avoided.
An early script also tried to resolve the proxy before it loaded; later trials
used the module observer. A measured process-only loader passthrough removed
RenderDoc's repeated module-refcount assertion, but startup still exited after
its NVAPI interception. No unsupported-vendor override or production workaround
was installed. No valid live-with-mod RenderDoc frame was obtained.

A replacement external stage recorder is validated in the private game:

- One complete native frame,1349 draw calls,117 selected draw snapshots,
  58 successful DDS images including both final eye outputs,1404 shader constant
  buffer snapshots, no missing constants, no capture errors or budget truncation.
  The frame number is identical at start/end. This captured a clean reference;
  it is not a reproduction of the reported ghost.
- Image capture took6610ms. That pause is diagnostic overhead, not an FPS
  benchmark or an explanation for the earlier slowdown. Subsequent Present
  timing samples are separate from the captured frame.
- The initial tool version exceeded its image budget. An attempted redundant-eye
  reduction used the resource's GetDesc slot on a view, which produced caught
  access errors in the observer. The Windows SDK confirms view GetDesc slot8;
  that was corrected before the successful capture. Failed attempts are retained
  as `private-menu`/`private-menu-v2`; use `private-menu-v3` for image proof.
- The finalized tool also records depth/raster state and limited pre-capture
  Present timestamps. A metadata-only F10 test captured exactly one frame,
  1342 draws/117 snapshots, with no errors/truncation, then disarmed. UI target
  remained the owned Metro window. F10 is read only while that PID is foreground;
  no key is injected by the recorder. It never launches/closes Metro or SteamVR.
- These are selected small-primitive/flare pass snapshots and final outputs,
  not a complete replay of every draw. Wrapper hash labels may be stale for
  queued batch flushes; retain actual shader pointers and constants as well.
- Earlier eye reads from the first Bloom hook are intermediate/previous-frame
  resources. Their frame-age check does not establish completed final colour.
  Do not identify unusual bands in those reads as Dustin's artifact. The new
  final-eye capture runs immediately before the next Present, after scene/UI.

The runnable helper is ignored
`Builds/reflection-resume-20261102/capture-one-frame.py`; it requires the exact
Steam Legacy executable/MR41 DLL and validated script hash, checks disk space,
and attaches to an already-running game. It automatically detaches after one
F10 capture. It does not include pose overrides, driver changes, or loader
experiments. Its CLI syntax/import compilation pass; its shared capture and
hotkey core have the private runtime proof above. The physical attachment wrapper
has not been run against Dustin's headset session and is NOT armed now.

Only when Dustin explicitly offers his next ordinary Steam VR session:

1. Give the supervised-launch heads-up and wait for readiness if a launch is
   needed. Preserve existing game/runtime sessions. Confirm the exact installed
   MR41 and no conflicting observer. Do not reinstall or reset anything.
2. Attach the helper in the background with the current Metro PID and a unique
   `physical-...` label. Tell Dustin to hold F10 briefly when the artifact is
   visible, with the game focused. Explain the approximately seven-second capture
   pause beforehand. No Alt-Tab or headset removal is needed to trigger it.
3. Preserve the session after collection; inspect the captured affected pixels
   before selecting any fix. Do not ask for repeated worn-headset comparisons.

The current blocker is an affected-frame capture from the real session. Saved
video establishes the symptom but lacks the GPU resources/draw state; the
authorized simulator/control runs have not confidently reproduced it. No ghost
fix or original physical FPS cause has been established. Earlier descriptions
of the video as copied lettering/scene imagery were agent interpretations;
Dustin described a translucent image/reflection and did not identify lettering.

## Evidence and final preservation

All new evidence is ignored under `Builds/reflection-resume-20261102` (N6).
See `all-flare-discriminator.json`, `mr40-flare-discriminator-contact.jpg`,
`pose-replay-captures.json`, `mr40-pose-replay-captures.json`,
`recorded-display-check.txt`, `light-fov-comparison.json`, shader bytecode folders,
and `mr40-after-focus-recovery.json`.

All owned games are closed, including MR40 control61200 and MR41 trace3592.
All scripts were unloaded, including the F10 recorder; all observers and virtual
controller helpers are closed. Private runtime46264/48560/29936 is closed.
KAT overlay20876 (UTC creation ticks639291554879413073) was resumed exactly once:
N6 `overlay-restored.json`, successful native status0. Do not resume it again.
No subsequent ordinary runtime or user session may be closed from these notes.

All63 files in N6 `before.json` match their baselines after teardown and overlay
restoration. Steam is MR41, isolated Legacy MR39. Medium1, saves, menu settings,
calibration, normal runtime registry/configuration are preserved. No temporary
MR40 install, diagnostic flag, observer or input helper remains active. Final
receipt: N6 `final-preservation.json`. No new C++ change/build/fix was deployed
during this continuation. The earlier MR41 lifecycle fix remains installed.


## User-authorized one-shot capture armed

Dustin asked to arm the recorder. Metro/SteamVR were closed at this point.
A background watcher (PID39620) now waits up to30 minutes for Dustin to launch
ordinary Steam Metro. It validates the exact executable/MR41/script hashes and
free disk space; waits for required renderer libraries, a valid tracked HMD pose,
and both high-resolution eye outputs; then attaches the external recorder once.
No game/runtime/settings/build changes or simulator/pose overrides are involved.

Watch state is `physical-*-watcher.json` and `physical-watch-launch.out` under N6.
The child writes `stage-captures/physical-.../armed.json` only after F10 is armed.
It waits15 minutes, captures once on foreground F10, then automatically detaches.
No game or runtime is closed by the helper. Preserve Dustin's session and await
feedback. Successful capture requires both final eyes, equal frame numbers,
no capture errors and no budget truncation. Failure evidence is preserved;
there is no automatic second attachment or request for another run.

The watcher process enumeration and missing-process guard were checked without
opening an app; both Python helpers compile. The native capture/F10 core retains
its already-validated hash. The newest active watcher overrides earlier closeout
wording that no recorder is armed. KAT was already restored and stays untouched.

## Physical session with title obscuring the menu

Dustin saw the Metro title remain in view through the intro and main menu.
Menu selection still worked. He force-closed Metro. Treat this symptom
separately from the earlier intermittent translucent imagery until a link is
measured. Steam loaded the expected MR41. Recorder attachment began at
19:06:16 local, armed at 19:06:17 and ended when Metro disconnected at
19:06:59. Only context-ready was recorded. There is no capture-start event,
saved frame or manifest. The final status query failed after the target
disconnected. The watcher exited and cannot attach on the next launch.

N6 stage-captures/physical-20261103-010310 contains the compatibility log
and the matching SteamVR log intervals. The game left cinema mode at frame
715, displayed its 2D UI overlay from frame 723 and recognized the menu at
frame 1105. SteamVR destroyed Metro's UI and video overlay handles at
disconnect. Handle lifetime does not establish visibility or texture contents.
The recorder targets scene textures and selected draw outputs. Its final-eye
images alone cannot show what SteamVR later composites on top of the scene.
There is no demonstrated cause or fix for the stuck title. No new deployment,
settings change or second recorder was made in response.

## Stuck rectangular title investigation

Dustin identified the obstruction as a full rectangular picture. Two owned
MR41 runs used the private tracked runtime, including one launched by Steam
with its ordinary app ID and profile. The direct run used a profile copy.
Both used the recorded projection and the unchanged Steam DLL. Evidence is
in ignored `Builds/title-transition-20261102`.

The external observer read the video and UI overlay visibility and pixels
through OpenVR. Video was visible during the publisher sequence and hidden
during the 3D intro and main menu. The UI texture contained the title logo,
prompt and initial fade, then cleared them. In the direct run, 3,677,962 of
3,686,400 main-menu UI pixels had zero alpha. A reset at frame 5128 executed
MR41's actual repair. Both recreated output mappings were correct. Captured
left and right menu mirrors showed the desk. The Steam launch also showed
the desk in both mirrors, with the UI overlay containing the quit hint.
Reading the hidden video overlay in the Steam run returned an entirely
black-looking image. These controls do not reproduce the stuck headset view.

The private and physical runs left cinema at frame 715 and enabled UI at
722. Previous physical MR40 also took those transitions. The November 2
Steam launch applied controller input at frame 1029. Its native menu entry
was frame 1396 versus 1105 in the failed physical run.

Steam changed the **runtime** at 16:34 local before the report. Valve's client
log identifies the previous physical MR40 session as SteamVR 2.18.4 and the
failed session as 2.19.1. The recorded 2560x1440 shared texture descriptions
changed from one to eleven mip levels. Valve describes general third-party
overlay filtering changes in the 2.19.1 announcement. This is evidence of a
second changed variable, not proof it caused the blockage. Steam's local
appinfo identifies public build 25998080 as the exact previously installed
build, beta 26389675 as the update. The branch named previous is a different,
older build. The Null simulator does not exercise GalaxyXRNative's direct-mode
stream. The failed run has no headset/compositor frame that identifies the
owner of the rectangular image.

Both games, observers, virtual controllers and the private runtime were closed.
All 63 protected files matched the fresh post-report baseline at closeout.
No new Metro DLL or global setting was installed in these tests.

Dustin subsequently approved a temporary SteamVR branch change for
troubleshooting only. At 19:27 Steam completed installation of the default
public build 25998080. All nine depot manifests match the prior installation.
Metro remains exact MR41, the 63 protected baseline files match, and no
recorder is armed. Physical result pending. Restore beta through Steam after
his trial with Metro and SteamVR closed. Receipt and original beta manifest
are under `Builds/title-transition-20261102`.

Dustin subsequently confirmed the stuck rectangular title cleared on the
stable runtime and reported changing the branch back himself. The restoration
instruction above is complete. The comparison did not identify which layer
produced the rectangle. His requested direction is to keep OpenVR/SteamVR
and reduce version-sensitive dependencies in the mod's presentation.

Dustin clarified he is keeping the earlier SteamVR version for now. He no
longer sees the separate translucent image either. Its disappearance has
been intermittent, so its cause remains open. The proposal to draw startup
video and title/menu UI into the mod's own eye images is parked. Manual
reloading takes priority. There is no runtime switch or capture pending.

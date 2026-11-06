> Latest November2 continuation: see [current investigation record](REFLECTION_CONTINUATION_2026-11-02.md).
> All owned fixtures are closed, KAT suspension restored, all63 protected hashes
> match, Steam MR41/Medium1 preserved. Ghost cause remains unresolved. A bounded
> one-frame stage capture is prepared, unarmed, for the next explicitly offered
> ordinary headset session. Historical active/PID notes below are superseded.

# Image investigation — November 2, 2026 — in progress

RESUMED by Dustin, who renewed permission for necessary autonomous work.
No awake-headset/repeated-physical-test requirement. Current private diagnosis
uses Builds/reflection-resume-20261102; old pause notes below are historical.
No new rendering fix has been established. Preserve the installed MR41 baseline.

PAUSED at Dustin's explicit request. Do not resume until he says to.
Read docs/REFLECTION_INVESTIGATION_PAUSED_2026-11-02.md before older notes.
All owned games/runtime/observers are closed. Steam MR41 is unchanged/enabled;
all63 protected hashes match. No new fix/build/settings change. The prior KAT
suspension is restored. No awake-headset or repeated physical-test prerequisite.
The actual Steam quality was1; stale cache3 was not active. The extended trace
did NOT complete the menu transition; the pending texture capture had no draws.
Ghost imagery remains unresolved. This supersedes active-fixture notes below.

## Latest continuation � owned sessions closed; hardware connection blocked

MR41 remains installed/enabled in Steam. Its one-eye pause-menu reset repair is
runtime-verified as described in `STEREO_UI_RESET_MR41_2026-11-02.md`. Ghost
imagery and the original physical FPS regression are NOT fixed or accepted.

All owned Metro/private-runtime/controller/observer processes are now closed.
The later bright-scene game57620/observer55008 and the ordinary Steam test40484
also ended. The private runtime PIDs below are historical; enumerate fresh.
KAT overlay20876 was resumed successfully after verifying its original UTC
creation ticks639291554879413073. Receipt: ignored
`Builds/image-diagnosis-20261102/overlay-restored.json`. DO NOT resume it again.
No KAT configuration was changed. All34 protected profile/runtime/launcher
hashes match (`MR41-final-preservation.json`). SteamVR changed two desktop
window-position entries during tests; their task-written versions were retained
and the original settings restored. Saves/calibration/game config match.

Actual Steam `-applaunch 286690` was attempted after private teardown. The mod's
compatibility report records `initialization=failed error=108 description=Hmd
Not Found (108)`; normal vrserver independently reports HmdNotFound. Thus no
Galaxy driver rendering comparison was possible. This is a concrete hardware
connection blocker, not evidence against Dustin's image report. Further native
hardware comparison requires the headset connected/available to SteamVR; do not
request another worn-headset reproduction loop. The failed game and its owned
monitor were closed; no active user trial was touched.

### Remaining image evidence

- Bright title/intro uses54-index (9-quad) lamp-flare batches; gameplay used60
  indices (10quads). Existing `LampFlareBegin` caps at8. CPU shadows/index reads
  verify the native quad pattern; the10-quad batch contains2 coincident lamp
  layers and8 displaced camera-facing ghosts. This is a measured coverage gap,
  not an established explanation for the copied scene detail in Dustin's video.
- A bounded diagnostic control reduced ONLY that matched60-index draw to its
  first12 indices, retaining the2 measured lamp layers.70 draws were affected;
  dark-scene mirror comparison showed no clear visible change. The control was
  disabled/unloaded. NO flare code change was deployed. Evidence:
  `flare-geometry-gameplay.json`, `flare-geometry-analysis.json`,
  `flare-positive-control-pair.jpg`.
- Read-only shader census in title/gameplay/main menu did not encounter the two
  PS hashes handled by the existing bloom-reflection correction. Current active
  combine variants declare m_screen unused. Do not substitute hashes or alter
  that correction without identifying the actual affected draw.
- Bounded final-composite texture saves from native D3DX11 captured existing
  inputs (no new camera). `post-dump-result.json`, `post-slot-*.dds`,
  `post-contact.jpg` show sharp scene, bloom/DOF branches and lens-dirt texture.
  They do not show the displaced copy from the old video. Diagnostic readbacks
  invalidate performance comparisons during those windows.
- MR41 menu snapshots with recorded Galaxy XR projection tangents and matching
  recommended3160x3360 did not reproduce the ghost. Exact projection readback:
  `mr41-measured-projection.json`; visual `menu-measured-pair.jpg`. This does NOT
  emulate the headset driver/compositor/stream or prove physical parity.
- Saved MR40 headset eye images were inspected again (`headset-mr40-contact*.jpg`)
  without finding a clear instance of the older video's displaced scene. User
  later reported the defect on an uninstrumented run; that report stands.

No further useful driver-path measurement can be made while native VR_Init
fails before obtaining an HMD. Do not label the image defect solved or ask the
user to repeat the already-exhausted physical test protocol. Once a connection
is available, compare the actual Steam launch and loaded driver, with bounded
captures of the affected pass, without adding production diagnostics.

## Latest continuation — native restore authorized, MR41 active

Dustin explicitly approved native Windows calls to restore/focus the test
window. That blocker is resolved; do not ask again. Restoring PID44772 triggered
ResetVRDeviceState(false). Its main-menu overlay looked correct, but the loaded
game's pause menu was present in the left eye ONLY. Root cause and controlled
repair are documented in `STEREO_UI_RESET_MR41_2026-11-02.md`.

Steam now contains MR41 `2df4de088e3a4d30cebb0db1f791db565ed0f9ea4f8774103407e34e3cc0d402`,
installed with a verified MR40 backup. Enabled/disabled Release and all69 suites
pass. Compiled MR41's actual reset/recreation and both-eye pause-menu recovery
are verified. Ghost imagery is still open. Isolated Legacy is MR39. Historical
statements below saying Steam remains MR40 are superseded.

Old owned PID44772 was closed after its observers were unloaded. Current owned
game PID24480 is the same Steam executable under the SAME private runtime,
using the backed-up ordinary profile. It entered Chapter4/War from the user's
current save. The rendering reset test is complete; do not claim all native
equipment/manual-reload actions are qualified after recovery.

Current read-only observer host PID54952, IPC
`Builds/manual-reload-prototype-20261027/control-mr41-image-20261102`.
Scripts: `audit` (`mr41-resource-audit-20261102.js`) and `screen`
(`mr41-screen-state-20261102.js`). Audit logs only reset/recreation events.
The screen script's broad symbol filter also reads bytes of the IsGameplay
function; IGNORE that spurious field. Use only the exact sGameplayModeActive
and sPauseMenuExpected data fields. No native state writes in these observers.
Controller helper PID56504 uses `control.pose`; a zero legacy trigger result
in a background read left equipment-menu activation unqualified. It may expire
after600s; inspect liveness and binding evidence before interpreting inputs.

Private runtime PIDs and KAT suspension below remain owned. KAT MUST be resumed
after final teardown. No diagnostic marker is enabled in the installed build.
Normal profile restore/hash audit remains required when all owned games close.
The user is not being asked for further headset testing.

Dustin authorizes autonomous image/one-eye UI investigation, including needed
game/runtime use. He confirmed the charging handle works after removing the
magazine, firing the chambered round, then inserting a replacement. No more
physical headset repetitions are requested. FPS regression and image issues
remain unresolved; he places the original slowdown around MR39 installation.

## Installations and protected state

Steam stays exact MR40 DLL `36bdc2c90e53d0b7c1e78137036ba46a0b7824e48824906c77e73ad417acf705`.
No rendering code/build changes, profiler markers, or production fixes installed.
Isolated Legacy was temporarily given exact MR40 for diagnosis, then restored
to its pre-experiment MR39 DLL/PDB. Steam and isolated hashes were verified.
Evidence: ignored `Builds/image-diagnosis-20261102`. Fresh ordinary profile /
runtime / launcher backups and hashes: `steam-profile-before.json` and
`steam-profile-before/`. Do not overwrite subsequent user changes blindly.

## Observations and unproven leads

- Read the local Playbook entry points and focused failure-atlas rows concerning
  one-eye render-target redirection and lifecycle. No shader/pose fix inferred.
- Source `ResetForNewSwapChain` clears twin maps; ResizeBuffers itself does not
  call it. This suggested a lifecycle investigation, but no causal trace yet.
- Three isolated Frida/profile launches against the ordinary runtime exited
  during startup, including the no-extra-observer control. No isolation-failure
  event, Windows crash report, or intercepted ExitProcess call established why.
  These runs did not reach the menu and do not qualify the visual defects.
- Ordinary Steam MR40 PID50596 stayed alive. External native frame reads advanced
  2538 ->2547 ->2557 over two seconds. Passive timing (no GPU timestamps/readbacks)
  showed ~9-10 real frames/s, tiny native SubmitFrameToCompositor cost, and actual
  Present calls around 89 ms median. TEST presents returned S_OK in <=1 ms.
  The headset reported activity=3, which OpenVR defines as STANDBY, despite valid
  tracking. Therefore this is NOT established as Dustin's worn-headset regression.
  Do not present it as an explanation of the original 10 FPS report. Logs and
  timing data retained (`live-lowfps.jsonl`, `live-flags.jsonl`, standby logs).
- MR40 recorded eye contact sheet inspected: the previous physical run includes
  startups and menu. No claim those frames contain the later uninstrumented ghost.
  The older video frame `startup-diagnosis-20261101/user-11.jpg` contains bright
  sign imagery across the floor. Existing bloom-reflection correction is a lead;
  whether this specific affected draw reaches it remains unverified.

## Active autonomous fixture — CHECK LIVE IDENTITIES BEFORE ACTING

Normal SteamVR was stopped for the controlled simulator experiment. No runtime
settings or normal openvrpaths registry were changed. Owned private runtime uses
`Builds/image-diagnosis-20261102/runtime/openvrpaths.vrpath`, recommended per eye
3160x3360, Null driver and existing virtual Touch controllers.

- Owned game PID44772 is the ordinary Steam executable, started directly under
  the private registry (not through Steam's launcher). It uses the ordinary
  profile backed up above; it reached main menu through virtual controller input.
- Owned private vrserver PID16464, vrcompositor9888, vrmonitor59772, startup49012.
- The exact original KAT overlay PID20876, UTC creation ticks639291554879413073,
  was suspended to prevent runtime relaunch. Receipt `paused-overlay.json`.
  MUST resume this exact process after private runtime teardown; do not leave
  it suspended after task completion. Normal-runtime startup may follow resuming.
- One bounded read-only lifecycle observer is attached through owned Python
  PID55564. IPC root `Builds/manual-reload-prototype-20261027/control-steam-image-20261102`.
  Script `image-lifecycle-20261102.js`, log `image-steam-lifecycle-20261102.jsonl`.
  It monitors ResetVRDeviceState / ResizeBuffers / ClearState; status reads native
  frame/twin metadata. No rendering mutation. Earlier isolated observers ended
  with their games; old passive timing scripts completed and detached.
- Virtual-controller helper ran from `control.pose`, PID40004; its 600s lifetime
  may already have elapsed. Recheck before using. Buttons returned neutral.

Verified menu mirror `menu-before-left.bmp` and preview show the menu desk scene.
Desktop focus loss minimized the game. Native frame is frozen at7715. Observer
reported no reset/resize/clear event and view generation stayed50 in the initial
loss. This does not yet qualify recovery or reproduce one-eye UI.

## Current tool blocker / pending narrow permission

The computer-use tool can minimize Metro but its exposed API fails restoring
the minimized window. Errors demand `activate_window`, which is not exposed in
its documented API. Tried documented Raise action and task-switch keys through
that tool; game still reports minimized. Do not repeat unchanged failing calls.
The tool's instructions restrict UI to cua_repl unless the user specifically
authorizes another method. A question is pending asking permission for native
Windows calls solely to restore/focus this test window. Do NOT assume approval
from elapsed time. If approved, restore only the verified owned PID44772 window;
then capture both eyes / observer state after recovery and continue diagnosis.
The user does not need to wear the headset or perform another reproduction.

No visual/runtime repair is implemented or accepted. Preserve the current owned
fixture if awaiting permission. On final teardown, detach observers, neutralize
helpers, close owned game/private runtime, archive logs, restore only owned
profile changes as appropriate, verify hashes, and restore the KAT suspension.
Do not change the installed Steam MR40 build or publish anything.

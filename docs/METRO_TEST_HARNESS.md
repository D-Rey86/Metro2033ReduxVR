# Metro development test harness

## Final live result — 2026-09-27 (supersedes intermediate status below)

Launch5, PID9392, candidate886C: heartbeat recorded owner_changes=1 and a fresh
safe/known gameplay session. This is LIVE evidence of terminated-owner recovery,
not just the offline integration test. `charger-cycle-launch5-1.json` passed native
draw, five-second hold, holster, five-second hold after that recovery. Together
with launch3, three complete native cycles passed without a physical headset.

An additional explicit draw and holster both passed. `launch5-charger-left.bmp`
and `launch5-charger-right.bmp` contain the scene and native charger/gauge at the
bottom edge. They prove both eye readbacks, not satisfactory framing, body-item
placement, gauge functionality, pumping, matched-frame stereo, or headset comfort.
Fixture poses are stationary; motion replay and broader menu automation remain
future work. Pause detection limitation below still applies: inspect the image
and retain game focus; never blindly retry a timed-out native request.

Artifacts are under Builds/metro-test-harness-20260927. Development-only harness
changes do not modify accepted charger/watch/laser/calibration code paths.

Final cleanup: Metro/private SteamVR exited through SteamVR confirmation. Restored
accepted CBB7F392D40D63C51866E2A0B7B677666EFB0475D11F1D0612A0046095685648
game DLL; activation marker archived as enable_metro_test_harness.retired-launch5.txt
(recoverable, not deleted). Normal release output rebuilt with MetroTestHarness=false
and verified to exclude metro-harness-v1. Normal runtime registry/settings and mod
calibration hashes still match recorded originals. Every backed-up save/profile file
matched its live counterpart after exit; no save restoration needed.

## Simulator lifecycle follow-up — 2026-09-27

Control run launch4 (B9B prior harness, PID34340) reproduced stale ownership with
Metro focused continuously: owner2024 absent from111 live threads; status remained
at startup safe=false/unknown while compositor capture showed active gameplay.
Receipt hooks-launch4-gameplay.json. This separates lifecycle failure from focus
loss; do not revert the fix merely because launch3 happened to retain its owner.
Candidate v2 adds owner_thread/owner_changes to the existing4Hz status record for
direct recovery evidence; all17 suites pass. SHA886C8B35BDB72256CB122690542552EFB420CC23B84DB48B2204025554B127EF.

Simulator driver v16 uses raw hands(-/+0.2,-0.35,-0.4) relative to measured HMD0,0,0.
These are explicitly chosen stationary test poses, not approximated mod transforms.
LIVE standalone legacy tests pass with these poses; gameplay image now shows hands
and watch in view. Profile steamvr-null-controllers-v4 preserves private room setup,
uses v16 driver SHA D94B5198FBA2F95A6D315DB9B9112C4E0261E499E330B78A6C780749CDE8061F,
and disables standby pause/dashboard/other drivers. Normal settings unchanged.

LIVE milestone: launch3 completed two consecutive native draw/hold5s/holster/hold5s
cycles, receipts charger-cycle-launch3-3.json and -4.json. Session315357484 remained
stable, so this run proves working native cycles but NOT live owner rebind. Rebind
is covered by kernel-thread integration tests only. No physical headset was used.

Important readiness limitation: `safe=true` does not detect every engine pause.
Switching focus to VR View during gameplay caused Metro's pause menu. The first
draw request timed out there and its native effect appeared after Resume; likewise
the explicit holster timed out while paused and completed after Resume. Cancellation
cannot undo an action already handed to the engine. Neither timeout was retried
blindly. Do not run commands solely on the safe flag or equate timeout with no effect.
Inspect the actual game image, resume if needed, then retain Metro focus throughout.
The two passing cycles used this verified workflow. New pause detection still needs
measured engine evidence before any guard change; do not guess a pause byte.

Client v15 adds `capture left|right NEW.bmp`: one-shot OpenVR compositor mirror
readback, runtime-selected DXGI adapter, no injected game render hook or focus change.
First right-eye acquisition in v14 was black; requiring a completed compositor frame
after mirror acquisition populated it (frame34312->34315 in live test). Both eye
images now captured. This is not matched-frame stereo/performance acceptance.
Raw fixture controllers remain above the HMD: images show a fist at the top edge;
do NOT call this a charger placement/rendering regression. Fix the simulator pose
fixture, not the accepted mod transforms, before visual/gesture analysis.

LIVE: launch2 reached the Dead City gameplay scene using bounded right-A pulses,
without the Galaxy XR. Desktop mirror is a ceiling crop; inspect the full SteamVR
VR View for menus. Private `power.pauseCompositorOnStandby=false` restored the
otherwise-black full VR view; preparation now includes this proven setting.
Normal runtime settings and mod calibration hashes remained unchanged.

Client v12 diagnosed an idle left controller: connected, exact serial, but active
role0 after vrserver logged entering standby. Client v13 locates unique connected
MetroSim serials plus matching role hints instead of requiring active hand-role
selection. Exact null-HMD gate remains. LIVE status and right-A pulse passed,
including automatic neutral release; no physical-controller fallback is allowed.

Read-only hooks-launch2.json: server owner25944 had exited (absent from live thread
inventory), while heartbeat remained pinned to it. Development server now retains
a real thread handle and rebinds only after kernel-confirmed termination, on the
same existing native input dispatch callback. It rotates the session and discards
pending work; a live owner cannot be preempted by elapsed time or another caller.
All17 C++ suites and5 Python client tests pass, including terminated-owner recovery
and old-session refusal. Watch-reference and camera binary gates pass. Normal
release build excludes the harness marker entirely. These are OFFLINE results.

Candidate6532B7D8A6C7AF6DFF2257E65C7F63755E5542F4A281BEF301A0BC7790B386E9
archived as d3d11.harness-owner-lifecycle.dll; prior B9B source/DLL preserved in
pre-owner-lifecycle-fix. Installed only after Metro/runtime exited. Launch3 PID35864
is the live recovery test in progress. Do not yet claim live charger-cycle PASS.

## Live simulator progress — 2026-09-27 (supersedes preparation-only notes below)

User authorized exclusive PC/runtime use. Normal Metro/SteamVR was closed via
SteamVR's exit confirmation, not by changing global settings. A private null-HMD
runtime passed live model/serial/connected/pose validation. Valve OpenVR SDK
source is at C:/Projects/Tools/openvr-metro-simulator, commit
0924064316de3effbcd1acf1e309182a2deb1c05. Shipping OpenVR SDK/DLL was not downgraded.

Tools/metro_sim_driver is a separate development-only SteamVR controller driver.
It supplies two deterministic poses and legacy A/menu/grip/pad/trigger inputs.
Commands use DriverDebugRequest, session and monotonic sequence checks, finite
axis bounds and a maximum1000ms input lease. Neutral is automatic on expiry.
RunFrame has no file IO, allocation, formatted logging, or blocking lock; updates
are capped at100Hz. This is not a release mod dependency or a physical gesture test.

LIVE standalone PASS: both legacy controller button masks, axis0 x/y, trigger,
and automatic neutral expiration observed through the shipping OpenVR client.
Receipt: Builds/metro-test-harness-20260927/controller-live-pass.txt.
Driver build used: sim-controller-v4 (CC34B840C77E22994E1453B88C93883FD2963ABB6A407D53DA1A634C8EABA6C8).
Client build v10 adds bounded individual pulses and refuses standalone selftests
while Metro runs. Driver source did not change across v3–v10 client investigations.

Two setup discriminators mattered:
- Enabling multiple drivers also loads runtime-tree drivers, not just external
  registrations. First attempt loaded KAT/lighthouse/etc; stopped it. Preparation
  now disables every other installed driver's section in the PRIVATE settings.
  Live log confirms only null and metro_sim load. Normal drivers untouched.
- Legacy states were unavailable while the SteamVR dashboard was visible:
  IsInputAvailable=0, IsDashboardVisible=1, ShouldApplicationPause=1. Event pumping,
  binding grace, scene registration and frame submission did not fix it. Same
  unchanged driver passed immediately with private dashboard disabled. No mapping
  guess or game-code change was made to solve this.

Current private profile: Builds/metro-test-harness-20260927/steamvr-null-controllers-v3.
SteamVR Room Setup standing-only completed there; live calibration state1 (OK),
previously201. Synthetic entered head height170cm; saved standing translation is
1.7299999m (SteamVR's generated configuration). Null raw HMD position measured0,0,0.
Existing controller raw y=1.2 is an input-test fixture, NOT an accepted hand placement;
define/verify head-relative poses before using this for visual or gesture tests.
Normal chaperone and headset calibration were not edited.

Tools/start_metro_harness.ps1 -SimulationProfile launches Metro directly with
child-only SteamAppId286690 and VR_PATHREG_OVERRIDE, verifies running driver module,
and preserves the existing Steam launch route otherwise. LIVE launch1 PID18784
connected to private SteamVR and created a harness heartbeat (armed, unsafe/unknown
at startup). Heartbeat later became stale; startup/menu transition still unproven.
No charger request issued. Log archived as startup-simulated-18784.log. Launch2
PID55752 after room calibration is under investigation; do not treat process creation
or controller selftest as gameplay acceptance.

Backups: pre-null-start (normal registry/settings), pre-simulated-game (saves and
vr_menu_settings.txt), pre-room-calibration (private settings before room setup).
Installed mod stays B9B...; accepted mod backup stays CBB7... as documented below.
Normal registry SHA45C92A1787DC6FF3797AF63E2C668A40F85EA4366C42F9FC0506C3003854F46A
and normal settings SHA470D0F72ED75DD822AE0C3D43B7E2FC7770256E2F94997534E04776A65098D2C
remain unchanged. Mod calibration SHA82979B5D82F9E41A2C854B568BEA980D53678B5CD83B10B49CFAE18497FE97A5
matched its pre-simulator backup after launch1. Keep testing synthetic and headset
visual/comfort evidence separate, per the Playbook slow-loop workflow.

## Headset-free route investigation — 2026-09-27

User headset is Samsung Galaxy XR, not Quest. Do not request repeated wake-ups
or use MQDH/Quest proximity instructions. User wants unattended mechanical
iteration and periodic real-headset visual acceptance.

Downloaded source-only research checkouts outside game/release directories:
- C:/Projects/Tools/xr-sim-metro-research at bdb9d9c5a497aca86cd3e19a26ece2669b99c59b.
- C:/Projects/Tools/opencomposite-metro-research at cff07db75c4823afe93ed7027b03d5f7bc86f164.

xr-sim x64 built successfully: all9 CTest cases passed; standalone headless and
D3D11 backend probes passed lifecycle and menu press/release edges. These are
NOT Metro tests. No active OpenXR runtime or game files changed.

Tools/audit_openvr_test_bridge.py and four passing unit tests establish the
exact-version gate. Receipt opencomposite-version-gate.json in the harness
archive: Metro requires System026/Compositor029/Overlay028; inspected upstream
bridge registers at most022/028/027 respectively. No DLL replacement attempted.
Do not misrepresent xr-sim as a drop-in OpenVR runtime or lower the shipping
OpenVR SDK just to pass this gate.

Alternative under investigation: installed SteamVR null HMD plus a future
simulated-controller driver. This preserves the shipping OpenVR client path.
Valve src/vrcore/vrpathregistry_public.cpp supports VR_PATHREG_OVERRIDE and
separate config/log/external-driver paths. Installed null driver's default
settings were read directly; no edits to installed driver or normal config.

Tools/prepare_metro_simulated_runtime.ps1 prepares a fresh private profile and
runs only vrpathreg with child-local environment. No SteamVR launch, registration,
global environment writes, game actions or process termination. Tested profile:
Builds/metro-test-harness-20260927/steamvr-null-profile-v2/preparation.json.
Path tool confirmed private config/log paths; normal registry and steamvr settings
hashes unchanged. First profile directory is an inert partial preparation from
a PowerShell variable-name error; preserved and not used. Fixed script passed.
This proves path-tool isolation, NOT complete SteamVR runtime isolation.

Next live test needs exclusive SteamVR ownership. Metro64508, vrserver55124,
vrcompositor55228, vrmonitor64464 were running at preflight; IDs must be refreshed.
Ask authorization before closing normal VR session for first simulator startup.
Do not start a competing runtime or assume ordinary VR can run concurrently.
No simulated controllers implemented yet. Null HMD alone cannot prove gestures.
All installed mod DLLs/settings remain unchanged by this investigation.

## Launch/load investigation — 2026-09-27

Read-only investigation after user requested no further menu babysitting:
Follow-up receipt server-64508.json reads the exact installed B9B candidate's
server at RVA87C560. STATIC provenance: Poll RVA197A26 references lock87C560;
RVA197A4C reads owner87C56C; RVA197A5E tests checked87C568. Live32-byte state
is all zero (checked=false, owner/session/nextPoll=0, unlocked). This rules out
an initialized server with a stale owner or failed file creation in this run:
the initial successful Poll has not occurred. It does NOT identify which earlier
callback/dispatch gate is preventing entry. Do not classify absence of status
as headset failure or ask user to wake it based on that absence.
All17 C++ suites, including the actual server integration suite, passed.
The existing command service cannot provide startup readiness until its input
dispatch path is reached. A separately observable startup lane is still needed;
do not relocate native actions onto render/worker threads merely to get status.

Tools/inspect_metro_harness_hooks.ps1 opens only QUERY_LIMITED_INFORMATION and
VM_READ access, verifies exact executable identity, compares XInputGetState
entry bytes against a locally mapped (no DllMain) copy of the same system DLL,
and records native action entry bytes. No injection, breakpoints or game writes.
Receipt: Builds/metro-test-harness-20260927/hooks-64508.json.
LIVE: both XInputGetState and native action +3E8340 start with E9 detours in
PID64508. Thus the controller-dependent installation early return does NOT
explain absent heartbeat by an unpatched XInput entry in this session. Patch
presence does not prove the current call chain enters our callback.

Added test_metro_harness_server.cpp: actual Windows server integration, not a
mock of the policy. PASS: module-relative paths/status creation, startup-only
opt-in, no idle toggle, owner-thread heartbeat, non-owner suppression, disarm.
The test runs beside isolated fixtures, never against the game directory.
The C++ runner now gives this suite its own unique output directory. Confirmed
the first owner thread is permanent: later threads cannot refresh status.
This is a possible lifecycle limitation, NOT proven as this session's cause.
No runtime source changes or DLL deployment. Next proof must discriminate
callback entry/trampoline readiness/server initialization and owner lifetime;
do not bypass controller/safety gates on inference alone. Boot-to-gameplay and
live charger cycle are still unverified. No user action requested for this work.

Correction from user and observed follow-up: the ceiling/ruins scene was the
pre-menu attract screen, not a hidden main menu. A Return key advanced it into
the station main menu. VR View shows the complete native menu (Continue on TV,
New Game on typewriter, Chapters on map); the Metro desktop crop omits those
choices. Do not classify this pre-menu screen from geometry alone or ask the
user to change headset orientation to reveal a menu that has not opened yet.
Return at the actual menu, including once after explicitly focusing Metro, did
not start loading. Mirror still showed Continue and SteamVR Standing by.
No charger command sent, no status file yet; gameplay remains unverified.

Follow-up after headset wake: SteamVR showed Now Playing / metro. Session55576
still exposed only wall/arch geometry and no usable Continue item. Alt+F4 and
the observed title-bar Close button did not exit it. Stopped that exact verified
Metro process (startup/menu only); archived its compatibility log as
Builds/metro-test-harness-20260927/startup-55576.log. The log shows completed
WaitGetPoses, pose, input and Present stages, plus gameplay=0/menu_seen=1;
therefore a permanently blocked compositor wait is NOT supported by this run.

Ran the launch helper end-to-end successfully: awake-launch.json records PID64508
and installed B9B... DLL. Declined the observed post-termination safe-mode prompt
to retain settings. Intro rendered, then the headset view pointed into ceiling
geometry. No heartbeat/status file or charger request yet. Requested only that
the user face the headset toward the menu so Continue can be observed before
selection. No code, calibration, save, runtime settings or renderer changes.
Do not infer a harness root cause solely from absence of a menu-stage heartbeat:
its poll site depends on the existing native-action hook and XInput dispatcher.

Added Tools/start_metro_harness.ps1: Steam app286690 launch, exact install/marker/
harness binary checks, existing-session refusal, bounded process discovery and
non-overwriting launch receipt. It does not equate a process/window with gameplay.
Script parser and existing-live-session refusal tested; successful launch route
was exercised directly with the same Steam -applaunch286690 command, not yet a
complete end-to-end script run. Direct executable launch through computer-use
did not expose a window; Steam launch did (PID55576, title Metro Redux).

Computer-use screenshots showed startup tunnel motion, then an unchanged outdoor
startup scene over repeated observations. One Escape did not advance it. No
metro_harness.json was created. SteamVR's actual accessibility/UI state said
Standing by / Put on your headset to wake VR. This is a runtime precondition gap,
NOT proof of the exact blocked stack or a harness-code failure. Compatibility
log is exclusively locked even with read/write sharing; no forced unlock attempted.
Source shows WaitForCompositorFrame before UpdateControllerInput, so runtime
pacing is relevant; no bypass or fake pose installed on that inference alone.

User asked to wake headset briefly as a discriminating check. Metro left running
at startup awaiting that check; no charger command issued. Full automatic load,
safe heartbeat, and charger sequence remain UNVERIFIED. Use the computer-use
skill to observe current windows/screens before selecting Continue; do not replay
fixed coordinates or guessed menu presses. User retains headset visual approval.
Existing installed harness B9B... and accepted backup CBB7... unchanged this turn.
No changes to runtime settings, saves, model, renderer or input code this turn.

## Current scope

Version1 implements a session-bound local command channel and charger state
scenario: holstered -> drawn, hold5seconds -> holstered, hold5seconds. It uses
the same signature-guarded cplayer:action_charger +288EE0 and input-thread
pending queue as the accepted front-waist gesture. It confirms the actual native
equipment state, not merely queue delivery. Already-correct state causes no toggle.

Offline tests/build are not live-game acceptance. First in-game validation is
pending. This is NOT yet unattended boot-to-gameplay, pumping, synthetic poses,
per-eye image capture or render quality validation. Existing charger capture
observers can later use this command sequence; none are silently enabled here.

Installed first opt-in candidate SHA256:
B9B02942840BD203E6791717DC03445E68D64F348777453B16B091A99B6C54D6.
47 pure-policy checks,5 client tests and all16 C++ suites passed. Watch-reference
and native-camera binary gates passed. Both build modes succeeded. Binary scan
confirms harness signature absent from normal release and present in candidate.
Removing four compile-time blocks reproduces exact pre-harness VRPose source;
HackerContext remains8D7C3256... . Normal build output is NOT the installed
candidate; recover accepted DLL from archived baseline, not current build output.

## Build and activation

Build DirectX11 Release/x64 with `/p:MetroTestHarness=true`. The MSBuild opt-in
defines METRO_TEST_HARNESS. Without it, the entire server/include/call site is
compiled out: no normal-release file polling, locks, logging or input mutations.
Keep candidate DLLs separate from regular release artifacts.

Requires game-local `VisualGestures/enable_metro_test_harness.txt` at process
startup. Remove it to disarm permanently for that process. No global VR runtime
settings or persistent headset overrides are used. No TCP listener or arbitrary
function/memory-write commands exist.

Development-only server polls at most4times/second on the existing native input
dispatcher, emits atomic status updates, and performs no rendering/readbacks.
It requires foreground Metro, gameplay, no VR menu/main menu/startup intro,
motion-controller mode, neutral published pad buttons/movement, readable native
charger state and a stable player identity. It does not replace engine scripted-
scene permissions; an engine refusal is an observed timeout, not bypassed.
No held synthetic fire/button state is generated.

Protocol: ASCII `pid session_tick command_id desired_state` in
`VisualGestures/metro_harness.request`. State0 holsters,1 draws,2 cancels matching
current command. Client writes atomically. Startup session token rejects old
process requests. Monotonic IDs reject duplicate/replayed requests. Exactly one
toggle request per command,5second timeout,500ms stable desired state required.
Different thread callers skip the service; try-lock prevents callback reentrancy.
Status describes requested toggle separately from confirmed native state.

## Client

`py -3 Tools/metro_harness.py status`

`py -3 Tools/metro_harness.py cycle --wait-ready 120 --report Builds/harness-run-UNIQUE.json`

Default game directory is H:/Games/Steam/steamapps/common/Metro 2033 Redux.
Use `--game` for another install. Requires fresh heartbeat <=2seconds old,
matching PID/session throughout, initially holstered charger and unused report
path. Keep Metro focused and controls neutral for the sequence. The client never
launches Metro, changes its settings, guesses menu keys or switches VR runtimes.
Success means native out/away states were observed throughout both holds, NOT
geometry, needle, pump, controller-pose or headset visual correctness.
Failure never blindly retries or toggles to clean up; reports preserve failure.

## Baseline and recovery

Builds/metro-test-harness-20260927 contains accepted d3d11.baseline.dll,
VRPose.before.cpp and DirectX11.before.vcxproj from before harness integration.
Accepted installed baseline SHA256:
CBB7F392D40D63C51866E2A0B7B677666EFB0475D11F1D0612A0046095685648.
Only restore DLL while game is closed. Remove only the harness marker to disarm;
preserve approved charger geometry marker/assets and any captured reports.
Normal VRPose behavior is preserved behind compile-time guards; the accepted
charger pump-release fix, watch, laser, poses and native render routing are not
modified. Offline safety tests are Tools/test_metro_harness_policy.cpp and
Tools/test_metro_harness_client.py.

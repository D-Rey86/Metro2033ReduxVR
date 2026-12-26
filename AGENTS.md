# Metro 2033 Redux VR project handoff

## Storage boundary

Keep agent-created project files, builds, temporary files, captures, logs, and
diagnostics under `D:\Projects`. Dustin's explicit permission is required to
place those files on `C:`. Windows, Steam, SteamVR, and other installed software
may use their normal locations on `C:` for routine automatic writes during
authorized use. Monitor both drives and bound diagnostic retention. Dustin's
permanent global storage rule also applies.

For campaign acceptance tests, enter the game through Continue, the chapter
list, or New Game. Use a named save when a specific setup requires it.

## Preserve personal settings

Use isolated profiles for test overrides. Before any test or local install
that can change Dustin's settings, save the original files under D:\Projects
and record absent files and keys. Restore every agent-made settings change
on completion, failure, interruption or handoff, including launcher, game,
VR runtime, audio, bindings and calibration changes. Verify against the
pre-test snapshot and report any discrepancy. Preserve concurrent user edits.
Only leave a setting changed when Dustin explicitly requests that specific
change. Installing a candidate is not permission to change his preferences.

## Named saves

Every request from Dustin for a named save means saving his exact live location
under the name he gives. Use Metro's native `gamesave` command during live
gameplay. Verify that Metro writes a fresh named checkpoint and that the dev
launcher bookmark matches it. Copy an existing autosave only when Dustin
specifically asks for an autosave copy.
If live capture is unavailable, explain the blocker and get Dustin's permission
before using an alternative. For Steam Legacy, the verified live-save helper is
`Builds/campaign-flicker-20261110/capture-metro-test-save.py`.

## When to stop work on bugs

Track each requested bug separately with an acceptance check, the latest
evidence, and the next useful action. Keep working on every open bug until its
fix is verified or you have exhausted the viable paths to a fix. Before ending
the turn, review every open bug and take any authorized next step that can
advance it. A failed reproduction, an uncertain diagnosis, and a verified
partial install all belong in progress updates while the work continues.

If a proposed fix could regress working behavior, tell Dustin which behavior
is at risk and why. Wait for his decision on that change and continue working on
the other open bugs. If a bug cannot be fixed, record what you tried, the evidence
that rules out the remaining approaches, and the specific blocker.

If Dustin tells you to stop or pause, honor that scope and wait for his explicit
direction before resuming. Answer questions about why work stopped without
treating them as permission to restart.

## VR runtime testing

Codex switches Steam to Offline Mode before Metro testing and verifies
Offline Mode before every Steam test. Keep it offline throughout testing.
When work ends or pauses for handoff, Codex switches Steam back online
and verifies the connection. Do not ask Dustin to switch modes for routine tests.
A disconnected client that can automatically reconnect is insufficient. If
Offline Mode cannot be verified, do not launch a Steam test. Use an authorized
isolated GOG fixture where appropriate and leave the Steam client alone.

For every gun with a removable magazine or tube, test grabbing and pulling
it out by hand first. Verify pickup from the pouch, insertion, any required
closure or cycling, and firing. Test R3 ejection separately. An R3 pass
does not establish that hand removal works.

For haptics-only changes, use one representative gameplay replay to check the
event timing, the affected vest or controller output, and nearby cues. Repeat a
configuration only when the change depends on its runtime, render mode,
storefront, or dominant hand.

For other Metro VR changes, verify the requested behavior and the most likely
regressions with right-dominant controls in all eight combinations below.
Repeat those checks with left-dominant controls in one combination.

| Game version | Runtime | Render modes to check |
| --- | --- | --- |
| Steam | SteamVR (OpenVR) | True Stereo and AER |
| Steam | OpenXR | True Stereo and AER |
| GOG | SteamVR (OpenVR) | True Stereo and AER |
| GOG | OpenXR | True Stereo and AER |

Use the same mod build and comparable gameplay setup across the matrix. Confirm
the active game version, runtime, render mode, and dominant-hand setting in each
run. For interactions that support either physical hand, exercise both hands
in each control layout. For visual checks, inspect both eyes and check for
flicker or missing elements during movement. Record the result for each
combination, distinguish simulator checks from physical headset checks, and
state why any coverage is still pending at handoff.

When Dustin reports an eye mismatch and provides a video or screenshot showing
both eyes, compare the same edges of the reported object side by side in both
eyes at the same moment. Check the angles and positions of those edges before
assuming a cause or proposing a fix.

Before release, compare the same VR scene at a standard, very low, and
ultrawide Metro display resolution. Restart Metro after each change and keep
the headset's render settings, the mod's VR resolution scale, and Metro's SSAA
tier fixed. Check that gameplay sharpness and pause-menu scale stay consistent
in both eyes. Record the exact display modes and any internal render size that
changes with the desktop setting so the fallback can be diagnosed if needed.

Before release, fix the crop in Metro's desktop mirror. Fit one complete eye
image and the menus inside the game window, preserving proportions with black
bars where needed. Check gameplay and menus in windowed and fullscreen modes
at different aspect ratios, and verify that the headset view is unaffected.

Use the [maintainer and AI support handoff](docs/MAINTAINER_SUPPORT_HANDOFF_2026-12-07.md)
for player triage, release fingerprints, code navigation and recovery.
Keep its Current local work section up to date during every work session and
before handing back to Dustin. Update it after substantive changes, test
results, or installations, including work in progress. Record the working
branch, diagnosis, affected files, what passed and what remains, the exact
installed build and rollback when relevant, and the next concrete action.
Start with [the Beta 13 handoff](docs/HANDOFF_BETA_13_2026-12-25.md) for height controls, reload alignment, local staging and rollback.
See [the Beta 12 handoff](docs/HANDOFF_BETA_12_2026-12-23.md) for the previous release and performance follow-up.
See [the Beta 11 handoff](docs/HANDOFF_BETA_11_2026-12-19.md) for the previous release and performance traces.
See [the Beta 10 handoff](docs/HANDOFF_BETA_10_2026-12-18.md) for the staged update,
performance evidence, pending checks and rollback. See [Beta 9](docs/HANDOFF_BETA_9_2026-12-16.md)
for the previous public baseline. For historical context see [the Beta 2 handoff](docs/HANDOFF_BETA_2_2026-12-07.md) for the
original release, input changes, embedded resources, package verification, and
rollback. Continue with [the December 6 pre-release handoff](docs/HANDOFF_PRE_RELEASE_BUGS_2026-12-06.md)
for the local integration, embedded and external assets, installed rollback
receipt, Firing Range and dev saves, verification, and remaining release work.
Then read [the November 18 advanced interactions handoff](docs/HANDOFF_ADVANCED_INTERACTIONS_2026-11-18.md)
for the latest Legacy release state, pickups, corpse handling, haptics, GOG,
analog movement, and verification and recovery instructions.

Then read [the November 16 campaign and OpenXR handoff](docs/HANDOFF_LEGACY_CAMPAIGN_OPENXR_2026-11-16.md)
for the integrated Legacy branch, installed and rollback hashes, campaign
findings, AER, OpenXR/SteamVR selector, and optional Metro OFXR release packaging.

Dustin's permanent global AGENTS.md applies. For earlier Legacy work, continue with
[the November 10 consolidated closeout](docs/HANDOFF_LEGACY_MISC_RELEASE_2026-11-10.md)
for the full chat, cleanup, embedded defaults, verification limits, and local
integration of `codex/legacy-misc-fixes` into `main`. The feature branch is retained;
no publication is authorized. Then read
[the charger and filter correction](docs/LEFT_HANDED_CHARGER_FILTER_2026-11-10.md)
for the installed candidate, measured hand-transition fixes, outfit coverage,
verification limits, and rollback. The
private game and SteamVR session are closed.
Then read [the left-handed equipment handoff](docs/LEFT_HANDED_EQUIPMENT_2026-11-10.md)
for the preceding candidate; its earlier checks missed the charger transition
and mask-off filter restriction corrected by the latest handoff.
Then read [the Hellbreath and Tikhar reload handoff](docs/SPECIAL_RELOAD_FIX_2026-11-09.md)
for the preceding candidate and native reload verification.
Then read [the left-handed stereo and journal handoff](docs/LEFT_HANDED_STEREO_JOURNAL_2026-11-09.md)
for the preceding candidate, weapon and outfit coverage, and equipment checks.
Then read [the collision-off depth handoff](docs/COLLISION_OFF_WORLD_DEPTH_2026-11-09.md)
for the preceding candidate and scene occlusion checks.
The [VR gameplay prompt handoff](docs/VR_GAMEPLAY_PROMPTS_2026-11-09.md) records the
separate candidate and the remaining isolated verification.
Then read [the seated arm stability handoff](docs/SEATED_ARM_STABILITY_2026-11-09.md)
for the seated solver verification and preceding candidate.
Then read [the left-handed weapon visibility handoff](docs/LEFT_HANDED_WEAPON_VISIBILITY_2026-11-09.md)
for stereo weapon coverage and the preceding candidate. The private
test game and SteamVR session closed after verification. Preserve any session
Dustin starts. Then read [the left-handed mode handoff](docs/LEFT_HANDED_MODE_2026-11-09.md)
for the original role mapping, independent stick settings, and earlier verification.
Then read [the VR controls handoff](docs/VR_CONTROLS_2026-11-09.md)
for the inherited seated and collision settings and native haptics bridge.
Then read [the knife grip handoff](docs/KNIFE_GRIP_FLIP_2026-11-08.md)
for the inherited RT grip toggling, measured hand fitting, and prior rollback.
Then read [the video settings handoff](docs/VIDEO_SETTINGS_COMPATIBILITY_2026-11-08.md)
for the retained candidate20 rendering behavior, protected Medium Quality fallback, measured
SSAA/filtering and runtime-size coverage, candidate14 rollback, and remaining
hardware/1× edge limitations. The isolated test game and private SteamVR session
were closed after verification; personal settings/saves and Steam's offline mode
were preserved. Preserve any subsequent session Dustin starts.
The video settings handoff also records deferred Low/High/Very High support:
the fallback does not establish those presets cannot work. Dustin requested
notes only for now; do not resume implementation until he asks.
See [the storage cleanup record](docs/STORAGE_CLEANUP_2026-11-08.md) for the
November 8 space recovery, transparent compression and preserved inputs.
`Builds` contains required assets and unique evidence despite being ignored;
never delete it wholesale. Finished current/rollback pairs remain intact.
Then read [the trolley visual fixes handoff](docs/TROLLEY_VISUAL_FIXES_2026-11-08.md),
[the trolley controls handoff](docs/TROLLEY_TURRET_2026-11-07.md),
[the stationary mounted turret handoff](docs/TURRET_GRAB_INVESTIGATION_2026-11-07.md),
[the focus recovery handoff](docs/IMAGE_FOCUS_RECOVERY_2026-11-07.md) and
[the manual reload release handoff](docs/HANDOFF_MANUAL_RELOAD_RELEASE_2026-11-06.md).
Older status notes describe
their dated builds and do not authorize relaunching any old fixture.

Next-Gen is parked. Preserve its branches, archive, isolated installation, and
profiles. See [the parking handoff](docs/HANDOFF_LEGACY_ACTIVE_NEXTGEN_PARKED_2026-10-26.md)
before any separately authorized work on it.

Ordinary Steam is the primary Legacy installation. Preserve active game and
SteamVR sessions, personal saves, and VR calibration. Never deploy ignored
build output on timestamp alone. Use the verified executable, DLL, and launcher
pin hashes documented in the release handoff.

## Deferred issues

- **Neural Rendering VR Frame Generation doubling.** Dustin confirmed the
  OpenXR True Stereo pose fix resolved doubling with Frame Generation off.
  Doubling still occurs with Neural VR Frame Generation on. The earlier 120 Hz
  capture recorded about 113 repeated frames per second and zero generated
  frames near the report. Revisit only when Dustin asks. Compare Metro's
  submitted poses and timestamps with the layer's repeated and generated
  frames. The capture log is
  `Builds/live-roomscale-20261129/wpr-120-20261129-232541/neural-openxr-metro-42668.log`.

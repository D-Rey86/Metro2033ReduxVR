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

## VR runtime testing

Run Metro VR gameplay and runtime acceptance checks on both OpenXR and OpenVR
(SteamVR). Use the same build and comparable gameplay setup on each runtime.
Record the active runtime and result for each check, and identify any coverage
still pending at handoff.

Start with [the November 18 advanced interactions handoff](docs/HANDOFF_ADVANCED_INTERACTIONS_2026-11-18.md)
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

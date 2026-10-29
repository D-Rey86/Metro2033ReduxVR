# Current project state â€” October 29, 2026

Dustin's permanent global AGENTS.md rules apply in full.

- Current follow-up is MR34. Read `docs/MANUAL_RELOADING_MR34_2026-10-29.md`
  first. MR34 is installed/enabled in isolated Legacy; the launcher pins
  `a7215e188140768b807e5d475b31d7e64a93c7ea10044b2be18a0f6118420875`.
  It reverses the upright magazine's front/back in the grasp, with measured
  contact/finger fitting, and fixes the reproduced native magazine reappearance
  during forced scoped ADS. The acknowledged detached state now owns hiding
  through native command-session interruption; collision/input qualification
  remains separate. All 69 C++ suites and enabled/disabled Release builds pass.
  Exact native hand/shell/contents triangle checks pass at counts 0..30. Live
  pickup/carry/seating and scoped interruption/recovery conserve ammo; the prior
  trace had 127 interrupted hide failures and MR34 has zero in 125 interrupted
  frames. Rapid whole-carried-magazine flicker remains unverified and open.
  Nine-round native cartridge GPU/color-pixel rendering is measured, but headset
  appearance and feel remain unaccepted. Do not claim all user issues resolved.
  Owned October 29 diagnostic sessions are closed. All 34 original-profile /
  normal-runtime files, 20 manual-reload assets and calibration/settings match
  their baselines. Preserve any subsequent user session; a live headset trace
  requires Dustin's availability/readiness. Current receipts are in ignored
  `Builds/manual-reload-followup-20261029`; MR32 recovery is `baseline-mr32`,
  and the verified grasp-only MR33 recovery is `before-mr34`.
- Historical MR32 verification: read
  `docs/MANUAL_RELOADING_MR32_2026-10-28.md` and MR31's linked evidence before
  historical MR30 details below. MR32 was installed/enabled in isolated Legacy
  before MR33/MR34; its launcher pinned
  `ac91cef6572387e9cf85d4b1618631c09f4653b8ed5e543e4c0d34e5b02415b7`.
  It includes MR31's measured grip/render-skeleton join and fixes the measured
  one-frame hide failure when preview count precedes native visibility.
  All 69 C++ suites and enabled/disabled Release builds pass. Live pickup,
  carry, head turns, tactical seating/accounting and partial-drop transition
  checks pass; 1,186 traced frame groups have no hide/replay failures.
  Four-round fresh contents also stayed stable in 489 traced held frames and
  twelve alternating-eye captures. Rapid flicker has not been reliably
  reproduced and remains open; headset feel/visual acceptance is still pending.
  MR31 recovery is in ignored `Builds/manual-reload-prototype-20261028/before-mr32`;
  MR30 recovery remains in `before-mr31-install`.
- Dustin renewed private simulator/game permission after the desktop pause and
  confirmed he had closed his SteamVR session. The owned diagnosis is now closed;
  all controller helpers/observers are removed. Preserve any subsequent user
  test session. A supervised headset launch still requires his readiness.
- Ordinary Steam was rechecked: its executable is now Legacy and its DLL is C25.
  It was not modified. The new manual-reload candidate is in the isolated copy;
  do not assume launching through Steam selects that build/profile.


Read `docs/HANDOFF_LEGACY_ACTIVE_NEXTGEN_PARKED_2026-10-26.md` first, then the
Legacy C25 release handoff it links. This is the current task direction and
supersedes older requests in investigation notes to continue Next-Gen.

- Accepted release baseline remains Legacy C25 on `main` / its continuation
  branch `codex/legacy-maintenance`. Manual-reload work is on
  `codex/manual-reloading`. Read `docs/MANUAL_RELOADING_PLAN_2026-10-26.md`,
  `docs/NATIVE_RELOAD_INVESTIGATION_2026-10-26.md` and the current
  `docs/MANUAL_RELOADING_IMPLEMENTATION_2026-10-27.md`.
- MR30 was the prior **Kalash-only headset-test candidate**, superseded by MR32
  above. Its historical public launcher pinned DLL
  `88ab1707109655f8e81410186aaa67b514b2c31c0abfb2b3821d009efe9e7c67`.
  Release x64 excludes the test harness. It implements the approved free carry,
  SDK cosmetic drops, BODY-calibrated pouch, automatic proximity snap and native
  loaded pouch/fresh held magazine. MR29 failed Dustin's seating/empty-looking
  fresh-magazine trial. Its tight release-only socket and shell-only pouch draw
  are replaced within the explicitly approved scope above.
  Other weapon families retain native reload. MR26 native interaction/accounting,
  drop and menu/tracking suspension checks passed. MR27 failed geometry acquisition
  and was withdrawn before the rendering fix. MR30 passes all 69 C++ suites and
  native-shader capture/stereo/GPU-palette controls for counts 0 through 30.
  A separately authorized native flat copy measured all 31 poses with ammo
  unchanged and the original visual count restored; it is closed. SteamVR was
  not operated for that measurement. MR30's final rendering,
  feel, switch-away recovery and performance are not physically accepted.
  Dustin offered to test; preserve his next session and wait for feedback after
  handoff. Do not continue gameplay acceptance testing meanwhile. Read the October
  28 revision document and ignored `MR30-installed.json` under
  `Builds/manual-reload-prototype-20261028`. Reversible MR29 recovery, including
  launcher/settings/assets, is in that folder's `before-mr30`; MR09 recovery
  remains in `before-mr29-install`. The original
  `baseline-mr09` is also preserved. MR18's custom drop solver remains withdrawn.
- Dustin authorized autonomous game/SteamVR work while away and explicitly
  corrected a premature research-only stopping point. MR09 accounting, draw,
  interruption, idle-grip, feature-off and timing checks are now complete for
  this first prototype. Game, helpers and task-owned private SteamVR were closed
  at the MR29 handoff. The subsequent MR30 flat measurement is also closed;
  it did not operate Dustin's SteamVR session. Use October 28's
  `MR30-installed.json` and `MR30-final-preservation.json` now. The original
  32-file Legacy profile and normal SteamVR settings match their baselines.
  C25 DLL/PDB, original menu settings and launcher pin are preserved in
  `D:/Metro2033VR-Experiments/Backups/Legacy-C25-before-manual-reload-MR09-2026-10-27`.
  Preserve any subsequent user testing session. Earlier research closeouts that
  say C25 is installed describe an older state.
- Dustin subsequently explicitly authorized game/SteamVR launches and autonomous
  work until his action is required, including closing SteamVR while he is away.
  This supersedes the earlier offline-only restriction for this task. Preserve
  any subsequent user testing session; normal desktop-presence rules still apply.
- Next-Gen is parked indefinitely at Dustin's request. Do not resume it without
  his explicit instruction. Preserve its branch, archive tag, stashes, ignored
  Builds evidence, standalone launchers, profiles and installed copies.
- NG55 failed Dustin's brief headset rendering test: blur and heavy pop-in/out.
  Rendering is incomplete. Simulator checks do not override that feedback.
- NG56 right-hand WIP is saved but unaccepted and not installed. Never merge
  Next-Gen code into Legacy merely to recover documentation or shared helpers.
- Steam's own game version and the two independent desktop-shortcut copies
  are separate. Check the executable; do not infer Steam Legacy from C25's DLL.
- `C:/Projects` is a junction to `D:/Projects`, not an independent backup.
- Git switching does not rebuild shared ignored output folders. They may still
  contain Next-Gen trial DLLs. Use the sealed C25 recovery pair or build/seal a
  fresh Legacy candidate; never deploy an output based only on its timestamp.
- Do not launch apps, close a user test session, publish, delete backups or
  change runtime settings as part of reading this handoff. Follow current user
  authorization and desktop-presence rules.
- Local parking records are in
  `D:/Metro2033VR-Archives/NextGen-Parked-2026-10-26`. Read the receipt before
  claiming the archives are verified. Same-drive backups do not protect against
  drive failure; no upload or off-machine publication was authorized.

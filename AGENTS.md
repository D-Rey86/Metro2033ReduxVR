# Current project state — October 27, 2026

Dustin's permanent global AGENTS.md rules apply in full.

Read `docs/HANDOFF_LEGACY_ACTIVE_NEXTGEN_PARKED_2026-10-26.md` first, then the
Legacy C25 release handoff it links. This is the current task direction and
supersedes older requests in investigation notes to continue Next-Gen.

- Accepted release baseline remains Legacy C25 on `main` / its continuation
  branch `codex/legacy-maintenance`. Manual-reload work is on
  `codex/manual-reloading`. Read `docs/MANUAL_RELOADING_PLAN_2026-10-26.md`,
  `docs/NATIVE_RELOAD_INVESTIGATION_2026-10-26.md` and the current
  `docs/MANUAL_RELOADING_IMPLEMENTATION_2026-10-27.md`.
- MR09 is a simulator-qualified **Kalash-only prototype**, installed and enabled
  in `D:/Metro2033VR-Experiments/Legacy`; the public Legacy launcher now pins its
  DLL `c16df24e67027406066fac4a39152d5b285d69feb6069cc89386d21890155d48`.
  This is a Release build without the test harness. Physical-headset feel is
  unaccepted. Other weapon families retain native reload. The next user-only
  step is a grip/pouch/bolt comfort check before treating guide tuning as final.
  Do not substitute simulator proof for that acceptance.
- Dustin authorized autonomous game/SteamVR work while away and explicitly
  corrected a premature research-only stopping point. MR09 accounting, draw,
  interruption, idle-grip, feature-off and timing checks are now complete for
  this first prototype. Game, helpers and task-owned private SteamVR were closed
  at handoff. Read ignored `Builds/manual-reload-prototype-20261027/MR09-installed.json`
  and `final-preservation.json` before operating the installed copy. The original
  32-file Legacy profile and normal SteamVR settings match their baselines.
  C25 DLL/PDB, original menu settings and launcher pin are preserved in
  `D:/Metro2033VR-Experiments/Backups/Legacy-C25-before-manual-reload-MR09-2026-10-27`.
  Preserve any subsequent user testing session. Earlier research closeouts that
  say C25 is installed describe an older state.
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

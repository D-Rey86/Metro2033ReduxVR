# Current project state — October 26, 2026

Dustin's permanent global AGENTS.md rules apply in full.

Read `docs/HANDOFF_LEGACY_ACTIVE_NEXTGEN_PARKED_2026-10-26.md` first, then the
Legacy C25 release handoff it links. This is the current task direction and
supersedes older requests in investigation notes to continue Next-Gen.

- Active baseline is Legacy C25 on `codex/legacy-maintenance`, based on the
  completed `main` release. Manual-reloading research/investigation is now on
  `codex/manual-reloading`. Read `docs/MANUAL_RELOADING_PLAN_2026-10-26.md` and
  `docs/NATIVE_RELOAD_INVESTIGATION_2026-10-26.md` for that task. On October 27
  Dustin authorized continuing autonomously, including game and SteamVR launches.
  Dustin also confirmed he is away from the computer and explicitly authorized
  closing any existing SteamVR session to use the private simulator. Continue
  autonomously until a concrete user-only action is required.
  No manual-reload runtime implementation is accepted yet.
  The October 27 initial native-foundation investigation is complete for a
  scoped Kalash prototype: idle transfers, ammo-type reconciliation and native
  magazine/skin joins are measured. Research hooks are removed and the owned
  game/private SteamVR sessions are closed. C25 and original profiles/settings
  passed preservation checks; see the investigation's closeout and ignored
  `Builds/native-reload-20261027/final-preservation-20261027.json` receipt.
  Dustin then explicitly corrected that premature stopping point. Continue
  implementation and autonomous verification; read
  `docs/MANUAL_RELOADING_IMPLEMENTATION_2026-10-27.md`. A separate private
  controller fixture and Defense clone are in progress. C25 is still installed;
  do not mistake the research closeout for a current stopped-session claim.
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

# Current project state — October 26, 2026

Dustin's permanent global AGENTS.md rules apply in full.

Read `docs/HANDOFF_LEGACY_ACTIVE_NEXTGEN_PARKED_2026-10-26.md` first, then the
Legacy C25 release handoff it links. This is the current task direction and
supersedes older requests in investigation notes to continue Next-Gen.

- Active development is Legacy C25, on `codex/legacy-maintenance`, based on the
  completed `main` release. No new Legacy feature/bug request is pending yet.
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

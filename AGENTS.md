# Current project state â€” October 28, 2026

Dustin's permanent global AGENTS.md rules apply in full.

## Design approval â€” mandatory

- No design decision may be chosen, used, implemented or deployed without
  Dustin's explicit approval. Present proposals first. General instructions to
  research, implement, fix or keep working do not approve unspecified designs.
- This includes interaction rules, controls, gameplay behavior, UX, visuals,
  placement and cancellation/recovery behavior. Research, documentation and
  passing tests do not substitute for approval. Requirements Dustin directly
  specifies count as approval within their stated scope; do not ask again.
- Approved magazine interaction, October 27: the player can grab the magazine,
  move it freely in any direction and orientation while holding it, and release
  it to drop it before taking another. Do not require a rock-out arc or cancel
  the grab because it leaves a predetermined path or distance envelope.
- October 28 explicit approvals: unused rounds remain in reserve; released
  magazines are harmless cosmetic props, inherit hand release motion, fall
  against world surfaces, rest without further simulation and disappear after
  five seconds. They cannot be picked up. Place a magazine into the magwell and
  release to seat it, with no rock-in sequence. A chambered tactical reload
  needs no bolt action; an empty chamber requires a full bolt pull and return.
- The approved supply is a plain olive canvas open-top pouch at the current
  left waist, with a fresh magazine visible when reserve ammo exists and no
  floating label. Move/rotate it through the existing BODY equipment placement
  calibration. These approvals supersede MR09's invisible supply and automatic
  return-to-pouch behavior. Do not ask for these approvals again.
- Dustin subsequently approved both remaining proposals: drops collide with
  level geometry and ordinary props, passing through characters and other
  dropped magazines. Held magazines remain held until release across weapon
  switching/holstering; menus and brief tracking loss suspend interaction without
  discarding them. Do not ask for these approvals again.
- October 28 follow-up supersedes release-only seating: automatically snap the
  magazine into the magwell while held when its top is within 6 cm and its
  insertion orientation is within 60 degrees. A removed original magazine must
  first physically leave the snap area before its snap arms; a pouch magazine
  is armed immediately. Leaving the area never constrains or cancels the grab.
  Dustin also approved Metro's native loaded Kalash magazine/cartridges showing
  the available ammo count. These choices are explicitly approved; do not ask again.
- MR09's constrained extraction failed Dustin's headset trial. The failure was
  reproduced offline with a held direct pull: ReturnSeat occurs at 90 mm of
  pull because guide error exceeds 80 mm. The constraint was an unapproved new
  design, not a requirement established by Metro or the researched VR mods.
  Revision work and its exact verification/install state are recorded in
  `docs/MANUAL_RELOADING_REVISION_2026-10-28.md`.

Read `docs/HANDOFF_LEGACY_ACTIVE_NEXTGEN_PARKED_2026-10-26.md` first, then the
Legacy C25 release handoff it links. This is the current task direction and
supersedes older requests in investigation notes to continue Next-Gen.

- Accepted release baseline remains Legacy C25 on `main` / its continuation
  branch `codex/legacy-maintenance`. Manual-reload work is on
  `codex/manual-reloading`. Read `docs/MANUAL_RELOADING_PLAN_2026-10-26.md`,
  `docs/NATIVE_RELOAD_INVESTIGATION_2026-10-26.md` and the current
  `docs/MANUAL_RELOADING_IMPLEMENTATION_2026-10-27.md`.
- MR30 is the current **Kalash-only headset-test candidate**, installed and
  enabled in `D:/Metro2033VR-Experiments/Legacy`. Its public launcher pins DLL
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

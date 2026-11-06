# Legacy active; Next-Gen parked — October 26, 2026

October 27 follow-up: Dustin requested manual reloading on
`codex/manual-reloading`, authorized autonomous game/SteamVR work while away,
and corrected a premature investigation-only stopping point. The current
Kalash prototype, verification and installed-state receipt are recorded in
[the implementation handoff](MANUAL_RELOADING_IMPLEMENTATION_2026-10-27.md).
The parking/recovery instructions below remain applicable; their original
"wait for the next task" and installed-C25 descriptions are historical.

## User decision and mandatory starting point

Dustin explicitly asked to park Next-Gen indefinitely, preserve everything, and
prepare to continue Legacy development. Next-Gen may never resume. Do not resume
its implementation, testing, gameplay, SteamVR fixture, or automatic follow-ups
without a new explicit request. Future work defaults to Legacy C25.

Read the permanent global AGENTS.md and this handoff first, then
[the Legacy release handoff](HANDOFF_WEAPON_COLLISION_RELEASE_2026-10-24.md).
The October 26 pause handoff and the Next-Gen investigation are historical
technical evidence, not instructions to continue Next-Gen. No new Legacy bug or
feature has been requested yet. Wait for Dustin's next task.

## Active Legacy source and acceptance

Repository: `D:/Projects/Metro2033ReduxVR-Public`.
`C:/Projects` is a junction to `D:/Projects`; the C: spelling of this public
repository is the SAME checkout, not another copy.

Active continuation branch: `codex/legacy-maintenance`, created from `main` at
`e615f7bf047935cde00083293ea8e3b4cd734122`. That main commit is the local merge
of C25; feature commit `d40c84add043f607665ef09748437c34b6ce5f9f`.
Only the parking handoff/agent instructions are carried onto this Legacy branch.
No Next-Gen C++ changes, shader changes, tests, or runtime hooks are merged into it.
`main` itself stays at the C25 release. No new build or game deployment is needed
for this administrative branch transition.

Switching Git branches does not rebuild ignored/generated output directories.
Those shared output folders may still contain Next-Gen trial binaries. Do not
deploy a DLL merely because it is the newest build output after the switch.
Use the archived C25 pair for recovery, or produce and seal a fresh Legacy build
from this branch for a future implementation task. No new candidate is installed
by parking; the independently installed Legacy DLL remains C25.

Dustin physically accepted C24's gameplay feel; C25 retains that implementation
and removes temporary diagnostics. C25 had build/static/native-library checks,
not a separate physical-headset acceptance run. Its DLL is
`929AA58A9B3246F7B58FCB65F83306DE294D260032114C0EF6F090F5ED15C281`;
PDB is `940F330BBAA7B32D011932D321B1B8CF0E585523540EB287A41AE5172906D8D6`.
Exact candidate, recovery and closeout evidence remain in
`Builds/weapon-collision-closeout-20261024`.

## Three game installations and how switching works

| Installation | Location | State at parking |
| --- | --- | --- |
| Preserved Legacy | `D:/Metro2033VR-Experiments/Legacy` | Legacy executable plus C25; Legacy desktop shortcut |
| Experimental Next-Gen | `D:/Metro2033VR-Experiments/NextGen` | Exact Next-Gen executable plus NG55; experimental desktop shortcut |
| Ordinary Steam installation | `H:/Games/Steam/steamapps/common/Metro 2033 Redux` | Still Next-Gen/public game files with C25 mod DLL; NOT the NG55 experimental setup |

The two desktop shortcuts launch independent copies already installed together.
They do NOT change Steam's beta selection. Each uses a separate persistent
save/settings profile under `D:/Metro2033VR-Experiments/Profiles/{Legacy,NextGen}`.
Close Metro before choosing another installation. Never silently move or replace
personal saves between them; do not assume cross-version save compatibility.

For ordinary Steam launching with C25, select Legacy in Steam Properties →
Betas and let its download finish. At parking, Steam's appmanifest still said
`public`, build `26162904`, and the executable hash confirmed Next-Gen. No Steam
UI or branch setting was changed for parking. The independent Legacy shortcut
is already available without that Steam download. Do not describe Steam's
installation as Legacy until the executable is verified.

Legacy executable SHA256:
`183EF65212E351C55A2832C3F3C8B04616B153697913D33B1E27683163F14E15`.
Next-Gen executable SHA256:
`7C35095F27BEAB83B31914029ECA0DA07991BBA8630EC12BA97EEC43FFC60C38`.
Launchers deliberately check exact executable/mod hashes; a future Steam update
is not automatically compatible with the parked adapter.

The isolated launcher was moved out of the branch-dependent Tools path:
`D:/Metro2033VR-Experiments/Launcher/launch_metro_isolated.py` plus its three
adjacent `Metro*Isolation.js`/`MetroLocalRemoteStore.js` support files. Both
desktop shortcuts point there. They use the user's selected runtime, with no
private simulator registry override. Launcher JSONs remain at the experiments
root. Their `fridaDirectory` and seed paths still refer to the preserved ignored
`Builds/nextgen-experimental-20261024` tree. Keep that tree when using them, or
explicitly relocate and verify those dependencies. The archive contains these
dependencies; it is not a promise that relocated launchers need no path edits.

## Physical-headset findings override earlier rendering summaries

Dustin briefly tested NG55 on October 26 and reported that it looked blurry,
with substantial objects popping in/out, and that culling appeared unfinished.
He challenged the claim that rendering was done. The assistant acknowledged
that claim overstated narrow simulator checks. NG55 is NOT physically accepted,
rendering is NOT complete, and this is NOT a release-ready port.

Source inspection established a scoped Next-Gen main-world frustum adapter in
`NativeVisibilityCoverage.inl`, but broader object/cluster/CPU-screen-occlusion
bypasses in `VRPose.cpp` still contain Legacy addresses and signature guards.
This is incomplete coverage, not proof of the exact cause of every pop. Do not
disable guards or blindly port offsets. Diagnose visibility submissions and
compare the same scene/head movement against C25 before changing code.

The blur's root cause is NOT established. Previous resolution/temporal fixes
and correct native target dimensions did not prove headset clarity. Saved NG55
settings at inspection had `resolution_scale=2`, `expanded_visibility=1`; the
compatibility log reported OpenVR recommendation 3160×3360 per eye at 90 Hz.
Those observations do not identify the blur or prove every setting was applied
to the offending frames. Do not prescribe another multiplier as a measured fix.

If explicitly resumed, first address blur and culling with direct C25 comparison.
Do not prioritize more equipment ports over these blocking rendering failures.
Keep physical-headset acceptance distinct from actual GPU observer checks,
simulator eye captures, source tests and native-control measurements.

## Parked source, binaries and recovery

Branch `codex/nextgen-experimental` contains the experiment and latest parking
documentation. Archive tag: `archive/nextgen-parked-2026-10-26`.
The tag is a local Git marker, not a GitHub release or publication.

Installed NG55 source is `d10b74d0e0810e8b02bb6ad0cf976234f157b4e3`.
DLL: `0329F7E6AC3A5823C2AAC1B5673D69158AD4872FDD0DDA41689E0ABDB82BBCA7`.
PDB: `F639A6E3E1CC2B3294A7CD04C89215DD2FF2B630FEAF189671652E9D391B4ED2`.
NG55 is a simulator-tested checkpoint with failed user rendering acceptance.
The public experimental launcher remains pinned to this exact DLL.

NG56 right-hand WIP is committed at
`d9b17315acf43b7740288773b940e392ba48353d`, NOT installed or accepted.
Both Release configurations, binary boundaries and real-mesh offline pose
oracles passed, but runtime recorded zero free-right solves. It was restored to
NG55. Read [the pause handoff](HANDOFF_NEXTGEN_PAUSED_2026-10-26.md) for exact
native empty-hand packet evidence and the unimplemented, measured Normal-watch
cross-section pairing correction. This is a separate defect from the reported
world pop-in and blur. Do not conflate their causes.

Matching NG55 recovery bundle: `Builds/nextgen-experimental-20261024/ng56-baseline`.
Matching NG53 recovery: `ng54-baseline`. `ng55-preinstall` mixes a private NG54
DLL with an NG53 launcher pin and is NOT a matching public recovery bundle.
Parked analog-watch work is separate: `codex/nextgen-analog-watch-wip` at
`6b4ac25`. Survival coverage awaits suitable saves; do not play through the
campaign to obtain later outfits. Failed trials, original stash entries and
diagnostic captures are retained as evidence, not acceptable release candidates.

Three historical stashes are additionally pinned by permanent local refs
`refs/archive/nextgen-stashes/2026-10-26-{0,1,2}` so Git-bundle preservation does
not depend on stash reflog retention. Their objects are:

- `19229e921a1c2ced31706fca31ff849d2a757f92` — NG50 opening diagnostic rollback.
- `d41e13e7c7e867a631857766fd7dbf4d685ac112` — Ranger watch target oracle failure.
- `820c26c01ab62e9f0a2c448c16de054da4f95c64` — Armory watch-history candidate.

## Preservation package and storage

Parking package: `D:/Metro2033VR-Archives/NextGen-Parked-2026-10-26`.
Its README and `metadata/parking-receipt.json` record actual completion,
archive checksums, content/readback validation, branch/source identifiers and
launcher/config checks. Consult that receipt rather than assuming this planned
path alone proves a successful archive.

Closeout verification completed October 26: all **139,135 files** passed archive
readback against their source SHA256 hashes, including 1,545 hardlink aliases.
Logical source size: 82,123,550,006 bytes. Compressed archive: 30,690,766,625 bytes
(about 28.6 GiB). Archive SHA256:
`D7DEBABC314B03B2F54C065095C6D62D474E5FD8562F1177D1DF8D9FA04C10F3`.
The source bundle was independently restored into a mirror and passed Git object
validation. Legacy runtime/source folders match C25 main; only five administrative
documentation files differ. No new runtime acceptance is claimed by these checks.

The archive preserves the pre-closeout `START HERE.txt` snapshot as evidence.
The final parked/Legacy notes are separately saved as `metadata/START-HERE-final.txt`
and installed at the live experiments root; use those newer notes after restoring.
Windows pnpm directory-junction targets are preserved in
`metadata/windows-junctions.json`; inspect the package README before restoring
that diagnostic dependency layout from materialized archive directories.

- `source-all-refs.bundle`: all local source branches/tags and pinned stashes;
  also retains the full Legacy history. No push or public upload.
- `nextgen-preservation.tar.zst`: ignored Next-Gen Builds tree, the entire
  experiments tree (exact installed game copies, profiles, configs, launcher,
  stock control and logs), and the C25 closeout build/evidence folder.
- Metadata and pre-change shortcut/config backups document the transition.
  A separately saved handoff remains readable without extracting the archive.

The working directories and all other legacy Builds history are retained in
place. The archive is a local second copy on the SAME D: drive, not protection
against drive failure. Copy the complete parking package to another drive for
that. Git ignores Builds/binaries/captures/profiles: a source branch or GitHub
push alone cannot preserve them. Nothing was deleted to make space during this
task. Do not remove an installation before verifying the archive/readback receipt.

To restore source elsewhere, verify the bundle, clone it and explicitly select
the desired archived branch/tag. Git bundles do not set every archived ref as
the checkout automatically; inspect `git bundle list-heads`. Extract the archive
to a NEW directory first and inspect it; do not overwrite current saves/settings.
Its repository-relative Builds entries belong under a project checkout;
`Metro2033VR-Experiments` entries belong under D: for the original paths.
Exact native files/assets and profile contents are private local backups, not
open-source distribution payloads. Do not publish game files or personal data.

## Work and testing boundaries

No game or SteamVR launch, user-session closure, runtime reset, game-version
download, save migration, mod deployment, push, PR or publication is part of
parking. The prior owned simulator session was closed at the earlier pause;
preserve any user session that exists now. Before future supervised VR launches,
give a heads-up and wait for headset/runtime readiness. User testing does not
authorize closing their session or continuing to operate it.

All permanent root-cause/baseline/performance/compatibility rules still apply.
Investigate known-good C25/history before replacing working behavior; cache
stable references, reuse queries/resources, and remove temporary diagnostics
from release paths. Stop below 15% weekly usage remaining unless overridden.
Do not carry unaccepted Next-Gen experiments into Legacy to save effort.

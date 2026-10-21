# Visual gestures release closeout and handoff

**Superseded for current installation:** start the
[October 21 integrated handoff](HANDOFF_VR_INTERACTIONS_RELEASE_2026-10-21.md).
The following preserves the October 5 `codex/visual-gestures` closeout history.
For the newer installed holster/shared-grab development candidate and recovery,
start [October 7 development handoff](WEAPON_HOLSTER_DEVELOPMENT_2026-10-07.md).
Its installed-state instructions supersede the release baseline below.
**Correction discovered 2026-10-07:** the cleanup archived six required
`VisualGestures/approved-native-charger/<part>/instance.bin` files along with
capture-only data. Production still reads those canonical instances after the
cached charger loads. Their absence prevents the coordinator from initializing
all body visuals. The October 7 holster investigation preserved the failure,
traced the production reads, and restored the exact six archived originals.
They must remain in runtime packages. The 88-file validation below did not cover
them and was insufficient. `Tools/audit_charger_startup_assets.py --runtime-only
--approved <approved-native-charger-directory>` now checks these inputs and the
body root palette. Static validity alone does not establish live rendering.

It supersedes older pending calibration, pump, laser and Riga/Church camera tasks.
The user's request was to remove remaining testing setup/diagnostics, embed the
necessary settings, write detailed notes, commit the branch and merge into `main`.
Publishing or pushing a release was not requested.

## Installation and recovery

Active checkout: `C:/Projects/Metro2033ReduxVR-Public`.
Game: `H:/Games/Steam/steamapps/common/Metro 2033 Redux`.
Supported native executable: Metro Redux Windows x64 1.0.0.3, SHA256
`183EF65212E351C55A2832C3F3C8B04616B153697913D33B1E27683163F14E15`.

Installed cleaned release DLL:
`1DF7CE8EB5B2F32FE611E55DFD43C52C79BB28A3BAA363278B0FC83CF998B0AE`.
Matching PDB:
`3C12F267C46A0D4EB8017A31613237C962845DC05A4010C4DD89B07F343D9F4E`.

The immediate real-headset-verified parent DLL is
`185C802D5A83733DEA9EB1B1F476AA2C652B0CB5BA4700A15600319A80C6A026`,
with PDB `58D84F8DB82042EFA193D3F2462328E210250E35B207DA6E89C6D72D64D47E48`.
The user confirmed Riga and Church are fixed. Keep that verified parent for
regression recovery; the cleaned release was checked offline and was not given
a separate new headset acceptance claim.

Local package: `Builds/release-closeout-20261005/`. Its baseline preserves the
185C DLL/PDB, installed settings, changed/untracked sources, file hashes, Git
status and the pre-closeout diff. The pre-closeout tracked base is `daf677b`.
Together that commit, diff and untracked source snapshot reconstruct the baseline.
The closeout receipts identify installed binary hashes, asset hashes, archived
artifacts, validation and final Git commits. These private files are ignored.

Recovery: close Metro, restore the matching 185C DLL/PDB, restore the archived
body layout/grab-size/late charger-hand override files when recovering its exact
settings, and restore source from the corresponding baseline/history. Touch
restored source timestamps or rebuild to prevent stale diagnostic object reuse.
Restore the verified baseline immediately after a reported behavioral regression
and obtain new evidence before changing a nearby transform.

## Branch contents and acceptance

The branch contains the complete body equipment implementation and its essential
headers/tools, rather than only the final camera patch. Historical native asset
and interaction investigations remain as offline tools and notes; they do not
run inside the release DLL.

- Charger, modeled gas mask/damage/removal, filter with half-size reserve timer,
  syringe row/physical injection and closed lighter are user accepted. Body
  placement/grab-size controls and turning allowance remain intended user
  settings. Night vision uses the accepted temple gesture.
- Tikhar and Helsing support left-hand physical pumping. The Helsing acquisition
  covers the measured length of the pump. Non-pump palettes, holding hands,
  sights and child attachment instances retain their rigid weapon parent.
- Shared player laser ownership fixes attachment-local origins and keeps player
  holster/raise animation out of NPC ownership history. NPC handling is preserved.
  Depository face-fixed laser and pneumatic attachments were accepted by the user.
- Authored cutscene arm assemblies follow the validated current native inventory
  restriction, independently of camera ownership. The camera accepts validated
  native state 5 and first-person animation effectors scoped to the scripted hand
  assembly. Riga drinking and Church upward/turn camera are headset verified.
  Armory was privately checked as a working reference. Unlisted scenes are only
  covered when they use the same contracts; no whole-game guarantee is made.
- The shared equipment visibility correction was user accepted. Preserve its
  exact rendering/visibility boundary; do not reintroduce a per-level workaround.

Relevant subsystem notes: `HANDOFF_BODY_EQUIPMENT_2026-09-30.md`,
`BODY_EQUIPMENT_VISIBILITY_2026-10-01.md`, `PNEUMATIC_PUMP_2026-10-01.md`,
`HELSING_PUMP_2026-10-02.md`, `SHARED_WEAPON_LASER_2026-10-04.md`,
`PLAYER_LASER_OWNERSHIP_2026-10-04.md`, `CUTSCENE_OWNERSHIP_2026-10-05.md`
and `CUTSCENE_CAMERA_PITCH_2026-10-05.md`. Older pending statements in them are
historical and must be read with the later user acceptance/current handoff.

## Cleanup and embedded settings

The temporary charger right-hand chord and legacy controller weapon setup chord
were still enabled. They are now compile-time disabled, matching the already
locked charger assembly, lighter/flame, hand/watch and journal setup modes.
Advanced menu offsets and Body placement/grab-size editing remain available;
those are deliberate user customization features, not temporary test controls.

The latest installed filter and lighter body placements differed from September's
embedded defaults. All five current installed body matrices are now compiled in
exactly, without estimating or rounding transforms. Independent approved fixtures
verify all 60 placement floats, 15 grab-size floats and 6 late charger-hand floats
as identical IEEE float32 values. Grab sizes and late charger-hand defaults already
matched the installation; their redundant files were archived. Eleven weapon
profiles, 82 viewmodel mesh identifiers and existing hand/watch/journal profiles
were already embedded and their guard still passes. User overrides remain optional
where the existing product menus support them.

The accepted renderer, pump, laser and cutscene arithmetic was not changed by
closeout. `HackerContext.cpp` matches the accepted parent snapshot. Production
changes relative to that parent are the locked setup switches, exact body default
data and reproducible x64 Release feature defaults. No additional frame queries,
scans, allocation, logging, surfaces or GPU/vendor-specific path was introduced.
The release audit checks 36 forbidden development markers/messages and positive
equipment resource markers. General bounded compatibility reporting and optional
user performance UI remain existing support features.

Archived 163 files and 11 capture/performance directories from the live game tree:
calibration overrides/backups, diagnostic requests/reports, crash and shader
captures, duplicate exports, FrameAnalysis captures and prior performance output.
Archive root:
`H:/Games/Steam/steamapps/common/Metro 2033 Redux/.metro-vr-private-evidence/release-closeout-20261005/`.
Archives preserve rollback evidence and disk contents; no user videos were moved.
All 88 required equipment runtime assets were hash-checked unchanged afterward.
The game configuration, menu settings, saves, native audio and normal OpenVR/
SteamVR settings were not changed in this closeout. Metro and SteamVR were not
launched and remain closed. Do not reopen SteamVR after completion.

## Build, package and verification

A plain `Release|x64` or `Zip Release|x64` now defaults to
`MetroVisualEquipment=true`, `MetroGasMaskVisual=true`, with harness, captures,
charger/healing/crash/pickup traces false. Explicit overrides are for separate
development builds. Prior default builds silently omitted equipment; this default
property correction prevents that known regression.

```powershell
msbuild ThirdParty/3Dmigoto/StereovisionHacks.sln /t:DirectX11 /p:Configuration=Release /p:Platform=x64 /m /v:minimal /nologo
python Tools/audit_equipment_release_binary.py ThirdParty/3Dmigoto/builds/x64/Release/d3d11.dll
./Tools/run_tests.ps1
```

Passed: x64 Release build; 36 binary boundary checks; 36 C++ test executables;
7 Python integration/default guards; Steam/Epic discovery tests; town camera,
native camera release and VR menu guards. The renderer tests check stereo pixels
and state restoration on hardware and WARP. The layout test checks 42,336
components, ownership, cancellation, atomic save/reload/backup and malformed file
handling in an isolated directory. The stale filter mock was updated to the
current contact API and actual shared grab geometry; its 83 interaction checks
now pass. Production filter code was not changed to repair the test.

Captured replay checks also pass: 7,984 Tikhar/Helsing attachment cases, 4,306
emitter/eye cases and 358 player laser beams with 356 exact owner matches, including
three far-animation matches and NPC/lifetime negative controls. Replays use private
datasets under `Builds`; raw captures are not committed. The older aggregate
native-only guard cannot complete because `Tools/observe_native_look_state.py` is
absent in the public checkout. Do not report that aggregate guard as passed.
Existing Nektra missing-PDB linker warnings are unchanged. No new runtime visual
test was performed for the cleanup. Real AMD/headset coverage and measured
frame-time cost remain incomplete; WARP and policy checks are not substitutes.

The packager now requires the explicit 88-file runtime asset list and audits the
DLL. It packages immutable mesh/material/shader/pipeline data while excluding
captures and personal calibration overrides. These resources remain separate
runtime assets by the existing renderer contract; embedding calibration does not
make the DLL a complete installation by itself. Game-derived binary data is not
committed to public Git. The local staging package was generated successfully and
its manifest/payload verified; it was not installed on a clean machine or published.

The custom healing cue additionally depends on installed `content.vfx` and
`content_vr_injection.vfs0`, not only on DLL rollback. Preserve the September 29
candidate-13 audio receipt. Expected catalogue SHA256
`9D35EB66C2137EA03ACA936E2CA99C5FB0D6DFFB1BAB04D9E36C1DA77242C7DA`,
audio archive SHA256
`A3349AD7F0F2D741ACBF83373DEF3A7D6C62F077640B0BEF1BBE4A51D0287AC1`.
The generic staging installer does not reproduce that catalogue patch. Handle it
as a separate supported-game patch when preparing a public release; do not ship
the user's full game catalogue. No public release was requested here.

## Next work

There is no outstanding calibration, pneumatic attachment or Riga/Church fix.
Observe any new exception during ordinary play and trace its native ownership
against the accepted baseline. Avoid per-scene lists, guessed camera transforms,
global late-hand changes, extra render surfaces and repeated speculative builds.
The user's standing usage rule is to stop below 15 percent weekly remaining unless
they explicitly override it. Prefer existing read-only/private-runtime tooling
for new investigations, preserve saves/settings, and use the computer-use skill
for UI work when needed. Do not start another test run or reopen SteamVR merely
because older notes describe one as pending.

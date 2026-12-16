# Metro 2033 Redux VR | Beta 7 to Beta 8

**December 14, 2026, Chicago time.** Beta 7 is public. The next development
cycle has no assigned fixes yet. Start by reading Dustin's new request.
The reports below give context for triage. They are not a backlog to implement
without direction.

## Start the next chat here

1. Work in `D:\Projects\Metro2033ReduxVR-Public`. Read the current global
   and [project instructions](../AGENTS.md), then the
   [maintainer handoff](MAINTAINER_SUPPORT_HANDOFF_2026-12-07.md#current-local-work).
   Use the [Beta 7 changelog](RELEASE_NOTES_BETA_7.md) and
   [player guide](../Packaging/Tester/README.md) for the shipped behavior.
   Older handoffs describe earlier builds. The active target is Windows x64
   **Legacy 1.0.0.3**, Steam and GOG. Next-Gen remains parked.
2. Check Git status, the current branch, local and remote main, and the
   peeled Beta 7 tag. At closeout all three revisions agreed. No Beta 8 branch
   was created. The local publication note, this handoff and its index entry
   postdate the release. Preserve these documentation edits when branching.
   Review any additional changes before proceeding.
3. When Dustin asks to start Beta 8 work, use the existing checkout and
   create `codex/beta-8-work` from verified main if that branch is still free.
   This is a suggested name. If main has advanced, inspect the intervening
   commits first. Keep the Beta 7 branch, tag, artifacts and recovery copies.
4. Recheck storage, active game and VR processes, the installed files and
   the current save before running anything. At 22:01, Metro and SteamVR
   were closed. D had about 9.8 GiB free and C about 34.7 GiB. Packaging
   previously required over 8 GiB free on D. Keep agent-controlled output,
   including temporary directories, under `D:\Projects`. Preserve
   `Builds` even though Git ignores it. It contains unique inputs and evidence.

Read-only starting checks in PowerShell from the project root

```powershell
git status --short --branch
git log -3 --oneline --decorate
git rev-parse HEAD main origin/main 'v0.1.0-beta.7^{}'
git -c credential.interactive=never ls-remote origin refs/heads/main 'refs/tags/v0.1.0-beta.7*'
Get-PSDrive C,D | Select-Object Name,Free
Get-Process metro,MetroVRPractice,vrserver,vrcompositor -ErrorAction SilentlyContinue
```

Previous permissions covered specific private tests and publication of
Beta 7. Follow Dustin's current desktop rules for new launches. Keep his
sessions intact. Use per-application mute, isolated profiles and copies of
saves for agent tests. For a requested live named save, use the established
native save procedure in AGENTS.md. A copied autosave is a different artifact.
Use the VR Modding Playbook where applicable and observe the weekly usage
stop below 15% remaining.

## Published and installed baseline

[GitHub prerelease](https://github.com/D-Rey86/Metro2033ReduxVR/releases/tag/v0.1.0-beta.7)
 · [Player ZIP](https://github.com/D-Rey86/Metro2033ReduxVR/releases/download/v0.1.0-beta.7/Metro2033ReduxVR-v0.1.0-beta.7.zip)
 · [Tagged source](https://github.com/D-Rey86/Metro2033ReduxVR/tree/v0.1.0-beta.7)

| Reference | Verified value |
| --- | --- |
| Beta 6 parent | `5c9778ba8bd9f798f78c6cd5514843b43a931424` |
| Retained branch `codex/beta-7-work` | `cf02210f1591ea56f8cd2da2c911d6df8d4d3ecf` |
| Main merge and peeled tag | `2be998b9699992501a144667e98b07a741e7b244` |
| Annotated tag object | `18cf9cfbd4785638a7066235acee3af89dca49ef` |
| GitHub release and asset IDs | `482643889` and `883120389` |
| ZIP size | 285,623,487 bytes |
| ZIP SHA-256 | `8e1d38f63a66cedaa6892f863d94f69002b321fc35f38ff1b029ded0f2fd5578` |

Published at 21:42 Central as a prerelease with Latest off. The public page,
release body, source and full unauthenticated download were verified. A
Discord announcement was drafted only. The live Send Logs receiver was
unchanged.

Local evidence directories under the checkout

| Folder | Purpose |
| --- | --- |
| `Builds/beta-20261214-v0.1.0-beta.7` | Published ZIP, checksum, extracted files, verification.md, matrix.md, package-verification.json, github-publication.json, public-verification.json, final-receipt.log and release scripts |
| `Builds/beta7-reports-20261214` | Final scope23 binaries, rollback, launcher builds, private simulator runs, round, night204, menu-help and minidump evidence |
| `Builds/beta7-20261214` | Initial Beta 6 comparison, scope timing, practice persistence and mounted trolley work. Start with verification.md |

Ordinary Steam at `H:\Games\Steam\steamapps\common\Metro 2033 Redux` has
**scope23**, installed at 21:07. Its runtime and retail launcher match the
public package. Ordinary GOG was untouched. The separate developer launcher
is in `Builds/dev-save-picker-20261127/installed/Steam`.

| File | SHA-256 |
| --- | --- |
| Steam metro.exe | `183EF65212E351C55A2832C3F3C8B04616B153697913D33B1E27683163F14E15` |
| GOG metro.exe | `1C67EA9FB9B13B5A17440535AC547C363EE9C9A3629BCC5870ACC3829D2B5A3F` |
| d3d11.dll | `F43738DE5F279914F9EA40524B7BA19991EBB6F7F2F3375B25C5B25FAF0A6888` |
| d3d11.pdb, private | `34E0ADA84B856DFCE8841A7879B613CC75914FA5479A44E37E1E0A20B43F6168` |
| Metro 2033 Redux VR.exe | `653E919D916DBC89AEFB1C8C5B9CCD1F8480D4591EA8BABFE2E247DD0E1FAE78` |
| Metro 2033 Redux VR Dev.exe, private | `DE160A19D727FEEB3BA59FED61C1EDB8B4AF235B380D4D7B36C9A9560FE6DA35` |

At handoff, all 358 installed payload files, four installed/backup pairs,
nine settings paths and both Frontline save files matched the receipts.
Ordinary Steam was OpenXR, True Stereo, 2× scale, right dominant, sticks
unswapped, seated, collision off, manual reload on, button-only on, Head Bob
100%, Follow Cam and OFXR off. These are personal choices. The button-only
option defaults off. No new personal calibration values were found during
release cleanup. Preserve existing offsets, layouts and saves.

**Recovery only.** In `Builds/beta7-reports-20261214`, inspect
`installed-steam-F43738DE-rollback/receipt.json`. With Metro and both
launchers closed, `./release-deploy.ps1 scope23 Rollback` restores **scope22**
and its matching binaries. That predecessor lacks integrated minidump capture.
For a future candidate, take a fresh backup of the then-installed build.
The old script pins scope22 as its pre-install baseline. Reusing it unchanged
would check against the wrong files. Use the extracted public manifest for
release identity, since the intermediate scope23 staging manifests inherited
older release metadata.

## What shipped and where to look

Renderer paths below are relative to `ThirdParty/3Dmigoto/DirectX11`.
The dated evidence folders in this section are under
`Builds/beta7-reports-20261214` unless otherwise indicated.

| Area | Behavior, code and regression checks |
| --- | --- |
| Main menu and story camera | The title desk follows Metro's turns and tilt while the headset can look freely. This works independently of the scripted scene choice. Follow Cam is the default for new or reset settings. Preserve explicit saved choices. See VRPose.cpp, VRMenu.cpp and round/results.md. |
| VR Menu | Presentation order is separate from stable command IDs. Reset stays last. VRMenu.cpp/.h and NativeVRGameplayPrompt.inl pair the focused title with help below Back and scale restart notices with the notebook. Check title, direct Reload, pause and scrolling. The width guard covers 76 descriptions plus the range exit variant. See menu-help/results.md and Notebook.html. |
| Settings persistence | VRMenu.cpp, PracticeChapterProtection.inl and PracticeRangeNative.inl handle file replacement and practice transitions. Seven preferences survived a practice round trip and relaunch. A locked file preserved the old bytes, displayed a failure and allowed retry. The standalone practice helper was not separately retested for that scenario. |
| Journal | Objectives stay on page 1 and reserve ammo on page 2. Trigger on the holder switches pages. The selected page survives returning the book, stowing the pack and swapping hands within the session. Restart returns to objectives. See BackpackInput.inl, BackpackAmmo.h, BackpackJournalInk.h and NativeBackpackObjective.h. Defense had nine objectives. Scope13 supersedes scope12's reset-on-stow behavior. |
| Controller Calibration | Both physical sides and support-hand selection are supported. The outline shows the tracked grip. A freezes and a second A saves the aligned pose. B cancels. Fine adjustments autosave after a second. The old Save rows were removed. A retry appears on failure. Keep early wrist, later wrist and palm data distinct. See CalibrationRows.h, ControllerCalibrationGuide.h, WristCalibration.h and VRMenu.cpp functions SaveSettledFits and UpdateCalibrationPreview. |
| Controls and launcher | Button-Only Open / Close is optional. Swap Sticks is independent of handedness. The launcher text describes the action of changing the checkbox. The launcher shows Beta 7 and Support My Work. See Tools/VRLauncher/Launcher.cpp, LaunchSettings.h, VRTips.h and VRWelcomeDraw.h. Diagnostics is page 41. |
| Magnified rendering | PipScope.h and HackerContext.cpp reuse each eye image. Sharp and the selector were removed. The obsolete key is ignored until settings are rewritten. In the matched Frontline comparison, typical game-frame intervals fell from about 40 ms to 9.7 ms, with reduced fine detail. These are host samples from the earlier comparison, not headset FPS or GPU timings. |
| Night vision | A solid lens fill still showed the disk. Changing the depth over the visible lens isolated the cause while stencil stayed unchanged. See night204/results.md and Frontline.html. Nine simulator cases covered the 2× Frontline setup. Separate 4× campaign, fog and transparency checks remain unverified. |
| Trolley Combat | MountedTurretNative.h and NativeMountedTurretRuntime.inl synchronize input and visual camera timing, including the shared AER camera. See the first verification.md in Builds/beta7-20261214. Keep this separate from the first scripted Chase ride. |

## Crash capture and support

- **Capture is automatic.** VRPose.cpp calls MetroCrashDump::Install once
  in EnsureInitialised. Look for `crash_capture=ready` in the compatibility
  report. The worker waits on an event. There is no frame loop for capture.
  The filter tries to save one bounded dump beside metro.exe as
  `MetroVR-last.dmp`, then forwards to the previous handler. A failed write
  preserves the last good dump. A stale dump can describe a different session.
- **Sharing is optional.** Tools/VRLauncher/CrashReport.h validates the marker,
  size up to 4 MiB and age up to 14 days. LogBundle.h includes a text summary
  when available. The checkbox starts unchecked. The live receiver takes
  text only. Checking the box keeps a local `-private.zip` under `vr_reports`
  and sends the text fallback. LogUpload.h and LogUpload.gs contain the
  capability check and server implementation. Publishing source did not
  deploy the service. Do not change the live service or transmit reports
  without specific authorization. Memory dumps can contain personal data.
- **After a crash**, ask for the time, checkpoint, exact action, build and
  Send Logs reference. Compare the dump timestamp and module offset against
  the matching build and symbols. For a Beta 7 renderer fault keep scope23's
  PDB. Windows event history missed known crashes. Steam exit codes and the
  last sparse interaction log line alone cannot establish a cause.
- The synthetic harness in the release folder's `crash-check` verified source
  resolution, chaining, blocked-writer timeout, filtering and report fallback.
  The nine release runs logged one successful installation each. No deliberate
  real-game crash or live upload occurred. Early crashes, caught exceptions,
  freezes, forced exits and filters replaced after startup can leave no dump.
- For input issues choose **Diagnostics → Input and tracking** before Play.
  In **Options → VR Menu → Controls**, start capture, resume, reproduce,
  stop capture and wait for Saved. For pacing use a separate **Frame pacing**
  launch, select **Capture Now** and resume for ten seconds. Open Diagnostics
  Folder contains the corresponding CSV. Review all evidence privately.

## Open reports and useful next evidence

These are scoped leads if Dustin requests more work. Preserve the distinction
between a confirmed cause, a separate defect and an unsuccessful reproduction.

| Report | Last finding | Useful next check and acceptance |
| --- | --- | --- |
| Physical turning feels jerky while walking | No large trajectory jump reproduced. Trials 093026, 093149 and 092900 measured about 11, 22 and 33 ms between game updates with generation off, 2× and 3×. Dustin also could not reproduce it at 3×. No global steering change. | Compare the same physical turn with fixed refresh, scale and collision on the affected VDXR setup. Collect pacing and input separately. Compare tracked yaw, actual displacement and delivered frames. See VRPose.cpp Hooked_DirectMovementHeading and verification.md. |
| Left-dominant diary and locker interactions | The fresh-start diary failure was not reproduced. A distinct stale pause state after calibration and an extra 9–15 cm approach gap with collision off were fixed. See ImmersivePickupNative.inl and VRPose.cpp. | Compare a fresh start with a post-calibration return, both hands and both collision settings. Record grip edges, hand availability and pose age. Confirm collection and normal reach without weakening other collision boundaries. |
| First trolley rescue in Chase | Failed transfers showed no corresponding pickup request or captured rejection. Disabling immersive pickups alone did not resolve it. The stock comparison never passed its opening prompt. No proven script cause. | Pair a successful and failed rescue from the same checkpoint. Compare the scene trigger and transfer timeline through the next checkpoint. See trials 101324, 102508 and 102851. |
| Frontline intermittent VSV interaction | A startup view facing the wall lacked a rendering stage. A measured fallback in NativeChargerCoordinatorProbe.inl initialized the missing stage in trial 133604. The reported intermittent symptom remains unconfirmed. | If it recurs, capture the initial view and state before reloading. Compare startup and the normal rendering path against round/results.md. Avoid attributing every intermittent failure to the fallback. |
| Dry Station crash | The November 25 **Ladder Issue** bookmark is in l11_dry near Bourbon's door. Three matched Beta 6 runs completed. A fourth timed out with the game still advancing. Dustin also had no crash. The earlier backpack log endings did not prove a cause. | Prefer a matching Beta 7 dump, exact time and module offset. Preserve the distinction between Dry Station, the earlier Dead City report and the separate Hunter intro report. Dustin stopped the general Dead City investigation. Do not resume it without a new request. |
| Intro to Hunter | Two logs stopped near 53 seconds after cinema exit. Earlier simulator replays on Beta 6 and a Beta 7 candidate continued into gameplay. | A timestamped fault or affected-runtime trace across the transition is needed. A short log is insufficient to identify a crash. |

Desktop mirror cropping and incomplete ultrawide checks were explicitly
carried through **Beta 7**. Revisit the project release criteria for the
next beta. Other limits include AER lightning differences, visible model
edges in Free Look, OFXR artifacts and reports of a SteamVR black screen
after the intro. Neural Rendering VR Frame Generation doubling and the
deferred graphics presets remain parked under AGENTS.md.

## Build, test and release trail

1. Read [BUILDING.md](../BUILDING.md). For the tested x64 Release workflow
   inspect `Builds/beta7-reports-20261214/build.ps1` and
   `Tools/VRLauncher/CMakeLists.txt`. Keep private symbols with each exact DLL.
   Use a fresh output folder and inspect all hard-coded paths, build hashes
   and version strings before adapting a historical script.
2. Run `Tools/run_tests.ps1` and `Tools/verify_vr_menu_revamp.ps1`. The
   release passed 110 C++ tests and the other public-source checks. The
   equipment audit checked 52 embedded resource hashes and excluded 56
   development identifiers. Native menu and range archives remain external.
3. Test the affected features and likely regressions per AGENTS.md.
   The **final package** checks covered the menu and startup paths on both
   stores × both runtimes × True Stereo and AER right-dominant, plus Steam
   OpenXR True Stereo left-dominant. See `matrix.md` and
   `menu-help/release-cases.json`. GOG trial 213558 and Steam trial 213804
   covered welcome, title and pause tip 41 and movement. Exclude 213443.
   The old runner appended a duplicate Head Bob key. The corrected private
   runner replaces the existing key once. These samples do not establish
   hardware comfort, continuous flicker-free rendering or full gameplay coverage.
4. Install verified local candidates with fresh reversible backups under
   Dustin's rules. Keep personal preferences separate from test overrides.
   Recheck the installed payload, rollback pairs and unchanged settings and
   saves after tests. Never deploy from a timestamp alone.
5. When asked to prepare a release, follow the established local merge and
   exact-commit packaging process. Review the Beta 7 `stage.py`,
   `assemble.ps1`, `make-and-verify-zip.py`, `audit.py`, `verify-installs.ps1`,
   `upgrade.ps1`, `upgrade-gog.ps1`, `smoke.ps1` and `final-receipt.py`.
   Beta 7 had 373 ZIP members and 358 payload files. Only the renderer and
   retail launcher changed from Beta 6. Recalculate the expected differences
   for the next release. Include matching open source, licenses, dependencies,
   installer and complete manual install and removal instructions.
6. Keep private artifacts, dumps, PDBs, developer executables, saves and
   attachments out of release files. Verify the extracted ZIP on clean
   Steam and GOG fixtures and test upgrading from Beta 7. Update the
   maintainer handoff and local verification record while working.
   Publication needs separate authorization. The prior workflow pushed
   main and the annotated tag together, verified the draft asset before
   publishing, then streamed the public download to verify its SHA-256.

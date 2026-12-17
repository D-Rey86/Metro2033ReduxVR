# Unified hand calibration · December 15, 2026

Local branch `codex/unified-hand-calibration` from published Beta 8, `8c752d56d808bd5cbf843a1e3f95ca4cd78fb171`. No public release. This document covers the Legacy mod only.

For the December 16 replacement build, actual contacts, test limits and current rollback, see [the scope28 handoff](HAND_CALIBRATION_IMPACTS_2026-12-16.md#installation-and-rollback). The installation described below is now the previous build.

## What changed

In a level, open Calibration and select **Calibrate Left Hand** or **Calibrate Right Hand**. Use an empty hand or a one-handed hold. Switch with the left stick before freezing. A freezes, then A saves or B cancels. **Preview Hand Fit** and the six fine adjustments per physical hand use the same values. See the [player guide](../Packaging/Tester/README.md#vr-controls).

Beta 8 stored one correction relative to the controller aim and two relative to the palms. Copying numbers between those spaces could rotate around the wrong axes. Even the old converted copy only synchronized one edit. The branch stores one rigid adjustment for each physical hand, independent of dominance. Existing differences in Beta 8 starting poses are deliberately preserved. Native animations and poses can still differ. **Reset Hand Fit** starts both hands from the embedded defaults.

- Under `ThirdParty/3Dmigoto/DirectX11`, `HandCalibration.h` applies the physical palm edit to the base model in its own coordinate system. The identity path keeps the old transform. Saving solves the reverse transform using the frozen reference. The file records the named runtime frame, with fallbacks for drivers lacking a palm pose.
- `ControllerGripCalibrationRuntime.inl`, `SharedWeaponCalibrationRuntime.inl`, `NativeWeaponPoseRuntime.inl`, `ControllerWeaponMount.h` and `VRPose.cpp/.h` connect the guide, freeze, save, empty hand, rendered mount and in-game direction. Cache invalidation follows fit changes. No new input polling or diagnostic raycasts are needed.
- `VRMenu.cpp`, `HackerContext.cpp`, `CalibrationRows.h` and `VRTips.h` cover both menu paths, preview and instructions. The two hand actions are 316 and 325. Preview is 317. The slider ranges are 307–312 and 318–323.
- Preserve `vr_weapon_aim_v1.txt` and `vr_empty_hand_fit_v1.txt`. They supply the legacy bases. New edits use `vr_hand_fit_v1.txt` and a temporary file for replacement. Reset marks the legacy bases as ignored and leaves the old files on disk. Beta 8 ignores the new file.
- Tests are in `Tools/test_controller_calibration.cpp`, `test_controller_weapon_mount.cpp`, `test_vr_tips.cpp` and `verify_vr_menu_revamp.ps1`. Include the new header when committing.

## Why the separate sighted experiment was rejected

The game can enter sighted mode even with the virtual hand off-center. Matching the in-game direction does not imply that the displayed beam and the shot start at the same point. A deliberately off-center test showed about 10.8 cm separation before an edit and 13.7 cm after it. That was a diagnostic setup, not a measurement of a centered reticle or a target impact.

Dustin approved testing the existing hip correction during sighted play. Isolated Steam OpenXR True Stereo trials used the same saved adjustment, two centered right-eye poses and three shot events per pose. The dot was visible at pixels (359, 345) and (358, 323). Values below are median offsets in mm between the in-game start line and the right-eye sight line, prior to random spread.

| Trial | Code path | Perpendicular gap for both poses | Vertical component for both poses |
| --- | --- | --- | --- |
| 214212 | scope14, original sighted behavior | 30.288 / 30.289 | −1.082 / −0.503 |
| 214330 | scope15, experimental change | 103.659 / 97.565 | −101.379 / −95.955 |
| 220118 | scope16, original behavior after restart | 30.264 / 30.259 | −1.087 / −0.505 |

The roughly 30 mm remaining separation is mainly horizontal, consistent with the simulated right eye being offset from head center. The experiment introduced a large vertical error and was reverted before scope16. Never install scope15. Actual outgoing directions were checked separately against the calibrated orientation and the game's own spread. No inference about exact damage or impact coordinates follows from these measurements.

Close cover at the Dead City door used trials 213905, 214448 and 220255. The final run produced nine hip and nine sighted events. The maximum forward displacement of the hip correction was under 0.003 mm. Sighted origin stayed at its original value. Render and game events can occur on different frames during the near-wall animation, so use the time-matched snapshot to verify alignment.

## Verification

Local evidence lives under `Builds/calibration-20261215` (trial folders ending in the IDs below) and `Builds/unified-20261215` (reports, layouts and baselines). All gameplay runs used muted isolated simulators. Scope16 passed all 113 C++ tests and the self-contained public-source suite, including 96 runtime aim fixtures and 202,176 barrel, support and scale combinations. Also passed menu checks, the 52-resource hash audit and the binary diagnostic boundary check. Release build probes ran externally. The isolated rollback rehearsal confirmed that an unexpected symbol file blocked replacement and that the known pair could be restored twice.

Restart 220118 loaded the exact file from 215043. Verified both sighted and hip events, switching hands, cancel without changing the file, preview, simulated write failure, retained frozen state, successful retry and reset of both hands. The failure was injected in the isolated copy only.

Legacy migration 220407 started with unequal Beta 8 fits, including an actual saved aim file from trial 213527. Edits to each hand, holster, redraw, support grip and both game modes passed. The original two files were compared byte-for-byte afterward.

Firing Range 220601 loaded the saved fit from 215043 on Steam OpenXR True Stereo, right dominant. All 21 selectable laser combinations across 12 models ran through both game modes. The 133 game events include multiple events per trigger. Verified the active slot and attachment, current beam generation, original spread when applicable and the separate projectile path. Sighted starts stayed unchanged. The maximum difference between the tracked direction and the recent beam was 0.0052 degrees. All 42 stereo pairs had distinct nonblank views. See `range-results.json` in the reports folder and `united-range-audit.py` and `united-range-images.py` in the trial workspace. The isolated range fixture supplied ammunition automatically. Manual reload behavior was outside that check.

## Simulator matrix

All nine rows used the same scope16 DLL with isolated Steam or GOG profiles on the NVIDIA test machine. Verified the actual executable, selected runtime, render mode, handedness, muted audio and unchanged profiles. In every row the simulator exercised both physical hands. Checks included the actual menu and guide, freeze and save, holstering, empty-hand adjustment on each side, fine adjustments, redrawing and engaging and releasing the support grip. Checked both eyes at successive stages and measured in-game events before calibration, immediately after saving and after redrawing. The extra left-dominant run used Steam OpenXR True Stereo.

| Trial | Store | Runtime | Rendering | Dominant hand | Hip events | Sighted events | Maximum paired hip gap in mm |
| --- | --- | --- | --- | --- | ---: | ---: | ---: |
| 215043 | Steam | OpenXR | True Stereo | right | 8 | 9 | 0.021 |
| 215243 | Steam | OpenXR | True Stereo | left | 9 | 9 | 0.014 |
| 215439 | GOG | OpenXR | True Stereo | right | 9 | 9 | 0.015 |
| 215645 | Steam | OpenXR | AER | right | 9 | 9 | 0.020 |
| 215839 | GOG | OpenXR | AER | right | 9 | 9 | 0.016 |
| 220936 | Steam | SteamVR | True Stereo | right | 9 | 9 | 0.731 |
| 221206 | Steam | SteamVR | AER | right | 9 | 9 | 0.023 |
| 221440 | GOG | SteamVR | True Stereo | right | 9 | 10 | 0.018 |
| 232534 | GOG | SteamVR | AER | right | 9 | 9 | 0.105 |

Across these rows, 80 hip events and 82 sighted events passed. The largest angular difference from the game direction expected with the measured native spread was 0.0000106 degrees. All sighted starts were unchanged. The largest hip gap against the previous rendered frame was 8.888 mm. The table uses the paired view and eye offset at the end of the actual game correction. The older asynchronous diagnostic can combine different eyes under AER, producing an apparent separation close to the interocular distance. Retain the original numbers for comparison. See `united-final.py`, `united-stats.py`, `united-eye.py` and the reports `results.txt`, `trials.json` and `sight.txt`.

The early SteamVR setup trial 214603 assumed the OpenXR head height. The private pose driver actually supplied 1.73 m. The revised probe measured the tracked pose and the in-game contact position before testing grip. The early setup run is excluded.

These are simulator checks and sampled stereo captures. A physical headset, AMD hardware and ongoing frame-by-frame visual stability were not verified in this pass. Physical fit, eye preference and perceived alignment still need a headset check. Release-only display resolution and packaging checks remain separate.

## Expanded Firing Range comparison

Dustin requested explicit coverage with and without lasers and with the other attachments. Steam OpenXR True Stereo, right dominant, isolated RTX 5070 Ti. The comparison ran scope16 with default fit and again with the exact saved file from 215043, including nonzero translation and rotation. The game reported its active model, fitted part IDs, mode, rendered mount and outgoing event. All 14 models, all 93 menu entries and 66 distinct loadouts were represented. This covers individual entries in combinations, not every possible permutation. Every row below passed.

| Selection | Loadouts | Default events | Calibrated events |
| --- | ---: | ---: | ---: |
| No laser, hip | 45 | 250 | 252 |
| No laser, sighted | 45 | 258 | 275 |
| Laser, hip | 21 | 90 | 92 |
| Laser, sighted | 21 | 94 | 94 |

All 132 paired comparisons had identical active attachments and modes. The maximum first-event difference between the calibration transform prediction and observed direction was 0.004891 degrees. The maximum change relative to the moving in-game model was 0.003336 degrees including later events. Comparing later shots against a stationary first-frame reference instead would include real animation. For example, the view moved 0.09022 degrees in p4_0 between frames 6770 and 6780. The change relative to that frame's model was about 0.000001 degrees. Each normal event was also checked for the original game spread. The alternate release path was checked independently.

The original game starting point remains in use when sighted and when no current tracked beam is available. Only tracked hip events with an active laser use the existing lateral correction. This verifies that the hand adjustment carries through to direction without changing those rules. It does not guarantee that every mark on a target will coincide with a visible dot. Shot spread, stereo eye offset and near geometry remain relevant.

Evidence in the trial and report folders above:

- 233719 supplied the calibrated projectile comparisons. Default trials were 233058, 234436 and 235110. 234838 and 235110 supplied the continuous effect with a sustained input. Active effect frames matched the rendered body and parameter frame in both modes. The 515 calibrated projectile events and 198 continuous events total 713.
- 234838 also sampled both eyes at two additional near-center sight poses each for stock, magnified, reflex, night vision and night vision with a laser. All 20 extra events were in sighted mode with unchanged starts and expected directions. The range interaction prompt partly covered some views. No claim that each optic was individually centered or that a decal was measured.
- Exclude attempt 232814, where a diagnostic symbol was inlined. The corrected external probe observes the shared direction call directly. A fixture refill in 233058 used an incorrect capacity for slot 6. The probe now uses the observed two-count refill. Short pulses on the continuous item produced no events, so the comparison uses the sustained input above.
- A model switch in 233058 exceeded the probe wait. The default fixture also stopped advancing while switching slots 8 to 9 in 234436 and the owned process was closed after the stalled test. Retained only verified earlier samples. The complete calibrated pass and the repeat in 235110 completed that switch. This did not establish the cause of the isolated stall. If it recurs, compare the release and candidate without external probes before attributing it to calibration.
- Audit scripts are `united-parts-check.py` with trial order 233058, 234436, 235110, 234838, 233719 and `united-report.py` with 235110 and 234838. See `parts-runs.json`, `parts-comparison.json`, `parts-audit.log`, `parts-verification.txt`. Failed or mismatched samples cannot count toward the matched totals. These diagnostics are outside the mod.

## Local installation and recovery

Installed December 15 at 23:54 Chicago time into the ordinary Steam Legacy folder. Only the DLL and local debugging symbols changed. The verifier confirmed all 358 files, 11 settings paths and both backups. Personal saves and calibration were preserved. No publication or merge. Launch when convenient to check perceived alignment on a physical headset.

| File | Installed scope16 SHA-256 | Previous Beta 8 SHA-256 |
| --- | --- | --- |
| d3d11.dll | B3F37C637A40AB8242E4AA25CA33EC741B192F013E1E2C90DEBF65BA1B4C2C79 | B752525B871F9C975F04B367EFFFA37AC28F5B2A38E3F95A9A7D8574AD3BE81D |
| d3d11.pdb | 9943A1D98DEB21AD5EEFE1B28BEE2FE4A7060DCFB2D0DA5BC8B8C51CC1DD50E7 | 2B9101147F9544AB05CDF8D1B7BCD22986EAB1A63608466648CB24EFAF0339EB |

Close Metro and its launchers before restoring. From `Builds/calibration-20261215`, use `united-scope16/Undo hand calibration.cmd` for guarded local rollback. Alternatively, after confirming the installed pair above, copy the two original files from `installed-steam-B3F37C63-rollback` to the Steam Metro 2033 Redux folder beside metro.exe. Keep the settings in place. The receipt is `installed-steam-B3F37C63-rollback/receipt.json`. Verification logs are in `Builds/unified-20261215`.

# Metro 2033 Redux VR | Beta 8 engineering and release handoff

December 15, 2026. Local release candidate for Steam and GOG Windows x64 Legacy 1.0.0.3. Next-Gen remains parked. Use [the player changelog](RELEASE_NOTES_BETA_8.md) for changes and [the beta guide](../Packaging/Tester/README.md) for installation, controls, updates and removal.

## Start here

1. Read [AGENTS.md](../AGENTS.md) and the [maintainer record](MAINTAINER_SUPPORT_HANDOFF_2026-12-07.md#current-local-work). The December 15 entries give the investigation history, including rejected builds. The [Beta 7 handoff](HANDOFF_BETA_7_2026-12-14.md) identifies the last published baseline, prior reports and release workflow.
2. The checkout is Metro2033ReduxVR-Public. Base main and tag v0.1.0-beta.7 both resolved to 2be998b9699992501a144667e98b07a741e7b244. The feature branch is codex/beta-8-work. Use the local main merge for the release source. The branch and merge trees must agree. Never package a dirty checkout.
3. Local evidence below is relative to Builds/. Use beta-20261215-v0.1.0-beta.8 as the release directory, abbreviated below as **release**. Its verification.md, commit.txt, package-verification.json, checksum and installer logs are the post-merge record. Read the actual files before relying on package status. The final commit and outer ZIP digest cannot be embedded in the source tree they identify.
4. Preparation is local. No GitHub publication, tag, receiver change or announcement is part of this handoff. Check the open release items below before publishing. Preserve active sessions, personal offsets, profiles, saves and the earlier releases.

## Exact installed candidate

The player accepted scope13. The release retains that renderer and changes the launcher version label. The ordinary Steam installation was checked at 18:31 local. Both launchers were rebuilt with the existing Visual Studio 2022 x64 Release configuration. The private launcher lives outside the game directory. Ordinary GOG was untouched.

| File | SHA-256 |
| --- | --- |
| Steam metro.exe | 183EF65212E351C55A2832C3F3C8B04616B153697913D33B1E27683163F14E15 |
| GOG metro.exe | 1C67EA9FB9B13B5A17440535AC547C363EE9C9A3629BCC5870ACC3829D2B5A3F |
| d3d11.dll | B752525B871F9C975F04B367EFFFA37AC28F5B2A38E3F95A9A7D8574AD3BE81D |
| d3d11.pdb, private | 2B9101147F9544AB05CDF8D1B7BCD22986EAB1A63608466648CB24EFAF0339EB |
| Metro 2033 Redux VR.exe | 00AF5B0972E318B6751B493786189138C14720D44FDF2A3DC94EF089421E1D0E |
| Metro 2033 Redux VR Dev.exe, private | 68A983C492E672CBBA2E9EECCC89006D79752583A55E9B2630FF9840FE705ECC |

**Recovery.** Close Metro and both launchers first. Keep the two different installed-steam-B752525B-rollback folders straight. In the release directory, release-deploy.ps1 scope13 Rollback uses the local receipt to reverse the versioned launchers and retain scope13. In calibration-20261215, the guide/Undo controller guide change.cmd helper uses its own receipt to restore scope12 with the previous outline. The prior release launcher hashes start 653E919D and DE160A19. Each older renderer receipt expects its exact successor. Never apply an old rollback over an unrelated pair. For a player rollback use the package uninstaller, retain settings, and reinstall the previous verified ZIP. The manual route is in the player guide.

## What changed and what to check

### Frame time and visibility

- **Repeated work.** NativeArmMesh.inl retains a successful exact fingerprint of a single eligible mesh pair across eye changes. Both lifetime tags must agree. Destination writes and command lists invalidate it. HackerContext.cpp and .h reuse eligible pixel shader bindings after checking the actual vertex stage. Unrecognized paths use the old handling. See amd-fixes-20261215/verification.md. Four repeated mesh readbacks disappeared at gameplay entry. Instrumented median vertex buffer work in Dead City fell from 0.944 to 0.322 ms on the integrated Radeon and 0.319 to 0.167 ms on RTX.
- **Right eye.** TwinEyeUpload.h compares the exact previous 208-byte object or 352-byte camera contents on the same private buffer and immediate context. Replacement, copies, writes, discards, replay and mode changes invalidate reuse. The dynamic buffer experiment was discarded. The integrated Radeon skipped about 46% of these uploads. Median time for this work went from 0.163 to 0.123 ms, with little change on RTX. See calibration-20261215/stereo205. AER retains its separate path.
- **World lists.** NativeVisibilityCoverage.h and .inl combine the runtime eye projections and the matched buffered camera. The side bounds include both eyes, head travel, roll and camera shake. Canted, unstable and unmatched inputs retain conservative bounds. Preserve the older CPU occlusion bypass. See calibration-20261215/visibility/verification.md. Dead City dropped from 5,248 to 4,955 median indexed draws, Polis from 1,688 to 1,637. The wide asymmetric 128° case kept its original coverage. These are draw counts.
- **Tessellation.** The assembler and MetroPatchCulling.inl apply a conservative bound only for a qualified Dead City surface. HackerDevice.cpp, HackerContext.cpp and MetroPatchVisibility.h check the shader, bindings, texture and per-eye projection. The bound allows curvature and displacement. Retained patches use the original factors. In calibration-20261215/tess/verification.md, none of 3,666 rejected-geometry draws produced clipped output. All 3,572 paired draws matched in clipper output and pixel invocation counts.
- **Interpretation.** The measured pair of surface draws fell from 26.43 to 15.20 ms on integrated Radeon and 0.556 to 0.363 ms on RTX. Whole-frame timings varied across launches. A short alternating Radeon replay improved 5.6% while a separate first pair got slower. Do not add overlapping GPU and CPU waits or extrapolate to an RX 7900 XT. The player's smoother Dead City run was an observation earlier in the series. No controlled discrete Radeon or physical headset performance guarantee.

### Hands and calibration

- CalibrationRows.h, VRMenu.cpp, VRPose.cpp/.h, ControllerGripCalibrationRuntime.inl and NativeWeaponPoseRuntime.inl separate gun, empty physical left and empty physical right. Each has three translation and three rotation rows. Old rows 306 and 313 remain retired. Command 316 enters alignment. Holster to align an empty dominant hand. Changing dominance moves the shared gun fit and keeps the empty offsets on the physical controllers.
- The optional vr_empty_hand_fit_v1.txt stores the extra two free-hand adjustments. A save uses the selected preview and the other hand's committed value. The legacy palm, wrist and gun files keep their own roles. Verify two consecutive saves, restart, cancel, failed write, retry and handedness before changing this code. A pre-release attempt overwrote the other hand. See calibration-20261215/verification.md and trial 083804.
- Command 324, Match Empty Hand to Gun, takes one current one-handed wrist pose. Displayed slider numbers can differ because the frames differ. It writes only the empty dominant side. It does not track future adjustments automatically. See calibration-20261215/inherit/verification.md for the −23° restart case, both layouts and independent edits. Sampled wrist errors were below 0.032 mm and 0.028°.
- ControllerCalibrationGuide.h and EquipmentGrabRender.inl orient the generic guide in named grip space with the controls toward −Z. The runtime pose, center and hand fit stay untouched. Raw device axes are driver-specific and retain the original outline. Tests now check handle direction, trigger, sides, scale and center. Both SteamVR Quest Plus models were measured. In calibration-20261215/guide/verification.md all 70 OpenXR candidate image comparisons favored the corrected projection. The old 14 favored the previous layout. The SteamVR AER initial preview in 164332 outlasted the simulated pose. Use held repeat 165003. Physical passthrough fit remains unmeasured.

### Other game behavior

- The main menu filter in HackerContext.cpp is restricted to the native title mode and measured draws. The torso can share a batch with another character. Keep that other instance. Both parts of the animated desk prop must be filtered. The pause screen and gameplay still show hands. See calibration-20261215/desk205/verification.md and the 1,091-draw replay.
- VRPose.cpp admits the full charger only for the verified tracked grab and equip caller. The game provides the actual item and gauge. No synthetic battery data is shipped. Private trials tested 99.4%, exactly full, partial charge, hand transfer and release. Use 091548 for the left-dominant transfer.
- The tracked hip-fire correction and separate Helsing release handling use a recent matching in-game laser reference. Sighted and no-laser samples retained their original behavior. Normal spread and nearby cover still apply. See calibration-20261215/range/verification.md and helsing/verification.md. The original 21 loadouts across 12 game models exposed two Helsing exceptions. Follow-up ran 63 releases across the simulator matrix. These were origin checks, not a promise about impact grouping.

## Verification and packaging

- The accepted DLL passed the eight right-dominant Steam/GOG × SteamVR/OpenXR × True Stereo/AER cases and a left-dominant Steam OpenXR True Stereo repeat. Both hands and eyes were sampled. Each feature also has its own earlier trial record. Do not claim every earlier interaction was repeated on the final ZIP. The private simulator and physical hardware are separate evidence.
- Tools/run_tests.ps1 passed all 113 C++ tests and the other public checks. Tools/verify_vr_menu_revamp.ps1 now checks 83 descriptions, all 18 unique axes and the matching action. The old total was 76. The existing width and glyph checks still apply.
- The PDB input audit matched all 433 retained local inputs. One transient linker file was already gone. Embedded checks cover 11 weapon profiles, 82 viewmodel meshes, hand, watch, journal, body placement, shoulders, grab sizes and charger defaults. All 52 reload resource hashes matched. The DLL audit excludes 56 development identifiers. Menu and range archives remain external. Avoid replacing the verified DLL from a build directory based on date alone.
- No personal offsets were promoted to defaults. Removed the temporary two-hand replay file after matching the recorded sample. The ordinary game had no new test fit or diagnostic override. Ten setting paths and all 358 installed payloads matched the installation receipt. Keep private evidence out of the ZIP. Normal crash reporting remains available.
- The package must contain the installer, uninstaller, manual instructions, licenses, matching source archives and all dependencies. Check for exactly 373 members and two changed payloads relative to Beta 7, the retail launcher and renderer. Verify clean Steam and GOG installation, old-version removal, upgrade, settings retention, manual restoration and stale drive discovery. See the post-merge verification record for actual results.

## Remaining release checks

Review the local verification record before a public release. Desktop mirror cropping and the standard, very low and ultrawide display matrix were carried through Beta 7. Follow the project instructions on release scope. Physical Quest 3 alignment, wide and canted headset movement, VDXR and discrete AMD testing remain distinct from the simulator results. Keep Neural Rendering frame generation and deferred graphics presets parked. Refer to the previous handoff for unresolved campaign reports. A new request or matching evidence is needed before reopening those investigations.

# Metro 2033 Redux VR Beta 13 engineering handoff

December 25, 2026 · Legacy · v0.1.0-beta.13

See the [player changes](RELEASE_NOTES_BETA_13.md), [install and removal guide](../Packaging/Tester/README.md), [trial ledger](MAINTAINER_SUPPORT_HANDOFF_2026-12-07.md#current-local-work) and [Beta 12 baseline](HANDOFF_BETA_12_2026-12-23.md).

## Source and recovery

The Beta 13 branch `codex/beta-13-work` began at `fab67f3`. Retain it after the local merge into main. Fast-forward `codex/1.0-work` to that merge so the height work is included when 1.0 resumes.

**Dec 25, Beta 13 published.** [GitHub prerelease](https://github.com/D-Rey86/Metro2033ReduxVR/releases/tag/v0.1.0-beta.13) · [Verified ZIP](https://github.com/D-Rey86/Metro2033ReduxVR/releases/download/v0.1.0-beta.13/Metro2033ReduxVR-v0.1.0-beta.13.zip). The annotated tag points to `738df0af92f38652101808e25536c95905d75887`. Public download verified against the staged 286,056,019 bytes and SHA-256 `319ef360b9c01b5f658fbdb632538442910fed692ee1c77d91331c804b6a5226`. Release notes and source tag matched. See Builds/beta-20261225-v0.1.0-beta.13/public-verification.json. Desktop mirror cropping and the resolution sweep remain open for 1.0.

| Item | Identity |
| --- | --- |
| Installed Steam and staged renderer | `BFB6721C2DC7605E0B2E1363F180E15D88791CAC3ED35F01512F4D7E7F91FE6D` |
| Private PDB | `7A04AECA40B699E6FD6A68F4BBADC25917DCF5A8BCC3A695CEB04672F042F4C3` |
| Previous local build c | `A70120BB8BF31823D5B9578D062EC0E7DAAD5E0BC19EA9A4D63E1B408B7546F8` |
| Public Beta 12 renderer | `875A2F3F51D02499B8D4C880ED2829BE2A88069D1AF949BC9953146387553D87` |
| Tested inputs | `Builds/calibration-20261215/scopeheight25d` |
| Rollback receipt | `Builds/height25/installed-steam-BFB6721C-rollback/receipt.json` |

The Dec 25 Steam install verified 358 payload entries, four installed and rollback files, and eleven preference paths. With Metro and its launchers closed, run `../height25/deploy-d.ps1 scopeheight25d Rollback` from Builds/calibration-20261215 to restore c. The ledger describes earlier rollback pairs.

## Implementation

VRMenu saves `height_offset_cm` and `crouch_height_offset_cm` independently. Missing keys default to zero. Controls defaults reset both. Native options 128 and 129 and the fallback overlay use the same settings. Keep the overlay display indices separate from native command IDs.

PlayerHeight.h and VRPose.cpp combine the normal offset and the button-crouch offset with world scale before the shared clearance sweep. Manual camera mode can persist while standing. The crouch adjustment follows the progress of the existing extra 18 cm drop, so standing, physically ducking and recentering do not acquire a new tracking origin. Scripted and mounted views retain camera ownership.

The Tikhar rigid tube path supplied eye-space coordinates to a later stage that applied view correction again. ManualReloadRender.inl converts the rigid transform back to submitted space first. A moving controller can hide that fault by following the misplaced target. Keep the fixed-input test.

## Acceptance evidence

The local evidence directory is `Builds/height25`. The 118 C++ tests, menu persistence and reset tests, and 744 simulated camera cases passed. The scoped live simulator checks used isolated GOG True Stereo profiles. Each cell includes movement, equipment, ammo pickup with each hand, mounted controls, manual extraction and separate R3 ejection where applicable, loading, cycling and firing.

| Controls | Crouch −40 cm | Crouch +20 cm |
| --- | --- | --- |
| SteamVR right | 61/61 | 61/61 |
| OpenXR left | 61/61 | 61/61 |

See `crouch-d.csv` and `index-d.txt` for run IDs. Staged ammo showed 60 cm of reach change at identical controller positions. Shambler pump attempts near a barricade missed with world collision active. Trials 174729 and 174852 measured collision at the original pose and succeeded after repositioning the gun in the same scene. Open-space tests also passed. The AKSU came from Firing Range slot 1, verified by weapon model. The mislabeled aksu-native save duplicates Bigun.

See `fixed-d.csv` for 30 normal-height comparisons. Replaying identical 0 cm controller paths at −30 and +30 cm passed across 15 configurations including the AKSU and quad Duplet. The largest vertical contact difference was 0.596 mm on Bigun. GOG OpenXR right True Stereo used collision off for this comparison. The crouch tests used collision on. No physical headset or full store/runtime matrix claim.

## Local staging and publication

Use `Builds/beta-20261225-v0.1.0-beta.13`. Only d3d11.dll changed in the 358-file runtime. All 444 project inputs recorded in the PDB matched. Check receipt.txt and package-verification.json for the merge ID, ZIP hash and installer results. Verify the embedded source archive and payload manifest both identify the clean merge. The source archive cannot include its own final ZIP digest.

For the next release, resolve the existing desktop mirror crop and verify one complete eye and menus in windowed and fullscreen modes. Check standard, very low and ultrawide desktop resolutions after restarts with headset settings, VR scale and SSAA fixed. Record internal sizes, both-eye sharpness and pause scale. These remain open from Beta 12.

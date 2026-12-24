# Metro 2033 Redux VR Beta 12 engineering handoff

December 23, 2026 · Legacy · v0.1.0-beta.12

## Local candidate and recovery

Start with the [player changes](RELEASE_NOTES_BETA_12.md), [installation guide](../Packaging/Tester/README.md), [trial ledger](MAINTAINER_SUPPORT_HANDOFF_2026-12-07.md#current-local-work) and [roadmap](../ROADMAP.md). The ledger retains intermediate hypotheses and superseded installs. The records below identify what shipped in the local candidate. Beta 11 remains the public download until publication is separately authorized.

Branch `codex/beta-12-work` began at `ac266f2`. Retain the branch and merge into main with a merge commit. Build the ZIP from that clean merge. The ZIP's source archive comment, payload manifest sourceCommit, local commit.txt and package-verification.json must agree. The working branch and merge should have identical trees. Do not change the public README link, tag, push or upload during staging.

| Item | SHA-256 or local path |
| --- | --- |
| Steam renderer and release DLL | `875A2F3F51D02499B8D4C880ED2829BE2A88069D1AF949BC9953146387553D87` |
| Private matching PDB | `2D53B3ECA8CF67A67611817FB94216FED956E5580AC72D91A311F851A9323AFC` |
| Immediate previous renderer | `3E7807835BC777E98F4F0447F078AF6BB15627F2BBE2B9CF96AD18BE3705B475` |
| Public Beta 11 renderer | `2546B69278FAC3D27C1D58EB4929E863AEABC7CDA45DD33AF9BCF3E857EDF6B6` |
| Tested release inputs | `Builds/calibration-20261215/scopehood23a` |
| Previous build and settings | `Builds/hood23/installed-steam-875A2F3F-rollback/receipt.json` |
| Staging and evidence | `Builds/beta-20261223-v0.1.0-beta.12` |

Ordinary Steam received the candidate on Dec 23 at 21:40. The game, launcher and private simulator were closed, Steam online. Eleven preference and calibration paths including absent files were verified. With the game and both launchers closed, run `../hood23/deploy.ps1 scopehood23a Rollback` from Builds/calibration-20261215 to recover scopeperipheral23c. Check the receipt and current file hashes first. Stop on a concurrent edit. For the public baseline use the [Beta 11 package and handoff](HANDOFF_BETA_11_2026-12-19.md) and preserve personal settings during removal. The local test install may still show its previously registered package version.

## Changes and regression evidence

### Display and rendering

- **Background stereo.** On the converted borderless swap chain, Metro's managed-window path replaced the requested 2560 × 1440 presentation dimensions with a client rectangle Windows could clamp before the first Present. That changed the aspect and SSAA calculations. See trace 111951 and HookedDXGI.cpp. The fix uses the original dimensions for that specific display call and restores the managed flag. Focus behavior, ordinary windows, the actual client rectangle and headset resolution selection are unchanged. Both storefronts, both APIs and both render modes passed simulator checks, plus left GOG OpenXR TS. The Radeon reporter confirmed stereo alignment with background play on. Other mirror and headset issues remain separate.
- **Radeon performance.** HackerContext.cpp and .h retain the private FPS3 changes for selected dynamic constant buffers. The full investigation and next comparisons are below. Run in Background remains on by default. No player tessellation switch, AMD launcher fork, altered graphics preset or frame generation requirement.
- **Polis.** VRPose.cpp corrects the direction used to build the visible world list during the clock shot when local camera credit is missing. It checks track, buffered view, epoch, script state and expanded visibility. The door, guard, boards and light returned in both eyes in 142234. AER 142700 showed the floor looking down. The exact floor disappearance was never reproduced. Check the first doorway frame separately.
- **Pause prompt.** HackerContext.cpp keeps the notebook's inline X icon on the notebook, even when it shares the gameplay use prompt's texture cell. The grate prompt remained available during gameplay.

### Hands, wrists and story animation

- NativeArmCore, NativeArmMesh, NativeArmReplay, NativeArmTwist and HandArmRetarget adjust the first outfit's wrist and sleeve behavior. Keep the forearm and sleeve checks when changing palm orientation. Recheck the cuff palm-up, bent, in safe areas and during holstering with each outfit.
- WeaponHolsterNative, NativeWeaponPoseRuntime and ControllerWeaponMount retain the stable one-hand grip before the stow animation rotates the gun. The shared primary empty palm uses that local reference in either dominant mode. The cache checks scene generation and falls back when unavailable. It excludes world displacement, recoil, support-hand rotation and collision response. Independent imported empty-hand fits and the support hand keep their own paths. No player calibration was baked into the DLL. Existing shared fits can look different on holster. Twenty-four stationary comparisons in 224822 and 224957 were within 0.05 mm and 0.04 degrees. For moving tests compare the same corrected camera space. Sample 225821 lacked camera correction data.
- VRMenu, VRPose and HackerContext add **Picture → Hide Scripted Arms and Guns**, off by default, both hands supported. This hides eligible first-person story models. Body gear, separately animated props and ladder handling remain separate. Exhibition's journal can float with the setting on. Use the Tower toggle runs in Builds/scene22/checks.txt to compare both states and recovery.
- AlternateEyeActorAdapter and AlternateEyeActorCommands track scripted replacement rigs independently of visibility. NativeScriptedAssemblyRead and NativeScriptedCameraRead use camera attachment, restrictions and scene evidence. The unwanted hands are the low, parked gameplay grip. Pose alone also matched valid play. Keep legitimate scripted hands by default and release suppression on return to tracking. Different tracks require different evidence, so a new scene still needs a trace.
- See the [21-save audit](SCRIPTED_HAND_NAMED_SAVE_AUDIT_2026-12-23.md) and [peripheral and settings checks](PERIPHERAL_HAND_AUDIT_2026-12-23.md) for Black Station through Polis, Depository, the Dead City door, Prologue grate and finale, Dry ladders, Tower and other coverage. The dev launcher has 22 bookmarks. Save files, the picker and capture tools stay private. Earlier settings comparisons covered seated and standing, auto-holster and camera modes. They did not reproduce the hood catch.
- **Final 03 correction.** The hood uses camera_dummy during no_move_rot before the underwater weapon restriction. Baseline 211959 showed the extra gun. Nine scopehood23a simulator replays suppressed all 3,854 local draws across 1,927 hood frames while retaining 1,862 scripted draws. Both eyes checked, including recovery. Direct immersion 212918 passed separately. Dustin accepted the result. No exhaustive campaign claim.

### Motion input and roomscale

- D3D11Wrapper.cpp selects live Preset 1 bindings for motion input at the validated lookup. The previous saved preset could route B to melee and change the action for menu Up. Preset 1 restored button, stick and physical crouching and scrolling. Active Gamepad Head Aim keeps the original preset. The saved selection can still appear in Metro. See Builds/preset23.
- A second roomscale move could feed a reduced vertical velocity back into Metro while airborne. The trace measured 1.56 versus 3.34 m/s. VRPose.cpp preserves the original velocity feedback only for the second local roomscale vector in airborne state 3 under the native lock. Both collision passes remain active. Builds/jump22/checks.txt records 60 simulated jumps at 0.928–0.960 m. A Dead City sideways jump improved from 0.594 to 0.935 m. Concrete walls still stopped travel. Low obstacles can now be cleared at restored height. Check natural leaning, crouch recovery and oblique walls in a headset.

## Performance investigation and next measurements

### What the Radeon evidence establishes

The stereo regression and slow gameplay were separate. After the background fix the reporter saw 90–96 FPS in the menu and 12–16 with Melnik across the tessellation variants. Keep Very High for visual quality. In B4C35392, 86 intervals averaged 0.0019 ms depth, 0.0249 ms occlusion, 0.0175 ms pose wait and 0.2126 ms submit. Those measurements did not account for the long gameplay interval. A long interval on the CPU timeline can include memory access or driver waits. It does not identify a slow processor.

Repeated CPU reads of mapped write-combined D3D11 memory were expensive on the tested Radeon path. The mod now lets writers and readers share aligned, context-owned cached storage and copies the final bytes back before Unmap. Eligible successful WRITE_DISCARD maps are limited to the selected immediate-context dynamic write-only constant buffers. The paths cover 3,856-byte palettes, 208/352-byte object and camera matrices, and identified 112/256/272-byte snapshots. Unsupported mappings, occupied slots and excluded resources keep the native path. Preserve the pointer lifetime and observer order. No per-draw heap allocation or vendor switch is required. See the shared VR Modding Playbook FAIL-PERF-025.

The RX 9070 XT tester reported 12–16 FPS originally, 27–50 on AMD-FPS, then stable 96 on AMD-FPS3 with Melnik. Requested settings were background on and frame generation off. The final report was a player observation. It did not include a trace verifying those settings or separating the costs of individual buffers. Reuse that evidence without asking the tester for repeated diagnostics.

| Comparison | Result | Interpretation |
| --- | --- | --- |
| Integrated Radeon, instrumented grate 170248 → 170430 | Selected work 0.366 → 0.004 ms, Unmap 0.894 → 0.551 ms, pose interval 141.90 → 141.79 ms | Depth alone consumed about 123–124 ms. Timings overlap. This machine cannot predict discrete Radeon FPS. |
| RTX 5070 Ti 165733 → 165927 | Selected work 0.0045 ms both, 90 FPS both | Already cheap on this path. |
| Integrated renderer on RTX, GOG OpenXR TS 183150 → 183306 | 89.95 → 90.09 FPS, p95/p99 14.42/16.52 → 14.29/16.52 ms | Short polled intervals at the snowy car. |
| Same RTX AER 183536 → 183421 | 90.00 → 90.11 FPS, p95/p99 13.77/14.14 → 13.87/14.10 ms | No material slowdown observed at the cap. |
| Integrated Radeon TS 183819 → 183957 | 4.97 → 5.52 FPS | Underpowered comparison only. |

These seven-second integration checks compared 012CC3F5 with scopeamd12a. The final hood build received functional checks. It has no sustained hardware benchmark. See Builds/amd-audit-20261222, Builds/beta12-perf22 and Builds/calibration-20261215/scopeamd12a/runs.csv. The integration checks also covered Steam OpenXR near 90 FPS and simulated OpenVR near 60 on both stores. Different caps prevent direct runtime rankings.

### Next controlled tests

1. **Discrete Radeon first.** Compare preserved Beta 11, FPS3 and this exact DLL on one card and driver. Use a common aligned display path with background off for the three-way comparison, then compare FPS3 and Beta 12 with it on. Keep OFXR off, Very High, runtime, refresh, headset size, SSAA, save and movement fixed. Repeat warm runs at the title, opening Melnik fight, snowy car and an effects-heavy combat scene. Record actual frame counts, median, p95, p99, worst interval, missed frames, GPU busy, VRAM and CPU waits. Separate startup and scene transitions. Verify the GPU actually rendering.
2. **Radeon AER lighting.** Revisit private integrated Radeon 171050 sweep5 at 2688 × 2880 per eye. One pair differed in brightness. Repeat the head turn with matched exposure and eye timestamps, then stationary, TS and discrete Radeon controls. Compare flame, particles and lighting before changing snapshot handling. Check for missing geometry or one-eye flicker. Keep the rejected depth shortcut out.
3. **NVIDIA headroom.** Repeat the same runs on the RTX 5070 Ti and a lower-tier card if available. Include a GPU-heavy scene and a refresh or resolution where the cap does not hide regressions. Inspect allocation pressure, copy cost and tail latency. If needed, compare one buffer family at a time against the preserved baseline and verify final bytes and fallbacks. Keep temporary instrumentation outside release builds.
4. **Virtual Desktop pacing.** The earlier RTX 4060 report remains unresolved. Local Quest 3 recovered after moving from shared Wi-Fi 5 to dedicated 6E. A prior slow trace spent 99.37% of long end calls waiting for the previous asynchronous submission. This does not diagnose the other machine. Compare fast and slow sessions with the same network, build, scene and runtime. Correlate GPU queues, xrEndFrame, provider worker, encoder, transport and compositor counters. See [Beta 11 evidence](HANDOFF_BETA_11_2026-12-19.md) and [diagnostics fields](PERFORMANCE_DIAGNOSTICS_2026-12-19.md). Avoid forced flushes or extra waits without evidence.

## Packaging and publication checklist

- Stage from verified inputs with stage.py. Only d3d11.dll changed among 358 runtime files. The retail launcher, practice helper and third-party sources remain pinned. The PDB inventory matched 443 project inputs. Release audit verified 52 embedded reload resources and excluded 56 development markers. Keep the permanent opt-in diagnostics. Exclude experimental DLLs, private probes, calibration files, captures, personal settings, PDBs and dev saves. Keep OFXR logging off.
- Run the full test suite with UTF-8 enabled. In the staging directory keep full-tests.log, compiled.json, paths.txt, commit.txt, assemble.ps1, make-and-verify-zip.py, test.ps1 and audit.py. Run assembly and tests from the project root and audit.py from the staging directory. The ZIP should contain 373 files including 15 setup, documentation, source and license files. Use the packaged README for complete manual installation and rollback.
- Check both store layouts, stale and missing store hints, Beta 11 upgrades, offline uninstall, repair, Windows extraction, bad archive rejection, manual rollback and setting persistence. Record results and the exact ZIP hash in receipt.txt alongside the archive. A local launcher transaction cannot verify public GitHub selection before publication.
- Before publication address the existing desktop mirror crop requirement and check one proportional eye plus menus in windowed and fullscreen modes. Restart for standard, very low and ultrawide resolutions with fixed headset settings, VR scale and SSAA. Record internal sizes, both-eye sharpness and pause scale. The borderless stereo fix does not establish mirror acceptance.
- Remaining work includes the exact Polis floor transition, tutorial panel skew during turns, physical runtime diagnostics, and the [two Stereo alignment images in Send Logs](HANDOFF_BETA_11_2026-12-19.md#include-both-stereo-alignment-screenshots-in-send-logs). Neural frame generation doubling and Next-Gen remain parked. Keep the current public download until a separately authorized publication is verified.

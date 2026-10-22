# Weapon collision correction — C11 test handoff

C09 failed Dustin's October 22 gameplay recording and is superseded. The full 99.782-second timeline was reviewed, including the final NPC/sticking sequence. C11 addresses three measured causes: the right-hand collision shape used a different bone palette from the visible hand; deferred sleeves/custom equipment retained foreground depth; and conservative rotating sweeps could permanently reject clear withdrawal.

Branch: `codex/weapon-collision`, based on accepted C127/main `b94f431`. Nothing has been merged, pushed or published. C127 remains the accepted recovery baseline.

**Game-version correction after closeout:** Steam automatically installed the Next-Gen update at 10:13–10:15 on October 22, after the final tested game exited. This replaced supported 1.0.0.3 with unsupported 1.0.0.4 while leaving C11 intact. The later flat-in-headset report had successful OpenVR initialization but no recorded stereo scene transition. Steam is now set to its official `metro_2033_redux_legacy` branch (build 3790582); executable `183EF652…14E15` and PhysX `90A48DE6…6D327` exactly match the tested versions, and all 155 existing runtime assets plus the C11 pair/catalogue match. The initial final installation receipt checked mod files but missed the concurrent native-game update. New evidence is in `Builds/vr-startup-20261022`.

A post-restoration isolated SteamVR check failed in the compositor before Metro launched, with GPU-fence failures and matching Windows NVIDIA driver events. Only that task-owned private session was stopped. No post-restoration game/headset success is claimed; the original C11 gameplay evidence applies to these restored exact binaries. Do not repeat GPU-failing launches or change global driver/runtime settings without new evidence. The Galaxy XR/SteamVR setup remains the user's documented hardware path.

## Candidate and installation

Game: `H:/Games/Steam/steamapps/common/Metro 2033 Redux`.
Candidate: `Builds/weapon-collision-20261022/candidates/c11-rotating-withdrawal`.
C11 is installed with collision enabled automatically. The task-owned game and private SteamVR sessions are closed. All 32 protected save/settings files match the fresh pre-test manifest, including the normal SteamVR configuration and OpenVR path registry. Final hashes and cleanup are recorded in `Builds/weapon-collision-regressions-20261022/installed.json`.

| File | SHA256 |
| --- | --- |
| d3d11.dll | `C76CDA936C25C440F1FC297A171C417C0E1581009265CB0D2A251EBE541B0577` |
| d3d11.pdb | `99F3044AAE511B3A3C489988A5A226C2F83B953D057E9E99C0A1087BC1C428AB` |
| weapon_collision_shapes.bin | `E1FA0BD9D3F67D1415ACF9865A4847FF9ECE9C748DF6FA342E66EFFE0A6D43B2` |

Collision activates automatically in the admitted right-handed gameplay path. No personal setting needs changing. Hands, sleeves, gun and custom knife/equipment share ordinary world depth. The knife blade alone ignores positively identified NPC controllers; the hand and guard retain NPC collision. Native melee remains responsible for damage. Clear poses retain the accepted affine and calibration.

## Verification performed

- All 62 C++ test programs and self-contained Python/store checks pass; the portable collision solver passes 1,252 checks. Default Release and controller-grip-hands-disabled builds pass the release-binary audit. All 120 sealed production inputs match C11.
- The exact recorded native failure remains 1.22 m wrong with the old solver across six frames. C11 reaches the clear requested pose in the first frame with 12 queries, then three when stationary.
- Actual gun, left hand and confirmed held-knife sequences cover wall/crate contact, rotation and withdrawal. Independent native overlap checks find no penetration in 52 sampled corrected poses. Both knife and left-hand withdrawal cases clear their correction.
- The completed native basic-suit IK hand mesh stays inside its collision shape at a twisted wall pose. Palm/finger palette channels remain unchanged. Native D3D traces confirm ordinary world depth for both hands, sleeves and knife in both eyes.
- A rendered interaction near a live NPC retains correct occlusion in both eyes. Hand/guard produce NPC blocking hits and blade produces none; withdrawal returns to the unmodified pose. Fresh native positive controls also show that blade/world collision remains active.
- Physical melee still dispatches a native impact: the sampled stroke forwards one impact despite 35 ray submissions. Two-handed acquisition/contact/release keeps valid hand/gun histories and releases the latch normally. A firing/reload spot-check produces native shot samples before contact, while blocked, and after reload; ordinary firearm origins retain their accepted policy. Holster, knife pickup/release, native pause and flashlight gestures work during these checks.

Two matched fresh-process timing trials per build cover 3,946 C127 frames and 3,943 C11 frames at the original checkpoint and identical native camera coordinates. C11 median GPU time is 4.914 to 4.930 ms versus C127's 4.951 to 4.953 ms; median frame-ready time is 9.095 to 9.111 versus 9.100 to 9.125 ms. Their p95/p99 frame-ready distributions overlap. No slowdown is demonstrated in this null-HMD control; this does not establish physical-headset performance or allocation behavior. Longer changing-combat runs and checkpoint reloads with changed camera positions are excluded. Timing processes contain no research hooks or proof modules.

A separate native microbenchmark measures the sampled three-proxy clear knife solve at median 7.8 microseconds (three queries), and rotating contact at 78.9 microseconds (32 queries). The query cap is unchanged. There is no added camera, render target, depth copy, scene pass or palette read.

## Limits and headset acceptance

These are automated/native and rendered simulator checks, not physical headset acceptance. Conservative capsule envelopes can leave separation from visible geometry; NPC controllers are not animated mesh collision. Contact feel, all reload/weapon transitions, equipped Helsing, nondefault scale, ragdolls and other headset/GPU combinations remain outside the exercised coverage. The accepted alignment math remains unchanged, but only a headset can establish physical comfort and perceived alignment.

The implementation uses the game's CPU PhysX scene and existing runtime-recommended eye targets, without a new NVIDIA-specific path. AMD and other headset combinations have not been tested. Scripted, charger, journal, gamepad and left-handed exclusions keep their prior paths.

See [the implementation and evidence note](WEAPON_WORLD_COLLISION_2026-10-22.md). Private probes, native assets, dumps, videos and captures remain outside Git.

## Reversible recovery

`Builds/weapon-collision-regressions-20261022/restore-c127.ps1` restores only the exact C127 DLL/PDB pair with Metro closed. It verifies the installed C11 pair and accepted baseline, backs up C11, and refuses to overwrite a later build. It preserves current saves/settings and leaves the unused catalogue in place. The earlier C09 recovery script is not the C11 recovery procedure.

The fresh 35-file manifest in `Builds/weapon-collision-regressions-20261022/baseline.json` preserves the files present after Dustin's rejected trial. Build switches have additional paired backups. Do not restore older saved progress or subsystem trials over the user's current files.

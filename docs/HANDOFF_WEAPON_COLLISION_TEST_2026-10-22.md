# Weapon collision correction — ongoing follow-up

## October 23 continuation state

The C11 handoff below is historical. C13 is currently installed for continued
validation on `codex/weapon-collision`; this follow-up is **not complete**.
C13 DLL is `11DD45AB12A5A90CB7686A11C3C171B055E637760B8AF9DE6C192F08C8D05888`,
with PDB `CDAA88C8ECCEDDAC62662D2A657982F9C5E060440CC2CF64AFDC28E1E92D6229`.
Collision remains automatically enabled. Its fresh paired C11 backup and current
settings/save manifest are in `Builds/weapon-collision-round2-20261022/before-c13`.
Do not restore older saved progress or SteamVR settings over subsequent user changes.

Live paired native queries established two omissions in C11's filter: the local
player's separate animated body parts could obstruct hands/weapons, and NPC
animated body parts could still block the knife blade despite the controller
exception. C13 identifies these through the measured concrete body type and
managed actor/controller ownership round trips. Ordinary hands/guns still block
NPC bodies; non-character props and world geometry remain solid. No new scene
queries, rendering resources or alignment transforms were added.

The release build, all self-contained tests and release diagnostic-marker audit
pass. Clean C13 startup reached stereo gameplay; repeated translating/rotating
hand and gun contacts returned to unconstrained tracking, with both eye images
inspected. A later instrumented pickup confirmed a held knife and all three
collision proxies. These simulator checks do not establish physical-headset
acceptance, complete blade damage, or the specific reported first-crate case.

Remaining work: finish intermediate blade contact checks,
identify the exact reported crate and its missing surface, and complete physical
headset acceptance. Clean regression and controlled performance checks are
recorded below. A sampled native knife modifier read ruled out distance
falloff as the explanation for the missed tip hit. First-impact stroke consumption
and sparse blade samples remain hypotheses; neither has been changed without a
discriminating runtime result. The prior instrumented C12 exit was restored to C11
immediately and its dump preserved; it is not evidence that C13 has passed all
startup/stability cases.

The October 23 read-only resume audit found Metro/SteamVR closed, C13 intact,
legacy build 3790582 and native module hashes unchanged, and all save files
unchanged. Normal SteamVR settings and Steam's appmanifest changed since the
October 22 snapshot and were preserved. Dustin subsequently authorized resumed
runtime/desktop work. Evidence and replay fixtures are under
`Builds/weapon-collision-round2-20261022`.

An October 23 diagnostic audit invalidated the recent zero-submission knife
traces: an observer patched native impact entry `+3D9360` before the mod's lazy
installer checked its original signature. All three melee trampolines remained
null. A fresh process with that observer removed installed all three hooks,
updated motion state while held, and submitted native rays during deliberate
controller strokes. No production threshold or damage change was justified by
the invalid traces. That instrumented process later crashed inside
`frida-agent.dll` during native combat; the dump and exact run are preserved and
excluded from stability acceptance. Subsequent research uses a bounded native
combat recorder instead of JavaScript callbacks on combat worker paths.

The later ordinary-controller tip test succeeded on C13 without a production
melee change. Stroke 7's authoritative impact matches sample 4 of 5 (the actual
tip) within 0.000041 m of its submitted origin, with 0.02266 m travel. It is the
only impact recorded for that stroke. The native health subtraction at `+233940`
then applied 3.4 damage to the intended living NPC: health 1 became -2.4000001,
followed by native death state -1. The fixture stopped advancing on the claim.
Evidence: `physical-tip-02.csv`, `physical-tip02-native-combat.json` and
`physical-tip02-summary.json` in the private round-two evidence folder.

This is a controlled combat diagnostic, not clean release acceptance. Private
native modules suppress non-player damage and protect the test player; they are
absent from the installed C13 binary. The earlier five-ray redirected positive
control (stroke 3) is separate and does not establish visible tip contact. The
successful ordinary stroke 7 used its original controller-derived rays. A
read-only hardware watchpoint identified the real health subtraction after
earlier effect/impact guards proved insufficient; no actor-health memory writes
were enabled. Fresh uninjected post-research checks are recorded below.

Stroke 11 later produced an authoritative base-sample impact (sample 0 of 5,
origin match within 0.000599 m). The native health handler applied 1.7 damage
after native hit scaling, taking a second NPC from 1 to -0.700000048, then -1.
The input fixture reached its controller-coordinate limit before that queued
impact arrived, so this is evidence of base damage rather than a complete
fixture pass. See `physical-middle03-summary.json`. Other lateral attempts
were constrained or missed moving targets; they do not prove interior coverage.
No production motion thresholds, damage multipliers or blade sample counts
were changed.

A subsequent diagnostic process stalled after loading an experimental early
health-event gate and a one-time room-query probe. Its preserved thread dump
(`c13-controlled07-hang.dmp`) places hot thread 29752 in the engine's reader
spin loop at `+75AD50`; it does not establish which operation left the lock held.
That run is excluded from stability, timing and later visual evidence. The
installed C13 files were unchanged. The stalled task-owned process was stopped,
and fresh uninjected process 10800 reached stereo gameplay. Four further
translating/rotating wall cycles produced 3,300 coherent snapshots: left-hand
and gun histories both ended valid, unconstrained and at one query; maximum
queries remained 32. See `c13-clean07-walls-summary.json`. Research controls
remain absent from the game installation.

The uninjected October 23 performance comparison contains two samples per build
(3,964 C13 frames and 3,964 C11 frames), identical controller poses, the original
checkpoint, and native camera coordinates matching within 0.000008 m. C13 median
GPU times were 4.928/4.953 ms and frame-ready times 8.971/9.329 ms; C11 measured
4.941/5.519 ms and 8.956/9.294 ms. Both builds varied between samples, including
the unchanged C11 GPU path. Their frame-time distributions overlap and this
control does not establish a consistent C13 slowdown. It does not measure
physical-headset allocation pressure or prove performance in changing combat.
Raw samples and percentiles are in `c11-c13-performance-preliminary.json` and
the referenced CSV files. C11 was installed only for this comparison, after a
fresh backup of the C13 pair, and C13 was then restored with exact hash checks.

The later controlled process 38144 used the previously stable `+233940` health
control, not the stalled run's early health-event gate. It exposed a repeatable
lower-face pass-through at the low crate with stacked logs behind/right of the
starting position. `front-contact02` keeps both synthetic-controller pose leases
alive throughout both eye captures; the earlier first capture let its leases
expire between eyes and cannot serve as a stereo comparison. The repeated
contact images and read-only histories are `c13-08-near-crate02-*` and
`c13-08-centered-crate-*` in private evidence. Thirteen matched source/final
palette triplets keep all 1,109 tested visible left-hand vertices inside the
existing collision envelope, with no palm/finger palette changes.

Walking toward that area stopped the player, but the lower hand-height query
paths miss its visible front. A one-time locked native actor/shape enumeration
found 7,586 shapes (7,238 flags 3, 304 trigger flags 6, 44 disabled flags 0),
and no simulation-only flags-1 shapes. Standard sphere sweeps, ordinary rays
and two-sided rays at the measured lower height all continue to geometry farther
behind the visible face. Thus merely admitting query-only shapes or adding a
raycast flag has no supporting counterexample. A controlled native melee-query
pair submitted at world Y=1.54317 and Y=2.24317 with the same X/Z/direction and
1.5 m range produced only the upper log hit (travel 0.44008 m); a later callback
drain confirmed no delayed lower hit. The diagnostic stroke cannot claim
production damage. These are native query controls, not a natural knife swing
or complete visual-asset attribution. See `c13-08-008-physical.json`,
`c13-08-011-rays.json`, `c13-08-026-low-native.json`,
`c13-08-027-low-native-hits.json` and `c13-08-028-final-native-hits.json`.

This narrows the lower-crate case but does not establish that it is Dustin's
reported first crate or identify a safe production replacement for the missing
surface. Confirm that object before building visual-asset collision. No blanket
filter, primitive, world transform, damage, or native-object mutation was deployed.
Intermediate blade-sample gameplay coverage and physical-headset acceptance also
remain open. Do not describe this candidate as fully tested or release-ready.

After the research process exited through the native menu, fresh uninjected
process 9284 reached stereo gameplay and completed another four translating and
rotating wall cycles. Its 2,699 coherent snapshots kept left/gun histories valid;
both ended unconstrained at one query and stayed within the 32-query limit.
Both final eye images were inspected. `c13-clean09-modules.json` contains no
research module or Frida agent, and all 120 sealed production inputs still match.
See `c13-clean09-walls-summary.json` and `c13-source-seal-final.json`. This closes
the post-research clean smoke test, while the remaining crate/interior/headset
limitations above continue to apply.

At this continuation stop, C13 and its matching PDB/catalogue are installed with
collision automatically enabled. The game and task-owned private SteamVR runtime
are closed. The final audit preserves the resumed save/settings hashes and normal
OpenVR/SteamVR configuration; only Steam's appmanifest changed during ordinary
play. Legacy build 3790582 and both native module hashes remain correct. No old
save or global setting was restored. Installation hashes and outstanding work are
in `Builds/weapon-collision-round2-20261022/installed-final.json`; detailed file
comparisons are in `audit-final.json`. Work is local on `codex/weapon-collision`,
with no push, publication or merge.

Exploratory box queries are not a replacement candidate: the downward native
box sweep worked, but its initial-overlap positive control did not block. The
first hand-box comparison also exhausted its diagnostic sample window before
the attack. Neither establishes a safe geometry change. All geometry probes
remain private, and a fresh process removes them before further validation.

## Historical C11 handoff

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

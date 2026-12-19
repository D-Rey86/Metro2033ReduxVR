# Metro 2033 Redux VR Beta 10 engineering handoff

December 18, 2026 · Legacy · v0.1.0-beta.10

## Release and recovery

Local release preparation from Beta 9 (8b72dff) via codex/beta-10-work into main. Retain the branch. No publish, remote push or release tag authorized. Use the source commit in payload-manifest.json and the matching project source ZIP comment to identify the merge. See [player notes](RELEASE_NOTES_BETA_10.md), [guide](../Packaging/Tester/README.md) and [dated trial ledger](MAINTAINER_SUPPORT_HANDOFF_2026-12-07.md#current-local-work). The ledger records each intermediate build, rejected attempt, rollback, trial ID and limitation. Local paths below are relative to the project. Most investigation directories are under Builds/calibration-20261215.

Ordinary Steam remains on scopeface1. Dustin reported the latest test looked good. Preserve his configuration and saves. Verified manual_reload=1 and reload_trigger_grab=0. No new GOG deployment. No active session needs to be closed for packaging.

| Installed file | SHA-256 |
| --- | --- |
| d3d11.dll | 427D54FD170297AAE87C3C78ADDC2E9768647B69517F2FEDC4AC89B55DDBAAF1 |
| Private d3d11.pdb | 58225C9890B80B109556F05796FE03A4DB4BD2CB5726C6AABC4D46730B2D8F4B |
| Metro 2033 Redux VR.exe | 025FF3493745395EA5D9B95EBFE74A049334658FEC62B5F0BB130B7C3B84AB83 |

- With the game and launchers closed, Builds/mask-facing-20261218/deploy.ps1 scopeface1 Rollback restores scopebridge1 (0DC17045) and its matching symbols. The receipt is in installed-steam-427D54FD-rollback beside the script. This takes back the mask orientation change. For the entire prior release, use the verified Beta 9 ZIP and its documented removal and reinstall procedure. Keep personal settings.
- Reuse the tested DLL and seat11 retail launcher. Of 358 payload hashes only these two differ from Beta 9. Verified 436 PDB source inputs with zero mismatches, with the transient linker file accounted for separately. Verified 52 embedded reload resources against the manifest, equipment resources, absence of 56 development names and byte identity of the launcher's maintenance, removal and discovery scripts. New defaults, per-weapon factors, mount transforms, menu, tips and tutorial edits are compiled in. No new external calibration requirement. Leave player hand fits, authored packaged resources and dependency sources intact.
- Private timing and physics builds, probes, simulator scripts, temporary fits, symbols, logs and saves stay outside the player ZIP. No added capture path in the production renderer. Retain the approved crash history. The original diagnostics and user-started captures remain available. Keep the isolated Beta 9 Checkpoint1 test ZIP separate.
- All 115 C++ tests and self-contained checks passed with PYTHONUTF8=1. The first test invocation used the Windows code page and failed reading the embedded calibration test input. The menu verifier now checks 14 Picture rows, all seven new titles, the updated command sets, 84 descriptions and slider placement. Restored UTF-8 punctuation in the player guide.
- Post-merge receipt and hashes belong in Builds/beta-20261218-v0.1.0-beta.10/verification.md. Confirm clean installs, upgrades, repairs, removal, manual layout, Windows extraction, nested sources and archive integrity there before distribution. No launch or performance claim follows from packaging.

## Input, scale and equipment

- World Scale (0.50–2.00) now uses reciprocal scale for eye offsets and tracking. Rebase the physical anchor on change. Old non-unit preferences will feel different. Start at 1.00. VRPose, NativeVisualMount, arm solve/replay, equipment inputs and grab renderer keep attachments, physical contacts and visuals in consistent units. Stowed items stay fitted to the pack. Fixed-position replays can miss moving grab targets. Use the actual submitted target.
- VRMenu and HackerContext expose Hand Size and Gun Size (0.75–1.25, steps of 0.05). Legacy hand_gun_scale seeds both. The linked midpoint applies equal deltas until either limit. Gun pose, effects, sights, support grip and contact use the gun transform around its grip. Hand geometry uses its own scale. scopesize1 scaled a braced support hand to 0.75 instead of 1.25. scopesize2 corrected that independent draw. Extreme differences can separate fingers and grip. See size18 and interact18 for opposite-limit tests, body gear, backpack transfers, Dry locker ammunition and world pickup checks.
- Left-handed charger failure after Continue came from a stale cached player action queue. Resolve the live player at request time. A second holster had hidden this. Independent Front Line tests found a stocked grenade could select the nearby mask even at 100%. Compare eligible touched centers by squared distance as requested. Keep stock and occupied-hand gates. See scale9 and charge10.
- GripInteract and NativeVRGameplayPrompt recognize either free grip for scripted Use presses, taps and holds. Preserve hand-specific choices and physical claims. BodyThrowableCounter and EquipmentGrabRenderer place throwing knife digits on the handle or empty holder. Archives red D6 showed normal Ranger actor 17784 and scripted fake_hands 21762 simultaneously. The targeted replay change suppresses duplicate normal arms during the scripted replacement. See requests18 for the door prompt and both-eye folder sequence on scopereq2.
- VRTips, VRTipsDraw and VRTutorials cover 45 tip topics, active reload bindings, diagrams and the new interaction, launcher and support guidance. Launcher Skip intro is optional. In the original controlled welcome-to-title runs it took 1.36–1.63 s with skipping and 23.08 s with video. This measures that transition only.

## Gun comparison and manual reloads

Measured Redux Kalash 97.41 cm and Tikhar 109.93 cm. Refer to interact18 and interact18/exodus for the calibration and results. Used Steam Exodus Standard with RippeR37 v0.9.4 and a Caspian checkpoint, no level play. At 704 × 754, IPD 63 mm and verified 88% world scale, calibrated each side view with 8 cm translation. Standard stock AK with compensator measured 108.6–108.9 cm, light-grip pneumatic Tikhar 114.53–114.72 cm (about 0.5 cm uncertainty). Upgrades reached approximately 121 cm. See the ledger for save restoration and Cloud resync. No third-party game assets or saves are included.

The standard Kalash multiplier of 1.12 brings it near that reference. The 0.90 Tikhar is a deliberate reach adjustment. Matching the measured reference would have required about 1.04. It may ease pumping but physical headset tracking improvement is unproven. AKSU and Kalash 2012 remain unchanged. scopeguns1 covered firing, brace/release, pressure and post-reload fire across the simulator matrix. R3 ejection in earlier coverage left a gap in hand extraction.

Videos 209 and 211 showed failed Tikhar knob, AK magazine and supply grabs. The development install had left Trigger Reload Grabs enabled. Dustin used Grip. Restored Grip without changing gun geometry or reload logic. Trigger remains opt-in under Reload. Use the active support-hand binding for extraction and supplies. See AGENTS.md for the requirement to physically remove magazines first on every applicable gun.

On scopeface1, seated Steam OpenXR True Stereo right 190415 verified hand extraction, carry, empty well, fresh supply, insertion, action and post-load fire on both guns. Tikhar cap and breech closed, 15 rounds then 14 and pressure 4.086 to 5.348. AK bolt and chamber worked, 29 in the magazine plus chamber and firing down to 27. R3 was verified separately in 192525. No claim of a fresh all-gun or all-runtime hand-extraction pass.

## Mask

Previously the hand had to reach 52 cm from the headset and the held visual waited roughly 834 ms for native confirmation. GasMaskVisualInput now uses about 9 cm from a face grab, shows the hand-held mask immediately and lets Metro control protection. A shorter pull cancels. Carry while held, deliberately return to re-equip or release to stow. GasMaskVisualMount initializes from the headset when removing so the inside faces the player as in the screenshot, then follows the wrist. Keep the wipe, filter and backpack paths separate.

Final scopeface1 mask matrix in fixes18/results.json, both hands, sampled both eyes. Pull, cancel, facing, carry, return and early release passed. Angled controller inputs on OpenXR, neutral on OpenVR.

| Store | Runtime | True Stereo right | AER right | True Stereo left |
| --- | --- | --- | --- | --- |
| Steam | OpenXR | 190257 | 190820 | 190619 |
| GOG | OpenXR | 191024 | 191237 | |
| Steam | SteamVR | 191451 | 191718 | |
| GOG | SteamVR | 191945 | 192221 | |

## Trolley Combat

- Initial precision tests caught lost small movements. Angle gain and rigid pair rotation were insufficient. Video 207 and a 0.05 degree parallel-hand fixture showed the two controllers could move together without turning their connecting line. Use both hands' midpoint bearing relative to the headset. Looking around with stationary hands is independent. Body turning defaults on. The stick takes priority with separate speed. Sensitivity 10–100% smooths response while preserving the full turn. At 100% the next game update gets the full change.
- Recenter must preserve the pre-reset seat heading and bring the gun in front. A pose jump can precede notification. Keep the recovery trolley-specific. In track17/latecheck.py the four residual seat errors on scopefollow1 were 85, 30, 35 and 35 degrees. scopetrack3 ended at zero in all four. Two to three transient frames were still observable. No global OpenXR event change.
- Video 208 separated focus loss from drifting horizontally during body rotation. Steam seated simulation reproduced a 105 degree error on focus return and 155 mm lateral displacement at 90 degrees on a 16 cm arc. Rebasing the scripted heading alone failed. Rebase gameplay view and hands together. scopefocus19 reduced simulated VR and desktop return errors to 0.17 and 0.06 degrees. scopecenter1 locks horizontal head translation on the mounted trolley only, retaining vertical movement. See track17, center18, NativeMountedTurretRuntime, HackerContext and VRPose. Verify actual headset button delivery, Alt-Tab and comfort separately from simulated focus changes.

## Lost Tunnels and roomscale

**Paused by request.** The checkpoint fix ships. Global collision accounting and the train are unchanged. The supplied Before Bridge save gives the starting point. No evidence places the accumulated offset in the save itself. The player reported recenter cleared the post-death error. Walking crouched helped reach the jump, with roof clipping and a sudden landing still reported. Dustin could not reproduce the original crossing in either seated setting.

The clip and logs show metres of blocked movement across loading. A logged total alone does not measure visible displacement. In bridge18 trial 154521 the same horizontal correction (+0.0141, -0.0327 m) survived loading and rendered on return. Trial 155920 retained 0.326 m. A stationary headset had zero debt in a control. VRPose.cpp clears only the two stored blocked-lean components at checkpoint transition. scopebridge1 cleared about 21 cm without moving the tracking anchor. All eight right-hand combinations and Steam OpenXR True Stereo left passed (grid.log). This does not establish the cause of the jump.

160725 saw movement greater than requested. Seated 160947 could fall at zero correction. An observer changed native return-address selection and another suppressed a controller sample. Discard their sweep-width conclusions. 164641 saw the door top stop upward movement. 173728 and 174452 reached the lower platform and stairs without matching Bourbon's full moving-car state. Train Door has a mutant and a roof route. If reopened, use the original checkpoint via Continue, confirm patrol, Bourbon and car timing first and observe ReadNativeCharacterControllerPosition without intercepting the movement return.

**Recommended future experiment.** Record physical headset X/Z demand, stick travel, platform/script motion, collision response, body movement and final eye correction in the same coordinate frame and time step. Compare stationary tracking against known physical steps. Determine whether other motion is being booked as blocked physical motion. Only if confirmed, bound new debt by the unfulfilled component of that physical request, preserving direction. Pay it back as the player returns or the obstruction clears. Do not accumulate on zero physical input, impose an arbitrary leash or periodically recenter. Preserve real wall leaning and roomscale walking. Test sliding, backing away, stairs, slopes, moving platforms, crouch, scripted transitions, stick plus physical turns, death and reload across scales and seated modes. Reject drift, wall penetration or lost physical travel. Obtain a new decision before changing global behavior.

## Crash recorder

Two reported reload crashes had different fault sites. The first read through an invalid pointer in PhysX3_x64.dll+1b9e4b during apparent cleanup. A second fault in metro.exe+63e96d involved a native store. Neither identifies the earlier writer or proves a turret cause. Scripted deaths sometimes lost the mount and loaded with positive health and no lethal callback. Keep unavailable player, observed damage, loading edges and ownership changes distinct. See crash15 and track17.

Dustin explicitly retained the recorder. MetroCrashDump.h keeps up to 512 recent transitions for 30 seconds in bounded memory. Health samples use the existing player at 100 ms spacing. Contended writes can drop. Loading edges cannot name the save. On a captured crash MetroVR-last-events.txt and MetroVR-debug.dmp (up to 16 MB, private stacks and registers) stay local. Only the original MetroVR-last.dmp (up to 4 MB) is eligible for optional launcher attachment. Match timestamps and exact symbols before attributing a fault. Controlled tests covered fatal and handled exceptions, forwarding, wrap, expiry and concurrent writers. A verified debug CRT allocation hook saw zero allocations in one million event writes. This measures that writer only.

Matched GOG Dead City Car OpenXR True Stereo 1×, two 12-second runs per build per adapter in ABBA order. Count one interval per nested Present pair. Logging-only scopeevents1 preceded later event refinements. Raw runs in track17/bench.txt.

| GPU and recorder | FPS | Median ms | p95 ms | p99 ms | Max ms | Over 22.22 ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| RTX 5070 Ti off | 89.334 | 11.130 | 13.792 | 15.753 | 46.440 | 12/2143 |
| RTX 5070 Ti on | 89.923 | 11.122 | 13.607 | 15.085 | 41.082 | 5/2156 |
| Integrated Radeon off | 5.683 | 176.917 | 191.835 | 197.693 | 199.020 | 134/134 |
| Integrated Radeon on | 5.573 | 180.779 | 194.060 | 196.254 | 198.415 | 132/132 |

No consistent slowdown across paired runs. Radeon pair direction reversed and all its intervals were slow. Small samples under GPU saturation cannot establish zero cost. Repeat on a discrete Radeon with a longer replay before generalizing.

## Coverage and remaining work

These were muted private simulator runs on successive builds. The ledger separates matrices for scale, charger, trolley, Archives, sizing, guns, mask and checkpoint work. Sampling both eyes cannot certify continuous headset visuals. The final packaging pass uses exact installed bytes. It does not repeat every earlier matrix on scopeface1. Preserve the original baseline before further work.

Dustin requested staging with mirror cropping and the resolution comparison carried forward. Fit one full eye and menus proportionally with bars, then compare fullscreen and windowed gameplay and pause screens at standard, very low and ultrawide sizes after restarts. Hold runtime request, VR scale and SSAA fixed and record actual desktop and internal dimensions. Physical focus, tracking and discrete AMD checks remain open. Keep Neural VR Frame Generation doubling and Next-Gen parked.

## Performance baseline

No new renderer speedup is claimed. The following baseline and open leads are from the [Beta 9 handoff](HANDOFF_BETA_9_2026-12-16.md). Lead 1 was traced below. The original qualified optimization remains enabled. The additional surface failed acceptance.

The [Beta 8 engineering report](HANDOFF_BETA_8_2026-12-15.md#frame-time-and-visibility) records the original trials and [open performance investigations](HANDOFF_BETA_8_2026-12-15.md#remaining-performance-investigations). Beta 9 retains those optimizations. No new controlled performance improvement is claimed for Beta 9. The AMD comparisons used the integrated Radeon on a Ryzen 7 7800X3D. The RX 7900 XT player logs lack equivalent timings. Keep the reported smoother Dead City experience separate from controlled GPU results.

### Changes already in the renderer

| Area | What must stay true | Earlier measurements |
| --- | --- | --- |
| Mesh reads and shader bindings | `NativeArmMesh.inl` reuses an exact eligible pair only while both lifetimes and writes agree. `HackerContext` checks the real vertex stage before reusing pixel bindings. Preserve invalidation on writes and command lists. | Four repeat reads removed at entry. Dead City median vertex buffer work fell from 0.944 to 0.322 ms on integrated Radeon and 0.319 to 0.167 ms on RTX. |
| True Stereo right eye | `TwinEyeUpload.h` compares all 208 object or 352 camera bytes on the same private buffer and immediate context. Keep discard, write, copy, replacement, replay and mode invalidations. Keep AER independent. | About 46% skipped on integrated Radeon. Median upload work fell from 0.163 to 0.123 ms. Little difference on RTX. The dynamic buffer trial was rejected. |
| World visibility | `NativeVisibilityCoverage` uses both runtime eye projections and the buffered camera. Allow head travel, roll and shake. Retain conservative bounds on canted, unstable or unmatched views and the CPU occlusion bypass. | Median indexed draws fell from 5,248 to 4,955 in Dead City and 1,688 to 1,637 in Polis. Wide asymmetric 128° coverage stayed intact. |
| Offscreen tessellation | `MetroPatchVisibility.h` and `MetroPatchCulling.inl` gate the measured Dead City surface by shader, bindings, texture, per-eye projection, curvature and displacement. Keep visible factors intact. | No clipped output in 3,666 inverse rejection draws. All 3,572 paired draws matched clipper output and pixel invocations. |

### Four unresolved leads, in suggested investigation order

1. **Previous-frame depth.** Trace the 160 × 88 R32F staging producer, copy, completion, blocking Map and first consumer. GOG Dead City Car probe D measured 111.55 ms mean longest Map per frame on integrated Radeon versus 0.001 ms on RTX 5070 Ti. Check offsets 0x7E9057 and 0x7E8FBA, then verify Steam independently. Test whether other work can overlap without losing the matching depth and camera serial. Reject changes that cause light leaks, disappearing lights or flicker near cover.
2. **Occlusion polling.** In the same sample, GOG 0x7EBA9E averaged 15,408 unsuccessful GetData calls per frame versus zero on RTX. Median polling intervals were 10.93 and 0.0034 ms. Failed calls averaged 4.14 ms of CPU time per frame on Radeon. Trace issue, first poll, completion and use. Check later same-frame consumption and preserve visibility results during turns and doorway transitions. These waits overlap GPU work. Do not sum them or convert them directly to expected FPS.
3. **More tessellated surfaces.** Rank remaining draws by GPU time and patch count in Dead City, Polis and Dry Station. Measure displacement, shader, pass and projection separately for forward and shadow draws. Fall back to native for any unknown case. Repeat inverse rejection, paired counts and moving stereo views on wide, tall and asymmetric projections. Reject pop-in, detail loss and unstable shadows.
4. **Menu lamp flare hitch.** The worst earlier Beta 7 index read took 113.39 ms on integrated Radeon versus 1.82 ms on RTX. Separate cold start, warm navigation and return to title from campaign frame rates. Count `LampFlareBegin` cache misses, time index and shadow reads separately and check for a current CPU copy with exact resource lifetime, writes, format and range. Preserve stereo lamp position, brightness and occlusion.

Start with the verified clean release and reproduce prior probe costs. Keep symbols, settings and a reversible baseline. Measure both waits together before changing one cost at a time. Alternate runs under matching replay, poses, resolution, runtime and render mode on each adapter. Record GPU time, CPU waits, allocations and median, p95 and p99 frame times. Check both eyes under motion. Preserve negative results and keep profiling out of release binaries. Local evidence is under `Builds/amd-fixes-20261215`, `Builds/amd-investigation-20261214` and `Builds/calibration-20261215/{stereo205,visibility,tess,gpu}`.

## December 17 depth investigation

Bench record from Builds/calibration-20261215/depth9. The CPU waited for queued geometry. The proposed extra culling saved about 2.65 ms on average in the short Radeon runs, but the count of primitives leaving clipping changed in both eyes. That does not prove anything visibly disappeared. It prevented verification that the same geometry survived, so the experiment was rejected and rolled back.

Private diagnostics on main 8b72dff. All timestamps below in ms. Same muted Dead City Car simulator replay, Legacy OpenXR True Stereo, right dominant, scale 1, stationary sample then four pose checks. See validation.csv for the complete trial paths. This PC has integrated 7800X3D Radeon Graphics and an RTX 5070 Ti. Neither a discrete Radeon nor a headset was measured. Do not generalize across adapters. No changes to the release.

Probe A adds timestamp boundaries after the downsample and copy, a D3D11 event following the copy sampled without flushing immediately before and after Map, CPU timestamps at the wrapper and visibility hook, serial checks and a native return stack to the existing six-slot timing probe. QPC 10 MHz. The Map interval includes the first event check, excludes the second check and stack collection. The CPU interval after return includes diagnostic overhead. The event brackets completion, it cannot locate the exact completion time inside Map. GPU timestamps include intervening waits. No estimates here are additive with GPU time. Compare the last 80 valid instrumented records within sample endpoints against the independent 200-entry CPU ring. RTX fills the rings before sample end. Motion includes capture pauses. Clean release 005845 measured 130.663 externally, diagnostic 010119 measured 131.865. These are separate runs, not a gain.

| Trial | Adapter/store | Map mean / p95 | Frame median / p95 / p99 | GPU span mean | First geometry 200 | Downsample | Through copy after draw | First tracked test after Map |
|---|---|---|---|---|---|---|---|---|
| 010119 | AMD GOG | 75.548 / 83.421 | 133.446 / 142.711 / 144.853 | 133.287 | 64.085 | 0.171 | 0.012 | 0.295 |
| 010259 | AMD Steam | 92.645 / 100.250 | 138.693 / 149.928 / 156.845 | 139.428 | 69.154 | 0.196 | 0.015 | 0.296 |
| 010448 | RTX GOG | 0.002 / 0.003 | 11.125 / 12.164 / 12.472 | 5.411 | 1.515 | 0.008 | 0.004 | 0.119 |

GOG disk code and independent live stacks on both versions show the blocking map returns to 7E8FBA, then 8253F1. The native routine copies the grid immediately, using either a contiguous copy or individual rows for padded pitch. Unmap follows at 8254D1 and the caller at 826F8E assigns the CPU grid pointer to the context at offset 40 hex. Check.py verifies the previous resource, producer shader 57A76494770B958E, copy and map callers, and consumer serial. The test is the first observed in TestLightDepthWithMatchingProjection. Earlier uninstrumented consumers are possible. The production serial check also requires matching dimensions. Do not return an empty map or substitute previous data.

AMD has already queued the copy about 22.5–30.4 ms before Map. The event was pending at every stationary AMD Map and complete after it. The first GPU segment containing the CPU wait averaged just 0.095 and 0.082 ms respectively. Queued GPU work continued while the CPU waited. CPU copy through entry to Unmap averaged 0.046 and 0.045 ms. No evidence of comparable idle time to recover by moving the wait. Early flush, spinning or a second staging texture cannot remove the prerequisite geometry. No delayed camera/depth pairing, reordered draws or synthetic depth tested.

Use analyze.py and passes.py with suffixes 010119 010259 010448 from the parent. Check.py includes motion. Probe A is 8B354E76. Probe B AEEF337F adds per-draw timestamps and tracked hull and domain shader metadata to the earlier Probe C methodology, without Probe A CPU event sampling. Do not compare probe variants as optimization candidates.


### Geometry preceding the copy

Probe B 010635 recorded 74 valid frames on GOG AMD. See rank.py and rank.txt. The first 200 G-buffer calls took 68.595 ms mean, including both eyes. Individual intervals include all work until the next hook. The additional timestamps affect the workload. Compare groups within this run only. The two columns of hashes identify the tracked hull and domain shaders.

| Hull | Domain | Mean per frame | Draws per frame | Assessment |
|---|---|---:|---:|---|
| 917A323F6D74B931 | 647D8234D43B9F3C | 16.004 | 20 | Uses buffer fetches at t4/t5, t3 height and cb1 rows 14–17. Incompatible with the existing view-space bound. |
| 417FAF80A8D0F9D5 | 0981A1BAE722A32B | 15.343 | 1 | Already optimized on qualified bindings in Beta 9. Preserve. |
| 8BF3CC0AC76E07C4 | 5F26ACBF2EE1482C | 14.650 | 34.03 | The archived hull instructions after hs_decls are identical to 417F. Different interface. Check live shader bytes and signatures separately before making any change. |
| 417FAF80A8D0F9D5 | B9ACE106F038D847 | 6.990 | 11 | Existing hull, single height sample. Selected for a controlled sensitivity test. |

See displacement.txt. The archived domain programs under Builds/campaign-flicker-20261110/nov15-foveation-world/shaders use the same barycentric positions, normal-plane smoothing, distance fade, cb5[2].w scale and projection as the qualified program. B9AC removes the second texture and its 7*(t1-0.5) contribution. For t0 BC3 UNORM with the checked wrapping sampler, `abs(2*t0-1)` is at most 1. Multiplying by 0.9 is within the existing 4.1 bound. No new rejection math. Keep the exact native bytecode check, projection and surface buffers per eye, G-buffer gate, domain resources and fallback. Do not use this bound for 647D.

Probe C 5225219B uses the existing tess/alternate.py method. Only the 417F/B9AC combination participates in the alternation. The existing 417F/0981 code stays on in both arms. A four-block sequence (off, on, on, off) uses 16 frames per block. Discard incomplete endpoint sequences and also evaluate dropping four and eight transition frames per block. Frame intervals are sampled at the first qualifying draw each frame. A change requires a consistent timing improvement plus independent rejection, paired coverage and stereo checks. This is a private timing experiment, never a deployable binary.

### Results and rejection criterion

Long runs 010942 and 011309 are excluded entirely. The 115 s default in tessabcase.ps1 reached Load Last Checkpoint by the post capture while the gameplay flag stayed true, as in the earlier 160024 trial. The first run's slow tail is not valid evidence for or against this shader. Use the 42 s duration from 160433 and check the images.

Valid AMD runs 011632 and 011902 used that shorter interval. Both showed gameplay in pre/post and all four pose checks in both eyes. Each sampled frame had 22 eligible eye draws and all enabled draws bound the shader. The balanced cycles covered 64 then 96 intervals per arm, with 5 complete 64-frame cycles total. Mean differences by cycle in ms were 3.054, 4.263, 1.529, 4.714 and -0.290. Mean 2.654 ms lower, standard error 0.920. Trial 1 median 163.971 to 162.799, p95 181.817 to 174.416 and p99 183.554 to 175.930. Trial 2 median 163.245 to 160.237, p95 175.887 to 177.045 and p99 178.293 to 179.508. See short.txt for the transition exclusions. This tests local frame time with two arms in one instrumented build. No direct measurement of reduced Map time, no discrete AMD result and no stable tail improvement.

Probe D 48732079 measured one of 11 successive eligible draws per frame in both eyes with color, depth and stencil writes disabled, restoring pipeline state before normal rendering. Each triplet is native, bounded and inverse. The inverse shader differs from the archived compiled guard only at the branch sense and DXBC checksum. The standard simulator sweep includes lean and rotation. No extra renders belong in the release. See cost-amd.txt and cost-nv.txt. Summing mean GPU intervals by ordinal across a stationary sample gave 6.917 to 4.571 ms AMD, 0.285 to 0.283 ms RTX. These are sequential diagnostic draws with different cache conditions, only 2–3 observations per ordinal on AMD. Use the independent A/B frame experiment for performance.

AMD 012140 produced 432 eye comparisons including 362 after the stationary sample. Inverse output was zero primitives and zero pixel invocations. All native/forward pixel invocation counts matched. However, clipper output counts differed for 18 of 216 first-eye comparisons and 14 of 216 second-eye comparisons. See diff-amd.txt. The strict paired test failed. Restored the release pair and verified source and Steam hashes (closed.log). RTX 012355 matched in all 2978 comparisons including 2818 in motion and had zero inverse output. This does not override the AMD discrepancy.

Probe E 3ED2BD69 uses the same replay on AMD. Order 0 and 1 are identical native draws, 2 is bounded, 3 is bounded with hull b0 unbound. The zero projection makes every plane test compare zero to a negative threshold, disabling all rejection while leaving the domain transform untouched. Compare each to the native control. No changes to release acceptance criteria.

### Decision

Reject the experiment. In 012549, 418 paired eye samples (352 after the stationary sample), native/native and native/no-rejection matched in all four pipeline counters. Enabling rejection changed clipper output in 20 first-eye and 24 second-eye samples. Pixel invocation counts matched throughout. This isolates the difference to turning on rejection in this configuration. It does not identify the differing primitives or establish an image defect. Some differences increase counts and others reduce them. The inverse yielding no pixels is insufficient to show invariance of retained geometry. Group.txt includes mismatches across different index ranges and instance counts, including 4541172 and 4328082 where the timing probe found substantial savings. No index-based exception or nearby threshold change is justified. The next useful evidence for this particular path is a primitive-level comparison of retained geometry and post-transform depth on both eyes. A driver counter explanation remains unproven. Do not weaken the paired criterion.

All 12 trials passed configuration, build, mute/restore and profile audits. Two post-sample death menus are excluded as above. Sampled both eyes, no continuous visual acceptance or full release matrix for a rejected hypothesis. All runs used the simulator. No deployment, player settings change or publication. Original source hashes, release output DLL/PDB, all 358 ordinary Steam payloads, local symbols and previous rollback pair verified. See closee.log. Only exact side-by-side duplicate captures removed after comparing every pixel against retained individual eyes. Keep all private probes out of packages.

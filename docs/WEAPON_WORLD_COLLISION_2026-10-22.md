# Weapon and hand world collision — C11 correction

> Historical investigation. The [October 24 release handoff](HANDOFF_WEAPON_COLLISION_RELEASE_2026-10-24.md)
> records the accepted C24 behavior, C25 cleanup and current recovery details.

Branch `codex/weapon-collision` is based on accepted C127, `b94f431232295b51e7a4f0c6655565a5c1df6349`. C09 was rejected by Dustin's complete October 22 recording. Its earlier simulator checks did not establish correct hand contact, complete depth coverage or reliable withdrawal. C11 corrects the measured failures; this remains a local candidate, not a published release or physical-headset acceptance.

## What failed and what changed

The full 99.782-second recording was decoded (5,987 frames), its complete timeline reviewed with overview sheets, and critical hand/knife/crate/NPC moments inspected at full resolution. Fresh backups preserve the saves and settings present after Dustin's recording. Private evidence is under `Builds/weapon-collision-regressions-20261022`.

1. **Right-hand bounds used a different palette from the visible hand.** `BeginRightHandBonePalette` binds a private frozen/articulated palette without changing Metro's native binding tracker. The old collision lookup read the native uploaded animation. A live trace placed its proxy centre about 97 cm from the palm. C11 reuses the existing exact-draw palette read that already determines placement and equipment grip. The measured centre is now about 1.2 cm from the palm. No additional GPU read or placement transform was added.
2. **Deferred sleeves and custom equipment retained foreground depth.** The prior draw scope changed the real viewport to 0..1 while its cached replay viewport remained 0...04; custom knife/equipment also selected the old range. The scope now updates and restores both real and cached viewports. Native ownership classification retains its original viewport marker. Admitted custom equipment selects world depth through a shared helper; excluded presentation paths retain their previous behavior. Actual native draw traces show hands, sleeves and knife at 0..1 in both eyes using the existing world depth resource.
3. **A conservative rotating sweep could erase withdrawal.** An inflated initial overlap can return zero distance and `-sweepDirection`, which is not a usable physical surface normal. The old solver projected retreat against that normal and repeatedly exhausted all 32 queries. In the captured native case the pose stayed 1.22221625 m and 1.05037 radians from the request across six frames even though the requested pose was clear. C11 does not retain this artificial contact plane. After an obstructed combined move, it can perform a fully swept translation before refining rotation, within the same shared budget. The exact native counterexample now reaches the requested pose on the first frame in 12 queries and subsequently needs three. The added portable regression fails on the previous solver and passes on C11.

## Behavior and preserved alignment

Admitted right-handed gameplay constrains the existing gun transform and both tracked hands against native simulation solids. Gun attachments and the gripping hand share one correction; the free/support hand has an independent history. Clear poses preserve the requested affine byte-for-byte. Palm, finger, barrel and accepted common pitch calibration are unchanged. Final IK retains its existing forearm policy.

The regular knife uses separate hand, handle/guard and blade proxies. Only the blade ignores positively identified NPC controllers. Hand and guard still collide with them, and all three collide with ordinary world solids. Native physical stroke qualification, damage, materials, ownership, haptics and one-impact-per-stroke handling remain authoritative. Locomotion, recentering and contact displacement are not new attack inputs. Head-aimed throwable launch direction remains unchanged.

Firing/reticle points reuse the gun correction. The existing raw-tracking Helsing bolt helper shares that correction, but its equipped live path remains untested. Charger, journal, gamepad, left-handed and scripted presentation gates retain their prior paths. Collision is not claimed for unsupported executable/native contexts or visuals without native solid collision.

The proxies conservatively enclose audited geometry; they are not exact mesh contact. Native NPC controllers are capsules rather than animated body surfaces. Physical contact feel and the amount of visible separation still require headset acceptance.

## Native scene and bounded runtime work

The supported executable and PhysX 3.3.1 consumer ABI were checked against native calls and live controls. One native scene read lock covers a whole rig solve. Queries reject triggers and the exact local player/controller shapes. The blade exception also requires category 6, the concrete native controller type, and the managed actor/controller round trip; ordinary props cannot acquire the exception by category alone.

One to four capsules enclose each rig. Sweeps include angular inflation, bounded overlap recovery, subdivision and sliding, with at most 32 queries per rig/frame. A zero-distance sweep still checks stationary poses for moving solids. Ambiguous exact-axis initial overlaps use bounded probes; unresolved native errors invalidate the solve. Budget exhaustion retains only an already checked pose.

Stable catalogue/model bindings are cached. Histories include scene/controller, geometry, body epoch, recenter, device, view generation and scale. A rig solves once per frame and other consumers reuse it. The native context is checked once per frame. Mesh-scale invalidation preserves lock ordering. These paths add no per-frame global searches, device enumeration, heap allocations or formatted logging. Initialization alone loads/decodes the catalogue. There is no added camera, render target, depth copy or scene pass, and the corrected right hand reuses an existing palette read.

## Runtime verification

The following evidence belongs to C11 unless explicitly marked C10:

- The exact captured native withdrawal replay compares old and corrected solvers against the same locked scene and measured three-proxy fixture; requested clearance is independently checked.
- Actual gun, regular knife and left-hand wall/crate sequences include rotation and withdrawal. The properly acquired knife is confirmed by native holding state and three active proxies. Both knife withdrawals and left-hand withdrawals return to unmodified poses. The earlier sequence named `c11-measured-crate-cases-02` had the gun equipped and is classified as gun evidence. A later dead-player sequence is excluded.
- Independent native overlap queries find no penetration in 52 sampled corrected poses: four gun, 24 knife and 24 left-hand poses.
- Actual completed basic-suit IK palettes keep the wrist-clipped right/left hand vertices (1,088/1,109) inside their collision envelopes at a twisted wall pose. Only 24 forearm palette floats change; palm and finger channels do not. C10 neutral-pose enclosure checks also pass. Other outfits retain static envelope checks, not live acceptance.
- Native D3D traces show both-eye hands (1,443/6,066/4,623 indices), sleeves (6,576), and regular knife (5,436) using 0..1 depth. The full native trace also identifies the existing per-eye depth resource and ordering. Representative traces cover C10 and C11; rare presentation paths are not all exercised.
- Freshly discovered live NPC controls block normal queries and exclude blade queries, while the blade still hits the floor. A rendered knife/NPC sequence near Bourbon is inspected in both eyes: NPC occlusion is retained, hand/guard generate 182/105 sampled NPC blocking hits and blade generates none. Withdrawal returns to an unmodified pose in three queries.
- One sampled physical knife strike submits 35 native ray samples but forwards one native impact. This verifies retained dispatch/deduplication in that case, not damage magnitude or universal NPC kill behavior.
- A two-handed acquisition/contact/release sequence has 71 sampled active states, all with valid gun and support-hand histories. Contact reaches the 32-query cap; the last 12 samples confirm the latch released. Earlier observers that ended mid-sequence are not release evidence.
- A firing/reload spot-check records nine native origin-build samples before contact, nine during the clamped gun pose and nine after reloading and firing again. All return successfully with valid current/previous-frame contact histories, consistent with the existing shot-before-draw policy. Ordinary firearms retain their accepted native-origin policy; this does not claim that every shot was rebuilt from a visual muzzle.
- All 62 C++ test programs and self-contained Python/store checks pass; the portable contact test has 1,252 checks. Default Release and `MetroControllerGripHands=false` builds pass the 41-marker release-binary audit. All 120 sealed production inputs match C11. Static checks are distinct from the native/rendered evidence above.

The first expanded GPU research probe crashed its own Frida agent because a resource descriptor was read through the wrong interface into an undersized buffer. It was retired; the accepted baseline was restored immediately and the dump was inspected. Later bounded depth/memory traces use one session at a time. Clean timing processes contain no research injections or proof modules. This diagnostic failure did not justify a speculative production change.

## Performance

A one-shot native microbenchmark runs 64 solves per group against captured scene/poses. A clear three-proxy knife pose uses three queries: median 7.8 microseconds, p95 13.4. Sampled rotating contact uses 32: median 78.9 microseconds, p95 99.7. These measurements include native read locking and query work but are not whole-mod frame-time or allocation measurements.

Two fresh-process trials per build use identical settings, the original checkpoint and fixed controller poses. Native camera coordinates match at the start/end; C127 contributes 3,946 frames and C11 3,943. Neither process contains research hooks or proof modules. Median ranges across trials, in milliseconds:

| Runtime field | C127 | C11 |
| --- | ---: | ---: |
| GPU render | 4.951 to 4.953 | 4.914 to 4.930 |
| Client interval | 3.954 to 3.980 | 3.930 to 3.935 |
| New frame ready | 9.100 to 9.125 | 9.095 to 9.111 |

GPU p95 is 5.436 to 5.453 ms for C127 and 5.395 to 5.401 for C11. Frame-ready p95 is 10.451 to 10.613 versus 10.511 to 10.519; p99 also overlaps. No regression is demonstrated in this controlled null-HMD scene. This is not a physical-headset FPS/drop-rate measurement, allocation trace or cross-hardware guarantee. Longer runs with changing combat state and checkpoint reloads with changed native camera coordinates are excluded. Matched raw CSVs and metadata are preserved in `matched-performance.json` and the accompanying trial receipts.

## Geometry and packaging

```text
python Tools/prepare_weapon_collision_geometry.py <native-hud-weapon-root> <output>/weapon_collision_shapes.bin --hands <native-hud-root>
```

All four hand outfits/two sides are required. The schema-3 catalogue contains 137 assets (129 weapons/attachments and eight hands), 85,448 bytes, SHA256 `E1FA0BD9D3F67D1415ACF9865A4847FF9ECE9C748DF6FA342E66EFFE0A6D43B2`. Install beside the DLL; `Packaging/visual-equipment-runtime-files.txt` requires it. Native assets, captures and probes remain outside Git. Malformed counts, mappings, bounds, visibility weights and seals are rejected.

Physical-headset contact feel, all reload/weapon transitions, equipped Helsing, nondefault scale, ragdolls and other GPU/headset combinations remain outside this runtime coverage. The implementation uses the game's CPU PhysX queries and existing runtime-recommended eye targets, with no added NVIDIA-specific API. AMD and other headsets have not been tested. C127 remains the accepted recovery baseline; restore only its paired DLL/PDB while preserving current saves/settings.

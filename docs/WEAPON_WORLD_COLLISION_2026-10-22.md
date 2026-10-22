# Weapon and hand world collision — test candidate

Branch `codex/weapon-collision` starts at accepted C127, `b94f431232295b51e7a4f0c6655565a5c1df6349`. This is a local test candidate, not a release or physical headset acceptance. Nothing has been published. Private evidence and reversible backups are under `Builds/weapon-collision-20261022`.

The installed final candidate is C09 (`c09-feature-guard`). Its only production-source difference from runtime-tested C08 is two preprocessor guards around the Helsing contact helper. Removing those guards reconstructs the exact sealed C08 source hash; every other sealed production source is unchanged. Both default Release and `MetroControllerGripHands=false` configurations build. C09 also passes the release-binary audit and a fresh checkpoint/wall-contact/withdrawal check: all sampled gun histories were valid, at most four queries were used, and the final pose was unchanged. Its additional clean 1,982-frame control measured median GPU/client/frame-ready times of 5.05/4.14/9.32 ms, within the earlier baseline variation. Detailed three-trial timing and support-hand evidence below belongs to C08.

## Behavior and preserved calibration

Normal right-handed gameplay constrains the existing gun transform and both tracked hands against native simulation solids. The gun includes its owned attachments and gripping right hand. The free left/support hand has an independent tracked collision history. The accepted two-controller aiming policy remains. Clear poses preserve the requested affine byte-for-byte; grip, palm, IK and barrel calibration remain unchanged, including the exact accepted -5.40-degree common pitch.

The held regular knife has separate hand, handle/guard and blade proxies. Only its blade can pass through positively identified NPC character controllers. All proxies collide with other simulation solids. Triggers, query-only shapes and the local player capsule are excluded. Native melee damage, stroke qualification and one hit per stroke remain authoritative. Separate raw tracking prevents wall correction from manufacturing a melee swing or throw.

World geometry can occlude admitted solid viewmodels in both eyes. Scoped full viewport depth reuses the existing stereo projection and depth resource. Non-matrix overlays retain native foreground depth. No camera, target, depth copy or additional scene pass was added.

Ordinary firearm shot origins retain their accepted native policy. The live Duplet wall trace recorded nine local origin calls, all preserving their input positions near the camera. The inactive legacy RedirectShot path is unchanged. Helsing separately rebuilds a local bolt origin from raw controller tracking; that rebuilt point now receives the current gun contact correction. Each handoff rebuilds from raw tracking first, avoiding accumulated correction. Actual equipped Helsing firing against a wall remains untested.

Menus, scripted hands, charger/journal presentation, gamepad mode and the unsupported left-handed path yield to accepted behavior. Missing/invalid catalogue or native identities disable collision admission. Special-purpose equipment meshes, non-solid decoration and ragdolls are not all covered by the regular hand/gun/knife path.

## Measured integration and performance design

The guarded adapter resolves the local player's controller-owned scene. PhysX 3.3.1 x64 layouts and sweep/lock/unlock slots were measured against installed native consumers and live queries. Code/vtable, ownership, finite values and native result bounds are checked. One native scene read lock covers a rig solve; no physics actor is written. The blade exception requires category 6, concrete game CCT type and a managed actor/wrapper/CCT ownership round trip, not a broad category mask alone.

The actual HUD parent at +80 matches submitted transforms; +C0 does not. Native CPU skin rows match the compact GPU palette byte-for-byte. Bounds use current CPU rows and visibility masks. Offline preparation follows actual LOD links and indexed opaque geometry, including visibility-boundary edges and owned attachments. There is no runtime GPU vertex readback.

`WorldContact.h` implements continuous capsule sweeps, conservative rotational envelopes, retained contact planes, sliding and bounded initial-overlap recovery. Each solve shares a fixed 32-query budget. Budget exhaustion retains a checked pose; unchecked recovery is rejected. The native exact-axis capsule-overlap case returns signed depth with three NaN normal components. Only that measured case uses bounded axis probes, then checks the original capsule at the proposed full correction. Other native failures invalidate the result. Ordinary frames pay no extra recovery queries.

Stable catalogue/model bindings are cached and invalidated by native identity changes. Histories include scene/controller, geometry, body epoch, recenter, device, render generation and world scale. A rig solves once per frame; other consumers reuse it. Mesh-scale changes invalidate both gun history and shared affine cache with preserved lock order. No added per-frame global searches, device enumeration, heap allocation or formatted logs occur. The decoder allocates only at catalogue initialization.

## Geometry and packaging

Prepare the private runtime file from audited native extractions:

```text
python Tools/prepare_weapon_collision_geometry.py <native-hud-weapon-root> <output>/weapon_collision_shapes.bin --hands <native-hud-root>
```

All four hand outfits/two sides are required. The schema-3 catalogue contains 137 assets (129 weapons/attachments plus eight hands), 85,448 bytes, SHA256 `E1FA0BD9D3F67D1415ACF9865A4847FF9ECE9C748DF6FA342E66EFFE0A6D43B2`. Install beside the mod DLL; it is required in `Packaging/visual-equipment-runtime-files.txt`. Native assets, captures and probes remain outside Git. Malformed counts/mappings, non-finite bounds, unsupported visibility weights and failed catalogue seals are rejected.

## Evidence and limits

- Native six-direction casts found floor, ceiling and walls. Deliberate 2 cm overlap returned corresponding penetration depth under the scene lock.
- Controlled gun sweeps clamp the shared affine and recover on withdrawal. Measured query counts were one stationary, two clear motion and four at gun contact. Free-left/right wall sweeps also clamp and recover. Holster and regular-knife pickup/hold/wall/release passed; the knife used three stationary and six wall-hold queries.
- Compiled live controls hit two NPC controllers with ordinary collision, pass through them with the blade and still hit the floor. Exact-axis NPC overlap recovered in five queries and independently confirmed final clearance.
- Independent replay encloses 8,123 visible Duplet vertices, and all eight hand envelopes over 64 arbitrary palettes each, without excess vertices. CPU/GPU parent and palette comparisons match.
- Native draw tracing confirms the existing per-eye world depth resource, a clear before foreground solids and later LESS_EQUAL world geometry. Both solid-eye draws use full depth; the non-matrix overlay control retains native depth.
- C08 passes all 62 C++ programs, self-contained Python/store checks and the 41-marker release-binary audit. Rig tests cover identity/frame expiry, unchanged clear points and rotated bolt/gun point coherence. Static checks are not runtime/visual acceptance.
- C08's measured support-hand acquisition/contact/withdrawal/release sequence retained the two-hand latch during 23 sampled contact states, with valid hand/gun histories and at most four queries per rig. Both histories returned to unchanged poses and the latch released normally. Initial fixture targets were invalid because its bounded pose lease expired during mirror capture; the corrected fixture uses the measured active-pose acquisition centre. Production tracking/calibration was not changed.

Three clean trials per build used the same checkpoint, settings and controller sequence without injected probes. C127 contributed 5,949 frames; C08 contributed 5,946. Median ranges across those trials, in milliseconds:

| Runtime field | C127 | C08 |
| --- | ---: | ---: |
| GPU render | 4.97–5.58 | 4.96–4.99 |
| Client interval | 3.68–4.26 | 3.83–4.24 |
| New frame ready | 8.85–9.42 | 9.03–9.43 |

C08 GPU p95 was 5.47–5.54 ms versus C127's 5.49–6.63 ms. Client-interval p95 was 5.26–5.36 ms versus 4.95–5.40 ms. These overlap baseline variation and show no demonstrated regression in this controlled null-HMD scene; they are not real-headset FPS, allocation measurements or a cross-hardware guarantee. Bounds-only optimized CPU replay measured about 1.10–1.16 microseconds per hand and 1.23/3.33 microseconds for Duplet/AK. The earlier instrumented solver maximum was about 0.09 ms including observer overhead; it is not a clean whole-mod cost measurement.

An earlier C04 research run ended when concurrent Frida observers detached. WER/full-dump analysis identifies an explicit fatal-exit instruction in `frida-agent.dll` on its worker/cleanup stack. C127 was immediately restored; no speculative production fix was made. Later probes used one session at a time. Clean performance controls exclude research injections.

Physical headset contact feel, two-hand transitions, nondefault scale, reload/weapon switching, special presentation transitions, Helsing, ragdolls and other headset/GPU combinations remain acceptance work. The implementation uses the game's CPU scene queries and existing runtime-recommended eye targets, with no new NVIDIA-specific API; AMD and other headsets have not been tested.

The accepted C127 pair, saves/calibrations and normal OpenVR configuration were preserved in a 34-file manifest. Every candidate installation has another paired build/settings backup. The final local installation receipt records installed hashes, clean timing results and environment cleanup.

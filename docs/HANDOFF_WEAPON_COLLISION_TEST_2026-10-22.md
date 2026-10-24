# Weapon collision correction — C24 minor swing and withdrawal

> Dustin accepted C24 on October 24. The [detailed release handoff](HANDOFF_WEAPON_COLLISION_RELEASE_2026-10-24.md)
> records C25 diagnostic cleanup, final hashes, local merge and recovery. Pending
> test/installed-state statements below describe the time of each trial.

## Current installed state — C24, October 24

C24 is installed for Dustin's natural headset test. His explicit testing offer
remains active: no simulator/gameplay acceptance run was performed after this
implementation. His existing SteamVR session was preserved; Metro was closed
at installation. Testing ownership/handoff rules are saved permanently in
`C:/Users/Dustin/.codex/AGENTS.md`.

- DLL SHA256: `AE883959E7D980E342385B9AFB9D6DE5E71379D3396DD96F95FB4D655381774B`.
- PDB SHA256: `F95F48C50DC8021A6102F6D30CF3CB404589DC061673164994B9EC9B18970952`.
- Prior C23 binary pair and affected sources/settings:
  `Builds/knife-swing-20261024/baseline`.
- Release build, 41-name binary audit, all 63 C++ programs, and diff checks pass.
  The knife program contains 112,178 checks.

C23 could become eligible again when the blade passed through an interior
query gap and then contacted the exit surface during withdrawal. C24 associates
contact with a physical arm gesture as well as the completed query sets. The
same gesture cannot repeatedly strike one target, the initial opposite/return
gesture cannot become a second hit, and clearance records the current gesture
so a subsequent contact needs a fresh gesture after that boundary.

At least 1 cm of net controller movement, both in tracking space and relative
to head translation, qualifies a gesture. There is no minimum swing speed or
timed attack window. The existing raw controller snapshot is reused: gamepad
walking and scenery correction cannot qualify a swing. Small tracking jitter
cannot accumulate path length to meet the net-distance requirement. Contact
still uses the complete visible blade, existing native damage, and NPC filter.
Collision transforms and stereo rendering are unchanged. There are no extra
physics queries, object searches, allocations or logging.

Automated controls cover speeds from 0.001 to 6 m/s at 60/72/90/120/144 Hz,
stationary/jitter-only input, walking-only input, stale poses, sustained contact,
interior misses, withdrawal and a separate new stab. These establish policy
behavior, not physical-headset acceptance. Dustin will test the minor movement
threshold and withdrawal feel naturally.

## Previous C22 state — October 24 collision and alert follow-up

C22 is installed on `codex/weapon-collision`, with controller collision active
and `ik_arms=1`. The game and isolated simulator session have been closed.
Dustin can start his normal SteamVR connection and Metro himself. No publication
or Next-Gen work was performed. Historical candidate sections below are retained
as evidence, not descriptions of the currently installed build.

- Candidate: `Builds/collision-alert-20261024/candidates/c22`.
- DLL: `AD5D3A503E9862DEEFE8F51EB7FFAEAA173A7B220B543D8CE8E55EB0B8C6196D`.
- PDB: `E1604AFEC4105EE640F0BA1B65952A2F50675345F9F3125F7DD2A6D0E8F6CAED`.
- C20 recovery pair: `Builds/collision-alert-20261024/pre-install-c21`.
  Fresh pre-session C19 and settings/saves are preserved in this day's `baseline`.
  Restore binaries only with Metro closed; never overwrite later player saves.
- Collision catalogue remains
  `E1FA0BD9D3F67D1415ACF9865A4847FF9ECE9C748DF6FA342E66EFFE0A6D43B2`.

### Measured causes and changes

The native projectile query used to sample the physical blade emitted a
"bullet flyby" sound event even without contact. C20 suppresses that exact event
factory call only inside a registered physical-knife query. C19's full-blade
contact behavior remains: no swing-speed, swing-distance or attack-window gate.
Native damage, actual impact events, ordinary gunshots and footsteps keep their
existing behavior. The knife-holding hand/grip/blade still ignore NPC collision.

The sticking trace exposed two defects in this game's old PhysX capsule/triangle
sweep: a positive back-face alignment bias rejects valid short hits, and the
back-face extrusion misses a cap. C21 orients a stack copy of the triangle toward
the sweep during the mod's own both-sided collision queries. Native game queries
outside that scope and the underlying mesh are unchanged. The hook validates
the supported PhysX binary and function signature. Rotation sweeps retain skin
clearance, avoiding acceptance of a pose within native floating-point noise.

A second measured stall spent the 32-query budget trying to turn before sliding.
C22 gives checked sliding priority for one frame after a budget-limited solve
that made no progress, then restores normal ordering. The budget stays at 32;
no extra camera, render target, global search, allocation or diagnostic logging
was added to the per-frame path. Controller alignment and blade geometry were
not adjusted to conceal collision problems.

### Verification

Private evidence is under `Builds/collision-alert-20261024`.

- Default Release and no-grip Release builds and 41-name binary audits passed.
  All 63 C++ programs passed. The added sliding regression has 1,978 checks;
  it passes C22 and fails against the exact C21 header baseline.
- The standalone native PhysX test verifies the measured short-hit correction,
  front/back equivalence, original distance clipping, unchanged input geometry,
  nested scope and unchanged ordinary game queries.
- Installed production solver: 54 gun and 54 hand rub/rotate/withdrawal paths
  all return to their clear targets. Independent overlap checks over 54 gun
  paths report no penetrations; all stay within the 32-query budget.
- Actual lower-crate controller tests: `c22-crate-cycles02.jsonl` records 2,401
  coherent frames, including 904 left-hand and 1,128 gun contact frames. Both
  release at the end, with no invalid solve. `c22-knife-crate-cycles02.jsonl`
  records 1,717 held-knife frames; the free hand and held rig also release.
  Both-eye captures were inspected. The exact lower-crate face native control
  hits at 0.396273285 m. The earlier drifting-player and unheld-knife runs are
  excluded from these results.
- Rear contact with a live guard: `c22-slow-tip05.csv` and
  `c22-slow-mid01.csv` use 0.05 m/s controller movement; median visible tip speed
  during the final approach is 0.05020 m/s. Tip-first and transverse mid-blade
  contact both kill. Passive native health observations record initial lethal
  damage of 2.55 and 10.2 respectively. The guard remains facing away through
  the last living sample. No AI hold, incoming-damage suppression or artificial
  instant kill is used. These prove slow rear-contact kills, not an independently
  decoded internal AI-awareness/stealth classification. Post-death damage
  callbacks were also observed while the mid-blade remained in the falling body;
  this run is not proof of exactly one callback per sustained corpse contact.
- Final event control (`c22-059-gun-events.json`): 17,484 physical knife queries
  create zero flyby events; nine ordinary gun queries create nine flyby events.
  Other native events continue. This isolates the unwanted pre-contact alert
  source without globally silencing AI hearing.
- Initial slow-contact attempts behind the guard at (429.185, 14.651) placed
  the player in a box. The trace identified real blocking scenery; those runs
  do not establish failed enemy contact. Another pass above the crouching
  guard's body correctly caused no damage. Neither result was used to weaken
  scenery collision or enlarge the damage reach.
- Clean C20/C22 simulator timing captures preceded diagnostic injection.
  First matched runs both measured approximately 5.07 ms mean GPU time.
  Pooled frame-interval p95/p99 were 11.10/11.81 ms for C20 and 10.63/11.36 ms
  for C22. No regression was observed in this setup; run variation prevents a
  speedup claim. This is not physical Galaxy XR or cross-GPU performance proof.

The fresh October 24 protected-file comparison found only the candidate DLL/PDB,
Steam play metadata and one test-generated `user.cfg` statistics line changed.
The configuration was backed up and restored; saves, normal OpenVR registration,
SteamVR settings, native modules and VR menu settings match that fresh baseline.
No private proof DLL was installed in the game directory. The final remaining
acceptance is natural movement, contact feel and visuals on Dustin's Galaxy XR;
simulator results cannot establish that subjective headset behavior.

## Previous C19 state — October 23 contact follow-up

C19 is installed on `codex/weapon-collision`. It removes the physical knife's
speed, stroke-distance, attack-window and timed-rearm requirements. The current
full blade is queried on every admitted held frame, including stationary contact;
five blade-point travel segments cover movement between fresh completed poses.
Motion without a native collision does not dispatch a melee impact. The knife
uses the existing visible world pose, native damage and native target ownership.
C18's scenery collision, NPC filtering, arm twist and alignment remain unchanged.

- Candidate: `Builds/knife-contact-20261023/candidates/c19-contact`.
- DLL: `6F847ECE92DDB57CC460A96D5B57B1FFCFB7D9CB9C9308766625995A7E076ECA`.
- PDB: `297D27951E0F5AA2135C4165C6D2B1993DBA026BF512F27070181C33949CA1CC`.
- Recovery pair: `Builds/knife-contact-20261023/baseline/030-d3d11.dll` and
  `031-d3d11.pdb` (C18). Restore the pair only with Metro closed; preserve later
  saves/settings. No publication or Next-Gen port was performed.

All 63 C++ programs and the Python/source/discovery checks passed. The knife
suite includes 105,589 checks, covering slow/stationary contacts, frame gaps,
invalid poses, cancellation and independent target deduplication. Default Release
build and the 41-name release boundary audit passed. Two production inputs changed
from C18; the other 258 sealed inputs match. These are build/policy checks, not
proof of AI awareness or physical-headset behavior.

Actual simulator-driven contact with a live human NPC produced native type-3
knife damage: health 1 to -0.700000048, damage 1.70000005, flags 1536. Measured
controller speed at impact was 0.050000335 m/s; visible tip speed was
0.05028897 m/s. The linear approach took 9.281 seconds. This establishes damage
from genuinely slow blade contact below the old speed requirements. The private
fixture suppressed incoming player and AI-to-AI damage to keep the encounter
available; it did not set the target's awareness or position during this run.
The target moved and turned naturally. This does **not** establish an unaware
stealth kill. Evidence: `c19-linear-09.csv`, `c19-linear-09-analysis.json` and
`c19-142-guard.json` under the private candidate folder.

Outstanding verification includes unaware rear-contact stealth behavior, clean
held-knife frame-time comparison and native asynchronous contact deduplication.
The current implementation suppresses repeated contacts with the same resolved
actor across consecutive query frames and rearms after a miss frame. Additional
post-death damage was observed in another private setup; its cause is not yet
established. No custom awareness classifier or artificial instant kill has been
added. Do not treat this candidate as completed stealth acceptance.

The task-owned instrumented Metro process exited normally through Quit Game;
its isolated simulator runtime was closed before Dustin's headset test. All
protected save/configuration/native-module files matched the fresh baseline
before normal SteamVR started. Only the C19 DLL/PDB and Steam's play metadata
differed. The one changed `user.cfg` statistics line was backed up and restored.
No private proof DLL is installed in the game directory. Normal SteamVR was
started at Dustin's readiness confirmation; he will launch his headset/game
himself. Preserve his testing session and later save/settings changes.

## Previous C18 installed state — retained evidence

C18 is installed on `codex/weapon-collision`, with collision enabled and IK arms
enabled. It addresses the rear knife-entry obstruction, accumulated sleeve twist,
and the measured zero-depth overlap that could trap a hand or weapon. The C16
lower-crate implementation remains intact. This is a local test candidate; no
push, publication or Next-Gen port was performed.

- Candidate: `Builds/stealth-knife-arm-20261023/candidates/c18-ambiguous-overlap-recovery`.
- DLL: `79AC2A7FA01078D1C9E8A968E52AE4356EDE88CC4FD3562688ED9448DCA7F4D2`.
- PDB: `BC413523CB1F2D929E7A83DD098D5469EC4D7C3FC5845BE0818A4900B1A164EF`.
- Catalogue remains `E1FA0BD9D3F67D1415ACF9865A4847FF9ECE9C748DF6FA342E66EFFE0A6D43B2`.
- Install receipt: `Builds/stealth-knife-arm-20261023/install-c18.json`.
- C16 rollback pair: fresh `baseline/030-d3d11.dll` and `baseline/031-d3d11.pdb`
  under that folder; the immediately preceding C17 pair is in `before-c18-install`.

The test-owned Metro process exited normally through Quit Game. Its isolated
SteamVR simulator was closed. Normal OpenVR registration, SteamVR settings,
Metro settings and saved games match the fresh pre-work baseline. Only the
installed DLL/PDB and Steam's LastPlayed metadata differ. Native statistics
changed by test kills were backed up and restored after exit, with all other
configuration lines verified identical. No private proof DLL is installed into
the game directory; injected probes existed only in the closed test process.

### Diagnosis and changes

The entire knife-holding rig shares one constrained parent. An NPC blocking its
hand or grip can therefore hold back the blade even when the blade's own filter
ignores that NPC. The knife-holding hand, grip and blade now ignore verified
character controllers and their animated body parts. Exact ownership/type
validation remains required. Other scenery still blocks the knife; ordinary
free hands and guns retain their character collision behavior.

The forearm's fractional twist bones previously consumed an indefinitely
unwrapped wrist angle. A full wrist revolution could leave a fractional bone
rotated 180 degrees at the original controller pose. Sleeve twist now stays in
the principal +/-180-degree range and returns across that boundary with a bounded
720-degree/second rate. Singular poses hold the previous valid value. The tracked
palm, hand alignment and equipment targets are unchanged; equipment targets are
captured before the sleeve deformation. One clock sample serves both arms/eyes.

The snag was reproduced against a native one-sided world triangle mesh. Its
zero-distance MTD query returned zero depth and exactly the opposite sweep
direction as a fallback normal, so recovery could not move while withdrawal
remained blocked. On that specific uninflated ambiguous overlap, C18 retries the
same native scene/filter/capsule/pose with both-sided MTD. Only a valid measured
negative depth replaces the conservative contact. Ordinary sweeps are unchanged.
The extra call is charged to the existing 32-call budget; no additional camera,
render texture, global search, allocation or per-frame diagnostic was added.

### Verification and limits

Private evidence is in `Builds/stealth-knife-arm-20261023`.

- Watched the complete 38.899-second October 23 video through the final frame;
  all 2,334 frames decoded and the full temporal sheets were reviewed.
- Default Release and the isolated no-grip/shared-body build pass binary audits.
  All 63 C++ programs and the Python/source/discovery suite pass. All 260 sealed
  production inputs still match the tested C18 build. Only five production
  source files differ from C16; blade geometry, native damage, motion thresholds,
  calibration, stereo resources and runtime resolution policy remain unchanged.
- Called the installed production NPC filter against 60 character body parts,
  15 controllers and 2,644 other solid shapes: no knife-rig NPC blockers, all
  2,644 other solids retained, no filter faults. C16 blocked all 75 NPC shapes
  for the hand/grip in the corresponding control.
- Called the installed production overlap query on the measured trapped shape:
  one-call control returned the original zero-depth blocker; the budgeted retry
  returned a finite -0.245273 m depth. The solver moved 1.24221 m with five calls,
  stopping at subsequent real scenery rather than crossing it.
- Actual C18 rear knife entry produced native type-3 damage, 0.7 to -2.7 health;
  the recorded impact origin was behind the NPC and travel followed its forward
  direction. No knife collision blockers were recorded during that stroke.
  Another moving-target stroke produced 1.02 native damage and killed its target.
  These demonstrate entry and native damage, not an unaware-AI stealth-kill
  acceptance test. No damage multiplier or artificial instant kill was added.
- The earlier C17 isolated tip control hit from sample 4 of 5 and caused 3.4
  native damage; a rear control hit from sample 3 of 5 and caused 0.255 damage.
  C18 retains that exact five-sample blade/motion/damage code. The C18 moving-
  target run contacted nearer the blade base, so it is not counted as another
  isolated tip-only proof.
- Repeated two full wrist turns per arm: 2,927 right and 2,938 left fresh valid
  samples; sleeve values remained bounded. Both-eye images at 0/180/360/540/720
  degrees were inspected; full turns returned consistently without retained
  winding. Hand/equipment invariance checks also pass.
- Held-knife crate contact/rotation/withdrawal: 2,278 coherent snapshots, all
  histories valid, maximum 32 calls; knife identity 5 confirmed 947 held samples.
  Both hands constrained against scenery and the held rig ended clear before
  release. Both-eye contact images were inspected.
- Gun crate cycles: 1,799 coherent snapshots; left hand constrained 298 times and
  released. Raised gun withdrawal then gave 720/720 valid, clear samples. Four
  lateral wall cycles gave 2,272 valid snapshots, maximum 32 calls; left hand
  released. The low gun endpoint in that crate-facing lateral test remained at
  real scenery contact, so it is not counted as a clear gun endpoint. Passive
  recording also confirmed supplementary cooked-mesh contacts missed by the
  native scene, preserving the lower-crate path.
- Clean C18 timing before diagnostic injection: 1,919 frames, 2268x2520 per eye,
  same scene/camera/poses/health: new-frame median/p95/p99 =
  9.009/10.445/11.202 ms. C16 control medians were 9.001-9.436 ms, p95
  10.464-10.929 ms and p99 11.102-11.669 ms. No material slowdown was observed
  in these controls. Private standby settings differed between some controls;
  see `timing-final-c18-summary.json` and the per-run metadata. This is not a
  physical-headset, cross-GPU or zero-cost performance claim.

The remaining acceptance is physical Galaxy XR/SteamVR feel: a controlled
unaware rear stab, wrist comfort and natural contact/withdrawal gestures. Saved
simulator poses and native traces cannot establish those physical sensations or
guarantee every AI awareness state or decorative model. Launch normally with
the headset's SteamVR runtime; no private simulator override is needed.

## Previous C16 handoff — retained evidence

## Current installed state — October 23, 2026

C16 is installed with collision automatically enabled on `codex/weapon-collision`.
The lower crate with logs behind/right of the starting save now participates in
hand, gun and held-knife collision. C13 remains the reversible baseline. This is
a local candidate, not a public release or physical-headset acceptance claim.

Candidate: `Builds/weapon-collision-20261022/candidates/c16-bounded-static-refresh`.

- DLL: `CAF0D1ECDDDA56B5AFB0F1CD325E5E3C65373F4E574ABA041A4C8EE38026BEB3`
- PDB: `8D164CB41E3E0138DE23A1F2F65EE1529E86A51274497C9BD302DBB0570D0E98`
- Catalogue: `E1FA0BD9D3F67D1415ACF9865A4847FF9ECE9C748DF6FA342E66EFFE0A6D43B2`

Steam legacy build 3790582 / EXE 1.0.0.3 remains installed. Next-Gen support stays
deferred. C14–C16 do not change alignment, aim calibration, native melee damage,
motion thresholds, blade samples, stereo resources or runtime resolution policy.
The C13 local-body and NPC blade filter corrections remain in place.

## Diagnosis and final implementation

The exact lower crate is shipped entity 64273 (`st_l05_grizmond_1329`), model
`static/covers/covers_woodcase_021`, Lost Tunnels. Its authored `04 04` tail skips
native body creation; its live CStatic `+110` body is null. All three PhysX scenes
and both physical/relaxed sweep controls miss the lower face. Its original cooked
triangle meshes hit it. This is not a scene-selection or trigger-filter problem.
Whether the player can walk through the crate was not established.

`WorldStaticNative.h` supplements native scene sweeps using the engine's spatial
AABB query and cooked-mesh cache. Only visible exact CStatic instances without a
native body qualify. The callback snapshots authored transforms and retains asset
name tokens under the spatial read lock. Resource lookup/release occurs after
that lock; cooked resources are strongly retained. Positive orthogonal SRT is
preserved exactly. Reflection, shear and unsupported contracts are rejected.
No native scene actor/body is inserted or changed.

The independent lower-face control hits at 0.396273285 m; signed penetration
controls agree within 1.2 micrometers. Scene and mesh sweeps share the existing
32-call narrowphase budget. One additional shared local spatial lookup serves the
active roles and both eyes; bounds reject irrelevant mesh parts before sweeping.

C16's spatial coverage is rebuilt from current/previous-frame role demands;
only same-frame requests expand an existing result. It no longer accumulates
distant geometry while walking or remains stuck with an overflowed search area.
The 101-step walking control remains local. A live cache control recovers from
a failed 100 m request to a valid local request with 13 candidates next frame.
Supplementary cache failure preserves ordinary native wall/prop/NPC collision.

The cache is fixed at 456,776 bytes: 64 nearby instances, 128 resources and 64
parts/resource, with negative lookups cached. Overflow or unsupported resources
fall back to native scene collision. This is not coverage proof for every
decorative model in every level. There are no new GPU resources, hot-path heap
allocations, global searches, duplicate eye solves or per-frame diagnostic strings.

## Verification

Private evidence is under `Builds/weapon-collision-round2-20261022`; no proof DLL,
instrumentation or private OpenVR registry is installed into the game.

- All 63 C++ programs and all self-contained public-source tests pass, including
  1,125 focused geometry/cache-policy checks. Default Release and the isolated
  `MetroControllerGripHands=false` build pass binary diagnostic audits. All 260
  sealed production inputs still match the tested C16 build.
- Clean C16 crate hand/gun cycles: 2,700 coherent snapshots, all histories valid;
  left/gun constrained 1,040/1,370 times; maximum 32 calls; final clear with one/four
  queries (`c16-01-crate-cycles.jsonl`).
- Clean C16 held-knife crate cycles: 2,696 coherent snapshots, all left/right
  histories valid; constrained 950/1,061 times; geometry identity 5 confirms the
  three-proxy knife rig; final clear after withdrawal/release with one query
  (`c16-01-knife-crate.jsonl`). Both eye images were inspected. Darkness limits
  fine visual assessment.
- Final fresh, uninstrumented C16 process: four translating/rotating wall cycles,
  2,401 coherent snapshots, all left/gun histories valid; constrained 851/887
  times; maximum 32 calls; both final histories clear with one query
  (`c16-02-walls.jsonl`, `c16-02-wall-summary.json`). Module inventory excludes
  private proof/Frida modules. Stereo startup and original-save loading pass.
- Earlier C14 clean crate/knife/wall controls and normal checkpoint reload pass.
  Private controls passed 16 contacts and 16 rotating withdrawals. Across 1,000
  local lookups, nine initial cache loads stayed at nine; mean lookup was
  0.003696 ms. This instrumented micro-control is not a headset FPS claim.
- C15's live fault control deliberately disabled supplementary geometry. Native
  hand/gun wall collision stayed valid, capped at 32 calls and cleared on retreat.
  C16 retains that fallback branch unchanged.

### Blade damage

The five original blade samples include exact base and tip. Ordinary C13 traces
proved tip sample 4 (origin match 0.0404 mm, health 1 to -2.4) and base sample 0
(match 0.599 mm, health 1 to -0.7). C16 leaves that melee code unchanged.

Current C16 ordinary forward and side-on strokes caused native health loss too.
The forward fixture aimed with the tip, but its actual damage matches sample 3
at 0.1205 mm; it is not labelled an exact-tip proof. The side-on trace has 25.9 mm
of native camera/world-conversion offset and is not used for exact attribution.

The three interior samples were individually isolated in the private process:
only the selected original ray was forwarded, with no origin, direction, range
or native collision-filter changes. Measured native health subtraction:

| Blade fraction | Sample | Before | After |
| --- | --- | --- | --- |
| 25% | 1 | 1 | -2.4000001 |
| 50% | 2 | 0.972973585 | 0.292973578 |
| 75% | 3 | 0.292973578 | -0.387026429 |

These are damage-path controls, not claims that each interior sample naturally
won the first hit with all five rays active. Private controls suppressed AI-to-AI
and incoming player damage, retained player-to-NPC damage, and did not write NPC
health. A temporary NPC-capsule experiment was restored before these three tests;
the release filter remains unchanged. Several failed fixtures were limited by
nearby props/hand contact, moving targets or preparation inside a contact. No
speculative damage/collision change was deployed from them. All five rays were
restored and normal process exit removed all instrumentation. See
`c16-blade-damage-summary.json` and its referenced raw receipts.

### Frame timing and remaining physical acceptance

Matched clean-process trials use the same save camera/torch state, controller
poses, private null-HMD runtime and 2268×2520 eye size. C13 has 1,919/1,922 frames;
C16 sequential samples 03/04 have 1,919/1,922. C16 samples 01/02 are excluded
because the timing fixtures briefly overlapped. Reload-position and older
resolution samples are also excluded.

C13 frame-ready medians: 9.058/9.247 ms; p95: 10.810/10.689; p99: 11.727/11.615.
C16 medians: 9.227/9.263 ms; p95: 10.642/10.520; p99: 11.580/11.174.
GPU medians vary: C13 4.932/5.356 ms; C16 5.782/5.431 ms. These measurements do
not establish zero overhead or performance across hardware. The necessary added
cost is a shared local spatial query plus bounded mesh sweeps. Full distributions
are in `c16-matched-timing-summary.json`.

Galaxy XR/SteamVR physical wrist feel, actual controller motion and fine stereo
occlusion still require Dustin's headset use. Native runtime traces, simulator
input and mirror inspection cannot substitute for that final acceptance.
Other headsets and AMD/NVIDIA hardware have not all been runtime tested.

## Preservation and rollback

The task-owned game and private null-HMD runtime are closed after final checks.
C16 stays installed and enabled for a normal Galaxy XR launch. Normal OpenVR/
SteamVR settings, saves and native binaries are hash-checked against
`before-lower-crate-attribution-20261023/manifest.json`; only the intended DLL/PDB
and Steam's LastPlayed metadata differ. The separately captured active AppData
`user.cfg` is checked too. Only task-created `xbox_net_data` knife-test counters
were restored, with the pre-restoration file backed up; all other fields were
byte-identical. Preserve later user changes over older snapshots.

C13's matching DLL/PDB/catalogue remain at
`Builds/weapon-collision-20261022/candidates/c13-npc-body-blade`.
Rollback when Metro is closed by restoring that matching pair and catalogue;
C13 DLL is `11DD45AB12A5A90CB7686A11C3C171B055E637760B8AF9DE6C192F08C8D05888`.
Do not install the isolated no-grip build or restore save/SteamVR snapshots as
part of DLL rollback. No push or publication was performed.

The records below are historical intermediate states. Installed-state claims
and pending items in those records are superseded by this C16 section.



## Earlier C14 adapter verification (historical)

C14 (`CCAB0578E75AB8F78C8D9889330B457BB2FD1AAC021205AB5AF11139319DCB43`)
implements collision against nearby CStatic props whose native physics body is
absent. The candidate pair/catalogue is preserved in
`Builds/weapon-collision-20261022/candidates/c14-static-cooked-geometry`.
C13 remains the reversible baseline; temporary C13 timing-control installations
are recorded separately. Final installed state and NPC/performance checks are
still pending at this documentation update.

The lower crate is shipped entity 64273, `st_l05_grizmond_1329`, using
`static/covers/covers_woodcase_021` in Lost Tunnels. Its authored tail bytes `04 04`
select false / category 4 / false at native `8FA310`, deliberately skipping body
creation. The live CStatic instance has a null `+110` body. All three PhysX scenes
were queried; physical and relaxed filters both miss its lower face. The old
60-row nearby list was incomplete, but the replacement all-scene probe emitted
all 13 nearby actor rows. Changing scene selection or including triggers is not
supported by that evidence.

C14 reuses native spatial AABB lookup `8F4D90` (center and half extents, not min/max)
and the native cooked-mesh cache `73B810`. Only exact CStatic spatial/entity types,
visible models, and absent native bodies qualify. The spatial callback snapshots
transforms and retains interned asset names. Resource lookup happens after its
read lock; the engine's name interface is represented by a retained name snapshot,
so engine entities and visuals are not retained across that lock. Native cooked
resources remain strongly referenced in a bounded 128-entry cache; 64 nearby
instances are allowed. Negative lookups are cached. Scene changes invalidate the
cache, and every frame refreshes nearby instance transforms/visibility. Positive
orthogonal SRT is preserved exactly; reflection/shear is rejected rather than
approximated. World bounds come from the cooked meshes, not visible-box guesses.

Direct PhysX geometry sweeps use the original meshes and signed MTD flag `0207`.
The lower-face sphere control hits at 0.396273285 m (radius 0.01 m); independent
penetration controls agree within 1.2 micrometers. No native scene actor/body is
created, no native player/NPC collision is changed, and no new render resources,
placement, aim, damage, motion thresholds or blade sampling changes are included.
One shared spatial broadphase result serves hands/gun/eyes; only intersecting mesh
parts receive narrowphase queries. Scene and mesh sweeps share the existing
32-query solve budget, now accounted as actual native calls. The spatial lookup
is additional and shared, outside that narrowphase budget. Release code contains
no measurement counters, scans, captures or per-frame diagnostic strings.

Verification so far:

- All 63 C++ programs and all self-contained public-source tests pass, including
  919 new transform, bounds, hit-selection and native-query-budget checks. Default
  Release and its binary diagnostic-marker audit pass.
- Private live adapter controls passed 16 contacts and 16 rotating withdrawals.
  Across 1,000 repeated lookups, nine mesh-cache loads stayed at nine; lookup mean
  was 0.003696 ms. This instrumented micro-control is not a headset FPS claim.
- Clean C14 PID 39652 passed two lower-crate hand/gun cycles: 2,999 coherent snapshots,
  all left/gun histories valid, 872/1,285 constrained snapshots, maximum 32 native
  narrowphase calls, both final histories unconstrained with one query.
- Four clean translating/rotating wall cycles passed: 1,800 coherent snapshots,
  all left/gun histories valid, 836/856 constrained, final clear with one/two queries.
- Held-knife lower-crate cycles passed: 3,299 coherent snapshots, all left/right
  histories valid, 823/950 constrained, maximum 32 queries, final clear with one
  query. Geometry identity 5 confirms the three-proxy knife profile was active.
  Both eye contact images were inspected. Darkness limits fine visual assessment.
- Normal checkpoint reload completed. Earlier C14 timing samples 01/02 followed
  a reload at a different camera position and are excluded from a matched-build
  comparison; fresh-launch timing comparison is underway. Physical-headset and
  additional live NPC blade-region verification remain pending.

Private evidence/replay tools are under
`Builds/weapon-collision-round2-20261022`; none is in the game installation or
release source. All protected save/settings/native binaries stayed unchanged
through the first clean candidate run; Steam updated only LastPlayed in its
appmanifest. The separately captured active AppData `user.cfg` also stayed byte
identical through normal exit. Preserve later user changes over older snapshots.

## Earlier C13 continuation record (historical)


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
fix the confirmed lower crate's collision-query miss, and complete physical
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

Dustin subsequently confirmed that the reported object is this lower crate.
Do not ask for its identification again or treat that as a stopping condition.
No blanket filter, primitive, world transform, damage, or native-object mutation
was deployed.

The subsequent background archive investigation identifies authored entity
64273, `st_l05_grizmond_1329`, model `static/covers/covers_woodcase_021`, in
`2033/l05_lost_tunnel`. Its exact authored matrix places the visible crate under
the separately identified dynamic logs (`static_4732`, `drova_01`). The model
and `.nxcform33x` both contain the lower face. Offline triangle intersections
using the measured live query origin/direction hit the rendered face at
0.40712 m, the first cooked mesh at 0.40712 m, and its separate collision part
at 0.41697 m. The same lower live scene sweep instead continued 2.20735 m.
Evidence: private `lower-crate-near-entities.json`,
`lower-crate-asset-comparison.json`, and extracted source hashes. The level
decoder independently validates all 1,168 direct static visual bounds against
their vertex streams within the file's 0.00101 m padding. This is STATIC asset
and authored-instance evidence; live crate-actor attribution remains open.

An audit also found that `scene-physical-shapes.cpp` prints at most 60 nearby
shape rows, and the prior result reaches that limit. Its whole-scene flag
histogram and later per-actor shape-cap check remain valid, but the absence of
a crate row cannot establish that its actor is missing. The native physics
singleton has three scenes; only the controller scene was queried previously.
A new private one-shot `scene-crate-audit` diagnostic compiles successfully,
compares all scenes, and reports nearby output truncation explicitly. It has
not yet been run. No production change is justified until this discriminator
resolves whether the issue is scene selection, filtering, or missing registration.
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

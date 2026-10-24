# Weapon collision and physical knife release handoff — October 24, 2026

## Accepted state and closeout

Dustin accepted C24 on Galaxy XR/SteamVR: “Yeah that feels way better.” This
acceptance follows his C22 improvement report and his rejection of C23's extra
hit during withdrawal. The final closeout build, C25, retains C24's gameplay
implementation and removes old diagnostic work. C25 has build/static/native
library verification, not a separate physical-headset acceptance run.

The authorized Git operation is a **local commit and merge** of
`codex/weapon-collision` into `main`. No push, PR, upload, or public release was
requested. Exact commit/merge identifiers and file receipts are recorded in
`Builds/weapon-collision-closeout-20261024/git-closeout.json` after the merge.
This document supersedes older installed-state and pending-C24-test statements
in the investigation notes. Those notes remain useful historical evidence.

- Repository: `D:/Projects/Metro2033ReduxVR-Public`.
- Game: `H:/Games/Steam/steamapps/common/Metro 2033 Redux`.
- Accepted C24 DLL: `AE883959E7D980E342385B9AFB9D6DE5E71379D3396DD96F95FB4D655381774B`.
- Final C25 DLL: `929AA58A9B3246F7B58FCB65F83306DE294D260032114C0EF6F090F5ED15C281`.
- Final C25 PDB: `940F330BBAA7B32D011932D321B1B8CF0E585523540EB287A41AE5172906D8D6`.
- Candidate and archived symbols: `Builds/weapon-collision-closeout-20261024/candidate-c25`.
- C24 recovery pair: that folder's `baseline/d3d11.dll` and `baseline/d3d11.pdb`.

## Final behavior

Hands, sleeves and held equipment use the existing world depth resource rather
than always drawing in front of scenery. The actual and cached replay viewports
are changed/restored together. Native draw ownership markers are retained, and
excluded cutscene/native presentation paths keep their established behavior.

Free hands and guns collide with native scenery, props and supported characters.
The **entire knife-holding rig**, including the hand and grip, ignores verified
NPC controller/body shapes so an NPC cannot hold the shared parent back before
the blade enters. Scenery continues to block it. Native ownership validation
separates NPCs from ordinary solids; there is no blanket dynamic-object bypass.

Knife damage requires actual native blade contact and a very small physical
arm gesture. At least **1 cm of net movement** must occur in both absolute
tracking space and relative to head translation. There is no minimum swing
speed or timed attack window. Tracking jitter cannot accumulate travelled path
length to meet a net-distance threshold; walking alone and collision correction
cannot qualify a swing. Raw controller snapshots already available to equipment
are reused. The full visible blade and five point-travel segments still own
the collision samples, including the tip. Movement alone does not dispatch a hit.

Native damage, hit materials, ownership, impact effects and native target
modifiers remain in charge. No custom awareness classifier, damage multiplier,
artificial instant kill, player invulnerability or AI freeze ships. Damage on
rear contact can be lethal, but the private tests did not decode Metro's internal
stealth classification. Ordinary melee-button attacks retain their native path.

One physical gesture cannot repeatedly damage the same target. Completed blade
and travel query sets provide contact-clearance evidence. A single missed set
does not rearm a target; incomplete/cancelled sets cannot prove separation.
Clearance records the gesture that cleared. A fresh gesture is required for a
new contact, and an initial opposite/withdrawal gesture is rejected as a second
stab. Late native callbacks cannot rewind that boundary. Different targets have
independent entries; a full table does not evict a still-active target. Haptics
are dispatched only for accepted native impacts.

## Investigation and iteration history

The original request was to replace foreground overdraw with collision while
preserving alignment, with an NPC penetration exception for the knife. Later
reports expanded the work to hands drawing over the knife/enemies, crates with
missing collision, phantom/permanent sticking, unreliable slow/tip attacks,
twisted sleeves, premature alerts and multiple hits during one stab.

| Stage | Findings and outcome |
| --- | --- |
| Initial collision / C09 | Foreground/depth and hand-bound problems remained. Dustin rejected the result in the complete October 22 recording. Early simulator passes were insufficient. |
| C11–C13 | Corrected the right-hand palette source, real/cached viewport depth, shared custom-equipment depth and rotating withdrawal. Added bounded native collision and documented remaining lower-crate failure. |
| C14–C16 | Identified the lower crate's native scene object and added bounded cooked-mesh handling for props that have no ordinary native physics body. Retained native scene queries for other geometry. |
| C17–C18 | Verified NPC part/controller ownership; extended knife exceptions to its hand/grip. Bounded accumulated sleeve twist and handled measured zero-depth overlap recovery. |
| C19 | Removed the old swing-speed, distance, timed attack-window and timed rearm policy at Dustin's explicit request. Continuous full-blade contact replaced motion-only attacks. |
| C20 | Found that native physical-blade projectile queries emitted a bullet-flyby sound even without impact. Scoped suppression removes only that specific factory call. |
| C21 | Reproduced two native PhysX back-face capsule/triangle defects and corrected them only inside mod collision queries. Added rotational skin clearance and checked transform ordering. |
| C22 | Solved rotation refinement starving sliding under the fixed query budget. Native rub/rotate/withdrawal matrices and lower-crate controller cycles pass. Dustin reported the overall result was much better. |
| C23 | Replaced rearming from a missing impact frame with completed query-set tracking. Automated checks passed, but Dustin still felt another hit during withdrawal. This was not treated as completed acceptance. |
| C24 | At Dustin's revised request, added the 1 cm physical gesture and gesture-aware withdrawal suppression. Dustin accepted its feel. This supersedes his earlier stationary-contact-only requirement. |
| C25 | Release cleanup only: removed unconditional shader disassembly dumps and restricted present-step traces to explicit harness builds. Gameplay code remains byte-identical to C24 source. |

Referenced user recordings include October 22 `07-03-17.mp4`, October 23
`12-41-18.mp4`, `16-31-39.mp4`, and `18-32-07.mp4`, under
`C:/Users/Dustin/Videos`. Complete-video review and extracted evidence are
documented in the historical handoff and corresponding private investigation
folders. Do not replace those recorded observations with an isolated still.

The “flat screen in headset” startup report and Next-Gen question were also
investigated during this conversation. The supported target remains the legacy
Redux executable/OpenVR route. Next-Gen porting was explicitly deferred; no port
or alternate VR backend was implemented. Galaxy XR is Dustin's headset and
SteamVR/OpenVR is the supported runtime; do not repeatedly ask him to identify it.

## Measured collision causes

The visible right hand uses a private frozen/articulated bone palette. The
initial proxy lookup used Metro's other uploaded animation and could place its
centre approximately 97 cm from the palm. Collision now reuses the exact palette
already used for the visible grip/placement, without an additional GPU read.

The lower crate is entity 64273, `st_l05_grizmond_1329`, using
`static/covers/covers_woodcase_021`. Its scene object lacks the ordinary physics
body at the measured native field. A spatially bounded cache loads/cooks the
actual static parts and shares per-frame coverage among the rig solves. Cache
identity, scene changes, destruction and coverage invalidation are handled.
This supplements the native collision route rather than guessing a crate box.

The later phantom/sticking trace isolated Metro's native capsule/triangle leaf:

1. A positive back-face alignment bias could reject a real short-distance hit.
2. Back-face capsule extrusion missed a cap even with the both-sided flag.
3. Rotation refinement without skin could accept clearance inside native float
   noise; the subsequent overlap recovery could push across the surface.
4. An obstructed rotation could spend all 32 calls before tangential movement.

`WorldCollisionMesh.inl` orients a stack copy of a single triangle against the
sweep only under a thread-local mod query scope. It does not change the mesh,
capsule, requested distance, or ordinary native game queries. Installation checks
the supported PhysX PE timestamp/image size and function bytes. Both-sided MTD
flags apply to the native and supplemental paths. Rotation retains skin; checked
translation/rotation alternatives consume the same budget. C22 gives sliding
one prioritized turn after a valid budget-limited solve made no progress, then
restores the usual ordering so rotation cannot be permanently starved.

Sleeve twist uses a principal +/-180-degree representation with bounded
720-degree/second correction and singular-pose handling. This deforms fractional
forearm twist bones without redefining the tracked palm or equipment grip.

## Verification and evidence limits

- Full public-source suite passes: all 63 C++ programs, embedded calibration/body
  defaults, shader/hand assets, resolution/frame-pacing/menu guards, and store
  discovery. The knife program has 112,178 checks across refresh rates and very
  slow movement; the sliding rig program has 1,978 checks.
- Default Release and no-grip/shared-body Release builds pass the strengthened
  44-marker development boundary audit. Expected equipment resources remain.
- Standalone native PhysX test passes against the supported installed library:
  short face contact, original distance clipping, front/back equivalence,
  nested scope, unchanged geometry and unchanged unscoped native behavior.
- Installed C22 production solver: 54 gun and 54 hand rub/rotate/withdrawal paths
  return exactly to clear targets. Independent overlap checks across 54 gun
  paths report no penetration. All remain within 32 queries.
- C22 actual controller lower-crate cycles record 2,401 coherent gun/free-hand
  frames; 904 left-hand and 1,128 gun contact frames, followed by clear release.
  Another 1,717 held-knife frames exercise its shared rig and free hand; both
  release. Both-eye images were inspected. The exact lower-face native control
  hits at 0.396273285 m.
- Slow rear-contact tip-first and transverse mid-blade runs at commanded
  0.05 m/s record median visible tip speed about 0.05020 m/s and lethal native
  damage. The guard remains facing away until the final living sample. These
  are native contact/rear-kill proofs, not internal awareness-state decoding.
- The C22 event control records 17,484 physical knife queries with zero flyby
  events, versus nine ordinary gun queries producing nine flyby events. Other
  native events continue. Actual impact sound is not globally suppressed.
- C20/C22 clean simulator timing captures precede diagnostic injection. The
  first matched runs both average about 5.07 ms GPU. Pooled frame-ready p95/p99
  are 11.10/11.81 ms versus 10.63/11.36 ms. No regression was observed there;
  run variation prevents a speedup claim. No C24/C25 cross-headset/GPU performance
  claim is inferred from these older captures.
- Dustin's C24 natural headset acceptance is the final gameplay acceptance.
  C25 has no additional live acceptance run, by the explicit handoff agreement.

Excluded evidence includes player-drifting or unheld-knife fixtures, a teleport
inside a box behind a guard, a blade pass above a crouching guard, and native
leaf probes with an incorrect 13-argument ABI. The actual leaf has 14 arguments.
Bad diagnostic processes were closed; those probes did not ship. A private
always-slide-first attempt failed three gun paths and was rejected. No private
AI/damage protection or injected trace module is part of the release DLL.

## Performance, defaults and payload

Frequently called contact paths retain fixed-capacity storage and bounded
queries. There are no new global object scans, per-frame heap allocations,
input enumeration, render targets, cameras, GPU readbacks or formatted trace
writes in these additions. Poses and existing render/physics resources are
shared. The native scoped hook also sees other native calls, but forwards them
unchanged outside its scope; clean timing controls include that branch cost.

Accepted hand, body-equipment, shoulder, grab-size and weapon defaults were
already embedded by the October 21 closeout and are verified against fixtures.
The new gesture, blade geometry, filters, collision policy and limits are compiled
in. Temporary calibration chords are disabled in Release. Personal menu settings
remain personal settings; no user fit or saves are reset during closeout.

`weapon_collision_shapes.bin` is immutable game-derived runtime geometry, not a
temporary calibration. It remains a required packaged asset alongside meshes,
textures and rigs listed in `Packaging/visual-equipment-runtime-files.txt`.
Its schema-3 catalogue has 137 assets, is 85,448 bytes, and has SHA256
`E1FA0BD9D3F67D1415ACF9865A4847FF9ECE9C748DF6FA342E66EFFE0A6D43B2`.
The generator is `Tools/prepare_weapon_collision_geometry.py`. Required
game-derived assets remain outside the public source tree; no private captures
or binaries are committed as a shortcut to reproducible packaging.

The release audit now also rejects the old `vm_vs_*.txt` shader dump and temporary
present-step trace strings. Old shader dumps, logs and the installed development
PDB are archived outside the game directory. Large historic private evidence is
moved on the same volume to `H:/Games/Metro2033ReduxVR-PrivateEvidence-20261024`;
it is preserved, not copied into a release package. Standard bounded compatibility
reporting remains available for runtime support; developer frame-step tracing
is compiled only for explicit harness builds. No diagnostics were injected or
game/runtime launched for this closeout. Preserve the user's existing SteamVR.

Dustin started his own Metro session while closeout documentation was being
finished. That session is preserved. The final comparison verifies all 156
required assets and 502 source inputs. Of 39 protected pre-closeout files,
35 remain identical; the changes are the intended DLL, archived PDB, Steam's
new LastPlayed value and a native `xbox_net_data` statistics update from the
user's session. Those later user statistics/metadata were not restored.

## Recovery and next work

With Metro closed, restore the C24 DLL from the closeout baseline if cleanup
regresses anything. Symbols are preserved separately for debugging. Retain the
current collision catalogue and other required runtime assets. Never restore an
old complete save/settings snapshot over later player progress. Cleanup and
installed/source/asset hashes are recorded under the ignored closeout folder.

Remaining coverage limits include AMD/other GPUs, other headsets/controllers,
all weapon/attachment/reload transitions, nondefault world scale and unusual
ragdoll/scene combinations. Native damage/stealth modifiers remain native. The
existing gamepad/left-handed/native scripted presentation exclusions remain;
this work does not claim new coverage for them. Next-Gen remains future work.

Testing ownership is permanent in Dustin's global AGENTS.md: reproduce/test
autonomously by default; Dustin tests only when he explicitly offers. Once he
offers, implement, run relevant automated checks, install with a backup and hand
over promptly. Do not request another reproduction of a known issue or continue
simulator acceptance after implementation when he has chosen to test. A status
question does not cancel authorized work. Preserve active testing sessions.

For future native work, derive private helper RVAs from the exact candidate PDB.
Old C20–C24 offsets are not interchangeable, even when gameplay code is unchanged.
Keep private probes/captures in ignored `Builds/` or the external evidence archive.
See the historical [investigation handoff](HANDOFF_WEAPON_COLLISION_TEST_2026-10-22.md)
for detailed trial receipts and the earlier [release handoff](HANDOFF_VR_INTERACTIONS_RELEASE_2026-10-21.md)
for integrated hand, equipment and default history.

# Articulated hands development — October 6

For the later user-confirmed prototype, analog grip update, improved closed-pose
candidate, current installed files and recovery, start
[Analog hands handoff](HANDOFF_ANALOG_HANDS_2026-10-06.md). It supersedes the
historical restored-baseline statement at the end of this earlier checkpoint.

The user authorized unattended work, including use of the computer and runtime
when necessary. Work continues on `codex/ik-hands-collision`. The October 5
release closeout remains the accepted gameplay baseline. New work is development
work, and is not a new headset acceptance result.

Before experiments, `Builds/ik-hands-collision-20261006/baseline/` preserves
35 files: the installed DLL/PDB, game/mod configuration, catalogue, saves and a
source archive at `7e02835`. Hashes and scope are in its receipt. The installed
DLL and production hand/input source hashes still match the accepted baseline
at the pure-math checkpoint below. Game-derived artifacts remain ignored.

## Bind convention and mesh identity

The numerical discriminator tested all 24 quaternion component orders, both
rotation directions and both hierarchy composition orders. Against the
historical capture and accepted normal-left pose, archive XYZW rotations
transposed for column vectors, parent-first composition, and
`animatedGlobal = skin * bindGlobal` reproduce invariant child translations.
Maximum error is `8.406567882074969e-7` native units. The next candidate is
`0.09695419690146219` units away. The accepted empty-right pose independently
agrees within `3.0623540209618225e-7`.

An initial prologue comparison selected `heavy_suit.mesh`, whose index count
matches the HUD asset but whose compact bone table differs. That selection
produced a 0.02016-unit finger-root discrepancy. The independent table evidence
shows `hud_hand_heavy.mesh` includes the forearm entry and places the hand at
base row 54; the alternative mesh puts it at row 51. The accepted prologue
palette must be paired with the correct HUD mapping. The wrong association is
retained as a negative control; no runtime transform was changed to compensate
for it. This is another reason never to identify a rig by index count alone.

## Pure finger interpolation checkpoint

`HandFingerPose.h` evaluates a measured, parent-first finger chain with local
rotation interpolation and measured local translations. It changes only the
selected finger rows. Palm, wrist, twist/watch rows, the other hand, and all
other constant-buffer data stay unchanged. Exact closed-pose preservation is
available for existing accepted pose routes. Open fingers inherit the palm
skin transform, retaining the authored bind hand geometry.

The component has bounded stack storage and no allocation, native object read,
device search, logging, graphics resource, or physics query. A frame cache
shares joint evaluation between eye/draw consumers; invalidation discards stale
results. Input, owner admission and renderer integration are separate work.

`prepare_native_hand_articulation.py` prepares private fixtures from audited
asset records and native palettes. Its independent numerical oracle uses a
polar decomposition and Rodrigues rotation exponential, rather than the
C++ quaternion conversion and SLERP implementation.

The native fixtures cover accepted normal-left, captured normal-right and
accepted prologue-left poses. Each exercises 27 uniform and independent-finger
inputs. Maximum C++ versus oracle errors were respectively `4.76837158e-7`,
`6.48200512e-7` and `3.57627869e-7`. Tests also cover malformed/cyclic/cross-finger
rigs, inconsistent inverse binds, scaled joints, nonfinite/out-of-range input,
short palettes, atomic failure, exact closed endpoints, non-finger byte identity
and reuse across eyes. The combined run passed 78,804 checks.

One short-palette test initially supplied 70 floats, which actually included the
full palm range ending at float 63. The test boundary was corrected to 63 floats
after inspecting the required range; the pose implementation was unchanged.

These are offline numerical results. They do not establish animation timing,
pose appearance, controller comfort, native equip ownership, world collision,
or GPU/headset acceptance. The public test runner includes the self-contained
policy/math controls; raw native fixtures remain private.

## Development renderer integration and live simulator results

`MetroArticulatedHands=true` opts a build into the prototype. Its default is
false. Missing or malformed private measured rig files retain existing poses.
The first integration admits normal left and empty normal right hands only.
Prologue, clothing right, late hand families and intentional pose overrides
retain their existing paths. It reuses controller state already polled by the
input update and the existing private GPU palette buffers. Rig initialization
is once per process; joint evaluation is cached once per frame per side. There
is no additional input enumeration, camera, texture, physics query or release
logging. Digital grip closes immediately; release opens over 120ms. Trigger
controls the index finger independently when grip is released.

Candidate 01 SHA256:
`8B60A94D95DCB1BE026A308ACE8D6EF8645C8BF81E1F6556BAE15231BDE8123C`.
Feature-off control SHA256:
`375A3D138F173DEFEE595CE8E009C791B954F836529D42F0C6D7D3F2D7B9B41C`.
Both are x64 Release development harness builds with automatic deployment
disabled. All 37 self-contained C++ suites and the normal Python/build guards
passed. The combined native pose/input/loader replay passed 78,816 checks.

The isolated null-HMD runtime loaded the exact private MetroSim driver. Global
OpenVR registry and SteamVR configuration hashes remained identical to their
backups. Feature-off and candidate sessions loaded the same backed-up Riga save.
Both eye baseline readbacks were preserved. Synthetic controller role assignment
and legacy button binding became ready asynchronously after activity; initial
connected/pose-valid status alone was insufficient. No release input workaround
was introduced. A private SDK inspector observed roles and leased input directly.

LIVE simulator images show the candidate normal left fingers open and closed at
the same controller fixture, with the palm/wrist/watch still attached. Right
open/grip and half-trigger readbacks also show the finger changes. Read-only
sampling of the exact candidate's symbols and decoded static rig-bank references
confirmed both files prepared successfully and both pose caches evaluated. An
8-second trace observed grip values of one, intermediate release values, and
return to zero. A separate trace observed right index curl 0.5 with all other
right curls zero, then neutral. These traces ran externally, not in the mod.

An initial grip capture was actually paused after a focus change. That image was
excluded from gameplay acceptance; Resume was observed and new comparisons were
captured with Metro focused. This repeats the known harness limitation: input
availability/focus/`safe=true` alone do not prove the engine is unpaused. Explicit
pause yields to the existing pose, and startup/menu native arms remain native.

Dead City was selected through the native chapter menu after the original saves
were backed up. A native gun body is present. At render frame 48,822 the body was
seen at 48,821 while the right articulation cache remained at 43,933, proving
the free-right evaluation yielded during that observed combat route. This does
not prove every weapon, reload, equipment interaction or authored scene.

The simulator's deliberately raised controller fixture improves hand visibility;
its screenshots are not a hand-size, placement or comfort calibration. Closed
left currently means the accepted prior grasp pose, and closed right uses the
captured gun grasp. Neither is claimed to be a newly authored anatomical fist.
The displayed open endpoint is the actual asset bind pose, not invented joint
angles. Headset acceptance and matched frame-time measurements are outstanding.

## Native seam investigation

`inspect_native_function_flow.py` follows decoded direct branches with explicit
byte/instruction budgets. It records calls and unresolved indirect edges without
executing anything. Six decoder controls passed. This complements the earlier
unwind-fragment inventory: the arm/disarm descriptors each have 260 reachable
bytes although their first unwind fragment ends much earlier. They reference
interned `arm`/`disarm` names through a script command registry, not a proven
direct callable equip function. Native input/equipment dispatch tracing continues.

Read-only LIVE inspection found the actual `PxGetPhysics` import returns a RIP
relative singleton. Resolving that data operand externally identified the loaded
physics object and its vtable. Native scene creation at +6C100 independently
uses slots +B8 for count and +B0 for creation. The loaded count/list consumers
agree with the 3.3 API shape. The snapshot contains **three** coherent scene
pointers, so choosing the first scene would be an unsupported guess. No native
physics function or scene query was called by this investigation.

Reference contracts: NVIDIA's [3.3 physics API](https://nvidiagameworks.github.io/PhysX/3.3/PhysXAPI/files/PxPhysics_8h_source.html),
[scene API](https://nvidiagameworks.github.io/PhysX/3.3/PhysXAPI/files/PxScene_8h_source.html)
and [scene-query guide](https://nvidiagameworks.github.io/PhysX/3.3/PhysXGuide/Manual/SceneQueries.html).
These 3.3.4 references explain query/filter responsibilities; they do not prove
the installed 3.3.1 scene ABI. World-scene identity, thread/locking contract,
filter masks, hit layout and coordinate conversion still require native evidence.

## Later controller, arm and physics investigation

The finger input bridge now validates the existing compositor pose cache and
controller indices already resolved by the two existing state polls. It does
not add a tracking query. Controller replacement and recentering discard the
release blend; invalid tracking/input revokes articulation. The right fingers
select the same physical controller as the existing weapon-hand pose function.
The current release intentionally retires Left-Handed Mode: `VRMenu::Initialize`
clears the saved setting. A saved-value experiment confirmed that migration;
it is **not** a left-handed runtime acceptance test. No migration was changed.

The updated input/native replay passes 78,822 checks. All 38 C++ suites and the
normal Python/build guards pass. `HandArmIK.h` is a pure geometry foundation,
not included in runtime rendering. It solves elbow/wrist positions from supplied
shoulder position, measured lengths and bend references, reports unreachable
targets, preserves lengths, and rejects unresolved singularities. Its 14,032
checks include 2,000 independently forward-constructed 3D chains. It does not
estimate shoulder placement, rotate skin palettes or distribute sleeve twist.

Weighted bone inventory confirms normal `basic_suit` sleeves contain both left
and right upper-arm/forearm twist bones even though direct upper-arm/forearm
bones do not carry weights in that part. Cinematic, prologue HUD and later suits
have different direct/twist coverage. A missing direct-bone weight is not proof
of missing sleeves. Shoulder anchoring, full bone ownership, twist behavior,
reach comfort and transitions remain required before live IK integration.

`observe_native_hand_contract.py` is a bounded external read-only observer for
the exact executable and PhysX hashes. It validates native producer/consumer
signatures and rechecks pointer/list/equipment coherence. The player movement
path selects `player+4F8 -> wrapper+8 -> controller`; the capsule wrapper is
`controller+C8`. Its constructor stores the supplied scene at `+F8`, and its
body creation consumes that same field. Live Dead City and Riga snapshots show
that scene among the three physics scenes. The wrapper's `+E0` object is a
**PxShape**, not a PhysX character controller; the engine controller has its own
interface. No native getter, scene query or equip function was invoked by the
observer.

Static inspection of the loaded scene vtable exposes query-shaped bodies at
slots 86–88 and read/write locking bodies at 97–100. Slot 87 includes sweep
validation strings; slot 98 explicitly identifies `PxScene::unlockRead`.
These are useful ABI leads, not permission to call through an assumed header.
Native caller layouts, filters, callback/hit storage, safe scheduling, and
world-to-hand coordinate conversion still require proof. Collision and world
depth rendering remain disabled.

The equipment action dispatcher was also decoded through its explicit selector
and target tables. That closes the earlier unresolved switch edge, but does not
identify a safe gun draw/holster transaction. Interned `arm`/`disarm` descriptors
still must not be called as guessed equip functions.

## Normal build and timing evidence

Candidate 02 without the test harness has SHA256
`44168D1F34E6FD0C0422A3AA3E359034DD649F1081C22BD09F8704C248366683`.
Its matched normal feature-off build has SHA256
`20D3B88DFF2E4CF70AF8840EDE02C7C9FBC7C06B64EDAFB8869352064A8223B1`.
Neither contains the harness identity; the measured rig paths occur only in
the candidate. Live Riga readbacks show left open/grip and right half-trigger
movement. The two prepared banks have the expected 15 joints and palm rows
51/105. External cache counts advance once per game frame per side.

For each exact build, two 20-second idle Riga windows were recorded externally
through `GetFrameTimings`, retaining 1,197 consecutive compositor records per
window with no frame-index gaps and stable game focus. The first latest-frame
sampling experiment skipped history and is excluded. No input, frame submission
or eye readback ran during accepted timing windows. Original save/configuration,
null HMD, controller fixtures, eye resolution and runtime profile were reused.

| Build/window | Scene GPU median/p95, ms | Client interval median/p95, ms |
| --- | --- | --- |
| Feature off 1 | 8.292 / 9.637 | 8.747 / 9.901 |
| Feature off 2 | 8.481 / 9.735 | 8.692 / 9.774 |
| Candidate 02 1 | 8.337 / 9.761 | 8.795 / 10.035 |
| Candidate 02 2 | 8.224 / 9.648 | 8.741 / 9.881 |

This limited null-HMD comparison shows no clear GPU regression. It does not
prove headset pacing, latency, allocation pressure, AMD behavior, moving/held
grasp cost or every gameplay route. Historical dropped/mis-presented records have
counts whose sum equals the sample count in both builds. Individual values are
0, 2, 3 and 4, not one in every record. The earlier aggregate does not count
distinct headset drops; these null-driver counters are preserved without a
real-headset performance interpretation. NPC animation and OS scheduling
are not deterministic across the sessions.

A separate allocation-free math microbenchmark, including palette copies and
both-eye application, measured median 1.14–2.66 microseconds per side/frame
across open, closed, partial-index and varying curl cases on this computer.
That benchmark excludes the runtime bridge, renderer and GPU, and is not an
FPS claim. Raw evidence, binary payloads, captures and disassembly stay private
under `Builds/ik-hands-collision-20261006`.

## Charger availability diagnosis

The first Candidate 03 charger draw request timed out. The original installed
DLL/PDB, settings and saves were restored before investigating. No hand
transform, native eligibility gate or equipment dispatch code was changed in
response to the timeout.

A feature-off harness control in the same Riga save showed dispatcher context
`+128 == 0` and acceptance by the slot predicate at `506FE0`. Its equipment
virtual `+228` resolves to `4FD470`, which checks the cached type-12 charger,
its validity virtual, and its availability virtual. The latter resolves through
`1CED60` to `1CE848`: its measured comparison was approximately `0.85 > 1.0`,
which is false. The charger has an owner and its validity count method returns
one; a missing inventory object was not the reason.

One existing left-temple grip tap turned on the native flashlight. The charge
field then decreased naturally from 1.0 through 0.9519, 0.8965 and 0.8441. Once
the unchanged availability predicate became true, the feature-off harness
reported successful native draw and putaway; an eye capture showed the charger.
This resolves the refusal with native evidence. The full-charge timeout is
excluded from equipment-pose acceptance. These observations are external bounded
reads and existing inputs, with no direct native query/call or memory write.

Candidate 03 adds an articulation-only guard using the existing exact charger
body heartbeat, preserving calibrated equipment finger poses after grip release.
The harness build SHA256 is
`D4BFFB35F04F56976B7B3E433B3766F1870750B7DB8281042A7ABDF0F5DA9AF7`;
the normal build is
`259CC5A24A65E7F2524F05E73908B8ED2CD03CBD9A9CE80EF017CCC9D59D1A88`.
With the original Riga save restored, the harness candidate used the same native
flashlight drain route and successfully drew/put away the charger. Free-hand
grip/trigger captures preceded that transition. While retained, both banks stayed
at cache frame 29,971 / evaluation count 20,314 even as the game frame advanced,
with both controller inputs/tracking valid and `chargerActive == true`. Captures
show the equipment grasp with open inputs and a changed native index pose during
a bounded trigger press; there is no physical pump-grab/comfort acceptance claim.
After putaway, the heartbeat expired and both caches resumed once per game frame.
No new equipment query or native write was added to the render path.

## Candidate 03 normal trial

The final normal candidate was installed through the private hash-checked trial
helper. Its harness marker was archived first. The normal binary contains no
harness identity. Actual Riga captures show a left grip and right half-trigger;
the first left capture still showed the load fade and is excluded. External
readbacks before/after timing show both prepared banks valid, palm rows 51/105,
valid cached tracking/input, and one evaluation per game frame per side.

Two more 20-second idle windows have 1,200 and 1,197 consecutive compositor
records, no frame-index gaps and stable focus. They reuse the original save,
configuration and private runtime/controller fixtures. No input, submission or
eye readback ran during those windows.

| Build/window | Scene GPU median/p95, ms | Client interval median/p95, ms |
| --- | --- | --- |
| Candidate 03 normal 1 | 8.341 / 9.773 | 8.769 / 10.030 |
| Candidate 03 normal 2 | 8.340 / 9.704 | 8.744 / 9.881 |

The result remains close to the feature-off measurements above. The same limited
scope applies: no headset pacing/comfort, AMD or broad gameplay acceptance.
Per-record dropped/mis-presented values for the control and Candidate 03 are
0, 2, 3 and 4. They are not interpreted as real headset failures.

## Restored baseline and next headset check

The hash-checked private trial helper completed its On/Off cycle around the
normal runtime trial. With Metro closed, the original DLL/PDB, configuration and
all 27 save files were restored. The final receipt verifies 36 files, including
the untouched game asset archive, install metadata, normal OpenVR path registry
and SteamVR settings. The development hand directory was archived and the harness
marker/request/status are absent. The private SteamVR session was then closed.
Candidate 03 and its measured rig files remain private under `Builds`; nothing
was pushed, merged into `main` or left installed as a release.

The next useful human check is the normal finger prototype in Riga, using the
existing headset, hand size and calibrated controller offsets. Check open/grip
shape, separate trigger response, palm/watch stability, release feel and both
eyes. The measured closed endpoint is an existing grasp, not a newly authored
fist; the open endpoint is bind pose. The 120 ms release timing and endpoint
comfort need headset feedback. A simulator cannot establish physical hand fit,
proprioception, shoulder placement or comfort during reach.

Full IK arm rendering, deliberate gun draw/holster, scene collision and world
depth integration remain unfinished. The arm solver is geometry only; live
shoulder anchoring, sleeve/twist ownership and transitions still need evidence.
Collision still requires native query/filter/hit/thread contracts and measured
world-to-hand conversion. The foreground depth treatment stays at the accepted
baseline until that path is proven. The opt-in finger prototype remains disabled
by default and is not a public release candidate.

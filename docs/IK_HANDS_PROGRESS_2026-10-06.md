# Articulated hands development — October 6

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

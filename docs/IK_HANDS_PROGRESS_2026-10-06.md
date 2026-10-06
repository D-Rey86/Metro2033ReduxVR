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

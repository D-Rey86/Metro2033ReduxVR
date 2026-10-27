# Manual reload implementation — October 27, 2026

Branch `codex/manual-reloading`; baseline C25 and research commit `ea8ad32`.
Dustin explicitly corrected the premature research closeout: continue through
implementation and autonomous verification until a concrete user-only step.
The investigation milestone is not a stopping point or a request for approval.

## Current work

- `ManualReload.h` now implements the bounded interaction/acknowledgement state,
  one carried unit, transient reservations, owner invalidation and empty-load
  deferral until cycling. `test_manual_reload.cpp` passed the initial domain
  checks. This component is not wired into the runtime or installed yet.
- C25 is still installed. A separate Defense clone and private touch-component
  runtime are under ignored `Builds/manual-reload-prototype-20261027`.
- Native controller metadata is valid in that fixture. Active C25 readback
  confirmed all eight named samples, the precise weapon affine and populated
  gun collision binding. Idle synthetic roles can still expire; fixture
  qualification must stay distinct from a mod regression.

## Render contracts now measured

`c25-draw-contract-01.jsonl` and `c25-draw-motion-contract-02.jsonl` join actual
native b8 CPU uploads, shaders, instance parents and the qualified Kalash model.
No GPU readback was added. All tested nonzero compact palette matrices match
their native `skin+48` matrices exactly, including spring bones 47/48 and the
cartridge parts. The rifle draw uses local bone IDs `[0,1,47,48,50,51]`;
the two cartridge draws map local slots to global bones 2–46. The 30-round
magazine displays bones 2–31; firing removes them from the lower end.

The actual instance is a row-major 3x4 plus a native material/decode row,
**not** a column-major world matrix. Preserve its last four floats. HUD world
matrices remain column-major. The actual spring/cartridge delta must be shared
with the separate 2,184-index rigid magazine draw in the final C25 gun chart.

The partial native reload path has 880 render-frame samples. It includes
authored hand movement and large rotations; do not substitute the complete
flat animation for a physical latch path or infer a hinge from its whole arc.

## Visual count is separate from authoritative ammo

`c25-loaded-levels-03.jsonl` changed native magazine counts 30 → 0 → 7 → 30
with conserved totals and returned to `(30,1,14)`. The cartridge display stayed
at 30. This is explained by the native class wrapper: on unload it supplies the
preview count to visual slot `0x10D0`, preparing the replacement magazine; a
fill does not automatically update every visual channel.

Actual Kalash virtual methods:

- `0x10D0 -> 0x2E7300 -> 0x2C4060` drives the native cartridge/follower animation
  channel using the native capacity and requested visual count.
- `0x10D8 -> 0x2E72D0 -> 0x2C4220` updates configured cartridge bone visibility.

Both retain native authored-state gates. A private owned-HUD-phase probe
(`c25-visual-levels-04.jsonl`) called them with 0, 7 and 30. The actual GPU-input
cartridge palettes showed respectively zero, seven (bones 25–31), and thirty
(bones 2–31) visible cartridges. Authoritative ammo stayed `(30,1,14)` at every
boundary. The final native visual count was restored to 30. This supplies a
native visual-count seam without guessing spring interpolation or ammo fields.

## Remaining implementation work — continue autonomously

1. Finish robust named-pose simulator activity. The first small continuous-position
   helper was refused by its role guard after idle; it sent no gameplay input.
   A zero-velocity baseline scene probe then assigned the roles during larger
   actual commanded motion (334/339 frames); a background control retained them
   (607/607). Velocity was therefore not required. The uninstalled opt-in velocity
   trial was rejected and its source changes fully reverted. Retain the existing
   driver; use the qualified larger warm-up motion and verify roles before input.
2. **Completed in MR01 below:** wire the native queue/acknowledgement adapter into the existing owned HUD
   callback, with native function/signature/class/eligibility guards and opt-in
   settings. Do not issue ammo transactions from a render/input callback.
3. **Render seam verified in MR03 below; physical input remains pending:** add exact draw ownership and a shared magazine/subtree render delta. Reuse
   C25 palette resources, CPU shadows and first-eye chart; no extra camera or
   readback. Apply the native visual-count methods at action boundaries.
4. Add guided removal/insertion, body supply, cycling and hand ownership.
   Keep the current free-hand and two-hand support calibration unchanged.
5. Detached magazine geometry must leave the gun's collision envelope and join
   the existing hand/held-item query budget. Scope this to the qualified Kalash
   transaction; preserve knife, pumps and unsupported/native gun paths.
6. Verify native accounting, visual/pose lifetime, interruption behavior and
   matched regressions/performance. Seal and reversibly install a candidate
   with its requested feature enabled. Headset handling is a later user-only
   acceptance step; static or simulator checks cannot replace it.

## MR01 compiled native adapter — live verification

The opt-in adapter now consumes a fixed-capacity command mailbox on return from
the existing owned gun HUD update. It validates the complete active identity,
native restrictions, exact class/signatures, selected stock/type and capacity.
It acknowledges actual before/after ammo, rather than the native transfer return
value. Empty automatic requests are gated only inside the owned automatic call;
ordinary input and explicit native reload retain a handoff path. The native
visual-count methods remain separate from accounting. No physical input or
magazine rendering is connected yet.

Private MR01 DLL SHA256:
`984c46d4270ef619a6f7c7913082461bdc8c9724b2222df6cbdaab27c5d4bf22`.
The exact Legacy executable, a cloned Defense profile and the private touch
simulator were used. `mr01-seal.json`, `mr01-installed.json`, and
`pre-mr01-install` retain provenance and reversible C25/config backups under
ignored `Builds/manual-reload-prototype-20261027`. The public launcher still pins
C25; MR01 uses its own hash-pinned launcher. This is a protocol trial, not a
physical feature handoff.

Live receipts in that directory establish:

- `mr01-tactical-01.jsonl`: `(29,1,17)` → `(0,1,46)` → `(29,1,17)`;
  exactly two native commands, verified acknowledgements, duplicate extraction
  and insertion commands refused.
- `mr01-empty-cycle-02.jsonl`: the remaining chamber fired once through ordinary
  controller input. Native automatic requests were suppressed; the held state
  survived the firing transition. Insertion left `(0,0,46)` with no command
  until cycling, then native fill produced `(28,1,17)`. Repeated cycle refused.
- `mr01-fresh-supply-03.jsonl`: stow left reserve at 45, fresh pickup reserved 30
  without changing it, and insertion produced `(30,1,15)`. Duplicate stow and
  fresh pickup refused. No synthetic credit or ammunition field writes.
- `mr01-native-fallback-after-04.jsonl`: after releasing manual ownership, an
  ordinary button reload took `(0,0,45)` to `(29,1,15)` without any additional
  manual command. No manual handoff blocked native reload.
- `mr01-native-empty-bolt-04.jsonl`: 960 read-only owned HUD-return skin samples,
  zero errors, native states 0/49. Relative to root bone 0, bolt bone 51 travelled
  0.074679645 native units along negative local Z; lateral drift was below
  0.000009 and rotation-matrix deviation below 0.000422. This is measured native
  cycling travel, not yet a physical-hand or final draw test.

The larger simulator warm-up passed its expected controller-role guard on each
of these schedules; all schedules ended with neutral input. All **64 C++ tests**
passed (`native-adapter-cpp-tests.out`), including the new transaction tests and
existing hand, equipment, collision, pump and compatibility checks. These checks
do not establish physical feel or visual correctness.

No physical feature candidate has been installed. Failed controls, source
snapshots and C25/config backups remain in the ignored evidence directory.

## MR03 magazine rendering — actual upload/draw verification

The renderer joins the exact active native owner to the existing collision
catalogue's cached root/attachment bindings. It validates the native 52/1-bone
model pair, exact shader/count families, current compact skin matrices and the
actual rigid instance's native parent. Cached attachment entries are examined
only after the owner/catalogue identity changes. It adds no hierarchy walk,
camera, physics query, rendering resource or GPU readback. The existing hand
palette CB, native CPU palette shadows and private instance VB are reused.

`ManualReloadVisual.h` computes one magazine delta for the rigid shell, body
spring bones 47/48 and cartridge bones 2–46. Fixed receiver bones and native
instance row four retain their bytes. Zero native cartridge matrices stay zero.
One completed frame target is shared by both eye draws. Ready mode retains the
native CB; it does not upload a replacement palette.

MR02 initially used `G->vrCurrentEye` to label draw readiness. The actual C25
viewmodel branch calls eye 0 and eye 1 explicitly while the global stays in the
shared first-eye chart. All four draw joins qualified, but the new readiness
guard stayed closed. No hand movement or ammo action was requested in MR02.
The task-owned game was closed and C25 plus its settings were restored before
the next candidate. `mr02-qualification-stop-restore.json`, the full source
snapshot and sealed MR02 output preserve this rejected control. The correction
passes the existing draw call's eye argument to the new guard; it does not
change the global eye or the accepted placement/projection path.

MR03 DLL SHA256:
`3f23f568227488c9c6071bfce803137b6970e28efcfebce763105c7a76602b7e`.
Its PDB and source seals, exact symbol/type-offset receipts, cloned Defense
profile and reversible C25/config backup are retained alongside MR01. The public
launcher still pins C25. This is an isolated render/transaction trial, with no
physical grab input, pouch, guided mechanism or detached-item collision yet.

`mr03-game-initial-01.jsonl` qualified all four parts in both eyes with unchanged
`(29,1,17)` ammo. The first private hand-acquisition RPC was refused. Read-only
cache measurements explain the refusal: all 200 hand samples had valid palm
references and matching device/epoch/generation, but 156 external RPCs ran before
that frame's equipment input update; the strict getter correctly refused them.
The other 44 succeeded. No controller offset or accepted hand calibration was
changed to compensate. A subsequent bounded private harness only proceeds when
the existing getter accepts a completed frame, and aborts its transaction on an
unaccepted request.

`mr03-cold-render-actions-04.jsonl` acquired the hand on its first request, then
removed/reinserted a magazine using the MR01 native adapter. The private helper
moved the left controller independently while keeping the right controller
stationary after warm-up. Actual hand-following displacement reached 0.02593
native units. All gameplay buttons/triggers stayed neutral, and the helper
ended neutral. The final native ammo was again exactly `(29,1,17)`.

`mr03-actual-draw-trial-04.jsonl` observes the real D3D context's CPU uploads,
buffer bindings and draw calls, with exact candidate/PDB qualification. Its
audit records 83 draws, zero capture errors, 37 actual modified palette uploads
and 14 actual rigid uploads/material-row checks across both eyes. The shared
palette delta agrees within `1.2e-7`; 40 fixed-receiver checks and 432 hidden
cartridge checks passed. Twelve post-completion native palette bindings prove
restoration. The earlier no-hand control also verified a degenerate hidden
rigid shell plus hidden magazine subtrees in both eyes while retaining material
row four. These are actual shader-input/draw checks, not headset acceptance or
uninstrumented performance measurements. All **65 C++ tests** passed.

## Receiver-relative native motion and the physical guide

`mr03-receiver-relative-mag-path-05.jsonl` adds 1,080 read-only render-phase
samples that include root bone 0. Factoring out the receiver root, rather than
only the HUD parent, separates authored whole-gun movement from the magazine.
An ordinary tactical reload used native state **9**, took `(28,1,17)` through
`(0,1,45)` to `(30,1,15)`, and conserved total ammunition.

The measured seated receiver-from-magazine translation is approximately
`(0, -0.01599, -0.05934)`. Even after removing receiver motion, the native clip
does not provide a mechanical latch hinge: its first appreciable movement jumps
to about 29.5 degrees, then 69.9 degrees on the next sampled frame and continues
as a carried magazine. A fixed-pivot fit before the ammo unload has 0.265 native
units RMS error. Do not use this authored hand carry as a physical rock-in path.

The actual magazine/receiver mesh overlay is retained privately as
`receiver-seated-magazine-side-geometry.png`. The next interaction profile must
derive its docking/contact geometry from these assets and the measured live
seat, while identifying capture tolerances and ergonomic assistance as new UX
design. The charging-handle stroke remains the independently measured
0.074679645 native units. Physical guidance, hand ownership, body supply,
collision ownership, interruption and matched runtime/performance acceptance
still require implementation and autonomous verification before a feature
candidate can be handed over.

## MR04 early port coordinates

MR04 copies C25's already calculated first-eye gun affine and records the raw
left-hand eye-chart instance before collision. It reconstructs the early
magazine port from the qualified native HUD transforms and existing cached
view/correction. It does not move either hand, alter input, or issue another
controller calculation or collision query.

Private DLL SHA256:
`6372c1053052148c74f77fbd461273ddbc5ae9f0609e5454ae337105f80085b3`.
`mr04-early-port-01.jsonl` contains 1,000 cold cached snapshots. Of these, 998
include a completed matching hand/gun frame. Early port versus actual later
draw differs by at most `7.66e-6` native units; reconstructed versus actual
native gun parent differs by at most `7.63e-6`. Rotation agrees within float
roundoff. This is consistent with the large-world float cancellation already
visible in the native HUD values. The coordinates are suitable for a shared
guide; this is not physical interaction acceptance.

Additional passive MR03 binding samples (`mr03-native-binding-07.jsonl`) cover
the Defense checkpoint's Armory hand family: 900 complete records, zero errors.
The actual native hand and gun instance parents are byte-identical. The
attachment's joint basis includes a separate approximately 90-degree bind
correction; do not replace the live attachment relationship with joint 49's
first matrix or an assumed axis rotation. The earlier probe 06 recorded no
rows because its normal-hand-only filter did not include this clothing family.

The task-owned MR03 process ignored a normal close request and was closed
before MR04 installation. Windows briefly retained its DLL mapping, so the
first copy was refused; the launcher's candidate hash guard rejected that
attempt. After the mapping released, the exact sealed MR04 hash was installed
and independently verified before its successful isolated launch. Both prior
DLL/settings and the failed attempt's evidence are preserved.

## MR05 guided extraction projection

`ManualReloadGuide.h` contains the measured magazine side silhouette, a grasp
preserving rock guide about the front lip, and the independently measured
bolt pull/return stroke. The 77 mesh cross sections reduce to 21 exactly linear
sections. Contact excludes the feed lips and floor plate. The front-lip datum
is `(0,-0.0084228515625,0.044677734375)` in magazine model space. The 17-degree
clearance arc, 2.5 mm feed-lip clearance margin, orientation weighting and escape
tolerances are explicit new interaction design; they are not native latch data.

MR05 DLL SHA256:
`6916f67143b709baffd91026b2b002fc2227b1400c44d240347cc602a5a0a2c5`.
The private harness acquires the actual palm reference at the magazine, projects
the hand and watch together, then lets C25's existing world hand solve run.
The magazine follows the final submitted hand. A separate optional raw tracking
parent preserves physical controller motion; existing callers retain their
previous path. Gameplay input acquisition and automatic phase progression are
still disabled in this trial.

All **66 C++ tests** passed. Bounded simulator sweeps move to the magazine and
through the entire extraction arc and back using ordinary private driver pose
leases. They end with neutral input, clear both trial owners and preserve
`(29,1,17)` ammunition. `mr05-guide-draw-audit-04.json` records 134 modified
magazine draws (67 per eye), 34 exact rigid transforms/material-row checks,
unchanged fixed/hidden bones, and palette agreement within float roundoff.
It also records 100 actual left-hand uploads and 72 guided left-hand draws
across both stereo calls. The visible magazine agrees with the guide within
float roundoff; physical tracking retains the exact same chart mapping during
assistance. These observations verify real shader inputs, not headset comfort.

Observer revisions 02/03 also labeled unrelated draws that reused the same
private VB address after a GPU dispatch; their hand-draw labels are invalid.
Revision 04 qualifies the native Armory left-hand subrange (7,332 indices) and
the current actual upload. The magazine upload/draw observations remain valid.
No candidate transform or calibration was changed to address this diagnostic
labeling error. Detached collision, supply, gameplay controls, interruption and
matched performance/regression checks remain before a feature handoff.

## MR06 collision ownership

Private DLL SHA256:
`16a1d57da180d57e66a6bb83bf11bf5861b5e159de27c1888cfe0c1e41127d1d`.
Detached phases exclude the exact magazine attachment and root bones 2–49
from gun bounds using a local visibility mask. Native visibility is unchanged.
The binding identity stays stable; only the collision rig's geometry key changes
with ownership, avoiding a profile invalidation/reacquisition loop.

The left-hand rig receives two capsules derived from boxes covering all 728
native shell triangles. Current spring/cartridge envelopes extend those boxes
only after visual count/owner changes; this retains blended-influence coverage.
Fully hidden moving parts use the shell alone. Existing hand physics, scene
read lock, solver and 32-query budget are reused. There is no separate item
solve. Knife character penetration now uses an explicit knife flag rather than
assuming that every three-part hand rig is a knife. Existing knife callers pass
their previous ownership state. The fast lease retains the timestamp of the
actual native HUD observation, rather than extending it when cached state is
republished.

All **67 C++ tests** passed, including synthetic qualified native HUD/attachment
reads that verify exclusion/restoration, fixed receiver/bolt bounds, stable
binding identity and byte-identical native visibility. The focused guide test
also passed after adding the fully hidden-parts case.

`mr06-collision-audit-03.json` qualifies actual native scene solves: 267 sampled
open-space solves, 266 contact-control solves, zero errors, 116 hand/magazine
solves, and 13 actual hand contact corrections. The gun's measured capsule
radius decreases from about 0.184 to 0.163 while detached and returns afterward.
Geometry keys match the exact cached binding plus the detached ownership bit;
all magazine proxies retain normal character blocking. Open-space maximum
cost was six queries; contact maximum was 12 against the existing limit of 32.
The controller sweeps cover right/left/down/forward motion with and without a
held magazine. They end neutral, clear transient ownership and retain exactly
`(29,1,17)` ammo. This is scene-query correctness evidence, not a frame-time or
headset-feel comparison.

The first passive observer tried to attach to a getter the compiler had inlined.
Its remaining solve hook recorded data, but its completion receipt failed.
That incomplete capture is preserved as `mr06-collision-01.jsonl`; the qualified
02/03 observers use the retained solve symbol and actual geometry keys. The
candidate was unchanged between these captures. Physical grip acquisition,
insertion, charging-handle control and body supply remain to be connected.

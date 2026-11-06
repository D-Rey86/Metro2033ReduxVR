# Manual reload implementation — October 27, 2026

Branch `codex/manual-reloading`; baseline C25 and research commit `ea8ad32`.
Dustin explicitly corrected the premature research closeout: continue through
implementation and autonomous verification until a concrete user-only step.
The investigation milestone is not a stopping point or a request for approval.

Current candidate: **MR09**, a Kalash-only physical-reload prototype. The final
build, measured transactions, limitations and installation are recorded under
[Final Kalash prototype](#final-kalash-prototype--mr09). Intermediate checkpoints
below remain as investigation history and do not describe the installed state.

## Initial implementation checkpoint (superseded below)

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

### Later instrumentation failure and controlled repeat

The original MR06 process (40428) subsequently terminated during probe teardown
at 18:51:14 UTC. Its full dump is preserved in the Metro crash-dump folder;
SHA256 `f3f73b3ff4f7533b6c67a8b29bbcc81e1219bbb0d797223f99fc2e0485ac7816`.
MR05 and its settings were restored immediately. The geometric observations
above do not establish stability of that original session.

The dump proves a Frida-agent fatal abort while committing interceptor removal:
`gum_interceptor_transaction_perform_updates` called `gum_memory_patch_code_pages`
for an unmapped generated-code page. The page address was not in the still-loaded
mod. The saved prologue belongs to a generated trampoline. Two independently
injected Frida agents were loaded, and earlier agents had unloaded. A cross-agent
trampoline lifetime conflict is the working explanation; the exact peer relation
is not proven. The relevant primary implementation is Frida Gum 17.24.3's
[interceptor transaction](https://github.com/frida/frida-gum/blob/17.24.3/gum/guminterceptor.c)
and [code-page patching](https://github.com/frida/frida-gum/blob/17.24.3/gum/gummemory.c).
No mod transform or Frida binary was changed to conceal this failure.

All subsequent probes share the isolated launcher's single agent. The restored
MR05 baseline passed ten cold-script cycles and ten actual scene-solve hook
load/stop/drain/dispose/unload cycles, with every callback completed. External
Windows module inspection confirmed exactly one agent; Frida's own module list
hides its agent and is unsuitable for this check.

The unchanged MR06 DLL then passed the controlled repeat in
`mr06-single-agent-audit-08.json`: 663 collision samples, zero capture errors,
96 hand/magazine solves, 14 actual contact corrections, normal character
blocking, and maximum 12 queries. Both the native ammo `(29,1,17)` and Ready
phase were restored, all probe scripts unloaded, and the game remained healthy
with one agent. This supersedes the original session's teardown evidence.

Earlier repeats are retained but are incomplete controlled-motion evidence:
Windows briefly denied response/pose file access, and one observer correctly
rejected overlap with a previous capture. Private file readers now retry bounded
sharing failures; the exercise rejects an early helper exit and checks its final
neutral receipt. No runtime guard was disabled. These are private diagnostic
harness changes, not features or costs in a release build.

## MR07–MR08 physical input and pouch

The opt-in Kalash profile now consumes the existing cached controller/body/hand
snapshots. Grip edges acquire the actual visible palm at the measured magazine
shell. Removal and insertion use the front-lip rock guide; a fresh magazine must
approach from below before insertion can capture. No minimum motion speed is
required. The hand and watch share assistance, followed by C25's world solve.
Completion uses the actual submitted hand/magazine, not just controller travel.

A released unit returns cosmetically to the body supply over 180 ms. Native
unload has already put its rounds into the selected reserve pool; release does
not refund again. This prototype uses Metro's pooled inventory and does not
create persistent dropped magazines. Empty seating waits for the measured full
bolt pull and return before requesting native fill. The bolt override affects
body bone 51; the receiver and other fixed bones remain native. Haptic cues are
connected. Independent native seat/removal audio and dedicated finger-pose
polish are not accepted features yet.

`ManualReloadHandling.h` is the pure interaction state machine;
`ManualReloadInput.inl` commits its copied transaction under the native ownership
lock. Existing pump, equipment, two-hand, knife and throwable routes receive the
same support-hand exclusion. Native HUD return remains the only transfer site.
No new camera, texture, renderer, standalone item physics, device enumeration or
per-frame formatted logging was introduced.

### Two measured failures and their separate fixes

MR07b issued one correct unload but lost ownership before docking. MR07c added
only a private cold abort receipt and reproduced the cause before extraction:
input frame 5883 saw render receipt 5881, while native data was only 16 ms old
and the hand sample was fresh. Only the render-completion age failed. Both
failed trials were closed and MR06/settings restored before the next candidate.

MR07d separates hard invalidation from presentation readiness. A missed draw
suspends acquisition/progress while retaining an owned unit, collision ownership
and native automatic-reload arbitration. Grip release still works. Tracking,
identity, menus and native actions still cancel. All 68 C++ test programs passed,
including missed-render acquisition/progress/release controls.

An independent rigid-draw probe then identified why some completion receipts
were missing. In 5,412 actual rigid-join samples, ten rejected samples differed
by exactly `0.000030517578125 m` in translation against the old `0.000030 m`
identity threshold. Rotations agree within float roundoff. This is native stored
world-position precision and chart cancellation; it is not an incorrect hand
calibration. MR06 was restored again before changing that gate.

MR08b propagates native world-position float spacings through the actual linear
world-to-native chart for translation identity qualification. Rotation checks
remain strict. No output transform, guide dimension or calibration changed.
The live repeat recorded **5,404 samples, zero rejected joins**, including 12
previously rejected precision cases (`mr08b-rigid-join-audit-01.json`). Small and
large coordinate tests also reject unrelated translations and rotations.

### Qualified gameplay and draw evidence

MR07d completed a tactical transaction, release/stow, the remaining chamber shot,
body pickup, insertion and empty bolt cycle using ordinary simulator poses and
buttons. MR08b repeated those paths after the precision/UI change. Probes do not
call the cold transaction-trial entry points for these tests.

- Tactical removal/fill: `(29,1,17) → (0,1,46) → (29,1,17)`, exactly two
  adapter commands.
- Release/stow: no second credit or transfer. Firing the remaining chamber round
  leaves `(0,0,46)` without ordinary automatic reload.
- Fresh body pickup reserves 30 without spending it. Empty seating leaves native
  ammunition unchanged until full visible bolt pull/return; fill yields
  `(29,1,16)`, exactly one round below the original total.
- Menu interruption cancels partial extraction without a command, and held grip
  cannot reacquire until released. Ordinary native reload takes over after
  removal and produces Metro's normal tactical `(30,1,16)` with total 47;
  the adapter command count increases only for its preceding unload.

`mr08b-gpu-cycle-05.jsonl.audit.json` qualifies 400 actual draws, 200 per eye:
70 rigid/material-row checks, 254 fixed-bone checks, 2,780 magazine-bone checks
and 26 moving-bolt checks (13 per eye). Maximum palette difference from the
native skin plus frozen delta is `1.1920928955078125e-7`. No capture/script errors
or failed checks occurred. Helpers finish neutral and scripts unload cleanly.
This proves shader inputs and native accounting, not headset comfort.

### Reload settings and diagnostic qualifications

The feature build adds a Reload page with opt-in/restart status and three pouch
position sliders, stored separately from the accepted equipment layout. During
that page, the existing native magazine supplies a placement preview; leaving
the page restores its gun presentation. No extra draw or rendering resource is
created. Ordinary controller input changed forward placement from 0.17 to 0.60
and restored exactly 0.17. The checkbox and restart label were visually checked.

`mr08b-pouch-gpu-audit-04.json` records a clean completed preview capture: 336
draws, evenly split between eyes, 84 exact rigid/material-row checks, 336 fixed
bone checks and 5,040 magazine-bone checks. Maximum palette difference is
`5.960464477539063e-8`.

Retain the earlier incomplete diagnostic captures without promoting them to
acceptance. One palette getter became fully inlined, so the old observer's
unconditional hook setup failed before installing cleanup RPCs. Another observer
mistook the published HUD pointer for the skin resource and produced caught
Frida read errors. Corrected capture 04 checks the actual resource (visual word
4), qualifies its 52-bone layout and treats the inlined hook as optional. The
real GPU binding/upload observations remain the acceptance route. Likewise,
unmodified draws may contain GPU-written private-VB data: their last CPU upload
is insufficient to claim a final shader-parent mismatch. The qualification note
beside the earlier MR07d audit explicitly withdraws that interpretation.

The records above describe the intermediate trials. The final build and its
qualification are recorded below; physical-headset acceptance remains open.

## Final Kalash prototype — MR09

MR09 is Release x64 with `MetroManualReload=true` and
`MetroTestHarness=false`. DLL SHA-256:
`c16df24e67027406066fac4a39152d5b285d69feb6069cc89386d21890155d48`.
Matching PDB SHA-256:
`78a54a10cdbf932717b8cacacba0c3545ed185a6d0f82e2c18c744c2c46b7c5d`.
The fresh output, dependency/source seals and evidence remain under ignored
`Builds/manual-reload-prototype-20261027`. No manual-reload test entry points
remain in this build's PDB. All 68 C++ test programs and the menu verification
passed; compilation reported zero errors and 21 existing warnings.

### Input ownership regression and measured correction

Review exposed two related faults in cancellation. An inactive handler first
created a grip-release gate despite never owning the hand. The first correction
still equated an ammo session's `Busy()` state with hand ownership. A gun with
its magazine removed, or an inserted magazine awaiting cycling, can have a free
hand while its ammo session remains busy. Private probes reproduced both faults;
MR06/settings were restored before each subsequent candidate.

Cancellation now retains a release gate solely if the handling state already
consumed the hand. Tests cover inactive/unsupported context, idle Empty and
NeedsCycle sessions, and cancellation of an actual grasp. MR09 live evidence
`mr09-idle-handoff-01.jsonl` reproduces an idle Empty session followed by both
grips: the blocked handler consumes no grip, issues no additional transfer and
preserves `(0,1,45)`. Ordinary reload then yields native `(30,1,15)`, conserving
the total of 46. This is an input-ownership regression check, not proof of every
body-item interaction or unsupported weapon.

### Tests of the actual final binary

A private PDB-derived observer reads cached native/handling fields under their
existing shared locks and passively counts adapter-origin transfers. It does
not call trial entry points or write game ammunition. Before using it on MR09,
100 gameplay samples on MR08d matched the cold native and handling getters,
including all hand/magazine matrices; volatile frame/revision and unavailable
diagnostic counters were explicitly excluded. Additional probes share the
launcher's single Frida agent. They are not part of the installed mod.

MR09 completed ordinary simulator input tests:

- `mr09-tactical-02.jsonl`: `(29,1,17) → (0,1,46) → (29,1,17)`, one unload and
  one fill.
- `mr09-interruptions-01.jsonl`: menu interruption cancels partial extraction
  without an ammo command; held grip requires release. Native reload after
  removal takes over and yields `(30,1,16)` without an adapter fill.
- `mr09-stow-01.jsonl`: releasing the removed unit returns it to the body once,
  without a second refund. The remaining chamber shot leaves `(0,0,46)`.
- `mr09-empty-cycle-01.jsonl`: a fresh 30-round unit leaves stock unchanged at
  pickup and seating. The full visible bolt pull/return causes the sole fill,
  yielding `(29,1,16)`.

Actual upload/binding/draw captures also qualify the final binary. Tactical
capture 02 has 560 draws, 280 per eye, 58 rigid/material-row checks, 232 fixed
bone checks and 3,480 magazine-bone checks. Empty capture 01 has another 560
draws, 68 rigid/material checks, 248 fixed bone checks, 2,776 magazine-bone
checks and 24 moving-bolt checks, 12 per eye. Maximum palette error is
`1.1920928955078125e-7`; both captures have zero failed checks and zero observer
errors. Their state is read through the final PDB layout, without cold exports
or GPU readback. Helpers end neutral and observers stop/unload.

`mr09-disabled-native-path.json` verifies a fresh MR09 launch with
`manual_reload=0`: the adapter stays uninstalled, the original automatic routine
keeps its measured native entry bytes, and ordinary fire/reload gives
`(29,1,17) → (28,1,17) → (30,1,15)`. The total drops only for the fired round.
The enabled setting is restored for the headset trial.

The first MR09 observer launch failed before attaching because its private
Python wrapper still loaded an unused intermediate symbol file. That dependency
was removed; capture 02 and the following tests are the qualified repeats.

### Performance scope and remaining acceptance

The new frequent paths copy bounded structs, reuse cached controller/body and
collision state, and freeze the render result for both eyes. The rigid join
reuses the frame's existing inverse; a pure test confirms identical output to
recomputing it. No new camera, render texture, independent item physics,
device enumeration, hierarchy scan, heap-backed collection or formatted
per-frame logging was added. Diagnostic receipts are compiled out of MR09.
The rendering change uses the existing D3D11 resources and has no new GPU-vendor
extension dependency. AMD and other headset hardware have not been tested.

`mr09-c25-frame-comparison.json` retains matched fixture measurements: same
fresh Defense save, executable, settings, private Null/touch driver and neutral
controller poses. Each pass warms the poses for 20 seconds, then records two
20-second intervals without additional Frida diagnostic scripts. C25 was
repeated in a later settled interval; ambient timing variation remains.
MR09's median GPU time is 6.759–6.768 ms versus 6.705–6.768 ms across the four
C25 intervals. GPU p99 is 7.525–7.632 ms versus 7.406–7.517 ms. Client-interval
p99 is 5.861–5.994 ms versus 5.621–6.131 ms; process CPU usage ranges overlap.
MR09 private bytes are unchanged in one interval and grow 0.5 MiB in the other;
the later C25 repeat is flat. These measurements show no clear idle regression
in this fixture. Private bytes are not an allocation counter. Synthetic Null
pacing/reprojection and these short samples cannot establish headset frame-time
behavior or exclude smaller costs.

Simulator draw and accounting acceptance cannot establish headset comfort,
pouch reach or grip feel. This remains a first Kalash prototype. Other weapons
retain normal reload behavior; separate reload audio and dedicated magazine
finger articulation are not accepted features. Physical feel should be checked
before broadening the weapon set or treating its guide tuning as final.

The final enabled launch also completed `mr09-final-carry-01.jsonl`. After
physical extraction, the observer was unloaded while the existing pose helper
kept the actual grasp and grip unchanged. A 20-second compositor measurement
collected 1,140 samples; reattaching the read-only observer confirmed Held/Carry
and `(0,1,46)` were retained. Release stowed once. Median GPU time was 6.747 ms,
GPU p99 7.418 ms and client-interval p99 6.091 ms. This is an active-carry smoke
measurement, not an exactly matched C25 comparison or a headset benchmark.

### Installed state and recovery

MR09 DLL/PDB are installed in `D:/Metro2033VR-Experiments/Legacy`, with
`manual_reload=1` and default pouch coordinates `(-0.16,-0.55,0.17)` metres.
The public `D:/Metro2033VR-Experiments/legacy-launcher.json` pins the final DLL.
Only that pin changed in the launcher; it retains the original Legacy profile.
Compared with the original C25 menu settings, only the manual-reload setting
and three new pouch values differ. Existing equipment placement remains intact.

Verified C25 recovery files are in
`D:/Metro2033VR-Experiments/Backups/Legacy-C25-before-manual-reload-MR09-2026-10-27`:
the sealed DLL/PDB, original pre-investigation menu settings, original launcher
pin and a receipt. With Metro closed, preserve MR09 before copying the recovery
DLL/PDB/settings into the Legacy game folder and its launcher JSON into the
parent experiments folder. Disabling Manual Reloading and restarting also
leaves the adapter uninstalled, as verified above.

Ignored `MR09-installed.json` records the installed hashes and setting changes;
`final-preservation.json` verifies all 32 original profile files, unchanged
executable/OpenVR/INI/config files, normal runtime settings and source-to-build
hashes. The test game, all controller helpers and the private SteamVR session
are closed. No new crash dump appeared during final qualification. No push,
publication or Next-Gen deployment occurred.

### Next user-only step

The implementation and autonomous accounting/draw/input checks for this first
Kalash interaction are complete. A physical headset comfort check now determines
whether the measured guide and body-pouch placement feel natural. A simulated
head/hand trajectory cannot supply that feedback; further tuning before it
would be speculative. Broader weapon families, final audio/finger polish and
release acceptance remain future scope.

When Dustin explicitly says he is available, use the existing Legacy shortcut
and a Kalash. Grip its magazine with the support hand and rock it out. Keeping
grip retains that unit; releasing it returns it to the pouch. Grip at the left
waist pouch to take a fresh unit, enter the front lip and rock it into the gun.
An empty chamber requires a full bolt pull and return. The Reload page has
separate pouch sliders and a placement preview; changing the feature checkbox
requires a restart. Check grasp comfort, docking resistance, bolt reach and
pouch reach. Preserve his active session after handoff and await feedback.

# Native held grenade fuse

Current installed rendering is c41-01. See the
[component and placement qualification](NATIVE_FUSE_COMPONENT_PLACEMENT_2026-10-11.md)
for the small flat spark-layer exclusion, preserved smoke group, retained tuft's
measured wick placement, final hashes and fresh rollback. The c40-03 results below
remain the verified native-adapter baseline.

## Scope and current qualification

Dustin observed Redux's regular grenade fuse after throwing and requested reuse
for all held grenade types. The game does contain `weapons\fitil` and
`weapons\fitil_smoke`. This replaces c39's rejected procedural artwork with
instances of those existing native particle definitions. No game particle files
are redistributed, and no grenade actor, inventory setter, damage timer or
cooking behavior is introduced.

Baseline `c40-native-held-fuse-03` was qualified in private gameplay and installed.
Its DLL SHA256 is `3894A908D202D9E6C3DC8E620CF66A76A39598C60E489FE9654B7843C459884E`;
PDB SHA256 is `04E26969DE48CDC758328388A355890FE4E15681292FDB52E520CA07F309668A`.
Branch: `codex/head-aimed-body-throwables`.

## Evidence and ownership

Validated Steam x64 executable SHA256:
`183EF65212E351C55A2832C3F3C8B04616B153697913D33B1E27683163F14E15`.
Private evidence is under
`H:/MetroVR-private-work/body-throwables-20261009/native-fuse-20261010`.
Large objects, extracted game assets, captures, process-local stock fixtures and
RE probes remain private on H:, outside Git.

Archive names were leads, then `particle-factory04.jsonl` proved the regular
grenade initializer calls the graphics manager factory for these exact two
names from +35B59C/+35B6A5 on the native game thread. The source descriptor owns
the shared names at +1248/+1250; the native grenade stores their wrappers at
+CF0/+D40. The mod obtains the definitions even when regular-grenade stock is
zero. It borrows names only for synchronous factory calls and owns its two
returned visual references.

Runtime and complete decoded native call flows establish this ABI:

| Operation | Native RVA / interface |
| --- | --- |
| Graphics manager | global +D01E10 |
| Particle factory | manager vtable +118, function +7DDE40 |
| Group wrapper / core | vtables +C0CCF0 / +C0CC60, core at wrapper +80 |
| Move | core +0, +834400; aligned row-major affine 3x4, velocity float3, scale float3 |
| Update | core +8, +834F40; native once-per-engine-frame guard |
| Start | core +10, +ECAB0; same native flags 1,1 |
| Stop | core +20, +834460; native stop flag 0 |
| Active | core +28, +834200 |
| Release | atomic owned count at wrapper +14; native +9540 on final decrement |
| Scene particle submission | manager vtable +48, +7DDC70; native identity chart |
| Scene collection | +802D80, called from +80118F |

Creating and updating a native group does not display it automatically.
+35C790/+381D0 demonstrate the grenade's object render descriptor attachment,
but the local player's descriptor is culled in first person. Those approaches
were rejected. The proven scene submission API is reused after native scene
collection. Only native primary scenes (context flag +208 bit 40) receive the
held groups. The native context, camera, stereo particle renderer, batching and
reference retention remain engine-owned. No additional camera, render target,
physics query or per-object render hook is used.

## Held placement and lifecycle

`UpdateThrowableBodyInput` passes the hand frame it already resolved to
`NativeThrowableFuse::Tick`. The same `HandFrame::ItemFromReference` and measured
`BodyThrowableHeldGeometry::ReferenceFromItem` used by held geometry provide the
native world transform. Distal fuse-tip vertices use the established native
mesh scale 3/8192. No guessed camera, palm offset, vendor-specific controller
transform or independent pose query is added.

Native creation, move, simulation, stop and owned release run on the existing
game input thread. Scene submission runs on Metro's render thread, with a shared
lock and native retained references. It skips a busy adapter rather than waiting
on the render thread. Pose work runs once per input frame only while prepared;
submission uses a fixed TLS cache once per main scene/frame. Release, returning,
menus, lost hand publication and ownership/scene changes revoke the cue.

The authored particle groups have finite visual cycles. c40-02 passed all short
throws but failed a 15.8-second armed hold: sparks finished first, then smoke.
It was immediately removed and all 44 protected paths restored to c39.
c40-03 applies the game's existing +363DE0 rule: start only if the owned group
is inactive. The same wrappers are reused; particle clocks are visual clocks,
not grenade gameplay timers. Creation/name/ABI failures stop the cue and do not
change equipment input. The old procedural draw and its shader initialization
are removed from `BodyThrowableRender.inl`.

## Validation record

c40-02 was built from 51 hashed source inputs. Regular, sticky and incendiary
grenades each passed pickup, fresh-trigger arming and native release with both
hands in Dead City. All 191 prepared samples had the native cue enabled, no
blocked adapter, and both owned references cleared afterwards. Arming preserved
stock; each release consumed one native unit. Right regular cancellation by
the existing pause chord cleared the cue without consuming stock. Knife stock
remained 3 and syringe stock remained 5. Both-eye captures showed native sparks
and smoke at the measured fuse tips. A private process-only fixture supplied two
sticky units for the empty checkpoint; it is never included in production.

c40-03 passed a 16.985-second armed hold with stock unchanged at [3,2,0,4].
The same two owned wrapper pointers persisted across native cycle restarts.
Both groups remained active in 332 settled armed samples; one sample caught
the arming publication before creation. The cue was visible after twelve
seconds and followed a moved controller with a measured 45-degree yaw in both
eye captures. The existing pause chord cancelled it; both references cleared
and stock remained unchanged.

The final candidate also passed real native releases of regular, sticky and
incendiary grenades with both hands. Records are
`c40-03-release-regression01.jsonl`, `c40-03-all-release02.jsonl`, and
`c40-03-right-sticky02.jsonl`. Each actual release consumed one native unit;
knife/syringe stock remained 3/5, and the owned fuse references returned to zero.
Use the recorded item enum, not a capture filename: the first automated right
sticky target selected a nearby regular grenade while regular stock remained.
It is qualified as regular, not sticky. A separate actual right sticky release
then passed after regular stock reached zero. Pickup/arbitration code was not
changed to accommodate the automated pose.

After all owned private processes exited, all 44 pre-session paths were restored
and their hashes/existence verified. Only the qualified DLL/PDB were then
installed, with all 51 candidate source hashes matching the working tree.
`final-restored-baseline44.json` and `final-installed-protected44.json` prove
the restoration and final installed state. Normal SteamVR was not launched;
Galaxy XR/headset visual acceptance remains for Dustin.

The c39 source manifest comparison identifies only `HeadAimedThrowableInput.inl`
and `BodyThrowableRender.inl` as changed existing inputs; the adapter is new.
Holster, syringe, contact arbitration, calibration, native head-aimed launch and
controller finger input sources are unchanged. The shoulder holster succeeded
in the private candidate session. Existing lighting/fire and injury during
native grenade releases were preserved.

Performance audit: no scans, controller enumeration, strings/logging, custom
heap allocations or duplicate physics queries in the added frame callbacks.
The two native group instances use the existing particle pools. Authored child
resources restart only when their native cycle ends. The rejected per-object
Frida probe substantially slowed the game; the retained hook is a scene hook,
not that probe. No whole-game frame-time or AMD hardware comparison is claimed.
Private NullHMD visuals do not establish Galaxy XR/headset visual acceptance.
Removal of disposable c40 build intermediates was rejected by automatic
approval review with "blocked by policy". Those folders remain on H:, together
with the candidates, baselines and runtime evidence. C: received no new build
objects or game captures during this work.

## Baseline and exclusions

Authoritative pre-session backup:
`H:/MetroVR-private-work/body-throwables-20261009/before-native-fuse40-runtime01/receipt.json`.
It protects 44 paths, including the user's saves, normal SteamVR/OpenVR settings,
game settings, calibration/layout and eight hand rigs. Final cleanup must stop
only owned private processes, restore and verify that receipt, then install only
the qualified DLL/PDB. Never restore older c39 experiment saves over this receipt.

Excluded as effect evidence: probes that expired before controller input, idle
left-role failures, guessed mid-instruction static entries, the wrong grenade
component candidates, Frida boolean/integer errors, and the first motion helper
which modified the wrong command branch. The second motion helper used degrees
where the private driver expects radians, so its motion/cancel part is excluded.
The finite-group lifetime measurement from that hold remains valid. c40-01 was
only a compile failure caused by Windows' `interface` macro; no deployment.

LTCG binds `GetThrowableHeldPose`'s outputs to renderer globals in c39. Do not
call that PDB symbol with its original source signature from a remote probe.
`GetPhysicalThrowableHand`'s actual ABI was decoded and observed separately.

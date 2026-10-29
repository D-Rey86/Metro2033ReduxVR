# Manual reload revision â€” October 28, 2026

MR32 supersedes the MR30/MR31 handoffs below. Read
[the current transition/live-diagnosis handoff](MANUAL_RELOADING_MR32_2026-10-28.md)
and [the measured grip/render join](MANUAL_RELOADING_MR31_2026-10-28.md).
MR32 is installed after private simulator checks. Owned diagnostic sessions are
closed. Headset feel and rapid pouch-magazine flicker remain unverified.

Work remains on `codex/manual-reloading`; Next-Gen remains parked. MR09 failed
Dustin's headset trial. The constrained extraction was an unapproved design,
not a Metro requirement or a behavior established by the researched VR mods.

## Current handoff: MR30 proximity snap and loaded fresh magazine

Dustin could not seat the fresh pouch magazine in his MR29 headset trial and
reported an empty-looking magazine. Offline execution confirms MR29's old
socket rejects an aligned 3 cm displacement and only attempts seating on
release. The pouch renderer submits only the rigid shell. The live input state
of his failed attempt was not captured; no unrelated input-routing guess was
deployed to explain it.

Dustin explicitly approved these replacements:

- Automatic seating while held: the magazine top is within 6 cm of its seated
  magwell position, with at most 60 degrees of insertion-orientation error.
- The original removed magazine must physically leave that area once before
  its snap arms, preventing immediate reattachment on grab. A fresh pouch
  magazine is armed immediately. Moving outside the area remains free motion.
- Metro's native visible cartridges, showing the fresh magazine's available
  ammo. Pouch placement and BODY calibration retain the earlier approvals.

MR30 is installed and enabled through the existing Legacy shortcut. It remains
Kalash-only; other weapons retain native reload. The launcher pins the exact
Release x64 build with no test harness:

- DLL: `88ab1707109655f8e81410186aaa67b514b2c31c0abfb2b3821d009efe9e7c67`.
- PDB: `67018698938fc0b6ad9bc1491988db39b9ab2d3fc7f0e56b6f7509d3c712b2e3`.
- Native fresh-pose asset SHA256:
  `11a2f503069180f30836e79719990e7f910f64e9673509f074ac6106f34176cf`.
- Reversible MR29 pair/settings/launcher/calibration/assets backup:
  `Builds/manual-reload-prototype-20261028/before-mr30`.
- Current receipts: that ignored folder's `MR30-installed.json` and
  `MR30-final-preservation.json`. MR09 and C25 recovery remain preserved.

The snap compares the same measured feed-lip point in both poses, using tracking
world units for the physical 6 cm radius. It does not shrink the radius with
weapon mesh scale. It snaps to Metro's existing seated pose, completes the same
guarded transaction once, and prevents another grab while that grip remains
held. An empty chamber still requires the approved full bolt pull/return; a
chambered tactical reload fills through the existing native mailbox.

For the loaded visual, the game has separate shell, cartridge, bullet-tip and
spring geometry. Fresh magazines must not copy the partially loaded gun's pose.
Dustin separately authorized a flat-screen measurement. A private Legacy copy
without the mod loaded only system D3D11, with a separate profile and no OpenVR
module. Its native follower/visibility methods were called on the owned HUD
return; actual native gun draws supplied coherent CPU skin/world records for
every count 0 through 30. Native visibility matched every requested count.
Ammo remained `(29,1,17)` throughout; the original visual count was restored
before observers detached. The final owned flat process was closed after the
measurement. No SteamVR operation was performed and no personal save was used
as the measurement profile.

`prepare_reload_fresh.py` converts those exact native records into the same
rigid-shell chart used by the runtime. It performs no curve reconstruction or
spacing interpolation. An earlier offline animation-format study consulted
[MetroEX's original reader](https://github.com/ShokerStlk/MetroEX/blob/master/src/metro/MetroMotion.cpp);
that experimental decoder is not part of the deployed solution. The local
69,936-byte pose payload stores native bones 2 through 48 for each count, with
the native invisible cartridges zeroed. The file loader checks its schema,
supported game/model identities, checksum, exact size and finite values once
during existing asset initialization. No game assets or external SDK code are
committed.

Pouch and fresh-held snapshots select the corresponding native pose by reserve
or carried-unit amount. Removed original magazines retain their own captured
appearance, and each dropped cosmetic retains its snapshot. The same existing
stereo outputs, camera constants, materials and cached native passes are reused.
No render target, camera, physics query, input enumeration or per-frame logging
was added. Pose selection copies bounded arrays without heap allocation.

Verification passes: Release build (zero errors, 21 existing symbol warnings),
all 69 C++ executable suites, automatic snap boundaries across tracking/mesh
scales, original-magazine clearance arming, no repeated grab while still holding
grip, delayed unload/drop semantics, ammo-pool exclusion and empty-chamber bolt
sequence. A headless WARP check runs the actual native shaders/capture/replay,
checks all 31 cartridge counts, and reads back all private GPU bone palettes
byte-for-byte against the chosen native pose. This establishes those contracts,
not final headset appearance/feel or a hardware frame-time comparison.

Dustin offered to test. No further candidate gameplay acceptance run was made;
MR30 is installed for his headset feedback. Preserve his subsequent session.
Current branch is `codex/manual-reloading`; Next-Gen remains parked.

Private evidence: `mr30-native-levels-01.jsonl`, `mr30-native-levels-01.out`,
`native-fresh-01/fresh-poses-manifest.json`, `mr30-capture-controls-02.out`,
`revision-tests-15.log`, `build-mr30-handling-input-result.json`,
`mr30-native-flat-closed.json`, installed/preservation receipts and the MR30
source seal under `Builds/manual-reload-prototype-20261028`.

## Previous handoff: MR29

MR29 is installed and manual reload enabled in
`D:/Metro2033VR-Experiments/Legacy`. Use the existing Legacy shortcut. This
remains a Kalash-only prototype; other weapon families retain native reload.
The public launcher's pin matches the installed Release DLL, with no test harness.

- DLL: `fa3fc14454347d65b6d1b5d2a8dcadf4bf09e5ba3d9eaeaf5b21537b51f1fb56`.
- PDB: `9060af00bab35a0af2d12d106b3526adb0f9bf5de5423592c1139ea6be6aa495`.
- Reversible MR09 pair/settings/launcher/assets backup:
  `Builds/manual-reload-prototype-20261028/before-mr29-install`.
- Installed receipt and preservation check: that ignored folder's
  `MR29-installed.json` and `MR29-final-preservation.json`.

The magazine is acquired without the rejected rock-out/path constraint, remains
freely held, and seats only on release at the magwell. Cosmetic drops use the
isolated installed PhysX CPU solver, conserving reserve ammo and expiring after
five seconds. The olive pouch starts at the left waist and uses the existing
BODY equipment position/rotation calibration. The first ten equipment entries
retain their prior meaning and transforms.

MR26 native checks passed six held translations, five rotations, one unload,
stock conservation, world fall/rest/expiry, pouch pickup and tactical release
seating. Menu suspension, brief simulated tracking loss and holster input retain
the held magazine. No native switch-away acceptance was established: the three
equipment state buffers were initially misidentified as inventory slots. Earlier
MR18 independently verified empty-chamber full bolt pull/return and persisted
pouch placement. Those runs do not establish final MR29 visual acceptance.

MR27 failed all three GPU acquisitions before constant-buffer capture and was
withdrawn. Exact MR09 baseline GPU/archive byte comparison identifies both
causes: a 91,980,800-byte shared vertex pool exceeds the existing helper's
64 MiB guard, and two parts use native tessellation. MR29 privately copies only
the exact vertex/index ranges and preserves the measured hull/domain shaders
and domain resources. Receiver-only triangles are excluded using exact source
bone membership, retaining all 806 magazine-body triangles with unchanged
packed vertices/weights/indices. Native materials and the existing stereo
equipment outputs/camera/depth are reused. Cold body-asset initialization must
complete before the one-time native capture attempt is consumed.

Verification: Release x64 build passes (21 existing third-party symbol warnings,
zero errors); all 69 C++ executable suites pass. A headless WARP control runs the
actual production capture/replay code with the exact native VS/PS/HS/DS binaries,
native pool sizes and draw offsets. All three compact GPU buffers match archive
bytes, readiness reaches 7, and stereo binding validation passes. The SDK
foundation also has 45 scale/slope/spin controls and nine exact-world native
controls. These establish specific contracts, not headset appearance, complete
gameplay regression safety or final frame-time consistency. Temporary per-asset
capture logs and per-frame diagnostic failure fields are absent from the candidate.

Dustin offered to test once implementation was ready. No further candidate
gameplay/simulator acceptance run was made after that offer; the automated
rendering regression controls were completed and MR29 installed for handoff.
Final appearance, feel, switch-away recovery and hardware performance remain
pending his feedback. Game, helpers and task-owned private SteamVR are closed;
do not operate his subsequent test session. The final MR09 baseline shader
diagnostic remained outside gameplay and was terminated after acquisition;
its menu navigation did not select quit. Earlier MR26 SDK native quit succeeded.

Private evidence lives in `Builds/manual-reload-prototype-20261028`, including
`mr26-drop-tactical-03.out`, `mr26b-interruptions-01.out`,
`native-geometry-range-proof.json`, `mr29-capture-controls.out`,
`revision-tests-14.log`, `build-mr29-handling-input-result.json` and the source
seal. Game-derived assets/shaders and the byte-identical private SDK copy remain
local. The public tools generate new assets from the supported local game model;
no game assets or NVIDIA SDK headers/binaries are committed.

The sections below are chronological investigation records. Their statements
about older installed builds and unfinished integration are historical and are
superseded by this handoff.

## Explicitly approved behavior

- Grab the magazine and move it freely in any direction/orientation until
  release. No rock-out arc, guide envelope or distance cancellation.
- Unused rounds remain in reserve. A released magazine is a cosmetic prop:
  inherits release motion, falls against world surfaces, rests without further
  simulation, does no damage, cannot be retrieved and disappears after five seconds.
- Place a magazine in the magwell and release to seat it; no rock-in sequence.
- With an empty chamber, pull the bolt fully back and return it after seating.
  With a chambered round, seating is sufficient.
- Plain olive canvas open-top pouch, initially at the existing left waist;
  a fresh magazine is visible when reserve exists, with no floating label.
  Position and rotation use the existing BODY equipment placement calibration.

These requirements came directly from Dustin's replies. Further changes to
interaction, presentation or recovery require explicit approval. He authorized
autonomous game/SteamVR work for this task; this supersedes earlier offline-only
instructions. Do not disturb a later active user test session.

## Initial revision evidence

MR09 held direct-pull reproduction reaches ReturnSeat at 90 mm, because guide
error exceeds 80 mm. Its grip remains held. Ignored evidence:
`Builds/manual-reload-prototype-20261027/mr10-free-extraction-evidence`.

The first revision detaches on acquisition and retains the exact grasp through
arbitrary held motion. All 68 existing C++ executables passed. The isolated
simulator run `mr10-free-03.jsonl` passed acquisition, six translations and five
rotations, with exactly one native unload and conserved ammo (11/1/17 becomes
0/1/28). The final native-recovery assertion failed: native input canceled the
physical session but did not fill the gun. This is not a completed acceptance
run. Do not describe the revision as fully qualified or feature-complete.

The paragraph above records the initial MR10 trial. Subsequent source now includes
the approved olive pouch, BODY calibration, release-only seating and cosmetic
world drops; native qualification is still in progress. MR10 is a private
free-extraction trial, DLL `5d368e1ff4b46916687554632decf8981614997810beea171ae15c67a4b063dd`.
Public launcher remains pinned to MR09. No revision is physically accepted.

MR09 pair/settings/source/launcher and current original profile/runtime hashes
are preserved in ignored `Builds/manual-reload-prototype-20261028/baseline-mr09`.
Never overwrite that baseline. Back up body layout/grab-size files before any
format migration. Normal profile and runtime settings must remain unchanged.


## Earlier native qualification

Latest status, October 28: MR18's custom drop solver remains withdrawn. MR09's
sealed DLL/PDB/settings are restored and the public launcher remains pinned to
MR09. No corrected revision has been accepted for a headset handoff. Temporary
MR18 installations below were isolated experiments, not final installations.

All 69 C++ test executables pass after the revision. Release builds exclude the
test harness. This is static evidence; it does not establish native acceptance.

MR14 exposed zero-distance sweep normals opposite the query direction, including
downward floor normals. MR15 uses the exact target SDK geometry getters and
`PxGeometryQuery::computePenetration`. Its first full native run passed free
carrying, one unload, falling/resting/expiry, pouch pickup and tactical seating,
but a repeat stalled at the SQ/GQ touching boundary. The captured box/triangle
control reproduces that disagreement at 0.5 mm expansion; a separate bridge
margin returns the actual sloped-floor normal. Evidence is retained in ignored
`Builds/manual-reload-prototype-20261028/MR15-contact-root.json`.

MR17 removes the inactive constrained magazine modes, gates pouch initialization
and grab boxes when the feature is off, and shares the native magazine scale
between displayed supply and pickup. Ordinary native drops and tactical reloads
passed twice. A release-motion/spin variant exposed another mesh penetration
failure; MR17 was immediately withdrawn and the MR09 pair restored. The same
sealed MR17 may be installed temporarily for read-only contact tracing. It is
**not a qualified final installation**. The public launcher remains pinned to
MR09. No revision has physical headset acceptance.

Active branch remains `codex/manual-reloading`. All rejected candidates, source
seals and trace receipts are preserved; do not reuse their ignored build outputs
as a final build merely because they are newest.

### MR18 and independent interaction checks

Precise box sweeps resolve MR17's false initial intersection. MR18 nevertheless
jitters on a second native release orientation, despite valid penetration
results throughout. A two-slope offline control reproduces the failure. Raising
sleep thresholds or concealing that motion has not been used as a fix.

On the unchanged MR18 code, independent native checks passed both before and
after restarting and loading a calibrated pouch placement:

- The chambered round fires once while the magazine is freely carried, with
  the unloaded rounds retained in reserve.
- Seating with an empty chamber makes no native ammo fill until a complete
  bolt pull and return. A partial stroke does not load; the full action fills
  once and conserves the remaining ammo.
- The existing BODY controls move, rotate and save the pouch. The first ten
  equipment matrices remain bit-identical and no ammo transfer occurs.
- The saved version-5 layout reloads and magazine pickup matches its new pose.

Stereo captures exposed collapsed pouch fabric. Shader disassembly establishes
that skinning starts at weight Z and skips weight X when Y is zero. The generated
fabric used X only. `prepare_manual_reload_visuals.py` now uses the native
magazine's Z-weight convention and the shader's BGR normal order. Position W is
ignored by that shader and was not changed as a speculative fix. Corrected
olive fabric and the fresh magazine render in both eyes. This is simulator
visual evidence, not physical headset acceptance.

Ignored receipts: `Builds/manual-reload-prototype-20261028/pouch-weight-root.json`,
`pouch-visual-qualification.json`, `mr18-independent-pouch-placement-01.jsonl`,
and `mr18-calibrated-pouch-empty-cycle-01.out`. The test-created BODY file was
archived and its original absence restored.

### SDK solver investigation â€” not integrated into the mod

The installed CPU PhysX 3.3.1 solver settles the measured compound magazine in
nine corner/slope/spin controls, including the reproduced custom-solver failure.
These controls preserve initial angular velocity rather than the SDK's default
angular-speed clipping. Continuous collision detection also catches a 100 m/s
box against a 1 cm wall; the disabled control tunnels through it.

Metro enumerates every scene in its physics instance and dereferences game data
on those scenes. A private scene must therefore be isolated from that instance.
A local copy of the installed core DLL provides a separate singleton while
sharing the existing common library/foundation. Offline interleaved controls
produce identical original-body results before, during and after the private
instance. Borrowed cooked mesh references increase and decrease as expected.
Nine invisible test cases also pass inside Metro with original scene count
unchanged (3 to 3), followed by private SDK release. These observations do not
establish general safety or final in-game drop acceptance.

The first exact-world probe's test bridge stole a native exception and left its
own lock held. A separate helper reproduces that failure with a normally handled
exception; normal exception propagation preserves cleanup. A subsequent probe
reached 900 simulation steps and sleep at step 183 against copied Defense
geometry, then failed in diagnostic cleanup: the probe called physics vtable
slot 30 (`createShape`) instead of slot 31 (`getNbShapes`). Crash data and a
compiled interface wrapper establish that error. The counter is corrected and
forced failure cleanup passes offline. The corrected world replay now completes
cleanly: 900 steps, sleep at step 183, no exception, scene count 3 to 3,
unchanged ammo and zero remaining private shapes after owned-actor cleanup.
Nine subsequent release-spin cases against the captured Defense world all
settle between steps 120 and 214 and clean up with no exception. Their SDK
step cost averages roughly 6 microseconds; this excludes final world-sync and
render costs and is not a final frame-time comparison.
No game physics DLL replacement or SDK backend has been deployed in the mod.

PhysX scene release removes actors; the private adapter must explicitly release
its owned actors and shapes before releasing borrowed game resources. The
diagnostic controls now track that ownership. See the ignored
`Builds/manual-reload-prototype-20261028/native-sdk-study` receipts and source
seals, especially `native-solver-controls.json`, `live-probe-01.json`,
`world2-crash-root.json` and `cleanup-api-compiler-slots.json`.

Relevant primary API documentation:
[NVIDIA reference counting](https://nvidiagameworks.github.io/PhysX/3.3/PhysXGuide/Manual/API.html)
and [Frida native exception handling](https://frida.re/docs/javascript-api/#nativefunction).
Their documentation is supporting research, not approval of a design.

### Reusable SDK foundation and thread qualification

`ReloadPhysics331.h` is an original narrow consumer interface; no NVIDIA SDK
headers or binaries are vendored. `ReloadPhysicsSession.h` owns isolated actors,
shapes, materials and scene teardown. It takes caller-provided collision filtering,
materials, geometry and time steps. It is **not connected to the mod** yet.
It performs no object searches, device enumeration, logging or allocation in its
step/read paths, and creates no rendering resource. Allocation occurs when
creating SDK resources, not while reading or stepping existing bodies.

The first adapter enforced a fixed native thread. Its live diagnostic establishes
that Metro's HUD also runs on other native threads: owner 26896, rejected call
42224, and later calls 37256. No ProbeStop or native exception caused that failure.
Both failed probes were cleaned up on their original owner thread; their private
physics and scene pointers returned to null, with Metro's original scenes intact.

The adapter now serializes complete SDK operations with an SRW gate instead of
assuming fixed affinity. Its gate uses SEH-safe finally cleanup under `/EHsc`.
Forty-five exact scale/slope/spin controls pass across scales 0.25 through 4,
with original scene dynamics unchanged while interleaved. Separate controls pass
for kinematic targets, filter words, stale handles, partially created shapes,
borrowed cooked-mesh reference balance, cross-thread cleanup and gate release
on an injected exception outside the SDK.

The same source then passes all nine exact Defense world/spin cases in Metro,
including 30 observed callbacks on other native threads. Sleep occurs at steps
120–214, no native exception occurs, and original scene count stays 3 to 3.
A further run retains the last private body until native quit; all private shapes,
actors and the private SDK are released before the original factory's final
release. These are invisible foundation controls. They do not establish final
visible drop behavior, geometry synchronization, gameplay recovery, full frame
times or headset acceptance.

Ignored evidence: `native-sdk-study/session-source-seal.json`,
`session-controls-05.out`, `world7-thread-root.json`, `live-world8-result-01.json`,
`live-world9-quit-result.json`, and the parent `SDK-foundation-final-preservation.json`.
The installed DLL/PDB/settings and launcher pin remain the sealed MR09 baseline.
The original 32-file profile, normal runtime files and absent BODY calibration
files match their preserved state. No revised candidate is ready for installation.

### Final interaction approvals received

Dustin approved both proposals: cosmetic drops collide with level geometry and
ordinary props, passing through characters and other dropped magazines. Held
magazines remain held until release, including switching or holstering weapons;
menus and brief tracking loss suspend interaction without discarding the magazine.
No additional approval is needed for these behaviors. Integration and runtime
qualification are now active; MR09 remains installed until a candidate qualifies.

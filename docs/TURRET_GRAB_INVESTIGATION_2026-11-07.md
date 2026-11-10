# Mounted turret implementation — November 7, 2026

## Current installation and accepted stationary baseline

Dustin accepted candidate08 ("That's better") and then requested trolley-combat
controls. Candidate12 now supersedes it in ordinary Steam and isolated Legacy.
Read [the trolley handoff](TROLLEY_TURRET_2026-11-07.md) for current hashes,
installation receipts, runtime verification and rollback to accepted candidate08.
The sections below preserve the dated stationary-turret investigation; their
session instructions and installed-build statements describe those earlier steps.

## Accepted candidate08 — aiming during turret entry

Dustin accepted candidate07's shot-direction fix, then reported a short pause
between gripping the handles and being able to move the turret. **Candidate07
is the accepted rollback baseline for this change.** Candidate08 is installed
in ordinary Steam and isolated Legacy, with the isolated launcher pin updated:

- DLL SHA256: `53e2712d37e205df771990427ba0e626aca014eeda05b7e3b69bfc9d56d8d407`
- PDB SHA256: `0caebc31d4304e2e2bf9b741f8425368a649483cf87649820f9d074c01193e6a`
- EXE unchanged: `183ef65212e351c55a2832c3f3c8b04616b153697913d33b1e27683163f14e15`

Private receipt: `Builds/turret-grab-20261107/followup-120/installed-candidate-08.json`.
Rollback DLL/PDB pairs and prior launcher pin: `followup-120/install-backup-08`.
Both installations also retain the previous pair as
`d3d11.dll.turret07-preserved-20261107` / `d3d11.pdb.turret07-preserved-20261107`.
All37 current protected settings/assets/save hashes matched across installation.
No Metro process was running when checked. No game or VR launch, restart,
desktop control or new gameplay reproduction was performed. Dustin owns testing.

### Evidence and change

The existing Video119 capture already measures the entry wait; another user
capture was not requested. `followup-120/entry-analysis.json` records the source
hash and phase timing: first grip at0ms, native phase129 at113ms, phase130 at351ms,
completed phase81 at1522ms. The native gun angles remain exactly unchanged
through the entry phases, despite accepted grips and allowed input. This older
capture establishes the gate, not the precise duration of Dustin's latest grab.

Native `+375270` calls aim `+375800` only after mounted bit16 is set. The mod's
existing HookAim also requires completed ownership. However, the same native
update invokes `+376D00` in every phase to publish yaw/pitch to the existing
animation via `+36C220`. Mount entry `+36BD30` sets camera mode4 and its actual
limits through `+3A9460` before marking Use active. The camera's angular evaluator
is the already-observed `+8FE740`; no new limits or transforms were invented.
Relevant native instruction windows are in `followup-120` and earlier gun flows.

Candidate08 adds a signature-guarded hook before `+376D00`. Only adapter-owned,
locally attaching phase0x81/0x82 with held grips, fresh allowed input, pending
mount and current native camera bounds receives the missing aim step. It uses
the same physical anchor, native angular evaluator and original `+375800`
damping, then calls the original animation publisher. Once mounted, the regular
native aim path resumes and the added step does nothing; the anchor is retained
across that transition. Native entry/exit state, firing eligibility, muzzle/shot
fix and hand-pose logic are not changed. Missing/stale bounds wait safely.

This removes the completed-mount gate for aiming; it does not bypass the initial
native ownership handshake, promise zero latency, or skip native smoothing.
The first-grab feel and GPU hand/barrel behavior still need headset acceptance.

The new callback adds an identity comparison for unrelated guns and a short
lock/guard for the held gun. Full target/pose work is restricted to the pending
entry, avoiding a second mounted aim evaluation. No new global search, physics
query, device enumeration, allocations, cameras or render resources were added.
The path is independent of headset FOV, tracking scale and GPU vendor. No runtime
frame-time comparison has been performed for this candidate.

### Verification

Enabled and reload-compiled-out x64 Release builds pass. All90 C++ suites, all
listed Python checks and Steam/Epic discovery checks pass; the production adapter
suite was rerun after the final guard rearrangement. It verifies entry-phase
movement before pose publication, preserved mounting/fire gates, no duplicate
mounted integration, anchor continuity, stale-bound rejection, and exit/NPC
exclusions, alongside candidate07 shot forwarding and previous lifecycle tests.
The release audit again finds46 prohibited markers absent and48 embedded assets
matching the manifest. `git diff --check` passes. These are offline checks;
no candidate08 gameplay or visual acceptance is claimed. Leave it installed for
Dustin's next launch and preserve his session after feedback.

## Accepted candidate07 — native target override corrected

Dustin's Video119 follow-up accepted much-improved grabbing, movement and fire,
but showed intermittent shots departing from the barrel. He then offered to
test and performed one automatically recorded sweep. The recorder stopped
without controlling the game. Metro PID16436 was left paused with candidate06
loaded. Do not restart it: Dustin owns gameplay testing and next launch.

**Candidate07 is installed in ordinary Steam and isolated Legacy**, with the
isolated launcher pin updated. It takes effect on Dustin's next launch.

- DLL SHA256: `377b4412380a339930f1e598b4132176d6da63585702894e2fa909532b904439`
- PDB SHA256: `6132c378706d3d52df2b7868c0e8f0a061a248b1fa7441daa6caa9c71d6a3121`
- EXE unchanged: `183ef65212e351c55a2832c3f3c8b04616b153697913d33b1e27683163f14e15`

Receipt: `Builds/turret-grab-20261107/followup-119/installed-candidate-07.json`.
Candidate06 DLL/PDB and launcher backup: `followup-119/install-backup-07`.
The previous loaded pair is also preserved beside both installations as
`d3d11.dll.turret06-preserved-20261107` / `d3d11.pdb.turret06-preserved-20261107`.
All37 current protected settings/assets/save hashes matched before/after the
installation. No personal settings, calibration or saves were replaced.

### Root cause measured, not inferred from the video

`followup-119/capture-16436-1794104676.jsonl` recorded8719 qualified turret
samples with zero read errors. Capture SHA256:
`7e264b72ca926ebe0a75cb8cd09436d9f51bce8df1307f6d9a5f409a39d9796a`.
`analyze.py` and `shot-analysis.json` identify25 changed shots,24 with stable
before/after frame/time and repeated direction/muzzle reads. These are sampled
reads, not atomic intercepts; the unstable shot is excluded from classification.

Of the24 stable shots,12 follow the stored authored target within0.325degrees,
while departing from the barrel by as much as14.749degrees. The other12 follow
the native muzzle within0.258degrees. The transition matches the native
15degree target cone at `+376622` / `+37662D` exactly. Personal `sFiringNow`
remains0 throughout. This confirms the turret's target substitution, rather
than the personal weapon redirect or an outdated muzzle, in this reproduction.

### Narrow correction and regression boundaries

`NativeMountedTurretRuntime.inl` hooks the native pre-dispersion function
`+28F240`, guarded by its byte signature and the exact DSHK call at `+376707`
(return `+37670C`). Only the adapter-owned, fresh, allowed, physically held,
locally mounted turret is eligible. Weapon-interface and muzzle-basis pointer
identity must match that same qualified gun. Native ownership is revalidated.

For that call, copy the native muzzle forward row already passed at turret+770
and let the original function add its normal spread. The origin, basis, spread,
ammunition/source/owner parameters, native random generation and return value
remain native. Stored target references are never modified. Other callers,
NPC turrets, stale input and nonphysical turret use pass through unchanged.
No camera, render resource, physics query, device enumeration, per-frame
logging or allocations were added. Other shot callers pay only cheap guards;
the eligible turret takes one short shared lock per shot, outside the native
call. This is CPU/native-game logic, independent of headset FOV and GPU vendor.
Frame-time impact and headset acceptance have not been measured for candidate07.

### Verification and handoff

Both enabled and reload-compiled-out x64 Release builds pass. All90 C++ suites,
all listed Python checks and Steam/Epic discovery checks pass. The production
adapter fixture now verifies native muzzle selection, pointer/caller/ownership
and stale-state exclusions, retained target preservation, and forwarding all12
native arguments and the return value for unrelated calls. Release audit:
46 development markers absent and48 embedded resources hash-match. Native
hook/call signatures were checked against the decrypted supported executable.
`git diff --check` passes. These checks are not runtime/visual acceptance.

Candidate07 was installed promptly for Dustin's test; no postimplementation
gameplay was performed and no game/SteamVR session was restarted. The external
observer is **complete**, not armed. Its candidate06 PDB offsets must not be
reused after loading candidate07. Keep candidate06 and the earlier accepted
focus/hurt baseline backups. If the hypothesis fails in runtime, restore the
accepted baseline before another experiment and obtain new evidence.

## Initial Video119 investigation — before the confirming capture

Dustin reports that grabbing, moving and shooting now work much better. His
`Video Project 119.mp4` shows intermittent apparent disagreement between the
barrel and outgoing fire. He suspects the wrong shots repeatedly travel in one
direction, but is not certain. Do not claim full firing acceptance or a root
cause yet. No production changes or new build were deployed for this report.
Candidate06 and its reversible backups remain installed.

No Metro process was running when checked during this investigation. Nothing
launched, closed or controlled the game or SteamVR. Dustin owns gameplay testing.
The PID916 state below describes the earlier Video118 session, not current state.

### Offline firing trace

Private evidence is in `Builds/turret-grab-20261107/followup-119`:
video frames/contact sheet, exact candidate06 PDB symbols/layout, native
disassembly and mapped-image hash. Native consumer chain:

- `+375270` builds the muzzle world matrix at turret+750 from native locator
  +810, then may fire later in the same update. Historical target snapshot has
  locator19; the visual has19 bones, so this uses the native locator cache.
- `+3764C0` calls the embedded fire interface at turret+5F0. Its virtual +70
  getter `+1D6074` returns turret+780 (muzzle origin); +78 getter `+1D6024`
  returns turret+770 (muzzle forward).
- If the retained target at turret+7D0 is populated, this function can replace
  the barrel ray with normalized `(target world position + turret+7E0 offset
  - muzzle origin)` when its dot with the barrel is at least0.965925813
  (15degrees). `+375D50` assigns that target through native reference handling.
  This is a plausible competing direction source, **not proven active in119**.
- `+28F240` adds native dispersion, then `+28F570` saves actual shot direction
  to turret+5FC and origin to turret+608 before calling `+3D7FF0`.
  Its RCX is the global projectile manager, not the turret/player object.
- The mod's generic projectile redirect requires personal `IsFiring()` or a
  player-equal RCX; physical turret input suppresses the personal fire flag.
  The other ballistic redirect is compiled false. Sampling the actual fire
  flag will verify this exclusion during the reported behavior.

The old `aim-native-fire-control.json` field named `muzzle` starts at turret+600,
**not +750**; it stores prior shot/fire state. Its staying constant while bones
move does not prove a stale muzzle transform. Do not base a correction on that
misleading name. The Video118 recorder did not capture the required shot vectors
or target reference, and the old synthetic fixture cannot establish which
branch Dustin's later shots took.

### Ready automatic recorder

`followup-119/observe.py` uses ReadProcessMemory only. It validates the exact
candidate06 DLL/executable hashes and loaded PE timestamp, resolves globals from
candidate06 PDBs, and records cached muzzle, actual last shot, target position,
locator/bone transforms, native angles, personal fire and physical turret state.
It tags cross-update sampling with before/after input frames/native times and
repeated shot/muzzle reads. No game injection, input, pause or settings writes.
The empty-state decoding/process-enumeration self-check passes; runtime data
availability still requires a running game with a qualified turret.

The observer was armed with a30minute wait and a90second post-first-shot limit.
Read `followup-119/observer-status.json` and `observer.pid` for current state;
never promise it is armed after expiry. `stop-observer` ends only this reader.
Dustin was asked asynchronously whether he is available for one sweep/fire
capture, then pause; no F keys are needed. No reply is permission to launch or
control the game. If the wait expires, rearm the reader when he is available.
The concrete blocker is distinguishing the direction sources during an actual
misdirected shot; existing video/captures do not contain that state. Preserve
the installed build until evidence identifies the responsible path.

## Previous Video118 installation: candidate06; pressure-release discrepancy still open

Dustin ran the automatically recorded attempt himself, then paused. Ordinary
Steam Metro **PID916** remains alive with candidate05 loaded. It was not
controlled, closed or restarted. Both external read-only recorders have ended.
Do not launch, close or restart the game for acceptance testing; Dustin owns it.

**Candidate06 is now installed in both ordinary Steam and isolated Legacy**,
with the isolated launcher pin updated. It takes effect on the next user-run
launch. DLL SHA256:
`7cc640afc785a5ee9e8a463173e6a9fced5d7a18cf0aa83ea90766d762b60907`.
PDB SHA256:
`6226d17c374009ad0d1cefc468be9c053721ccd1c5919476c702efd633108a01`.
EXE remains `183ef65212e351c55a2832c3f3c8b04616b153697913d33b1e27683163f14e15`.

Private receipt: `followup-118/installed-candidate-06.json`; reversible backups
of candidate05 and its launcher pin: `followup-118/install-backup-06`.
The loaded candidate05 DLL/PDB were parked beside each installation as
`d3d11.dll.turret05-preserved-20261107` and
`d3d11.pdb.turret05-preserved-20261107`. Earlier accepted focus/hurt baseline
backups remain intact. All37 current protected settings/assets/save hashes
match before/after installation. No settings, saves or calibration were changed.

### Evidence and corrections

`followup-118/capture-916-1794102601.jsonl` contains the successful automatic
capture. PDB-derived offsets and the exact process module paths/hashes are
stored alongside it. Its reads are not atomic; `inputFrameAfter` and the
separate native/adapter fields expose transitions crossing a sample.

- During approach (roughly frames4371–4402), the qualified gun continues
  blocking free hands outside .085m; the correction disappears when each hand
  enters that radius. Candidate06 uses the **existing .22m approach zone** to
  exclude only that gun's qualified body from each hand query. Actual grab
  acquisition stays .085m with a fresh edge. Other bodies/weapon-rig queries
  retain collision. No extra physics query or object search was added.
- Frame4477 accepts the first grip; native phases129/130 persist until about
  frame4584. Candidate05 only admitted physical hand rendering after completed
  mounting (flags81). Candidate06 keeps each acquired glove on the actual
  gun/bone16 parent immediately, including the native mounting animation.
  Native aim/fire still require completed ownership; NPC takeovers fail closed.
- Exit flags3 begin around frame4589 and flags0/using0 arrive around frame4618.
  **Player F78 still references this gun and F90 remains FFFF after exit.**
  The old generic scripted-owner predicate therefore kept refusing holster
  input. Candidate06 excludes only a fully qualified idle DSHK from that
  particular owner hint. Other scripted effectors/restrictions retain control.
- The old adapter discarded the empty-primary lease at the start of the
  native exit animation, before the native inventory restoration completed.
  Candidate06 retains it through the locally owned transition and the existing
  hand-effect latch, then returns shoulder input to the ordinary holster path.

### What remains unresolved

Dustin says he was holding grip. The capture nevertheless receives right
`down=false` at frame4560 and left `down=false` at4563; tracking stays valid,
input stays allowed, identity is stable and handle distances stay below the
break threshold. The adapter then queues dismount, so **this is not evidence
for increasing the timeout or distance threshold**. Native mounting completes
before the queued exit. Whether the perceived kick preceded these releases,
or an analog/digital pressure mismatch produced them, is not established.
Do not say the unexpected release itself is fixed.

Dustin agreed to a separate pressure check while paused. The external reader
recorded no usable nonzero pressure and then invalid controller sources;
`grip-pressure.jsonl` is **not a valid pressure control**. He was explicitly
told that the main capture succeeded but the pressure check did not. No
release threshold, hysteresis, debounce or toggle behavior was guessed or
changed. If further evidence is needed, use a recorder that validates raw
controller availability before asking for an action, and preserve the session.

### Verification

Enabled and manual-reload-compiled-out x64 Release builds pass; only enabled
candidate06 was installed. All90 C++ suites and all listed self-contained
Python checks pass. The new `test_mounted_turret_runtime.cpp` executes the
production adapter against explicit native-layout fixtures: approach versus
grab radius, rigid attachment admission during mount, local exit/hand-latch
holster preservation, retained idle look target, regrab and tracking/NPC guards.
This is an offline integration test, not in-game or headset acceptance.
The release audit finds all46 prohibited development markers absent and all48
embedded asset hashes correct. `git diff --check` passes.
Candidate06 GPU hands, physical control acceptance and frame-time behavior
remain untested. No extra autonomous gameplay acceptance is authorized.

## Latest follow-up: candidate05 fails Dustin's physical turret test

Dustin's `Video Project 118.mp4` shows difficult hand contact, a brief grab,
then a personal weapon draw. He reports being kicked off and unable to holster
again, and explicitly confirms **both grip buttons were still held**. Do not
describe candidate05 as accepted or attribute this to intentional release.
Its prior synthetic native-adapter proof did not exercise the real holster
implementation or controller/hand collision integration.

No production code or installed build was changed during this investigation.
Both installed DLLs still hash-match candidate05. No Metro process was running
when checked; SteamVR was preserved. No game was launched or controlled.
Do not infer permission for further launches from this report.

Source inspection establishes that collision discovery uses a .22m scaled
radius but exclusion still waits for the .085m grab radius, and that holster
input returns early while the turret keeps its lease. These are investigation
leads, **not a confirmed explanation for this particular cancellation**.
The exact cancellation predicate/native transition cannot be recovered from
the video or the ordinary compatibility log. Do not increase timers/radii or
bypass ownership checks speculatively.

Private evidence and a bounded external observer are in
`Builds/turret-grab-20261107/followup-118`. The observer uses read-only process
access, the exact candidate PDB field offsets, executable/DLL hash guards, and
the full proxy path to distinguish System32's DLL. It never launches, injects,
presses keys, pauses, or closes the game. It waits up to30minutes for Dustin's
ordinary Steam launch, then automatically saves the preceding samples and up
to90seconds after the first grip. It captures actual input/held bits, native
and adapter ownership, collision parents, native inventory restrictions and
the holster lease. Cross-frame samples are marked. No F key is required.
`observer-status.json`, `observer.pid` and `observer.err` are authoritative for
its current state; the wait expires, so do not promise it remains armed later.
Creating `stop-observer` in that directory stops only this read-only observer.

The observer's field decoding, complete empty-state schema, process enumeration
and a local ReadProcessMemory positive control passed. This does not establish
capture success in Metro. A request for one user-controlled automatic capture
is pending; wait for availability, preserve his session, and do not launch for
him. The next evidence must discriminate grip/tracking loss, admission loss,
native ownership loss and a stuck holster lease before making a correction.
Playbook route: `FAIL-HAND-028`/`HAND-013` (input ownership), `HAND-019`
(grip/collision constraints), and the shared RE workflow's producer/consumer
and evidence-boundary checks.

## Latest handoff: Dustin owns testing; do not reopen the game

Dustin approved restarting Metro, then explicitly offered to test the installed
candidate and objected to further reopening. **Stop autonomous gameplay testing
and game launches.** Candidate05 (hashes below) is installed in both Legacy
locations with the matching isolated launcher pin. Its startup was observed
with native adapter ready=1 and rendered frame220. No production source changed
since that build. The initial direct launch exited with access violation;
a diagnostic launch with an explicit game working directory initialized normally.
The launch-route cause was not conclusively isolated. No further candidate
startup or gameplay test is authorized by silence.

The last diagnostic Metro PID46944 exited normally (code0) at19:13:43.
No Metro process remains; **do not reopen it for Dustin**. SteamVR was preserved.
The diagnostic host ended with that session; its exception log is empty.
The named capture's exact turret spawn remains unverified. Full glove rendering
and physical controller acceptance are now Dustin's testing, not an autonomous
prerequisite. `full-candidate-05/user-handoff.json` records this handoff.
The rest of this document retains earlier implementation and investigation history.


## Current state: candidate installed; preserved process still uses baseline

The physical DSHK turret implementation is on `codex/legacy-misc-fixes`.
Candidate **05** is installed in ordinary Steam and the isolated Legacy folder,
with its isolated launcher pin updated. It activates on the next launch.
**Metro PID40684 remains paused at the turret and still has the previous DLL
loaded. Do not restart or close it without explicit approval.** A restart
approval question is pending; elapsed time is not approval. SteamVR is preserved.

Installed candidate hashes:

- DLL `3c37562a274dea11aabb169a95fde27379233a45bc00ca49ef7423ecc17e898e`
- PDB `1941273bf55bcf7ed4b994fb14b69e023f433746b7fd745a27765c41a83be5d5`
- EXE remains `183ef65212e351c55a2832c3f3c8b04616b153697913d33b1e27683163f14e15`

The loaded baseline is still DLL `6ad33ba784a6072995d48e5e8ac83401d138aab30e23b3bee258814dcafaeddb`,
PDB `ae91f3d83855df2d9e40cadf6519a968b1d5d526e2fd318ebd06a07fa8ac5861`.
Both loaded files were renamed beside their installations as
`d3d11.turret-baseline-20261107.dll` / `.pdb` so the complete new pair could be
installed without closing the game. Copying over the loaded PDB failed; that
initial transaction restored the DLL, then renaming both files succeeded.
The independent sealed backups are under
`Builds/turret-grab-20261107/install-backup-05/{steam,isolated}`; the old launcher
pin is also there. `installed-candidate-05.json` and `install-preflight-05.json`
record the install, rollback inputs, and 37 unchanged current settings/save hashes.
No personal configuration, save, VR calibration or Next-Gen installation was
replaced. No publication, merge, or commit was performed.

With Metro closed, rollback means verifying these hashes, restoring only the
four DLL/PDB files and old isolated launcher pin from the sealed backup, and
verifying the restored hashes. Never restore personal profiles as rollback.
The parked copies can stay until the candidate is accepted. Preserve them.

### New native checkpoint: file exists, spawn still unverified

The earlier native save request eventually completed during these bounded live
trials. Engine save state is now **0**. A new separate file exists:
`C:/Users/Dustin/Documents/4A Games/Metro 2033/110000101dd96fb/2033_codex_turret_capture_r1_20261107`.
It is 869672 bytes, SHA256
`336d87c7f135c41ffd4fc0678dd5fc0721a0c04fe202394989904139f40d1733`, modified
November7 18:10:54 local. Its header names `2033\l16_frontline`.
An exact copy and receipt are in `Builds/turret-grab-20261107/checkpoint-native`.
**It has not been loaded: do not claim an exact turret checkpoint yet.**
The existing personal autosave was not overwritten. Prior sections below
record the earlier pending state and remain historical evidence.

### Implemented controls and safeguards

With personal weapons holstered/empty, move a tracked hand to the corresponding
DSHK handle and press grip. Grip contact is .085 times the calibrated world
scale; contact discovery reuses the existing native hand collision query.
Either hand can aim; both hands use their midpoint. Right trigger fires only
with the right hand gripped, valid tracking, native mounted ownership, gameplay
input allowed, and a neutral trigger observed since right-hand acquisition.
Release the last grip to unmount. Tracking, menu and ownership loss cancel
physical control. Fresh grip/neutral rearming is required after cancellation.
The known DSHK model/19-bone resource is checked; other unmeasured turret models
fail closed. Left-handed and real-gamepad modes retain their prior paths.

The implementation reuses native Use press/release, native aim input and hard/
soft limits, native firing, and actual animated gun skinning. It adds no camera,
render target, scene scan, device enumeration or extra physics query. It has no
per-frame formatting/logging or heap allocation in the adapter. A retained
native reference and cached identity protect ownership across callbacks.
The native mount takes about2.2 simulation seconds; its locally owned attaching
state retains the grip while input/fire wait for completed native ownership.

The authored DSHK closed-hand pose comes from the verified local M2 motion.
`Tools/prepare_mounted_turret_pose.py` produces a rigid-validated MTP1 palette;
its 2800-byte hash is
`9674d6243cc5703996665a3cab08eca44ad1a7039a412869b446a32a1ff6a381`.
The normal enabled release embeds it as `MR_MOUNTED_TURRET_POSE_BIN` alongside
the existing47 resources. Raw game assets and extracted motion remain private.
The four exact compact hand maps are normal36, armory40, late46, opening42.
Both hands render from native gun world * actual bone16 skinning, then the
same frozen first-eye parent, so native clamping owns their final position.
The watch child follows the posed left wrist. The existing collision filter
excludes only this gun's qualified body reference at the handle/while held;
world, NPC and weapon-rig filtering remains intact. Existing active reload
magazine/shell/mechanism owners block turret acquisition so they keep their hand.

A further measured native callback `+375E02 -> +377E10 -> virtual fire+40`
bypasses action29 and could restart the gun with trigger released. Its broader
source remains unclassified; the observed bypass is proven. The candidate
therefore guards the actual `+376E90` start-fire interface only for the local
physically controlled target, and sends one native release on context entry
to clear an inherited fire latch. Other owners and turrets retain native firing.

### Verification and limits

- Enabled and manual-reload-compiled-out x64 Release variants build. Only the
  enabled candidate05 was installed. The compiled-out build is a build check;
  its fallback pose loader needs the sidecar and was not runtime accepted.
- All89 C++ suites pass. All self-contained Python checks and store discovery
  pass. One pre-existing stale Python assertion still expected10 equipment
  items; accepted commit6d3bf0a had added the ammo pouch. The test now checks
  all11 exact defaults and33 size floats against that known-good history;
  equipment defaults themselves did not change.
- Candidate05 binary audit finds all46 prohibited development markers absent
  and validates all48 embedded assets against their SHA256 manifest.
- `live-acceptance-15/result.json` / `summary.json` test the exact compiled
  production native adapter in the preserved game with synthetic cached
  controller poses, actual native input thread/ownership/aim/Use/fire/limits.
  The private helper did not replace the baseline GPU hand routes.
- That trial recorded14 target projectiles, all within the two intended trigger
  bursts. A2.78-second held burst fired continuously. The held-trigger right
  regrip produced no shots; release/press rearmed correctly. Tracking loss
  canceled grips and unmounted; fresh contact remounted through the full2.2s
  transition. Large controller movement reached native yaw clamp; return moved
  back off the limit. All final player health samples are1.
- Across75 actual hand draw frames (147 held-hand samples), the computed
  parents match view * native gun world * actual bone16 skinning within
  `1.054e-5` maximum matrix-element error. Both hands use the same parent.
  `resume-01/posed-hand-mesh.png` separately shows actual deformed hand meshes
  wrapping the gun handles using the authored finger palette.
- **Full candidate GPU hand placement, live controller input/holster integration,
  other scenes/outfits, other headsets/GPU vendors, and frame-time comparison
  are not yet runtime/visual accepted.** Static/adapter evidence is not headset
  acceptance. Loading the installed DLL needs an approved Metro restart.

Rejected/diagnostic trials are kept separately. Early angular observations
failed because the private Frida bridge passed JS booleans where integers were
required; no native aiming redesign was based on those invalid observations.
An older Start injector also forced success over stale native input bytes;
valid trials use a complete neutral XInput fixture. Contact reacquisition tests
must move the synthetic controller back to the actual animated handle, matching
what a player does; do not loosen production contact radii to fix the fixture.
A player hit in diagnostic02 immediately auto-paused; subsequent temporary
native damage protection was used only for the tests and then removed. Native
health recovered to1. Neither protection nor any trace/capture code ships.

Final live state: player `0x14855ca3ee0`, gun `0x14859a121a0`, reference
`0x14856fcf6d8`, time1636449, native pause[1,0], health1, flags81,
cameraMode4, saveState0. No temporary helper DLL remains. All trial hooks were
reverted; stopped prior observer scripts were unloaded and the empty attached
Frida host was stopped. Final entry-byte guards, paused clock, full health,
and both persistent game/SteamVR processes were verified after cleanup.
Do not reuse earlier
fixture RVAs against the new candidate: resolve its matching PDB first.

## Historical investigation (earlier captures)

Requested: with personal weapons holstered, grip a mounted turret's handles,
move them to aim, and fire with right trigger. Dustin also reports that current
hand collision prevents reaching the turret. No turret implementation or
candidate has been installed. The accepted focus/hurt candidate remains intact
on `codex/legacy-misc-fixes`. Dustin reported the focus fix works well.

## Preserved live session

Ordinary Steam Metro PID 45632 remains running at the Frontline turret.
Dustin authorized a short native-control capture and pausing, but no restart.
Leave the session in place. At capture closeout, native time remained 1328217
and health was 1.0; the game is paused. No locomotion or firing was injected.
All external observers and the attached Frida host were removed. SteamVR and
the game remain running. No source, installed DLL, or personal setting changed
during this investigation. The current branch's other WIP predates this task.

Work was preserved after Dustin reported only 5% of his five-hour usage window
remaining. He was told that leaving this game paused avoids returning to the
turret. Closing it may require returning from the existing checkpoint.

## Save boundary — do not claim an exact turret checkpoint

The native console accepted `gamesave codex_turret_capture_20261107`, including
during one short unpaused capture. Its engine save state is 3. No named save
file appeared, and all pre-capture Documents/Local Metro files still hash-match.
The save request is pending/unresolved, not a verified checkpoint. Do not clear
native save state or issue overlapping requests without tracing the consumer.
It may need to finish when normal gameplay resumes.

The existing Frontline autosave was copied to the ignored directory
`Builds/turret-grab-20261107/checkpoint-before-turret/2033_auto_save`.
Source timestamp: November 7, 10:18:02 Central, before the turret video at about
10:19. SHA-256:
`13208f207d1486f1222ffeb1139c83c8bc6bf543c34f8223b14a47b4ec9cc181`.
This copy has not been loaded or proved to spawn at the turret. Never overwrite
Dustin's current checkpoint to test it; use an isolated profile when authorized.

## Evidence and next proof

Local evidence root: `Builds/turret-grab-20261107`. The video is 21.8 seconds.
The current installed DLL/PDB/settings were backed up in `baseline` with
`baseline.json`. `profiles-before-native-save.json` records personal file
hashes. `metro-live.bin` is a complete read-only native module snapshot from
this process, with no unreadable pages. Treat captures and extracted game data
as private; do not commit them.

- Native player: `0x208b6cb0900`; native module base `0x7ff671830000`.
  Holster owned/completed flags are both 1. The existing native reference chain
  and instruction guards passed.
- Native controller Start pulses successfully resume/pause. The Windows
  keyboard Escape attempt did not change native time. Both the game-window
  and VR View UI screenshots were black; submitted-eye GPU captures were valid
  and showed the native pause menu. Do not repeat blind keyboard/UI retries.
- A bounded native X pulse reached action 35, with proper press/release, but
  did not mount a turret. This does not establish that the turret is unusable:
  the cached camera was facing away from its stand. No native turret action,
  firing callback, yaw/pitch consumer, or handle transform has been qualified.
- One bounded spatial query used the already-qualified `+8F4D90` API on the
  render thread. `spatial-nearby.json` has 113 records; not every spatial
  interface is a CEntity at -0x10. Do not interpret invalid vtables as objects.
  Exact CStatic validation and name reads produced `nearby-static-models.json`.
- Nearby turret stand: CStatic `0x208b466dac0`, model
  `static/station_props/dshk_podstavki/dshk_podstavka_01`, position
  `(103.20893,30.14139,-17.65758)`. This identifies the stand, not the movable
  gun or the collision shape blocking the hands. The copied native camera
  position is `(105.67050,31.40921,-18.77500)`.
- `archive-turret-paths.json` lists 103 relevant archived assets, including
  `dynamic/wpn/wpn_dshk.model`, `dynamic/wpn/wpn_dshk_bashnya.model`, their meshes,
  and the HUD DSHK skeleton/mesh. Config contains the interaction token
  `mountgun`. Runtime executable strings expose `WEAPON_DSHK`, but its references
  are enum registration, not proof of turret control. Follow the actual entity
  and its native interaction/aim consumer before implementation.

Use the local VR Modding Playbook's native-consumer and ownership approach.
Next: identify the movable gun among the nearby dynamic entities; measure its
handle/pivot transforms, native mount/unmount state, aim limits, and firing
consumer. Trace which existing collision path blocks the hands. Reuse cached
controller/body poses and native gun behavior; preserve hand, weapon, melee,
equipment and character collision outside the qualified interaction. No global
collision bypass or speculative renderer-only turret rotation is authorized by
the evidence.

## Tool continuity

`read_live.py` is a read-only external reader; saved addresses expire on exit.
Module enumeration must retain duplicate names: the process loads both the
game's proxy and System32 `d3d11.dll`. `modules-distinct.json` preserves both.
Choose the proxy by full path before using its PDB addresses. `mod-symbols.json`
contains relevant exact-build PDB RVAs.

Private native probe scripts/logs are under
`Builds/manual-reload-prototype-20261027/turret-*`; IPC was
`control-turret-20261107`. That attachment is ended; do not reuse its Client.
It attached to Dustin's existing game without a kill-on-exit job. No old
simulator launcher or fixture is authorization to replace this session.

Native console ABI: global `+D01E30`, vtable `+BDC250`, queue method 9
`+64AF50`. Gamesave command vtable `+BE10F8`, execute `+2BED0`, forwards the
provided name to engine vtable slot `+110` (`+21A880`). That routine's gates
passed; the request reached engine `+1D90` state 3. See saved instruction flows
before tracing why completion is pending. No native state has been forced.

## November 7 autonomous resume — current evidence

Dustin returned to the turret himself, crouched and paused, then explicitly said
he would be away and authorized control. He additionally requires proper hand
poses rigidly attached to the handles. The old session above ended by user action.
Current ordinary Steam game PID is **40684**, native base `0x7ff671830000`.
Current player is `0x14855ca3ee0`; turret is `0x14859a121a0`, exact native
vtable `+A1CFA0`, visual `dynamic\\wpn\\wpn_dshk`. Do not reuse old addresses.
No turret production code or new build has been deployed yet. Accepted focus
and hurt changes remain the working baseline.

Current private evidence is `Builds/turret-grab-20261107/resume-01` (R1).
Frida host `R1/attach.py` is still attached, without a kill-on-exit job;
its PID is in `R1/attach.pid`. IPC is
`Builds/manual-reload-prototype-20261027/control-turret-resume-20261107`.
Loaded scripts: `native` (bounded Start/Use input), `eyes` (stopped),
`hands` and `aim` (stopped, hooks detached). All later probe scripts were
stopped and unloaded. Unload/stop these before ending the attachment; never
stop Metro or SteamVR merely to clean up a probe.

The game is mounted and paused again with health 1.0. Native time, sampled
twice, is the pause proof; the mod's expected-pause flag can disagree after
injected Start. Latest passive fire-lifetime run contains zero target fire
events after the previous explicit primary release. User position was not
walked or navigated. Native dismount/remount can move the actor to its authored
use position; both use transitions were native operations.

### Confirmed native seams

- Turret `+4C0` is the player's managed entity reference. Player `+F78` is
  the turret reference and `+F90` is FFFF. Require both ownership directions,
  turret primary vtable, model/resource identity, live reference round trips,
  and scene/tracking identity before accepting this as a mounted controller.
- Native aim update `+375270` calls `+375800(turret, playerEuler3)` once per
  update. Substituting the argument with yaw +/-0.035 radians moved the native
  yaw, returned to baseline, and retained native damping and +/-45 degree
  yaw limits (`+6B4`); pitch is `+6BC`, yaw `+6B8`, in degrees. A later
  +0.035 pitch argument probe also changed pitch and returned to its original
  input. Do not write the player's camera angles or rotate only a draw.
- Native action handler `+375980(turret, action, flags, source)` handles
  **primary action 29**, press flag 1/release 2, by calling the turret's
  embedded `+5F0` fire interface slots +40/+48. Their targets are
  `+376E90` / `+376FA0`. Secondary 30 is a native view/zoom behavior,
  not the primary trigger. Direct primary press/release reached the actual
  target's projectile path `+3764C0 -> +28F240 -> +28F570`; muzzle origin and
  direction were captured. `fire-lifetime.json` is the following zero-event
  passive control. Earlier observer `shots` counts mixed **other turrets**;
  always filter the exact receiver, and do not report those totals as ours.
- **Targeted native Use works without headset/crosshair direction.**
  `+235230(turret, &playerManagedReference)` is the normal Use press;
  `+2353A0(turret, &playerManagedReference)` is its release. Both take a
  pointer to a reference cell, not an actor or payload pointer. Invoke on the
  existing native XInput/game input dispatcher, not an arbitrary RPC thread.
  `target-use-control.json` shows press then release after >=150ms native time
  restoring an unmounted gun to flags81, mounted1, four children, full health.
  The native callbacks `+5A8130` and `+375B00` ran afterward from the queued
  interaction, preserving native parent/inventory/camera transitions.
  `mount-trace.json` captured a normal X dismount. A second normal X did not
  remount because head/crosshair targeting changed; the targeted Use restored
  it. Do not repeat crosshair-dependent attempts or call +375B00 directly:
  that callback relies on the native actor attachment already being created.
- Turret `+4B8` points to a managed usable-component reference; its payload
  minus88 is the usable object (vtable +B4D390). Its +198/+1A0 callbacks
  notify the gun's +E80 slot via `+5A8130/+5A8190`. This is not a player ref.
- Native helper `+238DE0(void** destinationReference, CEntity* or null)`
  safely assigns/retains/releases a managed entity reference. Complete flow
  is saved in `flow-238de0.asm`, including null and same-reference cases.
  Prefer its measured ownership protocol to keeping a dangling entity cell
  or implementing the native reference pool release yourself.
- Native direction-to-Euler `+28CBD0(dirAligned16, pitchOut, yawOut)` uses
  yaw=atan2(x,z), pitch=atan2(-y,sqrt(x*x+z*z)). Native `+36B240` gets neutral
  aim via locator **20** (+4B0), flip byte+4B2=0. Native +36BAF0 wraps and
  subtracts neutral minus input; exact flows saved. Native limits and animated
  bone pose remain authoritative for the eventual displayed handle positions.

### Collision and proper pose proof

- `handle-query.json` contains two zero-distance .06-radius native PhysX
  capsule overlap queries at the authored handle grip points, on the existing
  render/input thread under the scene read lock. Both nearest blocking hits
  are **shape `0x1485647e250`, owner `0x14845cdfad8`, exact body vtable
  +BFE8A0, owner+20 reference `0x14856fcf6d8`**, round-tripping to this gun.
  This is the turret's own body, not the stand or a global collision issue.
  The release implementation should use the existing free-hand collision
  query's qualified body reference to discover/cache the turret and exclude
  only that reference while the relevant raw hand is in the handle contact
  volume or gripping. Walls, NPCs and unrelated props must keep their filter.
  No extra per-frame scene query is needed. Static mesh supplement only admits
  CStatic, so this dynamic gun does not require a static-scene global bypass.
- Hash-verified local archive-parser extraction produced the DSHK mesh,
  19-bone gun skeleton, and authored `motions/hud/hand/dshk_idle_front_0.m2`.
  Receipts are `asset-receipt.json`, `hand-motion-receipt.json`; all game data
  is private/ignored. The model uses `dynamic/hud/weapon/dshk/dshk`.
- Bone15=`rotate_gorizontal`, bone16=`rotate_vertical`. Resource+50 skin
  records are 144 bytes: global joint affine, then skinning affine, then an
  additional affine. `measure-grips.py` independently composed bind skeleton
  quaternions and confirmed native bone16 skin = globalJoint * inverseBind
  to **3.72e-8 maximum element error**. Follow **C0 world * actual bone16
  skinning** for the rendered attached hands, not a requested controller pose.
- `decode-authored-pose.py` decodes the first authored M2 key from version15,
  skeleton UID4034360282, 56 bones, with packed quaternion kind5. The local
  reviewed `MetroMotion.cpp` algorithm and native float bits **0x37B507C7**
  establish scale/permutation/sign; header/offset layout also follows native
  byteswap routine +771A70. Source-backed decoding is **static evidence**;
  native decoder comparison / runtime rendered hand acceptance remain open.
  Kind2 constant, kind7 empty scale, kind5 packed quat are the needed kinds.
  Raw chunk9 has 48 animated bones, 3 locator records, no xform tracks;
  swap105 entries, total153 entries. Each bone has rotation/position/scale
  offsets. Entries below swap count are big-endian, the remaining little.
  This applies to payload headers too. `authored-dshk-track-layout.json` is
  the exact layout fixture. Never simply treat all entries as big-endian.
- `authored-grips.png` plots decoded finger chains against actual gun mesh;
  both close around the native rear handles. `measured-grips.json` records
  the geometry-calibrated ControllerHandMount grip points in rest gun chart:
  left(-.07361234,.31557497,-.75367427),
  right(.07363212,.31562935,-.75366579).
  Palm joints are farther apart, +/- .14537; do not use palm origins as the
  physical contact/grab point. The existing audited HandModel mount converts
  palm skinning to the actual grasp point. Use the authored finger palette,
  not the free-hand curl or a frozen open pose.
- `hand-census-coherent.json` is the valid CPU/GPU hand proof: actual21762
  draw, VS79ba9f1ecfaf0ca1/PS e536b13653b5cbdd. CPU human resource+50 second
  affine matches GPU b8 compact palette palm rows51/111 exactly (zero error).
  Human HUD is cached by `WeaponLocomotionNative::cache[0].hud` (proxy PDB
  RVA5FBD90), HUD+8->ref->model, model+8->resource. Human HUD native world
  matrix is +80, column-major. Earlier unqualified `hand-census.json` matched
  static-world draws and is **not hand evidence**.
- All four current hand families use the same 56-bone skeleton. Audited
  mappings: normal-hand-rig.json part1 (12132), rig-inventory/stealth_suit
  part0 (21762), ranger_suit part0 (17784), hud_hand_heavy part0 (21252, 42 compact bones).
  Palette records give exact skeleton_index/base_row. Do not assume compact
  slot equals skeleton index or reuse normal rows on another outfit.
- Native mounting resets the baseline's `sWeaponHolsterOwned/Completed`
  through ScriptedHandPerformanceActive. A narrowly qualified turret context
  must preserve an existing holster lease and route both controller-hand
  rendering / free-hand collision through the ordinary split. Every other
  scripted hand/assembly path must retain its existing behavior. Right fire
  must be allowed only for a qualified gripped native turret, with tracking,
  pause/menu and neutral-trigger rearming, while ordinary holstered weapons
  remain unable to fire. Avoid globally weakening WeaponHolsterSuppressFire.

### Rendering/session caveats and outstanding work

Native rendering initially returned DXGI_STATUS_OCCLUDED (Present TEST), while
simulation still advanced. Raising the already-foreground game did not help;
an explicit Sky focus change to SteamVR Status and back to Metro restored live
rendering. Do not restart either session. SteamVR is in GalaxyXR standby while
the headset is set down; submitted eye captures nevertheless work after focus
recovery. Actual eye images `mounted-live-control-eye-*` show the ceiling
because of the physical headset orientation, not a proven hand placement.

Current copied autosave remains unverified for exact turret spawn. The new
native `gamesave codex_turret_capture_r1_20261107` request also reached state3
without a named file; do not overlap or force-clear save state. No checkpoint
claim is warranted. Baseline hashes/profile copies are preserved in root/R1.

Next: implement a cached native turret manipulation adapter, authored pose
loader/generator and exact family palette mappings; wire early input ownership,
targeted native Use/aim/primary dispatch, narrow collision exception, and both
hand parents/palettes. Build and run meaningful pose/lifecycle checks, then
validate native/runtime behavior before a reversible install. Do not close the
active game merely to deploy; exhaust independent work first if DLL replacement
or runtime validation eventually needs a session handoff.

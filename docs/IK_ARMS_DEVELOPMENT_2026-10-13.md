# C106 right arm disappearance verified resolved (2026-10-15)

Dustin confirmed in his headset that the right arm no longer disappears with the
reported movement. C106 is accepted for this fix. No further capture is needed.
This supersedes the pending headset acceptance below; preserve his active session.

# C106 right sleeve correction pending headset acceptance

Actual C104 hardware poses reproduced 268 right-only dropouts with valid tracking.
Root cause was the shared gun support correction computing R * transpose(R) even
with support inactive. Small legacy anchor scale/shear crossed strict arm parent
and twist gates. C106 uses exact inactive identity and a full inverse plus normalized
rotation for active support. No IK gate or outfit-specific offset was relaxed.
All 471 measured records pass corrected compiled replay; the old path reproduces
263 parent and five twist failures. New support math and existing gun/calibration
suites pass. C106 is installed; headset and two-hand visual acceptance remain pending.
See the top of docs/AI_HANDOFF.md for hashes, evidence, retest and rollback details.

# C104 update (2026-10-15)

Dustin's -5.40 degree common gun pitch is now embedded for users without an
override. Existing absolute saved corrections remain unchanged. The supplied
27-second video confirms a right sleeve dropout while the hand/weapon remain.
Dustin says all outfits are affected; no IK fix is claimed. New private reach
checks did not reproduce it; normal-VR capture is pending. See the current
`docs/AI_HANDOFF.md` for artifact hashes, precise evidence limits and capture.

---

# C103 update: gun frame corrected; IK wrist report awaiting reproduction

C98's gun mounting used weapon-dependent native palm rotations and Dustin
rejected its inconsistent aim. C103 uses named controller aim axes at the
measured grasp point, with one aim-local calibration for the arsenal. See the
C103 section of `docs/AI_HANDOFF.md` for exact artifact hashes, preservation,
private runtime results and limitations; older C98 claims below are superseded.

The accepted C92 IK source/shoulders/outfit fits/watch policy are unchanged.
Tracked private wrist rotations did not reproduce Dustin's right-arm-only
loss. Controlled tracking loss hides the whole hand plus arm. The exact-build
read-only hardware capture is prepared; a real reproduction is still needed.
Do not mark this symptom fixed or change solver limits speculatively.

---

# IK accepted; gun alignment proceeds separately (2026-10-15)

Dustin accepted the C92 IK fit: "The IK feels good now." The pending acceptance
statements below are historical. Work continues on `codex/shared-gun-alignment`
from accepted IK commit `50db42c83365a8298e00f62e21be13d6911d0ebc`.

C98 adds shared gun placement/calibration using the accepted runtime palm. It
retains the C92 solver, outfit fits, shoulders, watch clearance, hand files and
settings. The gun-alignment reminder is paused. See the latest
`docs/AI_HANDOFF.md` and `docs/CONTROLLER_GRIP_ATTACHMENTS_2026-10-12.md` for the
installed gun build, private qualification and pending physical gun check.

---

# C92 checkpoint: prologue shoulder fit and Ranger watch clearance (2026-10-14)

C92 supersedes the C88 installation below. Dustin requested both prologue
shoulders farther back and authorized autonomous game/private-SteamVR work.
Installed on `codex/ik-arms`; headset fit/feel and final IK acceptance remain
pending. Keep the gun-alignment reminder quiet until IK is accepted. No gun
changes were made.

## Final scope and evidence

- `NativeArmSolve.inl`: Opening family adds -0.03 m body depth to both anchors.
  Height, width, shared saved fit and all other outfits retain their values.
  This is the requested outfit fit adjustment, not a change to hand targets,
  controller transforms or native arm lengths. C91 prologue runtime used the
  identical Solve source now built into C92: 155 consistent family3/mask3
  samples, equal shoulder height/depth, maximum requested-depth error 1.37e-8 m.
  Both-eye paired extension review retained both arms and attached shoulders.
- `NativeArmWatch.inl`: only Late/Ranger Spartan watch receives 11.067085 mm
  along its rotating native face normal after the existing forearm mount and
  stretch fit. All casing/display pieces share the existing rigid matrix.
  Other outfits, analog/prologue watches, IK-off and fallback routes are
  unchanged. No searches, resources, physics queries, allocations or temporary
  runtime diagnostics were added; the hot-path addition is a family check and
  three multiply-adds.
- Clearance was measured against the exact 1904-vertex / 6108-index digital
  `timer_detector.model` casing, SHA256
  `7878a88553ae076ca59553c4877abf3e9db98a036faf33cec5d9b25f563a5e09`.
  CPU reconstruction uses actual emitted IK matrices, packed mesh weights,
  inverse binds and stretch axes. Clipping projected casing/sleeve triangle
  pairs required at most 10.700874 mm over 135 current-frame C87 rotation
  samples. One packed coordinate quantum (12/32768 m) supplies contact margin.
  Synthetic lower-segment stretch 2/3 checks required less clearance; these
  analytic checks are not headset qualification.
- Final C92 D6 gameplay rotation and extension captures were reviewed. Exact
  emitted geometry contact results and frame/family/mask guards are summarized
  in `c92-qualified.json`; the tested casing remains outside the sleeve.
  The first extension attempt followed filter suffocation and is explicitly
  excluded; the checkpoint was reloaded for the successful live extension.
  Prior all-outfit/IK-off/math/performance results below belong to C88/C87,
  not a new complete C92 whole-game or AMD qualification.
- Prologue static-pose investigation found a pre-existing legacy hand-mount
  route versus the normalized normal/late route; equal-controller wrist
  targets differ by several cm despite equal native segment lengths. The
  private solver can fully extend prologue arms. A physical bend root cause
  was not proven; Dustin chose the shoulder fit trim. Do not silently change
  accepted hand/gun alignment based on this observation.

## Installation and preservation

Evidence root: `C:/Users/Dustin/.codex/tmp/metro-ik-outfit-fit-20261014/`.
Fresh immediate baseline is **C88**, including the user's latest saves;
`baseline.json` protects 52 paths. `candidates/c88-baseline/` retains exact
DLL/PDB uncompressed. Do not overwrite a later user session from any backup
without preserving its newer state.

- C92 DLL SHA256: `11D03C67DDDD7B48BF36A5A52605AC422C0CAC5C85466633A443CB385E014948`.
- C92 PDB SHA256: `528176692657C445AB7FB9F6647B30E0ED1B72A41A9D679B9AA33D8B681CA011`.
- Release x64, shared/physical/IK enabled, diagnostics disabled. All 88 sealed
  source/build inputs matched before final installation. Build passed with
  existing third-party missing-PDB warnings.
- `c92-final-clean-restored.json` verifies all 52 baseline paths before final
  install; `installed-final.json` verifies DLL/PDB only changed and 50 other
  saves/settings/fit/hand/gun/equipment/rig/global-runtime paths are unchanged.
  The restoration script's legacy `candidate: c84-02` text is stale: its actual
  manifest and restored binary hashes are this fresh C88 baseline.
- Owned Metro PID22612 exited through native Quit. A final mirror capture
  raced process shutdown; PID absence is independently verified in
  `c92-native-quit-verified.json`. Only private runtime PIDs38968/39956/44052
  were stopped after exact executable/start-time checks. Game/private runtime
  are closed; no normal runtime was initially running or started at finish.
- C89's early watch plane estimate was withdrawn and C88 restored. C90 link
  failed from disk exhaustion and was never deployed. C91 qualified only the
  prologue trim. Early analog-casing/bounding-plane estimates do not support
  the final digital watch clearance. Closed intermediate objects, symbols and
  captures were losslessly archived with decoded SHA verification; full BMP
  pixels/header reconstruction is retained where converted to PNG. Current
  candidate and immediate rollback binaries remain available uncompressed.
- Headset guide: `docs/IK_ARMS_TEST_2026-10-14.md`. Local commit only; no push
  or publication. The next meaningful user action is checking prologue full
  extension and Ranger watch readability on the normal headset/runtime.

---

# C88 checkpoint: native outfits and continuous IK (2026-10-14)

This supersedes the C84 checkpoint below. Dustin explicitly authorized autonomous
computer/game/private-SteamVR use while away, and requires each area to retain
its own outfit. C88 is installed on branch `codex/ik-arms`, awaiting physical
headset validation and acceptance. Do not start gun alignment or notify the
gun-alignment reminder until IK is accepted.

## Installed state and preservation

- Release x64 C88 DLL SHA256: `74D9262F9E622D974F9FA5EA1A9A340E595C0BB2A791388468DD09259BB3EF88`.
- PDB: `4850AC681AB4448AE975D3B3C71AB2191600E64ACEEF764357FD085A67578F16`.
- Shared/physical/IK build flags true; temporary diagnostics false. 88 build
  input hashes matched before installation. C88 differs from qualified C87
  solely by Body menu help text: NATIVE OUTFITS / DEFAULT SCALE.
- Exact original C84-02 DLL/PDB and all 52 protected paths are preserved under
  `C:/Users/Dustin/.codex/tmp/metro-ik-full-rigs-20261014/` (called evidence root
  below). `c88-final-check-restored.json` verifies restoration; `installed-final.json`
  verifies only DLL/PDB differ and 50 other paths match. Saves, fit, menu, hand,
  gun, equipment, grab settings, rig and global SteamVR/OpenVR configs preserved.
- Owned Metro PID45004 quit through native menu. Only owned private SteamVR
  PIDs7220/18916/7824 were stopped after exact path/start-time checks; receipt
  `c88-owned-runtime-closed.json`. No normal runtime was initially running; no
  normal runtime started at finish. User apps were left alone.
- Shared fit already saved as `-0.111468792 -0.200684905` metres. Embedded in
  HandArmFit::Default; reset/missing/invalid sidecar uses it. Existing -3 cm menu
  trim remains additional. Sidecar SHA256 unchanged:
  `E296C6BDB1703B9DDF669D697E0A8170D99C5FE63FF1113FAD082820AC02A1DE`.

## Diagnosed causes and final implementation

Old fixed-length reach rejection and undefined 180-degree perpendicular twist
could reject an entire arm. Follow first retains existing anatomical Solve;
when insufficient, it keeps the root on the measured clavicle sphere and scales
arm segments longitudinally to the unchanged wrist target. Positive-affine
skinning is atomic; scale-one retains the rigid path. ContinuousTwist unwraps
valid angles and holds previous/neutral twist at the undefined swing. StablePole
uses a least-parallel body axis only when the existing pole degenerates.

C85 unbounded root-follow failed visual review: shoulder moved 0.648828448 m,
leaving a detached sleeve. It was immediately restored before the C86 anchored
extension implementation. Failed source/build/captures remain in evidence root.
Do not revive that root-shift policy. Extreme simulated reaches can stretch
fabric substantially; headset anatomy/feel is still unqualified.

HandArmFamily descriptors admit only measured exact meshes. All four outfits
share the same measured 56-bone skeleton (SHA256
`e9ec16a851e659e7f3b7428e816b2fc379be8aaf589b00f2c84aecb0c35c2d0d`),
so the existing optional ARM1 binds are reusable. Clothing geometry/materials
always come from the current native outfit, never copied from the normal suit.

| Outfit | Native index count / FNV64 | Palm palette rows |
| --- | --- | --- |
| normal basic_suit | 12132 / 2C4CE141EDE7FAC7 | 51 / 105 |
| post-Armory stealth_suit | 21762 / C6FF578B96246D37 | 51 / 111 |
| Ranger ranger_suit | 17784 / 17EBD84F84E8390F | 57 / 126 |
| prologue hud_hand_heavy | 21252 / 25D0965A8E14E2FA | 54 / 117 |

The heavy_suit asset sharing the prologue count is a different mesh; do not
admit by count alone. Normal paired sleeves retain their existing replay.
Combined outfits replay only measured omitted sleeve ranges within the current
native hand draw scope, with original VB/IB/material/shaders/stereo resources
and a cached 3856-byte bone CB. Per-side/per-frame claims prevent duplicates.
Palm/finger rows, including prologue boundary weights, remain untouched.
Measured upper/forearm/clavicle channels are mapped per outfit. Family/context/
stereo-generation changes invalidate reference/fit/twist/watch caches; normal
hidden candidates do not replace the visible full outfit. Native scripted hand
assembly guards and charger/journal/gamepad/unsupported fallbacks remain.

Spartan watch mounting follows forearm extension as a rigid attachment for
normal/post-Armory/Ranger. Prologue/analog watch routes remain legacy. Hand/gun/
item/controller-parent transforms are not recalibrated here. Default world and
weapon scales and right-handed motion-controller mode remain the qualification
scope. The local optional ARM1 asset is unchanged; missing asset retains old
hands. Release installer/asset-path hardening is still future work.

## Evidence and limits

Evidence root contains family-audit.json, sleeve-range-audit.json,
runtime-qualification.json, default-fit-qualification.json,
performance-qualification.json, c88-source-delta.json, source snapshots and
exact builds/PDBs. Owned BMP captures were losslessly gzip-compressed with
decoded SHA verification and contained paths to avoid filling either drive.
Review sheets label any brightness multiplier; original pixels are preserved.

- Pure tests: 112821 visible reach/twist/default; 93829 native-reference;
  309 fit; 14032 IK; 38250 original reach; 70046 retarget; 130 skinning;
  5344 body; 5964 attachments; 71 eligibility; 27501 rig-data checks passed.
- Actual measured fixture tests: 3017 core stretch/twist/skin; 58103 mapped
  outfit acquire/solve/palette-preservation checks passed.
- Both-eye private reach/rotation reviews: normal C86 544/661 states;
  post-Armory Front Line C87 685/679; Ranger Driving to Sparta 680/685;
  prologue C87 687/683. Each qualifying stream retained family and readyMask3.
  Initial Ranger reach during authored climb/fade was excluded from visual
  qualification; repeat began after normal control returned. Alley was also
  post-Armory, not Ranger. Authored fades/climbs are not rendering failures.
- Embedded fit tested with sidecar absent: 292 states, max error 7.51e-9 m,
  resting shoulder height/depth difference exactly zero. No file recreated;
  original fit restored. Dynamic clavicle movement can differ by hand pose.
- Measured clavicle radius error <=5.05e-8 m; Spartan forearm-watch composition
  error <=9.53e-8 across eligible stretch/rotation streams.
- Holstered both-eye normal check and IK-off legacy control passed. C88 final
  gameplay both eyes and Body help text visually checked. All-body-equipment
  consumption was not rerun; untouched palm/finger/item paths and atomic
  unselected-row checks support preservation, not full gameplay qualification.
- Exact C84/C87 Dead City compact-pose sampled timing: 1074/1077 records,
  scene GPU mean 11.2313/11.0867 ms and p95 13.8197/13.4358 ms; interval p99
  15.8870/16.1771 ms. No clear GPU slowdown, no universal improvement claim.
  Two C84 runs excluded (loading/unsettled scene). Null-profile dropped-frame
  counters do not qualify real headset pacing. No AMD/headset allocation
  profiling claim. Added warm-frame math uses fixed stack and caches, with no
  searches, heap allocations, extra cameras, physics queries or release logs.
- Chapter checks used separate launches. Same-process transitions invalidate
  caches in source but were not separately runtime-qualified. Whole game and
  hardware performance remain unqualified; do not call IK accepted yet.

Next human dependency is headset appearance/feel validation using
`docs/IK_ARMS_TEST_2026-10-14.md`. Preserve any newer testing session before
rollback. No publication authorized or performed.

---

## Current checkpoint 2026-10-14 - C84 temporary shoulder calibration installed

Supersedes C83 installed-state notes below. Dustin says the shoulders still feel
too high and forward and requested temporary calibration. He explicitly chose
direct human testing instead of private SteamVR: prepare the trial and let him
use it. Do not run private tests or close/reset his active session in response
to results. Normal SteamVR PIDs 39464/17472/39988 were left open throughout.

Installed c84-shoulder-fit-02, branch codex/ik-arms (local, no push/publication):
DLL 3AA3B243B14CC0E70E9E2A3C551C58FBE47B8AAC97889F7E9915A2AC30BA3CFC
PDB B37247B24DBE585B1C3BE550922937FBAD8B7C51E8DD8488F643146CBA15739A
Private root C:/Users/Dustin/.codex/tmp/metro-ik-shoulder-calibration-20261014
baseline.json protects 52 paths and preserves immediate C83 rollback, including
fit-file and temporary-file absences. installed-trial.json verifies only DLL/PDB
changed; 50 other protected paths retain their pre-install state. Do not restore
baseline runtime/settings files over later user changes. No game was launched.

VR menu > Body > Shoulder Calibration enables equipment calibration kind 2.
Close menu, release both grips, then hold either grip anywhere and move that
controller up/down or forward/back; both shoulders preview the same translation.
Release commits an atomic sidecar file vr_ik_shoulder_fit.txt. Disable the mode
in Body afterward to resume normal grabs/holstering. Mode is off at startup;
saved personal fit loads once on the input path. Existing height slider is an
additional trim. Reset Body Settings clears the fit and turns IK off. Native
shoulder spacing is unchanged; this is a height/depth fit, not body tracking.

HandArmFit uses frozen acquisition torso axes and tracking-space displacement.
Head motion cannot manufacture a drag offset. One controller owns the drag;
simultaneous grips cannot steal it. A menu, pose/device/recenter/epoch loss or
scripted assembly cancels unsaved preview and requires both grips released.
Existing equipment-calibration ownership blocks holster/equipment/two-hand
grip actions. The equipment/grab calibration mode transitions remain separate.
Atomic fit save failure restores the saved preview; invalid fit file uses zero
personal offset. Sidecar offsets are finite and bounded to +/-0.5 m each.

Arm body inference adds the cached height/depth offset once before composing
shoulders and clavicles. No submitted hand/gun transforms, watch attachment,
equipment layouts, controller profiles, rendering resources or device queries
were changed. Added frame-path work is bounded math and a two-float lock copy;
file I/O occurs only once at load or explicit release/reset, with no diagnostics.

Validation: shipping Release x64 build with IK diagnostics disabled, matching
input and installed binary hashes; 309 /W4 /WX /O2 policy/file checks cover both
hands, yawed torso charts, head-motion invariance, arbitration, tracking/epoch/
menu invalidation, bounds/NaN, strict file parse and precision round-trip.
No live-game, visual/menu or headset correctness is claimed. Source layout
audit moved all nine Body rows above the existing footer; candidate01 compiled
but its bottom reset row overlapped the footer in source coordinates, so it was
never installed. Candidate02 corrects only those row coordinates. User runtime
testing is the next dependency. Do not claim IK complete/accepted yet; keep the
gun-alignment reminder quiet until that condition is met. Guide:
docs/IK_ARMS_TEST_2026-10-14.md.

## Current checkpoint 2026-10-14 - C83 lower shoulders and native sleeve watch installed

This supersedes historical C79 active-state/permission notes below. Dustin
authorized autonomous computer/game/private SteamVR work and clarified that
the watch belongs over the clothes and must follow the forearm, not wrist bend.
C83-01 is installed with IK enabled and shoulder height -3 cm. Body menu now
provides a saved Shoulder Height (cm) control, range -15..15, step 1 cm.
Headset fit/readability acceptance is pending; IK is not release-complete.
Owned Metro/private SteamVR are closed. Do not disturb a later user test session.
Keep gun-alignment-after-ik quiet until IK is completed AND accepted.

Installed DLL 9B68DE725326CFB4FA082F07756D2F97C07F801CC72E00B7D1BA4E70EF93C7CC
PDB 6A410BC079FEA05B20B04D5AB4DFAC9F7226DE477EB4D44448A02C527B47A368
ARM1 asset unchanged: 279FE7166463798FEBDCA9A379F5C473833CF389BE8A35A0732F1114822659CC
Private evidence: C:/Users/Dustin/.codex/tmp/metro-ik-refinement-20261014
Immediate C79 rollback: baseline.json (50 paths), not older baseline-release32.
c83-final-restored.json verifies 50 restored paths before final installation.
installed-c83.json verifies 47 unchanged paths; only DLL/PDB/menu differ.
Menu retains the exact baseline bytes with one new shoulder-height key added.
Saves/calibration/layout/grab sizes/normal SteamVR/gun alignment are preserved.
See docs/IK_ARMS_TEST_2026-10-14.md for the short remaining headset check.

NativeArmWatch pairs the unmodified Spartan casing and native arm reference in
the same frame/context/stereo generation. It caches inverse(native mid-forearm)
* native casing, then composes that attachment with the current solved forearm.
No baked game-derived matrix, guessed clearance or controller-specific offset.
The existing casing/display/child-piece matrix sharing is retained. Analog,
prologue, IK-off and unsupported paths retain the old watch behavior. Legacy
hand-relative calibration is not applied to the IK sleeve mount; its file is
preserved for fallback. Context/generation invalidation clears the cache.
No new GPU readback, device queries, physics queries, cameras, render surfaces,
heap allocation, formatted logging or diagnostics in the per-frame addition.

C80's first hand-relative transfer/clearance experiment visibly floated off the
sleeve. It was rejected and baseline restored immediately, before new tracing.
C81's probe used stale draw ranges and did not capture the mesh; that result is
invalid and is not evidence of an asset/bone mismatch. C82 actual-draw tracing
matched the native timer_detector VB/IB exactly; casing bone slot 1 is identity,
and its instance matrix supplies the native attachment. Eight-pose measured
watch-face/sleeve clearance remained positive (minimum approximately 1.24 mm).
These private probes/assets are not included in C83/public source.

C83 shipping build (MetroIKDiagnostics=false) passed 5964 /W4 /WX attachment
math/invalid-input checks. Both-eye armed eight-stage yaw/pitch/roll/neutral
captures and the holstered neutral pair were reviewed. A loose observer first
reported one composition outlier (max 2.18e-5); its sampling guards did not cover
the complete matrices/metaframes. No runtime code or threshold changed.
A stricter read-only observer rechecked those fields: 871 consistent states,
858 valid current-frame watch states, max composition error 7.77e-8 with the
original 5e-6 threshold. The sampling-race interpretation is an inference;
these CPU reads are not atomic GPU draw proof. Both-eye pixels also passed.
Holstered check: 119 mask-3 states, 117 valid watch comparisons, max error
4.46e-8, holster-owned/free-hand flags both 1. Shoulder delta was -0.03 m.
Menu -3 -> -2 saved and produced 115 valid states at -0.02 m, then restored -3.
IK-off control retained the legacy bare hands/watch. All eight Body rows fit.

All candidate input hashes matched before the sole subsequent source metadata
change: restoring DirectX11.vcxproj's original UTF-8 BOM, XML otherwise byte
identical (c83-project-bom-only.json). No runtime source changes after tests.
Closed captures/build objects are losslessly gzip archived with decoded SHA
verification; original removals are limited to this owned private work folder.
Private source snapshots, rollback, binary candidates and receipts are retained.
Normal suit/default scale/right-handed qualification only; real-headset frame
pacing, other rigs/scales and AMD hardware are not proven by these checks.
Asset working-directory/installer hardening remains future release work.
No gun transform changes, new interaction mechanics, push or publication.

## Current checkpoint 2026-10-14 - first normal-suit IK headset trial installed

Dustin authorized autonomous IK work and private SteamVR/computer use. This
checkpoint supersedes the historical active-session and pause blocks below.
The owned private sessions are closed. C79-01 is installed and ik_arms=1 is
enabled for the first headset trial. IK is NOT accepted or release-complete;
next dependency is Dustin's physical shoulder/elbow fit and frame-pacing review.
See docs/IK_ARMS_TEST_2026-10-14.md. Branch codex/ik-arms; no publication/push.
Keep gun-alignment-after-ik quiet until IK is completed AND accepted. No gun
transform work was performed. The accepted C50 hand alignment remains intact.

Installed c79-ik-default-scale-roundtrip-01:
DLL BF26868F9382DCDDCFD43E6BCFC5EDAEE5EA8C8436B6260F5A19B3DB1EEFB6D5
PDB C6B6675AEB9483D38FC2EE7471B5706DBD32F1576DE7C97045F07F43EC3F9F62
ARM1 asset 279FE7166463798FEBDCA9A379F5C473833CF389BE8A35A0732F1114822659CC
Private root H:/MetroVR-private-work/ik-arms-20261013. installed-c79-test32.json
records the exact installation. baseline-release32.json preserves the accepted
DLL/PDB/settings and all49 protected paths. Restoration verified49 before final
installation, which changes only DLL/PDB/menu settings plus the previously
absent optional asset. Saves/calibration/layout/normal SteamVR remain exact.
Do not overwrite the installation merely because Dustin reports test results.

Public integration now includes NativeArm modules, opt-in MetroIKArms, separate
MetroIKDiagnostics, saved Body-menu switch (factory default off), cached typed
geometry fingerprints, independent IK palette requests, owned compact sleeve
geometry and native tessellation. Existing stereo surfaces/cameras are reused.
Shipping builds have no IK counter writes/capture traces/formatted logging.
Only cuff deformers are edited; palms/fingers and submitted parents are retained.
Normal suit/default weapon and tracking scale/right-handed 6DoF are qualified.
Other rigs/scales and scripted/journal/charger paths retain existing behavior.
Local rig path is still relative to game CWD; installer/path hardening and other
rigs/scales remain future release work. No claim of full-game/AMD qualification.

C77 shipping build qualified menu enable/off, native pair ready1/pairs1, both-eye
armed rotation8 stages, held neutral434 allmask3, independent tracking353 masks
1/2/3, knife pickup/return both hands and right grenade pickup/return. Stock
3/2/0/4 and five syringes unchanged. Right syringe acquisition70 states held0 /
right route4; its sampled view matched IK-off control. Do not overstate syringe
visual coverage or untested charger/journal/fuse actions from this session.
C77->C79 changed only default-scale eligibility/project include. C77 failed
world-scale UI roundtrip: 1 -> 1.05 -> 0.9999999403953552, strict ==1 blocked IK.
Restored49 before repairing. HandArmEligibility admits only eight float epsilons
of arithmetic residue; tracking scale/transforms are not normalized or changed.
71 /W4 /WX checks passed, including bounded UI routes and nondefault/NaN/Inf
rejection. C79 compiled, all82 source hashes matched. Actual game32 negative at
1.0499999523162842 has no IK; return at 0.9999999403953552 shows both arms /mask3,
pair1/ready1. Holstered/recenter375 states:374 mask3, one transition0; epoch
19615->19616. Recenter fixture also opened native pause; Resume and both-eye
captures reviewed afterward. Do not describe read-only samples as atomic draws.

performance28-analysis.json: accepted C50 vs C77, same private runtime and fixed
supersample1, mirror2268x2520, confirmed Dead City. Initial loading-screen timing
samples excluded. Held on/off pairs: median scene GPU12.071 vs11.402 ms and
12.023 vs11.626 ms; p95/p99 stored in receipt. Private measurements suggest
0.4-0.7ms added GPU time, not a real-headset frame-time acceptance result. No
additional D3D device/stress test ran during these paired samples.

Earlier C75 concurrent standalone hardware test returned DXGI_DEVICE_REMOVED
and NVIDIA event153/TDR. Restored49 immediately. Exact baseline and candidate
NativeVisualPass each passed784 standalone hardware checks with Metro closed;
clean candidate also passed784 WARP /W4 /WX. Concurrent cause remains unproven.
C26 startup was killed by SteamVR auto Room Setup (vrserver log explicit Quit
and kill of PID13000), not an observed game crash; restored49, then started the
runtime before Metro. Long session SDK left-role loss recovered with bounded
low-pressure digital activity (wake-left-click then wake-both). No game fix or
normal binding/settings change was made for that private harness condition.

All experiment sources/evidence are preserved. Closed captures/objects and
c71-c75 DLL/PDBs were losslessly SHA-verified and compressed. Their hashes.json
still names originals: decompress before reusing old candidate paths. H capture
receipts lossless-bmp-archive09.jsonl/relocation28.jsonl and candidate/object
receipts record recovery. Later captures are under
C:/Users/Dustin/.codex/tmp/metro-ik-capture-staging28, also losslessly archived.
Temporary-tool path repair is recorded in node-temp-repair24.json. Automatic
approval review blocked deletion of unused EMPTY temp folders (blocked by policy);
those were left in place, with no bypass. No user videos or active apps removed.

Older checkpoint blocks below are historical, not the current state.

## Resumed 2026-10-14 - C75 private menu qualification active

Dustin authorized resuming all IK work and computer/private SteamVR use until
his input is necessary. Do not treat older pause blocks below as current.
No gun transform changes; gun-alignment-after-ik reminder remains pending.

Current owned Metro PID38956: c75-ik-menu-acquisition-readiness-01, DLL
68BC9EAA7ADF89A6CA30F1D8EF56029F697A3D0257E4D7C19EDE673B3C553306;
PDB379ABB3767962D12D3BE34FE4547D15F7BE8E33B220522C03D63F84D921EEA6A.
Private receipts launch-settings23.json/owned-settings23-runtime.json and
NEW baseline-settings23.json preserve today's settings (normal SteamVR
settings differed from yesterday, so never restore yesterday's baseline).
Optional game VisualGestures/arm_rig_normal.bin was originally absent and is
owned by owned-settings23-asset.json. Archive this exact SHA-guarded fixture
before cleanup, then restore_settings23.ps1 -Experiment settings23 -Marker
arm-probe verifies49 protected paths. No PID marker needed for C75.
Public runtime/menu sources currently restored to accepted baseline; C75
integration and source hashes preserved privately on H. Branch codex/ik-arms.

C74-01 compile failed because private tessellation NativeVisualPass header
was not staged; no deploy. C74-02 built, toggled/saved/default-off correctly
but reference rejected64 pairs. Restored exact current49 baseline after
graceful exit (restoration-settings22.json); only DLL/PDB/menu settings changed.
Root SOURCE: UpdateEquipmentBodyFrame resets its snapshot while VRMenu open;
old acquisition counted unavailable torso frames against64 failure budget.
Captured native pair has equal parent/forearms, segment error<=1.23e-6.
C75 gates IK while VRMenu open and defers body-unavailable attempts without
counting rejection. No change to arm dimensions, transform or pole policy.

C75 default-off79 states, no draws. Enable WHILE menu open99 states:
ready0/pairs0/rejections0. Close menu117 states allmask3, firstpair ready1,
pairs1/rejections0/gen50. Armed rotation809 states allmask3, actual parent*
palm skin*bind palm vs IK wrist max1.43691e-7, replay drawdelta2863, all8
stages both eyes reviewed (settings23-armed-sweep01 contact sheets).
Menu-off-again99 states mode0/drawdelta0 (readyMask diagnostic remains stale
when disabled; use mode/draw gate). Shoulder tap .22,-.18,-.08 holstered gun.
Menu re-enable73 holstered states allmask3. Holstered rotation reader/fixture
ACTIVE now, settings23-holstered-sweep01. Do not overlap a second SDK input.

NativeVisualPass private-owned18 header passed784 WARP pixel/stereo/phase
checks. Test compile suppressed only diagnostic local-shadow warning C4456;
remove diagnostics before production header (do not copy temporary traces).
Desktop node_repl cannot start: failed to write kernel assets, path not found;
one retry/reset recovery failed. SDK menu/replay/capture controls work and are
being used instead. No user needed for current qualification.

Private sources arm_request22, geometry_core22, forearm_twist22, geometry23,
owned22, reference_acquire23, HackerContext-settings23, VRMenu-settings22,
build_settings23. Mesh admission now reused once per normal draw rather than
once per split hand range; still audit string-key global matcher cost before
release. Remove file probes/counters/captures; public production integration,
equipment/fallback/performance checks, physical fit and wider rigs remain.
Not user-ready, not IK-complete or accepted. Older blocks below are history.

## Paused at Dustin's request - C73 qualified privately, accepted build restored

2026-10-13. Development is PAUSED. Do not resume game tests or implementation
until Dustin asks. Metro PID32460 exited gracefully via Quit Game. Exact owned
private runtime processes were stopped. restoration-live21.json verifies all
49 protected files against the baseline; only d3d11.dll/PDB needed restoration.
The installed build is Dustin's accepted C50-02; saves, settings, calibration,
body layouts and global OpenVR configuration matched their saved baseline.

Branch codex/ik-arms; latest committed helper/test checkpoint 887f4e1.
Private C73 uses qualified live native hand/sleeve reference and cached ARM1
bind data, with same-acquisition-frame body datum. Reference acquired on its
first pair, ready1/pairs1/rejections0/gen50. Capture-only79 states had mask0
and no replay draw; armed174 states all mask3. Holstered rotation fixture683
states all mask3, wrist agreement max8.9814e-08, replay draw delta2099. Both
eyes reviewed. Tracking392 states:305 mask3/44 mask1/43 mask2, masks match
tracked hands throughout, explicit lost/restored each hand passed. Recenter
235 states all mask3, epochs12305 to12306 without reference reacquisition.
Evidence remains under H:/MetroVR-private-work/ik-arms-20261013/live21-*.

C74 configuration work is PRESERVED, UNBUILT AND UNDEPLOYED. Exact edited menu
files saved as VRMenu-settings22.cpp/.h under that H private directory before
restoring both public menu files to HEAD (clean diff). Private request22,
geometry22, owned22, geometry_core22, forearm_twist22, HackerContext-settings22
and build_settings22 retain the proposed settings-driven/default-off menu
integration. Before resuming: audit those edits, share native geometry
admission and remove release diagnostics; do not deploy the unbuilt files.

Remaining: release integration, equipment regressions, broader rigs/scales,
physical shoulder/elbow fit and comfort, and hardware frame-time qualification.
Only normal suit/default scales/private six-DOF behavior qualified so far.
IK is not complete or installed for user testing. Gun transforms remain legacy;
remind Dustin to improve gun position/rotation after IK is completed and accepted
(existing gun-alignment-after-ik heartbeat). Older blocks below are history.

## C72 restored; live native reference helper and C73 qualification active

C72 cached ARM1/native-current barrier rendered both normal arms in both eyes
armed and holstered. capture79states mask0/draw0; armed174states (172mask3,
2warmup0), drawDelta530; holstered175allmask3/drawDelta536. Observer reads
hand-state/render counters separately, so captures include source-before-hand
and hand-before-flush phases; not an atomic replay record. No stale draw
conclusion from inequality of sampled frame fields.

C72 PID35684 exited gracefully; all49 protected paths restored/verified, only
DLL/PDB changed (restoration-current20.json). External KAT wrist overlay
appeared in mirrors and was preserved without changing its app/settings.

Public HandArmNativeReference.h builds a reference from qualified same-frame
unmodified hand/sleeve palettes and shared parent, checks rigid frames/shared
forearms/segment agreement, and commits only after complete validation.
36,997 independent NumPy matrix/covariance/atomic-rejection checks passed
on historical128pairs and freshC72 128pairs. FreshcaptureSHA
aafe1004e8d5165cbb16925fb615cac1e4e682a45e0d382d2260126cec9e8bdb;
frames15309..15436, rawcurrent/sizes3856/flags0/parentsbyteexact.

Native elbowvectors vary with animation; shoulderpoints agree within~1e-5.
Private C73 uses live source only for retargeting and retains an explicit
stable measured neutral body-space elbow policy. Body shoulder datum is
captured using the SAME acquisition-frame shared torso/view matrix, rather
than inverting a later activation-frame matrix against an old captured pose.
Fit remains inferred, not physical acceptance. Private context/view-generation
invalidation resets reference/fit and per-owner64failurebudget.

C73-live-native-reference-02 compiled;01 failed unqualified Vector include
ordering and was neverdeployed. Source/header restored byteexact. DLL
AE094B06E4A7CE299200C0C674DEE4104B3223A85E332B1378830565E692B6E1;
PDB AA5CF58240DBD208B68499BC2474B19497D00EA83E03598186FB1EB216FA6684.
Owned private PID32460 in startup; launch-live21.json/owned-live21-runtime.json.
Geometry0/deferred1, arm-probe markerNOT created yet. Complete observed
Continue/load transition, create marker, read first acquisition; then enable
rendering only if live pair/reference/fit/capture qualify. No human neededyet.

## ARM1 bind asset loader: static qualification; c72 runtime pending

HandArmRigData.h decodes a1376-byte normal-only authored bind asset with
exact mesh/skeleton source identities, geometry fingerprints, version/layout,
checksum, rigid frames/inverse pairs and anatomical segment agreement.
HandArmRigRuntime.h caches success or failure until explicit invalidation.
No frame file reads/allocations or game-derived arrays in these public helpers.
Tools/prepare_native_arm_runtime.py verifies original sources/decoded geometry
and exact current qualified compact rows before exporting private data.

Native source-derived normal-arm-rig19.bin is H private only, SHA
279fe7166463798febdca9a379f5c473833cf389be8a35a0732f1114822659cc. All five
core binding array groups match old prototype float32 values bit-exact.
Reordered report parts produce identical bytes; altered geometry is rejected.
27,501 C++ decode/caching/malformed checks passed; asset-backed private core
also passes57,581 independent retarget/skin/twist/clavicle oracle checks.
No runtime visual claim from these static checks.

Private c71-ik-cached-arm-bind-asset-01 compiled, never deployed. Core19
reads authored arrays once; historical native reference pose remains private
and must still be replaced by qualified runtime acquisition before release.
Private c72-current-native-sleeve-barrier-01 building: require current native
sleeve admission as well as current hand targets; Stage or final-hand Flush
draws once depending on source order. This prevents stale cached sleeves from
drawing when another mesh/pipeline is active. Adds exact measured HS/DS/GS
guards to existing VS/PS/geometry checks. Runtime verification pending.

Owned completed c51..c70 build objects losslessly gzip-archived775 files,
reclaimed1.981GiB, every decoded SHA verified, DLLs/PDBs/evidence preserved;
receipt H private lossless-object-archive20.jsonl. No active builds archived.
Completed own BMPs lossless archive now includes430 records (plus25+85 after
320 checkpoint), metadata preserves originals. No user captures altered.

## c70 current-hand owned sleeves: private normal-rig runtime qualification

The prior draw-order failure is resolved for both armed and holstered normal
rigs. c70-02 owns exact compact sleeve geometry (38464 VB +13152 IB bytes),
keeps native tessellation/material resources, and prepares render data at the
current hand pass. Current material row/b5 copies replace dependence on native
sleeve submission order. Reuses its own b8 for cuff updates, preserving native
hand buffers; second-eye IK binding follows original hand palette setup.

Holstered: 679 consistent sweep states all mask3, palm target composition max
9.2290709e-8. Armed: 680 states all mask3, max1.3466262e-7, draw delta2096.
Both-eye eight-stage contact sheets reviewed; visible sleeve/cuff continuity.
Settled armed AB02 preserves gun/palm/watch placement off/on/off. Earlier AB01
ran during native story animation and is not an alignment comparison.

Tracking: 384 states, masks3/1/2 exactly match independent validity; both arms
recover after valid-invalid-valid driver checks. Recenter: 293 states, epochs
3884->3885/generations0->1, all mask3. Reach: 586 states, masks3=539/1=47;
at .9m the native fixed-length arm/clavicle cannot reach, so only right sleeve
is omitted and returns on withdrawal. This is a remaining fit/reach limit, not
a complete native-VR comfort acceptance.

Owned PID37516 exited gracefully. All49 protected paths restored/verified
(restoration-owned18.json); only DLL/PDB changed. Public source/header restored
byte-exact; c70-01 compile failure was never deployed. DLL c70-02
A9CED91A61042CF8B41B8A8194F7404A8F9BE0E2C4EFBBABCBAC4A9C4712D906.
Private artifacts H:/MetroVR-private-work/ik-arms-20261013/owned18-*.
Still no release IK feature: physical fit, asset/lifecycle cleanup, equipment,
other rigs/scales and performance/hardware checks remain. Continue authorized
work autonomously. Guns improvement reminder remains deferred until IK accepted.

CURRENT order16 closed/restored49; c69 surface17 observation build passed.
order16 native holstered128pairs allhands(kind1)beforesleeve(kind0), flags0,
instancevalid1 both, expectednativeVS/PS. Rawinstance64bytes exactlyequalwithin
all128pairs INCLUDINGmaterialrow4. ARM armedorderc61was[0,1]; nowoppositeproven.
readonlyorder16-holstered-native01.bin SHA0caf1274c2aea4d16ebdc324e393b5e852ef01b4f1f6fdf5efbfda28bbced991.
Baseline49 restoredonlyDLL/PDB restoration-order16.json. Noarmdraws in order16.
Staticasset+independentnumpy proof: normalCloth1202verts/6576indices usesEXACT8
weightedslots0..7, ALLoverwritten bycurrentIK targets. Thus deform can use owned
identityinstance with currenttargets*inverseBind; no previoushandtarget needed.
owned-sleeve-space-proof17 747644weightedvertexframes, parentcancellationerror0
onrecordednativeparents. This ismath/staticproof only, NOnewrenderer yet. Must
measurenativecbSurface beforeadoptingcache/currenthand materialrow reuse.
c69 adds boundedreadOnlysurface_probe17.inl: SurfaceProbe17::states[2], each
5640bytes,16records352bytes meta16uint/source4Q/nativeparent16float/VSPSDSb5
64byteseach. 30gameframeinterval perkind. phase1armed/2holstered from Hsurface17-
control.txt; noNativebuffer/state/inputwrites, noarm/replaydraws, notrelease.
DLL50A4F3B50807737F4E6F0D0754EE7BA48B52DD76FAB4BF6FBD1EB579B26FFA0D,
PDB46AF9D7DD2D3702102249B21BCB917A7B5C3F25A77F4F29F56424ADCA35CED48.
PublicContext7ABB andPass42DF restoredoriginal afterfullcompile. Nextguarded
private surface17launch, geometry0/deferred0/surface0; loadobservedarmedDeadCity,
surfacecontrol1 thenfreshinspect_surface17.exe PDBsurface17-symbols.txt,
read_surface17.py --pid --phase1 --name fresh; thenholsterobserve,surface2,phase2.
Noarm-probe markerneeded forsurfaceReader. ConfirmCB5stage/parts/constantschanges
before anyrenderer adaptation. Existingnormal armfeature notcomplete; continue
independent work, nohumanneeded. Gun alignment deferredreminderactive.

HISTORICAL CHECKPOINT (superseded):
CURRENT c68 closed/restored49 after armed success and holstered failure.
Compact native acquisition S_OK: compactStep6, vertex38464/index13152, capture5,
frame gate63; mode1 79statesmask0draw0 then mode2+geometry1. Armed sweep622states
allmask3, actualparent*palmskin*bindPalm vsIKwrist max1.2997408238568653e-7;
replaydrawdelta1916,6346solves each. 16bothEyeimages compact15-armed-sweep01,
initialbothEyes clippedwrists, stages0/3/5 examinedcuffsconnected. AsymmetrybareR
alsoappears c58holstered (geometry05 stage0); not by itself newregression.
ControlledSDKoff/on/off identicalneutralfixture compact15-armed-ab01 shows gun
andpalms unchangedwhilecuffs/sleeves connect. Previous between-session/early
capture gunorientationdifferences are NOT evidence of IKchangingguns.
Holstered nativegrip tap succeeds, candidatefails:59statesmask0,Stage63 andstages
advancecurrentframes butFlushframe/ArmGeometryframe stayold, attempts/solvesflat.
Disabled0, gracefulownedexit, restoration-compact15 all49onlyDLL/PDB. No tracking/
reach qualification yet, no release IK. Suspect nativeordering orhandparentgate,
NOT proven until freshholstered ArmProbe trace. Do not simplyrelaxframeguards.
Next reuse exactc68 (no rebuild) freshprivate order16 session, controls1/geometry0.
LoadobservedarmedDeadCity thenholsterBEFOREcreatingPIDarm-probe marker; ArmProbe
state mustremainemptyuntilholstered. Freshinspect_buffertrace13 PDBorder16-symbols,
read_arm_probe16.py 256x4304rawrecords validatesc68hash/exe. nativeorder/parents/raw
palettes identify scheduling. Need autonomousworkcontinue, no humaninputneeded.
SDKclient18 adds onlyone neutralfixture; client19 AB3stages togglesownHcontrols
withRAIIoffcleanup, posezero/griptrigger0, exactNull+simdriverguards retained.
PublicContext7ABB andPass42DF baseline restoredaftercompile; VRPoseoptionaltracking
metadata anddocs remainuncommitted. Gunalignment deferredreminderstillactive.

HISTORICAL CHECKPOINT (superseded):
CURRENT c67 closed/restored49; c68 corrected compact acquisition fullbuildpassed.
IMPORTANT correction: normal-geometry-fnv01 bytes51616 is COMBINED13152index+
38464vertex bytes; min0/max1201 prove1202vertices x32. c67 guard usedcombinedsize
asvertexsize, rejectedcompactStep14=2 beforehash/remap/create. Noarm/replaydraws.
Deferred0 immediate; restoredonlyDLL/PDB, all49verified restoration-compact14.json.
arm_deferred15.inl changes exact measuredsize38464 only; no otherguard relaxed.
c68 DLL2447322B2055CF4D6F7DC2516FB56A17CBF2B30B7DC207E443995DF4F0FBC55B,
PDB1BDD1919B40966FB0D61A828C3C4EB3E86FA6EE42E06A4A4A8141533F839A9C9.
Context7ABB andPass42DF publicoriginal restoredaftercompile. Freshprivate runtime
launch next, mode1captureonly geometry0, freshPIDmarkerafterarmedDeadCityobserved.
inspect_buffertrace13.exe freshPDB compact15-symbols.txt; observe_compact15.py.
Then compactstep6/FNV/nativecapturestep5/stages+qualified prerequisite; onlythen
mode2+geometry1 and immediatebothEyevisualinspection. Still autonomousworkneeded.

HISTORICAL CHECKPOINT (superseded):
## c66 exact buffer failure; c67 compact acquisition prepared

c66 recorded79 consistent capture-only states, mask0/draw0. Exact native sleeve
VB:91980800 bytes, DEFAULT, VERTEX_BUFFER only, no CPU/Misc/structure flags;
IB21390336 DEFAULT INDEX_BUFFER only. Canonical/context/VB/IB devices identical.
Capture stage201 and E_INVALIDARG prove the whole-VB clone exceeds the existing
64MiB cap. No guard relaxed. Session gracefully exited; all49 protected paths
restored/verified, only DLL/PDB changed (`restoration-buffertrace13.json`).
Main menu resumed Dead City after OS focus and fresh observed Continue/loading
prompts; actual snowy hall/Bourbon/gun confirmed. Prior intro-movie/mainmenu
anomaly left all save/config hashes unchanged before exit.

c67 full build passed. DLL2A0F65768993DBECA3829C8015FB4943D93ABB2088212CCA6E1484B2DC99E605,
PDB27D600FE363C9AF56F4B95117A32C1D8FDF019BBFE92D340197B1558CC7B5CA6.
`arm_deferred14.inl` performs two bounded one-shot native geometry reads;
checks current owners/offsets/ranges, exact51616-byte vertex span, FNV
284370619E3D2907 BEFORE remapping indices. Builds private immutable compact
VB/IB using existing CaptureOverrides, zero start/base, unchanged index ordering
and vertex attributes. Existing 64MiB clone policy unchanged. Native VS signature
has no SV_VertexID, HS uses control-point inputs; instanceID remains0.
All acquisition/pipeline changes remain private H artifacts. Public Context and
Pass source restored byte-exact after build. Next mode1 acquisition counters,
then mode2 arm/hand and both-eye visual qualification only if capture succeeds.
Static/build success is not runtime/visual proof. No human input needed.

c65 owned session exited gracefully; all49 restored/verified, onlyDLL/PDB
changed (`restoration-tessellation12.json`). c66 full build passed, unchanged
capture policies plus one-shot VB/IB descriptor and device-ownership trace.
DLL2AC4C259E57B178FA6C44E7B1040E133AEE6639940DAC1B4AC39A33FC6959A7B,
PDB684A25B8610A2FD4815F57E1963D2FE50CE6146A205C3A7315DC27B7E9CB9DE3.
Public HackerContext and NativeVisualPass restored byte-exact. Capture-only tests
next; no native resource write or arm/replay draw enabled. Shader/topology checks
remain as measured in c64. Determine exact failed buffer/range guard before any
adaptation. No human input needed; continue authorized autonomous IK work.

## c65 tessellation admission passed; buffer acquisition rejected

119 consistent capture-only states: gates3, arm targets/draws0, captureStep12=2,
HRESULT80070057 E_INVALIDARG. Native HS/DS/topology validation passed; acquisition
failed before current geometry buffers and private instance were complete.
Render mode never enabled. Deferred control0 immediately; bounded exact buffer
shape/device-ownership trace prepared next. Do not weaken guards or change
pipeline topology before this identifies the failing input. Original hand/gun
rendering remained baseline in observation mode. No human participation needed.

c65 full build passed. DLL59003DB09E5D84250E54DAEBDE9C61E13D50D9489C267B67494608FBDE807711,
PDB7347E08AF05C742C2AD4419CB8EF164DC23CDDD58908400035195D8D71A9898C.
Capture-only runtime qualification pending. Public headers/sources byte-exact
restored. c64 was verified twice; second verification inadvertently overwrote
first restoration receipt. Exact first tool output preserved separately in
`restoration-pipeline11-first-transcript.json`, explicitly marked recovered.
Reusable restore helper now preserves all older receipts with fresh reverify names.

c64 owned session closed gracefully. All49 baseline paths verified/restored,
only DLL/PDB changed (`restoration-pipeline11.json`). c65 private replay extension
retains native3-control-point topology, original HS/DS, reflected DS cb1/5,
texture0 and sampler1. DS material reuses the owned PS material clone when the
native SRV identities match, otherwise owns its own exact snapshot. DS gets the
same per-eye projection packet as VS, and current DS surface constants are copied
into private buffers. Default existing VS/PS passes remain unchanged. Public
header/HackerContext must be restored byte-exact after compile. No render mode
or public source integration before runtime capture/stereo guards and visuals.

## c64 scoped native pipeline measured; tessellation required

One-shot Pipeline11 frame26398, sequence2, checksum e4a78ca680f823ac verified,
payload SHA fdfdf691ec1102d99de7472a730fb7e7fd0edd6bdeb5a2239fbcec3a07e693ce.
Native and tracked shaders/buffers match exactly. Topology35 is3-control-point
patchlist, VS79BA9F1ECFAF0CA1, PSBC31139F95CF5B4C, HS8BF3CC0AC76E07C4,
DS5F26ACBF2EE1482C, GSnull. Own rejection tag365hex; helper VS/PS-only contract
rejects an ACTIVE tessellated sleeve pipeline. This is not stale state. No arm
or replay draws enabled. Exact shader reflection: HS uses no resources; DS uses
cb1/5, texture0(bump), sampler1. VS uses cb1/5/8; PS cb1/5, textures0/1/2, sampler1.

Next preserve native hull/domain topology and shader resources in a private
owned replay state, with DS per-eye camera packet and current surface constants.
Capture/validate before enabling same-frame deferred sleeve draws; never just
clear native tessellation or alter video settings. Arm/hand target transforms,
material row and caller bindings remain authoritative. Release/performance,
independent tracking/reach, body contact bounds still require qualification.
Primary pipeline reference: https://learn.microsoft.com/en-us/windows/win32/direct3d11/direct3d-11-advanced-stages-tessellation

c64 full build passed. DLL5969BBF4F08E24F07DECF08BBA5300F3C2228EE352F276C363CC5E5C9A8953FA,
PDB175C8B2885D8F82FD13DE9596694FC5CBD507E5401A02ACC4985AE0FD41588E2.
Pipeline11 one-shot payload280bytes (frame/topology/tag, actual+tracked shader
pointers/hashes, buffer identities and IA formats/strides/offsets), sequence and
checksum. All native context queries are acquisition-only. No policy adaptation
or arm/replay draw enabled. Public original sources restored byte-exact.

## c63 identified hull/domain rejection; c64 topology/identity probe pending

c63 DLL63133516816501DB4CD5A8E3D3DE66327C8012E27F01E27E277D05F0082E67CC,
PDB1F38BEA61E5AC6434BDFB5C70AF79840C7F0FABADCFEADFE85A0A6C4457FA426.
79 consistent observation states, arm targets/draws0. Global acquisition tag365hex
is the native Pass's first guard: hull+domain bound, geometry stage null. Texture
shape belongs to a different native material acquisition and is not evidence of
a sleeve texture failure. Need exact sleeve-scoped tag/primitive topology and
actual-vs-tracked VS/PS/HS/DS/GS/buffers before adapting. Do not assume bound stages
are inactive. Deferred control0, graceful exit and all49 restored/verified; only
DLL/PDB changed (`restoration-trace10.json`). c64 adds one-shot pipeline metadata,
consistent sequence/checksum and immediate per-sleeve rejection tag. No policy
change, IK/replay rendering or game resource write. Public sources restored
byte-exact after build. No human input needed; continue independent engineering.

## c62 capture rejection; c63 observation trace pending

158 consistent capture-only states: readyMask0, draw count0; stage gates3,
capture HRESULT80004001 (E_NOTIMPL), qualified0. Current palette/parent/camera
admission passed but existing NativeVisualReplay::Pass rejected acquisition.
Deferred control set0, graceful owned cleanup, all49 protected paths verified,
only DLL/PDB restored (`restoration-deferred09.json`). Do not enable render mode.
c63 adds bounded acquisition rejection tags and exact failed texture descriptor
if applicable; rendering stays off and capture guards unchanged. Find the exact
unsupported native input before choosing any adaptation. No human step needed.

201 owned raw BMPs archived losslessly with byte-exact decompressed SHA256 checks
(`lossless-bmp-archive09.jsonl`); ~2.81GiB reclaimed on H. PNGs retained. No baseline,
source, private rig, user video or verified build was removed.

## c62 capture-only deferred native sleeve qualification pending

Private c62 DLL F8799DDECE331E308066E7C6F1DDE48E766F13D35892AEFE1916268A004BB8C3,
PDB D4F642CEAD393FD412C6C2EE70D0EF7852481A1FE291CBCF1B33B25AF4A9B05F.
Full build passed; public HackerContext and NativeVisualPass restored byte-exact.
`deferred09-control=1` observes only; `geometry06-control=0` leaves hand geometry
unchanged. The private pass captures only audited normal sleeve shader resources,
reuses existing stereo MRT/depth surfaces, snapshots the native 64-byte instance,
3856-byte palette and both camera packets, and copies current surface constants
into already-owned buffers. No native resource writes or submitted draws in mode1.
Mode2 may be tested only after capture/late stereo validation succeeds. It rebases
one shared current-frame arm solve onto the stored sleeve palette/parent and draws
only audited side ranges. Runtime qualification is pending. No release/performance
acceptance follows from the full compile.

## c61 endpoint success, sleeve-order failure restored

691 consistent recorded states all had readyMask3. Both arms solved 2165 times;
left/right cuff updates 2165/4330. Actual submitted parent times native palm skin
times bind palm matches the recorded IK wrist within 1e-6. No gun-parent changes.
However both-eye images show missing sleeves: the native sleeve draw precedes
hands in all 128 captured paired frames, when new same-frame arm targets have not
yet been computed. The independent path cannot require completed hand targets at
that earlier draw. This is a runtime failure despite passing endpoint/math tests.
Control set0 immediately; owned game exited gracefully; all49 protected paths
restored/verified, only DLL/PDB changed (`restoration-geometry08.json`).

Next investigate deferred native sleeve rendering after current-frame hands.
VS79BA9F1ECFAF0CA1 reflection uses cb1/5/8; PSBC31139F95CF5B4C uses cb1/5,
textures0/1/2 and sampler1, writes3 MRTs. Preserve palettes, original material row,
per-eye camera/outputs/depth, all caller state and per-side ranges; no prior-frame
hand target fallback. Tracking/reach, release feature and performance still pending.

## c60 measured armed parent; c61 pending runtime qualification

The c60 bounded observation measured 64 current CPU-shadow parents transformed
by the exact compute dispatch parameters against the completed GPU output.
All source/CPU/GPU guards passed; maximum absolute difference 2.9802322388e-8,
rotation and material payload exact, 24 distinct rounded GPU parents. Capture
frames 54953..56843 are game counters, not compositor mirror counters. This does
not claim exhaustive temporal controller coverage. Receipt and analysis are
private `parent07-analysis.json`, `arm-parent-touch6001.bin/.json`.
The owned session exited gracefully; all 49 protected paths verified, only
DLL/PDB restored (`restoration-parent07.json`).

c61 mirrors that measured current transform in the existing GPU branch only
when the private arm feature is enabled. GPU rendering is unchanged. DLL
94B70904858A2F5CFEBB212E62E11D294B70EE5ED306F5D052DA2CFC7B00D5BE,
PDB 99230170EB78C9DA3EEFA12F483FAA97A972C13DBCA98D91E0F5C4699FB4DC0B.
Public HackerContext restored byte-exact after full build. Armed visuals,
independent tracking/reach, release caching/assets/settings and performance
remain pending. Do not treat this private build as user acceptance.

# IK arms development

Work is active on `codex/ik-arms`, from user-accepted hand commits
6c94a90/d64746b and acceptance checkpoint 09afb9f. Dustin authorized unattended
computer, game and private SteamVR use until his participation is required.
Do not stop solely for optional hardware data. No publication is authorized.

## Independent-side bridge: armed-parent acquisition failed and restored

Private core06 caches immutable native reference frames once. It solves one side
from that side's actual submitted parent and actual current palm skin/bind,
applies twist independently, and only rewrites selected forearm skin rows.
57,581 controls pass source recovery, per-side skin/twist isolation, atomic
failures and the measured clavicle reach cases. The cached torso getter gained
optional tracking-validity bits from the same snapshot; no extra input poll.
The sleeve's exact right/left index halves allow one side to render independently,
while both-ready still uses the original full draw. Armed custom palettes have
explicit save/bind/restore at both eyes in the private prototype.

c59 armed runtime FAILED the endpoint-publication gate: 778 consistent records
only reach masks0/1; right attempts and solves stay0. The captured right parent
was published only by the CPU substitution branch, whereas the normal armed
hand uses the existing GPU compute branch. The strict same-frame check prevents
using the stale parent. Left attempts/solves match2397 at recording end, which
does not qualify right-arm rendering or the feature overall.
`geometry06-armed-failure01.json` preserves this root cause and next evidence.
The candidate was disabled immediately; Metro exited gracefully and its exact
owned runtime stopped. `restoration-geometry06.json` verifies all49 protected
paths restored to c50 (only DLL/PDB differed). No nearby pose adjustment was made.

Next compare `ApplyWeaponParamsCPU` against the actual completed compute output
for the armed hand using a bounded private observation and the already-existing
64-byte weapon staging buffer. The next c60 probe has no IK rendering hooks,
does not write gun parents/palettes/inputs, and performs at most64 readbacks,
spaced30 game frames apart. It must never enter a release/performance build.
Publication into the missing branch remains pending that measurement.

## Measured neutral reference and shared torso bridge

Private c57 replaces the bind T-pose bend reference with measured native c54
frame12147. Both parts have matching parents/shared channels; upper/lower lengths
agree with the audited rig. The source palm relative to the recovered lower
frame is measured from that same paired hand palette, rather than borrowed from
the bind wrist. Fifteen independently rotated/translated native chains recover
their original channels and shared cuff targets; 135 independent Rodrigues cases
pass 23,912 checks against this reference, including wrap and invalid-history gates.
Candidate DLL `37D82227D8C1DAA6558E5F5E2A79A355355F17FEA1B633767D125020F32CE056`.
The private replay recorded786 consistent completed states during the sweep and
16 both-eye images. Inspected neutral/roll images show downward elbow bend and
connected cuffs/watch. The fixture holds the HandModel origin; its anatomical
wrist offset rotates with it. Recorded position/upper variation also includes
expired/default stimulus transitions; it is not a fixed anatomical-wrist test.
These results still use asymmetric diagnostic shoulders, not a physical torso fit.
`restoration-geometry04.json` verifies all49 protected paths after graceful exit
and exact owned-runtime shutdown; only accepted c50 DLL/PDB required restoration.

Offline exact normal sleeve topology has no cross-side vertices/triangles:
right indices0..3287 and left3288..6575. The private side-range receipt preserves
mesh/stream hashes. Independent per-side rendering remains unqualified.

`GetEquipmentBodyVisualTransform` includes the saved charger's placement and
cannot anchor shoulders directly. `HandArmBodyFrame.h` and the new unused cached
`GetArmBodyFrameHeadRelative` adapter expose the existing inferred torso heading
independently of item layouts. No new orientation owner, device polling or searches
are added. 5,344 pure checks cover independently projected points, head yaw/pitch/
roll, torso yaw, different origins, world scale and atomic invalid-frame rejection.
The adapter compiles in full DX11 c58 and has a bounded private runtime check:
781/781 recorded same-frame states complete; body-local shoulders stay fixed,
the body-to-view shoulder residual is1.0876e-8, and the head-body frame is rigid.
The experiment symmetrizes the audited bind half-width (.1849787357) and infers
centre height/depth by converting the measured native shoulder midpoint through
the actual view/body chart at the first valid frame. This produced Y=-.14407076,
Z=-.022907915 on the private fixture; it is an inferred default, not wearer anatomy.
Sixteen both-eye images show connected cuffs/watch with this common torso frame.
195 recenter samples stay complete as generation0->1 and body epoch4374->4375;
the adapter clears twist before solving the changed epoch, but no transient
invalid-history interval was sampled. Stationary null-HMD tests do not qualify
physical head motion, shoulder comfort or performance.
Candidate c58 DLL `CB7148686A5B9D00A797A4F84D89550EBAC22134D0E9D55ACA01A309E1042109`.
`restoration-geometry05.json` verifies49 protected paths after graceful private
exit and exact owned-runtime shutdown; only DLL/PDB restored to accepted c50.
All3 audited HUD skeletons have a neck root but no head/camera bone; they do not
measure an eye-to-neck offset. Physical shoulder positions remain inferred unless
calibrated. Continue independent implementation; no human currently needed.

The next pure reach helper uses the audited clavicle segment to move the shoulder
only when the two-link arm is outside its reach annulus. It preserves clavicle
length and selects the nearest feasible shoulder; the tracked wrist never moves.
2,000 independent sphere-circle comparisons exposed387 strict two-link clamps
from roundoff <=4.4409e-16 at the exact reach boundary. A coordinate-scaled IEEE
precision inset resolves that coupled boundary without a pose calibration or
limb stretch. 38,250 checks cover coupled non-clamping solves, nearest shoulders,
minimum reach, unreachable targets and atomic invalid input. Runtime/per-side
skin integration remains pending; do not infer visible reach acceptance.

## Forearm pronation and tracking recovery checkpoint

Private c56 (DLL `0B93123B4A835D06A7EC5D1A5A77815AB1D94D4CC3CDECAB2E817CD5A80BE270`)
projects wrist residual onto the solved lower-arm axis, unwraps per-side angles,
and distributes twist by measured joint distance along that segment. This is an
explicit linear policy, not a claim about native animation coefficients. Shared
cuff targets preserve upper targets and leave palm/finger rows unchanged.
54 independent Rodrigues controls pass 9,575 checks including ambiguous
half-turn handling, invalid history, pivots and atomic rejection.
Sixteen both-eye rotation images remain private; inspected cuffs stay connected.
`geometry03-touch-lifecycle01.json` contains 1,079 consistent completed states;
its sampled angles do not establish temporal coverage of every image stage.
`geometry03-recenter01.json` records generation 0 -> 1, history clearing and
recovery (196 samples, 59 invalid histories, 137 completed targets).

The old simulator rejected tracking commands before changing tracking; that
attempt does not count as tracking qualification. A new private Touch driver
adds independently leased validity (<=1 second, automatically restores valid),
without changing pose/input leases or device connectivity. Policy tests pass,
and the SDK observes valid/invalid/valid for each connected controller.
`geometry03-tracking04-analysis.json` records 392 consistent game states, 307
completed targets, two invalid intervals with history cleared, recovery after
each, and both cuff counters advancing. The SDK fixture derives neutral palm
poses from the actual HandModel component; it never guesses controller offsets.

Both c56 sessions exited gracefully. Exact owned runtimes stopped; markers were
archived. `restoration-geometry03.json` and `restoration-tracking04.json` verify
all 49 fresh protected paths; only DLL/PDB needed restoration to accepted c50.
Temporary rendering source remains private and the original source is restored.
No normal game/runtime settings or saves were changed. These tests qualify the
fixed-reference normal empty-hand fixture, not natural shoulders, armed arms,
other rigs, scaling, physical comfort, performance, or all-controller support.
Independent work continues with torso/shoulder and elbow placement; no human
participation is currently needed.

## Verified baseline and experiment boundary

Accepted hand candidate: c50-controller-palm-menu-axes-02, DLL
`8914DA8B0967A321F629B80C9C2FF6A3F82A05B65AD1C63E2D99108B073D73DF`.
Fresh 49-path baseline and source archive at 09afb9f are preserved under
`H:/MetroVR-private-work/ik-arms-20261013`. This captures current saves/settings
after Dustin's acceptance, rather than restoring older pre-test files.

The previously developed `HandArmIK.h` is geometry only. It does not bind the
native sleeves or provide shoulder/torso placement. Neither new foundation below
is currently wired into production rendering. Accepted hands and guns stay intact.
Temporary diagnostic source is private on H: and removed byte-exact after builds.

Playbook routes read: HAND-021, coherent-arm-pivots/hinge-versus-twist, and the
torso endpoint-is-not-the-mesh/shoulder/efficient-IK sections. Endpoint agreement
alone does not qualify weighted sleeve deformation. No Ghidra/RenderDoc/CE tools
are exposed in this session; existing bounded offline and CPU draw observers are
the available fallback, not evidence that a native evaluator does not exist.

## Native evaluator leads and actual draw contract

Bounded flow from the real 0x24bd30 prologue resolves 2,709 bytes, 27 calls and
all direct reachable branches (native-attach-flow01). The earlier unwind region
at 0x24bd3c is a fragment. The loc_ik_attach branch resolves an attachment name
through skeleton tables, retrieves a bone transform, composes a parent and returns
a transform. It is not a proven tracked-target setter. ik_chains/ik_locks_ex
remain loader/evaluator leads; no guessed native function has been called.

Private c51 palette observer DLL
`BD35AFADE6C4F154F7A6BC376A88F77F586D6133A821BF1A9B12ADC16CC8794E`
records a maximum of 256 rows at actual admitted arm/hand draws. The hidden sleeve
requests the existing Unmap CPU palette copy; no new GPU readback, render resource,
input, instance or bone write is performed by this observer.

Live Dead City `arm-draw-touch5101.bin` contains 128 paired frames 16018..16145,
6576-index native sleeves and 12132-index hands. Raw palettes are current and
3,856 bytes; both native instance parents and all four shared forearm bones agree
exactly. Reconstructed child translations differ from the audited asset by at
most 9.20e-7 native units; direct segment lengths also match within 2e-6.
VS 79BA9F1ECFAF0CA1 is shared; sleeves PS BC31139F95CF5B4C and hands
PS 32B3ADE9DE302235 distinguish the captured parts. This is stronger than an
index-count-only identification, but not a complete owner proof for all scenes.

The normal rig has upper/lower lengths approximately .34107/.27870 native units.
Four weighted twist channels per side carry the sleeves; two also carry the cuffs
in the hand mesh with different compact palette rows. Native twist midpoint
rotations differ from their root; uniform rigid rotation is insufficient.
Live gun animation places left/right shoulders asymmetrically. Copying those
positions as a permanent VR torso calibration would inherit weapon animation.
Shoulder ownership and neutral head/neck placement still require qualification.

c51 exited gracefully through Pause/Quit. Its exact owned null-HMD runtime was
stopped. Marker was archived; restoration-probe01.json verifies all fresh 49
paths and restores the accepted c50-02 binaries. Only DLL/PDB required restoration.

## Measured rig export and skinning foundation

`Tools/prepare_native_arm_rig.py` exports measured bind/inverse-bind frames,
segment lengths, hinge-relative twist positions and each part's compact palette
rows. It rejects malformed/non-rigid/cyclic binds and ambiguous row identities;
generated game-derived output stays private. It supplies no guessed twist weights
or shoulder calibration. The focused synthetic decoder controls pass.

`HandArmSkinning.h` applies supplied joint targets as
`skin = targetGlobal * inverseBindGlobal`. It stages at most 16 channels before
changing any row, rejects invalid/duplicate/out-of-bounds channels, and preserves
unselected palette bytes. There is no allocation, input enumeration, graphics
resource, physics query or global search. A future paired sleeve/hand consumer
must supply one shared joint target through each part's measured row mapping.

The focused C++ test passes 130 boundary controls, or 87,433 checks including
90 independent NumPy cases from actual native palettes/binds across both parts.
These tests do not prove runtime skin appearance or an IK integration. New solver
and exporter tools are saved independently of runtime integration.

## Active sleeve isolation experiment

c52-ik-arm-weight-isolation-01 is a private diagnostic, DLL
`4230FEE322A013F420B3FE5EFE3DA7E314E288EB9DC508C98BE585B46388A54A`,
PDB `6CF63ECD26D50694C56D1B777F32417E8E6430B79E996B3AF47A68F7BB279287`.
It reveals only the observed normal sleeve shader/count/layout path, retaining
native instances and skin. Stages 1..8 perturb one measured weighted joint by
.6 radians around its live longitudinal axis/pivot. This is a discriminating
variable, not an anatomical correction or release candidate. It reuses the
existing private left-hand palette buffer with exact-size validation and restores
the original b8 binding after both eyes. Native hand/gun placement is unchanged.

Private control: H:/MetroVR-private-work/ik-arms-20261013/isolation-control.txt,
unsigned stage 0..8; other values disable the experiment. It requires the
arm-probe-PID marker to enable CPU capture for the hidden sleeve. Polling and
all diagnostics are private only and must not enter production.
The private Metro PID38988 exited gracefully and its exact owned Touch runtime
was stopped. launch-isolation01.json and owned-isolation01-runtime.json identify
that completed session. All eight stages and unchanged
native control were acknowledged by a read-only stage observer, and both-eye
captures were recorded (isolation01-capture-receipt.json). Actual VR images show
native sleeves and localized deformation of the expected weighted regions;
the right upper-arm contribution is partly outside the FOV. This is weighted
channel evidence, not a complete mesh/IK/shoulder acceptance. The deliberately
unchanged native sleeve placement does not join the controller-anchored hands.

Native app-window images and the OpenVR mirror showed different scenes during
startup. Repeated Main-window observations were not authoritative for the current
VR load; the mirror eventually reached Dead City and its gameplay continuation.
No protected save changed. Do not call the earlier intro observation a started
new game. isolation-surface-note01.json preserves this observer discrepancy.
All 18 audited rigs were exported offline. Extra direct weighted arm rows are
reported separately: a future adapter must address them or reject that family;
the twist-only normal adapter cannot qualify cinematic/clothing rigs by count.
The marker was archived, and restoration-isolation01.json verifies all 49 fresh
user paths. Only DLL/PDB required restoration; accepted c50-02 is installed again.
No game/private runtime remains. Continue the authorized IK work; no human input
is currently required. The next private experiment is controller-wrist targeting
with measured segment lengths and explicit native shoulder inputs, before the
separate body/torso anchor policy. It is not yet compiled or integrated.

## Remaining implementation gates

c53-ik-wrist-target-observer-01 completed a read-only actual-draw comparison.
DLL `EE40F05D80FDE5F453D0FE1994DD5A9581082B7D286609E0FACD763ADEE6AA46`,
PDB `CF372A5D3BC07B49B21155FE62733609D36DFFA37AF02FDC37B49E0669E1CCE9`.
256 samples (128 per side), frames 23595..25500, had same-frame uploaded palettes,
empty native primary and no recent weapon body. The simplified target
`HeadParent(HandModel, BindFromGrip) * bindPalm`, composed into the submitted
view chart, matches actual `submittedParent * posedPalmSkin * bindPalm`.
Maximum position residual: left 1.693e-7, right 1.335e-7 native units; maximum
rotation coefficient residual: left 2.385e-7, right 1.193e-7. Seven distinct hand-model rotations were recorded: neutral plus +/-0.6 radians
yaw, pitch and roll, each with 15..20 left-side samples. Matrix inspection confirms
all requested orientations. G frame numbers and compositor mirror frame numbers
are different counters; comparing their numeric values had incorrectly suggested
the buffer filled before the sweep. This covers the private orientation sweep,
not physical controller/torso acceptance.
`arm-target-touch5301-analysis.json` and both target/native binary receipts live
under the private IK root. The session PID3040 exited gracefully; its owned
runtime stopped, marker archived, and restoration-target01.json verifies all
49 user paths. Only DLL/PDB needed restoration. Accepted c50-02 is installed.

c54-ik-arm-geometry-01 is now being built privately. Its normal-only adapter
uses explicit live native shoulders/poles, measured segment lengths and the
c53-proven wrist target. It computes one common view-space target per weighted
joint, rebased separately through native sleeve and accepted hand instances.
Only eight sleeve/four cuff rows are modified; palms/fingers remain unchanged.
Unreachable targets reject the entire arm experiment, preserving hands. This is
swing geometry only, with no natural torso/pronation/release acceptance.
Exact normal mesh FNV controls were derived from audited asset streams; the
private draw uses the existing bounded geometry verifier. Public integration
must cache stable identities without per-frame string keys/readback.
Nineteen actual native-pose controls pass native target/skin reconstruction,
shared cuff rebasing through a different parent, exact unselected bytes and
atomic unreachable rejection. Runtime/pixels remain to be measured.

c54 runtime disproved the live-sleeve-before-hand acquisition assumption.
DLL `674A82FB0B6F8265EACDF02790A3145471EA90F0B72A9993C9176DFE6C174548`,
PDB `2BB4843814C1144642E36F9E70C5872EABA5F02D6D457D3012787DD96E6175F2`.
The 128 paired same-frame source records show kind1 hands BEFORE kind0 sleeves,
sharing one b8 buffer which receives different compact palettes. Sleeve solves
run, but both cuff apply counters remain zero: the same-frame gate rejects a
solve that does not exist until after the hand draw. Do not relax this gate or
silently substitute previous-frame joints. Native viewer-visible sleeve checks
are therefore not proof of coherent paired IK. This private hypothesis is being
restored immediately before another experiment.
Next isolate geometry from live palette acquisition: a prepared measured bind
rig and explicit measured diagnostic shoulder/pole inputs can produce one
independent same-frame target before either draw. Natural body-frame anchoring,
pronation and authored-scene policy remain separate qualification gates. Never
promote static native gun-animation shoulders as universal VR torso defaults.

c54 is restored: PID37164 exited gracefully, exact owned private runtime stopped,
marker archived. restoration-geometry01.json verifies all49 fresh user paths;
only DLL/PDB restored to accepted c50-02. Diagnostic source is byte-exact removed.
c55-ik-arm-fixed-geometry-01 is building a private reference-rig geometry test.
An independently prepared bind rig plus explicit measured diagnostic shoulders
creates the shared pose before either draw. geometry02-anchor-evidence.json
identifies the exact c54 source frame and observed shoulder positions. These
fixed view-space anchors are diagnostic inputs, not VR torso defaults. The
reference/pivot tests now also translate both shoulders and endpoints independently
of the source pose and check the resulting complete targets. All19 native cases
pass, including shared cuff rebasing and atomic unreachable rejection.
geometry02-control.txt value1 enables; other values disable within250ms. Unlike
the latched CPU-probe marker, this control actually disables the geometry adapter.
Runtime appearance and natural body/pronation policies remain unqualified.

c55 private geometry now passes the limited connection gate. DLL
`964D41E1C2192E63BAAB2A92890E8D1CC3EB59AF4E3734EC4604549C02BC9821`,
PDB `059B86E87BE9B00E2F69D31787CB6F3B075A162B2553082473CFC07F345CD023`.
Both cuff counters apply in normal empty-hand gameplay (right twice because of
the native split). Sixteen both-eye images cover neutral and +/-0.6 yaw/pitch/roll
at an explicitly reachable private palm fixture, plus raised/forward poses.
Images show sleeves meeting both hands; the accepted watch remains on the wrist.
No pronation distribution is applied yet, so some wrist rotations look stiff.
Private hand-client14 derives raw driver pose from the live HandModel component;
it uses the same exact Null HMD/device guards and <=1000ms leases as client13.
Only stimulus positions changed to palm +/-.15,-.12,-.5 for this geometry test.
396 consistent completed same-frame targets were recorded AFTER the sweep,
not as a complete temporal/orientation sample. geometry02-checkpoint.json records
that scope; no body-fit, release, AMD/NVIDIA or performance acceptance follows.
geometry02-control was set to0 before graceful private-session cleanup.
Next qualify forearm pronation from the wrist residual about the solved lower
axis, explicit distance-based weighting, and per-side continuity/reset policy.
Keep the verified swing/reference/palms and all protected baseline paths intact.

Dustin requested a reminder after completed/accepted IK to improve the guns'
controller position and rotation. The accepted c50 hands did not migrate guns.
Thread heartbeat `gun-alignment-after-ik` is quiet until that completion and
reminds once, then pauses. Gun migration is not part of the current IK experiment.

The next pure bridge, `HandArmRetarget.h`, aligns both anatomical segment frames
from one completed native pose to supplied IK endpoints, moving each pivot and
endpoint together. It preserves segment lengths and rejects clamped tracking
targets rather than moving the accepted hands. Twist extraction explicitly rejects
the ambiguous perpendicular half-turn; unwrapping is supplied separately for a
future per-side cache. 70,046 checks include 2,000 independently forward-built
translated/rotated chains. This bridge is not yet runtime-integrated.

Additional STATIC bone getter flow: 0xA7010 retrieves a cached 48-byte transform
from a 144-byte bone record at receiver+50 when the index is below count byte+89;
other ranges go through evaluation/resource data. 0xA6C20 confirms that cache
consumer. The skeleton accessor 0x6ACE30 reads receiver+100 and tail-dispatches
through virtual slot18. That concrete receiver/interface/target is unresolved;
none has been called. Static cache vocabulary does not establish its runtime
owner, freshness, shoulder datum or a safe native IK target API.

Primary prior art checked directly:
[MGS5VR arm IK](https://github.com/nikamigaming-create/MGS5VR/blob/a51c4b9660f18addc71f06208fcd357d5ad58b15/src/arm_ik.cpp).
Its rig-specific corrective coefficients and shoulder offsets were not copied.

1. Qualify live weighted swing/twist channels and actual mesh identity. Keep
   shared cuff/sleeve targets coherent and palms/fingers/controller contacts fixed.
2. Establish a body-frame shoulder model using measured native rig dimensions,
   explicit inference/calibration, recenter/tracking resets and reach policy.
   Reuse existing pose/body snapshots; do not add another device poll/body-yaw owner.
3. Connect a bounded per-side, once-per-frame solve to the exact normal renderer;
   preserve gamepad, equipment, authored scenes, unsupported rigs and tracking loss.
4. Private replay/visual regression checks, then a physical arm comfort check.
   Extend clothing/prologue/late rigs only from their own audited contracts.
5. Arm-mounted equipment and world collision are later work. No performance,
   all-controller or AMD/NVIDIA acceptance is inferred from pure or null-HMD tests.

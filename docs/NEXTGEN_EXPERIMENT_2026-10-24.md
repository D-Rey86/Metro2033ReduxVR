# Next-Gen experiment — October 24, 2026

## Parked indefinitely — user headset rendering acceptance failed, October 26

Dustin asked to return to Legacy and preserve this experiment for a possible
future return. Do not continue this checklist autonomously. Read
[the current parking/Legacy handoff](HANDOFF_LEGACY_ACTIVE_NEXTGEN_PARKED_2026-10-26.md).
NG55 looked blurry with substantial pop-in/out in Dustin's brief headset test.
Rendering is incomplete. Earlier "core rendering passes" statements below mean
specific historical simulator checks, not successful headset/culling acceptance.
The blur's root cause is unresolved; broader Legacy visibility bypasses are not
fully ported. Those blocking rendering issues take priority if explicitly resumed.
NG56 right-hand work remains saved, unaccepted and not installed.

## NG55 empty-primary lighter checkpoint - October 26

NG55 restores the same independent native lighter path used by C25 when the
primary gun is holstered. The measured type-19 owner and vtable, native
permission method and open/close entries are guarded for the exact Next-Gen
build. Native draw/stow/flick restrictions and animation remain authoritative.
There are no new render resources, searches, physics queries or recurring
logging. Normal `.text` is byte-identical to NG54.

A physical chest/open/body-stow cycle stayed in the completed empty primary
throughout, accepted both native requests and cleared lighter ownership on
closure. A second cycle drew the original gun while the lighter remained out,
then successfully stowed it through its retained standalone ownership. The
cycles passed 518 and 522 actual GPU submissions respectively: one initial
native fallback each, all later desired left poses exact, and all previous
transforms and native metadata matched. Owned flame rendering succeeded
1,006/1,006 and 1,013/1,013 times across the two eyes. Captures show the flame at
the left hand in both eyes with the gun holstered. Native state 3 is idle; its
state label alone did not prove flame visibility, which the later render and
eye captures establish. Journal lighter and free-right-hand parity remain open.

Private receipt:
`Builds/nextgen-experimental-20261024/ng55-empty-lighter-summary.json`.
Recovery to the public NG53 checkpoint is
`Builds/nextgen-experimental-20261024/ng54-baseline`: restore its DLL, PDB,
catalogue and launcher configuration with Metro closed. The NG55 preinstall
folder contains a private NG54 DLL with the earlier NG53 launcher pin, so it is
not a matching public-launcher recovery bundle.

## NG54 native holster checkpoint - October 26

NG54 is the local native-holster adapter checkpoint included by NG55.
Free-right-hand pose/contact parity remains open. The traced Next-Gen request normalizer calls fallback `4E4E90`; commit
`4F5AB0` retains native permission checks and dispatches equipment slot `230`.
An unfiltered empty request triggered 13 automatic gun fallbacks. The same
bounded ownership filter used by C25 held `FFFF/FF` for 47 samples with one
filtered fallback, then restored the original selected gun. Two physical
shoulder cycles each made exactly two commits and finished ready with ownership
cleared. Holding/repressing in the shoulder region did not retrigger. Native
hand submissions and the arm solve continue while empty; right body-contact
publication remains missing. The affected Armory core regression passes, and
normal `.text` is byte-identical to NG53. Evidence:
`Builds/nextgen-experimental-20261024/ng54-holster-summary.json`.

## NG53 lighter checkpoint - October 26

The isolated candidate restores the stored lighter, left chest pickup and body
stowing while a primary gun is equipped. Native action 66 owns the opening,
flame and closing animation. Measured Next-Gen fields replace the Legacy
animation/cache addresses only inside the experimental build.

The native lighter uses a rebased mesh and a nine-row animated palette. Its
750 referenced vertices established the exact weighted centre; 40 independent
animated poses validate that centre against direct vertex skinning. Placement
reuses the accepted C25 centre-pivot calibration, completed left palm, existing
112-byte instance buffer and temporal history. The original native CPU palette
is copied through the existing camera backend; there is no GPU readback or new
per-frame resource/query family. Only the measured flame core/glow shader
aliases enter the existing particle profile gate; smoke and sparks stay excluded.

Two simulator chest/open/stow cycles each recorded 519 qualified submissions:
518 exact left-hand placements, one initial native fallback, and all 519 previous
transforms and native metadata checks matched. Flame successes were 972/972 and
973/973 across the two eyes. Stored rendering passed 839 replays/1,678 eye draws;
838 consecutive history checks matched. Captures show the open lighter and flame
at the left hand in both eyes. The attempted auxiliary-handler observer recorded
no events; native acceptance is supported by actual animation, auxiliary and
lighter-actor states, rather than that counter.

The complete affected Armory regression passed 426 camera frames, 1,487 arm
submissions/2,974 eye draws, 6,037 watch records/12,074 eye draws, 1,488 contact
samples, three mask parts and native mask equip/remove. The known eight native
watch history discontinuities match the accepted baseline. The first invocation
selected an early mask-cycle completion marker and omitted later observers;
the corrected run completed the final 30-second regression marker.

Both experimental and normal Release builds pass. Normal `.text` has unchanged
size and function layouts; a relocation/source-line audit leaves no unresolved
instruction differences. It is not byte-identical. The original Steam C25 files,
saves and settings pass all 66 protection checks. Physical-headset and integrated
performance acceptance, journal placement, empty-primary use and other outfit
lighter variants remain open. Private evidence is indexed by
`Builds/nextgen-experimental-20261024/ng53-lighter-summary.json`.

Recovery to NG52 is `Builds/nextgen-experimental-20261024/ng53-preinstall`.
Restore its DLL, PDB, catalogue and launcher configuration with Metro closed.
The separate Legacy shortcut remains available.

Work in progress on `codex/nextgen-experimental`, forked from `e615f7b`.
This is not a release or a completed Next-Gen port. Nothing has been published.

## Completion checklist — fixed C25 feature scope, October 26

The endpoint is a usable experimental Next-Gen port of the existing C25 mod,
installed with reversible recovery and easy Legacy switching. This is a finite
port, not an open-ended investigation. Missing features remain explicitly open;
passing a subset does not complete the port. Optional improvements are separate.

- [x] Separate experimental branch, game copies, profiles, backups and Legacy
  switching. Regular Steam C25 remains unchanged.
- [ ] Stereo/head tracking and the existing UI/settings flows. Core rendering
  passes; remaining UI parity still needs its specific acceptance checks.
- [ ] Existing firearm families: tracked placement, firing origin/aim, collision,
  transitions and weapon behavior. Normal-firearm paths pass; Helsing remains.
- [ ] Normal, Armory, Ranger and opening hands/clothing/watch, including collision
  and withdrawal. NG50 rendering/contact publication passes all four; positive
  frozen-hand positive contact and withdrawal now pass all four measured paths.
  Final integrated regression and physical-headset acceptance remain open.
- [x] Native flashlight and night-vision gesture controls in the measured saves.
- [ ] Existing holster/either-free-hand rules, equipment placement and physical
  mask/filter, healing syringe, lighter, charger and pneumatic pump. NG50 mask
  pickup/equip/removal passes all four outfits. NG51b syringe pickup/return and
  deliberate body injection pass with the left hand. Its opposite-hand target
  and right-hand pickup remain part of the shared-hand port; other equipment
  remains open. NG52 adds the measured left-hand filter pickup/return,
  insertion/twist, native replacement and inventory-time readout.
  NG53 adds the stored lighter, left chest pickup, native opening/stowing,
  measured animated centre-pivot placement and owned stereo flame. NG55 also verifies empty-primary use and drawing a gun with the lighter
  retained. Journal and free-right-hand parity remain open.
- [ ] Native head-aimed throwing, inventory/counts, preparation, fuse/lighter
  ignition, release, return and cancellation behavior.
- [ ] Physical melee knife, native damage, scenery/NPC filtering and accepted
  gesture/re-arm/withdrawal behavior from C25.
- [ ] Existing analog-watch/Survival behavior. The measured prototype is parked;
  use suitable saves when available rather than campaign progression.
- [ ] Final regression/performance checks, clean runtime handoff, installed build
  and launcher agreement, local source checkpoint and concise recovery notes.

Validation uses the available saved scenes, relevant ownership/cancellation
controls and specific measured regression cases. Repeat checks only to resolve
a failure, changed implementation or material uncertainty. Report unsupported
or unavailable coverage explicitly; do not present simulator checks as headset
acceptance. Once the checklist passes, hand over the result and stop this task.

## Isolation and recovery

- Regular Steam directory: `H:/Games/Steam/steamapps/common/Metro 2033 Redux`.
  Its game and mod files have not been replaced by this experiment.
- Experimental copy: `D:/Metro2033VR-Experiments/NextGen`.
- Independent legacy copy: `D:/Metro2033VR-Experiments/Legacy`.
  Official legacy depots 286691/8372779298760126532 and
  286692/8868237258019440096 were downloaded using the signed-in Steam client.
  All 49 native files were verified after copying. The accepted C25 mod and
  required assets were added separately.
- Personal saves/settings and the original mod have hash-verified backups under
  `Builds/nextgen-experimental-20261024/baseline`, indexed by `baseline.json`.
- Each autonomous run uses cloned Documents/AppData profiles. A private Frida
  startup helper redirects the shell-folder and native file accesses before
  gameplay. The helper is diagnostic tooling, not part of the released mod.
- SteamVR testing uses a child-only `VR_PATHREG_OVERRIDE`, isolated settings,
  null HMD, and the existing MetroSim controllers. The global runtime selection
  is not changed. Shut down the owned private simulator before normal VR use.

## Exact executable identities

| Build | SHA-256 | PE timestamp / image size |
| --- | --- | --- |
| Legacy 1.0.0.3 | `183EF65212E351C55A2832C3F3C8B04616B153697913D33B1E27683163F14E15` | `5411A479` / `13CA000` |
| Installed Next-Gen 1.0.0.4 | `7C35095F27BEAB83B31914029ECA0DA07991BBA8630EC12BA97EEC43FFC60C38` | `6ADB4A67` / `15A9000` |

The normal build retains its legacy behavior. Experimental code requires
`/p:MetroNextGenExperimental=true` and the exact Next-Gen executable identity.
The executable hash is cached once, with no recurring file reads or scans.

## Proven rendering failures and changes

1. C25 runs Next-Gen in cinema mode: the deferred scene binds **four** color
   targets plus depth. Legacy binds three. A bounded live render-target census
   established the difference. The experimental scene detector recognizes four.
2. Native front-end state moved to manager global `FBD7A8`. Its vtable slot
   `128` selects `208A50`; state bytes `138/139` retain current/previous modes.
   Static writer flow and live startup/menu/gameplay transitions agree.
3. Leaving cinema exposed severe right-eye lighting corruption. Disabling only
   single-pass folding for a bounded diagnostic restored the conventional eye.
   The diagnostic restored the original function after capturing its result.
4. Most Next-Gen pixel shaders omit RDEF. `D3DReflect` still succeeds, but the
   resource table is empty. The mod incorrectly cached a sampled-texture mask
   of zero, allowing post passes to fold while reading left-eye scene textures.
   `DxbcResourceSlots.h` reads executable resource declarations once at shader
   creation. Unsupported/malformed programs retain the conservative mask.

The parser matched Direct3D disassembly for all **613** captured pixel shaders.
The self-contained compiler/disassembler test also checks original and stripped
SM4.0/4.1/5.0 shaders, typed/raw/structured resources, high slots, and bounds.

Candidate NG03 (`404E154DBEFB2745B68671C2D2D73052F8A71D4F5EC412A36EBCEBE1ED1D3E80`)
renders the Lost Tunnels checkpoint cleanly in both captured eyes. This is
simulator rendering evidence, not physical-headset or complete gameplay approval.
NG01/NG02 are rejected intermediate candidates. NG03 is the first rendering
checkpoint and must be preserved before further native-hook experiments.

## Native investigation still in progress

Read-only traces matched the candidate player chain to the actual look-update
argument on all 120 observed calls. Player global `FBD820`, resolver `4D7B0`,
look update `275D90`, angular update `953480`; yaw/pitch caller returns
`9532DD`/`95345D` retain pending fields `F4C`/`F48`. Native input slots are
`284360`/`283B90`, and the native manager predicate is `6C2A80`.

These findings do not authorize a blanket RVA shift. Camera generation,
ownership, command credits, collision, gameplay-state detection, equipment
actions, and changed shader identities still require explicit tracing and
validation. Native camera construction has changed/inlined portions of the
legacy flow. Do not bypass ownership gates or force gameplay true to make
equipment appear.

Private evidence, binaries, captures, scripts, and receipts are under
`Builds/nextgen-experimental-20261024`. Game binaries and captured proprietary
shader programs must remain local and excluded from Git.

## HUD identity checkpoint (NG05)

Only two unambiguous executable-program/signature matches are aliased: the
magazine icon VS/PS. The comparison excludes RDEF/STAT/container differences;
all captured legacy programs and the larger legacy assembly corpus corroborate
these identities. Broad shader aliases were rejected because some programs
have multiple legacy metadata identities.

NG05 stayed gameplay-inactive in the front end and until the native ammo HUD
appeared in Lost Tunnels after bounded fire/reload input. It then activated
through the existing HUD marker, without writing the latch. Both eye captures
remain clean. The ordinary startup-menu UI classifier is still unported, so
this is not complete gameplay compatibility.

## Profile isolation verification

A baseline recheck caught an earlier original user.cfg write; all personal saves
were unchanged. The exact original config was restored from its verified backup.
The launcher now also redirects native NT file opens/queries and rename buffers.
Read-only ANSI and direct NtCreateFile controls resolve to the private profile.
A subsequent NG03 control reached Lost Tunnels and exited normally with every
original save/settings hash matching the backup. Steam launch metadata changed
normally and was not rolled back. Recheck originals after subsequent runs.

## Native camera checkpoint (NG06)

The exact-build experiment now ports the native look/body input predicates,
forced-look and scripted camera/inventory ownership, trade/customize ownership,
and the camera copy/command/replay sidecar. Equipment callers retain the legacy
resolver, so unverified equipment actions are not enabled by this camera port.

Both new view builders are inlined. Their existing frustum calls at returns
6C3893/6C4FEF occur only after complete view/projection/VP writes. A read-only
trace confirmed both producer tuples and the subsequent source-to-buffer copy.
The new observer calls Metro unchanged and publishes only the existing sidecar.
The main-world visibility adapter shares this hook, with exact caller/VP/mask
qualification and the existing matrix-product consistency check.

Live intro traces confirmed camera state 5, owner association, state vtable
B909C0, track field108, and restriction-node vtable BA7528 with matching UI/torch
flags. The private NG06 startup and gameplay test installed all native adapters.
All 64 C++ tests passed, and the release binary audit passed.

A bounded diagnostic supplied exact yaw/pitch rotation matrices at the return
of the existing OpenVR WaitGetPoses call, then detached and restored ordinary
runtime poses. During startup: 659 pose frames and no native rotation credit.
In Lost Tunnels after the native ammo HUD activated gameplay, native yaw/pitch
values followed the input sweep. The initial render-credit acceptance counts
are invalid: the Frida callback inspected EAX while the C++ Boolean result is
only defined in AL. Do not use those counts as proof of valid render credit.
The later command-schema investigation below found an actual replay failure.
Returning to neutral
cleared pitch and left yaw within 3e-9 radians. Both subsequent eye captures
remain clean. This is quantitative synthetic-input evidence, not physical HMD
or compositor reprojection approval. Full motion-controlled weapon/equipment,
startup UI recognition, and remaining native actions are still in progress.

NG06 DLL SHA-256: ADE828F914EF38EC00B6A9099608EC13C8C3B6EB234D789499C77AB64F6A730F.

## UI identity checkpoint (NG07)

NG07 recognized the five additional exact UI sprite/panel/text-vertex program
identities, and separately recognized the changed 512px text pixel program for
UI classification without replacing that program. Native startup-menu exit
then activated gameplay without an ammo-HUD action. The first evaluation
mistook the Continue header above the television for a regression; the
subsequent C25 comparison below corrected that conclusion. The unchanged
candidate was reinstalled and evaluated in runtime eye captures. Chapters,
Options, New Game, Quit Game and Continue are present. Continue and the native
loading prompt reach Lost Tunnels; gameplay=1, HUDConfirmed=0, StartupExitArmed=1
and WorldPlacedUIEverSeen=1 before any fire/reload action. Both gameplay eye
captures retain the baseline's world rendering. Edge bands and changed loading
presentation remain unresolved; this is not full visual acceptance.

NG07 DLL SHA-256: 03501BA89E5282BCA35BBB405DA30A2DC7B8CEC584C22EA1D8B0404558850B1A.
The source patch is now retained; NG06 remains the private rollback build.

The normal (no experimental macro) build of this checkpoint compiled in
separate per-project intermediate folders and passed the binary audit, with
the experimental markers absent. No normal build was installed over C25.

The new camera constant buffer is 512 bytes: previous view/inverse-view and
projection occupy float4 rows22..31. The existing patch changes only current
fields. A live temporal trace shows the previous native view matches prior
frame native views, but jittered projection variants require additional
tracing; ignoring jitter merges distinct native records. Do not use a nearest
matrix or an assumed one-frame transform as a temporal fix.

## UI comparison correction

The preserved official legacy/C25 recovery copy reached its native main menu.
Both runtime eye captures in legacy-recovery-03/menu-left.bmp and menu-right.bmp
show the same Continue header above the television. The earlier NG07 rejection
mistook that accepted presentation for a new defect before completing the
legacy comparison. That observation does not establish a Next-Gen UI regression.
The subsequent unchanged NG07 re-evaluation is described above. No positional
adjustment was made.

## Recovery and temporal tracing follow-up

The official Legacy/C25 copy reached Lost Tunnels through its native menu and
loading prompt in `legacy-recovery-03`; both runtime eyes were captured. Its
desktop mirror can retain movie frames while the headset has reached the menu:
use the runtime captures for diagnosis. The completed recovery run left all
original saves/settings/mod hashes unchanged (only normal Steam appmanifest
launch metadata differs). C25 itself remains byte-identical.

An all-variants camera census disproved a simple previous-frame lookup. The
native writer emits jittered camera records whose previous projection comes
from the previous frame, plus unjittered records whose previous projection
comes from a jittered record in the same frame. Some reconstructed jitter terms
differ by floating-point roundoff. Ignoring jitter or keeping only the latest
variant loses this relationship. Native writer/provenance tracing is still
required; no temporal history approximation has been installed.

Read-only resolution traces in startup and Lost Tunnels confirm native setter
875EB0 receives full-scene calls at 877A44/86312D, quarter-resolution at 8630C8,
and base/menu at 8789B3. Full source globals are FBDF30/34 and base FBDF38/3C;
the setter writes FD7CC0/4. Both 4-second traces observed 240 calls per role.

NG08 tested that address/caller port with the existing first-allocation scaling
path. It activated a 5120x2842 target from native 2560x1421, but startup eye
captures developed large partial-viewport smears. The trial was rejected and
both source and installed DLL restored to NG07 immediately. Its private patch,
binary and capture remain under `ng08-01`/`ng08`. The setter mapping alone is
insufficient: Next-Gen allocation and viewport command relationships require
tracing before another scaling candidate. All original hashes still match
apart from normal Steam launch metadata.

Two local desktop shortcuts now select the separate Legacy/C25 or NextGen copy.
The source launcher is `Tools/launch_metro_isolated.py`; private configs and
profiles are under `D:/Metro2033VR-Experiments`. User shortcuts use the user's
selected runtime, not the autonomous simulator registry. A test config reached
Lost Tunnels, refused a second concurrent launch, and a supervisor-termination
test closed its owned game through the Windows job. The original profile hash
audit passed afterward. Persistent profiles are initialized once from the
verified backups and are not reset on later launches.

A hardware write watch identified the previous-matrix upload: native 81F1E0
transposes uniform IDs61/62/63 (m_V_prev/m_iV_prev/m_P_prev), replayed by
70000017 at return842FA5. Main-world previous-view recording is F5120, called
from83C0EC with sourceFD6DD0. A live trace matched all60 sampled source matrices
to camera-credit slot2 and retained its generation while ownership was invalid
in startup. This provides exact provenance for a future temporal port, rather
than selecting a similar matrix from a frame history. No temporal fix has yet
been implemented.

## Command-schema correction in progress

NG09 implemented a bounded temporal-camera prototype and passed all66 C++ tests,
including34 x64 bridge ABI checks, plus the binary audit. Runtime inspection
found that its current-camera history remained empty while previous-camera
identity did survive. It was immediately reverted in source and installation
to NG07, with `ng09-rejected-temporal.patch` and binary retained privately.

The restored NG07 reproduced the same permanent current-credit failure.
Cold-path interception captured the first rejection: native EFB90 emitted a
correct64-byte view payload with opcode70000015, while the adapter required
legacy70000014. The native Next-Gen replay table independently confirms that
opcode14 is now a48-byte object transform and opcode15 is the64-byte view
matrix, dispatched to the observed camera setter at return842F1E. The earlier
claim that the view opcode was unchanged was incorrect. This is a command-ID
change, not a reason to bypass credit/ownership validation. A separate NG10
schema candidate changes only this exact-build header check; temporal code is
still reverted while that correction is verified.

NG10 schema retry `ng10-schema-02` reached Lost Tunnels. Its command cache
remained failed=0, all three current native camera slots became valid, and a
bounded synthetic yaw/pitch sweep measured 50,300/50,300 accepted render-credit
queries using the correct C++ bool return byte (AL). The injected native yaw
followed -0.2 rad and pitch followed 0.1 rad; both returned to neutral after
659 intercepted pose frames. Left/right runtime eye captures show the world,
with the existing bottom-edge band still unresolved. This establishes the
command-header correction in gameplay, not physical-headset acceptance.

The first NG10 attempt crashed inside frida-agent.dll (0xc0000005, RVA133F4A)
while loading. No minidump survived Windows cleanup. The same DLL retry with an
external crash watcher reached gameplay without reproducing that crash. Its
cause is still unresolved; do not attribute it to the camera change or declare
the launcher crash-free. The retry's desktop capture retained earlier menu
frames while runtime eyes advanced to the loading prompt and gameplay; use
current runtime captures and native state together when driving this test.

NG10 DLL SHA256: 2C35B01C081FA462D275D2FF71140D381741387B409033CE2A07682161F4B8F9.

## NG11 temporal camera checkpoint

Reapplying the bounded NG09 prototype on the proven NG10 opcode correction
produced NG11 (F0FEA5206B2FD05610EE31C1E2D194A2E08DACC84F33DC3DCB508E7E3F7532B6).
All66 C++ tests and44-name binary boundary audit passed. `ng11-temporal-01`
reached Lost Tunnels without a crash; exact native identity history filled
all64 records, all usable, previous packet cache failed=0.

A read-only probe compared the actual left/right CPU constant-buffer output
against the exact previous generation's stored view/inverse and asymmetric VR
projection, using the actual native previous jitter. During a bounded yaw/pitch
sweep, all23,640 eligible main-camera updates matched in each eye: view error0,
maximum projection arithmetic difference5.96e-8. There were632 non-main camera
updates excluded by the existing native perspective gate. The earlier ungated
probe counted those intentionally untouched updates as errors; no code was
changed in response. All50,536 render-credit queries returned true using AL.
The662 intercepted poses returned to neutral and all hooks detached.

This adds bounded CPU sidecars and reuses existing eye constant buffers, with
no GPU readback, new render target, camera, physics query, heap history allocation,
or release per-frame logging. Exact identity, epoch, matrix family, capacity,
frame age and conflicting endpoints fail closed. The normal-build path remains
separate; a fresh normal build verification is still pending at this checkpoint.

Both runtime eye captures retain the bottom-edge band seen in NG10. Weapon
instances still use the native112-byte current/previous layout and are not yet
ported to motion-controller transforms. This checkpoint is not release-ready
or physical-headset accepted.

## NG12/NG13 final presentation correction

Read-only NG11 traces establish that PS3afdaec514ded5da / VS7eed8635b82c3210
runs once per frame only at the2560x1440 final presentation target/viewport.
Its last cb_screen upload was made during a2560x1421 scene pass, with inverse
screen size(1/2560,1/1421), and cb10 depth-pixel scale was(1,1). The new final
combine shader samples both normalized scene UVs and integer depth from
SV_Position; it does not have the legacy final single-texture blit contract.
The mismatch extended sampling below the scene. Do not alias its t0 noise
input to the old completed-scene capture path.

NG12 tested an exact pixel-coordinate correction as a private loose shader.
The first trial used the wrong assembly filename suffix and did not load;
`ng12-final-pixels-02` used the correct name and reached Lost Tunnels. Both eyes
lost the repeated bottom rows. NG13 moves that same transformation into the
experimental DLL and removes the loose file. The source contains only the
transformation, not the game's shader program. It runs at shader creation,
uses hex literals to preserve native immediate bits, and leaves unknown build,
hash, program structure or assembler errors untouched. No new constant buffer,
render target, camera or per-frame CPU work is added. The fixed2560x1440 value
is the wrapper's existing presentation contract; headset eye submission still
uses the runtime recommendation.

`ng13-presentation-01` captured the actual shader passed to Direct3D:
original2412bytes, patched2492bytes, CreatePixelShader S_OK. Independent DXBC
instruction comparison found69 of72 native instructions byte-identical; only
the temp declaration and two intended pixel-coordinate instructions changed,
with two instructions added. Startup/menu/gameplay captures have continuous
bottom detail. NG11 gameplay had32 nearly identical bottom rows; NG13 had0
in each eye. Gameplay/native menu states were1/0 and command-cache failed=0.
The normal build and experimental binary audits pass. The fresh normal build
uses unchanged previously verified decompiler/NVAPI static libraries; an initial
reused C:/D: alias PCH was discarded, then the normal sources compiled cleanly
with consistent D: paths. No normal DLL replaced C25.

NG13 DLL SHA256: BBB9995E3BA4B6661EC11503F2566A996E03BB5F223B2FAED47D959D64B79ED4.
Quality/AA variants with different final shader programs still need mapping;
this correction intentionally targets only the measured program.

## Native112-byte instance investigation (no port installed yet)

NG13 traces found the dynamic instance ring is4MiB, with roughly60 discard
and1,273 no-overwrite maps per second. Reading the whole mapped ring per draw
would be wasteful. Static/live tracing instead identified native upload822430:
RCX is the buffer wrapper (D3D buffer at+8), RDX the CPU source, R8 the byte
offset and R9 the byte count. Its observed Map return822489 is followed by a
bounded memcpy of precisely that range and Unmap. A diagnostic observed those
CPU source ranges and reconstructed only the submitted112-byte instances;
it did not alter game data or add GPU queries.

Across ten viewmodel geometry groups in eight stationary frames, every
available predecessor matched the next instance's previous48bytes exactly.
Repeating under a bounded yaw sweep gave69 predecessor matches, maximum
previous difference0 while current matrices changed. The final16bytes are
metadata and must remain intact. Ring offsets change and cannot key history.

The normal12132-index hand's actual native index and vertex ranges were read
once through bounded staging buffers: 12,132 uint16 indices and2,354 vertices
at stride32. Their combined FNV-1a hash is2C4CE141EDE7FAC7, exactly the accepted
HandArmFamily normal geometry fingerprint. Existing anatomical palm indices
therefore have an identified native geometry basis on this build.

The current hand palette header contains integer108 (36*3 rows). Previous
bones start at CB13 float4 row3; the first75 bones matched the prior current
palette at CB8 row1, while unused tail rows75..79 differed. Do not assume all
80 declared bones are populated or use those tail differences as a regression.
Actual per-vertex bone bounds and modified-palette history still need validation
before enabling any frozen/articulated hand path.

An external process-CPU sample of idle Lost Tunnels on NG13 observed600 native
frames in10.00034seconds (59.998fps), total process CPU8,609.375ms, or14.349ms
across all process threads per native frame. This is a single simulator baseline,
not a headset performance claim or a before/after regression result.

NG14 reapplied the unchanged NG08 resolution-setter port on top of NG13's proven
final-pixel correction. Startup still showed large partial-viewport corruption
at a5120x2842 target. This disproves final presentation coordinates as the sole
cause of the scaling failure. The trial was rejected immediately; its owned game
was stopped, source restored to HEAD, and installed DLL hash-verified back to
NG13. The original profile audit still differs only in Steam launch metadata.
Do not adjust another resolution multiplier; native allocation/viewport graph
tracing is required. The NG13 unscaled checkpoint remains the installed fallback.

NG15 tested an exact scene-target viewport correction, including the measured
case where viewport setting precedes target binding. Its four-frame graph fixed
the full-scene viewport mismatches while preserving shadow tiles and quarter
targets, but the large visual corruption remained. The candidate was rejected,
all four changed source files restored to HEAD, and NG13 reinstalled and hashed.
The rejected patch and binary are retained privately for reproduction only.

Read-only reproduction `ng15-resources-01` identified a separate native temporal
resolve mismatch. PS13334c777551a7e1 reads CB10, not the CB2 screen constants
shown in the earlier graph. Its output and all four inputs are5120x2842, while
CB10[0] and[1] still contain reciprocal2560x1421 and integer2560x1421. The shader
uses those values for pixel loads, clamping, history UVs and motion conversion.
CB10[2]/[3] contain native jitter transforms. The output is a ping-pong temporal
texture (format10, misc2050); its previous partner is input t2. Thus changing
CB2 for this pass would not fix its actual inputs. Allocation and native shader
parameter production need a coherent port before another scaling candidate.
The bounded metadata queries added no GPU readback or game-memory writes.

## NG16: native canvas setup

The native temporal parameter producer at +0x86E760 derives input and history
sizes from the full/base canvas globals. The later viewport setter at +0x875EB0
updates neither canvas. Read-only `native-scale-order-03` established that both
device wrapper constructors precede the first native size selector at +0x828970.
The two measured setup callers are +0x82743A and +0x826DDF, each after deriving
a fresh base canvas and before allocating scene resources.

NG16 hooks that selector only on the exact experimental executable and verified
entry bytes. It applies the existing requested VR scale to the base canvas at
those callers, then lets the native selector calculate all dependent sizes.
It does not port the rejected viewport-setter/descriptor-rewrite path. Native
code now requests 5120x2842 textures itself; their actual dimensions agree.
Unknown builds retain the existing path. The normal build excludes the hook.

`ng16-native-scale-01` and `-02` show clean startup, native menu and Lost Tunnels
in the runtime eye captures. The four-frame gameplay graph has no full-scene
viewport mismatches. The temporal pass's output and all four inputs agree with
both CB10 size vectors at 5120x2842. Gameplay/menu state is 1/0 and native camera
command-cache failure is 0. During bounded yaw/pitch motion, all 47,446 render
credit queries returned true in AL; 659 poses completed and returned to neutral.
A separate motion trace checked 6,362 eligible previous-camera updates per eye:
maximum view error 0, projection difference below 5.96e-8, no history misses;
180 non-main updates were excluded by the existing qualification.

Experimental and normal builds compile and both pass the 44-name binary audit.
NG16 DLL SHA256: 8CE1BFD4B830BF1210AAA81976BCE7D9E7D3208258EECDAB57D4F35BB5287129.
The change adds no per-frame searches, queries, resources, or shader patches.
The larger requested canvas naturally has a higher GPU pixel cost. A CPU sample
overlapped a temporary graph probe and is retained as discarded evidence, not
a performance comparison. Its clean repeat encountered the diagnostic crash
described below, so no new uncontaminated CPU comparison is claimed.

## Diagnostic-agent crash investigation

Windows retained full dumps for the earlier PID50696 access violation and the
PID20928 fail-fast during a second diagnostic attachment. Both dumps contain
two separate Frida agent modules. PID20928's exception is C0000409, parameter7.
Offline x64 unwind follows Frida's interceptor transaction commit to its abort
path after code-page patching fails. The sole pending page is 0x7FFCB5800000;
the pending function is +0x408 within that page, which is absent from the dump's
committed memory ranges. This is a diagnostic code-patching failure; it does not
establish a rendering DLL fault. The corresponding
[Frida implementation](https://github.com/frida/frida-gum/blob/17.24.3/gum/guminterceptor.c#L1661)
aborts when its memory patch operation fails.

Secondary Python clients injected separate agents into the already instrumented
process. Subsequent private probes use a request queue serviced by the original
launcher's existing Frida session; they no longer attach another client/agent.
This harness change needs runtime confirmation. The public launcher itself does
not offer that diagnostic queue. A trial with an external startup debugger
exited with code84 before profile access; it is not a stability pass. The normal
launcher is being observed separately without debugger or secondary attachments.
The automatic trial cleanup restored NG13 after each ended run, and original
save/configuration hashes still match (only Steam launch metadata differs).

`ng16-stability-02` subsequently completed a 600-second normal-launcher run,
including menu and Lost Tunnels, without debugger or secondary attachment.
External Toolhelp/ReadProcessMemory measurement confirmed exactly one Frida
agent, 600 native frames in10.00027 seconds, and9,718.75ms process CPU across all
threads (16.198ms per native frame). This is an observed simulator sample, not
a controlled GPU/headset regression comparison. The measurement injects nothing.
All66 C++ tests passed. The post-run original-file audit again differs only in
Steam metadata. NG16 is installed in the isolated NextGen copy and its desktop
launcher's mod hash was updated; C25 remains hash-identical in the legacy copy.

The revised private harness (`session_probe.py` / `session_probe_host.py`)
successfully loaded and unloaded multiple graph/state/layout probes and a full
bounded head sweep through the original launch session. External module
enumeration confirmed one agent. The sweep returned45,964/45,964 valid credits
and660 poses back to neutral. Frida's own module enumeration hides its current
agent, so an empty in-agent inventory is not a zero-agent claim. Original-file
hashes after the run again differ only in Steam metadata.

On NG16, the existing dynamic-shadow table already contains a synced4MiB
instance buffer. Its unordered-map field offsets were verified from PDB type
information (_List+8, list size+16), then read once on the render thread.
The first diagnostic used an incorrect assumed map offset and was discarded;
the corrected capture is `ng16-single-agent-01/shadow-inventory-02`.
The bone snapshot table is empty on this path. Future hand work should reuse
the existing ring shadow and request only the necessary native palettes through
the existing snapshot mechanism; do not add whole-ring copies or GPU readbacks.

The preloaded `ng16-layout-start-01` probe captured two exact seven-element
instance layouts. Both have six R32G32B32A32_FLOAT rows at offsets0..80,
per-instance class and step1. The skinned layout uses `xform0..6` with float
metadata at96; the rigid layout uses `inst0..6` with UINT metadata at96. The
old particle exclusion by `inst` name alone is therefore insufficient for this
build. Keep the new format separate from the legacy matrix registry until all
112-byte submission paths are ready; merely accepting seven elements is unsafe.

Actual normal-hand vertex bytes use bone row indices0,3,...105, including all
36 bones with nonzero weights. The captured VS consumes those indices directly,
current CB8 row+1 and previous CB13 row+3. Previous palette replacement for this
geometry must therefore copy108 rows and preserve the native prefix and unused
tail. `NextGenInstanceFormat.h` models the measured payload, exact descriptor
classification, opaque metadata and bounded palette copy. Its tests bring the
suite to67 passing tests. These helpers do not enable controller rendering yet.

## NG17 native hand reference

The experimental draw observer now requests only the admitted normal hand's
CB8/CB13 snapshots and reuses the existing dynamic instance shadow. It caches
the complete112-byte native instance and the anatomical right palm calculated
with the accepted geometry's row105 and bind frame. It does not publish a
weapon affine or change the submitted instance, palette, or layout registry.

The first trial refused the active material variant, PS01B6069B15E2AE8B. Its
vertex program is the already measured B9ECCDBF5CCE75E3; its motion output uses
the same previous-position contract as PS6F28E47F669B8EFB. The material adds
cube lighting. After restoring NG16, NG17b admits those two exact pixel shaders
with the original geometry fingerprint, native depth range and single-instance
requirements. Unknown variants remain excluded.

`ng17b-native-pose-01/palm-03` independently recomputed the palm from native
CPU upload data and matched480/480 gameplay frames (maximum difference9.19e-8).
All480 cached112-byte instances match their native source bit for bit. The
first requested palette correctly misses until its next upload. Both runtime
eyes remain visually consistent with NG16. A separate external10-second sample
recorded600 frames,59.997FPS and14.661ms process CPU per frame across all threads,
with one Frida agent. This is not a controlled GPU/headset performance claim.
The normal guarded build and the experimental build pass the44-name binary
audit. Controller placement and independent hands are still pending.

## NG18 native-animation assembly placement

NextGen layouts are classified at creation and carry their112-byte contract on
the D3D object. Binding reads that classification separately from the legacy
64-byte registry. The experimental renderer moves the complete native assembly
with the current-frame anatomical palm and cached runtime aim/grip poses. Native
bone animation stays intact. It uses the existing first-eye chart and the exact
inverse of the shared view correction, one112-byte VB for both inline eyes, and
bounded geometry/pass history retaining the rows actually submitted. Native
previous/current row equality, frame continuity and camera/resource epochs
qualify that history; gaps or ambiguous identity retain native placement.

The measured normal gameplay draw order is hand, sleeves, gun, watch and
attachments. A draw arriving before its current-frame hand reference disables
placement for that frame. Native camera ownership gates the pose helper. This
stage deliberately does not publish the legacy aiming/shot/effects affine or
call unported equipment/collision functions. It is a rendering milestone, not
feature parity with C25. Other outfits and independent hands remain pending.

In `ng18-native-rig-01/six-axis-motion-proof`, simultaneous bounded head motion
and all six controller axes produced840/840 matching palm/aim checks, with
maximum palm error1.25e-7 and axis error1.95e-7. All9,240 instance uploads retain
metadata and match the intended transform; all9,229 eligible previous-frame
rows match the actual earlier submission exactly. All18,480 eye draws and9,240
original-buffer restorations match. A one-shot GPU readback matches all112
submitted bytes. The native hand palette's header and108 consumed rows also
match; differences lie only in the unused tail. Native camera credit returned
true in AL for47,568/47,568 queries, with659 head poses returned to neutral.
Three leased controller tracking losses produced73 native-fallback and287
mounted frames; all3,949 history checks, including recovery, matched. Both-eye
captures include neutral, raised, and forward-facing controller fixtures.

Both builds compile and pass the44-name binary audit; all68 C++ tests pass.
NG18 SHA256:81E431C80D8A2AF3511E68B4EB1FB77C7F0191080A8D676D48A1ACC0D03938B2.
Separate external CPU samples each recorded600 frames in10 seconds, but ranged
from13.984 to17.760ms process CPU per native frame. Both samples are retained;
they do not support a controlled headset/GPU performance conclusion.

The palette-cost trace identified an avoidable capture scope: Metro reuses CB8
and CB13 for many objects. Requesting those two handles captured71.73 palettes,
about277KB, per native frame in this scene, while the reference only needs the
normal hand's current palette. The first cost probe used Frida's reserved
invocation property `depth` and failed; it is discarded. The corrected trace
is `palette-copy-work-02`. The next experiment narrows only this new request;
existing readers must keep their established capture behavior. All original
save/configuration/mod hashes still match after NG18; only Steam metadata differs.

## NG20: current-frame hand acquisition before either draw order

NG19 narrowed the new snapshot request to the 108-row current hand palette.
It measured one 3,856-byte copy/frame, but its pose proof found only native
fallback. The candidate and source were restored immediately to verified NG18.
A baseline replay then established that NG18 also falls back in this save:
material sorting submits sleeves before hands. This was an ordering gap, not
proof that NG19's upload filter had regressed placement. NG19 remains rejected.

`ng18-order-02/hand-packet-02` records the complete native command packet at the
first sleeve draw. It already contains opcode19/id17's108 current bone rows,
id18's108-row header, the normal hand's draw ranges and its112-byte instance
offset. That instance is already present in the existing dynamic CPU shadow;
all112 bytes match the later hand draw. Native effect resolution also predicts
exactly the later VS/PS COM pointers (`future-shaders-03`). The native interpreter
at842FD2 advances variable float4 arrays;842D9F consumes the24-byte indexed draw
payload. Triangle count4044 becomes12,132 indices, while packed7340033 means
stride112 and one instance. Native shader selection81EFB0 and81DA9B resolve the
effect permutation to the224-byte shader record; its first two pointers are the
actual VSSetShader/PSSetShader arguments. No native argument or command is changed.

`NextGenViewmodelPacket.h` bounds its read to the native32KiB packet and rejects
unknown/reserved commands, native callbacks, malformed arrays, missing terminators,
multiple matching draws, mixed camera/viewport sections and different geometry
bindings. It requires an exact current-draw identity, declaration6, one normal
hand with2354 vertices, the measured native shader hashes, and the cached normal
mesh fingerprint. The pose reader copies only the needed48-byte palm matrix and
112-byte instance. Acquisition happens once on the first eligible draw/frame;
any failure keeps the whole assembly native. Later draws retain the existing
frozen affine and submitted-history path. This removes the NG-specific CB8/CB13
snapshot requests altogether; other established readers retain their behavior.
No new GPU buffer, query, readback, render surface, logger or object scan was added.

The initial NG20 runtime passed840/840 independent later-hand palm and full-instance
comparisons,840/840 controller/head checks and9,228/9,228 eligible history checks.
Its timed GPU observer stopped during one final draw; `submission-drained` corrects
that observation boundary by waiting for the tracked draw to restore. All2,640
uploads,5,280 eye draws and2,640 restores match. Header and all108 consumed bone
rows match the native CPU source on GPU; only the unused palette tail differs.
Three tracking losses retain3,949/3,949 matching history comparisons.

The clean build NG20c uses separate intermediates for each MSBuild project via
`ng20c-intermediate.props`, avoiding shared project caches and corrupted dependency
PDBs. Its exact SHA256 is
1E59A4E782FC6649F607952A766C775D5800402255910DF1BCB9C03B9F4ECF4A.
`ng20c-packet-reference-01/six-axis-motion-proof` independently repeats840/840 palm,
instance and controller/head checks,9,240/9,240 metadata/current uploads,
9,229/9,229 previous transforms,18,480 eye draws and9,240 restores. Maximum palm
reference error is9.65e-8; pose error6.29e-8, axis error1.81e-7. All27,646 native
camera-credit queries return true in AL;660 bounded head poses return to neutral.
Its drained capture again matches2,640 uploads and restores. Tracking-loss proof
records71 native-fallback and289 mounted frames with3,949/3,949 matching history
comparisons. `palette-scope-02` observes120 frames with zero snapshots or requested
palette handles. The first scope probe used stale data RVAs and is discarded;
all retained addresses are generated from this exact build's PDB.

Both normal and experimental builds compile and pass the44-name release audit;
all69 C++ tests pass, including malformed/ambiguous packet and both-order cases.
External, uninjected CPU samples record600 frames in10 seconds:8.411ms process
CPU/native frame on initial NG20 and9.635ms on NG20c. These are retained observations,
not a controlled GPU/headset comparison. Both-eye forward fixtures were captured
on NG20, but this unlit save is too dark for broad visual acceptance.

The simulator separately exposed legacy-input readiness: its standalone test
initially could not deliver left buttons although raw tracking was valid. After
bounded event/raw-state observations, both role APIs and both-controller input,
axis and automatic-release tests pass. A fresh NG20c game independently observes
both roles correctly. No controller-role override or game-state bypass was added.
All original save/config/mod hashes still match; only normal Steam app metadata
has changed. Rendering remains experimental: firing/aim, equipment, collision,
independent hands and other outfit/shader families are still pending.

## NG21b — normal-firearm aim at the native dispersion boundary

Read-only Next-Gen traces establish `278F40` as the normal firearm's native
spread producer (caller `2A991D`). Its twelve arguments include forward/right
float4 vectors, float spread in argument5, and managed player/weapon references
in arguments8/9. It constructs the random spread basis and calls `279250`, which
forwards to projectile creation `3C3990`. That constructor calls `3C23D0`, stores
the player reference at shot+100 and weapon reference at shot+108, and later
calls native fire wrapper `4E0720`. LIVE ordinary player shots identify the player
by creation argument6; RCX is the projectile manager, not the player. The old
trigger-window/RCX ownership policy is deliberately not carried over.

The new experimental-only installer verifies the exact executable and entry
signature. It changes the admitted local player's forward/right input to the
native spread function. Native origin, homogeneous lanes, spread, parameters,
references and three trailing integers pass through unchanged. Metro still
performs random dispersion, projectile construction, native collision, damage
and hit effects. No hit-point relocation, damage call or legacy fire installer
is enabled. The camera-only resolver remains scoped; the global legacy resolver
is still inert on Next-Gen. Three live ownership checks accept the player and
reject the actual weapon reference and null. An actual NPC firefight is not yet
part of this checkpoint.

NG21 initially mixed a newly sampled head-relative aim with the previous
completed rendered view. A simultaneous head/controller trace measured up to
0.0032594 component disagreement with the completed rendered gun (about0.19deg).
That candidate was stopped and NG20c immediately restored. NG21b instead publishes
one six-float world basis from the exact corrected rig affine and camera actually
submitted for rendering. Publication occurs only after an instance current matrix
matches the mounted result; cold/native history frames cannot authorize aim.
The snapshot includes frame and native-camera epoch under a small SRW lock. Fire
accepts only the current/immediately preceding render frame and matching epoch,
and separately validates current cached controller tracking. It does not mix a
new head sample with an old camera or poll the runtime again.

NG21b SHA256:
`5B7ECAC0C210574EA66BD940E503C93209466990369585C1B221878FF644940B`.
In `ng21b-native-aim-01/aim-motion-01`, six shots during bounded head yaw/pitch and
controller XYZ/yaw/pitch/roll changes all receive the completed rendered basis;
maximum component error1.493e-7. Every preserved argument/float4 lane matches.
All six native projectiles reach the native wrapper; creation-to-consumer ray
error is at most float roundoff, and target-axis error is7.64e-7. The native spread
remains visible as deviation from the incoming controller basis. All29,554 camera
credit queries return ALtrue, and660 temporary head poses return to neutral.
`aim-tracking-loss-01` records three native shots during a700ms leased loss: zero
redirects, identical forward/right and all other inputs, with native hits retained.

`submission-proof` independently retains2,640/2,640 metadata/current uploads,
2,629/2,629 eligible previous transforms,5,280 eye draws,2,640 eye pairs/restores
and exact112-byte GPU instance payload. Bone header+108 used rows match; only
unused palette tail bytes differ. All70 C++ suites pass, including independent
chart/rotation/world-scale checks and invalid basis cases. Both normal and
experimental builds and44-name binary audits pass. External process-only CPU
sampling observes600 native frames/10seconds and11.120ms processCPU/nativeframe;
this is not a controlled headset/GPU performance comparison.

The earlier simulator readiness inference is refined: SteamVR logs prove that
stationary controllers enter standby after about five minutes and lose their
hand roles despite connected/valid raw poses. A bounded physical-pose sweep
restores the right role; a larger bounded left/right sweep restores both. Button
pulses alone did not wake them. No game role fallback or ownership latch was
changed. This explains the discarded initial zero-shot trigger observations.
One later ownership probe also produced no shots with the magazine nearly empty;
a native left-A reload followed by the same proof produced three positive calls.

Native flashlight controls were attempted through the ordinary modifier/D-pad
and F key. Both-eye captures still show a dark tunnel and cannot establish a lit
visual acceptance result. The copied profile currently says gamepad_preset0;
the old input comments refer to preset3, but no new preset or control remap has
been imposed on that unverified basis. A speculative read of player+640 using
legacy camera-vector offsets produced non-camera values and was discarded.

Remaining: tracked hand/muzzle origin and parallax, reticle/aim/effect alignment,
other firearm families (including Helsing), equipment/flashlight controls and
physical equipment, world collision, independent hands, other outfits/shader
quality families, and broad visual/headset acceptance. NG21b is a scoped aiming
checkpoint, not a claim of a complete C25 feature port.

## NG22: native flashlight gesture (2026-10-24 evening)

STATIC comparison of both executables confirms the registered action IDs did
not change: flashlight34, lighter66, nightvision43, equipment popup69 and weapon
popup70. An unused retired comment claiming flashlight70 is not evidence of a
new action map. An isolated bind experiment (`ng21b-native-bind-01`) appended
`bind wpn_light x_dpad_up` to a fresh copied profile; real native callbacks still
received lighter66. That experiment was discarded and the baseline restored.
No such binding is part of the public launcher/profile.

The actual Next-Gen player action is `1E54D0`. It resolves player+1760 through
the native weak-reference helper, checks native restriction function `1EC0B0`,
reads the real light state, calls the torch's E60 virtual, updates the light and
notifies the player. The live torch vtable is A6E848, identity virtual750 is
2D5D0 and E60 is322FF0. The old Legacy E58 slot now returns a constant and cannot
serve as the toggle. `ng21b-equipment-01/native-torch-action` first proved the
native action's state change and a visible beam without writing a light flag.

NG22 adds an experimental-only exact-signature/type guarded call to this native
player action. The existing temporal temple-tap policy and cached tracking/body
snapshot are reused. Its player identity check uses only the scoped camera
resolver. The Next-Gen support exclusion uses the already cached named barrel
and grasp poses plus the existing support volume; it does not fall back to the
old approximate controller tilt. Legacy gesture behavior is retained.

SHA256: `C376C5A1CAD29F77A7479F9D5E9F2BE0F0FCF4AA6CC6AC8BAAF2FA453C7F052C`.
In `ng22-flashlight-02/single-tap-01`, one real bounded simulator grip gesture
produced one native E60 call with enabled1/silent0 and native light bit6 changed
from0 to1. `tracking-and-off-01` first observed no dispatch during a700ms leased
tracking loss, then one fresh single tap produced one enabled0 call and bit6
cleared. The left and right `light-on-*.bmp` captures were visually inspected:
the native beam lights the wall and the mounted gun remains visible. Double-tap
and away-from-head cases produced zero flashlight dispatches/setters in
`suppression-01`; the double-tap nightvision action is still unported, so this
proves only flashlight suppression. No game state/ownership/availability flag
was forced for these tests.

The first NG22 diagnostic hooked the native action entry before its first use,
which changed the bytes that the product deliberately verifies. Its sole gesture
was rejected by that check. The game was stopped and NG21b immediately restored.
A fresh run recorded the pristine signature and observed the downstream native
setter instead; the same unchanged candidate then passed. This is diagnostic
interference, not evidence for weakening the signature check.

All70 C++ suites, normal and experimental Release builds and both44-name binary
audits pass. Original-file audit still matches all saves/config/mod/runtime
files; only Steam's appmanifest metadata differs. Broad headset/performance,
physical equipment, nightvision ownership/availability, other weapons and
tracked muzzle origin remain open.
`pause-suppression-03` also confirms zero gesture/setter calls for a temple tap
while the observed native pause menu is open. An earlier instantaneous Escape
press did not open that menu and was excluded; the real simulator pause chord
did. The subsequent test armed its observer before issuing the bounded input.

## NG23: native night vision (2026-10-24 evening)

The registered Next-Gen equipment action43 enters `4E5B00` through the live
equipment vtable B2D218 slot48. Static tracing established its three-argument
ABI and native inventory, animation, permission-stack and transition guards.
It changes the requested mode only after those guards; native updates perform
the actual transition. NG23 calls that exact, signature-checked boundary from
the existing XInput consumer, draining the existing bounded pending request.
It reuses the scoped camera-player identity and existing gesture/tracking/menu
policy. No equipment flags, health, camera ownership or inventory are forced.
Legacy dispatch remains on its existing path.

SHA256: `06B048CD3A5C5F23304E082AC80677EE74B401AF5A06F24BE600D4BED1B12B30`.
`ng23-nightvision-01/lost-tunnels-double` observed one real gesture dispatch
and native availability rejection (mode255). D6 accepted the action, but the
player died before sustained captures; its death-menu images are excluded
from visual acceptance. These outcomes did not justify bypassing native guards.

In `ng23-layer-nv-01`, Polis provided sustained positive evidence. The probe
folder named `polis-script-suppression` actually records an ACCEPTED action:
camera script ownership does not prohibit native equipment use in the railcar.
One double-tap produced one action43/pressed1 on the input-consumer thread,
zero flashlight calls, requested mode4->1 and entry4->2->1. Both
`polis-nv-on-left.bmp` and `polis-nv-on-right.bmp` were visually inspected and
show the native green night-vision image. `polis-double-off` observed one action,
mode1->4, entry1->3->4, and both `polis-nv-off-*.bmp` show the normal image again.
No diagnostic hook overwrites the verified first24 native bytes.

`polis-pause-suppression` armed before a double-tap and tracking-loss input in
the observed native pause menu: zero pending/equipment/flashlight calls.
After resuming, `polis-tracking-loss-double` sent both grip edges inside a700ms
leased tracking loss, then an away-from-head tap: zero dispatches and mode4
remained unchanged. These use expiring simulator input, not direct native calls.
Normal/experimental Release builds, both44-name release audits and all70 C++
suites pass. The original-file audit still matches saves/config/mod/runtime;
only normal Steam appmanifest metadata differs.

The desktop mirror omits the separate SteamVR UI layer. A read-only OpenVR
overlay capture of `metro2033reduxvr.ui_layer` proved the chapter autosave
warning text is present there. The isolated stock comparison also displayed
the native warning. No speculative dialog visibility fix was made. The VR-layer
capture lacks controller A/B glyphs and the opaque plate; that narrower routing
question remains to be traced. The private RenderDoc startup injection failed
before launch and supplied no frame-capture evidence.

## NG25: retain native front-end dialog quads

NG23's `chapter-confirm-draws` trace established that BeforeDraw suppressed all
240 single-glyph text calls in120 frames and one flat C03E panel per frame.
The read-only source trace identified the text's512x512 font atlas and the
panel's1024x1024 native texture. This was the existing broad main-menu
`count==6` rule, which also admitted those native UI draws.

NG24 was withdrawn and restored to NG23 during investigation. Its first empty
startup backdrop was initially called a regression prematurely: the restored
baseline reproduced that native pre-menu phase too. Separately, exact saved
shader comparison and history identified NG24's proposed replacement pair
061D645498AA9DE7/1B08A6AAFCC23D83 as the watch/icon shader, not a proven chapter
preview. That replacement was rejected. No such target is in NG25.

NG25 changes only the broad six-index suppression: the exact Next-Gen experiment
retains these native UI quads. The distinct existing preview rule and all Legacy
behavior remain unchanged. It adds no texture query, rendering resource or
diagnostic to the product.

SHA256: `B0855A92AA6CBD0F845A941FE0D37A99EE6EDED851EAC78C629AA1012F5DB7E2`.
Normal/experimental Release builds and both44-name release audits pass. All70
C++ suites passed at NG23; this draw-policy-only change adds no pure algorithm.
In `ng25-ui-quads-01/chapter-confirm-draws`, both240 glyph calls and240 C03E panel
calls are retained. `chapter-confirm-overlay.bmp` was visually inspected and
shows warning text, both A/B glyphs, OK/Cancel and the native plate. B cancels
normally; `chapter-overlay.bmp` then has zero alpha throughout. Both chapter eye
captures were inspected for retained screen content. This is scoped dialog
acceptance, not a full world-label stereo-alignment or headset-quality claim.

## Remote Storage isolation correction and recovery

The original file audit covered Documents/AppData saves, configuration, the game
installations and runtime registry. It did **not** cover Steam's separate
the app286690 Remote Storage cache cache. Next-Gen's ISteamRemoteStorage writes
bypassed the game-process file-path redirects. Earlier test runs changed and
uploaded five Steam payloads: `2033_auto_save`, the Lost Tunnels, Polis and D6
chapter `.player` files, and `user.cfg`. The earlier broad save-preservation
wording must be read with this correction. Dustin was informed during the work.

The discovered cache and its metadata were preserved before recovery in the
ignored `steam-remote-discovery-20261024` snapshot. This is a snapshot of the
test-modified state, not a pre-task Steam baseline. The preserved original
Documents/AppData files remained available. The earlier AppData configuration
incident had already been restored byte-for-byte.

The launcher now supplies process-local Remote Storage interfaces 012 and 016,
using the exact Valve SDK 1.32/1.64 Windows ABI. All synchronous file operations
use the profile's private `steam-remote` directory; none is forwarded to Steam.
Cloud flags are false inside this process, and no account/app cloud preference
is changed. Unknown Remote Storage interface versions and unexpected methods
terminate the owned child. Both direct SDK accessors and Metro's dynamic
GetProcAddress path are covered. A 44-check native-call startup selftest covers
both interface versions, byte readback, enumeration, deletion, quota field
widths/guard bytes, traversal rejection and cloud-setting isolation before the
suspended game resumes. Writes flush a new temporary file, then replace the
private destination atomically. No rendering/frame callback is added.

An initial empty offline interface was rejected: refusing FileWrite prevented
the native save migration from retaining copied progress. The private store
preserves the synchronous read/write behavior instead. In
`ng25-private-remote-01`, Next-Gen's own migration exported all27 save payloads.
Each equals its preserved Documents source minus the four-byte trailer; all23
unaffected chapter files also equal Steam's existing cache byte-for-byte. The
migration output was copied into `steam-remote-recovery-candidate` with a SHA256
manifest before further gameplay. No compressed save format was guessed.

The preserved817,610-byte Lost Tunnels autosave migrated to817,606 bytes,
SHA256 `A59F2D635EF5188DF249891534CE9C6D8CB543D076AF706AD280AF2219B01D90`.
Next-Gen FileRead consumed that private payload. Native controller confirmation
advanced its chapter screen into Lost Tunnels gameplay; both eye captures are
saved as `preserved-checkpoint-left/right.bmp`. A missing visible confirmation
prompt had initially delayed that transition. This establishes loading of the
preserved checkpoint, not general feature/visual parity.

After the owned game exited, a one-time recovery tool used the original SDK's
flat API, verified app286690 and the expected Steam account, checked all five
current files against the discovery snapshot and all recovery hashes against
the immutable manifest, then wrote only those five native-exported files. Every
write was read back through Steam's API and compared with the local cache.
All28 cache payloads now equal the native recovery set; the other23 are unchanged.
Steam's cloud log at22:48:23 reports Upload OK for all five and result OK.
This restores the preserved checkpoint/configuration through native migration;
it is not a claim of exact pre-task Steam metadata. Evidence is retained in
`native-migration-recovery-proof.json`, `steam-api-recovery-{preflight,write}.json`
and `steam-remote-recovery-final.json`. The subsequent39-file original audit
retains exact saves/config/mod/runtime files; ordinary Steam appmanifest runtime
metadata can differ. The recovery tool stays private and is not part of a launcher.

ABI sources: [Valve Remote Storage interface016](https://raw.githubusercontent.com/ValveSoftware/Proton/proton_11.0/lsteamclient/steamworks_sdk_164/isteamremotestorage.h),
[interface012](https://raw.githubusercontent.com/ValveSoftware/Proton/proton_11.0/lsteamclient/steamworks_sdk_132/isteamremotestorage.h),
and [flat API declarations](https://raw.githubusercontent.com/ValveSoftware/Proton/proton_11.0/lsteamclient/steamworks_sdk_164/steam_api_flat.h).

The actual public Python launcher was exercised with only its autonomous-test
runtime override added: first run20261025T034922.174973Z (NG25), followed by
20261025T035234.698074Z using the same persistent profile. First-run creation
was atomic; both44-check selftests passed. The first run entered the preserved
checkpoint. All28 private files retained their hashes across the second startup,
which used FileRead rather than reseeding. EULA acceptance persisted; native
marketing telemetry asked again and was denied again. The second run exited
through native Quit/OK and reported process-terminated. Concurrent launch was
rejected by the mutex; deliberately ending the first supervisor also ended its
owned child (process teardown is asynchronous). The real28 Steam cache payloads
remained unchanged throughout these public-launcher runs. The public NG launcher
configuration is pinned to the verified NG25 DLL hash. Only the separate test
configuration contains the private simulator registry override.

The same public launcher also created the separate Legacy profile and launched
the hash-identical C25 DLL (run20261025T035540.667310Z). Both interface selftests
passed. Legacy opened the preserved Documents autosave through redirected file
I/O and entered the checkpoint scene. Both eye captures are retained as
`legacy-public-checkpoint-left/right.bmp`. Its copied calibration in the NullHMD
fixture gives a tilted view, so this is checkpoint/launcher acceptance only,
not a new headset visual-quality claim. The original-file audit retains exact saves/config/mod/runtime files (ordinary
Steam appmanifest runtime metadata can differ), and all28 real Steam cache files
still match the recovery set.

## Independent head-pose fixture for origin measurements

The development controller driver has an opt-in `-HeadsetFixture` build. It
also requires private `forcedDriver=metro_sim`, `driver_metro_sim.enable` and
`enableHeadsetFixture` settings; controller-only builds exclude its HMD code.
It is never installed in the normal SteamVR registry. The display contract is
based on Valve's SDK simplehmd sample, while poses use the existing bounded,
session/sequence-checked control leases. Expiry returns the head to identity.
The existing touch-render-model/analog-grip controller profile is retained.

`headset-fixture-build-02` compiled with /W4 /WX. Its input/pose/tracking policy
tests pass. A fresh `headset-runtime-01` registry loaded MetroSim-HMD-v1;
OpenVR measured the requested(.17,-.12,-.23)m displacement and an exact neutral
position after expiry. The controller-only regression build also compiles and
passes policy tests; its binary contains no MetroSim-HMD-v1 string. This is a
transport/expiry proof, not headset optics, comfort or performance acceptance.
Normal config/registry files still match the preserved baseline.

SteamVR can put this stationary HMD into standby and drop an idle controller's
active role while its raw pose remains valid. The first origin run stopped
before firing on that failed role preflight. A bounded head-motion fixture
changed activity3->1 and restored the role map; arm every measurement only
after checking that positive control. No native gameplay state is forced.

## NG26: match the rendered central-camera translation at firing

The known-good Legacy implementation adds measured camera translation to normal
firearm origins while retaining their native weapon/pellet offsets. It treats
Helsing separately. Next-Gen's producer was traced through294830, the concrete
player's488 virtual (1E1460),261700/478 (261680) and480 (2615A0). The ordinary
pre-fire input at2A9330 matched the native camera record FC1170 exactly in the
four observed local calls. Other weapon receivers used different origins.
Native spread subsequently supplied distinct per-pellet offsets.

NG25 head-motion baseline evidence in `ng25-head-origin-baseline-01` showed
36 local pellets retaining unshifted origins while the rendered camera moved
up to.23452 game units. The fresh typed control in
`ng25-head-origin-control-02/typed-head-control` counted36 local and12 NPC calls;
all NPC arguments/vectors were unchanged. The initial probe mistakenly compared
unused upper padding in32-bit x64 arguments and reported changes. Its typed
comparison was corrected before making a preservation claim. No product fix
was made for that instrumentation error.

NG26 reuses the existing completed-render snapshot and lock. With
`C = V_rendered * inverse(V_native)`, the native camera point is C.translation
in rendered-eye space, and the central rendered camera is -eyeOffset there.
The world translation is `transpose(R_rendered) * (-eyeOffset - C.translation)`.
This avoids subtracting large world coordinates, excludes the eye offset, and
keeps the same camera/frame as the admitted mounted weapon. It adds only that
translation to local native origins, retaining homogeneous lanes, native
weapon/pellet offsets, dispersion/ownership arguments and the game's subsequent
projectile/collision/effect/damage processing. Current tracking, camera epoch,
one-frame snapshot age and existing gameplay/menu/script guards still admit
or reject the entire change together. No extra pose/device query, physics query,
GPU resource, allocation or release diagnostic is added. The three-vector
calculation runs once with the existing render snapshot; firing adds three
scalars. This is scoped to the exact experimental build; C25 is not replaced.

Normal/experimental Release builds, both44-name audits and all70 C++ suites
pass. Added tests independently place native/rendered cameras in world space
with translation, pitch/yaw/roll, asymmetric three-axis eye offsets and large
absolute coordinates. These tests supplement runtime evidence.

Candidate SHA256: `2083AF6BFA715252AE858364058265DB353DA98AA682946DC06920777A84DD0D`.
In `ng26-head-origin-candidate-02/typed-head-candidate`,36 local pellets match
the computed translation with maximum component error1.46141e-5 game units;
all36 retain typed non-pose arguments and homogeneous lanes, and native
projectile creation consumes each adjusted origin exactly. All eight observed
NPC calls remain unchanged. In `displaced-head-tracking-loss`, the runtime
positively observed an invalid right pose while the head stayed displaced. All
nine captured local pellets retained native origin/direction/right vectors,
even though the rendered camera displacement exceeded.19 units. Both recovered
tracking eye captures were inspected. The18-second fallback observation ended
before the probe's20-second aggregate timer; its nine detailed paired records
and native creation records are the evidence, not an aggregate census.

The first DLL copy hit a Windows teardown lock. Its subsequent run was still
NG25 and is explicitly invalidated as candidate evidence. After waiting for the
owned process to exit, the copy and actual launch hash were verified. Launch
receipts now include the actual DLL hash and reuse the checked startup hashes.
NG25/config/launcher backups remain in `ng26-preinstall`; the desktop Next-Gen
launcher now accepts the verified NG26 hash. Steam Remote Storage's recovered
28 payloads remain unchanged during these tests. This is origin/ownership and
simulator rendering acceptance, not a complete port or headset-quality claim.

## Independent arm prerequisite: measured native pairs

NG26 remains installed while the independent hand/arm bridge is investigated.
The legacy reader requires a64-byte instance; Next-Gen submits112 bytes. Do
not register this layout in the old reader or enable physical gear before its
rendered-hand contact producer is ported.

`ng26-head-origin-candidate-02/arm-source-03` captures the current normal outfit
directly from the existing command packet and CPU instance shadow. Its108-row
hand palette and24-row sleeve palette have byte-identical rigid parents. The
existing `HandArmNativeReference::Prepare` accepts this captured pair against
the audited installed bind asset, including shared-joint agreement and measured
upper/lower lengths. The paired parser now admits both material sort orders,
requires unique hands/sleeves in the same section and geometry binding, and
requires matching current/previous row counts. Missing, stale, cross-section,
ambiguous and truncated pairs reject atomically. Its standalone test passes;
the captured native pair also passes the parser and reference solver.

`palette-history-01` measures150 frames and149 consecutive pairs. Both native
previous palettes and previous instance parents exactly match the preceding
current data in every pair. A one-time diagnostic GPU read in`palette-source-01`
confirms the consumed hand rows and prefixes exactly match the native CPU
constant sources: current backend+0x98, previous+0xE8. Unused tails differ and
are not evidence of a consumed-row mismatch. These observations establish
sources and temporal identity; independent hand rendering is not implemented
or accepted by this prerequisite.

## NG27: provisional normal hands and sleeves; watch remains pending

The experimental branch now contains a normal-outfit arm bridge. It transports
all eighteen left hand/finger bones to the cached calibrated controller mount,
then reuses the audited arm solver and shoulder/forearm fit for both arms and
sleeves. Exact packet pairing, native mesh fingerprints, context/resource,
camera epoch, tracking and scale guards qualify the operation. Private CB8/13
substitution preserves native prefixes, unused tails and previous rendered
palettes; both eye draws bind the same submitted palettes and restore originals.
The existing current-palette resource is reused; previous skinning requires one
3888-byte constant buffer. There are no release GPU reads, new physics queries,
controller enumeration, global scans or per-frame diagnostic strings.

NG27 initially failed its native capacity guard: backend capacities are at A0/F0,
not 90/E0. The native baseline was restored before that measured correction.
NG27b then passed 1080 left-motion solves (maximum controller palm component error
1.91351e-7), 2160 records / 4320 eye draws / 2160 restores, with no upload,
binding or draw errors. All 2158 qualified previous-palette pairs matched.
One-time GPU reads matched the four full submitted hand/sleeve buffers exactly.
A right-motion run also passed; its final timer record was still pending and is
excluded. Earlier counters that missed inlined binds/destructors, and an idle
run with zero samples, are not acceptance evidence. Both eye captures were
inspected in Lost Tunnels; the user SteamVR wrist overlay can obscure the wrist.

Tracking-loss testing found six incorrect history transitions in NG27b, one
hand/sleeve pair at each of three losses. NG26 was restored before fixing the
history lifetime. NG27c retains the actual previous rendered palette while
current deformation falls back to native. Separate left/right loss runs each
positively observed three invalid runtime poses and passed 778 consecutive
native-identity pairs across 780 family frames with zero mismatches.
All 71 C++ suites and the experimental 44-boundary binary audit pass.
NG27c SHA256: EBD46E403425747DC61A3B915DBB660AD7025D7A3AAD1991DF3AE951410C92F7.

NG27c is not the installed candidate: inspection confirmed the watch still
follows the whole weapon while the left arm moves independently. The verified
NG26 DLL (2083AF6BFA715252AE858364058265DB353DA98AA682946DC06920777A84DD0D)
was restored and hash-verified before beginning the watch port. Native captures
identify the 6108-index casing and its 2628 / two 750-index children sharing a
parent to within one float ULP; their palette contains native digit hiding and
must remain intact. The intended watch route reuses the measured native
forearm attachment and the existing per-instance temporal history. Full watch,
physical-headset, performance and complete Legacy feature coverage are pending.
Private evidence lives under ng27b-independent-arms-01 and
ng27c-independent-arms-01 in the ignored experiment folder. This source commit
preserves the provisional arm work and does not represent full port acceptance.

## NG28b: normal arms and complete measured watch assembly

NG28b completes the normal-outfit hand/sleeve experiment by mounting the watch
on the solved left forearm. The bounded packet reader identifies a unique
6108-index /1904-vertex casing in the same native viewmodel section and geometry
binding as the arm pair. Independent arms require that qualified casing.
One-time range fingerprints admit casing407AE531C15FB3E2, face2628
BE159976E35E79B4, face750 28992CAE6FF09DEC and the conditional60-index visibility
bar607CD322D38E1D61. The visibility bar was positively captured after native
flashlight activation. Its parent matches the casing within one float ULP.
Exact measured shader/material paths and current/previous native-parent
agreement additionally qualify the children. Native watch palettes, digit
hiding, metadata and game animation remain unchanged.

The attachment is reconstructed each frame from the unmodified native hand
parent, compact forearm row48 and audited joint1 bind. The existing rigid
attachment correction maps that source onto the actual solved forearm; the
existing stretch rule moves its translation while retaining a rigid watch.
No empirical watch offset, extra controller query, render surface, physics query
or new resource is added by the watch port. All children share the same final
current parent; existing112-byte per-object history retains each actual previous
parent through fallback/recovery. Known-good Legacy code is unchanged.

Private native observation in ng26-watch-control-01 measured150 stationary
frames (maximum local-attachment component variation4.97e-7) and150 frames
containing firing/native arm animation (forearm component change1.45238; local
attachment variation4.60e-5). The reload-named scenario's multiword CLI input
was rejected; the measured native animation followed the preceding actual
trigger input. Do not describe it as a verified reload-action control.

NG28b SHA256: CBD441D3A0F9BE2C1E2F167A0766B278E142D0AE5DBC3E0CD1C93F9A06C0A727.
Normal and experimental Release builds, both44-boundary binary audits, all71
C++ suites and diff checks pass. Runtime evidence is under ng28b-arm-watch-01
and ng28b-watch-loss-diagnostic-01:

- Arm left-motion:1080 solves, max palm component error2.28207e-7,
  2160 private submissions /4320 eye draws /2160 restores, zero errors;
  all2158 qualified palette-history pairs match.
- Arm left/right tracking loss: each780 family frames /778 qualified pairs,
  zero previous-palette mismatches; bounded fixtures assert invalid raw poses.
- Watch left/right motion: each4500 submissions /9000 eye draws /4500 restores,
  zero metadata, binding, history, target or current-assembly errors;
  all4495 qualified history pairs match. Both750 passes and the visibility bar
  are included. Independent forearm/bind/polar-decomposition oracle errors
  are <=2.18e-7 position components and <=1.16e-6 rotation components.
- One-time GPU reads: all four full arm buffers match submitted data exactly;
  all five watch-pass112-byte buffers match, native CB8/13 consumed ranges
  match, and no private arm palette remains bound during watch draws.
- The initial watch-loss probe reported nine child mismatches at each recovery
  because it wrongly required byte-identical child *previous* matrices after
  native fallback. Detailed diagnostics show current equality and exact
  per-object previous-rendered history in every case; only native one-ULP
  child differences remain. NG26 was restored before diagnosing this, then
  the unchanged NG28b binary was relaunched for measurement. The corrected
  probe compares shared current parents and each object's real previous data.
  Left/right reruns each4500 submissions,9000 views,4495 history transitions,
  zero errors. No product history change was made for that probe error.
- Extended-arm test: measured forearm scale up to1.36132,4502 submissions,
  9004 eye draws, zero errors; maximum watch-position component error2.17e-7.
  Raised and extended both-eye captures were inspected; the watch remains on
  the cuff with its face/visibility parts together. This is simulator evidence.

The unprobed12-second comparison uses the same private HMD, checkpoint, neutral
poses and flashlight state. Each timing CSV contains723 samples. GPU-total mean
NG26/NG28b=8.06516/8.08949ms; p95=8.69112/8.69038ms. Timestamp interval p99
=18.21445/18.34882ms; both remain near60 native frames/s in this fixture.
The first process CPU samples differ (13.02 vs14.93ms/native frame), but later
menu-controlled on/off and per-thread measurements do not reproduce a stable
process-wide gap: worker/driver activity varies. The thread helper's frame
count spans enumeration as well as its CPU sampling window, so its per-frame
ratio is not an exact latency measurement. Native C callbacks measure600 arm
preparations averaging21.45us including15.23us solve;1200 palette submissions
average1.58us each. These diagnostics are private and not in the DLL. No broad
headset/FPS, allocation-telemetry or GPU-vendor performance claim is made.

The Body menu's IK-arms option was toggled through bounded controller input for
cost isolation and restored to enabled. The settings file is byte-identical to
its pre-test backup. All28 recovered Steam payloads and38/39 protected originals
still match; Steam appmanifest LastPlayed is the sole metadata difference.
Legacy C25 and its isolated launcher remain preserved. NG26 remains archived in
ng28-preinstall. NG28b is the new normal-outfit experimental baseline; other
outfits/Helsing, physical body gear, world collision/physical knife, full UI
coverage and physical-headset acceptance remain pending.

The installed-launcher smoke run uses the public launcher code and existing
Profiles/NextGen profile, with only a private runtime/log override in the test
config. Its receipt at ng28-public-launch-smoke/20261025T062216.051480Z records
PID43672 and the exact NG28b DLL hash. Both Steam interface selftests pass44
checks. Native Continue loads Lost Tunnels, and fresh raised-hand left/right eye
captures show the wrist assembly on the cuff. No private render probes are
attached during this launcher proof. The regular desktop config has no runtime
registry override. The owned smoke game was closed afterward; private SteamVR
remains available for the next port investigations. A first test-config command
used the wrong temporary path and produced an owned launcher error dialog; that
launcher was closed and the private config path corrected before the valid run.


### NG29 Ranger investigation (2026-10-25; trial pending)

NG28b is preserved in ng29-preinstall; the public launcher remains pinned to
its accepted hash. The Ranger native census uses 17784 indices, 3398 vertices,
138 compact rows, VS B9ECCDBF5CCE75E3 and PS 838202727809DD54. Its NextGen
geometry fingerprint is D122188825C00007; the Legacy allowlist remains unchanged.
All indices, packed positions and skin indices/weights match the audited Legacy
Ranger mesh. Exactly 42 vertex bytes differ, all byte15 changing0 to255. The
compiled ARM1 reference validator accepts the actual captured palette for both
arms. Across150 measured frames, all149 preceding current/previous palette and
instance pairs match exactly.

The captured native packet places the watch after intervening world draws,
inside a rebuilt viewmodel section. Its explicit uniform63, projection22,
viewport and geometry binding are byte-identical to the hand section. The
parser retains strict section identity for normal outfits and hand anchors;
Ranger wrist association additionally admits a complete explicit63/22/viewport
sequence with exact byte equality and the same geometry buffers. Tests reject
changes to each camera component. An initial native-packet check correctly
returned no qualified watch before this measured difference was addressed;
that version was never installed.

The candidate uses separate138-row temporal history and the audited23-bone
left island, with native138-row combined clothing deformation. It reuses the
existing current/previous buffers and calibrated controller poses. The native
Ranger cuff/watch geometric clearance is retained because positions, indices
and skin weights are identical. All71 C++ checks and release builds pass;
additional cross-section camera tests and the captured-packet validator pass.
These checks do not establish runtime or visual acceptance. The first private
trial DLL is CF99EEAA0F1C69F6413EDE1C0E395C00D3238E8A00C8BECF7F308B5EBC0A2AE1.


The first NG29 runtime trial did not prepare any independent arm palettes:
the current hand reference had valid138-row history but no qualified watch.
NG28b was restored and hash-verified before further investigation. On that
baseline, a new native capture shows two different command packet pointers for
hand and casing in the same frame. All300 observed frames contain one hand,
one casing, one60-index pass, two750-index passes and one2628-index pass.
The hand/casing explicit63/22/viewport and geometry bindings are byte-identical
across these packets. The earlier single-packet capture was valid but did not
cover the larger later command stream.

NG29b therefore derives the Ranger watch target at the actual casing draw,
using the current frame's native forearm, solved forearm and cached stretch.
The exact casing geometry/shaders and complete explicit camera plus geometry
identity are required in its own native packet. Child passes retain their
current/previous native-parent checks and per-object rendered history. There
is no previous-frame source pose or reused instance offset. The normal route
keeps its existing early wrist qualification. The new fixed camera snapshot
and bounded casing-packet scan allocate no memory; the scan occurs once per
qualified Ranger frame, not for each eye or face pass.

Both release builds, both44-name audits and all71 C++ tests pass for NG29b.
The compiled standalone validator accepts the two actual native packets;
synthetic tests cover changed view/projection/viewport, wrong geometry/offset,
duplicate casing, missing rows, truncated payloads and nonfinite camera data.
NG29b trial hash56D6181D09FEE4D0E1BA97585E3F41F76F16F0881845BFA97468B50EBD90E650.
An initial1080-solve capture has2160 eye draws,1080 restores and1079 exact
history transitions with zero errors; broader runtime acceptance is pending.


Ranger runtime results on NG29b (Church / Driving to Sparta checkpoint):
- Left and right controller sweeps each1080 solves,2160 eye draws,1080 restores
  and1079 exact palette-history transitions, zero errors. Maximum left-palm
  component error2.09e-7; the audited right finger/palm rows remain native.
- Actual GPU current3856-byte and previous3888-byte arm buffers match all
  expected bytes, including native prefixes and unused tails.
- Left watch sweep4500 submissions/9000 eye draws,4495 exact per-object history
  transitions, zero metadata, binding, target or assembly errors. Independent
  rendered-forearm oracle position error<=1.45e-7, rotation<=6.99e-7.
- Left/right arm tracking-loss tests each390 frames/389 exact qualified pairs,
  zero mismatches. Both raw controller-loss controls assert invalid=1 three times.
- Left/right watch loss/recovery tests each4500 submissions/9000 views/4495
  history transitions, zero errors. Right-loss native frames need no private
  instance binding; the probe verifies both eyes and restoration when changed.
- All five watch passes have exact112-byte GPU instance data and native palette
  bindings; no arm constant buffer leaks into the watch passes.
- Extended pose reaches forearm scale1.39270,4500 submissions/9000 views and zero
  errors; independent position component error9.51e-8. Fresh raised/extended
  left/right eye images show the wrist assembly on the cuff.
- Native callback instrumentation:600 preparations average21.99us, including
  solve16.19us;600 arm submissions average2.04us. The new casing-packet check
  averages3.05us (max5.1us), and wrist target calculation0.47us. These are
  intrusive function-cost measurements, not process/frame-time acceptance or
  cross-GPU/headset performance results. No temporary diagnostics enter the DLL.

The Ranger game was closed after these checks. The same DLL is undergoing
normal-outfit regression at the isolated Lost Tunnels checkpoint; NG28b remains
the accepted public-launcher pin until that passes.


Normal regression on the identical NG29b DLL passes2160 hand/sleeve submissions,
4320 eye draws,2158 exact palette-history transitions and zero errors. All four
GPU bone buffers match expected full current/previous bytes. The normal watch
probe qualifies4045 submissions/8090 eye draws and4040 history transitions,
zero errors; native visibility-pass transforms outside the casing identity
remain conservatively unqualified. Its independent oracle errors are<=2.13e-7
position and<=1.24e-6 rotation. Fresh both-eye raised-wrist images were inspected.
The native normal-outfit hand/sleeve and wrist paths remain intact.

NG29b is accepted and installed with IK arms enabled. The public launcher pin
now matches its exact56D6181D09FEE4D0E1BA97585E3F41F76F16F0881845BFA97468B50EBD90E650
DLL; the launcher implementation is unchanged from the prior installed-launcher
smoke. Its public profile has not been reseeded. NG28b remains in ng29-preinstall,
and the new verified NG29b DLL/settings/pin are preserved in ng30-preinstall.
All28 recovered Steam payloads still match;38/39 protected originals match, with
Steam LastPlayed metadata the sole difference. Original C25 DLL and VR settings
retain their accepted hashes. The next experiments must preserve this baseline.
Physical-headset acceptance and the remaining port features are still pending.


### NG30 Armory outfit trial (2026-10-25)

NG29b DLL/settings/public pin are preserved in ng30-preinstall. The private
normal-regression run selected Front Line through the native Chapters menu,
overwriting only its cloned profile. Early and ready-state censuses both show
21762 indices,4193 vertices,120 compact rows, VS B9ECCDBF5CCE75E3 and
PS DF7E9CD75C1D1DF0. Every vertex and index byte matches the Legacy stealth_suit
asset, including all positions/skin data; fingerprint C6FF578B96246D37 remains
unchanged. The compiled ARM1 validator accepts both native arms with palm rows
51/111. A byte-level180-frame trace, with native palettes changing in every
consecutive frame, verifies all179 current/previous palette and parent pairs.

A300-frame wrist census has one Armory hand, one digital casing, two750-index
passes and one2628-index pass per frame. The captured casing and hand camera63,
projection22, viewport and geometry bindings are byte-identical. Ready-state
casing geometry remains407AE531C15FB3E2. The standalone packet validator passes
using the actual casing tuple from its capture receipt. Its initial invocation
used the earlier census's1680-byte instance offset; this later packet uses1904.
Correcting that private test input required no product change. The actual draw
path reads the current offset and never reuses either captured value.

NG30 adds only the measured Armory profile,20-bone left island and dedicated
120-row history, using the accepted combined-clothing/wrist implementation.
The Legacy geometry table and other family transforms remain unchanged. Both
release builds, both44-name audits, all71 C++ checks and actual-packet checks
pass. Trial DLL623FBBBC70B4D31EE479E6F21F35C2AE28EF1C9399ED48E2133869A11788C40C.
First left-motion proof:1080 solves,2160 eye draws,1080 restores,1079 exact
history transitions, zero errors; max left-palm component error2.69e-7. Further
runtime/visual qualification is pending; public launcher remains pinned NG29b.


NG30 Armory acceptance: left/right motion each1080 solves,2160 eye draws,
1080 restores and1079 exact palette-history transitions, zero errors. Actual
3856/3888-byte GPU arm buffers match expected full bytes. The watch sweep
qualifies3600 submissions/7200 eye draws/3596 history transitions, zero errors;
independent oracle position<=1.78e-7, rotation<=1.86e-6. Casing and three active
face passes retain exact GPU instance data and native palette bindings. The
60-index visibility pass is absent in this scene, so no acceptance is claimed
for its Armory rendering.

Combined arm/wrist loss probes share the existing single diagnostic session.
Each controller's raw invalid control is positive; arm history is exact across
389 pairs on each side. Left wrist3596 submissions/3592 history transitions;
right wrist3600/3596; zero errors including recovery and native fallback.
Extended/raised captures reach forearm scale1.45682,3597 submissions/7194 views
and zero errors; maximum oracle position component error3.22e-7. Both-eye raised
wrist and extended-arm images were inspected. Loading three full BMP images in
one tool response exceeded its IPC size; the saved evidence was unchanged and
was inspected in smaller batches.

NG30 is accepted, installed and pinned to the public experimental launcher.
Normal/Ranger transformation branches and Legacy geometry identities are
unchanged by this profile extension; their existing cases remain covered by the
passing71-test suite. This is not a new physical-headset acceptance. All28
recovered Steam payloads still match, with38/39 protected originals matching
and only Steam LastPlayed metadata differing. NG29b remains in ng30-preinstall;
the accepted NG30 DLL/settings/pin are preserved in ng31-preinstall before the
opening-outfit investigation. No public save profile has been reseeded.


NG31 opening-outfit investigation (2026-10-25): native Chapters selected the
second entry, Tower / Prologue, on a private profile. Its 21252-index mesh has
4012 vertices,126 palette rows,VS B9ECCDBF5CCE75E3 and PS01B6069B15E2AE8B.
FNV25D0965A8E14E2FA and every index/vertex byte match Legacy hud_hand_heavy.
The shared ARM1 rig validates both arms; the left island has21 bones and palms
are rows54/117. A similarly sized heavy suit still requires a different full
geometry identity and remains excluded by the observer.

Baseline ng30-armory-01/opening-byte-history-awake-01 records180 consecutive
palette/parent pairs, all byte-exact,176 with genuine native animation changes.
The watch capture records300 frames with one casing, two60-index draws, two750
and one2628 draw. The casing geometry is407AE531C15FB3E2. Hand and casing in
frame120073 share exact camera63, projection22, viewport and geometry bindings.
Their actual captured tuples are21252/946173/217487/112 and6108/442755/85252/672.
The actual-packet parser/attachment check passes. Existing controller and shot
routes retain their scripted-camera yielding guards.

NG31 adds only that measured profile,21-bone transport and126-row scoped
history/copy support. Both release builds, both44-name audits and all71 C++
checks pass. DLL CF6B01876C58B584C1508995215F09A314CFB0F3C08DCBBAEAAD450312163C7C.
First private trial:1080 solves,2160 eye draws,1079 exact history transitions,
zero upload/binding/draw errors, left-palm component error<=2.52e-7. Its private
right-unchanged assertion incorrectly included forearm hinge row108. The
accepted NG30 DLL was restored immediately. Audited layout and SkinCombined
confirm row108 is intentionally solved; the correct untouched interval is
63..107 plus palm117..119. The private probe was corrected from48 to45 rows;
no product code changed. The identical NG31 binary is now under a fresh trial
ng31-opening-02. Public launcher remains pinned NG30 until acceptance.


NG31 acceptance in ng31-opening-02: corrected left/right sweeps each1080 solves,
2160 eye draws,1080 restores and1079 exact previous-palette transitions, zero
errors. Max left-palm component error2.70e-7. Full3856/3888-byte GPU arm data
match expected bytes. Qualified digital watch:4500 submissions,9000 eye draws,
4495 history transitions, zero errors; independent position<=1.79e-7 and
rotation<=1.19e-6. The five qualified watch passes retain exact112-byte GPU
instances and native palette bindings. An additional60-index weapon pass has
a different shader pair and is outside watch qualification; its GPU instance
also matches its actual upload, without private arm palette bindings.

Both raw controller-loss controls are positive three times. Each arm trace
records390 frames/389 exact native-history pairs with no mismatch. Left wrist
4503 submissions/9006 views/4498 history transitions; right4500/9000/4495;
zero errors. Raised and extended left-wrist captures in both eyes were inspected.
Reach scale reaches1.49235; independent position<=2.42e-7 and rotation<=1.17e-6,
with no metadata/history/binding errors. No physical-headset acceptance is
claimed. The prior families' transformation branches and Legacy geometry
identities are unchanged; their71-test coverage and prior runtime evidence
remain applicable, without claiming fresh runtime reruns for all families.

NG31 is accepted, installed and pinned in the public experimental launcher,
which retains the normal runtime selection and existing public save profile.
NG30 is retained in ng31-preinstall. Regular C25 and IK settings hashes remain
unchanged.28/28 recovered Steam payloads still match; protected originals38/39
with only Steam LastPlayed metadata differing. All four audited clothing
families are now admitted; Survival analog watch, other missing features and
physical-headset qualification remain pending.


NG32 analog-watch candidate is preserved separately at commit6b4ac25 on
codex/nextgen-analog-watch-wip. It has positive opening Survival and digital
regression evidence, but later Survival outfit coverage remains pending.
The installed DLL has been restored to accepted NG31 and verified against
the unchanged public launcher hash pin. Existing chapter saves work and
remain the fixtures for the main port. Their restored Spartan state does
not provide an analog watch; the user may obtain Survival saves later.
The campaign playthrough for this narrow coverage stopped at the user's
correction. No jump or movement code changed. The WIP branch records the
private input-wake diagnosis and matching-checkpoint stock/VR jump controls.

Collision port investigation: both Next-Gen PhysX modules report3.3.1.0 but
are different binaries. Next-Gen PhysX3_x64.dll SHA256
ADA727A288FB03796688AD556771043D76C1D705C97C96AD5CDF49DB29DA0EFB
(timestamp69510A91,size22D000); Common SHA256
5387104AA55517AA6CAEAA11EC3E3EA6F50601C9FB87D18939671E0155DC5319
(timestamp69510A8F,size17D000). Existing Legacy scene/type/function guards
must remain closed until native ABI and ownership are audited. Static
RTTI names for NpScene/NpShape and the exact exported geometry-query sweep
signature are present. No collision implementation is changed or enabled
from this initial inventory.


NG33 collision audit (2026-10-25): the live weak-player/CCT chain retains
actor+4F8 -> wrapper+8 -> controller+C8 -> capsule. Controller type E49448,
capsule E5CBE0 and scene F8 were observed in the native menu and gameplay.
Capsule+E0 is PxRigidDynamic (PhysX table1CB860), not PxShape. Its one shape
is actor+28 (count actor+30), type1CE540, with userData equal to the current
controller and a positive controller+80 managed-reference roundtrip.
Scene slots87/97/98 resolve to54030/4ABA0/4AC20; shape slots19/33 resolve to
5BD90/5CB10. The concrete type-name methods and complete native call sites
were used for the ABI audit; SDK version strings were insufficient.

Private ng33-collision-audit-01: six guarded scene sweeps returned valid
results with intact buffer canaries and no filter faults. Eight clear versus
embedded zero-distance controls all passed, with finite signed penetration
and normals. The product adapter (including full executable and both PhysX
file hashes) independently repeated all14 controls successfully. Static body
interface E49F60 slot3 is9ECA0; its managed reference at interface+20 is the
same retained-reference field written at79EB40 (complete object+28).

The exact Common capsule/triangle leaf is37790, reached through the exported
PxMeshQuery sweep's capsule branch1381A0 ->13838A. Its14 arguments match the
measured Legacy leaf. A64-case synthetic plane/capsule matrix tested both
windings, both sides, two capsule axes and four gaps: the unmodified leaf
missed8/32 cases; the existing scoped triangle-orientation correction passed
all32/32 with maximum travel error1.20e-7. No mesh or native actor is modified.

All four captured Next-Gen outfit streams have byte-identical position,
skin-weight and index data to the admitted Legacy collision assets. Ranger's
42 changed byte15 values remain outside these fields. This admits reuse of
the measured hand envelopes and compact palette maps, without adding scans,
render resources or per-frame geometry extraction.

The NG33 candidate adds a separately hashed Next-Gen collision adapter and
uses it for the free left wrist before IK, so cuff/watch follow the same
contact. The right-hand/gun rig and supplemental static-resource cache are
still pending; the Legacy resource/cache adapter is explicitly skipped for
Next-Gen. Existing Legacy guards and its full mesh-leaf signature are retained.
Both Release configurations,44 release-boundary checks per DLL and71 C++ tests
passed. Private trial ng33-left-contact-01 uses DLL SHA256
52E9B5D5EC4C3307F312EBABB77CDA75BFDB4F0C025FDB0D21870CEB7FD6E571;
runtime/visual acceptance is pending. Public launcher remains pinned NG31,
with its exact DLL/settings backup in ng33-preinstall. This is not a release
claim, physical-headset acceptance or complete collision parity.

Original-config correction: the first NG33 trial was stopped before gameplay
when the original-file audit found a graphics-config difference. The file
timestamps and NVIDIA App backend log establish the earlier stock-control
copy's first exit as the trigger: at07:53:23 local NVIDIA recorded "optimizing
on game exit" for NextGenStockControl, then "Automatic OPS apply succeeded"
at07:53:24.884. Both original user.cfg files were changed at12:53:25 UTC.
This external optimizer operates outside the game's process-local profile
isolation. The native game tests are not evidence of a new file-I/O escape.

Both changed configs and Steam metadata were preserved privately in
ng33-original-config-drift. The original AppData config was restored to
B4021CA444519A0A503BB93BC288201C906C188E82C022BA4115DC96AD8DD721.
A separately guarded Steam SDK repair wrote only user.cfg (no saves), verified
its readback atF6856E5AA7ABEDEDFB7082520D16EE94A891FFCF4F7338852D33F71BB737E2A4,
and Steam confirmed successful upload of4496 bytes, change12. All28 recovered
Steam payloads and38 protected original files now match; only normal Steam
LastPlayed metadata differs. Earlier post-stock unchanged-config claims are
superseded by this explicit correction. NG31 was restored during diagnosis.

The private research launcher now checks all66 protected-file expectations
before launching and again30 seconds after exit. Continue trials through the
existing NextGen path, which NVIDIA already records as tried for optimization;
do not introduce another new game copy without accounting for automatic OPS.
This check detects external configuration changes; it does not claim to
sandbox NVIDIA App or change its global settings.


NG33 first runtime result: clear-space control passed1200/1200 contact solves
(no corrections, no duplicate calls, at most2 queries). The exact arm oracle
passed1080 frames/2160 eye draws and1079 previous-palette transitions, with
maximum left-palm component error2.69e-7 and zero upload/binding errors.
The first positive wall control produced39 corrections (at most4 queries)
with valid scene solves, but the rendered-palm oracle diverged by0.357864m.
NG31 was restored immediately; the30-second delayed original audit passed66/66.
This candidate is rejected, regardless of its passing static/buffer checks.

The trace and known-good Legacy code identify the missing ownership step:
Legacy constrains the actual left draw instance; Next-Gen shares an instance
and Skin/SkinCombined replace only arm channels. Updating the IK wrist alone
does not move palm/finger channels. The correction must transport the whole
admitted left bone island into the constrained parent chart and publish the
matching wrist atomically. The new Contact helper does that through the
existing bounded Left transport. A noncommuting world-coordinate oracle for
all four island sizes verifies complete transport, exact untouched right/
payload bytes, matching wrist, and atomic invalid-last-bone rejection.
These CPU checks passed; corrected runtime/visual acceptance remains pending.

NG33b corrected contact checkpoint (2026-10-25): private DLL SHA256
179BFC8902F58928D6C70FAD22273A8AAD871ADEB48D1E10A73B960210F9E073.
The identical failed wall control now passed1201 valid contact calls with37
corrections and maximum rendered-palm component error3.37e-7. A visible wall
control passed1200 calls/37 corrections; both runtime eye captures show the
left palm, cuff and digital watch together at the wall. A nine-second position
and noncommuting wrist-rotation sweep produced528 corrections in1201 calls,
maximum5 queries/call, no failures or duplicate frame calls, and palm error
3.69e-7. Each18-second arm observation passed1080 frames/2160 eye draws,
1079 exact previous-submission transitions, untouched right-hand rows, and
zero upload/binding/restore errors.

The contact watch observation passed4503 instances/9006 eye draws with zero
metadata, history, target or child-part errors. An independent240-sample
native-to-solved-forearm attachment oracle measured maximum position error
2.11e-7 and rotation component error1.21e-6. GPU readback matched both complete
arm constant buffers and all five qualified digital-watch instance passes exactly; watch
draws retained native palette bindings. Explicit positive tracking-loss controls
confirmed invalid tracked poses for each side. Both loss observations passed390
arm frames/389 identity transitions with no history mismatch, plus4500 watch
instances/9000 eye draws with no errors. One earlier loss attempt used an
unsupported fixture command and is excluded from loss coverage.

This checkpoint qualifies the opening outfit's free left contact in the private
HMD. Other outfit contact runtime coverage, gun/right contact, supplementary
static resources and physical-headset/performance acceptance remain pending.
The public launcher stays pinned to NG31 while that work continues. No added
query, render resource or scene scan was needed for the whole-island correction.
The earlier six-key watch GPU observation also included the collimator's60-index
reticle; it is extra coverage, not a sixth watch pass. The qualified watch
observer distinguishes the font shader from that reticle.

NG35 withdrawal rejection (2026-10-25): the private shared-gun candidate
SHA256 591A35B651CB211069365EFF2C3D9916F2657E3AB706EFA380529BAD52315DC8
passed opening-outfit clear, held-wall/rotation, rendered-shot, GPU instance,
arm/watch history, and both tracking-loss controls. It is **not accepted**:
a continuous nine-second pullback left the solved gun pose stationary after
the requested pose became clear. Independent native zero-distance queries in
all six directions confirmed that clear target. The original 32-query solver
used only two queries per affected frame, so budget exhaustion does not explain
this failure. The failed binary, source patch and traces remain private under
`Builds/nextgen-experimental-20261024`; NG33b was restored immediately and its
exact DLL hash verified. All 66 protected-original checks pass. An unchanged
NG35 reproduction is collecting the exact native sweep/hit tuple before any
further product change. Public launcher pin remains NG31; Legacy/C25 is intact.

NG35 withdrawal root cause: replaying the captured held poses inside the native
scene read lock reproduces the stall for31/31 inputs. A dynamic convex shape,
not the static triangle wall, supplies zero-depth initial hits with normal
equal to minus the requested direction. Native `PxGeometryQuery::overlap` and
`computePenetration`, using the audited shape geometry/local pose and rigid
actor global pose, independently report approximately5.7 mm of actual overlap.
Therefore the earlier six-direction zero-distance sweep checks cannot prove
convex clearance: this runtime can return a zero-depth overlap or omit it from
the scene sweep. The native capsule/convex leaf is Common+138A20; the exported
penetration function is Common+115700. Both are separately fingerprinted.

A private read-only local-solver experiment scopes a correction exclusively to
its own queries: when the convex leaf returns a zero-depth initial MTD hit,
reuse the exact current capsule/pose and the leaf's convex geometry/pose to ask
the native penetration function for its depth/normal. No guessed margin, mesh,
actor or transform change is used. All31 exact inputs were run disabled,
enabled, then disabled again within one held scene lock per case. Both disabled
results are exactly identical in31/31 cases. The enabled run recovers out of
the overlap and reaches the clear withdrawal targets; the native hook bytes
were restored exactly after the experiment. Evidence is
`ng35-withdrawal-trace-01/replay-old-aba-02`. No product correction is installed
yet; NG33b has been restored again after tracing. The product adaptation still
needs explicit query-budget accounting, release checks and runtime coverage.

NG34 gun-bounds audit in progress (2026-10-25): read-only tracing found the
native HUD update254DE0 (shared child253DA0), with the new third transform at
100 and the owner/callback block at150/158. The selected gun retains the
inventory B70/B2D218, slot6A0 and item430 layout, including its managed-reference
roundtrip. Its HUD component is5B0 (getter1C2A24), HUD at5B8; attachment HUD
components remain4F0 (getter1C2A0C), with reciprocal HUD owner/component links.
The gun's attachment vector isB88, capacityB90/countB92. Both current children
match the native sight/laser draws. No Legacy resolver was opened globally.

The active catalogue's165 weapon model/mesh files were extracted read-only to
private evidence. Of129 collision models,127 and all linked meshes are byte
identical to the admitted Legacy source. The changed flamethrower and metal-box
files retain identical packed positions, weights, compact/global bone maps,
indices, influence bounds, weight patterns and visibility edges. All129 entries
therefore have measured collision-data parity, despite four differing files.

Live resource/model guards are CECE0/7B66A0. Bone count89, skin50 with current
matrix at48 in each144-byte record, visibility10, visual40 and HUD matrix80
were measured against actual draws. The rifle's24 sampled compact palettes
matched the native global bone records byte for byte. Rigid gun pieces use the
native single bone in their instance transform; the sight and laser retain
identity local bones. Reconstructed native instances differ by at most2.45e-5
in these world-to-view controls, where the native positions are around200 units.

The new separately selected bounds-reader path passed in a private probe DLL,
using the actual product header and complete executable/PhysX admission. It
resolved all three models, rejected a wrong owner and the Legacy route, and
returned finite bounds. An independent full weighted-vertex replay covered
12200 visible indexed vertices across all19 explicit LOD parts; maximum excess
was1.13e-5 (float reconstruction tolerance5e-5). All71 C++ tests passed. This
reader is not yet wired to the Next-Gen render mount or firing origin, and no
new functional collision build has been installed. The next step is one shared
rig correction with matching render/shot history and independent-left regression
coverage; normal/experimental Release builds will be checked for that candidate.

NG36b convex-contact checkpoint (2026-10-25; acceptance in progress): the
experimental DLL is SHA256
`F81312D65F9809976E67276B0D5B65455166DC5C328D158F23A58CF2E2577AB2`.
The shared gun/right-hand envelope now uses the separately audited Next-Gen
bounds reader before eye-chart conversion. One world correction supplies the
gun, attachments, right arm and matching rendered-shot snapshot. The left
island retains independent contact and forearm-derived watch transport.

The convex refinement calls the original native leaf once, then asks native
penetration only for a scoped zero-depth initial MTD result. Every attempted
penetration query, including misses, counts against the same 32-query solve
budget. Its TLS stack pointer is restored with `__finally` for native faults.
Ordinary game queries and the Legacy path do not acquire this scope. Both
normal and experimental Release builds and their 44 boundary checks pass;
all 72 C++ programs pass, including 140 new convex/budget checks. Twelve
affected normal-build functions are byte-identical to the prior normal build;
this is not a whole-binary identity claim.

The first candidate trial was stopped after a private diagnostic crash. That
diagnostic had used the wrong scene-overlap callback ABI. Native disassembly
and passive game calls establish 32-byte overlap hits, a 64-byte native buffer
prefix, six scene-call arguments and touch classification. Corrected positive
and negative controls on unchanged NG33b both pass with intact canaries. The
candidate was restored only after those controls. This crash is not accepted
as evidence against, or in favor of, product collision behavior.

Run `ng36b-convex-contact-02` then passed actual product-adapter replay of all
31 captured failure inputs. Independent scene overlap reports no hit at all
31 solved poses; total cost is at most six queries, without budget limitation.
Continuous rotation, neutral contact and withdrawal yielded 1681 valid gun
frames, 1491 corrected frames, no duplicates or publication errors, and a
maximum of 32 queries. All 71 independently sampled solved poses were clear;
all eight sampled clear targets equal the desired pose exactly. Opening arm
palettes, bindings and 1560 previous/current history pairs passed that run.

Eight held-contact shots each dispatched one original firing call, preserved
the native tuple and opaque fourth lanes, matched rendered basis exactly, and
matched the contact-corrected origin within 1.69e-5 world units. A clear-space
sequence passed 1201 valid gun frames with no correction or byte changes.
GPU readbacks match all 12 qualified gun/attachment passes, opening arm CB8
and CB13, and all five proper watch passes exactly. Both raw controller-loss
controls pass 390 arm-history pairs and 4500 watch-history checks without
error. These are private-HMD results, not physical-headset acceptance.

Performance remains unaccepted: the first native timing observer crashed on
the NG33b baseline before returning measurements. Its local CModule owners
were not retained by the timer closure. A disposable native target reproduces
termination without retained owners and completes with retained owners under
the same explicit garbage-collection control. The timing observer now retains
compiled callbacks for its full script lifetime; matched measurements remain
to be collected. All 66 protected-original checks passed after the baseline
diagnostic exit. Public launcher remains pinned to NG31 and Steam C25 remains
unchanged. No release assets or original saves were modified.

NG36b additional-outfit rejection: the cloned `ng29b-normal-regression-01`
profile actually continues Front Line with Armory geometry (family1), so the
new run's directory name `ng36b-normal-contact-01` must not be mistaken for
normal-outfit coverage. Armory clear-space rendering/history passed. Initial
stationary wall tests were still out of reach and produced no contact; they
are not positive coverage. After a 960 ms native turn and 900 ms native walk
toward the adjacent wall, both hands and the gun produce corrections. However,
independent scene overlap reports box geometry (type3) at 65 of71 sampled solved
gun poses during the combined rotation/withdrawal sequence. The candidate is
therefore not accepted, despite valid solver status and passing render checks.
Exact native penetration depth still needs measurement; overlap alone does not
establish how deep these intersections are. Later neutral-pose captures are
clear and must not be represented as the original failing frames.

NG33b was restored immediately after preserving observations and its exact
SHA256 verified. Evidence is `armory-near-wall-withdrawal-01` and
`failed-near-wall-capture-01` under the run above. No nearby product adjustment
has been made; commit901faea remains an experimental checkpoint, not an accepted
release. A new isolated baseline run will investigate the box case before
another candidate trial. Public launcher stays on NG31 and Steam C25 is intact.

The corrected CPU observer measured NG36b gun contact at32.25 us mean /44.7 us
p95 in clear space and358.93 us mean /539.9 us p95 during the deep opening-wall
sweep. Each trace contains601 calls. The separately measured arm/submission
paths remain small. The private-HMD clear-space GPU traces contain723 candidate
and726 baseline samples: total-render GPU mean11.50 versus11.17 ms, p9512.82
versus12.28 ms. This single pair does not establish a GPU regression or parity;
both show synthetic-runtime presentation limits and lack physical-headset
acceptance. The first baseline CSV overlapped an offline host scan and is
excluded; `baseline-clear-timing-02.csv` is the uncontaminated sample. The run
named `ng36b-cost-baseline-02` contains the candidate, as its launch/hash receipt
shows; a file lock prevented that attempted baseline copy, so candidate data was
kept under explicit candidate labels. The true baseline is `ng36b-cost-baseline-03`.

Direct Legacy/Next-Gen comparison (2026-10-25): disposable native processes
loaded each copy's original PhysXCommon DLL by absolute path and resolved the
same exported geometry-query entry points. Analytical positive/negative
penetration controls agree. The same measured capsule and box inputs report
0.0049624145 m penetration in both libraries; all14 direct sweep results
(seven directions, zero and nonzero travel) are identical, including zero hit
distance despite the penetration. Normal differences in the separate MTD call
are small. Evidence is `compare-native-geometry-{Legacy,NextGen}.jsonl` and its
summary under the private experiment directory. These are direct geometry API
results, not a comparison of complete scene queries or gameplay. The zero-depth
box behavior cannot be described as a proven Next-Gen-only regression.

Known-good source/history inspection confirms C25 already requests two-sided
MTD for every scene sweep (`0x287`). The earlier C18 retry addressed one-sided
triangle meshes and was consolidated into that flag during C25 cleanup. C25
has no separate box/convex penetration refinement. Its supplementary static
triangle cache is still intentionally skipped in Next-Gen until its native
interfaces are admitted. Neither fact proves that cache would fix this box case.

NG37 private candidate is SHA256
`D49749FC805077002E05DA4CE8CF7BB0282620542E8647D879D59123108F5A86`.
Before deployment, a scoped private box-leaf correction passed32 controlled
before/enabled/after input combinations: all disabled before/after results
match exactly, all enabled solved poses have no box overlap, and the original
24 hook bytes are restored exactly. These include new controlled combinations
of measured poses/proxies, not exact replays of earlier failing live frames.
The product candidate shares the existing bounded native MTD state with the
box leaf, validates the exact dispatch entries/prologues, and rolls back owned
hooks on install failure. Both Release configurations, all72 C++ programs and
both44-check binary boundary audits pass;12 affected normal-build functions
remain byte-identical and its experimental adapters are absent. Runtime
acceptance of NG37 remains pending. Public launcher stays on NG31; C25 and
the saved NG33b baseline remain preserved.

NG37 Armory runtime results (`ng37-armory-contact-01`): actual product-adapter
replay passes all32 controlled box inputs, with no solved box overlap. Five
cases retain a checked clear pose at the32-query limit. The continuous near-wall
rotation/withdrawal sequence then passes1681 valid gun frames and1679 valid
left-hand frames. All70 exact same-frame gun samples have overlapping desired
poses and clear solved poses; maximum sampled cost is27. Every sample records
the proxy bytes, both identity keys, previous/current frames and actual solver
initial pose, confirming continuous histories rather than assuming them.

A350 ms native backward walk establishes a release test region. Its subsequent
continuous sequence passes1680 valid gun frames,230 corrected; all71 sampled
solved poses are clear, including9 overlapping targets and62 clear targets.
All62 clear targets are returned exactly, without retained corrections. Armory
arm uploads/bindings and1677 prior/current pairs pass with no errors. The digital
watch retains metadata and passes6724 history/current-target checks and5046
child checks with no error. This is not yet an independent Armory forearm
reconstruction or physical-headset acceptance. The earlier combined observer
ended on the gun completion event before the watch observer finalized; the new
combined run waits for the full observer interval and contains every final event.
An independent watch-only check also passes3600 history/current-target checks.
The original66 protected save/configuration checks still pass, and installed
Steam C25 retains its exact DLL hash. No product changes were needed after the
previous NG37 build/static checks.

An Armory-specific independent forearm reconstruction now passes240 watch
samples during free left-hand motion: maximum position component error1.63e-7
and rotation component error1.99e-6. That run has no positive left contact and
does not establish this oracle under contact. NG37, its installed settings and
hash receipt are preserved in `ng37-verified-armory-baseline` before any further
experiment. The private branch checkpoint is separate from the public launcher.

Supplementary scenery investigation is read-only so far. Native spatial-query
controls return zero candidates in the far-negative region and27 around the
measured player position, without fault or overflow. Twenty-one share concrete
whole-object/spatial tables `B16420/E2DB90`. Constructor `1A146C` allocates200 hex
bytes, calls `6DCBC0`, and installs these tables at object0 and+10; its base
initializes the matrix at+C0 and pointers at+100/+110. This is a strong CStatic
mapping lead grounded in observed objects and constructor stores, not yet
admission of visual/name/resource layouts. The disk executable text is packed;
offline code analysis uses the existing identified live mapped snapshots.

The scenery reader's remaining native contracts are now measured: visual slot1
is `8AFB0` and returns visual+70; the interned name/reference layout is unchanged.
Native resource callers load manager `FBD8A0`, cache+108, then call `7714F0` with
an output pointer and visual-name interface. Retain/release is resource+C and
`8BCF0`. Live lookup returns two cooked resources for three eligible nearby
props; the resource-less trash visual is allowed. Each resource has two mesh
parts. Loader `76FBC0` establishes resource+18 and part+18; triangle mesh table
Common+147C60 slot12 (`32970`) copies its six local bounds from+C0. Mesh geometry
uses flags+20 and mesh+28. Native `PxMeshQuery::getTriangle` supplies the control
vertices, so tests do not guess index width or reconstruct mesh transforms.

The scoped private cache and then the product-header reader both pass eight
positive front/back sweeps across these four mesh parts and an empty-region
control, within four queries per cache call. Resources/names are released after
the borrowed scene scope. The product `NextGenStaticNative::Cache` inherits
Legacy value storage and its exact query/culling/selection/budget implementation;
only the native reader and resource-lifetime entry points are separately selected.
It uses one shared local spatial result for both hands, gun and both eyes, reads
bounds only on new resource bindings, and adds no render resources, vertex scans
or release diagnostics. The normal reader is unchanged.

NG38 private DLL is SHA256
`EB09B845586B69011B12316E3F87B36F449A5633666FC84A58799476BD454D72`.
Both Release builds, both44-check boundary audits and all72 C++ programs pass.
Seventeen affected normal functions, including cache and contact functions,
are byte-identical to NG37; the Next-Gen static reader is absent there. NG37 and
settings are backed up before this trial. Run `ng38-static-cache-01` initializes
the actual product cache successfully (three candidates/four mesh parts).
An independent native `findOverlapTriangleMesh` checker passes four positive
triangle-centroid controls and four empty-space controls, with intact canaries.
Expected overflow on two one-result positive controls still establishes overlap;
an overflow without a returned face cannot establish clearance.

The initial live six-pose rig sequence passes1679 valid gun frames and1678 valid
left frames without corrections or render/history errors. All70 sampled solved
and desired poses are independently clear of both scene bodies and cached mesh
faces; all overlap inspections are valid. Arm history1676 and watch history6720
checks pass. Continuous positive contact/withdrawal and matched runtime cost
remain in progress. Steam C25, original profiles and the public NG31 pin remain
unchanged; the prior trial's delayed exit audit passes all66 originals.

NG38 continuous Armory acceptance adds `near-wall-composite-withdrawal-01`:
1679 valid corrected gun frames, all70 sampled solved poses clear of both
scene bodies and cooked mesh faces. All70 requested poses overlap;18 include
supplementary scenery. No overlap inspection is invalid. Left-hand and gun
query counts stay within32; render/current-previous/history checks pass.
Independent Armory forearm/watch reconstruction passes240 samples during
positive left contact, maximum position error1.91e-7 and rotation1.39e-6.

`left-wall-composite-01` independently checks70 actual left-hand solves:67
overlapping targets,68 corrections, all solved poses clear with valid scene
and mesh checks. Left-hand query maximum is8 across the full trace. Watch
reconstruction again passes240 samples (position2.31e-7, rotation1.67e-6),
including changed left contact. `wall-release-composite-01` then yields1679
valid gun frames,339 corrections and70 clear sampled solutions. All57
independently clear targets equal their solved pose exactly, without a retained
correction. Arm and watch history checks pass in every combined sequence.

The first NG38 CPU trace uses the same five native observer points reserved
for the comparison baseline:601 calls each, gun-contact mean27.26 us /p9538.9 us.
A separate attribution trace reports cache gather3.10 us mean /p957.3 us across
1202 calls, and cache query0.248 us mean /p950.5 us across1524 calls. These
subpaths are included in their parent timings and must not be added twice.
The separate723-sample frame capture has no native timing observer attached.
These initial traces are from the moved wall-test position and are not the
matched baseline/candidate comparison; that comparison starts fresh from the
same immutable isolated seed, with no native walk/turn input between load and
the benchmark.

Whole normal `.text` comparison finds exactly four changed bytes in3,362,816:
four source line-number constants passed to `_EnterCriticalSectionPretty`,
in three functions. The increment comes from the added include line. All other
normal `.text` bytes are identical, in addition to the17 exact affected-function
checks; this is not a whole-PE identity claim. No Legacy gameplay edit was made.
The functional Armory NG38 checkpoint, symbols and settings are preserved in
`ng38-verified-armory-baseline` before switching back to NG37 for measurement.

The matched NG37/NG38 comparison is recorded in `ng38-performance-comparison.json`.
Both runs use the same immutable Armory seed, runtime and controller sequence,
with no native walk/turn input before measurement. Camera rotation matches;
position differs by0.003815 native units. The same five CPU observer points
measure gun-contact mean32.84/37.96 us and p9553.8/60.8 us respectively.
Separate uninstrumented723-sample captures measure GPU mean7.783/7.791 ms,
p958.283/8.348 ms, and p998.699/8.931 ms. Frame sample intervals average
16.665/16.663 ms; p9517.604/17.718 ms, p9918.050/18.181 ms, standard deviation
0.585/0.680 ms. This single private-HMD pair cannot establish physical-headset
or cross-hardware parity, or attribute the small timing variation to a regression.
NG38 is restored, its exact DLL/PDB hashes checked, and runtime regression
continues in `ng38-cost-candidate-01`. The delayed NG37 exit audit passes all66
protected originals. Public NG31 pin, regular Steam C25 and public profiles remain
unchanged. Source is committed locally as570dfea on `codex/nextgen-experimental`.

NG38 firing regression captures eight modified clear-space shots and six
positive-contact shots with zero argument/transform errors. The contact origin
includes the published same-frame collision correction; maximum component error
is1.55e-5 native units and aim-basis error is zero. Native calls outside the
qualified VR firing scope retain their exact arguments. Evidence is
`ng38-cost-candidate-01/{shot-contact-01,shot-wall-contact-awake-01}`. The first
attempt to move toward the wall while the simulator was idle did not move the
camera and produced no contact shots; it is not counted as contact coverage.
Waking before movement and checking the resulting camera established the actual
positive-contact run. This observer does not establish impact/damage correctness.

Ranger regression uses the existing Church / Driving to Sparta save in
`ng38-ranger-contact-01`, with family2 positively verified. Left-hand motion
passes1678 valid frames,109 corrected, maximum5 queries, with1676 exact arm
history pairs and no upload/binding/draw errors. The independent scene/scenery
oracle samples71 continuing left-hand histories: five overlapping targets,
all71 solved poses clear, zero invalid inspections, maximum4 queries. The save
is in a weapon-stowed native presentation; gun history is unadmitted throughout,
so this run provides no Ranger gun-contact coverage. No campaign progression
is used to reach another outfit.

Normal regression uses the existing Lost Tunnels save, with family0 verified,
in `ng38-normal-contact-01`. The initial sequence has1680 valid uncorrected gun
frames and70 independently clear target/solved samples. At the nearby wall,
all1680 valid gun frames are corrected; all71 sampled targets overlap and all71
solved poses are clear of native scene bodies and supplementary cached triangles.
The left-hand sequence passes1679 valid frames,1599 corrected, maximum8 queries;
its independent71 samples include68 overlapping targets and no solved overlaps
or invalid inspections. Every combined arm trace has zero render/upload/binding,
frame, duplicate-call, publication or history errors. After native withdrawal,
1681 valid gun frames and1679 valid left frames are uncorrected. All71 sampled
clear targets are returned without retained correction; maximum query count2.

NG38 is now pinned in `D:/Metro2033VR-Experiments/nextgen-launcher.json` and its
START HERE notes reflect the collision checkpoint and remaining incomplete
features. `ng38-public-pin-preinstall` preserves the prior launcher/notes, with
the exact NG31 DLL retained in `ng31-opening`; `ng38-public-launcher-promotion.json`
records the hashes and paths. The installed DLL matches the new pin. No public
profile is reseeded and no private runtime override is added to the public
launcher. This is simulator qualification, not Dustin's physical-headset acceptance.
Regular Steam C25 retains its exact hash; the Ranger run's delayed exit audit
passes all66 protected originals. Work continues on the remaining physical
equipment interfaces rather than treating this checkpoint as full feature parity.

### NG39 equipment prerequisites

The gas-mask native interface is traced separately from enabling presentation.
Next-Gen equipment table `B2D218` uses action entry `4E5B00` and getter `4E3B80`.
The action jump table maps42 to `4E5CAD`, which reads the active slot at+6A0,
stride1E0, mask state+118 and pending state+6C8. A private input-thread control
in `ng38-normal-contact-01/mask-native-control-01` accepts equip and restore:
state255 ->0 ->1, then1 ->5 ->255, with the original state restored. Ordinary
native guards and animation callbacks remain in charge. Cached mask item table
`AFB9B0`, actor table `AFAA90` and actor health are observed, but damage-layout
and full physical-equipment admission remain incomplete. A short native wheel
A pulse produces input actions69/11 and no mask transition; it is not counted
as a successful mask control or a reason to change product input behavior.

The shared equipment camera cache remains uninitialized in NG38 even while
the existing camera upload source advances every frame. Its exact width guard
accepts352 bytes; Next-Gen supplies512, appending previous-frame fields at
float4 rows22..31. The current fields retain the22-row prefix consumed by the
cached Legacy equipment shaders. The scoped native trace
`equipment-camera-prefix-02` compares600 frames: exact left/right view matches,
projection component error<=3.18e-10 against the established eye projection
times view correction, with all current-prefix values finite. The first oracle
incorrectly compared the corrected packet projection with the uncorrected cached
eye projection. Source tracing identified that oracle error; no product code
was changed until the corrected measurement passed.

NG39 admits only the exact experimental build's complete512-byte packet as a
352-byte current-camera prefix at the existing capture call. Existing source,
frame, generation, reflected/secondary-camera checks and fixed cache storage are
retained. No native camera bytes, render targets, allocations or queries are added.
Physical equipment state/rendering gates remain closed pending their own audits.
Both Release configurations, both44-check binary boundaries and the existing
equipment camera unit checks pass. Nineteen affected normal camera/collision
functions are byte-identical. Across3,362,816 normal `.text` bytes, the37 changed
bytes are completely accounted for by30 source-line constants incremented9,
passed to critical-section/readback diagnostic sites; all other bytes match.

NG39 DLL SHA256 is
`2A1F4BDEA78A598B902B6E5427A2F0020F7201BDAB0265DE9CD42A26245B8B5B`;
PDB SHA256 is
`5CD9790ADA00DCD84A01A4EBC11030942C1D2DBDC1D80C72621774AA7F3B5F50`.
NG38 DLL/PDB/settings and public launcher/notes are backed up in `ng39-preinstall`.
Run `ng39-camera-prefix-01/camera-cache-01` checks601 gameplay frames and28242
camera calls:20429 accepted captures match all three352-byte eye payloads,
correction bytes and source/frame/generation exactly;7813 secondary writes
preserve the entire1128-byte cache. Zero errors. This level provides no positive
reflected-camera samples; the existing reflected-camera unit check still passes.
The native mask asset/state gates remain zero, so this is cache qualification,
not visual equipment acceptance. NG39 is installed and pinned in the public
experimental launcher; profiles and selected runtime are retained. The previous
NG38 run's delayed exit audit passes all66 protected originals. Physical equipment,
knife, other outstanding features and physical-headset acceptance remain work.

### NG40 arm attachment publication and native equipment render audit

The normal-outfit NG39 control observes660 completed arm solves,660 valid body
snapshots and660 matching body epochs, but zero calls publishing arm equipment.
The Next-Gen arm path omitted the publication made by the accepted Legacy path.
NG40 supplies both completed arm frames to the existing equipment store. As in
Legacy, rigid attachment frames are retained before sleeve pronation, while
positions and deformation use the completed IK stretch. Publication occurs only
after both skins and the required watch attachment succeed. Existing frame,
recenter, body epoch, reference and view generation checks remain authoritative.
There are no additional device queries, physics queries, hierarchy searches,
render surfaces, logging or per-frame allocations. This does not enable native
equipment actions or the still-unported cached equipment renderer.

Both Release configurations and their44-check development boundaries pass.
The entire3,362,816-byte normal `.text` section is byte-identical to NG39.
Existing arm equipment mount, wrist-pronation and equipment attachment programs
pass73,091,23,509 and102,217 checks respectively. The wrist program requires the
shipped arm rig in its working directory; its initial invocation without that
fixture fails at the asset-presence check and is not a product failure.

NG40 DLL SHA256 is
`80AA38B338FB311487CF5A4C2D95C9AF9F15F61DB895953FE8450072AAEE9CBE`;
PDB SHA256 is
`9297A03D3C2BAA2F7491F595F32C97217169202A92EB8E159B1630FBCA4CA43D`.
`ng40-preinstall` retains NG39 DLL/PDB/settings and the public launcher/notes.
The publication observer checks841 frames per arm with exact rigid/deformed
frame agreement, maximum endpoint error9.47e-8 native units and no identity or
store errors. A second combined run checks1379 frames per arm with endpoint
error below8.15e-8. Neither observation alone establishes rendered equipment.

The initial broad regression invocation used an opening-outfit observer on a
normal-outfit save: its21252-index and126-row qualifications cannot describe
the12132-index/108-row hands and6576-index/24-row sleeves. NG39 was restored
immediately while that mismatch was diagnosed. A subsequent diagnostic attempt
contained a stale decimal function address in its embedded metadata. Its native
argument read failed; it supplies no regression coverage. NG39 was restored
again. The diagnostic generator now checks and relocates that complete metadata
record from PDB symbols as well as the hexadecimal addresses. These were probe
repairs; the NG40 product binary has not changed between attempts.

The corrected `ng40-arm-equipment-03/publication-regression-03` run passes:
1677 valid publications per arm,3356 arm submissions /6712 eye draws with3354
matching history samples, and6724 watch submissions /13448 eye draws with6720
history and target checks. All upload, binding, draw, metadata, frame identity,
duplicate and publication checks report zero errors. Maximum endpoint error is
9.16e-8 and independent left-palm error2.09e-7 native units. Clear-space contact
controls admit1679 left and1680 gun frames without corrections or retained
offsets. This run does not add positive wall-contact coverage to NG38's recorded
matrix. NG40 is installed and pinned in the experimental public launcher with
public profiles and normal runtime selection preserved; Legacy remains C25.

Native mask equip/restore controls and draw packet captures are retained under
`ng39-camera-prefix-01/mask-native-packets-01` and `mask-native-pipeline-01`.
Action42 executes on the existing input thread and the native animation returns
the mask from off255 through worn1 and back to off255. All controls restore the
initial off state. The common body program is VS`b9eccdbf5cce75e3` with
PS`65d3f6eb63837894`; glass uses VS`bebbea70bf2257a3` /
PS`6e736252fb926920`, and glass-normal uses VS`19bc4a0421227e92` /
PS`234ec9ea682cec26`. Archived bytecode hashes match the live shader hashes.

Measured opaque outputs have formats10,31,29,34, adding an RG16Float motion
target. Glass writes formats10,65, adding an A8 alpha target; glass-normal
retains format31 and samples the existing depth input. The native instance
stride is112, the current/previous skin buffers are3856/3888 bytes, and the
camera is512 bytes. Exact native pipeline recipes and view descriptors have
been exported without drawing or changing native bindings. Generic body
snapshots are current in all1022 sampled frames, with both hands valid.

The approved stored mask is the selected `att_gasmask_01` archive model:
1821 body vertices /5706 indices and76 glass vertices /216 indices. The native
first-person equip animation uses a different9720-index assembly, including
hands. Their differing geometry is expected and is not evidence of a changed
stored model. Preserve the approved geometry and calibrated mount; port its
rendering contract without substituting the first-person assembly. A native
charger action76 control is rejected without changing its initial off state;
its prerequisite/availability path still needs tracing before any admission.

### Next-Gen equipment route qualification

`NextGenVisualRoutes.h` extends the existing validated routes by retaining
references to the native RG16Float motion and A8 alpha views. It reuses common
G-buffer, color, normal and depth validation/binding, and requires the exact
4/2/1 output identities. Missing/wrong targets, stale generations, cross-eye
aliasing and failed acquisition invalidate the route. Descriptor work occurs
only at configuration; per-pass matching compares cached pointers. The Legacy
route implementation is unchanged. No render surface is created by this adapter.

The new C++ GPU program passes226 checks on both WARP and this machine's hardware
device, covering independent textures and shared stereo arrays, actual motion
and alpha slice writes, phase isolation and invalidation. The separate live
probe `ng40-arm-equipment-03/nextgen-routes-01` collects actual common arm and
watch phase bindings, uses the existing `StereoTwin` view lookup and configures
once. It observes3060 qualified native passes:1019 opaque,1019 transparent and
1020 normal matches after readiness. Both-eye output/depth identity and stale
generation controls pass; cross-eye alpha acquisition is rejected. There are
zero failures and no native state changes or extra GPU reads/draws. This
qualifies routing, not a complete equipment draw or visual acceptance. The
installed NG40 binary is unchanged; instance/camera/material integration remains.

### NG41 complete native equipment camera packet

Native Next-Gen body shaders consume temporal camera rows22..31, so the NG39
352-byte current-camera prefix is insufficient for their equipment replay.
`NextGenEquipmentCamera.h` retains all512 bytes of each existing tracked eye
packet, including the actual previous matrices. It uses the same main-camera,
positive-handedness, source/frame/generation and finite current-chart admission
as the Legacy cache. It adds no camera, view calculation, readback or allocation.
Only the identified Next-Gen build uses this separate1608-byte storage; the
Legacy class, layout and consumers remain unchanged. Its disabled equipment
renderer is not enabled by this cache change.

Both Release builds and44-check binary boundaries pass. The new packet program
passes70 boundary, temporal-tail, reflection, continuity and canary checks;
the existing Legacy camera test also passes. Nineteen affected normal camera
and collision functions remain byte-identical. Across3,362,816 normal `.text`
bytes, all50 changed bytes are49 source-line constants incremented4, passed
only to the existing critical-section/readback diagnostic sites.

NG41 DLL SHA256 is
`3246CE80083C4323821E17A3DAAE5EE0970EB1FDB14F09AB0EB20284FDB2C858`;
PDB SHA256 is
`3A89ADA91F43093813EA57408354A09B5B583B14D930FA118EB2EB67EE5BE784`.
`ng41-preinstall` retains the verified NG40 DLL/PDB/settings and public launcher.
Run `ng41-equipment-camera-01/camera-regression-01` checks27988 camera writes
over596 admitted gameplay frames:20236 accepted copies match all three512-byte
packets, the48-byte correction and source/frame/generation exactly;7752
secondary writes preserve the entire1608-byte cache. Zero errors. There are no
positive reflected views in this level, so that rejection remains unit-covered.

The combined run also passes1677 attachment publications per arm,3356 arm
submissions with3354 matching previous-palette histories, and6724 watch
submissions with6720 target/history checks. All upload/binding/draw/metadata/
identity/duplicate checks pass. Clear-space collision admits1679 left and1680
gun frames with no correction or retained offset. This does not replace NG38's
positive contact coverage or establish equipment visual/headset acceptance.
NG41 is installed and pinned to the experimental launcher; public profiles and
normal runtime selection remain intact. The preceding NG40 run's delayed exit
audit passes all66 protected originals. Equipment instance/material/action
integration and the previously listed feature gaps remain work.

### NG42 temporal equipment replay payload

The shared replay pass now accepts an explicit112-byte current/previous/
metadata instance in experimental builds. Its default remains64 bytes. Each
eye declares its payload extent, and both eyes must match the captured pass
before any upload or draw. Unsupported extents fail before acquisition. Temporal
passes cannot enter `Geometry::Submit`, whose accepted native adapter is64-byte.
Ordinary builds retain the original class layouts and code without these fields.

The temporal GPU program passes152 checks on WARP and hardware, checking distinct
current/previous transforms, opaque metadata, motion output and whole-stereo
rejection of a short second-eye declaration. Its first shader fixture omitted
the pixel input position semantic; reflection proved TEXCOORD0 occupied PS v0
versus VS o1. The fixture was corrected and now checks linkage before replay.
No product-code adjustment was made in response to that fixture failure.
The existing pixel/stereo/phase program passes784 checks on WARP and hardware,
both without the experimental flag and with the experimental default64 layout.
Both Release builds pass their44-check boundaries. The entire3,362,816-byte
normal `.text` section is byte-identical to NG41.

NG42 DLL SHA256 is
`5A3535E0EC440E20572E12897B921E76C6A0A08C26111A3F06589CF0D2F2CCD2`;
PDB SHA256 is
`5528A2EDBF3FDDC2DA06415EF3076857F507BBB9AD2FB510472D6F4089D25922`.
The verified NG41 DLL/PDB/settings and public launcher are in `ng42-preinstall`.
The `ng42-temporal-replay-01/replay-regression-01` run passes20233 complete
camera captures over595 admitted frames,7744 secondary-write preservation
checks,1677 publications per arm,3354 arm submissions with3352 matching
previous-palette histories, and6724 watch submissions with6720 target/history
checks. All error counters are zero. Clear-space collision admits1678 left and
1679 gun frames without correction or retained offsets; NG38 still owns the
positive contact matrix. NG42 is installed/pinned to the experimental launcher,
with public profiles and normal runtime selection preserved. The native
equipment renderer remains gated pending integration and visual validation.

Native material evidence is retained in
`ng41-equipment-camera-01/material-contract-01`. Native mask equip/restore again
returns to off255. Camera and material CBs are pointer-identical between VS and
PS in the three observed mask passes. Full stage-specific constants are saved.
The native opaque detail texture is BC1,1024-square,11 mips; the glass detail
texture is BC1,512-square,10 mips. Exact static texture archives preserve every
mip and SRV range. The approved stored-model material parameters differ from
the first-person assembly's parameters; they must not be silently substituted.
Existing approved geometry, texture selection and calibration remain in charge
of the stored model. Routing, payload and cache qualification alone do not
establish a rendered equipment feature or physical-headset acceptance.

### User-requested pause — October 25, 2026

Work is paused at the committed NG42 checkpoint, source `33df93f` on
`codex/nextgen-experimental`. The installed experimental DLL and public launcher
pin both match the NG42 hash above. All66 protected-original checks pass again
at pause. Legacy C25 and the separate Legacy launcher remain preserved.
No candidate changes are pending after this checkpoint.

The next implementation is the stored gas-mask renderer: use the approved
stored mesh/material/calibration with the measured NextGen native shaders and
state. Before implementation, finish tracing the existing equipment viewport,
depth and coordinator ordering. Reuse the existing stereo targets, temporal
camera packets and completed arm publications. The native glass color and
normal passes must be accounted for; any immutable geometry/material sharing
must have explicit validation and preserve ordinary builds. No such sharing
API or renderer has been implemented yet.

Remaining work includes native equipment state/actions, physical equipment and
knife integration, the parked analog watch/Survival coverage, Helsing/full UI
parity, and physical-headset acceptance. Existing collision evidence and NG42
camera/arm/watch regression evidence remain recorded above; do not replay the
campaign to obtain outfits or present these checks as equipment visual proof.

The owned private simulator game session is left intact at pause:
`ng42-temporal-replay-01`, PID55740, private HMD registry
`Builds/nextgen-experimental-20261024/headset-runtime-01/openvrpaths.vrpath`.
No probe is active. Resume by checking actual process/runtime state; do not
assume the recorded PID still exists. Normal public launchers retain the user's
selected runtime. No further testing or desktop operation is scheduled while
paused.

### Resumed investigation — October 26, 2026, NG43 candidate

Dustin explicitly resumed autonomous desktop/game/runtime work. The original
guard initially found only SteamVR's `GpuSpeed` sample history had changed
while paused. The current settings were preserved in a new dated private
baseline; no runtime/headset preference was changed or restored. All66 checks
pass against the preserved originals plus that exact resumed settings file.

The native damage selector is now traced at NextGen RVA32D0E0, with actor
consumers at32B035/32B052 and32C546/32C571. These read health+308 and descriptor
1B8 minusA8, select48-byte entries at408 with U16 count412, and consume the
mesh-name field+18. A bounded NG42 live proof checks14 valid health values
against the native selector without writing actor health. All match. The ten
thresholds and o2bone/o3bone/o4bone/o5bone names agree with the Legacy policy.
Native action42 equip/restore again returns mask state255, preserving its
initial off state. Evidence: `ng43-baseline-state-01/native-state-proof-01`.

NG43 adds an experimental three-pass stored-mask asset, reusing the approved
stored mesh, material parameters, texture selection and centering calibration.
Its glass-color and glass-normal passes share explicitly supplied immutable
geometry. Body VS/PS share one privately owned material CB5. Mutable native
buffers keep the original snapshot policy. The complete captured glass-detail
archive retains all ten mips. The scoped mask state/action/damage adapters leave
other unresolved equipment paths closed. Completed skin palms are cached for
held-mask alignment; stored rigid motion history advances only on a successful
stereo body draw and resets on lost continuity or identity changes.

Both Release builds pass44 binary-boundary checks. The ordinary3,362,816-byte
text section differs from NG42 only in16 source-line immediates (+9), passed to
the existing critical-section/readback helpers. All19 inspected affected
functions remain byte-identical. WARP and hardware each pass219 replay checks,
235 asset acquisition/state/mip checks and784 existing Legacy replay checks.
The stored-history test passes27 checks; both Legacy and NextGen damage-reader
fixtures pass44. These do not establish a rendered or interactive mask feature.

The first live render observer failed to compile because its C environment did
not declare memcmp; the probe host closed only its owned private game. NG42 was
restored, with all66 originals still matching. Disposable-process preflight then
identified that writable CModule state must live in externally allocated memory
and that32-bit draw arguments must be checked at their declared width. The
corrected observer passes a native entry/return/draw/history fixture before
relaunch. No product-code adjustment was made for these observer failures.

NG43 candidate DLL is
`D578FFF4A5C747A8C730FD866FD62003BDDC8CAE3F98666A90C57A63B7A0F7B8`;
PDB is `981858C94B2417EBBB1A380742D0EAA87CB8840D5587856DEDF5C3017C8FE6D5`.
`ng43-preinstall` preserves NG42 DLL/PDB/settings and public launcher notes.
The candidate is currently in private runtime verification, not accepted or
promoted to the public launcher. Rendering, grip/contact ownership, native
equip/removal interaction, stereo appearance and regression checks remain open.

NG43 runtime follow-up: `ng43-mask-render-03/mask-regression-01` passes835
complete three-pass stereo submissions (1670 draws per pass), with zero
eye-binding or draw-argument errors. Camera, arm publications/rendering, watch
history and clear-space collision all pass the existing regression observers.
However, its rigid-mask temporal history is rejected:834 consecutive samples
reset their key. Source tracing proves `EquipmentMountRevision()` returns
`LeftArmEquipmentRevision()`, incremented by each successful arm-pose
publication. It is a pose-cache invalidation counter, not mask identity. An
earlier, incompletely qualified observer had counted one raw previous-pose
disagreement; the expanded key observation exposed the systematic resets.
NG42 was restored immediately after identifying that failure; all66 checks pass.

NG44 corrects this experimental temporal key only. A history instance belongs
to its one immutable mask asset and retains the actual preceding successful
stereo submission across moving poses. It still rejects scene/body/recenter
identity changes and missing visibility/submissions; it no longer discards
history because another completed arm pose was published. The pose cache
continues using the existing revision counter for its original purpose. The
history program passes175 checks, including50 consecutive moving submissions.
Both Release boundaries pass; the full normal text is byte-identical to NG43.
The native observer's disposable fixture now separately exercises a changing
pose-publication revision and an actual recenter reset. Runtime and visual
validation of NG44 remain pending.

NG44 runtime verification: `ng44-mask-history-01/mask-regression-01` passes
834 continuous actual mask-history comparisons despite834 changing arm-pose
revision values, with no identity resets, binding, argument or history errors.
The combined camera/arm/watch/clear-space collision observers pass; details
are in `ng44-regression-summary.json`. Both eye captures show the stored mask.
These simulator observations do not establish physical-headset acceptance.
DLL: C53D098079933EF5EACC600EFDA19E34CBC08DF3C6748E2C756685BF9772A1C5.
PDB: 82E14CE1A6F618DEF6CBD762BB6662DD98F3E85BCD01D24F0266556F088CCE54.

Read-only pickup investigation finds the rendered-hand contact descriptor
invalid: the experimental arm path does not publish it. Its native finger
pose also differs from the approved Legacy frozen pose, so publishing a bare
palm against Legacy's calibrated contact box would be unjustified. The exact
native/submitted palettes and relative finger comparisons are preserved in
`ng44-mask-history-01/hand-pose-proof-01` and
`ng44-hand-pose-comparison.json`. Finger deformer translation differences are
not physical hand displacement measurements. Pose/contact integration remains
open, along with native mask suppression, complete interactions and the other
equipment paths. NG44 is a verified intermediate checkpoint, not a complete
Next-Gen release; public launchers remain pinned to NG42 pending promotion.

## October26 continued — NG45 pose/contact and NG46 load-hook root cause

The exact Legacy preferred-pose initializer now has one shared include; all216
float32 values are unchanged (SHA256
3e6018d6344146070e784354b92baa519a0abc382812de785f3484142c381b3a).
The captured normal hand vertex buffers are byte-identical across executables
(75,328 bytes). The existing geometric audit again places all1109 selected
palm/finger vertices inside the shipped contact box. The experimental normal
arm path now uses this pose and the existing cached finger helper before hand
mount/collision/IK. Other outfit poses and the right-hand finger rows remain
native. Optional differing poses do not qualify the calibrated contact box.
Contact recovers the posed-model parent from the actual completed palm, and
publishes only at a qualified hand submission. No added collision query,
render surface or per-frame search/logging. The new unit passes667 checks.

NG45 DLL7F699A2A8F1BAD079D72B36D7352E91A4F47A525D1EC164D268DB41924F2FE8A
passes the combined runtime camera/arm/watch/clear-space checks in
`ng45-free-hand-contact-01/pose-regression-01`. Its normal text differs from
NG44 only in14 source-line diagnostic constants (-17);19 affected functions
are identical. That launcher session disappeared with the tool-session reset;
no product-crash claim is made for that disappearance. A later private trial's
first pickup observation preceded active hand rendering and is inconclusive.

A subsequent Continue/load exited with a native access violation. NG44 was
restored immediately and all66 protected checks passed. The full retained dump
at `C:/Users/Dustin/AppData/Local/CrashDumps/Metro2033ReduxVR/metro.exe.27896.dmp`
and `ng45-load-exit-01` establish the exact root: the pre-existing unguarded
Legacy gas-mask detour patches +288FA0, inside NextGen's seven-byte instruction
at +288F9D. The dump's patch destination resolves exactly to the candidate PDB's
VRPose::Hooked_MetroGasMaskPlayerAction; its changed displacement produces the
recorded invalid write. This is not evidence against the pose mathematics.

Commit4bce30a disables that Legacy installer for the already verified NextGen
identity, which uses its independently audited equipment action42 dispatcher.
Legacy compilation is unchanged. NG46 includes that guard and the pending pose
work. Its normal text is fully byte-identical to NG45; both Release builds pass
44 boundary checks. A running-game read confirms the complete native instruction
and following call remain pristine (`native-hook-clean-01`). The private run
successfully crosses Continue/load and reaches solved arms/contact readiness.
DLL AB9B9729D50D7C720FCFC6C9841BD5DE43439643DD69E2BD7F3C35F7D4CFF6E0;
PDB F5D5525869E16705A9039C98D487A90FF45550C6CA562AF1ED39CB8F9EEDFC54.
`ng46-preinstall` retains NG44 and public launcher/settings recovery copies.

`ng46-mask-hook-scope-01/pickup-01` records an off-target miss then a measured
contact hit,38 held samples, fresh contact in all199 snapshots, and release
back to storage. Both stereo held-mask captures are retained. The following
`mask-cycle-01` records successful native equip and removal requests, observed
worn/unworn transitions, retained pending ownership and final unworn/unheld
state. These are simulator observations, not physical-headset acceptance.
The older native render observer's phase hook targets the now-bypassed Legacy
coordinator, so its empty draw census is inconclusive; a corrected observer
hooks the current observed-source entry before any suppression change.
Public NextGen launcher remains pinned NG42 during these private trials.
The corrected `mask-cycle-02` observer receives637 native draw entries and637
matching current-phase callbacks. Both native actions succeed again, ending
known unworn/unheld. It captures all four native FP parts:9720-index body,
120-index detail,216-index glass and216-index glass-normal. All use the native
viewmodel viewport0..0.04 and32/112-byte geometry/instance strides. The body
also submits one measured fallback shader variant. The body and both glass
geometry fingerprints match the prior captures; this now provides evidence
for suppressing the exact native FP assembly without depending on one material
permutation. No NextGen suppression change has been made at this checkpoint.

## NG47 rejection and NG48 complete normal-mask checkpoint

NG47's first qualification trial admitted the body/detail but rejected216 glass
comparisons. Its initial GPU observer watched only instanced calls and lacked
adequate hand/watch controls; zero counted draws was inconclusive. NG46 DLL/PDB
and source were restored before further implementation. All66 protected checks
passed. The rejected patch and evidence remain in `ng47-mask-presentation-rejected.patch`,
`ng47-rejection.json` and `ng47-suppression-summary.json`.

A restored-NG46 capture keys each actual geometry range rather than only its
material role. It finds two distinct216-index/76-vertex glass meshes, each used
by color and normal passes. The original32063332B9D4BB4B hash qualifies one;
8AEFB2A863902932 qualifies the other. Their positions differ, so index
normalization does not merge them. Body CF74A4E0366EDF68 and detail
1E9B17EA168F7F0C retain their captured identities. This is four material roles
and six native submesh submissions, not a single glass mesh.

The corrected observer follows the actual context and both indexed APIs. A
native disposable fixture validates suppressed/passing paths, both glass hashes,
context ownership and cold-read counters. Its NG46 control observes218 body,
216 detail and866 glass indexed API calls, plus2162 hand,2167 watch-body and9868
other watch calls. This establishes working positive controls before NG48.

NG48 suppresses only the qualified native first-person assembly while physical
presentation owns it. It admits both captured glass meshes and does not rely on
one shared shader permutation. The experimental range cache retains the actual
computed fingerprint, so a second approved comparison reuses the same readback.
The ordinary bool cache remains its original type and semantics. Both versions
of the cache fixture pass19 checks, including failed comparisons/acquisitions,
range rejection, and context/generation invalidation. Both Release builds pass44
boundaries. Across3,362,816 normal text bytes, only8 diagnostic source-line
immediates differ;19 affected normal functions remain identical.

NG48 DLL99B7EAA11E77D8663C4C08B93EEF1D6B4DCDBFD8994E80BFC0CC60EA90FD8A27;
PDB B393BA249FA9A5D2AC9415D0E6E9FF181B53CCADD212F8C740F84EEB07B6B125.
`ng48-preinstall` retains NG46. In `suppression-cycle-01`, all108 body,107 detail
and428 glass native submissions qualify; zero corresponding indexed calls reach
either API. Hand/watch controls remain active. Eight cold reads cover119,488
bytes,8.9409ms total,4.072ms maximum observed read. First-use hitch risk is not
physical-headset accepted. `suppression-steady-01` repeats complete suppression
and both native actions with zero readbacks/cost. Both cycles end known,
unworn and unheld.

`stereo-regression-01` passes834 complete stereo submissions per mask part,
833 continuous actual-history comparisons, all camera/arm/watch/clear-contact
observers and unchanged right finger/palm rows. Native wall verification with
the restored preferred hand pose samples70 valid frames:68 target overlaps,
zero solved overlaps, max4 solver queries, no invalid independent inspections.
Withdrawal samples71 valid clear targets, zero retained correction or overlaps.
The Legacy normal/prologue contact and healing grip offline audits still pass;
all source-reading audits expand the shared pose initializer explicitly.

One matched uninstrumented12-second simulator cycle pair has GPU mean
7.20035->7.20247ms, p95 7.93998->7.94544ms. Compositor timestamp cadence is
16.66682->16.66711ms mean, p95 17.54612->17.47344ms and p99
18.02139->17.78122ms. These are one simulator pair, not physical-headset or
hardware-parity acceptance. CSV client interval values are reported separately
from actual compositor timestamp intervals. Damage/outfit coverage and the
remaining equipment/knife/Helsing/analog/UI work remain open.


## NG49 measured native mask damage variants

NG48's healthy assembly qualification did not cover the additional native glass
range selected for damage. Guarded private trials set only the verified mask
actor's condition float, on its existing controller-input thread. The native
selector chose o3bone at0.65, o4bone at0.35 and o5bone at0.15. Each successful
trial restored the exact original four bytes, observed health1.0/state255 and
returned to o2bone. Player health and protected/public profiles were not edited.
The private profile was backed up before the trials.

Each damaged selector contributes one additional216-index/76-vertex range,
shared by its color and normal passes. Captured raw index+vertex FNV1a hashes:

| Native selection | Added glass geometry |
| --- | --- |
| o3bone | EC95DE99CD73644C |
| o4bone | 85C0BB3AC4E07E92 |
| o5bone | 3CC9D65944042DC6 |

Evidence: `ng48-damage-geometry-02/health-o{3,4,5}-geometry-v2` and
`ng48-o{3,4,5}-geometry-v2-summary.json`. The healthy shared geometry, body and
detail retain their existing qualifications. These are measured ranges, not an
inferred geometry normalization or a broader shader/count-only suppression.

The first capture's diagnostic retained a suppressed draw's TLS identity after
return; a later unrelated callback failed its shader-ownership assertion. The
probe host terminated only its owned game, and the next run used the saved
intact private profile. The observer now clears TLS on draw return; a disposable
native fixture confirms a suppressed draw cannot contaminate a later callback.
An NG49 trial also stopped at startup because its cycle observer retained an
NG48 hash guard; its corrected version checks all guards against the candidate
and resolves the action observer by its exact PDB symbol. Neither diagnostic
failure establishes a product failure or successful runtime coverage.

NG49 adds only these three measured geometry fingerprints to the experimental
FP suppression branch, retaining physical ownership, native viewport/stream
requirements and the existing cached fingerprint comparisons. No additional
camera, surface, physics query or shipping diagnostic is introduced. Both
Release builds pass44 boundary checks. Across3,362,816 ordinary-build text
bytes, seven changed bytes are six diagnostic source-line immediates(+7);
19 affected ordinary functions remain identical to NG48.

DLL85F6D8FC6707D4D938FB713C4BDED03AF9065BECF73768DD062E26E0449EFF20;
PDB C424022561F0D217F5EA8B5B57A41E0A3E1C76D7A28AA0E3F5B27737A18A2C4B.
`ng49-preinstall` preserves verified NG48 DLL/PDB, settings, launcher and notes.
Diagnostic suppression and stereo-history fixtures pass before game injection.

In `ng49-damaged-mask-02`, all three `health-o{3,4,5}-01` trials qualify every
native FP submission and observe zero corresponding calls across both indexed
APIs, with active hand/watch positive controls. Native equip/removal succeeds
in each trial; each ends intact, known unworn and unheld. Replacement mask
parts each render497/500/501 frames respectively, with two GPU draws per frame,
zero draw/history errors and observed cracked state. First o3 use performs
8 reads/119,488 bytes/7.127ms aggregate; new o4 and o5 ranges each perform just
2 reads/2,864 bytes,4.6833ms and5.7707ms aggregate respectively. These cold
stalls remain a physical-headset acceptance risk. `health-o5-warm-01` repeats
complete suppression and native actions with zero reads/bytes/cost.

`healthy-core-01` also qualifies all108 body,107 detail and428 glass entries,
with zero native indexed calls and positive controls. Both actions pass. Its
494 replacement-mask frames have988 draws per part and zero draw/history
errors. The core observers record593 camera frames without errors,1541 valid
arm publications per side,3084 stereo arm submissions with3078 matching
history comparisons,6712 watch records/13424 eye draws without errors, and
1543 valid clear-hand solves without failures or duplicate queries. Right
finger/palm rows remain unchanged. All66 protected-original checks pass.

This extends the normal-outfit simulator checkpoint to intact and all measured
damage selections. It does not establish physical-headset acceptance, other
outfit mask pickup, Survival coverage, or full equipment/knife/Helsing/analog/UI
parity. No new frame-time comparison is claimed for this allowlist-only change.

NG50 outfit contact investigation (2026-10-26, private trial; not yet promoted):
the Legacy authored free-hand pose/map also applies to Armory and Ranger, and
the opening outfit has its own embedded nineteen-transform pose. The native
Armory geometry matches Legacy exactly; Ranger positions, weights and indices
match while42 material bytes differ. Neither gloved hand fits the normal
contact box exactly. Offline measurements isolate each disconnected hand,
apply the existing Legacy wrist plane, and bound1198 Armory/1085 Ranger
vertices. `Tools/audit_nextgen_hand_contact.py` independently checks the exact
geometry fingerprints, bone maps, rigid frames and tight float32 bounds.
Opening retains its existing calibrated box. No padded equipment targets are
introduced. The existing contact descriptor carries an experimental-only
shape selector; consumers reuse it without another physics query or scene scan.

The trial preserves all native right-hand finger/palm payloads. Its1783 pose
checks and both Release builds pass; the entire normal build `.text` section
(3,362,816 bytes) is byte-identical to NG49. These checks do not establish
runtime or headset acceptance. Candidate DLL is
`E4F54732D3F50E631A387EEC3E990E325534AD8B42A53FDC2EA7045578E5A60E`;
`ng50-preinstall` preserves NG49 and the public launcher remains pinned to NG49.

Normal core checks pass. Armory also passes arm/contact, mask replacement,
qualified native suppression and native equip/removal checks. Its eight watch
history discontinuities occur on two unsolved native animation frames and are
reproduced exactly by the restored NG49 native-action control. They remain a
known baseline limitation. Armory clear-space collision probes do not yet
provide positive wall coverage for the newly frozen, smaller hand shape.

The first Ranger trial passes arm palettes/history, clear-hand solves and mask
render/suppression/actions, but the watch observer reports96 target mismatches
on a60-index draw during native mask animation. NG49 is immediately restored
and source preserved in stash `d41e13e7c7e867a631857766fd7dbf4d685ac112`.
`ng49-ranger-watch-control-01/native-mask-investigation-01` reproduces103 such
target mismatches. Saved transforms prove that the animated draw differs from
the native casing, so it does not meet the renderer's existing assembly
ownership qualification. The observer incorrectly required the watch target
for this draw. The corrected diagnostic checks assembly ownership after the
completed submission, retains binding/history/metadata checks for every draw,
and independently checks unowned draws against generic affine transport. The
unchanged NG50 trial is resumed only after this evidence; Ranger and opening
acceptance, positive gloved-hand collision, and timing remain pending.

Ranger repeat `ng50-ranger-contact-02/ranger-core-01` passes549 camera frames,
1631 arm publications per side,1631 stereo arm submissions/1630 matching
history pairs, and1632 unchanged right-hand payloads. All8175 watch records
(16350 eye draws) pass;95 unowned60-index animation draws also pass generic
affine transport. Mask parts each render478 frames/956 eye draws with no
draw/history errors. Every96 body/95 detail/380 glass native entry qualifies,
with zero corresponding indexed GPU calls and positive hand/watch controls.
Both native mask actions succeed and the mask ends known, unworn and unheld.
There are259 fresh Ranger shape2 contact samples and1632 clear-hand solves.

`known-wall-reference-01` independently locates the same native box collider as
the earlier Ranger positive test. `movement-map-02` measures controller/world
translation on all three axes; `movement-map-01` used the mask path by mistake
and is excluded. The measured wall path uses the actual capsule support and
native box face. `measured-wall-contact-01` records70 valid independent overlap
samples:10 overlapping requested targets,10 corrected poses, zero solved
overlaps or invalid inspections, and at most2 solver queries. All51 samples
after withdrawal are clear, return the requested pose exactly and retain no
correction. No player teleport, scene edit or product transform is used.

Opening repeat `ng50-opening-contact-02/opening-core-01` passes429 camera
frames,1510 arm publications per side,1510 stereo arm submissions/1509 matching
history pairs,1511 unchanged right payloads,7570 watch records/15140 eye draws
without errors, and1511 clear-hand solves. There are259 fresh prologue contact
samples. Native mask actions both succeed and end known/unworn/unheld. All
84 body/84 detail/336 glass native entries qualify with zero corresponding GPU
draws; replacement parts render423/422/422 frames with two draws each and no
draw/history errors.83 unowned animated60-index draws pass generic transport.

The first opening attempt was conservatively rejected by the diagnostic for
additional120-index native entries. NG49 and source were restored before
investigation (source stash19229e921a1c2ced31706fca31ff849d2a757f92).
`ng49-opening-census-01/native-fp-census-01` independently measures1200 idle
calls of the distinct shader pair `AA846F816529254D/DAD587CAB2EEB6B5`, strides
32/112 and FP viewport0..0.04, with no identity mismatch or overflow. This is
separately counted in the revised observer; the disposable preflight covers
both measured unrelated pairs. The unchanged product candidate is then resumed.

The first NG49/NG50 opening timing pair uses the same immutable save seed,
runtime/settings and controller sequence, with726 frames per12-second capture
and no timing hooks in the game. Camera samples differ3.84mm/0.0061degrees,
so this is a close scene/input comparison, not identical native animation state.
Mean GPU time is10.7394/11.0924ms; p95 is11.8479/12.3459ms. Mean compositor
cadence is16.66594/16.66703ms. The candidate's higher GPU sample remains an
explicit follow-up; no performance parity, regression attribution, allocation
pressure or physical-headset acceptance is claimed from this single pair.
Receipts and complete distributions are in `ng50-performance-comparison.json`.

The unchanged candidate's second726-frame capture averages10.2865ms GPU,
p95 10.8200ms. Within-build variation exceeds the initial0.353ms build delta;
the first pair cannot attribute a regression. This does not establish final
integrated performance acceptance. See `ng50-repeat-timing-summary.json`.

Opening `measured-contact-01` replays a retained native contact centre using
the measured controller/world Jacobian. The native scene independently reports
five overlapping shapes there (four triangle meshes and one convex). All70
runtime samples are valid,8 overlapping requested targets are corrected, every
solved pose is clear, and the solver uses at most4 queries. All51 withdrawal
samples return the clear requested pose exactly without retained correction.

Armory `ng50-armory-contact-03` measures the same native box and controller
Jacobian. The saved start is outside bounded controller reach, so a single
400ms native strafe moves closer. The first path remains clear because its
immediate post-walk reference differs29.5mm from the settled baseline captured
in that path; it provides no positive-contact acceptance. The next path reuses
the independently observed settled baseline with unchanged heading/Jacobian.
`settled-wall-contact-01` passes71 valid samples,10 overlapping/corrected targets,
zero solved overlaps/invalid inspections, and at most4 queries. All52 withdrawal
samples return the clear requested pose exactly, with no retained correction.
These are fixture inputs and read-only native inspections; no product collision
adjustment, expanded bounds or player teleport is introduced during these tests.

NG50 now completes the current canonical hand/contact/mask simulator checkpoint
across normal, Armory, Ranger and opening saved scenes. The known eight Armory
watch discontinuities at native animation ownership transitions remain disclosed.
Full C25 feature parity and final integrated/headset acceptance remain open;
continue with the finite checklist at the beginning of this document.
# NG51b syringe checkpoint — October 26

The next equipment port reuses the accepted C25 injector, grip and interaction
state machine. The scoped Next-Gen inventory reader and native heal/consume/cue
adapters have been implemented. The normal Release `.text` remains byte-identical
to NG50 (3,362,816 bytes). No global Legacy player resolver was enabled.

Measured native medkit action 44 selects a syringe, calls player healing at
`+1E5310` (duration 3, strength 10), and changes stock from 31 to 27. The accepted
animation-free sequence was independently exercised in the private profile:
select the lowest available bit, native heal, native event at `+330640`, then cue
after confirmed consumption. Stock changed 10 to 8, selected returned to 255,
the native cue helper returned safely, and the diagnostic health fixture was
restored to its original value. No product health write was added.

The native medkit assembly contains the original rigid bone-7 injector: all 420
vertices and 1,248 indices match the accepted stored asset exactly after the
existing palette remap. The new opaque equipment path reuses the mask factory's
measured Next-Gen shader, bindings, identity palettes and existing 4/2/1 outputs;
it allocates no additional camera, output surface or physics query. Five stored
injectors passed 4,205 stereo replays / 8,410 direct eye draws with matching
112-byte instance metadata and per-slot previous transforms.

The initial draw observer also counted nested driver calls. NG50 was restored
before investigation; caller tracing on the unchanged candidate separated the
driver's own calls from the mod's two direct calls per replay. No renderer
adjustment was made for that diagnostic discrepancy. A disposable fixture checks
all five slot identities, both eye pointers, frame history and draw ABI before
the observer is used in Metro.

A measured controller path acquired slot 0, retained its fixed grip, returned it
on release, and cleared equipment-menu ownership without healing or consumption.
That run also passed all 4,210 stereo replays / 8,420 direct eye draws. Inspection
then identified the Next-Gen dispatch branch's early return before queued healing;
NG51b adds the scoped healing call at that existing input-thread boundary.

The Next-Gen catalogue originally selected the stock medkit clip despite the
Legacy replacement archive being present. A separate prepared Next-Gen archive
uses the accepted custom Ogg, the Next-Gen catalogue GUID and the exact original
116,697-frame mono/44.1 kHz duration. Only its one primary catalogue entry and new
archive record change; all 83,325 other entries and opaque catalogue bytes are
verified preserved. The original catalogue and NG50 DLL/PDB are backed up in
`Builds/nextgen-experimental-20261024/ng51-preinstall`.

NG51b's measured left-hand body-injection sequence passed: a trigger held during
pickup/contact did not consume stock; release/repress produced one native heal,
one cue and stock 31 to 30. Continued holding caused no additional use. Final
health is 1, visible count is four, held slot is -1 and input suppression clears.
The isolated health fixture was restored. All 4,690 stereo submissions / 9,380
direct eye draws passed metadata and per-slot history checks. The existing
shared injection suite passes 227 sequencing/stock/refusal checks.

An earlier no-heal diagnostic was caused by attaching entry hooks before the
adapter's cached first-use code-signature check. The unchanged candidate passed
after original code validation preceded observation. The first converted core
observer also retained addresses in conditional/nested arithmetic expressions;
the converter now parses and accounts for all 110 DLL-base calls. These were
diagnostic corrections, not nearby product adjustments. NG50 was restored
between failed trials.

Integrated Armory regression passes 398 camera frames, 1,461 stereo arm
submissions / 2,922 eye draws, unchanged right-hand payloads, 5,929 watch records
and 1,462 valid clear-contact solves. The same eight previously recorded native
watch transition discontinuities remain. Each mask part passes 414 stereo
replays; native duplicate suppression and both mask actions pass. A separate
observer at the actual draw setup confirms 841 opaque mask replays / 1,682 eye
draws, matching history and no argument errors. Hooking the call instruction
itself was unsupported by Frida; the preceding setup instructions were verified
with the exact candidate machine bytes before that observation.

NG51b DLL is `098376B43D79922EA6313F50961187C7A8F3A5235707B5E3CC97A8B8249E6FB0`.
The implementation and matching normal build are saved locally. The experimental
launcher is advanced to this checkpoint with NG50 DLL/PDB/catalogue recovery in
`Builds/nextgen-experimental-20261024/ng51-preinstall`. The regular Steam C25
installation and independent Legacy copy remain protected (66 original checks).
Opposite-hand injection, right-hand pickup and physical-headset acceptance remain
open. These simulator results complete the measured left-hand/body syringe
checkpoint, not the full equipment checklist or Next-Gen port.

## NG52 filter checkpoint — October 26

The scoped Next-Gen filter adapter reads the existing type-4 mask and type-8
reserve cache, validates their exact vtables/getters and retains no inventory
pointers. Equipment `+180` is now `+4E5950`; reserve getter `+1D75B0` and active
getter `+4E59A0` retain the accepted separate rounding. The measured native
replacement is `+32ACA0`, with the same forced argument and owner reference as
Legacy. A private native control transfers 300 seconds from reserve to active,
preserving the total 484. No product inventory writes or Legacy resolver change
were introduced.

The original 42-vertex/120-index rim and 391-vertex/1,308-index body, atlas and
timer assets are byte-identical to the accepted Legacy copy. Their shared
opaque material/palette is identical. The two unchanged mesh streams are packed
into one immutable buffer with distinct ranges, using the already measured
Next-Gen opaque adapter. The accepted C25 mount, grip, mouth limits, rise,
20-degree twist, curved timer and cancellation logic are reused. Existing
camera, lighting and stereo outputs are shared; no new camera, render surface,
physics query or device enumeration is added. The timer updates only when its
displayed seconds change.

`ng52-filter-01/filter-render-measure-01` passes 1,682 stereo range replays /
3,364 eye draws, with matching history/metadata and zero errors. A measured
pickup path passes acquisition, retained grip and return without consumption or
replacement; its 1,678 replays / 3,356 eye draws also pass. The insertion/twist
path issues exactly one forced native replacement despite continued grip:
reserve 184 to 84, active 200 to 300, total/readout 384 throughout. Release
clears held/hidden/pending state. The bounded private depletion fixture restores
the original 184 reserve / 300 active; readout returns to 484. All 1,242 replays /
2,484 eye draws in that test pass. The existing input fixture now compiles with
the current contact macros and passes 106 checks; timer checks pass 18.

Integrated Armory core components pass 417 camera frames, 1,482 stereo arm
submissions / 2,964 eye draws, 6,008 watch records / 12,016 eye draws, 1,483 clear
contact solves and both mask actions. The known eight native watch transition
discontinuities remain. All three mask parts pass 424 replays each; native
duplicate suppression passes. The host timeout was mistakenly 29 seconds while
the final marker is scheduled at 30: all eight required component reports were
saved and independently asserted before the host closed its owned game.
This is recorded as a harness completion error, not a clean host completion.
NG51b was restored before diagnosing the bound; future core runs allow at least
32 seconds. No product adjustment followed that harness error.

NG52 DLL is `56CD39EF15F57D19BB847B7985095BE56DEB1945A73E0C94CDE92BCD00D5F9E1`.
Both Release builds and binary-boundary/camera audits pass; all 3,362,816 bytes of
normal Release `.text` remain identical to NG51b. Recovery to NG51b is retained
in `Builds/nextgen-experimental-20261024/ng52-preinstall`, including the old
launcher pin and catalogue. All 66 protected original checks pass. Right-hand
filter pickup remains part of the shared-hand port; clear visual/headset
acceptance and final integrated performance remain open. Continue the finite
checklist; this checkpoint does not complete the port.

# Physical healing: asset selection and next steps

User requests a syringe on the right chest, grabbed with the left hand, healing
by deliberate needle contact with the right hand or body capsule. Left-hand use
is an interpretation communicated to the user, not an explicit handedness answer.

Private comparison:
C:/Projects/Metro2033ReduxVR/Builds/healing-asset-inventory-20260928/Syringe_Comparison.blend
01: dynamic/objects/shprits/shprits.model: standalone syringe, original texture
props34/props34_shprich, two-bone animated source. Rest geometry inspection only.
02: dynamic/hud/weapon/med_kit/med_kit.model: isolated uncapped shprits_0 injector.
Bone 7 (packed palette offset 21), full rigid weight in vertex component z.
Original geometry and props/props_first_aid texture retained; cap bone 0 excluded.
03: complete first-person medkit reference with five injectors and their caps.
Models normalized to equal display size in Blender ONLY. Runtime scale/pose is
not established for the standalone syringe. Source originals remain unchanged.
Also found static/wm/medik/shpritsi.model (scene prop) and two weapon attachment
medkit models; extracted privately, not shown as syringe candidates.

Build script/import report/preview/extracted models and textures are beside blend.
No runtime implementation or deployment yet; await model choice.

Existing native input: VRPose.cpp around 10610 and 10625 maps equipment-wheel
and ordinary medkit shortcuts to XINPUT_GAMEPAD_DPAD_DOWN. This establishes the
input route, not equivalence of healing consumers or an animation-free native
healing entry point. Trace that consumer before selecting the final use action.
Do not change health directly or invent inventory offsets. Need rejection handling
(full health/no kits/native busy), one use per grab, rearm, and accurate needle
contact independent of the chest pickup region. Shared inferred body frame can
provide a torso interaction volume; actual engine capsule access is unproven.

Accepted filter baseline preserved at Builds/healing-implementation-20260928:
baseline.dll, baseline.pdb, baseline.json. SHA256:
0FF27CAA8EA1E14860C27D50E0A9A4B3BAE1830F8E24C2010F53673E91CCFC9D
Installed DLL verified identical. Filter acceptance recorded, no depth changes.
User cares strongly about efficiency; reuse existing equipment infrastructure.

## Candidate 01: five-slot chest row

User selected 02 and approved up to five visible/grabbable injectors. User explicitly
approved KEEPING the native medkit animation for this first test; removing it is
not part of this candidate. No native health/inventory writes or animation hooks.

Native evidence: equipment cache +0x38+7*8 -> item, vtable+0x448 resolves
+0x1D6440 (subtract 0x430), resulting medkit object's +0x478 low five bits.
Native +0x346C60 counts exactly those bits; +0x346680 initializes/clamps five;
pickup +0x346811 fills bits and +0x346F70 clears the selected bit on consumption.
Live read-only checks matched user reports: 31/five before quick heal, 27/four
after quick heal. Both reported native inventory count and player health=1 at
snapshot time; live snapshots do not by themselves establish the health timing.
Reader validates populated cache, getter/cast identities and bounded flags.

Native cplayer action +0x289280 calls equipment action 44 (medkit) then UI update.
Full first 21 bytes checked against reference dump and guarded at runtime before
calling. Executed only once per physical injection, on existing native input-thread
dispatch path, after fresh player identity/count/menu checks. Retains game's
refusal and consumption semantics. No optimistic inventory decrement: refused
attempt keeps the held injector; release and regrab to retry. Zero stock hides row.

Original injector: 420 vertices, 416 triangles, rigid shprits_0 bone 7, cap omitted.
All triangle boundaries verified unmixed. Packed positions/normals/UVs preserved;
only palette index remapped to zero. Exact native scale 3/8192. Bounds and needle
landmark documented in private package manifest. Mesh mount centres the exact
bounds and rotates authored +Z needle axis to +Y. Native opaque shader adapter
and original first-aid albedo/bump; exact source weapon shader matching not claimed.

UX mount positions: body-local x=.12+.035*slot, y=-.25, z=.10 metres. Nearest
rendered-palm contact chooses one occupied slot; same shared attachment as filter.
Lift at least 12cm away before injection arms, then advance needle at least 2.5cm
into target. Torso target: inferred-body vertical capsule y=[-.65,-.25], z=-.08,
radius .18m. Right hand: 5cm target centred at tracked grip. These are explicit
interaction volumes, not measured engine/hand-mesh collision surfaces. Current
controller movement is required at contact so moving the head/body alone does
not inject. Returns unused syringe on release; menu/tracking/epoch/player loss
cancel. Existing mask/filter/charger priority and manual heal remain available.

Reuses current-frame HMD/left poses; adds right pose to the same snapshot from
already cached role/poses. No extra input-device queries, physics queries, cameras,
surfaces, per-frame logs, allocations or readbacks. One shared cached GPU asset;
zero to five draws per eye. Existing renderer/body/camera/depth code unchanged.
NativeHeal renderer only added at existing phase boundary.

Validation: release build, 62 actual input/native reader fixture checks, 257 GPU
asset/state checks each WARP and hardware; release diagnostic-name audit passed.
Compared VRPose/coordinator changes against preserved accepted filter sources:
only new healing integration and shared right-pose field/copy; original equipment
logic unchanged. No all-device compatibility or measured frame-time claim.
Needs headset acceptance of row visibility/spacing, pickup, right-hand/torso needle
contact and one-stock consumption. Baseline and rollback are preserved.

Installed candidate SHA256: A8BAF731E02D878268D10189E7D6336F39D68C97D5C3F168587D11AB17DF700E
Archive/receipt/rollback: Builds/healing-implementation-20260928/candidate-01.

## Failed first test and diagnostic 02
User confirmed pickup works, but syringes appear too small and neither torso nor
right-hand contact heals. Candidate 01 was restored to the accepted filter baseline.
Diagnostic 02 doubles mesh size and the matching needle endpoint (15.967cm length).
No speculative healing gate changes. Records up to four grabs, 2048 fixed-size
records each; health, contact/arming/stroke checks, native dispatch rejection and
return codes. No per-frame formatting, allocation, file I/O or GPU readback; file
flush occurs on release/cancel. METRO_HEALING_TRACE must be disabled for release.
62 input tests pass with trace enabled, binary record format and four-session limit
verified, exact authored needle transform agrees with interaction endpoint.
Build succeeded. Runtime healing cause remains pending an injured headset attempt.
Installed archive/receipt/rollback: Builds/healing-implementation-20260928/diagnostic-02.

## September 29: runtime diagnosis and candidate 03
Diagnostic 02 trace preserved at diagnostic-02/runtime-trace.bin. Three grabs,
201/235/140 sample frames. Health 0.297–0.356 during first grab proves injury.
First contact frame 3882: armed, pull .295m, needle-axis travel -.0479m, so no
request; later two grabs never contacted. No native dispatch event occurred.
Restored accepted filter DLL before changes. Native action is still unverified.

User requested easier pickup and fixed needle-down grip, illustrated in screenshot.
Candidate 03 replaces palm-centre-in-narrow-slot pickup with 15-axis SAT of existing
measured hand OBB and exact enlarged syringe bounds; nearest overlapping slot wins.
No charger/filter/mask collision change. Fixed grip derives centre from proximal/
distal finger mesh centroids and axis from index to little finger in the established
preferred hand pose (private Builds/healing-implementation-20260929/grip).
This is a mesh-derived artistic grip; natural appearance needs headset acceptance.
Held render directly uses completed hand instance times the same fixed grip used
by input. Input reverses shared head/eye/world-scale conversion and reuses the
existing pose descriptor (frame/epoch/device/recenter checked). Removes healing's
arbitrary acquisition orientation and render-only relative attachment.

110 actual input checks pass: inventory, target actions, one-shot, cancellation,
stationary-controller protection, overlap/miss, and nonzero-eye/world-scale grip
agreement. Build passes. VRPose.cpp/.h and project unchanged from diagnostic 02;
other equipment paths unchanged. No additional physics, scans, devices, draw calls
or GPU resources. Existing bounded trace retained for native-call diagnosis, not
for final release. Runtime/visual acceptance pending. Installed candidate receipt
and accepted-baseline rollback: Builds/healing-implementation-20260929/candidate-03.

## Candidate 03 acceptance and candidate 04
User confirmed body healing, requested slight needle rotation away from pinky,
and reported right-hand failure. Trace candidate-03/runtime-trace.bin: session 3
native dispatch/return (10/14), inventory decrease (16); body entry forward .0264m.
Other sessions closest tracked-right-origin distance .129–.133m, no contact. At
least session 2 was injured (health .45), so full health did not explain all misses.
Root cause: hand target used controller origin, while rendered bare hand has its
own anatomical palm pivot and calibration offsets. Preserve candidate 03 DLL/PDB
as candidate 04 rollback baseline; its body-heal path is runtime verified.

Candidate 04 publishes the already-solved non-combat right-hand palm target from
the CPU render path (no new readback, palette evaluation, mesh search or physics).
Reverses scene/head/eye/world-scale coordinates, caches controller-local palm,
and evaluates it with shared current-frame right pose. Frame <=1, epoch, recenter,
device and tracking validity guards. Existing 5cm interaction sphere now follows
that palm, not controller origin. Stale/absent publication disables hand contact;
no guessed weapon-held-hand fallback. Body target/gesture/native action unchanged.
Grip tilted outward by 10 degrees about measured grip X; this is a user-requested
artistic adjustment, visual acceptance pending, not an asserted measured angle.
121 input checks pass including offset-palm healing and stale-target rejection;
build passes. Shared render diff only publishes existing target; VRPose.cpp unchanged.
Bounded diagnostic remains enabled for next runtime check. Candidate-04 archive
includes source, DLL/PDB, receipt and restore-accepted.ps1 restoring candidate 03.

## Candidate 04 rejected; diagnostic 05
User reports tilt moved further into pinky and hand healing still fails. Restored
candidate 03 immediately; preserved candidate-04/runtime-trace.bin. Two sessions,
403/1258 samples, rightKnown bit 8 absent for ALL frames; second attempt health .35.
Thus hand contact was disabled, not merely too far away. Existing trace cannot
distinguish no publisher call vs snapshot/right tracking rejection vs stale target.
Do not claim a root cause beyond that or tune the collision radius.
Diagnostic 05 reverses artistic tilt to -10 degrees from original candidate 03.
Records right route and publication provenance in existing bounded trace (no added
file I/O, allocation, GPU query or per-frame formatting). Row flags: original low
4 bits; reason in bits4–7 (0=no call,1=snapshot unavailable,2=right tracking absent,
3=transform failure,4=valid publication); bit8=storedKnown;bit9=snapshot rightValid.
value[10]=publish call count, [11]=target age frames, [12]=fresh route flags or -1.
Route flags 1=combined right draw,2=rightHandOnly,4=independentRightHand,8=freezeEmptyHand.
These replace the old redundant axis columns; row format/remaining fields unchanged.
121 checks and build pass. No hand-heal fix claimed; runtime routing test required.
Rollback baseline remains candidate 03 with user-confirmed body healing.

## Diagnostic 05 result and candidate 06
User requested original grip rotation, defer tuning, and whole-hand injection.
Restored candidate 03 before implementation. Diagnostic-05/runtime-trace.bin shows
route=1 on every sample (combined hand, weapon-attached; not independent/frozen).
Palm publisher count remained 462 while its age grew 176–3252 frames. Valid last
publication existed but was stale throughout tests; health .276 during session 1.
Root cause confirmed: publishing only independent bare-hand placement omitted the
actual weapon-attached hand path. Holster instruction did not select that route.

Candidate 06 restores ModelFromGrip exactly to candidate 03. Uses native right
hand from wrist plane through palm/thumb/fingers, 1088 vertices / 17 bone influence
bounds. Each nonzero influence's bind bounds transformed through actual uploaded
bone palette and final model-to-controller parent yields a conservative full-hand
AABB. Convex skinning guarantees containment (43,520 vertex checks / 40 random
articulated palettes passed). Box is intentionally an interaction volume, not exact
triangle collision. No extra controller-origin sphere or palm-only fallback.

At the combined right-hand draw, reuse independent CPU parent or original dynamic
instance shadow plus same ApplyWeaponParamsCPU used by renderer's GPU algorithm.
Reuse uploaded palette cache with first-frame fail-closed registration. No new GPU
readback or mesh scan, no new render resource or physics query. Evaluate 17*8 bounds
corners once/frame and publish controller-local bounds with existing freshness,
epoch, recenter, device guards. Covers normal audited 12132-index hand; unknown
skeleton families remain unsupported instead of guessed. Body path unchanged.
129 input/reader/one-shot/cancellation/offset/full-hand-bound checks and build pass.
Headset/runtime acceptance pending. Diagnostic still enabled, remove for release.
Candidate-06 receipt/source/DLL/PDB/rollback preserve candidate 03 body-healing baseline.

## Candidate 06 runtime result / candidate 07
Restored candidate 03 after failed hand test; candidate-06/runtime-trace.bin saved.
Right target now valid/fresh every sampled frame (publisher1676->2267, age1).
Health .257; right contacts at frames3604 and3769 entered armed with forward
-.0879m and .00136m respectively. Gesture only tested initial envelope entry,
then disarmed while the needle continued inward. Frame3604 contact remains156
frames; forward increases toward zero after rejection. Thus contact publication
is confirmed repaired; instantaneous entry gate blocks subsequent injection.

Candidate07 preserves armed state during right-hand overlap and records controller
position/needle direction at entry. Accepts >=.025m actual controller translation
along that direction while still inside hand. Leaving hand resets entry; pickup
still requires .12m withdrawal outside targets. Rotation/head/target movement alone
cannot contribute. Existing body condition retained; one-shot native request and
actual inventory-consumption observation unchanged. Original candidate03 rotation
and candidate06 whole-hand geometry retained. New case tests enter-before-threshold,
continue inward, stationary needle/target motion, and no duplicate request.
143 checks and build pass. No shared renderer changes this candidate, constant
arithmetic only in held-input path. Runtime hand-heal acceptance pending.
Archive/receipt/rollback: candidate-07, baseline candidate03 body healing.

## Candidate 07 rejected / candidate 08 contact policy
Candidate07/runtime-trace.bin: injury .2757, fresh hand target throughout, armed
entry3324, then290 continuous armed/contact samples. No dispatch. Original stroke
forward remains <=0. Trace did not record rightAdvance; precise entry-axis motion
cannot be reconstructed, so do not claim a measured rightAdvance value. Controller
contact/arming were working; the prescribed axial-stroke policy still did not accept
user's gesture. Restored candidate03 before changes.

Candidate08 deliberately changes hand UX to needle contact after withdrawal and
actual hand travel, without a prescribed axial direction. Still requires grip,
12cm draw clear of targets, >=2.5cm controller travel after arming, current controller
motion, actual tip inside fresh whole-hand bounds, and native game eligibility.
A rotated approach is allowed; stationary syringe with moving target cannot inject.
Body's existing directional gate unchanged. Original grip unchanged. Removes the
right-entry axis accumulator. This is an explicit interaction-policy correction,
not a claim that previous recorded motion met the discarded threshold.
149 checks pass including negative-axis/angled contact, stationary-target movement,
continued injection, one-shot and cancellation. Build passes. Headset acceptance
pending; bounded trace retained. Archive/receipt/rollback candidate08 -> candidate03.

## Candidate 09: explicit contact-only hand policy
User clarified that needle contact anywhere on hand should heal at every angle,
without gesture requirements. Hand path now requires only held syringe plus valid
needle/whole-hand overlap; no withdrawal/arming, travel, velocity, axial direction,
or requirement for left hand to be the moving hand. Native health/inventory rules,
one request per grab, tracking/menu cancellation retained. Original grip and body
motion gate unchanged. Replaced obsolete hand no-motion-negative test with positive
stationary-held-needle/right-hand-contact test, plus one-shot check. 142 tests and
build pass; runtime acceptance pending. Candidate08 preserved as previous.dll/pdb;
rollback baseline remains candidate03 body-healing build. Bounded trace remains
pending successful headset check and release cleanup.

## Candidate 09 works; candidate 10 trigger confirmation
User confirms hand healing now works, but rack-adjacent right hand causes automatic
healing on pickup. Explicitly requested left-trigger confirmation for BOTH body and
hand, and suppress equipment menu while syringe is held. Candidate09 preserved as
candidate10 baseline (runtime contact verified); original grip remains unchanged.

Candidate10: either target contact + LT >.5 using already-read controller state.
No movement/angle/withdrawal requirement for either target. Trigger held before
pickup must release once; thereafter hold trigger and contact, or contact then pull
trigger. One request per grab retained. PublishPadButtons resets modifier-only hold
timer while healing owns grip, so wheel cannot appear. Ownership persists through
drop until LT release, avoiding wheel opening from the same held trigger. Other
modifier chords/mappings are untouched; no added input polling or render resources.
163 input checks include both targets waiting for trigger, preheld-trigger rejection,
one-shot, suppression during carry/drop/until trigger release, and cancellation.
Build passes; headset acceptance pending. Diagnostic still bounded/enabled until
final validation, then remove for release. Candidate10 rollback restores candidate09.

## Trigger healing accepted; animation removal investigation
User accepted candidate10 trigger confirmation/menu suppression. Requested no native
medkit animation, retaining healing sound (or a native syringe sound). Current DLL
26A49B... accepted and preserved at animation-investigation/accepted-trigger-healing.*.
No animation-removal candidate deployed.

Existing asset inventory includes sounds/interface/medkit/medkit_use_1.vba; no separate
syringe-named cue established. Native medkit event receiver346b80 takes secondary
receiver (main+8), compares event+8 to descriptor (receiver+1B0 -> -A8)+418; on match
resolves owner via receiver+110 reference and vslot710, calls player vslot11C0 with
descriptor408/40C floats, invokes main vslotEB8, then346ED0 posts native event8.
346A30 selects an occupied stock slot into484 and starts animation unless object
648->40 is set; meaning/writers of that flag NOT established, do not mutate it.
346F70 consumes selected slot for local owner, but last occupied slot for other
owners, then UI update. Earlier notes treating this as unconditional decrement are
incomplete. 346B40 routes to native track control69D3A0; this is NOT proven audio playback.
Do NOT assume event vslotEB8 is inventory consumption: base-vtable identity remains
pending live check; an offline constructor3465D0 writes B21210 whose EB8 slot is
33AB30, distinct from other tables where EB8 is346F70. Need actual medkit vtables
and callbacks from running accepted build to choose safe animation-free seam.

Asked user to load playable save and leave game running for read-only native
callback validation. No live writes/hooks or invented event objects deployed.
Native dump memory-layout imagebase7FF7A7F70000; addresses above are RVAs.

## Live callback identities and private runtime follow-up
Read-only actual medkit main vtable AB3870, secondary event vtable B22118.
Main +2E8=346F70, +EA8=346A30, +EB0=33AA20, +EB8=33AB30, +EC0=33ABA0.
Main and constructor B21210 agree on these slots. Player +11C0=1F66F0;
equipment +1C0=4FCDB0. Descriptor +408/+40C=[3,10] in initial menu object.
That object does NOT prove playable-save state.
33AB30 acts via medkit +4F0 subobject, lazy loads only if its flag permits;
+4F8 is null while unequipped in that snapshot. It invokes2615F0 ->69D210
with a resource from object+610+50; classification as sound is unproven.
39DCA0 interns medkit_idle alongside charger_track and hud_item_time_track;
346B40 uses that interned medkit_idle with69D3A0. Do not label this a sound API.

User asked to reuse prior autonomous runtime workflow, not request HMD movement.
Use private steamvr-null-controllers-v4 and sim-controller-v15 client capture/pulse.
Normal desktop mirror can crop away menus. Normal VR was exited through its
confirmation; private runtime verified using loaded driver plus live client status.
Accepted candidate10 DLL remains installed (no animation candidate yet).
Profile backed up in animation-investigation/simulator/profile-before.
Current private launch uses accepted DLL with child-only VR_PATHREG_OVERRIDE and
SteamAppId. Restore normal SteamVR at end; no global registry/settings edits.

## User-selected injection audio
User replaced the proposed original medkit audio with Downloads/freeeverythingxx-inject-sound-269721.mp3. Private source copy, unmodified PCM decode, and provenance/hash receipt are in C:/Projects/Metro2033ReduxVR/Builds/healing-audio-20260929 (syringe_use_source.mp3, syringe_use.wav, selected-cue.json). Use this cue for successful physical injection. No user editing of the original medkit WAV is needed. Runtime integration/animation removal remain pending; accepted candidate10 is unchanged.

## Candidate11 installed — animation-free injection and selected cue; runtime pending
Installed DLL F4E4B7461543B1714473681E7348E8446FFE8FA12B4E2EBA55DC4C44827AF4D1.
Archive/receipt: Builds/healing-implementation-20260929/candidate-11.
Accepted10 is previous.dll; original catalogue is content.previous.vfx. Restore
both (and previous.pdb) if this candidate fails before making another adjustment.

Gameplay read-only checks confirmed native slot255, stock31, descriptor parameters
3/10 and callback identities. Static dispatch tracing resolves native event8 to
vslot2E8=346F70. New action selects an occupied slot, invokes native healing1F66F0
and event posting346ED0, bypassing animation initiation and the EB8 model track.
Code signatures, owner identity, native eligibility4FCDB0 and native selected-slot
ownership guard invocation. Health/inventory remain native; exactly one observed
stock-bit removal permits the audio call. Unchanged stock leaves the request
pending, preventing duplicate effects; invalid context/player or other stock change
cancels observation. Trigger, contact, grip pose and menu suppression are unchanged.

Sound uses native entity helper6A5CB0 and intern63CB30 with schema
2033\\interface\\medkit\\medkit_use_1. Native lookup/play/emitter ownership was traced;
audibility remains unverified. The supplied MP3 was converted to mono44.1kHz Vorbis
and substitutes the shared medkit sample, so ordinary native quick-heal also uses
this cue. No new audio device, render resources, hooks or per-frame diagnostics.

Catalogue packaging preserves all unrelated bytes, including its opaque tail.
The old archive writer truncates that tail; it was NOT used for deployment.
Inverse byte-splice proof reproduces the original file exactly; only the target
sample record and new archive metadata differ. Raw extracted sample matches Ogg.
Original content archives remain untouched. Source/license provenance is private;
user described this audio as royalty free, redistribution terms not independently
verified.

Release build passed; 163 interaction and 227 native-sequence policy checks passed.
Release audit passed; healing trace and test harness disabled. Installed files
match package hashes. These checks do not establish runtime or headset correctness.
Metro and SteamVR were closed at final process check; no private runtime remains.
Next: injured-player injection must heal, consume exactly one syringe, play the
selected cue once and show no medkit animation. Test torso/hand with existing LT
confirmation. Native quick-heal animation remains its normal behavior.

## Candidate11 rejected and rolled back after injection crash
User reports immediate game exit on injection trigger, before any observed sound or
syringe removal. Restored accepted10 DLL 26A49B083C98D2E81B63904FA327CD1257C858B79C0A62C1D491A1E97D90EAB4,
previous PDB, and original content.vfx 5E8E8028EB2E5026F6659320E35093BD997A7DE37C29AFACA7DB200A86C9A991.
HealingVisualInput.inl also restored from candidate11/source-before. Failed helpers
are unreferenced and archived; new audio archive is unreferenced by original catalogue.
No new dump/Application Error event found; compatibility log archived but does not
identify the fault. Immediate timing does not prove audio was never reached.
Static call review cannot establish runtime thread/state safety. Root cause remains
unknown. Next required evidence is a bounded call-boundary/exception or exit trace
against accepted10 control; no further functional variation deployed.

## Candidate12 — measured crash cause corrected (2026-09-29)

Installed release DLL SHA256:
`9EBEDDECBA1E4643C51747AAED851ACC52A96658547857F1CE244947B649B87F`.
Package: `Builds/healing-implementation-20260929/candidate-12`.
Accepted10 rollback remains candidate11/previous.dll and previous.pdb; restore
candidate11/content.previous.vfx with it. Original archive data remains untouched.

Bounded native-input callback tracing reproduced the candidate11 crash with both
the replacement catalogue (PID79600) and original catalogue (PID79296). Healing
and consumption returned, stock changed31→30, and the sound helper returned before
an audio worker dereferenced a null file resource at Metro RVA86D2BF. A filename
trace (PID57096) measured the request as
`content\sounds\2033\interface\medkit\medkit_use_1.vba`.
The actual sample is `content\sounds\interface\medkit\medkit_use_1.vba`.
The entity helper6A5CB0 requires the sample name without the2033 schema prefix.
The earlier schema-based interpretation above was incorrect. No codec/archive
guess was used to fix this failure.

Correcting only the sound name in the diagnostic build passed the original-audio
control (PID48032) and replacement-audio run (PID79756): native eligibility true,
heal and consumption returned, exactly one bit removed, selected slot restored255,
health recovered from the isolated diagnostic fixture0.5 to1, and playback helper
returned once without an exception/game exit. The fixture and request reader are
compile-gated and absent from release. No save/player files changed; the sole
profile change was a user.cfg statistics counter, archived then restored.

Production now uses the verified animation-free native callbacks and corrected
sample path. Physical geometry, grip, trigger and menu-suppression code is exactly
unchanged from accepted10. Native quick-heal dispatch is untouched; the shared
sample replacement still affects its sound as previously disclosed. No renderer,
graphics API, headset-specific paths or additional audio device were introduced.
Idle dispatch returns immediately; no diagnostic polling, logging or capture is
compiled into release. Pending consumption uses the existing bounded inventory
reader. Release binary audit finds the correct sample name and no crash-request
or crash-log markers. Release build and163 interaction /227 native-sequence checks
passed. These static checks are not evidence of headset presentation correctness.

Custom audio catalogue/archive hashes still match candidate11/audio-package.json.
No change to that package was needed. Audibility and animation-free appearance in
the user's headset remain the final acceptance check; the isolated runtime proves
successful healing/consumption and survival of the previously crashing sound path.
The diagnostic game/private runtime were closed and normal SteamVR restarted.

## Candidate13 audio-only length correction (2026-09-29)

User heard brief speech, then varying choppy silence after the injection cue.
The packaged Ogg contains the selected clip only; its final-quarter-second PCM
correlation with the source is0.9979. Installed candidate12 hashes matched.
The original Ogg ends at116697 samples; replacement ended at48384.
Native reader86B100 reads `bytes_total` at86B175, divides by2 and channel count,
and stores the advertised sample count independently of the Ogg stream.
In sounds.bin, string-table entry10625 is `interface\medkit\medkit_use_1`;
its sample record references10625 at0x1BA4D0 and retains bytes_total233394
at0x1BA4E7 (116697 mono16-bit samples). Thus the short replacement violates
the unchanged native playback-length metadata. This supports the reported
playback-tail symptom; runtime confirmation of its removal is still pending.

Installed candidate13-audio preserves the selected sound and zero-pads PCM to
exactly116697 samples at44.1kHz mono, then encodes Vorbis. Ogg granule length
matches native metadata exactly; independently decoded output after1.15s is
entirely zero. Only the replacement archive and its two catalogue length fields
changed; unrelated catalogue bytes, sounds.bin, original archives and candidate12
DLL remain identical. No added hook, allocation, audio device or frame work.
The existing shared medkit sample remains the scope of this audio replacement.

Receipt/backups: `Builds/healing-implementation-20260929/candidate-13-audio`.
Catalogue SHA256 `9D35EB66C2137EA03ACA936E2CA99C5FB0D6DFFB1BAB04D9E36C1DA77242C7DA`;
archive SHA256 `A3349AD7F0F2D741ACBF83373DEF3A7D6C62F077640B0BEF1BBE4A51D0287AC1`.
If this fails, restore previous.vfx and previous.vfs0 before investigating further.
Game was closed for installation. No game/runtime launch was needed for this
offline format check. Next user acceptance: heal and listen for a clean ending.
Corroborating format reference (primary modder report; local bytes/native reader
are the decisive evidence):
https://ap-pro.ru/forums/topic/2341-neoficialnyy-instrumentariy-dlya-metro/page/3/#comments

User subsequently confirmed the candidate13 audio-length correction fixed the
extra sound. Physical syringe healing and its audio are accepted; preserve both
while refining filter input.

### 2026-09-29 — Held syringe finger clearance
User accepted half-size filter timer, then requested a slight translation of the
held syringe away from fingers to reduce pinky intersection. Examined original
preferred-hand grip mesh and previous rejected rotation history first. Grip +Z
points from curled finger centroids (Z -0.006..-0.014m) toward palm (Z +0.047m).
Translated original ModelFromGrip by0.01m along that measured axis, preserving its
entire basis. Direction is measured;1cm is artistic placement, not a proven runtime
collision clearance. Shared render/input grip means needle contact moves with it.
Chest row, pickup bounds, gesture/trigger, native healing/audio and other equipment
unchanged. Only HealingGeometry.h changed in production. No added runtime work.
163 healing checks (with pre-existing harness unused-forward C4189 suppressed),
Release build and14-name binary audit pass. Headset pinky clearance accepted by the user: "Yep, that's perfect."
Installed DLL 7D6075B57F060A3684E668A368A87C8CEEE40B12E15660BD31822D179560D09B. Package/receipt/source/accepted baseline:
Builds/syringe-grip-clearance-20260929. Baseline retains accepted half-size timer.
Game was closed; no game/runtime launch needed.

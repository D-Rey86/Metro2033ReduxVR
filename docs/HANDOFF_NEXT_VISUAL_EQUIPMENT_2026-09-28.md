# Next visual equipment: implementation handoff

**Superseded for current work:** Read [the September 30 accepted body-equipment handoff](HANDOFF_BODY_EQUIPMENT_2026-09-30.md). Equipment and the Body menu are now accepted; the private project has moved to the server. Baseline and next-item instructions below are historical.

Date: 2026-09-28. Start here for the next body-mounted equipment item.

## 1. Immediate objective and authority

The charger is headset-approved. User wants the next equipment item implemented
much more efficiently than the charger, reusing the infrastructure already built.
The next item has NOT been selected in this conversation. Ask which item if the
new request does not specify it; do not silently choose gas mask, filter, or medkit.
This handoff itself does not authorize starting another feature, opening another
chat, publishing assets, or interrupting an active game session.

Work in `C:/Projects/Metro2033ReduxVR-Public`, branch `codex/visual-gestures`.
Do not create another branch unless asked. The checkout is heavily dirty with
tracked modifications and untracked source/tests/docs. Those are important work,
not disposable files. No commits or pushes were made during this closeout.
Never reset/clean the checkout or use an old commit as the whole feature baseline.

Read current project/user instructions first. Diagnose before changing code,
preserve the last verified baseline before experiments, distinguish offline proof
from runtime acceptance, and immediately restore the approved DLL after a failed
candidate. Do not stack another guessed tweak on a failed candidate.

## 2. Exact accepted baseline — supersedes historical handoffs

Installed and headset-approved DLL SHA256:

`1C68F5021CE9124BCE146328CDFA0F26B5A2658CA3E7D77CD925BE9107D08217`

- Game: `H:/Games/Steam/steamapps/common/Metro 2033 Redux`
- Installed proxy: `d3d11.dll` in that directory.
- Approved archive: `Builds/charger-fallback-20260928/d3d11.geometry-candidate.dll`
- Matching symbols: `Builds/charger-fallback-20260928/d3d11.geometry-candidate.pdb`
- Accepted source snapshot: `Builds/charger-fallback-20260928/accepted-source/`
- User accepted with “Seems to be good” after the held charger rendering check.
- Installed/archive hashes were verified identical after acceptance.

IMPORTANT: `Builds/charger-fallback-20260928/d3d11.approved.dll` is the OLDER
678AAEC2 build. The name is historical; use the geometry-candidate archive above
as the NEW rollback baseline. Preserve a clearly named copy before new work.
Source snapshot is selected relevant files, not a complete substitute checkout.

Older accepted release-cleanup SHA:
`678AAEC2D6B758F469427AEDA27FD29B129FABD0E1A326BCCD4E4989DF00FCE7`.
Do not restore old Test4/2026-09-26/harness baselines merely because old documents
call them current. This file and the newest entries in
`docs/NATIVE_VISUAL_REPLAY_ISOLATION.md` supersede those claims.

Approved build command, from the repository root:

```powershell
& 'C:/Program Files/Microsoft Visual Studio/2022/Community/MSBuild/Current/Bin/MSBuild.exe' ThirdParty/3Dmigoto/StereovisionHacks.sln /t:DirectX11 /p:Configuration=Release /p:Platform=x64 /p:MetroTestHarness=false /p:MetroVisualEquipment=true /p:MetroChargerCancelTrace=false /m /v:minimal /nologo
```

Output: `ThirdParty/3Dmigoto/builds/x64/Release/d3d11.dll` and matching PDB.
`MetroVisualEquipment=true` is explicit; do not assume the default build enables
the equipment feature. Test harness is separate and must remain off for release.
Existing third-party NktHookLib missing-PDB warnings are not new feature errors.
Only deploy while Metro is closed. Check hashes before/after, preserve assets and
user configuration, and state evidence and remaining assumptions before deployment.

## 3. User's intended interaction

- Multiple visible equipment items on the body, each physically grabbable.
- All body-mounted items share ONE body orientation, not separate HMD-follow rules.
- Replace old equipment-selection reach gestures as each visible item is ready;
  do not remove all existing actions before their replacements work.
- Prefer continuity: the item taken from the waist should look like the item used.
  Charger achieves this with the approved asset plus native action/animation,
  not by spawning and parenting a discovered engine entity.
- Earlier hide-proxy/show-native proposals in old notes are historical, not the
  latest charger implementation. Native engine action/state remains authoritative.
- Grabbable regions must belong to the object's actual handle/contact area so
  adjacent items can fit on the waist. Do not substitute a generous body sphere.
- Ultimately provide a VR-menu calibration mode: press Calibrate, then grip/drag
  each item to the desired position (right grip was suggested). Save offsets in
  shared body-local coordinates. DEFER this until equipment is ready.
- Outside tools are welcome. Blender repairs are allowed, but user wants to
  inspect and approve the Blender model BEFORE further integration.
- Complete geometry matters. A flat partial front shell is not acceptable.
- Functional indicators matter: the charger must have a working gauge, not just
  an attractive prop. Determine each next item's functional visual requirements.
- User wants automated mechanical work, minimal well-targeted headset checks,
  no awkward multi-key headset/controller combinations, no repeated broad tests
  without new evidence. Efficiency does not authorize speculative fixes.

## 4. What is actually complete on the charger

- Cold startup asset loading: appears without first drawing/stowing native charger.
- User-approved repaired solid housings, full six-part assembly, loop handle up.
- Waist position in metres: `{0.05, -0.50, 0.08}`. Do not retune for a simulator.
- Shared body yaw follows with 45-degree start / 25-degree stop hysteresis,
  exponential response6/s, QPC timing and capped post-stall step.
- This is inferred body heading, NOT tracked pelvis. Origin follows HMD
  translation; no proven torso/lean tracking. Software turn is already mapped by
  the game/camera; adding raw stick yaw again would double-rotate equipment.
- Measured hand-contact/handle intersection, not controller-origin hit testing.
- Rigid rendered-hand attachment, shared between parts/eyes; no wrist-motion wobble.
- Native pump action and functional gauge/needle transferred to the approved mesh.
- Pump-repeat bug fixed: repeated right-trigger presses pump; holding the trigger
  is not continuous pumping. Do not reintroduce trigger-release auto-holster.
- Foreground depth compatibility with hands/weapon rendering.
- No five-minute pilot limit or equipment test-marker requirement in production.
- Latest held rendering route avoids late per-part material fallback splitting.

User also verified watch placement across Continue, reload, scripted restart,
and affected chapters; crouched laser improved. Preserve watch, laser, calibrated
hands, weapon attachment, physical crouch, menu and gamepad paths.

## 5. Reuse map — source lives under ThirdParty/3Dmigoto/DirectX11

| Component | Reuse / important boundary |
| --- | --- |
| `EquipmentBodyFrame.h` | Shared body orientation and pull axes; do not make one orientation tracker per item. |
| `VRPose.cpp` equipment snapshot / `GetEquipmentBodyVisualTransform` | Cached frame poses and body-local item transforms; consume current snapshot, no repeated OpenVR enumeration. |
| `NativeVisualMount.h` | Affine composition, controller attachment, rendered-hand rigid attachment; reuse tested math. |
| `ChargerHandleGrab.h` | Measured OBB-vs-handle test and strict handle lateral bounds; algorithm reusable, charger dimensions are NOT universal. |
| `PublishChargerGrabHand` / `RenderedHandTouchesChargerHandle` | Rendered model calibration to controller space, then evaluate with current input-frame poses; generalize carefully. |
| `NativeVisualGeometry.h` | Private geometry submission with native material; restores VB0/VB1/IB and non-live VS CBs INCLUDING ranges. |
| `NativeVisualPass.h` / `NativeVisualReplayState.h` | Privately owned replay resources and state isolation, used for holstered rendering. |
| `NativeChargerCachedAsset.h` | Working cold bootstrap; charger-specific names, sizes, shaders and palette are data to replace, not generic assumptions. |
| `NativeVisualAcquisition.h` | Exact six charger PassSpec definitions; new equipment requires its own measured draw inventory. |
| `NativeChargerCoordinatorProbe.inl` | Despite name, contains production coordinator; authoritative waist and held routes. |
| `NativeVisualRoutes.h`, `NativeVisualBoundary.h`, `NativeVisualAssembly.h` | Registered stereo outputs and phase scheduling for body proxy rendering. |
| `NativeVisualSceneLifecycle.h` | Scene generation, readiness and invalidation policy; do not keep old scene surfaces alive. |
| `NativeVisualGauge.h` | Native body bone animation into canonical root space; useful pattern, not a generic skeleton map. |
| `EquipmentDepthRange.h` | Reuse measured current hand depth mapping; special depth-aware PS variant only where required. |
| `NativeChargerInput.h` | Existing pump-release fix; do not change when adding another equipment selector. |

Input entry points to search in `VRPose.cpp`: `UpdateNativeChargerGesture`,
`UpdateNativeGasMaskGesture`, `UpdateNativeFilterGesture`,
`QueryNativeGasMaskWorn`, `InvokeNativeFilterReplacement`,
`DispatchPendingNativeFlashlightAction`. Existing actions/state knowledge may
save reverse engineering. Do not infer that every old probe is enabled or that
medkit state/action has already been measured.

Charger handle bounds in its authored local coordinates:
min `[-.062255859375,-.060791015625,-.0047607421875]`,
max `[.06884765625,0,.0047607421875]`.
The hand box was measured from1109 normal palm/finger vertices excluding sleeve;
half-size `[.0933529883,.0668527393,.0443786119]`.
Centre must be within handle local-X endpoints, in addition to15-axis overlap.
Current supported contact poses include normal / late-visible mapped normal hand;
unsupported skeleton/custom pose fails closed. Don't claim universal hand support.

## 6. Rendering invariants — do not repeat the expensive mistakes

Metro is a native D3D11 game; this is a proxy/injection mod, not a Unity project
with GameObject parenting APIs. “Player capsule” describes the desired body mount.
An engine spawn/parent API was not established. Do not promise it exists.

The charger has six exact native draws in three phases: body, four material detail
passes, final normal-related pass. Capturing only the first mesh lost the cylinder,
lever, gauge and other parts. Build a complete draw/material/animation inventory
before calling any next model finished. Several draws can share geometry but
perform different rendering functions; do not blindly merge or delete them.

Metro's instance buffer is three affine rows plus a material payload row, NOT a
generic homogeneous4x4 matrix. Use `ReparentInstance`, preserving row4 payload.
Render/input spaces differ by eye offsets/view corrections; use measured adapters,
never visually guessed matrices. Body pull uses acquisition-fixed axes and raw
controller displacement so head motion cannot manufacture progress.

Do not capture six references to the same mutable native context state and call
them six independent snapshots. Privately own mutable buffers. Restoring a GPU
binding does NOT restore overwritten buffer contents. Never overwrite the shared
weapon instance buffer with another item's transform.

Current held route, in `HackerContext::DrawIndexedInstanced`:

1. Identify exact native charger draw, with viewmodel/layout/gameplay guards.
2. At body draw, preflight all six private geometries and freeze one rendered-hand
   parent plus six instances for the frame. If not ready, retain legacy route.
3. Later parts use that committed geometry/pose with their native live materials.
   They do not independently replay/fail material qualification.
4. `Geometry::Submit` substitutes private geometry/non-live VS data for each eye;
   native stereo helpers run in native state, not inside an unrelated state swap.
5. Restore bindings and `RestoreWeaponInstanceBuffer` on exit.

This specifically removes the old path where early custom parts were drawn before
a later replay failed and returned that part to a different pose. Do not add a
“fallback next frame” flag and claim it undoes already-issued current-frame draws.
Cold/waist replay still needs independently owned pipeline, camera/light freshness,
registered eye surfaces and phase scheduling. Do not call native stereo helpers
inside a private context swap using stale software trackers.

No new GPU surfaces, cameras, global searches, readbacks or allocations per frame.
Cache stable resources; invalidate on scene/device changes. Test native buffers,
bindings/ranges and unrelated renderer paths for preservation. Software WARP tests
help portability but are NOT proof of AMD/NVIDIA/headset runtime compatibility.

## 7. Assets and research already available

Installed assets:

- `game/VisualGestures/approved-native-charger/`: approved geometry and canonical data.
- `game/VisualGestures/cached-native-charger/`: materials, pipeline, shaders.
- Relevant shader/depth resources already exist under VisualGestures; audit loading
  code rather than recapturing because a directory name is unfamiliar.

Useful tools: `Tools/build_native_charger_inspection_blend.py`,
`Tools/repair_charger_housings.py`, `Tools/export_approved_charger_native.py`,
`Tools/inspect_native_charger_geometry.py`, `Tools/audit_charger_bone_geometry.py`,
`Tools/audit_charger_startup_assets.py`, and native visual shader/material audits.
Read scripts before adapting; paths and mesh counts are charger-specific.
Reuse their extraction/validation methods, not their hardcoded item identity.

Private reference project: `C:/Projects/Metro2033ReduxVR`.
Authoritative existing executable dump:
`C:/Projects/Metro2033ReduxVR/GameReferences/metro_dumped.bin`.
It is MEMORY LAYOUT indexed by RVA, not PE file raw offsets. Capstone/pefile are
available in the system Python used here. Validate native signatures against the
running supported executable before new hooks/field reads. Do not publish raw
private research/assets merely because this is the public source checkout.

Charger-specific RE, only if revisiting it: player wrapper+288EE0 returns VOID;
successful invocation is not acceptance. Player equipment pointer is+0xB70;
active slot WORD+0x6A0, stride0x1E0; charger state at equipment+(slot-1)*0x1E0+0x11A,
FF away. Requested state at equipment+0x6CA is distinct. These offsets do not
identify the next item. Full evidence is in the chronological isolation notes.

## 8. Deferred / rejected work — do not accidentally reactivate

- Level availability: charger appears in Lost Tunnels where native use is refused.
  User explicitly deferred this; do not block the next item on solving it.
- Cancellation reliability candidate6E5AEB7A was reported to prevent regrab after
  a cancelled pull. Approved678 baseline worked. Diagnostic F9DB473E did NOT
  reproduce the failure: two cancellations rearmed; two later contact misses were
  followed by success. Exact cause remains UNKNOWN. User deferred unless it recurs.
- Its native pending-state recovery is NOT in current approved code. VRPose.cpp
  was restored before the renderer candidate. `NativeChargerLifecycle.h`, its
  tests and trace build property remain as inactive experimental artifacts.
- Failed/diagnostic source and receipts: `Builds/charger-reliability-20260928/`.
  Never reactivate simply because its standalone tests pass.
- Future shared drag calibration and comprehensive equipment availability remain
  deferred. Do not resume old five-minute/marker pilots.

## 9. Efficient next-item workflow (stage gates, not endless pilots)

1. Confirm item and intended use interaction. Inventory existing action/state code
   and captures before launching anything. Write a short list of genuinely missing
   facts: geometry parts, native state/action, animation/indicator, grab surface.
2. Preserve current approved DLL/PDB and affected sources. Identify regressions to
   guard. Pick ONE acquisition plan capable of collecting the missing facts in a
   bounded session; reuse existing fixtures for already-proven invariants.
3. Obtain complete model/material inventory. If editing in Blender, inspect all
   sides/solid regions and get the user's model approval once, before integrating.
4. Add item-specific data/adapter to the existing body/pose/render pipeline. Extract
   a shared helper only when the second item demonstrates the need; don't design a
   speculative equipment framework or duplicate the charger coordinator wholesale.
5. Reuse authoritative native use action/state. Keep existing selection available
   until the replacement is validated, then arbitrate press ownership explicitly.
   Release/rearm, tracking loss, menus, scene transition, native refusal, inventory
   exhaustion and worn/held/stowed transitions need defined policies, not timeouts.
6. Measure the item's grab geometry and share render/input pose sources. Do not
   compensate for a visual/contact mismatch by expanding its region.
7. Run relevant math/state and GPU fixtures offline, then one targeted runtime
   sequence. Ask the user for model/feel/stereo/indicator acceptance, not mechanical
   chores the harness can do. Combine related checks, avoid rerunning unrelated
   chapters merely to say testing happened.
8. On failure: preserve evidence, restore approved baseline, identify the failing
   layer, make one evidence-backed correction. No repeated speculative offsets.
9. On approval: remove diagnostics, audit release binary, archive matching DLL/PDB
   and source, update the latest handoff with hashes and precise deferred issues.

Don't promise a fixed short duration: item-specific geometry/action complexity is
unknown. The expected savings are avoiding recreation of the solved infrastructure,
not skipping validation or claiming existing tests prove a new item's behavior.

## 10. Tests and evidence ladder

```powershell
& Tools/run_cpp_tests.ps1
& Tools/run_native_visual_replay_tests.ps1 -Hardware
& Tools/run_native_charger_cached_tests.ps1 -Hardware
python Tools/audit_equipment_release_binary.py ThirdParty/3Dmigoto/builds/x64/Release/d3d11.dll
```

Latest accepted candidate:23 C++ test programs pass. Per backend (WARP and local
hardware):1067 replay ownership checks,107 pipeline/archive,784 pixel/stereo/phase,
264 routes,64 live texture,1331 real cached charger asset checks. Release audit
rejects14 development-only names and verifies positive equipment resources.
These are deterministic fixtures; counts are NOT live gameplay proof.
No measured before/after runtime performance claim was made for the final held
geometry route. Preserve performance; measure matched conditions if costs change.

## 11. Headset-free automation — useful, but not universal

Playbook checkout: `C:/Projects/Tools/vr-modding-playbook`.
Read its AGENTS.md and CLAUDE.md, then AGENT_RE_WORKFLOW.md for RE work.
Use targeted retrieval; do not read the entire playbook or project log linearly.

- General guide: `briefs/HEADSET_FREE_VR_TESTING_GUIDE.md`.
- Metro companion: `briefs/METRO_HEADSET_FREE_TESTING_HANDOFF.md`.
- Project receipts: `docs/METRO_TEST_HARNESS.md`, then latest isolation entries.
- Current computer-use skill must be read before UI control. Discover current
  tools; don't assume old chat's live JavaScript bindings or window IDs exist.
- Galaxy XR sleeps off-head; simulator avoids needing it awake. Do not tell user
  to keep wearing it for mechanical tests. No Galaxy XR keep-awake fix was found.

Reusable private profile:
`Builds/charger-pose-harness-20260927/runtime-profile`.
Client: `Builds/charger-pose-harness-20260927/driver-v17/metro_sim_client.exe`.
Scripts: `Tools/prepare_metro_simulated_runtime.ps1`,
`Tools/start_metro_simulated_runtime.ps1`, `Tools/start_metro_harness.ps1`,
`Tools/metro_harness.py`. Read before running. Driver/client are simulator-only;
never fall through to physical controllers. Release DLL has NO harness server.
For isolated native action tests use an explicitly enabled development harness,
then restore the approved release DLL. Keep production visual behavior selected
when appropriate; harness activation is not approval to restore old pilots.

Established: isolated launch, menus via observed bounded right-A pulses, native
charger draw/hold/stow cycles, owner-thread recovery, compositor eye screenshots.
NOT established: universal physical-grab automation or headset visual acceptance.
The client's old `charger-grab` pose fixture is STALE (old waist position/raw grip
origin, predating measured contact). Do not use it as proof of current handle
behavior. Fixed forward HMD may not frame waist; change a measured fixture, not
approved placement. No arbitrary hand-motion automation can be assumed complete.

Runtime safeguards:

- Inspect running Metro/SteamVR and obtain current exclusive-use permission before
  interruption. Yesterday's PC permission is not perpetual.
- Private runtime override is child-only `VR_PATHREG_OVERRIDE`; never replace the
  user's normal OpenVR registry or persist simulator settings globally.
- `safe=true` does not detect every pause. Observe actual game image, retain game
  focus, and never blindly retry timed-out native actions: they may execute later.
- Screenshot via compositor does not require focus stealing; left/right captures
  are not necessarily matched-frame stereo evidence.
- Back up/hash saves and configs. Save/profile directory:
  `C:/Users/Dustin/Documents/4A Games/Metro 2033/110000101dd96fb`.
  Normal registry: `C:/Users/Dustin/AppData/Local/openvr/openvrpaths.vrpath`.
  SteamVR settings: `C:/Program Files (x86)/Steam/config/steamvr.vrsettings`.
  Mod calibration: `game/vr_menu_settings.txt`.
- Exit normally; Alt-F4 alone did not reliably close Metro. SteamVR Quit confirmation
  closed the owned isolated session. Verify private processes exited before normal
  SteamVR restart with override environment removed. Compare hashes; do not blindly
  overwrite newer user saves with backups. Return PC to normal when finished.

## 12. Reading order and stop conditions

Read this handoff, current user rules, newest approved entries in
`NATIVE_VISUAL_REPLAY_ISOLATION.md`, and relevant source/tests first.
Use `WAIST_BODY_ORIENTATION_AUDIT.md` for shared-frame reasoning, not its obsolete
anchor/hash/timer statuses. `VISUAL_GESTURES_CHARGER_PROTOTYPE.md` documents rejected
early designs; don't redeploy them. Test4 handoffs explain existing crouch/watch/
input context, not the current equipment DLL. Search DEVELOPMENT_LOG/history only
for the subsystem or evidence you need. Current source overrides stale prose,
but unapproved experimental files are not accepted behavior just because present.

User's standing quota rule is stop below15% weekly remaining unless overridden.
This long chat received an explicit1%-remaining override; a reset later occurred.
Do not reuse historical percentages or assume a new chat inherits unlimited
permission. Read the current instruction, query actual usage, and clarify an
override if necessary. Never redeem a reset for the user.
No standing authorization for subagents in this work; use only if current user
or applicable instructions authorize them. No auto-commits/pushes/releases.

## Suggested opening prompt for the new chat

> Read docs/HANDOFF_NEXT_VISUAL_EQUIPMENT_2026-09-28.md and follow current project
> instructions. We are continuing on codex/visual-gestures. The charger baseline
> is approved; preserve it. I want to implement [ITEM] next. Reuse the completed
> body/pose/render/test infrastructure, investigate only missing item-specific
> facts, and work efficiently until you need my model or headset approval.

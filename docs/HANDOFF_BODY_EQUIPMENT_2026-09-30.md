# Metro Redux VR: accepted body equipment and server archive handoff

**2026-10-02 follow-up:** The user accepted the equipment visibility correction. Its verified rollback is `Builds/helsing-pump-20261002/baseline/` (DLL `3C32656141CC3ECEAF5F633E43170BB10458B67030F85506035489C30CEEC1B1`). The user then rejected the first Helsing pump candidate for rear-only contact and separating gun parts. The corrected installed candidate is documented in [HELSING_PUMP_2026-10-02.md](HELSING_PUMP_2026-10-02.md), with package `Builds/helsing-pump-fix-20261002/candidate/` and DLL `82EEABE8E4241414C52DED815BF6F26923CDC6859F79310939CF2BD54C4E2D4B`. Private-runtime grip/pressure and both-eye visual checks passed; real-headset acceptance is pending. Saves/settings were restored and Metro/SteamVR closed. The new fix package's baseline contains the rejected candidate, not the verified rollback. Historical baseline entries below are superseded for current rollback.

Updated September 30, 2026. **Start here instead of the September 28 next-equipment handoff.** That older document's baseline and outstanding-feature list are obsolete. This document records completed work; it does not authorize inventing the next feature, publishing, opening another chat, or interrupting a game.

## Current state and next action

All five body equipment types are implemented and user accepted: charger, gas mask, filter, syringe row, and lighter. Placement calibration, grab-volume calibration, night vision gesture, level-specific contact/visibility repairs, and the new Body menu are accepted.

The last development request was to group body settings into a menu tab and make head-turn allowance adjustable. The user tested that installed build and said **"Looks good."** There is no outstanding implementation request. Ask what they want next if their new message does not specify it; do not reopen completed investigations.

The user then archived the old private project to their server to free C: space. Access was verified. They requested this detailed handoff for another chat. No copy/delete operation was performed by the agent. A complete source-versus-destination checksum comparison was not performed; the user says they directly copied the entire folder.

## Workspace, installed build, and rollback

- Active checkout: `C:/Projects/Metro2033ReduxVR-Public`.
- Branch: `codex/visual-gestures`.
- Installed game: `H:/Games/Steam/steamapps/common/Metro 2033 Redux`.
- Saves: `C:/Users/Dustin/Documents/4A Games/Metro 2033/110000101dd96fb`.
- Accepted installed DLL SHA256: `89D29BBBA58BFDCB11ED0CED17E05CFCD4E4C398C5F4924644833A3C1ED848BC`.
- Matching package: `Builds/body-menu-20260930/d3d11.dll` and `.pdb`.
- That package's `baseline/` contains the preceding installed build, settings, and four edited production sources; it is a selected snapshot, not a complete checkout.
- Previous build, with approved grab defaults and fixed 55/35-degree following: `Builds/equipment-defaults-follow-20260930`, DLL `B1EA665B2E4B5E59D0F41D3A4BE7BE900AB0306C8A7A0C593515482D43C74337`.
- Earlier accepted sizing-calibration build: `Builds/grab-area-calibration-20260930`, DLL `52454F73665DB312D85DC120EE40BAC5082B3F9AECD1503DB0C45DB32033897E`.

Installed and latest package DLL hashes were checked again while writing this handoff. Metro was closed. No runtime was launched for this handoff; normal SteamVR had been restored after the last private-runtime investigation.

The checkout is heavily dirty, with many essential untracked headers, implementations, tools, and documents. **Do not reset, clean, discard, or reconstruct it from an old commit.** No commit or push was made for this closeout. Preserve the current installed verified baseline and affected sources before experiments. Only deploy DLL/PDB when Metro has exited; hash-check the installation. Do not stop at a build when the user has asked for a working installed fix.

## Server archive: authoritative replacement for the old private path

Old private path: `C:/Projects/Metro2033ReduxVR`.

New archive path:

```text
\\Dustins-server\f\VR Mods\Metro 2033 Redux\Old Files\Metro2033ReduxVR
```

The old local directory no longer exists, as checked during this handoff. The active `-Public` checkout remains local. The repositories had separate `.git` directories, no Git alternates were found, and no dependency on the old directory was found in the active solution/project/props/targets files checked. Some research scripts and historical notes still hardcode the old private path.

Verified through this session's PowerShell tools:

- Directory listing succeeds and README can be read.
- `.git`, `Builds`, and `GameReferences/metro_dumped.bin` exist.
- The executable dump is readable; 64 bytes were sampled, total length 20,750,336 bytes.

For example:

```powershell
$taskArchive = '\\Dustins-server\f\VR Mods\Metro 2033 Redux\Old Files\Metro2033ReduxVR'
Get-Content -LiteralPath (Join-Path $taskArchive 'README.md') -TotalCount 8
```

Use UNC paths with literal-path APIs and proper quoting for spaces. This works through this computer's existing Windows share access; no ChatGPT server installation was needed. Access still depends on the server/network/account being available. For read-only references, read directly from the share; copy only the required files locally if a tool cannot handle UNC paths. Do not copy the entire archive back preemptively.

Important executable dump: `GameReferences/metro_dumped.bin` under this server root. It is a memory-layout dump indexed by RVA, **not PE raw-file offsets**. Validate signatures against the supported running executable before native work. `Tools/audit_hand_contact_geometry.py` is one known script retaining an old absolute reference. Historical healing audio source/provenance under private `Builds/healing-audio-20260929` also now belongs under this archive. Private game assets/dumps must not accidentally be published with the public project.

## User working rules

- Diagnose the actual cause before changing code. When behavior used to work, inspect known-good history first.
- Do not deploy speculative transforms or another nearby tweak after a failed hypothesis. Restore the verified baseline and get new evidence.
- Before deployment, explain the supporting evidence and what still requires headset verification. Static tests do not establish runtime/visual correctness.
- User is sensitive to wasted time/usage and repeated manual requests. Keep investigation focused; complete authorized work through installation. Avoid broad re-testing once relevant checks pass.
- Warn before launching the game. Use the VR Modding Playbook/private runtime workflows for investigation where possible, rather than asking the user to orient the headset just to navigate menus.
- Preserve saves and custom settings during private-runtime testing. Stop Metro and wait for exit before restoring saves (otherwise shutdown can overwrite restored files). Restore normal SteamVR afterward.
- Preserve other levels, skeletons, equipment, headsets and NVIDIA/AMD paths. Inform the user before a solution that may regress another working path.
- No extra per-frame scene searches, device enumeration, geometry traversal, allocation, formatted logging, readbacks, duplicate queries, surfaces or cameras. Reuse cached poses, shared equipment frame, existing rendering resources. Remove diagnostics from release.
- Default user usage rule is stop below 15% weekly remaining unless overridden. This conversation explicitly permitted continuing until 1%; carry that evidence forward, but obey any newer user limit.
- No proactive subagents unless explicitly authorized by user or applicable instructions.

## Accepted interactions

### Charger

Approved complete custom body/held assembly and native charging function/gauge. Preserve the established geometry/material and depth handling. Right-hand calibration is independent per hand-model family (normal/clothing/late); do not apply a late-level fix globally.

The late charger-hand swing was caused by physical controller rotation around an incompatible skeleton pivot, not just calibration-stick rotation. Final accepted repair is `Builds/charger-physical-pivot-20260930`: measured live baseline palm movement 0.315453 m versus corrected 0.002394 m over the same controller yaw change, with live animation retained. It preserves the old neutral placement solve and corrects the late 17784-index hand specifically. Earlier `charger-palm-pivot` and calibration-only attempts were rejected; do not resurrect them.

Final accepted late-hand defaults, also in current `vr_charger_right_hand_late_offset.txt`:

```text
0.100500 -0.077639 -0.430330 -0.000001 0.000000 0.000000
```

Defaults package: `Builds/charger-final-default-20260930`. Existing activation shortcut is left trigger + right grip while charger is active. Inspect current input code before explaining additional calibration controls.

### Gas mask

User chose Blender option **02 / att_gasmask_01**, full modeled mask with filter. Body/held/removal appearance must stay consistent; a prior native removal appearance had transparent filter/body and was fixed. Back faces the player. Putting it on suppresses the unwanted animation. Damage state uses the accepted cracked-glass treatment rather than a permanent hole/broken mask. User accepted appearance and operation.

Read `docs/GAS_MASK_VISUAL_EQUIPMENT_2026-09-28.md` and `docs/GAS_MASK_DAMAGE_INVESTIGATION_2026-09-28.md` only when relevant; chronological "pending" entries can precede later acceptance.

### Filter

User chose the first-person filter. Body pickup and mouth/twist replacement work. Accepted refinement accommodates twisting at the mouth or during approach; do not reintroduce the earlier brittle order/timing requirement. Grab geometry reaches the outer visible part.

The curved reserve-time display is attached to the filter and follows it into the hand. It represents inventory filter time, unlike the watch's active-filter timer. User requested half the original display size and accepted it. Preserve that size. See filter input/render/time files and `docs/FILTER_VISUAL_EQUIPMENT_2026-09-28.md`.

### Syringes / healing

User chose option 02, a single syringe from the medkit. Chest row represents native stock, maximum five. Held syringe uses a fixed grip pose. Rotational tweaks were rejected; accepted correction translates the original grip 1 cm away from the fingers along a measured grip axis. User said "Yep, that's perfect." Do not restart those rotation experiments.

Healing requires holding a syringe, contact at torso or right hand, and a **left-trigger press**. Contact alone must not heal because the hand naturally passes near the chest stock. Suppress the equipment-menu trigger while a syringe is held. Hand injection should work across the hand, not only one palm point/angle.

Physical injection uses accepted animation-free native callbacks and the user's downloaded injection cue. Native menu/quick-heal behavior is separate. Early animation-free injection crashed; corrected sample lookup is `interface\medkit\medkit_use_1`, without an invalid schema prefix. See `HealingNativeAction.inl` and candidate-12 history before touching callbacks.

Accepted audio tail fix: `Builds/healing-implementation-20260929/candidate-13-audio`. The replacement needed exactly 116697 mono samples at 44.1 kHz to match native metadata; shorter 48384-sample Ogg caused speech/noisy dead air after the cue. Zero-padding to native length fixed it, user confirmed. **DLL rollback alone does not cover audio archive/catalogue changes.** Preserve the installed audio assets and receipts. See `docs/HEALING_VISUAL_EQUIPMENT_2026-09-28.md` for exact archive/catalogue details.

The accepted audio receipt identifies catalogue `content.vfx` (SHA256 `9D35EB66C2137EA03ACA936E2CA99C5FB0D6DFFB1BAB04D9E36C1DA77242C7DA`) and replacement archive `content_vr_injection.vfs0` (`A3349AD7F0F2D741ACBF83373DEF3A7D6C62F077640B0BEF1BBE4A51D0287AC1`). These are receipt hashes, not a fresh audio-file verification during handoff.

### Lighter

Closed model sits between filter and syringes. Left grip grabs/opens native lighter in hand; another left grip at the body puts it away. Native weapon restrictions still apply: user found flamethrower prevented opening it. Do not override that as a generic pickup failure.

Most recent supposed earlier-level regression was actually an overly small user-calibrated grab volume. Unmodified build successfully opened the lighter in Defense and Ghosts using measured palm-center contact; Outpost was not tested in that investigation. User enlarged the box and confirmed it fixed the issue. Package/evidence: `Builds/lighter-earlier-levels-20260930`. No level-specific lighter-opening patch was needed.

**Mask/filter/lighter test the palm center inside their volume**, not whether any fingertip touches it. A box fitted exactly to the visible model can be hard to activate. Charger keeps its SAT plus lateral-center rule; syringes use SAT.

### Flashlight / night vision

Single left-grip temple tap controls flashlight; double tap controls night vision. User accepted. See `TempleTapGesture.h` and `docs/NIGHT_VISION_GESTURE_2026-09-30.md`.

## Body menu and saved calibration

Menu tabs are Picture, Controls, UI, Advanced, Body. Body is index 4; counts are `{8,6,6,16,6}`. Open menu with the existing hold of both stick clicks. Menu grips navigate tabs, left stick selects rows, right stick adjusts, A activates.

Body rows, in order:

1. EQUIPMENT PLACEMENT: left grip grabs an item, controller movement/rotation positions it, next left grip places/saves. Syringe row is one placement item.
2. RESET PLACEMENT: restores approved embedded body layout.
3. GRAB AREA CALIBRATION: left grip selects/saves, right stick X adjusts width, right stick Y height, left stick Y depth. Syringes share one size setting but have individual displayed boxes.
4. RESET GRAB SIZES: restores approved embedded dimensions.
5. HEAD TURN FREEDOM (DEGREES): 25..80 in 5-degree steps, default 55, saved automatically. Larger means more head movement before equipment follows.
6. RESET BODY TURNING: resets only turning allowance, not layout or sizes.

Current user setting is **60 degrees**, read from installed `vr_menu_settings.txt` during this handoff. Do not overwrite it with default 55. Saved key is `equipment_turn_degrees`; old files without it default to 55. Nonfinite input falls back to 55; finite values clamp to 25..80.

Shared `EquipmentBody::SmoothOrientation` starts following at this angle and settles 20 degrees inside it; response remains 6/s with elapsed step capped at .05 s. Thus current 60 means 60/40, embedded default 55 means 55/35. Uses cached HMD and QPC once per publication, no separate orientation for each item. Rendered mounts and pickup geometry consume the same shared frame. Near vertical head orientation retains prior stable heading. Software turning must not be double-applied to tracking-space equipment.

Files next to the installed DLL:

- `vr_equipment_layout.txt`: five body-local transforms; user's approved layout is embedded as defaults.
- `vr_equipment_grab_sizes.txt`: three dimension multipliers per item; atomic save with backup.
- `vr_menu_settings.txt`: includes turning allowance and other menu preferences.
- `vr_charger_right_hand_late_offset.txt`: distinct late charger-hand calibration.

Fresh copies of these four files are preserved in `Builds/handoff-body-equipment-20260930/`. Use these as the closeout snapshot; baseline folders from earlier investigations may have stale custom sizes. Current resolution preference is 2.0/max; preserve it, do not change for testing without restoration.

Approved embedded and current saved grab multipliers (width, height, depth):

```text
METRO_GRAB_SIZES 1
0 1 1 1
1 0.949999988 1 0.849999964
2 0.699999869 1 0.649999917
3 1 1 1
4 0.849999964 0.899999917 0.649999857
```

IDs: charger 0, mask 1, filter 2, syringes 3, lighter 4. Size UI accepts .25..4 per axis in .05 steps. Resizing preserves box center. Cyan outlines show target volumes, RGB highlights selected dimensions, white shows the rendered hand contact/center. Calibration modes are off at startup. Menu/recenter/tracking/scene invalidation cancels unsaved previews; do not accidentally persist an interrupted placement. Calibration owns gameplay input while active. Stow charger/lighter and close journal before calibration as required by existing guards.

## Important accepted cross-level repairs

- Filter/syringe chest pickup priority/geometry was repaired and user accepted. Do not regress outer syringes or the filter's frontward reach.
- All body equipment previously disappeared together at some viewing directions. Shared equipment rendering/visibility repair was user accepted. Do not bypass those route checks or revert to old capture/lighting paths.
- Prologue could use native menu equipment but not body pickup: prologue skeleton was excluded from rendered hand contact. `PrologueHandContact.h` supplies measured geometry from actual 21252-index draw. All items/calibration share this descriptor. Normal/late contact families remain separate. Held syringe is retargeted via the corresponding palm matrices. User accepted.
- Ghosts through Outpost body equipment formerly appeared only after native charger equip/stow. Cold-start acquisition/route initialization was repaired, with fresh Ghosts and Outpost private-runtime evidence; user accepted. Preserve current native route lifecycle, startup asset acquisition and render target handling. Older investigation notes still mention failures that are now fixed.

## Source map and verification

- `VRPose.cpp`: equipment coordinator, shared snapshots, body update, input/native action glue.
- `HackerContext.cpp`: native draw interception, hand contacts/transforms, replay, menu rendering.
- `VRMenu.cpp/.h`: settings load/save/reset, tab/row navigation and actions. New Body tab has existing calibration callbacks; only new setting is turning allowance.
- `EquipmentBodyFrame.h`, `EquipmentLayout.h`, `EquipmentLayoutStorage.inl`, `EquipmentCalibrationInput.inl`: shared frame and placement.
- `EquipmentGrabGeometry.h`, `EquipmentGrabStorage.inl`, `EquipmentGrabBoxes.inl`, `EquipmentGrabRenderer.h`, `EquipmentGrabRender.inl`: exact pickup bounds, persistence, optional outlines.
- Item input files: `GasMaskVisualInput.inl`, `FilterVisualInput.inl`, `HealingVisualInput.inl`, `LighterVisualInput.inl`.
- Native asset/render files: `Native*CachedAsset.h`, `Native*Render.inl`; inspect only relevant families.
- `docs/DEVELOPMENT_LOG.md` is chronological and includes rejected approaches. It has legacy non-UTF8 content; append ASCII bytes rather than rewriting its encoding.

Latest Body-menu package verification:

- Release build and release-binary audit passed.
- `Tools/verify_vr_menu_revamp.ps1` passed (updated expected tab/row counts).
- `Builds/body-menu-20260930/menu_check.cpp/.exe` uses actual menu implementation with stubbed equipment actions, isolated working directory: tab navigation, four action routes, slider bounds, save/reload, isolated reset, malformed nonfinite fallback passed.
- Prior grab-default build passed 150117 grab geometry checks and 22023 body/ownership checks, plus exact float comparison of all 15 default dimensions.
- Earlier sizing calibration passed hardware and WARP stereo pixel/state-restoration checks and private-runtime resizing/saving. User then accepted physical headset results.
- Latest user acceptance "Looks good" supersedes historical "headset check pending" for the Body-menu build. It is not a claim of every level/headset/GPU combination being tested.

Build from active repository root:

```powershell
& 'C:/Program Files/Microsoft Visual Studio/2022/Community/MSBuild/Current/Bin/MSBuild.exe' ThirdParty/3Dmigoto/StereovisionHacks.sln /t:DirectX11 /p:Configuration=Release /p:Platform=x64 /p:MetroTestHarness=false /p:MetroVisualEquipment=true /p:MetroGasMaskVisual=true /p:MetroGasMaskCapture=false /p:MetroChargerCancelTrace=false /p:MetroHealingTrace=false /p:MetroHealingCrashTrace=false /p:MetroEquipmentPickupTrace=false /m /v:minimal /nologo
python Tools/audit_equipment_release_binary.py ThirdParty/3Dmigoto/builds/x64/Release/d3d11.dll
```

Output DLL/PDB: `ThirdParty/3Dmigoto/builds/x64/Release/`. Audit is a binary boundary check, not visual validation. Build flags must be explicit: never ship capture/test harness/trace variants. Existing third-party warnings are not new feature failures.

## Runtime investigation pointers (only when needed)

Use the applicable computer-use skill/VR Modding Playbook before UI automation. Do not assume old persistent tool variables survive a new chat. Private runtime resources already exist; do not recreate a driver or ask user to aim their headset for normal automated menu navigation.

- Private profile: `Builds/lighter-implementation-20260929/runtime/openvrpaths.vrpath`.
- Private controller client: `Builds/grab-area-calibration-20260930/control/client.exe`; run with the explicit private `VR_PATHREG_OVERRIDE`. Do not put a proxy DLL alongside this helper.
- Client supports status, controller button pulses, measured `body-grip x y z`, mod-menu chord, pause-menu, and mirror capture; read tool source/docs before use.
- Read-only scoped symbol utility: `Builds/prologue-body-grab-20260930/scope.exe`. Supply process ID and directory with matching DLL/PDB.
- Read-only native equipment reader: `Builds/chest-grab-regression-20260930/read_native.py`.
- Normal runtime restoration uses SteamVR `vrstartup.exe` with `VR_PATHREG_OVERRIDE`, `VR_OVERRIDE`, `VR_CONFIG_PATH`, and `VR_LOG_PATH` removed from the child environment. Close private SteamVR first. Do not auto-launch the user's game unless needed/authorized; warn beforehand.

Recent private investigation restored all 27 original save files byte-for-byte. Do not infer the user's current Continue chapter from those historical runs; inspect current state if a new task needs it.

## Handoff completion

No pending code fix. New Body tab is accepted. User archive is accessible on the server, local old private folder absent. Full archive checksum verification remains unperformed, not an active requested task. Preserve local active project and all current user settings. Await the user's next objective.

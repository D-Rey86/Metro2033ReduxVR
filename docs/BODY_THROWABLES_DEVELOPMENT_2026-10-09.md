# C33 user-approved defaults for all equipment - October 9, 2026

Dustin confirmed: "I want where I have everything now to be the new default."
This supersedes earlier instructions to preserve the first five defaults or
wait for preferred coordinates. All NINE saved rigid mounts from the game's
`vr_equipment_layout.txt` were validated and embedded verbatim in Layout.Reset:
charger, mask, filter, syringe row, lighter, knife holder, regular grenade,
sticky grenade and incendiary. Original Anchor references stay unchanged so
child spacing and authored geometry remain intact. No hand/input/render logic
changed. Existing custom files retain precedence. Fresh installs and Reset
Placement use this new approved layout.

Exact source snapshot is tracked as
`Tools/fixtures/approved_vr_equipment_layout_2026-10-09.txt`, SHA256
`D59BBEA3392C40BE624475D874E4D759EE5840260166AEF57E832A890829FB1B`.
The prior five-item fixture remains for backward compatibility tests. All 45
C++ suites pass, including bit-for-bit comparison of every new default against
the independent saved fixture, missing-file/reset behavior, legacy v1 layouts,
and save/reload. Layout tests report 124,620 component comparisons. User headset
placement is the authority for the geometry; no speculative transforms or new
runtime performance cost were introduced. No game launch was needed.

Candidate: `H:/MetroVR-private-work/body-throwables-20261009/candidates/c33-approved-layout`.
DLL SHA256 `72AE63BEF5A3072B48FB2AB5EB809B05E5A23325797C08F604A1C5112A67AF87`.
PDB SHA256 `4B9AD8093E9336B0CE856829CABB317912BBC8DDEA226DFBD391E2AE2175D706`.
Baseline, test/build/install receipts: `Builds/approved-layout-20261009`.
Enabled and default-off Release builds succeeded. Installed with Metro closed;
saved layout, settings, saves and runtime files verified unchanged.

---

# C32 either-hand placement calibration - October 9, 2026

Dustin requested right-grip placement and either-controller support for every
item. Placement now accepts either grip for all nine mounts. The hand that
picks up owns the drag until that same hand presses grip again to save. The
other grip cannot steal or commit it. Simultaneous pickup presses choose left
once, deterministically; both hands must re-arm after a placement/cancellation.
Grab-area sizing retains its existing left-grip selection and stick controls.

Root cause: C31's calibration adapter accepted only left grip, required left
tracking, and always attached Drag to snapshot.left. C32 uses TwoHandDrag over
the established rigid attachment logic, with independent grip edges and a
single owner. Tracking validity follows the owning hand. Menus, recenter,
device identity changes, and lost owner tracking discard unsaved placement.
Input remains reserved until both grips release when leaving calibration.
Save haptics go to the placing controller. The right grip reuses the established
holster digital/Axis2 binding interpretation; gameplay routing stays blocked
during calibration as before.

Left contact tests are retained. Right selection reuses the existing rendered
free-hand volume, falling back to the measured native right-hand palm bounds
when available. It uses current controller tracking and the existing per-item
hit tests (all five syringe slots), with the established throwable approach
radius. No guessed hand offsets, new enumeration, searches, physics calls,
render surfaces, per-frame allocation or logging. Contact work runs only on a
pickup edge; files are read at initialization and written at explicit save.

Validation: all 45 C++ suites pass, including 124,620 layout comparisons.
New cases cover each of nine items with both controllers, independent motion,
other-grip rejection, preheld grips, simultaneous presses, release/re-arm,
owner tracking loss, and preservation of untouched mounts. Enabled and
default-off x64 Release builds succeeded. Runtime/headset acceptance remains
pending; automated checks do not establish visual reach correctness.

Installed with Metro closed; settings, layouts, saves and runtime files verified
unchanged. Normal SteamVR was not restarted.
Candidate: `H:/MetroVR-private-work/body-throwables-20261009/candidates/c32-either-hand-calibration`.
DLL SHA256 `AC0473C501446D61859316B31AA20AB16A15DEF855E36B9E4513B75A72D4AF4A`.
PDB SHA256 `FFE053B735EBF359DD28419444B8D0D33989D82202FF17C31D317A550B101FAA`.
Baseline/receipts: `Builds/either-hand-calibration-20261009`.
Preferred new defaults are still awaiting Dustin's saved placements; do not
invent coordinates. Read the saved version-2 layout after he confirms completion.

---

# C31 throwable placement calibration - October 9, 2026

Dustin requested moving each grenade and the knife pouch through the VR menu,
then making his chosen positions the defaults. C31 is installed for this step.
His preferred positions have NOT been measured yet; embedded placements remain
unchanged. Wait for him to finish calibration, read the game's saved
`vr_equipment_layout.txt`, validate it, and promote only the four chosen throwable
mounts to defaults while preserving the accepted original five equipment mounts.

Use VR menu **BODY > EQUIPMENT PLACEMENT**, close the menu, approach an item
with the left hand, press/release left grip to pick it up, move and rotate the
controller, then press left grip again to place/save. Repeat for the knife
holder and three grenade types, then disable placement calibration. Empty
throwable slots show representative items only during placement calibration;
counts still reflect actual known inventory. Knife and holder move together.
This does not implement gameplay withdrawal or throwing.

Implementation: nine rigid body mounts in `METRO_BODY_LAYOUT 2`; version-1
five-item layouts remain readable. Optional legacy `vr_throwable_layout.txt`
translations import when no version-2 layout is present. A version-2 file wins
thereafter. Reset Placement restores all nine embedded defaults. Grab-area
sizing, its version-1 file, five original scales, and debug palm tag stay fixed
at five types. Save validates all rigid mounts and uses the existing atomic
replacement/backup mechanism. Recenter, menus, tracking loss, and controller
replacement retain the existing drag cancellation behavior.

Contacts reuse the rendered left-palm descriptor, frame/epoch/device validity,
and existing 16cm approach radius; overlapping eligible items choose the
nearest mount. New selection is limited to placement calibration. Holder
rendering and count proximity use the same calibrated mount. Four cached body
transforms now take the existing shared layout lock; no searches, enumeration,
physics queries, cameras, textures, shaders, per-frame allocations or logging
were added. File work occurs only at initialization or explicit save/reset.

Validation: all 45 C++ suites passed, including 120,732 layout component
comparisons and 365 throwable visibility checks. Added coverage exercises all
nine drags/rotations, original-five fixture compatibility, legacy translation
migration, version-2 precedence/save/reload, new-slot cancellation, malformed
new rows and invalid-save rejection, and empty-inventory calibration previews.
Enabled and default-off Release x64 rebuilds succeeded. These are offline
checks, not proof of headset reach or visual acceptance. No game launch or
runtime performance measurement was performed for C31.

Installed candidate: `H:/MetroVR-private-work/body-throwables-20261009/candidates/c31-throwable-calibration`.
DLL SHA256 `37D3CEF1FCC57F767EEF500D9F031799FEF91EFBD308C3FCF5AE6F1A4100F924`.
PDB SHA256 `4CB7AB75A0C504FFD23C9F9A043D18F1B6010883CF583E3847F094B9B3346A98`.
Default-off candidate: `c31-default-off` in the same candidates directory.
Current C30 baseline and receipts: `Builds/throwable-calibration-20261009/baseline`.
Install occurred with Metro closed. Normal SteamVR was left running; settings,
profiles, saves and layout-file absent states were verified unchanged. Native
throwable asset files were not edited. No new public default coordinates should
be inferred until Dustin places the items himself.

---

# C30 grenade counts on the casing — October 9, 2026

Dustin rejected the busy grenade pouches and requested individual grenades with
remaining stock on their sides like the filter. C30 is installed. Grenade
pouches are neither loaded nor drawn, and their floating labels are disabled.
Counts now tint each grenade's private albedo on the wearer-facing curved
sidewall. The previously chosen nearby-only visibility remains. At zero stock
the grenade disappears, so there is no grenade surface/count to display. The
knife holder and its existing nearby label remain unchanged. Grabbing and
physical throwing are still subsequent work.

Installed candidate: `H:/MetroVR-private-work/body-throwables-20261009/candidates/c30b-grenade-counts`.
DLL `E0D5C243C629AC3C0697287816300B3E3E4F2D88E7528FC0A05748AA990A51D0`;
PDB `D51A89C3F7B70DC0A4BEB36AA84765F422AF2C465C922AC0EBEC37D93C592B26`.
Installed assets match `Builds/grenade-labels-20261009/package-final`.

`GrenadeCountTexture` follows the existing filter approach: cached RGBA albedo,
same native opaque shader/mesh/material pass, texture uploads only on stock or
visibility changes. Withdrawal restores original RGB; alpha is preserved.
Only dirty mip rectangles are updated. No new camera, render target, draw,
shader, physics query, device enumeration or per-frame allocation was added.
Removing three holders eliminates their six stereo draws. C30 performance has
not been benchmarked in game; prior C29 timing is not C30 evidence.

Original main-casing UVs proved unique for regular/sticky, but the incendiary
reuses UVs between different facets. Painting directly there repeats/distorts
numbers. The preparation tool verifies an unused atlas region including its
gutter, unwraps only the incendiary's cylindrical sidewall into that region,
and resamples the original albedo and bump. Caps keep their original UVs.
Geometry, normals, tangent basis, weights and triangle ordering are preserved
for all 4,290 indexed vertices. Duplicate chart-edge vertices increase its
vertex buffer from 1,092 to 1,184; triangle count is unchanged. The other
grenade meshes are unchanged. Native position scale remains 3/8192.

Preparation: `Tools/prepare_grenade_counts.py SOURCE_PACKAGE NEW_OUTPUT`.
It refuses existing output, validates atlas isolation and incompatible UV
overlap, and emits count-map/albedo plus refreshed package hashes. No archives
or game files are modified by the tool. Mapped source patch is X=-39..39,
Z=15..105, Y>40, with sticky's native translation removed for correspondence.
These are original mesh units, not guessed controller offsets. The numeric
layout preserves the full unsigned range (multiple rows for long counts).

Verification:

- All 45 existing C++ regression suites pass; opt-in and default-off builds pass.
- `test_grenade_count_texture.cpp` tests all three actual packages on hardware
  and WARP: count changes, zero, full range, hide/restore, native alpha, every
  mip against a full CPU reference, and unchanged context state.
- The updated cache test passes 258 checks for each grenade's live albedo and
  for the unchanged legacy healing path on both hardware and WARP.
- Blender inspection uses original indexed geometry and the actual C++ GPU
  texture output. `count-preview.png` shows all three readable surface labels.
  Hidden original/remapped comparison has mean absolute RGB-byte difference
  0.094 and p95 1 in the fixed incendiary region; this is albedo/geometry
  evidence, not native lighting or headset acceptance.
- Final source hashes match the installed build; package hashes match installed
  files. Current C29 baseline, assets and all 33 current files were preserved
  first under `Builds/grenade-labels-20261009/baseline`. All 31 nonbinary files
  still match afterward. `install-c30.json` records installation.

Metro was already closed. Normal SteamVR server 54140 was left running and no
game/private runtime was launched. C30's native in-game appearance/readability
still needs Dustin's headset check. Do not claim live C30 visual acceptance.
This newer baseline supersedes old save/config snapshots for any recovery.

# C29 body grenade and throwing knife preview history

## Installed result and next check

C29i is installed on `codex/ik-hands-collision`. Four compact belt holders show
one throwing knife and one regular, sticky and incendiary grenade when their
stock is positive. Empty holders remain and show zero when approached. Exact
counts appear only near either hand. Unknown stock fabricates neither an item
nor zero. The holders do not yet respond to grip: pickup, fixed held grips,
arming and physical throwing are subsequent milestones in
[the throwing plan](PHYSICAL_THROWABLES_PLAN_2026-10-09.md).

Dustin explicitly authorized private-runtime/game control and continuing
regardless of usage. The owned private game exited normally after verification;
the owned private runtime was stopped. Normal SteamVR settings/registry, saves
and game configuration remain unchanged. No push, release or asset redistribution.

The necessary physical check is to look down at the belt and approach each
holder with each hand. Confirm comfortable placement, nearby count readability
and an uncluttered layout. Holster first to inspect the ordinary right hand.
These are proposed UX defaults, not measured anatomical offsets. Physical fit
acceptance has not happened yet.

Installed DLL: `0190653D2B24EF7FF8EDA1F4D4348DA5D8442571F8D7EE185859652DBFE84507`.
PDB: `A79E0561E2108838324D2E8CDDC8C5B0F2D2A27E3AB88E1D636B5F493D08982A`.
Candidate: `H:/MetroVR-private-work/body-throwables-20261009/candidates/c29i`.
Installed `VisualGestures/native-throwables` matches private package 03 exactly.

## Native contract and rendering

Read-only census, exact getter disassembly and native inventory HUD agree on
the current checkpoint: zero knives, two regular, zero sticky, four incendiary.
No inventory methods were invoked and no stock/health fields were written.
Controlled native consumption/pickup and projectile ownership need separate
proof before physical throwing is implemented.

Player equipment is at `+B70`; cache readiness is DWORD `+E8 == 1`. Equipment
vtable slots `B8/C8` must resolve to RVAs `4F8840/4F70D0`. Typed cached interfaces
are at `+38 + type*8`; type byte is `+AA`. Each exact vtable and seven-byte direct
getter is validated before reading the field. Failed reads become unknown.

| Presentation | Type | Vtable RVA | Getter RVA | Count field |
| --- | ---: | --- | --- | --- |
| Throwing knife | 14 | A8F330 | 1EA308 | +31C |
| Regular | 3 | A86450 | 1EA318 | +6EC |
| Sticky | 9 | A89370 | 1EA318 | +6EC |
| Incendiary | 13 | A86450 | 1EA318 | +6EC |

Type 11 is the melee knife with a constant getter, not throwing knife stock.
Supported executable SHA256:
`183EF65212E351C55A2832C3F3C8B04616B153697913D33B1E27683163F14E15`.

`BodyThrowableVisual.inl` reuses this frame's equipment snapshot and resolved
gas-mask player. Opaque meshes and labels share a presentation cache keyed by
frame, player, recenter and body epoch. Left proximity uses rendered anatomical
contact; right uses the shared right hand box or accepted palm fallback when
armed. Entry/exit radii are 16/19 cm; epoch changes/stale gaps reset hysteresis.
Overlapping nearby holders can both show counts. Cached seven-segment geometry
supports the complete unsigned count range without per-frame string allocation.

Six cached rigid resources use the existing opaque equipment pass, camera,
lighting, stereo outputs and foreground depth range. One grenade holder resource
is instanced three times. Counts share the calibration renderer and stereo
targets with independent eye projections. C29i prepares the label shader during
asset loading, before the first reach. No inventory scan, global search, input
enumeration, extra physics query, camera, render texture, GPU readback or
per-frame logging was added. Existing foreground drawing remains; environmental
collision/depth occlusion is not introduced here.

The original five-item layout files/defaults and input logic are unchanged.
Default torso-frame anchors, in metres, are knife `(-.22,-.54,.13)`, regular
`(.13,-.54,.13)`, sticky `(.235,-.54,.13)`, incendiary `(.34,-.54,.13)`.
An independent optional file is read once with strict ordered IDs, finite
coordinates within one metre and no trailing data:

```text
METRO_THROWABLE_LAYOUT 1
0 -0.22 -0.54 0.13
1 0.13 -0.54 0.13
2 0.235 -0.54 0.13
3 0.34 -0.54 0.13
```

No `vr_throwable_layout.txt` is installed now. The forward visual fixture was
removed before the final belt/default comparison. There is no new calibration UI.

## Original assets and rejected experiments

Game-derived bytes remain private/ignored. `prepare_throwable_visuals.py` builds
a fresh output from audited mesh/texture bytes without changing archives or the
game. Original coordinates/normals/UVs/weights remain; rigid bone rows map to
identity and u16 indices widen losslessly. Native position scale is `3/8192`.

| Asset | Vertices / indices | Original selection |
| --- | --- | --- |
| Knife | 223 / 807 | att_knife body; selflight overlay excluded |
| Regular | 966 / 3846 | att_bomb_low body |
| Sticky | 966 / 3846 | predohranitel/bomb_shipy.mesh body; lighter excluded |
| Incendiary | 1092 / 4290 | att_bomb_flame parts 0+1; eye_add excluded |
| Knife holder | 108 / 204 | att_knives0_01 |
| Grenade holder | 362 / 792 | stalker_grenade_holder |

The incendiary's selflight part 1 is its main casing, not an optional glow.
Both casing parts use the original molotov texture and stored opaque adapter.
The regular/sticky bump alias is native `wpn34/wpn34__bomb_bump` (two underscores),
read from metadata. att_bomb_hard's unavailable spikes texture was rejected.

Two failed visual experiments restored C28 before corrections: C29d holders
covered items; actual projection/bounds proved the depth sign error. Backing is
now positive mount Z by holder half-depth + item half-depth + 2 mm. C29g showed
incendiary caps without a body; original geometry proved the missing casing.
Package 03 includes both casing parts. Knife geometry proves +Z blade tip;
its basis stores blade down, handle up. Grenades retain their vertical basis.

## Verification, performance and recovery

Private evidence root: `Builds/body-throwables-20261009`.

- All 45 public C++ suites pass; focused display/glyph/spatial test: 361 checks.
  Opt-in C29i and default-off final isolated builds pass.
- Hardware and WARP count tests cover stereo, hidden labels, zero/full-width
  counts and context restoration. All six assets plus legacy healing pass cache
  replay tests on both (257 checks/run); complete incendiary separately passes.
- C29h forward fixture captures 49–52 prove left regular count 2, armed-right
  incendiary count 4, empty knife count 0, complete casing visuals and labels
  disappearing after withdrawal. Native stock remains unchanged.
- Final C29i belt receipts `runtime-c29i-before-hover.txt`,
  `runtime-c29i-belt-near.txt`, `runtime-c29i-belt-away.txt`,
  `runtime-c29i-paused.txt` prove all six resources, precreated label renderer,
  expected stock, normal-belt proximity flags, withdrawal and settled pause gate.
- Matched gameplay captures/censuses and CSV files use
  `c28-gameplay-valid-*`, `c29i-gameplay-valid-*`, and
  `timing-{c28,c29i}-gameplay-valid.csv` names.

Same Dead City checkpoint, private runtime, settings and fixed controller poses;
20-second completed compositor histories, without concurrent compilation/tests:

| Build | Samples | GPU median | GPU p95 | Interval median | Interval p95 |
| --- | ---: | ---: | ---: | ---: | ---: |
| C28 | 1123 | 14.471 ms | 15.885 ms | 12.971 ms | 15.464 ms |
| C29i belt defaults | 1127 | 14.449 ms | 16.549 ms | 13.010 ms | 15.768 ms |

Median is effectively unchanged; GPU p95 is 0.664 ms higher. One short pair
cannot attribute that tail difference or prove no performance regression.
This is null-HMD desktop evidence, not headset refresh-rate/allocation-pressure
or AMD hardware qualification. The earlier C28 menu sample is invalid, and
C29h forward fixture timing is not the matched belt comparison.

Latest baseline `baseline/receipt.json` preserves 33 current files including
accepted C28 DLL/PDB. `final-recovery-c29i.json` verifies all 31 nonbinary files
identical, zero restoration writes, private process cleanup and no fixture.
Never restore older syringe/C25/C27 save snapshots over current user saves.

An earlier GPU timeout (LiveKernelEvent 141, nvlddmkm) preceded C29h's launch
and aborted the old compositor; this does not establish mod causation. The
replacement private compositor ran C29h, C28 and C29i without another recorded
fence/watchdog error. No driver, clock, settings or reboot changes were made.
Windows desktop capture remained broken with 0x887A0005; accessibility activation
and the private OpenVR mirror supplied later verification. Do not retry stale
desktop coordinates. WER evidence is `gpu-incident-wer.json`.

An SDK chaperone pitch experiment was ineffective (null driver discards pitch);
original identity was restored and the private-only chaperone file archived
after cleanup. Normal chaperone was untouched. Existing holster/shared equipment
suites and legacy healing GPU tests pass; this was not a new full interaction
playthrough. Physical fit/readability is the next required human check.

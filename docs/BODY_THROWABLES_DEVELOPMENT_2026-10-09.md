# Body grenade and throwing knife preview — October 9, 2026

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

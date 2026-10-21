# Prepared grenade fuse cue

Dustin requested a visible cue after pressing trigger, and authorized private
game/SteamVR tests. The original game's fuse-lighting presentation does not prove
a reusable Redux effect. This cue is original procedural art; no external
texture, licensing dependency or game-derived asset is added to Git.

A fresh trigger press publishes the existing Interaction::Armed state with its
holding snapshot. A flickering ember and five small fading sparks appear at the
held regular/sticky/incendiary grenade's fuse end. Trigger release retains the
cue; grip release submits the established native throw and hides it. Unprepared
grenades, knives and body items remain unlit. Menu/cancellation/stale-frame gates
are shared with the held pose. This is a preparation cue, not a cooking timer or
replacement projectile effect. Native timing, inventory, throw and hand poses
are unchanged.

Distal mesh vertex centres were measured at original scale 3/8192:

| Item | Packed X | Packed Y | Packed Z |
| --- | --- | --- | --- |
| Regular | 10/3 | -50/3 | 651 |
| Sticky | 180.5 | -14 | 655 |
| Incendiary | 3 | -14 | 656 |

The existing EquipmentGrabRenderer supplies its vertex shader, layout, dynamic
buffer and context scope. One procedural pixel shader and RGB additive blend
state initialize with the equipment assets. Held-item eye charts are retained
at the opaque boundary; the cue draws after native transparency, independently
projected in each eye. Initialization failure leaves existing equipment usable.

Performance audit: six quads, one draw per eye only while prepared; fixed stack
storage, no render-loop allocation/logging. No extra camera, render texture,
scene search, device enumeration, physics query, asset readback or clock query.
Animation uses the existing frame timestamp. No measured whole-game performance
comparison or AMD hardware test is claimed.

## Installed and verified

Candidate `c38-prepared-fuse-cue-01`:

- DLL `8B5EB9D214CBDF6818218C3FB422D5A09933D2C1CACCE0B3A804FF719242EE17`.
- PDB `B6652438AB52CDBCDB7D152C7AB7F225E3F261D5A688857703EACD99B9D52003`.
- Full build: 50 source hashes; 45 of the previous 49 unchanged. Four changes:
  held-state publication/declaration and the equipment render path.
- GPU/WARP pixel tests: prepared-only RGB, stereo parallax, preserved alpha,
  restored context bindings. Existing checks pass: physical ownership/arming/
  release 990, pickup 89, shared routing 80, healing 163/633, and GPU/WARP
  calibration/count rendering.
- Actual Dead City private gameplay: regular, sticky and incendiary with both
  hands; cue follows fuse tip and persists after trigger release. Paired unlit/
  lit eye captures cover right regular and both-hand sticky/incendiary. Each
  release consumes one item and clears held/prepared state.
- Timed right-hand pause chord cancels prepared incendiary: cue/item disappear,
  inventory stays `[3,0,0,1]`. Earlier externally timed Escape missed the holding
  window and threw normally; excluded as a cancellation test.
- Empty sticky checkpoint used the existing process-local two-unit fixture;
  both units consumed. Its delayed restore refused to write after the native
  interface changed; current sticky inventory was zero. No fixture shipped.

Evidence: `H:/MetroVR-private-work/body-throwables-20261009/fuse-cue-20261010`.
`live-fuse01.jsonl` 884 samples, `live-sticky01.jsonl` 786, and
`live-cancel-chord01.jsonl` 393; no read errors. Private helpers/captures excluded
from Git. Launch handled safe-mode with No and dismissed room setup without
changing normal runtime settings.

Baseline: accepted commit `3d98ab4` and `before-fuse-cue01/receipt.json`.
All owned private processes closed; all 44 protected paths restored/verified,
then only the tested DLL/PDB installed. `final-protected44.json` verifies final
state: normal SteamVR, saves, layout/calibration and eight hand rigs preserved.

Remaining acceptance: Dustin's normal headset check of visibility/comfort with
his usual poses. Private null-HMD tests establish runtime behavior and rendering,
not headset comfort or every controller profile.

# MR35: held-magazine reflected-camera correction

October 30 headset acceptance: Dustin reported "That fixed it." The magazine
flicker repair is accepted. His subsequent right-hand holster report is a separate
issue; the Alt-Tab regression below also remains open.

Steam is the primary installation. MR35 is installed in Steam and isolated Legacy;
headset acceptance remains pending. This follows `STEAM_PRIMARY_MANUAL_RELOAD_2026-10-30.md`.

## Measured failure

Dustin reproduced the rapid held-magazine flicker in the Steam MR34 installation
with his headset. He identified the affected object as the magazine acquired from
the pouch, and later reported that particular viewing directions trigger it.
Passive diagnostics observed calls and copied transforms, without controlling
head/controller poses or changing return values.

The initial trace captured 1,302 held frames, including a 1,130-frame second carry
after fresh pickup. That carry contained 322 adjacent translation jumps larger
than one native unit. Every held frame still submitted a successful shell replay;
draw success alone had hidden the underlying positioning failure in earlier work.

The detailed trace captured 383 held samples before the process closed. All 312
displaced samples had negative-determinant camera corrections, while all 71
nearby samples had positive-determinant corrections. The stored hand world basis
remained proper; the resulting displaced magazine basis was reflected. Example
frame 5506 placed the magazine at approximately (-0.092, -23.045, 22.624) in its
submitted chart, with correction determinant -1. The hand world reconstruction
using those late camera globals disagreed by approximately 32.334 along world Y.

This matches the documented, user-accepted October 1 body-equipment camera bug:
`BODY_EQUIPMENT_VISIBILITY_2026-10-01.md`. Metro's reflected-camera packet can
replace the general camera globals before opaque phase exit. Equipment already
uses a protected normal-camera snapshot for its projection. Manual reload's
independent held/dropped placement still used the general camera globals, mixing
the reflected transform with the normal projection. No lighting change is justified.

## Correction and affected systems

The existing EquipmentCamera supplies the world-to-submitted transform from its
paired normal first-eye view and correction. The already-qualified equipment pass
computes it once and supplies it to held and cosmetic dropped magazine rendering.
The original world positions and physics remain unchanged. Other body equipment
keeps its accepted camera path. Ammo, pickup, snap, bolt, native hide, controller
tracking, scene/reflection rendering and non-Kalash behavior are not changed.

This reuses the existing stereo camera snapshot and resources. It adds no GPU
surface, draw, query, readback, allocation or release diagnostic. It also avoids
recomputing the inverse separately for each dropped-magazine request. There is no
headset/GPU-specific projection or hardcoded level/direction exception.

## Verification and installation

- All 69 C++ suites pass. The camera regression test checks that a reflected
  update cannot move a world magazine away from its normal-camera position.
- Native visual replay WARP tests pass, including pixel/stereo and route checks.
- Historical live camera replay passes 363 phase exits and 333 native stereo
  comparisons, preserving the previously accepted equipment fix.
- Enabled and disabled Release x64 builds pass, with test harness disabled.
  Existing third-party missing-PDB warnings remain; no build errors.
- Installed DLL SHA256:
  `07ea4a8551ce9f2a060c079b861be20d87a26db8e09957c09db375487c14fa8d`.
- Steam and isolated Legacy DLL/PDB hashes match sealed MR35 outputs. The isolated
  launcher's pin is updated. Menu settings/calibration are byte-identical to MR34.
  Saves/assets/runtime settings were not changed. No game/runtime was launched or
  closed by the installation. MR35 has not yet received headset acceptance.

Evidence is in ignored `Builds/steam-primary-20261030`: `flicker-live` and its
`transform-trace` child, `mr35-final`, `mr35-feature-off`, test/build logs,
`MR35-installed.json`, and `before-mr35-install` (Steam subfolder 0, isolated 1,
original launcher at backup root). `before-mr35-source` preserves pre-change sources.
The detailed observer ended when the game process exited; it did not automatically
reattach after restart. Its saved samples remain valid, but cannot describe the
subsequent game session. Both observers are detached.

## Separate Alt-Tab regression

Dustin reports that tabbing out and back causes the reticle and pause menu to
appear in only one eye and prevents magazine grabbing until restart. He states
that this previously worked. This is recorded for regression-history comparison;
it is not fixed by MR35 and its cause has not been established. The current trace
was designed for magazine transforms, not focus/swapchain recovery, so do not
attribute this regression to any particular subsystem or claim it resolved.

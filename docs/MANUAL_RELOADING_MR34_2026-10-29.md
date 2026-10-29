# MR34: reversed grasp and persistent detached-magazine visibility

MR34 is installed and enabled in isolated Legacy. It contains the measured
front/back grasp correction developed as MR33 and a separately reproduced fix
for the native magazine reappearing during scoped ADS transitions. **Dustin's
reported rapid disappearance/reappearance of the carried magazine remains open.**
Simulator submission success is not headset visual acceptance.

Read MR32 and its MR31 evidence chain for the preceding implementation:
`MANUAL_RELOADING_MR32_2026-10-28.md`.

## User feedback and scope

Dustin reported continuing flicker, a backwards grasp, and absent-looking rounds.
He clarified that the magazine is upright but front/back reversed. The design
approval rule was removed at his request and remains removed. Free extraction,
unrestricted carry, the approved proximity snap, ammo accounting, pouch placement
calibration, cosmetic drops and other weapon families retain their existing rules.

The previously supplied video remains saved at
`C:/Users/Dustin/Videos/2026-10-28 18-33-32.mp4`; its earlier extracted evidence is
in ignored `Builds/manual-reload-prototype-20261028/mr31-investigation`.

## Grasp correction

- Rotate the MR31/MR32 magazine chart exactly 180 degrees about its local Y axis:
  front/back reverses and the long-axis/up direction remains unchanged.
- Fit contact translation and finger curls against the measured native normal
  left-hand curves, the native shell and the union of all 31 native content poses.
  Pickup approach angle does not determine the grasp; original and pouch units
  use the same chart.
- Exact C++ hand articulation gives a minimum shell convex-hull clearance of
  approximately 0.598 mm. Full triangle checks find no hand intersections with
  the shell or the native contents at any count from 0 through 30.
- The handling regression test now checks the requested upright/front reversal
  in addition to existing original/fresh acquisition and scale controls.

Measurement, fit, exact articulation and triangle evidence is in ignored
`Builds/manual-reload-followup-20261029/grip-front-correction`. An initial analysis
fixture mixed model and hand-reference charts; it was corrected before any
production installation. Use `shell-verification.json`, `all-count-verification.json`
and the `verify-*-02.out` results, not the earlier intermediate report.

## Reproduced scope-related ghost and fix

The current user save is Frontline / Chapter 4 War, with Kalash ammo `(9,1,0)`.
It differs from the older Defense fixture. `scope_forced_ads=1` is unchanged.
The user save/profile was copied into private diagnostic profiles.

A stationary-gun 150-second carry trace did not reliably reproduce rapid flicker.
Moving the gun hand exposed a different concrete failure. Bringing the optic
near the eye requests 1.744x scope magnification and native visual ADS. Native
states 2/3/4 interrupt the reload command session. Its phase becomes Ready, while
the independently carried unit and the acknowledged `magazineDetached` flag
remain intact. The visual preview count can become zero while nine native
cartridges remain visible. MR32/MR33 required an active reload session to qualify
the hide through that count mismatch, so the gun's magazine reappeared.

MR33's controlled scope trace recorded 127 failed-hide frames out of 2,088 traced
frames. Every failed frame still had `magazineDetached=1`, `magazineSeated=0` and
session phase Ready. CPU/render palettes matched. The independent carried draw
continued throughout; this does **not** prove reproduction of Dustin's remaining
whole-carried-magazine flicker.

MR34 derives visual detachment from the already acknowledged flag, matching gun
identity/engine lifetime and zero native magazine ammo. That state permits the
already joined native render skeleton to remain hidden through interruption.
It does not relax shader, palette, draw-parent, owner or lifetime qualification.
Collision readiness remains separate and continues to gate physical progress.
Scope input, magnification, native animation and ammunition commands are unchanged.

The candidate scope trace contains 2,209 frame groups, including 125 interrupted
frames: zero failed hides in those frames and zero replay-submission failures.
Returning from the scope permits normal insertion with ammo restored to `(9,1,0)`.
Both persistent detached/seated flags then clear. Forty passive native rigid
calls after seating preserve the ordinary attached magazine (`hide=modify=0`).
The live fixture saved the successful post-scope seated state before its final
assertion hit an undefined Python variable. The recorded initial/final snapshots
were independently checked for exact ammo equality and completed seating; the
fixture was corrected. See `mr34-live/candidate-scope-analysis.json`.

## Cartridge investigation and remaining limits

The baseline diagnosis traced the actual fresh nine-round GPU inputs. Vertex and
index buffers match the archived native geometry byte-for-byte. The private GPU
bone palette matches native fresh pose 9. Native-VS WARP stream output agrees
with decoded/skinned positions within 2.34e-8. Depth uses LESS_EQUAL with writes;
stencil, blending and predication did not explain the absent appearance.

A bounded actual-draw before/after capture measured 10,423 cartridge pixels in
each of the three native G-buffer outputs. The material-color output (slot 2)
and slot 0 retain those pixels before Present. Slot 1 changes during later
processing; it was not assumed to remain unchanged or assigned an unproven cause.
These captures establish cartridge rendering in this private reproduction, not
that the headset appearance is acceptable. A nine-round native stack leaves much
of the magazine window empty; rounds were not fabricated to make it look full.

A later experimental depth readback used an invalid partial depth/stencil copy.
Its depth values are excluded from evidence. A hypothesized hand/held viewport
mismatch was not established, and no viewport/depth-policy change was made.

Rapid carried-magazine disappearance was not reliably reproduced despite long
carry, hand/head rotation, gun movement and scoped-transition traces. The next
useful evidence is a live headset trace during the reported failure. A supervised
headset launch still requires Dustin's readiness; his availability is not inferred.

## Verification, installation and preservation

- All 69 C++ suites pass. Release x64 builds with manual reload enabled and
  disabled pass; the production build excludes the test harness.
- MR33 and MR34 live original/pouch pickup, carry, rotation, head turns and
  automatic seating pass, conserving `(9,1,0)`. MR34 also passes the measured
  scoped-interruption hide and post-scope recovery controls described above.
- No production camera, render target, physics query, object search, device
  enumeration, allocation, readback or diagnostic logging was added. The new
  visibility check reuses the existing state lock and cached owner fields.
  These diagnostic runs are not hardware performance benchmarks.
- Installed DLL: `a7215e188140768b807e5d475b31d7e64a93c7ea10044b2be18a0f6118420875`.
- Installed PDB: `de7933fae3b6c6a7d155c1c8951d2734542ff689287eb2aab977b595847531ba`.
- `D:/Metro2033VR-Experiments/legacy-launcher.json` pins MR34;
  `manual_reload=1` remains enabled. Use the isolated Legacy desktop shortcut.
  Ordinary Steam's Legacy executable and C25 DLL were verified unchanged.
- MR32 recovery is in ignored `Builds/manual-reload-followup-20261029/baseline-mr32`.
  The verified grasp-only MR33 pair/settings/launcher/assets are in `before-mr34`.
  Earlier MR31/MR30/MR09/C25 recovery remains preserved.
- All 34 original-profile/normal-runtime files in the prelaunch receipt match.
  All 20 manual-reload assets and menu settings/calibration match the baseline.
- Owned diagnostic game, controller helpers, observers and private SteamVR are
  closed. Only the exact owned Metro audio sessions were muted; other apps were
  unchanged. A diagnostic menu-startup failure was recovered by restarting the
  owned game, without changing the candidate, runtime configuration or user saves.

Receipts, sealed enabled/disabled outputs and detailed measurements are in ignored
`Builds/manual-reload-followup-20261029`: `MR34-installed.json`,
`MR34-final-preservation.json`, `mr32-baseline`, `mr33-live` and `mr34-live`.
Next-Gen remains parked. No publication was performed.

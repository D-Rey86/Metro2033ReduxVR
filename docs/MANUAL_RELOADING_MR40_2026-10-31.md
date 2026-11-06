# MR40 — Kalash charging-handle pull and release

MR40 is installed and enabled in ordinary Steam (primary) and isolated Legacy.
It retains MR39's outfit-hand repairs and the accepted magazine handling. This
change completes the charging step of an empty Kalash reload: insert the fresh
magazine, grab the actual handle on the receiver's right side, pull rearward,
then release grip. The bolt returns forward independently of the hand. A short
pull returns without chambering; a tactical reload with a chambered round still
needs no charging action. The existing held pull-and-forward-return path remains.

## Evidence before implementation

MR39 already contained an early bolt prototype. Its code required the hand to
hold grip through both the rearward and forward strokes. Releasing reset the
cycle. The visible handle tip also differed from its acquisition datum.

An actual MR39 simulator control reproduced both problems using ordinary
controller input, without native ammo writes or cold test exports. Gripping at
the visible handle tip left handling mode 0. The old datum acquired mode 7.
After a full completed pull, releasing left the session in NeedsCycle with
native ammo `(0,0,46)` and no fill. The positive old-datum control establishes
that the initial miss was not merely an unavailable weapon or missing input.

The native Kalash mesh has 73 vertices influenced by bolt bone 51. Its 24
outward handle-tip vertices occupy x `.03955078125..041748046875`,
y `.0113525390625..0223388671875`, z `.0025634765625..00732421875`.
MR40 uses their bounds center as its datum. This is about 3.36 cm from the old
point, outside the existing 2.8 cm acquisition radius. The mesh SHA256 is
`dbaefd7e6389920d8d4ef7e9f45cf6e8c781971ede26f8e58f2558de53a4bed8`.

The previous native empty-reload trace contains 960 read-only skin samples.
Relative to receiver root 0, bone 51 travels `.074679645` native units along
negative local Z. From the measured maximum to the closed stop takes 116 ms.
MR40 samples that measured return curve, normalized to the released distance;
it does not infer the motion from frame count or prescribe a new weapon axis.
The final native residual below .05 mm is treated as the closed stop.

The [HL2VR official manual](https://halflife2vr.com/manual/#reloading) also
separates magazine insertion from weapon-specific chambering and describes
grabbing/pulling a slide or charging handle for its applicable empty weapons.
Its SMG handle is at the back; Metro's Kalash position comes from Metro's own
geometry. The local Playbook's physical-reload route similarly recommends
measuring the weapon's axis and travel. Neither establishes Metro's native ABI.

## Implementation and ownership

`ManualReloadBolt.h` holds the measured handle datum and bounded return curve.
The existing receiver-local projection and bolt-only palette override remain
in charge of motion. Wrist rotation no longer cancels the held bolt or forces
the hand back to its acquisition orientation. The existing positional blending
and completed-contact receipt still guard visible stroke progress.

On release, a separate BoltReturn mode frees the hand immediately. It retains
only the last completed bolt distance and verified full-pull latch. The return
uses the existing gun palette and does not require the released hand to stay
beside the handle. Native fill can occur only after the 116 ms return interval,
fresh presentation readiness, and a completed return draw within the existing
2 mm closure tolerance. A short pull never arms that fill. Native ownership,
tracking, menus and acknowledgement failures retain their cancellation rules;
there is no delayed fill after invalidation. The existing native transaction
remains the only authoritative ammo transfer.

No new camera, surface, GPU readback, physics query, device enumeration, heap
allocation or production diagnostic was added. Idle handling gains a mode check;
the small fixed return table is evaluated only during that return. There is no
hardware frame-time or cross-vendor performance claim.

## Verification and limits

- All 69 C++ suites pass, including full/short release, final held sample on
  release, missed-draw readiness, repeated completion, cancellation, wrist
  rotation, curve monotonicity and existing magazine/accounting controls.
- Release x64 builds with manual reload enabled and disabled pass. The installed
  enabled DLL excludes the test harness.
- Actual controller-driven empty reload: `(29,1,17)` → remove `(0,1,46)` → fire
  remaining chamber `(0,0,46)` → insert with no fill → pull/release `(29,1,16)`.
  Exactly one unload and one fill; total after the shot stays 46.
- Tactical removal/reinsertion preserves `(29,1,16)` and reaches Ready with no
  charging step. A following short pull leaves `(0,0,45)` unchambered. Full pull,
  wrist rotation, release and moving the hand away produce `(29,1,15)`. Ordinary
  trigger input then fires normally to `(28,1,15)`. Six adapter transfers cover
  the three reloads; short pull and cleanup add none.
- A bounded private observer captured 1,120 actual indexed body draws. All 1,026
  modified bone-buffer uploads exactly match their prepared output at the draw.
  Both eyes have 513 moving draws and 23 spring-return draws. Receiver bones
  0/1/50 and palette header remain bit-exact. Existing magazine join roundoff is
  at most `1.1921e-7`; receiver-local bolt prediction error is below `5.79e-7`.
  No observer errors or new render resources.

One tactical test initially reused an open-hand tracking basis after the magazine
grasp changed articulation. Its requested pose had not reached the insertion
orientation. The private script now derives the current chart and verifies its
rotation before judging placement. Corrected controller inputs passed with the
same production binary; no magazine code was changed to accommodate the script.

These are simulator gameplay and actual draw/upload checks, not physical-headset
acceptance. The Defense checkpoint is a dark crawlspace and the saved mirror
frames do not provide a useful close-up of the grasp. Reach, close-up appearance,
and feel remain unaccepted. No custom grasp-pose polish or dedicated native bolt
audio was added. This pass does not add loaded-gun round ejection/press checks,
other weapon reload profiles, or a physical safety lever. Alt-Tab remains open.

## Installed artifacts and recovery

DLL SHA256:
`36bdc2c90e53d0b7c1e78137036ba46a0b7824e48824906c77e73ad417acf705`

PDB SHA256:
`9534499cc91a4c508f532d2083cd00b59852638db9608c5ba60f5f02f18fb5a5`

Both installed pairs and the isolated launcher pin match. Manual reload remains
enabled. Settings/calibration and all 20 manual-reload assets match their prior
hashes. All 33 protected original profile/runtime files match the fresh baseline.
Only cloned Legacy saves and the private simulator registration were used.

Ignored `Builds/charging-handle-20261031/before/{0,1}` preserves MR39 DLL/PDB and
settings for Steam/isolated Legacy respectively. `before/legacy-launcher.json`
preserves the old pin, and source baselines are beside it. The sealed candidate
is `mr40-final`; `mr40-disabled` must never be installed as the enabled candidate.
`MR40-final-receipt.json`, `MR40-qualification.json`, `MR40-gpu-audit.json`,
`baseline-empty-result.json` and `native-measurements.json` record the evidence.
Raw bounded observers are under the existing ignored manual-reload prototype
folder. Helpers ended neutral, observers detached, and owned game/VR sessions
closed. No Next-Gen work, Git publication or user-save migration occurred.

# MR55 — Bigun manual reload

MR55 is installed and manual reload remains enabled in ordinary Steam Legacy
and the isolated Legacy copy. This brings the implemented roster to twelve:
Kalash, Bastard, Duplet, Revolver, Kalash2012, Abzats small20-round box, VSV,
Shambler, Tikhar, Helsing, Hellbreath and Bigun.

New Bigun VR reach, appearance, interaction and performance are not physically
accepted. Dustin asked to do that checking later and to avoid further simulator
acceptance loops. No VR simulator was used for this build.

## Bigun procedure

The implementation follows the measured native split between empty and partial
reloads. On empty, grab the front loop/barrel assembly and pull it forward to
expose the first loading position. Take one native shell from the calibrated
left-waist pouch and bring its forward end near the loading position; it snaps
at the existing6cm/60deg tolerance. Return the barrel assembly, pull the visible
external hammer back and release. The game performs its own chamber indexing;
firing stays blocked until that native movement settles. For the remaining
shells, or an ordinary top-up, turn the front assembly to its native loading
stop, insert shells one at a time and turn it closed. A top-up needs no extra
hammer cycle.

The shell is held in a fixed, surface-fitted grasp. It can be carried freely
until released. Released shells use the existing harmless cosmetic SDK drops
and disappear after five seconds. Stock is debited only by the acknowledged
native insertion, so dropping a fresh shell does not discard reserve ammunition.
The existing pouch placement calibration remains in use.

## Evidence and verification

See [the native foundation](BIGUN_NATIVE_FOUNDATION_2026-11-04.md).
Native partial/empty reloads, per-shell transfer, mask/visibility and persistent
chamber indexing were measured in an isolated unmodified flat-screen process.
Six native index cycles conserved ammunition/state and restored the original
counter and poses. All41 native packed mesh ranges matched the archives.
Both shell parts have qualified native material bindings; the incoming shell's
own geometry is acquired from its exact packed ranges using those bindings.
No previous native reload is required to prepare the pouch shell.

The held-shell fit has zero triangle intersections in an independent exact
C++ hand-pose check. Its two cosmetic collision boxes cover40,656 sampled
native surface points.79 C++ suites, additional full/partial/short-reserve
Bigun sequence checks, enabled/disabled Release and shared WARP replay checks
pass. These checks do not prove live Bigun VR rendering or physical feel.

The body uses the existing cached controller/gun affine and dynamic instance
shadow. The native rigid parts are qualified by owned resource, exact model
fingerprint, pooled layout and current native pose. Geometry/model walks are
cached; there are no new cameras, render textures, physics queries, runtime
GPU readbacks or per-frame diagnostics. Existing legacy weapon paths retain
their previous default dispatch.

## Installation and recovery

DLL SHA256:`52b4da83a0a006babe05d937be7a02123b4d6f99ef1fe1b15d181ab81bcd5f7f`.
PDB SHA256:`d2c5d394a69c78d1571a662d1a76f05aac335bec6f4c311146426c71fb80fdc9`.
The isolated launcher pin matches. Both installs retain37 manual assets and
the same settings/calibration.131 protected original/seed files and76 prior
asset/settings files match their baselines. SteamVR selection and KAT were not
changed. All owned native games/helpers are closed at this checkpoint.

Evidence root: ignored `Builds/reload-expansion-20261103`.
Receipt:`mr55-installed.json`; preservation:`MR55-preservation-receipt.json`.
MR54 recovery:`before-mr55-install/manifest.json`.
Sealed builds:`mr55-sealed-enabled` / `mr55-sealed-disabled`.
Immutable source seal:`mr55-source-seal.json`.

Remaining investigation/implementation: AKSU, flamethrower, capacity/attachment
variants including the measured45-round Kalash, and confirmation whether Saiga
or RPK are actually usable by the normal2033 Redux player. Asset presence alone
does not establish that last point. Physical Hellbreath cranking remains separate
from its implemented native carrier reload.

# Hellbreath native foundation and MR54 — November 4, 2026

The Church native shop permits buying Hellbreath in this normal-mode Legacy
campaign. It replaced Shambler in kind0/pool1. The earlier coverage list omitted
this gun. Native gamesave and nextlevel preserved it through Dark Star into
Dungeon, where normal drawing works without bypassing scripted weapon locks.
The private save API investigation used primary source
[MetroDeveloper](https://github.com/tsnest/MetroDeveloper), then verified the actual
Legacy command table and image. No external mod DLL or release patch was installed.
Only cloned private saves changed.

## Measured native procedure

ClassA81990, resource dynamic/hud/weapon/railgun_hand/railgun_hand,32 bones/root0,
capacity15, no chamber. Partial reload14/45 ->15/44 stayed state9 about2.8seconds.
Empty reload0/58 ->15/43 used state49. Neither has a separate charging-handle/bolt
step. Both replace the complete carrier: shell bones1/2, rounds16..30, spring31.
Native electrical charging uses states67/68/69/70 and input wrapper304C50 ->2CB9B0.
A recorded stroke increased charge8.44797134 ->9.25393295 with ammo15/43 unchanged.
Its physical crank interaction remains future work; MR54 adds carrier reloads.

StockA0D4E0 +4F4 has getter1CE444/setter2B2720. Magazine setter2C0A60 and stock
setter preserve total58 and exact electrical-charge bytes in the measured private
transaction. Transfer wrapper304C70 invokes2BAB80. Follower305190 forces minimum1
before2C4060; visibility2C4220 controls the fifteen rounds. All16 visual counts were
sampled and restored while actual ammunition stayed15/43.

## Geometry and holding

Actual native GPU vertex/index bytes equal all nine archive mesh ranges. Carrier
part4647 indices/1173vertices has compact palette[0,1,2,16..31]. Complete carrier
selection is4521 indices/1507triangles, with zero mixed, cross-boundary or outside
minor-weight triangles. Fixed root0 remains byte-identical. It needs no receiver
index replacement. VS79BA9F1ECFAF0CA1/PS6597099FD3B895DB and native tessellation
HS8BF3CC0AC76E07C4/DS5F26ACBF2EE1482C were captured.

The first grasp fit was rejected. The second uses surface registration from the
accepted narrow-tube grasp, then independent fitting against this carrier and
canonical left-hand curl surfaces. Exact C++ articulation differs by2.37micrometres
from the fitted study and has zero triangle intersections at all16 counts.
The four-view preview was inspected. This supports geometry, not physical feel.
Count poses retain native visible ammunition; fresh supply is reserve-limited.
Measured shell mass properties and two drop boxes use existing harmless5-second
SDK drops and shared collision queries. The olive pouch retains BODY calibration.

## Build and installation

MR54 DLL1ee04c7fe6a797ee785ed352544e1811455f294df98118652b9014ebeff5b118.
Steam primary and isolated Legacy match, feature enabled, launcher pin updated.
All78 C++ suites, enabled/disabled Release and headlessWARP replay checks passed.
Both copies have37 manual assets.63 protected originals and72 prior settings/assets
match. MR53 recovery before-mr54-install/manifest.json; source before-mr54-source.
New VR reach/appearance/feel/integration and older-gun regressions await Dustin later.
No private VR simulator acceptance was performed. No runtime/KAT settings changed.
Native flat game37716/supervisor18884 closed through Quit Game.

Private evidence: Builds/reload-expansion-20261103/hellbreath-*.json,
hellbreath-replay-assets, hellbreath-carrier-grip-preview-v2.png;
Builds/manual-reload-prototype-20261027/hellbreath-native-qualified.jsonl.
Do not deploy mr54-first-enabled; mr54-final-enabled is the sealed installed pair.

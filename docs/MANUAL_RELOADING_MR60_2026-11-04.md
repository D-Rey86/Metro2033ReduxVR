# MR60: AKSU reload implementation

MR60 is installed and enabled in ordinary Steam (primary) and isolated Legacy.
It adds an AKSU implementation to the thirteen existing gun reloads. It retains
MR59's Hellbreath charging, the Flame pressure lever and extended Kalash support.
AKSU player acquisition, VR integration, appearance, reach, feel and performance
have **not** been verified. Dustin will review those later; no simulator
acceptance loop was performed.

The native Armory trader's actual `wpn_aksu_0021` object uses Kalash class
`A454A0`, capacity 30, input `2E6230`, transfer `2F54F0`, follower `2E7300`
and visibility `2E72D0`. All inspected relevant virtual methods match the
player's Kalash. Both objects use the same magazine attachment configuration,
follower bone, follower animation configuration and cartridge visibility order.
Both native model files reference `dynamic/hud/weapon/ak/ak` for their shared
skeleton and motions. No additional inventory or animation-state writes were
introduced.

AKSU's distinct 13,494-index body has five compact bones, `[0,1,47,48,51]`.
Its two cartridge passes have the existing 45 cartridge bones. A separate
immutable 2,418-index mask selects only its native spring triangles. Its
charging-handle tip is measured from 24 actual vertices; its datum differs
from the Kalash by one packed-coordinate step in Z. No approximate placement
transform was added. The existing native magazine, free carry, pouch,
automatic snap and accepted Kalash magazine grasp are retained.

The AKSU family is qualified by the cached native model and coherent native
palette. Capture uses its own body range and index mask. Snapshot and cache
identity distinguish it from Kalash, including an extended attachment, so
switching guns cannot reuse the other body's spring geometry. Missing optional
AKSU assets prevent its replay readiness without disabling existing families.

All 84 C++ suites passed, including compact-body fixed-bone preservation,
hidden-cartridge handling and shared follower coverage. Enabled and disabled
Release builds passed with the test harness excluded. Independent posed mesh
checks found zero hand/item triangle intersections for all 31 cartridge counts
in all six outfits. These are native configuration, geometry and automated
checks, **not runtime or visual acceptance**. There are no new cameras, render
targets, physics queries, controller enumerations or per-frame diagnostics.

DLL SHA256: `dd53982e7190e8ce6b457a57a4ce4baf959b3fe5c239f05e8ef3d0c5e09f5ad0`.
PDB SHA256: `76889535b45fee9ed96ebc72695519d7c0988afcd4d949a243b7b3371f28c1fe`.
Both installations have 53 manual-reload assets. The launcher pin matches;
settings, calibration and saves are unchanged. All 131 protected originals,
130 additional seed files and 106 prior installed assets/settings match their
baselines. SteamVR and KAT were not operated.

Evidence, source/output seals and receipts are under ignored
`Builds/reload-expansion-20261103`: `aksu-native-contract-v2.json`,
`aksu-geometry-foundation.json`, `aksu-outfit-surface-proof.json`,
`aksu-integration-audit.json`, and `mr60-installed.json`. Reversible MR59
recovery, including absence records for the new asset, is in
`before-mr60-install/manifest.json`; its exact source is in
`before-mr60-source/manifest.json`.

Work continues on the four-barrel Duplet. Disassembly of native `2F3530`
shows a pair loaded per side/action when capacity is four, reduced to one
when only one reserve shell remains. Simply accepting capacity four in the
two-barrel adapter would be incorrect. Its native quad attachment was decoded
as a separate single-root mesh with 5,232/1,731/501 indices across its three
LODs; attachment motion, paired grasp and transaction handling remain open.

The earlier "Abzats large box" checklist entry is unconfirmed. The Redux
archive exposes only `abzac_magazin_small`; its configuration exposes only
`weapon_magazine_base_abzac`. `att_magazin_3` is explicitly an RPK magazine,
not an Abzats large box. Do not invent or count an unsupported variant.

At this checkpoint the owned native flat fixture, game 45584/supervisor 42144,
remains paused in the cloned Armory profile. Its entity pointers changed after
checkpoint reload; use `remaining-entity-scan-v3.json`, not the older scan.
The production targets were closed during installation. Preserve any later
user session. No action from Dustin is currently required.

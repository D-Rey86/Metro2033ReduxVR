# MR62: quad Duplet and shell-grasp outfit corrections

MR62 is installed and enabled in ordinary Steam (primary) and isolated Legacy.
It retains fourteen gun reload implementations and adds the four-barrel Duplet
variant. Both Release configurations and all 85 C++ suites pass, including
2,287 quad-specific checks. These are implementation, native-contract and
geometry results. **Actual equipped-quad acquisition, its VR integration, and
the newer guns' physical appearance, reach, feel and performance are unverified.**
Dustin will review those later; no simulator acceptance loop was performed.

The fourteen implementations are Kalash, AKSU, Bastard, Kalash 2012, VSV,
Revolver, Duplet, Shambler, Abzats, Bigun, Tikhar, Helsing, Hellbreath and Flame.
The extended Kalash, Flame pressure lever and Hellbreath squeeze charging are
retained. This count does not imply acceptance of every attachment or scripted
state. Unqualified variants retain native reload behavior. The previously
listed Abzats large box has no qualified Redux asset/configuration; do not
invent or count it. RPK/Saiga normal-player availability remains unqualified.

## Native quad contract and controls

Native capacity-four Duplet transactions were measured in an isolated flat
Legacy clone. Sixteen cases cover initial live counts 0 through 3 and reserves
1 through 4, with conserved totals and unchanged firing state/chamber. Native
`2F3530` requests a pair per column; copying the two-barrel single-unit adapter
would be incorrect. The implementation uses the qualified native transfer
`2BAB80` for the required quantity and native finalizer `2F39A0`, preserving the
native right-lower/right-upper/left-lower/left-upper live-round order. Production
code never directly writes ammunition, configuration or animation state.

Open the barrel assembly with the existing measured hinge. Pouch acquisition
carries the needed shells, capped by available reserve, with up to four in one
hand. They remain freely carried. Bringing them near the open breech uses the
existing 6 cm / 60 degree snap and loads the applicable native column. A partial
column may take one shell. Remaining shells stay in the hand; a subsequent
snap arms after moving outside the capture region. Close the barrel assembly
to finish. There is no added bolt action or invented loading path. Dropping
keeps unused ammunition in reserve and releases separate harmless cosmetic
shells with the hand's motion, removed after five seconds. Existing SDK filters
already let cosmetic props pass each other and collide with copied world.

The native configuration explicitly parents `loc_quadbarrel` to `stvol`.
1,935 recorded native transforms preserve the existing physical hinge pivot
within 0.000000463 model units; a 128-record C++ fixture validates attachment
composition. The shared physical hinge is retained, without authored secondary
barrel wiggle. The actual cached native child HUD, world and skin define its
mapping. No guessed attachment transform is used. Exact model SHA, native
ownership, shader/parent joins and both-eye observations gate the new path.
The controlled fixture did **not** acquire an actual quad attachment, so those
draw guards are implemented but not established by an equipped-quad trial.

## Grasp and pouch verification

MR61 was withdrawn immediately after an additional check found 82 shell/shell
surface intersections in the sampled native grasp. No game ran on MR61. Its
output, source and recovery remain preserved. Later native insertion-aligned
frames were unsuitable as a natural free-carry grasp. MR62 retains the native
carrying angles and fits minimum translations against the measured convex
shell surfaces to remove overlap. The largest relative chart correction is
16.035 mm. The mesh is not deformed. Coupled native middle/ring/little finger
curves and the common placement are fitted against all six outfit meshes.

Source-float geometry has zero shell/shell intersections across all six pairs,
and zero hand/shell intersections for all six outfits. All fifteen nonempty
shell subsets are covered while the captured grasp remains fixed. The earlier
82-intersection pose is retained as a positive failure control. The exact
native hand preview was visually reviewed; this is not headset acceptance.

The one-shell path also exposed 94 intersections across thicker outfits in the
prior placement. A common fit now clears all six meshes. Its native finger
curves are byte-identical; only the single-shell placement changes. This also
improves the ordinary two-barrel Duplet. No per-outfit guessed offsets are used.

The quad supply is centered and stands upright inside the existing olive canvas
pouch, whose existing geometry is scaled to the measured bundle. Containment,
floor clearance and exposed tips pass at three scales. The calibrated waist
mount and menu placement controls are unchanged. No new visual surface,
camera, render target, physics query, device enumeration or per-frame logging
was added. Bindings are cached; a cheap native capacity-field token invalidates
the cached accessor result when capacity changes without an attachment-count
change. Physical frame-time consistency remains unmeasured.

## Installation and preservation

DLL SHA256: `d53f5dbffd8c978e81a155c0373333134a92629daaa092295559137aaf7ef69c`.
PDB SHA256: `246c4ce4fa45af77afc13c62766791e497ede57dd4cf311fca04fde7424f38dc`.
Both installations and the isolated launcher pin match. Manual reload remains
enabled, with the same 53 assets per game. All 131 protected original/seed
entries, 162 additional seed entries and 108 installed asset/settings files
match their baselines. SteamVR, KAT and the user's runtime selection were not
operated or changed. No recorder is armed.

The owned native fixture was restored to capacity 2, ammo 2, reserve 21 and its
original eight flags before graceful exit. All owned games, observers and
helpers are closed. Old active-fixture notes are historical. PID 15992 was
subsequently reused by the compiler linker; never act on its old identity.

Receipts and evidence are in ignored `Builds/reload-expansion-20261103`:
`mr62-installed.json`, `mr62-integration-audit.json`, `mr62-source-seal.json`,
`mr62-seal.json`, `duplet-quad-outfit-surface-proof-v11.json`,
`duplet-quad-shell-self-contact-v11.json`, and
`duplet-single-outfit-surface-proof-v3.json`. MR60 installation recovery is
`before-mr62-install/manifest.json`; exact MR60 source is in
`before-mr61-source`. Failed MR61 source is in `before-mr62-source`.
Nothing was committed, pushed or published. NextGen, OpenXR and the unrelated
rendering investigations remain parked.

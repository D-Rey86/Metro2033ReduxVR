# MR59: native Hellbreath charging

Installed and enabled in ordinary Steam (primary) and isolated Legacy. MR59
retains the thirteen reload implementations, Flame pressure lever and extended
Kalash magazine. AKSU, Abzats large box and Duplet quad barrels remain open.
New VR integration, reach, feel, appearance and performance await Dustin's
later review. No private-simulator acceptance loop was performed.

Hellbreath uses a fixed two-prong squeeze control. Native bones 3/4/5/12 do
not rotate during charging. Grab either measured charger bar with left grip,
then squeeze and release the left trigger for each native charging cycle.
A trigger already held during acquisition earns no cycle. Holding the trigger
does not repeatedly credit charge. Grip release exits charging after any
already requested stroke finishes. Acquisition has no wrist-roll requirement;
holding does not require following a path. The native maximum ends charging.

Important correction to the earlier foundation note: BF0 is the firing
capacitor, which automatically refills. An increase there alone cannot prove
manual charging. C04 is the stored charge limit replenished by state 69;
the native maximum is 10. Controlled cloned-player measurements showed entry
32 leaving C04 at 0.5, one action 29 increasing it to 1.302, and action 31
preserving the result. Eleven further native cycles reached 10 and exited
automatically. Ammo stayed unchanged. The production implementation sends
native 32/29/31 through the already qualified 304C50 wrapper and existing
adapter hook. It never writes charge, inventory or animation states directly.
The native setter was used only to establish a low-charge measurement fixture.

The native charging animation clips its fingers through the fixed prongs.
The VR hand instead holds the native ready-to-charge finger pose, fitted to
the actual two bars across all six outfit meshes. Exact C++ hand articulation
and triangle checks found zero surface intersections for all six. The four-view
preview was inspected. Existing HFP2 assets and articulation are retained;
an experimental HFP3 extension was withdrawn and its common source files
restored byte-for-byte. Two new immutable hand profiles load once. Missing
profiles disable this new grasp without disabling earlier reloads.

The nine actual gun draw ranges were joined byte-for-byte to their source
geometry. Body/carrier instances use the native parent, while seven rigid
components use parent multiplied by CPU root. These distinct bindings are
preserved while the native root animation is held steady for VR. Gauge,
cartridges and hidden-zero bones retain their native behavior. A replay of
885 actual GPU palettes and 933 rigid components passed 864,336 value checks
with maximum error 1.1920929e-7 against an independent affine reference.

Frequently called paths reuse cached profiles, existing contact data, the
existing gun identity, existing palette storage and equipment rendering.
There are no new cameras, render targets, visible surfaces, physics queries,
device searches or per-frame diagnostics. Other pneumatic weapons retain
their existing trigger exclusion and hand routes. All 83 C++ suites and
enabled/disabled Release builds passed. These checks do not establish VR
runtime or performance acceptance.

DLL SHA256: 27f9102f0c03e99a9eb9fd39d9fbe64572da9d77cc8a3b1a1f153348531f23bc.
Both copies have 52 manual-reload assets; settings/calibration are unchanged.
The launcher pin matches. Reversible MR58 backup, including absence records
for the four new installed files, is in ignored
`Builds/reload-expansion-20261103/before-mr59-install/manifest.json`.
The installed output is `mr59-release-enabled`, source seal
`mr59-source-seal.json`, receipt `mr59-installed.json`. All 131 protected
originals/historical seeds, 98 additional seed files, and 102 prior asset and
settings files match their recorded baselines. Owned native games/helpers are
closed. SteamVR, KAT and runtime selection were not changed.

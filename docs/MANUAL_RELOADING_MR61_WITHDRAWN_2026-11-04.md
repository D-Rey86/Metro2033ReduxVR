# MR61 withdrawn: native four-shell grasp overlap

MR60 is restored in Steam (primary) and isolated Legacy. Its fourteen gun
implementations remain enabled; no settings, calibration or assets changed.
DLL: `dd53982e7190e8ce6b457a57a4ce4baf959b3fe5c239f05e8ef3d0c5e09f5ad0`.
MR61 was briefly installed at 11:32 and withdrawn at 11:36 after an additional
offline check found 82 shell/shell surface intersections. Its native four-shell
sample cleared all six hand meshes but intersected itself. This was a missed
verification dimension. No game was launched on MR61.

The underlying quad transaction and attachment implementation remains WIP in
source. It passed 85 C++ suites (2,164 quad-specific checks), both Release builds,
16 controlled native ammunition cases, and a 128-record native attachment
composition fixture from 1,935 native samples. Those results do not establish
the grasp's visual validity or actual equipped-quad VR integration.

The native configuration explicitly parents `loc_quadbarrel` to `stvol`.
The native motion preserves the existing physical hinge pivot within
0.000000463 model units. Authored secondary barrel wiggle differs from the
single physical hinge; the implementation retains the existing physical hinge.
The exact quad asset, native cached child HUD/world/skin, shaders, owned parent
join and both-eye observations gate the new path. Unqualified draws retain
native reload behavior. No actual quad attachment was acquired in the fixture.

The native-only controlled-capacity fixture is restored to capacity 2, ammo 2,
reserve 21 and its original eight flags, then gracefully closed. Game 9444 and
its IPC are closed. All observers are removed. Do not act on PID 15992: it was
subsequently reused by the linker. SteamVR and KAT were not operated.

Evidence is under ignored `Builds/reload-expansion-20261103`: `mr61-withdrawn.json`,
`duplet-quad-shell-self-contact-v3.json`, `quad-native-shell-pose-scan.json`,
`duplet-quad-native-transfer-proof-v5.json`, `duplet-quad-native-attachment-proof.json`,
and `duplet-quad-native-restored.json`. MR60 source is preserved in
`before-mr61-source`; failed MR61 source/seals/output and its reversible install
backup are preserved. Native pose scanning already found zero-self-intersection
four-shell frames, including time 1793810658276. Continue fitting and verifying
one of those native arrangements before any replacement install. Dustin's
later physical review remains deferred; no new simulator acceptance loop.

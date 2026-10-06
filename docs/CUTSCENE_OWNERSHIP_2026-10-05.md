# Shared native arm assembly and forced-look candidate

Status: user accepted this build's hands/arms. The subsequent camera follow-up
is installed and privately checked; real-headset acceptance remains pending.
See [shared camera pitch follow-up](CUTSCENE_CAMERA_PITCH_2026-10-05.md).
The implementation and acceptance notes below describe this earlier build.
Verified rollback DLL: `AC0992C99CAD40FB5A7BEB30BF1AFF4532FE3A197A8FA1807680AFCCEDFDA445`.
Package: `Builds/cutscene-ownership-20261005/`, including fresh saves/settings,
all original DirectX11 source files, external observations and native disassembly.

## Native contract, replacing the earlier field interpretation

The September/October `(1,1)` player performance interpretation was incorrect.
Native `+1FCAA0` publishes a 24-byte inventory restriction entry to the vector
at player `+15C8`; `+15D0` is capacity, `+15D2` is size, and `+15DC` is its lock.
The top entry owns the current restriction. Its owner has native vtable
`+B5C020`. The native loader `+49D840`, writer `+4B1DD8`, constructor `+4662B0`
and activation `+408B3C` establish the owner's configuration:

| Owner offset | Native configuration |
| --- | --- |
| +68..+7D | 22 inventory slot flags, named by the native table at +CD9250 |
| +80 | instant |
| +81 | allow_inventory_ui (entry +8) |
| +82 | torchlight (entry +C) |

Slots 0/1/2/16 are knife/secondary/primary_slot_1/primary_slot_2. The earlier
interpretation of entry +C as a general weapon permission was also incorrect.
Do not infer cinematic ownership from allocation capacity, size, torchlight,
or the raw player +1850 byte.

Player `+F78` is a reference-counted look-target handle, with entity interface
in its payload. `+F90` selects a bone or FFFF/root target. Native `+28CCE0` and
`+289670` set the look state. `+2899F0` bypasses its timed/nonforced checks only
when `+F92 & 2` is set. A flags=1 target with delay=0 can remain present without
forcing look. It is not an animation-owner object or a vtable.

The existing mouse-handler gate also depends on device flags. It is not a
general cinematic predicate. Its legacy use is preserved for verified working
camera paths; the new positive forced-look signal does not depend on it.

## Evidence and policy

Read-only 20 Hz observations used the unchanged verified DLL. Riga and Front
Line openings, Black Station's opening and the complete Church ride/walk use
an active layer with inventory UI disabled and all four weapon slots disabled.
Riga and Church switch to nested layers with inventory UI enabled when ordinary
play returns. Front Line and Black Station remove the restriction. Ordinary D6
play has no active restriction despite retaining camera effects and the exact
late visible-arm family. Images and event ticks accompany the observations.

`NativeScriptedHandAssemblyActive()` preserves the complete native arm assembly
when the validated current inventory node denies UI and those weapon slots.
This is the routing policy inferred from the measured positive and negative
cases, not a claim that the inventory vector directly names a cinematic.
The native instance and bone palette remain untouched. Camera ownership is
independent: a valid target with the native forced-look bit can own the view.

The exact 17,784-index late-game family now follows the complete native route
during this positive hand state. Without it, the accepted controller hand/sleeve
split remains intact. Existing geometry fingerprints, prologue routing, native
effectors, legacy bone-pose hints, equipment, watch and laser calculations are
unchanged. This avoids a per-chapter name list and guessed transforms.

Reads are bounded and cached once per render frame, with executable signatures,
owner type validation, exception guards, and vector/lock revalidation. A
three-frame hand release matches the established handoff; a different player
or non-gameplay state clears it. There are no searches, allocations, logs,
extra cameras, surfaces or physics queries on the added frame path. No vendor
or headset-specific GPU code was added. Actual frame-time impact is not measured.

## Build and verification

Use the exact equipment release properties in
`HANDOFF_BODY_EQUIPMENT_2026-09-30.md`, including `MetroVisualEquipment=true`
and `MetroGasMaskVisual=true`, with harness and trace/capture properties false.
The first default Release attempt omitted these properties; its audit failed
and the verified DLL was restored immediately, before visual testing. That
build is not the candidate. A full DirectX11 rebuild with the correct settings
passes the equipment release binary audit.

Final candidate DLL: `94CD2C2B142E90A74A53360C3BD080773A160121761B457EA9476A4D61960BA0`.
The policy test covers ten captured control/transition cases and five native
look cases. Town ownership and native-camera release-marker guards pass.
The older aggregate native-only guard cannot complete because this public
checkout lacks `Tools/observe_native_look_state.py`; do not report it as passed.
No candidate headset or private-runtime visual acceptance has occurred.

Next: user headset check of Riga (hands, forced turns and return to gameplay),
Church (complete arms through ride/walk, then independent controller hands),
Front Line/Black Station, and one working reference. Stop and restore AC0992
if a candidate regression is reported; do not adjust nearby transforms.
Unlisted scenes benefit only when they use the same measured native contract;
universal scene coverage is not proven.

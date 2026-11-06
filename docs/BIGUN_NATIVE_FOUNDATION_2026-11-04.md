# Bigun native reload foundation — November4

MR54 remains installed with eleven reload implementations. Bigun is now
integrated in source and its enabled/disabled Release builds and79 C++ suites
pass. Shared WARP rendering checks pass. It is not yet installed or VR accepted.
No SteamVR or KAT session was operated during this continuation.

Evidence root `Builds/reload-expansion-20261103` (N7); native captures in
`Builds/manual-reload-prototype-20261027` (R). All are ignored evidence.
MR54's35 affected source files were backed up under N7/before-mr55-source.

## Native identity and accounting

The Church shop's third replacement choice is explicitly **Bigun**, not the
Shambler described in the earlier provisional roster. Its owned icon and native
resource were confirmed. A native chapter transfer retained it into Dungeon.
It is not established as Ranger-only. The temporary private Ranger switch is
now OFF0; Dustin's Steam difficulty/profile was not changed.

Bigun and Shambler share vtableA72FE0 and the same shotgun methods. They must
be separated by the owned configuration, exact resource and rig:

| | Bigun | Shambler |
|---|---|---|
| Resource | dynamic/hud/weapon/bigun/bigun | dynamic/hud/weapon/uboynicheg/uboynicheg |
| Rig/root |25/21|24/23|
| Geometry |41 rigid parts|skinned palettes|

Capacity6, no chamber; pool1/kind0 in this loadout. Native transfer2ECC40,
unload2C0080, input2BFB80, visibility2ED720, follower2ED710(no-op), magazine
setter1CE3AC(no-op). StockA0D4E0+4F4, ordinary stock setter2B2720.
The qualified native transaction6/42→0/48→1/47→6/42 conserved48 and restored
the exact stock, state and mask63. Native configuration maps mask bits0..5
to loaded bones3..8. The existing MR54 Shambler guard rejects this25-bone rig.

Native partial5/50→6/49 used state9 for1.750s; a second partial agreed.
Empty0/48→6/42 used state49 for5.505s, crediting six separate rounds.
First credit+769ms; next+2451ms, then+2922,+3398,+4229,+4696ms.
See bigun-native-state-proof.json / bigun-native-full-sequences.json.

## Mechanism measurements

First-empty loading slides the front barrel/loop forward106.238981mm.
Regular loading uses a stable loop stop of−35.000deg and22.03271mm forward
travel. The transient native animation overshoots that roll before settling.
Loaded/spent shell bones3..14 parent to barrel22; barrel22 parents to loop17.

The visible **external hammer is boyok1**. Kurok2 is the trigger and must not
be made into a cocking handle. Vzvod24 is a small linked slider, not a stand-in
for the hammer. The labelled geometry and full native sequence were inspected.

The empty reload closes after its first shell, then cocks the hammer before
opening to load the remaining rounds. The qualified hammer pull rotates
43.780deg, followed by a364ms return/indexing interval. The hammer returns
earlier than the linked60-degree cylinder indexing completes. Coupled measured
bones are0,1,19,20,22,23,24; the fixed root, stock and trigger stay native.
Native curve keys are in bigun-native-hammer-curve.json. The new mechanism
core retains this indexing, prevents a short pull from completing cocking,
and leaves top-ups free of an extra hammer requirement. Runtime integration
and physical feel are not accepted by a headset test.

Further trace identified the native counter BF3, advanced by native2ED5F0.
Six controlled idle calls each advanced it modulo6, conserved6/39 and state0,
then restored both the counter and the original poses within5.76e-8 model units.
The native cylinder moves-60deg, settling around521ms in the sampled first
cycle. `bigun-idle-index-proof.json` and six measured stop matrices preserve
this result. The implementation calls this native function exactly once for
a completed full hammer gesture, and waits for its acknowledged counter and
actual settled cylinder pose before allowing fire. It does not add another
cylinder rotation on top. A revision guard protects this command from concurrent
input updates. Manual hammer rest/closing targets are absolute native
receiver-relative poses, preventing the fired rest offset from being added twice.

Native visibility2ED720 was also measured while idle: it restored loaded bones
hidden by the preceding native animation without changing6/39, mask or state.
The implementation uses it on initial visual readiness and after a shell transfer.

## Geometry and rendering foundation

All41 native LOD0 VB/IB ranges match the extracted archive byte-for-byte.
They occupy one pooled contiguous allocation in archive part order. Exact
prefix sums include each part's native shadow-index tail; this identifies
loading bone15 even when its matrix coincides with other shell matrices.
Do not identify these shells by index count alone.

ModelSHA256:017a75ff94e3b667cf736fa060ed9c1e9e21921d91ad11ae4f216cba857f7f0a.
Root7929/2678. Incoming group22 body522/142 is at vertex byte+382688 and
index byte+89874; its end cap6/4 is at+387232/+91152. See
bigun-native-packed-layout-proof.json. Native rigid parents independently
join CPU skin matrices within~14µm in coherent draw groups.

Incoming body: VS65C62A5148831C58 / PS6597099FD3B895DB, no active tessellation.
End cap: VS9420C1D720E7C3B8 / PSC60F5D5B4F618297, no tessellation.
Root has PSDF84A52C6EE146B6. Other receiver materials have their own shaders;
do not blanket-filter them to the shell PS. bigun-qualified-shader-bindings.json
contains33 qualified part observations, including both incoming parts.

Twenty exact material comparisons show that matching loaded/spent shells
share the incoming shell's VS/PS, material textures and samplers. Thus a
loading-shell acquisition can copy its **own** known packed geometry using
an already-drawn shell pipeline, without requiring a previous native reload.
Instance payload rows also match between incoming and a loaded source in the
same measured interval; incoming body/cap rows agree. The payload's fourth
value changes with time, so preserve the live native source rather than bake
a constant. See bigun-material-reuse-proof.json and
bigun-instance-material-native.json. Do not add runtime GPU readbacks.

## Natural held shell

The incoming body has a different bind orientation from the Shambler shell.
The colored end disk is on the **rear** of installed Bigun rounds; the shell
body and barrels extend forward. An early fit registered that rear end and
is superseded. Use **v3**, whose forward axis is measured opposite the rear
disk. It registers the accepted shell grasp as an optimizer seed, then fits
the actual Bigun triangles and canonical hand curves independently.

v3 exact C++ posed-hand comparison:2.296µm maximum study difference and zero
hand/shell triangle intersections. Four views were visually inspected. This
does not establish VR reach or headset feel. Source files are
bigun-shell-grip-fit-v3.json/.npz; verification and preview have the same suffix.
`ManualReloadBigun.h` now contains this v3 grip, measured layout, mass data,
opening model and native hammer keys. `Tools/test_manual_reload_bigun.cpp`
passes with /W4 /WX, including pooled-range aliases/invalidations, short/full
cocking, opening/closing, empty-versus-top-up and finite interpolation checks.

## Active owned fixture

Native flat game41416/supervisor10760 is PAUSED in Dungeon; no local mod DLL.
Private profile N7/profile-native-roster-ranger; actual RangerOFF0.
IPC R/control-native-roster-ranger-20261104; N7/control-native-roster-ranger.py.
Three subsequent real-shot/top-up material measurements used private rounds;
the last loaded count is6. Read reserve before assuming the earlier6/42 still
applies. Original profiles and installed MR54 were not changed.
Range/grasp/material/instance hooks are stopped. Layout is read-only;
transfers remains an observer. No simulator acceptance work is requested.
Continue the implementation autonomously; there is no user-only blocker.

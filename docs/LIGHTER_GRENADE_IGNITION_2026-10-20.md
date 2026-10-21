# Lighter contact ignition — C124, 2026-10-21

Dustin reported that C123 did not ignite the grenade, then clarified that any
part of the flame touching any part of the wick should work. C123 tested only
the distal wick centre against the lighter flame base (3cm / 150ms). Private
runtime reproduced arming at that endpoint, but this did not cover the requested
interaction. Restored accepted C122 before investigation and retained paired
binaries/settings/saves under Builds/lighter-grenade-ignition-20261020.

## Corrected interaction

A right-hand held grenade can ignite when its complete wick overlaps the native
left-hand lighter flame. The first completed overlap arms it immediately; no
150ms dwell or forged trigger edge. Regular, sticky and incendiary wicks use the
same path. Existing trigger ignition, native held fuse visuals/haptics, release,
head-directed native throw, stock transaction and acknowledgement are unchanged.
Body-stored items cannot ignite. The existing lighter remains left-handed.

The wick envelope is the exact AABB of each separate 128-vertex connected native
wick component. Packed bounds: regular [-13,-24,314]..[18,14,651], sticky
[164,-24,318]..[196,14,655], incendiary [-13,-24,319]..[18,14,656], times 3/8192.
This excludes the grenade body and cap. The flame region is its complete native
billboard quad, including its transparent margins, with 5mm physical contact
slack. It is a practical contact envelope, not per-pixel flame/rope physics.

## Proven render contract and cost

Captured the shipping nine-element particle input declaration: uint vertex ID;
float4 inst0/1 at 0/16; UNORM16x4 inst2 at 32; UNORM16x2 inst3 at 40; UINT16x2
inst4 at 44; UNORM16x4 inst5 at 48; UNORM8x4 inst6/7 at 56/60. Stride64.
Native VS E1FDE311D1E35018 and PS252FCE3C8790BFBC also render other effects.
Only the measured lighter cb_particles profile qualifies: atlas .125,1/3,8,18;
flags 1,.5,1,0; velocity scale zero. Other profiles cannot publish ignition.

LighterFlameGeometry mirrors the native interpolated sizes, rotation and
camera-constrained billboard basis. Its corners receive the accepted GS max-V
base pivot and scale. NativeLighterFlameContact observes one native112-byte CB10
CPU upload and reuses the existing dynamic VB shadow, CB4 snapshot, CB0 eye-zero
snapshot and inverse projection. Recover eye-zero WV from inverseProjection *
CB0.WVP: sLastObjectWV can be overwritten while preparing eye one. No new GPU
readback, camera, texture, collider, physics query, device enumeration or per-frame
allocation/logging. Fixed cache is released with context resources. Map/Unmap
hooks add pointer checks; active contact uses two triangle/AABB SAT tests.

Publication and input retain exact player/epoch/recenter/device/view-generation
checks, one-frame/75ms freshness, current anatomical hand reference, grip and
ownership, gameplay/menu/calibration guards. Chart conversion includes the eye
translation, reflection and world scale once. Unlit/stale/mismatched sources
cannot ignite through old geometry.

## Verification

- All56 C++ suites passed; ignition suite444 checks includes every wick slice,
  rotated/scaled item charts, missed contacts, identity/ownership and trigger path.
- Optional Tools/test_native_lighter_flame_gpu.cpp ran the original assembled
  native VS through hardware and WARP stream output:2304 coordinates, max error0
  against the CPU reconstruction. Native bytecode stays private.
- Release binary36-name diagnostic audit and build source seal passed.
- Private SteamVR, actual Metro Lost Tunnels, C124: far held grenade stayed
  unarmed; middle-wick/flame contact armed with right trigger never pressed.
  At this contact the old endpoint pair was9.15cm apart, outside C123's radius.
  Native fuse sparks were visible. Pause cancelled without stock loss.
- Existing trigger ignition while far from the lighter armed and released through
  the native adapter; launch receipt succeeded and stock decreased exactly one.

Private runtime results/fixtures/captures are in the task folder, c124-results.json.
These prove the exercised regular-grenade gameplay path, not hardware headset
feel. Sticky/incendiary received measured-geometry/automated coverage, not live
chapter tests. Dustin's headset acceptance is still pending.

Candidate: c124-full-wick-flame-03. DLL
4BC0DDFD5B3C787C17751E381794D223223610C9AE7803857BFA7B35927A66C0;
PDB9CAC3030E1851921857A1E008A4639B7E8B5FB4CA8725D0375994A0B2C00578E.
Install/restore receipts are in the same task folder. Preserve any new active
user test session. Do not restore older settings or saves after user testing.

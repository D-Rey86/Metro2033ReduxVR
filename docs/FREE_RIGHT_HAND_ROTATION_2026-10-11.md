> 2026-10-12 update: Dustin reported the c42 hand no longer aligns with his real controller. Its private qualification did not establish physical alignment. See CONTROLLER_GRIP_ATTACHMENTS_2026-10-12.md for the active investigation.

# Holstered right-hand rotation correction

Status: `c42-free-right-hand-mount-01` installed after private Metro qualification.
Dustin's normal-headset confirmation is pending. The accepted c41 grenade fuse
implementation is retained without source changes.

Branch: `codex/head-aimed-body-throwables`.
Baseline commit: `cddc239`; baseline DLL:
`5E5FE1C67BA4033C78A515233C3B4249B7540E543B43F1A4B3B932F8CC8C3AAC`.
Candidate DLL:
`942B2F9953CDEBF7FBF0E80F7EF2F77205CD87E6239E14E882B93CF638912EDD`.
Candidate PDB:
`EB31B9D7EBBFFA17A10FCA4A96D6CD24A31B30446E3DC51DDDC159FEA6CF5696`.
Steam x64 executable:
`183EF65212E351C55A2832C3F3C8B04616B153697913D33B1E27683163F14E15`.

## Cause established before implementation

The independent right-hand branch in `HackerContext::SubstituteWeaponInstanceBuffer`
solves its skinned palm position at `controller + savedOffset`, then rotates the
rigid hand parent. The saved offset remains fixed in head coordinates. Therefore
the hand-to-controller mount changes when the controller turns. The left-hand
placement already rotates its controller-local offset.

A bounded read-only observer used the exact installed PDB, published equipment
snapshot, final submitted hand frame, contact point, curls, scale and holster
state. The private Null HMD / MetroSim controllers replayed zero grip/trigger,
fixed tracking positions and yaw/pitch/roll of +/-0.6 radians. Native weapon
holstering was confirmed; scale step was zero (1.0x). The right-hand rotation
anchor was identity and the loaded offset was (.09,-.191999,.002) in game space.

528 baseline samples fit the fixed-offset equation within 2.43e-7 metres. Raw
published palm drift reached .118630 metres. The existing contact/physical-frame
publication also carries the first-eye chart term (-.0315,0,0), shared with the
left hand. Removing that *recorded* term for the comparison, without changing
its producer or any consumer, showed .125328 metres of right-hand rigid-mount
drift. Left-hand drift was 1.74e-7 metres. This distinguishes the wrong offset
chart from finger motion, camera correction and the weapon scale.

## Correction

For independent right-hand placement, excluding the charger, transform the saved
offset by the already-computed physical rotation delta before view pre-cancellation.
`FreeHandPlacement::RotateOffset` carries the mounting offset with the controller.
Identity delta preserves the exact existing neutral calibration. The local hand
rotation calibration and measured palm/palette references retain their contracts.

The charger keeps its separately verified placement. Weapon, left-hand, watch,
finger articulation, contact geometry, syringe grip, held throwable grip and fuse
sources are unchanged. Existing consumers receive the same corrected submitted
parent; no independent visual/contact transform is introduced.

The frequent path adds nine multiplies and six additions using existing data.
There are no new pose/device queries, scans, GPU reads, allocations, logging,
physics queries, cameras, render targets or render submissions. No hardware FPS
or cross-vendor performance improvement is claimed.

## Qualification and limits

- x64 Release build succeeded. All 52 compiled source hashes match. Compared
  with c41, only `HackerContext.cpp` and the new `FreeHandPlacement.h` differ.
- 544 qualified candidate rotation samples show right-hand mount drift at most
  2.00e-7 metres after the same first-eye chart normalization. Basis difference
  is below 7.85e-8. Both hands' neutral transforms match baseline exactly;
  left-hand results are unchanged. Both-eye captures include neutral, pitch and
  roll, and were inspected for visible hand placement.
- Private right-hand knife and syringe pickup succeeded. Their held meshes follow
  translation, roll and yaw, and pause cancellation works. No stock was consumed.
- Regular grenade pickup, trigger arming, a long armed hold, roll/yaw/translation,
  both-eye captures and cancellation passed: all 335 prepared samples were
  visible and unblocked. Existing fuse particles follow the corrected hand.
- Empty-hand curls recorded 0, .5 and 1. Shoulder drawing and reholstering passed.
  Knife/grenade/incendiary counts remained (3,2,4), sticky remained zero, syringes
  remained five across the private checks.
- Eight targeted tests passed: offset/camera/scale algebra (3843), charger
  rotation (8784), holster ownership, shared hand/contact contracts, throwable
  pickup (89), healing ownership/input (633), finger articulation (324), and
  native GPU routes (264, WARP).
- Live qualification used the current Dead City normal-hand profile at 1.0x.
  The new algebra test exercises seven scales but does not qualify the entire
  existing native-instance reconstruction at non-default scales. Late clothing,
  charger gameplay, other grenade types and physical headset/controller hardware
  were not rerun here. The helper is profile-independent; those exclusions are
  validation limits, not claims of hardware or level coverage.

## Recovery and evidence

All fresh evidence is under
`H:/MetroVR-private-work/body-throwables-20261009/native-fuse-20261011/hand-pivot01`.
`baseline-receipt.json` preserves 44 original protected files, including the c41
DLL/PDB, saves, normal runtime settings, layout/calibration and eight hand rigs.
`restored-baseline44.json` verifies full restoration after native Quit Game and
owned private runtime shutdown. `installed-protected44.json` verifies that only
the qualified c42 DLL/PDB differ afterward.

Key receipts: `baseline-analysis.json`, `rotation-qualification.json`,
`regression-qualification.json`, `source-verification.json`, the six read-only
JSONL recordings, private input clients and stereo BMP captures. Build artifacts
are under `H:/MetroVR-private-work/body-throwables-20261009/candidates/c42-free-right-hand-mount-01`.
No normal headset session was opened; no game/runtime process remains running.
Preserve Dustin's next active test session until he requests a restart or close.

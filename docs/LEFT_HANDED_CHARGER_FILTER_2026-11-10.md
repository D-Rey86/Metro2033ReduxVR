# Left-handed charger, filter, and support-hand correction

Legacy remains on `codex/legacy-misc-fixes`. Correction 05 is installed in
ordinary Steam and isolated Legacy. The owned test game and private SteamVR
processes are closed. Steam settings, including left-handed and seated mode,
were preserved; isolated settings were restored.

## Diagnosis and changes

The preceding equipment verification missed a real transition error. With a
stationary controller, starting the native charger rotated the submitted
support hand by **106.8536 degrees**. The hand stopped using its anatomical
controller mount and returned to the old startup calibration. The rigidly
attached charger inherited that rotation. Opening the journal took the same
fallback and produced the same rotation.

Left-handed support hands now retain the anatomical mount during both actions.
The right-handed gates remain unchanged. The opening outfit also uses its
measured palm row 54 during ordinary tracked play, while retaining its scripted
performance exception. Its native geometry audit covered 1,223 vertices; the
existing anatomical grip point lies 3.16 cm from the measured palm-box centre.
The existing wrist-child relationship keeps the watch attached to that hand.
No approximate controller rotation or enlarged pickup box was introduced.

The filter was deliberately ungrabbable while the mask was off. Dustin later
clarified that he had not tried grabbing it with the mask worn. The visible
spare can now be carried with either available hand before putting the mask on.
Insertion and native replacement still require a worn mask. Unknown player or
mask state, tracking loss, release, recentering and ownership cancellation
continue to reject or cancel the interaction.

## Verification and limits

Evidence and baseline backups: `Builds/left-equipment-correction-20261110`.
Private harnesses, candidate pairs and eye captures:
`Builds/left-handed-equipment-recheck-20261109`.

- Opening, regular, Armory and late outfit fixtures completed physical-right
  filter pickups with the mask on/off and gun drawn/holstered during the
  correction series. Bare-face twisting did not invoke replacement. Explicit
  final holstered-state checks cover the late fixture as well.
- Regular, Armory and late fixtures completed native charger draw, pump and
  stow. Recorded native bone animation moved during pumping. All nine tested
  outfit/controller-pose combinations retained their support-hand rotation
  across the native charger transition (maximum measured change 0.000002
  degrees). The opening fixture permitted pickup but did **not** establish a
  native pumping cycle; do not describe it as one.
- The exact final DLL repeated charger pumping/stowing and mask-on/off filter
  interactions in Frontline. One initial filter press landed entirely in a
  stalled loading frame; it is not a passing test. The recorded repeat advanced
  from frame 28368 to 28424 and picked up the filter with mask off and gun drawn.
- The final DLL opened the journal across all four outfit families without
  the support-hand rotation jump. Eye captures show the journal, hand and
  lighter; 338 measured journal stereo pairs had identical instance data.
  Frontline needed a second native journal press after loading, and the
  confirmed capture is recorded separately.
- Broader body checks exercised mask, lighter and melee-knife pickups in all
  four families; syringes and three grenade types in the stocked regular,
  Armory and late fixtures; and throwing-knife pickup with the forearm raised
  clear of chest equipment. The opening save had zero syringe/throwable stock,
  so those missing items were not counted as successful interactions.
- The external SteamVR simulator driver, without synthetic pose hooks,
  completed filter replacement with gun drawn and holstered, charger pumping
  and stowing, and throwing-knife pickup. Its short command expiry required
  continuous pose refresh; expired-input attempts were excluded.
- Final right-handed standing regression: Duplet ammunition decreased from
  two to one, left-hand filter pickup succeeded, charger pumping/stowing
  succeeded, and 90 equipment stereo pairs matched instance and per-eye
  vertex/pixel camera data. Right-handed journal text remained readable.
- The public-source suite passed during the correction. Subsequent targeted
  tests passed 116 filter-state checks, 87 shared-input checks and 6,426
  anatomical hand-mount cases. Release x64, the diff check and release audit
  passed; all 48 embedded reload resources matched their manifest.

One instrumented trial exited with `0xc0000005` while its equipment observer
was being unloaded/reloaded. No fault dump established the exact cause. The
same final binary repeated the visual/native checks with its hooks kept loaded
and exited normally; the separate right-handed session also exited normally.
Do not characterize the initial instrumentation failure as a proven product
crash or claim its cause was conclusively diagnosed.

HandModel poses provide anatomical alignment. Grasp-only and raw-pose drivers
retain the existing calibration path and were checked for functional pickup
and transition continuity, not universal anatomical alignment. Physical
headsets and additional GPU/runtime combinations were not visually verified.
The patch adds no cameras, render targets, device enumeration, per-frame
logging or allocations; temporary recorders are external to the release DLL.

## Installation and rollback

| File | SHA-256 |
| --- | --- |
| `d3d11.dll` | `6ef682352c2cf96d8cc6e27663d5c26b60aeaf1703b2ede1a5050980312de63f` |
| `d3d11.pdb` | `b745bcf692c48166c3e4429b65f433decc7d08f71142f306a6c6c2da2d5ada1a` |
| Legacy `metro.exe` | `183ef65212e351c55a2832c3f3c8b04616b153697913d33b1e27683163f14e15` |

`installation-receipt.json` records both installed pairs, launcher and settings
seals. `baseline` retains the preceding DLL/PDB pair, launcher pin and settings.
With Metro closed, restore that pair to both installations and restore
`baseline/legacy-launcher.json` to
`D:/Metro2033VR-Experiments/legacy-launcher.json` to roll back. Preserve the
player's current settings. The preceding DLL seal is
`0ff4c87e0c774c00665f8f9cb06bb0ec68abf87c3312108f59904d63f878e6aa`.

Graphics-preset support remains deferred. Next-Gen is untouched.

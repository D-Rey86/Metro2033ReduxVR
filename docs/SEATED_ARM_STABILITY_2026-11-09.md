# Seated arm stability

The reported symptom was jumping elbows and sleeves with correctly tracked
hands. The neutral elbow direction nearly aligns with the shoulder-to-wrist
line in some downward reaches. The projected direction can reverse across a
small movement, sending the elbow to the opposite side of the same tracked wrist.

Seated Mode now carries the last accepted bend in the inferred torso frame
through that alignment. A fresh ambiguous pose starts with the elbow outward.
As the normal bend becomes well defined again, the existing sleeve rotation
limit bounds the return to it. Recenter, tracking loss and outfit changes use
the existing arm history reset. Shoulder fit and wrist targets use the same
inputs. The standing arm solve uses the original bend path.

## Verification

The exact shipping solver and native arm rig were exercised offline in both arm
charts. A 2 mm wrist sweep across the alignment moved the elbow 487.6 mm on the
left and 491.1 mm on the right in the baseline. The seated solve reduced both
to 1.36 mm and preserved the wrist target within 0.001 mm. The standing solve
produced the baseline output for that sweep. Regression tests cover a sustained
near-aligned pose, a torso turn and a bounded return to the preferred bend.
Physical headset appearance remains unverified.

Private evidence is under `Builds/seated-arm-stability-20261109`. See
`baseline.csv`, `seated-result.csv` and `standing-regression.csv`.

## Installation and rollback

Both Release x64 configurations, the public source suite and release binary
audits passed. Candidate 01 was installed in Steam Legacy and isolated Legacy.
See the [collision-off depth handoff](COLLISION_OFF_WORLD_DEPTH_2026-11-09.md)
for the current installation.
Existing menu settings were preserved. Seated Mode is off in Steam and applies
on the next launch after enabling it in the Controls menu.

| File | SHA-256 |
| --- | --- |
| `d3d11.dll` | `e5621e28247ef72bddee894a0e10237e148ec235afc82673af1b7034f67b2518` |
| `d3d11.pdb` | `241707355e3d8f7f06bcb99c4d3233d5dbbd7b368a17efa176815a4d8c6b5cab` |

`installation-receipt.json` records the installed paths, executable, launcher
and settings seals. `baseline` holds the prior verified weapon visibility DLL,
PDB and launcher pin. Restore that pair and pin with Metro closed if needed.

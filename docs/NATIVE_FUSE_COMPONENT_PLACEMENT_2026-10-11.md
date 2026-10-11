# Native held-fuse component and placement investigation

Status: private runtime preview only; installed c40-03 baseline preserved.
The user supplied an annotated screenshot asking to remove a flat bright effect
and place a separate smaller effect at the wick tip. The component to retain is
awaiting visual clarification against the isolated comparison. No production
renderer, input, inventory, shared particle definition, or game asset was changed.

## Target and preserved baseline

- Branch: `codex/head-aimed-body-throwables`; baseline commit `b4a7907`.
- Steam x64 `metro.exe` SHA256:
  `183EF65212E351C55A2832C3F3C8B04616B153697913D33B1E27683163F14E15`.
- Installed c40-03 DLL SHA256:
  `3894A908D202D9E6C3DC8E620CF66A76A39598C60E489FE9654B7843C459884E`.
- Prior adapter contracts: [native held fuse](NATIVE_HELD_FUSE_2026-10-10.md).
- Fresh private evidence root:
  `H:/MetroVR-private-work/body-throwables-20261009/native-fuse-20261011`.
- `baseline-receipt.json` preserves the current 44 protected files, including
  saves, calibration, normal runtime configuration, DLL and PDB. It supersedes
  older snapshots for this investigation. `restored-baseline44.json` verifies
  their restoration after the private session.

## Established component identities (LIVE, private simulated runtime)

Owned native group `weapons\fitil_smoke` has one PE child:
`weapons\group_items\fitil_dym_03`. Its isolated pixels show a broad glowing
smoke layer. Owned group `weapons\fitil` has two PE children:

1. `weapons\group_items\fitil_iskry_02`: larger moving spark tuft/streak.
2. `weapons\group_items\fitil_iskry_02_sm`: smaller bright streak at the source.

`isolation03.jsonl` and `isolation04.jsonl` record the native names, group
transforms, child centers and completed probe detachments. Their screenshots
isolate the smoke group and each spark PE at the same held position, including
a controller yaw of 0.785398163 radians. Reference match uses wrapper identity,
not the address of the caller's wrapper-reference argument.

The filter intercepts native submission +7DDC70 only during the bounded private
comparison. All unrelated wrappers use the original submission. The parent
groups continue their normal simulation and ownership; the probe does not
modify their shared definitions, spawn native grenades or change inventory.
Native submission retains the selected child for its queued render work.

## Established placement preview (STATIC + LIVE)

Native PE Update +8333F0 derives the wrapper's bounding-box center at +20/+24/+28
from simulation bounds. The private preview passes the chosen PE through the
existing scene submission with an identity chart plus the measured translation
`wickWorldPosition - childBoundingCenter`. Wick position comes directly from the
existing held group's measured transform. There is no guessed fixed offset.

`center-preview01.jsonl` and `center-spark0center01.bmp` demonstrate that the
larger spark PE can be drawn by itself and centered at the wick. The comparison
`center-preview01.png` shows current rendering, that PE alone, and its centered
version. This establishes feasibility, not headset acceptance or a production
performance qualification. Dynamic centering changes how the particle cloud
drifts; the final placement policy must account for the intended appearance.

The mapping from these isolated layers to the user's red and green circles is
still INFERENCE. Do not install a component-selection change based solely on
the overlapping pixels in the original screenshot. The user was shown the
concrete centered preview and asked whether it retains the intended effect.

## Invalid probes and remaining work

`isolation01` and `isolation02` are INVALID component comparisons: replacing
+7DDC70 before renderer initialization changed its opcode guard, so the current
adapter correctly stayed disabled. Both probes reverted their interception and
detached; the installed baseline was unchanged. Probe 03 attaches its filter
only after the original adapter has initialized and owns both groups.

Before a production change, resolve which layer the user wants to retain, then
cache its native child identity under the existing adapter lock. Preserve the
native queued-reference protocol and clear borrowed child pointers before parent
release or child-vector invalidation. Reuse the current scene hook, hand pose
and native frame update. No extra camera, render target, controller query or
global particle hook belongs in the release implementation.

Qualify the selected placement in both eyes, both hands and all grenade types,
including movement, rotation, long holds, cancellation and release. Verify that
the native thrown/world fuse effects, inventory and existing equipment paths
remain unchanged. Restore this investigation's fresh protected state before
installing a runtime-qualified candidate.

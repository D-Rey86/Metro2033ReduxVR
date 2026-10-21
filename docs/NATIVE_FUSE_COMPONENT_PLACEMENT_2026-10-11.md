# Native held-fuse component and placement investigation

Status: `c41-native-fuse-no-flat-01` INSTALLED and qualified in private gameplay.
Dustin clarified: keep everything except the flat effect circled in red. The
full smoke group is preserved. The held renderer omits only the smaller flat
spark PE and centers the retained spark tuft at the measured wick tip, as
originally requested. Shared particle definitions, game assets, input, inventory
and native thrown/world effect paths are unchanged. Headset acceptance is pending.

DLL SHA256: `5E5FE1C67BA4033C78A515233C3B4249B7540E543B43F1A4B3B932F8CC8C3AAC`.
PDB SHA256: `74F2631A860555BC15524331F4AC955F6605AD7B4F62A7FCD95FEE70403AAF12`.
Candidate: `H:/MetroVR-private-work/body-throwables-20261009/candidates/c41-native-fuse-no-flat-01`.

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
- The final implementation/test session has its own fresh snapshot and evidence
  under `removal01/`. Use `removal01/baseline-receipt.json`, not the earlier
  session snapshot, for its rollback. `final-restored-baseline44.json` verifies
  restoration of all 44 files; `final-installed-protected44.json` verifies that
  only the qualified DLL/PDB differ afterward. All 51 build source hashes match.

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

The first preview removed the smoke as well as the small streak. Dustin rejected
that scope: keep everything except the flat layer. Subsequent bounded comparisons
in `removal01/remove-flat-preview02.jsonl` retain the entire smoke group and the
main spark PE, with the main PE centered at the wick. Controller roll was also
exercised. The screenshot-to-component correspondence remains a visual inference
pending Dustin's headset review; native identities and actual omitted submissions
are measured facts. Do not remove the smoke group in a later cleanup.

## Invalid probes and remaining work

`isolation01` and `isolation02` are INVALID component comparisons: replacing
+7DDC70 before renderer initialization changed its opcode guard, so the current
adapter correctly stayed disabled. Both probes reverted their interception and
detached; the installed baseline was unchanged. Probe 03 attaches its filter
only after the original adapter has initialized and owns both groups.

The production adapter caches the retained child by native definition name under
its existing lock. It resolves the two-entry metadata vector only on invalidation,
validates changed PE wrappers, and clears borrowed pointers before releasing the
owned parent. Native cycle restarts temporarily clear and rebuild this vector;
the implementation explicitly tolerates an empty vector. Smoke simulation and
submission remain unchanged. Both native parent groups retain their original
Start/Move/Update/Stop and reference lifecycle. Only the held adapter chooses a
child rather than submitting the entire spark group.

`remove-flat-preview01` produced an invalid keep-layer capture because its probe
did not tolerate that transient empty vector. It immediately reverted to baseline
rendering, then detached. Probe 02 fixed the instrumentation, without a production
candidate adjustment. No failed production candidate was installed.

## Final qualification (LIVE, private simulated runtime)

`removal01/c41-qualification01.json` owns the aggregate results:

- `c41-long-regular01.jsonl`: 335 prepared samples spanning 17.016 seconds,
  visibility throughout, no blocked state, replacement native child wrappers
  handled across visual cycles, translation and 45-degree yaw, both-eye captures,
  cancellation clearing all owned/borrowed pointers, and unchanged inventory.
- `c41-regular-inc-release01.jsonl`: regular and incendiary grenades in both
  hands, 109 prepared samples; regular stock 2 -> 1 -> 0 and incendiary 4 -> 3 -> 2.
- `c41-sticky-release01.jsonl`: sticky grenades in both hands, 54 prepared samples;
  bounded private fixture supplies two because the checkpoint has none, then
  native throws consume 2 -> 1 -> 0. The fixture refuses to restore through a
  replaced inventory interface. The original saves are restored afterward.
- All 498 recorded prepared samples are visible and unblocked. Recorded
  `childCenter + renderTranslation == wickPosition` error is zero in all sampled
  charts. This is a data-placement proof, not headset acceptance.
- `c41-submit01.jsonl`: read-only native submit observer, attached after adapter
  initialization, records 334 smoke and 334 retained-spark submissions; zero flat
  PE, zero whole-spark-group, zero unknown owned submissions and zero errors.
  16,906 other native submissions still run. The observer detached before cleanup.
- Knife stock stays 3 and syringe stock 5. Shoulder holstering works. Native
  explosions injure/kill the private test character; damage behavior is preserved.
  Both eyes were inspected for remaining fuse visuals, including sticky and
  incendiary cases. Sequential diagnostic eye captures can straddle damage pulses.

The x64 Release build passed. Its manifest differs from c40-03 only in
`NativeThrowableFuse.inl`. The frequent path adds cached pointer checks, three
center reads and a fixed 12-float chart update; no allocations, object searches,
device queries, physics, cameras or render targets. There are fewer held PE draw
submissions. No FPS/latency improvement or cross-vendor hardware run is claimed.
No extra global particle hook or temporary diagnostics are compiled into release.

Metro exited through its native Quit Game menu; the owned private runtime was
stopped. Saves, normal SteamVR/OpenVR settings, calibration/layout and hand rigs
were restored and hash verified before reinstalling the qualified DLL/PDB.
Next step: Dustin's normal-headset feedback on whether the red-circled layer is
gone and the remaining tuft sits where he wants it. Preserve his next active test
session until he requests a close, restart or rollback.

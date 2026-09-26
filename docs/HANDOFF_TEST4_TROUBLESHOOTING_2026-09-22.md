# Metro 2033 Redux VR — Test 4 troubleshooting handoff

> **Continuation:** Test 4 post-release work completed on 2026-09-26 is
> documented in `docs/HANDOFF_TEST4_FIXES_2026-09-26.md`. Use that document as
> the current starting point. This file remains the historical public Test 4
> baseline and investigation policy.

Date: 2026-09-22

## Purpose

This is the starting state for troubleshooting reports against the public
`v0.1.0-test.4` performance preview. Start new work from the published `main`
commit below and create a separate `codex/...` branch before changing source.
Do not reconstruct Test 4 by cherry-picking individual PR2 commits: the current
`main` contains the accepted regression policies and the three post-integration
fixes that were validated in-headset.

Earlier PR2 investigation detail remains in
`docs/HANDOFF_PR2_PERFORMANCE_2026-09-21.md`. The development chronology and
deferred designs are in `docs/DEVELOPMENT_LOG.md`.

## Published baseline

- Repository: `https://github.com/D-Rey86/Metro2033ReduxVR`
- Release: `https://github.com/D-Rey86/Metro2033ReduxVR/releases/tag/v0.1.0-test.4`
- Release title: `Metro 2033 Redux VR v0.1.0-test.4 — performance preview`
- Release type: GitHub pre-release
- Branch: `main`
- Source commit: `8aae3115571ef5e4e044fa8115681255aee6760c`
- Tag: `v0.1.0-test.4`
- Local `main`, `origin/main`, and the release commit were synchronized when
  this handoff was written.
- Release ZIP: `Metro2033ReduxVR-v0.1.0-test.4.zip`
- Release ZIP size: `4,587,342` bytes
- Release ZIP SHA-256:
  `07035CE9741165582505548B071431C479058E36DAC02056CA185B8A7488530E`
- The public GitHub asset was downloaded after publication and its SHA-256 was
  verified against the local tested archive. The verification copy is at
  `dist/verification-download-Metro2033ReduxVR-v0.1.0-test.4.zip`.

The package manifest records:

- Product: `Metro2033ReduxVR`
- Release: `Metro2033ReduxVR-v0.1.0-test.4`
- Source commit: `8aae3115571ef5e4e044fa8115681255aee6760c`
- Supported executable: Steam Metro 2033 Redux `1.0.0.3`
- Supported `metro.exe` SHA-256:
  `183EF65212E351C55A2832C3F3C8B04616B153697913D33B1E27683163F14E15`
- Epic Games Store remains rejected by the installer because its tested
  executable is incompatible with the current native offsets/hooks.

## Exact Test 4 runtime DLL

The exact DLL shipped in Test 4 and installed in the active game directory is:

`C76FD38D68366474027F5CD3E0CB49880A4035F476230BEE1A38B9D54EEF1790`

Verified matching locations at handoff time:

- `H:\Games\Steam\steamapps\common\Metro 2033 Redux\d3d11.dll`
- `dist/Metro2033ReduxVR-v0.1.0-test.4/Payload/d3d11.dll`
- `C:\Projects\Metro2033ReduxVR\Builds\weapon-offset-per-gun-note-20260921-225053\d3d11.candidate.dll`

The last location is the preserved exact headset-tested candidate and should be
the rollback/reference DLL for Test 4 troubleshooting.

### Clean-build hash distinction

A full clean `Release | x64` rebuild from the same code state succeeded, but it
emitted DLL SHA-256
`08193A60CDCD807E5EDE2B96B386D336076B2978BD686C428D6BCE0A99243F7E`.
The legacy build does not promise reproducible binary output, and the precise
byte-level reason for the different hash was not exhaustively established.
Because that clean-link binary was not the exact DLL validated in-headset, it
was not published. Its generated package was preserved rather than deleted at:

`dist/rejected-unvalidated-clean-link-v0.1.0-test.4`

The clean build proves the committed source builds; it does not substitute for
runtime validation. The public package deliberately contains the exact
`C76FD38D...` binary the user tested. Only documentation changed between that
candidate build and commit `8aae311`; the runtime source matches the release
commit.

## What Test 4 contains

### PR2 performance integration and accepted safety policy

Community PR #2 introduced the performance path. Current `main` retains its
safe batching, depth-free folding, shader/hot-path caches, removal of several
synchronous GPU readbacks, light-culling changes, and visual corrections.

The accepted regression-sensitive defaults are:

- CPU screen-occlusion bypass: enabled when Expanded Visibility is active.
- Object-frustum bypass: disabled by default; developer marker only.
- Cluster-frustum bypass: disabled by default; developer marker only.
- Broad scene/depth/G-buffer folding: disabled by default.
- `vr_fold_scene_on.txt`: explicit developer-only opt-in to the unsafe broad
  fold path.
- `vr_fold_scene_off.txt`: wins if both fold markers are present.
- `vr_vis_occlusion_bypass_off.txt`: diagnostic rollback only.
- No profiler, rollback marker, PDB, dump, log, capture, or cache is included in
  the release ZIP.

Do not restore the original PR defaults casually. Controlled testing showed:

- Re-enabling Metro's CPU screen-occlusion route caused repeatable world-object
  pop-in. Keeping only the CPU occlusion bypass removed it while retaining most
  of the measured performance gain.
- Broad scene/depth folding caused right-eye-only surface/effect flicker across
  later levels. Returning those passes to the established two-eye route removed
  the flicker without an obvious performance collapse.
- A growing per-shader deny-list was rejected as a fragile solution because the
  generic folded vertex path only corrects eye 1 clip position and cannot
  reconstruct arbitrary eye-dependent interpolants.

Controlled reference results on Quest 3 / Virtual Desktop / SteamVR at 72 Hz,
2880x3060 per eye, Medium quality, RTX 5070 Ti and Ryzen 7 7800X3D:

| Runtime | Effective/average FPS | Result |
| --- | ---: | --- |
| Public Test 3 | 50.4 | No observed pop-in |
| Exact original PR2 DLL | 65.8 | Repeatable object pop-in |
| Accepted built-in culling policy | 64.04 average / 71 median | No observed pop-in in the regression location |
| Final 4.5-minute multi-level safe-fold run | 67.70 average | No renewed pop-in or right-eye flicker |

These numbers describe one machine and are not a compatibility guarantee.
AMD GPUs, other NVIDIA generations, other headsets/runtimes, Steam Link, wired
setups, refresh rates and more levels still require community coverage.

### Opening weapon-customization vendor camera fix

Player-visible failure before the fix:

- After using the unique opening-area weapon customizer, right-stick turning
  stopped working, physical head rotation tilted incorrectly, and expected
  view-dependent elements disappeared.
- Using a later normal vendor restored the camera.
- The problem predated PR2; it was not attributed to the contributor's work.

Confirmed root-cause boundary:

- The opening equipped-weapon customizer uses the same trade/customize
  controller class but does not populate the normal `+0x318` enabled-object
  list and does not follow the generic deactivation callback path used by later
  vendors.
- Treating a non-null controller owner as permanent proof of vendor camera
  ownership left the mod's native camera route suppressed after the customizer
  stopped contributing a camera.
- Normal vendors publish a bounded selected slot at `+0x1534` against the
  native enabled-object count at `+0x322`.
- The opening customizer instead publishes its active equipped-weapon camera
  track with the flag at `+0x1571` and handle at `+0x1578`. Both clear when
  returning to the two-weapon list and when leaving the vendor.

Accepted implementation:

- `ThirdParty/3Dmigoto/DirectX11/NativeVendorCameraOwner.inl`
- `NativeVendorCameraOwnerActive()` now requires an actual live camera
  contribution from either the standard bounded selection or the opening
  customizer's equipped-weapon track. A stale owner pointer alone is no longer
  sufficient.
- Owner/class memory reads remain guarded. The change is tightly scoped to the
  already identified Metro controller vtable and does not broaden vendor or
  scripted-camera classification.
- `Tools/test_native_vendor_camera_owner.cpp` covers standard selection bounds,
  alternate equipped-weapon contribution, stale/wrong owners, owner replacement
  and deactivation ordering.

Headset validation completed by the user:

- Entering the opening customizer no longer breaks head/right-stick turning.
- Returning to the weapon list and leaving preserve the normal camera.
- Selecting either of the two equipped weapons still moves the view to Metro's
  intended close-up weapon view.

### Loading cinema panel fix

Player-visible failure before the fix:

- PR2 correctly put loading into the same cinema-style presentation used for
  pre-rendered video, but the actual loading panel disappeared.
- The level underneath was visible on the cinema panel while loading.

Confirmed rendering boundary:

- Above 1x resolution, late 2D—including the exact loading panel—is redirected
  onto the isolated high-resolution frame after Metro's final scene composite.
- The mono cinema path was still selecting the native final backbuffer, which
  contained the level underneath rather than that redirected loading panel.

Accepted implementation:

- `ThirdParty/3Dmigoto/DirectX11/VRPose.cpp`
- Mono presentation selects the completed isolated high-resolution source only
  when all of these are true: cinema mode is active, the loading-panel stamp is
  live, the high-resolution frame is current, and resolution scale is above 1x.
- Movies, menus, non-loading cinema frames, 1x rendering and normal stereo
  gameplay retain their existing source selection.
- Mono still submits one identical texture handle to both eyes.
- `Tools/test_monitor_independent_resolution.py` guards the exact loading gate
  and shared high-resolution source selection.

The user confirmed in-headset that loading remains in cinema mode and the
loading screen is visible again.

### Per-gun weapon-offset clarification

- `ThirdParty/3Dmigoto/DirectX11/HackerContext.cpp` now displays
  `OFFSETS ARE SAVED PER GUN` beneath the Weapon Offset heading in the Advanced
  VR menu.
- This is presentation-only. It does not change profile selection, persistence,
  navigation or Apply behavior.
- `Tools/verify_vr_menu_revamp.ps1` requires the clarification string.
- The user confirmed the note is readable and does not overlap the menu.

## Verification completed before publishing

- All eight self-contained C++ tests passed.
- All public Python and PowerShell integration tests passed.
- `Tools/run_tests.ps1` passed.
- `Tools/verify_native_camera_play_build.ps1` passed.
- `Tools/verify_town_camera_ownership.ps1` passed.
- `Tools/verify_vr_menu_revamp.ps1` passed.
- `git diff --check` passed before commit.
- Full clean `Release | x64` build passed with the legacy project's pre-existing
  compiler/linker warnings.
- Release-binary diagnostic guard passed.
- Generated package manifest validation passed.
- Installer/uninstaller tests passed for existing config, missing config,
  derived clean Steam profile, setting restoration and Epic rejection.
- The ZIP contained 22 expected entries and no PDBs, logs, dumps, profiler or
  rollback markers, FrameAnalysis data, or shader cache.
- The public asset was downloaded back from GitHub and hash-verified.

The package is preserved locally at:

`C:\Projects\Metro2033ReduxVR-Public\dist\Metro2033ReduxVR-v0.1.0-test.4.zip`

The unpacked verified package is at:

`C:\Projects\Metro2033ReduxVR-Public\dist\Metro2033ReduxVR-v0.1.0-test.4`

## Active test installation at handoff

Game directory:

`H:\Games\Steam\steamapps\common\Metro 2033 Redux`

Installed `d3d11.dll` SHA-256:

`C76FD38D68366474027F5CD3E0CB49880A4035F476230BEE1A38B9D54EEF1790`

Relevant files observed in that folder:

- `vr_compatibility_log.txt` — normal generated support report.
- `vr_menu_settings.txt` — normal persisted VR menu settings.
- `vr_fold_scene_off.tested-right-eye-flicker.txt` — renamed evidence file;
  inactive because it is not named exactly `vr_fold_scene_off.txt`.
- `vr_vis_occlusion_bypass_on.tested-run-c.txt` — renamed evidence file;
  inactive because it is not named exactly
  `vr_vis_occlusion_bypass_on.txt`.

Do not rename either evidence file back to an active marker unless performing a
deliberately controlled A/B. Test 4's accepted behavior requires no active fold
marker and no active occlusion `_on` marker; the safe CPU-occlusion policy is
built into source.

## Preserved rollback and evidence

Post-integration fix archives:

- Vendor investigation and source evidence:
  `C:\Projects\Metro2033ReduxVR\Builds\vendor-exit-camera-source-diagnostic-20260921`
- Loading fix baseline/candidate:
  `C:\Projects\Metro2033ReduxVR\Builds\loading-cinema-panel-source-20260921-222906`
- Final Test 4 candidate, symbols and preceding verified DLL:
  `C:\Projects\Metro2033ReduxVR\Builds\weapon-offset-per-gun-note-20260921-225053`

PR2 controlled performance and regression evidence:

- `C:\Projects\Metro2033ReduxVR-PR2-Review\dist\Controlled-AB-20260921`
- `C:\Projects\Metro2033ReduxVR-PR2-CPUOcclusionDefault\dist\PR2-CPUOcclusionDefault-20260921`
- `C:\Projects\Metro2033ReduxVR-PR2-Review\dist\PR2-RightEyeFlicker-20260921`

The preserved public Test 3 installation remains at:

`H:\Games\Steam\steamapps\common\Metro 2033 Redux Dev Before PR2`

Public Test 3 DLL SHA-256:

`D73F2FFB86CC77888146C5C818480393208C6A5944CF9C36CC3E7F1787509A59`

Use exact hashes to establish a baseline. Do not assume a file is Test 3 or
Test 4 from its filename or folder alone.

## Deferred work and known limitations

### Collision-aware roomscale body following

The current mod renders full HMD translation, but Metro's authoritative player
body/collision capsule does not follow physical horizontal steps. A doorway
report is consistent with the visible head and collision body separating, but
that individual report has not proven the cause.

Do not implement this by directly writing the camera/player transform or by
adding raw HMD displacement to normal movement. A correct solution must route
horizontal displacement through Metro's native movement/collision path, measure
accepted movement, remove only the accepted portion from rendered head offset,
and define behavior when collision blocks the body. Vertical HMD displacement
should remain head/crouch motion rather than lifting the capsule. This work was
deferred because it requires instrumented iterations and broad headset testing.

### Lightweight crash reporting

The inherited 3Dmigoto code contains a disabled crash handler selected by
`[Logging] crash`, but it is unsafe to ship unchanged. It replaces the
process-wide unhandled-exception filter, plays tones, starts an interactive
monitor thread and can attempt to continue after a fatal exception.

Keep `crash=0` for Test 4. A future implementation should use a one-shot atomic
guard, capture only genuinely unhandled exceptions, write bounded text plus an
optional small private-by-default dump, retain only a few reports, preserve the
previous/Windows crash path, and avoid periodic logging, GPU work, UI or waits.
Hard hangs, forced termination and some driver failures will remain outside an
in-process handler's coverage.

### Previously documented visual limitations

The Test 4 release notes also call out:

- shooting-range-only aim offset;
- an isolated decal-flicker location;
- bottom-of-view disappearance for some sewer water.

Treat new reports as evidence to classify, not proof that they share these old
causes.

## Troubleshooting discipline for the next branch

1. Confirm the player's exact storefront, `metro.exe` hash, Test 4 ZIP/DLL hash,
   GPU and driver, CPU, headset, controllers, runtime/connection method, refresh
   rate, SteamVR per-eye resolution and mod resolution scale.
2. Ask for the exact level/checkpoint, steps from a clean launch, whether the
   behavior survives save reload/recenter, and whether it occurs in both eyes.
3. Collect `vr_compatibility_log.txt` and `d3d11_log.txt` from the affected run.
   Logs may contain local paths/system details and should be reviewed before
   public posting. Dumps should be shared privately only after review.
4. Reproduce first on the exact `C76FD38D...` public DLL. Preserve that installed
   baseline before deploying any candidate.
5. Check for exact active developer-marker filenames. Renamed `.tested-...`
   evidence files are inactive and must not be mistaken for current policy.
6. Search repository history and the relevant handoff/development-log sections
   for a known-good implementation before designing a new path.
7. Trace or measure the actual runtime boundary. Do not use nearby constant or
   transform changes as exploratory guesses when ownership, lifetime or source
   selection can be proven.
8. Keep each candidate narrow. State proven facts separately from assumptions
   before deployment.
9. If a hypothesis fails, restore the exact verified baseline before the next
   experiment and identify new evidence first.
10. Run focused tests, the complete public test suite, the relevant binary
    guards, and a `Release | x64` build. Static success does not replace headset
    validation.
11. For renderer changes, test both eyes and unrelated paths: gameplay, loading,
    menus, movies, vendors, scripted cameras, hands/weapons, UI, lights, decals,
    water and reflection-heavy areas as applicable.
12. Avoid new per-frame logging, synchronous readbacks, shader hunting,
    unbounded caches or polling in public candidates. Evaluate CPU/GPU/frame-time
    cost and NVIDIA/AMD portability explicitly.
13. Never package a newly linked DLL merely because its source matches a tested
    candidate. Hash it, archive it, deploy it deliberately and obtain the needed
    runtime validation for that exact binary.

Suggested branch start after confirming the worktree is clean:

```powershell
git fetch origin --prune
git switch main
git pull --ff-only origin main
git switch -c codex/test4-<issue-name>
```

Suggested first prompt for the next chat:

> Continue Test 4 troubleshooting from
> `docs/HANDOFF_TEST4_TROUBLESHOOTING_2026-09-22.md`. Read that file and the
> relevant linked history before changing code. Create a new `codex/...` branch
> from published commit `8aae3115571ef5e4e044fa8115681255aee6760c`, confirm the
> installed baseline DLL is `C76FD38D...`, then diagnose the reported issue to
> its runtime boundary before proposing or deploying a fix. Preserve the
> accepted CPU-occlusion and safe-fold policies, avoid per-frame overhead, and
> account for other headsets plus NVIDIA and AMD compatibility.

## Current repository state when this handoff was created

- Checked-out branch: `main`
- `main` equals `origin/main`.
- HEAD: `8aae3115571ef5e4e044fa8115681255aee6760c`
- Release tag: `v0.1.0-test.4`
- The worktree was clean before adding this handoff document.
- This handoff file itself was intentionally left for the user to review before
  deciding whether to commit/push it.

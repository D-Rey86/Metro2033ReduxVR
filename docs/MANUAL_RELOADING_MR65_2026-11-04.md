# MR65 - VSV grabbing/release foundation and wrist-flick closure

MR65 is installed/enabled in Steam (primary) and isolated Legacy on
`codex/manual-reloading`. It includes the MR64 Bastard reversal, Duplet/Revolver
R3 opening and wrist-flick closure, plus two corrections established by the
focused Frontline VR trace. MR64 was withdrawn and MR63 restored before this
final deployment. No commit, push or publication.

## What changed

- Bastard: exact 180-degree native-Y reversal of the held feed strip, with a
  measured six-outfit/all-31-fill-poses hand fit. Native finger curls unchanged.
- Duplet/Revolver: bare R3 opens the native hinge, while an upward Duplet flick
  or inward Revolver flick closes it. The measured native opening/closing
  curves and stops are used. Physical opening/closing remains available.
- Flick input uses cached physical tracking-space rotation, directional travel
  and braking; head movement or virtual stick turn cannot create a gesture.
  Held incoming ammo, pending transfer, menus, stale tracking and physical
  barrel ownership gate acquisition. No new per-frame allocation or query.
- Break-action receiver acquisition no longer depends on a visible left-hand
  draw. The same once-per-frame receiver calculation is reused by hand input.
- VSV cartridge tips now capture their actual native tessellation pipeline;
  this fixes ready-mask 3 instead of 7. No readiness bypass or shader guess.
- Detachable-magazine input completes its exact-frame join when the left hand
  arrives after the gun. Existing gun-first and hand-first orders both retain
  the same owner/frame/reference checks. It does not admit stale samples.
- Rifle magazine removal uses the dedicated native unload entry 2E6630, whose
  exact vtable entry is now guarded. The full reload wrapper could select a
  different ammo type when an empty, zero-reserve gun was unloaded. Loading,
  loose-ammo accounting, native chamber handling and previous special-ammo
  setters remain unchanged. Abzats/Tikhar retain their 2C0080 unload entry.

Shambler shell unloading and placement were left unchanged at Dustin's request.
Bigun does not acquire the new R3/flick controls. The two-hand support behavior
remains disabled and physical knife attacks remain available.

For native curve/grasp/pipeline details and gesture defaults, read
[the MR64 investigation](MANUAL_RELOADING_MR64_2026-11-04.md). The flick's physical
feel, direction, thresholds and the revised Bastard grasp need later headset
review; no headset acceptance is claimed.

## Measured failure and runtime verification

The current copied Frontline loadout is initial Kalash, VSV and Shambler. Empty
VSV submits its native cartridge/tip draws, including zero bone matrices.
Its native ABI, collision, render, profile and original shader checks pass.
MR63 failed content capture because the third VSV part was excluded from the
existing tessellation acquisition. MR64 corrected that receipt to 7, but its
spatial sample remained empty.

In 24 consecutive measured VSV frames, PublishHandlingSample ran at frame N
while both the early hand and physical hand were N-1. The later current hand
had no publication callback. A bounded private late-publication experiment
made sample.valid, sample.vsv, worldSeatValid and inputAllowed true, proving
this second blocker. MR65 publishes through the existing left-hand store
callback after releasing its lock, retaining the same exact-frame checks.

MR65's unmodified release DLL was then run in the private simulator on a fresh
Frontline clone. The switched VSV passed native/render/profile/collision,
contents mask 7, current hand/sample and input qualification. Bare R3 released
its empty magazine with detached=true and a verified native receipt:
0 magazine / 0 chamber / 0 reserve / ammo type 0 remained exactly unchanged.
No late-publication patch was used in that final run. These are focused runtime
and native receipt proofs, not headset appearance, direct spatial-grab reach or
all-gun acceptance. See mr65-vsv-qualified.json and mr65-vsv-r3-released.json.

The old full-reload wrapper's failed empty receipt had changed type 0 to 3 and
selected another existing reserve pool. The dedicated native unload was first
measured independently: Kalash 9/1/0 -> 0/1/9 -> 9/1/0 and VSV 20/1/37 ->
0/1/57, same stock pointer and type, native idle throughout. No rounds were
created. These controlled fixture operations used copied profiles only.

## Verification and installation

- All 85 C++ suites pass: cpp-mr65.log. This includes both-gun gesture positive
  cases at 8/11/14/20/33 ms and wrong-axis, reverse, slow, stale, duplicate-frame
  and head/virtual-turn rejection cases, existing hand/reload/throwable tests.
- Both Release builds pass: mr65-release-enabled and mr65-release-disabled;
  METRO_TEST_HARNESS=false. Feature-off native controls still compile.
- Shared WARP camera, state, archive, stereo/pixel, route and texture checks pass
  in mr64-native-replay-tests.log; these common paths are unchanged by MR65.
- Steam and Legacy DLL SHA256:
  f1ece64e6755c811dcf79abfc405d6fdf44bc69639c101809a3283be7136043c
- PDB SHA256:
  db917388bbc10ecda77ae765db4727c805aa56f32c3817414e56289fdf40896f
- Launcher pin matches. 53 assets/game; calibrated settings and all 108 prior
  asset/settings entries unchanged. All 324 protected current/seed entries and
  85 source-seal files match. Originals were never overwritten from old saves.
- No extra camera, render texture, draw surface, per-frame global search,
  diagnostic log, GPU capture or physics query in release code. Actual headset
  performance/frame-time acceptance remains unmeasured.

Receipts/source/build seals are under Builds/reload-expansion-20261103.
`before-mr65-install/manifest.json` restores MR63 (the verified pre-work install).
`before-mr64-source` preserves MR63 source; `before-mr65-source` preserves the
withdrawn intermediate MR64 source. Do not regenerate seals from later WIP.

All owned games/controllers/private SteamVR are closed at closeout. Final games
were closed through Metro's registered native quit command, not a forced kill.
The initial MR63 diagnostic copy required a force close and the next private
launch's safe-mode prompt was declined; graphics settings were preserved.
No SteamVR version/KAT/runtime-selection change. Normal runtime registry and
settings preservation is in mr65-runtime-preservation.json. The authorized
physical-session shutdown wrote normal SteamVR's runtime-history file at 19:40:23,
before private startup at 19:40:40; it was not written again during private work.
All preference fields match the preserved pre-task snapshot; GPU benchmark
history/last-overlay bookkeeping was retained. Full pre-close bytes were not
backed up, so no exact pre-close byte-for-byte claim is made. No recorder armed.
Preserve any later user session. No further simulator acceptance loop is needed;
leave the candidate installed for Dustin's later headset review.

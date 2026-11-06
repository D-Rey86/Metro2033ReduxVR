# MR37: post-Armory right-hand controller attachment

MR37 is installed in ordinary Steam (primary) and isolated Legacy. Headset
acceptance is pending. Dustin rejected MR36: finger animation was janky and the
hand remained misplaced. MR36's animation-activity checks did not establish
correct physical mounting. The accepted magazine flicker repair remains included.

## Measured cause

In the same Frontline save and private runtime, a stationary controller and
open/closed/reopened controls moved MR36's anatomical grip by 0.167433018 m,
returning exactly to the original point on reopening. The post-Armory 21,762
mesh was excluded from `controllerHandModelGripValid`, so it used the older
finger-dependent placement centroid with normal-outfit palette indices.
MR36 added animation without correcting that placement path.

The measured skeleton correspondence from MR36 remains valid: all 18 named
right-hand binds match normal, with six extra palette rows. In particular the
named palm is row 111 rather than normal row 105. MR37 admits the already-audited
post-Armory mesh to the existing controller grip mount, selecting row 111.
This is a two-line placement change relative to MR36. Charger/journal exclusions,
normal/Ranger routes, handedness/gamepad qualification and world collision stay
in their existing paths. It adds no resources, searches, physics queries or
production diagnostics. No hardware frame-time or cross-headset claim is made.

## Verification

- All 69 C++ suites pass; controller-mount tests now include palm rows 105, 111
  and 126 and verify digit changes cannot move the anatomical grip.
- Release x64 builds with manual reload enabled and test harness excluded.
- MR37 repeats the stationary controller open/closed/reopen sequence with zero
  submitted anatomical grip displacement. Thirty settled samples per state.
- A rotated controller repeats the sequence with zero displacement. The mount
  calculation pins the measured model grip to its input hand-model pose within
  3.17e-8 m in neutral and 1.06e-8 m in the rotated case, before existing camera
  composition/world constraints. These are simulator measurements, not headset
  alignment acceptance.
- Both-eye open/closed captures saved; representative left-open/right-closed
  captures inspected. Native shoulder draw clears all three holster/empty flags;
  reholster restores all three and the free-hand route.
- Initial helper launches did not qualify scene focus; no code changed in
  response. The qualified baseline and candidate have LIVE POSE READY. An early
  rotation drain hit the bounded trace cap and contained old states; only the
  subsequent cleared, settled rotation pair is used for comparison.

## Installation, preservation and recovery

DLL: `46545168a8abbe3a9c9618f9d7dceeb21ddaa3a53e672967959ee4ba9d306f5d`

PDB: `091728149c8197d0e13118ad9cde58875af1141a975d99efd297084dd8dd0d53`

Ignored evidence: `Builds/right-hand-placement-20261030`. Key receipts are
`baseline-motion.json`, `mr37-open-analysis.json`,
`mr37-rotation-open-analysis.json`, holster flag captures, build/test logs,
`MR37-installed.json` and both-eye BMPs. MR36 source/build evidence is preserved;
MR35 was restored after its diagnostic run before installing MR37 for comparison.
MR35 recovery remains `Builds/right-hand-holster-20261030/before-mr36` (0 Steam,
1 isolated, launcher JSON alongside). Isolated launcher now pins MR37.

Calibration/settings match both installation baselines. All 32 other protected
file hashes match the prior session manifest, including saves and normal runtime
registration. The normal steamvr.vrsettings differs from that older manifest,
but its timestamp (15:31:08 local) predates this investigation (15:33:08); the
preexisting change was preserved. Do not claim all 33 match or restore it.
Owned helper ended `ok=1 warm=1 neutral=1`; both observers detached and owned
Metro/private SteamVR sessions closed. Alt-Tab regression remains open.

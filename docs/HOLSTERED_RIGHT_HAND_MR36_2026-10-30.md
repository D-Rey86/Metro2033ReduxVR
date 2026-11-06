> October 30 headset feedback: Dustin rejected MR36. Finger motion is janky and
> the hand remains misplaced. The checks below established animation activity,
> not correct mounting. MR36 is withdrawn; follow-up evidence is in ignored
> `Builds/right-hand-placement-20261030`.

# MR36: animated right hand after holstering

Steam is primary. MR36 is installed in ordinary Steam and isolated Legacy; the
isolated launcher pins the same DLL. Dustin accepted MR35's magazine flicker fix.
Physical-headset acceptance of this separate hand repair remains pending.

## Root cause and history

Reproduced with the current Steam Frontline / Chapter 4 War save, cloned into an
isolated profile. MR35 completed the native shoulder holster (owned, completed,
and primary-empty flags all 1), but the 21,762-index post-clothing outfit used a
fixed right-hand palette. Its branch excluded finger articulation. The normal
and later outfit paths already articulated. History inspection, including
`e01f04e15ad9cc9000e1e3bf0eb3f16fa16f5465`, confirms the omission predates MR35.

Measured normal and Armory skeleton inventories have identical global bind
transforms for all 18 named right digit/twist/palm entries. Their palette rows
shift from 54..105 to 60..111, by exactly six rows. No approximate transform or
new gesture was introduced.

## Change

`BeginRightHandBonePalette` now evaluates the existing normal right-hand finger
pose and copies those 18 entries into the measured Armory bank. The outfit's
extra cuff entries, left-hand entries, and all other words remain unchanged.
Normal/later outfit routes, explicit overrides, and fallback behavior remain.
The change uses fixed-size stack copies and existing cached animation resources;
no new searches, rendering surfaces, physics queries, or production tracing.
No claim of a measured performance improvement or cross-headset acceptance.

## Verification

- All 69 C++ suites pass, including exact remap, bounds, overlap, and preservation
  checks for every untouched palette word.
- Release x64 build passes, manual reload enabled and diagnostic harness excluded.
- Actual simulator controller shoulder holster reproduces MR35's missing right
  animation and reaches MR36's animated post-clothing branch.
- Left/right eye captures saved; raised-hand open/closed left-eye captures visibly
  show the finger change. The right digit palette changes with grip/trigger.
- Drawing clears holster/empty flags; holstering again restores animation. The
  final open finger palette is bit-for-bit equal to the first open pose.
- No unrelated gameplay paths or physical headset feel are claimed accepted.
  The separate Alt-Tab one-eye UI/input regression remains open.

## Installed build and recovery

DLL SHA256: `9965960060b7ed967db8c7af7b494bfe04d0663bc62a6f3b9d4dd99bcaae4032`

PDB SHA256: `6d9bb90a503f3e721c11d4cd566358cdd8cfbbd4ece6e7c1e7ba3f29bf3f2350`

Ignored evidence root: `Builds/right-hand-holster-20261030`.
`before-mr36/0` preserves Steam MR35; `before-mr36/1` preserves isolated MR35;
`before-mr36/legacy-launcher.json` preserves the launcher pin.
`MR36-installed.json` records both installed hashes, settings and 33 preserved
original profile/runtime files. Settings/calibration are unchanged. The control
helper ended with `ok=1 warm=1 neutral=1`; observers were detached and all owned
game/private SteamVR sessions closed. Normal runtime registration was not changed.

Detailed evidence includes `named-bone-correspondence.json`, baseline
`holstered-route.json`, candidate state traces, `articulation-comparison.json`,
`cpp-tests-mr36.log`, and `build-mr36-final-result.json`. An initial candidate
launch did not qualify controller input; it was discarded as a test, with no
code adjustment. A fresh private runtime qualified input for the measured run.

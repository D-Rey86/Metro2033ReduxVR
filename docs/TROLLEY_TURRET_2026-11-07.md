# Trolley combat turret — November 7, 2026

Superseded installation: [candidate14 visual fixes](TROLLEY_VISUAL_FIXES_2026-11-08.md)
retain these controls and correct loading-panel cropping and moving-trolley hand drift.
The candidate12 details below are the preserved baseline, not the current install.

## Installed candidate12

Dustin accepted stationary-turret candidate08, then requested automatic hand
attachment, two-hand aiming, right-trigger fire and right-stick platform rotation
for the forced mounted turret in trolley combat. Candidate12 is installed in
ordinary Steam and isolated Legacy. No configuration switch is needed.

- Steam: `H:\Games\Steam\steamapps\common\Metro 2033 Redux`
- Isolated Legacy: `D:\Metro2033VR-Experiments\Legacy`
- DLL SHA256: `b21e6cf9d7c78e3549158f2bb586ce6286e76b54d6b8fc75941ac38f514ad485`
- PDB SHA256: `ae185705cca914b3dd8aa9fc16aeb804d4c09d71b784ca8d81136af3a229a66b`
- Unchanged EXE SHA256: `183ef65212e351c55a2832c3f3c8b04616b153697913d33b1e27683163f14e15`
- Isolated launcher pin: `D:\Metro2033VR-Experiments\legacy-launcher.json`

Private evidence root: `Builds/trolley-turret-20261107`. Installation receipt:
`installed-candidate12.json`. Both DLL/PDB pairs and the previous isolated launcher
pin are backed up in `install-backup-12`. Accepted candidate08 is also parked beside
both installations as `d3d11.dll.trolley08-preserved-20261107` and the corresponding
PDB. Its DLL hash is
`53e2712d37e205df771990427ba0e626aca014eeda05b7e3b69bfc9d56d8d407`;
PDB hash is `0caebc31d4304e2e2bf9b741f8425368a649483cf87649820f9d074c01193e6a`.
To roll back when no game is running, restore that verified pair to each installation
and restore the backed-up isolated launcher pin. Never select an ignored build by
timestamp. Previous focus, hurt-overlay and stationary-turret backups remain intact.

All 37 protected settings/assets/save hashes matched across installation. All 28
personal save/config hashes still match the original seeded copies. Personal saves,
calibration and settings were not replaced. Only the mod DLL/PDB and isolated pin
were updated. Work remains on `codex/legacy-misc-fixes`; nothing was published.

## Controls and native contracts

On the locally controlled trolley DSHK, tracked hands attach automatically using the
existing rigid authored handle poses. Grips are unnecessary. Both hands move the
gun's elevation; the physical right trigger fires. The physical right stick rotates
the mounted platform horizontally, with a 0.35 deadzone and proportional native
speed up to 150 degrees/second. Physical left-stick locomotion and ordinary body
turning are suppressed only in this qualified trolley context. Releasing the right
stick stops the manual platform turn. Input blocking, tracking loss and stale input
also stop that control. Tracking recovery automatically restores hand attachment.

The game owns this forced mount. Grip release or tracking loss does not issue a
native dismount or force a personal weapon/holster transition. Stationary turrets
retain explicit grabbing, entry aiming, release behavior and the accepted native
shot-direction correction.

The saved trolley gun is the same DSHK entity used by the stationary implementation:
whole-entity vtable RVA `0xA1CFA0`, model `dynamic\wpn\wpn_dshk`, 19 bones, handle
parent bone16. Its managed parent reference at entity+`0x118` resolves to the platform
with whole-entity vtable `0xA1E050` and model `dynamic\wpn\bashnya`. Qualification
requires the existing local-player/native-mounted ownership checks, reciprocal
managed reference, exact platform vtable and model. An NPC or unrelated parent does
not activate these controls. The player+`0x10A0` armor object is not the platform.

Two native differences required explicit handling:

1. The trolley's native yaw limits are exactly `[0,0]`, while pitch is `[-0.2,0.5]`
   radians. Equal bounds represent a valid locked axis. The adapter now rejects
   reversed bounds but accepts equal bounds. Horizontal aiming remains the platform's
   job; no wider yaw limits or approximate hand transforms were introduced.
2. A cold trolley save can lack the ordinary ammo-HUD gameplay confirmation. A narrow
   confirmation before equipment-body-frame update admits only an unpaused, allowed,
   locally mounted trolley. Paused/menu/NPC/invalid contexts remain excluded. This
   lets existing body/hand rendering receive its normal gameplay context.

Native platform update `+0x372510` integrates the game's delta time and publishes
the platform angle. Signature-checked native commands `+0x3726B0` and `+0x372710`
set positive/negative rotation, respectively; `+0x372650(false,false)` stops it.
An authored script command measured 150 degrees/second with a 2500ms ramp. Manual
analog control uses that speed limit with zero ramp duration so each input refresh
does not restart the scripted ramp. Positive right-stick input calls the decreasing
angle command; negative input calls the increasing angle command. A retained managed
reference and local steering lease allow a neutral/blocked stop without issuing a
late player stop after ownership transfers to an NPC. Calls execute through the
existing native input dispatcher, outside the runtime lock.

## Verification and limits

Enabled and manual-reload-compiled-out x64 Release builds passed. All 90 C++ suites,
the listed Python checks and Steam/Epic discovery checks passed (`tests12.log`). The
focused production-adapter fixture also passed (`runtime12.log`). Coverage includes
cold-start admission exclusions, automatic hands, tracking recovery, native mount
ownership, turn direction/speed/neutral stop, and existing stationary entry/shot
forwarding regressions. The release audit found 46 development markers absent and
all 48 embedded asset hashes matching (`audit-candidate12.log`).

The exact pinned candidate12 DLL was exercised in isolated Legacy against the copied
latest `2033\l17_trolley_combat` save, using private simulated OpenVR controllers.
`exercise12.py`, `exercise12.json` and `runtime-validation12.json` record:

- 16.59 degrees of gun pitch movement between the two hand-height positions.
- Eight native shots; maximum shot departure from the contemporaneous barrel was
  0.233 degrees, within the observed normal spread.
- Opposite right-stick directions moved the native platform approximately -95.23
  and +95.23 degrees during the measured intervals. Settled neutral angle variation
  was zero. Physical left-stick input did not turn the platform.
- 98 healthy automatic-hand samples admitted both hand draws without grip presses.
  A simulated left-controller tracking loss retained the right hand and removed the
  left draw; restoring tracking reattached both. The cold first sample before input
  admission was excluded from that count.

Capture SHA256:
`8d913325f03ef8a1987fc983ae96d82f48b09e3e0ade658d1b20be35d3844a0a`.
This establishes controller routing and native movement/fire behavior in the
simulator. It does not establish headset visual placement, hand-pose appearance,
perceived turn direction/feel or physical-headset acceptance. The simulator's saved
view/recenter pointed at the ceiling, so no visual glove acceptance is claimed.
No numerical FPS/frame-time comparison was performed. Hardware headset testing
remains the next acceptance step when Dustin chooses to test.

The runtime-path audit found no new global searches, hierarchy scans, device
enumeration, physics queries, allocations, logging, cameras, textures or visual
surfaces. The trolley checks use fixed native fields and cached API signatures.
The existing controller poses, handle rendering, native angular evaluator and native
platform integration are reused. Release builds contain no temporary capture code.
The implementation introduces no headset-FOV, eye-resolution or GPU-vendor constants;
cross-headset/GPU runtime acceptance was not measured in this session.

## Investigation history and session state

Private candidates09–11 were tested only in isolated Legacy. Each failed hypothesis
was restored to accepted candidate08 before the next production change:

- 09 exposed missing cold-load gameplay admission.
- 10 then exposed rejection of the native zero-width yaw range.
- 11 admitted hands and fire, but translating the right stick into gamepad left-stick
  input did not move the platform. A prior apparent association was a coincident
  scripted turn, not proof of gamepad steering. Native command tracing established
  the final platform interface used in candidate12.

Native instruction windows and exact candidate symbols are retained under the
private evidence root. Do not reuse old scripts with hard-coded symbol offsets.
The mapped executable used for static tracing is
`Builds/turret-grab-20261107/metro-live.bin`; on-disk Steam executable code is encrypted.

Dustin authorized autonomous game/VR use for this task. When he asked for time to
put Steam offline, the owned simulator game was closed; testing resumed only after
his explicit instruction. After final verification the owned isolated game and its
private SteamVR processes were closed. Steam itself and its offline setting were
left untouched. No user testing session remains under agent control. Preserve any
subsequent session Dustin starts; this dated handoff does not independently authorize
future launches or closing an active session.

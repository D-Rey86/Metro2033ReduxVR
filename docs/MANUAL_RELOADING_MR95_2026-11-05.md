# MR95 — optional manual reload and R3 reload help

MR95 is installed in Steam primary and isolated Legacy. Both DLLs and the
canonical launcher pin are
`59b172ee1b4ffc726abf3bb211214a9299a27479fa22848c028dde73b7918dba`.
The branch remains `codex/manual-reloading`. No commit or publication.

## Player behavior

The VR menu's Reload tab has Manual Reloading and Reload Help switches.
Manual Reloading defaults on. Changing reload mode takes effect after restarting
Metro: the choice determines whether native reload hooks are installed. Off
restores the native reload-button and automatic-empty-reload paths.

Reload Help defaults off and changes live. When enabled, R3 performs its existing
release/open/close action and starts guidance. On weapons without an R3 mechanism
action, it starts at the first required physical step. Guidance follows the
actual reload state, native ammunition acknowledgements and mechanism positions.
It does not advance on a timer, issue reload commands or alter ammunition.
Switching weapons, completing the sequence or disabling help clears it. Menus
and invalid/stale presentation samples suppress the drawing.

Amber wire bounds identify the current part, pouch or magazine socket. Loose-round
insertion uses a target ring. Blue moving bounds demonstrate measured hinge,
pump or charging-handle travel. These are wire bounds, not exact mesh silhouettes.
The implementation reuses the existing stereo equipment-line renderer and eye
targets; it adds no camera, render texture, physics query or global object search.
Geometry uses fixed storage. All temporary observers/captures are external to the
release DLL.

The existing integer settings reader started its temporary value at zero, so a
missing boolean key discarded its initialized default. The reader now retains
the caller's default if the key is absent. Existing explicit zero/one values
still take precedence. Live startup verified both missing-key ON and explicit OFF.

## Verification

- Both Release configurations (manual feature compiled in/out; harness off) and
  all 87 C++ suites passed. The added guidance suite covers pending acknowledgements,
  owner changes, suspension, R3 edges, detachable sequences, latch/cover order,
  two/four/six-round loading, Shambler pumping, Bigun cocking and bounded geometry.
- The exact installed enabled DLL was run with the manual setting on and off.
  Off: Duplet partial button reload and automatic empty reload conserved ammunition.
  Its native hooks remained uninstalled. See `exact-mr95-off-native-verified.json`.
- Bastard: R3 removal -> pouch -> held replacement/insertion -> charging handle ->
  completion. The charging cue remained until the measured stroke/return finished;
  the native result was 29 magazine + 1 chamber + 31 reserve, conserving 61 rounds.
- Duplet: R3 opened it; the guide stayed at the pouch while waiting. Loading the
  final shell changed the cue to Close. R3 closure cleared guidance. An earlier
  helper's unrelated shell-palette witness assertion had no samples; this is not
  a new acceptance claim for the previously deferred ammunition display issue.
- Tikhar: R3 started OpenLatch without changing the mechanism. Physical latch
  opening advanced to OpenCover; tube rotation advanced to Remove. Saved stereo
  captures include the animated cues. This was not a full new Tikhar reload cycle.
- Reload menu appeared in both eyes. Existing navigation handlers toggled and
  saved both switches; manual-mode changes stayed startup-latched. Reset Reload
  restored manual ON/help OFF. Disabling help during an active sequence cleared
  it and stopped its draw calls.

Remaining weapon-specific guidance sequences have state/geometry coverage, not
new full live cycles for every weapon. Physical-headset readability, comfort and
normal-resolution performance remain unverified. The existing Revolver bullet-count
report is explicitly deferred and was not changed here.

## Recovery and session state

Evidence is under `Builds/reload-help-20261105`. `baseline.json` and `mr94-backup/`
retain MR94 DLLs/PDBs, launcher and settings. `mr94-source/` retains the pre-change
source. `mr95-installed.json`, `mr95-protected.json` and `mr95-source-seal.json`
describe the final installation and source. The deployed `mr95-release-enabled`
is a byte-identical copy of runtime-tested `mr95-check4-enabled`; failed earlier
builds are not deployable.

Thirty-one original settings/save entries match the fresh baseline. Trial menu
changes were restored exactly. Installed manual reload is ON and help is OFF.
All owned games, feeders, observers and private SteamVR are closed. KAT overlay
processes were temporarily stopped under the standing authorization; no KAT
settings or SteamVR version were changed. A private startup room-setup launch
terminated the first trial; starting the private runtime before Metro avoided
that test-session problem. Stale observer addresses and the ten-minute input
feeder limit were corrected/restarted only in private tools, not release code.

Do not restart an acceptance loop after this handoff or disturb a later user
session. Dustin may launch through Steam whenever ready.

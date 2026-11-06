# MR93 — Kalash 2012 end reversal; Bastard insertion diagnosis pending

Dustin reported that Bastard removal now works, but a fresh clip appears aligned and does not attach. He requested the Kalash 2012 magazine reversed end-for-end and explicitly offered to perform gameplay testing after installation. He authorized replacing the existing SteamVR session for a short private diagnosis. No post-implementation gameplay acceptance loop was run.

## Installed change

The Kalash 2012 grip retains its top-face contact and reverses the native longitudinal Z and transverse X axes, preserving the top normal Y. Translation and finger curls were refitted against the exact native magazine and the six-outfit hand union. The production C++ finger solver gives 0.695241 mm minimum surface clearance, with measured contact gaps 0.705–3.467 mm. The geometry preview was inspected. Physical comfort remains Dustin's acceptance test. The orientation regression check now asserts the requested reversed longitudinal direction. No Bastard production code changed.

Both Release builds (feature enabled and disabled, harness disabled) and all 86 C++ suites passed. MR93 is installed and manual reload remains enabled in Steam primary and isolated Legacy. The DLL and canonical launcher pin are `25b10e13074fe03d18741e3dfbc06f28ae25422b7bcb410dfec47d4dd7dd9bb0`. Thirty-one settings/save entries match the new pre-task baseline; this baseline includes Dustin's newer autosave and prologue player file and must not be replaced with the previous task's older saves.

## Bastard findings and limit

The MR92 private Lost Tunnels fixture has an empty Bastard and 61 reserve rounds. Removal works. A fresh 30-round magazine seated when its measured pose matched the socket, after both R3 removal and a physical grab/drop. The final preserved `bastard-insertion-baseline.json` records the latter path. It reached NeedsCycle: native ammo intentionally remains 0 until charging, while detached becomes false and held mode returns to None. These exact-alignment cases do not establish that the user's physical approach is accepted. Dustin clarified that it appears aligned, as far as he can tell.

No speculative tolerance, orientation or ammo change was applied to the Bastard. An initial hypothesis about body/empty-tip parent mismatch was rejected: 202 and 162 recorded same-frame eye pairs in the preceding task have zero parent difference. No code was changed for that hypothesis. The original report remains UNRESOLVED.

The first private diagnostic startup did not initialize its native profile; named loads therefore returned before opening a checkpoint. A fresh launch was allowed to finish initialization before commands, then the copied full Lost Tunnels checkpoint loaded. This corrects the test workflow and does not change release startup/rendering code. Owned game/feeder/supervisor and private SteamVR were closed after diagnosis.

## User test trace

`bastard-observer.js` is an external read-only Frida observer, not part of the DLL. It reads cached mod globals at 10 Hz for held Bastard magazines, records socket distance/angle, transforms, input/render eligibility, frame ages, ownership, ammunition and session state. It does not hook game functions, inject input, write memory, invoke native game code, capture images or change settings. Snap distance/angle are diagnostic calculations; original matrices are retained for exact offline replay.

`watch_bastard.py` waits up to 45 minutes for Steam's exact Metro path, checks the installed DLL hash and loaded proxy path, then records one session for up to ten minutes. It detaches on completion or game exit and never closes the game. JavaScript syntax and Python compilation checks passed; successful physical-session attachment remains pending. Watch status and errors are in this evidence directory. The observer is deliberately not installed into the game, startup system, or an app automation. Preserve Dustin's session after handoff. If the wait expires, re-arm only within the authorized continuing task.

A failing physical insertion trace is the remaining blocker: available autonomous cases seat successfully, so their logs cannot identify the user's rejecting condition. When Dustin launches through Steam and attempts the Bastard reload, inspect the resulting trace before proposing further Bastard changes. He should not need to tab out while holding the magazine.

## Recovery and evidence

All artifacts are under `Builds/reload-third-followup-20261105`. `baseline.json` and `mr92-backup/` provide reversible MR92 install/settings backups; `mr92-source.json` and `mr92-source/` preserve the source. `mr93-installed.json`, `mr93-protected.json`, and `mr93-source-seal.json` record final state. No commit, push, SteamVR version change, runtime preference change or KAT setting change.

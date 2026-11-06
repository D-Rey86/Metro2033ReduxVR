# Reflection investigation paused - November 2, 2026

Dustin explicitly requested a pause. Do not resume until he says to.

All owned games, SteamVR processes and observers are closed. No diagnostic
watcher remains armed. Steam retains MR41, unchanged, with manual reload enabled;
isolated Legacy retains MR39. The earlier KAT suspension was restored and must
not be resumed again. This followup did not suspend KAT or change rendering code,
builds or graphics settings. All 63 fresh protected hashes match.

Dustin cannot keep the headset awake without wearing it and will NOT wear it
through multiple tests. Do not require an awake headset or request repeated
physical tests for independent investigation. His latest reflection suggestion
is a hypothesis, not proof or an instruction to disable effects.

Actual Steam launch PID 41112 measured native `r_quality_level=1` at supported
Legacy RVA `0xd037a8`. Steam's separate Remote Storage `user.cfg` says 3 but is
dated October 28; that value was not active in this measured launch. No file was
changed to make them agree. The read-only extended shader trace recorded
16,808,267 calls and 64 unique pixel shaders without either existing reflection
correction target. However, it remained in an abnormal title view. CUA Return
did not complete the requested transition, including after the already-approved
native focus restore. Do not claim a full intro-to-menu trace, normal VR visual
parity, or performance acceptance from this HMD-initialization-failed run.

A separate texture-only trial (game 58968, observer 41096) was prepared to inspect
the flare texture rather than infer its contents from the BC1 format. It was
still at the safe-mode startup prompt when the pause arrived. Its hook was armed
but captured zero matching draws/textures. This does not prove flares are absent.
The hook was unloaded and game closed without dismissing that prompt.

Ignored evidence is in `Builds/reflection-followup-20261102`: `before.json`
(63 files, including Steam Remote Storage), `actual-quality.json`,
`sequence-final.json`, `atlas-at-pause.json`, `pause-preservation.json`, and
`pause-receipt.json`. The recorded video and earlier image investigation remain
available. Ghost imagery and the original physical FPS cause are unresolved.

Steam MR41 DLL SHA256:
`2df4de088e3a4d30cebb0db1f791db565ed0f9ea4f8774103407e34e3cc0d402`.
No new fix or build was deployed in this followup.

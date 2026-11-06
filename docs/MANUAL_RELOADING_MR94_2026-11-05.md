# MR94 - Bastard grip corrected from physical headset evidence

Dustin corrected his report: the Bastard strip faces the wrong way. His video C:/Users/Dustin/Videos/2026-11-05 22-44-19.mp4 and the completed MR93 physical trace establish the mismatch. The trace is Builds/reload-third-followup-20261105/bastard-user-20261105-224154.jsonl (Steam PID 17172). Three insertions succeeded after wrist rotation. The observer finished and is not rearmed.

## Diagnosis and implementation

During the natural approach the strip's native X/Y axes were reversed relative to the socket while native Z, the cartridge direction, agreed. At trace-relative 15.26 seconds the insertion distance was 7.55 mm but orientation error was 170.90 degrees. The filmed final approach shows the same reversal before the successful wrist turn. MR94 reverses native X/Y, preserves bullet-tip direction and fits the far end into the hand so the strip extends toward the receiver. The unchanged socket correctly rejected the former orientation.

Translation and curls were fitted against native geometry and six-outfit hand meshes. The production C++ finger solver and source-float constants give 0.668 mm minimum triangle-to-content-hull clearance across 11,517 triangles and 5,809 vertices; thumb/index gaps 1.67/0.70 mm. The three-view geometry preview was inspected. An initial offline insertion-end pivot fit failed clearance; it was never applied to production or installed. The accepted far-end fit is v4.

The only production change is the Bastard transform/curls in ManualReloadGrip.h. No changes to other weapons, snap tolerance, input gates, rendering, accounting, settings or calibration. No new per-frame work or GPU-specific behavior.

## Verification and limits

Both Release builds (feature enabled/disabled, harness disabled) and all 86 C++ suites passed. A new C++ regression replays actual recorded hand/socket transforms at trace-relative 14.151 seconds. MR93 rejects them; MR94 passes the unchanged 6 cm / 60 degree snap at 7.98 mm / 4.93 degrees. Replay passes at 0.5, 1 and 2 tracking scales, rejecting a distant corrected strip. The first test's exact extreme-scale endpoints were replaced by interior scales because captured floating-point matrices slightly exceed/fall below unit scale; no production guard changed. Existing pickup, free carrying, removal, charging, drops and other-gun suites pass.

Geometry and recorded-pose checks are not live headset acceptance. Dustin explicitly owns gameplay testing. No game, runtime or desktop app was launched this turn. Preserve his later session; no extra simulator acceptance loop.

## Installation and recovery

MR94 installed/enabled in Steam primary and isolated Legacy. DLL and canonical launcher pin: 05606856c61d7c68ef40d0535668350359f1ad3bdaf224c92a221f37a705babf. All 31 current protected settings/save entries match the fresh baseline, which includes the completed user test's saves. Never restore older tasks' saves.

Evidence and rollback: Builds/reload-bastard-grip-20261105. See baseline.json, mr93-backup/, mr93-source/, bastard-fit-v4.json, captured-replay.json, regression-source-record.json, cpp-tests-final.log, both build results, mr94-installed.json, mr94-protected.json and mr94-source-seal.json. Changed source: grip, regression test and closeout docs only. No commit or publication.

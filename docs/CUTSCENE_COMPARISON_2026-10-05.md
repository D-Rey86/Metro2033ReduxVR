# Chapter-opening cutscene diagnosis

Historical observation report. The later native trace corrects the field names
below; see [current contract and candidate status](CUTSCENE_OWNERSHIP_2026-10-05.md).

All seven requested chapter openings were inspected in an isolated SteamVR
simulation on October 4-5, 2026. No behavioral cutscene fix was installed.
The user-verified AC0992 laser build is restored as the accepted baseline.

## Findings

| Opening | Captured behavior and owning code |
| --- | --- |
| Tower / Prologue at the beginning of the game | Authored ladder hand and forced pitch observed. Exact camera and viewmodel effector signals are asserted during the scripted interval. The 21,252 viewmodel family and 17,784 world-pass family are submitted. The world-pass family does not enter the gameplay sleeve split. |
| Armory | Authored hand remains connected to its sleeve during the crawl/climb; controller hands return afterward. The 12,132 family is submitted. Player modes `(1,1)` coincide with a closed native look gate, so the generic complete native draw is preserved. |
| Trolley Combat | Connected animated hands/sleeves and authored camera observed during capture, including the prisoner's raised hand. The 21,762 family is submitted. Player modes `(1,1)` and a closed look gate preserve the native draw. The capture ends during the rescue sequence, not after a complete gameplay return. |
| Riga | Controller hands remain in front of the table during the opening. Scripted hand ownership is asserted, with nonnull `+F78`, sentinel `+F90=FFFF`, and player modes `(1,1)`, while native look is allowed and the mod's scripted camera gate stays off. The submitted 12,132 viewmodel is consequently routed to controller hands rather than the complete native route. |
| Front Line | The scripted interval lasts approximately 30 seconds in the capture. The same explicit owner/sentinel and `(1,1)` state is present while native look remains allowed. Hand ownership is true, camera ownership is false, and the submitted 21,762 viewmodel therefore takes the gameplay hand path. Ordinary control follows the interval. |
| Church / Driving to Sparta | The viewmodel is the exact 17,784 family, unlike the opening Tower's world-pass use. The late-game classifier forces this family through the controller hand/sleeve split and explicitly excludes it from complete native viewmodel preservation. Player performance remains asserted while look is allowed; the explicit owner also appears near the exit/jump handoff. |
| Black Station | During the initial approximately 1.8 seconds, player modes `(1,1)` already assert scripted hands but native look is allowed, keeping the camera gate off and the controller route active. The camera gate then engages and the native complete route becomes eligible. A second capture confirms that the 21,762 viewmodel passes the exact post-clothing geometry check. This establishes an initial ownership delay, not proof that it explains every possible interpretation of the user's "hands are wrong" report. A brief symptom clarification was requested. |

The later, final Tower chapter was initially loaded before the user clarified
which Tower was intended. Its observations are retained separately; it is not
substituted for the opening Tower reference above.

## Shared causes and limits

`VRPose::ScriptedHandPerformanceActive()` recognizes player performance independently
of camera ownership. `ScriptedPlayerCameraOwnerActive()` additionally requires
Metro's native look predicate to reject look. Native look acceptance does not imply
that the player's hands are free of scripted animation: Riga, Front Line and Black
Station's initial interval are measured counterexamples.

`HackerContext::DrawIndexedInstanced()` requires scripted camera ownership as well
as scripted hand ownership before preserving a generic native viewmodel. This
couples two distinct ownership decisions and explains controller takeover in those
measured intervals. It also unconditionally excludes the classified late 17,784
viewmodel family from this preservation route, explaining Church's sleeve split.
These are shared routing issues, not evidence of absent assets in each chapter.

Do not simply remove the camera gate or route every `(1,1)` state natively.
The September 7 town regression capture proved that `(1,1)` can persist during
ordinary town control with null explicit owner and zero sentinel. Removing the
native look distinction globally previously suppressed HMD/body controls there.
The September 9 prologue history also proves that the same 17,784 mesh identity
can have different render roles. Preserve those negative controls when designing
a shared fix. `+1850=0` alone was previously rejected as a stale ownership signal.

The diagnostic's attempted interpretation of the first word at `+F78` as a vtable
produced invalid module-relative values. That interpretation is discarded; the
pointer/sentinel values and actual routing flags remain valid observations.
Collected raw effector flags are observations, not newly established flag semantics.

The next implementation needs a validated ownership distinction for the authored
hand animation and camera independently, with cheap cached state shared by their
consumers. No chapter-name overrides, transform guesses, ownership timeout tuning,
or universal native-draw override were deployed. The explicit owner/sentinel is a
useful measured discriminator for Riga and Front Line, but its producer/consumer
contract and ordinary interaction controls must be checked before generalizing it.

## Evidence and recovery

Ignored local package: `Builds/cutscene-comparison-20261004/`.

- First capture: `cutscene-observe.bin`, 687,132 fixed records, including 90,154
  state samples and 596,978 draw records. Per-chapter summaries: `analysis.json`.
- Second capture: `cutscene-observe-run2.bin`; Riga and Black Station summaries and
  geometry classifications: `analysis-run2.json`.
- Both-eye compositor images and capture timestamps: `events.jsonl` and chapter
  image files. These are synthetic runtime observations, not physical-headset,
  matched-frame stereo, comfort or performance acceptance.
- The first Riga attempt stayed on its loading screen and is excluded as scene
  evidence. Computer-use capture timed out and activation failed. The game alone
  was restarted; Riga then loaded and was captured successfully.
- Diagnostic DLL/PDB/source snapshots: `diagnostic/` and `diagnostic2/`. Production
  source was restored byte-for-byte after each observational build.
- Normal Release was rebuilt after restoring source, with source timestamps
  advanced so MSBuild could not reuse the diagnostic objects. Binary checks verify
  the cutscene observer filename, helper symbol and package path are absent.
- Accepted installed DLL restored:
  `AC0992C99CAD40FB5A7BEB30BF1AFF4532FE3A197A8FA1807680AFCCEDFDA445`.
  Matching original PDB and `d3dx.ini` restored. Fresh `user.cfg` restored and the
  normal OpenVR registry verified unchanged. All 27 original save/profile files
  restored/verified; nine were changed during chapter loading.
- Metro and the owned private SteamVR processes were closed. No further runtime
  launch is required to read these captures. Cleanup receipt: `cleanup.json`.

No new release frame cost was introduced, and no cutscene fix or full-game visual
acceptance is claimed by this diagnosis. Keep AC0992 as the baseline for the next
measured implementation and use the three requested working openings as controls.
## Field-interpretation correction

The raw `(1,1)` values above are inventory-vector capacity and size, and `+F78`
is a shared look-target handle. Their earlier ownership interpretation is
superseded by [the traced native contract and candidate](CUTSCENE_OWNERSHIP_2026-10-05.md).
The historical captures remain valid; their field labels are not authoritative.

# Metro VR hand calibration and actual impacts

December 16, 2026 · `codex/unified-hand-calibration` · Steam Legacy **scope28 installed locally**. The chronological entries begin with scope16. See [installation and rollback](#installation-and-rollback) and [calibrated distances](#scope28-calibrated-distance-coverage) for the latest outcome. No GitHub release.

## Scope of the evidence

The [previous calibration tests](UNIFIED_HAND_CALIBRATION_2026-12-15.md) verified orientation, native spread and start position. Those checks did not measure actual hits. The previous nine-case runtime matrix establishes compatibility for the paths it exercised. The initial measurements used the isolated Steam OpenXR range. See the later tables for additional campaign and runtime checks. No physical headset or AMD impact coverage.

The Firing Range tests compare the saved file from trial 215043 with a clean profile using default hand fit. Both use the identical local renderer. The default comparison does not substitute for a run of a different release. Optics, magazines, stocks and other parts are represented by loadouts using the actual practice menu actions. Each trial reads back the selected in-game model, mounted part IDs and the game's current sighted flag. The selection covers individual menu entries in combinations. It does not enumerate the Cartesian product of all parts.

## How the measurements work

1. Capture the stereo view before a trigger event. Read the positions submitted by `ProjectVRReticle` and the game's actual per-eye projection and view. Check the visible yellow mark in the images. A stale reticle is excluded from visible evidence. Where the native UI omits the indicator, a separately sampled pre-trigger model direction is labeled explicitly.
2. For an active laser, use the player beam draw recorded before firing. Calculate where that rendered line meets the measured wall plane. This is the beam reference, not a claim that a bright dot is visible through every optic or overlay.
3. Observe Metro's own collision callback for the active player. Match game events to contacts by frame, origin and orientation, allowing for a final simulation step that starts partway through the flight. Keep separate entries for multiple projectiles. The measured location is the position on Metro's actual collision segment at the **reported hit distance**. A missing contact cannot be replaced by extrapolating a launch direction to the wall. Record nearer surfaces separately.
4. Compare each impact to the earlier aim reference at that surface, in game-world units. A measured wall contact is required for the wall comparison. Separately project the actual contact into each captured eye using that eye's offset. The range camera center is fixed, allowing a mismatched eye snapshot to be identified independently. The projection of a central-view hit can differ from the right-eye crosshair because the game draws an infinite-distance indicator. Inspect both eyes before and after. Keep first contacts separate from later events including spread and recoil.
5. The numeric results use centimeters. A difference is a measured separation in the game. There is no invented pass radius. A median near zero does not establish zero spread, exact physical alignment or a match for every event.

## Why two indicators can disagree

In `ThirdParty/3Dmigoto/DirectX11/HackerContext.cpp`, `ProjectVRReticle` draws the crosshair from direction only. The separately drawn player laser has a position as well as a direction. In `VRPose.cpp` the existing in-game hip correction calls `AlignTrackedHipOrigin` with a recent tracked beam only when the player is outside sighted mode. The sighted path keeps the existing game start. Those rules were already present in Beta 8. The previous isolated experiment that applied the hip change to sighted play made a centered sight worse. Do not deploy that rejected experiment.

## Trial notes

Local evidence is under `Builds/calibration-20261215` and `Builds/unified-20261215/impact`. Original stereo eyes are retained. Only identical side-by-side duplicates are eligible for removal after pixel comparison. The probe scripts run outside the mod.

- 000139 used the melee wrapper, which is inactive without that interaction. No hit claims rely on it.
- 000407 sampled the calibrated profile including nearby table collisions. A wall decal in 0x1 was inspected against the measured projection. Nearby geometry interfered with some cases, especially hip poses. Those are not clear-wall samples.
- 001315 repeated with a higher, unobstructed target. The simulator image request timed out while capturing 114x1. Retained the earlier complete samples. Personal campaign and settings audits passed. Trial 002112 continued the calibrated checks. Its first model was still moving during the initial attempt, so those table hits are excluded from the clear-wall comparison.

- 002328 repeated default fit. Trials 003057 and 003355 included longer waits after changing the active model, repeated the first and last affected cases, and tracked the separate Helsing path. The earlier 130x1 during a model change differed by about 32 cm from the pre-trigger point. The settled repeat replaces that transition in the table. This is not an assessment of accuracy during equip animations.
- The saved and default datasets use exactly the same 132 combinations of model, attachments and mode. Repeated 20–25 attempts with a changed view did not restore the missing crosshair on five Kalash 2012 configurations. The original views are kept for comparison.

## Results for the 66 loadouts

**Accuracy is not verified across all the requested cases.** The player can receive two different indications of where a hit should appear. Switching modes changes which of those indicators is closer to the contact. This happens on the same build with both the default and the saved hand fit.

All 14 range models and 93 individual part IDs appear in each profile. Both modes were exercised, including all 21 selectable laser configurations on 12 models. For the 61 loadouts using the regular callback, the simulator recorded 598 default and 600 calibrated contacts. All of those events matched a callback on the range wall. Event totals vary with the trigger interval. The remaining five loadouts use a separate path described below.

The following values are median first-contact distances in game centimeters, with the simulator about 4.2 m from the wall. They compare pre-trigger markers with the collision event at the actual depth. The table uses only views with a detected yellow crosshair in the right eye. The crosshair reference is its **central view direction**. Correct registration with that reference alone cannot establish alignment with a physical headset view, the center of a scope, a visible model, or either eye individually.

| Mode | Laser | Visible cases, default / saved | Crosshair, default / saved | Beam, default / saved |
|---|---|---:|---:|---:|
| Hip | Off | 37 / 36 | 2.91 / 3.57 | — |
| Hip | On | 15 / 15 | 31.64 / 30.87 | 3.38 / 1.34 |
| Sighted | Off | 38 / 39 | <0.01 / <0.01 | — |
| Sighted | On | 17 / 17 | <0.01 / <0.01 | 7.30 / 8.73 |

- For the calibrated red laser case 4x0, the first contact was 31.21 cm from the yellow marker and 1.21 cm from the beam. For 4x1 the contact was within 0.01 cm of the central reference and 8.90 cm from the beam. The green case 5x0 was 31.07 cm and 0.68 cm away respectively. For 5x1 the beam gap was 8.91 cm. The magnitude depends on the pose and target. The discrepancy is already present before loading the saved fit.
- Calibrated hip mode had individual first contacts up to 16.26 cm from the crosshair without a laser and up to 11.51 cm from the beam with one. The largest of those visible-reference cases were Tikhar. Sighted first contacts were within 1.1 mm of the central crosshair reference. Subsequent events can differ. No comparison here disables game spread.
- The calibrated Abzats 92x0 and 93x0 each produced two groups of nine. With unchanged simulator inputs, the rendered beam moved between groups. Event 9, the first event of the second group, was 72.76 and 73.00 cm from the initial beam and only 5.41 and 3.13 mm from the beam when the game emitted that event. Retain both distances. This does not by itself isolate the cause of the movement.
- On five Kalash 2012 loadouts only a model reference was available. Five further individual views per fit had a renderer reference without a confirmed right-eye yellow mark. Missing markers are labeled in the review and excluded from the visible table. The underlying collision events remain in the full data.
- Every Helsing configuration reached the wall and rebounded in both modes on both profiles. The motion trace measures the object position at its closest observed approach. There is no ordinary collision callback on this path. The object center is offset from the end of the object. Neither the center nor a projected trajectory can certify an exact surface contact. Those 20 traces are in a separate file.

## December 16 recording

Dustin supplied `VirtualDesktop.Android-20261216-055437-0.mp4` and attributed it to the last beta. The video alone does not identify the build, player settings or intended aim point. The video tool returned metadata but could not decode frames. A local decode covered all 1,676 frames from 0 to 27.921 seconds, ending at 27.936 seconds. The clip has variable frame intervals. Times use media timestamps. The audio envelope has five sharp peaks, about a quarter of a second after the corresponding visible flashes. Timing is taken from the images.

- The opening view moves from the already marked wall to the floor, then returns to the wall. The first new mark appears around 11.26 s above the bright patch. The player reaches toward it around 13–15 s. At about 15.96 s debris appears near the previous mark. A separate mark is visible by 18.72 s.
- After the model swap the two flashes near 22.22 and 24.23 s leave lower marks. The last view shows the upper and lower groups. No stable crosshair or unambiguous laser endpoint is visible at these moments. The flashlight patch alone cannot establish the intended aim. There is no second eye or controller telemetry. A difference between the two in-game models is plausible. Neither the player's exact complaint nor a specific offset can be recovered from this clip.

## Additional checks and candidate

The first comparison used only Steam OpenXR True Stereo. Additional runs on the installed DLL covered the remaining eight simulator cases with a subset of loadouts. These checks recorded actual contacts. All use isolated profiles and a simulated headset.

| Trial | Store | Runtime | Stereo | Dominant | Contact coverage |
|---|---|---|---|---|---|
| 003819 | Steam | OpenXR | AER | right | 20 of 20 on the range wall |
| 004031 | GOG | OpenXR | True Stereo | right | 20 of 20 on the range wall |
| 004424 | GOG | OpenXR | AER | right | 20 of 20 on the range wall |
| 004635 | Steam | OpenXR | True Stereo | left | 20 of 20 on the range wall |
| 005340 | Steam | SteamVR | True Stereo | right | 18 of 18 including other surfaces |
| 005625 | Steam | SteamVR | AER | right | 18 of 18 including other surfaces |
| 005909 | GOG | SteamVR | True Stereo | right | 18 of 18 including other surfaces |
| 010208 | GOG | SteamVR | AER | right | 18 of 18 including other surfaces |

The first left attempt 004248 timed out during menu input before the range. The repeat 004635 reached the range. Its raised pose entered sighted mode with the optic visibly outside the dominant eye. The beam gap for 4x1 in that pose was 42.27 cm. This cannot be interpreted as a centered optic test. SteamVR 1x0 and 4x0 hit different surfaces outside the straight wall. The subset checks used the same poses and read back the actual modes and geometry. Do not count them as direct distance comparisons with the OpenXR wall.

### Close-range reproduction

004835 found both requested close heights stayed in hip mode when the headset was tilted. 005153 aborted on a failed sighted-state assertion. The next run 010503 tracked the real mode directly and treated the two hip heights as a translation test, plus separate confirmed sighted poses. Other evidence includes the selected settings from the running menu. Near cover in this test is a booth and box at about 1 m. The wall in the recording is not the same geometry.

Holding rotation fixed and moving the visible suppressed Revolver vertically about 24 cm left the no-laser game start fixed. With a tracked laser the start moved 23.9 cm. Collision on/off, seated/standing and reticle on/off all showed the difference. The Kalash also showed the failure. The game models are a comparison pair, not a claim of an exact match to the second loadout in the clip. In 010503 the 400x1 event had no unambiguous contact match. This run reached the head bob change before its next menu call failed due to an unpadded option ID. 98 trigger states captured. The harness now uses three-digit IDs.

### Candidate boundary

The scope16 baseline is preserved under Builds/calibration-20261215/scope16 and changed source snapshots under Builds/unified-20261215/impact/source-scope16. No executable was replaced in the player install during this investigation. Scope17 was built from this branch after the user approved isolated verification. It reuses the model and joint read in NativeSupportGripRuntime.inl and the model-name cache in GunSightZero.inl. The mesh reference is paired with the current native hand draw in NativeWeaponPoseRuntime.inl. TrackedLaserOrigin.h shares the transverse alignment between this point and the existing laser reference. It keeps the depth of the original game start. No new world query, installation dependency or diagnostic logger was added. Tests in Tools/test_laser_attachment_space.cpp compare both calculations, including mirrored, shifted and scaled poses. The sighted state still uses the existing game behavior. Screen marker projection, native spread and the separate gamepad path are untouched.

### Isolated scope17 results

All 113 C++ tests, binary checks and 52 embedded reload pins passed. Steam OpenXR True Stereo right with the stored fit, 011631, recorded 524 ordinary contacts across 13 models and five separate Helsing releases. Trial 012124 recorded 164 contacts across 102 trigger states. The close Revolver and Kalash changed height correctly in hip mode. The sighted path still centers on the game marker, which can be a different point from the beam. In 101x1 and 201x1 the start shifted laterally relative to the beam by about one projected eye separation compared to 301x1 with identical hand pose. During the second-eye patch in HackerContext.cpp the view matrix can belong to the second eye while the cached offset still belongs to the primary eye. Reading either from a different thread in that window can produce the discrepancy. The test observer can also sample that window. For example 100x1 and 200x1 have the same actual start despite different observer views. Three later events in the continuous stream in 011631 retained the unshifted native start. Scope17 remains isolated and its affected sources are saved under Builds/unified-20261215/impact/source-scope17.

Trial 012637 on scope17 completed all 66 loadouts. The test paired 601 of 601 ordinary events with wall contacts. All 10 Helsing events have a separate motion record. The timing probe saw successful reference use on all 301 ordinary hip events in this run. It did not reproduce the three unshifted events from 011631. That earlier evidence remains a reason to test continuous fire on the next build.

### Scope18 timing isolation

Release DLL 6456D359A335DE52F3A5961B9E265120712F1EAB4B128C612583F71A8302102D. HackerContext.cpp and VRPose.h now publish the primary matrix and matching runtime eye offset together. NativeWeaponPoseRuntime.inl takes a copy of the reference point and basis while the existing affine lock covers the returned mount. VRPose.cpp passes the snapshot along the hip path for the normal player and the separate Helsing release, with no later read of the temporary stereo camera. TrackedLaserOrigin.h separates resolution from use. No extra scene query. No headset constants. Tests in Tools/test_laser_attachment_space.cpp exercise positive and negative offsets, loss of the reference, a singular camera, and publication of different data between resolution and use. An exact floating point equality in the first new test was replaced with a tolerance of 0.000001 game units after cancellation in the depth calculation. 896 coordinate checks and all 113 C++ tests then passed. The binary passed the release audit including all 52 reload resources.

Trial 013529 stopped before reaching the first test pose. The compiler inlined the former alignment helper. The external observer was changed to sample the caller and the same DLL was relaunched in 013727. The original settings and campaign files matched after the aborted run. The yellow overlay, reflex projection and sighted logic are unchanged. The yellow overlay is still a direction marker. In 013727 case 200x0 the actual collision was on the calibrated model reference to the displayed precision but 28.4 cm from the marker line at 1.26 m. A separate risk decision was requested for changing the hip overlay.

### Scope18 collision checks

The matched settings comparison 013727 used the reloaded physical right-hand fit in Steam OpenXR True Stereo. 102 trigger states, 164 ordinary events, 163 matches. The one unmatched case is 1000x0, seated, reticle off, collision off, suppressed Revolver on the wall. The one reported candidate contact diverged slightly more than the matching threshold and is excluded. Do not relax the threshold for it. All eight physical and cosmetic support poses reported an owned grip. Also checked reticle style, reticle edits, brightness, HUD size, head bob at 100 and 0, stereo separation setting at 63.5 and 64, and world scale at 1 and 1.05. The later menu changes were cumulative. In 101x1, 201x1 and 301x1 the aligned start was now within 1 mm across repeats.

Trial 014239 used the same DLL and saved profile at the booth and wall, with 70 trigger states. All 543 ordinary events paired to actual contacts, 313 hip and 230 sighted. Every hip event used a valid paired reference. The three continuous-fire fallbacks seen in 011631 did not recur. Five separate Helsing releases are excluded. The 38 no-laser hip first contacts with measurements on both 011044 and 014239 gave median distances from the rendered model line of 19.778 cm on scope16 and 0.580 cm on scope18. The largest remaining separation on that comparison was 8.508 cm. The corresponding game spread was 1.14 degrees at about 4.30 m. Contact positions are measured from the collision callback. A first-person pose can change before the trigger, particularly near the counter. Use the shot-time mount for these comparisons.

For 605x1 and 609x1 the observer read a temporary view. The before, after and at-event native camera vectors confirmed the stationary center. The observer uses the matching runtime eye only where head translation is zero and that independent camera agrees within 0.1 mm. It never picks an eye based on the outgoing direction or hit. The largest first sighted separation from the central line after that check was 0.0021 cm in 014239. That measures the game center, not where every physical optic was pointing. The yellow overlay and a physical model or laser can still disagree.

Open Builds/unified-20261215/impact/Before and after.html for 19 matched settings comparisons. All 152 file references checked. The viewer marks the first actual contact and nearest point on the pre-shot model, beam or center line. Pre-shot imagery can show an earlier pose. Unmarked later frames are available in both eyes. The older Impact review.html covers the previous DLL only. The external records are actual-<stamp>.csv, coverage-<stamp>.json and live-<stamp>.csv.

### Full attachment runs and repeat

Trial 014732 exercised all 66 loadouts with the saved fit across 14 models and 93 fitted menu entries, standing with collision and reticle on, one hip pose and one sighted pose per loadout. Checked 602/602 ordinary events (302 hip, 300 sighted), all 10 Helsing rebounds separately. The 61 ordinary sighted first contacts tracked the central game line within 0.0023 cm. The largest hip separation was 16.29 cm on Tikhar with 2.19 degrees of game dispersion. Do not conflate that with a controller calibration error or remove native spread.

015512 recorded 36/36 ordinary contacts. Six seated suppressed Revolver repeats of the unpaired condition all produced matched events. The earlier missing pair stays excluded. Physically walking back in the simulated range extended the measured distance to 5.91 m. 020015 repeated all 66 loadouts with collision and reticle off from that position. Every ordinary first event paired in both modes. The conservative matcher accepted 594/600 ordinary events. Five additional later contacts on a different material were 14.05–16.45 m from the viewer, past the original 8 m limit for identifying a flight segment. They each have a unique directional, transverse and timing match. Keep these separate from the matched count. The remaining unpaired event is 130x0 index 1, which has no corresponding collision report. All 10 Helsing releases rebounded.

### Helsing physics defect, present on both builds

The ordinary projectile callback does not cover Helsing. The read-only simulator observer now captures the game's existing PhysX contact callback. It guards the local scene table and game receiver and checks the contact structure against the game data. Raw contacts are under pairs<case> in bench.jsonl. The game can report contacts on both sides of a rotation, so the rebound center was an inadequate proxy. Use the first observed contact and keep it distinct from the rendered body center. The comparisons are px-015809.csv and px-021112.csv on scope18, and px-020910.csv on scope16. The callback experiment changes no physics settings.

On both builds the object rotated by about 35.6 degrees during the first measured portion of flight in the booth. From farther back it rotated about 67 degrees before reaching the wall, with first contacts roughly 21 cm away from the center path. In VRPose.cpp Hooked_HelsingArrowRelease the comment identifying physics slot 11 as position is incorrect. PhysicalThrowableNative.inl already identifies its destination as the angular velocity function. Across 10 cases in 020910 and 10 in 021112 the native request set zero angular velocity, then the game received the exact world position as a second rotation command. In 021112 the caller module was also recorded. The first call was from metro.exe, the second from d3d11.dll, both at slot 11 on the same object. The downstream body saw 39.41–39.45 radians/s further back and 40.93–41.00 in the booth. In all 10 scope18 cases the first resolved release point already matched the later position exactly. The raw controller-based origin in the separate Helsing sighted path is also different from the central sight line. Pending Dustin's decision before changing that physics behavior and testing rebound, pickup and cover. Do not change shared throwables or generic callbacks.

### Flight records, campaign checks and left-hand fit

Trials 021319 Steam OpenXR AER, 021531 GOG OpenXR True Stereo, 021758 Steam OpenXR True Stereo left, and 022007 GOG OpenXR AER each matched 18 ordinary events in 12 trigger states. A sighted flag alone cannot establish alignment. In 021758 the fixture put the left model too far left for the optic to be visible and the measured beam separation reached 41.4 cm. Keep this case as an off-center check. For 022643 and 022903 the simulator moved the controller horizontally using the measured eye and rendered model. Both matched 22/22 events in 14 states with the saved left fit. Readback confirmed originalLeftHandGuns off then on. The optic was visible in 022643 but still offset from the marker in several images. These runs establish contact coverage, without establishing perfect centering of the sight picture.

022226 paired 341/342 with the standard matcher. The missing 61x0 index 8 contact at 14.044 m followed three successive updates on frames 6157 to 6159. Each segment continued the path to within 0.1 mm and the final segment matched the actual callback on material 25. An 8 m limit on the distance to the beginning of the final segment had excluded it. The external impact-extended.py reports this separately and records five additional unique matches in 020015. Keep extended-<trial>.json distinct from the original totals. All events on 130 in the repeat matched.

Campaign trial 022517 with saved fit 215043 used a Kalash 2012 with a reflex sight and beam. A chronological match in impact-campaign.py excludes contacts beyond the next trigger, outside 24 frames or the reported range, or inconsistent with the observed path. This supersedes the short-range matcher for campaign checks. Ten of 11 events matched out to 27.235 m. The first 0x0 event had no observed contact. At 19.013 m and 9.741 m the first sighted contacts projected within 0.55 and 1.08 pixels of the reflex centers respectively in both pre-trigger views at 704 × 754. The rendered beam differed by 9.74 and 10.19 cm. The first hip hit at 18.723 m was 1.47 cm from the beam and 29.40 cm from the direction-only marker. Campaign evidence is world-022517.csv and the two original eyes per pose.

### Scope18 final checks and a change in native group spacing

023123 repeated the eye-directed fixture with the saved right fit. All 22 events in 14 states matched. In the SteamVR comparison the two pre-trigger eye captures show the model below the image during the initial hip transition and the scope below the reticle at 1x1. These are transition checks, without an aligned sight picture. Ordinary contacts with the standard matcher and the separate extended matcher respectively were 21 + 3 in 023344 Steam True Stereo, 21 + 3 in 023641 Steam AER, 22 + 2 in 023937 GOG True Stereo and 21 + 3 in 024242 GOG AER. Each covered six loadouts in both modes. The extended records are unique subsequent contacts around 9.9 m on a different surface. All four used the saved fit. Private SteamVR closed. This completes the scope18 simulator matrix only.

The independent observer in impact-linked.py confirms 342/342 actual contacts in 022226 by following individual game segments and their object identities through the final collision. 341 agree with the original matches and one required three segments. The two 54-event continuous batches arrived 25–27 frames later and changed order. They are matched within the recorded batch using unique seed locations and directions in both directions, below 0.1 mm and 0.00001 vector difference, then by the final object and contact data. Do not assume array order. In campaign attempt 024550 the loadout observer read a null inventory pointer after the first nine contacts. The isolated profile audit passed. Added a null check to the external campaign observer and a readiness check before the next capture.

The new check compared positions within the group, including the native spread before the mod changed the start. The assertion that spread was preserved on scope18 only applied to the angular part. For example in 014732 61x0, the nine native starting positions extended 9.20 cm from the first. Scope18 reduced this to 2.36 cm by moving each to the same line. On the installed build, 001315 61x0 retained 11.05 cm of 11.05 cm in that separate sample. The sighted multi-event path already preserved positional spread. The existing laser behavior on the baseline also collapses the transverse distribution, so treat its behavior separately from the new model-only regression.

### Scope19 isolated revision

Saved source-scope18 before changes. Scope19 F31DE5251944FFB847EC2D920C19AB2BBE31168B7A018B676C707F1C7BB6EE0E preserves the incoming positional distribution on the new model-only path. In TrackedLaserOrigin.h and NativeWeaponPoseRuntime.inl the model displacement uses the inverse linear part of the paired view. Camera translation and the runtime eye offset cancel between the model point and view center. VRPose.cpp applies this same transverse displacement to each member of an ordinary no-laser group, leaving depth, native direction processing, the existing laser and sighted paths, and the separate Helsing release alone. No group counters, timers, queries or additional locks. Tools/test_laser_attachment_space.cpp now tests spacing across camera translations, world scales, reflections and eye offsets and checks the unchanged absolute path. All 113 C++ tests passed with 1,634 coordinate checks. Binary checks passed including all 52 reload resources. The isolated game checks are in progress.

### Scope19 initial runtime evidence

Steam OpenXR True Stereo, NVIDIA, saved fit. Trial 024807 repeated from the rear of the range with collision and HUD marker off. All 26 first events paired across 13 loadouts. Of 248 events, 246 matched using the original method, plus 54x0 on a farther surface at 14.07 m. The independent step observer matched the same 247. In 130x0 event 7 the game processed an exact first segment but reported only 53 contacts for 54 events. Do not count that event as a hit. The two nine-member no-laser groups 60x0 and 61x0 retained 11.9221 and 12.6718 cm respectively from first to farthest start. No-laser first starts were within 0.005 mm of the model reference in this stationary trial. The unchanged tracked-laser group in 63x0 still narrows, as on the installed build. No change to that existing behavior was tested.

025153 Dead City door matched nine hip and nine sighted events to the nearby door on material 36, all via exact game segment identity. The first two requested poses had valid equipment. The next two did not and were skipped. This is near-cover evidence. Do not use the sighted flag here as proof of a centered sight. 025336 Dead City car reported an empty inventory slot for all four triggers and no events. The next car check uses the isolated game's own reload and cycle inputs. The named saves and player settings audited unchanged.

025504 surface recorded all 12 contacts by following one to four segments per event to the first collision. The first sighted contacts at 18.952 m and 9.714 m projected 0.55 and 1.08 pixels from the rendered reflex centers in each eye, with the right-eye lens visible. The beam was 9.81 and 10.20 cm from those contacts. First hip contacts at 27.188 m and 19.069 m differed from the beam by 11.35 and 9.52 cm respectively. The campaign observer now uses the object links for simultaneous events, because an earlier timing-only filter discarded siblings in the same frame. Use linked-<trial>.csv, world-<trial>.csv and projection-<trial>.csv. No desktop or physical headset result is inferred.

For storage, transparent Windows compression was applied to 197 archived duplicate test DLLs after confirming identical uncompressed copies and hashes. 430,328,320 bytes recovered. Earlier duplicate temporary runtime extracts recovered 886,150,800 bytes. Receipts are in duplicate-fixtures.jsonl and transparent-temp-compression.jsonl. The installer, active files and rollback were excluded.

### Paired tests of scope19 with the default and saved fits

Trials 030453 default and 025631 with fit 215043 used Steam OpenXR True Stereo right. The exact selected attachment arrays, model IDs and active modes matched in all 132 trigger states. Every one of 93 individual menu entries was fitted at least once. Both the event matcher and the step/object observer gave the same 599 actual contact coordinates in each run. Each includes 300 hip and 299 sighted events. The 10 separate Helsing releases per run rebounded. Those are excluded from this table and Helsing remains open.

Counts are matched hip / sighted events. The last four columns are maximum first-contact separations in cm across the listed loadouts at approximately 4.2–4.3 m. Hip uses the live beam or model reference. Sighted uses the game center line. Those measurements cannot establish optic centering in every loadout. Values near zero include rounding. Native dispersion varies between trials.

| Game model | Loadouts | With laser | Default counts | Saved counts | Default hip | Default sighted | Saved hip | Saved sighted |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| KALASH | 6 | 2 | 12 / 12 | 12 / 12 | 6.72 | 0.0008 | 7.30 | 0.0008 |
| AKSU | 5 | 1 | 10 / 10 | 10 / 10 | 8.47 | 0.0007 | 6.69 | 0.0009 |
| KALASH 2012 | 6 | 2 | 18 / 18 | 18 / 18 | 3.07 | 0.0005 | 6.42 | 0.0005 |
| VSV | 6 | 2 | 12 / 12 | 12 / 12 | 5.47 | 0.0006 | 8.34 | 0.0007 |
| BASTARD | 6 | 2 | 12 / 12 | 12 / 12 | 4.60 | 0.0008 | 5.04 | 0.0007 |
| REVOLVER | 6 | 2 | 6 / 6 | 6 / 6 | 4.08 | 0.0030 | 8.42 | 0.0046 |
| DUPLET | 4 | 1 | 54 / 54 | 54 / 54 | 0.00 | 0.0005 | 0.00 | 0.0005 |
| SHAMBLER | 4 | 1 | 36 / 36 | 36 / 36 | 0.00 | 0.0006 | 0.00 | 0.0006 |
| BIGUN | 1 | 0 | 9 / 9 | 9 / 9 | 0.00 | 0.0005 | 0.00 | 0.0006 |
| ABZATS | 4 | 2 | 63 / 63 | 63 / 63 | 0.00 | 0.0006 | 0.00 | 0.0006 |
| TIKHAR | 6 | 2 | 8 / 7 | 8 / 7 | 15.06 | 0.0008 | 18.24 | 0.0008 |
| HELLBREATH | 6 | 2 | 6 / 6 | 6 / 6 | 4.51 | 0.0007 | 5.71 | 0.0007 |
| FLAMETHROWER | 1 | 0 | 54 / 54 | 54 / 54 | 0.01 | 0.0002 | 0.01 | 0.0002 |

The largest saved hip separation, Tikhar 101x0, included 2.4688° of measured dispersion. The hit was 0.0025 mm from the outgoing trajectory at contact. Independent replay of the original game angular offsets on all 600 hip events reproduced the outgoing deviations to within 0.00001°. The pre-existing 15° input guard rejected 35 of 300 default and 32 of 300 saved native camera deltas, including transient camera readings. In those cases the game uses the center direction. This was retained on both profiles. The test verifies compatibility with that rule. It does not establish that the native random distribution is identical every time. See impact-table19.py, impact-review19.py and impact-spread19.py and their corresponding local reports.

### Scope19 runtime matrix and optic checks

All of the following isolated runs used F31DE525 on the RTX 5070 Ti. The audit checks the build hash, active executable, runtime, render mode, dominance, controls, readback of the saved hand profile, session mute and unchanged player files. Coverage differs by fixture. No physical headset or AMD acceptance result.

| Store | Runtime | Mode | Hand | Trial | Ordinary contacts |
|---|---|---|---|---|---|
| Steam | OpenXR | True Stereo | right | 025631 | 599/599 |
| Steam | OpenXR | AER | right | 032619 | 40/40 |
| GOG | OpenXR | True Stereo | right | 032847 | 40/40 with HUD crosshair off |
| GOG | OpenXR | AER | right | 033132 | 40/40 |
| Steam | OpenXR | True Stereo | left | 033410 | 40/40 mirrored |
| Steam | OpenXR | True Stereo | left | 033638 | 40/40 original models with HUD crosshair off |
| Steam | SteamVR | True Stereo | right | 031317 | 42/42 including a transition |
| Steam | SteamVR | AER | right | 031623 | 42/42 including a transition |
| GOG | SteamVR | True Stereo | right | 031928 | 48/48 including a transition and a repeat |
| GOG | SteamVR | AER | right | 032251 | 48/48 including a transition and a repeat |

In the five OpenXR subsets the simulator operator used the previous simultaneous eye captures, runtime eye offsets and projection matrices to move the controller until the reflex sight was visible to the dominant eye. For cases 2x1, 4x1, 52x1 and 54x1 this checks the Kalash and Revolver with and without a laser at about 4.25 m. The first contacts project less than 0.01 px away vertically from the reflex centers. Horizontal offsets are opposite in the two images, approximately 2.46 px in the asymmetric fixture and 2.72 px in the symmetric fixture. The sight reference is at optical infinity and the wall is finite. Inspected the lens and both eyes. The central hit can still differ from the physical attachment beam by 5.00 cm for the right Revolver and 9.04 cm for the right Kalash. The left configurations showed 4.28–4.29 and 8.14–9.94 cm respectively. The yellow overlay did not cause the beam discrepancy. Asked for a decision before any sighted beam display change.

In the SteamVR subset the first 0x0 pre-trigger capture was still transitioning out of the raised pose. The recorded game event was hip mode and a nearby surface was hit. The first 0x1 was also unsettled. The other six loadouts reached the intended modes. Two independent matchers agreed on all 180 coordinates. In both GOG repeats 900x0 and 900x1 the game restored the attached laser and reflex when returning to the first model. A separate unmodified stock-only check is needed for the first pair. The simulator uses the measured difference between its own SteamVR and OpenXR controller charts only for its scripted movements. Nothing in the game DLL depends on that fixture.

### Scope19 stock transitions, distance and the reported pitch

SteamVR stock-only repeats on Steam True Stereo 033910, Steam AER 034127, GOG True Stereo 034342 and GOG AER 034607 reached the requested hip and raised states. Selected a different model first and returned through the range menu. All four reported stock parts [0], with both eye views inspected and 6/6 actual contacts matched in each. This resolves the setup ambiguity for the first model above. The private SteamVR session ended.

Steam OpenXR True Stereo 034835 used the isolated saved right pitch of −23° with all other corrections zero. The live menu read back −23.0°. All 136 contacts in 88 states were matched, 92 hip and 44 sighted. With collision off, the suppressed Revolver 200x0 hit 1.12 cm from its model reference at 1.286 m, 29.41 cm away from the yellow guide. Native deviation was 0.514°. Sighted 700x1 was within 0.001 cm of the central reference at 1.018 m. One seated event 1000x0 had a 9.64 mm flight residual. In 035619 with extra step recording the same case followed its path, but 2100x0 changed between submission and the first game step. Only 33 of 34 could be linked. Investigate the native local-to-world conversion during motion before signing off.

In the Dead City car setup 035318 the game began empty. The initial press during reload did not fire. The 27 subsequent projectiles reached actual contacts after 5–12 steps, out to 37.279 m. Two contacts at 21.673 and 20.72 m were 1.16 and 1.05 cm off the center line. Door run 035451 had 9 contacts before a missing mesh interrupted the observer. Repeat with a null check. The step matcher now reserves each unique initial segment before following any sibling through later steps. It rechecked 15 trials from 024807 through 035619. Every paired range coordinate agreed within 0.01 mm with the independent result. Neither unresolved event was counted.

Stock depth run 035902 used the saved fit 215043. Both methods located all 541 ordinary hits in 70 states, including a later contact at 13.4 m. Separate Helsing events were excluded. For the 38 comparable initial no-laser hip impacts with 011044, median distance to the model line fell from 19.778 cm to 0.478 cm. Close Revolver 105x0 fell from 29.42 cm to under 0.01 cm. The largest candidate separation was 21.994 cm on the Tikhar. The input and output angular departures both measured 2.95016°. This is game dispersion and the mod does not remove it.

The duplicate-fixtures receipt now includes 337 transparently compressed test files with 1,011,793,920 bytes saved in total. Later batches include archived duplicate copies also compressed after byte verification. No live or rollback files were changed.

### Settings and cover repeats

040356 completed 102 states with saved fit 215043, including both support modes, collision, seated mode, HUD options, head bob, stereo separation and scale. The first matcher accepted 164 contacts. The stricter step matcher agreed on 163, excluding 1000x0 where the start moved 0.917 mm and the final lateral difference was 8.682 mm. The changing hand animation is also visible in the earlier baseline 010503 at 400x1. Do not use the accepted count to claim zero deviations.

The local comparison in Builds/unified-20261215/impact/Scope19 comparison.html contains 19 matched settings pairs. All 152 eye image links were checked. The pre-trigger projection for the first pair gives 28.41 cm on scope16 and 1.06 cm on scope19. It includes motion between the capture and the trigger.

Dead City door 040911 with collision disabled matched all 18 events to the door, material 36. The first hip contact was 1.315 m away and the first sighted contact was 1.288 m away. Both were within 0.001 cm of their respective reference lines. The sighted beam was still 10.73 cm from the hit. The same surface stopped the projectiles in 025153 with collision on. Inspected both views before the two triggers and after the raised group.

### Dead City and elevated fixture

041035 began the Dead City car sequence with a full normal reload and collision disabled. Both raised nine-member groups and the lower hip group reached surfaces, with 27/27 matched. Group leaders were at 21.673, 20.720 and 22.164 m with gaps of 1.159, 1.037 and 1.223 cm. The two raised beam gaps were 9.597 and 10.066 cm. Only two members of the upward group hit geometry. The other seven each had 70 consecutive simulation steps with last observed starts at 199.86–199.89 m against a game range field of 200. The extended observer follows exact successors beyond 24 frames, retaining the original limit for the initial match. No impact was assigned to those seven.

041210 elevated the simulator head and hand together. All 50 states were actually hip, including 25 intended raised poses that left the gesture's height window. The second set does not constitute sighted coverage. Both methods agreed on 285/293 events, including all 50 leaders. The remaining eight were continuous Flame events. In a supplementary analysis, the engine's vertical drop exceeded the original directional filter. Checked unique predecessors, continuation within 0.1 mm, unchanged horizontal orientation, decreasing vertical component and the original hit identity. Two further contacts at 10.609 and 9.935 m were verified. The six others ended their recorded paths at 11.37–11.91 m without a contact. The earlier unmatched Flame in 024807 also continued to 11.37 m. These had a 12 m range field. Keep no-contact cases separate. See impact-extendedtracks19.py and impact-verticaltracks19.py under Builds/calibration-20261215.

### Exact transition evidence at −23°

The external test observer in impact-scope19options23trace.py recorded what Metro received, the output of its own game-object constructor, the input and output of the next local-to-world conversion, the first game simulation step and the final contact. impact-conversion19.py pairs the raw local vectors and then verifies the world coordinates, same owner, game object identity and surface hit. No game values are changed by those observers.

In 041804 the normal first-step matcher confirmed 47/48. The additional observer recovered the last contact. In 2100x0 Metro received the submitted values unchanged at frame 7894. Both displayed hands were visible, with the right model turned sharply up despite the same controller command as 1000x0. The game held two rounds before the trigger and one after it. The matching local record converted to world coordinates at 7895, moving the start 54.721 mm and rotating the direction 2.718°. The material 69 wall hit missed the submitted path by 149.806 mm and lay on the converted path. All other contact residuals were under 0.033 mm. This is a measured miss. Do not count recovery of the contact as success.

042114 used normal simulated X reloads and allowed five seconds before the next pose. All 48 were matched independently, 28 hip and 20 sighted. Maximum initial-path residual was 0.033 mm. The sharp animation did not occur at the trigger in that replay. Its changed timing does not establish that refilling caused the original behavior. A separate decision was requested before changing the game conversion step, which also serves other interactions.

### Close and farther laser sweeps

042458 exercised all 19 selectable lasers on the 11 models using the standard contact callback. All 129 impacts had matching coordinates in both methods, 63 hip and 66 sighted. The other two laser choices belong to Helsing. The Revolver produced hip hits 0.67 and 1.22 cm from the beam at about 1.26 m. The two game-sighted hits were within 0.001 cm of center and 5.37 cm from the respective beams at 1.003 m. Viewed all four pre-trigger pairs. The game gesture and actual alignment through an optic are distinct checks. Abzats and one Hellbreath setup had a raised model near the counter and reached farther surfaces.

042831 backed away in the simulator with collision and the HUD indicator disabled. 32 configurations, all 64 hip and sighted inputs reached the expected modes. Matched all 332 contacts using both methods. 323 were immediate, seven took two updates and two took four. Three beyond the initial window were at 16.42, 16.39 and 14.10 m. The farthest first hip shot included 0.661° dispersion and landed 18.95 cm from the line. Do not infer zero spread or uniform coverage at those distances. No additional game code was introduced for these probes.

Transparent compression saved another 58,517,132 bytes on 26 finished large simulator logs. Confirmed unchanged hashes. Receipt in compressed-trials.jsonl.

### Model coverage and motion controls

043439 repeated the exact 48-state diagnostic sequence on the isolated, hash-matched installed scope16 DLL. Its 2100x0 was visibly rotated in both eyes. Frame 7850 to 7851 changed the game-space start by 54.920 mm and the angle by 2.868°. Its material 69 first contact was 159.044 mm off the requested path, on the converted path. All 47 other deviations were under 0.042 mm. The same defect existed before the isolated changes. It was observed in a simulator with externally replenished inventory and has not been demonstrated during a normal player reload.

044010 toggled collision, seated mode and laser presence with the −23° fit, HUD off and normal reloads. Both modes and both directions of simulated motion were exercised in every combination. All 32 triggers occurred between the first and last of 11 controller samples across 6 cm and 3.3°. The model transform changed in every sweep. All 32 had matched contacts with a maximum initial-path residual of 0.040 mm. This exercise does not replicate a sudden game-driven pose change within one frame.

044335 repeated Abzats and Hellbreath, stock and each laser, with collision disabled in the near setup. All 60 contacts matched. Initial raised contacts were at 0.994 m, and initial hip contacts were at 1.237–1.270 m. Viewed both eyes on 600x1 and 605x1.

#### Measured first-contact distances in meters

Each cell shows the shortest and longest actual first contact in selected calibrated range runs. Without and with refer to a laser attachment. The columns use Metro's state on the actual event. These are discrete samples, including spread, not accuracy tolerances or a continuous interval. A dash means there is no laser choice. Helsing uses a separate simulation described above. The individual contact coordinates and errors are in the linked and verified CSVs. The range summary uses first-contacts19.csv from trials 025631 035902 040356 024807 042458 042831 042114 041210 044335 044010 043748.

| In-game model | Hip without | Sighted without | Hip with | Sighted with |
|---|---:|---:|---:|---:|
| KALASH | 0.99–5.89 | 1.00–5.88 | 0.99–5.89 | 1.00–5.88 |
| AKSU | 0.99–5.89 | 1.01–5.88 | 1.27–16.42 | 1.01–5.88 |
| KALASH 2012 | 1.01–5.89 | 1.00–5.87 | 1.25–5.88 | 1.00–5.89 |
| VSV | 1.00–5.88 | 1.00–5.88 | 1.25–5.89 | 1.00–5.88 |
| BASTARD | 1.00–5.88 | 1.01–5.88 | 1.26–5.89 | 1.01–5.88 |
| REVOLVER | 0.99–5.90 | 1.00–5.88 | 0.99–14.07 | 1.00–5.88 |
| DUPLET | 0.99–5.90 | 0.99–5.89 | 1.25–5.89 | 0.99–5.89 |
| SHAMBLER | 1.00–5.89 | 1.01–5.88 | 1.25–5.88 | 1.01–5.88 |
| BIGUN | 1.02–5.89 | 0.99–5.89 | — | — |
| ABZATS | 1.25–5.88 | 0.99–6.51 | 1.24–5.87 | 0.99–7.90 |
| TIKHAR | 1.00–9.84 | 0.99–5.89 | 1.25–5.90 | 0.99–5.89 |
| HELLBREATH | 1.05–5.89 | 0.99–5.89 | 1.06–5.88 | 0.99–5.89 |
| FLAMETHROWER | 1.58–5.86 | 0.99–5.89 | — | — |

### Centered reflex views and the rendered beam

043748 supplied both eye captures for the remaining seven models with selectable reflex or compact reflex sights. All 20 projectiles produced matched surface contacts. Read the lens boundaries in both eyes, triangulate with the actual projection and stereo separation of that capture, then use these measurements to position only the simulator controller in the next run. No headset constants or lens adjustments were added to the mod.

044548 used the same profile and camera with the yellow overlay disabled. Checked the two views for each of 19 configurations across AKSU, Kalash 2012, VSV, Bastard, Shambler, Tikhar and Hellbreath. Each was tested without a laser and with each of its selectable laser colors. Both methods agreed on 49/49 actual contacts. The dominant-eye images show the red dot or ring within the lens. Red pixels independently verified at the reference in all 19 images. The recorded first contacts were 4.245–4.253 m away. In each case vertical projection disagreement was below 0.001 px. The horizontal offsets due to parallax were about 2.46 px in opposite directions. The live beam differed from those sighted first contacts by 6.69 cm on AKSU, 10.46 on Kalash 2012, 8.22–8.23 on VSV, 6.84 on Bastard, 10.00 on Shambler, 11.93 on Tikhar and 12.20 on Hellbreath. Combined with the earlier Kalash and Revolver checks, this covers every model with a selectable reflex sight. It does not clear the beam defect.

### Zoom state at the trigger

The scope observer resolves the requested magnification, proximity and aim flags from the scope19 PDB. It reads them before the trigger and again during it. The actual event carries a separate aim flag. The range overlays were disabled. In 045033 all 75 contacts were paired across 34 states. The 14 2× cases read 1744 on the engine scale, all 18 night-vision cases read 1000 and both 4× cases read 1000. Equipping the latter did not engage magnification at this pose.

For 045524 the simulator used the measured stereo aperture positions from 045033 to place the left eye behind the optic with right-handed controls. Inspected the two eyes for the nine night-vision entries and eight magnified entries outside Helsing. Both methods agreed on all 75 contacts. There were 73 sighted events and two hip events. The night-vision lenses appeared green. Eight of the fourteen 2× states were magnified. For the other six, 050008 first entered the scope gesture then moved to the lens. All six now read 1744 before and during the trigger. Ten contacts on those six cases paired. The two remaining 4× cases in 050008 were hip when fired. Their later reading of 3488 must not be counted as sighted evidence. See zoom-*.csv. The reference here is an independent projection of the model axis. The comparison does not measure the center pixel of every etched or magnified texture.

### Confirmed 4× mismatch and current hold

Clarification on the scope state above. The requested scale flag indicates gesture activation. PipScope.h applies the lens-specific magnification to the glass independently. A reading of 1000 is not proof of an unmagnified lens. The additional acceptance check requires the 3488 request and an actual sighted event, plus an independent measurement of where the rendered ring points.

050335 reached 3488 before and during both triggers. It confirmed two sighted wall contacts at 4.253 m, with and without a laser. The first-person view was through the left lens in the right-dominant fixture. The scope ring appeared to the left of the center used by the shot. A direct game-axis comparison alone had scored both within 0.001 cm. Those results fail the visible optic check.

050725 repeated with the saved fit. The external observer used the same HUD resource and one-bone transform as ReadHellbreathScopeEye, combining the view correction, actual view, model transform and native mount. The shader projects local +Z as the optical reference. Independently located the visible ring from the enclosed bright region in the submitted left eye. Its center agreed with the optical projection within 0.18 px. Both observed surface contacts were 4.253 m away. They missed the center-camera line through the rendered optic by 16.855 cm without a laser and 16.837 cm with one. Relative to the left eye the gaps were 19.880 and 19.862 cm. The magnified coordinates in scope4-*.csv are an extrapolation of the shader mapping, outside the visible lens. They are not visible decals.

051033 used the default profile and repositioned the isolated simulator hand from measured changes in lens position to center the aperture. Both actual contacts occurred at 4.248 m. Ring-center pixel checks agreed within 0.22 px. The corresponding center-camera gaps were 16.836 and 16.818 cm. With and without the saved calibration the directions differ by 2.271° without the laser and 2.269° with it. Calibration does not explain this mismatch. GunSightZeroTable.h documents a December 11 rollback of a previous Hellbreath adjustment based solely on the overlay. Do not restore that adjustment on these results. The requested decision is limited to testing a reversible 4× correction with real contact and ring checks. The external scripts are impact-glass-check.py and impact-ring19.py. No observer is embedded in the candidate.

### Status at 05:13 local

The no-laser hip change is isolated on codex/unified-hand-calibration at 8c752d5 with local edits. No installation, commit or publication. The five pending regression decisions concern the hip marker, the sighted beam, Helsing rotation, the one-frame animated change and the Hellbreath 4× discrepancy. Keep the installed build unchanged. For each approved change, save the isolated source and binary first, change one thing, and repeat its failing pair and affected settings and runtime checks. The results here cannot establish all distances, every configuration, a physical headset or AMD behavior.

The final installation check verified 358 files, 11 settings paths and two rollback files. The installed DLL remains B3F37C637A40AB8242E4AA25CA33EC741B192F013E1E2C90DEBF65BA1B4C2C79. The rollback DLL in Builds/calibration-20261215/installed-steam-B3F37C63-rollback remains B752525B871F9C975F04B367EFFFA37AC28F5B2A38E3F95A9A7D8574AD3BE81D. The isolated scope19 DLL hash is unchanged. No Metro or SteamVR process remained. The finished-trial compression receipt now lists 31 verified logs, 62,656,586 bytes recovered. D had 3.65 GB free and C had 44.7 GB free. Check capacity before further captures.

### Follow-up authorization and recovery

Dustin authorized fixing all five outstanding issues and asked for easy rollback. Keep the game installation at B3F37C63 until the candidate passes. The exact pre-change source files and binary are in Builds/unified-20261215/impact/source-scope19. Scope20 (4391B1FC425072705DFDCB02FE433FAAB64C3DDBDEDCA76C2585F85B3037BE7A) removes only the second write of a position vector to the game's simulated angular velocity in VRPose.cpp. Isolated contact test in progress. Preserve the prior installation and its earlier Beta 8 rollback separately.

### Isolated rotation results and recovery preflight

072814 ran the 5 Helsing attachment states with fit 215043 in both modes on Steam OpenXR True Stereo. The earlier comparison picked the sample with minimum X, which sometimes followed a slide down the wall. first20.py instead pairs the first contact in engine time with a nearby body sample within three frames. All ten yielded a contact. Before and after ledgers are contacts-px-021112.csv and contacts-px-072814.csv. Maximum in-flight tilt declined from 67.32 to 0.13 degrees. First contact distance from the launch line fell from 21.11–21.49 cm to 0.87–1.13 cm. The remaining sighted discrepancy to the center-camera line was 13.40–13.73 cm. The raw controller origin was offset from the sighted line even before simulation.

Saved source-scope20 and reverse-checked scope19-to-20.patch. Scope21 E5A05F250E91A5918A53A78B466B6AD0962E833F710CF0436C567670F9120997 tests only the sighted case by projecting onto the camera line at the same forward depth. The deployment helper now pins the scope16 pair and validates all 358 installed files. Verify mode passed without installing. The generated restore command checks both files and the installation receipt before restoring. Preserve user edits to settings and saves.

### Sighted Helsing retest and 4× lens comparison

073215 scope21 recorded ten first contacts with fit 215043. Every sighted launcher position was on the center line at the original forward depth. The first physics contacts were 0.85–0.92 cm from that line at roughly 4.25 m. Hip contacts were 0.87–1.95 cm from the tracked line. These measurements include native flight and contact shape. They do not establish accuracy at arbitrary ranges. The same scene and fit on scope20 measured a 13.40–13.73 cm sighted error.

The 050725 and 051033 lens records give the local +Z angles of −2.0014° and −1.9990° after removing the hand mount, with no appreciable pitch. Use the actual local bone basis from ReadHellbreathScopeEye only while the optic is active and current. No iron sight or hardcoded trim was changed. Scope22 EA47786159EF01F74D648CF26BA00D084F5E54C01E232FC0CB6EA1CC8620D59D tested this in 073508 and 073657. With and without laser, fitted and default, all four contacts were within 0.001 cm of the camera-center axis. The measured ring center and the projection agreed within 0.33 px. A 3.055–3.056 cm offset remained to the actual viewing eye, about 8.55 magnified pixels. Scope23 tests applying only the selected pupil offset for this active optic. Previous source pairs and reverse-checked patches remain in the impact folder.

Two earlier sessions' cold rendering data was transparently compressed with byte checks. Saved space by discarding only pixel-identical joined mirrors of earlier Beta 4 simulator runs where both source eyes were retained. See stereo205/duplicate-beta4-sim.jsonl.

### Lens pupil and rollback rehearsal

Scope23 FD33FE0247E692481CB25B09A0E948C2BCE60F880B57853FE5AAB30B015B63A1, trial 074006. Both left-eye 4× results with saved calibration, with and without the laser, placed the surface contact within 0.001 cm of the independent left-eye line. Projected center to measured ring was 0.174 and 0.446 px. The old center-of-head metric reads 3.054 cm by construction. In 074157 the default right-eye optical alignment converged within 0.1 mm at lens depth 14 cm, but the grip was at 13.27 cm lateral for a 12.42 cm gate. 074400 at 18 cm was 14.28 cm lateral for a 13.22 cm gate. Neither reached the firing step. Scope24 adds a second lens eligibility test only for this known optic, with the headset's lateral pupil shift and the 16.5 mm rear aperture in PipScope. Ordinary aim and scope proximity retain the original limits.

The scope24 recovery rehearsal substituted an isolated game folder for the production destination. The actual restoration path rejected a damaged PDB before replacing the DLL, restored both hashes after repair, preserved a changed hand fit, and accepted an idempotent repeat. See restore-rehearsal24/result.txt. The real Steam directory was read only.

### 4× activation, animation replay and marker test

074721 on scope24 0FC1D4E5F233CC7086A7FB1735C660B186FC5625ED257B5CCF114D72AEB2E4D3 reached 3488 and sighted on the same right-eye fixture that previously failed. The ring measured 0.135 and 0.371 pixels from the projected optic axis. Distances of both contacts to the right-eye line were under 0.001 cm. These scope checks use Steam OpenXR True Stereo and the simulator.

Verified the supported executable uses a single pending-transform flag at +0xA7 and consumes the transform with the native velocity addition. The original +0x3D7FF0 adapter forwards the input pair unmodified. Scope25 E0918920DD2281FEF90403B71E29AA7C3C90D47EE7B86A10F4371A81ACA41FFA shares the existing constructor hook in MeleeKnifeNative.inl and scopes the operation to the exact local redirected stack arguments in VRPose.cpp. The native converter is called once before the queue copy. It clears the flag so the following frame does no work on it. Existing melee handling uses the same constructor and separate tracking. No new direction, target or spread is generated.

074948 repeated the −23° physical right fit. All 48 events converted on the trigger frame, had an unchanged second conversion, and matched a collision leg through to the native contact. Worst recorded contact to submitted line was 0.028 mm. Previously 149.806 mm, case 2100x0 measured 0.0032 mm here. See conversion-074948.csv. Retest actual handling across the runtime matrix and check melee. Scope26 tests a render-only hip marker using the existing version-checked scene and filter, a single shared first-surface query and both eye projections. The existing movement sweeps and head-based laser length cannot give the controller line depth.

### Hip marker and sighted beam through scope27

075403 tested scope26 699D7D17AC7637378D6B19AAE80343ABE0E95D6DA5077A4E2F6B84CA23424E1B in Steam OpenXR True Stereo on NVIDIA with fit 215043. Both matchers paired 40 contacts. In 100x0 the previous projected center missed by 79.9/76.0 pixels. The depth-based HUD result was 0.304/0.288 pixels at the actual hit depth after separating native dispersion. The actual shot was 2.212/2.242 pixels from the marker. There was still a 10.4 pixel parallax error in 600x1 near the locker. The two functions in WorldCollisionQuery.h and WorldCollisionRuntime.inl share the previous version-checked context when available and use the same native filter even with hand collision off. The PhysX 3.3.1 game scene returned ray entry 0x76170 at slot 86, preceding the known sweep. The callback layout and flags are covered in test_world_collision_query.cpp. One frame result serves both eyes. This is only for visual cues.

075806 tested scope27 8AF7C2B970692AE36E14A806FE2FC054FD4B12F0E28CA5442351F48D7F1B40D3. Both methods agreed on all 164 actual hits, across 102 states including both grips, near and far, collision and marker toggles, postures, scaling, separation and bob. First sighted contacts were within 0.0024 cm, hip maximum 9.856 cm with native dispersion. No mode mismatches. 600x1 now projected within 0.001 pixel. Tests in Tools/run_cpp_tests.ps1 passed all 113 executables. This is not final approval.

A separate measurement uses the actual tip of the submitted beam in both eyes. The custom DrawVRLaserDot projects local (0,0,1). Direction now agrees for all 21 sighted beam cases to within 0.002 cm. But the inherited native length placed the end 87.30 cm short of the wall in 901x1. In 603x1 it overshot by 64.05 cm, about 60 and 53 pixels. See tip-075806.csv. Next use the same measured target for length with the previous length as fallback. Preserve the native game spread, caster and shader depth rejection.

### Released behavior and endpoint check

Dustin shared 77kdv77's clarification. On all eight tagged Betas the ordinary portion of BuildVRWorldProjectileOrigin before the Helsing branch is identical when whitespace and comments are excluded. Each tagged crosshair projects an infinite ray. AlignTrackedHipOrigin was added in d90ae46 for Beta 8 and required sTrackedLaser.Current. This explains why the laser and no-laser cases diverge. The comparison does not date the first observable failure in gameplay.

In pre-fix simulator 010503 using the installed unified build, the suppressed no-laser Revolver starting line differed from the tracked weapon by 28.41 and 28.40 cm at close and wall poses. The HUD to center-of-spread error was 10.16 px at 1.026 m and 2.46 px at 4.240 m in each eye. With a laser these were 77.68/75.33 px and 22.09/21.42 px. A camera crosshair can agree fairly well with a camera-based shot while the shot visibly disagrees with the model. The earlier 79.9/76.0 example came from intermediate scope19, with the model offset already applied and the former crosshair still in place. These are two target angles at 704 × 754 per eye.

Scope27 trial 080455 covered all 132 mode and attachment states with saved fit 215043. All 601 ordinary contacts were recovered and 10 separate Helsing physics events paired. Scope28 D2913EC147D6DA85AB3772DCCC4F8A10A4BDB24C2A165FDF05D9F61775F7ED38 replaces the third column of the rendered beam with the measured eye-relative endpoint minus the emitter. No second surface query. 081319 measured 164 of 164 contacts across the same 102 settings and mode cases as 075806. The maximum distance from sighted tip to actual contact in 21 laser cases fell from 184.36 cm to 0.003 cm. Hip depth difference was at most 1.05 cm with spread. At 100x0 and 800x0 the pre-spread HUD error was 0.11 and 0.06 pixels. This compares geometry to actual contacts and cannot by itself certify the colored pixels. The independent color sample is inconclusive in some captures. Full range replay in progress. The rehearsal in restore-rehearsal28 verified safe rollback and preserved settings on a copy.

### Full calibrated replay on scope28

Steam Legacy OpenXR True Stereo 082044, saved fit 215043. All 66 configurations on 14 range entries, 93 parts entries and 132 mode requests. Recovered 600 ordinary contacts, 300 each hip and sighted. Independent position and event matching agreed on all 600, including seven that took two updates. The largest first sighted discrepancy from the game reference was 0.0009 cm. All 19 sighted laser selections had measured beam endpoints within 0.002 cm of contact. The largest first hip difference was 21.93 cm at 2.95° of native dispersion. The measured travel residual after including the game's dispersion was below 0.005 mm on those first events. Five other configurations used a separate physics path. All ten first contacts were observed, up to 1.89 cm laterally from launch and 0.11° body tilt. This is a sampled test at about 4.25 m on a wall. Damage, visual convergence inside each optic, and other distances need separate evidence.

### Updating from a previous ZIP

The old and new uninstaller scripts in Beta 7 and 8 hash to 5558E303274D509D203DA6B079E1ADE23E6E2D2636A6E61DBEA9710F1C895AC4. Isolated Steam and GOG fixtures in upgrade-from-new28.ps1 verified both ZIPs' published hashes, installed Beta 7 and confirmed its install record beside metro.exe and no Uninstall.cmd there. Used the Beta 8 removal script, kept settings, installed Beta 8, checked all 358 payload hashes for each version, removed it and checked five settings sentinels and the original user.cfg hash. The first GOG fixture omitted the storefront metadata and was correctly rejected. With the original test's GOG marker, both cases passed. See Builds/unified-20261215/impact/update28.log. Commands were exercised through their noninteractive script entry points. The README, packaged guide, Beta 8 release notes source and support advice now specify the newly extracted folder. Existing downloads and GitHub have not been changed.

### Scope28 simulator matrix

NVIDIA RTX 5070 Ti in these trials. matrix-report28.py verified the loaded executable image size, provider, mode, hand, saved fit when selected, DLL hash, gameplay, successful initialization, per-session mute, restoration where needed, no other audio changes and unchanged campaign and settings files. The isolated runner checked the installation before launch. Runtime captures were sampled as eye pairs. No missing model seen in those pairs. They cannot exclude every transient or establish physical headset behavior.

| Store | Runtime | Mode | Hand | Trial | Hip / sighted ordinary contacts |
| --- | --- | --- | --- | --- | --- |
| Steam | OpenXR | True Stereo | Right | 082044 | 300 / 300 and ten special |
| Steam | OpenXR | AER | Right | 083004 | 20 / 20 |
| GOG | OpenXR | True Stereo | Right, marker off | 083240 | 20 / 20 |
| GOG | OpenXR | AER | Right | 083528 | 20 / 20 |
| Steam | OpenXR | True Stereo | Left, mirrored | 083808 | 20 / 20 |
| Steam | OpenXR | True Stereo | Left, original model and marker off | 084039 | 20 / 20 |
| Steam | SteamVR | True Stereo | Right | 084316 | 24 / 24 |
| Steam | SteamVR | AER | Right | 084635 | 24 / 24 |
| GOG | SteamVR | True Stereo | Right | 084950 | 24 / 24 |
| GOG | SteamVR | AER | Right | 085317 | 24 / 24 |

Only 082044 covered all loadouts. Other rows exercised representative configurations. At startup in 084316, 084950 and 085317, 0x0 was still sighted immediately before the trigger, then hip at all three actual events. Do not use that pre-trigger capture as a steady hip sample. The explicit 900x0 control after re-equipping succeeded. Every fired event in the table was in its requested mode. Both matching methods agreed on the 192 SteamVR contacts. All 113 C++ checks and the VR menu verification passed on the current source.

### Distance, obstruction and timing checks

Scope28 hash as above. 085650 used collision and the marker on for all 14 stock models, including angled poses. All 65 ordinary first contacts and five Helsing physics contacts observed. The two measurements agreed on 506 of 523 ordinary events. All remaining events came from continuous fire on slot 13. The original matching tools require a nearly straight continuation. curved28.py instead verifies a unique predecessor for the next segment, with forward motion and under 0.01 mm transverse error at the join. Matches still require the exact reported object, tick, origin and direction of the final segment. This recovered ten more contacts. Seven sequences have no contact in that recording, four with observed travel of at least 11.15 m on a 12 m range. They remain unscored. Repeated in 091719 with more settling and a 2.2 s post-trigger window, matching all 288 flame events including eight curved continuations and five additional Hellbreath contacts. Two auxiliary x1 inputs were classified as sighted by the harness from their name. Their requested mode and actual mode were both hip, confirmed in the event records. Dedicated 6xx and 8xx sighted poses also confirmed. No gameplay change to force a result.

The no-laser revolver in 085650 measured 0.393/0.370 pixels from the nominal crosshair center at 1.267 m and 0.007/0.007 at 4.273 m, at a 704 × 754 reference size. Actual first hip contacts were 2.62/2.65 and 2.95/2.95 pixels away with native dispersion. Sighted contacts at 1.003 and 4.245 m were within 0.003 pixel. Both views sampled before and after.

090151 tested all 21 laser entries, including two on the separate physics path. 129 of 129 ordinary hits independently matched and four physics contacts observed. Actual first sighted beam tip gaps below 0.004 cm for all 19 ordinary entries. In 119x0 a material 75 object at 0.784 m registered before the material 68 surface at 1.041 m. The tip was on the second surface, 25.86 cm beyond that first contact. Similar after previous Helsing use on slot 12 without a laser. This was near prior physics objects. No proof of object identity. Replaying both laser variants in isolation in 091526 and the stock model in 091719 removed the intervening material 75 contacts. Both laser variants had sighted tip gaps under 0.003 cm. A solid-surface marker cannot guarantee the first contact on every transient or penetrable object.

090538 repeated all 66 configurations and 93 parts after backing up 1.60 m with collision and marker off. All 602 ordinary contacts matched in both analyses after resolving two late segments, the farthest 18.66 m. Most first contacts were near 5.89 m. First hip impacts reached 14.22 m, including one spread event that continued past the marked surface. The maximum first sighted error was 0.0163 cm. For all ten Helsing cases the first recorded contact was with the same wall actor. The earlier body-only sample window missed seven and used the later rebound in three. first-track28.py also checks for a 0.300 m offset from the separately recorded tracking point within 0.5 mm and three frames. All ten first wall contacts met this independent constraint and were within 1.81 cm of the launch line. The oldest first20.py output is not the result to use here.

091943, Dead City door with collision on, all 18 contacts on material 36, first contacts at 1.315 and 1.288 m. Sighted beam gap fell from 10.73 cm in the earlier collision-off comparison to about 0.001 cm. Checked both eyes. 092108, car with no loaded ammo, produced no events and is excluded.

### Recalibration, optical checks and campaign repeat

The −23° right-hand profile, checked from both the saved file and displayed calibration label, was reloaded. 092244 recorded 28 hip and 20 sighted revolver contacts. First sighted gap at most 0.0024 cm. The largest hip gap was 9.19 cm including 1.2313° dispersion. 092554 included motion, laser on and off, and normal reloads, 16 hip and 16 sighted contacts. All 80 matched by both methods. The early native conversion happened on the trigger frame and did not run twice. The maximum contact discrepancy against the emitted trajectory after dispersion was under 0.045 mm in both runs.

092921 used the calibrated left pupil view, 093111 the default right pupil view, both with right dominant controls. Tested Hellbreath 4× with and without the laser. All four contacts projected within 0.45 px of the independently measured visible ring center. The active pupil reference matched within 0.002 cm. The standard center-eye check reports about 3.05 cm because the active eye is offset. 093305 tested 19 sighted reflex combinations with overlay off. 50/50 contacts matched, including 12 laser configurations with first tip error within 0.002 cm. The collimated optical marker is still drawn at infinity. Each eye therefore sees a horizontal difference of about 2.46 pixels in opposite directions at the 4.25 m wall. The normal depth-aware crosshair is separate. Do not claim single-eye pixel coincidence for collimated glass.

094112 tested the 32 combinations of 2× and night vision with and without a laser. All 76 contacts matched. 18 night vision states reported factor 1000 and eight magnified states 1744. Six equipped 2× cases stayed at 1000. 094520 entered the scope gesture before positioning the simulator eye and verified all six at 1744 before and during the trigger, including 12 matched contacts. Checked representative paired views, including the green optic and raised revolver. These are measured contact and game state checks with sampled images. The observer did not independently identify a visible new decal through every optic.

093625 and 093802 repeated the isolated Dead City car save with a normal reload and with collision on and off respectively. Each had 27 matched contacts on the three groups directed toward scenery. Group leaders at about 21.67, 20.72 and 22.16 m with gaps from 1.03 to 1.23 cm. Most distant recorded members at 36.31 and 39.489 m. The two sighted beam gaps were 1.12 and 1.04 cm, previously 9.60 and 10.07. The nine upward paths per trial showed 70 or 71 simulation steps to 197–200 m without a reported hit. These do not count as impact verification. 093940 repeated the closed door with collision off, 18 of 18 recorded, sighted beam within 0.002 cm. Sampled both eyes. All campaign confirmation trials verified the requested setting and unchanged personal profiles.

### Scope28 calibrated distance coverage

094739 filled close-range gaps on Abzats with no laser and both laser entries, plus the flamethrower. Collision disabled, HUD marker on, simulator head tilted down 42°. Both contact matching methods agreed for all 162 events, 81 hip and 81 sighted. All eight first contacts were between 1.24 and 1.80 m. The independent continuation check also agreed on all 108 flame contacts.

The table summarizes measured distances in meters to **first contacts** from selected calibrated Firing Range trials. Each interval shows the nearest and farthest samples. Distances between them have not all been tested. A dash indicates no selectable laser. A longer contact can result from dispersion carrying an event through a gap. This is a coverage table, not an error bound. Campaign data and later members of groups are separate. The local per-case evidence is in `Builds/unified-20261215/impact/distance-table28.csv` and the referenced trials' verified and contacts-px files.

| Range model | Hip | Sighted | Hip with laser | Sighted with laser |
| --- | --- | --- | --- | --- |
| KALASH | 0.99–14.03 | 1.00–5.89 | 0.99–5.90 | 1.00–5.89 |
| AKSU | 1.01–5.89 | 1.01–5.89 | 1.27–5.89 | 1.01–5.89 |
| KALASH 2012 | 1.01–14.19 | 1.00–5.89 | 1.25–5.89 | 1.00–5.89 |
| VSV | 0.99–5.89 | 1.00–5.89 | 1.25–5.89 | 1.00–5.89 |
| BASTARD | 0.99–14.20 | 1.01–5.89 | 1.26–14.22 | 1.01–5.89 |
| REVOLVER | 0.97–5.90 | 1.00–5.89 | 0.97–5.89 | 0.99–5.89 |
| DUPLET | 0.99–5.90 | 0.99–5.89 | 1.25–5.89 | 0.99–5.88 |
| SHAMBLER | 1.00–5.90 | 1.01–5.89 | 1.25–5.89 | 1.01–5.89 |
| BIGUN | 1.02–5.89 | 0.99–5.89 | — | — |
| ABZATS | 1.64–5.88 | 1.25–6.46 | 1.62–5.87 | 1.25–7.63 |
| TIKHAR | 0.99–5.92 | 0.99–5.89 | 1.27–5.93 | 0.99–5.89 |
| HELSING | 1.00–6.66 | 0.98–6.61 | 1.24–6.64 | 0.98–6.60 |
| HELLBREATH | 0.80–14.22 | 0.78–5.89 | 0.80–5.88 | 1.06–5.89 |
| FLAMETHROWER | 1.73–5.86 | 1.25–5.89 | — | — |

### Installation and rollback

At 09:58:47 local on December 16 the Steam Legacy installation at `H:/Games/Steam/steamapps/common/Metro 2033 Redux` received scope28. Only d3d11.dll and its private PDB changed. The preflight verified the Steam executable and launcher, previous files, candidate pair and binary audit. The post-install check verified the 358-file manifest, both rollback files and 11 settings paths, including absent files. No personal settings were reset. No GOG installation, merge, publication or user workflow change. External observers stayed in the isolated fixtures. All private sessions closed.

- DLL SHA-256 `D2913EC147D6DA85AB3772DCCC4F8A10A4BDB24C2A165FDF05D9F61775F7ED38`
- PDB SHA-256 `D1035836F0CEB4F2A07C4021759031E897F785A25EF28E040DA9E19598711355`
- Close the game and its VR launcher, then double-click `Builds/calibration-20261215/Restore Steam before scope28.cmd`. This restores scope16 B3F37C637A40AB8242E4AA25CA33EC741B192F013E1E2C90DEBF65BA1B4C2C79 and matching symbols. Settings remain as they are at rollback. The isolated rehearsal checked a bad backup, exact restoration and repeated invocation. Keep `installed-steam-D2913EC1-rollback` beside the helper. The separate `installed-steam-B3F37C63-rollback` holds the preceding Beta 8 pair. Do not confuse the two.
- Deployment receipt under `Builds/calibration-20261215/installed-steam-D2913EC1-rollback/receipt.json`, copy under `Builds/unified-20261215/impact/install28.json`. The scope28 source snapshot and stage evidence are under the latter impact directory. The install, verification and rollback helpers are machine-local.

Final default control 094952 matched all 602 ordinary contacts plus 10 special contacts across the 66 configurations and 93 individual part IDs in hip and sighted modes. Compare saved-fit 082044 at the same wall, 600 plus 10. Both had 132 requested states and zero wrong-mode events. The first sighted ordinary gaps were at most 0.0025 cm by the center-reference metric. Hip dispersion and delayed simulation remain native. The evidence supports local testing. It cannot establish perfect accuracy at every possible distance, every optical position, every combined loadout or on untested hardware. Preserve the prior installation for comparison. The next independent check is physical headset comfort, perceived eye alignment and visibility, especially through collimated glass at short range. AMD hardware was not covered in this impact matrix. Before publication also complete the release-only display and mirror checks in AGENTS.md.

## Four campaign outfits

December 16, local scope28 on the same NVIDIA simulator. No change to the player installation. The isolated Continue fixtures were identified by the rendered hand family at the trigger frame via `GetWorldHandCollider`. A chapter name or a launcher setting alone did not qualify. Tower Elevator, for example, showed Late hands. Test scripts and trial folders are under `Builds/calibration-20261215`. The exact profile, build, mute and mode audit is in `matrix-report28.py`. `ofaudit28.py` and `oflink28.py` produce `Builds/unified-20261215/impact/outfits-<trial>.csv` and `linked-<trial>.csv`. Match a unique first simulation segment, continuous later segments when needed and the first actual collision callback for that object. Matched counts include separate pellets and flame particles. They measure trace coverage. A contact count by itself says nothing about aim error.

| Hand mesh family | Checkpoint and selected OpenXR True Stereo run | Hip and sighted, laser | Hip and sighted, no laser | Linked |
| --- | --- | --- | --- | --- |
| Opening 21252 | Prologue car 104551 | Both | Unavailable in tested inventory | 12/12 |
| Normal 12132 | Dead City door 103524 | Both | Both | 24/24 |
| Armory 21762 | Alley 111639 | Both | Both | 26/26 |
| Late 17784 | Cave 102543 | Both | Both | 76/76 |

Fresh right and left calibration through the in-game menu, freeze, move, save, then read back both fits in Dead City 103524, Cave 103731, Frontline 105313 and Surface 111450. Verified the opposite fit was preserved and the live physical-hand matrices agreed with the saved file. Repeated with saved fit 215043 and left layout fit 215243. Stable first sighted contacts in the four selected rows differed by up to 0.030 mm from the event's center line. Hip fire retains native spread. For instance 104551 had 42.25 mm of lateral difference at 3.45 m with 0.706 degrees of dispersion. Its sighted lead contact differed by 0.014 mm. These examples exclude moving-camera outliers described separately. Direct beam endpoint differences can include animation between the capture and the trigger as well as different surfaces hit by dispersed projectiles.

### Collision comparison

Frontline 105313 before calibration shows 35.135 mm of displacement in the world collision pass on the raised hand. The measured difference after applying the fitted transform was 35.127 mm. Collision off 105507 gave less than 0.001 mm of difference. In Cave 105121 the brief lowering after menu exit was present between entry and return of the same collision pass. It cleared before firing. With collision off in 105703 the rotation was absent. The first intermediate position after calibration varied by 4.31 mm while the hand was moving, then by less than 0.04 mm at both trigger poses. Both settings produced identical fit values. Failed readback 104931 was excluded and rerun as 111450. The initial opening sky shot group 104200 produced only one actual hit from six events. The closer repeat recorded six of six.

### Outfit follow-up across runtimes

| Store | Provider | True Stereo right | AER right |
| --- | --- | --- | --- |
| Steam | OpenXR | 102543, 76/76 | 112148, 72/72 |
| GOG | OpenXR | 112326, 72/72 | 112519, 72/72 |
| Steam | SteamVR | 110844, 117/117 | 110102, 20/20 |
| GOG | SteamVR | 111039, 126/126 | 111238, 126/126 |

Steam OpenXR True Stereo left 112705 recorded 72/72. All nine runs covered the two sight states with and without lasers. Dead City in 110102 used the Normal outfit. The other eight used Cave and the Late outfit. These are representative configurations, not every outfit on every runtime. The 753 linked contacts include 102543 from the earlier table. Maximum lateral difference from the engine's emitted path after spread in this matrix was 0.051 mm. This is a simulation check, separate from the sight reference and the actual visual target. SteamVR 105906 lost the player before shots. 110257 and 110500 ran out of ammo in one state and were repeated with normal reloads. Checks used both-eye stills, not physical headset acceptance, full motion or AMD verification.

### Movement finding in scope28

The in-game saved fits for the same controlled calibration gesture agreed across all four outfits to within 0.00000008 per matrix element. Changing outfit did not reproduce a consistent offset. Four opening checkpoints (Surface, Car, Last Stand 113342 and Grate 113518) supplied only the laser-equipped 2012. Both Last Stand and Grate recorded one occupied primary slot, two null slots and the same attachment after cycling. The no-laser opening case still needs a different loadout. Do not count hiding the beam as an attachment test. Approval requested to extend the existing private attachment test to a disposable campaign copy.

1. Dead City sighted revolver. Trials 102206 and 112012 recorded 11.74 and 11.90 mm of transverse distance from the rendered view line during camera motion, with effectively zero dispersion. In stationary 103524 the corresponding difference was 0.0015 mm. The shot's incoming game position, translated position and final position were identical in those sighted samples. This is an intermittent difference between the camera position used by the game and the rendered view.
2. The additional motion trace in 112849 recorded a 20.40 mm hip difference during camera lurch. The game position matched the following draw frame to within 0.006 mm. In 113205 the fresh saved adjustment gave 4.17 mm sighted, and the next draw position agreed to within 0.011 mm. A subsequent frame can already be in flight when the collision callback runs. These measurements compare simulation and render phases. They cannot identify which frame a physical headset user saw.
3. Controlled lateral walking in Alley. Use `ofmove28.py` and `oflinkmove28.py` with `ofwalkreport28.py`. The stationary segment matcher initially returned zero pairs for walking because it compared the direction sent to Metro with the game’s first simulation segment. The revised analysis requires the original position to match, uses the actual vector returned by the game’s constructor and retains strict direction, object and first-contact checks. All 80 events from the four moving runs matched. Metro changed the direction after the mod handed it off. Center events changed by about 0.53 degrees on the laser loadout and 0.33 degrees on the no-laser one. At rest, 111639 showed less than 0.00001 degrees for these same four lead events. The timing and direction effects can add together. The data do not establish whether Metro intended that movement behavior.

Signed first-contact lateral difference in millimeters from the render-time reference. Hip uses the tracked beam or the model reference and sighted uses the center view. Signs indicate opposite sides. Motion A had opposite movement directions during hip and sighted fire. Motion B reversed both. The two loadouts are different guns. Do not attribute their difference to the attachment alone.

| Trial | Fit | Movement | Laser hip | Laser sighted | No laser hip | No laser sighted |
| --- | --- | --- | ---: | ---: | ---: | ---: |
| 111639 | 215043 | Stationary | −0.001 | 0.000 | −0.002 | −0.002 |
| 113703 | 215043 | A | +35.64 | −55.70 | +46.71 | −45.22 |
| 114210 | 215043 | B | −35.79 | +32.54 | −46.50 | +48.33 |
| 113843 | Default | A | +30.15 | −55.97 | +43.53 | −42.39 |
| 114349 | Default | B | −30.29 | +28.18 | −43.17 | +42.92 |

The walking contacts were 3.02–3.88 m from the eye, rounded outward. The lateral differences reversed each time the movement reversed, including default calibration. Ordinary spread and recoil are separate from these first-contact comparisons. Full low-level data in the outfit trial folders and their CSVs. Use the actual hand draw and eye from the same render phase when reviewing these. An arbitrary mid-update mesh snapshot can include an intermediate game transformation.

The measured lateral movement and post-construction direction change shared the same sign for all 16 lead events in the walking trials. In Dead City with default fit, 113026 and 114022 lost active hands before the second slot. 114528 switched to the no-laser revolver first. It recorded both walking contacts at about 2.58 m, 7.41 mm hip and 33.67 mm sighted off the respective rendered references. The incoming game position matched the next draw within 0.011 mm in both samples. These are scope28 observations, before the authorized movement change below.

## Movement correction, scope29

Dustin approved a reversible branch experiment. The installed scope28 pair remains the control. Test DLL `A9DA6D79965FE8B9B87643AD1097545A44C21901A56B815AD0BFB2CC452A743F`. See `Builds/unified-20261215/impact/pre-motion-scope28` for original sources, `impact/source-scope29/movement-only.patch` for the isolated runtime diff (reverse check passed), and `Builds/calibration-20261215/scope29` for the clean build and audit. The test helper `verify-recovery29.ps1` installed then rolled back in a separate staging copy. All 367 input file hashes matched after rollback. The normal Steam installation stayed untouched.

- Controlled moving sample 114949 isolated the additional drift to the step that adds the player’s velocity. Stock range 115433 confirmed the native group on all 228 regular events. At the start of velocity conversion the largest measured difference from the submission was 0.000004 degrees. The individual starting offsets within some groups exceeded 10 cm.
- `MeleeKnifeNative.inl` captures the native group during its call, with a signature check and nested thread-local lifetime. `VRPose.cpp` requires an identified local player, a matched group owner and a known handheld model. `NativeWeaponPoseRuntime.inl` pairs the sighted center with the rendered primary view. The measured magnified pupil still takes priority. `TrackedLaserOrigin.h` references the rendered point plus each member’s native displacement, preserving the original depth. Laser hip keeps its existing absolute reference. After Metro consumes its delayed transform, the exact submitted direction including dispersion is restored for the matched pair. Native speed, damage, and other object fields are left alone. No extra per-frame queries. Unsupported models, unowned submissions, melee, mounted and separate bolt simulation retain prior behavior.
- `Tools/test_laser_attachment_space.cpp` exercises a displaced simulation camera at different scales and both eye signs, member spacing, depth, and the three-component write. The project test suite, menu checks, binary audit and 52 embedded resource hashes passed.
- Reproduce in the isolated simulator via `run-motion29.ps1` and audit with `ofmove29.py`, `inspect-motion.py` and `ofwalkreport28.py`. These tests link actual first collisions to their initial vectors through intermediate simulation segments. The signed lateral distances below are in mm, without subtracting any dispersion from the observed impact.

| Trial | Fit | Walk | Laser hip | Laser sighted | No laser hip | No laser sighted |
| --- | --- | --- | ---: | ---: | ---: | ---: |
| 120212 | 215043 | A | −0.1503 | −0.0015 | −0.0001 | −0.0010 |
| 120410 | 215043 | B | −0.0002 | −0.0040 | +0.0045 | +0.0006 |
| 120550 | Default | A | +0.0012 | +0.0003 | +0.0026 | +0.0058 |
| 120731 | Default | B | +0.0021 | −0.0069 | +0.0015 | −0.0036 |

80/80 walking impacts linked at about 3–4 m. The largest total perpendicular lead offset was 0.957 mm in 120212 with 0.01427 degrees of game spread. The largest post-conversion motion contribution before restoring the submission was 0.538 degrees. All 80 first contact points lay within 0.007 mm of the submitted individual lines. Native starting depths and member placement agreed within 0.003 mm.

### Rejected scope29

Stationary 120911 linked 20/20. Additional OpenXR runs 121059 (Steam AER with collision off), 121240 and 121437 (GOG TS and AER) each linked 20/20. Dead City 121807 followed both no-laser walking contacts at 1.62–1.67 m. Opening 121942 recorded six contacts with laser. Left-handed Cave 121628 linked 70/72. Do not use this build. In 0x0 member 11 and 0x1 member 14 the paired view dropped about 20.07 m relative to the neighboring members. The two particles had no contact. All 512 retained hand draw transforms in this trial remained at the same height. Other moving trials showed that even a legitimate frame update can shift the center within one group by up to 5.6 cm during observation. The isolated queue was stopped and the original sources verified byte for byte against pre-motion-scope28. The install never changed.

## Movement correction, scope30

Clean DLL `2F6DDB552F41542EB440C13E27D97CC25E24E4116B04856551ADF184D1F595EE` on the same branch. The existing hand draw lock now carries the primary view and eye offset alongside the palm generation. Grouped submissions use that snapshot, including the magnified sight correction in GunSightZero.inl. The first valid reference and central axis last only until that group returns. Every member still receives its individual incoming position and dispersion. No camera search or physics pass was added. The write at the hand draw is a fixed-size matrix and offset copy. The new group scope uses stack storage. No per-frame diagnostics.

Scope30 passed the public tests, menu checks and release binary and resource audit. The isolated `verify-recovery30.ps1` install and restore exercise checked all 367 original files by hash. The checks below used the same clean DLL in the muted NVIDIA simulator. Use `ofmove30.py`, `inspect-motion30.py`, `match-hand30.py` and the retained per-trial `motion-*.csv` and `linked-*.csv` files. Do not substitute a live camera read for the view at the last hand draw.

- Left-handed Steam OpenXR TS 122321 repeated the Cave failure. All 72 first contacts linked including the continuous fire events. The simultaneous members in each group kept exactly one reference and central axis. Both hands, both sight modes and both laser states were present.
- Walking Alley on saved fit 215043. Steam OpenXR TS 122503 and 122645 used opposite directions. Steam OpenXR AER 122826 had collision disabled. GOG OpenXR TS 123008 and AER 123206 used opposite directions. Each linked 20/20 contacts. All 100 initial segments retained their submitted directions within numerical precision. The largest lead discrepancy from the central line was 1.051 mm including game spread. The no-laser hip lead contacts differed from the independently sampled model by at most 0.009 mm. The laser hip lead contacts differed from the sampled beam line by at most 1.051 mm. The visible tip was within 3.08 mm of the lead contact. In the last two runs, a later camera sample for sighted group 0x1 differs from the rendered hand by 25.47 and 60.43 mm laterally. The last completed hand draw at frame −1 agrees with the resolved view center within 0.004 mm in all ten sighted groups. Sighted lead contact errors from the draw-based line were under 0.007 mm. Never substitute the live camera in `ofwalkreport28.py` for checking the revised grouped path.

### Scope30 coverage and exceptions

| Store | Backend | Eyes | Layout | Trial | First collisions / emitted | Scene |
| --- | --- | --- | --- | --- | ---: | --- |
| Steam | OpenXR | TS | Right | 122503 | 20/20 | Walking Alley |
| Steam | OpenXR | AER | Right | 122826 | 20/20 | Walking Alley, collision off |
| GOG | OpenXR | TS | Right | 123008 | 20/20 | Walking Alley |
| GOG | OpenXR | AER | Right | 123206 | 20/20 | Walking Alley |
| Steam | SteamVR | TS | Right | 123404 | 117/117 | Cave |
| Steam | SteamVR | AER | Right | 123559 | 126/126 | Cave |
| GOG | SteamVR | TS | Right | 123753 | 108/108 | Cave |
| GOG | SteamVR | AER | Right | 125049 | 126/126 | Cave |
| Steam | OpenXR | TS | Left | 122321 | 72/72 | Cave |

All nine rows include hip and sighted fire with and without a laser. Movement was exercised under OpenXR. The private SteamVR rows are stationary. 123955 had 108 linked impacts but one snapshot lacked the group flag. The external monitor allowed an unrelated render-thread call to overwrite the player reading. Added thread identity to that observation and repeated the run as 125049. Exclude 123955. Representative still captures were inspected in both eyes. No physical headset, AMD, continuous flicker or all-distances claim.

- Alley with default fit 131106 and 131248 repeated both walking directions, 20/20 per trial. Stationary saved fit 131430 had 20/20 and four lead hits within 0.006 mm of the reference. Dead City 132126 linked all 20 at 1.24–1.32 m including both laser states. 131610 lost the player before firing. Walking no-laser repeat 132324 succeeded in both modes, within 0.009 mm at 1.64–1.67 m.
- Cave 131916 and 132500 each linked 72/72 with fresh two-hand controller calibration and collision on and off respectively. Both files were byte-identical to 103524. As in the control, the immediate post-menu pose can still be moving or lowered. The two trigger poses in each run had no measurable rotational difference and under 0.044 mm residual relative to the measured fit. Opening 131745 linked six laser-equipped contacts. The second sighted contact at 18.85 m was 1.114 mm below the straight line after a second native simulation segment. Preserve the game physics. Opening without a laser remains outside ordinary checkpoint coverage.
- Range 124203 repeated all 66 configurations in both modes, with all 93 part IDs seen. 602 ordinary first collisions matched by both methods, 10 separate physics first contacts via `first-track28.py`. No mode errors. Maximum first sighted perpendicular gap 0.005 mm for regular contacts. Maximum first hip gap 10.143 cm with up to 1.371 degrees of native spread. Maximum regular travel error relative to each emitted line 0.0046 mm. The old native-center comparison flagged 21 later hip events. The new comparison accounts for the exact raw member displacement and rendered group center. All 602 passed that check and the independent segment matcher. Saved the old comparison as `compare-native30.py`.
- Settings 125655 and 125957 split the loadouts after an OpenXR command timeout at 125300. 40/40 and 124/124 respectively, including seated, standing, collision, reticle, support and near surfaces down to 0.98 m. Controller motion 130357 tested the −23° adjustment with natural reloads on the revolver, 16 hip and 16 sighted contacts including both laser states. Maximum sighted gap 0.040 mm at about 4.24 m. Close spread 133239 had 162/162. In 133458 all six 2× configurations read scale 1744 before and during the input and all 11 contacts matched.
- Dead City 130728 and 130910 with collision on and off recorded 28 and 27 first contacts respectively, out to 36.39 m. Eight and nine upward trajectories continued without a hit for 197–200 m and do not count as verified impacts. At 20.72 and 21.67 m the gap perpendicular to the sighted beam was 10.39–11.28 mm, similar to the scope28 control. A 3D distance to the beam endpoint can include a depth difference at a grazing surface. The first of these sighted targets differed in depth by about 84 mm both before and after. This movement fix does not remove Metro's dispersion, trajectory curvature or differences between rendered and physical surfaces.

### Optics and longer distances on scope30

- The initial optics runs were excluded. 132710 timed out entering the range. 132905 and 133051 used a stale scope28 address in the private optics observer and lost the session on equipment change. Regenerated `four30.json` from the matching private symbols, correcting the observer from +278e20 to +279460 without changing the DLL.
- At 4× the calibrated left pupil 133724, default left 133921 and default right 135119 each tested with and without laser. Six of six contacts projected within 0.51 px of the measured visible ring in the active eye. The right-eye reading in 133921 was the occluded side. Use `impact-ring19.py` for the left and `impact-ringright.py` for the right only after checking the rendered lens.
- Longer-range 134122, same 66 loadouts and 93 parts, collision and marker off. Backed away 1.604 m against 1.601 m on control 090538. Native spread can move impacts considerably, particularly at distance. The direct detector scored 597/602. Its secondary proximity-based matcher could not disambiguate overlapping members. `impact-linked30.py` followed the exact source, segment continuity, object identifier and first collision instead. This recovered four first contacts across 72x0 and 92x0. 601/602 ordinary samples linked, including all 122 ordinary lead shots out to 16.416 m, plus ten separate first physics contacts. Five sighted revolver leads exceeded the straight-path attention threshold of 0.1 mm after two native steps. All six were between 0.088 and 0.164 mm from the initial line, compared to 0.145–0.163 mm in the prior build. No change to gravity or native spread.
- In 130x0 the remaining flame event 46 began at frame 45040. The trace contains six distinct steps over 11.66 m and no collision for that member. The extra callback at frame 45021 belonged to event 5 at 3.087 m after a nearer contact at 2.422 m. It cannot count as the missing event. Keep the gap in the first run even when repeats pass.

### Wall gap control and handoff

In 135341 the selected repeat linked 155 of 156. The remaining member was 130x0 index 28. Scope28 control 135700 repeated the same procedure and linked 154/156 with two missing in 130x0. The reference and axis were correct. The recorded trajectories crossed a narrow interval between two slightly offset wall surfaces. This is consistent with a gap in the range geometry, not evidence that the camera moved. The experiment measured collision callbacks and segment paths, without editing or extracting the level.

`coverage-seam30.py` used 197 nearby contact samples through 135700. In world coordinates 92 contacts were on the upper surface down to y = −0.707888 and 105 on the lower surface up to y = −0.715407. All four no-contact segments crossed that 7.52 mm interval, including the two on scope28. Lowering the simulated hand 4 cm in 140028 moved the no-contact case to member 29, still inside that interval. Lowering by 22 cm in 140308 placed all 108 outside it. Both independent matchers then linked all 108 impacts, 54 per mode. No game collision behavior was changed to force a hit.

At 14:05 the candidate verification, baseline 358-file inventory, 11 settings paths and two existing rollback files passed again. No private game or VR runtime remained active. At that point the branch experiment left scope28 installed. The verified scope30 installation at 15:18 is recorded below. `Builds/calibration-20261215/Install Steam movement test.cmd` is the local scope30 installer and `Restore Steam before scope30.cmd` restores that install only, with hash and receipt checks. Keep the sibling scripts and binaries in place. Recovery changes only the DLL and private symbols. The previous calibration and settings are preserved. No publication, branch merge or new commit. See the current local work handoff for the pending opening outfit and hardware gaps.

## Extended movement trials

All runs below use the unchanged scope30 DLL in disposable simulator profiles on the RTX 5070 Ti. Times refer to the six-digit directory suffixes in `Builds/calibration-20261215`. The reports in `Builds/unified-20261215/impact` use the same suffix. Retain the original JSONL for each run. The branch is `codex/unified-hand-calibration`.

- OpenXR range. 142026 Steam True Stereo right, 48 contacts. 142956 GOG AER right, 36 with collision off. 144222 Steam True Stereo left, 48. In every case the game fired inside the input sequence, in the requested mode with the saved physical fit loaded. Half were sighted, half hip, split evenly between laser and no laser. The scripts varied hand yaw, pitch and roll, lateral leans, simulated steps, a 43 cm crouch, turns in both directions and combined movement. Includes held offsets and slight movement controls. The faster series used 50° hand sweeps and 46° turns over about 0.19 s. These are commanded motions. The headset was simulated.
- All 132 submissions matched first collision events. Maximum deviation from each actual outgoing path was below 0.07 mm at the measured ranges. This includes game dispersion in the outgoing direction. It is not a claim that the laser predicts the random spread. The most recent laser at submission could be one draw older than the hand. Reconstructing its local point against the matching pose gave agreement within 0.003 mm. For 144222, `beamtest30.py` also collected the actual completed beam for the exact hand frame. All 24 beam endpoints were within 0.002 mm of the center line. The 12 sighted endpoints were within 0.032 mm of the actual impact. Hip spread displaced hits by up to 44.3 mm from the line. Inspected both eyes at three samples during a swing and a turn. No sustained missing hand or beam in those samples. This cannot rule out individual frames of flicker.
- Campaign transitions. 143839 Steam OpenXR AER Alley verified two reloads by ammo increases, two swaps by ID and slot changes, and two draws by empty-to-equipped transitions. One of each in hip and sighted modes. The first shots and controls produced 33 contacts across nine firing groups. `cluster30.py` resolved collinear members by checking simultaneous step lengths and preserved spacing, unique segment assignment and collision identity. Three straight-line alerts on longer paths were downward bends after the first segment, 0.20–0.55 mm, with horizontal residuals under 0.006 mm. Game direction and the actual start of each step were recorded. Leave native travel intact.
- Exclusions. 142621 recovered 36 contacts but early trigger input interrupted requested actions. A shoulder slot was empty. 143532 lost equipped state during combat and the observer stopped. 144032 loaded into death before measurement finished. Do not count those runs as transition or actor passes. In Dead City 142822 put 54 contacts on a door, and 143349 recorded 36 scenery contacts while turned, then death. Neither proves enemy damage. No profile or gameplay override was used to keep the player alive.

### SteamVR controller sweeps

The private SteamVR driver exercised Cave with the original saved right-hand fit, collision on and both hip and sighted modes. Each launch changed the pose through five samples during the trigger pulse. The first event of every case occurred inside the sweep. Unlike the OpenXR tests, this driver ran controller poses only. Its simulated head stayed fixed. The pinned DLL hash, reported active layout, render mode and runtime, scene, audio readback, outgoing submissions and first contacts were checked separately. Both eyes were inspected at the sighted checkpoint. The private VR runtime closed normally.

| Run | Store | Mode | Contacts | Largest distance off the individual outgoing line |
| --- | --- | --- | ---: | ---: |
| 144815 | Steam | True Stereo | 117/117 | 0.033 mm |
| 145016 | Steam | AER | 117/117 | 0.031 mm |
| 145215 | GOG | True Stereo | 126/126 | 0.034 mm |
| 145424 | GOG | AER | 126/126 | 0.047 mm |

Use `svlive30.ps1` with the Cave scene and two slots. Analyze these delayed groups using `oflinkmove30.py` with `matrix-report30.py`, `trial-proof30.py`, `inspect-motion30.py` and `dynscore.py`. The range-only matcher expects a field missing from campaign inventory. The 486 contacts across 38 groups include the original dispersion and have no new lost or mismatched submissions. All binaries remained unchanged.

### Moving enemy confirmation

Steam OpenXR True Stereo Dead City, controller fit 215043. `live30.py` and `actorlog30.js` are test-only observers. Match each contact to the game's actor dispatch by owner, frame window, segment position and direction. Confirm the same actor previously attacked the local player and that the damage source on the return event is that player. The game updates health after dispatch. `actscore30.py` counts nearby health events in a window. Inspect the underlying events by frame before counting a live target. Do not sum overlapping windows.

- 143709, hip. The hostile moved 268 mm over the preceding 12-frame window. Five of the first group's contacts reached that actor at 2906. Five dispatches at 2907 and five health reductions at 2908 reduced its health from 1 to 0.53125.
- 144644, sighted attempt. The actor arrived late. Scenery impacts were insufficient. The repeat held the simulated pose until an attack or the bounded timeout.
- 145635, sighted. Nine contacts at 2907 were dispatched at 2908 to the same live attacker. Movement measured 22.8 mm in the preceding 12-frame window. Player-attributed health processing at 2909 reduced health below zero. Exclude the second set of nine at 2990, which struck an already defeated actor.
- All 72 first contacts across the two successful trials matched the outgoing game trajectories. The health evidence covers the live contacts described here. It does not establish every enemy type, damage multiplier, or AI animation.

### Shoulder and quick draws

GOG OpenXR True Stereo 145806 recorded 38 linked control, switch and reload contacts. Releasing the grip after a shoulder draw returned the item to the holster as configured. The redraw attempts were excluded. Repeated as 150041 while keeping the grip held through the first shot and releasing after. Recorded two actual reloads, two swaps and two shoulder draws, each in hip and sighted play. All 40 contacts linked, including the first from each transition. The largest apparent difference from a straight line on the repeat was a 0.277 mm downward bend in the second physics segment. Horizontal error was under 0.003 mm. Together with Steam AER 143839 this covers both quick and shoulder draws. Use the same audit scripts and exclude empty states even if the process reports PASS.

### Manual reload controls

The manual tests used Kalash in the Steam OpenXR Firing Range. Each first post-reload shot was preceded by the game reporting an empty slot after detachment, the held state on the support controller, and a return to ready with 30 rounds. Ammo fell again during the measured firing group. The enabled flag and dominant hand came from the active handling state.

The setup attempts 150254 and 150502 confirmed the right-handed X button performed a button reload. Neither was counted as a manual gesture. 150708 confirmed the turning stick input and pouch pickup, but the simulated hand missed the seat. The simulated runtime uses positive roll around −Z. Five independently captured rotation changes agreed after reversing that sign in the test driver. No game transform or user calibration changed. The right-handed tests used turning stick click and the left-handed tests used a short X tap.

The scripts `reloadfit30.py`, `man30.ps1` and `manalt30.ps1` reuse the older manual-reload observer with field locations resolved for the current build. For the second script variant set ALTORDER to 1. `verify-extended30.py` checks the reload phases, fitted part, active beam, reported mode, fit text, outgoing events and one-to-one first contact assignments. Tests cover a detachable magazine. They do not extend to every manual reload animation.

- 150939 and 151151, Steam OpenXR True Stereo right and left. Each matched seven contacts, including the first after a manual reload in hip mode without a laser and sighted mode with red laser. Active 2× optic.
- 151402 and 151614, Steam OpenXR AER right and left. Eight and seven contacts respectively, reversing those combinations with the reflex and green laser.
- `Builds/unified-20261215/impact/extended-final30.csv` records the 15 accepted runs. Recheck with `python -B verify-extended30.py 142026 142956 144222 144815 145016 145215 145424 143839 150041 143709 145635 150939 151151 151402 151614` from `Builds/calibration-20261215`. 792 matched first collisions in total, 399 hip and 393 sighted. Contacts include grouped effects. They do not represent 792 separate trigger pulls. No additional production defect was demonstrated by this extension.

### Local Steam deployment

At 15:18:48 on December 16 the tested scope30 DLL and symbols replaced the ordinary Steam Legacy scope28 pair. The movement correction is enabled. Hash `2F6DDB552F41542EB440C13E27D97CC25E24E4116B04856551ADF184D1F595EE`. Deployment followed verification of the old pair, launcher, game, payload, candidate and release audit. Independent post-install readback passed for all 358 files, eleven settings paths and both rollback files. No settings or calibration changes. The live rollback receipt is `Builds/calibration-20261215/installed-steam-2F6DDB55-rollback/receipt.json`. Close the game and launchers and run `Builds/calibration-20261215/Restore Steam before scope30.cmd` to restore scope28 DLL `D2913EC147D6DA85AB3772DCCC4F8A10A4BDB24C2A165FDF05D9F61775F7ED38` and its paired symbols. The independent restore drill used a disposable copy. No further gameplay after deployment, no publication. Actual headset comfort, hardware alignment, other GPU hardware and uninterrupted visual motion remain unverified.

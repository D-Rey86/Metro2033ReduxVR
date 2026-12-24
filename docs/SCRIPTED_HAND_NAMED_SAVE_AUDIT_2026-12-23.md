# Beta 12 scripted hand checks, December 23

## Boarding and split arm follow-up

On `codex/beta-12-work`, the new build `scopeboarding23d` supersedes the three overlap findings below. DLL SHA-256 `36D4332B84721D56ABD3CA6A476B7EA785D36B6EE7AB57893BBC4A34E67D78E3`. The menu option to hide scripted arms stayed off for these runs.

- Black Station showed both sets for about two seconds on the old build (085915). The trolley camera uses joint 20 and the reaching arms have no parent. The player also freezes before those arms appear. The early suppression requires the Black Station map, stealth hands, the native movement lock and proximity within two metres of the boarding trigger. The vision later reuses the lock. All five boarding runs covered the gap and kept the animated reach. Suppression ended as the passenger sequence took over. Walking after the ride remains unverified.
- Depository had 240 overlapping frames (090035). A section of the animated pair can disappear while the camera still controls the sequence. After identifying the pair, recheck the same actor, camera, distance and scene on subsequent draws. Both controllers responded after the elevator.
- Dead City had 31 overlapping frames at the car (090220). The game can draw the sleeves on opposite sides of the gameplay draw. Keep ownership while the confirmed animation is active and use the two local rescue tracks for the first frame. Both rescue variants occurred and both hands responded afterward. Count the gameplay arms separately from the detached effect. The door replay (093734) showed zero overlaps over 2,435 animated frames through death. Recovery after surviving that encounter remains unverified.

GOG, NVIDIA, simulated controllers. Each cell gives the trial suffix under `Builds/calibration-20261215` and the animated frame count. All 15 runs had zero traced overlaps. Black Station also had zero gameplay arm leaks across 1,019 locked frames. Both eyes were sampled. Sampling cannot exclude every visual flash.

| Runtime and controls | Black Station | Depository | Dead City car |
| --- | --- | --- | --- |
| OpenXR True Stereo right | 093431 / 181 | 093549 / 3273 | 093317 / 360 |
| OpenXR AER right | 092555 / 181 | 092714 / 3280 | 092442 / 398 |
| OpenXR True Stereo left | 093013 / 182 | 093131 / 3277 | 092859 / 359 |
| SteamVR True Stereo right | 094013 / 124 | 094141 / 2199 | 094330 / 269 |
| SteamVR AER right | 094450 / 123 | 094617 / 2200 | 094808 / 271 |

Profile and audio restoration passed. The private SteamVR session closed. The Steam game matrix remains pending verified Offline Mode. No physical headset or AMD run. See `Builds/boarding23/status.py` and `routes.cmd` for the trace summary and regression checks.

## Original audit before the follow-up

Branch `codex/beta-12-work`, installed build `scopearms23a`, DLL SHA-256 `AA75AACF403FEDB1C79EFC3CD2E654A46D940E155334BCBA6587892DB064C0E0`.

I replayed copies of named saves on the isolated GOG installation with the NVIDIA GPU, OpenXR simulator, True Stereo, right-handed controls and scripted arms visible. I checked samples from both eyes, compared the gameplay mesh decisions with the animated draws, and moved the two simulated controllers in opposite directions and back at the end. A visible response and corresponding changes to the two arms count as a return. A mesh being allowed to draw says nothing by itself about whether the player could see it. Samples can miss brief flashes.

## Scene results

| Named save or sequence | What happened | Trial |
| --- | --- | --- |
| Front Line power switch | Scripted gloves visible, regular pair suppressed, both tracked afterward. | 074935 |
| Cursed bomb placement | Animation visible, regular pair suppressed, both tracked afterward. | 075411 |
| Cursed gas | Animation visible, regular pair suppressed, both tracked afterward. | 075948 |
| Ghosts trolley | Animation visible, regular pair suppressed, both tracked afterward. | 075527 |
| Dry corridor | Animation visible. The regular pair stayed hidden even while the scripted arms left the view. Both tracked afterward. | 075812 |
| Cursed ladder into Armory | Climb and the next chapter's opening both played. Both hands tracked after loading and the opening. An earlier run allowed a sleeve on the first Armory frame. | 075148, 080055, 080719 |
| Armory chase | No separate animated hand pair detected during the chase. Both hands responded afterward. | 080900 |
| Cave gate | Used the existing test positioning helper to approach the gate from the named save. Scripted hands visible and both tracked afterward. Three frames allowed the ordinary mesh at the boundaries. | 080343 |
| Dead City car rescue | Animation visible and both hands tracked afterward. Regular hands and sleeves were eligible alongside the rescue actor on 12 recorded frames, sleeves alone on another 22. No persistent frozen pair seen. | 081035 |
| Polis desk | Scripted arms visible and both hands tracked afterward. One frame at entry allowed the regular mesh alongside an animated section. | 081527 |
| D6 crane | Entered the crane. The animated arms remained visible and the regular pair stayed hidden through 5,961 sampled frames in crane mode. Still operating the crane at the end. | 081319 |
| Defense Town ammo offer | Regular VR arms remained enabled and responded to both controllers. No separate animated replacement detected. | 081712 |
| Defense knockdown and recovery | Scripted arms visible, regular pair hidden during all 770 animation frames. Both tracked afterward. | 081850 |
| Church and D6 cover approach | Both hands responded. No separate animated takeover reached. | 082151, 082450 |
| Trolley Combat into Depot | Regular pair hidden throughout 549 animation frames including 123 with a single animated section. Both tracked in both eyes after loading. | 075040, 080223, 082620 |
| Depository elevator encounter | Scripted arms visible and both tracked afterward on two runs. The ordinary mesh was eligible on 803 frames in the first run and 234 in the second, mostly with only one section of the scripted model drawn. Looking down and around exposed body and sleeve clipping, with no clear frozen pair in the images. | 082007, 082807 |
| Tower elevator and fall | Extended the replay through the fall. Animated arms visible, regular arms hidden for all 1,640 animation frames, both tracked afterward. | 082322, 083617 |
| Prologue grate | The long hold kept regular arms hidden for 13,017 frames. Repeated use input completed the push on replay. Scripted hands visible, both tracked afterward. | 083256, 083840 |
| Dead City door ambush | The scripted struggle was visible. Brief overlap at entry, including two frames allowing both regular sections in the last run. Every attempt ended at the death screen, including held and repeated input. No successful return tested. | 075634, 080510, 082952, 083956 |
| Black Station trolley | **Visible duplicate in both eyes during boarding.** The scripted arms reach over the frozen pair. The extended replay went through the vision to the Polis railcar, where the player was still a passenger at the end. No confirmed return to walking in that continuous replay. The separate Polis desk save did restore tracking. | 083113, 084117, 084351, 084726 |

## What to check next

The strongest reproduction is boarding the Black Station trolley. Load `Black Station Trolly 2nd Hand Issue`, approach `res_drezina_use`, look down about 32 degrees and interact. Compare the ordinary hands before boarding with the pair left over the seat during the reach. Across the first three successful boardings, the renderer submitted two instances of the same 21,762-index Stealth model for about 2.06 seconds. The ordinary player instance remained enabled while the second actor, `stealth_suit_hands`, had no replacement classification. In 084117 this spans frames 2491 through 2670. This measures concurrent submissions. The images establish visibility during part of that interval.

The next engineering check is to trace that actor's parent, interaction target and camera binding in `AlternateEyeActorAdapter.inl` during boarding and compare them with normal passenger and walking states. Do not use mesh identity alone to hide arms. Depository and Dead City car are separate follow-ups for incomplete animated models and transition frames. None of the latter images conclusively showed a persistent second pair.

## Local evidence and limits

Trial numbers are the suffixes under `Builds/calibration-20261215/off-gog-openxr-ts-surface-candidate-*`. In trial 084117 see `xrsim-e30fcd40/capture/mountr_left.png` and `ride00_sbs.png`. The trial files include the input stages, recorded draws, builds, profile checks and audio restoration. Kept paired eye images when removing redundant side-by-side copies. A few asynchronous images were incomplete. Only readable captures were used. Trial 074817 lost the player during loading and was superseded. Trial 075258 missed the Cave trigger and 081149 stopped short of the Black Station trolley.

This was an additional named-save audit. No physical headset, Steam storefront, AMD, AER, OpenVR or left-handed runs in this set. Earlier tests on this DLL, including the Tower knockdown and armored car, are documented separately in the maintainer handoff. No mod, installation or player preference changes.

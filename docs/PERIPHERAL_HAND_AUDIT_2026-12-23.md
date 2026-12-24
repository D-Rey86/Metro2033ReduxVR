# Beta 12 peripheral hands and pause prompts

## Correction after Video Project 215 — 03 Dead City Car

The previous Dead City passes below cover the water rescue only. They
do not establish a pass for the car hood. At 3.38 s the scripted right
hand reaches toward the hood. At 6.10 s both scripted hands are visible
alongside a third hand holding the gun. The gun is still there at 6.50 s
and disappears as the view submerges at 6.53 s. The seven dccar runs
recorded a jump into aqua_melee or aqua_mini_melee. None proved the
hood catch and reach occurred. The installed compatibility log has no
actor or camera trace to identify the owner of the gun during the catch.

Replay 211835 jumped directly into the water. Replaying the same save
with about 0.26 s of forward travel before jumping reproduced the hood
catch in 211959. Compare b01 and b02 in both eyes. The attached
`camera_dummy` carried the scripted hands during `no_move_rot`, while
Metro still allowed weapon use. The existing water check only covered
`dummy_water_death` with the inventory restriction. The baseline allowed
434 of 436 local draws across 218 hood frames, alongside 210 scripted
draws. The presence of the hand effect alone is ambiguous during play.

In `NativeScriptedCameraRead.inl`, scopehood23a recognizes that camera
attachment in Dead City while the movement restriction is active. It
uses the existing suppression of the local arms and weapon attachments.
GOG OpenXR right TS 212206 and AER 212523 allowed zero of 430 and 492
local draws during the catch. Both preserved the reach, underwater
sequence and tracked gameplay recovery. See `Builds/hood23/index.txt`
and `count.py` for replay paths and counts.

| NVIDIA simulator, right hand | True Stereo | AER |
| --- | --- | --- |
| GOG OpenXR | 212206 pass | 212523 pass |
| GOG SteamVR | 213042 pass | 213216 pass |
| Steam OpenXR | 213420 pass | 213536 pass |
| Steam SteamVR | 213653 pass | 213822 pass |

GOG OpenXR left TS 212752 also passed. The small object low in view
matches the lighter before and after the jump. Across nine catches,
`Builds/hood23/verify.py` found 1,927 hood frames, 3,854 suppressed
local draws and 1,862 scripted draws. Checked both eyes on approach,
catch, reach, submersion and recovery. SteamVR eye shots are sequential.
Used complete z0 recovery views where late OpenXR z1 captures were
incomplete. Direct water entry 212918 passed separately. Startup timeouts
212356 and 212650 excluded and rerun. These runs used seated mode,
auto-holster on and scripted_scene_view=4. No physical headset or AMD
replay for this change.

Branch `codex/beta-12-work`. Trial numbers are directory suffixes under
`Builds/calibration-20261215`. Use the storefront and runtime too, since
the same time can occur on different days. Helpers, original sources and
`audit.txt` are in `Builds/peripheral23`. These are muted simulator tests
with seated mode, automatic holstering and scene following. No physical
headset sign-off. Previous standing runs missed several of these windows.

## Local hands

Compared scopepreset23a with scopeperipheral23a on GOG OpenXR True Stereo.
The target is the stationary local grip, including the weapon when present.
Keep independent animated rigs and recover tracked hands after control returns.

| Save | Before | After | Observed boundary |
| --- | --- | --- | --- |
| 01 Black Station | 131516 | 133458 | Trolley ride animates. After fade the native grip stayed frozen into the playable dream. Suppress the Stealth assembly only on the verified Black tracks through the Polis transition. |
| 03 Dead City Car | 130424 | 133144 | The local weapon and attachments remained during the water rescue. Release at weapon unlock while the camera is still attached. |
| 06 Prologue Grate | 130558 | 132959 | The local grip survived into the fall. Follow camera_0001 ownership past the pull. |
| 08 Dry Corridor | 132711 | 132846 | The fixed grip obscured ladder_0002. Dismount restores tracking. Door control 134712. |
| 22 Tower | 131249 | 133320 | The elevator animation overlapped tracked hands. AER 134259 also covered the fall and recovery. |

The common regression check was the grate, including pause, fall and recovery.
Both eyes were checked. Each row used the same scopeperipheral23a build.

| Store | Runtime | True Stereo right | AER right |
| --- | --- | --- | --- |
| GOG | OpenXR | 132959 | 134113 |
| GOG | SteamVR | 135259 | 135459 |
| Steam | OpenXR | 135713 | 135834 |
| Steam | SteamVR | 135955 | 140129 |

GOG OpenXR True Stereo left 134526. Steam Offline Mode verified for tests,
online again at 14:03. Installed DLL 79E30BBF7DEFCE44ADC0E537EB7609BD24BC0113CCA9838E35C6CD1D6F07E732.
Rollback receipt `Builds/peripheral23/installed-steam-79E30BBF-rollback/receipt.json`.

## Pause

134526 and 135955 exposed the intermittent knockout tip. Its standalone X
used the same glyph as the gameplay action and was moved away from its
sentence. In scopeperipheral23b, keep the notebook transform while paused.
In scopeperipheral23c GOG OpenXR left 142527, the door hint used a
standalone X at 1215,1177. It stayed inline in both eyes after turning
24 degrees. The gameplay prompt remained available at the grate.

## 07 Polis Desk

Give the guard time to open the right doors, then enter. On the clock
zoom, the player changes location while the camera stays in the room.
141804 showed the buffered view matched the current camera matrix but
had no valid local camera credit. Metro built its world list facing up
at the clock, while the eyes used additive heading and headset pitch.
The door was a gray rectangle. 141011 showed the same mismatch looking
45 degrees down.

In scopeperipheral23c, VRPose.cpp checks the exact Polis clock track,
matching buffered view and epoch, missing local credit, script state and
expanded visibility. Use the same heading cancellation for the world
list only. Keep existing camera motion and both eye projections.
142234 GOG OpenXR True Stereo restored the door, guard, light and boards
in both eyes with corrected visibility in 340 clock samples. 142700 AER
showed the tiled floor and props looking down 45 and 60 degrees. The
first buffered sample was still at the preceding doorway position.
The original floor itself never vanished in these replays, so the exact
reported floor transition still needs visual confirmation.

## Combined install

Installed scopeperipheral23c on ordinary Steam at 14:44:23. Verified DLL
`3E7807835BC777E98F4F0447F078AF6BB15627F2BBE2B9CF96AD18BE3705B475`.
The previous hands build is preserved in
`Builds/peripheral23/installed-steam-3E780783-rollback/receipt.json`.
From Builds/calibration-20261215 the guarded rollback is
`../peripheral23/deploy.ps1 scopeperipheral23c Rollback`.
Eleven settings files or absence checks preserved. Steam online at
14:44:04. Private sessions closed, save and audio checks passed.

Final grate checks in Builds/peripheral23/audit-c.txt, including
scripted ownership, pause and tracked recovery. No local grip draws
passed during the restricted interval. Simulator coverage only.

| Store | Runtime | True Stereo right | AER right |
| --- | --- | --- | --- |
| GOG | OpenXR | 143314 | 143526 |
| GOG | SteamVR | 142954 | 143133 |
| Steam | OpenXR | 143718 | 143919 |
| Steam | SteamVR | 144038 | 144210 |

GOG OpenXR True Stereo left 142527. The door X appeared on this build.
The exact knockout tip was observed on the original hands build only.
The individual scene replays above are targeted checks, not a full
store and runtime matrix for every named save.

## Settings audit, same installed DLL

The GOG simulator replayed each named save across seven profiles. The
reference uses seated, auto-holster on, right dominant and Follow Cam.
Each column changes only the named setting from the reference, except
for the explicit standing plus auto-holster off interaction. All used
OpenXR and True Stereo except Tower, which used AER for its full fall.
The two grate references marked * are earlier same-DLL replays.

| Save | Reference | Standing | Holster off | Standing + off | Original | Free Look | Left |
| --- | --- | --- | --- | --- | --- | --- | --- |
| 01 Black Station | 174633 | 175138 | 175642 | 180147 | 180652 | 181156 | 181701 |
| 03 Dead City | 172649 | 172939 | 173228 | 173517 | 173806 | 174055 | 174343 |
| 06 Grate | 143314* | 171925 | 172056 | 172224 | 172352 | 172520 | 142527* |
| 08 Dry ladder | 172826 | 173115 | 173404 | 173653 | 173942 | 174231 | 174519 |
| 22 Tower | 174911 | 175415 | 175920 | 180425 | 180929 | 181434 | 181938 |

The three selectable menu values are Original (0), Free Look (3) and
Follow Cam (4). The menu's save reader maps 1 and 2 to Original. The
optional hide-scripted-arms feature was off to preserve legitimate hands.
Neither the inventory lock nor the camera target and joint checks read
seated mode, dominant hand, auto-holster or camera preference. The
unarmed fallback checks the actual weapon state, equipment and recent
effects. It is excluded when a separate performance owns the hands.
The Black Station dream path also requires the Stealth suit and authored
hands. The Dry ladder exclusion remains specific to ladder_0002.

The restricted windows had no admitted local hand draws at the grate,
the rescue, the ladder, the elevator or during the Black Station dream.
Controller solves resumed after each event. Black Station reached Polis
in all seven trials. The initial 7–10 local submissions during the fade
preceded the inventory lock. Six targeted entry captures were completely
black in both eyes. No evidence to extend suppression into the trolley ride.

Tower's later fall is separate from its elevator. No frame recorded both
an admitted local hand draw and a preserved animated draw during the fall.
There were five isolated frames between animated draws when the animated
packet was absent and the local packet was allowed. They occurred in
174911 (+215), 180929 (+294), 181434 (+141, +227) and 181938 (+1402),
relative to disable_mov_and_cros. No controller solves during the fall.
Possible single-frame flicker remains unconfirmed. To investigate, capture
those exact submissions with both eye images before changing ownership.
Blindly extending a previous decision risks suppressing returning hands.

Evidence in Builds/consistency23 includes index.txt, results.txt, events.txt
and cpp2.log. Exclude 171704 and 171823, whose temporary test labels
failed to select the simulator. Both profile audits passed. The updated
test_native_camera_credit_adapter.cpp provides the three missing mock
frame markers and tests their expiry and world-draw exclusions. All 117
C++ test programs passed. No shipping code, settings or installs changed.

As a cross-check, GOG standing with auto-holster off and Free Look passed
the grate on OpenXR True Stereo 182207 and AER 182335, SteamVR True Stereo
182504 and AER 182643. All four preserved the animation, admitted zero
restricted local draws and recovered tracking. The storefront comparison
uses the previous Steam runs above. This is a controlled settings sweep,
not an exhaustive cross-product or a physical headset test. Of the 39
profile and runtime checks, 37 were new GOG runs. Repeated captures were
trimmed after review. The paired evidence and timelines remain on D.

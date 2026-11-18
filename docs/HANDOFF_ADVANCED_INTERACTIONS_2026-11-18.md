# Advanced interactions and Legacy compatibility

This handoff covers `codex/advanced-interactions` from `864cc9b` through the
November 18 closeout. The branch began with empty-hand Grip interactions and
grew to cover immersive pickups, corpse handling, haptics, campaign regressions,
store compatibility and analog movement. The
[November 16 campaign handoff](HANDOFF_LEGACY_CAMPAIGN_OPENXR_2026-11-16.md)
remains the reference for AER, prior campaign surveys and Metro OFXR packaging.

## Interaction and pickup controls

- Either empty hand can use Metro's interaction action with Grip. A qualified
  world item, held object or equipment gesture can claim the press before it
  reaches native Use. Inventory, journal, calibration and scripted ownership
  retain their own input gates. The narrow native token replacement changes
  the gameplay Use label to **Grip**. The broader controller-specific prompt
  prototype remains a development build option.
- X retains button reload, including when manual reload is enabled. In
  left-handed mode the corresponding primary face button is on the right
  controller. The shortcut uses native reload eligibility and stays separate
  from Use. Native reload-on-empty is selected by disabling Manual Reloading
  and restarting. The Duplet follow-up preserves the native barrel state
  around button reload and the physical sequence.
- **World Items** and **Weapon Ammo** each offer **Immersive**, **Click Grip**
  and **Both**, with Immersive as the default. Each Immersive mode suppresses
  its corresponding pickup prompt. World pickups include medkits, filters,
  gas masks, loose ammo and bolts, grenades and throwing knives, diary pages
  and safe keys. The physical path carries the item and takes it on release
  in the torso region. Releasing it elsewhere sets it down. Immersive World
  Items retains a short, aimed Grip fallback for supplies when no physical
  grab claims the squeeze. Testing covered
  the initial red cases, locker line of access, medkit/filter deposits, mask
  replacement and the required Hunter revolver. The authored mission pickup
  uses the game's story transaction rather than the ordinary shoulder swap.
- A held world firearm switches weapons only when released at either
  shoulder. It replaces the equipped gun or the last-drawn one when
  holstered, and drops the old gun. The torso region takes ammunition. A
  free-hand pull can remove ammo at the receiver, with a separate authored
  Kalash magazine fit. Click Grip supports aimed ammunition collection.
  Chambered rounds and reserve capacity are handled through native setters.
  The generic route covers the native weapon descriptors and includes
  specific feed updates for barrels, the Revolver and Helsing bolts. The
  fixture matrix includes loaded/empty, partial reserve capacity, chamber
  state, both shoulder regions and separate ammo-only gestures. Physical
  latch/receiver feel across the full arsenal remains a playthrough check.
- The player's waist **reload** pouch is disabled in release and its
  implementation/resources are retained. Use the free hand over its own
  shoulder for a fresh magazine or round in either handedness. Hold the
  support-hand trigger during the squeeze for military ammo on weapons that
  support it. Reserve grabbing, physical latch handling and bolt reach use
  the tighter ownership gates and broader intended grab areas added here.
  The shoulder squeeze no longer also toggles the flashlight. A fresh
  empty-hand temple tap still turns it on or off.

Implementation anchors include `GripInteract.h`, `ImmersivePickupNative.inl`,
`WorldWeaponAmmoNative.inl`, `NativeVRGameplayPrompt.inl`,
`ManualReloadInput.inl` and `ManualReloadShoulder.h`. Local receipts are in
`Builds/advanced-interactions-20261116`, `advanced-world-gun-controls-20261117`,
`reload-shoulder-20261117`, `flashlight-ammo-20261117`, and
`manual-x-reload-20261118`. The flashlight receipt records 29 rounds
transferred and an independent temple toggle on each runtime.

## Corpses, collision and crouch

- VR hands and weapons can pass through dead human bodies. The body still
  uses its native ragdoll collision with the level. Corpse grabs and world
  pickups win over worn items, and a corpse contact wins over a gun underneath
  it. Locker and shelf access uses the existing contact/visibility paths.
  Collision was kept for level solids and narrowed with measured per-item and
  hand geometry. Gun and hand contact corrections cover tighter approach,
  glancing release and the scripted-world depth issues found in the prologue.
- Lootable dead humans offer a separate belt **loot** pouch when the hand
  approaches. It presents and transfers the corpse's native loot contents
  that the player can accept. Physical weapon drops remain separate. The
  disabled player waist reload pouch has no bearing on corpse looting.
- Either hand can hold a native torso or limb contact and drag a body.
  Two hands provide a steadier lift, including over obstructions when the
  body fits. Force is distributed over existing ragdoll parts so the held
  joint alone does not carry the whole weight. The rendered wrist follows
  the selected bone, reach is bounded, and thumbstick retreat is constrained
  while the body catches up. Holding on while standing up, regrabbing after
  release, cloth/outfit handedness and articulated lifts had separate fixes.
  The native detector follows the moved body in the distance/visibility
  fixture. A full stealth run past live patrolling guards and physical
  lifting feel across every corpse variant remain open.
- B-button crouch lowers the camera further. Physical crouch is a separate
  path that reaches the native capsule, including the prologue grate, while
  retaining the tracked headset height. The reset logic clears stale
  crouch/standing references on checkpoint load and later establishes the
  new camera state. The seated mode behavior follows its inherited native
  gating. The isolated crouch and corpse runs used both runtime paths where
  recorded and preserve the separate headset reports about difficulty
  grabbing prone bodies.
- Advanced PhysX was investigated after reports about collision and ragdolls.
  Targeted checks observed the native features and the mod's bounded collision
  behavior with the setting in use. The setting stays user-selectable.
  Broader GPU/driver coverage is open. Medium Quality remains enforced by its
  separate native rule.

Implementation anchors include `CorpseGrabNative.inl`, `CorpseLootNative.inl`,
`WorldCollisionNative.h`, `WorldCollisionRuntime.inl`, `NativeArmSolve.inl`
and the physical crouch path in `VRPose.cpp`. Evidence roots include
`Builds/advanced-corpse-drag-20261116`, `advanced-corpse-reach-20261116`,
`advanced-corpse-natural-lift-20261116`, `advanced-corpse-regrab-20261116`,
`advanced-corpse-stand-20261116`, `advanced-priority-mirror-crouch-20261116`
and `prologue-hunter-regressions-20261117`. The local sensor fixture tests
near/far/near or visible/occluded/visible cases against the actual native
detector. It does not substitute for NPC behavior over a complete encounter.

## Controller haptics and bHaptics

Controller patterns vary by weapon, strength and weapon/support hand. The
event sources cover firing, nearby grenade blasts, damage, hard landings,
authored vibration accents, dry trigger pulls, meaningful contact and
calibration-ready gameplay interactions. Additional hand-specific cues cover
grab/stow, a shoulder swap, successful mask-filter and syringe use, pressure
or charger strokes, and eligible reload actions. Contact emits a short tap
with a separation threshold so sliding does not flood the controllers.
SteamVR uses bounded pulses, and the bridge's `MetroOpenXRSubmitHaptic` export
uses the existing per-hand OpenXR haptic action with variable strength.

**bHaptics TactSuit** is optional and defaults off, with a separate strength
control. Pair and start the vest through bHaptics Player. The mod uses a local
WebSocket transport with a bounded queue and event-specific frames. The vest
follows directional damage relative to the view, including distinct pistol,
automatic, rifle, shotgun spread, heavy, pneumatic and energy patterns.
Explosions use a broad blast with distance falloff. Damage coverage also
includes mutant contact, burns, falls and other native injury paths, radiation,
suffocation and anomaly effects. A two-beat low-health heartbeat uses separate
strong/weak pulses and stops on recovery, death, or loss of gameplay ownership.

Prologue vest work covers the approaching car, the shove, the circling-mutant
rumble, melee contact, knockdown and vehicle crash. Campaign work uses both
measured authored camera-rumble tracks and native events, including an
authored single-motor route and anomaly timer tracks observed in Black Station.
Suffocation uses native damage state plus verified authored tracks where
available. Its shared route was chosen to work across areas. Per-area coverage
and rare unobserved scripted moments are still playthrough checks.

Trolley travel uses the moving native rail vehicle in the rider or camera
attachment chain. It plays soft alternating lower-vest pulses tied to speed.
Depot, Chase, Dark Star and Trolley Combat emitted ride frames on both
simulators. The cue stayed quiet on foot and while mounted but stopped.
Different event channels preserve overlaps with recoil and damage cues.

Implementation anchors are `GameplayHaptics.h`, `VestHaptics.h/.cpp` and the
native event routing in `VRPose.cpp`. Evidence is under
`Builds/haptics-20261117`, `haptics-followup-20261117`,
`haptics-interactions-20261117`, `equipment-haptics-20261117`,
`metro-bhaptics-20261117`, `vest-directional-20261117`,
`vest-health-damage-20261117`, `vest-scripted-suffocation-20261117`,
`vest-prologue-20261118`, `vest-campaign-20261118` and `vest-trolley-20261118`.
The receipts distinguish native gameplay events, isolated injections,
controller API output and mock bHaptics Player packets. They do not establish
the feel of the finished patterns on physical controllers or a TactSuit.

## Campaign, OpenXR and stores

- The Depository Librarian's fatal grab now follows the native creature joint
  camera. Dustin confirmed the view in his headset. That encounter is a lethal
  grab. A true mid-combat tap-interact struggle was not captured, and its
  actual camera behavior remains an open check. The code qualifies the common
  creature attachment and keeps the rule separate from normal story scenes.
- A New Game could lose the opening rifle and leave the right-hand animation
  and controls in the wrong state. Native scripted assembly ownership now
  preserves the rifle inventory and grip handoff. Fresh New Game fixtures
  verified the rifle through the ladder and in the player's hand afterward on
  OpenXR and SteamVR. A previously affected save may already lack that rifle.
- The prologue and Hunter follow-ups cover the B-button versus physical
  crouch distinction, red cases and lockers, filter/health deposits, the
  Hunter authored camera direction, world occlusion of hands during the
  affected cutscene and the required revolver pickup. Recheck edge cases
  from a fresh playthrough with the hardware if they recur.
- For a black OBS Mirror in OpenXR, `OpenXROBSMirrorCompatibility=1` in
  `metro2033vr-runtime.ini` selects the existing submission path's 8-bit sRGB
  eye format. It is a process-local option. True Stereo/AER and optional Metro
  OFXR stay on their documented rendering paths. Actual OBS viewing with the
  user's installed mirror setup remains an acceptance check.
- Steam checks the selected Legacy branch and the exact installed executable.
  GOG checks the title marker and its exact Legacy executable. The launcher
  and Direct3D proxy block unsupported versions, with store-specific rollback
  instructions. Both stores use the `metro_2033_redux_legacy` branch. In
  GALAXY use **Manage installation → Configure → Installation → Beta channels**.
  The package installer discovers both stores and keeps GOG's root settings
  file separate from Steam's numbered profile.
- GOG Legacy's loaded engine code matches the Steam Legacy engine apart from
  a Steam-account initialization branch. GOG uses its own save/config
  location. The isolated GOG executable passed Depot/Continue and Medium
  protection on both runtimes. The Next-Gen guard was exercised with a
  Next-Gen binary in a GOG-marked fixture. Epic's installed copy was Next-Gen,
  with no available Legacy rollback in the user's setup. Epic and all
  Next-Gen work remain parked. Keep the separate Next-Gen worktree/archive.
- Thumbstick movement now compensates for Metro's per-axis deadzone after
  applying the existing radial response. With the right stick assigned to
  walking, shallow inputs lost a movement component on the old build.
  Tested angle error fell from 33.42° to below 0.006°, with straight-line
  speed and neutral release verified. Those tests used the Steam and GOG
  copies on both runtimes. They do not date when the user first noticed the
  behavior.

Evidence includes `Builds/creature-struggle-camera-20261117/installed.json`,
`openxr-new-game-right-hand-20261117/installed.json`,
`prologue-hunter-regressions-20261117`, `legacy-launch-check-20261117`,
`epic-nextgen-20261118/identity.json`, `gog-legacy-20261118/installed.json`
and `diagonal-movement-20261118/acceptance.json`.

## Pre-release items

- Both OpenXR and OpenVR are required for Metro runtime acceptance. Use the
  same build and comparable save, and record which runtime and graphics
  adapter actually rendered. Use the documented Galaxy XR and Virtual Desktop
  setup for the user's headset acceptance. The simulator profile is a test
  fixture. It does not identify the user's physical controllers.
- AMD's integrated Radeon test reached OpenXR submission with matching
  adapters, but its two game-scene eye captures were pixel-identical. The
  SteamVR run exposed an adapter mismatch and a compositor failure on retry.
  Physical AMD headset compatibility and usable stereo are pre-alpha checks.
  See [the performance notes](PERFORMANCE.md).
- No automatic OFXR PR monitoring is requested. Dustin will check upstream
  manually. The 16-bit PR discussion and older bridge work are recorded in
  the [campaign handoff](HANDOFF_LEGACY_CAMPAIGN_OPENXR_2026-11-16.md). Separate
  Next-Gen/DLSS support remains parked.
- Keep the real saves, calibrations, any active desktop/VR session and the
  verified previous binaries. `Builds` contains private evidence, fixtures,
  required build inputs and rollback pairs. It is ignored rather than a
  disposable directory.

## Closeout build and verification

The local Release x64 build, checks, package and receipts are under
`Builds/advanced-interactions-closeout-20261118`. The branch's pickup,
collision, haptic and movement defaults are compiled into `d3d11.dll`.
The resource audit re-read all 48 embedded reload assets and verified their
SHA-256 values, including the Duplet and turret resources. It also verified
the presence of equipment resources and the absence of 46 development-only
names. This branch added no external gameplay asset that required embedding.

The OpenComposite bridge patch retains the weighted haptic export. Temporary
frame, grip pose, controller axis and experimental mirror traces were removed.
The rebuilt OpenXR bridge retains the OpenVR client factory and weighted
haptics exports and contains none of the old trace marker strings. Ordinary
startup compatibility messages remain available. Test instrumentation and
unique captures live in the ignored fixture directories on `D:`.

| Closeout binary | SHA-256 |
| --- | --- |
| `d3d11.dll` | `9A917E8AFFE92DF3DB8DAA068D1074CD557AA3FBF8F7EF4CC8B529D1BF670D8D` |
| `d3d11.pdb` | `578EAF85222D81D57111B12D72C64AD111C62458286EC545D3A6BE5262DBFF01` |
| `metrovr_openxr.dll` | `984C5E580A325BA3A59A0A40FE44B124DD63DF756E59C5F0CD18C8E0BE08B547` |
| `Metro 2033 Redux VR.exe` | `494452692ACE6144A37A181DC5CDC25A69DFB6F4851E2426C0EC15EAF8E4744A` |
| Existing `openvr_api.dll` dispatcher | `C3DD40A2C99525A7ACAEBE2B200C63BB8E9455D48843A075585E101A310198E2` |
| Existing `metrovr_steamvr.dll` provider | `BAB8AC6EF64E68A9CA53315B0014D131088584B2EFDFA6DB511D67EC03CFCB4A` |

- `Tools/run_tests.ps1` passed, including all 100 C++ suites and the public
  Python and PowerShell checks. `public-tests.log`, `mod-audit.log` and
  `bridge-audit.log` record the results.
- The final Steam simulator smoke used the same Depot campaign fixture on
  OpenXR and OpenVR. Both entered gameplay and observed the native trolley
  moving at about 5.28 m/s. The mock Player received 18 front vest pulses
  in each run, with median gaps of 434 ms and 437 ms respectively. The
  `directional-campaign-suite-rail-focused-*` run logs in
  `Builds/vest-health-damage-20261117` and corresponding samples in the
  closeout directory identify these runs. An earlier test attempt hit a
  stale chapter transition and a fixture request-file sharing race. The
  focused reruns used a single named checkpoint and bounded file retries.
- The final GOG simulator smoke used the same Dry walking fixture on OpenXR
  and OpenVR with movement on the right stick. Both preserved both axes for
  all tested diagonals, reached full forward speed, and returned to zero
  on release. The matching `gog-directional-campaign-walk-*-closeout-final`
  receipts record native axes and simulator/runtime evidence. The OpenXR
  bridge presents the OpenVR client API to Metro. Its simulator log confirms
  that the actual graphics session and submission used OpenXR.
- The packaged payload was staged through `Packaging/Build-Package.ps1`, with
  the launcher, both runtime providers, source and license bundles, and the
  optional Metro OFXR layer. `Tools/test_tester_installer.ps1` passed on
  isolated fixtures, covering Steam and GOG Legacy installation, graphics
  enforcement, profile discovery, rollback and unsupported Epic rejection.
  See `installer-tests.log`. The package directory is a local verification
  artifact.

OpenXR and OpenVR simulator passes add release-build coverage for the paths
listed here. See the preceding feature sections for earlier evidence and the
remaining headset, vest, OBS and campaign checks.

## Installed builds and rollback

The verified closeout is installed locally in Steam Legacy at
`H:\Games\Steam\steamapps\common\Metro 2033 Redux` and GOG Legacy at
`G:\Games\GOG Galaxy\Metro 2033 Redux`. The two game executables hash to
`183EF65212E351C55A2832C3F3C8B04616B153697913D33B1E27683163F14E15` and
`1C67EA9FB9B13B5A17440535AC547C363EE9C9A3629BCC5870ACC3829D2B5A3F`
respectively. Both stores received the cleaned Direct3D DLL and OpenXR
provider. Steam also received the matching symbols and Legacy-aware launcher.
GOG already had the matching launcher. The dispatcher and SteamVR provider
were verified in both installs. The existing runtime choice and saved menu
preferences were preserved. bHaptics remains opt-in.

`Builds/advanced-interactions-closeout-20261118/installed.json` lists every
installed target, the previous and current hashes, and the preserved
configuration hashes. To restore the immediate previous build, exit Metro
and use File Explorer to copy the files from the closeout's `rollback/steam`
or `rollback/gog` into the corresponding game folder above, accepting the
replacements. All replaced files have backups. The previous `d3d11.dll`
hash on both stores is
`242F7D829622F842246FBDAA4858C8CC1C5C5C74AC5853989241C6D44C6452C4`.
Keep the existing saves and settings in place during that rollback. Use this
file snapshot for the development-build update. The general uninstaller uses
the original installer record and preserves post-install file replacements.

`main` is the local integrated branch. Keep `codex/advanced-interactions` as
the feature history and `864cc9b` as its starting point. The closeout does
not authorize a GitHub push or a published release.

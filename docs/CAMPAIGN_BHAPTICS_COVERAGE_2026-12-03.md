# Campaign vest effects

The December 3 audit compared the authored sound identifiers in all 27 Metro 2033 Redux campaign maps with the game's sound bank and the existing vest effects. The maps reference 60 distinct identifiers covered by the new matcher. Including sound-bank variants, the matcher recognizes 84 exact names. The separate `000` map also references a supported pressure gate.

The vest responds when Metro dispatches a matching effect within range of the player. A nearby door kick produces a short directional impact. Falling masonry produces a longer, lower pulse. Ice cracking and a crate sliding have a short reach. Thunder carries farther. When several pieces of the same structure fall together, a stronger impact can come through without every piece restarting the vibration.

## Map evidence

The count is the number of mapped identifiers present in each level's data. The same identifier can appear in several maps. The examples describe sounds the map can dispatch. Only Ghosts received a gameplay replay for this change.

| Campaign map | Identifiers | Representative effects |
| --- | ---: | --- |
| Tower prologue | 9 | Heavy steel door, pressure gate closing, metal crashes. The existing prologue thunder takes precedence. |
| Hunter | 8 | Falling pipe, debris crash, left and right pressure-gate leaves |
| Exhibition | 3 | Brick collapse, heavy door opening and closing |
| Chase | 1 | Metal crash |
| Riga | 1 | Crate being pushed |
| Lost Tunnels | 12 | Heavy metal impacts and doors being kicked open |
| Market | 3 | Kicked wicket door and pressure-gate leaf |
| Dead City | 4 | Timber collapse, indoor thunder, metal impact |
| Dry | 2 | Timber collapse and kicked metal door handle |
| Ghosts | 8 | Anomaly slamming a door, ghost train crash, loose metal, thunder |
| Cursed | 1 | Collapsing timber |
| Armory | 2 | Large door crash and heavy door closing |
| Front Line | 6 | Brick collapse and heavy door impacts |
| Trolley Combat | 10 | Falling pipe, falling stone, pressure gates and metal crashes |
| Depot | 8 | Breaking wood and falling masonry |
| Defense | 7 | Debris, stone falls and door breaches |
| Outpost | 1 | Kicked metal door handle |
| Black Station | 7 | Timber collapse, door breaches and falling stone |
| Polis | 5 | Heavy doors and individual pressure-gate leaves |
| Alley | 14 | Library doors, falling chandelier, cracking ice, large icicle and demon wingbeat |
| Depository | 2 | Metal and wicket doors being kicked open |
| Archives | 6 | Falling pipe, stone and metal debris |
| Driving to Sparta | 2 | Thunder |
| Dark Star | 6 | Metal crash, thunder, heavy steel door and hand-operated gate |
| Cave | 8 | Breaking wood, door breaches and moving pressure gates |
| D6 | 6 | Falling metal and pressure gates |
| Tower finale | 17 | Elevator fall, two elevator impact strengths and falling stones. The existing finale thunder takes precedence. |

## Verification

In the isolated Steam OpenXR True Stereo transport replay of Ghosts, Metro dispatched the anomaly door slam 3.3 metres from the player. The vest submission had the same game timestamp. The test receiver recorded a 100 ms pulse at 40% on the right side of the front and back panels. Two later metal crashes at 66.3 and 76.1 metres produced no campaign impact. The existing anomaly vibration remained active. The automated vest tests also check the resource names, motor direction, attenuation, range cutoff and suppression of closely spaced impacts. Physical vest feel and individual playback of the other chapters remain unverified.

The exact names, ranges, strengths and durations are in [CampaignVestCues.h](../ThirdParty/3Dmigoto/DirectX11/CampaignVestCues.h).

## Scripted falls

| Scene | Evidence from the isolated Steam OpenXR replay | Vest behavior |
| --- | --- | --- |
| Defense knockdown | Two baseline replays reached the fall without a vest submission. The camera descended to its lowest point 1.42 seconds into `camera_shock_0_0_fall_0_new` and rebounded. | Build D46 plays the existing knockdown pattern when the animation crosses that point. The test receiver recorded one 175 ms pulse at 76% across the front and back. It arrived within one game frame of the measured low point. Standing back up produced no second pulse. |
| Depository elevator | Starting from a copy of the gun-stuck save, the replay entered the elevator trigger and continued to the game's `scene_with_lift_finished` signal. The authored graph routes both the Librarian strike and the later `tag_player_fall_down` event through the player's health check. | At full starting health the existing damage path already produced two 105 ms pulses at 72%, approximately 2.04 and 28.43 seconds into the scene. Each coincided with a loss of health. |

### Trolley Combat tank rocket

A controlled replay on a copied mounted-trolley save triggered Metro's own `tank_rocket_1` sequence. At a measured 25.5 metres from detonation, the vest receiver recorded a 220 ms pulse at 56% on both panels. The mod submitted it 20 ms before the engine dispatched the explosion. This was the existing scripted rumble, outside the 15-metre radius of the separate proximity blast. A second pulse for that detonation would duplicate the impact.

The level also has an independent camera shake when the projectile passes within 8 metres. The replay did not enter that trigger, so vest timing for a close flyby remains unverified. Evidence is in `Builds/campaign-vest-audit-20261203/follow-rocket-impact-packets.jsonl` and the corresponding `vestproof-db59f121` replay.

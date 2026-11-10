# Scene occlusion with collision off

The collision menu setting previously selected both physics constraints and
viewmodel depth. Turning collision off restored Metro's compressed foreground
depth, which could draw the hands and weapon over nearer world surfaces.

The tracked gameplay hands, weapon and matching equipment passes now use the
existing scene depth range when collision is off. They can move through objects
and are occluded by nearer depth-writing surfaces. The collision-on path still
uses its existing native-context gate. Scripted presentations, journal, charger,
gamepad and main-menu exclusions remain in the shared eligibility check.

The scoped native viewport and deferred equipment range were tested on hardware
D3D11 and WARP. In both eye targets the foreground control drew a hand through
a nearer surface. Scene depth hid the same hand behind the surface and displayed
it in front. The scope restored the native viewport, and the collision-off path
performed zero physics-context checks. Both Release x64 configurations, the public
suite and release binary audits passed. In-game headset appearance remains unverified.

## Installation and rollback

Candidate 01 is installed in Steam Legacy and isolated Legacy. The saved collision
setting remains on in Steam. **Controls → Hand and Weapon Collision** switches
contact on and off live.

| File | SHA-256 |
| --- | --- |
| `d3d11.dll` | `8ed83982c5d8cfa0c0fa0a00bc5c50a8f49b9bca3a448aca1331c34c2e4c1b5e` |
| `d3d11.pdb` | `97fccece091a20d39b47aee6c1706a800a1124db6c2297b324f5fdb0d511e1d9` |

Private evidence, installed path seals and the previous verified DLL, PDB and
launcher pin are under `Builds/collision-off-world-depth-20261109`. Restore the
paired files and pin from `baseline` with Metro closed for rollback.

# Chest lighter — 2026-09-29

User requested a closed lighter between filter/syringes; grab once to open the
existing native hand lighter, fresh left grip anywhere on torso/waist to stow.

## Candidate and accepted baseline
Installed candidate DLL: 13D74696B71F9439258EC956F873FDB25BF126F82E0E60298653E3FC3E0F555B.
Package: Builds/lighter-implementation-20260929. Baseline folder preserves source
and accepted DLL/PDB 7D6075B57F060A3684E668A368A87C8CEEE40B12E15660BD31822D179560D09B.
The user accepted that baseline's syringe finger clearance before this work.

## Evidence and implementation
- Archive HUD lighter is closed in stored geometry: 752 vertices/2499 indices,
  three rigid bone groups. Original packed positions/normals/UV preserved; palette
  remapped to identity. Native scale 3/8192, exact bounds centre (-153.5,-15,23).
  Rotate authored cap axis +Z to body +Y. Body anchor (0,-.25,.10) metres.
- Existing D3D11 private opaque material adapter, one draw per eye while stowed.
  Uses shared coordinator, camera, depth range and environment; no added surface,
  camera, per-frame allocation, file access, object search or GPU readback.
- Closed copy hides on native lighter state/recent native draw (including journal).
  Held lighter renderer, hand placement, animation, flame and audio unchanged.
- Input action table names `lighter` as 0x42. Equipment +48 method at +4F8D30
  dispatches +4FAE20 -> active item event 0x13 -> +2AB820. The full native action
  is invoked on the existing input-dispatch thread after player identity, native
  state, gameplay and method/signature checks. Native restrictions remain intact.
- Read existing equipment cache (+E8 validity, getter identity +4F70D0); primary
  type mapping 0/1/2/3 -> cached item types 1/2/16/6. Native auxiliary-item +504
  equals 0x13; +2D8 0x25/5/0x26 tracks lighter presentation. No per-frame scan.
- Fresh grip owns the entire press through release. Native stow takes precedence
  over charger/mask/filter/syringe acquisition. Journals and menus block grabs.
  Body stow volume spans torso/waist/hips on all sides; opening uses rendered palm
  contact against exact lighter bounds plus the existing equipment-style tolerance.

## Validation and limitations
- Release build, 14-name release-binary audit pass.
- 256 input checks; existing filter 83 and healing 163 regression checks pass.
- 257 D3D11 hardware cached-asset/state-isolation checks pass. WARP invocation
  unavailable on this machine (process exit C0000135); do not claim WARP pass.
- LIVE private runtime PID65424: measured rendered palm transform used to position
  the simulated controller at the new chest mount. Body grip changed native item
  state 00/FF -> 25/13; compositor capture open.bmp shows native hand, lighter/flame.
- LIVE stow at separate lower-body location (.20,-.60,-.10) returned 00/FF.
  Second open/stow cycle over syringe row also passed. Read-only state confirmed
  syringe held=-1, filter/mask not held, charger visual=0 after stowing.
- No headset visual acceptance yet for chest placement/material appearance. Closed
  raw geometry was inspected offline; native in-hand view confirmed by compositor.
- No save changes or audio archive edits made by these tests.

## Private test environment notes
The older simulator binary rejected pose commands and its controllers eventually
entered standby, causing the game's active role lookup to return invalid indices.
Do not treat those failed shortcut attempts as a game-input regression.
Fresh existing driver source build and isolated profile are in the candidate
package's sim-controller and runtime directories. Pose protocol selftest passed;
private power.turnOffControllersTimeout=0 and pauseCompositorOnStandby=false.
No normal SteamVR settings were edited. Runtime eye captures use the MT-built
sim-controller/metro_sim_client.exe. Research helpers/captures are private Builds.

## October 19, 2026 — holstered body visibility

C113 distinguishes a completed empty primary slot from an unreadable native item.
Previously, holstering produced kind/state FFFF/FF and the lighter lookup rejected
that as unknown, hiding the closed body model. Both completed and pending records
must now be explicitly FFFF/FF to report a known stowed lighter. Other invalid or
transition states retain their previous rejection. Equipped and journal item
lookups still use the same native cache, type checks and auxiliary animation data.

Visibility is separate from action availability. An empty slot does not supply a
native item for opening the lighter, so it cannot acquire a body lighter press or
dispatch a native lighter action. Existing native-use restrictions remain intact;
this fix does not implement lighter use with an empty primary slot. Native recent
lighter draws still suppress the body copy. No render resources or transforms
changed, and no searches, allocations, logging or readbacks were added.

Private Lost Tunnels runtime comparison reproduced known=1/out=0 with the gun
drawn and known=0/out=0 after holstering in C112. C113 retained known=1/out=0 after
holstering and displayed the closed body model. Drawing, native left-hand lighter
pickup/flame, torso stow and a second holster passed. CPU checks cover all four
empty-record sentinels and mismatched states, plus the existing ownership/menu/
journal interaction table. Exact installed hashes and restoration receipt are in
the current AI handoff. Physical headset confirmation remains Dustin's check.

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


## October 20, 2026 — usable lighter with holstered primary (C117)

Supersedes C113's empty-primary use limitation above. Fresh left grip on the
body lighter now opens Metro's own lighter while the primary remains empty.
Release and grip again at the torso to stow. Drawing a gun while this lighter
is out preserves its stow route. The original equipped-weapon action is retained.

### Measured cause and native contract

The regular action 0x42 requires a selected primary actor. Holstering makes
both completed/requested primary records FFFF/FF; the saved gun's auxiliary
animation state becomes 0E (inactive). It cannot service lighter event 13.
The cached type-6 actor accepts the event and changes its private flag, but
produces no lighter draw with the primary empty. Neither route is shipped.

The actual lighter is cached equipment type 19 (0x13), with interface vtable
A9E4F0 and actor at interface minus 430, owned through interface minus 318
by the current player plus A0. Its native D0 method (33A440) opens it using its
own animation machine; E8 (33A570) closes it. Native permission 1CE728 invokes
33ACD0 and rejects transitions 1/2/6/7. Preserve these native guards and exact
entry signatures, including the 40 REX prefix on the close method.

The lighter's state at interface +228 is separate from weapon +2D8. In live
empty-primary tests it goes 7F -> 1 -> 3 (held idle), and 3 -> 2 -> 0 on stow.
States 1 through 7 are presented; 0 and 7F are hidden. Native methods supply
model, holding hand, flame, sound and animation. No asset/particle substitute,
primary record write, render surface or extra per-frame scene search is added.

NativeEmptyLighter.inl admits opening only on this mod's fresh, completed,
quiet holster, with matching equipment and native object identity. Existing
inventory/script/menu restrictions and transition permission remain enforced.
An atomic equipment identity retains stow ownership while a gun is drawn and
through the close animation; hidden native state releases it. When the native
primary itself owns auxiliary 13, the original full action takes precedence.
No stale equipment pointer is dereferenced. Scene objects remain engine-owned.

### Verification and install

Candidate: Builds/lighter-empty-hand-20261020/candidates/c117-independent-lighter-02.
DLL SHA256: F670D83B3E224E04D41DD6C356DD9E572CECBEBB4B0748799B7761E4ECE7A00B.
PDB SHA256: 81F6520FD3227405A58071DFA8E5863217639A7D8F4DDBD2E0C988E12BA33A41.
Baseline C113 DLL: 9A952F1CAA66744844E494585B65A7A4F6BF0F66E8C8D875D9B5FAD812129327.
Fresh pre-task save/settings/runtime-profile and DLL/PDB backups are in that
ignored task directory; restore from its runtime-baseline.json, not older trials.

LIVE: isolated SteamVR, Lost Tunnels checkpoint, PID46804:
- First grab after holstering, with no prior native lighter warm-up, shows native
  lighter, holding hand and flame. Both primary records stay FFFF/FF throughout.
- Stow returns actual lighter to 0/hidden and clears retained ownership. Repeat
  open/stow works; body lighter returns. Consumable counts unchanged.
- Draw gun with independent lighter held, then stow: primary returns to 1/1,
  lighter remains held and can be stowed without reholstering.
- Original equipped-weapon native open/stow remains 25/13 -> 00/FF; independent
  ownership stays null. Holstering this regular native presentation closes it.
- VR and pause menus reject torso-grip stowing; actual lighter stays in state 3.
  After resuming, a fresh grip stows normally.
- Compositor captures and read-only state records: c117-first-open*,
  c117-first-stow*, c117-drawn-with-lighter.json, c117-stowed-after-draw.json,
  c117-native-*.json, c117-vr-menu-blocked.json, c117-pause-blocked.json.

SOURCE/BUILD: Release build, sealed source hashes, 36-name development-boundary
binary audit, 256 auxiliary-state cases, existing 256 grip/ownership cases plus
29 empty-primary cases, holster tests, 106 filter-input and 163 healing-input
regression checks pass. New work adds constant-time cache reads and input-edge
native calls only. Hands/IK/gun transforms, knife mount, other input routes and
render code are unchanged. No cross-GPU performance benchmark or all-outfit
headset validation is claimed. Dustin's normal headset pickup/stow check remains.

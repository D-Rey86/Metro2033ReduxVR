# Superseded by native fuse effects

Dustin rejected c39's procedural artwork and identified a native lit fuse on
the regular grenade. Native `weapons\fitil` and `weapons\fitil_smoke` now replace
the procedural draw for all held grenade types. Qualified c40-03 is installed;
see [the native fuse handoff](NATIVE_HELD_FUSE_2026-10-10.md) for runtime proof,
native cycle handling, protected-state restoration and remaining headset QA.
The older c39 records below remain rollback/history evidence.

# Fuse reference improvement candidate

Dustin reports c38 is visible but visually unsatisfactory, and provided
`C:/Users/Dustin/Downloads/326025788-fuse-sparks-middle-black-backg.mp4`.
Decoded locally: 960x540, 298 frames, 29.97003fps, 9.9433 seconds. It is a
watermarked reference, not an asset used in the mod. Original procedural art
recreates the brighter yellow core, irregular emission and elongated sparks.

Candidate `c39-reference-spark-streaks-02` is INSTALLED after private gameplay checks.
DLL `3D73738D7C66E4920B75C672B330704FE81F8B0D77CAC5AEF4324D7A83093A03`.
PDB `48E31DA971C9D82847F9CD4B34CFCB429022500705F60C16FA3634888F863AEF`.
Preserved rollback baseline is accepted functional c38 / commit `9d6d570`:
DLL `8B5EB9D214CBDF6818218C3FB422D5A09933D2C1CACCE0B3A804FF719242EE17`.

Changes are confined to fuse artwork/projection and its pixel test framing.
Two glow layers plus 25 analytic sparks with deterministic per-birth directions,
3D head/tail endpoints, and an elongated feathered shader kernel. Each eye
projects both endpoints separately and expands ribbon width in its own view.
Prepared-state publication, fuse anchors, native timing, throwing, picking up,
calibration and hand poses remain identical to c38. No downloaded effect used.

Standalone preview01 exposed faint dots: quadratic age fading hid distant
sparks and the radial kernel removed most of a trail. Candidate02 changes those
two diagnosed visual limitations and the explicit artwork travel distances.
No failed visual candidate was installed. A centroid test initially clipped
longer trails at the target edge, particularly with sticky's authored X offset;
the fixture's magnification was reduced to keep the cloud in both targets.
Its unchanged stereo displacement/alpha/context assertions then pass on GPU
and WARP. Existing calibration/count renderer regression also passes on both.

Full build retains 50-source hash verification. Performance audit: 27 quads /
162 vertices per eye, one draw per eye only while prepared. This fits the shared
vertex buffer in both build configurations. Fixed stack storage and bounded
analytic math; no heap work, searches, device/physics queries, new render target,
camera, native buffer writes, readbacks or release logging. No measured whole-game
frame-time improvement/regression or AMD hardware result is claimed.

Evidence/preview tools are private at
`H:/MetroVR-private-work/body-throwables-20261009/fuse-reference-20261010`.
`fuse-preview-03.gif` is a magnified standalone animation from the actual shader,
not an in-game scale or headset acceptance claim. Reference footage/decoded
images, render outputs, helper programs and game bytes are excluded from Git.

Dustin approved the pending normal/private runtime switch with "We can try it
and see how it looks." Normal SteamVR was closed, then the candidate was tested
with the private null headset and MetroSim controllers. All owned private game
and SteamVR processes are now closed; no normal headset game was launched.

Dead City gameplay evidence: `candidate-ready02.jsonl` proves the approved
layout/settings match the prior test and measured pickup targets are unchanged.
Holster owned/free-primary-empty are both 1; both hand profiles report 15.
Regular grenades in both hands transition unprepared -> prepared -> released;
stock goes 2 -> 1 -> 0. `candidate-throws01.jsonl` records these transitions and
left incendiary arming. The collector ends before the right incendiary test;
both incendiary captures show the lit cue, and `after-incendiary39.jsonl` records
stock 4 -> 2. Do not present this as a complete right-incendiary state trace.

The checkpoint has no sticky stock. An existing guarded, process-local fixture
temporarily supplies two units in owned Metro PID 41356. Its redirected callback
log is empty; qualification relies on the independent read-only collector, not
that log: `candidate-sticky-cancel01.jsonl` records stock 0 -> 2, left item 2
unprepared/prepared/released and 2 -> 1, then right item 2 and 1 -> 0. Both eye
captures show the cue. The fixture is private and absent from the installed mod.

Timed right-hand incendiary pause cancellation: `candidate-cancel02.jsonl`
records item 3 becoming prepared, then no held item/prepared false. Stock stays
[3,0,0,2]. `cancel-right39-cancelled-eye0.bmp` shows the actual native pause menu,
empty hand and no fuse cue. Unlit/lit/released captures were inspected in game;
the brighter core and irregular long trails appear at the measured fuse tip.
Damage/fire overlays from native test throws tint some captures; no changes were
made to native damage, projectile rendering or gameplay to suppress them.

First candidate launch exited before any prepared fuse effect was rendered.
The c38 baseline was restored immediately; c38 and the subsequent exact c39
launch remained running against the settled private runtime. No Windows crash
event/dump established the first exit's cause. It is excluded from visual
qualification; no speculative startup code change was made.

Restored `before-spark39-runtime01/receipt.json` (44 protected paths), verified
all baseline hashes/existence, then installed only the qualified DLL/PDB above.
`restored-baseline44.json` and `final-protected44.json` prove saves, normal OpenVR
registry/SteamVR settings, game settings, layout/calibration and eight hand rigs
are preserved. Fifty candidate production source hashes still match the tree.
Private captures/helpers/fixtures stay on H: and are not committed. Prior c38
and its source baseline remain available for rollback. Normal headset visual
acceptance, whole-game frame-time comparison and AMD hardware testing remain
unproven; Dustin can now try the revised artwork with his normal VR setup.

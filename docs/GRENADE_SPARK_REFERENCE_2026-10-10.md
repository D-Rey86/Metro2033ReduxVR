# Fuse reference improvement candidate

Dustin reports c38 is visible but visually unsatisfactory, and provided
`C:/Users/Dustin/Downloads/326025788-fuse-sparks-middle-black-backg.mp4`.
Decoded locally: 960x540, 298 frames, 29.97003fps, 9.9433 seconds. It is a
watermarked reference, not an asset used in the mod. Original procedural art
recreates the brighter yellow core, irregular emission and elongated sparks.

Candidate `c39-reference-spark-streaks-02` is BUILT, NOT INSTALLED or live-qualified.
DLL `3D73738D7C66E4920B75C672B330704FE81F8B0D77CAC5AEF4324D7A83093A03`.
PDB `48E31DA971C9D82847F9CD4B34CFCB429022500705F60C16FA3634888F863AEF`.
Installed baseline remains accepted functional c38 / commit `9d6d570`:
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

Dustin's normal SteamVR is currently open; no Metro process was running when
checked. Preserve that session. An asynchronous question asks permission to
close it and run private SteamVR for this candidate. Do not install or launch
until that approval arrives. Current task is awaiting that runtime handoff;
normal-headset visual acceptance remains necessary after private qualification.

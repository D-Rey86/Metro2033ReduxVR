> Update: CB1E shared candidate was superseded after the Depository ownership regression. See PLAYER_LASER_OWNERSHIP_2026-10-04.md for the accepted AC0992 build and user-confirmed Depository headset verification.

# Shared weapon laser emitter correction — 2026-10-04

Installed candidate DLL SHA256: `CB1E29B7B0CB79586DAE851517C04442F8E36894202B8F08E68A3FA247FE5617`.
Preserved headset-accepted baseline: `D43EA8C3F5E5A894F96CD4782BAB96DBCBB80F4B358BFF30B2B1CABAFDE189E0`,
under `Builds/shared-player-laser-20261004/baseline/game/`.

The user accepted the previous Tikhar laser/reflex/pump fix and confirmed that it
also fixed a laser previously following the head in another level. The user then
authorized extending the correction across weapons while avoiding repeated game
launches and exhaustive weapon-by-weapon testing.

## Root cause and shared contract

The accepted correction captured the visible emitter's rendered instance and
replaced the unrelated native beam origin with its triangle-area centroid. Two
Tikhar-only guards prevented other weapons from using this correction: capture
was nested inside the pneumatic body-source path, and beam application required
the Tikhar native weapon type.

Read-only extraction of the installed game's assets shows that all six laser
attachment definitions reference `dynamic/hud/weapon/att/att_lazer`:
`weapon_laser`, `weapon_laser_green`, `weapon_laser_hellbreath`,
`weapon_laser_hellbreath_green`, `weapon_laser_aksu`, and `weapon_laser_shotgun`.
Evidence is exact adjacent serialized strings; this investigation does not claim
a full config field decoder. The separately named world revolver laser barrel
and lamp assets are absent from that config and do not justify another offset.

The shared model's LOD0 selflight part matches the captured native emitter's 14
packed vertex positions and all 36 indices exactly. Its sole bone is root (0).
Across all 165 first-person weapon models/meshes and 505 parts, it is the sole
36-index selflight part. Centroid remains exactly
`[-.005089008377259036, .004425416509789157, .098876953125]`, using the observed
native VS position scale `3/8192`.

Private assets and extraction/reference files stay in ignored `Builds/`; do not
publish them. Reference parser: [Metro Redux Tools source](https://github.com/zerlkung/Metro-Redux-Tools/blob/main/metro_redux_tools.py).
Project receipts: `Builds/shared-player-laser-20261004/shared-asset-proof.json`
and reproducible `audit_shared_asset.py` over the extracted files.

## Implementation and regression boundaries

`HackerContext.cpp` captures the emitter independently of pneumatic weapon type,
using the existing private-weapon-instance path, compressed-depth first-person
pass, excluded hand islands, 36 indices, VS `65C62A5148831C58`, and PS
`E9F91510B3E6DA0C`. It reads the existing CPU instance shadow, applies the actual
weapon transform, and caches the emitter for the current frame only.
Pneumatic pumping still supplies its corrected rigid component before capture.

Beam origin application requires that fresh shared emitter observation. Each eye
applies its own correction. Missing emitter data retains the existing path.
Native beam direction/finite length handling, NPC world-history exclusion,
beam/dot association, physical pumping, hands, body visibility, and weapon
geometry are unchanged. The emitter helper moved from
`PneumaticAttachmentSpace.h` to `LaserAttachmentSpace.h` without changing its math.

No per-frame asset/hierarchy scans, allocations, diagnostics, GPU readbacks,
physics queries, extra cameras, or render resources were added. Capture uses
bounded stack arithmetic and cached shader/shadow lookups for qualifying draws.
No new headset/GPU frame-time benchmark was performed.

## Validation and remaining proof boundary

- Exact shipped asset/capture match and six config model references verified.
- 4,306 measured emitter/beam eye replays (2,153 per eye), maximum error
  `1.1920929e-7`, pass with the production shared helper.
- 7,984 measured Tikhar/Helsing attachment replays, maximum error
  `1.1920929e-7`, pass. Existing 559 laser-space checks pass.
- Source isolation confirms unchanged pump input, VRPose source/header, NPC
  history, NPC beam draw function, barrel-ray alignment, weapon transform,
  body palette observation, and pneumatic rigid-root correction.
- Release x64 build and 32-marker diagnostic audit pass; installed DLL/PDB
  hashes match the release package.

This is asset and captured-runtime replay evidence, not a new live visual test
of another gun. No game or SteamVR session was launched; saves, settings,
archives, and runtime registration were untouched. SteamVR was closed at
completion. The user can spot-check another laser-equipped gun while playing;
exhaustive testing of every weapon is unnecessary to establish shared geometry.
Do not claim every weapon/headset/driver combination was visually tested.

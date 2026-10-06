# Player laser ownership: Depository regression

Accepted build: `AC0992C99CAD40FB5A7BEB30BF1AFF4532FE3A197A8FA1807680AFCCEDFDA445`.
On 2026-10-04 the user confirmed the Depository face-fixed laser is fixed in the
headset. This is the new verified baseline. The correction uses the shared weapon
laser ownership path; every weapon and level has not been individually tested.
The user performs further headset tests. Cutscene changes remain deferred.

## Proven failure

The current Depository Continue carries a laser-equipped shotgun after two weapon
switches. The accepted D43 baseline reproduces the face-fixed beam. The shared
CB1E candidate has the same negative ownership guard.

During native holster/raise animation, the player beam moves beyond the NPC
history's 1.5 m seeding distance. Its world trajectory then keeps refreshing that
history after returning within player reach. The exact beam draw consequently
takes the NPC branch and retains the camera-authored transform. Geometry, CPU
instance shadows and current weapon affine were available. Map-failure speculation
was rejected: the affected draw never reached the player rebuild/map stage.
The gas exposure was handled with a mask, fresh filter, and pausing inspection.

## Exact native ownership evidence

Read-only inspection found the laser in the player's active weapon attachment
vector, rather than relying on a nearby emitter or a larger reach threshold:

- Existing player root and equipment chain; equipment getter RVA `4F70D0` and
  valid cache, active slot/kind, matching inventory item type.
- Native item can-action methods: pneumatic `1CE8C0`, ordinary gun `1D659C`.
  The latter is the measured false-return leaf; it must not be rejected merely
  because it differs from the pneumatic method.
- Base weapon attachment vector at `B78`; native enumeration uses size `B82`.
  `B80` is capacity, not size. Native routines around `2B77B0` establish this.
- Laser attachment class vtable RVA `AAB4C0`, HUD reference at `4F8`, HUD class
  vtable RVA `B1F360`, and HUD back-reference at `110` equal to attachment + 8.
- HUD matrix at `C0` matches the submitted beam's native origin and normalized
  axes. Beam length scales its forward axis, so comparison normalizes that axis.

The initial discovery in memory next to the weapon HUD was allocation adjacency;
that adjacency is NOT used by the production reader. The attachment vector and
back-reference establish the actual ownership chain.

Bounded capture `Builds/player-laser-face-20261004/run2/owner-cycle.bin` contains
358 beam records across holster/raise/idle. Native pose submissions lag by up to
two render frames. Replaying current and two preceding measured poses matches
356 records within 1e-5, including three far animation records. Two first records
have no matching preceding pose in this beam-only capture and remain conservative
nonmatches. The new runtime samples once per indexed render frame, including
frames without a beam. The user subsequently confirmed the current Depository
laser behavior is fixed in the headset.

## Candidate behavior and isolation

`PlayerLaserNativeRead.inl` validates the ownership chain and caches attachment
identity. Stable references receive cheap pointer checks; attachment classification
is repeated only after invalidation. `PlayerLaserOwner.h` keeps three fixed poses,
expires them after two frames, rejects nonfinite values, and resets on player
identity/frame changes. This adds no allocations, GPU readbacks, new rendering
resources, input enumeration, physics queries, native writes or release logging.

Only an exact positively owned pose bypasses the negative NPC history and the
player reach shell. Other beams keep the original NPC behavior. `NpcLaserHistory.h`
is byte-identical to the headset-verified baseline. Shared emitter capture from
CB1E remains enabled using the previously measured common attachment mesh.
No cutscene, camera ownership, controller input or body visibility function changed.
The reader and geometry are independent of GPU vendor and headset model; physical
headset acceptance is confirmed for the current case; frame-time measurement and
exhaustive headset/hardware coverage are not claimed.

## Checks and cleanup

- Release build succeeded; existing third-party missing-PDB linker warnings only.
- 358-record owner replay: 356 matches, three far animation matches, post-raise
  recovery, NPC approach, orientation, nonfinite and lifetime controls pass.
- 559 laser coordinate-space checks pass.
- 4,306 measured shared-emitter eye replays pass.
- 7,984 Tikhar/Helsing rigid attachment replays pass.
- Release audit: 33 diagnostic names absent, required equipment resources present.
- All 27 save files match the fresh run2 baseline without needing restoration.
- Fresh user.cfg and d3dx.ini restored; normal OpenVR registry unchanged.
- Installed DLL and matching PDB verified against the candidate package.

Package: `Builds/player-laser-face-20261004/candidate/`. The new accepted AC0992
DLL/PDB and source are preserved in `verified-ac0992/game/` and
`verified-ac0992/source/`, with `verified-ac0992/acceptance.json` recording acceptance.
The older D43 baseline remains in `accepted/game/` and `accepted/source/`.
Preserve and restore AC0992 as the verified baseline before any later experiment.

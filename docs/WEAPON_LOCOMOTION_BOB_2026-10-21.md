# C126: weapon locomotion animation suppression

Dustin accepted C125's lighter/grenade particle separation and requested removal
of gun bob while walking and running. C126 is one shared native visual-animation
adapter, not a collection of weapon-specific offsets. Headset acceptance remains
pending. Branch: `codex/weapon-locomotion-bob`.

## Measured cause and chosen boundary

Metro's first-person idle animation graphs blend idle/walk/run/sprint using the
named `move_speed` input. The movement exists in the native bone palette, after
the instance transform; changing the instance alone does not remove it. The
Duplet graph has speed knots 0, 1.9125, 3.634 and 6.177.

Quieting only the gun graph also fails: the native hand graph still moves the
palm used as the gun's grip reference. Both owned visual graphs must receive
zero movement. Restoring the parameter immediately after the HUD update fails
for the hand's deferred skin evaluation. The native producer was observed
publishing real movement again before the following HUD update. The adapter
therefore leaves the visual input quiet through deferred evaluation.

`NativeWeaponLocomotion.inl` hooks the native HUD animation update at RVA
`26B010`. It recognizes the common weapon HUD by its shared virtual callback
at `2B4070`, and the native hand/clothing HUD by vtable `B45130`. It resolves
`move_speed` by the native interned-name token (`D21088`) in each asset's
parameter definitions. The hand uses parameter 15 in the measured basic suit;
the three measured guns use parameter 4. Neither index is hardcoded in the fix.
The hand HUD loads the chapter's own outfit. The watch HUD is a different class;
it must not be mistaken for the hand HUD.

Installation checks loaded code signatures, the hand vtable and token spelling
before hooking. The supported shipping EXE SHA-256 is
`183EF65212E351C55A2832C3F3C8B04616B153697913D33B1E27683163F14E15`.
The raw retail text section is packed; disassembly evidence came from its
unpacked memory image, then was checked against the running executable.

## Scope and cost

The existing shared-weapon eligibility predicate preserves gamepad, authored
hand performance, journal, charger and native empty-primary exclusions. Only
the current native visual parameter is written. Player velocity, locomotion
input, controller poses, gun calibration, aim, recoil/fire/reload channels,
IK, equipment and particles are not rewritten. This does not freeze every
animation or promise a numerically motionless gun during other actions.

Two fixed cache records cover hands and weapon. A bounded name lookup occurs
only when the asset/definitions change; ordinary updates validate the cached
index cheaply. No heap allocation, global object scan, device enumeration,
GPU resource/readback, physics query or per-frame logging was added. The
existing eligibility helpers use cached state. No comparative frame-time or
AMD hardware performance result is claimed.

## Verification and limits

- Release x64 build, source seal, all 56 existing C++ suites, `git diff --check`
  and the 36-marker release binary audit passed. These are not visual proof.
- Accepted C125 was preserved before the native experiments. Its confirmed
  moving Duplet sample had about 24.82 degrees of mounted barrel spread.
  A scoped native experiment quieting both actual hand and gun graphs reduced
  the fixed-controller Duplet's selected steady sample to zero basis spread
  and under 0.3 micrometres of position spread. This is a sampled CPU
  instance/palette composition, not a full GPU or headset measurement.
- The installed C126 ran in fresh private SteamVR/Metro. Read-only observations
  confirmed incoming native movement up to 6.86375, outgoing visual speed zero,
  valid movement input and ongoing gameplay. Duplet, Bastard (`ubludok`) and
  revolver (`a_revolver`) were admitted after real inventory switches. The same
  adapter handled them without new per-weapon code or calibration.
- Steady Bastard movement retained roughly the small idle variation seen in
  its stationary sample, rather than the large native movement cycle. Short
  sprint/action transitions and other animations remain; do not claim that
  every trace was perfectly constant. The installed Duplet's selected late
  steady sample had zero basis spread and sub-micrometre position variation.
- The Duplet fired and reloaded: reserve shells changed 21 to 20 and its loaded
  count returned to 2, as shown by the subsequent native inventory capture.
  Normal menu/resume and repeated weapon changes also succeeded.
- Samples during loading, neutral movement (including too-small test deflection),
  or enemy attack/death were excluded from steady-bob claims. The private
  simulator lacks a separate trackpad-touch component; its helper used its
  click/touch fallback and native speed observations to establish actual
  movement. Production controller input/bindings were not changed.
- Other outfits and every gun/attachment were not replayed this turn. Their
  coverage follows the shared HUD class and named parameter lookup, not a
  separate measured result. Real headset feel and broad hardware validation
  remain for Dustin/release testing.

Private evidence and rejected experiments are under
`Builds/weapon-locomotion-bob-20261021`. Candidate observations are read-only;
the earlier temporary native experiments were detached and their inputs
restored. Some filenames say revolver although the native asset trace proves
Bastard or Duplet; trust the asset trace. `c126-actual-revolver.jsonl` is the
actual revolver capture. `context-hands-gun01.jsonl` is the successful scoped
baseline experiment. Earlier watch-as-hands hypotheses are rejected.

## Installed and recovery

Candidate: `candidates/c126-native-visual-movement-01` within the task folder.

- DLL: `A07D4970C20565C82190ED2E26C694E1066B073A4B2DFF2BE77403A0DB349CD7`
- PDB: `FAAB58383CA988DD0060431F705D05AE2729A16A4797957E714C94276452961A`

Installed in the normal Metro folder with the feature active by default.
The accepted C125 pair and a fresh pre-test snapshot are in
`runtime-baseline.json` / `runtime-baseline/`. All 41 protected nonbinary
save/settings/runtime files were restored and hash-verified after cleanly
closing the owned private game and SteamVR. Normal SteamVR was not restarted.
The candidate pair and its source seal were rechecked after restoration.

For rollback with Metro closed, restore both C125 DLL and PDB from that fresh
manifest. Do not restore an older task's saves or calibration files. Existing
gun pitch (-5.40 degrees), hand/IK alignment, body/arm placements and C125 fuse
routing are unchanged. No public release or push was requested.

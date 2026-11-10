# Left-handed muzzle effects and journal

Legacy continues on `codex/legacy-misc-fixes`. The previous installation and
rollback are recorded in the [collision-off depth handoff](COLLISION_OFF_WORLD_DEPTH_2026-11-09.md).
The [gameplay prompt prototype](VR_GAMEPLAY_PROMPTS_2026-11-09.md) has a separate build flag.

## Rendering

The baseline captured the main Kalash flash with the same private object
constant buffer and the same view transform in both eyes. The cameras were
6.3 cm apart. Applying a reflected weapon affine after the eye view also
reflects the eye separation. The left-handed muzzle paths now attach the
effect in the native weapon view and then apply the selected eye's view
correction and projection. Immediate stereo explicitly uploads and binds
the right-eye private constants. The mapped-object and replay paths use the
corresponding eye chart. The decal branch retains its dedicated depth and
projection matrices.

The journal uses legacy controller placement. Its book and authored grip
kept a positive-determinant right-handed parent while the weapon controller
had moved to the left. The journal placement now reflects the book and
grip about the same controller pivot. The existing reflected raster scope
handles winding. The page compensates horizontally about its calibrated
center so objective text remains readable and follows the submitted book.
The watch remains on the support controller.

## Verification

Private evidence is under `Builds/left-handed-stereo-journal-20261109`.
All gameplay used copied saves, a private SteamVR session and simulated
tracked controllers. The Release x64 build, public source suite, diff check
and binary audit passed. The binary audit verified all 48 reload resources.

- The baseline had 69 paired main-flash draws with an approximately 0.063
  metre error relative to the two cameras. The corrected run recorded 457
  paired reflected flash or companion draws across seven weapon models.
  The largest difference from the expected eye-relative affine was 0.000031
  metre. The set includes the Kalash, VSV, Shambler, Duplet, Revolver,
  Bastard and a Helsing companion draw.
- The loadout sweep reached 13 models and observed ammo consumption on 12.
  It included the Kalash 2012, Bigun, Abzats, Hellbreath, Flamethrower and
  Tikhar. The available Tikhar was unloaded. Dedicated effect captures
  for the flamethrower stream, other special effects and a separate
  AKSU model remain unqualified.
- Both eye submissions captured the journal and its native grip on the
  opening, regular, Armory and late-game hand families. The opening
  checkpoint also passed with the weapon holstered. The full-view
  Lost Tunnel and Armory captures show readable objective text in both eyes.
- All 11 body mount entries resolved under the left-handed layout. The
  isolated run exercised left-shoulder holstering and drawing, knife pickup
  and RT grip flip, syringe pickup and retention, mask pickup, equip and
  removal, filter pickup and twist, and the charger pull with the right
  support hand. The Duplet fired and reloaded a shell from the body pouch.
  The lighter and grenade pickups were not independently confirmed.
- The trolley checkpoint verified reflected hand mounts, aim, right-stick
  platform steering and tracking-loss recovery. Its trigger read on the
  left input, but the capture did not contain a native turret shot.
- The right-handed pass captured the unreflected journal grip and book in
  both eyes, resolved the 11 body mounts, fired the Kalash and Duplet and
  routed the native left and right motors to their corresponding controllers.

## Installation and rollback

Candidate 01 is installed in ordinary Steam Legacy and isolated Legacy.
The ordinary Steam settings still enable left-handed mode and match the
pre-test settings hash. The isolated settings were restored from their
pre-test backup. The private game and SteamVR session are closed.

| File | SHA-256 |
| --- | --- |
| `d3d11.dll` | `375614c2d4925330543da687828513c934e995d0ffbc82ffc1dc35f1d1bf1089` |
| `d3d11.pdb` | `1c2b766f59d58f302601ae5eff4d35c2b7448425b42d0108a474f35fb897dad9` |
| `metro.exe` | `183ef65212e351c55a2832c3f3c8b04616b153697913d33b1e27683163f14e15` |

`installation-receipt.json` records the verified paths, launcher pin and
settings hashes. `baseline` holds the previous paired DLL and PDB, launcher
pin and settings copies. To roll back with Metro closed, restore the paired
binaries and launcher pin. Keep the player's current settings.

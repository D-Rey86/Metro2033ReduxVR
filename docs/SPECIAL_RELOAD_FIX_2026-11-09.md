# Hellbreath reload and Tikhar verification

Legacy continues on `codex/legacy-misc-fixes`. Evidence is under
`Builds/special-reload-fix-20261109`. The [preceding build handoff](LEFT_HANDED_STEREO_JOURNAL_2026-11-09.md)
records the left-handed stereo, journal and body equipment checks.

## Hellbreath

Before ejection, the game reported 14 rounds in the carrier and 14 visible
cartridge bones. After the native unload, the weapon had zero rounds and the
preview showed 15 from reserve. Both eye palettes and the hand sample stayed
fresh. The collision check compared the preview mask with the empty weapon
count and stopped qualifying the pouch interaction.

The reload renderer now uses the same preview count that the Hellbreath
native follower and visibility update receive. The carrier still uses the
existing measured collision envelope and the same native transactions.
The code change is limited to the Hellbreath count source.

## Tikhar

The two original fixtures were chapter loadout records with an `artm`
header. The game could enter authored weapon transitions from those records.
In the trace, an interrupted native weapon state reset the open cap before
the breech grip. A native `gamesave` in the isolated game produced a full
`DEZP` checkpoint with the same Tikhar. On that checkpoint the installed
baseline opened the cap and breech, changed the tube, closed both, and fired.
No Tikhar code change was required.

## Candidate verification

The Release x64 build, public source tests, diff check, and binary audit
passed. The binary audit verified all 48 embedded reload assets.

- The Hellbreath button-eject cycle reproduced the baseline conditions on the
  same checkpoint. The empty carrier preview remained qualified in both eyes.
  The right support hand took and seated the fresh carrier. It loaded 15
  rounds, fired one, and retained the same pressure through the reload.
- The Tikhar repeated its full reload on the new candidate, loaded 15 rounds
  from a reserve of 28, and fired. Native pressure remained 4.5 through the
  reload and both eye palettes qualified.
- Physical Hellbreath carrier removal, pouch pickup, seating and firing
  passed on the same copied checkpoint. Helsing and VSV also completed a
  reload and fired on the candidate.

## Installation and rollback

Candidate 01 is installed in ordinary Steam Legacy and isolated Legacy.
Left-handed mode is enabled in the ordinary Steam settings. The isolated
settings were restored, and the private Metro and SteamVR processes closed.

| File | SHA-256 |
| --- | --- |
| `d3d11.dll` | `587350d53ca8bf463002fe9515ca90af6ca9bea106f660cb1d8ab7629ebaea85` |
| `d3d11.pdb` | `309ee6e922733064caca72748da3ab880101513d4a01966b6687716c40fe253b` |

`installation-receipt.json` records both installs, the launcher pin and
settings hashes. `baseline` holds the previous paired DLL and PDB and the
launcher pin. To roll back with Metro closed, restore those paired binaries
and the matching launcher pin. Keep the player's current settings.

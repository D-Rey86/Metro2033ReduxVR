# Steam is the primary Legacy manual-reload installation

Dustin reported that grabbing the magazine worked through the isolated Legacy
shortcut but not through Steam. The installations were different: ordinary
Steam still had C25, which predates manual reloading, while isolated Legacy had
MR34. At his request, ordinary Steam is now the primary test installation.

## Installed state

Installed to `H:/Games/Steam/steamapps/common/Metro 2033 Redux`:

- MR34 `d3d11.dll`, SHA256
  `a7215e188140768b807e5d475b31d7e64a93c7ea10044b2be18a0f6118420875`.
- Matching PDB, all 20 files under `VisualGestures/manual-reload`, and calibrated
  `vr_menu_settings.txt` from the isolated installation. Other menu settings
  already matched; additions enable manual reload and preserve pouch calibration.
- All 23 installed files hash-match the isolated installation. The Steam
  executable was checked against the established Legacy executable hash.

The previous Steam files are backed up under ignored
`Builds/steam-primary-20261030/before`. Its manifest records original hashes and
whether each target existed, permitting restoration of replaced files and removal
of newly installed files. `MR34-steam-installed.json` records installed hashes.
No saves, runtime settings, executables, shortcuts or parked Next-Gen files were
changed. The prior Medium-quality repair remains in place.

MR34's build/runtime evidence is in `MANUAL_RELOADING_MR34_2026-10-29.md`.
This is deployment of that exact verified build, not a new production build.
No game or SteamVR launch/closure occurred. The existing SteamVR session was
preserved. Steam-route headset acceptance remains unverified; rapid carried
magazine flicker remains open.

## Fresh-magazine ammunition

Dustin clarified that pouch magazines should be full when reserve permits and
partial only when reserve is insufficient. Existing code already does this:
fresh pickup and pouch rendering use `min(capacity, reserve)`, while original
magazines retain their actual count. Removing an original magazine returns its
unused rounds to reserve. The recorded Frontline save had nine magazine rounds,
one chambered round, and zero reserve; its replacement therefore had nine rounds.
Dustin acknowledged the low remaining ammo after this explanation.

No production ammo or appearance change was needed. A regression case added to
`Tools/test_manual_reload.cpp` checks removing a nine-round magazine with initial
reserve 0, 20, 21 and 60, obtaining respectively 9, 29, 30 and 30 replacement
rounds, then seating with exact conservation and the correct native magazine
count. The compiled session suite passes. Code inspection also confirms that
fresh held and pouch appearance select the corresponding measured native pose.
These checks establish accounting and pose selection, not new visual acceptance.

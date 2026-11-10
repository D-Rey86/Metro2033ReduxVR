# Left-handed equipment alignment and stereo

Legacy work continues on `codex/legacy-misc-fixes`. The isolated evidence is in
`Builds/left-handed-equipment-recheck-20261109`.

The journal originally reflected its meshes around the weapon placement pivot.
The hand, cover, page and compass now share a transform anchored to the
dominant controller and the current outfit’s native animated palm. When the
controller exposes a grasp point or only raw tracking, the journal keeps the
existing rotation and anchors translation to the available tracked point.

The held lighter was using the original raster and hull shader with reflected
geometry. It now uses the reflected draw state for both eyes. The charger’s
independent operating hand reflects around its measured native palm while
keeping the live charger animation.

The equipment camera snapshot could read an older right-eye pixel camera when
the current packet had already been uploaded to the GPU. The replay now uses
that current packet. The regular outfit’s separate sleeve replay also uses one
camera per eye across its vertex, domain and pixel stages.

The left-handed default layout puts the filter and lighter on the original
front chest plane. The whole syringe row mirrors with its mount, including the
slot offsets used by rendering and pickup. Custom layout files still control
the mount locations.

## Verification

- The regular, Armory, opening and late outfits all submitted the journal,
  its gripping hand, accessories and readable objective text in both eyes.
  The tracked palm position matched the simulated grip within floating-point
  precision across translations and wrist rotations. The opening journal
  was also opened from a holstered state. The anatomical palm, named grip
  and raw pose branches were exercised independently.
- The final left-handed build submitted 709 measured stereo pairs for the
  body equipment and sleeves at two head pitches. The instance matched across
  the pair, and the vertex and pixel camera packets matched within each eye.
  The journal lighter used reflected raster and hull state in each outfit.
- The standalone lighter completed draw and stow cycles in Lost Tunnel,
  including on the external SteamVR simulator driver. The charger attached
  in the four fixtures. The Armory and late outfits submitted the reflected
  operating hand in both eyes. The opening and Lost Tunnel fixtures kept
  their native weapon presentation during the charger test, so those
  fixtures did not establish a full pumping or stow cycle.
- The physical right hand grabbed the filter with the gun drawn and
  holstered in the regular, opening and late outfit fixtures. The final
  Armory test repeated both weapon states with the external driver and
  reached the native filter replacement routine on both wrist twists.
- The right-handed standing check fired the Duplet and reduced its loaded
  count from two to one. The right-hand journal showed readable text.
  Another 180 equipment and sleeve pairs had matching instance and camera
  data under the same checks.
- Release x64, the self-contained public source suite, the diff check
  and the release binary audit passed. The audit matched all 48 embedded
  reload assets.

An early test recorder was using a stale fixed DLL address. Two instrumented
trials stopped inside the support-grip routine where that recorder had placed
its hook. The exact final DLL repeated 24 support-grip cycles, lighter stow
and the Armory filter interaction using the external driver and read-only
game state sampling. That private game exited normally.

Physical-headset appearance and additional hardware combinations remain
outside this simulator verification.

## Installation and rollback

Candidate 06 is installed in ordinary Steam Legacy and isolated Legacy.
Ordinary Steam keeps the player’s settings, including left-handed and
seated mode. The isolated settings were restored and the owned game and
SteamVR processes were closed.

| File | SHA-256 |
| --- | --- |
| `d3d11.dll` | `0ff4c87e0c774c00665f8f9cb06bb0ec68abf87c3312108f59904d63f878e6aa` |
| `d3d11.pdb` | `a1f33a6840393ee57366be5189be71c5b5ea5376eee7d4c89a91767e4d9ee34d` |

`installation-receipt.json` records the installed seals, launcher pin and
settings hashes. `baseline` contains the prior paired DLL and PDB and its
launcher pin. To roll back with Metro closed, restore those three files and
keep the current player settings.

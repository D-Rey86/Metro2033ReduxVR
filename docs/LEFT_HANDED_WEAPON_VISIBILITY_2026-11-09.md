# Left-handed weapon visibility

Legacy continues on `codex/legacy-misc-fixes`. The November 9 recording showed
missing receiver and stock surfaces with some scopes and magazines still visible.
The earlier handedness checks exercised the mount and input paths and missed
the tessellated surfaces in the submitted eyes.

## Rendering fix

A reflected instance reverses both triangle winding and the signed patch-facing
dot in Metro's tessellation hull shader. The hull shader writes negative tessellation
factors for rejected patches, so the existing rasterizer winding correction comes
too late for those surfaces. The mod now uses a private hull shader variant for
reflected draws. It negates only the patch-facing dot in the three measured Legacy
variants (`8bf3cc0ac76e07c4`, `4389a2e733604e09`, `6e0328052087da12`). The shader's
thresholds, tessellation factors, signatures, and remaining instructions are preserved.

The mod builds variants from the game's own bytecode once per native shader in
left-handed sessions. The reflected instance scope binds and restores the variant
alongside the existing rasterizer state. Weapon, hand, and native visual replay
use that scope. Reload acquisition inside a reflected draw temporarily restores the
authored bindings so native shader identification and later replay use the correct
parity. Right-handed sessions, world draws, and shader overrides use their existing
bindings. The patch uses standard D3D11 hull shader bytecode and adds no eye targets,
geometry, or headset-specific parameters.

## Verification

Private evidence and the previous build are under
`Builds/left-handed-weapon-visibility-20261109`. The simulator used a copy of the
reported checkpoint, archived loadouts, and process-local tracked controller poses.
`final-stereo-comparison.jpg` shows the original culling and corrected Kalash in
both eyes alongside the VSV, Shambler, and Hellbreath. In the same pose, restoring the original hull
shader reproduced the missing Kalash surfaces and sleeves. The 19,221-index receiver
draw increased from 243,788 to 396,805 median pixel-shader invocations in the first
eye and from 279,976 to 476,638 in the second eye in the diagnostic A/B.

The archived loadout pass captured both eyes for the Bastard, Revolver, Duplet,
Kalash 2012, Bigun, Helsing, Tikhar, Abzats, and Flamethrower. Candidate 03
captured the Hellbreath from Dungeon and the three reported weapons in right-handed
mode with their native shader bindings. Candidate 04 repeated the reported
left-handed loadout and Duplet. Its trace confirmed native bindings in the reload
captures, corrected bindings on reflected draws, and no failures restoring the
native shader at the draw boundary. The Duplet test fired one round, opened the
action, picked up and seated a shell, and closed the action. The live ammo count
changed from one to two and reserve ammo from 21 to 20.

All three corrected binaries disassembled with only the dot sign changed and passed
`CreateHullShader` on the test GPU. Hardware D3D11 and WARP both passed the capture
and replay binding test for all three variants and confirmed that capture with
inactive parity leaves the bindings intact. The third variant came from an archived
draw capture and did not appear in the reflected draws in the new Dungeon fixture.
AKSU and other attachment combinations remain unverified in both eyes. Physical
headset and additional GPU coverage remain unmeasured.

Both Release x64 configurations built. The public source suite and release
binary audits passed. The release DLL has all 48 sealed reload resources.

## Installation and rollback

Candidate 04 was installed in ordinary Steam Legacy and the isolated Legacy
installation. See the [seated arm stability handoff](SEATED_ARM_STABILITY_2026-11-09.md)
for the current build. The ordinary Steam left-handed preference and its settings file were
preserved. The private test game and SteamVR session are closed.

| File | SHA-256 |
| --- | --- |
| `d3d11.dll` | `1523b4a7f06455ecadbdbfc0be1cd0c176f89cc6d516afd4b3c5d2c4930001af` |
| `d3d11.pdb` | `4f703e34282f35022f9a7a6163c47d43c7bd5afd280bc9b00047aef1551b879a` |
| `metro.exe` | `183ef65212e351c55a2832c3f3c8b04616b153697913d33b1e27683163f14e15` |

`installation-receipt.json` records both installed paths and the launcher and
settings hashes. `baseline` holds the previous verified DLL, PDB, and launcher
pin. To roll back, restore those files with Metro closed and preserve any settings
changed since installation.

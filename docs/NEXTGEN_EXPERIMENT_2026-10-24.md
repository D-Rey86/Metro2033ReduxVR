# Next-Gen experiment — October 24, 2026

Work in progress on `codex/nextgen-experimental`, forked from `e615f7b`.
This is not a release or a completed Next-Gen port. Nothing has been published.

## Isolation and recovery

- Regular Steam directory: `H:/Games/Steam/steamapps/common/Metro 2033 Redux`.
  Its game and mod files have not been replaced by this experiment.
- Experimental copy: `D:/Metro2033VR-Experiments/NextGen`.
- Independent legacy copy: `D:/Metro2033VR-Experiments/Legacy`.
  Official legacy depots 286691/8372779298760126532 and
  286692/8868237258019440096 were downloaded using the signed-in Steam client.
  All 49 native files were verified after copying. The accepted C25 mod and
  required assets were added separately.
- Personal saves/settings and the original mod have hash-verified backups under
  `Builds/nextgen-experimental-20261024/baseline`, indexed by `baseline.json`.
- Each autonomous run uses cloned Documents/AppData profiles. A private Frida
  startup helper redirects the shell-folder and native file accesses before
  gameplay. The helper is diagnostic tooling, not part of the released mod.
- SteamVR testing uses a child-only `VR_PATHREG_OVERRIDE`, isolated settings,
  null HMD, and the existing MetroSim controllers. The global runtime selection
  is not changed. Shut down the owned private simulator before normal VR use.

## Exact executable identities

| Build | SHA-256 | PE timestamp / image size |
| --- | --- | --- |
| Legacy 1.0.0.3 | `183EF65212E351C55A2832C3F3C8B04616B153697913D33B1E27683163F14E15` | `5411A479` / `13CA000` |
| Installed Next-Gen 1.0.0.4 | `7C35095F27BEAB83B31914029ECA0DA07991BBA8630EC12BA97EEC43FFC60C38` | `6ADB4A67` / `15A9000` |

The normal build retains its legacy behavior. Experimental code requires
`/p:MetroNextGenExperimental=true` and the exact Next-Gen executable identity.
The executable hash is cached once, with no recurring file reads or scans.

## Proven rendering failures and changes

1. C25 runs Next-Gen in cinema mode: the deferred scene binds **four** color
   targets plus depth. Legacy binds three. A bounded live render-target census
   established the difference. The experimental scene detector recognizes four.
2. Native front-end state moved to manager global `FBD7A8`. Its vtable slot
   `128` selects `208A50`; state bytes `138/139` retain current/previous modes.
   Static writer flow and live startup/menu/gameplay transitions agree.
3. Leaving cinema exposed severe right-eye lighting corruption. Disabling only
   single-pass folding for a bounded diagnostic restored the conventional eye.
   The diagnostic restored the original function after capturing its result.
4. Most Next-Gen pixel shaders omit RDEF. `D3DReflect` still succeeds, but the
   resource table is empty. The mod incorrectly cached a sampled-texture mask
   of zero, allowing post passes to fold while reading left-eye scene textures.
   `DxbcResourceSlots.h` reads executable resource declarations once at shader
   creation. Unsupported/malformed programs retain the conservative mask.

The parser matched Direct3D disassembly for all **613** captured pixel shaders.
The self-contained compiler/disassembler test also checks original and stripped
SM4.0/4.1/5.0 shaders, typed/raw/structured resources, high slots, and bounds.

Candidate NG03 (`404E154DBEFB2745B68671C2D2D73052F8A71D4F5EC412A36EBCEBE1ED1D3E80`)
renders the Lost Tunnels checkpoint cleanly in both captured eyes. This is
simulator rendering evidence, not physical-headset or complete gameplay approval.
NG01/NG02 are rejected intermediate candidates. NG03 is the first rendering
checkpoint and must be preserved before further native-hook experiments.

## Native investigation still in progress

Read-only traces matched the candidate player chain to the actual look-update
argument on all 120 observed calls. Player global `FBD820`, resolver `4D7B0`,
look update `275D90`, angular update `953480`; yaw/pitch caller returns
`9532DD`/`95345D` retain pending fields `F4C`/`F48`. Native input slots are
`284360`/`283B90`, and the native manager predicate is `6C2A80`.

These findings do not authorize a blanket RVA shift. Camera generation,
ownership, command credits, collision, gameplay-state detection, equipment
actions, and changed shader identities still require explicit tracing and
validation. Native camera construction has changed/inlined portions of the
legacy flow. Do not bypass ownership gates or force gameplay true to make
equipment appear.

Private evidence, binaries, captures, scripts, and receipts are under
`Builds/nextgen-experimental-20261024`. Game binaries and captured proprietary
shader programs must remain local and excluded from Git.

## HUD identity checkpoint (NG05)

Only two unambiguous executable-program/signature matches are aliased: the
magazine icon VS/PS. The comparison excludes RDEF/STAT/container differences;
all captured legacy programs and the larger legacy assembly corpus corroborate
these identities. Broad shader aliases were rejected because some programs
have multiple legacy metadata identities.

NG05 stayed gameplay-inactive in the front end and until the native ammo HUD
appeared in Lost Tunnels after bounded fire/reload input. It then activated
through the existing HUD marker, without writing the latch. Both eye captures
remain clean. The ordinary startup-menu UI classifier is still unported, so
this is not complete gameplay compatibility.

## Profile isolation verification

A baseline recheck caught an earlier original user.cfg write; all personal saves
were unchanged. The exact original config was restored from its verified backup.
The launcher now also redirects native NT file opens/queries and rename buffers.
Read-only ANSI and direct NtCreateFile controls resolve to the private profile.
A subsequent NG03 control reached Lost Tunnels and exited normally with every
original save/settings hash matching the backup. Steam launch metadata changed
normally and was not rolled back. Recheck originals after subsequent runs.

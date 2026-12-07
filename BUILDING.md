# Building and packaging

## Requirements

- Windows 10 or 11 x64
- Visual Studio 2022 with **Desktop development with C++**
- a Windows 10 or 11 SDK
- PowerShell 5.1 or newer for the installer tooling
- Python 3 for release audits, packaging and source tests
- SteamVR and a compatible OpenXR runtime for release testing
- a legally owned Windows x64 copy of Metro 2033 Redux

The required OpenVR import library/runtime and OpenXR headers are vendored under `ThirdParty/` with their licenses. No game files are included.

Only the DirectXTK library for the supported `Release | x64` target is vendored; legacy x86 and debug configurations are not self-contained in this repository.

## Compile

1. Open `ThirdParty/3Dmigoto/StereovisionHacks.sln`.
2. Select `Release` and `x64`.
3. Build the `DirectX11` project.
4. Find the output under `ThirdParty/3Dmigoto/builds/x64/Release/`.

The build copies `ThirdParty/3Dmigoto/Dependencies` and `openvr_api.dll` beside `d3d11.dll`.

The x64 Release and Zip Release targets default to body equipment, articulated
hands, named controller poses, grip hands, IK arms, weapon holstering, shared
grabs and head-aimed physical throwables enabled. Harness, captures, IK diagnostics,
healing/pickup/crash traces and the native throw trial remain disabled. These
defaults reproduce the integrated feature set without extra build switches.
Explicit property overrides are for separate development builds only. Audit the
shipping DLL with `Tools/audit_equipment_release_binary.py` before installation.
See [release closeout and handoff](docs/HANDOFF_VR_INTERACTIONS_RELEASE_2026-10-21.md)
for the exact accepted setup, rollback and verification scope.
The [October 24 collision release handoff](docs/HANDOFF_WEAPON_COLLISION_RELEASE_2026-10-24.md)
records the later collision/knife acceptance, required geometry catalogue and
44-marker release audit. Temporary shader dumps and frame-step traces do not
ship. The native PhysX regression program is an explicit local-library test;
it never launches Metro and does not require redistributing the game's DLL.

For a command-line build from a Visual Studio developer shell:

```powershell
msbuild ThirdParty\3Dmigoto\StereovisionHacks.sln /m /t:DirectX11 /p:Configuration=Release /p:Platform=x64
```

Run the self-contained native and static tests with:

```powershell
.\Tools\run_tests.ps1
```

## Local build storage

The [December 6 handoff](docs/HANDOFF_PRE_RELEASE_BUGS_2026-12-06.md) identifies
the pre-release build, source and verification receipts, and recovery pair.
The build embeds and audits 52 resources from
`Packaging/manual-reload-assets.sha256`. The approved body fitting defaults,
in-game VR tutorials, and Grip interaction prompts are included in the current
Legacy build.

`Builds` is ignored by Git but is not wholly disposable. In particular,
`Builds/manual-reload-assets` supplies required embedded build inputs; the local
tree also contains game-derived assets, source snapshots and verified recovery
pairs not stored in Git. Avoid unrestricted ignored-file purges.

After sealing a verified build's DLL/PDB pair and build receipt, its generated
object and incremental compiler outputs can be cleaned. Keep the required asset
inputs, source and build switches. Closed-session capture files can use Windows
transparent compression while retaining their bytes and existing paths. See the
[storage maintenance record](docs/STORAGE_CLEANUP_2026-11-08.md) for measurements,
preservation rules and the exact cleanup performed on November 8.

## Shader replacements

`ShaderFixes/` contains the six Metro-specific pixel-shader replacement sources used by the current package. They are kept separate from captured shader dumps. Compile them with 3Dmigoto's normal shader compiler for the correct shader model, then place the resulting hash-named `.bin` files in the package's `ShaderFixes` directory.

Do not commit generated shader bytecode, captured frames, FrameAnalysis folders, RenderDoc captures, game files, logs, or symbols.

## Stage a beta package

Use `Packaging/Build-Package.ps1` with an explicit runtime directory. That directory must contain the complete, already-tested runtime payload intended for the game directory. The script never reads from a hard-coded Metro installation and refuses to overwrite an existing package directory.

Compilation alone does not produce the equipment asset payload. Populate the
runtime directory with the files in `Packaging/visual-equipment-runtime-files.txt`
from the preserved local asset package. They are immutable meshes, textures,
shader bytecode and pipeline data loaded at initialization. The packager requires
all of them and audits the DLL; it excludes calibration overrides and diagnostic
captures. Game-derived runtime assets are not stored in this public source tree.
The optional custom healing audio has a separate archive/catalogue receipt and
must be handled independently; do not copy an entire personal game catalogue into
a public installer. The local closeout package is a staging artifact, not a
published or clean-machine-tested release.

For the beta, the payload must also include the native VR Menu and Firing Range
archives and helper, plus the backpack, journal, holster, and backpack throwable
assets. Use the [launcher asset recipes](Tools/VRLauncher/README.md#market-firing-range)
and the [December 6 inventory](docs/HANDOFF_PRE_RELEASE_BUGS_2026-12-06.md#build-and-embedded-data).
Verify those entries against the final payload manifest before testing the ZIP.

```powershell
.\Packaging\Build-Package.ps1 `
  -RuntimeDirectory .\ThirdParty\3Dmigoto\builds\x64\Release `
  -OutputDirectory .\dist\Metro2033ReduxVR-Beta `
  -ReleaseName Metro2033ReduxVR-Beta `
  -IncludeVRLauncher -IncludeMetroOFXR
```

Inspect the generated payload and manifest before zipping or distributing it. The public repository intentionally contains no prebuilt release.

## Runtime safety

- Preserve a known-good build before testing renderer changes.
- Change one measured behavior at a time.
- Validate gameplay, menus, scripted scenes, hands, weapons, effects, decals, and both eyes after renderer changes.
- A successful compile or static test is not proof of visual correctness.

# Legacy video settings compatibility — 2026-11-08

Candidate20 is installed in ordinary Steam and the isolated Legacy installation.
Continue on `codex/legacy-misc-fixes`. No commit or publication was made. The
accepted trolley, turret, focus, hurt and reload rendering paths are retained.
Read [the preceding trolley visual handoff](TROLLEY_VISUAL_FIXES_2026-11-08.md)
for those changes and their earlier acceptance.

## Installed behavior

**Quality is protected at Medium.** Low, High and Very High are not newly
supported shader packages. Their assignments are converted to Medium before
Metro applies them, including startup config assignments and live console
assignments. Empty queries and every other native integer command pass through.
The native command object, vtable, token list and UI ranges remain intact.

SSAA 0.5×, Off, 2×, 3× and 4× remain selectable. Texture Filtering 4× and 16×
remain selectable. This change adds no render resource or per-frame work; it
adds one validated startup detour and a pointer comparison when integer settings
are assigned. It does not cap the GPU cost of SSAA. The highest combinations
still require substantially more memory and rendering time on slower hardware.

Ordinary Steam settings, calibration, saves and offline mode were preserved.
The temporary isolated 1× setting and the private runtime's alternate render
dimensions were restored. Only our isolated game/runtime sessions were closed.
Preserve any subsequent session Dustin opens. The build is ready for a normal
launch; no recorder, controller fixture or F-key action is required.

## Deferred: support the other Quality presets

Dustin requested this be noted for later, with no implementation or testing now.
Low, High and Very High support remains an open task; it has not been shown to
be impossible. The original request was to attempt support and use a fallback
only where that could not be achieved. The investigation compared shader
packages and tried a limited final-pass approach, but did not carry through a
full attempt at the other presets' missing stereo corrections. Choosing the
Medium fallback at that point was premature and did not fully fulfill that
request. Candidate20 supplies protection, not completion of preset compatibility.

When Dustin asks to resume, investigate each preset's shader variants and adapt
the necessary stereo corrections, including lighting, materials, equipment and
post-processing. Scope corrections to the relevant variants where possible.
Preserve the verified Medium baseline and check it for regressions throughout.
Changes to shared render code could affect Medium, but that was a potential
risk, not an observed regression or proof that support cannot be implemented.
Use measured failures to justify any remaining fallback, rather than task size
or hypothetical regression risk. Keep headset/GPU compatibility and frame-time
cost in scope. Do not resume this work merely from reading this deferred note.

## Exact build and rollback

Private evidence root `R` is `Builds/video-settings-20261108`.

- Source build: `Builds/turret-grab-20261107/candidate-20`.
- DLL SHA-256: `4db61b1dced99f3c48979f8db716c81a0971cc37bd2a1d519fbcc9f568e67409`.
- PDB SHA-256: `c732b8a0c9c4cc7648c8b9b4afd7a384a455c88837e7c0ffdf90ac71488287fa`.
- Supported `metro.exe` SHA-256: `183ef65212e351c55a2832c3f3c8b04616b153697913d33b1e27683163f14e15`.
- Installed in `H:/Games/Steam/steamapps/common/Metro 2033 Redux` and
  `D:/Metro2033VR-Experiments/Legacy`; the ordinary isolated launcher at
  `D:/Metro2033VR-Experiments/legacy-launcher.json` pins the new DLL.
- `R/install-receipt20.json` records installation and 39 unchanged protected-file
  hashes, including personal profiles/settings and normal OpenVR/SteamVR files.

When no game is running, restore the candidate14 DLL/PDB pair from
`R/install-backup-20` and its `legacy-launcher.json` pin. The same DLL/PDB pair is
beside both installs with suffix `.video14-preserved-20261108` and in
`R/baseline14`. Candidate14 DLL is
`12f16843dcda754c1b441abd9cd107b864a78fffad6cfe57b4b153af0b9cf111`;
PDB is `856179e15e3c03c43e55bcbe1c0c8ff5f790fc66ef260351161540f89965024e`.
Do not select an ignored build by timestamp. Intermediate candidates15–18 were
private experiments and are not the supported installation.

## Diagnosis and implementation

The native master Quality values are Low 0, Medium 1, High 2 and Very High 3.
Changing that setting changes shader bytecode across final composition,
post-processing, equipment, lighting and materials. The Medium census matched
81 existing code routes, while Very High matched 72. Examples of final PS hashes
are Medium `E5105C1D41AA0221`, Low `8788F36172FDE8FC` and Very High
`A82A9C73C28A1D0E`. Merely recognizing another final sampler would leave other
stereo transformations missing. Approximate bytecode pairs in the private census
are investigation leads, not validated replacements. The requested safety
fallback was therefore implemented without admitting incomplete presets.

`LegacyGraphicsCompatibility.h` validates the supported native PE timestamp,
image size, Quality command fields/name, vtable methods and exact setter
prologue. `D3D11Wrapper.cpp` installs an existing cHookMgr detour on shared integer
Execute (`metro.exe+5E00`) at first D3D creation, before normal config parsing.
Only calls whose command identity equals `metro.exe+CF4188` receive argument
`"1"`. Other settings retain the original argument pointer. Unready validation
can retry at a later device creation; unrecognized native code is never patched.
The supported EXE is still required. Hook failures are logged at startup.

There are no GPU vendor, FOV, controller or eye-resolution constants in this
protection. Runtime recommendation, projection, scene capture, overlay, loading,
input and weapon paths have not been altered by this task. No searches, logging,
allocations, readbacks or extra textures were added to frame callbacks.

## Verification

Both x64 Release configurations (manual reload enabled and compiled out) built
successfully. All 91 C++ suites plus the Python/integration and Steam/Epic discovery
checks passed (`R/tests20.log`). The new production-helper fixture checks native
target rejection, nonmutation, assignment coercion and exact forwarding of other
commands and queries. The release binary audit passed: all 46 forbidden diagnostic
markers absent and all 48 embedded reload resources matched their manifest
(`R/audit20.log`). `git diff --check` passed.

Runtime work used copied trolley saves/profiles, the private null-HMD runtime,
windowed presentation and external bounded capture scripts. Personal saves were
never loaded for modification. Candidate19 exercised all ten SSAA/filter pairs
at mod scale1×. Candidate20 changes only retry after unready startup validation;
the successfully installed detour and render code are the same. Native state,
actual scene sources and public `IVRCompositor_029::Submit` calls were measured:

| Native SSAA | Scene canvas at mod1× | Filtering tested | Both eyes accepted |
| --- | --- | --- | --- |
| 0.5× | 1810 × 1004 | 4×, 16× | Yes |
| Off | 2560 × 1421 | 4×, 16× | Yes |
| 2× | 3620 × 2009 | 4×, 16× | Yes |
| 3× | 4434 × 2461 | 4×, 16× | Yes |
| 4× | 5120 × 2842 | 4×, 16× | Yes |

`R/result-ssaa*-af*.json` and `matrix-summary.json` retain results. Each case
reached gameplay outside cinema/loading before measurement, preserved the
requested AF/SSAA values, held actual Quality 1 and submitted both eyes with
compositor return 0 at its actual recommendation 1852 × 2056. An optimized internal
function no longer retained an unused eye argument, so that old observer was
replaced with the public compositor ABI; it is not evidence of independent eyes.

The exact candidate20 additionally passed:

- Current mod2×, SSAA Off, filtering16×: scene 5120 × 2842 and accepted eye images
  1852 × 2056 (`result-final20-ssaa10-af1.json`). The copied config omitted the
  Quality line, testing safe initialization rather than relying on a saved1.
- A private runtime with a different recommendation 1960 × 1960: both submitted
  images followed that recommendation (`result-final20-ssaa10-af1-square.json`).
- Mod2× plus SSAA4× and filtering16×: scene 10240 × 5684, both eyes 1960 × 1960,
  accepted 0 (`result-final20-ssaa40-af1-max.json`). This is an allocation/rendering
  check on this GPU, not a low-memory hardware or performance guarantee.
- Live Quality requests 3, 0, 2, 1 all left the actual native value 1
  (`live-quality20-current.json`). Earlier compiled startup traces show the
  game's default 3 and copied config 0 being intercepted before scene creation.
- Actual same-frame left/right submitted DDS captures at mod2× SSAA Off and4×
  contained the world, turret and hands. Half-float DDS captures and their
  sRGB-converted PNG previews are `final20-current-*` and `final20-max-*`.
  The BMP64 conversion trial was discarded; use the DDS-derived previews.

## Remaining limits and follow-up evidence

This verifies the isolated trolley scene and the listed states/images, not every
chapter, post-effect or physical headset. No AMD machine, physical alternate
headset, FPS/frame-time comparison or direct native options-menu click acceptance
was performed. Saved and live native command assignments were measured instead.
The existing asymmetric-projection/runtime-sizing tests passed. These facts
support compatibility design, not universal hardware certification.

A thin repeated-row band was observed at mod1×. Its scene source remained intact;
the native final-copy shader used inverse dimensions 2560 × 1421 while drawing
into a 2560 × 1440 viewport, causing the final 19 rows to clamp. This was measured
using a one-shot external CB readback and source DDS
(`final-cb19-four.json`, `native-final-source-four*.dds`). The earlier accepted
source has the same 1× backbuffer path. It was left unchanged; no guessed crop or
new rendering resources were introduced. The current mod2× direct-scene path
and its captured images do not have this repeated bottom strip. This task does
not claim to fix that separate 1× edge issue.

Private fullscreen-on starts sometimes crashed on focus activation in native
`metro.exe+7ECEFC`, whose force-windowed method dereferenced an absent swapchain.
Windowed tests were stable; the user's normal fullscreen setting stayed intact.
The private starts did not establish a candidate-specific regression, and no
speculative native fullscreen patch was shipped. Keep this evidence if that
startup problem is reported during normal play.

Next-Gen remains parked and unchanged. The existing reset credit was not used;
the final weekly usage check showed 13% used, above the mandatory remaining limit.

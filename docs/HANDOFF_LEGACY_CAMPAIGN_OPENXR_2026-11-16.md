# Legacy campaign, AER and OpenXR handoff

This records the work on `codex/legacy-flicker-aer` from the November 10
[Legacy closeout](HANDOFF_LEGACY_MISC_RELEASE_2026-11-10.md) through November 16.
The branch started at `92db71e`. The ordinary Steam installation is the
active Legacy configuration. Next-Gen remains parked as described in its
[parking handoff](HANDOFF_LEGACY_ACTIVE_NEXTGEN_PARKED_2026-10-26.md).

## Installed configuration and recovery

Ordinary Steam uses its original game directory, AppID 286690, supported x64
executable 1.0.0.3 and regular save profile. OpenXR is selected on Dustin's
installation, with his existing OFXR tray integration active. The Metro-only
OFXR layer and new launcher checkbox are installed. The checkbox defaults to
off, so a player with an existing OFXR setup can choose when to use the
bundled layer. SteamVR remains a launcher choice.

| Installed file | SHA-256 |
| --- | --- |
| `metro.exe` | `183ef65212e351c55a2832c3f3c8b04616b153697913d33b1e27683163f14e15` |
| `d3d11.dll` | `09d3e5dc84daa7186ae8c54a024614bd23ebe9d39e5c62cd57d589fba6f4e2b0` |
| `Metro 2033 Redux VR.exe` | `98d9116b64afdc1e7d695cf56b45717bc57f17180fb7496210bc48be5e5938ff` |
| `openvr_api.dll` | `c3dd40a2c99525a7acaebe2b200c63bb8e9455d48843a075585e101a310198e2` |
| `metrovr_openxr.dll` | `f7204f60691fc8fe139bd2866eb9086f6f807cae783fbd5ca6b6c52950d31ac9` |
| `metrovr_steamvr.dll` | `bab8ac6ef64e68a9ca53315b0014d131088584b2efdfa6db511d67ec03cfcb4a` |
| `MetroOFXR/XR_APILAYER_XRFrameBridge_diagnostic.dll` | `d1da2371a53471203ec8a45ab05633ed2eb36c994bc660d64eb98db5883e21e3` |

In ignored `Builds/campaign-flicker-20261110`:

- The current installation receipt is `nov15-ofxr/normal-launch/installed.json`.
  It records the exact binaries, settings, verification, and rollback folders.
  The latest verified game DLL and paired symbols are in
  `nov15-ofxr/chapter-menu-review/quit-mod`, with the preceding pair in
  `quit-rollback`. The current `d3d11.pdb` SHA-256 is
  `c0f7c2b3d565d5423e89ec297bca0a5501f231fca596bab6650c788056247954`.
- The launcher and dispatcher backup is under
  `nov15-ofxr/normal-launch/ofxr-review/portable/steam-rollback`. With Metro
  closed, copy the backed-up launcher and dispatcher back to the ordinary
  game directory and remove the three Metro-only layer files listed in the
  receipt to undo the bundle. The current runtime INI is also backed up.
- The preceding external OFXR 8-bit configuration is under
  `nov15-ofxr/normal-launch/ofxr-review/fp16-install/rollback-8-bit`. Keep the
  user’s current saves, VR settings, calibration, and active OpenXR runtime
  when rolling back binaries. A separate isolated profile is useful for
  rehearsing fixtures. It has its own unlock progress.

## AER and image fixes

- AER is selectable again and runs the normal pose, equipment, interaction,
  reload, and watch paths. Eye-aware constant buffers, equipment and HUD
  rendering, and eye-pair lifetime fixes stopped the reproduced left-eye
  duplicate image. Compatibility work covered gameplay entrances, both stereo
  modes and supported scene scales. The campaign, every possible outfit and
  equipment combination, and all physical headsets have no exhaustive
  acceptance matrix.
- AER uses shared game-camera translation across an eye pair and retains each
  eye's tracked pose and projection. Smooth thumbstick turns use elapsed time
  and a consistent body heading across the pair. The startup cinema keeps its
  image separate from the black scene backing. Dustin confirmed the stairs and
  later turning build looked better. Rapid world motion still has temporal
  separation. The retained Dead City actor trial correlates measured native
  object transforms to qualified draws. Dustin saw little improvement and
  asked to retain the experiment without extending it to other creatures.
  See `aer-position-verification.json`, `aer-intro-turn-verification.json`,
  `aer-verified-runtime-summary.json`, and `dead-city-actor-*-measurements.json`.
- Lighting corrections use the projection that produced the sampled depth for
  native point and box-light visibility tests, with restricted point-face
  occlusion handling. Shader qualification also fixes the red light's dark
  rectangle, the distant Exhibition gun-seller light, the Hunter hallway
  lantern/door and far lighting, and the flashlight haze projection
  discrepancy. These fixes share code where the same bad test or projection
  was observed. A distinct source or native light animation can still flicker.
- Decal and floor work covered Exhibition, Riga, Ghosts and Defense. The
  overlapping meshes in Defense use restricted depth bias on the matching
  crossing and track geometry. The fix adjusts raster depth while leaving item
  transforms alone. Ghosts uses narrowly qualified decal depth handling and a
  wall-material path for the remaining stain conflict. The small orange shape
  above the hard hat in Riga and the tiled wall flicker were treated separately.
  Dustin accepted many of these changes. Dry's scripted scene still has
  reported flicker, Defense had a small accepted residual, and the latest upper
  Ghosts wall result awaits Dustin's review. Comparisons against stock helped
  identify source draws. Dustin still wanted the revealed flicker fixed when
  it was present in stock.
- Follow-up chapter surveys included watching scripted sequences and looking
  around on both sides of gameplay transitions. Fit-for-release visual claims
  are limited to the reproductions and checks recorded for individual scenes.
  Use the normal Continue, chapter list, or New Game entry point by default.
  The named Dead City enemy save, Defense checkpoint, and Prologue grate save
  are useful for their specific reproductions.

## Gameplay and presentation

- Hunter walking hand rendering, Exhibition range collision and manual reload,
  and enemy contact were investigated separately. Enemy exclusion is scoped to
  gun collision so a nearby enemy cannot jam a physical reload. Existing world
  collision, combat hit detection, and non-enemy contacts stay on their paths.
  The lighter smoke follows the held lighter using its attachment transform.
  Recheck unfamiliar outfits with bare hands and with gear equipped.
- Trolley Combat fixes distinguish a detached right-controller arm packet from
  intended scripted hands. The entry and boarding phases have their own
  qualification. Native watch digit draws are suppressed while the mod's
  physical watch continues to display the time. The focus-return crash was
  deferred at Dustin's request. The opening Prologue and repeatedly pressed
  grate, plus the Polis railcar, established different extra-arm sources.
  Suppression is scoped to the identified native duplicate paths. Some
  scripted scenes may still show extras, and Dustin reported that an earlier
  Polis attempt also hid intended hands. Use the paired script phases when
  evaluating a future broader fix.
- Either free hand can acquire the supported body equipment in either
  handedness, including the lighter, filter, charger, and healing item, with
  handedness-aware attachment and hand fit. Reserve ammunition intentionally
  uses the supporting hand. The charger is unavailable before the campaign
  gives it to the player. Prologue syringe grip includes the campaign carrier
  correction. A wipe with either empty hand clears the gas mask through the
  native state path without playing the native wipe animation. Holster the
  weapon before using that hand.
- The ammo pouch presents normal-size accessible ammunition with reserve
  indicators and a wider grab region. Single shells and rounds have more
  forgiving insertion. The Duplet's wooden fore-end uses the rigid two-hand
  contact. The forward barrel grip opens it to load, and the Duplet can use a
  closing flick. The revolver has its own flick path. The Shambler deliberately
  has no closing flick. Relevant receipts are in `nov13-pouch-reserve`,
  `nov14-gate-duplet-contact`, `nov15-duplet-wood`, and
  `nov14-mask-wipe-either-hand`.
- Added the yellow four-bar crosshair with separate center and the selectable
  Off, FXAA, FXAA Quality and Edge Blend modes. The existing scene-capture
  path applies post-processing before eye submission; at 1× with AA off the
  normal final backbuffer remains the source. Menus and movie overlays avoid
  the gameplay filter. Effective AA quality and softness are headset
  observations. Weapon swap pickup qualification matches the actual
  gun-shaped sprite/preview when a different weapon can be acquired.

## Performance work

The retained True Stereo changes avoid redundant copies when the complete
high-resolution eye scene is current and reduce repeated draw setup, including
tracking existing render bindings. Existing fallbacks still cover cinema,
loading, and ordinary backbuffer submission. The agent's controlled Dead City
2× comparison averaged roughly 59 FPS. The gain was about 0.24 FPS across the
measured runs, with about 0.22 ms less hook draw time and 0.46 ms lower p95
frame time. Dustin reported moving from the 50s to the 60s and occasional 70s
in his headset and asked to keep the optimization. There is no matched
pre-change headset recording for that estimate. See
`nov15-dead-city-benchmark/compare-result.json`.

Foveated lighting, geometry, and runtime hidden-area-mask experiments were
investigated. No tested method warranted a shipped option under Dustin's
10 FPS requirement, with the picture otherwise preserved. Those paths are
absent from the release menu and renderer. They can be revisited if the
hardware, runtime API, or evidence changes.

## OpenXR, Chapter Select and OFXR

- The mod still uses its established OpenVR-facing interface. For OpenXR the
  dispatcher loads a patched OpenComposite provider that translates controller
  input, poses, eye submission, and compositor overlays. It follows the
  active Windows OpenXR runtime. Virtual Desktop's VDXR was checked in a
  headset. Meta Link and additional runtime/headset combinations remain
  compatibility targets. OpenVR remains available through the native SteamVR
  provider. Normal Steam startup uses the last saved choice, with the
  launcher available whenever the player wants to change it.
- Early private trial runs had a black right eye, head-locked scene, no
  visible tracked hands, and incorrect stick mapping. The corrected trial
  restored per-eye images and tracking, hands, poses, and movement. Dustin
  confirmed the main-menu height and left-hand follow-up, and confirmed
  the room-anchored 2D screen. The earlier separate-save symptom came from
  the isolated trial profile. Ordinary Steam now uses one profile for both
  runtimes. An intermittent thumbstick stall during one OFXR play session
  did not recur on Dustin's next session and was set aside.
- Chapter Select restores held left-stick scrolling after returning from
  gameplay and places a single chapter preview inside the menu's panel.
  The main-menu B button invokes Metro's native quit confirmation.
  The simulator exercised re-entry, loading and the quit flow on copied
  saves. Continue, chapter selection, and New Game are preferred for future
  acceptance testing. The source checks now include the room-fixed overlay
  and gameplay-only AA capture contracts.
- Stock OFXR could initialize with Metro yet show real frames only. The
  optical-flow code rejected a valid linear FP16 eye texture. Metro's V439
  patch accepts the typed or matching typeless resource and encodes the
  internal 8-bit flow working surface with the existing sRGB transfer. It
  retains the FP16 source and output. The older 8-bit fallback is preserved
  for stock layer configurations that lack FP16 support.
- The optional Metro OFXR bundle uses ElliottTate's V439 release 34 with that
  patch. It is enabled in the launcher for OpenXR plus True Stereo and loads
  as a process-local layer, with separate settings and no external tray
  dependency. Tests from the clean extracted ZIP submitted 363 generated
  frames with NVIDIA Optical Flow and 364 with FidelityFX. Both used FP16
  stereo swapchains. The disabled case, clean uninstall, and preservation of
  system OFXR registration and settings passed. The newer packaged build
  awaits a physical headset run and a test on Radeon hardware.
- ElliottTate's current V439 release branch is `native-dlss-fg`. Its
  [FP16 pull request](https://github.com/elliotttate/OFXR-Bridge/pull/2) is
  commit `d54a3ef14811fae52cf2910bf3df4f5e5c947dd1`. Release 38 with
  the change compiled with native DLSS support and passed the D3D12 history
  tests. On the same simulator workload, stock release 38 submitted 366
  application frames with two FP16 swapchains and zero generated frames.
  Patched release 38 submitted 363 generated frames with each optical-flow
  backend. The 8-bit control produced 363 in both versions. The original
  pull request in the parent project was closed as superseded. The bundled
  Metro layer is independent of the pull request.

## Packaging and embedded data

The full release ZIP is intended to include Metro OFXR as an optional feature.
The local ZIP was a full package used to verify installation, rollback and
the process-local layer. Build the full distribution with
`Packaging/Build-Package.ps1 -IncludeVRLauncher -IncludeMetroOFXR`. The
allowlist requires both providers, the dispatcher, launcher, three Metro OFXR
runtime files, and both third-party source archives with license notices.
The pinned V439 patch is tracked in `Tools/VRLauncher/MetroOFXR/FP16-V439.patch`.
The README in the ZIP documents installer and File Explorer/Notepad setup.
Keep the normal Steam prerequisite and active OpenXR runtime requirement.
The Metro build and its ZIP have not been published.

The release DLL contains the accepted equipment, grip, reload, UI font and
VR defaults. The binary audit verifies all 48 embedded reload resources and
the absence of 46 development-only names. Source tests verify fitted weapon
profiles and the body, journal, watch and charger defaults. The shader
replacements, immutable equipment assets, and collision catalog are standard
packaged files. All six installed shader binaries match the verified ZIP.
The OpenXR providers and OFXR layer are separate DLLs by design. Their
recipients get each required file from the same ZIP.

The public-source test suite passed, including 95 C++ test programs and the
Python and PowerShell checks. A new x64 Release build also passed both DLL
audits. Its resource and initialized data sections matched the installed
DLL byte for byte. The executable had a different file hash, so the
installed and packaged DLL remains the previously runtime-verified build.
No new gameplay or physical headset run was performed during closeout.

Closeout removed 5,711 temporary capture and trace files from the campaign
build tree. They represented about 217.3 GiB of logical file size. Measured
free space on D: increased by 71.9 GiB. The selected files were raw eye and
desktop recordings, intermediate render taps, frame/trace data, and OFXR
flight recordings. The receipt is `closeout-20261116/diagnostic-cleanup.json`.
Named saves, verified and rollback binaries, required assets, measurements,
and reference images were preserved. Release package diagnostics default
to off. Normal compatibility logging and existing player controls remain
available.

Keep the project’s agent-controlled files under `D:/Projects`. Ordinary Steam,
Windows and headset software may use their own normal storage. Preserve
active sessions, player saves and calibration. Historical ignored build
directories contain backups, source archives, fixtures and some essential
inputs. Verify the exact hash before installing any DLL.

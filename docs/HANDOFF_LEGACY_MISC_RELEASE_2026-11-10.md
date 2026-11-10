# Legacy miscellaneous fixes — November 10, 2026 closeout

This is the consolidated handoff for `codex/legacy-misc-fixes`, starting from
local `main` at `453bccd` (the November 6 manual-reload integration). Dustin
requested documentation, removal of temporary diagnostics/calibrations,
embedding of required defaults, a commit, and a local merge into `main`.
The dated subsystem notes below preserve the investigation, rejected attempts,
and individual installation receipts. Their older installed-build and session
statements are historical; this document identifies the final installation.

## Current installation and recovery

The final tested build remains **equipment correction-05**. Closeout did not
change production code or replace it with a newly compiled, untested DLL.
Both ordinary Steam and isolated Legacy have this exact pair:

| File | SHA-256 |
| --- | --- |
| `d3d11.dll` | `6ef682352c2cf96d8cc6e27663d5c26b60aeaf1703b2ede1a5050980312de63f` |
| `d3d11.pdb` | `b745bcf692c48166c3e4429b65f433decc7d08f71142f306a6c6c2da2d5ada1a` |
| Supported Legacy `metro.exe` | `183ef65212e351c55a2832c3f3c8b04616b153697913d33b1e27683163f14e15` |

- Ordinary installation: `H:/Games/Steam/steamapps/common/Metro 2033 Redux`.
- Isolated installation: `D:/Metro2033VR-Experiments/Legacy`.
- Isolated launcher: `D:/Metro2033VR-Experiments/legacy-launcher.json`;
  `modSha256` must match the DLL above. Its closeout file SHA-256 is
  `0c39ab12c26fd941bc644d800889103198bc207f70015127c38ab6031a6e21b3`.
- Final pair: `Builds/left-handed-equipment-recheck-20261109/correction-05`.
- Installation receipt and immediate rollback:
  `Builds/left-equipment-correction-20261110/installation-receipt.json` and
  `baseline`. The preceding DLL is
  `0ff4c87e0c774c00665f8f9cb06bb0ec68abf87c3312108f59904d63f878e6aa`.

To roll back with Metro closed, restore that baseline's paired DLL/PDB to the
appropriate installations and its matching `legacy-launcher.json` to the
isolated launcher path. Keep the player's current settings. Do not choose an
ignored build by timestamp, use an older fixture's hard-coded DLL addresses,
or restore unrelated saves/calibration along with a binary rollback.

Ordinary settings remain byte-identical to their pre-closeout state, SHA-256
`1d2d560030e66aa12fd67b9f4da62cea45d8ce122d0ddfbbcc44cef36282946c`.
Left-handed mode, seated mode, collision, and manual reload remain enabled.
Isolated settings remain restored, SHA-256
`f036d395a7ad0c41f2248d72b059f42041152294c06b0c143fa726bfd8cb3274`.
No game or VR process was running during closeout. No application was launched,
no session restarted, and no personal save, Steam mode, or VR configuration
was changed. Preserve any session Dustin starts afterward.

## Work covered by this chat

### Hurt effects and focus recovery

The original hurt vignette and directional strips were monitor-sized,
camera-local particles with visible rectangular edges in VR. The shader now
qualifies their atlas tiles and fits their opaque edges to each eye's clip-space
boundary while preserving native fade, colour, blending, and UV orientation.
The Dead City trap report exposed a separate lit knockdown variant; that path
now preserves its lighting inputs while applying the same coverage correction.
This uses the eye viewport rather than a fixed headset FOV or monitor size.
Saved replay validation covers three lit viewport cases, two lit negative
controls, and two unlit cases on both hardware D3D11 and WARP. Dustin accepted
the knockdown follow-up. Evidence: `Builds/hurt-effect-20261106` and
`Builds/hurt-dead-city-20261106`; implementation: `HurtOverlayShader.h` and its
qualified draw scope in `HackerContext.cpp`.

The translucent duplicate image after Alt-Tab was reported through the headset,
not just OBS's blended desktop eye view. Device recovery could recreate
quarter-resolution effects at the wrong scene scale. Reset now invalidates the
VR scene resolution before rebuilding those resources. Recorded bad-focus
targets were 640x360 instead of 1280x710 for the measured 5120x2842 scene.
Dustin accepted the follow-up. See [focus recovery](IMAGE_FOCUS_RECOVERY_2026-11-07.md)
for the captures, correlations, runtime-size tests, and rollback.

### Stationary and trolley turrets

Stationary DSHK support adds holstered physical handle acquisition, two-hand
aiming, trigger fire, and rigid authored hand poses. Follow-ups addressed
collision preventing access, grip-signal dropout while pressure was still held,
unwanted native dismount/weapon transitions, and intermittent native target
override of the barrel's firing direction. A further measured entry-phase
gate fix lets accepted hand input aim before the native mount animation
finishes, without bypassing ownership or firing eligibility. Dustin accepted
the shot correction and improved entry. See [stationary turret history](TURRET_GRAB_INVESTIGATION_2026-11-07.md).

The forced trolley mount attaches hands automatically, accepts two-hand aim,
and preserves native mount ownership. In the original right-handed controls,
RT fires and the right stick rotates the platform. Handedness later routes
weapon/support controls through their roles; stick selection is independent.
Tracking loss stops input without forcibly dismounting the trolley. See
[trolley controls](TROLLEY_TURRET_2026-11-07.md) for qualification and native limits.

The loading-screen crop came from a short loading panel outlasting the cinema
gate. The corrected gate keeps the existing cinema surface until the panel
ends. Moving-trolley hand drift came from using the current simulation
transform while Metro rendered an earlier published transform; hands now use
the matching native render packet. Measured separation was about 14–20 cm.
Dustin accepted these follow-ups. See [trolley visual fixes](TROLLEY_VISUAL_FIXES_2026-11-08.md).

### Graphics settings and storage

SSAA 0.5x/Off/2x/3x/4x and texture filtering 4x/16x remain selectable, with
runtime-dimension and rendering checks documented in [video compatibility](VIDEO_SETTINGS_COMPATIBILITY_2026-11-08.md).
Quality assignments are protected at Medium, including startup and live native
assignments. This is a fallback, **not completed support for other presets**.
Dustin originally asked to attempt the other presets first and correctly
objected that the fallback was chosen prematurely. Low/High/Very High have not
been proven impossible. He then explicitly deferred that work; do not resume
it merely because this handoff mentions it. Preserve Medium during any future
preset-specific shader investigation. Hardware and 1x edge limitations remain
in the dated note.

The authorized storage audit recovered approximately 250 GiB of observed D:
free space by removing verified generated intermediates/caches and transparently
compressing cold data with byte verification. Logical folder size still counts
uncompressed data and hardlink aliases. Required assets, finished binary/symbol
pairs, unique captures, and Next-Gen were preserved. See [storage maintenance](STORAGE_CLEANUP_2026-11-08.md).
`Builds` is ignored but contains required inputs; never delete it wholesale.

### Knife and VR menu controls

The regular melee knife can flip between normal and reverse grips while held.
Dustin corrected the requested button from LT to RT; the implemented action
uses the weapon trigger. The measured handle centre stays fixed, fitted fingers
wrap its wooden handle, and flipping resets blade sweep/contact history so the
flip itself cannot become a stab. It is an immediate orientation toggle, not a
spin animation. See [knife grip](KNIFE_GRIP_FLIP_2026-11-08.md).

[VR controls](VR_CONTROLS_2026-11-09.md) introduced seated mode, a live hand/weapon
collision switch, and forwarding of native XInput vibration envelopes to the
tracked controllers. Seated mode suppresses physical leaning moving the native
capsule and automatic crouch pulses; tracked hands/head, stick motion and button
crouching remain. **Seated mode and left-handed mode apply after restarting
Metro.** Collision and independent stick selection apply live. Haptics were
verified at the API boundary with controlled envelopes, not by claiming felt
vibration on every controller or coverage of every gameplay event.

The seated elbow/sleeve follow-up stabilizes an ambiguous shoulder-to-wrist
bend using torso-relative history. The measured 2 mm wrist sweep previously
moved the elbows roughly 49 cm; the seated solver reduced that to 1.36 mm while
retaining the wrist target. Standing uses the original bend path. See
[seated arm stability](SEATED_ARM_STABILITY_2026-11-09.md); headset comfort remains
separate from this solver verification.

Collision off now retains scene-depth occlusion: hands/weapons can pass through
objects and disappear behind nearer depth-writing surfaces instead of drawing
over everything. Native character collision and blade-hit detection remain
separate. Hardware/WARP depth-scope checks cover both eyes; see
[collision-off depth](COLLISION_OFF_WORLD_DEPTH_2026-11-09.md).

### Left-handed rendering, equipment and reloads

[Left-handed mode](LEFT_HANDED_MODE_2026-11-09.md) supplies weapon/support role
mapping, left-shoulder holstering, physical hand identity for calibration/haptics,
and independent stick routing. The initial explanation failed to make the
restart requirement clear. Dustin explicitly chose to leave live switching
deferred after discussing it; it is not a current implementation task.

The initial role checks missed disappearing tessellated weapon surfaces.
Reflected geometry reverses both triangle winding and the hull shader's facing
test. Three measured Legacy hull variants now receive the narrowly scoped sign
correction, with native state restored outside reflected draws and while
capturing reload geometry. [Weapon visibility](LEFT_HANDED_WEAPON_VISIBILITY_2026-11-09.md)
records the weapon sweep, D3D11/WARP checks and remaining AKSU/attachment gaps.

Muzzle effects now compose reflection before each eye's correction rather than
reflecting eye separation. There were 457 paired corrected flash/companion
draws across seven models, with maximum measured affine error 0.000031 m.
A larger firing/loadout sweep is not equivalent to qualified effect captures
for every gun: dedicated flamethrower/special-effect and separate AKSU captures
remain incomplete. See [stereo and journal](LEFT_HANDED_STEREO_JOURNAL_2026-11-09.md).

Subsequent fixes anchor journal book, hand, page and compass to the dominant
controller/current native palm; preserve readable text; give the lighter the
correct reflected raster/hull state; correct charger operating-hand parity;
and use fresh per-eye camera data for body equipment and sleeves. Left-handed
defaults restore filter/lighter to the front chest plane and mirror the whole
syringe row consistently for drawing and pickup. See [equipment alignment](LEFT_HANDED_EQUIPMENT_2026-11-10.md).
These earlier checks did not establish every full charger transition.

The final correction found a **106.8536-degree** support-hand rotation when
starting the native charger or journal. Left-handed support hands retain their
anatomical mount during those actions; the opening outfit uses measured palm
row 54 outside its scripted exception. No guessed controller rotation or larger
grab box was introduced. Dustin clarified that his failed filter attempt was
with the mask off; the prior code intentionally disallowed that. The visible
spare can now be carried while bare-faced, while insertion/replacement still
requires a worn mask. See [charger/filter correction](LEFT_HANDED_CHARGER_FILTER_2026-11-10.md).

Manual reload retains the preceding integrated implementation and reflected
capture/replay handling. Hellbreath's fresh-carrier contact incorrectly used
the empty weapon count instead of the native preview count; that source is
corrected. Tikhar's reported reset was reproduced with incomplete chapter
loadout records; a native full checkpoint completed the cycle without a Tikhar
code change. Hellbreath physical and button-eject cycles, Tikhar, Helsing and
VSV completed reload and fire on the special-reload candidate. Duplet live shell
reload was also checked during the reflection work. Do not call weapon rendering
or firing sweeps full manual-reload acceptance for every weapon. See
[special reloads](SPECIAL_RELOAD_FIX_2026-11-09.md).

### VR gameplay prompts remain unfinished

The semantic-token resolver prototype and its tests are retained behind the
explicit `/p:MetroVRGameplayPrompts=true` opt-in. It is **not enabled in the
installed release DLL**. Offline native parser tests do not verify the game's
font renderer, hook installation, line wrapping or ambiguous stick prompts.
The [prompt handoff](VR_GAMEPLAY_PROMPTS_2026-11-09.md) describes the outstanding
in-game work. This request was not fully completed; do not imply otherwise.

## Final runtime coverage and remaining limits

The latest series covered opening, regular, Armory and late outfit families.
The exact final DLL opened the journal across all four without the rotation
jump; 338 measured journal stereo pairs matched instance data. Charger native
pump/stow succeeded in regular, Armory and late fixtures; opening established
pickup only. Nine outfit/pose combinations retained support-hand orientation
through charger transitions within 0.000002 degrees. Filter mask-on/off and
drawn/holstered cases, stocked body equipment, and external simulator-driver
interactions are itemized in the latest correction handoff.

Final right-handed standing regression fired a Duplet, picked up the filter,
pumped/stowed the charger, and matched 90 equipment stereo pairs' instance and
camera data. Earlier tests also covered the unreflected shader bindings,
standing arm solver, focus, menus, trolley and existing interaction paths.
This does not mean every older test was rerun on the final DLL.

One instrumented final-DLL trial exited with `0xc0000005` while its observer
was unloaded/reloaded; no dump established the cause. Repeated final-DLL
verification with hooks kept loaded, plus the right-handed session, exited
normally. Preserve that uncertainty. Exclude expired simulator inputs,
stalled-loading-frame presses, zero-stock items and unavailable native actions
from successful-test counts. Physical headset appearance, all outfits' actions
where the game restricts them, all weapon attachments, other headsets and AMD
hardware are not universally verified. Grasp/raw fallback continuity is not
proof of universal anatomical alignment.

## Diagnostic cleanup, embedded data and closeout checks

Closeout evidence is in `Builds/legacy-misc-closeout-20261110`:

- `install-audit-before.json`: initial installed file inventory and seals.
- `diagnostic-cleanup.json`: six old performance capture files removed from
  the two active `vr_perf` directories into `removed-runtime-diagnostics`, with
  before/after hashes. Total file lengths: 3,894,674 bytes. They are retained
  offline as evidence; neither game folder has active performance captures.
- `verification.json`: both DLL/PDB/settings pairs unchanged, all 156 required
  external runtime assets present, eleven release INI flags zero in both
  installations, and no temporary `vr_*.txt` calibration overrides.
- `public-tests.log`: fresh complete `Tools/run_tests.ps1` pass for closeout.
- `source-seal.json`: source/test/packaging hashes for the integrated tree.

Both DLL audits pass: 46 development-only markers absent and all 48 embedded
resources matching `Packaging/manual-reload-assets.sha256`. The measured turret
pose is among those resources. Accepted weapon/body/hand/knife defaults reside
in source or sealed embedded assets; no temporary calibration file is needed.
The immutable body mesh/material payload, collision catalogue and six standard
shader replacements remain the established external runtime assets. They are
not temporary calibrations and must remain installed/packaged. Development
manual-reload sidecars are not used by the embedded release or copied by the
release allowlist; preserved historical assets were not purged.

Normal bounded compatibility logging and user-facing calibration controls
remain intentional features. Development harnesses, captures, IK diagnostics,
healing/pickup/crash traces and native trial flags remain disabled in Release.
No external recorder/game/VR process or process environment override remained
at closeout. Historical probes, test scripts, rollback pairs and unique evidence
remain offline in ignored `Builds`; removing them from the shipping path does
not require destroying the evidence needed to reproduce the investigation.

The closeout makes documentation changes only after verification. No new camera,
render target, physics query, recurring diagnostic, performance measurement
claim, or runtime cost was introduced by cleanup. Do not interpret the full
source suite or binary audit as additional gameplay/headset acceptance.

## Local integration and next work

Commit the accumulated source/tests/dated notes and this closeout on
`codex/legacy-misc-fixes`, then merge it into local `main` with an explicit merge
commit. Retain the feature branch and all verified recovery pairs. Record the
resulting identifiers in the local closeout receipt. No push, publication,
release upload or account reset is part of this authorization.

Start future work here and in the latest correction handoff. Outstanding work
includes physical-headset acceptance of the latest left-handed corrections,
the prompt prototype, broader hardware/weapon coverage, and explicitly deferred
graphics presets/live handedness. Preserve Next-Gen, its branches, archive,
isolated installation and profiles; it remains parked. Do not treat historical
launch commands or test fixtures as authorization to operate a new user session.

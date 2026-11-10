# Regular knife grip toggle — November 8, 2026

Dustin requested a reversible grip for easier stabbing, with a good fit around
the knife handle. He corrected the requested button from LT to **RT** during
implementation. Candidate02 uses RT; candidate01 was the superseded LT build.
Work remains on `codex/legacy-misc-fixes`; the pre-existing worktree changes are
preserved. Nothing was committed or published by this task.

## Installed behavior

Hold the regular melee knife with the existing grip interaction, then tap RT to
toggle its orientation. Hold grip to retain it; releasing grip stows it and the
next pickup starts in the normal orientation. A held trigger does not repeatedly
flip, and a trigger already held during pickup must be released before flipping.
Pressure hysteresis rejects trigger chatter. The binding works with either
supported holding hand and uses the existing controller input, without a headset
or controller-model-specific binding.

The orientation switches immediately; this is not a spinning animation. A brief
haptic pulse confirms the change. RT remains consumed until released if the
knife is stowed mid-press. LT retains its existing behavior.

The actual macheta wooden handle centre is `(206.5,-0.5,5.5) * 3/8192` in model
coordinates. A half-turn around its authored Z axis preserves that centre and
the guard's finger side. Rendering, physical blade queries and world collision
use the same transformed grip. Flipping resets blade sweep, contact and gesture
history so the orientation change does not qualify as a physical swing.

The regular knife has its own cached finger endpoint, separate from throwing
knives and grenades. Fingers remain wrapped around the handle independently of
squeeze pressure. Normal and late-game gloves were fitted from the actual
skinned meshes and existing authored rig endpoints. The thicker right glove
needs a measured 5-degree local-Y thumb-base adjustment. No scale adjustment,
new hand mesh, changed equipment mount or additional GPU surface was added.

## Build and verification

Private evidence root: `Builds/knife-flip-20261108`.

- Release x64 builds passed with manual reload enabled and disabled, with the
  test harness disabled. Existing dependency PDB warnings remain.
- `Tools/run_tests.ps1` passed all public-source checks. New tests cover grip
  toggling, pressure chatter, tracking/input interruptions, pickup/stow,
  retained trigger consumption, rigid transforms, invariant handle/guard
  geometry, sweep reset, and the separate cached holding pose initialization.
- Release binary audit passed: 46 development-only markers absent and all 48
  embedded reload resources match `Packaging/manual-reload-assets.sha256`.
- The production pose code produced zero hand/knife triangle intersections in
  all eight tested combinations: both hands, normal/late gloves, both grips.
  `production-geometry.json` records these measurements. Blender previews use
  the actual knife texture and a neutral hand material, not the game lighting.
- The isolated Legacy simulator performed real shoulder holstering, knife
  pickup, RT flips, sustained presses, pressure chatter, release and stow with
  both hands. No ownership state was forced to make these tests pass.
  See `runtime-right-toggle02.json` and `runtime-left-toggle02.json`.
- `runtime-rays03.json` traces native blade queries in both orientations and a
  physical reverse-grip movement. The measured handle-centre change on a still
  flip was about `4.9e-8` game units. Native query directions match the visible
  blade transform with dot products above 0.9999999. Flipping cleared the active
  gesture; subsequent physical movement reactivated it. No impact callbacks
  occurred in the air test. This does not establish enemy damage acceptance.
- The complete source snapshot and hashes are `source-build02.zip` and
  `source-build02.json`; the source was rechecked before installation.
  Subsequent edits only update documentation and correct an LT-to-RT test comment.

The simulator validates the input and native geometry paths, not physical
headset comfort or final visual acceptance. The desktop screenshots did not
provide a useful close view of the hands; visual fitting was checked against
the actual production-skinned meshes. No claim of testing every headset or GPU
is made. Other rendering paths, shader settings and runtime resolution handling
were not changed. Low/High/Very High Quality support remains deferred as requested.

### Fixture notes

The first private startup failed with OpenVR error117 while SteamVR room setup
was launching. The preserved baseline initialized after that owned setup window
was closed, and the unchanged candidate then initialized successfully.

Initial checkpoint attempts entered scripted equipment ownership or an unsuitable
load state; those attempts did not count as knife acceptance. The successful
test used a copy of `duplet-long-20261106/profile-vr/.../2033_vr_survival_l05_lost_tunnel`.
The first controller helper reached its normal ten-minute expiry during the first
ray-check attempt; that failed assertion remains in `runtime-rays02.json`.
Restarting only the helper produced the successful `runtime-rays03.json` capture.
All probes and simulator input helpers stayed outside the installed release DLL.

## Installation and rollback

Candidate02 is installed as a paired DLL/PDB in both:

- `H:/Games/Steam/steamapps/common/Metro 2033 Redux`
- `D:/Metro2033VR-Experiments/Legacy`

Hashes:

| File | SHA-256 |
| --- | --- |
| d3d11.dll | `d064f9df8b27bbc1916ca2ffa49e6ff3052e51469ca726f96ac8b2d55746e914` |
| d3d11.pdb | `686ec8fa7a34150b028ff44106b8ad8350fb28afc9d7226aca42c55b539df158` |
| unchanged metro.exe | `183ef65212e351c55a2832c3f3c8b04616b153697913d33b1e27683163f14e15` |

`D:/Metro2033VR-Experiments/legacy-launcher.json` pins the candidate DLL hash.
`installed02.json` records the installed files and launcher hash. No setting is
needed to enable the toggle.

Rollback files are in `Builds/knife-flip-20261108/baseline`: candidate20's paired
DLL/PDB and the previous launcher JSON. DLL SHA-256 is
`4db61b1dced99f3c48979f8db716c81a0971cc37bd2a1d519fbcc9f568e67409`;
PDB SHA-256 is
`c732b8a0c9c4cc7648c8b9b4afd7a384a455c88837e7c0ffdf90ac71488287fa`.
Restore the pair and launcher together, only with the game closed under the
current session authorization rules. Do not choose ignored output by timestamp.

The owned isolated game and private SteamVR session were closed after testing.
Personal saves, settings, calibration, ordinary OpenVR configuration and required
assets were hash-checked. Steam's offline setting was not changed. Only the
installed pairs, isolated launcher pin and private compatibility log intentionally
differ. Preserve any new session Dustin starts after this handoff.

Final preservation verification is `final-verification.json` (97 protected
files checked). This task's 160 generated compiler intermediates were removed
after verification, reclaiming 0.846 GiB; DLL/PDB pairs, source seals and evidence
remain. Exact removed paths and hashes are in `compiler-cleanup.json`.

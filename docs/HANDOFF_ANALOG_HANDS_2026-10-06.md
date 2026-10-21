# Analog grip and closed-hand prototype — October 6

Current branch: `codex/ik-hands-collision`. The user confirmed the earlier normal
Candidate 03 finger prototype worked, then requested proportional grip pressure,
a more natural closed hand, and support across controller brands. Galaxy XR is
their current hardware. They authorized continued unattended work while away.

**Later human feedback:** The user reports, "Yeah that works great," for the
installed update. Preserve this build and its HFP2 rigs as the new user-confirmed
hand baseline. This does not establish other controller profiles, AMD coverage
or a measured headset performance result. The proposed next interaction design
is recorded in the development document below.

## Installed state

The new **normal analog/authored-pose candidate** is installed for the next human
test. Metro and the private SteamVR test session are closed. Do not restore the
October 5 release just because an older handoff says the prototype is absent.

| File | SHA256 |
| --- | --- |
| Installed `d3d11.dll` | `D77C54076305545ABB0BC27DADC6842736E5FF08E0306C03247BB69E9EBD9C38` |
| Matching `d3d11.pdb` | `D4782BB25670734BDE75D0688372CAD23907A79FEBC26B59D235FEE7C75FC3BD` |
| `VisualGestures/native-hands/normal-left.rig` | `85F1F0619434D324957B568B6039EC29C5ECA61A51CB97DE7A98863892EFFA0D` |
| `VisualGestures/native-hands/normal-right.rig` | `0E504B78A7FE0164B87DC7730E1EF4E7B2CCA400766B84CF752500076DFB6612` |

Private build/evidence root: `Builds/hand-analog-grip-20261006`. The installed build
comes from `candidate-04-normal`, with `MetroArticulatedHands=true` and
`MetroTestHarness=false`. It contains no harness identity. The prototype stays
disabled by default in ordinary builds. Game-derived rigs, motions, captures,
disassembly, numerical fixtures and research dependencies remain ignored.

The user's configuration and all 27 saved files were restored from the
pre-experiment backup after normal game exit. Normal OpenVR registry and SteamVR
settings hashes match the backup. Old inactive harness request/status files were
preserved under the private evidence root and removed from the game directory.
No controller bindings in the user's normal runtime were changed.

## Implementation and compatibility

Free-hand grip uses the existing legacy controller-state poll. Scalar axis 2
is admitted only when its cached property identifies a scalar trigger axis and
a finite positive value has actually been observed. An axis declaration alone
does not prove a populated binding. A held digital grip with an unpopulated zero
axis retains the earlier binary close behavior. Digital release retains its
120 ms opening blend. Populated analog grip follows finite pressure in `[0,1]`
directly on both squeeze and release; trigger raises the index curl independently.

There are no controller-brand checks. Digital-only hardware remains usable, but
gradual grip requires a pressure-capable controller **and a binding that exposes
that signal**. This work does not establish Galaxy XR's actual legacy pressure
binding, or guarantee analog grip for every SteamVR profile. Do not reinterpret a
second joystick/trackpad or switch the entire input system to an action manifest
without verifying the existing gestures and controls.

Device properties are cached and invalidated by device changes and relevant
events. Existing controller poses, state polls and palette resources are reused.
The render path still prepares each rig once and evaluates each side once per
game frame. No additional enumeration, camera, render texture, physics query,
per-frame logging or dynamic allocation was introduced by the input change.

`HFP1` rig loading preserves the original native left closed endpoint exactly.
`HFP2` explicitly permits a separate free-hand endpoint. Equipment admission
precedes articulation: retained charger/lighter guards remain, and the existing
gesture/support ownership result now protects the left hand during acquisition.
Native equipment, wrist, palm, watch, scripted-hand and excluded mesh paths keep
their prior pose routes. Other equipment families still need broader live tests.

## Closed-pose evidence

The new endpoints use bounded, constant native finger tracks from compatible
normal-hand motions, rather than estimated joint angles. The native motion
reader and its mixed-endian track cooking were traced before decoding. The
format evidence agrees with the original
[MetroTools motion reader](https://github.com/tsnest/MetroTools/blob/34f295a0cc56515d4f8dc9e2ac72660a7bbda9b6/src/metro/MetroMotion.cpp)
at commit `34f295a0cc56515d4f8dc9e2ac72660a7bbda9b6`; the private source receipt
records the exact retrieved files. No third-party implementation was copied into
the mod. The measured quaternion/bind convention from the earlier hand work was
reused. Only the 15 closed finger-local transforms and explicit format tag change
in each rig. Bind/inverse-bind transforms and all other payload remain identical.

An independent Rodrigues/polar-decomposition oracle passed 52,794 articulation
checks on these endpoints, with maximum errors below `5.4e-7` native units.
Native mesh skinning previews and actual normal-game captures show a more compact
grasp. These are still native grasp poses; a perfectly closed fist and physical
hand fit have not been accepted by the user.

## Normal-game verification

The private null-HMD/MetroSim runtime used the exact backed-up Riga save. It did
not send inputs to physical controllers, alter the normal runtime configuration,
call guessed native functions, or write game memory.

- Both hands: five exact grip fractions `0/.25/.5/.75/1`, with rendered captures
  and 486 read-only state samples per side.
- Left squeeze/release: 42 SDK samples and all 21 fractions observed in the mod.
- Both triggers: a half press changed only the index curl; 292 state samples.
- Charger: natural flashlight drain satisfied native eligibility. The measured
  calibrated contact pull drew it; a pressure sweep and trigger input retained
  the native equipment pose. Both finger caches stayed frozen across 389 valid
  tracking/input samples while the native charger heartbeat remained active.
- Holster: native out state cleared, heartbeat expired, and both caches resumed
  with exactly 179 evaluations over 179 observed game frames.

Receipts: `authored-runtime-summary.json`, `authored-timing-summary.json`,
`install-04.json`, `launch-04.json`, and `closeout.json` under the private root.
The earlier partial charger test was inconclusive and immediately restored the
user-confirmed baseline. Investigation found idle synthetic role removal and a
test contact that missed the saved placement. The replacement fixture derives
its contact from the existing calibration. Production gesture geometry was not
changed to compensate. Asynchronous legacy binding readiness is verified before
the private test client emits the pause chord.

All 39 C++ suites, 78 Python tests and Steam/Epic discovery checks passed. The
normal feature-off control also builds successfully. Release warnings are the
existing missing third-party Nektra PDB warnings.

Two clean 20-second windows per build used the same Riga scene, torch enabled,
neutral fixtures, stable focus and no input/submission/readback during sampling.
Window 02 of the new build is excluded because a tool compilation overlapped it.

| Build/window | Scene GPU median/p95, ms | Client interval median/p95, ms |
| --- | --- | --- |
| User-confirmed C03 baseline 1 | 10.208 / 11.244 | 8.512 / 9.462 |
| User-confirmed C03 baseline 2 | 10.222 / 11.224 | 8.493 / 9.347 |
| Analog/authored candidate 1 | 10.160 / 11.224 | 8.549 / 9.786 |
| Analog/authored candidate 3 | 10.308 / 11.236 | 8.754 / 10.053 |

All four windows contain consecutive frame indices. GPU times are similar;
client intervals are somewhat higher in the candidate windows. These short,
separate-session null-HMD measurements do not establish causation, allocation
pressure, physical headset pacing or AMD performance. Per-record dropped and
mis-presented values are `0/2/3/4`; do not interpret them as real headset results.

## Next human check and recovery

Start normal SteamVR and Metro as usual. In the already-tested free-hand scene,
slowly squeeze and release both grips, then both triggers. Judge finger/thumb
shape, palm/watch stability, both eyes and equipment pickup/holster. If grip is
still binary on Galaxy XR, inspect its actual pressure mapping before changing
the implementation. `Tools/probe_openvr_hand_input.cpp` provides a bounded,
read-only 5–30 second capture for normal SteamVR with Metro closed. It neither
launches a runtime nor changes a binding; background-application results must
be compared with the game binding.

Recovery baseline is the **user-confirmed C03** in
`Builds/hand-analog-grip-20261006/baseline`, DLL
`259CC5A24A65E7F2524F05E73908B8ED2CD03CBD9A9CE80EF017CCC9D59D1A88`.
With Metro closed, private `trial_authored.ps1 -Mode Restore -Receipt <fresh.json>`
verifies current/source hashes and restores its DLL/PDB **and both HFP1 rigs**.
Do not use the older `hand_trial.ps1 -Mode Off` for this recovery: it restores the
older release. Preserve the current candidate before any further experiment.

Full IK arm rendering, deliberate gun draw/holster, world collision and depth
integration remain unfinished. The next hand milestone needs physical pressure
and pose feedback before it can be called headset-verified. The arm solver and
native collision investigation remain at their documented evidence checkpoints;
no approximate shoulder transform or unverified physics call was installed.

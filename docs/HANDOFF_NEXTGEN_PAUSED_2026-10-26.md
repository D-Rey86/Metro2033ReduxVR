# Next-Gen experiment paused — 2026-10-26

**Superseded status:** Dustin subsequently tested NG55, reported blur and heavy
world pop-in/out, and parked Next-Gen indefinitely to continue Legacy. Rendering
acceptance failed. Read `HANDOFF_LEGACY_ACTIVE_NEXTGEN_PARKED_2026-10-26.md` first.
The native right-hand diagnosis below remains evidence for a possible future
return; it is no longer the active work priority. Do not resume without a new
explicit request. Earlier "accepted" NG55 language means simulator checkpoint
only, not Dustin's physical-headset or full rendering acceptance.

Paused at Dustin's explicit request. Do not resume autonomous work until asked.
Branch: `codex/nextgen-experimental`. Nothing published.

## Installed checkpoint

NG55 remains installed and pinned by `D:/Metro2033VR-Experiments/nextgen-launcher.json`.
Accepted source: `d10b74d0e0810e8b02bb6ad0cf976234f157b4e3`.
DLL SHA256: `0329F7E6AC3A5823C2AAC1B5673D69158AD4872FDD0DDA41689E0ABDB82BBCA7`.
PDB SHA256: `F639A6E3E1CC2B3294A7CD04C89215DD2FF2B630FEAF189671652E9D391B4ED2`.

NG55 adds native shoulder holster/draw and standalone lighter open/stow while
holstered, including drawing the gun with the lighter out. Equipped/stored
lighter placement and stereo flame were accepted in NG53. Private simulator
render/history/native-control checks passed; physical-headset acceptance and
final integrated performance remain pending. See the NG53–NG55 sections in
`NEXTGEN_EXPERIMENT_2026-10-24.md` for receipts and the finite parity checklist.

Regular Steam C25 remains unchanged; all 66 protected-original checks passed
at pause. Independent Legacy and NextGen copies remain under
`D:/Metro2033VR-Experiments`. NG55 recovery is the matching DLL/PDB/content/pin
bundle in `Builds/nextgen-experimental-20261024/ng56-baseline`.
NG53 recovery is `ng54-baseline`. Do not use `ng55-preinstall` as a matching
public recovery bundle: its private NG54 DLL and NG53 launcher pin differ.

Owned game PID 24704 and launcher PID 37380 were stopped. Private SteamVR
ownership was verified from its startup logs (private config path and exact
PIDs); monitor 6700, compositor 31192 and server 35832 were closed. No global
runtime selection or public save profile was changed.

## Preserved NG56 work — unaccepted and not installed

The WIP commit containing this handoff preserves right-hand pose/palette/render
changes and `Tools/test_nextgen_free_right_pose.cpp`. It is not the installed
NG55 source checkpoint. Both Release configurations built, 44 boundary checks
and the equipment-camera check passed, and normal `.text` matched NG55.
Forty poses against each captured normal/Ranger mesh passed vertex-skin oracles,
including left-island preservation and atomic invalid-palette rejection.
Those results do not establish runtime free-right correctness.

NG56 runtime observation recorded zero free-right solves. It was immediately
rolled back to NG55. NG55 reproduces the same normal-outfit empty-hand routing
failure, so the next step is the measured packet-parser defect below, not an
unmeasured pose adjustment. A separate observer's undefined-variable failure
was also rolled back; the repaired observer completed without upload, binding
or draw errors, but still recorded zero eligible free-right solves.

Private evidence root: `Builds/nextgen-experimental-20261024/`.
Key receipts: `ng56-candidate-seal.json`, `ng56-right-pose-test.log`,
`ng56-observer-failure-01.json`, `ng56-normal-empty-routing-failure.json`.
NG56 binaries remain in `ng56-healing` and `ng56-normal`; do not promote them.

## Exact next step after resume

Baseline run: `ng56-normal-baseline-03`. Native holster reaches FFFF/FF with a
valid owner, free-hand lease, camera and hand/sleeve palettes. The adapter fails
because the parser clears the digital-watch span before arm preparation.

Captured untouched packet: `normal-empty-command-packet.bin` in that run.
Hand 12132 is at byte 3916 in section 5; watch 6108 is at byte 12444 in section
13. They use matching geometry bindings. All 39 camera view/projection/viewport
words are byte-equal. See `ng56-normal-empty-packet-audit.json` and
`ng56-normal-empty-watch-root-cause.json`.

`NextGenViewmodelPacket.h` admits exact `SameChart` cross-section pairing only
for Ranger (`Kind::Late`). Normal empty-hand draws rebuild the same chart
across intervening world commands, and consequently lose their watch. Normal
`NextGenArmRender::Begin` requires that watch and rejects the whole adapter.
The measured candidate is to admit Normal in this exact-chart branch while
retaining unique-watch, geometry and complete-camera equality requirements.
This parser change has NOT been made.

Add normal repeated-complete-chart positive coverage and changed view,
projection, viewport, geometry and duplicate-watch negative controls. Keep the
existing incomplete-chart rejection. Preserve failed NG56, build a separately
identified candidate, state this evidence before reversible deployment, and
rerun normal then Ranger free-right GPU/contact/history checks. Do not assume
that fixing admission proves the pending right-hand implementation.

Do not feed a transformed palette into `PublishHealingLeftHand`: it expects
the original preferred-model palette/contact parent. Opposite-hand injection
targets still require an exact actual-parent path. Supported free-right scope
matches C25's normal and Ranger shared body paths.

## Resume efficiently

Internal LTCG functions can use optimized argument conventions. Read measured
globals or disassemble call sites before interpreting Frida arguments. The
first `baseline-arm-guards-01` report used incorrect ABI assumptions; the
corrected `baseline-arm-guards-02` and packet receipts are authoritative.

Private `session_probe.py` now runs `probe-lint/check.cjs` before queueing a
script (ESLint syntax/no-undef/no-unreachable). Preserve this gate. One durable
launcher/Frida attachment only. Keep normal and experimental builds sequential.
No further implementation or gameplay was performed after the pause request.

Remaining finite scope includes right-hand equipment interactions, journal/UI,
Helsing, charger/pump, throwing/fuse, physical knife, and integrated acceptance.
Analog/Survival coverage is parked pending suitable saves; do not play through
the campaign to acquire outfits. Consult the existing checklist before expanding
scope. No claim is made that the experimental port is release-ready.

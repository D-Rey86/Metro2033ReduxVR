# Shared scripted camera pitch follow-up

The user accepted the hands/arms changes in DLL
`94CD2C2B142E90A74A53360C3BD080773A160121761B457EA9476A4D61960BA0`,
but Riga's drink remained level and Church's upward view showed missing geometry.
That DLL, matching PDB, source, current saves and settings were preserved in
`Builds/cutscene-camera-pitch-20261005/baseline/` before this investigation.

## Measured native routes

Read-only observations of the unchanged baseline found two camera routes.
Riga's native source pitches down about 55 degrees during drinking, with camera
state 5 active despite actor `+F92` having value 1. Native `+2878B0` selects
state 5 through setter `+3AA130`; `+287A70` releases it to state 0. The actor
forced-look bit is a different contract and does not cover this camera route.

Church's earlier ride remains in state 0 while a first-person animation effector
with raw flags `0xE18` carries the native source up about 83 degrees. Church also
uses state 5 during its later turn. Both scenes return to state 0 after release.
The mod omitted these routes from its shared camera-owner predicate, cancelling
the native pitch in the rendered view. This disagreed with the native view used
by the game, including its visibility decisions.

The native camera source is player `+640`, with player owner at camera `+30`,
state slots `+38..+60` and active index `+68`. State 5 uses vtable `+B44E40`
and a descriptor at state `+108`. The reader validates the setter signature,
owner, state, descriptor and coherence before accepting it. Note that state
`+10` is position, not Euler angles: the external diagnostic field named
`stateAngles` is historical and must not be interpreted as rotation. Source
forward and global engine forward provide the pitch measurements.

Descriptor `+1F` alone is not a cinematic signal. The full bone-orientation
branch is also health-gated, and ordinary camera profiles have this flag set.

## Shared change and limits

The camera predicate now includes validated state 5. The state-0 animation
route requires both the previously accepted scripted hand assembly and a
native first-person animation effector. `0xE18` is deliberately kept out of
the generic camera/viewmodel observer flags; ordinary weapon and pump routing
retain their existing semantics. Existing authored-viewmodel effectors can
also supply the animation signal, under the same hand-assembly restriction.

These signals feed the existing native input, source basis and rendered camera
consumers. No chapter-name list, angle threshold, transform approximation or
new camera is used. The accepted hand renderer and its instance/bone routing
are unchanged. Reads share the once-per-frame snapshot, the existing bounded
effector loop and existing release hysteresis. No additional search, allocation,
logging, physics query or rendering resource was added to the frame path.
This uses CPU/native ownership, with no headset or GPU-vendor branch. Actual
headset frame-time impact has not been measured.

Candidate DLL:
`185C802D5A83733DEA9EB1B1F476AA2C652B0CB5BA4700A15600319A80C6A026`.
The exact equipment release properties were used. The 35-case policy test,
town ownership guard, native camera release guard and equipment release binary
audit pass. The older aggregate native-only guard remains unavailable because
this public checkout lacks `Tools/observe_native_look_state.py`.

Private-runtime checks passed: Riga's drink looks down at the attached hands/cup
in both eyes; Church follows the upward animation and later target turn; both
return to state 0 with inventory UI allowed and independent simulated HMD pitch.
Armory's previously working opening still crawls through the tunnel and returns
to ordinary controller hands. Camera traces and compositor captures accompany
each phase in the local package. Eye captures are sequential, not synchronized
stereo pairs, so rapid animation can put their images at different poses.
These are sampled visual checks, not proof that no brief pop occurs anywhere.

Candidate measurements retain native Riga pitch down to -54.858 degrees and
Church's range -52.324 to +83.667 degrees. The accepted hand renderer and
`VRPose.h` match the 94CD baseline byte-for-byte. Candidate matching PDB:
`58D84F8DB82042EFA193D3F2462328E210250E35B207DA6E89C6D72D64D47E48`.

Metro, the external sampler and owned private SteamVR processes are closed.
All 27 save/profile files match the fresh baseline (four changed files restored).
User/game settings, normal OpenVR registry and normal SteamVR settings match
the baseline. Candidate DLL/PDB remain installed. Do not reopen SteamVR after
cleanup. The user subsequently confirmed in the real headset that Riga and Church are
fixed. This candidate is accepted for those scenes.
Unobserved scenes are covered only if they use the same native contracts;
whole-game correctness is not proven.

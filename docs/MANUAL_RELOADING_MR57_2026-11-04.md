# MR57: physical flamethrower pressure lever

MR57 adds the physical pressure lever to MR56's fuel-hose reload. Thirteen gun
reload implementations remain installed in Steam primary and isolated Legacy.
Hellbreath's physical crank, AKSU and capacity/attachment variants remain open.
New VR integration, reach, feel, appearance and performance await Dustin later;
no new private-simulator acceptance loop was performed.

The isolated native flat-screen game qualified the existing class A6F4B0 and
input wrapper 2E3A70. Native actions32/29/31 enter, stroke and close the pump.
Two native strokes raised pressure1.06848 to3.56449 with fuel130 unchanged.
Production dispatch uses this same native event interface on the existing game
input thread. It does not write pressure, fuel or animation state.

Bone27 is the lever,26 the piston and28 the linkage. The measured lever hinge
fit has maximum1.724micrometre residual. The maximum observed first stroke was
74.681754degrees. Fifty samples preserve one complete native outgoing coupled
curve, used continuously in both directions. Separate native animation branches
vary by up to2.07mm at the same lever angle; partial hand reversals therefore do
not switch between branches. This is a measured native path, not an inferred
fixed-rod hinge or a claim that75degrees was the authored endpoint.

Acquisition uses the actual fat horizontal handle, not its support shaft. The
flamethrower needs no arbitrary weapon-roll gate. Grip ownership lasts until
release or invalidation rather than cancelling when the hand leaves a narrow
path. The hand follows its acquired contact with the existing4-to8cm comfort
blend, retaining wrist orientation and existing articulated controller fingers.
One full outward/return stroke queues one native pump action. Legacy Tikhar and
Helsing retain their original roll, motion and event paths.

The native body is drawn last. All600 captured body/fuel palettes match the
owned37-bone CPU skin exactly. Fuel2472 shares the40740 body's instance. The
7806 rigid shell and277 normal1236 glass samples equal body-parent times root29
within8.71micrometres. Twenty-three other glass samples have different joins;
the render adjustment qualifies against the owned native parent and rejects
those reflected copies. Current HUD skin supplies the root independently of
draw order. All parts use the same frozen gun root while gauge/fuel data remain
live. The existing37-bone collision override uses the same lever/piston/link.

No new camera, render target, graphics buffer, device enumeration, hierarchy
search or collision query was added. The extra fuel-palette and rigid adjustment
paths run only while pumping. Existing body replay resources, CPU shadows,
controller snapshots and both-eye rendering are reused. No runtime/KAT settings
changed. All owned native games/helpers are closed.

Verification:81 C++ suites, enabled/disabled Release, shared WARP stereo/replay
checks, and1,339,353 production-header checks against600 captured native palettes
passed. These checks do not establish VR runtime or headset acceptance.

Private receipts and reversible MR56 backup are under ignored
`Builds/reload-expansion-20261103`: `mr57-installed.json`, `mr57-source-seal.json`,
`mr57-seal.json`, `before-mr57-install/manifest.json`, and `before-mr57-source`.
Only `mr57-release-enabled` is deployed; preliminary MR57 outputs are not the
installed pair. Existing42 manual assets and both settings files are unchanged.
All131 protected originals/historical seeds plus32 Cave-seed files match.

# Knife pickup and throwable grab-area calibration

Dustin reports the accepted head-aimed build works well, but knife grabs select
syringes. Left pickup succeeds mainly at the bottom of the pouch; right pickup
fails. Throwables are absent from grab-area calibration wireframes.

## Measured causes

The installed body layout matches the accepted nine-item default. Its knife and
first syringe are close enough that the existing hand volumes overlap both.
At the knife handle centre the first syringe contact centre is .104347m away;
the pouch/handle pickup centre is .036072m away. Syringe routing previously ran
first and prevented throwable acquisition regardless of that distance.

Knife pickup covered the exposed native handle only. The pouch vertices were
absent from the pickup bounds. The native indexed pouch mesh is now measured
using its existing renderer transform and backing offset. Combined bounds in
mount coordinates are [-.0692138672,-.0401000977,-.0206909180] through
[.0692138672,.1224975586,.0776225586]. Held transforms and assets are unchanged.

Calibration explicitly limited sizing and outlines to the original five types,
with a ten-box renderer cap and id5 as the hand marker. Those exclusions account
for the missing knife/grenade outlines; they are separate from native throwing.

## Changes

- Overlapping syringe/throwable contacts choose the closer eligible item centre.
  Syringes still acquire at their own centres and retain their existing hold.
  Mask/filter/charger/lighter contact priority is preserved. A contacted
  throwable also takes precedence over the broad face-removal sphere, matching
  the existing physical filter/syringe policy. Empty/unavailable throwables do
  not participate.
- Knife pickup includes the measured pouch and exposed handle. Grab-area
  calibration uses the same bounds and scale as gameplay.
- All nine item types support adjustable grab areas. Either grip selects/saves
  a grab area. Wireframes include five syringe slots and both hand contacts,
  with a bounded fifteen-box capacity and a separate hand marker.
- Existing version1 size files keep the original five values and default the
  four new sizes to1. Explicit saves write version2 with all nine types; backup
  and atomic replacement retain the existing storage policy.
- Contact calculations are cached for one completed input snapshot and reused
  by arbitration/acquisition. No extra camera, RT, physics query, device search,
  asset scan, allocation or per-frame logging is introduced.

## Verification and installed state

150277 grab geometry/settings checks pass, including the original five targets,
new bounds resizing, legacy import, nine-item roundtrip and malformed input.
89 body pickup checks pass. 80 actual shared-route tests cover retained syringe,
filter/mask behavior and throwable precedence over the face sphere. D3D11
hardware and WARP tests pass full-capacity stereo outlines, count rendering and
state restoration. Full candidate02 build passes; all49 recorded build sources
match. All eight held transforms and grenade bounds remain byte-identical to the
accepted build. Native launch code is unchanged.

Installed candidate: c35-knife-calibration-fix-02.
DLL SHA256: A787A2F1FDB80544FD49B68C12E8C895716F000A68A03F716260126A758E326C.
PDB SHA256: A97A7A6EF7E99F67D3BB3BBB5FFEDB9D7288291CD8EFE9095C74BC275BB6107A.

The accepted candidate04 baseline is retained at
H:/MetroVR-private-work/body-throwables-20261009/knife-calibration-fix01/receipt.json.
All44 expected protected paths match after installation, with only DLL/PDB
replaced. No game was launched, and Dustin's normal SteamVR session was preserved.
Private geometry evidence is measured-pouch-overlap.json in that baseline folder.

**Live VR acceptance is pending.** Test grabbing around the pouch with either
free hand (right weapon holstered), grabbing syringes at their own locations,
and viewing/selecting/resizing the four throwable wireframes. These checks are
needed to establish real controller reach and visual correctness.

Future arm-mounted knife placement should be considered once stable IK arms and
forearm tracking exist; it is outside this pickup/calibration fix.

## Follow-up: visible palm versus wrist pickup

Dustin supplied C:/Users/Dustin/Videos/2026-10-10 16-30-26.mp4 and reports that
calibration marks the palm, but pickup requires the wrist end to reach the knife.
The52.3-second clip shows repeated right-hand reaches and successful knife holds.
Extracted frames around9s and20-23s show the reported screen-space alignment.
These images alone do not establish depth, actual contact transforms or grip edges.

Source trace confirms right calibration and pickup both use SharedRightHandBox;
right palette substitution occurs before contact publication. No measured root
cause yet, so no game code, transform or installed build has changed. Candidate02
DLL hash remains A787A2F1FDB80544FD49B68C12E8C895716F000A68A03F716260126A758E326C.

Prepared exact-PDB, bounded ReadProcessMemory-only collector:
Builds/head-aimed-throwables-20261010/read_palm_contact_live01.py. It captures60s
at20Hz, coherent body/controller snapshots, contact volumes, actual submitted
hand frames, grip/trigger state, curl pressure, calibration state and camera/eye
chart. No injection, remote calls, input, settings or game writes. Syntax checked;
live collection has not run because Metro is closed and Dustin has not replied
Ready to the request to load normal gameplay. Preserve his runtime/session.
Symbols/types and original-size extracted frames are under
H:/MetroVR-private-work/body-throwables-20261009/palm-contact-video-20261010.
Next step: observe palm/wrist attempts, compare transforms and acquisition timing,
then change only the measured cause. Do not fit an offset from the2D video.

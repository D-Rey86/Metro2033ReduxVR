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


## Measured input-order causes (private runtime, October 10)

Dustin authorized independent desktop/private SteamVR testing with "Go ahead."
The unmodified c35 candidate was read using its exact PDB and SHA256. A right
palm centred on the knife pickup at tracking [-.00924052,-.28564236,-.02373324]
acquired the knife with the controller upright. A 90-degree pitch at the same
measured palm position instead acquired syringe slot0. Contact/hand frames were
valid and fresh. Function observations showed AvailableBodyThrowablePickup
returned -1 before FindThrowablePickup ran: snapshot frame51303, mask state
frame51302, known1, valid player and throwable visual readiness1.

UpdateSharedBodyRightRoute precedes UpdateGasMaskVisualInput in the same input
update. Requiring its publication to already have the new frame excludes valid
throwables on the first input update of each frame. The c36 change accepts only
the same/immediately preceding mask publication during early arbitration.
Current-frame stock reads and hand identity checks remain; actual acquisition
still requires the exact current mask publication after its update. c36 repeated
pitch, roll and combined rotations successfully and returned the knives. Native
stock remained [3,2,0,4]. A right syringe-centred press still selected slot0.

A separate left-hand trial at the measured hand-box centre selected a syringe
without calling throwable arbitration at all. Source traced the fallback in
UpdateHealingVisualInput: when the hand is outside the face area, chest contact
resolution is skipped and the fallback calls FindHealingPickup directly. c37
applies the existing syringe/throwable comparison to that fresh left fallback
press, before starting a syringe hold. Retained ownership and injection are
unchanged. Existing normal/shared healing tests pass163/633 checks, including
new fallback and retained-ownership regressions. An exact extracted production
availability function passes30 context/freshness tests, including unknown/stale
state, tracking/reference loss, controller modes and unsigned frame rollover.

The first c37 final run was invalidated by an NVIDIA graphics reset. Windows
reported LiveKernelEvent141 before compositor/client crashes. Its collected input
snapshot was already frozen before the trial; there is no c37 pickup evidence
from that run. c36 was restored immediately, all44 protected paths matched, and
c37 was retried after this evidence with an SDK-only control helper that creates
no graphics/mirror resources during the pickup tests. Final qualification and
installed state are recorded below when complete.

Evidence: H:/MetroVR-private-work/body-throwables-20261009/palm-contact-video-20261010.
Key original traces: pitch-route03.jsonl, pitch-functions04.jsonl,
pitch-rejection05.jsonl, c36-live-rotated-palm02.jsonl,
c36-left-functions04.jsonl and c37-gpu-reset-events.json.


## Final qualification and installed build

c37-input-arbitration-both-hands-01 is installed.
DLL SHA256 E3B6A0EFCF7E7FF20D000D82578FDBF8FBBE1AA5259B5ADFD795CFDF91F22F37.
PDB SHA256 CBA0D6844503CEF213632F96F23EC366903DA3A641CDD8B7E0750C8AC8894BE1.
Full build passes with49 source hashes; only HeadAimedThrowableInput.inl and
HealingVisualInput.inl differ from c35. Rendering, calibration, hand transforms,
all held rigs and native release code are unchanged. Arbitration/contact cache
is reused; the added left comparison runs only on a fresh eligible syringe
fallback press, with no extra camera, RT, device enumeration, physics query,
allocation or release diagnostics. Lock audit: physical-hand try-read releases
its lock before snapshot/contact reads; no adapter re-enters the healing lock.

The final fresh private launch was visually confirmed in Dead City before tests
(c37-final-scene28.bmp), with both controllers delivering inputs and both actual
hand references valid. c37-final-live-both-hands30.jsonl contains491 coherent
samples, no read errors: left/right knife holds at their measured contact poses,
left/right syringe slot0 at its own mount, and all holds clear on return.
Native throwable stock stays [3,2,0,4], syringe count5. A left knife lift/return
was also observed and its actual knife mesh reviewed in c37-left-lift-visual31-held.bmp.
The previous SDK retry on the loading screen and inactive-left-controller tests
are excluded; body/actor caches alone did not establish real gameplay. See
c37-final-verification.json for the final qualified evidence.

All owned Metro/private SteamVR processes are closed. All44 protected paths
match the pre-investigation baseline with only the new DLL/PDB substituted;
normal SteamVR settings, saves, calibration/layout files and eight rigs match
exactly. Baselines onH retain original c35 and intermediate verified c36.
No system/GPU settings were changed; the graphics reset was recorded, and the
final fresh run completed successfully. No observer/capture code is in release.

Physical Galaxy XR/head-motion acceptance remains pending. Ask Dustin to retry
the original palm-centred knife reach with either hand (right weapon holstered),
then verify a syringe still grabs at its own mount. This fix addresses proven
routing exclusions, not a guessed wrist/palm transform. A remaining visual offset
requires normal-headset measurements; the2D video and null-HMD identity pose
cannot prove alignment during real head movement.

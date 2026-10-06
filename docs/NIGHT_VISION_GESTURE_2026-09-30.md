# Night-vision temple gesture — 2026-09-30

User request: same left-temple location as flashlight, double left grip toggles
night vision. Continue is Dungeon, with night vision available. Private runtime
and game control explicitly authorized.

## Evidence / behavior
Native registration table +CD5320 names nightvision (string +BE56A8), action 0x2B.
Live equipment dispatch +4F8D30 maps it to +4FA2D0 via table +4F8F44/+4F8F00.
Handler accepts pressed=1, checks current item/availability/native busy guards,
and toggles requested equipment state +6C9 between 1 and 4 based on active
slot +119. Reuse this full native boundary on the existing input dispatch thread,
with same player identity, gameplay/menu checks, 500ms request expiry, method RVA
and prologue validation. No direct inventory/state writes or forced availability.

TempleTapGesture.h distinguishes single versus double with 350ms monotonic time.
Both presses need the established left-temple volume; first press is deferred to
avoid any flashlight toggle during a double tap. Single still uses the accepted
native torch setter unchanged. No per-frame logging, allocation, asset load,
new renderer, camera or physics queries. Target test runs only on press edges.
Cached equipment/controller snapshot validates tracking/recenter/device identity.
Blocked equipment, calibration, menus or invalid tracking cancel the pending tap.
Other item inputs and body calibration/embedded defaults remain unchanged.

## Package
Builds/night-vision-gesture-20260930 preserves accepted baseline DLL/PDB/VRPose.cpp.
Baseline EEDD84D5174812C835C055EE70F96330FA26B1F46071861E2119BAA2DDAD6EB6.
Candidate 79581479A937C4D6F2D4897F8548A507459EC80D46949A2057C1D773C7A1F4EA.
Private read-only disassembly/state receipts and simulated controller client stay
in Builds. Native keyboard probe did not toggle and is NOT positive evidence.

## Verification
Pure timing test: 1080 cases across frame rates and inter-tap intervals, plus
held/outside/late press checks, pass. Release build and 14-name audit pass.
Private-runtime Dungeon test passed: double taps changed nightVisionState 4 -> 1 -> 4
while torchEnabled stayed false. Compositor nv-on.bmp visibly confirms night vision.
Single taps changed torchEnabled false -> true -> false while nightVisionState
stayed 4. Read-only receipts: test-before, test-double-on/off, test-single-on/off.
Physical-headset timing/comfort acceptance remains pending. These checks do not
establish cross-headset or GPU performance measurements.

Test Metro/private SteamVR closed through SteamVR's quit dialog. Normal SteamVR
restarted with all private path overrides removed; normal vrserver log confirms
the hardware driver path. Installed candidate retained for headset testing.

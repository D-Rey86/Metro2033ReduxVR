# Performance investigation

## What is known

The game's age does not make VR rendering cheap. The established path duplicates significant rendering work for the second eye, while visibility changes needed for comfortable VR can increase the amount of geometry and effects submitted. High headset render resolutions and supersampling compound that cost.

Performance can also be shaped by SteamVR's motion smoothing/reprojection, headset refresh rate, compositor behavior, connection/encoding overhead, driver state, and Metro's own thread limits. An exact 60/72/90-style plateau is not by itself proof of an in-mod frame limiter.

## Current baseline

The reliable path is multi-pass stereo. Prior single-pass experiments did not provide a verified large gain and caused shader flicker, so they are not the production baseline. A replacement must be based on GPU/CPU timing and draw-path ownership rather than another global toggle.

## Useful measurements

For comparisons, hold these constant:

- exact checkpoint and camera position
- headset refresh rate and motion-smoothing mode
- SteamVR per-application resolution
- mod resolution scale
- Metro quality preset and relevant mod toggles
- GPU driver and VR connection method

Capture CPU frame time, GPU frame time, compositor misses/reprojection, submitted eye resolution, and a short stable interval. Report minima alone only with the full time series; transient lows are easy to misread.

## Radeon integrated graphics alpha check — 2026-11-17

The earlier SteamVR-only test release drew reports of issues from AMD users. The alpha adds OpenXR as another runtime to check. The integrated Radeon results below cover this machine and driver. The causes of the earlier reports remain unverified.

An isolated Steam Legacy copy ran the alpha candidate on the Ryzen 7 7800X3D's integrated Radeon with driver `32.0.21036.18`. The tests used simulated headsets at 768 × 816 per eye. The game reported the Radeon DXGI adapter and LUID `00000000:0001384f`.

- **OpenXR.** The first checkpoint load stalled. A retry reached Dry and submitted both views. The two eye captures were pixel-identical even after the fixture activated gameplay rendering. The RTX 5070 Ti control produced distinct eye images in Dry.
- **SteamVR (OpenVR).** The first run accepted an initial submission. The compositor reported the Radeon, and the OpenVR adapter query returned the RTX index. Mirror capture returned `VRCompositorError_InvalidTexture (102)`. A retry stopped during creation of the compositor's distortion surfaces.

Playable stereo, physical-headset compatibility, and frame pacing on this Radeon remain unverified. The [local test receipt](../Builds/amd-alpha-check-20261117/results.json) records the build hash, adapter logs, and capture paths.

### Pending pre-release integrated Radeon headset test

Test the integrated Radeon with a physical headset through Virtual Desktop.
Record the headset and controller configuration used. Virtual Desktop lists
a GTX 970-class VR-ready PC as its baseline, so headset session startup on
this iGPU is still unverified. [Virtual Desktop requirements](https://www.vrdesktop.net/)

1. Start with OpenXR at low resolution. Verify that Metro's D3D11 device and the runtime use the same Radeon adapter LUID. Record any adapter mismatch or session startup error. [OpenXR adapter requirements](https://registry.khronos.org/OpenXR/specs/1.0/man/html/xrGetD3D11GraphicsRequirementsKHR.html)
2. Load the Dry checkpoint and briefly check each eye, depth on nearby objects, and head tracking. Record stereo and tracking results separately from frame rate. Keep the eye captures if the views are identical or one eye is blank.
3. Repeat on SteamVR with the same build, checkpoint, and comparable resolution. Record the game and compositor adapters, whether the compositor starts, and whether both eyes display gameplay.

## Candidate work

1. Attribute frame time between Metro CPU work, duplicated draw submission, GPU shading, and compositor/encoding.
2. Establish captures on at least one NVIDIA and one AMD system.
3. Classify passes that can safely share work between eyes and those that are inherently eye-dependent.
4. Implement a narrow candidate behind a disabled-by-default development setting.
5. Verify both eyes and regression-sensitive paths before comparing performance.

Expanded visibility should be measured separately. It is intended to reduce VR-visible pop-in; its performance cost and restart semantics should not be conflated with stereo architecture.


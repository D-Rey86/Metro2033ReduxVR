# Metro shader replacements

This directory contains only the six replacement pixel-shader sources used by the current mod package. Captured shaders and FrameAnalysis data are intentionally excluded.

`255a848e4649b9db-vs_replace.txt` and `ae8ee3fafc5a1c9e-vs_replace.txt` (REFLEX SIGHT) are prototype vertex shaders for collimated reflex reticles (see `docs/VR_SIGHTS_2026-12-08.md`). They are not in the release package list yet; they need `CollimatedReticle.h` in the DLL and in-headset verification first. Compile each with `fxc /T vs_5_0 /E main /O3`; `/D SIGHT_DEBUG_SCALE=10 /D SIGHT_DEBUG_WINDOW=20` builds a magnified debug variant that must never ship.

The filenames preserve 3Dmigoto's shader-hash convention. Build/package tooling expects matching compiled files ending in `-ps_replace.bin` inside the runtime `ShaderFixes` directory.

Changes to these shaders require in-headset verification in both eyes. In particular, recheck decals, particles, lighting occlusion, distant geometry, menus, and scripted scenes.


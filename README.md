# Metro 2033 Redux VR

An experimental 6DOF VR mod for the Windows x64 version of **Metro 2033 Redux**. It adds stereoscopic rendering, head tracking, motion-controller aiming and input, VR-aware hands and weapons, and an in-headset configuration menu.

This repository is the clean public source tree. It intentionally does not contain Metro game files, captured frames, shader dumps, crash dumps, private test packages, or the project's large experimental history. You must own Metro 2033 Redux to use or develop the mod.

## Current state

The mod is playable, but it is still an unfinished community project rather than a polished release.

Working areas include:

- OpenVR/SteamVR headset tracking and true stereoscopic rendering
- room-scale head translation and controller-driven weapon aiming
- locomotion, snap/smooth turning, recentering, and configurable world scale
- VR presentation for the main menu, HUD, journal, watch, lighter, charger, weapons, hands, and scopes
- proportional grip/trigger fingers, runtime-based hand alignment and one common gun calibration
- shoulder holster/draw, native outfit IK arms and a sleeve-mounted watch
- left-handed weapon and support roles, with independent movement and turning stick selection
- seated mode with stabilized elbow bending, optional hand/weapon collision with scene-depth occlusion, and native gamepad vibration routed to VR controllers
- two-hand stationary and trolley turret aiming with rigid handle poses
- movable equipment on the body or either arm, with either-controller placement
- head-aimed native grenade/knife throws, wick ignition by trigger or lighter, and physical melee
- world collision for hands/weapons and full-blade knife contact with a minor arm gesture
- tap the weapon-hand trigger while holding the regular melee knife to switch between normal and reverse grips, with fitted finger poses around its wooden handle
- compatibility-oriented render resolution and frame-pacing controls
- automatic Steam install discovery and explicit rejection of the incompatible Epic build

Important limitations:

- The master Quality preset is protected at Medium. Support for Low, High and Very High is deferred, not established to be impossible; accidental selections are converted back to Medium. Native SSAA (0.5×, Off, 2×, 3×, 4×) and Texture Filtering (4×, 16×) remain selectable; higher SSAA still increases GPU cost. See [video settings verification](docs/VIDEO_SETTINGS_COMPATIBILITY_2026-11-08.md) for coverage and remaining limits.
- VR gameplay prompt replacement is an unfinished, disabled-by-default prototype; the installed build does not replace all native prompts.
- Rendering both eyes is expensive. A true single-pass stereo path is not finished.
- NVIDIA GPUs are the most-tested path; AMD compatibility still needs real hardware testing.
- The verified executable is the Steam release of Metro 2033 Redux 1.0.0.3 with SHA-256 `183EF65212E351C55A2832C3F3C8B04616B153697913D33B1E27683163F14E15`. The tested Epic Games Store version is incompatible and is rejected by the installer.
- After the October 22, 2026 Next-Gen update, select **Properties → Game Versions & Betas → `metro_2033_redux_legacy`** in Steam to obtain the supported version. The default public version is now 1.0.0.4 and is unsupported. OpenVR can initialize on that version while the game remains flat in the headset; a successful runtime connection alone does not establish game compatibility.
- OpenVR is the supported runtime. The OpenXR backend is experimental and is not the normal launch path.
- Some hardware combinations have reported distant-scene flicker, menu double vision, or unusually low performance that has not yet been reproduced consistently.
- Known localized issues include gun-range-only aiming behavior and lower-view clipping on some water effects.

See [project status](docs/STATUS.md), [performance work](docs/PERFORMANCE.md), and [initial source provenance](docs/PROVENANCE.md) before starting a fix.

Hold both thumbsticks for one second to open the VR menu. Enable **Left-Handed Mode** under **Controls** and restart Metro to make the left hand aim, fire, and draw from the left shoulder. **Seated Mode** also requires a restart. **Swap Analog Sticks** independently changes which stick moves and which stick turns; **Hand and Weapon Collision** applies live.

New maintainers and coding agents should begin with the [maintainer/AI handoff](docs/AI_HANDOFF.md). The sanitized [full development log](docs/DEVELOPMENT_LOG.md) preserves the chronological investigation history and failed approaches, while the [historical engineering notes](docs/history/README.md) retain deeper subsystem handoffs cited by the log.

The [November 10 consolidated handoff](docs/HANDOFF_LEGACY_MISC_RELEASE_2026-11-10.md)
records the current installed build, full Legacy miscellaneous-fixes work,
diagnostic cleanup, embedded defaults, verification limits and recovery.

The historical [October 24 collision release handoff](docs/HANDOFF_WEAPON_COLLISION_RELEASE_2026-10-24.md)
records accepted collision/knife behavior, diagnostic cleanup, required assets,
verification limits and recovery for that local integration.

The [October 21 integrated handoff](docs/HANDOFF_VR_INTERACTIONS_RELEASE_2026-10-21.md)
records current controls, embedded defaults, local installation/recovery and
the validation limits of the hands, IK, equipment, throwing and melee work.

## Building

The project currently targets Windows x64 and Visual Studio 2022 with the Desktop development with C++ workload and a Windows SDK. Open [StereovisionHacks.sln](ThirdParty/3Dmigoto/StereovisionHacks.sln), select `Release | x64`, and build the `DirectX11` project.

The output is written under `ThirdParty/3Dmigoto/builds/x64/Release/`. Detailed instructions and packaging boundaries are in [BUILDING.md](BUILDING.md).

## Testing

Do not install a development build over the only copy of a working game setup. Use a clean Metro installation or keep separate clean/test game directories. The installer template verifies the known executable hash, rejects diagnostic-enabled runtime configurations, backs up replaced files, records hashes, applies the tested Metro graphics combination to the active `%LOCALAPPDATA%` profile, and supports safe uninstall.

When reporting a problem, include:

- headset, controllers, GPU, VR runtime, connection method, and refresh rate
- SteamVR per-application render resolution and the mod's resolution scale
- Metro executable SHA-256 and storefront
- `d3d11_log.txt` and `vr_compatibility_log.txt` from the affected run
- level/checkpoint and exact reproduction steps
- a short through-the-lens video for stereo, placement, flicker, or motion issues

Logs can contain system and path information. Review them before posting publicly. Crash dumps should be shared privately unless you have checked their contents.

## Contributing

The most valuable contributions are reproducible compatibility investigations, profiling, AMD testing, and a correct low-regression stereo optimization. Please read [CONTRIBUTING.md](CONTRIBUTING.md), [architecture](docs/ARCHITECTURE.md), and [ROADMAP.md](ROADMAP.md).

## License and attribution

The modified 3Dmigoto-derived code is distributed under GPL-3.0. OpenVR and OpenXR retain their own licenses. See [LICENSE](LICENSE) and [THIRD-PARTY-NOTICES.md](THIRD-PARTY-NOTICES.md).

Metro 2033 Redux and the 4A Engine are property of their respective owners. This is an unofficial fan project and is not affiliated with or endorsed by 4A Games, Deep Silver, Valve, or Khronos.

# Metro 2033 Redux VR — Next-Gen experiment

**For contributors. The Next-Gen port is unfinished.** Headset testing showed blur and severe object pop-in. The latest right-hand experiment also failed in gameplay. For the supported Legacy mod, use [main](https://github.com/D-Rey86/Metro2033ReduxVR) and the [published releases](https://github.com/D-Rey86/Metro2033ReduxVR/releases).

This branch preserves the October 2026 port. Later Legacy features and fixes are absent. You need your own Windows copy of Metro 2033 Redux. Game files, personal saves, private profiles, local builds and captured test data are excluded.

## Get the source

Run these commands in a new directory. The clone fetches both experimental branches.

```sh
git clone --branch codex/nextgen-experimental https://github.com/D-Rey86/Metro2033ReduxVR.git
cd Metro2033ReduxVR
git worktree add --detach ../Metro2033ReduxVR-watch origin/codex/nextgen-analog-watch-wip
```

The second checkout is optional. It lets you inspect the original watch implementation alongside the later renderer.

| Checkpoint | What to expect |
| --- | --- |
| [NG55 · d10b74d](https://github.com/D-Rey86/Metro2033ReduxVR/commit/d10b74d0e0810e8b02bb6ad0cf976234f157b4e3) | Last headset-tested checkpoint. Includes the shoulder holster and lighter. Use it to reproduce the rendering problems. |
| [NG56 · d9b1731](https://github.com/D-Rey86/Metro2033ReduxVR/commit/d9b17315acf43b7740288773b940e392ba48353d) | Right-hand work preserved in this branch. Offline tests passed, but the game recorded zero free-right-hand solves. The local test installation was rolled back to NG55. |
| [NG32 · 6b4ac25](https://github.com/D-Rey86/Metro2033ReduxVR/tree/codex/nextgen-analog-watch-wip) | Separate Survival analog watch experiment based on NG31. Later outfits still need verification. |

## Build the experimental target

Follow the [Windows build prerequisites](BUILDING.md#requirements). Use Visual Studio 2022 with the C++ desktop workload and a Windows SDK. From a Developer PowerShell at the repository root, build the x64 Release target with the experimental switch.

```powershell
MSBuild.exe ThirdParty/3Dmigoto/StereovisionHacks.sln /t:DirectX11 /p:Configuration=Release /p:Platform=x64 /p:MetroNextGenExperimental=true
```

The default build targets Legacy. Keep build outputs separate when switching targets. The original investigation used Next-Gen 1.0.0.4. Check the [experiment notes](docs/NEXTGEN_EXPERIMENT_2026-10-24.md) for the executable identity and version-specific assumptions in the archived code.

Use separate game and save directories for testing. The [isolated launcher notes](Tools/ISOLATED_LAUNCHER.md) describe the original setup. Paths to local archives, private fixtures and `Builds/` in the historical notes refer to the maintainer’s machine. The older packaging instructions describe Legacy.

## Where to start

1. **Visibility and image quality.** Reproduce the problem on NG55 in both eyes. [NativeVisibilityCoverage.inl](ThirdParty/3Dmigoto/DirectX11/NativeVisibilityCoverage.inl) covers part of the world frustum. Some object, cluster and CPU occlusion code in [VRPose.cpp](ThirdParty/3Dmigoto/DirectX11/VRPose.cpp) still references Legacy addresses. Verify the Next-Gen paths before changing guards. The cause of the blur remains open.
2. **Empty right hand.** Start with the [NG56 packet findings](docs/HANDOFF_NEXTGEN_PAUSED_2026-10-26.md). Compare Normal and Ranger cross-section matching in [NextGenViewmodelPacket.h](ThirdParty/3Dmigoto/DirectX11/NextGenViewmodelPacket.h). Check the empty-hand pose in gameplay after running the [packet tests](Tools/test_nextgen_viewmodel_packet.cpp) and [pose tests](Tools/test_nextgen_free_right_pose.cpp).
3. **Survival analog watch.** See the [source changes](https://github.com/D-Rey86/Metro2033ReduxVR/commit/6b4ac254c37453de442a71aa539584d1966d52c3), [downloadable patch](https://github.com/D-Rey86/Metro2033ReduxVR/commit/6b4ac254c37453de442a71aa539584d1966d52c3.patch), [watch identification code](https://github.com/D-Rey86/Metro2033ReduxVR/blob/6b4ac254c37453de442a71aa539584d1966d52c3/ThirdParty/3Dmigoto/DirectX11/NextGenAnalogWatch.h) and [tests](https://github.com/D-Rey86/Metro2033ReduxVR/blob/6b4ac254c37453de442a71aa539584d1966d52c3/Tools/test_nextgen_analog_watch.cpp). The patch targets `9e15a38`. A direct merge conflicts in `NextGenArmRender.inl`, `Tools/run_cpp_tests.ps1` and the experiment notes. Port the changes deliberately and check the casing, live hand rotations and both eyes across Survival outfits.

Read the [parking handoff](docs/HANDOFF_LEGACY_ACTIVE_NEXTGEN_PARKED_2026-10-26.md) for the final headset findings. It supersedes earlier simulator acceptance language. Historical references to local-only branches describe their status in October.

Please target contributions at `codex/nextgen-experimental`. Include the checkpoint, game version, headset, runtime, scene and reproduction steps. Distinguish physical headset results from simulator checks. Keep saves, crash dumps and unredacted logs private.

## License and attribution

The modified 3Dmigoto-derived code is distributed under GPL-3.0. OpenVR and OpenXR retain their own licenses. See [LICENSE](LICENSE) and [THIRD-PARTY-NOTICES.md](THIRD-PARTY-NOTICES.md).

Metro 2033 Redux and the 4A Engine are property of their respective owners. This is an unofficial fan project and is not affiliated with or endorsed by 4A Games, Deep Silver, Valve, or Khronos.

# Metro 2033 Redux VR launcher

Choose your VR settings in the Windows launcher and click **Play**. The launcher
saves the runtime and OFXR choice in `metro2033vr-runtime.ini` beside
`metro.exe`. It reads and updates the same `vr_menu_settings.txt` used by the
in-game VR menu for render mode, resolution, dominant hand, stick layout,
seated mode, manual reload, expanded visibility, and gamepad head aim. Selecting a resolution
preset replaces the current scale. A custom scale carries over until you
select a preset.

**Gamepad head aim** uses Metro's native Xbox-compatible controller layout
and lets headset orientation aim the weapon. The launcher keeps your saved
motion-controller settings available when you switch back.

The launcher asks Steam to run app 286690 for a Steam installation and runs
the local executable for GOG. The dispatcher in `openvr_api.dll` loads the
selected library the first time the VR mod calls OpenVR. OpenComposite uses the
standard Windows OpenXR loader and its active runtime.

**Play** checks the local x64 executable for the native Legacy graphics
command layout and looks for content.vfx. The launcher, VR DLL and Firing
Range helper share this check. Steam manifest availability and branch metadata
do not decide compatibility. In an extracted Payload folder, Setup help
explains how to install or open the installed launcher. If the launcher still has focus when
Metro's game window appears, it hands focus to the game window once.

## Diagnostics

Open **Diagnostics** to select an optional capture for the next Metro launch.
The launcher resets to **Off** each time it opens. The lightweight
`vr_compatibility_log.txt` automatically includes available hardware and
Windows settings. Frame timers and resource sampling require a capture.

- **Headset and GPU compatibility** writes a startup report. OpenXR also
  reports its runtime name and version, controller profiles, and D3D11
  swapchain negotiation.
- **Frame pacing** uses **Options → VR Menu → Controls → Capture Now**.
  At the main menu, recording starts immediately. In the pause menu, resume
  play to start. Stay near the issue for ten seconds. Wait for **Saved** and
  use **Send Logs** to include `frame-pacing.csv` and `frame-summary.txt`.
  The summary separates scenes and includes CPU, memory and GPU samples. OpenXR reports its predicted frame period and render signal
  when available. SteamVR can also report compositor timing and dropped frames.
- **Input and tracking** uses **Controls → Start Capture** in the pause menu.
  Resume play, reproduce the controls issue, then return to the same row and
  select **Stop Capture**. The capture can also end automatically after up to
  25 seconds of recording. Wait for **Saved** and look for `input-tracking.csv`.
  If the menu shows **No gameplay captured**, this attempt produced no file.

Use **Open Diagnostics Folder** to review the latest reports. **Report Issues**
in the top-right corner of the launcher opens the issue form so you can describe
the problem and share relevant files.
Reports stay on your computer until you choose to share them.

## Send Logs

Players can describe the problem in up to 2,000 characters. This field is
optional. The launcher puts the description under **Issue description** near
the top of `report-info.txt` in the same ZIP for both local and sent reports.
It applies the log privacy filters first. Leave out personal information.

After a crash, reopen the launcher and use **Send Logs**. No diagnostic mode
needs to be on beforehand. When available, `report-info.txt` includes the
latest crash time in UTC, exception code and faulting module plus offset from
this installation's `MetroVR-last.dmp`. Check the time against your crash.
The launcher also checks the Windows Application log for up to three matching
Application Error events in the last 14 days. An empty history does not rule
out a crash. Freezes, forced exits and errors handled elsewhere may leave
neither record.

**Include minidump** starts unchecked for each report. It is available only
for a recent, recognized Metro VR dump (at most 14 days old and 4 MiB).
It adds `crash/MetroVR.dmp` to a ZIP ending in `-private.zip`. Memory can
contain private information, including file paths. Text redaction does not
apply to the dump. Share that ZIP privately. You can delete the original dump
from the game folder and any local ZIP copies in `vr_reports` separately.

Only when you opt in and press **Send** does the launcher check whether the
server supports dumps. If the server cannot confirm support, the launcher
sends just the text report and tells you where it kept the private ZIP.
For maintainers, the updated `LogUpload.gs` returns `metroMinidumpV1` on GET.
It accepts a single bounded Metro VR dump only with `includeDump` set to true.
The older text-only client remains supported.

**Send Logs…** in the top-right corner asks for your name, then collects the VR mod's logs into one ZIP in the game's
`vr_reports` folder and shows it in Explorer. The ZIP holds
`vr_compatibility_log.txt`, `vr_compatibility_previous.txt`, the VR settings
files, `Metro2033ReduxVR.install.json`, recent `vr_diagnostics` and `vr_perf`
reports, Metro's `user.cfg`, the size, date and SHA-256 of each mod file, and a
list of the game folder. The Windows user name, profile folder, PC name and
Metro account folder name are replaced in every text file first.

When an upload address is set, **Send** posts the ZIP to the Google Apps
Script in `LogUpload.gs`, which saves it in the mod author's Google Drive and
replies with a reference code. Players need no account. A copy always stays
in `vr_reports`, and the launcher shows it in Explorer if the upload fails.
Set the deployed `/exec` URL in `defaultLogUploadUrl` in `LogUpload.h`, or
add `LogUploadUrl=` under `[Metro2033ReduxVR]` in `metro2033vr-runtime.ini`.
With no address the button only saves the ZIP.

## Market firing range

Build both `MetroVRPracticeProfile` and `MetroVRPractice` with
`METRO_VR_BUILD_PRACTICE_PROFILE=ON`.
Use `prepare_practice_assets.py` with
Python, lz4, Pillow and texture2ddecoder to generate `content_vr_market_arsenal.vfx`,
`content_vr_market_arsenal.vfs0`, and `metrovr-firing-range.dds` in a separate
folder from your Legacy installation. Stage the archive and loading artwork with
`MetroVRPracticeProfile.dll` and `MetroVRPractice.exe` beside `metro.exe`. The generator verifies the
local stock archive and reads it without editing it.

For builds with the native **Options → VR Menu** entry, run the
`prepare_native_options.py` asset generator against the same Legacy
installation. For a release, supply `--practice-index` with the index generated
for the firing range. Stage `content_vr_options.vfs0`, `optsvr.vfx` and the
combined practice index beside the executable. Regenerate this index after
every menu archive change. After verifying the new set, update the SHA-256,
byte count and file name in `Packaging/practice-assets.sha256` and rebuild
`MetroVRPractice`. Stale compressed offsets can hang Metro at startup.
Preserve the installed
`content.vfx` timestamp on `optsvr.vfx` so Metro can detect a later game update.

To enable the in-process chapter, run `prepare_practice_chapter.py` with the
native Options output folder, the final practice archive folder, and a new
output folder. Stage `range.vfx` and `content_vr_range.vfs0` beside the
executable with the matching practice profile DLL. Give `range.vfx` the
installed `content.vfx` timestamp as well.

With motion controls active, select **Chapters → Firing Range** from the
title screen. Firing Range is unavailable in Gamepad Head Aim. The range uses
a separate map and blocks campaign save requests until you return to the title
screen. VR settings adjusted in the range last for that session.

For a separate launch, choose **Options → VR Menu → Reload → Firing Range**
at the title screen. **Restart** uses the Market archive and a temporary
profile. The helper checks its files and creates the profile before Metro
quits. The **Exit** action in practice restarts Metro at the regular title.

Tap Grip at **Loadout** on the bench with an empty hand. Use the left stick
and A to choose weapons, attachments, and ammo actions. A second attachment
for the same slot replaces the first. Sights fit their required optic rails
automatically. Press A on a fitted upgrade to remove it. Remove the sight
first if you want to take off its rail. **Refill Reserve** and **Empty Weapon**
prepare a reload test. In **Options → VR Menu → Reload**, select the
**Firing Range** row marked **Exit** to return to the title.

## Build and package

1. Build this directory with CMake and Visual Studio for Windows x64 Release.
2. Apply `OpenComposite.patch` to the OpenComposite v0.1.0-experimental source
   at `8724ed7682708b836a7e6ceb71de438af48eeb4e`, including its pinned third-party
   sources. Build the `OCOVR` target for Windows x64 Release with
   `CMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded`.
3. Stage `Metro 2033 Redux VR.exe` and the dispatcher's `openvr_api.dll` in the
   mod runtime directory. Stage the supplied Valve OpenVR library as
   `metrovr_steamvr.dll` and the resulting `vrclient_x64.dll` as
   `metrovr_openxr.dll`. Include the exact patched bridge source and licenses
   in `OpenComposite-source.zip`.
4. Build the existing package with `Packaging/Build-Package.ps1` and
   `-IncludeVRLauncher`. Follow the install or manual install steps in the
   package README.

## Private checkpoint launcher

Configure CMake with `-DMETRO_VR_BUILD_DEV_LAUNCHER=ON` and build
`MetroVRDevLauncher` for `Metro 2033 Redux VR Dev.exe`. The dev launcher can
live outside the game directory. Keep a `metrovr-dev.ini` beside it with a
`[DevSavePicker]` section and the following absolute paths.

| Setting | Path |
| --- | --- |
| `GameDirectory` | Verified Steam or GOG Legacy installation |
| `BackupDirectory` | Optional library of named backup folders containing `2033_auto_save` |
| `ProjectBackupDirectory` | Optional second backup library in the project workspace |
| `TestProfiles` | Separate directory on `D:` for test runs |
| `Worker` | `DevSaves/launch.py` with its companion scripts in the same directory |
| `Python` | Windows x64 Python 3.12 `pythonw.exe` |
| `FridaDirectory` | Directory containing the x64 Python Frida module. Verified with 17.24.3 |

**Current Continue** is selected each time the dev launcher opens and uses
the store's normal launch path. For a named checkpoint, select it, click
**Play**, and choose **Continue** in Metro. Steam needs to be open for a named
Steam run. The dev launcher reads `2033_vr_*` checkpoints in the Metro Documents
folder and backup folders from the configured library. Each named run writes
to a fresh test profile. Steam Remote Storage for that process uses the same
private profile. The normal launcher is the executable to stage for releases.

Select a named checkpoint and click **Rename…** to change its display name.
Click **Delete…** to remove it from the list after confirming. Both actions
leave the original checkpoint and its backup folder intact. Current
Continue is protected. Launchers with the same `TestProfiles` directory
share the edits. To reset the list, close the launcher and move
`named-saves.txt` out of that directory.

## Optional Metro OFXR package

Apply `MetroOFXR/FP16-V439.patch` and `MetroOFXR/Snap-V439.patch` to ElliottTate's
`0.2.13.34-dlssg-V439` release source before building the layer.
Stage `MetroOFXR/ofxr.json` and `MetroOFXR/ofxr_bridge.ini` from this
directory together with the patched `XR_APILAYER_XRFrameBridge_diagnostic.dll`
in the runtime directory's `MetroOFXR` folder. Include the exact layer source,
FidelityFX source, licenses, and build instructions in `OFXR-Bridge-source.zip`
at the runtime directory root. Use `-IncludeVRLauncher -IncludeMetroOFXR` when
building the ZIP. The build instructions are in `BUILD-METRO.md` inside the
OFXR source archive.

The launcher enables the optional checkbox when the bundled files are present
and OpenXR with True Stereo is selected. It saves the choice as
`EnableMetroOFXR`. The dispatcher
selects the private manifest inside the Metro process when the saved runtime is
OpenXR and the checkbox is enabled. The package includes the layer and uses its
own configuration beside the game. The normal Steam launch path reads the same
runtime and checkbox settings.

**OFXR settings…** opens the bundled layer’s settings before starting Metro.
Choose the optical flow backend, frame generation rate, deep pipeline,
extrapolation, generated-frame head pose, and FPS counter placement. The NVIDIA
backend also exposes its flow preset, resolution, and bidirectional setting.
Changes are saved in `MetroOFXR/ofxr_bridge.ini` for the next launch.

## Retail launcher maintenance

The main window starts a background GitHub check on open. ModMaintenance.h
extracts the embedded Windows PowerShell helper to a unique temporary folder.
Only installer receipts matching the installation path, launcher and mod
qualify. Manual or local builds stay protected. The private developer launcher
keeps its checkpoint controls. Play stays available during the version check.

The worker selects numeric public beta or final tags and requires a matching
release asset with a published SHA-256. Update and Reinstall stage and verify
the complete ZIP, including both uninstall files, before handoff. Uninstall uses
embedded copies of the existing removal and discovery scripts. The worker
waits for launcher approval and exit, rechecks the target and snapshots the
old and new file set, receipt and profile under Metro2033ReduxVR_Backups.
A caught replacement failure restores that snapshot. A power loss or a locked
file can still require manual recovery. Keep the backup path in any report.

Before shipping, run Tools/test_launcher_maintenance.ps1 with -ZipPath set to
the **final trusted local ZIP**, -Tag set to its GitHub tag and -MetroExe set
to a stock Legacy metro.exe with content.vfx beside it. The test uses a private
copy and a temporary profile. Also run the installer and store discovery tests.
Check the ZIP with ordinary Windows extraction and confirm the Update available
notice and all three buttons on disposable Steam and GOG installations. A local
ZIP hash tests packaging only. Check the published digest separately after release.

## OpenXR OBS Mirror compatibility

If your version of OBS Mirror rejects FP16 eye textures, open
`metro2033vr-runtime.ini` beside `metro.exe` in Notepad. Under
`[Metro2033ReduxVR]`, add `OpenXROBSMirrorCompatibility=1` and save the file.
The next OpenXR launch submits 8-bit sRGB eye textures through the existing
submission pass. Set the value to `0` to restore the default format selection.

# Steam Legacy rendering: correct the Medium quality mapping

Dustin reported broken VR when launching through Steam while the isolated
Legacy shortcut worked. His recording is
`C:/Users/Dustin/Videos/2026-10-29 16-31-51.mp4`.

The cause is the ordinary Steam profile's master quality preset. Its
`r_quality_level 3` selects **Very High**, while the working isolated profile
uses `r_quality_level 1`, **Medium**. The tester installer incorrectly wrote 3
and described it as Medium. The September development-log descriptions of
that numeric mapping are incorrect and superseded by this measurement.

## Evidence and controlled reproduction

- Both installations have the verified Legacy executable SHA256
  `183ef65212e351c55a2832c3f3c8b04616b153697913d33b1e27683163f14e15`.
  Steam remains on its Legacy beta, build 3790582.
- Steam's mod is the unchanged C25 DLL
  `929aa58a9b3246f7b58fcb65f83306de294d260032114c0ef6f090f5ed15c281`.
  The shortcut remains pinned to MR34. No DLL was exchanged for this repair.
- All 31 content archives match by SHA256. ShaderFixes and shared equipment
  assets match. Different mod builds were not used as the quality comparison.
- The supported executable's native `r_quality_level` registration is at
  RVA `0xcf4188`, its value is at `0xd037a8`, and its token table at
  `0xcea5a0` explicitly maps Low=0, Medium=1, High=2, Very High=3.
- With permission, the existing SteamVR session was closed and a private
  simulator runtime started. Steam's actual game directory and existing C25
  DLL were launched against copies of the ordinary profile and saves.
  The two initial cloned profiles differ only in `r_quality_level`.
- Native reads confirm 1 and 3 in the respective runs. The same Lost Tunnels
  save and controller poses reproduce the incorrectly zoomed scene and absent
  tracked hands/gun with 3. With 1, both eyes show the expected wider scene,
  tracked hands and gun. The observed Very High failure matches the recording.
  This is simulator visual evidence; no physical-headset acceptance is claimed.

The mod's established exact shader routes require Medium. Selecting another
master preset changes the native shader package/pass signatures. This repair
restores the supported preset; it does not claim support for Very High.

## Applied repair and checks

The actual ordinary profile is
`C:/Users/Dustin/AppData/Local/4A Games/Metro 2033/110000101dd96fb/user.cfg`.
Only `r_quality_level 3` was changed to `r_quality_level 1`, after confirming
the original file still exactly matched the pre-diagnosis backup. Resolution,
fullscreen, audio, calibration, VR settings and saves were preserved.

The tester installer now writes 1 for Medium. Its existing-config integration
test starts from the formerly shipped value 3, checks repair to 1, and checks
restoration to 3 on uninstall. Existing/missing-config, user-change preservation,
Steam profile discovery, and Epic rejection integration checks pass. No C++
runtime source or binary changed, so no new runtime build was needed.

A full package-build attempt encountered the pre-existing equipment-list guard
rejecting `weapon_collision_shapes.bin`. Installer tests used a local verified
single-DLL payload fixture; no complete new package or publication is claimed.
The packaging guard was not changed as part of this rendering repair.

All diagnostic helpers ended with neutral inputs. The owned games and private
SteamVR session are closed. The normal OpenVR registry and SteamVR settings
match their original hashes. All 28 original Documents-profile files match
their initial clone. The isolated MR34 installation/profile remains unchanged;
the unresolved rapid magazine flicker remains a separate issue.

Ignored evidence, reversible profile backup, native table measurement, both-eye
captures, logs and installation receipts are in
`Builds/steam-vr-investigation-20261029`. Start with `before.json`,
`quality-enum.json`, `installed-profile-fix.json`, `content-comparison.json`,
`installer-tests-final.log`, `normal-runtime-preservation.json` and
`original-saves-preservation.json`.

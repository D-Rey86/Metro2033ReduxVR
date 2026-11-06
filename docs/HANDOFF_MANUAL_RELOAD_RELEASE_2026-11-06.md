# Legacy manual reload release handoff — November 6, 2026

The Legacy manual reload branch is ready for ordinary Steam launching. Local
`main` is the continuation point. The isolated Legacy shortcut runs the same
mod DLL with its own profile. Next-Gen remains parked. The older MR checkpoint
documents describe historical builds and must not be used as installation or
process-control instructions.

## Player behavior

- **Manual Reloading** defaults on under **Reload** in the VR menu. Turning it
  off restores Metro's native button and automatic reloading after restarting
  the game. **Reload Help** uses R3 to highlight the next real interaction and
  waits for that step to finish.
- Grip a detachable magazine and pull it free in any direction. R3 can eject a
  detachable magazine when its mechanism permits. A dropped magazine is a
  harmless, short-lived prop; unused rounds go back to reserve. Grab a fresh
  magazine from the calibrated pouch and bring it close to the slot to seat it.
  The pouch draws from reserve independently of the rounds left in the gun.
- On Bastard, Kalash, Kalash 2012 and VSV, hold the left trigger at the pouch
  before gripping to take military-grade ammo. Brass cartridges and a haptic
  tick distinguish the selection. An empty regular reserve never spends the
  military reserve. The native transfer returns the old chambered round to
  its original pool when switching ammo. Kalash 2012 loads on seating; Bastard,
  Kalash and VSV require their charging stroke when the chamber needs cycling.
- Duplet and Revolver open and close with R3 or their physical mechanisms.
  The Duplet accepts its closing flick; the Revolver accepts a rightward arm
  flick followed by braking as well as a wrist twist. The pouch supplies loose
  rounds for these guns and Shambler/Bigun. Native mechanisms govern empty
  shotgun pump and hammer steps. The Abzats retains its latch and feed cover;
  Tikhar its rotating tube access; Helsing its bolt carrier; Hellbreath its
  native squeeze charger; and the Flamethrower its physical fuel canister and
  pump. Supported attachment paths include AKSU, extended Kalash, the long
  and quad Duplet, and qualified moving and fixed weapon sockets.
- A support grip follows the native left palm contact and moves with the gun.
  Reloads, pneumatic pumps and equipment grabs take priority. The right menu
  hold recenters the controller/shoulder fit; a short tap keeps its existing
  action. Player calibration remains available through the normal VR menu.

## Fixes carried into the release

Native transactions suppress auto reload on empty or draw, preserve ammunition
and chamber accounting, and keep reload state bound to each inventory weapon
through holster, redraw and weapon switches. The stable render owner and both
eye draws share the same receiver pose. Scoped view and lighting changes no
longer choose a separate position for the replayed magazine. Grab and insertion
fit were tuned from native geometry and headset feedback, including the Bastard
feed strip and the prologue VSV. Exact attachment census and measured weapon
contracts are in the dated handoffs and local audit receipts.

The branch also repairs several outfit and scripted hand paths, including
Tower, Hunter, Chase and the Black Station surrender. The elbow follows a
bounded native bend hint while the wrist stays tracked. Shoulder calibration
survives a stereo view rebuild. The lighter follows its calibrated grip through
the native lid animation. The watch follows the solved forearm, and its digital
display uses the watch face's depth state. The late Ranger watch sits on the
cuff; the digital backplate is centered and seated farther into the cloth with
the front rim clear. The menu-return repair avoids a deadlock by deferring a
decorative mesh load when the native archive/cache locks are busy.

## Build, package and recovery

- Build **x64 Release** with the normal Visual Studio C++ and Windows SDK tools.
  Manual reload is included by default. `MetroManualReload=false` builds the
  compile-out fallback. `MetroReloadAssetRoot` points directly at the verified
  asset directory and defaults to `Builds/manual-reload-assets`. This checkout
  has a preserved copy there. A fresh checkout needs the matching locally
  generated inputs; the build reports missing or mismatched files.
- [The asset manifest](../Packaging/manual-reload-assets.sha256) identifies the
  47 inputs. The build embeds their exact bytes in read-only resources. It loads
  the reload meshes, textures, indices, pose tables and hand rigs directly from
  the DLL. The game supplies its own qualified PhysX DLL for the private cosmetic
  scene; the mod creates the checked local copy on first use. Shared equipment
  assets and standard runtime dependencies still follow the existing package
  manifest. Game-derived loose inputs and private captures are not tracked.
- The release removes manual reload trial entry points, temporary counters,
  failure receipts and asset trace logging. Legacy development harnesses and
  IK diagnostics remain off in Release. No temporary calibration file is needed.
  The measured production defaults remain in source and user settings remain
  external. No probe, simulator, dump, private profile or log is packaged.
- Installed DLL SHA-256:
  `37ebd56661457ef3e5961b65455b4f1b2f2c3e31c512d69f0874caa4f63133be`.
  PDB: `e4f37ccb815be7be25d86bc13ffc731a7a11827fd8e1d6a94e6b045976dbb717`.
  The isolated launcher pin matches. Both installations use the Legacy
  executable SHA-256
  `183ef65212e351c55a2832c3f3c8b04616b153697913d33b1e27683163f14e15`.
- Local release evidence and exact rollback manifest are under
  `Builds/manual-reload-merge-20261106`. To roll back, with Metro closed,
  verify the currently installed hashes against `installed.json` and restore
  the two previous DLL/PDB pairs and the isolated pin from `rollback.json`.
  Do not restore personal saves or SteamVR settings. The prior loose reload
  assets are preserved for rollback. The package smoke output is local only.

## Verification and limits

Both Release builds and all 88 C++ suites passed. The binary audit checked the
release diagnostic boundary and all 47 embedded SHA-256 values. WARP loaded
the pouch, standard magazine and extended magazine from resources with no
loose reload data, and preserved the existing graphics bindings. The package
install/uninstall simulations passed. All 82 protected install, settings and
save entries matched after deployment.

Dustin accepted the revolver and reported the watch looked better, and
authorized the merge. The final resource-packaged build has no new headset
run. The extra digital cuff seat was checked against saved posed geometry;
do not attribute the earlier headset feedback to that exact build. Earlier
simulator and headset results cover specific chapters, outfits, guns and
mechanisms, not every combination. Revolver cylinder visual count remains a
reported follow-up. Keep the intermittent image/focus investigation separate
from the accepted reload work. Do not broaden scope to Next-Gen or OpenXR.

See [the development plan](MANUAL_RELOADING_PLAN_2026-10-26.md),
[the native investigation](NATIVE_RELOAD_INVESTIGATION_2026-10-26.md),
[the menu-return fix](MENU_RETURN_FIX_MR66_2026-11-04.md), and
[the latest watch/revolver evidence](WATCH_REVOLVER_MR106_2026-11-06.md).

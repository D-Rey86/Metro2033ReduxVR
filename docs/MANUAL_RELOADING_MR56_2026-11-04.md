# MR56: native flamethrower fuel-hose reload

Installed05:34 November4 in Steam primary and isolated Legacy. Manual reload
remains enabled and the isolated launcher pin matches. This adds a thirteenth
reload implementation. The flamethrower's physical pressure pump is still
separate unfinished work; its native pumping controls remain available.

DLL SHA256: `3ad7b892597248fc9c158d5702a1bef60782c5b3983062ce8aff860f35693c97`.
PDB SHA256: `00de3225252e3caec3380730882abdcafc9d90a177fa2015fd97cea6c66b83a8`.
The deployed outputs are **N7/mr56-final-enabled**, not first/sealed preliminary
outputs. Feature-disabled Release also passes. No test harness or production
diagnostic capture is included. N7 means ignored
`Builds/reload-expansion-20261103`; R means
`Builds/manual-reload-prototype-20261027`.

The exact Legacy flamethrower is classA6F4B0,37 bones, root29, fuel capacity200,
no chamber. Its native reload removes/replaces a hose at connector31. Topology
of the actual40740-index body proves three complete, disconnected hose pieces:
524 triangles/1572 indices. They include root29 weights as well as31. A simple
dominant-bone mask cuts the hose and is rejected. The complete component mask
preserves every other receiver triangle and every original packed vertex.
The ordinary gun's skin palette stays unchanged during removal; its existing
borrowed index binding hides the complete hose. Native fuel/glass materials,
liquid motion and pressure gauge remain live.

Grabbing the connector uses the existing unrestricted carry and snap handling.
A replacement hose appears at the calibrated pouch when reserve fuel exists.
The sleeve keeps its mouth at the calibrated waist and extends downward to fit
the complete native hose, retaining the existing floor/mouth clearances. Drops
use the existing harmless isolated SDK session and five-second lifetime. Their
measured32.60cm gather radius also covers the existing forward prediction.
No additional camera, render surface, runtime GPU readback or physics query.

Fuel transfers use the measured native magazine/stock setters and the native
follower1EA620. That follower updates the native liquid parameter C34; writing
only the loaded count leaves it stale. A native-only130/0 ->0/130 ->60/70 ->130/0
control preserved total fuel, stock identity, state0 and pressure4.99839592.
C34 returned14 ->40 ->28 ->14. These values are observations, not a formula
implemented by the mod. The ammo core admits200 only with the explicit fuel
flag, ordinary type0, no chamber and no empty-cycle step. Other ammo retains
the existing128 ceiling. Flame's firing wrapper2E3A70 needs its own qualified
hook because2DF860 handles firing before reaching the common pneumatic hook.
Native2B88C0 can request an empty reload without an animation-state guard, so
the exact owned Flame class suppresses automatic empty requests across states.

The hand uses native reload finger-local endpoints in the existing HFP2 runtime.
Named global binds are identical between the normal and late layouts; actual
C++ output rows match exactly after permutation. The final **v12** grasp fits
the exact surface union of basic, soldier, heavy, ranger, sniper and stealth
outfits:5809 distinct weighted vertices/11517 triangles. All six actual C++
surface checks have zero intersections; maximum interpolation-study difference
is4.20micrometres. Preview `flame-outfit-grasp-preview-v12.png` was inspected.
Earlier v1..v11 fitting experiments are evidence only. They are not installed.
The profile files come from coherent native state75 hand/body draws1ms apart;
the grip and opening values come from the final six-outfit fit. There is no
outfit-specific guessed offset. A native inverse-bind matrix must not be used
as the canonical HealingVisual grip chart: retarget via the actual palm skins
and equal named binds instead.

Verification: all80 C++ suites, enabled/disabled Release, shared WARP replay,
four exact native GPU/archive VB/IB joins, native fuel controls, both hand-layout
outputs and six outfit surface checks pass. This does **not** establish live VR
integration, hand appearance/reach/feel or performance. Dustin will verify new
VR behavior later; no new simulator acceptance loop was performed.

MR55 rollback: `N7/before-mr56-install/manifest.json` preserves DLL/PDB, settings,
launcher and prior37 assets per game, plus absence records for five new files.
There are now42 manual assets per game. All131 original/historical-seed hashes,
32 additional Cave-seed hashes and76 prior asset/settings hashes match.
Receipt: `N7/mr56-installed.json`; immutable code seal:`mr56-source-seal.json`.
Do not rerun install/checkpoint scripts from older builds over current WIP.

The owned native game26152 and supervisor35024 closed through Quit Game. A pad
RPC issued during shutdown timed out after the process exited; it is not an
active fixture or a reason to relaunch. Original fuel130/0, native liquid14 and
pressure4.99839592 were restored before closing. No SteamVR/KAT operation or
normal-runtime settings change. No user-only blocker; continue remaining work.

Remaining: flamethrower pressure pump, Hellbreath crank, native AKSU acquisition
and implementation, then capacity/attachment coverage. AKSU static similarity
does not qualify its native class or permit reuse of different cartridge bytes.

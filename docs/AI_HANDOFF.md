# PAUSED at Dustin's explicit request — October 10

Dustin requested temporary C-drive breathing room, then "Once you're done freeing
up space, pause for a bit". CLEANUP COMPLETE. Do not resume feature work, launch
Metro, or take UI control until Dustin asks to resume.

C: now ~21.42GB decimal /19.95GiB free. Lossless NTFS compression ONLY generated
ignored Builds BMP/BIN/PDB: earlier443physicalBMPs10.13GB->5.37GB, broader2882files
40.85GB->24.10GB. No files deleted/moved. Paths/content/source/saves/candidates/
baselines retained. Report cleanup-complete-paused-20261010-403.json. All36 current
protectedfiles AND matching baselinebackupsverified unchanged aftercompression.
OwnedMetro31024 closed; installedDLL/PDB acceptedC33 restored. PrivateSteamVR
13208/13708/37048/3508 left unchanged; normalpaths/settings untouched.

Featurecheckpoint: candidate17 c34-native-cancel-guard-17 fullbuild/192checks393
pass; independentguard399 all13bytesmatchlive122. Nativecancel runtimeproof NOT
executed. Sourcebaseline0efe77c retained; current native/tests/docsdirty, uncommitted.
Sourcefix/rootcause details in developmentdoc. Exact17 maps/request144/Hand232.
DLL8E243AE26D56EDA8658C375611482678130758D802A22B1CA9E9396425F7C1A8
PDB647FF78619F7F893102EB0CAA55215D4A5018CCEF749346DAD28F5549EC9E6D4.
Afteruserresumes, freshbaseline/launch_native_cancel17.ps1; use prepared394 probes:
cancel req1 expected1/0/1; samegame knife req2/worldX2 thenregular req3/worldY2
expected1/1/0. Freshoutput>=404. Holdright .25 .10 -.10 60 immediately before2sec
trace. Nativebase1C5B90 capture addedcancelprobe. Restore afterseries/failure.
Frontend pickup/heldrender/controllerthrow NOT implemented; scene lifetime still
unqualified. Candidate15 failed omittedREX guard;16 failed diskfull;17 corrected.
Do not rerun tests/builds or continue duringpause. No subagents.
---
# Current physical throwable development — October 10

Continue the authorized grenade/knife work. Dustin gave permission to use the
computer, launch Metro and use private SteamVR until an actual user dependency.
Do not stop at a checkpoint or request permission already given. No subagents.

## Installed state and latest source

No Metro process is active. Installed DLL/PDB are the accepted C33 equipment
baseline, not the throwing prototype. All 36 protected runtime/settings/save
files match the last experiment baseline (`after-fire-exception-20261010-328.json`).
Private SteamVR processes 13208/13708/37048/3508 remain; normal runtime paths and
settings were not modified. Branch `codex/ik-hands-collision`; previous verified
source `9e06658` fixes the actual knife endpoint. New angular adapter checkpoint
is ready to commit, with 141 boundary checks, full build and live evidence below.

C33 installed DLL: 72AE63BEF5A3072B48FB2AB5EB809B05E5A23325797C08F604A1C5112A67AF87
PDB: 4B9AD8093E9336B0CE856829CABB317912BBC8DDEA226DFBD391E2AE2175D706

Candidate14: `H:/MetroVR-private-work/body-throwables-20261009/candidates/c34-world-angular-isolation-14`
DLL: 93E3F4CC6E2ABBBD0601ABD8E1A2E1DB550EB4F53D3A5C6BBF3B1A3F9C6925AB
PDB: 30D152FC1F6C129879306381B7A915E4636E83DC752D719D98DC53FABF0A060A
Exact maps: `c34-native-symbols-14.txt/.json`, `c34-hand-reference-symbols-14.txt`.
Request ABI is now **144 bytes** (world angular velocity at128); HandFrame stays232.
Never reuse the older request128/PDB scripts against this candidate.

## Verified native boundary

All evidence is under ignored `Builds/physical-throwables-20261009`.
Actual native item types: knife0, regular3, sticky9, incendiary13. Type14 is a
claymore mine; older alleged knife tests are invalidated in the development doc.
Real knife fullVT A94F20/componentA50/getter1EA318/count interface6EC. Its animation
callback dereferences an absent holstered HUD. Verified lower path2626E0 consumes
and queues native deferred launch;2910D0 is player notification, not proven
recovery. Native player event1FE770/identifierD076A4 is retained. Source12/139
and geometry150/151 proved real knife release and exact body/native VB matching.

Angular facade753040 rotates input through body orientation, which differs from
model orientation. World setter74BBB0 is called under the original facade lock.
Source now scopes original facade caller263FDF to owned physics, and original
child caller7531E3 receives immutable world radians/second. Original iteration,
orientation lookup, locking and native damping remain. No extra physics query,
body transform query, allocation or production logging. Nested unrelated facade
calls suspend the override and restore the outer scope even after exceptions.
Missing velocity/angular application yields a truthful rejected terminal receipt.

Candidate14 live regressions306/307/308 passed native receipt consumed1/launched1/
rejected0 and angularApplied1 with actual stock: knife worldX2, regular worldY2,
incendiary zero. Axis errors3.50e-6/2.97e-6; zero rotation2.62e-7. Knife damping
.9866664 differs from grenade .9916664 and remains native. Original sweep1,
player exclusion and native environment queries remain intact. No Frida angular
parameter writes were used in these source tests. Sticky stock0 remains untested.

**Observer trap:** Frida interception on handlers that use `_ReturnAddress`
rewrites that address into instrumentation memory. Failed272/285 were this observer
effect. Clean288 uses inner `PhysicalNativeAngularCall`, explicit selection args,
and original body setter trampoline; it passes. Never relax the caller guard.

Incendiary SYSTEM exceptions after receipt are **debug output notifications**:
fire-only324 captured24 RaiseException code40010006/flags0/2params from
OutputDebugStringA, not access violations. Windows SDK defines DBG_PRINTEXCEPTION_C.
Freshmirror325 showed the normal death menu because the zero-velocity fire burned
the simulated player. Game remained responsive. Trace unloading delayed until
owned game stop. All36 files restored328=[]; no speculative fix required.

## Held grip evidence — private, not deployed

Normal left/right hand geometry is combined part1,1177 vertices each, palms51/105,
first finger rows0/54. Part0 right extraction174 was invalid. Normal right default
closed curve is not a mirror of left; held-only retargeting uses measured actual
right bind, preserves exact native joint translations and leaves free hands alone.
Regular profiles left206/right202: both hands42 pressure samples208, zero triangle
intersections. Knife profiles222: actual knife geometry217/right223, both hands42
samples224, zero intersections. Thumb stays at contact control1; four fingers
vary with pressure. Calling all five controls0 triggers the existing all-open
shortcut, so do not use that for held contact.

Alternate family is `rig-inventory/ranger_suit.json`, meshpart0, palms57/126,
first finger rows3/72. Existing remap tool verifies exact named global binds.
Four remaps240 preserve endpoints and palm transforms. Regular alternate pressure247
passes42 samples. Knife initially had12 intersections at full pressure per hand,
all middle fingertip finger22 (diagnosis258). Held-only correction266 uses the
measured collision-free pressure.95 endpoint for that middle finger only; exact
joint translations retained, other fingers and prop unchanged. Full actual mesh
42 pressure samples267 now all zero. Runtime appearance and comfort unverified.

Use reference-relative item constants, not fixed left/right model coordinates.
HandFrame publishes the measured reference from that same render frame. Earlier
left grip measurement23/32/34, right mirrored prop191/204 and reference audit183
explain these transforms; detailed historical notes remain in the development doc
and private `ai-handoff-history-20261010-329.txt`. No native assets are committed.

## Remaining work / next actions

1. Save the angular source checkpoint; continue native lifecycle audit. Phase3
   raw-object ownership, no-attempt cancellation, scene teardown and acknowledgement
   concurrency remain unqualified. Measure native shared reference and pendingC9
   behavior; do not add guessed timeouts/refcounts.2639C0 clearsC9 after launch returns.
2. Qualify sticky release and actual sticky/fire solid mesh correspondence. Regular
   and actual knife native/body geometry are qualified; fire particle matches are
   not a solid mesh proof. Stock fixtures must be private, guarded and restored;
   production must never manually decrement inventory or manufacture projectiles.
3. Package measured held profiles/reference transforms, implement body pickup,
   held item rendering and controller release, then runtime regressions. These
   frontend paths are **not implemented**, so this feature is not user-testable yet.
   Reuse existing controller snapshots, hand publications, native equipment camera,
   cached throwable assets and rendering resources. No global per-frame searches,
   extra cameras/readbacks/queries, allocations or release diagnostics.
4. Verify native contact/recoverability, failures/tracking loss/recenter/menus,
   either hand ownership and existing equipment/holster paths. Keep all9 approved
   equipment mounts/calibration defaults. Human throw feel comes after a usable build.

Pure PhysicalThrowables decision/history/space core already has990 checks and
prior full46-suite pass. Analog thresholds/window/caps still need measured
integration choices; capability-based input must support other controllers.

## Private runtime/tool reminders

PowerShell process-child env only:
VR_PATHREG_OVERRIDE=C:/Projects/Metro2033ReduxVR-Public/Builds/physical-throwables-20261009/runtime-01/openvrpaths.vrpath

`launch_world_angular14.ps1 -Baseline FRESH -Receipt FRESH.json` preserves36 files,
requires C33 and no existing Metro, installs immutable matching candidate and
launches owned hidden process. Stop only owned exactPID/exe, wait exit, restore
matching DLL/PDB from baseline receipt and compare all36 files before next experiment.

Computer-use skill already read/applied. Windows UI uses deferred node_repl +
`globalThis.sky=(await import('@oai/sky')).sky`. Fresh list_windows selects exact
Metro. get_window returns an ARRAY in this runtime; select its sole element before
activate/state. Safe-mode observed modal: Alt_L+n. Refresh root windows afterward.
No PowerShell SendInput. WGC can fail; fresh OpenVR mirrors are supported.

Private `space-client.exe` refuses non-nullHMD/non-MetroSim controllers. capture
left NEW.bmp; menu-input confirm NEW.bmp only after observed appropriate screen.
shoulder-tap .22 -.1 .08 NEW.bmp only with active gun; inspect holster result.
hold-pose right .25 .10 -.10 60 holds for60 seconds, returns after10 seconds;
run bounded trace immediately. Exact hand/device/frame/PDB guards remain necessary.
trace_native.py --pid OWNED --script BASENAME.js --seconds<=60 --out Builds/.../NEW.jsonl
Do not use a bare output name or wrong request ABI. Empty traces are not negative proof.

Builds use isolated build_candidate.ps1, postbuild deployment disabled; exact PDB
inspection helpers regenerate maps. Ignored probe-env holds Frida/SciPy;
plot-env holds plotting packages only. No release dependency changes.








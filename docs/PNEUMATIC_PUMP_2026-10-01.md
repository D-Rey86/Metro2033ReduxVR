# Tikhar physical pump — 2026-10-01

## Small Tikhar front-sight correction, 2026-10-02

The user's video `2026-10-02 20-27-34.mp4` shows a small front-sight piece still following native pump animation. Installed candidate: `8865B76A06BE55A570AA0ADC07A53882464B393FD1441443868C22DA0C9E291A`. Real-headset visual acceptance is pending. Evidence and fresh pre-change backup: `Builds/tikhar-front-sight-20261002/`. The preserved pre-change DLL is 35F5DD7C35C8C199C32556E31CB189539507A338C1B7E7088B19CFA58640709F, carrying the latest pending Helsing reticle correction; the older headset-accepted equipment/Tikhar rollback remains 3C32656141CC3ECEAF5F633E43170BB10458B67030F85506035489C30CEEC1B1 in `Builds/helsing-pump-20261002/baseline/game/`. Do not mistake a pending candidate for an accepted baseline.

Root cause: the 66-index / 44-vertex front-sight detail uses VS 65C62A5148831C58, PS 4C64256218CECB8B and native StartIndex 980796 / BaseVertex 220192 in the original Lost Tunnels capture. Its bind bounds are (-.000732421875, .0172119140625, .4713134765625) to (.0003662109375, .0230712890625, .476806640625), placing the approximately 6-mm piece at the muzzle/front sight. The old rigid selection included the 1188-index sight and 162/6-index markers but omitted this 66-index detail. Freezing its skin palette would not affect this rigid VS.

The existing normal/ready/stroke captures (135122, 135317, 135541) prove its instance equals native body parent * live gun root within 1.4581e-5 maximum coefficient error. It submits exactly the same instance as the already-corrected 162/6 markers in all three captures; differences from the 1188 sight are at most 1.8e-7. Captured vertex replay shows uncorrected drift of .23546/.26836 in ready/stroke versus idle, while the existing parent * pinnedRoot correction gives zero difference from the pinned-body expected transform. No new runtime capture, guessed attachment or approximate transform was used. The initial overly strict equality assertion against the 1188 draw failed on floating-point differences; equality was established against the 162/6 marker instances and the 1188 difference measured separately before source mutation.

Production change is one condition: include count 66 with the existing exact VS65 Tikhar rigid selector. Existing exact-Tikhar/native-session/body-buffer/fresh-render guards, instance upload and controller/eye transforms remain in use. The embedded viewmodel table already contains 66 and the shader is already recognized. The existing captures also contain a separate VS36F2E6D5C918329C native pass over the same asset; that shader is outside current viewmodel classification and no classification or unrelated native-pass change was made. The selected visible pass uses the captured tessellated topology and the correction occurs before its existing shader pipeline. No new GPU-vendor-specific mechanism is introduced.

Helsing selectors, pump input/geometry, right-hand palette policy, pressure events and accepted body visibility are byte-identical to the pre-change source. Release work adds one count comparison and reuses the existing fixed-size CPU instance correction for this draw; no resource, readback, search, scan, polling, logging or allocation path was added. Cross-headset/GPU frame times were not newly measured.

Release build and installed-binary 28-marker development-boundary audit passed. These are not runtime/visual acceptance. Metro and SteamVR were not launched this turn and remain closed. All 48 distinct save/configuration files remain byte-identical to the fresh backup; DLL/PDB match the release package. User headset test is the next visual acceptance step.


The Tikhar implementation and its accepted corrections are documented here. The subsequently measured Helsing slide interaction is documented in [HELSING_PUMP_2026-10-02.md](HELSING_PUMP_2026-10-02.md); its real-headset acceptance is pending.

## Controls

With the Tikhar equipped, roll your right wrist clockwise at least 55 degrees. Touch the thick pump handle with your left hand and press/hold left grip. Swing the handle fully outward (about 90 degrees), then return it to the gun. Each completed outward/return cycle requests one normal native pump stroke. Release grip, move your hand away, or straighten the gun to leave the interaction. Allow the native pressure animation to finish before expecting another credit. Existing equipment-menu pumping remains available.

## Implementation and evidence

- Mesh and palette captures measured the thick grip, hinge, lever bones 24/27, and piston bone 18. The rigid hinge fit's largest coefficient error was 2.98e-5; maximum observed lever angle was 1.563311477 radians. Piston travel is interpolated from captured native animation samples.
- An exact Tikhar native vtable guard excludes other weapon skeletons. Existing equipment slot pointers resolve the active weapon; no global searches or inventory scans were added.
- Native entry/stroke/exit events run on the existing game input dispatch thread. Pressure, ammo, inventory and animation-state fields are never written directly. The native pressure ceiling and sound/events remain authoritative.
- Contact uses the rendered left-hand contact box and the existing SAT test. Fresh grip, right roll, current poses and current weapon rendering are required. Menus, other held equipment, recenter/device changes and lost tracking block or cancel the interaction.
- The palette override pins only the native pump animation's whole-gun root, then applies the measured lever/piston motion. The live gauge is retained. Both eyes restore the original palette after the selected draw.
- Rendering reuses the existing palette cache and constant buffer. The reusable vector retains capacity. No camera, render texture, GPU readback, physics query, device enumeration, per-frame formatting or release diagnostic file polling was added. This is a code-path audit, not a cross-GPU frame-time benchmark.

## Validation

Private SteamVR controller runtime, the user's Lost Tunnels Tikhar save:

- Full outward/return stroke: native states 0 -> 67 -> 68 -> 69 -> 68; pressure increased from 9. Native entry/exit remained functional.
- Immediate release after completing the stroke: pressure credit continued through native state 69, then states 70/71 returned to 0. Maximum sampled pressure 10.6516027 before normal pressure decay.
- Half stroke: reached about 0.7808 radians without adding pressure.
- Moving hand away: cancelled the grab and returned to native state 0 without adding pressure.
- Same full motion without grip: no session and no pressure gain.
- Three complete cycles: reached native maximum 12, never exceeded it, and exited to state 0.
- Both-eye closed/open/returned captures inspected: the lever follows the hand while the gun body stays stable.
- Standalone pump geometry/stroke suite: 1,912 checks passed. Existing charger contact suite: 64,890 passed. Healing input: 163 passed. Lighter ownership/menu/journal: 256 passed.
- The pre-existing filter input test fixture does not compile against the current body-equipment interface (missing prologue/contact and EquipmentGrabHit mock definitions); filter production code was not changed for this feature.

The final release is built with MetroTestHarness=false and the temporary pneumatic probe/capture code removed. Release binary audit rejects those diagnostic filenames. Private runtime results do not establish real-headset ergonomics or NVIDIA/AMD performance; user headset acceptance remains pending.

## Local reproducibility and rollback

Ignored evidence, native traces, measured geometry, test executables and release build are under `Builds/pneumatic-vr-20261001/`. Original installed DLL/PDB, DirectX11 source, dirty tracked diff, settings and nine save files are preserved in its `baseline/` directory. Original installed DLL SHA-256: `89D29BBBA58BFDCB11ED0CED17E05CFCD4E4C398C5F4924644833A3C1ED848BC`.

No commit or publication is implied. Do not include captured game assets, private dumps, saves or the private SteamVR runtime in a public release. Close SteamVR at the end and do not reopen it for the user.

Installed release DLL SHA-256: `2222D2D0AFDA188BB6BF32CE16B8E8B3F5F862C57135DD9154AC02D5632E428D`. Build and release-boundary audit passed (19 diagnostic names absent).

Final installed release smoke test passed in actual gameplay: states 0/67/68/69/70/71, pressure 9 -> 10.6800079, then state 0 after immediate release. Read-only external memory sampling confirmed this with all temporary diagnostic hooks removed.

Completion: nine original save files and 19 root settings/text files (including d3dx.ini) restored and hash-verified. Metro and SteamVR were closed; SteamVR was not reopened. Temporary pneumatic request/result files were removed from the game directory.

## Headset follow-up: rigid sight correction (2026-10-01)

User verified the pump interaction works well, but video `2026-10-01 17-01-55.mp4` showed the rear sight moving away from the receiver. The original validation missed this separate rigid draw. This supersedes the initial claim that stabilizing the skinned body covered every gun part.

Root cause: the 1188-index rigid sight draw (VS 65C62A5148831C58), plus its 162/6-index marker draws (VS 9420C1D720E7C3B8), bake the native gun root into their instance. They do not use the skinned body's palette correction. Three existing captures prove rigidInstance = bodyParent * liveRoot within 2e-5 maximum matrix coefficient error. Bone 75 itself is stable relative to the root; freezing another bone would not address this issue.

The correction reads the current body-parent bytes from the existing dynamic-buffer shadow and composes bodyParent * pinnedRoot before the existing controller/eye transform. The previous body's buffer identity/location is cached because the sight precedes the body draw; it is accepted only with matching current bound buffer, age at most one frame, known rigid shader/count pair, and an active exact-Tikhar pump session. It reuses the existing private instance VB and skips the allocating shadow-copy/readback path. Palette overrides are restricted to the measured skinned gun draws (21948/69). Pump input, native pressure events, hand geometry and other weapons are unchanged.

Validation: nine actual capture/draw pairs replayed with corrected attachment matrices exactly matching the pinned body root; 1912 existing pump checks passed; release build and 19-marker binary audit passed. Private-runtime full stroke raised pressure 9 -> 10.6735907 and returned through native exit states to 0. Closed/open/returned captures from both eyes, including an additional yawed view, show the rigid sight staying with the body. The tested rendering candidate was 8E2C98F5DF7B2B4E531FDD748D72B67F5DE1051D488BA8409844908D08DA02D6; the final build additionally skips the unused allocating shadow-copy branch, with identical transform arithmetic. No cross-GPU frame-time benchmark was performed.

Final installed DLL SHA-256: `427B182A853B998C5A19F88D1ADC11F418B862B3A259E21CFB13A3B79E0662D3`. Evidence, pre-fix source/DLL backup and release package: `Builds/pneumatic-body-fix-20261001/`. Nine current user save files and 19 settings files were backed up before testing, restored and hash-verified afterward. Metro and SteamVR closed; SteamVR not reopened. User headset confirmation of this visual correction remains pending. Helsing remains deferred.

## Headset follow-up: holding hand and auxiliary parts (2026-10-01)

User confirmed the sight correction works, but video `2026-10-01 17-21-36.mp4` and the circled screenshot show the holding hand and additional black parts following the native pump animation. Pinning the gun root did not suppress independent hand/auxiliary bone animation. Existing native capture replay shows auxiliary palette rows 30/33/51/54/57 moving by approximately 0.410 metres independently of the root; the native right-hand palette also changes. The exact identity of each circled black mesh was not established, so this correction does not depend on guessing individual part transforms.

The exact-Tikhar physical pump now captures the idle gun palette and preserves all 22 used non-pump bone transforms. The live pressure needle (15) and measured physical piston/lever/handle (18/24/27) remain separate. The right-hand draw islands use their captured idle palette for the three existing normal/clothing/late hand mesh families (12132/21762/17784). Left-hand rendering continues through its existing controller/pump route. These caches share the existing weapon/scene/recenter/device invalidation. Overrides apply only during the owned physical pump session; native menu pumping and all input/event/pressure logic are unchanged. The earlier rigid sight correction remains in place.

Rendering reuses the existing constant buffer and CPU palette shadow; the reusable vector retains capacity. No new readback, camera, render texture, search, physics query, device enumeration, or release diagnostics were added. This is a code-path audit, not a headset/GPU frame-time benchmark.

Validation: 300 captured native frames replayed with all 22 non-pump gun transforms invariant; 1,912 pump, 163 healing and 256 lighter checks passed. The previous 64,890 charger checks remain applicable because that path is unchanged. The existing filter fixture limitation remains. Release build and 19-marker binary audit passed. Two private-runtime full strokes exited through states 67/68/69/70/71 to 0 and raised pressure from 9 to 10.6784077 and 10.6800022. Closed/open/returned captures from both eyes at two viewing angles show the holding hand and upper components remaining fixed relative to the gun while the physical pump moves. Real-headset confirmation remains pending.

Final installed DLL SHA-256: `5953C868398ACF1C7E4CEE5703107DD81FEFC2F4795F6137CDB46A1EE530CAF5`. Evidence, preserved verified sight-fix baseline and release package: `Builds/pneumatic-hand-fix-20261001/`. Nine current user save files and 19 settings files restored and hash-verified. Metro and SteamVR closed; SteamVR not reopened. Helsing remains deferred.

## 2026-10-03 attachment correction candidate

Rigid attachments now share the exact `(parent * restRoot) * inverse(parent * liveRoot) * component` correction for both pneumatic weapons, independently of attachment index counts within the six captured rigid vertex-shader families. The exact native weapon, first-person compressed-depth pass, instance-source identity, current body/root freshness, and hand/skinned exclusions qualify it. Capture data showed the native ring slot containing the body parent gets discarded before the late reflex surfaces; the parent matrix is copied when the body is submitted. Tikhar's measured early root-only draw provides its current root before the laser housing and body draw. Tikhar beam origin is anchored to the measured emitter triangle-area centroid through the actual rendered instance and both eye corrections. The Helsing beam retains its prior path pending independently observed emitter geometry.

The production math passed 7,984 measured Tikhar/Helsing transform cases; the existing 559 laser-space checks passed. A private candidate capture showed all 13 Tikhar rigid passes retaining their local transforms (maximum error 2.598e-5) and 4,306 beam samples aligned with the measured emitter in both eyes (maximum origin error 2.659e-8). One candidate robot stroke stopped halfway with no pressure credit; its pre-path root changed before entry. A fresh baseline comparison completed the full stroke and credited pressure normally. The cause of that incomplete candidate robot stroke remains unresolved; do not treat the visual/matrix checks as full physical acceptance. User requested stopping repeated launches and performing the next check personally before the final release gameplay follow-up completed.

Installed release DLL SHA256 `D43EA8C3F5E5A894F96CD4782BAB96DBCBB80F4B358BFF30B2B1CABAFDE189E0`; all 32 release audit markers absent. Physical pump input/credit, hands, geometry and unrelated equipment sources retain their baseline code. No extra GPU readback, camera, render texture, device enumeration, hierarchy scan, release capture, polling or formatted per-frame logging is added; fixed-size CPU instance math reuses the existing private buffer. No new AMD/headset performance benchmark is claimed. Thirty files restored byte-exact from the fresh checkpoint containing the purchased attachments. Metro/SteamVR closed and not reopened. Evidence and rollback instructions: `Builds/pneumatic-attachments-20261003/NEXT.md`.

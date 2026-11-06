# Latest closeout - November4 MR65 installed, owned sessions closed

Read docs/MANUAL_RELOADING_MR65_2026-11-04.md first. MR65 installed/enabled in
Steam(primary) and isolated Legacy; launcher pin matches DLL
f1ece64e6755c811dcf79abfc405d6fdf44bc69639c101809a3283be7136043c.
Includes reversed Bastard strip grasp, R3 native Duplet/Revolver opening and
native-curve wrist-flick closure. Physical controls remain. Shambler unloading/
placement unchanged at Dustin's request. Two-hand support stays disabled.
Frontline VSV root causes: tessellated tip capture excluded slot2; body-first
render order never republished current hand sample; full reload wrapper could
change ammo type on empty unload. Exact native capture, final hand publication
and dedicated native unload fix these. Final unpatched release DLL passes VSV
input/content gates and R3 empty removal with a verified conserved type0 receipt.
85 C++ suites, both Release builds and common WARP checks pass. 85 source files,
324 protected current entries,31 Frontline seed files and108 assets/settings
match;53 assets/game. Actual spatial grab reach, Bastard appearance, new R3/flick
headset feel and performance remain UNVERIFIED. Do not claim headset acceptance.
All owned games/controllers/private SteamVR CLOSED. Final games used registered
native quit. No recorder; no SteamVR version/KAT/runtime-selection change.
Normal SteamVR runtime history was written on authorized physical shutdown;
preferences match pre-task snapshot (see runtime receipt); do not restore old
user settings. MR64 was WITHDRAWN after focused checks exposed more blockers;
MR63 restored before MR65 installation. Recovery: N7/before-mr65-install(MR63),
before-mr64-source(MR63 source),before-mr65-source(withdrawn MR64 source).
Receipts: mr65-installed.json,mr65-source-seal.json,mr65-seal.json,mr65-closeout.json.
Do not regenerate seals from later WIP. No commit/push/publication. Preserve any
later user session; no additional simulator acceptance loop. Ready for Dustin's
later headset review. Older active/installed notes below are historical.

# Latest handoff - November4 MR63 installed for Dustin testing

Read docs/MANUAL_RELOADING_MR63_2026-11-04.md first. MR63 installed/enabled in
Steam(primary) and isolated Legacy. Current two-hand support disabled; bare R3
releases qualified detachable magazines using existing conserved native unload
and harmless5-second drops. Covers/breeches retain access requirements; loose
round guns retain physical controls.85 C++ suites and both final Release builds
pass. No game/runtime/simulator launched. Dustin explicitly offered to test;
PRESERVE his session and WAIT for feedback. Frontline physical-grab rejection
is NOT yet diagnosed or proven fixed. No new VR/runtime acceptance claimed.
53 assets/game,108 installed assets/settings and293 current protected entries
unchanged; current user SteamVR settings preserved. MR62 recovery:
N7/before-mr63-install; source:before-mr63-source. Receipts mr63-installed.json,
mr63-source-seal.json,mr63-seal.json. Only mr63-final-release-enabled deployable.
No commit/push/publication. Older closeouts below are historical.

# Latest closeout - November4 MR62 installed, owned sessions closed

Read docs/MANUAL_RELOADING_MR62_2026-11-04.md first. MR62 is installed/enabled
in Steam(primary) and isolated Legacy:14 gun implementations plus Dupletquad.
85 C++ suites/2287 quad checks, both Release builds,16 native ammo cases and
128-record attachment fixture pass. Source-float quad/single-shell grasps
clear all six outfits; all six shell/shell pairs clear. Pouch containment
passes at three scales; waist calibration unchanged.53 assets/game.
MR61 was withdrawn for82 shell/shell intersections; MR62 corrects packing.
Actual equipped-quad acquisition/VR integration and newer gun physical
appearance/reach/feel/performance remain UNVERIFIED for Dustin's later review.
Do not claim headset acceptance. Do not start another simulator acceptance loop.
All owned native games/helpers/observers CLOSED; controlled fixture restored
capacity2/ammo2/reserve21/originalflags before exit. No recorder armed.
No SteamVR/KAT/runtime-selection change.131 protected entries,162 additional
seed entries and108 installed assets/settings match. MR60 install recovery:
N7/before-mr62-install; MR60 source:before-mr61-source; failed MR61 source:
before-mr62-source. MR62 seals/receipts in N7. No commit/push/publication.
Older active/withdrawn-install notes below are historical. Preserve any later
user session. PID15992 was reused by linker; never use its old identity.

# Manual reload expansion — active investigation

Dustin authorized autonomous work on the remaining Legacy reloads, using the
game/private simulator, and reaffirmed that permission after returning. He also
requires natural-looking grips for magazines and individual rounds. NextGen,
OpenXR, and the unrelated rendering investigations remain parked. The temporary
usage cutoff for this task is 5% remaining. Work is not complete.

The current installed candidate is MR53 in Steam and isolated Legacy. See the
MR53 section below; older isolated-only/no-install directions are superseded by
Dustin's instruction to stop simulator acceptance loops and let him verify later.
Do not call the new interactions headset-accepted. Kalash regression remains pending.

Evidence and backups are in ignored `Builds/reload-expansion-20261103` (N7).
The original preservation manifest is `before.json`; the private MR39 recovery
is `private-before-candidate/manifest.json`. No personal save or normal runtime
configuration was intentionally changed. KAT was not suspended in this task.

## Remaining coverage checklist — November3

Ten weapon implementations are present in MR53: Kalash, Bastard,
Duplet, Revolver, Kalash2012, Abzats small box, VSV, Shambler, Tikhar and Helsing. MR53 installation status
is recorded separately; do not assume a source edit is installed or accepted.
Five entries remain on the coverage checklist: Bigun, Ranger-only AKSU,
flamethrower, Saiga and RPK. The earlier four-type count omitted
Bigun and AKSU. Saiga/RPK campaign availability still needs native qualification;
shared Last Light archive assets do not prove normal Legacy campaign availability.
Existing pneumatic
pressure pumping must be preserved when adding Tikhar/Helsing ammunition.
Attachment/capacity variants require a final coverage audit; archive assets alone
do not prove a campaign configuration. Unknown configurations retain native reload.
New VR interaction/appearance/feel and shared automatic ownership remain for
Dustin's later test, per his explicit instruction to stop simulator loops.

## MR53 Helsing carrier installed — newest

The measured native reload swaps the complete eight-arrow carrier. MR53 adds
free carry, reserve-preserving removal, five-second cosmetic SDK drops, the
calibrated pouch and forgiving6cm/60degree snap. Native partial and empty reloads
need no additional cocking stroke. Fresh supply is min(8,reserve), with nine
actual native visibility poses. Exact paired native setters conserve total and
pressure. Existing pressure input/geometry is retained. See the dedicated
HELSING_NATIVE_FOUNDATION_2026-11-03.md for all ABI, geometry and hand-fit evidence.

Native two-part replay includes all822 carrier triangles, including32 mixed-
weight triangles. A qualified receiver index buffer hides exactly those faces;
the original index buffer/format/offset is restored after each eye. The shared
48-index Shambler/Helsing capture is qualified by actual shader hashes and owner.
Count-dependent collision/mass data include every loaded arrow. COM rebasing
preserves visual pose, and count/shape changes reset release-motion history.
The existing static-world gather uses the cached count-specific radius.

All77 suites, enabled/disabled Release and headless D3D replay checks pass.
Both copies match DLL776d4e9302a48151ede0f47f6b44a1f2e147956052cd62c10ca4d7fbb8c397b4,
manual reload enabled,35 assets each. All63 protected originals and66 prior
settings/assets match. MR52 recovery: N7/before-mr53-install/manifest.json;
source backup before-mr53-source; receipts mr53-installed.json and mr53-seal.json.
No new camera, render texture, physics query or production diagnostic. Native
games/helpers are closed; no VR/KAT/runtime changes. VR appearance/feel,
integration, pressure integration and older-gun regression acceptance remain
pending Dustin later. No simulator acceptance was performed.

## MR52 shared renderer qualification / Tikhar drop boxes installed — historical

A source audit found an incomplete duplicate family gate at the manual palette
entry point. It accepted only Kalash/Bastard/2012/Abzats, rejecting the newer
VSV/Tikhar before their existing exact owned-family shader/palette checks.
Remove that duplicate gate; the later owned-profile qualification remains.
Separately, Body::Shape omitted its Tikhar flag when selecting collision bounds,
so it combined default Kalash extents with the Tikhar mass centre. It now uses
the measured tube bounds. The regression checks scaled extents and centres.

All76 suites and enabled/disabled Release pass. Both copies and launcher pin
match DLL b6a5c2521477837f573b2e19230e35dde93ce498288c1768a3a27794d36ce485.
All32 assets per copy remain, all63 protected originals and66 prior settings/
assets match. MR51 recovery is N7/before-mr52-install/manifest.json; receipts
mr52-installed.json, mr52-offline-audit.json and mr52-seal.json. No new render
resource, capture, diagnostic or search. VR interaction/visual acceptance,
pressure integration and earlier-gun regression acceptance remain pending.

Historical pre-MR53 status: Helsing was next; see HELSING_NATIVE_FOUNDATION_2026-11-03.md. Its native reload
swaps the complete eight-arrow carrier, rather than individual arrows. Geometry,
native count/visibility/accounting and the natural hand fit are prepared; they
are not yet integrated or installed. All owned native games are closed, with no
VR runtime/KAT changes.

## MR51 Tikhar candidate installed — historical

MR51 adds the native fifteen-round TikharA64450 in all three native loadout
slots. Open the measured130degree rear cap, rotate the breech62degrees, grab
and freely carry the tube, and use the approved6cm/60degree held snap to replace
it. Close the breech before closing the cap. Those closures complete its native
reload procedure; there is no additional invented bolt stroke. Rounds return
to reserve on removal, and a counted native load occurs once after closure.
The original tube arms snapping only after leaving the snap area. Fresh stock
is min(15,reserve), with all sixteen measured follower/ball appearances.

Native partial and empty reloads, conserved unload/one/fourteen transfers and
unchanged pressure were measured in the native flat game. StockA0D4E0 has the
same qualified generic-ammo methodsE70=2B2720/E78=1CE444 and count+4F4. Its
separate pressure geometry is unchanged. Pneumatic input retains its original
signature guard when the reload hook is absent and recognizes that validated
hook when present. Manual reload and pressure pumping exclude each other while
either owns the hand/mechanism. The original pump palette route remains the
fallback whenever the manual reload renderer needs no override.

The free tube uses exact native3315-index skinned geometry plus its native
1188-index rigid shell. Their actual VS/PS/HS/DS bindings are measured. The
rigid draw comes before the body; the existing C25 affine and measured identity
join establish its early parent, then the actual body validates that join.
Both parts use the existing protected equipment camera, stereo/depth pass and
native tessellation/material inputs. The rigid shader has no b8 input, so no
bone constant is invented for it. No new camera, visual surface, raycast or
production diagnostic was added. Collision scratch now has an explicit capacity
for the28-bone rig, retaining the existing query and earlier loose-round path.

The olive pouch uses the existing BODY calibration and measured tube dimensions.
Native hand C++ replay agrees within2.64micrometres, and all sixteen native fill
levels have zero hand/item surface intersections. The interaction test covers
closed/open mechanisms, tube acquisition, unrestricted carry, reserve-preserving
five-second cosmetic drops, forgiving snap and closure-gated loading. It caught
the enclosing breech taking a tube grab; unlocked tube pickup now has priority,
while an inserted tube awaiting closure gives the breech control. All76 C++
suites and enabled/disabled Release pass; prior pressure geometry hashes match.
These checks do not prove VR appearance, feel or integration acceptance.

Both installs and launcher pin match DLL
238d1c03a52bdd803aef0b5f47dcc870798510b8c4727135b67782481b9d02fb;
manual reload is enabled, with32 assets per game. All63 protected originals,
62 prior settings/assets and131 original/historical-seed hashes match. MR50
recovery: N7/before-mr51-install/manifest.json. Receipts: mr51-installed.json,
mr51-offline-audit.json and MR51-preservation-receipt.json; source recovery:
before-mr51-source. Both native fixtures and supervisors are closed. No VR
simulator was used, KAT was not suspended and runtime settings were untouched.
New VR interaction/appearance/feel, pressure integration and earlier-gun
regression acceptance remain for Dustin later, as he requested. Continue with
the remaining four types; no user action is required now.

## Pneumatic measurement foundations — historical continuation

At this earlier measurement checkpoint MR50 was installed. The same
Kalash2012A5D970 was independently measured in kind1/pool2 in Alley, while its
earlier MR46 fixture used kind0/pool1 (`pneumatic-live-slot-proof.json`). This
confirms the class/slot distinction underlying MR50 with the same gun class.

TikharA64450 has fifteen rounds, no chamber and an independent pressure value.
Its native cap2 opens first (130degree hold), then breech27 rotates62degrees;
the tube4 is removed/replaced before both closures in reverse order. Native
partial13/0/13->15/0/11 and empty0/0/26->15/0/11 are recorded. Its native idle
unload/one/fourteen sequence restores15/0/11, conserving every round and pressure.
All sixteen visual poses preserve actual ammo and restore the original visual.
The detachable tube is3315 skinned indices plus its native1188-index rigid shell,
both GPU/archive exact, with no mixed fixed/unit triangle. Natural left-hand
surface fitting passes2.64micrometre C++ replay error and zero triangle
intersections; the four-view preview was inspected. These are measured
foundations, not a deployed or VR-accepted Tikhar implementation.

HelsingA67EC0 has eight arrows and no chamber. Native partial7->8 and empty
0/0/21->8/0/13 each take about2.1seconds. Its stock is a distinct inventory
itemA0FA80, reached by the native equipment lookup with the ordinary descriptor;
the rifle's cached stock+A50 is null. Native getter1EA2F8 reads count+18C;
setter1EA2F0 sets that count. Native transfer2CF5D0 ignores requested amount1
and fills the entire carrier, so passing an amount does not prove exact-count
behavior. Its native magazine/stock setters, used by that same transfer, were
measured through8/13->0/21->1/20->7/14->8/13. Every step conserves ammo, stays
idle and preserves pressure4.0211429596. Native unload2CF740 also restores8/13
through0/21, but includes a native reserve-limit branch requiring separate
consideration. All nine native loaded-arrow appearances were captured through
a scoped visual-getter override, without changing actual ammo or pressure;
the original visual8 was restored before the observer detached.

The large stvol16 movement is not evidence of a detachable magazine. All eight
arrows remain fixed relative to it throughout partial/empty reloads, with less
than0.9micrometre translational residual. The incoming-ammo interaction/visual
still needs to be established. Pure carrier/arrow extraction exposes mixed
weighted triangles (32 across the carrier group); those exploratory files are
not approved production assets and must not be installed. Exact native GPU
geometry matches10926/2700/48, and actual VS/PS/HS/DS bytecode is captured.
The native skinned body10926 uses HS8BF3CC0AC76E07C4/DS5F26ACBF2EE1482C; do not
assume a replay part's ordinal determines its tessellation bindings.

Evidence: N7/tikhar-* and helsing-*; native logs in the October27 evidence
folder. Helsing fixture39812/supervisor40452 is closed, IPC ended and observers
detached. A new native-only Tikhar stage2 fixture11856/supervisor29252 uses
`tikhar-stage2-launcher.json`, `profile-native-tikhar-stage2`, and
`control-native-tikhar-stage2.py` to capture the rigid tube's actual tessellation
stages and instance bridge. No VR simulator, KAT or normal runtime settings were
changed. No new pneumatic production code/build was installed.

## MR50 native loadout-slot qualification

The next native Tikhar measurement exposed that the exact gun classA64450 can
be active through kind0/pool1 in the historical Dead City fixture. The accepted
pressure adapter already resolves1/2/16 from the current slot before checking
the exact gun class. The newer magazine profiles instead baked the observed
kind/pool of each measurement save into class lookup. The loose adapter also
selected the Revolver family from kind0. That prevents qualified guns from
working in other loadout positions; these source guards are not evidence of
which particular earlier physical failure the user experienced.

MR50 applies the existing dynamic slot mapping to both native readers and their
fast ownership checks. Class, capacity, native methods, ammo descriptor, owner
pointer/configuration/lifetime, graphics, grips and transaction policy remain
qualified independently. Loose family comes from exact vtable identity. The
knife/invalid slot remains excluded. Five magazine profiles are checked across
all three slots, retaining the same methods/capacity/cycle policy, and all75
C++ suites plus enabled/disabled Release pass. The harness remains excluded.

DLL:f94b366573a050e607d50ff7673fbf7c2dfcbce761d1755071ab1793775c5455.
Both installs and launcher pin match, manual reload enabled. No new assets;
all63 protected originals and62 prior assets/settings match. MR49 recovery:
N7/before-mr50-install; receipt mr50-installed.json; source before-mr50-source.
Installation preserved the separately owned native-only Tikhar fixture because
its exact process/path/parent and absent local proxy were verified; neither
target installation was running. New VR interaction/slot coverage acceptance
remains for Dustin later; no VR simulator acceptance loop was performed.

The active native fixture is game27756/supervisor9960, profile-native-tikhar,
cloned from the historical pressure-pump checkpoint (nine seed files protected).
Tikhar native partial reload records13/0/13 ->15/0/11 in state9. The initial
180ms firing pulse fired twice; do not call it a one-round reload. The native
gun was paused after recording. Tikhar/Helsing pressure controls are unchanged.
The previous Black Station fixture23624/27720 exited during chapter selection;
no cause established, no production change was made in response. Its failed
kind3 selection did not establish another firearm route. Do not reuse old PIDs.

## MR49 Shambler candidate installed — prior

MR49 adds the native six-round Shambler, classA72FE0/kind2/pool16, root
uboynicheg with24 bones. An empty reload follows the observed native order:
insert one shell at the native port, pull and return the foregrip, then add
the remaining shells. Partial reloads need no pump. Shells carry freely with
the approved6cm/60degree axial snap and free cylindrical roll. Drops are
cosmetic, harmless and expire after five seconds; reserve is debited once
only on an acknowledged native single-shell transfer. The existing calibrated
BODY pouch and protected equipment camera/stereo/depth path are reused.

Native idle unload/load conserved6/0/48 ->0/0/54 ->1/0/53 ->6/0/48, state0.
Eight mask controls map all six native cartridge bones with ammo unchanged.
A separate six-count idle measurement proved that ammo transfer does not turn
the cylinder; it restored the original6/0/48. The manual pump therefore uses
both the measured109.572mm four-link stroke and the native cylinder movement.
Cylinder pull/return have13/6 measured keys and a settled59.9963degree turn.
The cylinder offset is retained for firing/holstering, so releasing/returning
the pump does not snap it back; six completed cycles bound its accumulation.
The mechanism retains a released position and requires a full pull and return.
Fixed receiver/barrel/stock rows are untouched; fixed detail uploads are skipped.
Collision uses the same cached linkage/cylinder pose and existing gun query.

The fresh/held shell reuses exact native geometry:522 shell indices plus6 tip
indices, both bone16, with immutable validated subsets of4176/48 native draws.
The incoming shell port comes from the native insertion frame12ms before grant.
Three native GPU/archive ranges and native opaque shader contracts qualify.
The left-hand fit uses the established Duplet insertion grip adjusted to the
measured shell geometry, with exact canonical C++ articulation agreeing within
2.41um and zero triangle intersections. The four-view fit was inspected.
Only the measured laser child is admitted; unknown attachments fall back.

All74 C++ suites, enabled/disabled Release, asset/prologue/preservation audits
pass. No production diagnostics or additional camera/texture/query/surface.
Prior rifle hooks, HackerContext and VRPose.cpp are unchanged from MR48.
DLL:0bfdb31816f0f013819d6e7c4d1b1df011b728798ca97cba72f7c87ecea26d93.
Steam and isolated DLL/PDB, launcher pin and new assets match; manual reload
enabled. All63 protected originals,32 seed files and58 prior assets/settings
match. Two new Shambler assets per install. Recovery: N7/before-mr49-install;
receipt mr49-installed.json; source backup before-mr49-source. Owned native
game14516/supervisor22916 and observers closed. KAT/SteamVR untouched.
New VR interaction, appearance, feel and automatic ownership are pending
Dustin later; no VR simulator acceptance loop was performed. Work continues.

## MR48 VSV candidate installed — prior

MR48 adds the20-round VSV, measured natively at Black Station, classA4FF50,
kind0/pool1, rootvsv with41 bones. It retains the approved free magazine carry,
6cm/60degree snap, independent fresh reserve-derived contents and harmless
five-second drops. An empty chamber requires the native108.413mm handle pull
and96ms return; a tactical reload retains its chambered round and needs no
charging stroke. Body bones39/40 move together; fixed receiver/trigger stay
native. The acquisition point is the measured visible handle tip geometry.

Native partial reload conserved18/1/60 ->20/1/58; empty reload conserved
0/0/58 ->19/1/38. Idle native wrapper unload/load conserved
19/1/38 ->0/1/57 ->20/1/37. All21 native contents poses were sampled with
unchanged ammo and the original19-round visual restored. All empty shells
remain visible. Exact GPU/archive equality proves4688/1020/160-vertex ranges
and13329/4320/360-index ranges; their native opaque shader pairs qualify.
The978 shell triangles contain no mixed fixed-receiver influences.

Both Bastard and VSV use a4320-index cartridge draw with different palettes.
Replay now obtains its family from the coherent qualified current appearance,
then selects that family's range; the shared index count cannot choose a gun.
This replaces index-only inference while retaining the previous four families.
The existing camera, stereo/depth pass, native materials and cached assets are
reused. There is no production GPU readback, additional query/camera/surface,
or recurring hierarchy scan. Existing pressure pumps and other guns are retained.

Native Armory hand contact supplies the VSV grasp in the canonical left chart.
Independent exact C++ articulation agrees within3.26um; all loaded shell/round
triangles have zero hand intersections. The four-view plot was inspected.
The shorter pouch uses the same calibrated BODY anchor and canvas mesh, fitted
to its actual magazine dimensions with1cm floor clearance and3cm above the
mouth. Geometry checks cover multiple native scales. VR feel/appearance remain
unverified; no simulator acceptance loop was performed, per Dustin's instruction.

All73 C++ suites pass; final pouch/scale checks and enabled/disabled Release
pass. The asset header/FNV, exact native vtable and both installation audits
pass, with the harness excluded. MR48 DLL:
bdaf7ae00d6d0bd0c25efbfd0a8bac9bd0ecdb7b420387577c2951b777177424.
Both installs and launcher pin match, manual reload remains enabled. All63
protected original files and54 prior assets/settings match. Two new VSV assets
per install. MR47 recovery: N7/before-mr48-install/manifest.json; receipt
mr48-installed.json; source recovery before-mr48-source. All owned native
games/supervisors are closed, no KAT or runtime setting changes.

Shambler24-bone, six-round native partial and empty reloads were also recorded
before teardown; its implementation remains next. The new VR interactions and
shared automatic-ownership acceptance are pending Dustin's later testing.

## MR47 Abzats small box candidate installed — prior

MR47 adds the native20-round Abzats box to the existing Kalash, Bastard,
Duplet, Revolver and Kalash2012 implementations. Only the measured small-box
attachment is qualified; unknown capacities and attachments retain native reload.
Native partial and empty recordings establish the same sequence: rotate the
rear lever out, open the cover, replace the box/belt, close the cover, and
close the lever last. There is no additional charging stroke in those recordings.
The cover's folding handle follows its measured native opening/closing curves.

Once grabbed, the original box has unrestricted carry, the approved original
snap arming rule,6cm/60degree seating and harmless five-second drops. Fresh
contents use min(20,reserve), independent of the removed box. Unused rounds
return to reserve. Seating leaves firing blocked until the cover and lever
close; one qualified native transfer then completes the load. The existing
BODY pouch anchor/calibration is retained, with canvas dimensions following
the actual larger box. No new audio or spent-ammo props were added.

Native measurements conserved19/0/36 ->20/0/35 and0/0/35 ->20/0/15.
An idle native unload/load also conserved20/0/15 ->0/0/35 ->20/0/15.
All21 settled contents poses were sampled with unchanged ammo and the original
visual count restored. Exact archive/GPU box and rigid cover geometry, native
opaque shaders, and31 coherent body/cover transform pairs qualified the draw
routes. Fixed receiver/barrel geometry remains native. Native box, belt and
rounds use the existing protected equipment camera/stereo replay, with no new
camera, render target or production readback. Collision reuses the existing
gun query and scratch palette. New hooks are isolated from the earlier guns.

The hand fit uses the exact canonical left-hand chart and native box contact.
Independent C++ output agrees within2.78um; the full unit triangle check found
zero hand/item intersections, and the four-view grip plot was inspected.
This establishes geometry, not headset appearance or feel.

All72 C++ suites, enabled/disabled Release builds, asset header/FNV audits,
exact native method prologue checks and qualification checks pass. The harness
is excluded. No VR simulator acceptance loop was run, as requested. New VR
interactions, automatic ownership and visual acceptance remain for Dustin's
later test; implementation work continues independently.

MR47 DLL:2e35c09d5e3f64742e1b56c535b193a873fa6553526b9658f58d5fd6cad4bafd.
Both installs and the launcher pin match. All63 protected files and50 prior
assets/settings match; two new Abzats assets were added per install. MR46
recovery is N7/before-mr47-install/manifest.json, including new-file absence.
Receipt: N7/mr47-installed.json. Source recovery: before-mr47-source.
All owned games/runtime/helpers are closed; no KAT/runtime settings changed.

## MR46 inventory qualification correction — prior

Review found MR45's fast-ownership guard still read the rifle inventory pool at
equipment+0x48, although the2012 native trace established kind0/pool1 at+0x40.
That would reject2012 magazine interaction. MR46 consolidates the measured
class/kind/pool/capacity/transfer/cycle policy in ManualReloadNativeProfile.h,
used by both native qualification and the fast ownership check. Tests assert
the recorded2012 and existing rifle pool routes; unsupported Abzats remains
native. Both Release variants and all71 suites pass. No VR acceptance claimed.

MR46 DLL0ae282e4fa3fe95064bee0e2d0c5dbda3ec78ad48b8b7764737147a229f4a85c
is installed/enabled in both copies; launcher pin matches. All63 protected
original files and50 existing assets/settings match. MR45 recovery is
N7/before-mr46-install/manifest.json, with MR44 recovery still in before-mr45-install.
The owned flat copy remains separate and has no mod DLL.

## MR45 Kalash 2012 candidate installed — prior

MR45 adds the40-round Kalash2012 to the Kalash, Bastard, Duplet and Revolver
implementations. The same approved interaction applies: grab its magazine,
carry it freely, drop it, take a fresh one from the calibrated waist pouch,
and bring its top within6cm/60degrees of the well. Original-magazine snap arms
after first leaving that region; fresh magazines are immediately ready.
Unused ammunition stays in reserve; drops are harmless five-second cosmetics.

Native Dungeon/Ranger measurements qualified classA5D970, equipmentkind0,
pooltype1 and the61-bone2012 model. Native partial state9 conserved
14/0/230 -> 0/0/244 -> 40/0/204. A direct owned idle class-wrapper unload
conserved40/0/204 -> 0/0/244 without entering a reload animation. Native empty
state49 conserved0/0/244 -> 40/0/204. B38 remains0 in the loaded native gun.
Neither recording has a distinct charging-handle pull, so this class commits
the load on seating rather than inheriting the Kalash's separate chamber
cycle. Existing Kalash/Bastard behavior is retained by the default policy.
The small native latch and side strip remain engine-owned.

All41 native contents poses were sampled at counts0..40, with unchanged ammo
and the original visual40 restored before detaching the observer. The exact
3126 shell indices use only bones6,7,11, with no mixed receiver triangles.
Native cartridge palettes use bones14..53. Each fresh magazine uses its own
reserve-derived count. The body, loaded cartridges and tips retain native
vertices, materials and the existing protected equipment camera/stereo pass.
Acquisition happens once per asset/lifetime, with no production GPU readback,
new camera, render texture or recurring asset scan.

The hand fit adapts the accepted Kalash upright orientation to this magazine's
measured longitudinal/thickness axes and solves against the exact shell and
existing finger curves. Independent C++ pose output agrees within2.44um;
the triangle check found zero hand/item intersections, and the four-view plot
was inspected. This establishes geometry, not VR appearance or feel. An early
native left-hand seed was rejected; it was not deployed. The final transform
and curls are in ManualReloadBullpup.h. Drop mass/axes/boxes come from the1042
native shell triangles and the union of all recorded count poses.

All71 C++ suites and enabled/disabled Release pass; the test harness is excluded.
The asset header, supported-exe/model SHA and payload FNV checks pass. New
tests cover40-round accounting, no phantom chamber cycle, unchanged fixed
receiver bones, all41 independent contents poses and scaled drops. The prior
70 suites remain passing. No simulator acceptance loop was run, as Dustin
requested. New physical interactions, replay appearance and shared automatic
ownership are pending his later headset check; no additional test is required
from him before continuing independent implementation.

MR45 DLL:2aa004d51ad9f29d6c2d206c5a0fb9b9aff303a19d91d7e056a92910380b2dda.
Both installations, the launcher pin and new two-file2012 assets match. All63
protected original files and46 old assets/settings remain unchanged. MR44
recovery is N7/before-mr45-install/manifest.json; mr45-installed.json records
new-file absence for rollback. Native flat Metro37112 remains open for Abzats
measurements, with no mod DLL, and was preserved during installation. Normal
SteamVR has not been launched or changed. The task remains incomplete.

## MR44 Revolver candidate installed — prior

MR44 adds the standard six-round Revolver to the existing Kalash, Bastard and
Duplet implementations. Grip its cylinder to swing it out on the measured
native axis, take individual cartridges from the calibrated waist pouch,
bring them near the cylinder rear, then close it to fire. Insertion uses the
approved6cm/60degree tolerance with free cylindrical roll. Native cartridge
ordering is retained: each unit fills the next live position, preserving prior
live rounds. Spent cases hide on opening; live rounds stay in the gun. Fresh
drops are five-second harmless SDK props and do not change reserve ammo.

The cylinder reaches approximately105.15degrees. Native partial and empty
reloads were measured; root26 and moving bones0,23,24 plus the case/cartridge
subtrees are established. The true rot-joint pivot is measured in the receiver
chart. Full three-axis native fits agree below0.7micrometres; the physical VR
hinge uses its dominant Z axis rather than authored wobble. Live partial and
empty single-round native2BAB80 commands, followed by native300930/301010
visual bookkeeping, each gained one round, debited one reserve and remained idle.
Native returns the resulting total, not the transfer delta. Ammo checks use
before/after counts and stock identity. Native last-shot traces show common
Auto2B88C0→Request2BAF00 from firing/update and trigger input; the existing scoped
arbitration now admits the exact qualified Revolver owner as well.

The two loose-ammo classes both use virtual13D8=1CED94, the ordinary inline ammo
descriptor. CA8 is a rifle subclass field (Bastard13D8=2E6060), not a Revolver
ammo-type field. MR44 removes that read/gate from BOTH loose-ammo classes and
uses their fresh native stock identity. This also repairs an unsupported field
assumption in the unaccepted MR43 Duplet candidate. Rifle paths retain their
existing type checks. New Revolver input-hook qualification is independent, so
its failure cannot withdraw Duplet support.

The full native cartridge is190 triangles under patron_0, including casing and
tip; the separately skinned gilza is the spent case. A native loading-hand
reference seeded the fitted pinch. Exact C++ hand posing agrees within1.6µm,
with zero tested hand/cartridge triangle intersections. Preview inspected.
Drop mass/bounds use exact native triangles. Geometry buffers are copied once
per native asset/lifetime, not read back in production. The protected equipment
camera and existing opaque/stereo/depth path are reused. No new cameras,
render surfaces, physics queries, per-frame searches or production diagnostics.
The geometry GPU readback attempt returned no frame and is NOT byte-equality
evidence; new VR replay/shader qualification still needs later acceptance.

Qualified setup: a_revolver26 with the measured small stock, small collimator
and picatinny rail, or absent children. Other attachments and upgraded capacities
retain native reload until qualified. Individual physical loading is an
adaptation of the native bulk animation; it does not replay the whole timed
animation or require a separate cocking action absent from that native reload.
The native closed-gun firing/cylinder animation remains engine-owned.

All70 C++ suites and enabled/disabled Release builds passed; harness excluded.
New tests cover six-round conservation, preserving existing live rounds,
wrong-side receipts, exact fixed hinge pivot, each forgiving socket, fixed bone
isolation, and scaled/rotated cartridge drops. This is an implementation candidate,
not headset acceptance. Opening/reach, visible cartridge grasp/materials, insertion,
closing, automatic empty behavior, switching, collisions and regression of other
guns remain PENDING Dustin's later test. No private VR acceptance loop was run.

Installed in BOTH Steam and isolated Legacy: DLL
b73645fcff53551d79b963bb3b637a0ef24891772cf3eb155ba1e8d59efbcfa4;
PDB a38aa54fccbb7a7eb4f03a8c2dc2956eff599c2caf86e9c27a1140bc4af4314e.
Launcher pin matches and manual_reload=1. No new installation assets. All63
unaffected protected files and46 prior assets/settings match. MR43 recovery:
before-mr44-install/manifest.json; mr44-seal.json and mr44-installed.json identify
the exact candidate. All earlier recoveries remain. Owned flat Metro3828 and
supervisor36520 are closed; private runtime remains closed; KAT was never suspended.
Continue remaining weapons without simulator loops; no user action is needed yet.

Evidence under N7: revolver-native-measurement.json (partial), native empty
samples under ../manual-reload-prototype-20261027/revolver-native-empty.jsonl,
revolver-geometry-study.json, revolver-native-attachments.json,
revolver-native-transfer3/4.jsonl in the same private-probe folder,
revolver-native-auto-result.json and native-auto-trace.jsonl,
revolver-bullet-grip-fit/verification/preview and revolver-bullet-mass.json.
The study's earlier constrained-to-Z=0 pivot fit has a0.756mm residual and is
superseded by the actual measured joint pivot with Z=.03914706; do not use the
old constrained fit as production validation.

Private instrumentation caution: multiple separate Frida scripts on the same
HUD entry produced enters without leaves. Removing/reinstalling the sole listener
restored balanced callbacks. The native idle command measurements used that sole
listener. Do not mistake this observer interaction for a production game bug or
resume simulator debugging. Keep future native HUD observers consolidated.

## MR43 Duplet candidate installed — newest

MR43 includes MR42 Bastard and adds the standard two-barrel Duplet. Grip the
barrel/foreend to open it, take individual shells from the calibrated pouch,
bring each within6cm/60degrees of an empty barrel, then close the gun to fire.
Insertion picks the nearest eligible barrel; cylindrical roll is unrestricted.
Unfired rounds stay in their chambers. Opening hides spent cases. Both native
single- and double-barrel fire actions are guarded while the mechanism is open.
Fresh held shells use a fitted natural left-hand grasp and frozen native material
and geometry; dropping is harmless/cosmetic, five seconds, with no ammo mutation.
There is no new reload audio or spawned spent-case prop in this candidate.

Native measurements: 468 animation samples, exact27-bone root/three opaque draw
parts, native shell vertex/index byte equality, mechanical hinge pivot fit below
0.4micrometres, and positive per-side load commands while idle. Partial refill and
two separate empty-gun insertions each consumed one reserve shell, gained one
live shell in the selected barrel and preserved the other barrel. The physical
hinge follows the native dominant X axis and pivot; it does not reproduce all
authored animation wobble. Native stop is approximately106.6degrees. The shell
grip uses the native partial-reload grasp as a seed, exact posed hand fitting,
and zero tested hand/shell intersections. These measurements do not prove VR feel.

Native transfer2F3530 runs only in the qualified owner's HUD return, checks exact
owner/expected ammo, claims each sequence once, and acknowledges conservation.
Ownership checks include active player/equipment, weapon class/configuration,
HUD receiver/resource, engine lifetime, recenter and view generations. Automatic
reload is intercepted only for that qualified player gun. Unknown/four-barrel
configurations retain native reload. Measured attachments are the native full
and small stocks; other barrel upgrades still need native measurement.

Rendering reuses the established opaque/stereo pass and protected equipment
camera. Native GPU geometry is acquired once per asset/lifetime; no extra camera,
render surface or physics query was introduced. Open-barrel collision uses the
existing gun query with the modified native skin. Closed/unmodified palettes and
unrelated gun routes remain on their existing path. The new dropped-shell mass
properties come from exact native triangles. Existing magazine defaults retain
their previous results in the regression suite.

All70 C++ suites and enabled/disabled Release builds pass; harness excluded.
Final source guard/material-lifetime review was rebuilt successfully. Native
idle transfers are measured; physical VR opening/insertion/closing, visual feel,
automatic empty behavior, switches, collisions, drops and unrelated headset
regression checks are PENDING Dustin's later test. No simulator acceptance was
attempted, per his instruction. The unsuccessful Revolver selection fixture did
not supply any native reload evidence; no Revolver feature is claimed.

Installed DLL a2c09bde1ae437f975cdf761780816e0f7d570d90c86fe65030e38022a902d9c;
PDB01e81901107c59dfc75d8203c5200b64a6afff6f10ce8a79d3a50b08482c9f51.
Both installations match and manual_reload=1; launcher pin matches. No new Duplet
installation assets are required. All63 unaffected protected files and46 prior
assets/settings match. MR42 recovery: before-mr43-install/manifest.json; exact
seal/install: mr43-seal.json and mr43-installed.json. Older MR41/MR39 recoveries
remain. All owned games, helpers and private runtime are closed; KAT was never
suspended. Preserve normal runtime selection and any later user test session.

Primary receipts under N7: duplet-native-measurement.json,
duplet-native-transfer-qualification.json, duplet-native-attachments.json,
duplet-gpu-geometry-verification.json, duplet-shell-grip-verification-v2.json,
duplet-shell-mass.json, cpp-tests-duplet-final.log and
build-mr43-final-enabled-result.json. Continue remaining weapons offline/native.

## Measured Bastard foundation

- Exact native table A41B90 and transfer 2E62C0; shared native request/accounting
  adapter. The 42-bone integrated magazine is bone5, cartridges6–35, root37,
  bolt41. Spring36 stays with the receiver.
- All31 cartridge-count poses captured from the native game with ammo unchanged
  and the original visual count restored. Local asset generator:
  `Tools/prepare_reload_strip.py`. Generated game-derived data stays local.
- Magazine grip starts from the native right-hand insertion grasp, converted to
  the established left-hand reference and fitted against the actual hand and
  strip geometry. Final v2 has zero tested triangle intersections; the exact C++
  pose agrees with the analysis to 2.5 micrometres. The preview was inspected.
  This is geometry evidence, not final in-game visual acceptance.
- Two native empty-reload captures measured a 44.35–44.37mm charging stroke,
  nearly straight along local -Z, and a 227–231ms return with native rebound.
- Integrated candidate retains free carry, 6cm/60° snap, leave-area rearming,
  reserve accounting and the five-second cosmetic SDK drop. Per-family replay,
  collision bounds, pouch orientation, and mass properties use measured geometry.
- All69 C++ suites and enabled/disabled Release builds passed. Production build
  excludes the harness and external diagnostic observers.

Sealed internal DLL:
`6d39426f7cbfcaa73ed2510fe00e2d69e213fa737634203286f5a43933e840ff`.
PDB: `6635a6e47a2d02e4a7fd4afd289b101a98fec8308d22e4c7c17ba36de972ec22`.
`candidate-seal.json` identifies the files. Source has not changed since that build.

## Runtime fixture work and limits

Initial simulator runs did not qualify a reload. They spent time in startup,
loading and a weapon-raising transition. A narrow read of the current equipment
records was incorrectly interpreted as missing weapons; the full item array did
contain the Bastard. Do not repeat that inference. A `.player`-as-autosave trial
was restored; the original cloned autosave is again SHA256
`fcd59e4fd4ac6db7e53a9c02f5b01bb3a68b546f681e89f2911254b0d87b0a9c`.

An exact private MR39 comparison showed the same initial selection delay. Its
native Bastard eventually reached idle. Native firing consumed two rounds,
then ordinary reload changed `(27,1,48)` to `(30,1,45)`, conserving ammo.
Records: `baseline-bastard-ready.json`, `baseline-selected.json` and the IPC
observer logs under `Builds/manual-reload-prototype-20261027`. Native item array
and menu/restriction flags distinguish main-menu/loading actors from gameplay.
Private native selection uses the already-qualified equipment commit at502E00;
it changes only a pending request, never fabricates an active weapon state.
This does not prove ordinary wheel input in every state.

The root of the initial transition delay is not established. Current controller
test pose uses right pitch1.127482697rad, calculated from the existing controller
aim-axis tilt, rather than changing calibration. Do not call that a proven fix.
The baseline firing/reload test succeeded with this pose. Some scene captures
still look high and omit most of the weapon; final rendering must be inspected.
Effective native quality1 was read directly; d3dx.ini and all six ShaderFixes
match Steam. The root user.cfg's stale quality3 is not the active setting.

The recorded-display request was rejected because its private driver's registry
path gate compares exact backslash spelling; the runtime was started with a
forward-slash override. No public runtime settings were changed. Current private
projection is symmetric, not a physical-headset parity claim.

## Candidate3 runtime results and automatic-reload failure

The candidate recognized Bastard42 and all three native palette parts in both
eyes; captured replay assets report attempted7/ready7. Free original-magazine
pickup, arbitrary carry/rotation and forgiving reseating passed. `(29,1,48)`
became `(0,1,77)` when detached, then `(29,1,48)` on original reseating. The
cosmetic drop was observed falling and subsequently absent. Pouch pickup created
a fresh unit30 with all30 cartridge palette slots active; reseating produced
`(30,1,47)` and returned directly to Ready, correctly retaining its chamber.

Actual VR hand/magazine images are `bastard-held-original-{0,1}.dds` and
`bastard-held-fresh-{0,1}.dds`; their left-eye PNG previews were inspected. These
show a natural end grasp and visible native cartridges. Earlier captures named
`candidate3-*`/`baseline-*` through `sCompositorTexture` read a fallback surface,
not the high-resolution final eye. Their high-looking/mostly absent gun images
are NOT evidence of the submitted view. `bastard-final-eye-capture.js` instead
captures the actual texture returned by PrepareSubmissionTexture. DDS is native
half-float (legacy FourCC113); `view-final-dds.py` produces an sRGB preview.

One repeat grab after seating was blocked, then passed after neutral outside
and restarting the finite controller helper. Its root is not established; do not
claim every repeat-grab/input path verified. All equipment-owned flags sampled
were neutral; readiness/appearance identity and native tick age were valid.

Firing the magazine empty FAILED manual arbitration: after31 shots the native
Bastard entered state49 and automatically refilled `(29,1,17)`, instead of
leaving `(0,0,47)`. No ammo duplication was observed, but this blocks acceptance.
`candidate3-empty-fired.json` and `candidate3-auto-reload-failure.json` retain it.
Do not install the candidate in Steam or call cocking verified. Private Legacy
was immediately restored to exact MR39 DLL/PDB before further investigation.
No C++ adjustment has been made from this failure yet.

Next discriminator: trace native Auto2B88C0, Request2BAF00 and Input2E6230 around
the last shot on MR39. Private `bastard-auto-trace.js` records depth, state,
arguments and native call stacks, with bounded sampling. Establish whether the
Bastard uses a different request path or loses the existing eligibility lease
during firing before changing production code.

## MR42 installed candidate, simulator work remains stopped (newest)

All69 C++ suites pass and both enabled/disabled Release builds pass, harness
excluded. Final automatic ownership compares the complete qualified render
owner and current native availability; it no longer depends on the age of the
latest physical-presentation draw. Physical grabbing/seating retains fresh
pose, contents, idle and presentation checks. The measured Auto2 requests had
the same render owner but receipts8/13frames old, which the old fast eligibility
rejected. No rendering change was made in this final policy.

MR42 Bastard candidate is installed/enabled in BOTH Steam and isolated Legacy:
DLL `11fc1c5f8488d7fcbae6d6a3b426120daf5382108251c73da028559d96d68b73`,
PDB `40f3595f79131654d2c9a22db326ebbd5bf72c2220a034f8294f35c7444a680e`.
Two native-derived Bastard assets are installed and launcher pin matches.
Reversible recovery: ignored `before-bastard-final-install/manifest.json`;
sealed source build and installation receipt: `bastard-final-seal.json` and
`bastard-final-installed.json`. All63 unaffected protected files and44 previous
assets/settings match. Saves/calibration/runtime selection were untouched.
No Metro or runtime was launched for this installation.

This is an implementation candidate, NOT completed headset acceptance. Earlier
pickup/carry/drop/fresh cartridge/seating flows were runtime inspected, but the
FINAL automatic ownership policy and empty charging sequence are unverified
in-game. Kalash automatic-reload regression also needs later acceptance because
the ownership guard is shared. Dustin explicitly says he will verify later;
do not resume simulator acceptance loops. Continue remaining-gun native work.

## Simulator work stopped at Dustin's direction

Dustin explicitly objects to further simulator troubleshooting and will perform
headset verification later. Stop simulator acceptance loops and continue native
measurements, implementation and automated checks. Do not treat partial work as
a finished gun. At his status question, zero additional guns were complete.

Auto1 still failed the empty-fire test. It was withdrawn immediately and private
MR39 restored. Auto2 used the same binary for a further measurement, with no new
C++ adjustment. Native request had exact owner/type, fresh16ms native state,
valid rendering identity, ContentsReady=true and blocked=false, but renderFrame
was8 and13 frames old. AutomaticAllowed wasfalse for the first request andtrue
for the second, while fastEligible remained0. Evidence:
`bastard-auto2-qualified-trace.json` and `bastard-auto2-frames-trace.json`.
Thus separating idle permission alone was insufficient; the one-frame draw
freshness rule also releases automatic ownership during firing. Physical
interactions still need fresh draw data; automatic ownership needs its verified
same-owner render identity rather than a per-frame hand/contents receipt.

A subsequent diagnostic failed its strict arming precondition; its following
input schedule was invalid and must not be interpreted as a qualified trace.
The simulator later had both equipment hand-valid flagsfalse while its helper
was alive. This is an unresolved fixture limitation, not proof of a physical
headset defect. Do not spend more time fixing that simulator under this task.

Private stock writer was used only in the cloned test world for another trace;
original reserve0 was restored with native acknowledgement0 before teardown.
Game38696/helper3368 are CLOSED, neutral=1 in auto2-controller.out. Owned
private SteamVR34988/17696/38688 was closed gracefully through its own status
window. No KAT process was suspended. Private DLL/PDB are exact MR39 again;
Steam is exact MR41. `simulator-stop-preservation.json` verifies all67 protected
files match, including saves, configs and Steam build. Earlier active fixtures
below are historical. Revised auto-policy remains WIP and is not installed.

## Prior automatic ownership investigation (historical)

Candidate4 trace was INVALID: attaching native Auto/Request/Input hooks before
the mod initialized changed the bytes used by its signature check. Measured
installed=false/attempted=true. That run was discarded and MR39 restored before
the next trial. Do not load native interceptors until `readiness.adapter` reports
installed=true. The trace generator now rejects early attachment and rejects
arming without qualified fast ownership. Native selectors also wait for adapter
installation. Early read-only metadata and C++ palette probes are safe here.

Candidate5 was correctly initialized before native tracing. It had native/input/
render readiness true and exact Bastard42 before arming. Its last-shot Request,
inside native Auto at state5, measured fast valid1, exact same weapon, tick age16ms,
renderReady=true, nativeAllowed=true, nativeQuiet=false, inputAllowed=false,
fastEligible0. This proves the idle-only interaction gate dropped automatic
ownership during firing. Evidence: `bastard-candidate5-auto-trace.json`, control
`candidate5-qualified.json`, and the independent uninstrumented candidate3 failure.
Baseline2 stacks confirm the same native path; its early observers prevented the
Kalash-only adapter installation, so that baseline is evidence for native Bastard
execution, not a healthy Kalash/manual-reload comparison.

Candidate5 game38260/helper5392 are CLOSED, neutral receipt in
candidate-controller10.out. MR39 was restored and hash-checked before editing.
Source recovery is `before-auto-policy`. The revised code separates shared
automaticAllowed from inputAllowed. Only otherwise-qualified Ready guns firing
in native5/6 gain the extra automatic window. Magazine manipulation remains
idle-gated; all tracking/menu/native-owner/feature/visual guards are retained.
No render path was changed. All69 suites and enabled/disabled Release passed.

Revised DLL SHA256 `007e018985fdccc571d11bbe03862b0ed821e4a27ff424d833607aa5ad474a05`;
PDB `e413ed89101ad6c254d43277901a0f3b5b2a78649514e84c158278c2501f9617`.
Seal: `auto-policy-seal.json`; PDB metadata `auto-policy-symbols.json`.
This revised candidate is installed privately for runtime verification, NOT Steam.
The current IPC is `control-bastard-auto1-20261103`; active-fixture.json supplies
the paths used by both control.py and move-hand.py. Auto1 launcher/config outputs
are `auto1-launcher.json`, `auto-game1.*`. Read its session.json for the new PID.
Generated probes begin `bastard-auto-` and use the NEW PDB. Do not load old
candidate/old MR39 PDB observers into this DLL. No native trace is armed.

Next: verify empty firing leaves native `(0,0,reserve)` instead of state49, then
remove/drop/pouch/seat and short/full charging pulls, both-eye geometry, further
input/weapon-switch controls and Kalash regression before any Steam installation.

## Prior native Auto trace (historical)

MR39 native baseline2 confirms the Bastard uses common Auto2B88C0 → Request2BAF00,
depth1, reason0, while current/target/pending are5 and ammo is `(0,0,48)`.
It then requests49 and refills. Native stacks are in `bastard-baseline-auto-trace.json`.
The candidate's volatile eligibility at this point still needs measurement before
an implementation change. No production C++ change has been made for the failure.

Baseline2's raising transition completed immediately after a real client-area
click through Sky. The preceding foreground/restore operations alone had not
completed it. Use the observed main Metro window and click once after gameplay
loads instead of waiting/retrying selection for minutes. This is fixture input
activation, not a demonstrated production fix. The owned selector now waits for
the active player's own gun HUD return (`bastard-native-select-owned.js`).

Baseline2 Metro18160/helper8804 are closed; neutral is recorded. Unchanged
candidate4 was installed solely to measure volatile eligibility during its known
failure: game41120, launcher7812, helper29732 (`candidate-controller9.*`).
CLI targets `control-bastard-candidate4-20261103`, launcher config
`candidate4-launcher.json`, output `candidate-game6.*`. Auto trace is loaded but
NOT armed. It adds fast owner/eligibility/tick age and native/input readiness to
the same bounded native stacks. Only arm after native Bastard reaches idle.
Native startup is transitioning into gameplay; null player reads while loading
are not reload failures. Steam remains exact MR41, private runtime unchanged.

## Prior continuation (historical)

Private Legacy is MR39 again; Steam remains MR41. Candidate3's owned game39768
and helper2004 are CLOSED, neutral receipt in candidate-controller8.out.
New baseline2 launcher40280 is starting; config `baseline2-launcher.json`,
logs `baseline-game2.*`, new IPC `control-bastard-baseline2-20261103`.
CLI control.py now targets baseline2. Read its session.json for the new game PID.
The runtime is still the same owned private runtime; KAT was not suspended.
Do not use candidate PDB offsets in this baseline. baseline-symbols.json and
bastard-baseline-eyecap.js match MR39; native equipment/ammo/selector probes are
executable-qualified and reusable. The auto trace should be armed only after
selecting the Bastard and reaching native idle.

The following candidate3 launch details are historical:

Private candidate3 is installed again, with original cloned autosave verified.
Owned Metro39768, launcher7812, controller helper15920. Private runtime remains
the owned vrserver34988, compositor17696, monitor38688. Preserve any newer user
session. CLI: `python Builds/reload-expansion-20261103/control.py ...` targets
`control-bastard-candidate3-20261103`; session token is in its session.json.
Candidate launcher: `candidate3-launcher.json`; outputs `candidate-game5.*`.
Controller output `candidate-controller6.*`, command file `candidate.pose`.
The helper has a ten-minute lifetime; verify LIVE POSE READY and its process
before sending inputs. Neutralize via token10=1 and wait for neutral=1 at teardown.

Native startup usually needs separate confirm edges for title, menu, then Continue;
do not assume an intended input already loaded gameplay. Inspect menu flags,
item identities and screenshots. A new shared-agent launch requires a new IPC
directory; existing directories are intentionally not overwritten. Wait for the
old Metro to disappear before launching the next copy. Choose No at safe-mode
prompts so native quality remains unchanged.

Next: qualify candidate pickup/carry/drop, native cartridge replay and both-eye
hand contact, seating, chamber-dependent cocking and ammo conservation, then
Kalash regression, before a verified Steam installation and further gun families.

## November4 MR54 � Hellbreath carrier reload

Eleven implementations are installed/enabled, including the newly discovered
normal-mode Church Hellbreath. See HELLBREATH_NATIVE_FOUNDATION_2026-11-04.md.
Native partial/empty reload,15-round carrier geometry, all16 count poses, conserved
paired stock transfer and charge preservation are measured. Physical crank was
measured but is not implemented.78 suites and both Release configurations plus
headless rendering checks pass. VR acceptance remains for Dustin later. MR53 is
backed up. Five provisional entries remain: Bigun/AKSU/flame/Saiga/RPK, plus
capacity variants including a measured45-round Kalash. Native fixtures closed.

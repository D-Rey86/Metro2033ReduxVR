# Filter model selection — 2026-09-28

User requested a Blender candidate comparison before choosing the next physical
equipment model. No filter implementation or game installation changes made.

Searched content.vfx model paths for filter/filtr. Found two standalone assets:
1. dynamic/hud/weapon/att/att_filtr.model — first-person round mask filter,
   433 vertices / 476 triangles across two materials; act/act_gasmask texture.
2. dynamic/objects/equipment/attaches/chr_soldier_gasmask_filter.model — larger
   soldier cylindrical filter with mounting straps, 769 vertices / 650 triangles;
   act34/act34_chr_soldier_ataches texture.

Private local comparison:
C:/Projects/Metro2033ReduxVR/Builds/filter-asset-inventory-20260928/Filter_Comparison.blend
Build script, extracted original models/textures, import report and preview are
in the same directory. Reused the existing Metro importer and bounded in-memory
skeleton metadata omission; all original geometry/UV/material chunks preserved.
Blender import/render succeeded; preview visually inspected; textures packed.
Coordinate conversion is for inspection only, as in the mask comparison. Runtime
scale/basis still need auditing after selection. Blender opened for user review.
Await the user's selected candidate before implementing the physical filter.

## Selected and implemented: first-person att_filtr

User selected candidate 01. Both original LOD0 submeshes preserved: 42 vertices /
120 indices (fresnel_env rim) and 391 / 1308 (weapon body), rigid bone zero,
weights 255. Native audit under private filter asset inventory. Exact decoded
aggregate bounds use native VS scale 3/8192; centre (-.00018310546875,
-.00018310546875,.05145263671875). No Blender transforms baked into runtime assets.

Candidate 01 uses two private opaque native material-adapter passes, original
act_gasmask albedo/bump atlas, private identity palettes and isolated D3D state.
Shaders approximate the original filter's two material types with the existing
working opaque adapter; native exact material matching is not claimed. Appearance
requires headset acceptance. Reuses registered stereo surfaces, scene lifecycle,
shared camera/environment inputs, measured foreground depth and rendered hand
attachment. Two draws per eye while visible; no new camera, readback, per-frame
resource allocation or diagnostics. Mask/charger rendering implementation unchanged.

Chest mount is a UX starting position: body local (-.15,-.25,+.10) metres. Grabs
require rendered palm contact with exact aggregate bounds plus 2.5 cm tolerance.
Filter pickup requires native mask worn, as did the previous virtual gesture.
Retains the pickup offset, mouth bounds, minimum 6 cm rise and 20-degree twist.
Reuses current shared controller/head/body snapshot, without another device lookup.
Queues the existing native replacement action once; game's inventory/timer remain
authoritative. Completed filter hides until grip release; released filter returns
to chest. Menu, controller loss, player/epoch change, mask removal and higher-priority
charger/mask ownership cancel the grab. Asset failure retains old virtual gesture.

Release build passed. GPU asset creation/state isolation: 295 checks each WARP and
hardware. 34 checks exercise the actual input implementation with controlled pose
and contact inputs: pickup, mouth/twist, one-shot, release, no contact, blocking,
menu, epoch, unknown mask and unworn mask. Contact algorithm itself reused unchanged.
Stripping added integration blocks reproduced the preceding VRPose.cpp and charger
coordinator exactly (ignoring an extra blank line). Existing mask assets untouched.

Installed candidate/receipt/rollback: Builds/filter-implementation-20260928/candidate-01.
Baseline is the accepted damage-aware mask DLL 154F06824263471666560AAB4EBE1D08F19E4D712AD47A88A52A255A5A78E4B5
with hole-free cracked texture. No saves, SteamVR settings, INI or game archives
changed. Headset appearance/input/native replacement and frame-time impact remain
unverified. User test: wear mask, grab visible left-chest filter, raise to mouth,
twist 20 degrees, release; check timer and normal mask/charger operation.

## User acceptance

User confirmed the filter looks right, including hand overlap after rechecking.
Current accepted DLL SHA256: 0FF27CAA8EA1E14860C27D50E0A9A4B3BAE1830F8E24C2010F53673E91CCFC9D.
No depth correction was made. Automated checks above plus user visual/interaction
acceptance do not establish measured frame times or all-headset/GPU compatibility.

## Input refinement candidate — 2026-09-29

User reports inconsistent mouth/twist activation, usually reaching mouth before
twisting, and wants both insertion-while-twisting and twist-after-insertion supported.
Also requested a modest outward extension of the chest pickup area.

Reproduced in actual input implementation tests before changing production code:
equal25-degree head/hand yaw cancels the old head-relative rotation; a6cm pickup
offset can put the filter inside the mouth volume while its controller is outside;
2.5cm downward drift after entry prevents completion; outward contact at12cm fails.
All four cases fail the accepted implementation and pass the candidate. These are
code-level reproductions, not a recorded trace of the user's particular movement.

Candidate uses the held filter attachment anchor for mouth contact and tracking-space
controller rotation for twisting. The original mouth volume and20-degree threshold
remain. A5cm approach/retention band arms rotation before mouth entry and preserves
entry during minor positional drift. Completion requires actual inner-volume entry;
leaving the outer band resets twist progress. The entering frame's rotation is
included for simultaneous insertion/turn. Six-centimetre rise uses item tracking Y
instead of a moving head-relative height. Recenter/device changes cancel ownership.
Pickup's positive body-forward bound extends5cm in tracking metres; inward/lateral
bounds, visual mount, model and retained grip transform are unchanged.

83 actual input checks pass, covering old behavior, both twist directions, approach
twisting, same-frame crossing, grip offset, head-only motion rejection, away-from-mouth
rejection, drift retention, outward/inward pickup limits, recenter and tracking loss.
Healing163/227 checks pass and its source remains byte-identical to candidate12.
Release build/binary audit passed; no new device queries, allocations, physics,
logging, renderer work or native action changes. One small attachment transform
is evaluated while carrying using the existing shared pose. No hardware-specific API.
User-accepted candidate13 injection audio files verified unchanged by hash.

Installed DLL `8F1852C6EB163CCA4A497E0EE4E4A8A00D57BDBAB873AA2249C1FD83F6716DCE`.
Package/receipt/previous DLL+PDB: `Builds/filter-refinement-20260929`.
Previous DLL `9EBEDDECBA1E4643C51747AAED851ACC52A96658547857F1CE244947B649B87F`.
User accepted this input refinement ("That works.") on 2026-09-29. No game launch was needed for
the controlled input reproductions; no claim of measured runtime frame times.
If the candidate fails, restore baseline.dll/baseline.pdb before another adjustment.


## Curved inventory-time readout candidate � 2026-09-29

User requested total filter time on the upper cylindrical surface, following the
filter between chest and hand. Installed DLL SHA256:
`A9FD80DFCDD5D74A09153D5728097B6AB975928334F3BE12FCCFC53D028B11B2`.
Package, source snapshot, receipt and accepted baseline: `Builds/filter-time-20260929`.

Evidence: native player getter +1108 -> 1DB810 -> equipment +180 (4F8BA0)
adds reserve count to active count. Reserve item cache +78 (type 8) getter
1EA334 rounds item+250 with +0.5; active getter 4F8BE0 rounds mask+44C only
when mask+454 > 0. Replacement3415E0 transfers seconds between those fields.
Read-only live verification: reserve828, active98.804878, capacity300 -> 927
seconds (15:27). Production uses guarded cache reads, no native calls/scans.
Private equipment-menu captures did not expose the menu; no screenshot-based
claim of menu agreement. Native calculation and live fields are verified.

Readout modifies the private albedo already sampled by both native filter passes.
Exact original UVs wrap it around the crown; no new mesh, draw, camera or surface.
Consequently the same final rendered-hand/chest transform and depth apply to digits.
Optional timer-albedo.rgba is original1024x1024 albedo decoded to RGBA; missing or
invalid file retains the accepted static filter. Native DDS/model/bump unchanged.
Digits face the wearer, opposite the existing yellow inscription. Blender preview
uses exact native vertices/UVs, reflects nativeZ into right-handed Blender and
explicitly preserves native +Y up. It is a studio placement preview, not game lighting.

Only changed integer seconds trigger paint/dirty-mip uploads. CPU pixel arrays,
GPU texture and view are cached; no per-frame allocations, formatting, diagnostics,
object searches or extra GPU draws. Dirty area64x256 plus its mip footprints;
full11-level mip chain tested by GPU readback against CPU downsampling. This adds
about5.33MiB each CPU/GPU storage, with the two original private albedo copies
unneeded. No vendor-specific API. Actual frame-time/headset acceptance unmeasured.
Unknown/unsupported values show --:-- rather than stale time (MM:SS range0..5999).

Release build and14-name audit pass.22 time/guard/paint tests and83 actual input
checks pass;388 GPU/resource/state/mip checks pass on WARP and NVIDIA hardware.
Initial missing-recipe test used the wrong fixture (contained recipe0); correct
empty fixture passed. No failed runtime timer candidate was installed. Healing,
mask, charger, audio and native filter replacement were not edited. Normal SteamVR
restored; Metro closed. Remaining user check: chest readability, held readability,
countdown/pickup/replacement updates and ordinary filter interaction in headset.
Rollback with Metro closed: copy baseline/d3d11.dll and baseline/d3d11.pdb from
this package to game root. Baseline ignores the additional timer asset.

### 2026-09-29 — User-accepted filter timer; half-size refinement
User confirmed original curved timer works well. Scaled digits and backing to50%
width and height about the accepted centre, with shared pixel-edge rounding.
Measured texture bounds42x144 ->21x72; centre differs by at most half a texel.
Only FilterTime.h paint rectangle rasterization changed; data, interaction,
attachment, texture update and render paths unchanged.22 existing checks, release
build/audit and exact-mesh Blender placement preview pass. Headset size preference
not yet confirmed. Installed DLL 599E0A1F92B7DF827E206475A6169BB72E50CA29F975C30B0D684B19072169BF.
Rollback/source/receipt: Builds/filter-time-half-size-20260929 (baseline is the
user-accepted A9FD80DFCDD5D74A09153D5728097B6AB975928334F3BE12FCCFC53D028B11B2).
Metro was closed; no game or SteamVR launch was required.

User accepted half-size filter timer on2026-09-29: 'That works.' Subsequent syringe placement change retains it.

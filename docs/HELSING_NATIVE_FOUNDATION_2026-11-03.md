# Helsing native reload foundation

Helsing is implemented and installed in MR53 in Steam and isolated Legacy.
VR appearance, feel and integration acceptance remain pending. Evidence is private
under ignored Builds/reload-expansion-20261103 (N7). Native-only flat tests used
isolated profiles and the exact Legacy executable. No SteamVR, KAT or normal
profile changes were made. Owned games and supervisors are closed.

## Native procedure and accounting

ClassA67EC0 has eight arrows, no chamber and a separate pressure value at BF0.
Both partial and empty reloads remove/replace the complete carrier rooted at
bone16, with arrows8..15 parented to it. A nine-frame reconstruction from the
actual CPU skin/joint trace, aligned to receiver0, shows the carrier leave the
gun and return loaded. This corrects the earlier mistaken interpretation of
the carrier motion as ordinary whole-gun movement and the resulting loose-arrow
proposal. Native safety7 does not require a new cocking sequence.

Native partial7/0/14 to8/0/13 and empty0/0/21 to8/0/13 use states9/49 then10.
Recorded historical quantities vary by fixture; exact original logs remain.
Generic transfer2CF5D0 ignores a requested amount1 and fills the remaining
capacity. EC0=2CF740 has special native unload/clamp behavior. Do not use either
as a generic counted transfer.

The native setter2C0A60(w,count,0), arrow-stock setter1EA2F0(stock,count), and
visibility2CFB90 are measured together. Idle8/0/13 ->0/0/21 ->1/0/20 ->7/0/14
->8/0/13 conserves total and preserves pressure4.0211429596. Arrow stock is
A0FA80, count+18C, getter virtual200=1EA2F8/setter1F8=1EA2F0. A50 is null.
Resolve existing stock through the native equipment lookup with ordinary
descriptor virtualED0; cache by exact owner/configuration, validate cheaply.
The follow-up native contract establishes equipment tableAD7C30, lookupD0=
4F7230 and descriptor=w+B28. Re-resolve existing stock before each transaction.
The earlier speculative stock+43A type29 was not stable (the new fixture reads0)
and is not a qualification field. Getter/setter/class/count are measured.

Native visibility2CFB90 iterates the configuration's ordered bone list8..15,
showing entries i >= capacity-count. A later actual-count measurement validates
all nine masks, CPU skins, unchanged total, and restoration to8/0/15 with
pressure4.94038105. Canonical evidence:
helsing-native-count-visibility-transaction.json and matching R JSONL. The earlier
scoped-getter captures did NOT change visibility: every mask stayed full. They
are rejected for appearance use, including both assets-before-visibility and
assets-before-transaction folders. Do not deploy those earlier pose files.

## Complete geometry and exact hiding

Native body10926/3935 vertices, pump2700/529, detail48/32 and gauge18 have exact
GPU/archive range checks. Body palette is [0,2,5,7,8..16], detail palette [16].
The complete carrier uses2466 body indices plus48 detail indices. Thirty-two
carrier triangles have minor authored weights to other bones. Omitting those
faces or zeroing only carrier bones is not an exact separation.

Dominant-influence classification produces822 complete carrier triangles, with
ZERO triangles crossing between carrier-dominant and receiver-dominant vertices
and ZERO outside triangles with minor carrier influence. The prepared receiver
index buffer degenerates exactly those822 triangles, keeping original order,
count and every other index. It must be bound/restored only for this qualified
native body while detached; preserve original base vertex and use index start0
for the replacement buffer. Replay retains original vertices and full measured
palettes, including minor non-carrier rows, so no vertex transform is guessed.
The48-index part is shared with Shambler by count; dispatch by current exact
owner/profile, never by count alone.

The exact GPU-matched48-index draw uses rigid VS9420C1D720E7C3B8 and colored
PSC60F5D5B4F618297. That VS uses b1/b5 and NO b8: do not invent a skinned upload
for the rigid part. Body10926 uses VS79BA9F1ECFAF0CA1/PS6597099FD3B895DB and
native HS8BF3CC0AC76E07C4/DS5F26ACBF2EE1482C. The rigid instance equals the
body instance times actual GPU body skin16, identity bridge. All88 actual native
body/detail draw groups across idle and reload49/10 agree, max translation error
12.37micrometres, max rotation-element error1.44e-7, no state mismatches.
Independent22ms sampling paired different draw groups; those earlier timing
pairs are superseded by helsing-rigid-groups-proof.json, which has no result-based
exclusions. Preserve native material and the existing protected equipment camera.

Final assets: N7/helsing-carrier-assets. Pose payload FNV ef6dd5e08b6c1829;
model SHA2dbaaa2cca84f32082f5a83fa7f1c3b53eef2e7580c5666322ede1afdaa21cbb.
Body indices FNV fe7d9beeade2e1ee; receiver mask FNV feaa219f4013f5bc.
Manifest contains SHA hashes, native joint-based seating datum, bounds and empty
carrier surface mass properties. Fresh poses include all13 body palette rows
plus detail16, count0..8, with actual native visibility applied. The two rejected
asset sets are retained for provenance, not recovery candidates.

## Natural grip

Fitv3 starts from the measured native right carrier-contact grasp, fits it to
the existing canonical left hand and complete native carrier, and bounds finger
flexion. The preview has palm and all fingers against the carrier. Exact C++
hand posing agrees within1.70micrometres. Every one of2022 hand triangles has a
common separating plane against a convex hull containing every surface at all
nine counts, minimum clearance0.498mm; no unseparated triangle or intersection.
Proof and inspected preview: helsing-carrier-grip-proof-v3.json/png naming uses
helsing-carrier-grip-preview-v3.png. Earlier fitsv1/v2 were not selected.
This is offline geometry proof, not headset appearance/feel acceptance.

## MR53 implementation and verification

MR53 reuses free carrier ownership, five-second harmless cosmetic drops, reserve
accounting, calibrated left-waist pouch,6cm/60degree held snap and escape-before-
resnap for the original carrier. Native reload has no extra bolt cycle. Existing
pressure geometry and the already-qualified2CB9B0 input hook are preserved.
The exact arrow-stock adapter, two-part native material/shader replay and
receiver index masking are integrated, with original index-buffer/format/offset
restored after each eye. Shared48-index captures use actual shader identity as
well as the owned profile. The held carrier freezes its native fill count;
fresh supply uses min(8,reserve). Count-specific centre, bounds, principal inertia
and gather radius include the full loaded arrows. COM rebasing preserves visual
pose, and shape changes reset release-motion history rather than invent velocity.

All77 C++ suites, enabled/disabled Release and headless D3D replay checks pass.
The latter exercise shared replay/pipeline ownership, not a live Metro session.
Both installs match DLL776d4e9302a48151ede0f47f6b44a1f2e147956052cd62c10ca4d7fbb8c397b4,
with35 assets each and manual reload enabled. All63 protected originals and66
prior settings/assets match. MR52 backup: N7/before-mr53-install/manifest.json;
receipts mr53-installed.json and mr53-seal.json. No new camera, render texture,
raycast or production diagnostic. Dustin will verify VR later; pressure
integration and older-gun regression acceptance are also pending. Do not return
to simulator acceptance loops.

Bigun and Ranger-only AKSU were missing from the original checklist. Five
provisional remaining entries are Bigun, AKSU, flamethrower, Saiga and RPK;
the last two still need actual2033 campaign availability qualification. Static
AKSU/RPK meshes reference the native52-bone AK rig, but have distinct geometry;
see ak-variant-static-qualification.json. This alone is not native class/campaign
or GPU shader qualification.

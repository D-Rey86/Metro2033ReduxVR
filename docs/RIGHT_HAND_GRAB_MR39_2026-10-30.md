# MR39 right-hand grabbing across outfits — October 30, 2026

MR37 restored the post-Armory hand's appearance and controller mounting, but
did not supply the contact data required for grabbing. The previous validation
covered appearance, articulation and holstering; it did not qualify the actual
pickup path across outfits. Dustin's report exposed that gap.

## Measured causes and changes

In Frontline, MR37 completed native holstering but produced no right contact
publications: 1,847 physical-hand requests returned no valid right-hand frame.
The 21,762-index post-Armory route was absent from the contact-publication gate,
used the normal outfit's palm rows, and had no matching hand bounds or item grip.
MR38 corrects that gate, uses the measured six-row bone permutation, and reads
the named palm at row 111. Normal and Ranger retain their existing wrapper and
row choices.

The four-outfit audit also reproduced a separate prologue failure. Native
holstering completed, but the heavy outfit continued through its authored
right-hand draw without a tracked free hand or shared contact publication.
MR39 adds the empty-primary route to that exact mesh. It uses the existing
normal finger articulation mapped to the prologue's 18 corresponding named
bones, the measured palm at row 117, and existing controller mounting and sleeve
IK. Both eyes draw the existing right-hand index range. Original instance and
bone bindings are restored before the left-hand route. Scripted and armed
routes keep their native behavior; a missing valid private pose falls back.

The new contact bounds come from actual wrist-clipped native geometry: 1,198
post-Armory vertices and 1,251 prologue vertices, each with 17 bone influences.
The independent asset audit verifies the shipped literals and all weighted
vertices under 256 affine palettes per outfit. Both have zero vertices outside
the bounds, with maximum literal error 5.01e-13. Existing normal/Ranger left and
right bounds controls also pass. Named global-bind equality establishes the
bone correspondence; there are no guessed hand offsets.

These changes reuse existing hand render resources and shared interaction data.
They add no camera, render texture, physics query, hierarchy search, input-device
enumeration or production diagnostics. The added bounds work uses fixed loops
and the palette already read by this path. No cross-vendor frame-time measurement
or physical-headset comfort claim is made.

## Verification

All 69 C++ suites pass. Release x64 builds with manual reload enabled and disabled
both pass; the installed enabled build excludes the test harness. Tests cover
bone mapping, aliasing, palette bounds and preservation, anatomical grip, contact
bounds, and the existing interaction controls.

Private runtime testing uses the Steam installation's exact final MR39 DLL,
cloned Legacy saves, Null HMD and simulator controllers. Input-helper readiness,
native holster state, the actual mesh family, contact publication, and held/release
ownership are observed rather than inferred from the hand's appearance.

| Outfit / save | Actual acquisition and release |
| --- | --- |
| Normal / Dead City | Mask, worn-mask filter, syringe, grenade, melee knife pass |
| Post-Armory / Frontline | Mask, worn-mask filter, syringe, grenade, melee knife pass |
| Ranger / Cave checkpoint | Mask, worn-mask filter, syringe, grenade, melee knife pass |
| Prologue heavy / fresh Legacy New Game | Mask, worn-mask filter and melee knife pass |

The prologue checkpoint's native healing count and all four throwable counts
are zero. Their unavailable acquisition was checked against those native counts;
positive syringe/grenade acquisition in that outfit is not claimed. No inventory
was injected. Both-eye prologue captures show the free hand; 30 settled samples
each with controls open and closed show zero anatomical grip displacement and a
maximum controller-mount error of 2.90e-8 m. Prologue draw/reholster recovery and
Frontline and Ranger draw/reholster recovery pass.

These are outfit-specific simulator checks at the recorded checkpoints, not a
complete playthrough of every scripted state. Physical-headset acceptance of
MR39 remains pending. The separate Alt-Tab regression remains open. This work
qualifies right-hand pickup/release; it does not qualify every syringe-injection
target or every other equipment action throughout the campaign.

## Installation and recovery

MR39 DLL SHA256:
`8766b39bc4bc09c04c9689a2061c9d713c449cf55f343abaf07f7566ff8347fa`

PDB SHA256:
`20761d2426c9fab3dca215d6b71f981c2b63acab1ce08b763e48bb3f4e05b9db`

The enabled build is installed in ordinary Steam (primary) and isolated Legacy;
the isolated launcher pin matches. Settings and manual-reload assets are retained.
Ignored `Builds/right-hand-grab-20261030/before` preserves both MR37 installations
and settings; `before-mr39` and `mr38-final` preserve MR38. The sealed final build
is `mr39-final`; the disabled-build directory is never an installation source.

Evidence, final checks and captures are under ignored
`Builds/right-hand-grab-20261030`. `preservation.json` is the fresh pre-investigation
manifest of original profile/runtime files. All 33 hashes match after cleanup;
both installed DLL/PDB pairs, calibrated settings and all 20 manual-reload assets
are verified. Helpers ended neutral, observers detached, and owned Metro/SteamVR
processes are closed. `MR39-final-receipt.json` records the final state, with
`final-normal-qualification.json`, `final-armory-qualification.json` and
`final-ranger-qualification.json` recording checks of that exact DLL. No Next-Gen
work or publication was performed.

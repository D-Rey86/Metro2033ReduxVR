# MR38 right-hand grabbing investigation (superseded by MR39)

MR38's Normal, post-Armory and Ranger interaction checks completed successfully.
The same audit found the missing prologue free-hand route; MR39 includes MR38
and that repair. Read [the MR39 completion record](RIGHT_HAND_GRAB_MR39_2026-10-30.md)
for the current installation, final-build results and remaining limits. The
following investigation notes describe the intermediate MR38 state.

Dustin accepted MR37 hand appearance/placement but reported it cannot grab
anything. Prior work did not qualify full interactions across every outfit.
Dustin authorized closing the existing SteamVR session and autonomous private
simulator/game work. Preserve any subsequent user session.

## Reproduced cause

Frontline / post-Armory MR37: completed holster and tracked hand, but zero
right contact publications and zero valid right physical-hand frames in 1,847
consumer requests. The 21,762-index route omitted the shared contact gate,
used normal palette rows for its contact point, and had no outfit-specific
contact bounds or row-111 healing/item grip. MR37 fixed only visible mounting.

MR38 adds the measured six-row permutation to the old palm landmark, admits
post-Armory to shared contact publication, provides native wrist-clipped
influence envelopes, and obtains the item grip from named palm row 111. Existing
normal/Ranger helpers preserve their bool wrappers and paths. The prologue
right-hand route remains under audit; do not claim all outfits qualified yet.

Bounds are measured from 1,198 native vertices, 17 influences. The updated
`Tools/audit_shared_right_hand_bounds.py --armory` independently verifies the
shipped literals against the decoded native mesh, then checks enclosure of every
weighted vertex under 256 random affine palettes. Zero vertices outside bounds;
maximum literal error 5.01e-13. No new GPU readback, physics query, search, camera,
render surface or release diagnostics. No hardware performance claim.

## Build and runtime evidence so far

All 69 C++ suites and Release x64 pass; manual reload enabled, harness excluded.

Frontline/post-Armory actual controller checks pass: mask pickup/wearing/release,
filter pickup/release with mask worn, syringe pickup/release, grenade pickup/
release, melee knife pickup/release. Published contact and physical frames stay
valid. Filter acquisition without a worn mask is intentionally ineligible; its
initial no-pickup result was followed by a successful worn-mask control.

Normal/Dead City archived save: same five categories pass. Trace explicitly
records `12132:0:1` right free-hand draws. An initial filter-position trial with
the mask unworn acquired a throwable according to existing item priority; the
worn-mask filter control passes. No normal route change was needed.

Ranger/Cave subsequently passed the same five categories. The prologue audit
found a separate missing free-hand route, repaired and qualified in MR39.
No physical-headset acceptance is claimed.

## Artifact and preservation

MR38 DLL `1e92aa1d766413b96b26bf51ac8a90450b54556b02cf2bf85ee98f8ae0567866`

PDB `6d6ff2ef6d0004398090b959c2e2fa9ef9d9cd5aa8a735dac69074959fe00bae`

MR38 was installed in Steam primary and isolated Legacy, then superseded by MR39.
Exact MR37
DLL/PDB/settings for both and launcher/source baseline are preserved in ignored
`Builds/right-hand-grab-20261030/before`. The fresh `preservation.json` hashes
original profiles and normal runtime settings before this investigation. All
experiments use private runtime registration and cloned save profiles. No public
publication or Next-Gen work is authorized. `MR38-progress.json` records the
intermediate state; `MR38-three-outfit-qualification.json` records completed MR38
checks. `MR39-final-receipt.json` is the current installation/preservation receipt.

All owned sessions are closed and observers detached; helpers ended neutral.
Fresh process startup may show the native unsuccessful-launch prompt after an
owned forced close; select No (Alt+N) to preserve existing quality settings.
Owned runtime may auto-start Room Setup: close only its newly owned child.
Input helper must log LIVE POSE READY before any input is accepted as a test.
The helper ends after ten minutes; restart with a fresh log/file as needed.

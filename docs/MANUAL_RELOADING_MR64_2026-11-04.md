# MR64 - Frontline VSV, Bastard grasp and break-action controls

MR64 was an intermediate installed candidate and was withdrawn after the focused
VSV runtime check exposed two additional defects. MR63 was restored before MR65.
Read MANUAL_RELOADING_MR65_2026-11-04.md for the final deployed correction. The final
outputs are `Builds/reload-expansion-20261103/mr64-final2-release-enabled` and
`mr64-final2-release-disabled`. Both Release builds and all 85 C++ suites pass.
Shared WARP replay checks pass. Physical/headset acceptance remains unverified.

## Frontline diagnosis and VSV correction

The copied current Frontline save contains Kalash 9+1/0 (initial), VSV 0/0/0 and
Shambler 6/46. Switching moves the equipped inventory record into slot 3; the
MR50 kind/pool mapping already accepts these three classes. Empty VSV still
submits all three native draws, including zero cartridge palettes. Actual
Medium shaders, native class/ABI, collision assets, compact palettes and parent
joins were measured before any production change.

Installed MR63 private VR observations show VSV native/render/collision/profile
qualification passes, with appearance mask 7 but captured-content ready mask 3
and attempted mask 7. The 360-index cartridge-tip part has native HS and DS bound,
patch-list topology 35, but Capture's spec has preserveTessellation false. The
original slot<2 condition excludes this third part. Pass::Capture rejects that
combination before resource acquisition; the incomplete contents receipt blocks
grabbing and R3. The later diagnostic retries return E_INVALIDARG because the
Pass has already attempted acquisition; they are not initial HRESULT evidence.

MR64 maps only VSV slot 2 to the already qualified cartridge tessellation recipe:
HS 8BF3CC0AC76E07C4, DS 5F26ACBF2EE1482C, live DS b1, frozen DS b5/t0/s1.
The existing original shaders, geometry, materials, capture ownership, stereo
replay and foreground-lighting path remain in use. Other families' recipes are
unchanged. No guessed count-only fallback or readiness bypass was added.

Evidence under Builds/reload-expansion-20261103: mr63-vr-vsv-gates.json,
mr64-vsv-frontline-shaders.json, mr64-vsv-native-palette-proof.json. Read-only
PDB observers and the bounded private acquisition retry are diagnostic only.
No diagnostic code or logs were added to the release DLL.

## Bastard held strip

The feed strip is reversed exactly 180 degrees about its measured native Y axis.
Its translation was fitted against all six exact outfit surfaces and the union
of all 31 native fill poses. Source-float separating-plane clearance is at least
0.599961 mm for all 11,517 unique hand triangles; native finger curls are
unchanged. The four-view preview was inspected. This is geometry evidence, not
headset comfort or appearance acceptance. See mr64-bastard-reversal-proof.json.

## Duplet and Revolver

Bare R3 opens the Duplet barrels or Revolver cylinder using recorded native
opening curves (561 ms / 115 ms). Physical opening/closing stays available.
Spent-case hiding, live rounds, reserve accounting and fire blocking retain the
existing native-backed session protocol. Shambler and Bigun do not acquire this
new button behavior.

The requested wrist flick closes the Duplet upward or the Revolver inward,
using the actual native hinge axis transformed into tracking space. Gesture
motion comes from the cached right controller's tracking pose; head motion and
virtual stick turning cannot themselves supply a wrist rotation. A quick motion
in the closing direction followed by braking starts the recorded native closing
curve (212 ms / 88 ms). Starting defaults: 80 ms quiet arming, at least 2.5 rad/s,
14-degree travel, 80-percent axis alignment, at most 220 ms stroke. Wrong-direction
or slow motion, repeated-frame polling, tracking gaps and menus/ownership loss
are rejected. A held incoming shell, pending transfer or physical barrel grab
prevents starting a flick. These gesture thresholds need later headset feel review.

Duplet/Revolver receiver acquisition now reuses a once-per-frame native
world/root/affine calculation without requiring a visible left-hand draw.
NoteHand reuses that result when present. The existing left-hand presentation
still owns physical grabbing/loading. This supports the requested one-handed R3
and wrist controls without fabricating left-hand samples. Quad Duplet uses the
same receiver/hinge and its measured attachment mapping.

Shambler shell unloading and placement are unchanged at Dustin's request. The
bounded baseline turn trace found a shared controller affine and native body/
attachment relative stability within about 48 micrometres. It did not establish
a final GPU/visual fault; investigation stopped when Dustin removed that scope.

## Verification and recovery

- cpp-mr64-third.log: all 85 C++ suites, including both-gun flicks at 8/11/14/20/33
  ms sampling and rejected false gestures, native hinge/transaction regressions,
  R3 edge/blocked-input cases, and all existing reload/hand/throwable tests.
- Both final2 Release builds, manual reload enabled and disabled: pass.
- mr64-native-replay-tests.log: common WARP camera/state/archive/stereo/route/
  texture checks pass. These are not actual Metro or headset visual proof.
- before-mr64-source preserves MR63; before-mr64-install/manifest.json preserves
  installed MR63 and settings. mr64-source-seal.json seals 85 source files;
  mr64-seal.json and mr64-installed.json identify actual deployed outputs.
- 53 existing manual assets per game and calibrated settings are unchanged.
  No new camera, render texture, draw surface, per-frame search, logging or
  physics query. Gesture state and math allocate nothing during updates.

Focused candidate VSV runtime gate verification is recorded separately below.
No commit, push or publication. OpenXR, Next Gen and SteamVR-version work remain
parked. Preserve any later user session and do not start broad acceptance loops.

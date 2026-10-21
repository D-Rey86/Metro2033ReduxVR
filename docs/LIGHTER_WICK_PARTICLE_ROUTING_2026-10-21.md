# Lighter and held-wick particle ownership — C125

Dustin reported that an armed grenade's sparks appeared on the lighter while
the lighter was out. C124 was preserved before this investigation, including
fresh saves, layout, settings and paired binaries under the ignored task folder
`Builds/lighter-wick-render-20261021`.

## Cause and correction

LIVE C124 reproduction: regular grenade in right hand, native lighter in left;
trigger arming moved the sparks visibly to the lighter, leaving a bare wick.
The lighter pivot accepted all six-index E1FDE311 particle draws with PS252F,
C717 or FB0F in the viewmodel pass. These identities are shared by native fuse
sparks, smoke and world fire. IsViewmodelPass was not an ownership discriminator.
The C124 ignition publisher already qualified the actual lighter material, but
the visual pivot ran before that qualification, so it still moved other effects.

Bounded read-only traces captured CB10's normal CPU uploads, instance bytes and
native object matrices, while independently opening/stowing the lighter and
arming a grenade. One CB object is overwritten with several different materials
each frame: caching only the buffer pointer or last frame's material is invalid.

C125 checks the current observed upload before touching pivot anchors, shader
state or ignition publication. The measured lighter materials are:

| Pixel shader | Atlas | Flags | Velocity |
| --- | --- | --- | --- |
| 252FCE3C8790BFBC | .125, 1/3, 8, 18 | 1, .5, 1, 0 | 0, 0, 0, 0 |
| FB0FCA1B2C641F6E | .125, .5, 8, 16 | 0, 1, 0, 0 | 0, 0, 0, 0 |
| FB0FCA1B2C641F6E | .25, .5, 4, 6 | 0, 1, 1, 0 | 0, 0, 0, 0 |

The last is the lighter's observed opening/closing transition. The shared
.25/.25/4/16 spark material, .5/(1/3)/2/6 smoke materials, and world-space
.25/.5/4/6 additive material fall through to the normal native stereo renderer.
The owned held-fuse adapter and exact wick transform are unchanged. No new
placement offsets, grenade gameplay changes or substitute effect were added.

The existing single-buffer CPU upload observer now starts at visual selection
rather than only after the pivot. Unknown/replaced buffers wait for their next
normal upload. Map/Unmap/context-release validity is retained. Classification
uses fixed float comparisons, no readback, per-frame allocation, object search,
physics query, extra camera, render texture or new logging. No GPU performance
benchmark is claimed.

## Verification

Release x64 build, source seal and 36-name development-boundary audit passed.
All 56 C++ suites passed, including 507 ignition/contact/routing checks.
The first broad test invocation encountered the pre-existing MSVC fopen
deprecation in test_hand_arm_skinning; rerunning with the existing compatible
`CL=/D_CRT_SECURE_NO_WARNINGS` setting passed without changing that test.

LIVE C125, Lost Tunnels, fresh private runtime, PID37532:

- Native lighter open in left hand, regular grenade in right, trigger arming.
  Sparks remain on the wick with hands apart and after moving either hand.
  Lighter retains its own flame/glow. The material trace confirms lighter core
  and glow redirected, held fuse and world smoke not redirected.
- The hold/motion record contains 1131 consistent samples, 421 armed samples,
  lighter out throughout, stock unchanged at 3 knives / 2 regular grenades.
  Pause cancellation clears the held item without consuming inventory.
- Contact regression: middle of wick overlaps lighter flame, right trigger
  never pressed. 1028 consistent samples include 84 armed samples. Stock
  remains unchanged after cancellation. The existing C124 interaction works.
- Earlier C125 session lost its idle simulated left role. Those runs demonstrate
  grenade-only placement, not coexistence with the lighter, and are excluded
  from that claim. SDK activity recovery failed; the owned test game was stopped
  after keyboard Escape was ignored, and private SteamVR was closed through its
  window. All 41 protected files were restored before restarting the runtime.
  Fresh roles 1/2 were verified; a safe-mode prompt was answered No. The UI tool
  reported an unusable window after the click, but the dialog had closed and
  Metro continued normally. No driver, normal binding or mod-input fix was made.

Private traces/captures, runtime-results.json and final restore/install receipts
are in the task folder. Native release also ran in the earlier grenade-only
session, but the coexistence test used cancellation deliberately. Other grenade
types share the unchanged native fuse adapter; they were not tested live here.
Physical headset acceptance remains Dustin's check.

Candidate: c125-lighter-particle-routing-01. DLL SHA256
37E26EA80393611B2DCC5BD41B6C84B79B9D8745DC3E9A45514DEC789F04B11A;
PDB50F0F43FF10C902E08296248239ECDBA45FA58245A08318440328AA3BE236916.

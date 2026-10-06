# Gas-mask visual equipment: first direct-asset candidate

## Authority and current status

User selected **02 att_gasmask_01** and authorized direct-asset implementation.
The earlier full-scene acquisition gate is superseded: reuse native material
adapters and the existing charger infrastructure, then make one focused VR check.
Candidate 01 is built with `MetroGasMaskVisual=true`; no frame capture or test
harness is enabled. Runtime appearance and interaction are not yet user-approved.

Approved rollback DLL SHA256:
`1C68F5021CE9124BCE146328CDFA0F26B5A2658CA3E7D77CD925BE9107D08217`.
Matching DLL/PDB and eight relevant source files are preserved under
`Builds/gas-mask-implementation-20260928/baseline/`, with a source/hash manifest.
Branch remains `codex/visual-gestures`; preserve all pre-existing dirty work.

## Static asset evidence

Local-only evidence root:
`C:/Projects/Metro2033ReduxVR/Builds/gas-mask-asset-inventory-20260928/`.
Do not publish extracted game assets or this private research bundle.

Selected archive asset:
`content/meshes/dynamic/objects/equipment/attaches/att_gasmask_01.model`.
SHA256: `08aca6a3c95489f94e8c3481f38d207e8fd0d02b70a263882bb7a528dc51da79`.

`Tools/audit_native_gas_mask_asset.py` independently reads bounded archive chunks,
checks vertex/index payload lengths and index bounds, and writes original packed
streams plus hashes. It preserves shadow index streams separately. It makes no
Blender coordinate conversion, pose change, normal repair, or shader substitution.

Selected LOD0 inventory:

| Part | Vertices | Indices | Archive shader name |
|---|---:|---:|---|
| 0 | 1821 | 5706 | geometry/fresnel_env |
| 1 | 76 | 216 | special/invisible |
| 2–5, each | 76 | 216 | geometry/blended_glass_transp |
| 6 | 76 | 216 | geometry/blended_env_nofade |

Every vertex has full weight on bone byte 0. This supports rigid attachment,
but does not establish the native palette transform, coordinate scale, or draw
schedule. LOD1/2 inline payloads are empty in this asset; do not invent them.
Seven mesh sections do NOT prove seven simultaneous visible runtime passes.

All five referenced texture names and their twelve archive files were extracted
with exact decompressed-size verification; see `selected-texture-dependencies.json`.
The references are act/act_gasmask, act34/act34_maska_d_3, _d_5, _d_8,
and ui/ui_gmaska_glass_04. Native texture formats/bindings remain to be audited.

Normal and broken model formats are versions 22 and 23 respectively. Both pass
strict payload parsing. Vertex/triangle counts agree independently with the
community Blender importer on all fourteen sections. The broken asset has
different vertex bytes for six sections and different material shaders, including
geometry/eye_add. It is not safely modeled as just a normal-mask texture swap.
See `normal-broken-comparison.json` and `broken-native-audit/manifest.json`.

Malformed chunk headers, payload truncation and duplicate chunk IDs are rejected.
These are offline format checks, not native rendering or gameplay verification.

The inspection .blend uses the community importer's 1/2720 position scale and
unanimated coordinates. Do not export that as proven native metres or poses.
Native shader decode/palette must settle coordinate scale before integration.
Its hidden glass layers are an inspection choice, not a game visibility policy.

## Existing runtime seams and missing facts

`UpdateNativeGasMaskGesture` already calls `cplayer:action_gasmask` through the
native action hook. `QueryNativeGasMaskWorn` reads the active equipment slot:
player +0xB70, selector +0x6A0, stride 0x1E0, state +0x118. Only FF/off and
01/worn are accepted; other states remain unknown. Existing native action code
was read, not newly hooked or modified.

The current gesture marks its cached assumption after successful invocation.
A visible replacement must use confirmed native state for presentation and
refusal handling; invocation alone does not establish successful equipping.
Preserve the existing gesture until replacement readiness is established.

Old gas-mask replay is disabled and used the first-person animation prop, not
this selected equipment asset. Do not reactivate it. Charger cold-loading paths
contain exact charger shader/material/palette constants and cannot simply load
mask vertices. Reuse the shared body frame, private resource ownership, registered
stereo outputs, scene invalidation, rendered-hand attachment and measured contact
algorithms; obtain mask-specific material/palette/contact data first.

The inspected historical 3Dmigoto logs and GameReferences draw lists did not
contain a 5706-index candidate. This is limited capture coverage, not proof the
mask never renders. A count alone would not prove asset identity anyway.

## Candidate 01 (supersedes the acquisition plan above)

Files and build/test receipts: `Builds/gas-mask-implementation-20260928/candidate-01/`.
Source-before snapshots preserve all existing work. `source-isolation.json` verifies
that removing the new conditional blocks restores the previous VRPose/coordinator
source and that HackerContext.cpp was not changed for this candidate.

- `Tools/prepare_gas_mask_visual.py` preserves the selected body's and healthy
  lens's packed vertices, widens indices losslessly, and decodes original albedo,
  bump and lens textures. Decoder returns one level per Crunch file; DDS correctly
  advertises only the available 1024/512 levels, not a nonexistent complete chain.
- `NativeGasMaskCachedAsset.h` owns two private passes and uses the existing native
  opaque fresnel and transparent environment shader adapters. Native VS decode
  establishes 3/8192 position and 1/2048 UV scales. Bone zero has an identity palette.
  Existing material constants/pipeline recipes are adapter defaults, not proof of
  the original mask's precise native material parameters. Appearance needs checking.
- `NativeGasMaskRender.inl` reuses registered stereo targets, per-eye camera inputs,
  current environment maps, shared depth range and rendered-hand attachment.
  No new camera/surface, global searches, GPU readback or per-frame diagnostics.
  Adds at most two material draws per eye while carried; hidden while worn.
- `GasMaskVisualInput.inl` replaces the broad waist gesture with the rendered palm
  contacting the selected mask bounds (2.5 cm contact allowance). Cached shared
  body/controller poses maintain the exact pickup offset. Bring it to the face to
  request native equip; grab at the face and pull away to request native removal.
  Presentation follows authoritative native state, including pending/unknown states.
  Releasing returns an unworn mask to the hip. Menus, controller loss, player change
  and scene epochs cancel stale ownership. Charger retains input priority.
- Healthy body and clear lens are the first appearance candidate. The invisible
  helper and damage-overlay variants are excluded. Native protection, timer,
  damage and replacement remain game-owned; carried-model damage visuals are pending.

Validation: release build succeeded; 295 real asset/resource/state-isolation checks
passed independently on hardware D3D11 and WARP. Shared equipment-body, controller
mount, boundary ordering, charger contact and charger input tests passed. These
checks do not establish headset appearance or gameplay acceptance.

Next user check: load the current save; inspect the mask at the left hip, grab its
body, bring it to the face, then pull it off and release. Check texture/glass,
orientation/scale, contact, both eyes and normal charger operation. If it fails,
restore the approved DLL immediately and diagnose the specific reported mismatch.
Do not restart broad captures or another exploratory simulator session.

The earlier session was fully restored before this candidate: approved DLL/INI,
no capture marker, and all 33 backed-up files matched (including saves and normal
SteamVR configuration). Receipt: `session-01/restoration.json`.

### Candidate 02: intact carried lenses, inward orientation, native prop suppression

User confirmed candidate 01 worked; it is now the preserved runtime baseline.
The user saw damage before equipping and prefers always-intact carried lenses
until actual damage-state rendering is supported. Inspection proved part 6's
ui_gmaska_glass_04 is shattered even in the selected non-broken model. Replaced
only glass.dds with extracted act_gasmask_glass; geometry/body textures unchanged.
Rotated the centred body/lens by exactly 180 degrees about local Y; centre and
symmetric contact bounds remain unchanged.

Physical presentation now suppresses the existing native equip assembly classifier
(9720/120/216 indices, each paired with its exact VS and PS hashes) before either
eye is rendered. Native action callbacks/protection are untouched. No generic
hand/weapon suppression, additional GPU resources, readbacks or per-frame logging.
This targets the previously identified four-pass cluster; it does not prove that
no other animation pass remains. Unconfirmed late noninstanced draws are untouched.

Release build passed. Revised assets passed 295 checks each on WARP and hardware;
asset comparison confirms only glass.dds and manifest differ. Test executable must
run outside the archived DLL directory to avoid loading the mod proxy as D3D11.
Headset verification remains: intact lenses, inside facing wearer, equip animation,
both eyes, and normal charger/weapon rendering. Candidate 02 has installation
receipt and restore-candidate-01.ps1 under its private Builds directory.

### Candidate 03: removal winding correction

User video `C:/Users/Dustin/Videos/2026-09-28 20-39-30.mp4` shows
persistent missing outer filter/body faces while held after removal; returning to
waist restores the appearance. Reviewed frames at 16s and 27s show inside-out
surfaces, not a temporary native animation. No runtime capture was required.

Root cause: EquipmentBody::Frame::ItemTransform uses right/up/forward, determinant
-1 in tracking space. Waist pickup preserves that basis. Removal instead called
ControllerAttachment::Begin(left,left), giving the item the OpenVR controller's
right/up/back basis, determinant +1. TrackingItemToHead flips Z in both paths,
so the removed item's native triangle winding was opposite the waist item's.

GasMaskVisualMount.h now converts controller local Z to the equipment basis before
creating the removal attachment. Position, controller orientation tracking and
epoch handling are preserved. This is a coordinate conversion, not an estimated
rotation or a culling workaround. No shared charger helpers, assets, materials,
pipeline states, render paths or native actions were changed. Fixed-size math runs
only on removal acquisition; no additional frame work, resources or diagnostics.

984 regression checks passed: 24 headings match the waist basis through the actual
tracking/native mount helpers, reproduce the old opposite winding, retain the
correct winding through subsequent hand movement/roll, and reject stale epochs.
Release build passed (existing third-party missing-PDB linker warnings).
Private candidate-03 stores preceding DLL/PDB, install hashes, test/build logs and
rollback helper. In-headset appearance remains unverified until the user retests.

### Headset acceptance: candidate 03

User confirmed the removal correction: "Yeah that fixed it. I think the mask
looks good enough and works well." Installed DLL verified against candidate-03:
`3B9C71C9AD19CE51C406428ABA6322C30DFE6EFA2EA15E33CB3710A972465492`.
This supersedes candidate 01/02 as the accepted gas-mask rollback baseline.
Use candidate-03 DLL/PDB with candidate-02 native-gas-mask assets (unchanged by 03).
No further mask appearance changes are requested. Carried damage-state visuals
remain intentionally unimplemented: carried lenses stay intact, while native
protection/damage remain game-owned. General release packaging and broad regression
checks are separate from this user's visual/interaction acceptance.

### Accepted damage-aware baseline (supersedes candidate 03)

User accepted damage switching and the subsequent hole-free cracked texture.
Use Builds/gas-mask-damage-20260928/candidate-01 DLL/PDB with texture-02
 glass-cracked.dds/manifest and otherwise unchanged mask assets. Full evidence,
receipts and acceptance are in GAS_MASK_DAMAGE_INVESTIGATION_2026-09-28.md.

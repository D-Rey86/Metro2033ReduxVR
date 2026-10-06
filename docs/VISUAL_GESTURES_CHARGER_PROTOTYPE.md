# Native visual-gesture charger prototype

## Rejected candidate — 09:57 headset test

Replay v1 is rejected. The installed game was restored to the exact verified
Test 4 DLL, SHA-256
`787C4D0F0D2BE06F2CDB74572B8ED21F4DFEF91DF29F2B4841A5BD43E822151A`.
The configuration already matched the rollback and was left unchanged. Capture
and replay calls are disconnected in source. The design below describes the
failed candidate's intent, not verified working behavior.

The recording shows separated weapon/right-hand placement and a detached watch
display after replay. The compatibility log lacks per-pass state identities;
it cannot establish the exact draw responsible for each visible symptom.

Source/API review identifies three concrete defects:

- Each capture swaps to the same blank state, receives the active game state,
  then immediately reactivates it. All six entries therefore retain references
  to the same mutable game state instead of independent pass snapshots. Later
  replay combines saved draw arguments with subsequent game bindings.
- Replay calls BeginTwinPass/EndTwinPass after raw context swaps, although
  shader/layout, bound-resource, palette and eye-buffer caches still describe
  the interrupted game draw. Those helpers mutate software tracking that a
  GPU context-state restore cannot restore.
- Replay overwrites GetOrCreateVRWeaponPrivateVB(), which is the shared weapon
  transform buffer. Restoring its binding does not restore its bytes.

The state-object semantics are specified by Microsoft:
https://learn.microsoft.com/en-us/windows/win32/api/d3d11_1/nf-d3d11_1-id3d11devicecontext1-swapdevicecontextstate

A replacement requires independently retained per-pass resources, explicit
ownership of mutable constant/instance buffers, and eye rendering that does
not consume the interrupted draw's tracker state. Before deployment, verify
capture identities and before/after bindings, buffer contents and software
tracking. The existing offline tests do not exercise these D3D11 invariants.
Do not redeploy v1 or treat a single buffer change as a complete fix.

## Resumption checkpoint after watch/laser fixes

The old rollback statement above records the replay-v1 rejection, not the current
installed build. The current diagnostic-cleaned watch/laser build is
`B000B03014C24B241ED0E4D92FAAEA170C3A8A989885856058E56A112E71BAD7`.
Normal watch persistence was headset-validated across startup, reloads, scripted
chapter restart and affected levels; laser crouching behavior was improved in
additional levels. Exact tested predecessor and cleanup source/DLL are archived
under `Builds/watch-laser-investigation-20260926`. Preserve these fixes.

The user wants to resume complete native visual items on the player capsule.
No charger code was re-enabled during diagnostic cleanup. The first task is
resource/state isolation, not another placement offset. The runtime design
below is historical rejected-v1 intent and must not be reused as an approved
implementation plan. In particular, six context-state references are not six
independent snapshots.

The follow-up isolation work and newly measured body/detail output-stage
differences are recorded in `NATIVE_VISUAL_REPLAY_ISOLATION.md`. That work is
not yet integrated or deployed; passing ownership tests is not visual acceptance.

## Updated user direction — 2026-09-26

The desired end interaction is now explicitly grab-body-item -> hide body
representation -> native equipment appears, restoring the body item when
native use ends. Multiple grabbable body items are planned. This supersedes
the historical insistence on using one continuous native object and preserving
the pull threshold as the final design. Existing gestures stay intact until
the replacement is ready; no interaction changes are deployed yet. See
`NATIVE_VISUAL_REPLAY_ISOLATION.md` for current implementation/inspection status.

## Historical scope (superseded where noted above)

The visual charger must be Metro's complete native charger, not an exported or
reconstructed proxy. The established front-waist acquisition volume, grip
ownership, deliberate 0.18 m pull, cancellation behavior, and native
`cplayer:action_charger` handoff remain unchanged.

## Proven capture facts

- Metro submits the charger as one 14,544-index skinned body and five rigid
  detail passes: 99, 180, 84, 180, and 180 indices.
- The complete 14,544-index body uses several authored mechanism bones. Keeping
  only triangles rigidly weighted to bone 36 removes the pump, cylinder and
  other moving components; that filtered mesh is not a valid charger model.
- The nearby 12,132-index tessellated draw is the combined player hands. Its
  bone 36 and mirrored bone 90 have identical aggregate weights, proving that a
  matching numeric bone index across the two meshes does not identify charger
  geometry.
- Treating those hand tessellation control patches as ordinary triangles
  produced the pale-gray artifact seen in the 02:24 headset recording. That
  experiment was rejected and rolled back.

## Runtime design

- After Metro presents the native charger once, the renderer caches the exact
  six D3D11 context states and each pass's native instance transform.
- The full native bone palette is copied once for the skinned body. The renderer
  does not filter or convert the body mesh, and it reuses Metro's own vertex and
  index buffers, shaders, textures, samplers, blend/rasterizer state, and detail
  transforms.
- While Metro's authoritative state reports the charger away, the six cached
  submissions are reparented as one assembly to the existing body-local waist
  transform. During the existing pull gesture, that transform follows the
  already-computed hand displacement. Replay stops before the native action is
  queued, preventing a duplicate charger.
- Stable resources and transforms are cached. Steady-state work adds six native
  indexed submissions per eye and six 64-byte instance-buffer updates; it adds
  no hierarchy scan, object search, input-device enumeration, physics query,
  render target, camera, or per-frame allocation.
- The cached render target is never reused. Every replay pass rebinds the live
  eye target and viewport, and device-owned replay resources are released when
  the D3D device changes.

## Current limitation

The first candidate can cache native GPU resources only after the charger has
appeared once in the current game session. Until that first native draw and
holster cycle, no waist charger is shown. Eliminating this warm-up limitation
requires a proven resource-loading path; silently forcing the equipment action
would risk weapon/hand and gameplay regressions and is not part of this build.

## Headset validation

1. Draw Metro's charger normally once, then holster it.
2. Look at the central front-waist area. Verify the object is the complete
   native charger, including its pump, cylinder, gauge, and native materials,
   with no pale-gray artifact.
3. Turn and pitch the headset and move around. Verify the charger remains on the
   body mount and is stable in both eyes.
4. Grip it and pull past the existing threshold. Verify the waist copy follows
   the pull, disappears at handoff, and Metro's native charger appears without a
   duplicate.
5. Release before the threshold. Verify the copy returns to the waist and the
   native action is not triggered.
6. Recheck weapon support grip, gas-mask, filter, flashlight, native charger use,
   and holstering paths.

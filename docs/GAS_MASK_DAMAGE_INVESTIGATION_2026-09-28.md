# Gas-mask damage investigation — 2026-09-28

Accepted visual build remains unchanged: candidate-03,
3B9C71C9AD19CE51C406428ABA6322C30DFE6EFA2EA15E33CB3710A972465492.
27 save files backed up under Builds/gas-mask-damage-20260928/saves-before-chapter.

Read-only live-code inspection (no hooks, calls into game, writes, or mod deployment):
- Executable .text is packed on disk. Live gasmask_health_sets references at
  +3444B9/+344B43 load/save descriptor array +408; count WORD +412; stride 48 hex.
- Native +342E40 reads mask health float +308 and passes it to +343BE0 to choose
  a health set. This drives mesh selection; full native selection logic archived.
- Native +1F6AF0 obtains player's mask via equipment=player+B70, equipment virtual
  +C8 with type 4. Live getter +4F70D0 returns cached pointer equipment+58 when
  DWORD equipment+E8 is nonzero; don't invoke its lazy initialization from reader.
- Item virtual +430 resolves to +1D6440: subtract 430, then identity return.
  Thus mask entity = cached equipment item - 430.
- Mask descriptor = *(mask+1B8)-A8. Thresholds in this chapter:
  1.0, .9, .8, .7, .6, .5, .4, .3, .2, .1.
- User-confirmed cracked chapter reads health .249999985 (25%).
- Player reference: module+D01EA8 -> root+38 -> holder+A0 -> reference contents-A0;
  virtual +6D8 at +1D6568 confirms identity player return.

Tool: Tools/read_gas_mask_damage_code.py, --player for snapshot, --range RVA:size
for bounded code analysis. Process handle grants QUERY_INFORMATION|VM_READ only.
Evidence under Builds/gas-mask-damage-20260928/{live,cracked}.
Intact chapter comparison requested and pending. Last read encountered an absent
player during the user's chapter switch; no state was changed. Do not infer intact
health or exact damage texture mapping yet. Next read should use a separate intact
output directory, then compare. Actual mask replacement reset is also unverified.

## Intact comparison confirmed

User loaded a visually intact chapter in the same game session. Read-only sample:
health 0.849999964 (85%), versus 0.249999985 (25%) in the cracked chapter.
Both have the same ten thresholds. Native +343BE0 selects entry 1 at 85% and
entry 7 at 25%. Entry +18 is a shared-string pointer: +14 yields o2bone for
entry 1 and o4bone for entry 7. Mesh groups across entries are:
o2bone, o2bone, o2bone, o3bone, o3bone, o3bone, o4bone, o4bone, o5bone, o5bone.
Entries +8/+10 are resolved material objects, not string pointers; do not decode
those as strings. The exploratory material-name byte files are raw resource
objects, not verified texture names. No further resource-pointer chasing needed
for a simple intact/cracked feature.

Native +342E40 selects the health set using health +308, resolves the entry+18
bone on the model, and enables that mesh group. Do NOT classify all health<1 as
cracked. For faithful progression, map native mesh groups to the selected archive
model's damage surfaces; this visual mapping still needs implementation and
headset verification. No damage-rendering implementation/build has been deployed.
Read-only chapter comparison is complete; the game may be closed for the next
implementation/build stage. Accepted candidate-03 remains installed unchanged.

## Damage candidate 01 installed

Implementation is deliberately two-state: intact accepted lens, or the selected
model's original ui_gmaska_glass_04 cracked lens. It does not reproduce every native
severity. GasMaskDamageRead.inl follows the verified cached equipment chain, validates
getter/cast vtables, reads current health and descriptor thresholds, and uses the
native +343BE0 interval selection. o3bone/o4bone/o5bone are damaged groups; o2bone
stays intact. Unknown/invalid state shows intact. No sticky item pointer or damage
state persists across input frames, replacement, missing player or chapter change.

The appearance is published under the existing mask lock with the same frame pose.
The cached lens pass uses an explicitly declared live t0 binding to select one of
two preloaded DDS SRVs. Body/lens geometry, positioning, removal basis, native damage
and actions, charger code and other rendering paths are unchanged. No added draws,
per-frame resource creation, diagnostics, object scans or allocations. Bounded
native field reads and a <=32-entry threshold loop occur once per input update.

Validation: release build passed; 44 native policy/actual-reader fixture checks
including captured 85%/25%, exact boundaries, invalid state, cleared equipment,
foreign vtable, and damage->intact->damage sequence passed. 297 asset/state-isolation
checks each passed on hardware D3D11 and WARP. All existing installed asset hashes
match the new package; only glass-cracked.dds and the manifest were added/updated.

Installed candidate and rollback receipt are under
Builds/gas-mask-damage-20260928/candidate-01. Accepted candidate-03 preserved as
baseline.dll/.pdb; restore-accepted.ps1 verifies hashes and requires closed game.
Headset acceptance pending: inspect carried mask in cracked chapter, then intact
chapter; equip/remove/release should keep the same selected appearance. A real
pickup replacement reset has not yet been tested in-game. This candidate is not
an accepted baseline until the user confirms its visual behavior.

## Texture-only refinement 02

User confirmed damage switching works, but prefers cracks without a hole. Found
native ui_gmaska_glass_03 in content.vfx and extracted only its two Crunch levels.
Direct comparison proves 03 contains spiderweb cracks whereas 04 has the large
punched-out centre. Converted 03 to glass-cracked.dds, verified its full DDS header
matches 04 (dimensions/format/mip layout), decoded successfully, and installed.
Damage logic/DLL/geometry/intact lens unchanged. Updated asset preparation source
and manifest for reproducibility. Previous damaged texture and manifest preserved
under Builds/gas-mask-damage-20260928/texture-02. Damage behavior accepted; new
crack texture's headset appearance awaits user confirmation.

## Final user acceptance

User confirmed texture refinement 02: "Yeah that's better". Accepted gas-mask
baseline is damage candidate-01 DLL/PDB plus texture-02 glass-cracked.dds and
manifest, with all other candidate-03 mask assets unchanged. Installed DLL and
cracked texture hashes were verified against archived receipts. DLL SHA256:
154F06824263471666560AAB4EBE1D08F19E4D712AD47A88A52A255A5A78E4B5.
This supersedes the always-intact candidate-03 baseline. Damage state switching
and the hole-free cracked appearance are user accepted. No further changes requested.

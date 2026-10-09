# Body grenade and knife display development

Dustin authorized starting body grenades and throwing knives and requested a
compact inventory display. He accepted one representative knife and one grenade
per type, with exact counts appearing only when a hand is near the holder. Empty
holders remain, but their item models disappear. This supersedes the assumption
that every inventory item needs its own visible copy.

## Current implementation boundary

The initial display policy is implemented in BodyThrowableDisplay.h. It supports
four presentation slots: knife, grenade, sticky grenade and incendiary. These are
presentation categories; the engine mapping still needs live confirmation.
Stock is supplied by a future verified adapter. Known positive stock draws one
representative per type; known zero draws an empty holder and a nearby zero count.
Unknown stock draws neither an item nor a fabricated count. Gameplay visibility
gates all surfaces. Exact bounded count formatting requires no allocation.

The focused test passes41 checks: stock changes, zero/unknown distinction,
contextual visibility, inactive gameplay, and full unsigned count formatting.
It is registered in the public C++ test runner. The policy is not wired into
production rendering or native inventory yet. The installed C28 DLL/PDB remains
the user-accepted syringe build; no throwable visuals are installed or claimed
testable in game.

## Private asset and native evidence

New working directory: Builds/body-throwables-20261009. Its baseline preserves33
CURRENT files, including the exact installed C28 pair, current saves/configs and
normal runtime configuration. Do not restore an earlier user snapshot.

The previously reviewed archive decoder was loaded as five isolated functions
after matching SHA2568c0c6b694b8b6c7320482add1e47bb8af6eebfc8af46225c63b816ebb6e44679.
No GUI initialization or archive modification occurred. Two catalogue passes
extracted private model/skeleton candidates. Original bytes and hashes are
preserved under assets/ and assets-bombs/; no game-derived payload is committed.

The existing geometry auditor decodes these useful candidates:

- HUD att_knife: two rigid parts,256 total vertices; original
  wpn34/wpn34_4knifes texture. A separate world knife is66 vertices.
- stalker_grenade_holder: one rigid part,362 vertices, native holder geometry.
- att_bomb_low:966 vertices, native wpn/wpn_bomb texture, two bone influences.
- att_bomb_hard:966-vertex spiked body plus320-vertex lighter part.
- att_bomb_flame: three rigid parts totalling1,136 vertices, molotov texture.

The similarly named att_grenade and grenade_root also contain gun attachment
geometry. Their names do not establish the throwable model; do not instantiate
them wholesale. Audits preserve the original vertex/index/material streams and
weight sums. Native resting palettes, materials, scale and live draw correctness
remain qualification work before an installed body renderer.

The native executable still matches supported SHA256
183EF65212E351C55A2832C3F3C8B04616B153697913D33B1E27683163F14E15.
Offline inspection uses the preserved October7 loaded image with its original
module receipt. Relevant static findings:

- Equipment cache getter4F70D0 reads populated type slots at+0x38+type*8.
- Equipment count interface slot0xB8 resolves4F8840. Its ordinary path scans the
  inventory vector, matches item native type at+0xAA, checks item availability
  at virtual0x48, then sums item count getter0x200. A different option includes
  additional container handling; do not assume the option's meaning.
- Dynamite action55 reaches4FB0D0. Its selection chain distinguishes native
  candidate types3/9/13; another route tests14. Model names and these branches
  are leads, not a completed runtime type/count map.
- Fast knife action56 reaches4F9150 and searches type11. It must not be assumed
  to mean the throwable knife; the similarly named regular knife action52 is
  refused by this equipment dispatcher.

Private action/census/disassembly receipts preserve those findings. No native
method was called and no inventory was written.

## Next verification

Tools/observe_native_throwable_inventory.py is a read-only census for an already
running supported process. It validates native executable/physics identity,
player/controller coherence, equipment count/cache method identities, cache
readiness, bounded inventory length, executable getter addresses and stable
vector identity. It records item types and getter bytes; it does not infer stock
from guessed fields or call methods. Syntax and missing-process refusal pass.

A fresh isolated null-HMD/synthetic-controller profile is prepared under
runtime-01 using the prior verified analog driver. Preparation proves path
isolation and unchanged normal configuration, not a live runtime. Its launcher
checks exact C28 identity and private driver ownership.

Dustin's desktop permission question is pending: may Metro/private SteamVR be
opened for native count/model verification? Neither was launched in this turn.
His current availability cannot be inferred from silence. Continue only after
his explicit answer for the launch; preserve any existing session.

After permission: load the existing Continue, census actual inventory interfaces,
trace the concrete count getters and reconcile against native inventory display.
Then verify decreases/increases with controlled native actions and pickups,
including zero and unavailable states. Preserve saves/configs and the confirmed
C28 pair. Only then connect actual counts to body rendering and contextual labels.

Subsequent implementation uses measured original models with the existing
equipment surfaces/camera/material adapter; no extra camera or render texture.
Cache stock and label geometry, reuse hand/holder contact calculations and keep
counts hidden outside the nearby interaction. Preserve existing five-item layout
files/defaults while adding throwable holders. Final positions and text size
need headset reach/readability acceptance. Physical throwing follows the separate
PHYSICAL_THROWABLES_PLAN_2026-10-09.md milestones.

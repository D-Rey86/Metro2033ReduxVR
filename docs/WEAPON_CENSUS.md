# Legacy weapon census for manual reloading

Initialized October 26, 2026 on `codex/manual-reloading`.
This is a preliminary evidence inventory, not completed reload qualification.
See [the implementation plan](MANUAL_RELOADING_PLAN_2026-10-26.md).

The [native investigation](NATIVE_RELOAD_INVESTIGATION_2026-10-26.md)
adds STATIC producer/consumer and LIVE evidence for reload tags, loaded/barrel counts,
class-specific loading and Duplet left/right/double loading. It does not yet
qualify a deployable command or safe manual-reload hold for any weapon.

## Evidence and missing measurements

The existing offline collision catalogue contains 137 assets, including
attachments and hands. **That does not mean 137 playable weapons.** Base HUD
model keys below come from the private schema-3 preparation receipt at
`Builds/weapon-collision-20261022/geometry06/weapon_collision_shapes.json`.
`Tools/prepare_weapon_collision_geometry.py` documents its decoding/provenance
path. Presence establishes an asset key only; it does not establish campaign
availability, native item identity, magazine capacity or reload topology.

Evidence labels: **SOURCE** means checked current source or an asset receipt;
**HISTORY** means a documented earlier native/runtime result, not rerun here;
**STATIC** means decoded saved executable code with provenance/integrity checks;
**LIVE** means bounded observations/control outcomes in the private C25 simulator;
**PROPOSED** means intended VR behavior pending native verification.

Every eligible native weapon must eventually have the following joined records:

| Record | Required fields |
| --- | --- |
| Native behavior | Class/vtable/item identity, model signature, eligibility, owned slot, normal/empty/tactical actions, ammo type, capacity/upgrade inputs, loaded/reserve/chamber accounting, transfer and completion callbacks, interruption/save behavior, executable provenance |
| Reload geometry | Feed direction, unit type, native/isolated/spawned part representation, bone/draw/attachment identities, grasp poses, path/hinge/axis, seat/travel endpoints, required post-load or post-shot cycle, LOD/attachment variants |
| VR qualification | Full/assisted/native/none treatment, native commands used, ownership and cancellation rules, source/fixture receipts, automated/native/both-eye/headset coverage and remaining limits |

No row currently has a qualified manual-reload native contract. Unknown values
must remain unknown until measured; a display-name match cannot qualify one.

## Initial firearm leads

These are mechanism investigation groups, not inferred implementations. In
particular, neither a visible cylinder nor a reload animation proves distinct
native chamber state.

| Display lead | Asset key below `dynamic/hud/weapon/` | Existing evidence | Next reload proof |
| --- | --- | --- | --- |
| Kalash | `ak/ak` | SOURCE asset; HISTORY calibrated placement with Kalash in development log | Native identity, partial/empty transfer and latch/rock-in trajectory; provisional first full implementation |
| Bastard | `ubludok/ubludok` | SOURCE asset; HISTORY C126 actual weapon/visual checks | Confirm feed, mag/grasp path, events, capacity and heat/action interactions |
| Revolver | `revolver/a_revolver` | SOURCE asset; HISTORY C126 actual revolver capture | Cylinder/extractor/loading stages and partial-round representation |
| Duplet | `duplet/duplet` | SOURCE asset; HISTORY C126 fire/reload, loaded count returned to 2 and reserve decreased | Open/close, spent versus live shells, per-chamber identity and one-shell interruption |
| Tikhar | `tihar/tihar` | SOURCE exact guarded pneumatic adapter and asset; HISTORY pressure pumping | Ammo reload contract independently of pressure/pump session |
| Helsing | `helsing/helsing` | SOURCE exact guarded pneumatic adapter and asset; HISTORY pump/bolt work | Bolt supply/loading stages and projectile lifetime, separate from pressure |
| VSV | `vsv/vsv` | SOURCE asset | Prove native eligibility and complete feed/action/attachment contract |
| RPK | `rpk/rpk` | SOURCE asset | Prove native eligibility, magazine variants and action contract |
| Saiga | `saiga/saiga` | SOURCE asset | Prove native eligibility, loaded unit, capacity variants and action contract |
| Shambler | Native model join pending | HISTORY Shambler native/visual tests in `AI_HANDOFF.md` | Resolve exact asset/class, loading mechanism and partial contents |

Model spelling and display names above are navigation leads. Historical rows
identify available earlier integration evidence; none is a claim that every
variant or attachment has already been exercised.

October 27 LIVE joins in the isolated C25 Lost Tunnels save:

| Weapon-wheel identity | Whole-object vtable RVA | Native reload evidence |
| --- | --- | --- |
| Duplet | `0xA769F0` | Partial side-0 loading; empty automatic reload, side 1 then side 0; repeated completion without extra ammo |
| Bastard | `0xA41B90` | Tactical unload/refill, empty automatic reload, separate chamber, limited reserve, switch away/back after unloading |
| Revolver | `0xA7A460` | Inventory/wheel identity only; reload behavior still unqualified |
| Kalash, Defense checkpoint | `0xA454A0` | Partial/empty native reload, late unload after switching, checkpoint identity replacement, bounded idle transfers including owned HUD-phase execution; narrow automatic-request gate; empty fill chambers one; model `ak/ak`, child `att_magazin_1`, render-phase bone-49 skin join. Complete physical transaction remains unqualified |

These exact identities qualify those specimens, not their whole inventory slot
category. The observer's earlier pneumatic predicate was not a generic firearm
guard. See [native investigation](NATIVE_RELOAD_INVESTIGATION_2026-10-26.md)
for corrected qualification, receipts, accounting and remaining gates.

## Remaining base weapon-like assets: availability and treatment unknown

These SOURCE asset entries are explicitly retained to avoid silently excluding
them. Some may be variants, scripted equipment, leftovers shared with other
Metro content, or unavailable in normal 2033 progression. Do not implement a
reload just because a model exists or equate a suggestive name with a weapon.

| Asset key | Pending classification |
| --- | --- |
| `2012/2012` | Native roster join and availability |
| `aksu/aksu` | Native roster join and availability |
| `ashot/ashot` | Native roster join and availability |
| `bigun/bigun` | Native roster join and availability |
| `durshlag/durshlag` | Native roster join and availability |
| `gatling/gatling` | Player/scripted ownership, ammo source and reload verb |
| `ognemet/ognemet` | Player/scripted ownership, resource and reload verb |
| `ognemet_mini/ognemet_dlc` | Native roster join and availability |
| `padonacheg/padonacheg` | Native roster join and availability |
| `preved/preved` | Native roster join and availability |
| `railgun_hand/railgun_hand` | Player/scripted ownership, ammo/charge and reload verb |
| `shot/shot` | Native roster join and availability |
| `shot_att/shot_att` | Native roster join and relationship to `shot` |
| `uboynicheg/uboynicheg` | Native roster/display join; do not assume Shambler solely from name |
| `ventil/ventil` | Native roster join and availability |
| `vyhlop/vyhlop` | Native roster join and availability |
| `zazigalko/zazigalko` | Native roster/type/availability; do not infer function from name |

## Other catalogue objects and no-reload boundaries

| Asset keys or group | Current classification |
| --- | --- |
| `macheta/macheta`, `knives/att_knife` | HISTORY regular melee knife and throwing knife integration; no firearm reload. Preserve their existing inventory/gesture paths. |
| `bomb/att_bomb_flame`, `bomb/att_bomb_hard`, `bomb/att_bomb_low`, `bomb/predohranitel/bomb_adhesive`, `granade_att/grenade_root` | SOURCE explosive assets; native throwable-type join/availability varies. Preserve established throw/prepare paths; do not route them to a firearm magwell. |
| `dynamo_hand/dynamo_hand` | HISTORY charger integration; existing charging action, not ammunition reload |
| `gasmask/gasmask`, `lighter/lighter`, `map/map`, `med_kit/med_kit`, `nightvision/nightvision` | SOURCE/HISTORY equipment; retain their distinct interactions |
| `timer_detector/timer_detector`, `timer_detector/timer_detector_2033`, `wpn_box/box_metal_8` | SOURCE utility/prop leads; native ownership/classification still requires evidence |
| `att/*`, `collision/hand/*` | Attachments or hand envelopes; not independent weapon roster entries |

## Completion rule

Before implementing generalized reload logic, enumerate actual native eligible
weapon records and join them to these asset leads. Add native weapons missing
from the catalogue, merge verified aliases, identify unavailable content, and
fill the behavior/geometry records for each supported target. A blocked weapon
keeps native reload. The census is complete only when native roster coverage
and exceptions are accounted for, not when all asset rows have proposed gestures.

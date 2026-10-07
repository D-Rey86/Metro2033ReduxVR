# Shoulder weapon holster and draw development

Branch: `codex/ik-hands-collision`. The user authorized unattended game and
desktop use, clearing right grip's Secondary binding, then starting either-hand
body grabbing after the weapon foundation works. No release or merge is implied.

## Prototype behavior

`MetroWeaponHolster=true` enables this prototype; ordinary builds default to
`false`. Reach toward the right shoulder with the right physical controller and
press right grip to holster/draw the selected primary gun. Leave the shoulder
volume and release grip before another toggle. Holding grip, entering while
already gripping, or releasing/repressing inside the volume cannot retrigger it.
The initial interaction sphere is an explicit UX placement relative to the
existing torso/head frame: right 22 cm, down 18 cm, behind 8 cm, radius 18 cm,
rearm radius 25 cm. These are design parameters, not measured anatomical bones.
Physical reach comfort and placement require Dustin's headset feedback.

The opt-in build frees right grip from Secondary everywhere. It suppresses fire,
melee, gun support acquisition, pumping and aiming while it owns the holster.
Existing weapon selection remains available and can restore a gun. Native town,
scripted inventory, menus, journal, charger and other active equipment restrictions
take precedence. The initial adapter admits primary kinds 0/1/2; grenade selection
is excluded. It does not add inventory models or physical throwing.

Named grip buttons remain supported. A legacy axis-2 click alias is accepted only
with the existing cached scalar-grip contract, when articulated hands are enabled.
The private analog controller profile actually exposed this alias; it is not a
measurement of Galaxy XR or a guarantee for every SteamVR binding.

## Native contract and ownership

Investigation traced the full reachable native equipment transition and its
request normalizer in a freshly captured, supported loaded module. Requesting
an empty primary ordinarily causes Metro to select a valid gun again. The
prototype filters only that primary fallback during its own empty request, on
the current player's exact equipment, under a refreshed bounded lease. The
original resolver handles ordinary requests, NPC equipment and body items.

The existing native input dispatcher writes only the pending primary request
and calls the same native update entry used by weapon selection. Metro owns
completed state, lowering/raising animations and visibility. It remembers the
primary kind and asks Metro to restore it. Vtable, readiness, slot, menu and
restriction contracts are checked before each request. The frame poll and native
dispatcher use a nonblocking atomic gate to avoid observing partial requests.
An explicit native ready selection releases ownership, including restoration
before an empty state was observed. Equipment changes invalidate ownership.

No new controller enumeration, physics query, camera, render texture, hierarchy
scan or per-frame diagnostics were added. It reuses the shared body/controller
snapshot. Native reads and ownership checks are bounded; rig/rendering work is
unchanged at this checkpoint. Private native images, raw assets, disassembly,
read-only observations, captures and test drivers remain ignored under `Builds`.

## Verification checkpoint

Private root: `Builds/weapon-holster-20261007`. Before experimentation it preserved
the user-accepted analog/authored hand DLL, PDB, two rigs, game configuration,
all 27 user save files and the normal OpenVR/SteamVR configuration. Supported
native executable SHA256 is
`183EF65212E351C55A2832C3F3C8B04616B153697913D33B1E27683163F14E15`.
The user-accepted baseline DLL is
`D77C54076305545ABB0BC27DADC6842736E5FF08E0306C03247BB69E9EBD9C38`.

Candidate 02 completed four shoulder holster/draw cycles in the preserved Cave
opening. External read-only samples observed ready kind 1/state 1, native lowering
state 5, then completed empty kind/state `FFFF/FF`; drawing restored the same kind
through native raising state 0 to ready state 1. Both eye/state evidence and a
stable empty observation window were obtained. Holding and repressing inside the
zone, and a grip press outside it, caused no extra transition. Body fields and
inventory restriction records stayed unchanged.

Candidate 04 adds request serialization, native restoration reconciliation and
gun-input safeguards. DLL SHA256:
`D763551ABF73B53C4937398E6FD03DEC4634201F9B40141C0DECE5BC1CAB0D6C`;
PDB SHA256:
`CA30E5BC22079665CC00952E98F5995DC1ED83805CCB851079D0E22F4213D3DC`.
Its held shoulder cycle reached empty and restored the same ready gun. The fire
flag remained zero during a holstered trigger press and resumed after drawing.
Pause/resume retained the empty state; a paused shoulder press was ignored.
The existing weapon-selection button restored a ready gun and cleared ownership.
All 40 C++ suites passed. One clean 20-second compositor window contains 1,197
consecutive records with stable focus; baseline comparison remains pending.
No physical headset, AMD, other controller profile, every gun, death/reload,
scripted scene or whole-game acceptance is claimed.

These trials use an isolated null-HMD/MetroSim runtime, fresh hash-checked normal
builds with `MetroArticulatedHands=true`, `MetroWeaponHolster=true`, and
`MetroTestHarness=false`. No physical controllers or normal bindings were changed.
Candidate 03 failed compilation before deployment because a function-local cache
initializer conflicted with MSVC's SEH unwinding rule; Candidate 04 moves that
cache to installation. The candidate 01 input test stopped before a holster
request because the private profile's grip alias was initially unrecognized.
The exact accepted DLL/PDB were restored between candidate deployments.

## Next work

The Cave scene uses the audited late-visible 17,784-index hand family. The current
finger adapter intentionally supports only normal palette rows, so it was not
applied there. Offline skeleton comparison establishes identical named finger
bind transforms but different palette rows. Free-right pose and palm placement
must use that correspondence before enabling its fingers or using it for body
contact. Do not remove the family guard or mirror a left-controller transform.

Either-hand body grabbing has started at contract investigation. Existing item
state machines and attachments are tied to the left controller. The lighter also
requires a primary native item, which must be addressed explicitly for the empty
state. Preserve body pickup arbitration, native eligibility, exact rendered
contact, equipment finger ownership and cancellation across menu/tracking/device
changes. Shared grabbing is not installed at this checkpoint.

Before returning the machine, close our test session normally, restore all user
saves/configuration from this task's baseline, verify normal runtime hashes and
record the final installed candidate. Never restore the older October 5 hand
release by following an obsolete handoff. Restore D77 and its matching PDB after
an actual failed runtime hypothesis before making another nearby adjustment.

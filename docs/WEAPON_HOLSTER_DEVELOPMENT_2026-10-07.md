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
snapshot. Native reads and ownership checks are bounded. Private native images,
raw assets, disassembly,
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

## Clean late-visible finger checkpoint

Candidate 15 adds articulated free hands to the audited 17,784-index late-visible
family used in the Cave opening. DLL SHA256:
`8D8451609CF5C2788A27B73A02CDE40B00F1F19638FC1390E1AC17B3AF6C6CDA`;
PDB SHA256:
`5234A545D9596AEDBA2A2E7C8B2CF22DEC8B70BED6B1A2F027FCF02744AEA98E`.
Its two additional private HFP2 assets are `late-visible-left.rig`
(`DCC27432A879F78A675DE4604F05F011435E8DB1A29FFE7DA5536FC699DC8421`)
and `late-visible-right.rig`
(`9BF77384C7A902246F34977245FA3C73363240498BB6646A2AF15942EFC73156`).
`Tools/remap_late_visible_hand_rig.py` reproduces these files exactly from audited
reports and the accepted normal rigs. Named global binds must be identical;
authored local endpoints, inverse binds and palm bind are preserved verbatim.
Read the immutable reference palette when permuting overlapping row ranges.

The right route additionally requires Metro's completed AND pending primary
kind/state to be `FFFF/FF`, with the existing quiet-equipment contract. The
existing native snapshot publishes this result; rendering reads its bounded
atomic lease. Pending draw clears it before the request. Render recency alone
does not admit the late-visible free hand. Missing/invalid rigs, stale input or
intentional pose overrides retain the prior native late route. Journal and
charger ownership retain their original routes. Normal hand arithmetic is
preserved. The late free-right palm uses the already measured late-family
coefficients; no new guessed hand calibration was introduced.

Private CPU/oracle checks cover 52,788 scalar comparisons, with maximum error
below 5.4e-7. An initially suspicious dark cuff view in Candidate 06 caused an
immediate baseline restoration and further measurement. It was not established
as a bone deformation: the exact submitted ranges use only the mapped influences,
and the two islands' actual GPU palettes and parents are identical. One-shot
diagnostics verified the audited geometry hash, unchanged native vertex/pixel
shaders, buffer offsets, instance ID and projection. Rotating only the synthetic
controller revealed the open wrist cuff and coherent fingers. The projected
outline agrees with that interpretation; background/interpolation prevent an
exact pixel-mask acceptance claim. These private diagnostic hooks and GPU reads
are absent from Candidate 15 and public source.

Clean Candidate 15 observations confirm: right rig not attempted with the gun
equipped; native lowering followed by stable empty primary; left/right rigs
ready with palm rows 57/126; scalar grip 0.5 produces curl 0.5; left grip 1
produces curl 1. Captures show open, partial and closed right fingers, and closed
left fingers. Drawing restores the same ready kind 1 gun, clears empty admission
and stops right rig evaluations. The normal pause/quit path worked. No physical
hand scale, shoulder comfort, Galaxy XR fit or whole-game acceptance is claimed.
The clean candidate passes all 40 C++ suites. Synthetic remapping corruption
controls pass; both generated real fixtures match the prior audited hashes.
Release x64 builds with both prototypes disabled, and with hands enabled but
holster disabled, also compile in fresh output/intermediate directories.

Two clean 20-second samples compare Candidate 04 and Candidate 15 in the same
preserved Cave checkpoint, stationary null HMD/controller poses, empty primary,
configuration and private runtime. Each contains 1,197 consecutive records with
stable focus and no input, submission, image readback or memory observer during
the window. Pre-submit GPU p50/p95/p99 in milliseconds: 04 = 7.170/7.742/8.167;
15 = 7.103/7.563/8.050. Client interval: 04 = 4.840/6.258/7.205;
15 = 4.893/6.117/7.089. This sample finds no material increase in those values.
Both have the identical null-runtime dropped/presentation pattern, including
roughly 48 ms present waits every third record. This is not physical-headset FPS
or allocation-pressure acceptance, and does not cover a sustained changing curl.

## Shared grabbing investigation

Either-hand body grabbing has started at contract investigation. Existing item
state machines and attachments are tied to the left controller. The lighter also
requires a primary native item. Tracing its native permission and getter confirms
that an empty primary cannot dispatch the ordinary lighter action; merely
loosening the mod's reader would not fix that. A legacy waist fixture did not
acquire the charger while empty, but it did not establish rendered handle contact
and is not evidence of a native charger refusal. Preserve body pickup arbitration,
native eligibility, exact rendered
contact, equipment finger ownership and cancellation across menu/tracking/device
changes. Shared grabbing is not installed at this checkpoint.

Before returning the machine, close our test session normally, restore all user
saves/configuration from this task's baseline, verify normal runtime hashes and
record the final installed candidate. Never restore the older October 5 hand
release by following an obsolete handoff. Restore D77 and its matching PDB after
an actual failed runtime hypothesis before making another nearby adjustment.

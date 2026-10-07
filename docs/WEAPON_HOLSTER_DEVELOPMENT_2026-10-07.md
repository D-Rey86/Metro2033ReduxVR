# Shoulder weapon holster and draw development

Current checkpoint: clean Candidate 20 is installed for human headset testing.
It adds a right-controller shoulder-ready vibration. Dustin reported that C19
did not holster physically; that failure remains undiagnosed. The unchanged
Lost Tunnels Continue save accepted holstering in an isolated C19 replay and two
C20 holster/draw cycles. Simulation is not physical-controller acceptance.
See "Shoulder feedback follow-up" and "Human checks next" below.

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

With C20, start with grip released and the controller away from the shoulder,
then reach back without gripping. One short right-controller pulse means the
gesture is armed and the native weapon state permits a toggle. Press grip there,
then leave the region and release before repeating. The cue is suppressed while
gripping, paused, blocked, tracking is invalid, or the weapon is transitioning.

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

Historical samples, before the runtime asset recovery described below: two clean
20-second samples compare Candidate 04 and Candidate 15 in the same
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

Candidate 19 adds the first shared mask/filter route, enabled only by the
default-off `MetroSharedBodyGrab` build property. It requires articulated hands,
holstering and visual equipment. The physical right controller can acquire these
items while Metro's primary is confirmed empty, in right-handed mode. Left-handed
mode deliberately retains the existing route: its free-hand rendering still
uses the weapon-controller role, so right contact cannot safely be admitted yet.
This is not a fully ambidextrous equipment release.

The right pickup uses the submitted late-visible palm and parent, converted
through the existing camera correction, eye offset, world scale and cached
controller/head snapshot. Contact is valid only for the current/previous frame
and matching device, recenter and body epoch. The renderer retains the selected
hand's submitted parent for held items. Left attachments keep their existing
arithmetic. There are no new device queries, physics queries, scene captures,
cameras, surfaces, GPU readbacks or per-frame diagnostics. Right palm publication
is bounded to once per frame; pickup queries run on fresh candidate presses.
Retained presses never transfer items. Existing left acquisitions win; a left
grip held during right ownership must be released before a new acquisition.

Private Cave observations with Candidate 19 confirm stable native empty primary;
right mask pickup/wear/removal; left mask pickup/wear; both hands' filter carrying;
right filter insertion/twist completion; native draw back to the same ready gun;
full trigger mapping enabled when drawn and suppressed while empty. The earlier
half-trigger sample was below the existing fire threshold and does not test
firing. Captures show each held object on its selected side. Physical fit remains
unaccepted. The filter in this checkpoint is full (300/300); its unchanged native
values cannot establish replenishment. Do not claim that full-filter sample as
a successful depleted-filter replacement. A subsequent Tower trial does
establish replenishment: the right gesture raises current time from 72.608 to
299.949 seconds and reduces reserve from 429 to 200.176 seconds, with native
primary `FFFF/FF` throughout. The left regression gesture similarly raises
220.364 to 299.984 and reduces reserve from 200.176 to 119.090. Each recording
contains one refill jump, followed by normal outdoor consumption. A prior
Tower shoulder press occurred during a native scripted restriction; ownership
stayed clear, no fresh right contact was admitted, and the target solver rejected
the stale contact. After native restrictions cleared, shoulder holstering and
both refills completed. No native state was written by the read-only observer.

Candidate 18 reproduced an actual priority conflict at the calibrated filter:
its pickup overlaps the controller face sphere, and mask removal consumed the
right press. The accepted D77 pair was restored before changing code. Candidate
19 retains the acquisition's item identity and shares that contact result with
the production mask/filter state machines. The overlapping-filter integration
test now acquires the filter without a mask action or duplicate query. All 42
C++ suites pass, including 23 actual shared route/mask/filter checks, 106 actual
filter checks, source/context cancellation and 512 independent forward camera
contracts. A fresh Release x64 build with all three prototypes disabled passes.

The lighter also
requires a primary native item. Tracing its native permission and getter confirms
that an empty primary cannot dispatch the ordinary lighter action; merely
loosening the mod's reader would not fix that. A legacy waist fixture did not
acquire the charger while empty, but it did not establish rendered handle contact
and is not evidence of a native charger refusal. Preserve body pickup arbitration,
native eligibility, exact rendered
contact, equipment finger ownership and cancellation across menu/tracking/device
changes. Shared charger, syringes, lighter, physical throws, full arm IK and world
collision are not implemented by this mask/filter pass.

## Required runtime assets and current timing

The October 5 cleanup archived six canonical charger `instance.bin` files that
the production coordinator still requires. This failure reproduced in the
unchanged Candidate 15: cached loading succeeded, but asset readiness and all
three body visual readiness flags stayed false. Their exact 64-byte originals
were restored from the private archive after hash verification. The unchanged
Candidate 15 then initialized the coordinator and mask/filter/syringe assets.
This was a runtime data dependency, not a hand transform or shader failure.
`audit_charger_startup_assets.py --runtime-only` now checks these six transforms
and the canonical root palette; its four tests include missing, truncated and
singular inputs. Static validity does not establish live rendering readiness.

With those assets restored, new clean 20-second samples compare Candidate 15
and Candidate 19 in the preserved Cave checkpoint with empty primary, stowed
mask/filter, identical stationary synthetic poses and settings. Each has 1,197
consecutive records and stable focus, without input, submission, image readback,
memory observers or heavy builds during the window. Pre-submit GPU p50/p95/p99
(ms): 15 = 7.224/7.829/8.283; 19 = 7.197/7.711/8.197. Client interval:
15 = 5.159/6.437/7.554; 19 = 5.123/6.475/7.755. This bounded comparison finds no
material increase; identical null-runtime presentation waits remain. It does
not establish physical-headset FPS, allocation pressure, AMD behavior or the
cost of continuously moving a held item. The older 04/15 samples above had body
visual initialization inactive and must not be used as full-equipment timings.

Historical Candidate 19 closeout (superseded by Candidate 20 below):

Candidate 19 DLL SHA256:
`94395B9F76EB84E4E18DBAE235A54423D33C4F1FB0EBC763A5D776E4E8E5454D`;
matching PDB:
`F98C5629BEAF33B24824046C738EE2A86459D4539430FE61F99C9421AFF23BEE`.
It uses the same accepted normal and audited late-visible rigs as Candidate 15.
Final recovery: the trial exited through Metro's normal Quit menu; the private
SteamVR monitor was closed normally. All 27 original user saves and both game
configuration files were restored and verified against this task's baseline.
The normal OpenVR registry and SteamVR settings hashes are unchanged. Candidate
19 and its matching PDB remain installed for human testing, with source hashes
matching the built candidate. The six required canonical instances remain
restored; their private originals remain archived. No physical runtime was
started, and no diagnostic build remains installed.

## Shoulder feedback follow-up

Candidate 20 DLL SHA256:
`95FF0D69A572F381A86EACBAF7ED4314372655C351CE3EBC9B71EA4D915845CC`;
matching PDB:
`F810D2ECF1C8CFE9A8565BE2B359573F96DAA4F9CF526F2EDA66EF37EB72FF7E`.
It retains C19's rigs, body assets, shoulder placement and grip-click mapping.

The feedback reuses the cached physical-right device and body snapshot, the
existing press rearm state, native dispatch eligibility and the existing
OpenVR legacy haptic API (axis 0, 1800 microseconds). It emits on eligible entry,
with a 350 ms boundary-jitter cooldown. No periodic vibration, device search,
additional pose query, allocation, render resource or production logging was
added. All 42 C++ suites and a fresh default-off Release build passed.

Private haptic-driver observations in Lost Tunnels: neutral shoulder entry
increased the right device's event count from 1 to 2, with the left unchanged.
A two-second neutral hold while equipped added one right event (8 to 9); the
same paused reach added none (9 to 9). A two-second neutral reach while holstered
added one drawing-ready event (12 to 13). The runtime translated the legacy
cue to a 5 ms, amplitude 0.45 event. Native lowering reached completed/pending
FFFF/FF; drawing restored kind 1/state 1 in two cycles. Native weapon transitions
emit other existing haptics, so their total counts are not shoulder-cue counts.
These observations prove API delivery to the isolated driver, not felt vibration
on Galaxy XR or another physical controller. No physical-controller failure
was reproduced, and no speculative input or shoulder adjustment was installed.

Evidence and latest recovery snapshot: `Builds/holster-feedback-20261007`.
Its `baseline/receipt.json` preserves Dustin's newer October 7 Lost Tunnels
Continue (12:00:51 local), C19 DLL/PDB and game configs. All 27 newer saves and
both game configs were restored and hash-verified after normal trial shutdown.
Metro and private SteamVR are closed; C20's clean pair remains installed.
The normal registry retains SHA256 45C92A1787DC6FF3797AF63E2C668A40F85EA4366C42F9FC0506C3003854F46A.
Current normal settings hash is 148152561A2526DE0C7B09A21C0029B8CFF57908649509934D61227DD933B48C;
its last write was 12:12:56, before the first private runtime startup at 12:15:11.
The earlier A789 settings receipt predates Dustin's latest testing. Preserve
the current file; do not restore that older receipt. Private client logs confirm
the isolated config paths. Six required canonical instance files still pass
the runtime-input audit. The accepted D77 recovery helper also admits C20.

Next physical check: release grip away from the shoulder, reach without
gripping, and report whether the pulse is felt and whether the following grip
press holsters. If it fails, retain that session for an exact pose/input/native
observation. Do not widen the region or invent a scalar click threshold.
Dustin explicitly overrode the readiness prerequisite and authorized autonomous
game/UI work for this investigation; no additional launch permission is needed
within that authorization.

## Human checks next

Start the normal headset runtime and Metro. In right-handed mode, move the right
controller outside the shoulder area, release grip, then reach to the right
shoulder and press grip once. The native weapon should lower and leave a normal
right hand with gradual grip/trigger fingers. Release and move outside the area
before another shoulder press to draw the same gun. Grip at the shoulder should
not repeatedly toggle while held. Scripted inventory restrictions can refuse
the action. The right grip's previous Secondary/grenade mapping is cleared in
this candidate.

While holstered, either hand can hold the body mask, bring it to the face to
wear it, or grip the face and pull away to remove it. While wearing the mask,
either hand can acquire the body filter, bring it to the mouth and turn the
wrist at least 20 degrees. Release grip before trying another item. Check the
actual reach, held-item fit, physical controllers, transitions back to the gun,
and performance with your headset; the private null runtime cannot accept these.

The accepted analog/natural-finger D77 DLL/PDB pair is preserved under
`Builds/weapon-holster-20261007/baseline/game`. The private
`restore_accepted_hands.ps1 -Restore` restores only that pair with Metro closed,
after checking identities; it does not roll back later saves or settings.
Without `-Restore` it only inspects. Do not use the obsolete October 6
`hand_trial.ps1 Off`, which points to an older release.

Before returning the machine, close our test session normally, restore all user
saves/configuration from the latest holster-feedback baseline, verify normal runtime hashes and
record the final installed candidate. Never restore the older October 5 hand
release by following an obsolete handoff. Restore D77 and its matching PDB after
an actual failed runtime hypothesis before making another nearby adjustment.

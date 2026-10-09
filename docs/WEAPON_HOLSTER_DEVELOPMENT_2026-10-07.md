# Shoulder weapon holster and draw development

October9 update: Dustin confirmed C28's fixed right syringe grip works. Its
physical fit is accepted. The next requested design is documented in
[Grenade and throwing knife VR implementation plan](PHYSICAL_THROWABLES_PLAN_2026-10-09.md).
This is planning only; throwable implementation has not started.

Current checkpoint: clean Candidate 23 is installed for human headset testing.
Dustin confirmed C20 holstering works, requested a higher area beside the right
head down to the shoulder, and reported that no body items grab with the right
hand. C23 extends the area upward and fixes two measured mask/filter defects.
Private in-game tests pass, including deliberately missing left tracking.
Physical reach comfort and the cause of Dustin's controller failure still need
a headset check; simulation does not establish those. See the C23 checkpoint.

Branch: `codex/ik-hands-collision`. The user authorized unattended game and
desktop use, clearing right grip's Secondary binding, then starting either-hand
body grabbing after the weapon foundation works. No release or merge is implied.

## Prototype behavior

`MetroWeaponHolster=true` enables this prototype; ordinary builds default to
`false`. Reach toward the right shoulder with the right physical controller and
press right grip to holster/draw the selected primary gun. Leave the shoulder
volume and release grip before another toggle. Holding grip, entering while
already gripping, or releasing/repressing inside the volume cannot retrigger it.
The interaction capsule is an explicit UX placement relative to the existing
torso/head frame: right 22 cm, behind 8 cm, extending vertically from 18 cm below
the head origin to 2 cm above it, radius 18 cm, rearm radius 25 cm. It preserves
the accepted lower endpoint and extends continuously toward the ear. These are
design parameters, not measured anatomical bones.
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
saves/configuration from the latest `holster-head-body-20261007/baseline` receipt,
verify normal runtime hashes and record the final installed candidate. Never
restore older saves or settings by following a historical checkpoint. C20 and
its matching PDB are the user-confirmed holster recovery baseline for C23 work.

## C23 head-area and body-state checkpoint

The source change adds a vertical capsule and reserves its draw area against
the broad mask-removal head gesture while this mod owns a holstered gun. Actual
filter contact and retained item ownership keep their priority. Front-of-face
mask removal remains available. The helper reads atomic holster ownership and
the current pose; mutable press state stays behind its existing busy gate.

The second defect was a dependency on the idle default left hand. After a right
grab released, gas-mask state queries and filter visibility required left
tracking. Native Metro could still have a worn mask while VR presentation said
unknown/not worn. C23 separates body-state availability from selected-hand
tracking only in shared-grab builds. Native state and stowed items survive an
untracked idle left controller; acquisitions and held attachments still require
their actual hand to be tracked. Ordinary default-off behavior is preserved.

Evidence under the ignored `Builds/holster-head-body-20261007` directory:

- `head-draw-conflict-baseline-01.json`: C20's mask-removal route owns a draw
  press while the native primary remains empty. `head-draw-mask-c23-01.json`
  and `high-draw-worn-tracking-c23-01.json`: C23 draws kind 1 to ready state 1,
  keeps the mask worn, and never gives the draw press to the body route.
- `right-mask-wear-c22-01.json`: after release, native mask byte is 1 but VR
  known/worn and filter-known are zero with missing left tracking. C22 used
  unchanged C20 gas/filter code. The confirmed C20 pair and latest user files
  were restored before implementing the body-state fix; see
  `recovery-before-c23-01.json`.
- `right-mask-no-left-c23-01.json`: the game observes leftTracked=false and
  rightTracked=true; right mask acquisition succeeds, native wearing completes,
  and known/worn/filter-known remain 1 after grip release before left tracking
  returns. `right-filter-no-left-c23-01.json` proves right filter acquisition,
  carrying and release under the same controlled condition.
- `right-face-remove-c23-02.json`: front removal completes natively and the
  right attachment carries/releases. `left-mask-regression-c23-01.json`,
  `left-mask-wear-c23-01.json`, and `left-filter-regression-c23-01.json` prove
  the existing left pickup/carry/wear/release routes still work.

The tracking fixture is private and hash-guarded, with the null HMD, only two
fake controllers and all physical drivers disabled. Tracking-invalid commands
expire within one second, and the helper explicitly restores tracking. No game
memory writes, physical bindings, normal runtime registration or normal settings
were changed. Background-client legacy role mapping can differ from the scene
app: evidence uses the game's read-only snapshot as well as measured SDK poses.
The dark mirror captures in the tracking session do not establish physical
visibility, held-item fit or headset performance.

All 42 C++ suites pass, including 46 production shared-input arbitration checks.
Fresh Release x64 opt-in and default-off builds pass. The change adds no object
searches, device enumeration, physics queries, render surfaces, GPU readbacks or
per-frame formatted diagnostics. It uses the existing pose/contact snapshot and
bounded native state reads. Physical frame times were not measured for C23.

Installed clean C23 identities:

- DLL: `60C86A2AB0DAA779C62EBA7BD8E99B0988E4DB7FE784178B51B317C7FF47CEA6`
- PDB: `3EC0D74DA84EDB8A1FAFA1308A90C5EC22C7D624F1A30A7C4B91B8837E47A795`
- Built pair/source receipt: `Builds/weapon-holster-20261007/candidate-23-body-state`.

The latest recovery receipt is `Builds/holster-head-body-20261007/baseline/receipt.json`.
It preserves the confirmed C20 pair, 27 current saves, both game configs and
normal runtime files. `final-recovery-c23-01.json` verifies all 29 non-DLL user
files restored after normal game/runtime shutdown. Normal registry hash remains
`45C92A1787DC6FF3797AF63E2C668A40F85EA4366C42F9FC0506C3003854F46A` and normal
settings remain `889B86A4D5237A05A39A41EF4AF2A5A45C7C8A707FF5A870452E2DD9BF3435BE`.
Do not restore older 148152/A789 settings. The six required canonical charger
instances pass their runtime-input audit; that audit is not rendered proof.
The private `restore_confirmed_holster.ps1` in that evidence directory verifies
the C20 pair and inspects the installed pair by default. With `-Restore`, it
restores only the DLL/PDB, requires Metro closed and an exact C23 or C20 pair,
and never changes saves/settings. Use it for a failed C23 runtime hypothesis.

At C23, right shared grabbing covered the gas mask and filter only. Charger,
syringes and lighter were not implemented for the right hand. Charger ownership
changes native equipment state and free-hand admission, so it needs a separate
traced ownership/presentation design. Full arm IK, collision and physical throws
remain unfinished. Do not describe this candidate as all-item support.

Next human check: on the normal runtime, release grip away from the area, reach
beside the right head for the ready pulse, and grip once to holster. Then try the
body mask with the right hand, wear it and try the filter. Leave the region and
release before drawing again. Preserve a failed session for the exact C23
read-only capture wrapper `capture_body_attempt_c23.ps1`; it refuses private
simulators by default and does not launch apps or send input. It remains unknown
whether missing left tracking explains Dustin's physical all-item report.

## C25: either-hand syringes, October 7 continuation

This section supersedes C23's installed identity and item-support status above.
Dustin clarified that charger and lighter work should be deferred because the
charger already uses the right hand for pumping, then explicitly authorized
desktop control again. This continuation adds right-hand syringe interaction.
It does not change charger/lighter gestures, meshes, placements or pumping.

After holstering, either hand can separately acquire a body syringe with a fresh
grip press. Keep that grip held, bring the needle to the torso or opposite hand,
and use the **holding hand's trigger** to confirm injection. A trigger already
held at pickup must first be released. Native eligibility, healing, consumption
and cue callbacks remain the existing verified implementation. Releasing grip
returns an unused syringe without consuming it. Holding through a successful
injection cannot consume a second syringe. Passing a held item between hands is
not implemented; release and acquire with the other hand.

Right pickup uses the actual submitted palm/finger geometry and the same SAT
policy as left syringe pickup. The normal 12,132-index profile reuses its existing
17 influence envelopes. The later 17,784-index ranger profile uses 17 separately
measured envelopes, with its own palette rows. Both clip at the established
bind-space wrist plane. `Tools/audit_shared_right_hand_bounds.py` reproduces the
envelopes from private native assets, checks both minimum and maximum coordinates,
and independently skins all 1,088 normal / 1,085 later palm/finger vertices under
256 affine palettes per mesh. Every weighted vertex is enclosed. No native asset
or decoded game binary data was added to public Git.

The right attachment retains the actual selected body's pickup transform, then
uses the existing submitted-hand rendering adapter. The accepted calibrated left
grip stays unchanged. Tracking, device, recenter, player and body-epoch changes
cancel right ownership. Recovery with grip still held requires release before a
new acquisition. Left-side idle tracking loss does not hide right-side inventory
or prevent right grabbing; injection into the opposite hand still needs its fresh
anatomical contact.

C24 first proved right pickup/carry/release, but wearing the mask made the broad
face sphere take the same syringe press. `masked-syringe-conflict-c24-03.json`
records Face=3 with no held syringe. The exact C23 pair and current user-file
baseline were restored before changing arbitration. C25 preserves mask/filter
priority, then tests measured syringe contact before broad face removal. Its
`masked-syringe-c25-01.json` records Syringe=4, held slot0, right side and mask
still worn. It retains the acquired slot through movement; it does not repeat
contact queries for a held grip.

Private evidence is under `Builds/shared-equipment-20261007/`:

- `right-inject-injured-c25-01.json`: right torso injection changes native bits
  7 to6 exactly once; count3 to2; health recovers to1.
- `left-inject-regression-c25-01.json`: the existing left injection changes bits
  6 to4 exactly once, preserving its side and native dispatch.
- `opposite-hand-inject-c25-01.json`: a right syringe injects into the measured
  left contact, outside the torso capsule; bits4 to0 exactly once.
- `right-contact-no-trigger-c25-01.json`, `right-preheld-trigger-c25-01.json`,
  `right-other-trigger-c25-01.json`: injured eligibility fixtures retain stock
  for contact alone, a trigger held before pickup, and the opposite trigger.
  The opposite-trigger run has actual game left tracking available.
- `right-inject-full-c25-01.json`: full-health native rejection retains stock.
- `right-own-loss-c25-01.json`: owning tracking loss clears the item, and tracked
  recovery while grip stays held does not reacquire it.
- `right-syringe-no-left-c25-01.json`: right pickup/carry/release with actual game
  left tracking deliberately invalid, mask worn and native primary empty.
- `left-syringe-regression-c25-01.json`, both `*-filter-regression-c25-01.json`
  files, `wear-mask-c25-01.json`, `left-mask-wear-c25-01.json`, and
  `front-mask-remove-c25-01.json`: both holding sides and existing mask/filter
  routes remain operational. `masked-high-draw-c25-01.json` and
  `masked-high-holster-c25-01.json` preserve the mask during weapon draw/holster.
- `d6-holster-syringe-c25-01.json` and `d6-syringe-c25-01.bmp`: 41 held samples
  have the actual later free-right profile fresh, right-side syringe, no native
  blocks, unchanged stock and clean release. The initial Tower trial was blocked
  by scripted restrictions, then ended at the combat death menu; its rejected
  pickup is not a positive syringe test. D6 later ended from filter depletion
  after this completed recording; that does not invalidate its recorded pickup.

The injection tests used a strictly guarded transient injury fixture in the
owned null-HMD process, reproducing the previously verified health-field fixture
without fabricating an injection request or inventory consumption. Its write
receipts are `injury-fixture-c25-01.json` through `-06.json`. It is private tooling,
not production code. All observers are external/read-only. The simulator helper
refuses physical devices and expires input/tracking commands within one second.

`right-needle-render-proof-c25-01.json` measures normal submitted render vs input
needle positions within 1.35e-7 metres. The later D6 measurement is different:
`late-needle-render-measurement-c25-01.json` records up to0.000140 metres of residual
in 33 matching-frame samples while the native camera correction varies. Its
10-micrometre equality assertion did not pass. Rendering follows the native
submitted palm and input follows the controller attachment; the small residual's
precise producer has not been isolated. No transform was adjusted to hide it.
Do not claim bitwise transform equality across scripted camera effects or physical
needle alignment from these synthetic recordings.

All **44 C++ suites** pass (`cpp-tests-c25-01.log`), including 66 shared-body
arbitration checks, 163 existing left healing checks and 211 shared healing
checks. Fresh opt-in and default-off Release x64 builds pass. Both pass the
36-marker equipment release boundary audit; traces/harness are disabled. The
20 production input hashes in each build receipt still match saved source.
The source audit finds no new GPU readback, draw surface, camera, physics query,
object search, device enumeration, allocation or per-frame diagnostic output.
Bounds reuse the already-read submitted palette once per frame. Fresh pickup
checks at most five syringe mounts. Physical frame-time, AMD and other real
headset/controller coverage remain unmeasured.

Installed clean C25:

- DLL: `2F16352D5BB5BA51076820D773EF6231AFDAD5907015FC301805FCD01DB3B86A`
- PDB: `766C1BF81230FDB33717F81B7236916D3B6B6AF7D010B4CA14D85C5D37EA0DD0`
- Build/source receipts:
  `H:/MetroVR-private-work/shared-equipment-20261007/candidates/c25-syringe-priority`.
- Default-off DLL: `6E9EC0DDBC992DF873FDE939002C26CC11F60965B33107FFB3C8615584B21BEA`.

`final-recovery-c25-01.json` verifies normal game/runtime shutdown, restoration
of all27 profile files and both game configs, and unchanged normal runtime files.
The three changed experimental files were preserved before restoration. The
latest baseline is **this continuation's** `baseline/receipt.json`; do not restore
an older user snapshot. At that restoration, normal registry/settings matched the
45C92A /889B86 pair listed above. C25 stays installed; the owned private SteamVR
session is closed. The existing six canonical
charger instances remain required and pass their runtime-input audit.

Private `restore_c23_baseline.ps1` inspects by default and restores only the exact
preserved C23 DLL/PDB with `-Restore`, requiring Metro closed and an exact C25/C23
installed pair. User-confirmed C20 remains preserved in the older recovery.
`capture_equipment_attempt_c25.ps1` records an existing 15-second physical attempt
without launching, input or file/config changes. It requires the exact C25 pair
and refuses the simulator by default; that refusal was verified.

Subsequent external activity must be preserved: at21:43 UTC, KATGatewayOverlay.exe
(PID5568) started a new **normal** SteamVR session (server31076, monitor2988,
compositor7108), with physical drivers and no private simulator. It was left
untouched. Its normal startup changed DesktopUI/GpuSpeed settings; the new settings
hash is `3DCE0E55762315790F6D24FBDFDA9B9A8731F9A573CC3DDE2177C1E5FAECA9A0`.
Normal registry remains45C92A. `normal-runtime-restart-01.json` records the evidence.
At21:46:52 UTC, `2033_auto_save` changed again, after the verified restoration.
Its new hash is `8634162511D4AB42CE89AE8E1E21EEF4AD30678D8DBD9A3E99F93668C9DBF168`.
The other protected profile/config files still matched. No Metro process remained
at the subsequent read. This newer autosave was preserved; its origin is pending
Dustin's clarification. Do not restore the older snapshot over possible new play.
`post-restart-user-file-check-01.json` records this separate read-only check.

Next human check: holster, release grip, reach the right palm to a body syringe,
hold grip and bring the needle to the torso or left hand. Pull the right trigger
when injured. Confirm its reach and held fit, gradual fingers, one consumption,
release and drawing again. If it fails, preserve the session and capture it before
changing transforms. Normal/later fit and the higher holster area still need
physical acceptance. Charger/lighter are deliberately deferred. Full arm IK,
environment collision and physical grenade/knife throws remain future work.

## C27: right syringe reversal and drawn left-hand injection target

Dustin reported that the right-held syringe points the opposite way to the left
hold, and that right-grip/right-trigger injection into the left hand failed while
injured. He requested flipping the whole syringe and offered a physical retry.
This section supersedes the installed C25 identity above. The current experiment
is `Builds/syringe-grip-20261007/`; its new baseline preserves the exact C25 pair,
27 **current** profile files, both game configs and normal runtime files. Do not
restore the older C25-era user snapshot over subsequent play.

The right syringe previously retained the body mount orientation at pickup.
`ReverseHeldSyringe` applies the requested exact half-turn around that grip's X
axis before creating its controller attachment. Both the needle and syringe body
reverse; the grip centre, body-mounted syringes and calibrated left hold do not
move. Rendering and needle contact use the same reversed attachment. C26 proved
this isolated reversal offline and was retained as evidence, but was not installed.

The old opposite-hand target reused the fixed preferred closed-pose equipment
box. `left-target-static-audit-01.json` independently skins the normal mesh using
the accepted preferred palette and articulated-open endpoint. All1,109 closed
hand vertices fit, but576 open palm/finger vertices are outside, by up to0.046012
metres. This establishes a real geometry mismatch; it does not locate Dustin's
specific physical touch or exclude other causes of a missed injection.

C27 instead caches bounds from the actual left palette immediately after finger
articulation and before its existing upload. It reuses the existing contact parent,
device and frame snapshot. New influence envelopes cover the wrist-clipped palm
and fingers: normal1,109 vertices /18 influences; later1,085 /17. The prologue
keeps its separately measured existing target. Mask/filter/charger pickup targets,
left syringe grip, native healing/consumption/cue and controller bindings are
unchanged. Injection still requires the holding hand's grip and trigger, fresh
opposite tracking and native eligibility; full health still rejects use.

The independent asset audit now accepts `--left`. Both native profiles match all
shipped envelope minima/maxima, and every weighted vertex fits under256 independent
affine palettes per profile (`normal-left-contact-audit-01.json`,
`late-left-contact-audit-01.json`). Bounds reuse the CPU palette already uploaded
for the hand, once per render frame. There is no mesh scan, allocation, additional
GPU readback, physics query, camera, surface or per-frame release diagnostic.
Normal target conversion also undoes world scale for its basis as well as its
translation, matching native geometry units; the existing prologue path is kept.

All44 C++ suites pass (`cpp-tests-c27-03.log`), including163 unchanged left healing
checks and291 shared healing checks. New cases check reversal at the same grip,
preserved mesh handedness/body mounts, native needle endpoint versus displayed
pose, opposite-hand dispatch, stale/recenter/epoch/device rejection, invalid
palette rejection, later profile, and independent finger points under rotated
head/controllers, nonzero eye offset and scales0.75/1/1.5. Fresh opt-in and
default-off Release x64 builds and both36-marker release-boundary audits pass.
The22 production input hashes still match saved source in both build receipts.
These checks do not establish the physical result or frame-time cost.

Installed C27:

- DLL: `5EC154391626DB983E84461F7599C455F779893D6DFD70305209E438A65FD43E`
- PDB: `D0B42275F6E30309D0ECDE3A0A06155CDD7BD8D5360FE5AD3B7418858EA079F0`
- Build/source receipts:
  `H:/MetroVR-private-work/syringe-grip-20261007/candidates/c27-right-down-left-contact`.
- Default-off DLL: `8259258B53745BA9D4984929A4A6A290A4D3E54DC2E9E48F07EBD992B1C757A6`.

`install-c27-01.json` records exact-pair installation with Metro already closed.
No game, window or runtime was opened, closed or restarted in this continuation.
No save, config, rig, body placement or binding was written. The existing normal
runtime is preserved. Private `restore_c25_baseline.ps1` inspects by default;
`-Restore` restores only the preserved pair, requires Metro closed and exact
C27/C25 identity. Its inspect path passes. The new physical capture wrapper refuses
to launch a missing game; that guard was exercised.

Physical retry is pending. `capture_equipment_attempt_c27.ps1` records an existing
normal session read-only for90 seconds by default (bounded1-120, optional
`-Seconds`). It adds actual left bounds, publication identity and left pose to the
native health/stock, held needle, input state and rendered-parent evidence. It
refuses simulators by default and sends no input. Short transient native snapshot
failures are recorded as unavailable samples, without dereferencing unvalidated
data. Dustin requested enough time to get hurt and finish getting up: ask for
Ready before that sequence, then capture its entire preparation and attempts.
Do not change another transform without inspecting the resulting evidence.


### C27 first physical retry: orientation accepted, injection still fails

Dustin accepted the reversed syringe direction, with small placement refinement
explicitly deferred. Source/build commit is `a3aa04d`. The normal-runtime capture
`Builds/syringe-grip-20261007/physical-left-injection-c27-01.json` contains 1,749
valid samples over 90.016 seconds, with no unavailable records. Right-held syringe
state appears in 333 samples; 244 of those have health below full. Stock remains
five (`nativeHealingBits=31`) throughout and the input state stays Carrying, never
Requested or Completed in the sampled data. This is a reproduced failure, not
physical acceptance of left-hand injection.

Offline reconstruction at configured world scale 1 finds the needle inside the
recorded left bounds in 22 held samples. All held samples have fresh bounds/contact
frames and matching epoch 1470, recenter 0, left device 2. This external sequential
sampling is not an atomic observation of the injection function; it cannot prove
its contact result at the exact input call. It does establish that enlarging the
box is not justified by this trace alone. The reconstruction is saved privately in
`physical-contact-analysis-c27-01.json`.

The first observer omitted `triggerReady`; its `sFiringNow=0` cannot identify raw
trigger input because holstering suppresses weapon fire. Do not interpret that as
Dustin failing to pull the trigger. The private observer now also captures the
existing trigger-arming/static input fields, left device, actual world scale and
finger curls. No production code or installed pair changed. Original observer is
preserved as `observe_equipment_capture01.py`; revised Python syntax checks pass.
A one-second post-attempt read was refused because Metro had already closed; no
output file or game launch occurred. Normal SteamVR remains untouched.

Next physical retry should start with both grips released and a right-trigger
squeeze/release (finger curls expose the trigger while grip is open), then get
injured, grab the syringe with the trigger released, and hold grip while touching
the left hand and pulling/releasing the right trigger. Use the existing 90-second
wrapper after Dustin says Ready. This explicitly observes/excludes the pre-held
trigger latch before considering any production change. No further transform or
collision adjustment is supported yet.


### C27 autonomous private-runtime follow-up

Dustin asked to use private SteamVR instead of requiring another physical retry,
then explicitly authorized taking control and testing. The physical retry request
above is superseded by this autonomous investigation. No production code, DLL,
PDB, transforms or binding changes were made. C27 remains installed unchanged.

A private C++ replay includes the production healing input code and all 333
right-held samples from the physical recording. With explicitly synthetic trigger
sequences, all 4,662 checks pass: 22 left-hand contacts and 17 separate torso
contacts request injection after pickup; a trigger held before acquisition requests
none; release/repress requests all 39. These are replayed poses, not recorded raw
trigger inputs. Files: `generate_replay_c27.py`, `replay_physical_c27.cpp`, and
`replay-physical-c27-01.log` under the existing private evidence directory.

A fresh analog MetroSim driver/profile passed policy and path-isolation checks.
The clean C27 game ran on the isolated null HMD with only the synthetic pair.
Desktop helper initialization failed with `failed to write kernel assets` even
after reset; existing guarded OpenVR controller helpers and compositor captures
handled the game menus instead. The normal Continue loaded Dead City. The new
baseline is `replay-baseline-01/receipt.json`: 33 CURRENT files, captured after
Dustin's physical attempts. Older save snapshots must not replace this baseline.

The private left target was solved from the game's current uploaded bounds and
parent, with the needle point outside the torso capsule. Native injury eligibility
used the existing exact-contract guarded transient health fixture, retargeted to
the owned process/build/runtime; it writes only health 1 to 0.5, never a request or
inventory. Successful evidence, summarized in `private-trials-summary-c27-01.json`:

- `private-inject-left-c27-01.json`: normal trigger after pickup reaches Requested
  and Completed; native bits 31 to 30 exactly once, health to 1.
- `private-preheld-c27-04.json`: both hands tracked, fresh left bounds and all 45
  held samples have triggerReady=0; no request and bits remain 30.
- `private-release-repress-c27-02.json`: both hands tracked throughout all 44 held
  samples; triggerReady changes 0 to 1 after release, re-press reaches Requested
  and Completed; native bits 30 to 28 exactly once, health to 1.

Earlier preheld-01 and release-repress-01 runs had lost the idle simulated left
hand role. Their geometric overlap of stale bounds does NOT establish contact.
Preheld-02/-03 aborted before injury/attempt when the wake guard failed. A grip
pulse did not recover the assigned role; a supported left stick-click pulse did,
verified by the game's actual leftTracked/device/fresh bounds before accepting
the final runs. Do not report the initial confounded runs as isolated trigger tests.
No production change was made to bypass tracking freshness.

This proves C27's left-hand injection path and pre-held-trigger safeguard in the
private runtime. It does NOT prove that Dustin held the trigger before pickup:
his first recording omitted triggerReady and raw trigger state. Physical cause
therefore remains unconfirmed. If the normal-controller failure persists after
pickup with trigger released (or release/repress while still gripping), record the
prepared enhanced observer before changing code. Simulator success is not physical
acceptance, and syringe placement refinement remains explicitly deferred.

Cleanup: Metro exited through its normal Quit confirmation. Because the desktop
helper was unavailable, the identity-checked OWNED private vrmonitor/compositor/
server processes were stopped after Metro exited. No normal runtime was stopped.
`private-recovery-c27-01.json` verifies all 33 baseline files already identical,
so no restoration writes were needed. Current profiles, both configs, normal
OpenVR registry/settings and installed C27 pair are unchanged. Private runtime and
Metro are closed; final pre-recovery copies are in `replay-final-state-01/`.


## C28: fixed anatomical right syringe grip

Dustin confirmed that the release/repress instruction fixed injection, then
requested a fixed right-hand grip in a similar location to the left. This is
physical acceptance of the C27 injection path. The earlier unresolved failure
statements are historical. C28 placement itself has not had an in-game/headset
check yet.

Root cause: right pickup used the body syringe mount, reversed it, and preserved
its controller-relative acquisition transform. The render path then preserved
another acquisition offset against the submitted right palm. Different approach
angles therefore produced different grips. Left pickup/render already uses the
accepted fixed ModelFromGrip.

C28 transfers that accepted grip, including its 1cm clearance, through the inverse
preferred left palm skin and native model-X reflection. Reflecting the grip X
axis as well preserves mesh handedness and keeps the needle directed from index
toward little finger. This uses measured anatomical correspondence, not guessed
controller offsets. Tools/audit_healing_right_grip.py reconstructs the constant:
16 matching palm/finger joint origins mirror within 0.000002764m; constant error
is 4.09e-9, determinant 0.999999824. The existing audited normal/late named binds
are identical; the right palm palette rows are 105/126 respectively.

The renderer multiplies this fixed bind-space grip by the current right palm
skin, then the actual submitted hand parent. The existing shared hand publisher
reuses its snapshot, controller-from-model calculation and world scale to cache
the same grip for input. It retains frame/epoch/device/recenter/tracking guards.
Pickup and carry both use that cache. Rendering directly uses the current
submitted grip, eliminating the second acquisition-dependent attachment. Needle
contact follows the drawn native-sized geometry, including inverse world scale
on the right needle's offset at non-default scale. The established left grip,
left injection, both pickup volumes, body mounts, stock/action/cue, trigger latch,
mask/filter/charger/lighter, holster and finger-input paths remain unchanged.

No new GPU readbacks, mesh scans, device enumeration, allocation, physics query,
camera, surface or release logging. Added skin/grip math runs once per right-hand
render frame using the existing palette read; input adds bounded cached affine
math. No measured frame-time or physical headset/GPU coverage claim.

Validation: all44 C++ suites and the complete public-source test runner pass
(all-tests-final.log). Left healing retains163 checks; shared healing now623,
including all five slots with changed approach rotations/translations, stale
identities, native-action one-shot/trigger safeguards, normal/late palm layouts,
invalid palettes, and independent rendered needle versus input under camera/head/
controller rotation, eye offsets and scales0.75/1/1.5. Both final opt-in/default-off
fresh Release x64 builds and their36-marker binary audits pass. A private actual
closed-hand mesh projection (right-grip-geometry-01.png) places the syringe across
the finger grip; it is an offline projection, not live visual acceptance. Earlier
build/test integration errors were corrected before installation; intermediate
builds were never installed.

Installed C28 (only candidate c28-fixed-right-grip-final):

- DLL: `854371EB749851E7F2CED708E6415DF3763A029703D13D2A0ACA3ADA068D604A`
- PDB: `AEF63431D670C065BF4707BDA02323C8B07F19B59B00E56B634DF84B8D08AC35`
- Default-off DLL: `C05FC5C25C8C8F21E217631913C080C36B0E9B3EE419AAA9B6D1DFB77304CA14`
- Build/source receipts:
  `H:/MetroVR-private-work/syringe-fixed-grip-20261007/candidates/`.

New evidence/baseline: `Builds/syringe-fixed-grip-20261007/`. Its baseline receipt
preserves33 CURRENT files after Dustin's successful physical retry, including the
confirmed C27 DLL/PDB. This supersedes all earlier save snapshots. Installation
required Metro closed and verified23 current production source inputs plus exact
baseline/candidate pairs. All31 non-build baseline files remained identical after
installation. No game/UI/runtime was launched, stopped or controlled; existing
normal SteamVR server47308 (started October7 at22:12:15 local) was preserved.
No save/config/binding/rig edits. install-c28-01.json records the installation.
Private restore_c27.ps1 inspects by default; -Restore requires Metro closed and
only recognizes the preserved C27/current C28 files, restoring just DLL/PDB.

Next normal play: grab several syringes from different approach angles and check
that each snaps to the same right-hand spot; turn the wrist and verify a stable
needle-down hold, then confirm torso/left-hand injection. In-game visual fit and
physical acceptance remain pending. Preserve the user's session if an issue is
reported, capture it, and restore the confirmed C27 pair once Metro is closed;
do not make speculative nearby offsets. No push/merge/release requested.

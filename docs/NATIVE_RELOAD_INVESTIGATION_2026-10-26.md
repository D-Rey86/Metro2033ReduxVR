# Legacy native reload investigation — October 26–27, 2026

Implementation follow-up: Dustin asked work to continue beyond the research
closeout. Read [the MR09 implementation record](MANUAL_RELOADING_IMPLEMENTATION_2026-10-27.md)
for physical Kalash transactions, final-binary draw verification, installation
and the remaining headset-feel boundary. The C25-installed/no-feature statements
in the investigation closeout below describe that earlier milestone.

Branch: `codex/manual-reloading`, based on Legacy maintenance `ce65ed4`/C25.
The October 26 investigation was explicitly **offline only**. On October 27,
Dustin authorized autonomous continuation including game and SteamVR launches.
The October 27 continuation below supersedes the earlier launch restriction.

## Result and evidence boundary

The October 27 private simulator run now supplies **LIVE native behavior** for
Duplet, Bastard and the observed Kalash, including ammunition conservation,
partial/empty differences, automatic reload and interruption. Later private
controls proved bounded native Kalash loading and unloading while idle, without
starting its timed reload animation. See the live and control sections below.
Later controls suppressed only observed automatic Kalash requests, measured
loading from a completely empty gun, and executed native transfers in the
owned gun's HUD update. Native magazine attachment and skin-pose joins are now
measured as well. No physical manual-reload feature has been installed or
accepted. The complete transaction, other ammo types, lifetime/concurrency
coverage and physical handling remain unqualified for production.

The first offline trace identified this native foundation:

- Reload input, reload state selection, named animation events, ammunition
  transfer and visual bookkeeping are distinct pieces of code.
- The common weapon code has separate normal/empty reload states and native
  configured tags for mechanism start, clip start, shell loading and completion.
- A traced native loading routine computes capacity/available stock and calls
  native stock and loaded-ammo methods. Its class overrides matter.
- Loaded ammunition can include a separate native barrel/chamber count.
- Duplet code has dedicated left/right/double loading event handling and
  per-barrel bookkeeping, including a capacity-four branch.

The original code-map findings are **STATIC saved-executable evidence**, not proof that
we can safely pause a reload at any stage or invoke these routines arbitrarily.
In particular, named animation events are not automatically safe waiting points.
No reload command ABI or hand-driven hold/cancel path is qualified for deployment.

The later live controls refine the recommended seam: keep a qualified gun in
native idle, arbitrate its automatic requests, and issue bounded native ammo
commands in its owned HUD update. This avoids requiring a global animation
freeze. Completion, cancellation and physical readiness still need one owner.
A renderer-only magazine animation cannot satisfy that contract.

## Provenance and preservation

Primary evidence is the previously captured memory-layout executable image:

- `Builds/weapon-holster-20261007/metro-loaded-01.bin` and its JSON receipt.
- Supported executable SHA256:
  `183EF65212E351C55A2832C3F3C8B04616B153697913D33B1E27683163F14E15`.
- Captured image SHA256:
  `4A6143D3BFD53EDE7C409A39CA3E338BA012FB34E11BCE6C326EC07A8FA50CFD`.
- Image length: 20,750,336 bytes. The whole-image hash and all eight section
  hashes were rechecked against the capture receipt. Saved runtime base is
  `0x7ff6d3280000`; executable references below are **RVAs**, not live addresses.

Six selected code windows also match the earlier saved
`Builds/ik-hands-collision-20261005/metro-memory-image.bin` byte for byte. That
is a consistency check between captures, not independent behavioral evidence.
No headers or addresses were taken from Steam's current Next-Gen installation.

The sealed C25 recovery DLL/PDB were rehashed and still match the release handoff:
DLL `929AA58A9B3246F7B58FCB65F83306DE294D260032114C0EF6F090F5ED15C281`,
PDB `940F330BBAA7B32D011932D321B1B8CF0E585523540EB287A41AE5172906D8D6`.
The offline investigation changed no runtime source, installed binaries,
settings or saves. The later live runs use a cloned research save profile and a
private simulator runtime; preservation is recorded separately below.

Private scripts, decoded instruction/flow reports and verification receipts are
under ignored `Builds/manual-reloading-research-20261026`. No game image,
disassembly dump or extracted private data was added to public source.

## Input and state selection

The saved native action-name receipt identifies `wpn_reload` as action **31**,
`use` as **35**, and separate golden/normal ammo actions **73/74**. These values
are in a different namespace from weapon-state IDs. They must not be confused
with pump events just because an integer matches.

At `0x2BFB80`, the common magazined action handler receives a **weapon+0x700**
state-machine receiver. Its checked action jump table routes actions 31 and 32
to `0x2BFC45`. It runs native eligibility/interaction checks; its input flag
paths are not equivalent to blindly calling a refill function. The traced path
can request a pending transition and call the weapon's virtual reload request
method. Existing higher-priority use/equipment restrictions must remain intact.

The source-qualified Tikhar/Helsing table entries resolve that request to
`0x2BAF00`, which asks the native loaded-ammo getter and selects:

| Native name | State ID | Static selection |
| --- | --- | --- |
| `e_reload` | `0x09` | Loaded-ammo getter returned nonzero |
| `e_reload_empty` | `0x31` | Loaded-ammo getter returned zero |

These names/IDs are read from the executable's own name/value table, rather than
inferred solely from a trace. `0x2BAE80` has additional authored/special-state
handling before publishing the request. `0x26BFA0` writes a **pending** state
byte with a flag; `0x26BFF0` writes the **current** byte and updates associated
state ownership. They are not interchangeable commands.

The state family has current/pending/target bytes near `weapon+0x708`, as already
used by the physical-pump adapter. `0x2BBAA0`
clears a pending request only when it still matches the current state, with
different return states for special modes. This is evidence of reconciliation
logic, not a general cancellation API.

Normal/empty start routines `0x2B66A0`/`0x2B6820` initiate presentation and
weapon-specific virtual work. The separate HUD completion path at `0x2BB7A0`
dispatches by state; normal and empty reloads reach `0x2BBA40`, which performs
state/presentation cleanup. Its effects differ from the named loading-event
handler below. Exact callback timing/thread ownership remains a live question.

## Named reload-event producer and consumer

The config loader at `0x2C72B0` reads the following native keys into distinct
fields. The event dispatcher at `0x2C2F50` compares the incoming event's interned
name pointer against those fields and calls the corresponding weapon method.

| Config key | Config-relative field | Virtual byte slot used by consumer |
| --- | --- | --- |
| `start_mech_reload` | `0x1270` | `0x1438`, forwarding a floating argument |
| `start_oboyma_reload` | `0x1278` | `0x1440`, after native eligibility and count reads |
| `shells_reload` | `0x1280` | `0x13E0` |
| `finish_reload` | `0x1288` | `0x13E8`, also clears a native reload flag |

Receiver normalization is essential: `0x2C2F50` receives **weapon+8**. Its
`receiver+0x1B0` is the whole weapon's config pointer at `weapon+0x1B8`;
`receiver-8` is the whole weapon passed to those virtual calls. The config
fields above are relative to the resolved config base, not the receiver and
not the native equipment component. A float forwarded from XMM3 is not yet
identified as time, progress or another parameter; its units must be measured.

**Do not infer semantics from the tag names alone.** For the exact currently
source-qualified Tikhar table, both start-method slots resolve to a no-op.
Its shell-loading slot uses a native loading wrapper; the finish slot performs
another bounded load attempt plus presentation cleanup. Helsing has a different
load implementation and a no-op shell-loading method. Thus a generic policy of
forwarding the same four commands for every gun would already be wrong.

The verified `shells_reload` tag also demonstrates why an event name is not a
weapon classification: that tag is consumed by the common magazined class,
including a pneumatic subclass. It does not by itself mean loose shotgun shells.

## Ammunition and capacity

For the source-qualified class path, the getter `0x2C0910` can return the native
count at **weapon+0x448** plus the byte at **weapon+0xB38**, depending on its
arguments and attached-item/special-mode rules. `0x2C0A40` requests the inclusive
form. Setter `0x2C0A60` can split an inclusive count between these two fields.
The serialization code names the latter count `bullets_in_burrel`; the config
parser also has `max_bullets_in_burrel`, and `0x2C07F0` resolves that limit,
including attachment overrides.

This establishes **native barrel/chamber accounting exists on this code path**.
It does not establish a universal one-round chamber, a universal capacity+1
rule, or that every weapon uses these fields the same way. Capacity is resolved
by `0x2C11E0` from config and eligible attached-item data, rather than one
hardcoded magazine-size constant. Ammunition type and attachment identity must
remain part of a reload profile.

The traced common loading routine at `0x2BAB80`:

1. Reads the current native loaded count and resolves capacity.
2. Exits when no addition is needed or the requested amount is zero.
3. Resolves the native owner/stock path, with separate special/infinite branches.
4. Bounds the increment by requested amount, capacity and the native available
   quantity; its loop increments the candidate loaded count while reducing a
   stock quantity.
5. Calls the stock object's native method and the weapon's native loaded-count
   method, then refreshes related weapon state/presentation.

The code also has a flag path that bypasses part of the mutation work. It is
not qualified here as a safe public preview API. Several stock-object virtual
targets and their concrete identities still require resolution. No live
military-grade/normal-ammo transfer, economy conservation or native API ABI is
claimed by this static reading.

The source-qualified Tikhar wrapper (`0x2CE640`) delegates to this loading
routine and updates presentation. Helsing (`0x2CF5D0`) instead directly reads
the matching stock item, bounds the transfer, and updates native loaded/stock
counts in its own path. Preserve class dispatch; do not call the common method
on every weapon or patch the HUD count.

## Duplet-specific findings

The Duplet config loader `0x2F4330` reads distinct
`event_reload_shell_left`, `event_reload_shell_right` and
`event_reload_shell_dbl` keys into config fields `0x1380`, `0x1388` and `0x1390`.
The event handler `0x2F2FD0`, also receiving **weapon+8**, consumes those exact
fields:

- Left/right events call `0x2F3530` with side 0/1.
- The double event calls that routine for side 1 and then side 0.
- `0x2F3530` queries capacity and native stock, updates per-barrel fields near
  `weapon+0xBF0..0xBF7`, and invokes the weapon's native loading virtual.
- Capacity four has a separate branch; a two-shell-only implementation would
  not cover that native path.
- Other configured events reach native per-side firing/bookkeeping routes;
  `0x2F2CD0` clears selected barrel flags according to companion flags.

The separate reload selection routine `0x2F2D20` consults those fields, native
stock and capacity, and chooses among states `0x4C..0x4F`. It is reached through
the Duplet HUD completion chain. This supports pursuing individual loading and
partial-reload behavior through native mechanisms. Physical interpretation of
every flag (loaded/live/spent), visible barrel ordering, upgrades and the exact
post-interruption state must still be verified before implementing it.

## Verification and rejected leads

`verify_reload_evidence.py` passed **99 static integrity/landmark checks**:
image/section hashes, named state values, checked jump-table destination,
selected decoded instructions and their bytes, producer/consumer field links,
source-qualified class slots, C25 pair hashes and six cross-capture windows.
These checks verify the saved evidence and specific code relationships; they do
not run Metro, prove a command succeeds, or establish headset handling.

The native image uses fragmented unwind entries. Some complete control-flow
reports therefore include tail-called routines and unresolved virtual edges.
They must not be represented as complete behavioral proofs.

Rejected exploration is retained and explicitly excluded in the verification
receipt: automatically walking backward through contiguous code pointers can
merge adjacent virtual tables and produce incorrect slot offsets; only the
explicit source-qualified tables are used for class-slot claims here. A range
decode that began inside an instruction and invalid guessed entrypoints
were also excluded. No runtime experiment or candidate depended on those leads.
The later guessed flow at `0x2BFA30` also begins inside an instruction and is
excluded; the checked unwind owner is `0x2BF900`, decoded from its actual entry.

## Next measurements and implementation gate

Before a physical-reload implementation, an authorized live Legacy session
should record ordinary behavior **without changing it**:

| Measurement | Decision it must support |
| --- | --- |
| Exact active conventional gun, class/attachment identities and configured event tags | Join Kalash/Bastard to proven native methods; a shared function pointer is not a complete class identity |
| Empty and partial reload: request/current/pending state, event identity/order, loaded/barrel/stock counts | Establish exactly which event transfers ammo and whether subsequent completion repeats or only reconciles it |
| Reload interruption before/after transfer: native selection/holster, pause, death/load and delayed callbacks | Identify a safe hold/cancel boundary with no double transfer or stale request |
| Normal versus military-grade rounds, limited reserve and upgrades | Prove conservation and type/currency preservation with native quantities |
| Duplet left/right/double events and partial firing/loading | Resolve live/spent flags and physical barrel order, including supported upgrades |
| Event callback thread and animation ownership | Determine where future hand-driven requests can be dispatched and acknowledged safely |

Only after those observations should a bounded experiment hold or release one
reload boundary. Preserve C25 before each experiment, change one mechanism at
a time, and restore baseline immediately on a failed hypothesis. Never suppress
all animation events or globally freeze the weapon/hand graph to create a pause.

Offline work has established the first concrete code map and discriminating
measurements. Safe manual waiting points, native command execution, save-time
behavior and visual/physical feel remain unproven.

## October 27 continuation: live preparation and input gate

Work remains on `codex/manual-reloading`. No release/runtime source was changed,
no manual reload candidate was built, and installed Legacy remains exact C25.
The Next-Gen installation, code and runtime profile were not resumed.

Fresh local evidence is under `Builds/native-reload-20261027`:

- `baseline.json` and `baseline/` preserve the installed executable identity,
  C25 DLL, root configuration and OpenVR dependency. A 32-file research profile
  was cloned from the independent Legacy profile. Personal and launcher profiles
  were not reset or migrated.
- Current Legacy simulator driver/client were built from source; the existing
  input/pose bounds, lease expiry and session policy tests passed. A fresh private
  runtime profile passed path-registry isolation and unchanged-normal-config
  preparation checks. This is **STATIC/preparation**, not live device acceptance.
  No private simulator runtime was started.
- `observe_reload.py` is a bounded research observer, not a reload implementation.
  It validates exact Legacy/C25 loaded paths and file hashes, then checks 14 live
  native code windows against the hash-verified saved image before interception.
  Thirteen function entries and one post-stock-getter boundary are covered.
  Hooks observe ordinary native execution, with no native method calls or ammo
  writes. The script caps duration and rows and detaches on completion.
- Python compilation, generated JavaScript syntax and saved native entry checks
  passed. The observer completed a 20-second live menu control run and detached
  cleanly (`menu-hook-control.jsonl`). That run found **zero active weapons and
  zero reload calls**; it does not qualify gameplay, ammo accounting or ABI.
- A small external `read_overlay.cpp` reads only the existing
  `metro2033reduxvr.ui_layer` through the shipping OpenVR API. It was built with
  `/W4 /WX`; live RGBA readback succeeded. This exposes the title/2D menu layer
  omitted by the scene mirror without adding a mod render surface or changing
  runtime settings. Main-menu 3D geometry still requires the scene view.

An existing Galaxy XR SteamVR session was already running (vrserver PID 27556,
started October 26). A question remains pending about replacing it with the
private simulator. This follows the Playbook companion's explicit instruction:
"Confirm exclusive use before replacing a running game/VR session." Launch
permission was already given; the question concerns the pre-existing session.
No answer or silence is assumed to authorize its replacement.

To continue independently, Legacy C25 was launched through the established
profile-isolation supervisor using the **existing** runtime and the cloned
research profile. Both launch receipts verify executable and C25 hashes and
`runtimeRegistry=null`. The first launch exited during startup after an Escape
input. No Windows crash record was found. Its exit cause is **unestablished**;
Escape later appeared as the native Quit Game control, so calling that launch
a proven crash or an instrumentation failure would overstate the evidence.
The observer's initial cleanup hit a destroyed-script error after process exit;
it now observes session detachment and skips RPC cleanup on a destroyed session.

The second launch, initially without reload hooks, reached the native main and
chapter menus. The live observer control run above also completed in it. Short
keyboard confirmation did not activate the observed chapter controls. Mouse
input advanced the title screen, and a held mouse action opened Chapters, but
further chapter activation did not reach gameplay. This is an **input/access
gate**, not a reload outcome or a diagnosed game-input regression. Do not repeat
blind menu inputs, modify native reload behavior to compensate, or infer ammo
contracts from the absent calls. The next useful live run needs controlled
simulator input after the session question is resolved.

Only the task-owned research Metro process was closed after an unsuccessful
normal Alt+F4 attempt; no gameplay had loaded. Existing SteamVR was preserved.
`closeout.json` verifies unchanged Legacy executable, C25 DLL, OpenVR DLL,
root game/mod configuration, all 32 original Legacy profile files, normal
OpenVR registry and normal SteamVR settings. Original runtime PIDs remain.
No manual-reload feature is installed or enabled. Continue with ordinary native
partial/empty reload observations before experimenting with any waiting boundary.

## October 27: authorized private-runtime gameplay observations

Dustin subsequently confirmed he was away and explicitly authorized closing any
existing SteamVR session. The prior permission question is resolved. The old
Galaxy XR runtime exited normally; its post-exit registry/settings hashes were
recorded before the private runtime started. Do not restore its earlier settings
over changes SteamVR itself saved during that authorized exit.

The fresh private runtime exposed the null HMD and exactly `MetroSim-Left-v1` /
`MetroSim-Right-v1`. Its input/axis/automatic-neutral scene self-test passed.
Legacy PID 39172 launched through the profile-isolation supervisor with exact
Legacy executable and C25 DLL hashes, a child-only private registry override,
and the cloned research profile. Ordinary controller input entered **Lost
Tunnels**. No native reload function was called by a probe, and no gameplay
fields or production code were patched. Frida interception observes execution
and can affect timing; these runs do not establish performance or headset feel.

Evidence is in ignored `Builds/native-reload-20261027`, principally
`private-live-preflight.json`, the isolated launch receipt,
`private-trace-03.jsonl` through `private-trace-08-limited.jsonl`,
`weapon-class-slots-01.json`, `stock-contract-01.json`, and
`native-conservation-summary-01.json`. The latter verifies **37 nested native
call entry/leave pairs** in completed traces 04–08 with matching weapon/stock
identity and conserved `main + barrel + reserve`. Nested pairs are observations
of the same transactions, not 37 independent reload trials. Intermediate setter
snapshots are excluded because native stock/bookkeeping updates are sequential.

### Corrected qualification and input controls

- The item-interface method at `+0x2B0` returning through `0x1CE8C0` is a
  **pneumatic pressure predicate**, not a universal firearm guard. The first
  observer therefore missed conventional guns. Static code and coherent live
  tables qualified the corrected observer; production input was not changed.
- Actual weapon-wheel images plus exact inventory/table joins identify Duplet
  whole-object table RVA `0xA769F0`, Bastard `0xA41B90`, and Revolver `0xA7A460`
  in this save. Native inventory item types 1/2/16 are slot categories, not
  universal firearm identities. The knife fails the firearm method contracts.
- Stock reference `weapon+0xA50` resolves through `*reference-0xA0`. Observed
  stock table `0xA0D4E0` has getter `+0xE78 -> 0x1CE444` reading `+0x4F4` and
  writer `+0xE70 -> 0x2B2720`, which also performs native bookkeeping. The
  observer checks these exact methods before reading a reserve quantity.
- Interned event strings have a bounded length at `+0xC` and characters at
  `+0x14`; the length excludes the terminator. Early trace 02 suffixes and trace
  03 null names came from observer formatting errors. Pointer identity and
  per-side calls remain evidence; use trace 04 onward for decoded event names.
- SteamVR can omit idle hands from its active role map while their private
  serials and poses remain connected. Scenarios warm both hands with declared
  1.5 cm fixture movement, pump runtime events, verify exact active roles before
  buttons, renew bounded leases, and verify neutral afterward. The first v5
  scenario refused input when its local role map remained invalid; it is not
  a failed game reload. Event pumping fixed that private helper's stale map.
- The observed weapon wheel selected firearms with the **left analog axis**;
  the right-stick D-pad path alone did not change the firearm. Short selection
  attempts did not qualify an early reload cancellation. Never interpret an
  input schedule's intended timing as an observed native transition.

### Duplet: individual native transfers and repeated completion

Partial firing reduced `main` 2→1 with barrel count zero and marked the native
side-0 spent flag. Reload entered state 9, then Duplet state 77 (`0x4D`). A
per-side event invoked `0x2F3530(side=0)` and common loading with count 1:
`main` 1→2. Later repeated `finish` callbacks each re-entered native loading;
the full gun stayed at 2. Treat completion as potentially repeated.

Trace 04 resolves the empty case without relying on event-name guesses:

| Native observation | Main | Reserve | Meaning |
| --- | ---: | ---: | --- |
| Before two separate shots | 2 | 19 | Initial state |
| `shoot_left_boy`, then `shoot_right_boy` | 0 | 19 | Two actual rounds fired |
| Current state 9, before the scripted reload-button window | 0 | 19 | Native automatic reload already began |
| State 76 (`0x4C`), `reload_patron_quick`, side 1 transfer | 1 | 18 | One shell loaded |
| Same event, subsequent side 0 transfer | 2 | 17 | Second shell loaded |
| State 79 (`0x4F`), repeated `finish` callbacks | 2 | 17 | No further ammo transfer |

`clip_out` and completion-related events were delivered repeatedly. Loaded/spent
native flags and side IDs are partly qualified; physical alignment to visible
barrels and the four-barrel upgrade remain unmeasured. Duplet's automatic path
did **not** simply select generic empty state 49.

### Bastard: unload, refill, chamber, interruption

Trace 05's partial reload started after actual shots at
`main=27, barrel=1, reserve=48`:

| Native event / call | Before → after `(main, barrel, reserve)` |
| --- | --- |
| `start_mehanism_reload`, `start_oboyma_reload`, `clip_out` | No ammunition change at those observed calls |
| `menyaem_patrony` → `0x2E62C0(INT_MAX,1,1)` | `(27,1,48) → (0,1,75)`; existing magazine rounds returned to reserve |
| `finish` → `0x2C31D0` → `0x2E62C0(INT_MAX,1,0)` | `(0,1,75) → (30,1,45)`; fresh native load drawn from reserve |
| HUD completion/reconciliation | Returns to idle state 0; no extra debit |

The magazine wrapper's fourth argument materially changes behavior. Passing a
generic refill on every apparent insertion event would violate this contract.
`+0x448` is the main count, not the complete loaded quantity; `+0xB38` is separate.

In trace 06, an ordinary weapon-wheel selection changed current state 9→13
**after unloading and before finish**. The Bastard remained `(0,1,72)`, then
state 14 while inactive. No refill followed that interruption. Selecting it
again passed through state 12 and returned to idle with `(0,1,72)` unchanged.
A later ordinary reload completed correctly. A shorter attempted early switch
in trace 07 did not change weapons and the reload completed; this is **not**
evidence that cancellation before unloading is safe or impossible.

Trace 07's empty automatic reload and trace 08's limited reserve establish:

- Firing drained the chamber as well as the main count. Generic empty reload
  state **49** was selected by `0x2BAF00`, unlike the partial case's state 9.
- With 39 reserve, finishing an empty reload produced `(29,1,9)`: 30 total.
  Tactical reload had produced `(30,1,39)`: 31 total. Preserve that distinction.
- With only 9 reserve, another empty reload produced `(8,1,0)`. It did not invent
  a full magazine or a tenth round. No explicit reload button was sent during
  either of these empty scenarios.

These are the observed Bastard/save/attachment configuration. They do not prove
all magazine guns, capacities, military ammunition, or upgrades use the same path.

### Automatic reload and callback ownership

The configuration loader `0x2C72B0` reads the native `auto_reload` setting into
configuration byte `+0x124A`. Static consumers include `0x2B88C0`, predicate
`0x2BAA90`, Duplet override `0x2F3F60`, and the revolver region `0x300B3D`.
This is distinct from the `auto_reload_disabled` string loaded into a different
object at `+0xC45`; the similar names are not interchangeable control points.

LIVE trace 08 proves the Bastard chain:
`0x2E9810 → 0x2B80C0 → virtual +0x1188 (0x2B88C0) → virtual +0x12F0
(0x2BAF00)`, with the request observed under the auto handler and empty counts.
Static `0x2B88C0` checks empty ammo, ownership, configuration and reserve before
that request. Static Duplet `0x2F3F60` instead writes target state 9 through
`0x26BFC0`; live trace 04 establishes its resulting automatic transition.
Do not globally change shared configuration or intercept only action 31.

Input/current-state/HUD callbacks were observed on thread 36968. Animation
callbacks and ammo transfer ran on workers including 33528, 33296 and 37028.
There is **no evidence for a single universal callback thread**. A future adapter
needs ownership/lifetime validation, an acknowledged request sequence and a
per-reload transaction identity; an animation worker must not consume an
unvalidated render-thread gesture or retain a pointer through a scene change.

### Revised implementation gate

The measurements support a weapon-specific native adapter with separate native
unload and refill acknowledgements, chamber-aware snapshots, automatic-reload
arbitration, repeated-event handling and interruption/lifetime rules. They do
not yet authorize arbitrary native function calls or establish an indefinite
animation hold. Next qualification must measure a narrowly scoped waiting and
resume boundary, then firing/selection/save-load behavior around it, before
adding physical parts. Native reload remains the fallback for every unsupported
weapon or unqualified state.

## Access failures during additional weapon qualification

After the successful Lost Tunnels measurements, returning to the main menu left
that owned C25 session unresponsive. A retained read-only thread snapshot shows
native waits and a worker in `WorldStaticNative::Cache::Gather`. This identifies
an observed wait location, not a diagnosed root cause or a proved C25 regression.
Normal close did not finish; only the task-owned process was terminated. No
reload observer remained attached at that time.

A separate flat native control temporarily preserved the local C25 DLL outside
its load name, retained the isolated launcher/save guards, and selected Front
Line through ordinary menus. Chapter confirmation exited before creating a
checkpoint. A second control added exit observation only and recorded an access
violation at native RVA `0x2958B`, OS exit status `0xC0000005`. C25/OpenVR were
absent from both flat controls. The exact C25 DLL was restored after each trial;
receipts are `flat-control-restored.json` and `flat-control-restored-02.json`.

Static tracing joins the fault to stream deserialization through `0x698490`
and `0x698790`. Caller `0x3F1790` builds `content\\scripts\\<name>.bin`, asks
virtual filesystem entry `0x6475F0` for a stream, then deserializes it without a
null guard. An unavailable script stream is a hypothesis; the requested name,
lookup result and cause were not captured. Do not fix this by bypassing a null
check, changing archives, or assuming the reload investigation caused it.
The 32-file research profile was unchanged by the first failed chapter attempt;
no Front Line fixture was produced.

Ignored receipts include `menu-return-thread-snapshot.json`,
`menu-return-exit-receipt.json`, `flat-control-module-receipt.json`,
`flat-control-profile-delta.json`, `flat-control-exit-native.jsonl`, and the
second launch's `exit-status.json`. These are access limitations, not manual
reload acceptance failures. The next route uses retained, already serialized
Legacy checkpoints instead of creating another chapter fixture.

## Retained checkpoints and Kalash observations

The retained Legacy save census found serialized autosaves for several levels;
`retained-legacy-checkpoint-census.json` records paths, level tags and hashes.
The Cave-start checkpoint from the prior holster investigation loaded under C25
in a separate cloned research profile. Its three gun tables were `0xA5D970`,
`0xA6F4B0` and `0xA7DD60`; wheel and inventory receipts are retained. Those guns
were not reload-qualified or assigned display names solely from their tables.

A second separate clone used the retained Defense autosave from
`Builds/lighter-earlier-levels-20260930/saves-before`. It loaded normally and
provided the scoped Kalash specimen, whole-object table `0xA454A0`, item type 2.
Wheel capture `defense-wheel-01.png` joins the displayed equipped rifle to the
coherent native inventory and reload methods. No source profile was replaced.
The other conventional gun, table `0xA4FF50`, shared the exact same native stock
object. Its display identity remains provisional; shared stock is direct evidence.

Kalash class method `+0x12E0 -> 0x2F54F0` calls magazine wrapper `0x2E62C0` and
adds visual bookkeeping. The observed getter/setter/request contracts are the
same base functions used by the qualified Bastard. This is a measured class
join, not an assumption that all rifles are interchangeable.

- Trace 09: three actual shots left `(26,1,17)`. Partial state 9 unloading made
  `(0,1,43)`; finishing made `(30,1,13)`. Thus the observed tactical load is 31.
- Trace 10: firing empty selected state 49 automatically. Two native requests
  arrived before the current-state transition, without two ammo transactions.
  With 13 reserve, finish produced `(12,1,0)`.
- An ordinary checkpoint reload replaced the player, equipment and gun object
  addresses and restored the saved `(29,1,17)` Kalash. Receipts before and after
  are `defense-inventory-01.json` and `defense-inventory-after-checkpoint.json`.
  A raw pointer or table alone cannot be a persistent session identity.
- Trace 11: selection changed Kalash current state 9 to lowering state 13
  **before** its unload event. The late unload still changed `(26,1,17)` to
  `(0,1,43)` in state 13. No replacement fill followed. It settled inactive in
  state 14. The newly selected gun saw the same stock object/quantity 43.
- Trace 12: reselecting the Kalash passed through state 12 and returned to idle
  0 with `(0,1,43)` retained. No timed reload silently completed afterward.

The late unload means that losing active selection does not prove the old
transaction has stopped changing ammo. Reconcile a still-live old weapon and
stock until its native callbacks settle; generation invalidation must also
prevent dereferencing a destroyed object after checkpoint/scene changes.

`native-conservation-summary-02.json` adds traces 09 and 10 to the earlier
summary: **51 nested native call entry/leave pairs**, not 51 independent reloads.

## Private native control: idle magazine loading and unloading

These probes go beyond observation: they explicitly call one qualified native
method per run. They are ignored research fixtures, not a deployed manual-mode
implementation. No production source, ammo field or configuration byte is
written. Exact executable/C25 hashes, saved native entry bytes, concrete class,
player/equipment/weapon/stock identity, readiness, quiet equipment and native
menu/restriction contracts gate each call. A one-shot guard prevents replay and
the command expires if it cannot run in the bounded qualification window.

The first fill control (13) expired without issuing a command. Its chosen
native auto-check callback was not invoked in this idle state. Do not describe
that callback as a universal per-frame dispatch point. A separate read-only
snapshot verified that the readiness/restriction gates were satisfied.

The subsequent controls use C25's existing input dispatcher in its native input
callback, rather than a newly created gameplay thread. Sealed matching DLL/PDB
symbols locate `VRPose::DispatchPendingNativeFlashlightAction` at C25 RVA
`0x1C3920`; the live bytes also match that exact DLL. The source already dispatches
pumping, holstering and other native equipment requests there. Symbols and
preflight evidence are in `c25-input-dispatch-symbols.json` and each control log.

| Control | Native action and actual result `(main, chamber, reserve)` |
| --- | --- |
| 14 | `0x2F54F0(weapon,7,1,0)` while idle: `(0,1,43) -> (7,1,36)`, return 7; no reload graph started |
| 15 | `0x2F54F0(weapon,INT_MAX,1,1)` while idle: `(7,1,36) -> (0,1,43)`, return **30** |
| 16, ordinary input observation | Firing the remaining chamber triggered ordinary empty reload: `(0,1,43) -> shot -> (0,0,43) -> (29,1,13)`; full empty load 30 |
| 17 | Same native unload from idle: `(29,1,13) -> (0,1,42)`, return 30 |

Controls 14/15 stayed in idle 0 with target/pending 0 for the remainder of their
15/20-second probes. The counts conserve ammunition. Control 15's return value
is a native preview/result, **not** the number of rounds actually unloaded:
only seven rounds moved even though the method returned 30. Acknowledgement
must use coherent before/after outcomes, not interpret every return as a debit.

This supplies a better candidate seam than freezing the complete animation
system: qualify physical manipulation while the firearm remains in a coherent
native idle state, and invoke class-qualified native transfers at actual action
boundaries. Empty insertion/chambering, ammo reservations and type changes,
interruptions, native automatic requests and rendering ownership still require
separate proof. These narrow controls do not establish a shipping API or feel.

### Failed automatic gate and baseline recovery

Control 18 attempted to redirect execution from native `0x2B8974` to the existing
no-reload epilogue `0x2B89CC` by editing the instrumented context's instruction
pointer. The gate was reached twice but native requests still selected state
49 and reloaded normally: `(0,1,42) -> shot -> (29,1,12)`. It did **not** suppress
automatic reload and must not be reused as a working control.

The probe detached all hooks. The known serialized Defense checkpoint was then
loaded again before further experimentation. No C25 binary/configuration was
changed. Inspection of the exact instrumentation version, Frida 17.24.3, explains
the failed redirection: its x86 interceptor epilogue discards `GumCpuContext.xip`
and resumes through a separately selected `next_hop`/invoke trampoline. Changing
`rip` in this listener does not change that resume route. The source receipt is
`frida-control-flow-source-receipt.json`; see the pinned upstream
[interceptor epilogue](https://github.com/frida/frida-gum/blob/17.24.3/gum/backend-x86/guminterceptor-x86.c)
and [next-hop selection](https://github.com/frida/frida-gum/blob/17.24.3/gum/guminterceptor.c).
Do not try a nearby program-counter edit as another speculative fix. A future
probe should use a qualified request boundary with ordinary forwarding for
unowned/native actions and explicit outcome checks.

### Successful automatic arbitration and empty native loading

Control 20 tried to qualify the request by an expected native return address.
It forwarded the request because that guard did not match; normal empty reload
followed. Static tracing establishes a tail jump from `0x2B897E` to the request.
The raw observed return address was an instrumentation trampoline. It cannot
identify the automatic origin reliably. The probe was removed and a fresh
process loaded the known checkpoint before the next control.

Control 22 instead qualified the concrete owner and the actual per-thread
native call scope, using `auto -> request`. A bounded request replacement
forwarded every unowned request through the original function. After unloading
the initial magazine, firing the remaining chamber produced `(0,0,46)`.
Two automatic requests were suppressed, target stayed 5 rather than selecting
reload 49, and the gun settled idle with no ammunition transfer. It remained
`(0,0,46)` after expiration/removal of the gate, independently checked in
`empty-idle-after-auto-gate.json`. This proves that narrow private control;
it is not complete manual-mode or other-weapon arbitration.

Control 23 then called the native bounded fill with seven while completely
empty: **`(0,0,46) -> (6,1,39)`**. Thus this Kalash method chambers a round as
part of empty loading. A physical bolt requirement cannot be implemented by
calling it at magazine insertion and pretending the gun remains unchambered.
Prefer investigating a deferred native commit at the cycling boundary, backed
by an explicit reservation and firing policy. Do not write a chamber byte.

Control 24 used ordinary reload after all replacements were removed:
`(6,1,39) -> (0,1,45) -> (30,1,15) -> idle`. Native fallback remained functional.
Control 25's ordinary partial reload ended `(30,1,13)`; its scheduling trace
also captured the real worker behavior described next. Receipts include
`private-control-22-auto-scope.jsonl`, `private-control-23-empty-fill7.jsonl`,
`private-trace-24-native-fallback.jsonl`, `private-trace-25-scheduling.jsonl`,
`private-control-26-hud-unload.jsonl` and `private-control-27-hud-fill.jsonl`.

### Native command phase: callback ownership, not a fixed thread ID

The input dispatcher migrated between **14 worker IDs** in the bounded control
25 scheduling capture. Native animation events and transfers were inside the
gun HUD update call chain, including `0x26A140 -> ... -> finish/transfer`.
Do not cache an OS thread ID or assume the input callback is the only owner of
native ammo. Input and render callbacks must publish requests, not both perform
transactions independently.

Controls 26/27 executed once on return from the **qualified owned gun's
`0x26A140` HUD update**, with concrete player/equipment/gun/stock/HUD identity,
idle/quiet-state guards and expiration:

| Control | Native action and measured outcome |
| --- | --- |
| 26 | Unload: `(30,1,13) -> (0,1,43)` |
| 27 | Bounded fill 30: `(0,1,43) -> (30,1,13)` |

Both completed and detached; the pair restored the pre-26 ammo state. The
native caller was `0x26B3B1`. C25 already wraps HUD application through
`NativeWeaponLocomotion.inl` at `0x26B010`, providing an integration lead that
may avoid an additional hook. Qualification of an actual production queue,
scene destruction, overlapping jobs and ammo reservations remains necessary.
The stock writer `0x2B2720` performs a plain quantity store before bookkeeping;
the function itself does not establish an atomic reservation across weapons.

### Kalash magazine: native resource, skeleton and phase join

Read-only `kalash-hud-bindings-01.json` joins the live qualified Kalash to:

- Primary `dynamic/hud/weapon/ak/ak`, 52 bones.
- Separate rigid child `dynamic/hud/weapon/att/att_magazin_1`, one bone.
- Separate mount and optic children, which must retain their own ownership.

The HUD owner is checked against `weapon+8`, model/resource virtual methods
against the supported executable, and the current inventory/cache against the
same weapon. Native `hud+0x80` supplies the parent; `+0xC0` is not substituted.
The collision gun cache was uninitialized in this fixture, so it is **not**
presented as collision or final VR alignment acceptance.

The current Legacy catalogue and archive payloads were read without altering
them. AK model/mesh and the magazine model exactly match the older retained
extracts (`ak-current-asset-provenance.json`). The magazine model contains its
mesh inline; an assumed separate `.mesh` path was absent. Its LOD0 draw is
**2,184 indices**, weighted only to its own bone 0. No asset path was invented
to bypass that distinction.

The actual version-20 AK skeleton has bone **49 `pul32`**, with cartridge
bones 2–46 and spring bones 47/48 under that subtree. Bolt 51 is separate.
`kalash-magazine-subtree-audit.json` validates the packed native vertex weights:
1,720 vertices in the main rifle part belong to the moving spring subtree;
none of its vertices or triangles mix that subtree with fixed receiver bones.
The two cartridge parts also belong entirely to the subtree. Moving only the
rigid child would therefore leave native cartridges/spring behind. The static
partition supports investigating a shared part delta, not moving the receiver
or inventing replacement geometry.

`kalash-attachment-native-02.jsonl` captured 222 HUD-update samples through an
ordinary partial reload. The attachment can still contain a different update
phase there. `kalash-attachment-render-03.jsonl` instead captured 221 samples
at the actual rifle draw entry (19,221 indices), including firing, native
unload, refill and return to idle. In that render-phase capture:

`inverse(skin49) * inverse(gunParent) * magazineParent`

stays constant within a maximum element range of **0.00001472 native units**,
using the **second 3x4 matrix** in the 144-byte bone record (`record+48`). The
other two matrices did not retain that invariant through the reload. This
measures the attachment's actual relationship to the current skin transform;
it is stronger evidence than a bone name or a startup bind pose. The child and
cartridges/spring need a coherent render-phase snapshot and matching delta.
Visibility, both-eye/final shader ownership and detached-hand poses still need
their own prototype evidence. No native pose was overwritten by these captures.

The private driver's build receipt says `renderModelProfile=generic`. Runtime
readback shows `generic_controller`, no ready named components, and eight invalid
named attachment-pose samples despite valid device roles and head tracking.
That explains the unavailable precise C25 controller mount in this fixture.
The world/native-parent observations above remain useful; these generic-driver
captures do **not** prove final VR hand alignment or collision. Qualify a
private fixture with real named component metadata before such acceptance.

### Normal/military rounds and an idle native type-switch sequence

The concrete magazined input override is `0x2E6230` with receiver
`weapon+0x700`. It handles action 73 (golden) through virtual slot `0x14C8`
(`0x2E6AF0`), and action 74 (normal) through `0x14C0` (`0x2E6AA0`). Both
retain native eligibility before selecting reload target 49. This override
must be accounted for separately from the base `0x2BFB80` handler.

Control 28 invoked native action 73 from the owned HUD phase. The initial
normal gun `(30,1)` and reserve 6 unloaded **all 31**, including its chamber,
to normal reserve 37. The selected stock object changed to the military pool
with 396, and the completed empty reload produced `(29,1)` with military
reserve 366. Control 29 selected normal again: all 30 military rounds returned
to its pool, normal reserve became 37 before loading, and the gun finished
`(29,1)` with normal reserve 7. Independent pool readback found military 396.
No round was converted and neither pool was credited twice.

The observed class field `+0xCA8` was 0 for settled normal, 1 while requesting
golden with the old normal load still present, 3 for settled golden, and 2 while
requesting normal with the old golden load still present. These meanings are
qualified only by this class/action trace. Do not write the field as an API.
Stock `+0xA50` changes with the native selected pool; a cached stock pointer
must not survive type selection blindly. The chamber is not preserved through
these native type changes as it is through an ordinary same-type tactical load.

Controls 30/31 sent short/long Use/Reload inputs at the resulting full 30-round
gun. They reached native action 35 (Use) and caused no reload or ammo change.
They are input observations, not proof of a universal hold duration or failed
native transfer. The final restored baseline for the next control was normal
`(29,1,7)` plus military reserve 396.

Control 32 tried to gate target 49 while invoking the selection action from
Frida's HUD-return listener. The action bypassed the nested hooks/replacement,
started an ordinary reload, and the probe aborted. All hooks were removed;
the already-qualified native normal action immediately restored the baseline.
`private-recovery-32-normal-baseline.jsonl` and independent pool readback record
the recovery. No guessed counter/type writes were used.

The exact instrumentation source explains that failure: Frida 17.24.3 holds
`gum_interceptor_guard_key` through listener `on_leave`, and an invocation
encountering that same guard goes directly to its original trampoline,
bypassing listeners **and replacement**. `traps:all` does not clear this TLS
guard. See the pinned [native interceptor implementation](https://github.com/frida/frida-gum/blob/17.24.3/gum/guminterceptor.c)
and [native-call implementation](https://github.com/frida/frida-gum/blob/17.24.3/bindings/gumjs/gumquickcore.c).
Receipts are `frida-native-call-source-receipt.json`. Direct-control before/after
snapshots remain evidence; absent nested callbacks are not proof that native
code did not execute.

Control 33 therefore rewrote two **private ordinary native Use press/release
inputs** to actions 73/74 at the exact qualified magazined handler. The game
executed the action after the input-entry listener returned. Scoped target
gates then observed the actual `magazine_input -> gold_select/normal_select ->
target` call chains and suppressed only their target 49. Four transfer commands
ran separately in the owned HUD update. No native state, ammo or type byte was
directly overwritten.

| Step | Idle native outcome: magazine/chamber; normal reserve; military reserve |
| --- | --- |
| Start | `29/1; 7; 396`, normal |
| Select golden, gate its timed graph | `29/1; 7; 396`, pending golden |
| Native unload/type reconciliation | `0/0; 37; 396`, golden |
| Native bounded fill 7 | `6/1; 37; 389`, golden |
| Select normal, gate its timed graph | `6/1; 37; 389`, pending normal |
| Native unload/type reconciliation | `0/0; 37; 396`, normal |
| Native bounded fill 30 | `29/1; 7; 396`, normal, exact starting state restored |

Current, target and pending state remained idle at every command boundary.
The two empty periods each lasted over one second before the next fill; no
automatic request occurred in those idle periods, so control 33 does not add
an automatic-gate success. Control 22 is that separate proof. Twelve before/after
ledger checks conserve **37 normal and 396 military rounds** through all six
steps (`typed-idle-conservation-summary-33.json`). These are six native stages,
not twelve independent reloads. Byte-sized selector results must be read as
such; unused upper return-register bits are not meaningful.

This supports an idle adapter using native type eligibility, narrowly scoped
selection/automatic arbitration, class-qualified unloading and bounded loading.
It does not yet qualify a carried reservation, firing while a type is pending,
save/load in each physical stage, other gun classes, concurrent inventory
changes, final visibility or headset handling. Pending type selection must
not be treated as an unchanged ready-to-fire state in a physical adapter.

## October 27 closeout: native foundation complete, C25 preserved

The requested initial native-foundation investigation is complete for the
scoped Kalash implementation plan. Other weapon profiles and a complete
physical reload remain future implementation/qualification work. No user
reproduction was required, and no physical prototype is claimed as accepted.

All probes were detached. A fresh read-only check matched twelve selected
native/mod probe entry points to the captured executable or sealed C25 bytes,
including both replaced target/request methods. The game exited through its
ordinary Quit Game menu; its isolation supervisor exited too. The task-owned
private SteamVR session was closed normally. Input helpers neutralized their
buttons; the final quit helper lost scene focus as the game exited, which is
not an unacknowledged gameplay command.

`Builds/native-reload-20261027/final-preservation-20261027.json` verifies:

- All six installed baseline files match, including the exact Legacy executable,
  C25 DLL, OpenVR DLL and three settings files. No new feature build was installed.
- All 32 files in the original isolated Legacy profile match; experiments used
  separate research clones and retained checkpoints.
- Normal SteamVR registry/settings match the receipt taken after the earlier
  authorized normal-session shutdown. Private simulator settings were separate.

The ignored evidence, failed-control recovery receipts and cloned fixtures are
retained. Next-Gen remains parked. No publication or push was performed.

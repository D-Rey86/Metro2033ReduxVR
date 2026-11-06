# MR66: gameplay-to-menu deadlock repair

This follows the captured Steam MR65 deadlock described in
`MENU_RETURN_DEADLOCK_2026-11-04.md`. The render thread held Metro's render
lock while loading an uncached decorative collision mesh; the streaming
thread held the archive lock while waiting for that render lock. Both owners
were identified in Dustin's frozen process. The lookup was ordinary hand
collision, not a manual-reload transaction.

## Repair

`WorldStaticNative::Cache` now attempts the exact native archive and resource
cache locks without waiting before entering the existing synchronous native
loader. If either belongs to another thread, the resource remains pending and
is retried on a later frame. Already cached resources remain available. A
completed missing-file lookup still uses the existing negative cache. Native
scene collision, resource references, eviction and reset semantics remain.

The two lock addresses are qualified by additional exact Legacy instruction
signatures. Native recursive acquisition is supported; nested `__finally`
blocks release our acquisitions on normal return or SEH unwinding. No new
thread, GPU resource, camera, query, per-frame log or formatted status string
is added. Cached meshes incur no additional native lock acquisition. This is
a targeted prevention of the captured lock cycle, not asynchronous streaming.
A newly encountered decorative mesh can temporarily lack its supplemental
collision while either lock is busy; existing cached and native scene contact
continue. The shared cache also covers dropped-magazine collision.

Production changes are limited to `WorldStaticNative.h` and the new
`WorldStaticResourceAccess.h`. The test runner registers one new synchronization
suite. All MR65 reload, hand, rendering, R3, wrist-flick, Shambler and disabled
two-hand-support source is unchanged from the preserved MR65 baseline.

## Verification

- Enabled and disabled Release builds pass; test harness is disabled.
- All 86 C++ suites pass. The final resource-access suite passes 523 checks,
  including 100 deterministic recreations of the captured two-thread lock
  cycle, cache-lock contention, recursive ownership and SEH cleanup.
- The suite executes actual production `Cache::Gather` with bounded native
  stubs: busy misses retry, a different cached mesh remains bound, same-frame
  reuse works, later successful loads and reset balance references, and
  completed missing lookups remain negative cached.
- Private SteamVR/isolated Frontline initialized the unmodified native
  signatures and loaded actual two-part cable collision meshes.
- During the observed menu return, all 11 loader calls owned both required
  locks on the calling thread. The exact `static\winter\block_ice09` mesh
  from the original deadlock loaded successfully. No ownership violation was
  observed. No natural lock contention occurred in this sample; the busy
  case is established by the deterministic synchronization tests.
- Three Frontline-to-native-menu transitions completed. The second and third
  ran with both loader hooks removed; each retained qualified collision,
  replaced scene/resource bindings, loaded `block_ice09` and continued frame
  advancement in the native main menu (64 and 63 additional frames in the
  final one-second observations). These use registered native `quit_menu`
  and `gameload auto_save`, with ordinary private-controller confirmation.

The initial current-save run did not exercise collision loading. An early
observer on native `73B810` also invalidated the loader's instruction signature;
that run is excluded. The game was restarted, initialization was first verified
without hooks, and observation began only afterward. These diagnostic failures
did not change production source. Subsequent transitions use no loader hooks.

This is focused native/runtime verification with a private null-HMD simulator,
not physical-headset visual, reach, comfort or performance acceptance. It does
not establish that every possible menu freeze has the same cause.

## Build and recovery evidence

Evidence directory: ignored `Builds/menu-freeze-20261104/`.
MR66 enabled DLL SHA256:
`36399b7020fd4148ec668e59f8b60e7e657237a54f64a18df16d9d60a690c2c6`.

`before-mr66-source/manifest.json` preserves 87 baseline source/document files.
`before-mr66-install/manifest.json` preserves 373 current installed/protected
files, including MR65 DLL/PDB, settings, assets, user profiles and runtime
configuration. `trial-seed-preservation.json` and `frontline-seed.json` protect
the source profiles used for disposable test copies. Never restore old saves
or settings merely to roll back the DLL.

Runtime evidence includes `runtime-initialized-unhooked.json`,
`runtime-menu-return-1.json`, `runtime-observer-stopped.json`, the later
`runtime-gameplay-*`/`runtime-menu-return-*` records and
`runtime-transitions.log`. Build/source/install seals and final preservation
receipts are retained in the same directory. No commit, push or publication.

MR66 is installed and manual reload remains enabled in Steam (primary) and
isolated Legacy. Both DLL/PDB hashes match the build seal and the canonical
Legacy launcher pin matches MR66. Existing assets/settings and original saves
are preserved. All owned games/helpers/private SteamVR are closed; native games
used ordinary registered `quit`. No SteamVR version, KAT or runtime-selection
change was made. The authorized shutdown of the original SteamVR session wrote
only `LastKnown` runtime metadata in its configuration; user preferences were
not changed or restored from an older snapshot.

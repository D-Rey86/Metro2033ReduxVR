# Menu-return freeze: confirmed native lock-order deadlock

**Subsequent repair:** MR66 is implemented, verified and installed. See
`MENU_RETURN_FIX_MR66_2026-11-04.md`. The report below records the original
read-only diagnosis before Dustin requested implementation.

Read-only investigation of Dustin's frozen Steam session, PID 34604, on
November 4. Installed MR65 DLL SHA256 is
`f1ece64e6755c811dcf79abfc405d6fdf44bc69639c101809a3283be7136043c`.
No production code/build/settings changes, injection, runtime operation or
game closure occurred. Preserve the user's session; the historical PID alone
is not authorization to operate a later process.

## Proven cause in this session

Thread 20468 draws the left hand through `HackerContext::BeginLeftHandBonePalette`
and `VRPose::ConstrainWorldHandInEyeChart`. `WorldCollisionRuntime::Solve`
calls `WorldStaticNative::Cache::Gather`, whose uncached-resource branch invokes
native `73B810`, then `73ABA0`, and opens
`content\meshes\static\winter\block_ice09.nxcform33x`.

The render thread owns native critical section `metro+D23A20`, but blocks at
`640018` acquiring archive critical section `metro+D04268`. Thread 26704 owns
the archive lock inside `6401C0`'s streaming callback, calls through `DF460`
into `7E96B0`, and blocks at `7E96EF` acquiring the render lock.

Both critical sections have recursion count 1 and owner IDs that establish the
closed cycle. A separate later ReadProcessMemory observation confirms unchanged
ownership. Main thread 43500 waits on native worker completion. This is a
permanent mutual wait, not merely slow loading. It is timing-dependent: the
collision cache miss and archive streaming must overlap.

The mod call that introduces archive access while rendering is
`ThirdParty/3Dmigoto/DirectX11/WorldStaticNative.h:101`. Its existing rule to
release the spatial lock before resource lookup does not address the outer
native rendering lock. The same lookup exists in commit `a6bfbcd` (October 23).
The October 26 native-reload investigation recorded a menu-return freeze in
`Cache::Gather`, but did not then establish lock ownership. That earlier
observation supports historical relevance, not proof of an identical old cycle.

## Evidence and repair boundary

Ignored evidence: `Builds/menu-freeze-20261104/`. Full 5.6 GB dump,
`diagnosis.json`, `stacks-unwound.json`, `native-lock-paths.asm`, and
`live-lock-confirmation.json` are retained. Offline StackWalk64 uses the exact
dump's AMD64 exception tables. `stacks-scan.json` contains possible return-address
scans, not verified call chains; notably its apparent manual-reload constraint
entry is not present in the actual unwind. The proven path is ordinary hand
world collision, not a magazine operation.

The fix must prevent blocking archive/resource acquisition under render
ownership. Qualify a safe acquisition/lifetime boundary before implementation;
preserve cached decorative-mesh contact and existing native scene collision.
Review both ordinary collision and dropped-magazine users of this cache,
including eviction/reset/release paths. A cached menu-state check alone is not
a complete lock-order fix. No candidate has been implemented or verified yet.
No claim is made that every possible menu freeze has this cause.

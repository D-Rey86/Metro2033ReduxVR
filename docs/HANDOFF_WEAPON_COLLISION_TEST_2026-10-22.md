# Weapon collision test handoff

Branch: `codex/weapon-collision`, based on accepted C127/main `b94f431`.
This supersedes the October 21 handoff's installed-build statement for this
local test only. C127 remains the accepted baseline; no release, merge or push
has occurred.

## Installed and ready for a normal launch

Game: `H:/Games/Steam/steamapps/common/Metro 2033 Redux`.
Candidate: `Builds/weapon-collision-20261022/candidates/c09-feature-guard`.

| Installed file | SHA256 |
| --- | --- |
| d3d11.dll | `963880D9E94DFA6437F41EAE81C992E9EB2A050E9371B67F96FB875AB11F86C9` |
| d3d11.pdb | `8E41B331D9BF489422A843B2F4B91549DE173A1AB4F53C5AF191B7EBB5E17C71` |
| weapon_collision_shapes.bin | `E1FA0BD9D3F67D1415ACF9865A4847FF9ECE9C748DF6FA342E66EFFE0A6D43B2` |

Collision activates automatically in the admitted right-handed gameplay path
when the valid catalogue/native scene is available. No personal setting was
changed. Gun attachments and gripping hand share one rigid correction; the
other hand has an independent history. The knife blade ignores positively
identified NPC controllers, while its guard/handle and hand retain collision.
Native melee damage and the accepted alignment remain authoritative.

The last task-owned game/private SteamVR session was stopped after verification.
The normal OpenVR path registry and SteamVR settings match their original
hashes. All 32 protected non-build files, including saves and menu/calibration,
remain unchanged. Task-generated shader text/log files were archived
reversibly under `generated-root-files` and `generated-root-files-c09`. The candidate and catalogue remain
installed. If Metro presents its previous-launch safe-mode question after the
task's forced process shutdown, choose **No** to retain the accepted settings.

## Verification

All 62 C++ programs, self-contained Python/store checks, release binary audit,
production source seal and installed hashes pass. Controlled native/simulator
checks cover gun and both hand wall contact, withdrawal, holstering, regular
knife pickup/contact/release, the blade/NPC filter, native overlap recovery,
both-eye depth ownership and two-handed acquisition/contact/release. C08's
support sequence retained valid gun/hand histories, used at most four queries
per rig, and recovered on withdrawal.

C09 differs from C08 only by two feature guards around the new Helsing helper.
Both default Release and `MetroControllerGripHands=false` builds pass. C09's
fresh checkpoint/wall/withdrawal check also passes with valid histories and a
four-query maximum. Its separate clean 1,982-frame check measured median
GPU/client/frame-ready times of 5.05/4.14/9.32 ms. The detailed three-trial and
two-handed sequence results described here were collected on C08.

Three clean trials per build at the same checkpoint found no demonstrated
timing regression outside C127 variation. Candidate median GPU render time was
4.96–4.99 ms versus C127's 4.97–5.58 ms; CPU/frame-ready distributions overlap.
This null-HMD result is not physical headset performance or visual acceptance.
No additional camera, target, depth copy or scene pass was added. Research
injections were absent from the timing runs and are not release dependencies.

See [the implementation/evidence note](WEAPON_WORLD_COLLISION_2026-10-22.md)
for query budgets, asset preparation, gates and measured limitations. The final
private receipt is `Builds/weapon-collision-20261022/installed.json`.

## User testing next

1. Push/slide the gun and each hand against a wall or prop, then withdraw.
   Check comfortable contact distance, unchanged free-space alignment and
   occlusion in both eyes.
2. Repeat with a two-handed grip, reload and switch weapons. Check holstering,
   menu return and special equipment transitions.
3. Use the regular knife against walls/props and NPCs. Check blade penetration,
   hand/guard contact and the accepted physical melee damage behavior.
4. Fire an equipped Helsing with the gun blocked. Its raw-tracking bolt origin
   now shares the gun correction, but this equipped live path remains untested.

Nondefault scale, ragdolls, left-handed/special paths and other GPU/headset
combinations are not accepted by these checks. Unsupported paths yield to
their prior behavior. Do not declare this a release based on static/simulator
checks alone.

## Reversible recovery

`Builds/weapon-collision-20261022/restore-c127.ps1` restores the exact preserved
C127 DLL/PDB pair with Metro closed. It verifies both current C09 hashes and
both baseline hashes, then backs up C09 before restoring. It refuses to
overwrite a later build. It preserves current saves/settings and leaves the
extra catalogue, which C127 does not load. Do not restore old subsystem trials
or the October 21 C126 recovery snapshot over this work.

The initial 34-file manifest is `baseline.json`; fresh paired backups precede
each installation, including `before-c09-feature-guard`. Private geometry,
native dumps, timing CSVs, probes and captures remain outside Git.

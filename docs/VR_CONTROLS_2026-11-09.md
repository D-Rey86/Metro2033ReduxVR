# VR controls handoff — November 9, 2026

Candidate02 from `Builds/vr-controls-20261109` is installed on the existing
`codex/legacy-misc-fixes` branch. Three requested changes are available.

- **Controls → Seated Mode** saves for the next Metro launch. It yields native
  capsule motion from physical leaning and disables the automatic crouch pulse.
  Head and hand tracking, stick movement and the existing crouch button remain
  available. Startup uses the existing tracked pose reference. The switch is
  latched at startup to avoid transferring native crouch and roomscale anchor
  state midway through a session. Default is off.
- **Controls → Hand and Weapon Collision** applies live and defaults to on.
  It gates the existing VR contact solver and its shared tracking correction.
  Native character collision and blade hit detection use separate paths.
- **Gamepad vibration** now routes Metro's virtual controller's left and right
  motor envelopes to the corresponding tracked controllers. The game already
  calls XInputSetState through its ordinal-3 import. The previous virtual pad
  hooked state and capabilities and left this output with the real XInput
  backend. The new hook forwards other pad slots to that backend and transfers
  one packed motor pair to the existing controller poll. OpenVR pulses reuse the
  device indices from that poll and are bounded to 3,999 microseconds, with a
  10-millisecond minimum interval. Zero requests stop further pulses.

## Verification

Both Release x64 variants built with the test harness disabled. Public-source
tests and the release asset audit passed, including all 48 reload resources.

The isolated copy used the existing OpenVR session at its recommended
3160×3360 per eye. The game submitted successfully. Its private fixtures
exercised the following paths.

- Menu navigation toggled collision off and on, toggled the saved seated choice,
  and reset Controls. The live seated choice stayed latched until restart.
- In a loaded Lost Tunnel fixture, a private probe admitted the gameplay gate
  so the test could reach the native solver with the controllers asleep.
  Collision availability went on, off, on as the menu changed. The seated
  roomscale path yielded and retained native velocity. The automatic crouch
  pulse stayed off. Three button taps still produced three crouch button pulses
  through the existing pad publication path.
- The original build called XInputSetState at the native output and reset
  sites. The candidate accepted two distinct requested motor speeds and issued
  the corresponding bounded pulses at the real OpenVR API boundary using
  simulated controller indices. A one-sided request stayed on its own side.
  After zero, the observed pulse count stopped increasing. A separate temporary
  fixture supplied two known amplitudes at the game's existing envelope read.
  The native conversion submitted 65,535 and 32,767 to the installed hook,
  which returned success. The fixture restored the sampled engine fields.

Physical headset comfort, felt vibration, and vibration coverage for individual
gameplay effects remain unverified. The test drove controlled motor envelopes
and intercepted the simulated pulses before hardware dispatch.

## Left-handed mode

This section records the earlier controls build. The subsequent implementation
and its verification are in [the left-handed mode handoff](LEFT_HANDED_MODE_2026-11-09.md).

The historical flag changes the controller used by legacy weapon aiming.
Startup deliberately clears that flag. The newer palm mount, arm solver,
world contact, body grab, manual reload, melee knife and mounted turret paths
exclude it, while holstering still assumes the right shoulder and grip. The
old flag cannot provide the requested complete mode. It remains retired.
**Swap Analog Sticks** remains independently available in Controls.

A full implementation needs a shared weapon/support role assignment at input
and pose acquisition, anatomically correct weapon and support hand rigs, and
explicit mappings for the body contacts and return haptics. The left-handed
route needs its own measured hand/weapon mount and runtime checks for aim,
holster, reload and other interactions before exposure in the menu.

## Installation and rollback

Installed in ordinary Steam Legacy and `D:/Metro2033VR-Experiments/Legacy`.
The isolated launcher pins this DLL. The existing Steam and isolated menu
settings were verified byte for byte after the isolated fixture settings were
restored. The owned game closed and the pre-existing SteamVR processes remained
running. See `Builds/vr-controls-20261109/installed02.json` for exact paths.

| File | SHA-256 |
| --- | --- |
| `d3d11.dll` | `52cf27a64825fdd3814734af6b00cbf66e1cb6d4570b0f4083d15c4540b1db9c` |
| `d3d11.pdb` | `a223a7d01d3430ef02573a59a2bbbab95a7cd86f67700c3a189b4be81214550b` |
| `metro.exe` | `183ef65212e351c55a2832c3f3c8b04616b153697913d33b1e27683163f14e15` |

`Builds/vr-controls-20261109/baseline` holds the previous knife build's paired
DLL/PDB, the launcher and the two menu settings backups. Restore the DLL/PDB
pair and launcher pin together with Metro closed. Preserve any settings changed
after this handoff. The exact source seal, tests, native disassembly and fixture
receipts are in the same evidence root.

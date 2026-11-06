# Chapter and reload regressions in MR81

## Hands and scripted scenes

- Tower uses the measured opening-outfit finger joints and the existing left-hand grip solver. Its palm, wrist and forearm retain their calibrated placements. The reload grip is available before the ordinary hand mesh takes over. In the Tower checkpoint, physical removal moved 18 rounds to reserve, a fresh magazine seated, and R3 released it.
- Hunter keeps the authored photo and standing animation. After that animation, both tracked hands render while the inventory is still locked. Chase uses the same unarmed hand path before the first weapon becomes available. Both scenes were checked in both eyes, with finger response captured in Hunter and Chase.
- Black Station's surrender animation uses separate sleeve and hand draws. MR80 suppressed the hand draw in 317 sampled frames. Restoring only that draw during the measured player track brought back the native open hands. MR81 issued both eyes' hand draws in all 696 observed frames with the paired sleeves. The native animation, mask and camera path were retained. Both eyes were inspected during the raised-hands sequence.

## Reload and weapon checks

| Item | Runtime evidence |
| --- | --- |
| Automatic reload and weapon draw | Native automatic reload is intercepted at its player-owned input and draw entry points. Empty Kalash, Shambler and Duplet stayed empty after firing. Empty VSV and Bigun stayed empty on draw. The native Revolver automatic branch is covered at its specific state-transition caller. |
| Duplet and Revolver | The two eyes now share receiver matching that accounts for measured world-to-view rounding. The open Duplet kept its patched body and rounds through 229 turning frames. The Revolver showed three live rounds after firing, ejecting the spent round and loading one, with both eyes patched during the turn. |
| Shambler | Both shell parts replay from the measured detailed shader path. Both eyes showed reserve shells in the pouch. Existing unloading behavior is retained. |
| VSV | Body, cartridges and optic used one mount per frame across a stick turn. A full empty reload on MR81 passed physical removal, fresh insertion, full charging-handle travel and spring return. Ten rounds became nine in the magazine and one in the chamber. R3 preserved the chambered round and returned nine to reserve. The gun-first draw can use the previous completed hand sample for the bolt, with at most one frame of visual latency on that path. |
| Abzats | Rear latch and cover opened in the Cave checkpoint. R3 removed the box, a fresh box seated, and closing the cover and latch restored 20 loaded rounds with 36 in reserve. |
| Helsing | A carrier seated 4 cm and 36 degrees from exact alignment and transferred eight rounds. R3 released it again and restored the reserve. |
| Bigun | The native loop and barrel with both stock attachments were recognized. The empty path slid open, accepted a shell, closed and cocked. The partially loaded path opened with the measured 35-degree rotation and closed. The loaded shell then fired and the gun stayed empty with 55 shells in reserve. |
| Flamethrower | MR81 physically detached the hose, moved it with the hand and dropped it. The replacement seated and restored 130 fuel. R3 released it and returned all 130 fuel to reserve. |

## Verification and recovery

The candidate was exercised in the isolated Legacy executable with private SteamVR, copied checkpoints and scripted controller poses. Controller-role and grip assistance stayed in the private test process. The isolated test used a reduced rendering resolution to fit the Windows commit limit. This verifies the measured interactions and stereo frames. Headset ergonomics and frame rate on the normal settings still need a physical headset run.

The final enabled and disabled Release builds and all 86 C++ suites passed. MR81 returned from gameplay to the title screen and responded to the confirm input with a continuously rendering main menu. The exact same build is installed and enabled in the Steam directory and isolated Legacy. All 368 protected entries outside the two DLL/PDB pairs and launcher pin matched, including the restored isolated settings and 53 manual-reload files per copy.

Raw observations, captures and installation receipts are in `Builds/chapter-reload-regressions-20261104`. The MR66 DLLs, settings and launcher configuration are recoverable from `before-mr67-install/manifest.json` in that directory.

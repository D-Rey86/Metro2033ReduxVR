# MR97 forearm watch and Survival checkpoint audit

MR97 is installed in Steam and isolated Legacy. The launcher pin and both DLLs
match `9535ce8a5f2ec1fcbd902c2c305810e817c221a6aa7ffe18340fc89ee1e6cdc9`.

The original forearm mount admitted the Spartan casing on three outfit paths.
Survival's analog casing and the prologue used the completed wrist parent.
The same-frame native attachment could also be missed when a sleeve drew
before the watch appeared. MR97 pairs a newly visible casing with a fresh
native cuff sample. The solved cuff carries the entire casing, face and
indicators. Analog clock and filter timer hands retain their dial-local motion.
The existing same-frame casing pose is shared by its children.

The four IK rigs are basic, post-Armory stealth, Ranger and heavy prologue.
Measured analog casing clearances above the native sleeve surfaces are
approximately 10.11, 2.41, 7.71 and 20.36 mm along the face normal, including
one packed vertex unit. The existing Ranger digital clearance is 11.07 mm.
The heavy digital geometry check gives 19.07 mm. These measurements use the
actual casing triangles projected against the sleeve mesh. They are geometric
fit checks and do not establish clearance at every animated reach.

Both Release configurations and all 87 C++ suites passed. The private test
profile contained the 27 supplied chapter files. Its autosave was byte-identical
to the Archives chapter file. A chapter-start sweep observed 1,891 analog
casing poses across all four outfits. Every sampled casing with a current
forearm solution matched the expected attachment. A second sweep resumed
native simulation and recorded another 1,138 matching poses after resume.
Black Station's second pass was retried after an IPC file access error.
The Lost Tunnels analog watch was reviewed in both eyes in gameplay.
The remaining outfit coverage is the pose traces and geometry checks.
The Spartan prologue could not be isolated in the live Survival profile.

In gameplay, the Bastard completed R3 removal, an empty chamber, pouch
pickup, seating and charging. It finished at 29 magazine rounds, one chambered
round and 149 reserve, conserving the 179 rounds available after firing.
Tower's Abzats lever rotated to 120 degrees and returned to zero using a
stationary controller position. The shoulder holster and redraw restored the
same Bastard and ammunition, with both arms solved.

The Survival Duplet in Lost Tunnels carries the native `duplet_barrel_long`
attachment. The existing reload geometry qualification rejects that
attachment. That variant still needs its own moving barrel and reload
qualification. This audit sampled the chapter starts and the interactions
listed above. It did not cover every weapon, attachment, equipment action or
scripted sequence. Headset comfort and hardware performance remain unverified.

The private SteamVR session sometimes lost its simulated left-controller role.
The later test runs supplied the missing role only for the identified private
controller. No role override or observer is included in the installed DLL.
All owned Metro sessions and the private runtime were closed after testing.
All 28 supplied files and 31 protected live settings and save entries retain
their baseline hashes. Existing IK, manual reload and Reload Help settings
were preserved. Test evidence and MR96 rollback are in
`Builds/survival-watch-20261106`. The deployed binary is `mr97-check3-enabled`.

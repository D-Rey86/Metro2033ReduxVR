# VR gameplay prompts work in progress

The installed build is the [left-handed stereo and journal candidate](LEFT_HANDED_STEREO_JOURNAL_2026-11-09.md).
Build the prompt prototype with `/p:MetroVRGameplayPrompts=true`.
The gameplay prompt candidate is built locally and awaits isolated in-game
verification. The launch permission request was made under the desktop-control
rule. It does not authorize starting an existing or new session by itself.

## Native prompt path

Metro's localization data contains semantic action tokens. The archived Legacy
image shows the layout and draw routines calling the same resolver at RVA
`0x672c40`. The resolver distinguishes fixed glyph codes and `0x112`, an expanded
UTF-16 string in the caller's scratch buffer. The prototype calls the original
resolver first, keeps its input advancement and style, and substitutes a label
for known gameplay control tokens only. It uses the configured handedness and
stick routing and cached controller render-model identity. Ordinary text, the
gamepad mode, and unqualified tokens retain native resolution.

Qualified mappings include interact, fire, jump, crouch, sprint, journal and
the weapon and equipment wheel buttons. Touch and Index use their face-button
letters. Other models use generic primary and secondary labels. Manual reload
and physical equipment guidance need separate handling. Some stock hints use
the same stick token for movement, the weapon wheel and turret steering, so
these require verification in their own contexts.

## Verification and next capture

Private evidence is under `Builds/vr-gameplay-prompts-20261109`. Both Release
x64 builds, the public suite and resource audits passed. The offline test executed the archived
native parser with an isolated input table and exercised literal expansion,
both hands, stick swaps, manual-reload exclusions and original gamepad glyphs.
It did not exercise the game font renderer or the native hook installation.

`record-native-prompts.js` records bounded token, resolver result and caller
samples from the collision-off baseline. Capture ordinary interaction and
tutorial prompts, then validate the candidate in both eyes and both hand modes.
Check the existing separately positioned interaction glyph, wrapping of longer
labels, weapon wheel, mounted trolley and the original gamepad mode before
installing. Use copied saves and a private runtime when launch is authorized.

| Candidate 01 file | SHA-256 |
| --- | --- |
| `d3d11.dll` | `4c746fa49ddfa5d9502e3fe118db0d71cc9ef5f3b78ea0ef0cc17d8519f4a6e6` |
| `d3d11.pdb` | `1e36fb9a4dc9eb097f1ae4c4c1750a4a0c601ab05c1d4d47480592fa2eddb0bd` |

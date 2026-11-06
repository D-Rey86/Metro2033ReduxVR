# Flamethrower native foundation

Native-only measurement, isolated profile, exact Legacy executable. MR53 remains
installed; no flamethrower implementation or new build is deployed. Evidence:
ignored Builds/reload-expansion-20261103 (N7), matching probe logs under
Builds/manual-reload-prototype-20261027 (R). No VR/KAT/runtime changes.

The actual Cave/Dungeon chapter equips classA6F4B0, resource
dynamic/hud/weapon/ognemet_mini/ognemet_dlc,37 bones, capacity200, no chamber.
Kind1 maps to native pool2. StockA0D4E0 uses count+4F4, setterE70=2B2720 and
getterE78=1CE444. Native magazine setter1340=2C0A60/getter1348=2C0910.
Transfer12E0=2E01D0 is a jump to generic2BAB80. Input=2E3A70, inherited2DF860.
Follower10D0=1EA620, visibility10D8=1D5104; request12F0=2BAF00,
automatic1188=2B88C0. This is distinct from the Tikhar/Helsing input hook.

The owned fixture starts130 loaded/0 reserve, pressure1.0684797763824463.
Paired native setters130/0 ->60/70 conserve total and pressure. Native partial
reload then restores130/0 through states9 ->74 ->75 ->76 ->0, with the transfer
in75. Empty0/130 similarly restores130/0. Original130/0 and pressure were
rechecked before detaching the fuel observer. These are native measurements,
not manual VR acceptance. R/flame-native-qualified.jsonl retains all records.

The measured native procedure moves hose/connector31 (shtuzer_00), while tank,
pump25..28 and handle30 stay attached. The body is40740 indices/13480 vertices,
palette[25,26,27,28,29,30,31,32,35]. Root29; fuel visual bones0..24. Other native
parts are7806/2039 vertices,1236/250 and2472/500. All four actual GPU ranges
match extracted archive VB/IB bytes exactly (flame-native-gpu-range-equality.json).
The actual body VS/PS/HS/DS equal the measured skinned/tessellated equipment
pipeline; special fuel/glass stages are separately recorded in
flame-native-shaders.json. Preserve those original materials and liquid motion.

IMPORTANT: the hose is authored as connected, weighted geometry. Dominant31
classification yields268 triangles,208 mixed;16 triangles cross to the receiver,
and128 outside triangles still have minor31 influence. The analysis-only
flame-hose-indices.bin/geometry.npz are NOT a detachable production magazine.
Do not copy the Helsing receiver mask/replay approach or omit these faces.
Use the original connected skinning for a hand-controlled connector. Native
sequence/cancellation and the separate pressure crank still need qualification
before implementation. No canister swap or free-dropping hose has been approved
by native evidence. The independent weapon-count checklist remains provisional.

Native grasp samples include the exact17784 Ranger hand route (palms57/126),
body40740 and6108 accessory, with zero GPU-read errors. Grasp analysis and
fitting are pending. The native body/contact sheet and relative bone curves are
flame-native-reload-contact-sheet.png and flame-native-mechanism-proof.json.

The earlier cloned Black Station checkpoint also establishes a native45-round
Kalash configuration, classA454A0/52 bones. Existing30-round support does not
qualify that magazine variant. Add it to the attachment/capacity audit.

// Per-gun sight zero rows, from Builds/iron-sights-20261210/measurements.md.
// model, sight (-1 iron, 0 REFLEX, 1 COMPACT REFLEX, 2 NIGHT VISION),
// yaw (deg, + right), pitch (deg, + up), model frame.
// Iron sights
{"dynamic/hud/weapon/ak/ak",                 -1,  0.045f,  0.574f},
{"dynamic/hud/weapon/aksu/aksu",             -1,  0.153f,  0.800f},
{"dynamic/hud/weapon/2012/2012",             -1,  0.011f,  0.144f},
{"dynamic/hud/weapon/vsv/vsv",               -1, -0.110f,  0.272f},
{"dynamic/hud/weapon/ubludok/ubludok",       -1, -0.001f,  0.662f},
{"dynamic/hud/weapon/revolver/a_revolver",   -1, -0.132f,  0.270f},
{"dynamic/hud/weapon/uboynicheg/uboynicheg", -1,  0.019f,  0.645f},
{"dynamic/hud/weapon/tihar/tihar",           -1,  0.100f, -0.250f},
{"dynamic/hud/weapon/helsing/helsing",       -1, -0.020f,  0.360f},
// Collimated reflex dots (their own axis, measured directly)
{"dynamic/hud/weapon/ak/ak",                  0,  0.000f,  0.253f},
{"dynamic/hud/weapon/aksu/aksu",              0,  0.001f,  0.253f},
{"dynamic/hud/weapon/2012/2012",              0,  0.002f,  0.300f},
{"dynamic/hud/weapon/vsv/vsv",                0, -0.093f,  0.270f},
{"dynamic/hud/weapon/revolver/a_revolver",    1, -0.010f,  0.322f},
{"dynamic/hud/weapon/uboynicheg/uboynicheg",  0, -0.004f,  0.275f},
{"dynamic/hud/weapon/tihar/tihar",            0,  0.131f,  0.029f},
// Magnifying-scope crosshairs (3 = 2X SCOPE, 4 = 4X SCOPE, 5 = Tikhar 2X
// SCOPE): the gun's reflex row plus the scope-minus-reflex axis difference
// in Metro's native weapon frame (equal to within 0.004 deg on every gun;
// Builds/pip-scopes-20261210/scope-zero.md). Bastard and Helsing
// have no reflex row; their scopes use the iron-sight row as before.
// The Hellbreath has no rows: its 2.0 deg rows (measured against the mod
// reticle only) were reverted 2026-12-11 after Dustin found it inaccurate.
{"dynamic/hud/weapon/ak/ak",                  3,  0.000f,  0.249f},
{"dynamic/hud/weapon/aksu/aksu",              3,  0.001f,  0.249f},
{"dynamic/hud/weapon/2012/2012",              3,  0.002f,  0.300f},
{"dynamic/hud/weapon/vsv/vsv",                3, -0.091f,  0.271f},
{"dynamic/hud/weapon/revolver/a_revolver",    3, -0.010f,  0.321f},
{"dynamic/hud/weapon/tihar/tihar",            5,  0.131f,  0.029f},

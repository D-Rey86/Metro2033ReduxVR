# MR106 revolver side flick and late-outfit watch

MR106 is installed in Steam primary and isolated Legacy. Both DLLs and the
launcher pin match cd457a6f1d2037ac84781d424b5e1265c9ef223a0b35c1f9aec8c8247b4adb61.

The installed MR105 gesture measured only controller rotation around the
native hinge. A deliberate rightward 16 cm arm stroke without barrel rotation
left the revolver open in the private simulator. MR106 also admits a receiver-
right translation followed by braking. It uses the existing cached tracking
pose and receiver axis, freezes the direction when the stroke starts, and
replays the same native cylinder-closing curve. It requires an 80 ms quiet
period, 0.6 m/s directional speed, 6 cm travel, and braking within 250 ms.
Wrong-direction, short, slow, stale, repeated-frame, inactive and non-revolver
cases reject. The existing angular gesture and all reload interlocks remain.
No new device polling, allocation, physics query, draw or render target.

Dustin's video shows the Ranger watch case straddling the sleeve edge. The
native weighted cuff mesh puts its minimum forward rim at 5.137 mm in the
mounted watch chart. Both native cases extend forward to 27.466 mm. Moving
the case 22.695 mm toward the elbow puts the complete case behind the rim,
with one packed vertex unit of margin. Exact projected triangle contacts
set the digital/analog clearances at that location. The adjustment is applied
before longitudinal arm fitting, so the watch and cuff scale together. Both
styles stay on the solved forearm. Other outfit branches are unchanged.

Both Release configurations, without the test harness, and all 88 C++ suites
passed. Exact release private VR passed the rightward side stroke and rejected
the opposite stroke, then passed both guns' closing twists and rejected their
opposite twists. Both late-outfit watch styles were captured in both eyes at
four poses. Twenty-four sampled sleeve/case triangle checks retained at least
0.353 mm clearance. Normal and post-Armory digital/analog watches and the
heavy digital route were also captured. The original Survival opening save
remained in its scripted hand-hidden section, so heavy analog was not visually
verified. Headset gesture feel and comfort remain unverified.

All owned games, feeder and private runtime are closed. The local and Steam
cloud graphics profiles were written during the private tests and restored
byte-for-byte to their respective pre-test backups, including the existing
local Medium preset and 1600x1024 resolution. All 82 protected entries match,
including original saves and VR menu settings. No commit or publication.

Evidence, exact source seal, install receipt and MR105 rollback are under
Builds/watch-revolver-followup-20261106. The baseline lateral trace precedes
the production changes. baseline-flick-axis.json has a final sample overlapping
a separate test and must not be used as negative-control evidence. Use
baseline-lateral.json, final-lateral.json and final-twist.json for acceptance.

# MR58: native45-round Kalash magazine

MR58 is installed/enabled in ordinary Steam (primary) and isolated Legacy. It
retains MR57's thirteen gun reload implementations and physical Flame pressure
lever, adding the Kalash extended magazine. Hellbreath's charging interaction,
AKSU, Abzats large box and Duplet quad-barrel variants remain open. No new VR
runtime, appearance, reach, feel or performance acceptance is claimed. Dustin
will test these later; no private-simulator acceptance loop was performed.

The private Black Station checkpoint supplies the actual45-round Kalash,
classA454A0 in kind1/pool2. Its native capacity function returns45/mode1 and
uses child `dynamic/hud/weapon/att/att_magazin_2`, rather than the standard child1.
All original vtable/input/accounting/charging-handle contracts remain the same.
The adapter admits only30 or45 for this qualified class. Capacity caches now
also validate the existing collision catalogue's stable weapon/attachment
identity, so replacing an attachment invalidates its cached capacity. No new
attachment walk, global search or per-frame capacity scan was added.

Forty-six native follower/visibility poses were sampled and restored. Actual
magazine/chamber/reserve stayed21/1/60. The separate45-round pose array preserves
native cartridge visibility and follower/spring motion; it does not overwrite
the30-round data. Pouch supply remains min(capacity,reserve). Removal, free
carry, partial-drop reserve accounting,6cm/60degree proximity seating and
chamber-dependent cycling retain the accepted core.

The extended shell has1573 vertices/2616 indices. All four actual native GPU
vertex/index ranges equal their decoded source assets: shell2616, body19221,
rounds7560 and caps810. Actual shell VS65C62A5148831C58/PS6597099FD3B895DB and
material `wpn34/wpn34_ak`, `geometry/weapon_no_tess` were qualified. Eighty
native gun/child world samples give the bone49-to-child chart, varying by at
most2.285micrometres from float storage. The replay cache distinguishes the
extended child resource from the standard magazine even when they share the
same parent gun resource.

The accepted Kalash grasp fits this longer model without changing its curl or
front/back orientation. The existing C++ hand runtime and exact named binds
were checked against six actual outfit meshes at all46 counts:276 cases, zero
hand/item triangle intersections. The four-view preview was inspected. This is
offline geometry evidence, not headset acceptance or proof of every runtime
hand route. The longer shell has its own measured silhouette/contact, feed-lip
datum, mass properties and two triangle-clipped drop boxes, covering every
native count. It retains harmless5-second SDK drops and shared collision queries.
The calibrated waist mount remains; its canvas sleeve accommodates the new shell.

The optional extended-shell/pose loader cannot disable the original magazine
or other weapon visuals if its assets are missing. It reuses the native cached
equipment pipeline, protected MR35 camera, existing stereo outputs and depth.
No camera, output surface, input enumeration or collision query was added.

Verification:82 C++ suites, enabled/disabled Release, four native packed-buffer
joins,46 native count poses, six-outfit surface checks and258 WARP cached-asset
load/state/restoration checks passed. The actual installed source seal is
`Builds/reload-expansion-20261103/mr58-source-seal.json`. Deployed outputs are
`mr58-final-enabled`; preliminary MR58 builds are not deployed.

Reversible MR57 backup: `before-mr58-install/manifest.json` in that ignored
folder, including absence records for the16 new installed files. Both copies
have50 manual-reload files. All42 prior assets per copy and settings are
unchanged. All131 protected originals/historical seeds and32 Cave-seed files
match. Source before this work is in `before-mr58-source`.

All owned native games/helpers are closed. No SteamVR, KAT or runtime selection
was changed. Native measurements use the actual existing HUD Apply function
26B010 for stable post-switch gun/attachment callbacks; generic26A140 update
callbacks alone are insufficient after a weapon switch. Disable the private
fake gamepad before mouse menu controls; its packet stream can retain the
controller input mode. These are measurement-tool details, not shipped behavior.

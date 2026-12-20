# Performance diagnostics, December 19

## Reading a player report

Start with the issue description and `logs/vr_compatibility_log.txt`. It now
includes available CPU model, physical and logical processor counts, registry
clock, RAM, Windows version, power scheme, scheduler and Game Mode registry
values. Missing or default registry values are marked -1. A registry setting
does not prove what the driver actually did. Adapter names, DXGI driver,
dedicated memory, display frequency, submitted eye sizes and scene transitions
come from existing runtime data. The game image and mod file hashes identify
builds. A store hint based on the GOG marker or Steam API can be unknown.

Use `logs/vr_diagnostics/frame-summary.txt` and `frame-pacing.csv` for
a recording. Match the capture number to the CSV and the session number
to the current or previous compatibility report. The summary also retains
selected startup fields so rotating the automatic log does not lose the
machine context. The newest successful file of each type replaces its
predecessor. Ignore mismatched captures after an interrupted or failed save.
The ZIP also contains current settings, which could have changed since capture.
For an OpenXR pacing launch the existing bridge writes `openxr-detail.txt`
with runtime version, headset system name and swapchain details when available.
This can be from another launch. A module being loaded does not establish
that frame generation or a particular layer was active.

Only ask for missing context such as the checkpoint, what the player was
doing, whether the headset or mirror slowed down and the connection method.
The user chooses when to share. Recording does not upload anything. Images
and private dumps are outside the automatic performance report.

## Interpreting timings

- Title Controls exposes Capture Now only for Frame pacing. Capture starts
  on the next pose sample at the title, or after resuming gameplay when
  requested from pause. Input and tracking remains gameplay only. The first
  sample starts an interval. Cross-scene intervals are excluded from scene
  statistics. A range booth can be identified, a chapter name generally cannot.
- Frame time is wall time between pose returns. CPU time is the Windows
  execution-time delta for the Present thread. Average it over many frames
  because the OS counters are coarse. Process utilization uses one logical
  processor as 100%. The worker samples roughly twice a second. Per-processor
  load is logical, CPU MHz is the maximum reported by the Windows power API,
  and graphics load is the busiest sampled adapter node across processes.
  Clocks may be capped or nominal. DXGI local memory on integrated graphics
  can include shared system memory. Missing readings may indicate unsupported
  driver or OS counters. Up to 128 logical CPUs and 16 adapter nodes are read.
- Pose wait, paired submissions, desktop Present, read Map and query polling
  are elapsed call times. The known depth Map caller is Metro+7E8FBA on
  the tested Legacy builds. An unfamiliar caller stays in other reads.
  A long wait for depth may reflect earlier GPU work still in flight.
  It does not establish the cost of the copy. Occlusion polling counts calls,
  not visibility failures. Draw totals are original hook entries. Primary
  includes mono work. Twin covers inline second-eye dispatch. Single-pass
  covers draws that handle both eyes. These timings exclude setup, deferred
  batch replay and other auxiliary passes. They are CPU dispatch costs.
- GPU span uses D3D11 disjoint and timestamp queries between the end of pose
  wait and the next Present hook. Idle gaps count. The eight-slot ring checks
  five frames later with DONOTFLUSH, never waits or spins and skips busy slots.
  Tail samples, disjoint clocks and unavailable queries are left blank.
  GPU span, elapsed waits and CPU time overlap. Never add these columns.
- OpenXR predicted period and shouldRender come from the bridge. OpenVR
  compositor counters are sampled every fourth frame when available. A blank
  dropped-frame count is unknown. Strictly exceeding one period by even a
  fraction counts in over_period. Normal timing jitter can do this at the
  refresh cap. It is not a count of dropped frames. Compare p95, p99, worst
  frames and actual runtime evidence. A period mismatch flag uses 2% tolerance.
- Scene sizes use the detected base canvas and effective scene scale, while
  submitted eye size uses the texture descriptor. The verified 2560 by 1421
  canvas is SSAA Off. Live SSAA changes may have a fallback scale.
- No continuous tracing. Outside capture there are inactive flag checks
  in hot hooks. The hardware worker runs once. History has 4096 slots,
  monitoring has 24 rows and capture ends after ten seconds of frame delivery
  or capacity. A completely frozen process cannot finish until frames resume.
  The writer runs in the background, with bounded, allowlisted startup fields.
  Normal Send Logs size limits, scrubbing and file filters still apply.

## Local checks

Muted GOG simulator, OpenXR at 90 Hz, 2112 by 2304 per eye, 1.0 scale,
SSAA Off, main menu and stationary Dead City Car via Continue. The harness
samples entry to WaitForCompositorFrame externally for 10.2 seconds, so
percentiles differ slightly from the in-game pose-return samples. The game,
settings and save audits run separately from performance measurement.
This is a capped comparison, not a throughput benchmark. A single run is
insufficient to attribute small changes. No dedicated allocation trace,
physical headset, discrete AMD board, Steam storefront, SteamVR or VDXR
coverage in this pass. Steam was left alone by request.

### Comparison

Times in milliseconds. Baseline 7329384F, candidate F3C4CBAC. The numbered
trials are the suffixes of the local off-gog directories in
`Builds/calibration-20261215`. Durations are external samples. See
`diag19/results.csv` for the measured intervals, capture counts and timing
components. Compare like-for-like scenes and adapters. The RTX is discrete
and the AMD Radeon is the Ryzen 7 7800X3D's integrated GPU.

| Trial | GPU | Render | Hand | Recording | Scene | FPS | Median | p95 | p99 | Worst |
|---|---|---|---|---|---|---:|---:|---:|---:|---:|
| 204837 | RTX | TS | right | baseline | menu | 90.00 | 11.13 | 12.43 | 13.27 | 14.39 |
| 204837 | RTX | TS | right | baseline | game | 89.81 | 11.07 | 13.19 | 14.66 | 35.26 |
| 205710 | AMD | TS | right | baseline | menu | 7.74 | 130.72 | 138.86 | 139.82 | 139.82 |
| 205710 | AMD | TS | right | baseline | game | 6.17 | 161.64 | 172.51 | 178.75 | 178.75 |
| 210843 | RTX | TS | right | on | menu | 89.99 | 11.14 | 12.42 | 12.99 | 14.21 |
| 210843 | RTX | TS | right | on | game | 89.89 | 11.05 | 13.26 | 14.94 | 27.75 |
| 211001 | RTX | TS | right | off | menu | 90.00 | 11.16 | 12.39 | 13.09 | 26.48 |
| 211001 | RTX | TS | right | off | game | 90.00 | 11.06 | 13.25 | 15.16 | 21.48 |
| 211113 | AMD | TS | right | on | menu | 9.50 | 105.59 | 111.40 | 114.66 | 114.66 |
| 211113 | AMD | TS | right | on | game | 7.41 | 135.32 | 147.90 | 150.99 | 150.99 |
| 211241 | AMD | TS | right | off | menu | 9.36 | 107.09 | 110.55 | 111.53 | 111.53 |
| 211241 | AMD | TS | right | off | game | 7.60 | 133.11 | 147.56 | 148.50 | 148.50 |
| 211402 | RTX | AER | right | on | menu | 90.01 | 11.12 | 12.30 | 12.86 | 14.06 |
| 211402 | RTX | AER | right | on | game | 89.90 | 11.09 | 12.87 | 13.70 | 30.92 |
| 211519 | RTX | TS | left | on | menu | 90.00 | 11.14 | 12.48 | 13.04 | 14.46 |
| 211519 | RTX | TS | left | on | game | 90.01 | 11.16 | 13.15 | 14.60 | 17.01 |

Startup markers are milliseconds since compatibility log start, not process launch.

| Trial | VR initialized | First pose return |
|---|---:|---:|
| 204837 | 94 | 422 |
| 205710 | 203 | 531 |
| 210843 | 94 | 422 |
| 211001 | 94 | 406 |
| 211113 | 110 | 422 |
| 211241 | 109 | 437 |
| 211402 | 109 | 422 |
| 211519 | 93 | 422 |

### Results and limitations

Normal play on the RTX stayed at roughly 90 FPS. The candidate's menu p99
was 13.09 ms versus 13.27 on the baseline, with one longer 26.48 ms
interval. Gameplay p99 was 15.16 versus 14.66. Recording separately averaged
89.99 and 89.89 FPS. A short capped comparison cannot rule out small costs.
A separate earlier trial (205924) caught a real 80.6 ms title interval with
77.1 ms inside pose wait. That identifies a wait site, not a cause.

On the integrated Radeon, matched settings still gave variable rates across
runs. Baseline was 7.74 and 6.17 FPS, final off 9.36 and 7.60, recording 9.50
and 7.41. Earlier candidate runs were 7.87 and 6.52 off and 7.88 and 6.32
recording. The menu draw count changed between trials. Do not infer a
speedup from those averages. In 211113, the 9.5 FPS menu averaged 94.13 ms
inside the depth Map call versus 0.71 ms waiting for poses. The adapter's
busiest node was near saturation. Sampling skew can report values slightly
above 100%. Gameplay averaged 73.68 ms in depth Map and 0.67 in pose wait.
In contrast, 210843 recorded 0.003 ms in depth Map on the RTX menu.
No evidence here identifies the cause on the original player's PC.

The original pacing implementation filtered title and pause frames and
provided no compositor timings on OpenXR. An initial timestamp ring polled
too early and missed half its results. The final ring left five unavailable
in each recording. Repeated menu then gameplay checks caught and corrected
stale first-row submission fields. External samples check for distinct
capture IDs, settings and save restoration, valid scene labels, missing
runtime fields and agreement with internal FPS. The 117-test C++ suite
passed, followed by a separate run of the updated frame-report regression
test. The latter also covers synthetic pause and loading samples, mismatched
refresh, missing counters, and input-only pause filtering.

The current launcher bundle writer ran locally on both a menu recording
and a normal session with no capture. Both included the expected hardware
and build identity. The menu ZIP preserved the session and capture IDs,
OpenXR detail, summary and CSV. Synthetic private dump and image contents,
the computer name, user name and profile path were absent. No ZIP was sent.
The repeated desktop game settings and save audits used the isolated GOG
profile. The original Steam settings were independently compared at install.

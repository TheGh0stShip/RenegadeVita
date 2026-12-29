# Widescreen combat camera · A3.5-dev487

December 28, 2026 · PlayStation TV · Diagnostic build · Alpha

The native combat camera now shows more of the scene on both sides
while keeping the original vertical framing. This corrects a visible
32.35% horizontal stretch. Public downloads and the
[dev483 gameplay clip](DEV483_PSTV_VIDEO.md) are unchanged.

## Why the view was stretched

A [PSTV run at the M02 dam](DEV483_PSTV_VIDEO.md) logged a 960 × 544
viewport and a 1.333 camera aspect. The [original WW3D camera](../staging/ww3d2/camera.cpp)
starts at 4:3. Each combat profile supplies a horizontal field of view
and leaves the camera to derive the vertical extent. The display path
fills the 960 × 544 surface. The [Vita renderer](../port/renderer/vita/ww3d_vita_renderer.cpp)
converts the depth range without changing the horizontal scale.

A square facing the camera therefore projected to a rectangle
1.323529 times as wide as tall. The earlier camera self-test set
its own aspect ratio and missed the initialization problem.

## Preserving the original composition

The [display adjustment](../port/patches/combat-a52-display-aspect.patch)
preserves the height of the original view at each zoom level. It adds
space at both sides. Setting only the aspect ratio would keep the
original horizontal angle and remove about a quarter of the vertical view.

The change applies at the original combat camera's three view updates
during initialization, play and scripted camera control. WW3D still
builds its projection, visibility frustum and near-plane collision
box from the same view plane. The patch leaves menu, HUD, movie and
offscreen cameras alone. The wider frustum can reveal previously
unseen scenery and increase the cost of drawing a frame.

## What the pictures measure

At 960 × 544, the expected horizontal scale relative to the old
projection is (4 ÷ 3) ÷ (960 ÷ 544), or **0.75556**. The expected
vertical scale is **1.000**. The additional scenery at the sides
comes from the original renderer.

The comparison used the console's original 960 × 544 bitmaps. It
matched the wall panels and cliff in M02 and terrain above the M03 beach.
For each scene, the analysis sampled local brightness differences
in the same region on both builds, excluded the centre reticle and
lower HUD, then varied the two scales about the screen centre. It
searched for the highest normalized correlation and refined the result
in steps of 0.001. The two builds before this change provide a control.

| Views compared | Horizontal scale | Vertical scale | Correlation |
| --- | ---: | ---: | ---: |
| M02 wall, dev485 to dev486 | 1.000 | 1.000 | 1.000 |
| M02 rooftop, dev485 to dev486 | 1.000 | 1.000 | 0.960 |
| M03, dev485 to dev486 | 1.000 | 1.000 | 0.998 |
| M02 wall, dev486 to first dev487 run | 0.756 | 1.000 | 0.951 |
| M02 rooftop, dev486 to first dev487 run | 0.756 | 1.000 | 0.954 |
| M02 wall, dev486 to repeat | 0.756 | 1.000 | 0.950 |
| M02 rooftop, dev486 to repeat | 0.756 | 1.000 | 0.901 |
| M03 beach, dev486 to repeat | 0.756 | 1.000 | 0.971 |

The first run's wall panels and cliff face both matched the prediction.
The health display, radar and objective strip stayed in their original
screen positions. A wider section of the room appeared beside the
panels. More of the left vent was visible on the roof.

The scientist sequence needs a separate check. The characters and
camera had moved between samples. The two comparisons with dev486
scored only 0.235 and 0.124, too low for scale measurements. The
diagnostic log samples the camera when player control changes. The
engine can suspend control before attaching the camera to its host.
A control change alone cannot establish when the view changed.

## First attempt on PlayStation TV

The first test started at an M02 checkpoint outside the scientist
scene. The host monitoring process stopped during the scene. After checking
the paired console, title and executable again, the observer rejoined
the same launch. The player was already back on the roof with 23
objectives. After the delayed descent, health fell from 94 to about
25 and the game recorded the player's death on frame 3,149. The
observer stopped the game when the expected menu did not appear.

The original executable, player files, diagnostics and capture list
were verified after restoration. The first run has its own receipt.
It contributes a view of M02 and a failed attempt at the descent.
The cause of the death after landing remains unconfirmed.

## Repeat from the same M02 checkpoint

The second run used the original Single Player and Load Game menus.
The game took control on frame 297, returned it on frame 1,838 and
reported 23 objectives on frame 1,873. The player dropped from the
roof and reached the exit. Combat reported success on frame 2,269
and the game saved a two-star rank. Selecting Continue on the score screen
started the M03 briefing. No mission pilot ran.

The briefing ran for 108.721 seconds. All 1,631 frames reached the
upload stage, the last picture was submitted to VitaGL and the audio
queue drained. Both startup movies also completed with zero recorded
drops. These are engine counters. The run used still captures and
cannot establish audio quality.

M03 loaded with control and created a 765,634-byte autosave. The
beach image on frame 18 showed more of the left cliff and right
shoreline. The central rock kept its height and the previous mission's
completion message was absent. The player moved 8.94 game units.
All 403 recorded M03 renders closed. The counters reported zero
missing textures, backend errors, failed audio writes or failed
stream opens.

EVA returned to the main menu. Quit ended the session normally with
zero recovered load failures. All 18 input requests reported release.
The test verified the 15 stills and restored the dev478 executable,
two saves, three settings files, four diagnostic files and the
previous listing of 134 capture entries. The console was idle.

This route starts from a checkpoint. The lift, front door, rest of
M03, handheld display and continuous campaign remain open. Check
for clipping near walls, changes in detail at distance and unwanted
scenery at the edges during camera motion.

## Frame timing at the M03 beach

The player and camera positions stayed fixed through frames 61–180
in all three runs. The table uses the 119 intervals between those
frames on the console's monotonic clock. All times are milliseconds.
Render and simulation columns show means. Percentiles use nearest rank.

| Build | Median | p95 | p99 | Worst | Render | Simulation |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| dev485 | 23.681 | 29.338 | 33.023 | 33.427 | 17.053 | 6.964 |
| dev486 | 27.192 | 33.466 | 34.213 | 35.055 | 20.093 | 6.605 |
| dev487 | 24.393 | 29.638 | 33.171 | 34.728 | 17.856 | 6.837 |

The wider view increased the average triangle count from 5,916 on
dev486 to 6,778 per frame on dev487. The highest of three M03 heap
samples rose from 99,614,000 to 100,048,464 bytes. Timing varied
between the two earlier builds with identical framing. Keep the
correction for geometry. These runs do not establish a speed gain.

Including startup and movement, the 403 frames on dev487 averaged
36.76 fps. Intervals measured 25.169 ms at the median, 35.315 ms at
p95 and 47.146 ms at p99. The longest gap was 75.176 ms between
frames 18 and 19, immediately after a 35.263 ms screenshot readback.
Simulation averaged 20.232 ms on frames 1–20 and 6.779 ms on frames
21–120. The [dam video](DEV483_PSTV_VIDEO.md) covers a different
scene and build.

## Follow-up on dev486 · Return to the menu and Quit

The [earlier M03 run](DEV486_LEVEL_HELP.md) stopped during menu
initialization after the host observer failed. A separate PSTV run
loaded a copy of the same 765,634-byte M03 autosave in slot 02.
No mission pilot or media recorder ran. The game accepted movement,
recorded a displacement of 8.96 game units and closed all 460 renders.
EVA returned to the main menu and the game quit normally. The log
recorded a clean exit with zero recovered load failures. All 15
input requests reported release.

The first 20 frames averaged 20.129 ms in simulation. Frames 21–120
averaged 7.379 ms. The early slowdown is also present in both runs
that arrived through the M02 score screen. The unrecorded reload
shows it can occur without a screenshot. These measurements do not
isolate its cause. The new result verifies Quit after loading M03
from disk. The interrupted session remains separate.

## Build checks

The [camera test](../tools/test_vita_camera_input_contract.py)
reproduced a projected width of 1.323529 for a unit-height square
before the fix. It checks all three combat call sites with the original
view-plane setters and perspective matrix under AddressSanitizer and
UndefinedBehaviorSanitizer. The regression now passes across zoom
changes and a switch into and out of a scripted camera.

- 26 focused checks and 1,431 pure host tests across 190 modules passed.
- Staging verified 852 ordered patches. The camera also compiled for ARM
  with development checkpoints disabled.
- The incremental diagnostic build passed 11 artifact checksums and 19
  package identity checks. The VPK contained seven application files.
  Vita3K installed the matching executable and stayed closed.

Dev485 remains the last full build in this series. Dev478 remains
the internal player build. The [public video](DEV483_PSTV_VIDEO.md)
shows dev483, which predates this correction.

## SHA-256 records

| Item | SHA-256 |
| --- | --- |
| Diagnostic ELF | `cf7a84eecc12a63470d6a73557020ea9e05907cb91cd058b603a179e79faba2c` |
| PSTV executable | `e5dcbedb79a4f419665072890c0d7ddc01a2d5d9979cb952f51f245360f8ce40` |
| Diagnostic VPK | `38043a06b04deaf1a529a76a09482f6b3f96510b134bfc76fde02e5c6e9943d2` |
| ARM camera object with checkpoints off | `0f4c6835ed3d2b05b3ea787199121ccfa39e947a59d8392d8d11c133ba8b407a` |
| First attempt receipt | `5d29a8422655f6d70547d28fa5413d8e78d099f72ebf85428640413714cd2177` |
| Dev486 Quit receipt | `4f207f5d748ad84ee6c363ab9799963a268ac52f24b3f3c352f3738f10157a71` |
| Dev487 beach still | `16a34de185d895945d719084b06056dcbc498a18821e43f1733800cc03106593` |
| Dev487 M03 autosave | `3c62c949bbba068c9ad58b15abbb430089b0198932590eec2fe16590d6312dda` |
| Repeat session log | `c669c23413deb0491658f4d40a212efe70f49dfd9c031e04045b6a165773a6b7` |
| M03 frame records | `2fc0b2933d4d686c367bef776b44c283c067d99115397794a3fb510bf4662f32` |
| Repeat receipt | `505f31d1c9fadac20d1744b022013a238f2547dc2c9e4d834bc764b1da1e097b` |

Raw console images, logs, settings, player files and retail data stay
private.

# Snow and mesh rendering at the M02 dam

Internal comparison build A3.5-dev474 · December 28, 2026

Keep the original draw as the default. Reusing the camera reduced
weather draw time by 0.082 ms per frame in this pair. All 960 timed
frames in the weather comparison missed 30 FPS. The change stays
opt-in. A separate 480-frame run supported keeping the existing
vector colour calculation enabled.

## What changes

[Dev470](DEV470_SKIN_COLORS.md) spent about 3.1 ms per frame drawing
weather. The original renderer asks for the camera’s viewing volume
for every particle and rebuilds the same triangle for every visible
camera-facing flake. On an unchanged camera, the engine can return
early from the update. The call still runs.

The [draw change](../port/patches/combat-a48-weather-camera.patch)
takes the final camera after shake, reads the viewing volume once
per nonempty draw and calculates the three facing offsets once.
The result lives only for that draw. The renderer still tests each
particle against the original planes. Rain follows its velocity.
Settled particles still follow their surfaces and decay. Sorting,
depth bias, texture coordinates, alpha and submission order stay
with the original WW3D code. The simulation and collision rays are
unchanged.

The production [kernel mask](../port/compatibility/include/renegade_vita_kernels.h)
defaults to `07`. Setting `27` adds just this draw change. The current
player build is [dev473](DEV473_SAVE_ORDER.md).

## Correctness

The [host comparison](../tools/test_weather_render.py) compiles the
full original and staged Render bodies. A camera and dynamic vertex
buffer stand in for the scene and graphics device. Both paths use
the engine vector and frustum math. The test covers empty draws,
offscreen particles, mixed orientation, fading, contact with
surfaces and counts on either side of the 2,048-particle batch limit.

Across 360 scenes and 664,524 particles, both staged paths matched
the original 947,823 submitted vertices byte for byte, in the same
385 batches. The comparison also checked deferred sorting and depth
bias during and after submission. Viewing-volume queries fell from
664,524 to 324. Transform queries fell from 229,882 to 360. These
counts describe the synthetic test. In three negative tests, the comparison detected
a flipped triangle offset, a missing depth setting and the return
of the repeated viewing-volume query.

The ARM object contains both versions. In the original path
the camera update is inside the vertex-buffer lock immediately
before the point test. The optional path calls it before the lock.
Both still call the same point test and triangle submission.

## Physical PSTV comparison

Both weather runs used the same checkpoint executable and an identical
copy of the M02 dam save. The first used the default mask. The
second added only the weather change. Neither run used movement
or mission assistance. Timing covers the first four consecutive
120-frame windows. The captures came afterward. The recorded
camera transform matched between captures, and player and camera
positions were constant in the 480 timed frames of each run.

Frame and stage times are in milliseconds. The median and nearest-rank
percentiles use individual frames. The stage columns give means.
The weather update is part of simulation. Weather drawing is part
of rendering.

| Mask | Mean timed work (ms) | Median | p95 | p99 | Worst | Simulation | Render | Weather update | Weather draw |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 07 | 41.273 | 41.369 | 45.224 | 49.495 | 54.288 | 14.721 | 26.548 | 3.667 | 3.224 |
| 27 | 41.254 | 41.115 | 45.166 | 49.967 | 53.352 | 14.959 | 26.292 | 3.686 | 3.142 |

| Mask | Weather draw by window (µs/frame) | Frames over 33.33 ms | Heap peak sampled (bytes) | VitaGL minimum free (bytes) |
| --- | --- | ---: | ---: | ---: |
| 07 | 2937, 3223, 3324, 3412 | 480 | 131515480 | 147598912 |
| 27 | 2885, 3172, 3219, 3293 | 480 | 131683344 | 147598912 |

Weather drawing was cheaper in all four windows, by 52, 51,
105 and 119 µs per frame. The mean decreased by 2.54%. The
weather update changed in the opposite direction, from 3.667 to
3.686 ms. Mean total frame time changed by less than 0.02 ms.
A single pair of runs with different animation phases cannot
establish a repeatable gain.

The original path spent 12.760 ms per frame submitting meshes,
including 7.411 ms in immediate drawing. With camera reuse the
corresponding values were 12.598 and 7.297 ms. The runs submitted
26,714 and 25,997 immediate passes, respectively. Their average
cost was 133.16 and 134.72 µs per pass. A change in the number of
passes can move the overall timing. The CPU and GPU windows start
at different frames from the profiler windows. In three
complete windows inside each run, all 120 frames per window were
late on the CPU and none late on the GPU.

The baseline capture came at frame 543 and the optional draw at
frame 538, both outside the timed windows. The dam geometry, HUD
placement and distant terrain appear consistent. The snow and
character animation differ. Of 522,240 pixels,
82,027 differed between the two captures. The mean absolute
channel difference was 0.63 on a 0–255 scale. The game runs
in real time, so two frames can differ in animation and precipitation.
Check moving views, impacts and handheld output separately.

## Mesh colour check

A third launch kept the original weather path and switched off the
vector colour calculation for eligible uniform mesh passes. Mask 03
retains the matrix and skinning kernels. The [renderer](../port/renderer/vita/ww3d_vita_renderer.cpp)
fills the same colour array with a scalar loop. The streams, indices
and call to Draw_Vertex_Arrays follow the same path. The session
used the same save, position and capture transform. The measured
workloads can still differ.

| Mask | Mean timed work (ms) | Median | p95 | p99 | Worst | Simulation | Render | Heap peak sampled (bytes) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 07 | 41.273 | 41.369 | 45.224 | 49.495 | 54.288 | 14.721 | 26.548 | 131515480 |
| 03 | 42.415 | 42.125 | 46.193 | 49.975 | 58.326 | 14.790 | 27.622 | 131705984 |

| Mask | Mesh submit (ms/frame) | Immediate (ms/frame) | Passes | µs/pass | Array batches | Array vertices |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 07 | 12.760 | 7.411 | 26714 | 133.16 | 29116 | 2499317 |
| 03 | 14.038 | 8.725 | 25889 | 161.76 | 28300 | 2398604 |

Keep vector colour preparation enabled. The scalar run took
1.314 ms more per frame in the immediate path despite submitting
825 fewer passes. The cost increased from 133.16 to 161.76 µs per
pass. This comparison measures the change in the surrounding
pass. It cannot attribute the entire 7.411 ms baseline to colours
or determine the cost of the draw call alone.

In the scalar capture at frame 531, the dam, terrain and HUD
align with the baseline. The actor pose and falling flakes differ.
Across the image, 73,273 pixels changed, with a mean absolute
channel difference of 1.19 on a 0–255 scale. This is a visual
spot check. It does not establish colour parity for other views.

Capture stalls of 1.16 to 2.23 seconds fell outside the timing
windows. The read of the final exit prompt timed out once. A fresh
read confirmed the dialog before any further input.

All three launches ended cleanly. The PSTV returned to the verified
dev473 player build with the original saves, settings and diagnostics
restored. The handheld was not used.

## Build and evidence

The focused weather and renderer run passed 22 tests. The wider run
passed 411 tests. The Python-only suite passed 1,431 tests in
190 modules. The build ran 592 current contracts and reused the
dev318 integration log. These counts overlap. All 19 identity
checks and 18 manifest entries passed. Vita3K installed the matching
SELF without launch. The comparison includes development checkpoints
and no retail data.

| Artifact | SHA-256 |
| --- | --- |
| VPK | `9e0ae0a09227d0490b5001d789628ef5afaffeda32b29e02ba59f752e0b40045` |
| SELF | `22d9580b9397fa158237a96920fb0668d98d49d823c62c7a1c1379280e64d5e3` |
| ELF | `94616fcbb4d6645baa82667d85d465a19b4c6dabf3c4333b0a7f0218b0bc301c` |
| Staged weather system | `7bd634f46c44a8fd72de7c710741fd6c4df5c23448e89c10fd62bb6d69482dc7` |
| Original receipt | `ffc8e4e66f1e6d93477591911248137edb1929535ad5267aebe0f0825715c93b` |
| Original session | `9738d995a8b45be42455762df53dc711c438431a0c154f0cb97d02ac9cae7f63` |
| Original capture | `04a240af6affe1a937a711a1ab0f823ab529705918625078f3eb07bc610454da` |
| Opt-in receipt | `7bc31f1ef5eddf7f3806b616545e1995fb96240ca1b67908a179b3f14711f2e5` |
| Opt-in session | `81fc101989e2820485b7a5c01b2259fe51028e14e10b274d60897e9128ffa648` |
| Opt-in capture | `c3deef75399dd2444479e470ff9fc91649afffc55d6ce4de6454fb27c099743b` |
| Scalar colour receipt | `29f46177a7afd237a5fcb7ff7f00578c8806d25b1f93eda464ecc3b8397f04d9` |
| Scalar colour session | `adea6a65a6a69f3fb1bea2a7812192d8c898bb6b8e3a06402190937fdbba4df3` |
| Scalar colour capture | `2f867bed1938b6f5aede5cd2e7d8e54f962c96168b1f402e1656780aded6148b` |

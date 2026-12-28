# M02 mesh colour and draw costs

**Keep the default colour cache.** On PSTV, the trial saved 0.013 ms per
frame in mixed batches. Mean timed work rose from 41.90 to 42.21 ms.
960 of 960 frames exceeded 33.33 ms. One pair of runs cannot
establish a small regression. Neither setting reached 30 FPS.

## What changed

The [native WW3D renderer](../port/renderer/vita/ww3d_vita_renderer.cpp)
groups triangles by the original material, textures and shader. For a
batch that needs its own vertex streams, the batch already maps every
repeated corner to its first vertex. The usual colour cache can still
save work when a subsequent batch uses that same source vertex.

The trial skips that second cache lookup and write for the remapped
vertices. It still selects each vertex's own material and uses the same
prepared lighting, colour sources, alpha, UVs and draw order. A vertex
shared by two batches can cost another lighting evaluation. Direct
whole-pass arrays, the static cache and immediate submission keep their
existing behaviour.

## Test conditions

Both settings use the same ARM checkpoint executable. `07` is the
player default. `87` adds only bit `80`. The original Load Game menu
opened the same M02 dam save. Both tests use the first 480 gameplay
frames, in four windows of 120, before any capture or camera input.
The game continued to simulate weather, animation and characters. No
mission assistance ran. This comparison measures the diagnostic build.

## Host and ARM checks

The production pass loop ran against the immediate reference with
both settings. Checks cover expanded vertices, texture stages,
per-corner materials, inherited attributes and state changes. The
test deliberately ignores the switch in one mutation and requires
the comparison to catch it. The material fixture checked 192,000
comparisons and confirmed that a bypass leaves the selected cache
entry byte-for-byte unchanged. Sanitized mesh and vertex tests passed.
The synthetic frame test checked distinct timings for the five new
scopes. ARM builds with checkpoint diagnostics disabled excluded them.

The focused renderer run passed 26 tests. Broader runs passed 415
checks and 1,431 tests in 190 pure modules. The canonical build passed
suites of 592, 5, 32, 1 and 1 tests. It reused the dev318 integrated
host log. That log is historical. The build applied 849 patches and
linked 1,637 campaign script factories. All 19 identity checks and 18
manifest hashes passed. Vita3K installed the seven-entry package
and matched the executable hash without launching.

## PSTV frame times

Times are in milliseconds. Frame percentiles use the nearest rank.
The other columns are per-frame means. Simulation and rendering
are measured on the CPU. GPU activity can overlap them. The GPU
column uses only the last three 120-frame windows. The first GPU
reports included 2,202 and 2,369 samples respectively, including
time before gameplay. They cannot represent the first 120 frames.

The mean and percentiles cover 480 timed spans. The 479 intervals
between successive frame ends averaged 42.333 and 42.643 ms. Neither
timer measures display presentation. See the [timing review](DEV480_ADVERSARIAL_REVIEW.md).

| Mask | Mean | Median | p95 | p99 | Worst | Simulation | Render | GPU busy |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 07 | 41.898 | 41.916 | 45.580 | 49.272 | 53.715 | 14.905 | 26.990 | 9.679 |
| 87 | 42.207 | 41.9815 | 46.396 | 48.520 | 55.520 | 15.015 | 27.189 | 9.677 |

### Where the immediate mesh pass spends time

The immediate mesh pass is part of mesh submission. The remaining
columns divide the immediate pass into non-overlapping scopes.
Direct work combines validation, colour preparation and draw. State
includes texture binding and mapper setup. Gathering includes triangle
traversal and the test for a new batch. Fallback includes drawing.
Other includes time between scopes and clock overhead.

| Mask | Mesh submission | Immediate | Direct | State | Mixed gather | Uniform gather | Remap draw | Fallback | Other |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 07 | 13.089 | 7.716 | 1.780 | 1.044 | 0.570 | 0.014 | 0.354 | 3.498 | 0.456 |
| 87 | 13.283 | 7.848 | 1.859 | 1.067 | 0.557 | 0.014 | 0.356 | 3.531 | 0.465 |

Mixed gathers took the following milliseconds per frame across each
120-frame window. The last three columns count the entire run.
The hit counter includes constant colours. A textured skin can
supply the required alpha without a full colour evaluation or a hit.

| Mask | 1–120 | 121–240 | 241–360 | 361–480 | Mixed vertices | Evaluations | Hits |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 07 | 0.574 | 0.564 | 0.569 | 0.573 | 231,840 | 76,320 | 14,400 |
| 87 | 0.556 | 0.559 | 0.553 | 0.558 | 231,927 | 90,807 | 0 |

The control issued 11,520 mixed gathers and the trial issued 11,526.
Both runs issued 17,280 fallback batches. The trial evaluated 14,487 more colours while processing
87 more mixed vertices. No timer runs per vertex. The estimated
clock costs were 0.864 and 0.909 ms per frame. No profile window overflowed.

| Mask | Heap peak sample (bytes) | Min free VitaGL (bytes) | CPU late | GPU late |
| --- | ---: | ---: | ---: | ---: |
| 07 | 131,637,792 | 147,598,912 | 360 | 0 |
| 87 | 131,572,624 | 147,598,912 | 360 | 0 |

Heap peaks are the largest of four checkpoint samples. CPU and GPU
lateness cover three complete load windows per run, 360 frames in
each. Their boundaries differ from the four profiling windows.

## Image and input checks

The timed frames had no incomplete scenes, missing textures, backend
errors, stream open failures or audio write failures. The first two
captures, at 558 and 541, have the same view matrix. 128,134 of
522,240 pixels differ. Mean absolute channel difference is 1.7747
on a 0–255 scale. The wall, slope, background ridgeline, objective
marker and radar line up. The nearby character, foreground animation
and snow moved between captures.

The right-stick turn was after the timed interval. Captures at
719 and 710 show the new views. Both cameras turned while the
player stayed in place. The final views differed by 0.43°.
Only the stationary pair was compared pixel by pixel. This does not establish
moving-camera frame pacing or handheld correctness.

Both sessions quit cleanly. The paired PSTV returned to idle with
the dev478 player executable and original saves and configuration
verified. The handheld was untouched.

## Next native change

The fallback took about 3.5 ms per frame. In both the retail material
and the original engine, the dam's two-texture lower section uses a
stage-one reflection mapper on its first pass. Its base and detail
textures match the runtime submission. This confirms a case to test.
It does not establish how often that mapper runs or what fraction of
all fallback time it explains.

[Camera normals](../port/renderer/vita/ww3d_vita_renderer.cpp) in dev479
rebuild world and view inverse transposes for every vertex. Test
preparing the two transforms once per pass, preserving the order of
application, normalization, camera translation and projected coordinates.
Separately, the renderer can avoid selecting an already reset texture
matrix. Three 120-frame windows in dev478 counted 229,246 such resets
after frame 120. That is about 1,274 selector calls per frame. The
timing benefit remains unknown.

## SHA-256

| Item | Digest |
| --- | --- |
| VPK | `228d72ea57df78cfcb7138d71193e1f212ebed5abe1165d62ffd1fddec3b2d3e` |
| Executable | `9d2f1ed2d12ae3de199f6efd8d1dd4e714d49b1d08a10bbc2f6a057ab3481012` |
| ELF | `f67a4fd8fbc4402933e209eca5a10100ebdc2cb4bcf5e0cee199c085531ce70a` |
| PSTV 07 receipt | `dfe0d78cf2de535161e90689ea50be8d9b427f142926dc31b54c20b02b75eefe` |
| PSTV 87 receipt | `81aa465d85efa3daf22996adebe261fae85d7a5c591e596bdd444850b40bb1af` |

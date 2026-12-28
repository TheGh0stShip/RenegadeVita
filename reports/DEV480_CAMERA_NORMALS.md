# Camera normals and reflections on Vita

**Fallback draws took less time. Overall timing got slightly worse.**
Across 17,280 fallback batches per build, this part of WW3D took 3.498 ms
per frame before the change and 3.341 ms afterward, down 4.5%. Timed work
averaged 41.90 ms on dev479 and 42.22 ms on dev480. Every measured
frame exceeded 33.33 ms.

## What changed on Vita

The [WW3D renderer](../port/renderer/vita/ww3d_vita_renderer.cpp)
uses camera-space normals for generated texture coordinates and reflections.
It previously copied the world and view matrices and calculated both
inverse transposes every time it processed a vertex. The two matrices
are fixed for a given mesh pass.

Dev480 prepares the pair on the first vertex that needs it and keeps
it on the stack for that pass. Both texture stages and the final
corner can reuse it. Every vertex still applies the world transform
and then the view transform, normalizes once, and uses the same
fallback for a singular transform. Reflections still use that
vertex's translated camera position. The code leaves the texture
matrix, projected divisor and material selection to the existing
owners. Nothing is reused across passes, meshes or frames.

### Why test this scene

In [dev479](DEV479_BATCH_COLORS.md) the fallback took 3.498 ms per
frame with the normal cache. The first recorded two-texture mesh
in M02 was `L02B.OBL^LOWER`, pass zero. The matching multi-texture
variant in the owner's unmodified model has material IDs 0 and 2.
Both select the environment mapper on stage one. The original
[material loader](../staging/ww3d2/vertmaterial.cpp) picks
`EnvironmentMapperClass`, whose [Apply](../staging/ww3d2/mapper.cpp)
requests the camera-space reflection vector. That mode is ineligible
for the simple array path. A single mesh identification cannot tell us
how much time the scene spends on reflections.

### Checks

The [host fixture](../tools/vita_material_cache_test.cpp) ran 1,000
transform cases with 257 normals and positions each. It compared
camera normals and reflection vectors bit for bit with the separate
indexed path, which still prepares transforms per vertex. The test
also exercised the production texture emitter on both stages, including
projected coordinates, missing normals and a fresh pass. Separate
cases covered singular transforms and nonfinite inputs. ARM
disassembly showed the readiness check before the preparation block
in both checkpoint and player objects.

All 48 focused tests passed with sanitizer coverage for the material,
mesh, vertex-array and projective paths. The broader runs passed 415
checks and 1,431 tests in 190 pure modules. The canonical build passed
592, 5, 32, 1 and 1 tests, reused the historical dev318 integrated
host log and applied 849 patches. The seven-entry VPK passed 19
identity checks and 18 manifest hashes. Vita3K installed the matching
executable without launching.

## PSTV comparison at the M02 dam

Both diagnostic builds used mask `07`, the same save and the original
Load Game menu. The first 480 frames in each run had the same player
and camera positions. Neither run used mission assistance. The game
advanced in real time. Snow and actor movement could differ. All
captures and right-stick input came after the timed frames.

The table uses milliseconds per frame and nearest-rank percentiles.
Simulation, render and GPU times are means. GPU work can overlap
the CPU. Only profiling windows 1 through 3 contained exactly 120
GPU samples in both runs. The GPU column excludes window 0 because
it included samples from the menus.

The mean and percentiles cover 480 timed spans. The 479 intervals
between successive frame ends averaged 42.333 and 42.647 ms. Neither
timer measures display presentation. See the [timing review](DEV480_ADVERSARIAL_REVIEW.md).

| Build | Mean | Median | p95 | p99 | Worst | Simulation | Render | GPU busy | Over 33.33 ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| dev479 | 41.898 | 41.9160 | 45.5800 | 49.2720 | 53.7150 | 14.905 | 26.990 | 9.679 | 480 |
| dev480 | 42.219 | 41.9970 | 46.5970 | 49.6390 | 55.0840 | 15.020 | 27.196 | 9.699 | 480 |

### CPU cost of drawing

Mean milliseconds per frame. The immediate pass is part of mesh
submission. Fallback is part of the immediate pass. Its timer includes
drawing and covers other coordinate modes as well as reflections.
The last four columns split fallback time into 120-frame windows.

| Build | Submit | Immediate | Fallback | 1–120 | 121–240 | 241–360 | 361–480 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| dev479 | 13.089 | 7.716 | 3.498 | 3.506 | 3.501 | 3.486 | 3.499 |
| dev480 | 13.207 | 7.728 | 3.341 | 3.360 | 3.336 | 3.340 | 3.327 |

| Build | Fallback batches | Heap peak sample (bytes) | Min free VitaGL (bytes) | Late CPU | Late GPU |
| --- | ---: | ---: | ---: | ---: | ---: |
| dev479 | 17,280 | 131,637,792 | 147,598,912 | 360 | 0 |
| dev480 | 17,280 | 131,837,200 | 147,598,912 | 360 | 0 |

Heap peaks are the largest of four samples. Lateness counts cover the
three complete CPU/GPU load windows in each run. Those windows have
different boundaries from profiling windows. Estimated clock costs
were 0.864 and 0.882 ms per frame. There was no profiler overflow.

## Visual review and restoration

The stationary captures at frames 558 and 529 had matching camera
transforms. 148,395 of 522,240 pixels differed. Mean absolute
channel difference was 1.4529 on a scale of 0–255. The wall,
roofline, terrain, radar and objective marker align. Snow, the nearby
character and first-person animation moved. These captures do not
establish retail visual parity.

The post-turn captures at frames 719 and 713 were separate from
timing. The player did not move. Final camera headings differed
by 0.858°. This checks a second view, without measuring
frame pacing during a turn.

No timed frame recorded missing textures, backend errors, incomplete
rendering, stream open failures or audio write failures. Both builds
quit cleanly. The PSTV was idle after verification of the original
dev478 executable, saves and configuration. The handheld was untouched.

## Decision

**Dev478 remains the internal player binary.** The new calculation
already compiles into both player and diagnostic objects. The next
player build inherits it unless the source changes. Compare any new
renderer change against matching dev480 code and build settings.
Each of the four windows had 4,320 fallback draws. Mean time per
fallback draw fell from 97.17 to 92.80 microseconds. Other work varied.
For example, dev480 had 15,977 direct array draws against 15,455 on
dev479. One comparison cannot isolate the cause of the increase in
total frame time. The 95th percentile also rose, from 45.580 to
46.597 ms.

Keep dev478 as the internal player build. Test texture matrix selection
separately and compare the entire CPU budget in moving and stationary
views. Even eliminating the measured fallback cost would leave the
average above the 30 FPS target in this diagnostic build.

## SHA-256

| Item | Digest |
| --- | --- |
| VPK | `ad001e0023090385f1d51c8468e7f73bfcdc69e5d6ed54772a3935fdcf75c750` |
| Executable | `062786c4c708580c0efe1e0351b09ae3a57b76c826aef8eb18b7e0fe9438d212` |
| ELF | `942747b50e35a3b7fdfc2cdc6d3285337d20cce89b1bdd32c262e587f27a256b` |
| Dev479 control receipt | `dfe0d78cf2de535161e90689ea50be8d9b427f142926dc31b54c20b02b75eefe` |
| Dev480 receipt | `d1ee51f04d425fe789213c79c0803da307667bb4c45123e5b450bd365e9bfad7` |

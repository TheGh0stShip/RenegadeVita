# Dev548 · Mesh bounds and frame time

January 1, 2027. Internal build. [Dev541](../docs/releases/A3.5-dev541.md)
remains public. [Beta admission](campaign/BETA_READINESS.md) stays open.

**Leave mesh grouping disabled.** It reduced time inside dynamic ray tests on
the host. Whole-frame simulation barely changed. The PSTV lift missed 30 FPS
in all 360 measured intervals with each setting.

## What changed

After the [heap and pickup fixes](DEV546_PATHS_AND_PROFILING.md) and
[grid and audio work](DEV547_GRID_AND_SOUND.md), a host sampling pass
covered 1,300 frames on each of 13 maps. Among 211,501 samples, static
ray queries accounted for 10.37% and dynamic queries for 4.79%. Grid leaf
collection across callers accounted for 5.16% overall and 10.8% in M11.
Those call stacks overlap. The proportions describe host simulation only.

The [experiment](../port/patches/ww3d2-pose-mesh-rays.patch) lets a ray
skip a group of mesh tests when conservative bounds exclude every child.
Pose or geometry changes invalidate the results. Untracked changes must
fall back to the original traversal. The [focused test](../tools/mesh_ray_group_test.cpp)
covers 65,536 groups and 262,144 spheres, including edge cases for
invalidation. Dev builds alone can opt in with `RVMR1 1` followed by a
newline in `user/config/mesh-rays-v1.flag`.

Host replay compared dev547, dev548 off and dev548 on. All 915,645,757
bytes of recorded output matched over 6,660 frames, including 522,853
mesh submissions and 144,214 ray records. The separate timing replay
used eight pairs of 6,740 frames per setting across 15 fixed windows.
Each window set included 140,055 ray records. In the following table,
values are microseconds. The paired saving compares the sum per pass.
Percentiles pool the recorded samples.

| Host work | Grouping | Median | p95 | p99 | Worst | Paired saving | Faster pairs |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Dynamic rays | Off | 42.38 | 129.05 | 417.07 | 1032.07 | | |
| Dynamic rays | On | 42.06 | 122.61 | 379.34 | 762.43 | 3.70% | 8/8 |
| Simulation | Off | 263.59 | 859.34 | 1548.76 | 7390.68 | | |
| Simulation | On | 264.54 | 855.73 | 1569.93 | 7484.76 | 0.06% | 4/8 |

## Physical comparisons

Run 02 had grouping off. Run 06 had it on. Each pair used the same save,
neutral input and frame profiling. Load goes from the level request to
the first frame in seconds. Intervals, mean simulation and mean drawing
are in milliseconds for frames 121–480. Late counts intervals over
33.33 ms. Heap and Free are sampled peak heap use and minimum free
vitaGL memory in MiB.

| Map | Device | Run | Load s | FPS | Median | p95 | p99 | Worst | Late | Sim | Draw | Heap | Free |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| M11 | Vita | 02 | 19.07 | 27.99 | 35.42 | 42.03 | 43.89 | 49.19 | 270 | 10.63 | 24.78 | 102.9 | 157.4 |
| M11 | Vita | 06 | 19.23 | 27.83 | 35.35 | 42.25 | 45.26 | 49.41 | 283 | 10.89 | 24.73 | 102.6 | 157.4 |
| M09 | PSTV | 02 | 23.70 | 16.10 | 61.28 | 77.20 | 84.46 | 87.23 | 360 | 40.68 | 21.19 | 98.8 | 119.1 |
| M09 | PSTV | 06 | 24.09 | 16.65 | 59.50 | 73.30 | 80.44 | 88.16 | 360 | 38.58 | 21.27 | 98.7 | 119.1 |

The M09 stills show the red lift and HUD. M11 shows the monitors,
structure and HUD with animation differences. Verify the monitor images
against retail. Both M09 runs exited cleanly. Both M11 runs needed a
controlled stop at the death dialog. Each restoration verified the
original executable and tracked files, 29 on the handheld and 23 on PSTV.
One log check was repeated after a return to the menu emitted the same
setting twice. A separate pull matched the original log exactly.

The highest reported sound delay was 24.24 ms. The renderer now compiles
the checkpoint texture diagnostics. The handheld requested reduction 2
and surface 0. PSTV used reduction 0 and surface 2. No texture request
sample appeared while stationary. Test moving routes with matched
settings before attributing any difference to the device.

## Build and limits

All 969 staging patches applied. The host suite ran 2,505 tests across
464 modules. The sanitizer runs passed 84 address and undefined-behavior
probes and five thread probes. The ARM package passed 19 identity checks
and all seven Vita3K installation checks. Vita3K stayed closed. The
6,963,288-byte VPK requires separate fonts. The four campaign runs
produced no new keys for the 1,386-program shader pack.

| Artifact | SHA-256 |
| --- | --- |
| ARM ELF | `0c458ef51fc959ebaf2434d5db8c48e54b8e564e148e0a87edd6db538bff82e7` |
| Executable | `b6f99233f31c1b1874c63fa03bf84c6a0186ae978f73e3b03ec4ca769ccc4060` |
| Internal VPK | `d5d872eea4e9eeb1b5ff32a4587756c4760e40779baaecedcd65203c3fca7b85` |
| Shader pack | `1d20b9cfa160b77377b5e8c516c57cbdd7f90e6df9bfce8952be982780450903` |

Separate LAN tests reached the game list and Host Options on PSTV.
The handheld rejected the active Wi-Fi interface on three attempts.
Both naming and adapter selection require work before a paired match.

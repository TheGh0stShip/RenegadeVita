# Dev544 · Mesh collision and campaign performance

December 31, 2026 · Internal development build · [Public release](../docs/releases/A3.5-dev541.md)

**The two ray changes have not demonstrated a campaign FPS gain.**
The busy M09 sample ran at 15.01 FPS and the M08 console at 59.94 FPS.
Keep the smaller stack frame in the development tree for further testing.
Dev541 remains the player build.

## What changed

The [previous lift test](DEV543_STATIC_RAYS.md) measured almost 12 ms
per frame just checking moving objects for AI sight. In a 120-frame
host replay of the ride, the spatial grid called the character physics
ray routine 37,299 times. Its top-level models contained 709,414 mesh
entries across those calls. This count includes filtered parts and rays
whose answer was already known.

The [mesh patch](../port/patches/ww3d2-mesh-ray-stack.patch) moves
the inverse transform and model-space ray into a separate function.
An early rejection now uses a 16-byte ARM stack frame, down from 264
bytes in dev543. The geometry helper has a 232-byte frame of its own.
These are compiler measurements of individual functions. They do not
measure peak thread stack use. The bounds check reads the same center
and radius without copying a sphere. It still validates the pose first
and uses the same expansion, filters and exceptions for oriented and
aligned objects. There is no additional cache or change in quality.

The main risks are stale transforms, altered contact results and the
cost of a second call on overlapping meshes. The [test](../tools/mesh_ray_test.cpp)
compares the pre-patch and staged routines with a controlled model
under ASan and UBSan. All 32,768 cases agreed on pose validation, visits,
transformed lines, hit, object, fraction, normal and contact point.
Four deliberate errors in the center, radius, returned object and
geometry dispatch each failed the check. A separate experiment making
the container accessor final showed inconsistent timing and was dropped.

## Host replay

The original host game ran Easy at 33 ms steps. Each pass covered 90
frames from frame 60 in the tutorial and all 12 campaign missions, plus
120 frames from each of M09 frames 1,091 and 1,680. These are short
samples with a frame limit. They do not establish mission completion.
Each scene used a fixed CPU and alternated build order by scene and pass.
All 660 scene captures across the three comparisons matched the same
41,486 query records per pass byte for byte. The records include the
line, result, flags, object ID, surface, fraction, normal and contact point.

| Thread CPU time per host frame, µs | Median | p95 | p99 | Worst |
| --- | ---: | ---: | ---: | ---: |
| Moving-object grid, dev543 | 49.63 | 412.54 | 595.87 | 943.45 |
| Moving-object grid, mesh change | 48.77 | 401.75 | 577.99 | 878.46 |
| Simulation, before both changes, compiler active | 442.25 | 1,984.28 | 3,358.70 | 7,265.40 |
| Simulation, dev544, compiler active | 437.69 | 1,943.33 | 3,182.31 | 8,361.52 |
| Simulation, before both changes, compiler idle | 323.03 | 1,239.04 | 1,940.94 | 5,223.45 |
| Simulation, dev544, compiler idle | 319.38 | 1,244.49 | 2,021.37 | 5,618.69 |

The moving-object comparison timed 32,288 grid calls in 1,410 frames per
pass. Five of six paired totals improved, with a median time reduction
of 2.16%. M08 and the M09 opening improved in all six pairs. M13 and
M04 took 6.72% and 1.76% longer by paired median.

The two simulation comparisons rebuilt the three original source files
from `7ceab7a7` with the same host flags and linked them against the
same remaining objects as dev544. Timing includes copying the query
records on both sides. With the ARM compiler active, six of eight pairs
improved. The median time reduction across all eight was 1.23%.
With the compiler idle,
five of eight improved, with a median of 0.46% and a range from 2.28%
slower to 2.28% faster. M08 improved by 4.91% in the second series.
The lift took 0.19% longer. The higher p99 and worst times in the second
series warrant another check. Peak reported host heap use across the 15
windows was 105,361,440 bytes on both builds in both series, in M10.

## PSTV

Each scene used one save on the same console at 444 MHz with profiling
enabled, kernel mask 07, default ray options and USB loading redraw off.
There was no waypoint or controller input during the samples. Intervals
come from consecutive game frame timestamps. The CPU and GPU counters
use separate 120-frame windows, offset from the game timestamps. These
times overlap and must not be added together.

### M09 laboratory lift

| Frames 121–480 | Dev542 | Dev543 | Dev543 repeat | Dev544 |
| --- | ---: | ---: | ---: | ---: |
| Average FPS | 14.89 | 14.59 | 14.89 | 15.01 |
| Median interval, ms | 66.658 | 70.409 | 67.012 | 66.031 |
| p95 interval, ms | 84.511 | 85.981 | 81.750 | 82.536 |
| p99 interval, ms | 95.553 | 93.635 | 90.169 | 90.801 |
| Worst interval, ms | 102.915 | 95.923 | 96.415 | 93.600 |
| Mean simulation, ms | 45.519 | 46.885 | 45.499 | 44.993 |
| Mean render, ms | 21.379 | 21.405 | 21.432 | 21.373 |
| Static AI sight checks, ms/frame | 6.228 | 6.029 | 6.152 | 6.015 |
| Moving AI sight checks, ms/frame | 11.844 | 11.717 | 12.075 | 11.700 |
| AI sight calls | 27,106 | 26,751 | 27,536 | 27,094 |
| Octant contact checks | 8,576 | 18,264 | 8,768 | 8,624 |
| CPU busy, windows 1–3, ms | 65.906 | 69.614 | 66.542 | 65.649 |
| GPU busy, windows 1–3, ms | 7.973 | 7.973 | 7.951 | 7.967 |
| Later FPS, frames 601–1,200 | 32.38 | 32.42 | 32.29 | 32.14 |

All 360 presents in each load sample were late on the CPU alone. The
dev544 game thread ran for 98.7% of elapsed time. User cores 0, 1 and
2 were idle for 0.9%, 87.0% and 77.9% respectively. The mixer ran on
core 1. There is room for independent work, but the current sight
queries can update poses, trigger sounds and change shared collision
state. Running those queries concurrently would need separate checks
for update order and side effects.

The camera was stationary within each sample. The lift left the player
about 23 cm apart between dev542 and dev544. The opening stills show
the red elevator, radar, objective and HUD. The objective distances
differ with lift progress. The minimum free graphics and system user
memory readings were 126,262,816 and 15,728,640 bytes in all four runs.
All four exited through EVA and Quit. The 0.12 FPS difference between
dev542 and dev544 is smaller than the spread of two runs of dev543.

### M08 control console

| Frames 241–720 | Dev542 | Dev544 |
| --- | ---: | ---: |
| Average FPS | 59.95 | 59.94 |
| Median interval, ms | 16.684 | 16.684 |
| p95 interval, ms | 18.879 | 18.884 |
| p99 interval, ms | 19.920 | 19.762 |
| Worst interval, ms | 21.005 | 20.922 |
| Mean simulation, ms | 6.951 | 6.874 |
| Mean render, ms | 9.587 | 9.659 |
| CPU busy, windows 2–5, ms | 10.240 | 10.199 |
| GPU busy, windows 2–5, ms | 12.241 | 12.283 |
| AI sight calls | 52 | 53 |

The camera positions matched. Both opening stills show the green
console, Escape marker at 110 m, health and radar. Neither sample
missed a vertical blank in the measured load windows. The minimum
free graphics and system user readings were 108,419,760 and 15,728,640
bytes in both runs. These are sampled values. Continuous heap high-water
measurements on the console are unavailable.

Havoc stood still and died at frames 797 and 826 respectively, after the
sample. The dev542 test expected a longer run and stopped at the death
dialog. Dev544 used the dialog as its stop condition. An optional live
log read failed before stopping dev544. The subsequent session log,
frame records and still were retrieved and verified. Both were controlled
stops. Every M08 and M09 comparison restored the prior executable and all
23 tracked files. The console returned to idle.

## Validation

The build replayed 952 patches with zero fuzz. The main 611-test host
suite skipped one optional check on its first run. All 611 passed with
the original engine probe configured. The additional 5, 32, 1 and 1
build checks passed, as did 31 focused tests. To repeat the focused
checks with a built host runtime, run

```sh
export RENEGADE_HOST_RUNTIME="$PWD/build/host-a30-definitions/a31_m00_interactive_runtime"
python3 -B -m unittest tools.test_ray_geometry_cull tools.test_nearest_first_ray \
  tools.test_settled_ray tools.test_mesh_draw_order tools.test_vita_mesh_matrices \
  tools.test_vita_mesh_frustum tools.test_pose_and_shadow_box tools.test_vis_culling_contract
```

All 19 package identity checks and seven Vita3K installation hashes
matched. The emulator was not launched. The embedded pack matched all
1,386 public programs. The seven PSTV session logs across dev542–544
had seven verified startups and no additional disk or compiler keys.
These tests do not cover a handheld run or a complete campaign.

| Artifact | SHA-256 |
| --- | --- |
| ELF | `4369170056252095a604bcb5a00afbf9b693267bc98363e9a549282cb5673e24` |
| SELF | `085ccfef6129006bd5547a083f610d41116190d7ab09dcb71ae571568ba73f64` |
| VPK | `fa3252e7e034c8058a57cddfc5f910615c4e1265d142c720359fd71083d00368` |
| Dev543 M09 repeat log | `3283d47432bcbec93bf4f37d08e7a01d40921f137a9047715c0c0266aa917b09` |
| Dev544 M09 log | `bd6269e82b6c7dc810f04bc30494d10066411a5535a6d63a8a5943a1d71b38f0` |
| Dev542 M08 log | `0450df3cace1865968dbe1d1d48ca3d8407def7e57ad262c78bfb12ef0c1fa4f` |
| Dev544 M08 log | `2291d5412cfad6c9b177d5c6b2339287bd987e77ef2dc6de28667ce142a1c544` |

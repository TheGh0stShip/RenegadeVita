# Dev543 · Visibility and collision across the campaign

December 31, 2026 · Internal development build · [Public release](../docs/releases/A3.5-dev541.md)

**The M09 lift still runs around 15 FPS on PSTV.** Static ray tests got
cheaper in the host replay. The console also spent a little less time on
AI sight, but the amount of work changed between runs. There is no
demonstrated improvement to whole-game FPS.

## Engine change

The [static tree](../port/patches/wwphys-static-ray-boxes.patch) only
needs to know when a line misses a box. When the start is inside, the
end cannot change that decision. The full three-way classifier remains
available to other callers. The traversal visits objects, back and front
in the same order and loops over the last child. This saves a recursive
call without changing tie order. The weather path and the optional
vector routine are unchanged. No new cache, worker or per-frame allocation
is involved.

## Repeated host comparisons

The [test](../tools/nearest_first_ray_test.cpp) compares the staged
routine against the previous recursive visit. Under ASan and UBSan,
24,000 rays produced 20,085 hits, including 8,972 ties. The object,
fraction, normal, hit flag, pose visits and triangle counts agreed.
131,072 box decisions also matched. The focused suites passed 29 tests,
including deliberately dropped branches and overwritten hits.

The first experiment replayed 1,266,564 captured box tests. Both the
full classification and the rejection decision matched. Over 101
alternating passes the median cost of that one calculation fell by
9–36% depending on the scene. The largest two samples were capped at
180,000 boxes each.

For the whole traversal, the linked host game ran Easy at 33 ms per
simulation step. Each pass measured 90 frames beginning at frame 60
in the tutorial and all 12 campaign missions. Two more 120-frame windows
began at M09 frames 1,091 and 1,680. The first includes the lift ride.
The second is after the ride. Each of six pairs reversed run order by
scene and pass. They used the same host build settings and a fixed CPU
assignment per scene. The benchmark stops at the frame limit.

Each pair matched all 41,486 recorded scene queries byte for byte,
including ray, hit, object ID, surface, fraction, normal and contact point.
The 35,856 top-level static tree calls were timed with the thread CPU clock.

| Static traversal per host frame, µs | Median | p95 | p99 | Worst |
| --- | ---: | ---: | ---: | ---: |
| Previous | 57.82 | 358.72 | 504.59 | 1,229.03 |
| Dev543 | 56.40 | 348.41 | 497.95 | 1,122.53 |

Five of six paired totals improved. The median reduction was 1.99%.
M08 took 1.67% longer by paired median and M09 at the lift won only
three of six comparisons. Keep the change under evaluation.

## PSTV

Both builds loaded the same save at the M09 elevator. The hardware ran
at 444 MHz with profiling enabled, kernel mask 07 and default settings.
The optional USB redraw was off. No waypoint or controller input ran
during measurement. Each run captured one still before the timed windows.
Both stills show the red lift interior, objective, radar and HUD. The lift
had advanced different distances at capture. The camera was stationary
during timing and finished about 4.4 cm apart between runs.

| Frames 121–480 | Dev542 | Dev543 |
| --- | ---: | ---: |
| Average FPS from game frame timestamps | 14.89 | 14.59 |
| Median interval, ms | 66.658 | 70.409 |
| p95 interval, ms | 84.511 | 85.981 |
| p99 interval, ms | 95.553 | 93.635 |
| Worst interval, ms | 102.915 | 95.923 |
| Mean simulation, ms | 45.519 | 46.885 |
| Mean render, ms | 21.379 | 21.405 |
| AI sight, static / moving, ms per frame | 6.228 / 11.844 | 6.029 / 11.717 |
| Octant contact checks per frame | 23.82 | 50.73 |
| Free graphics memory minimum, bytes | 126,262,816 | 126,262,816 |
| Free system user memory minimum, bytes | 15,728,640 | 15,728,640 |

The save, device and camera setup were repeatable. Simulation work varied.
The [caller breakdown](../tools/ray_callers.py) used the matching ELF
for each run with zero calls omitted. The console recorded 42,070 scene
queries before and 51,958 after. The change in contact work makes the
aggregate cost per query misleading. The later frames 601–1,200 averaged
32.38 and 32.42 FPS. Both runs exited normally and restored the previous
executable and all 23 tracked files. A separate opening test averaged
59.51 FPS on dev542 and ended in a controlled stop after the harness
expected a different path separator. It is excluded from the pair.

## Package

The build replayed 951 patches, passed the host suite with one skip
and completed 712 ARM build steps. All 19 identity checks passed.
The seven Vita3K installation hashes matched without launch. The embedded
1,386-program pack matched the public shader pack. The three PSTV logs
reported no disk or compiler keys. No shader additions were needed.

| Artifact | SHA-256 |
| --- | --- |
| ELF | `b321e06c733b222b048e4ad4838eca11222521c7849d33750c84f7c96a80cd8f` |
| SELF | `1ecbc04ca8b7421ab70f3d6a2b0ecf910811654dfe03d46df986798dcaf0008f` |
| VPK | `75a69e73f6c2690338ad1bf33b1dc9241dc82ebf24d4547f2c48e4b447b823a2` |
| Dev542 lift log | `bd3d9e5b85af216a3cc2ecf4959c7e295cc37d4dabc443b8d0dfc775ee094d0b` |
| Dev543 lift log | `464521ec6ff4e5e7f4c8d4a3db21b5afcb2640b5e5068a9995aa4bab7a08d157` |

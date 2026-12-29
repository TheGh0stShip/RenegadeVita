# Faster queries in crowded areas

**December 29, 2026 · A3.5-dev516 · Internal alpha**

## Why change the original grid?

On a fixed M11 host replay, 101,255 visits to occupied cells for axis-aligned box queries examined 8,846,925 objects. Just 85,419 overlapped. Oriented queries examined another 2,252,752 objects for 1,000 hits. Those figures exclude the overflow list. The original linked list required following a link and reading another game object for every rejected candidate.

The [WWMath change](../port/patches/wwmath-grid-box-lists.patch) keeps the original links authoritative. On the 32nd insertion in a cell or the overflow list, it tries to copy bounding boxes and object pointers into one array. A reverse scan returns candidates in exactly the original order. Both overlap tests still use the engine’s arithmetic, including its oriented-box rejection check. The change leaves point, ray, frustum and visibility traversal on their existing paths.

Moving within a cell refreshes the copied bounds. A restored object can bypass normal movement, so the existing link receives a separate notification when loading bounds. Changing cells updates both lists. Removal clears the pointer before the engine releases the object. When more than half the scanned rows are empty the list compacts. At quarter occupancy it halves large allocations. Below 16 objects it discards the extra array. Allocation failure or growth past 4,096 rows returns the cell to linked traversal. No new state is written to a save.

## Ordered results and storage cost

Both methods in each probe shared the same running scene after one load at a 33 ms simulation step. M03 and M11 have stationary samples. Forward input, where requested, covered frames 164–239. The two implementations alternated first position within the same query. The probe required identical object counts and pointer order before adding the result once. **674,744 comparisons matched** across the ten runs, including loading and teardown.

Times are median / p95 / p99 / worst in microseconds per frame for the first 240 frames. The checks column covers the full probes. M08 and M11 forward trials recorded player deaths later in the run. Their counts establish query equivalence only.

| Map and input | Checks | Linked scan | Compact scan plus timed maintenance | Faster frames of 240 | Peak extra bytes estimated on ARM |
| --- | ---: | --- | --- | ---: | ---: |
| M03 stationary | 52,041 | 21.65 / 62.35 / 239.09 / 262.85 | 18.75 / 43.11 / 118.96 / 178.67 | 234 | 30,104 |
| M04 forward | 57,940 | 38.23 / 61.54 / 112.71 / 172.59 | 16.43 / 43.99 / 52.69 / 102.81 | 239 | 24,672 |
| M05 forward | 39,593 | 20.14 / 47.61 / 87.04 / 97.22 | 9.63 / 23.53 / 59.12 / 96.71 | 239 | 39,424 |
| M06 forward | 49,403 | 32.51 / 79.91 / 133.81 / 264.43 | 11.32 / 30.55 / 47.25 / 79.27 | 238 | 19,416 |
| M07 forward | 54,288 | 12.12 / 51.07 / 69.96 / 125.32 | 8.1 / 35.34 / 45.04 / 118.43 | 238 | 32,016 |
| M08 forward | 54,019 | 26.45 / 93.4 / 115.0 / 220.67 | 11.74 / 45.44 / 56.52 / 105.54 | 237 | 51,808 |
| M09 forward | 51,050 | 47.81 / 116.64 / 365.23 / 398.85 | 20.41 / 44.25 / 142.07 / 219.32 | 240 | 43,968 |
| M10 forward | 10,823 | 3.02 / 13.77 / 24.66 / 72.49 | 3.54 / 12.62 / 20.71 / 61.93 | 71 | 32,168 |
| M11 stationary | 152,741 | 197.13 / 386.04 / 682.33 / 1052.6 | 79.94 / 134.91 / 231.61 / 353.18 | 240 | 49,184 |
| M11 forward | 152,846 | 197.81 / 367.3 / 670.49 / 1158.95 | 82.04 / 134.14 / 244.28 / 461.5 | 240 | 49,176 |

Each grid link adds eight bytes on ARM. The payload estimate also counts 16 bytes per list and 28 per allocated row, including both buffers during resizing. It excludes allocator overhead, padding in pools and fragmentation. Actual device memory requires separate observation.

## Whole simulation time on the host

The first comparison charged the new path for an extra clock read on every maintenance operation. M10's 0.52 µs median increase warranted a second test. Two separate binaries timed the original simulation call once per frame with the game thread CPU clock. The control used the [previous grid implementation](https://github.com/TheGh0stShip/RenegadeVita/blob/231025e8/staging/wwmath/gridcull.cpp) compiled against the same header, with an empty restore hook to match the virtual interface. All remaining objects were shared. Neither side timed individual grid operations.

One warm-up pair preceded 12 measured pairs per map, alternating first position on the same CPU per map. The logged resume state and player checkpoints matched in every pair. M03 was stationary. M10 and M11 used the same forward input as above. The preliminary 300-frame M11 trial recorded death at frame 293. Both measured M11 paths stop at 240, before that event. Each retained trial recorded a surviving player.

| Map | Frames per trial | Linked simulation µs | Compact simulation µs | Median total ms | Median paired reduction | Faster pairs |
| --- | ---: | --- | --- | --- | ---: | ---: |
| M03 | 300 | 225.717 / 904.372 / 2549.718 / 5794.12 | 217.192 / 889.528 / 2467.553 / 5708.397 | 97.483 → 93.367 | 3.92% | 12/12 |
| M10 | 300 | 148.348 / 358.676 / 613.689 / 3150.678 | 144.888 / 349.697 / 607.73 / 3034.039 | 57.093 → 55.448 | 2.02% | 11/12 |
| M11 | 240 | 525.773 / 1462.247 / 3419.498 / 9446.301 | 403.715 / 1312.782 / 3223.676 / 8764.141 | 159.299 → 129.434 | 19.38% | 12/12 |

The four frame statistics use all measured frames in each group. The percentage uses the median of the 12 paired total-time reductions. These figures cover simulation on a host CPU. They exclude rendering and do not predict a specific console frame rate.

## Correctness and regression checks

- The [retained test](../tools/test_grid_used_cells.py) replays the patch from pristine upstream and checks all four staged files. The [C++ fixture](../tools/grid_used_cells_test.cpp) compares ordered results with a full linked walk. It covers both promotion allocations failing, failed growth and shrink, movement, restored boxes, cross-cell transfers, oversized boxes, repartition, level reload and removal of the oldest 4,080 objects from a full list.
- The initial fixture enlarged an object without changing its cell. The original engine checks the center address first, so that fixture never exercised the intended overflow path. Moving its center corrected the test. An early intermediate test also missed disabled compaction before a shrink. An additional assertion at 2,047 live objects now catches it. The final sanitizer harness rejected all six deliberate faults, including reversed order, stale movement and restoration, lost head counts and both storage regressions.
- All nine M03–M11 baselines completed 600 frames, saved and completed 600 more in a fresh process. The 33 ms assisted campaign won all 12 missions, transferred inventory 11 times and returned to the main menu. All 9,553 campaign pilot lines matched [dev515](DEV515_PETRA_AND_SOUND.md), including 45,341 restored health and armor points, protection, grants and no teleports or skipped goals. The host skipped 36 movie requests.
- All 27 separate unassisted M03–M11 attempts at 16, 33 and 50 ms matched the earlier 8,254 pilot lines. The same 23 player deaths, three mission failures and one time limit remained. No automated route changed. Ordinary handheld campaign completion remains open.

## Native package

All 451 host modules passed, including 176 sanitizer modules. The runner counted 2,418 cases with 20 skipped. Three command-line drivers were excluded. After expanding the sparse-list and level reload fixture, all 21 focused checks passed again. The canonical packaging workflow reused the historical dev318 integration log. The suite and campaign results above were collected separately on current code.

The original ARM engine linked 1,637 script factories with development checkpoint launch disabled. The build verified 920 registered patch hashes, all 19 package identity checks and 18 manifest entries. The ARM compiler inlined list management into the original grid methods. Disassembly confirms the promotion threshold, 28-byte row stride and both allocation calls. The executable contains the restored-box hook. The linker still warned about differing wchar_t sizes. All seven installed Vita3K files matched the archive, including the executable. The emulator remained closed.

| Artifact | SHA-256 |
| --- | --- |
| VPK · 6,781,471 bytes | `e4480e94b6605f1b2bc3390c079f726645769d6c81df4e6116bc999eb24dd19a` |
| Executable | `cdcb0745d43239ecc62ed51f75dbcd0c29426358d82fece48dee36c2563b563f` |
| ARM ELF | `5bf768ca864540fc513344e101a78830ffdd0684e6ef08e030fc51f993a4ebe3` |
| Diagnostics | `6d7cc5c782b3a765bb4ea0ab96ccc8e175a33f87f93a238cd1e70b77f1386f5f` |
| Host binary | `d2de767ebf48915e254034bd51be8ce19120e12a1687ca61310c7274bc456406` |
| Patch inventory | `a251c599fb2a0befa11e17821a4ebfd1f0f617a7c5495bddc3fceaf6656b5d98` |

## PlayStation TV

Two comparable sets of observations used the original player menus, matching saves and fixed initial player and camera positions. The first M11 preflight found another application in the foreground and stopped before installation. The retry ran after the console returned to idle. The [M10 Resume observations](DEV515_PETRA_AND_SOUND.md#m10-resume) used the preceding package.

| PSTV segment | Dev515 late / intervals | Dev516 late / intervals | Dev516 elapsed median / p95 / p99 / worst, ms | Mean FPS, dev515 → dev516 |
| --- | ---: | ---: | --- | ---: |
| M11 first 120 frames | 12 / 119 | 12 / 119 | 30.020 / 34.425 / 35.662 / 38.500 | 33.34 → 32.76 |
| M11 moving | 11 / 54 | 14 / 51 | 32.055 / 37.343 / 38.437 / 38.500 | 32.70 → 31.07 |
| M03 first 120 frames | 13 / 119 | 37 / 119 | 28.656 / 41.864 / 45.378 / 49.019 | 39.19 → 34.43 |

Each interval measures elapsed time between adjacent monotonic frame timestamps. Late intervals exceeded 33.333 ms. The M11 comparison used the [longer dev515 walk](DEV515_PETRA_AND_SOUND.md#longer-m11-walks) with profiling off. Both trials used 1,250 ms forward and 180 ms neutral after the stationary opening. Movement covered 11.189 → 10.947 metres including descent. The endpoints differed by about a quarter metre. During movement, median simulation time rose from 10.912 to 11.188 ms and median rendering time rose from 18.899 to 19.759 ms. Draws per interval rose from 196.4 to 199.7. Neither movement sample decoded or uploaded textures.

Both openings missed the interim pacing threshold. These single pairs show no player speed gain from the host optimization. Repeat the comparison on level ground with longer samples before deciding whether to keep it for release. Visual quality, audible output and peak memory remain unverified.

The M11 test ended at 13:12 CST with 223 matching frames. The M03 comparison ended at 13:16 with 304 frames, outside the [12-hour totals](ENGINEERING_STATUS.md). Each completed both intro movies without a dropped frame, selected the intended slot and quit through EVA. The mixer reported no failed writes or silent blocks. Both sessions released all input, restored the original executable, verified all 23 tracked files and returned the console to idle.

| Private log | SHA-256 |
| --- | --- |
| M11 | `97b6121c0c45a64e96ae08f0ff8a13fa33dc0117669c78fc21392c72a52cc78d` |
| M03 | `e20431df3344db7bc6b5eeff21436cf4d3e1a197e0ae19ecf07303d00a737187` |

### M08 after the reporting window

The third dev516 PSTV test ended at 13:21 CST. The same in-flight save used on dev515 opened with matching camera, position and draw count. One of 119 elapsed intervals was late on each build. Dev516 recorded 21.238 / 30.994 / 32.652 / 34.321 ms at median / p95 / p99 / worst, averaging 44.79 FPS. The player stood still. The escort advanced along path 100800 between frames 120 and 240. EVA Quit kept all 112 entries paused. Two mixer recoveries occurred with no failed writes or silent blocks. This covers Petra, separate from the [local prison change](campaign/M08_READINESS.md#prison-exits-under-test).

All three dev516 launches exited cleanly with 802 matching frames. Each restored the original executable and all 23 tracked files, released controls and returned the console to idle. Only M11 falls inside the [12-hour report](ENGINEERING_STATUS.md). M08 private log SHA-256 `3ef60e639a429d2b9059958cf40d0c7e68908881be01eeb6b704590e7972d204`.

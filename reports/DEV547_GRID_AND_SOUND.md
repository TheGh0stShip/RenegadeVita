# Dev547 · Collision grid and opening sounds

January 1, 2027. Internal development build. [Dev541](../docs/releases/A3.5-dev541.md)
is the public alpha. [Beta admission](campaign/BETA_READINESS.md) remains open.

**Keep the grid correction.** A model can grow without leaving its cell.
The old search could then exclude that cell even if the model overlapped
the query. The correction preserved the draw and collision results in
the fixed replay. There is no established campaign speedup. M09 still
needs substantial CPU work. M11 spends more of its time drawing the scene.

## Which objects a query can reach

The [grid change](../port/patches/wwmath-growing-grid-bounds.patch)
tracks linked objects whose box exceeds the grid's original maximum.
When a query overlaps one, the search includes its existing cell. The
engine still walks cells and links in their original order. An earlier
experiment moved the objects to a different list and changed traversal
order. That approach was discarded.

Across the tutorial, all 12 campaign starts and two later M09 windows,
the unmodified search area excluded 3,083 overlapping box candidates
and 201 overlapping frustum candidates in a diagnostic pass including
the approach to each window. Those counts include repeated queries.
They measure opportunities for an omission, not confirmed lost hits.
At most 16 links required tracking at once. The additional three pointers
cost 12 bytes per grid link on ARM.

Four host pairs each covered 6,740 frames at fixed 33 ms steps and
140,055 ray records. The corrected grid took a median 0.60% more total
simulation time by the paired comparison. The independent draw replay
matched all 522,853 mesh submissions and 144,214 ray records in 6,660
frames. The latter pass covers 480 frames from frame 60 per map and
300 and 120 frames from 1091 and 1680 on M09.

| Host simulation time in µs | Median | p95 | p99 | Worst |
| --- | ---: | ---: | ---: | ---: |
| Before | 249.52 | 814.61 | 1487.03 | 7537.35 |
| Corrected | 250.13 | 826.04 | 1486.59 | 7558.90 |

## Preparing sound during loading

The [opening list](../port/platform/a35_opening_sounds.h) moves 38
repeat requests earlier in the existing queue on three maps. Five
effects lack normal definition entries. The others retain the game's
spelling and positional flag. Startup, local history, placed sounds
and ordinary effects retain priority. The loading thread can decode
an already resident file once the read batch finishes. It never removes
a gameplay request. In 12 fresh host starts, the plan included 8 of
the 10 M09 names before the change and all 10 afterward. M11 went
from 23 to 26 and M03 kept both names. The plans for the other nine
campaign starts matched. The counts below come from the console logs,
where the loader checks which entries actually finished.

| Map | Ready on both devices | Retained bytes | Vita preparation ms | PSTV preparation ms |
| --- | ---: | ---: | ---: | ---: |
| M03 | 2/2 | 93,740 | 2.14 | 2.18 |
| M09 | 10/10 | 763,630 | 21.57 | 21.21 |
| M11 | 26/26 | 2,450,998 | 53.72 | 53.96 |

During one M09 PSTV run, three sounds arrived over 50 ms late.
The maximum was 145.87 ms. A repeat peaked at 25.25 ms. These are
sound arrival times. A game frame can finish while audio is pending.
Dev548 adds a diagnostic key for the worst late sound. Confirm what
the player hears before accepting the audio work.

## Hardware measurements

The devices loaded the same mission saves. All rows use game frame
timestamps for frames 121–480. Load measures the level load request
to first frame in seconds. Intervals, mean simulation and mean render
time are in ms. Late counts intervals over 33.33 ms. Heap is the
highest sampled in-use heap and Free the lowest reported free vitaGL
memory, both in MiB. Short samples can miss transient allocations.

### Frame profiling enabled

Run numbers identify individual local captures. A level-start still
preceded the measured interval. The recorded inputs stayed neutral.

| Map | Device | Run | Load s | FPS | Median | p95 | p99 | Worst | Late | Sim | Draw | Heap | Free |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| M03 | Vita | 02 | 23.21 | 34.76 | 28.64 | 34.79 | 36.49 | 38.26 | 52 | 6.60 | 21.93 | 112.8 | 154.6 |
| M08 | Vita | 06 | 28.17 | 59.94 | 16.68 | 18.34 | 19.28 | 19.41 | 0 | 6.59 | 9.90 | 104.9 | 108.8 |
| M09 | Vita | 02 | 22.18 | 18.21 | 53.97 | 68.85 | 78.01 | 86.18 | 360 | 35.70 | 18.99 | 97.2 | 129.5 |
| M11 | Vita | 02 | 19.29 | 28.44 | 35.07 | 41.05 | 43.19 | 46.11 | 259 | 10.32 | 24.54 | 102.4 | 157.4 |
| M03 | PSTV | 02 | 27.15 | 35.23 | 28.33 | 33.83 | 37.17 | 40.32 | 32 | 6.91 | 21.25 | 113.9 | 143.0 |
| M03 | PSTV | 12 | 24.21 | 33.51 | 29.04 | 36.01 | 50.19 | 53.01 | 77 | 6.64 | 22.99 | 112.9 | 154.6 |
| M08 | PSTV | 02 | 29.42 | 59.94 | 16.68 | 18.47 | 19.45 | 19.47 | 0 | 6.69 | 9.84 | 105.2 | 100.4 |
| M09 | PSTV | 02 | 23.90 | 16.58 | 59.72 | 75.90 | 80.67 | 85.31 | 360 | 39.14 | 20.96 | 98.9 | 119.1 |
| M09 | PSTV | 06 | 24.29 | 16.21 | 60.42 | 78.03 | 85.34 | 87.54 | 360 | 40.42 | 21.03 | 98.6 | 119.1 |
| M11 | PSTV | 02 | 20.16 | 25.67 | 38.88 | 45.57 | 49.44 | 54.30 | 319 | 11.63 | 27.02 | 103.3 | 147.8 |

The M08 camera faces a green console in the escape room. Neither
59.94 FPS result covers moving through the mission. On M09 the PSTV
spent about 14.6 ms per frame checking AI visibility inside simulation.
On M11 the handheld spent 9.44 ms drawing dynamic objects and 5.49 ms
on world meshes. These are inclusive measurements.

M03 looked different on the two systems. The handheld had saved lower
detail and a texture reduction of two. PSTV used defaults. Applying
the same options temporarily on PSTV brought back the flare. Normalized
image error against the handheld fell from 7.08% to 3.28%. Camera timing
and effects also vary. The change reduced PSTV throughput from 35.23 to
33.51 FPS. Keep player preferences intact and check the controls
individually before changing defaults.

### Frame profiling and run recorder off

The sampled campaign flight history remained active. Each build has
one accepted timing window per row. The [dev546 report](DEV546_PATHS_AND_PROFILING.md)
describes the preceding build.

| Map | Device | Build | Load s | FPS | Median | p95 | p99 | Worst | Late | Sim | Draw | Heap | Free |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| M09 | PSTV | 546 | 26.34 | 17.75 | 55.87 | 69.03 | 75.49 | 78.71 | 360 | 36.37 | 19.85 | 96.0 | 119.1 |
| M09 | PSTV | 547 | 23.09 | 17.96 | 54.92 | 68.52 | 73.30 | 77.79 | 360 | 35.79 | 19.78 | 96.3 | 119.1 |
| M11 | PSTV | 546 | 22.22 | 28.39 | 35.17 | 41.13 | 43.53 | 49.19 | 264 | 10.23 | 24.81 | 101.1 | 147.3 |
| M11 | PSTV | 547 | 23.52 | 27.11 | 36.66 | 43.09 | 45.51 | 49.48 | 310 | 11.09 | 25.6 | 101.4 | 147.8 |
| M11 | Vita | 546 | 19.34 | 29.39 | 33.88 | 39.78 | 42.56 | 48.04 | 205 | 9.99 | 23.83 | 99.7 | 156.9 |
| M11 | Vita | 547 | 19.45 | 28.98 | 34.30 | 38.79 | 41.65 | 47.81 | 241 | 10.19 | 24.14 | 100.4 | 157.4 |

There was a small improvement in the PSTV lift sample and a regression
in both M11 samples. All 360 M09 intervals missed the 30 FPS budget.
The handheld M09 exit confirmation timed out and required a controlled
stop. That run is excluded here. The first handheld M08 connection
ended before any game log arrived. Restoration was verified before the
retry. Across 15 deployment attempts, each original executable and
all 29 tracked handheld or 23 PSTV files were verified after restoration.
These observations do not establish clean exit or mission completion.

## Artifact checks

The 6,961,560-byte external-font package passed 19 identity checks.
Vita3K matched all seven installed files and remained closed.
Fourteen completed startups yielded no new compiled shader keys.
A missing development definition on the renderer prevented collection
of the detailed texture-request records. The dev548 build corrects the
definition. Dev547 cannot establish the absence of texture stalls.

| Artifact | SHA-256 |
| --- | --- |
| ARM ELF | `5364a16fa9852e7813a182337ffe9cf2122186cab9f0a7fb4ccc7906b8c0c5a4` |
| Executable | `1ca0b8505211d62975a23229a127725327a2243115e24aa5eae8f06baabe895a` |
| Internal VPK | `f8078079bf5fbe0589a5e4166e215a8ef6e68ac8329f66d5bbdee4d781721ef8` |

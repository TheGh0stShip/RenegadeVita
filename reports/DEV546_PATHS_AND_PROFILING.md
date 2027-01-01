# Dev546 · Pathfinding, pickup checks and CPU profiling

January 1, 2027. This was a diagnostic build for the two consoles.
[Dev541](https://github.com/TheGh0stShip/RenegadeVita/releases/latest)
remains the public alpha. [Campaign beta admission](campaign/BETA_READINESS.md)
is open. These tests measured specific checkpoints.

## A path the original queue lost

Removing the last node of a search closed it and then put its pointer
back at index 1. The next insert reused that slot. A later cost change
on the old node could overwrite an unrelated open node. In M08 the stale
portal was 11804 and the new occupant was 7297. Two identical requests
at frames 84 and 121 came back empty. With the corrected queue they
returned routes with costs 101.81 and 92.80. Once a character follows a
new route, subsequent requests can differ.

The [heap patch](../port/patches/wwlib-path-heap-membership.patch)
clears each vacated slot and returns immediately when the count reaches
zero. Clearing an owned queue touches only the live prefix. Externally
supplied arrays still get the full clear. The solver can release nodes
before clearing its queue, so clearing never dereferences those pointers.

A separate search of the live entries served as the membership reference.
Across 13 map starts and two later M09 windows, two passes of the reference,
the corrected queue and the queue with pickup filtering matched all 819
ordered path records and 251,929 scene queries per pass. Each pass covered
13,240 fixed simulation frames. In 113,852 removals there were 183 final
nodes and no stale operations on the corrected implementation. The 3,042
clears wrote 19,285 slots instead of 30,420,000.

## Keeping eligibility checks in order

The [pickup list](../port/compatibility/include/renegade_pickup_candidates.h)
shares the work of finding eligible soldiers during one original game
update. The normal list determines ties and the engine still evaluates
intersection and grants. Membership or control changes invalidate the
snapshot. Nested visits, overflow beyond 64 entries and calls outside
the tick use the original walk. The queue and pickup tests cover 50,000
queue operations and 25,264 pickup comparisons. More fixes return the assigned physics
history object, match the two-component dazzle parser to its format and
correct the build, observer and address format types.

The fixed 33 ms host replay used 1,000 frames from frame 60 on each
map and 120 frames each at M09 frames 1091 and 1680. Runs alternated the two builds on
the same pinned CPUs. These are simulation thread times
in microseconds across eight pairs.

| Host version | Median | p95 | p99 | Worst |
| --- | ---: | ---: | ---: | ---: |
| Corrected queue | 243.41 | 700.36 | 1334.56 | 10675.66 |
| With pickup filtering | 236.72 | 684.30 | 1296.71 | 8044.51 |

Total time fell in all eight pairs. The median reduction was 2.29%.
M05 improved 4.43%, M11 3.00% and the lift 1.54%. M13 took 1.75% longer,
M07 1.25% and M03 1.23%. Keep the correction and ordered filter. Investigate
the slower windows separately. The host cannot predict the Vita gain.

## What the two consoles showed

Both systems ran the original load path from the same saved checkpoints
at CPU / bus / GPU / crossbar clocks of 444 / 222 / 222 / 166 MHz.
The video recorder, still capture and scope profiler were off. Developer
flight recording and the usual logs remained on. The table uses game-frame
timestamps. M08 covers frames 241–720. M09 and M11 cover 121–480.
Load runs from the start of level loading to the first frame. Intervals
and mean simulation and render times are in milliseconds. Late counts
intervals longer than 33,333 µs. Heap is the sampled peak in use and
GL free is the minimum available VitaGL memory, both in MiB.

| Map | Device | Dev | Load s | FPS | Median | p95 | p99 | Worst | Late | Sim | Render | Heap | GL free |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| M08 | PSTV | 545 | 30.13 | 59.94 | 16.68 | 18.73 | 19.87 | 20.91 | 0 | 6.05 | 10.58 | 103.6 | 100.4 |
| M08 | PSTV | 546 | 28.36 | 59.95 | 16.68 | 18.75 | 19.57 | 20.55 | 0 | 5.98 | 10.64 | 103.5 | 100.4 |
| M08 | Vita | 546 | 26.09 | 59.94 | 16.68 | 18.33 | 19.43 | 26.71 | 0 | 5.98 | 10.63 | 103.2 | 108.8 |
| M09 | PSTV | 545 | 24.23 | 18.14 | 54.74 | 68.22 | 75.95 | 79.79 | 360 | 35.39 | 19.65 | 95.7 | 119.1 |
| M09 | PSTV | 546 | 26.34 | 17.75 | 55.87 | 69.03 | 75.49 | 78.71 | 360 | 36.37 | 19.85 | 96.0 | 119.1 |
| M09 | Vita | 545 | 22.43 | 19.35 | 50.97 | 63.76 | 72.10 | 74.11 | 360 | 33.69 | 17.89 | 94.3 | 129.5 |
| M09 | Vita | 546 | 21.95 | 19.59 | 50.25 | 63.93 | 69.93 | 73.09 | 360 | 32.76 | 18.17 | 94.7 | 129.5 |
| M11 | PSTV | 545 | 22.0 | 27.37 | 36.35 | 41.92 | 43.52 | 50.22 | 306 | 11.26 | 25.1 | 100.1 | 147.3 |
| M11 | PSTV | 546 | 22.22 | 28.39 | 35.17 | 41.13 | 43.53 | 49.19 | 264 | 10.23 | 24.81 | 101.1 | 147.3 |
| M11 | Vita | 545 | 19.96 | 29.67 | 33.52 | 39.34 | 42.91 | 48.00 | 189 | 9.48 | 24.04 | 99.3 | 156.9 |
| M11 | Vita | 546 | 19.34 | 29.39 | 33.88 | 39.78 | 42.56 | 48.04 | 205 | 9.99 | 23.83 | 99.7 | 156.9 |

Each row has one fixed player and camera position. M08 and M11 matched
positions across builds. The lift settled 0.23 game units apart on PSTV
and 0.22 on Vita. Both builds missed every measured lift deadline.
M11 on PSTV improved while the Vita result moved the other way. These
are single stationary comparisons. Further moving repeats are required.

The M08 PSTV dev545 run exceeded the planned stop and the first M11 Vita
dev545 CSV had only its header. Both were excluded and repeated. M09
exited through the normal pause menu. M08 and M11 used bounded stops
after the original death event beyond the measured window. Session logs,
frame files and saves were matched by digest. The executable, title files
and saves were restored and verified. All eight dev546 launches, including
two separate counter probes, used existing shaders. Neither console
reported a new disk or compiler program key.

## Which profiler worked

[Grarak's retail setup](https://github.com/Grarak/psp2-tooling/blob/a6100cf00d63e6a4c6afe198c541786bfbe7f1ce/RETAIL.md)
needs additional development components. USB alone cannot supply them.
The host-side ELF reader from that revision was useful for checking
addresses against the matching ARM executable. It resolved 44,443
dev546 function entries. The earlier dev545 profile recorded the callers. The quiet dev546 measurements did not collect caller addresses.

A separate opt-in trial used VitaSDK's performance library. Both devices
returned `0x805A1000` when loading the module. The test stopped before
any counter was programmed. No cycle, cache-miss or branch counter data
was obtained. The development source drops the failed experiment.
Use elapsed times, thread clocks and original engine scopes for these devices.

The dev545 profiled lift samples attributed 15.19 ms per PSTV frame and
13.81 ms per Vita frame to AI visibility rays. M11 spent about 0.67 and
0.62 ms there. In the dev546 lift measurements the main game thread
occupied about 98.5% of elapsed time. Two other cores reported roughly
87% and 81% idle. That suggests testing independent CPU tasks.

## Second-core experiment

A host experiment handed immutable raw animation samples to a second
thread. The main thread retained callbacks, hierarchy composition and a
nonblocking fallback. Across 15 windows, 177,683 pose evaluations produced
2,434,517 matching world matrices with visibility flags. All 140,055
ordered ray records also matched.

Individual wakeups raised simulation thread time 28.29% over six pairs.
Restricting jobs to larger hierarchies still cost 24.24%. With no work
on the reader, dispatch alone cost 9.30% in the shorter five-window test.
Batches of 4 and 8 took 7.32% and 6.30% longer. Batches of 16 improved
only three of five pairs, with changes ranging from 7.69% slower to
4.17% faster. The experiment stays out. Keep the existing archive, audio
and loading workers. A future worker must amortize its handoff over
more work and preserve the points where the engine observes results.

## Build identity

| Item | SHA-256 |
| --- | --- |
| ARM ELF | `fb3abe802939289556fa9753665571f83d8ece8ebe3592dfc4a6874a7ef4f713` |
| Executable | `d184e58fddeabf4266b3d4001be9d441f67aaf67538b28e55e5b28bd895777d2` |
| Private test VPK | `cb5b5f19caee370c5a6884f140049e9c86166633083eda98ffd7e2d6d031c91d` |

The 6,959,976-byte package passed 19 identity checks. Vita3K matched all
seven installed files and was left closed. The package uses external fonts
and contains no retail data. The build used a retained host validation
log. Separate current checks covered the path, pickup and replay results
above. The source with the rejected counter probe removed passed 2,503
host tests before the next grid change.

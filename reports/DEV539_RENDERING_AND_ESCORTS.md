# Dev539 · Texture uploads and the last three campaign missions

December 31, 2026 · Internal development candidate

## Campaign fixes

| Mission | What a player could see | What changed |
| --- | --- | --- |
| M09 | Waiting near the edge of the evacuation zone could leave Möbius standing outside it. | The escort keeps walking toward the evacuation marker while making progress. A blocked escort can still resume ordinary follow behavior. |
| M10 | The first keycard could lose its radar marker if it dropped before the briefing finished. | When the carrier is gone, the objective finds the one live card with the original refinery script. Ambiguous matches stay unmarked. |
| M11 | The final animation could award victory after Sydney died. | The callback checks the script’s existing saved death flag before it sends the success event. |

The changes preserve the original objective timers and completion conditions.
They add no saved fields. All three fixes replay from the original sources
through [the staging script](../tools/stage_sources.sh).

### What the host runs establish

* [M09](../tools/test_m09_evac_objectives.py) used controlled placement at the zone boundary. In the original run Möbius stopped outside for the full 60-second observation. The revised run recorded both characters inside, credited 903 and 900, then reported victory. Center entry and player re-entry also passed. Three checkpoint replays completed. If an escort made progress between checks and then stopped, the next check can take five seconds.
* [M10](../tools/test_m10_airstrip.py) used the real briefing timer and controlled the order of the drop. The old objective had no target on frame 623. The new one pointed to the dropped card with the normal HUD priority of 79. Both runs collected the card on frame 960 and won on frame 1832. A pre-change save from before the briefing timer and a new save both resolved the card. An older save made after the marker was already missing still lacks it. The original timer does not run again on reload. A proposal to save a new object ID failed the older save test and was dropped.
* [M11](../tools/test_m11_escort_warnings.py) reloaded a controlled loss during the final animation. The previous callback awarded victory on frame 53. The corrected version recorded the scheduled loss on frame 150. An uninterrupted success case loaded from a separate save still won on frame 88.

These controlled scenarios exercise specific callbacks. They do not establish
how often a player will encounter them or show that all three missions can
be finished without assistance on the Vita.

## Correct images after a texture upload

The second texture in a draw could upload through the first texture unit.
The DX8 cache still remembered both original requests and skipped rebinding.
The result could be the detail image on both layers, even on a later draw.

The [DX8 boundary](../port/renderer/vita/ww3d_dx8_boundary.cpp) now checks
the resident textures after both requests. When two stages stop sharing one
texture, each stage gets its own sampler settings again. The movie player
keeps its separate texture binding. Experimental DDS filtering stays off.

The same software GL test went from 216 incorrect draws out of 312 to zero.
The first incorrect pixel was RGBA (64, 255, 64, 255). The corrected pixel
matched (96, 60, 10, 255). Across optimized and UBSan runs, all 16,992
software GL draws matched. Each build replayed 6,144 warm draws without
an extra bind, upload, parameter write or allocation. These are host results.

## Peak memory during DDS loading

When an upload needs RGBA bytes, the loader now uses the private surface
until the synchronous upload returns. It then restores BGRA before exposing
the surface to the rest of the engine. All 27 paired checks matched the
original pixels, dimensions, mip levels and checksums.

| DXT5 input | Peak array bytes before | Peak array bytes after | Allocations before → after |
| --- | ---: | ---: | ---: |
| 512 × 128, 8 levels | 612,056 | 437,400 | 22 → 14 |
| 2048 × 1024, 10 levels | 19,573,834 | 13,981,450 | 26 → 16 |

These figures cover simultaneous loader arrays. They exclude GPU storage,
allocator overhead and other objects. The retained pixel counts stayed
the same. The 512 × 128 example saved 174,656 bytes at peak, or 28.5%.

### Host timings

Each row uses 32 alternating pairs. Times are microseconds per load,
calculated from each batch. Percentiles use nearest rank, so p99 and the
worst sample coincide at this sample count.

| Input | Version | Median | p95 | p99 | Worst |
| --- | --- | ---: | ---: | ---: | ---: |
| DXT5 512 × 128 | Before | 578.41 | 886.10 | 892.20 | 892.20 |
| DXT5 512 × 128 | After | 552.81 | 861.61 | 874.74 | 874.74 |
| DXT1 512 × 128 | Before | 473.25 | 719.22 | 734.73 | 734.73 |
| DXT1 512 × 128 | After | 475.52 | 770.52 | 781.07 | 781.07 |
| DXT5 2048 × 1024 | Before | 25,020.33 | 31,798.33 | 34,265.70 | 34,265.70 |
| DXT5 2048 × 1024 | After | 23,702.88 | 35,318.96 | 35,634.52 | 35,634.52 |

The memory savings are measurable. Timing varied. The smaller DXT1 case
slowed down and the large DXT5 tail got longer. A matched handheld scene
is still required to assess frame rate and device memory.

## What the Vita showed

A physical Vita ran M09 on Easy with waypoint input and no gameplay
assistance. The recording shows the first lift, laboratory and suit
sequence. Objective 901 completed, objective 902 appeared, and Havoc
collected both containment keys. On step 11 of 68 he kept returning to
optional pickups instead of entering the containment door. In 129.69
seconds the pilot tried five pickups. Three timed out. Two restored
50 health. We stopped the attempt and verified the original executable
and all 29 tracked files. This was a controlled stop, so normal exit
remains untested.

The 90-second review clip decoded at 59.94 video frames per second with
two active 48 kHz audio channels. We sampled the game's displayed FPS
five times per second. The 419 readable samples had a median of 42.8 FPS.
The lowest ten-second median was 18.9 FPS near the first lift. Missing
counter readings during the scene were excluded. This clip does not
reach evacuation or establish a performance improvement.

There is a separate escort issue in this build. In a controlled host
replay, Havoc walked out of the zone while Möbius was still approaching.
The escort kept walking toward the marker after a reload. The next check
must distinguish a player waiting at the edge from a player who has left.

Across 21 USB sessions on 15 builds, the audit found 20 complete startup
sequences and no new fixed-function disk or compiler keys. One older
startup was incomplete. All builds carried the same 1,386 shader programs
in 84,344 bytes. Runtime linking still occurs.

## Repeated slow sections on earlier builds

These readings come from the in-game counter in seven recordings. Each
cell pairs a ten-second reference median with a ten-second scene median
from the same attempt. One recording included two M04 attempts.

| Scene | Attempt 1 | Attempt 2 | Attempt 3 | Attempt 4 |
| --- | ---: | ---: | ---: | ---: |
| M02 power plant | 28.70 → 19.40 | 30.40 → 20.25 | 30.90 → 18.80 | 28.95 → 17.95 |
| M04 first mate | 30.80 → 20.00 | 34.75 → 21.20 | 33.70 → 21.50 | 29.80 → 18.60 |

For M02, use the first logged descent around (1069, 990, −4.1) between
the lifts. Compare the ten seconds starting 14 seconds before that point
with the ten starting four seconds before it. For M04, compare the ten
seconds before completing step 10 with the ten before collecting the
first mate's keycard at step 12.

Moving each pair of windows together by up to one second in 0.2-second
steps still left losses of at least 8.3 FPS in M02 and 9.1 FPS in M04.
Autosaves had already finished. The recorded writer spent at most 37.6 ms
writing and syncing across either longer section. These windows show
sustained slowdowns. They cannot establish how much FPS a release build
would gain by disabling logs.

## Next performance comparisons

Extend the M04 first mate and keycard comparison through route step 13.
On the completed dev534 take, steps 10–13 spent 51.8 seconds below 25 FPS.
The interval after step 12 accounted for 24.4 of those seconds. The M02
power plant had a 12-second continuous stretch below 20 FPS. Both figures
come from the recorded game counter at five readings per second.

The alternative weather storage and delayed sound changes remain separate
experiments. The embedded shader pack and default mip filters are unchanged.

## Build checks

The 185 focused tests and a separate 34-test keycard check passed.
All 84 ASan/UBSan probes passed. The build reused the retained dev318
host validation log. Its current suite ran 611 tests with one skip.

The ARM package passed all 20 identity checks. The build script stopped
at the install step because its default Vita3K location was empty. We
checked the previous title against its installation receipt, then ran the
same installer on the existing emulator storage. All nine files matched
the VPK. The emulator stayed closed.

| Artifact | SHA-256 |
| --- | --- |
| ELF | `a7eaa3831c6afa4244716c674d84f84f6389e2646480f3ccb007a579889441d7` |
| Packaged executable | `70052fab05228a245c903c54fb0b68bf3a1705622a234768cabb986d9d4fdfa3` |
| Private VPK | `898834f07007af7fae273525f60bf3e861b575a74e742a79b3e17a8b4022d43d` |
| Shader pack | `1d20b9cfa160b77377b5e8c516c57cbdd7f90e6df9bfce8952be982780450903` |

The private VPK, game data and full recordings stay local. Selected clips
appear in the [gameplay section](../README.md#ps-vita-gameplay). Public downloads
remain [dev419 and the dev433 prerelease](../README.md).

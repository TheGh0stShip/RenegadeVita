# Dev535 · Rain and other precipitation

December 31, 2026 · Internal test on a PS Vita. Public downloads are unchanged.

## Decision

Keep [dev534’s static lookup](DEV534_GAMEPLAY_PERFORMANCE.md). The weather experiment reduced CPU time on the host, but the handheld spent more time below 20 FPS on the ship. The result warrants a fixed-camera retest before adoption. The default source has the same engine and ordered patches as dev534.

## Handheld comparison

Each recording used the original mission, an unassisted route on easy and the in-game FPS display with reduced diagnostics. The [counter reader](../tools/analyze_gameplay_fps.py) sampled the display five times a second and rejected gaps in ten-second windows. Times are aligned to the first gameplay frame and the pilot’s mission events. Whole-mission totals include completed attempts only and run from spawn to the victory event.

### M04 · Stowaway

| Section | Median FPS, dev534 → dev535 | Lowest 10 s median FPS | Seconds under 20 FPS |
| --- | ---: | ---: | ---: |
| First mate, goals 10–12 | 23.5 → 20.0 | 21.10 → 18.35 | 4.0 → 16.2 |
| Upper deck, goals 48–53 | 23.4 → 19.5 | 19.90 → 15.25 | 8.6 → 20.0 |
| Captain, goals 50–52 | 20.3 → 19.1 | 20.20 → 19.00 | 6.0 → 8.8 |
| Return from goal 53 | 27.9 → 21.5 | 23.60 → 17.10 | 2.0 → 16.2 |
| Whole ship | 34.2 → 33.1 | 19.90 → 15.25 | 17.0 → 82.2 |

The dev535 ship recording shows a first-attempt victory with four stars, both secondary objectives and zero reloads. The slowest window starts at 709.0 s in the raw capture. The upper deck lasted 37.6 seconds, against 38.8 in the completed dev534 attempt. Across the ship, 11.4% of the 722.0 readable seconds fell below 20 FPS, up from 2.4% of 707.4 seconds.

The dev535 route took a longer path near the first keycard and after leaving the first mate. The videos show different fights and camera angles. The dev534 completion followed a restart. Those differences prevent assigning the full slowdown to the weather code. Used heap at first level start was 90,023,080 bytes on dev534 and 90,023,088 on dev535.

### M02 · Armored Assault

The plant window starts at the lower lift and ends when the game completes objective 202, between route events 39 and 42. Each result below uses the first pass through the plant. The dev535 recording reached the objective but Havoc died later at event 58. The retry was stopped for the dev534 comparison. No dev535 mission time or completion is inferred.

| Build | Readable seconds | Median FPS | Lowest 10 s median FPS | Seconds under 20 FPS | Below 20 |
| --- | ---: | ---: | ---: | ---: | ---: |
| Dev528 | 62.2 | 29.4 | 18.85 | 7.0 | 11.3% |
| Dev529 | 61.4 | 30.5 | 20.25 | 6.4 | 10.4% |
| Dev535 | 53.4 | 27.6 | 18.10 | 10.6 | 19.9% |
| Dev534 | 70.0 | 32.3 | 17.85 | 12.2 | 17.4% |

Dev534 produced the highest median at the plant and the lowest sustained reading. The slowest ten seconds began at 754.0 s in the dev534 capture and 739.6 s in the dev535 capture. The footage shows the camera facing different parts of the plant. The plant remains a performance target. Its level-start heap readings were 119,190,272 bytes for dev534 and 119,190,488 for dev535.

Dev534 finished M02 on the first attempt with three stars and no reloads. From spawn to victory its median was 35.6 FPS over 1,042.0 readable seconds. The counter read below 20 FPS for 24.0 seconds, including 12.2 seconds at the plant. The plant accounted for just under 7% of the readable time and just over half of the time below 20 FPS.

## Why the ship and the power plant

[The handheld survey](DEV534_GAMEPLAY_PERFORMANCE.md) put the M04 upper deck and M02 power plant at the bottom of the measured sections. On the host, 14.1% of the CPU samples in the M04 deck section landed in the weather update. The scene can have thousands of particles even when only a few make it through the camera checks.

The experimental [engine patch](https://github.com/TheGh0stShip/RenegadeVita/blob/f75f946bc00192827f5f7fce9d7e147f8eb3941c/port/patches/combat-weather-particle-pages.patch) keeps the original weather simulation. It replaces a separate pair of list pointers in every particle with blocks of 256 records. Each update visits the records in birth order and closes holes as particles expire. Drawing reads them in reverse so blending and vertex batch order stay the same. The particle limit, density, random draws, ray tests, visibility rules, detail and timing remain unchanged.

The compiler’s ARM debug records confirm a drop from 80 bytes to 72 per particle before allocator overhead. Each block uses 18,432 bytes and grows independently. A system frees an empty tail block once there is at least half a block of additional slack. An empty system frees all blocks. This avoids allocating a second full array during growth. The table of 43 pointers and the capacity counter take 176 bytes per weather system on ARM.

## Host comparisons

A replay at 50 ms ran both update loops on the same frame, alternating the order. The harness checked the surviving positions, velocities, lifetimes, collision data, texture pages, orientation and render order after each step. The original list remained in control. The timing excludes comparison work, generating new particles, scene ray tests and the draw itself. Each cell gives median / p95 / p99 / maximum **CPU microseconds** for the particle loop.

| Section | Updates | Original list | Paged storage |
| --- | ---: | --- | --- |
| M04 · first mate | 486 | 607 / 1656 / 2748 / 3878 | 153 / 393 / 1571 / 2407 |
| M04 · upper deck | 908 | 581 / 1273 / 1915 / 2663 | 121 / 330 / 533 / 1476 |
| M02 · power plant | 921 | 212 / 693 / 1200 / 2431 | 61 / 260 / 584 / 2347 |
| M04 · whole run | 13,861 | 244 / 889 / 1870 / 7073 | 81 / 261 / 592 / 2668 |
| M02 · whole run | 21,257 | 123 / 572 / 1141 / 4692 | 53 / 214 / 412 / 2491 |

Both orders favored the new loop at the median in all three target sections. Across both missions 87,207,943 surviving particle states matched. The largest observed allocations in the comparison were 7,424 slots in M04 and 6,912 in M02. That represents 534,528 and 497,664 bytes of particle storage respectively. The console’s peak heap use remains unmeasured.

### Whole simulation on the host

A separate comparison timed the complete `A31_Interactive_Run_Simulation_Frame` call. Both executables used the dev534 static lookup. Only the weather translation unit changed. Both ran the same unassisted route on easy with a 50 ms step, clock origin 10000 and zero restarts. Neither invoked the optional HUD test that forces rain. The component logs show live particles on frame two of each mission.

Separate passes gave inconsistent results. For example, two runs of the **same** original M04 binary had median costs of 1,670 and 498 µs. Pooling the unpaired passes gave 868 → 887 µs on M04 and 717 → 737 µs on M02. The load on the shared host changed throughout the tests.

For a tighter comparison, a host-only link wrapper ran the two versions on one CPU and waited for both to finish each frame. It alternated which version stepped first and reversed that order on the second pass. Thread CPU timing excluded the waits. Every time and position matched at all 63 M04 and 67 M02 progression events on both passes. The table gives median / p95 / p99 / maximum **CPU microseconds** through the victory event. The last column compares sums of CPU time in each row.

| Section | Frame pairs | Dev534 | Dev535 | Total CPU saved |
| --- | ---: | --- | --- | ---: |
| M04 · first mate | 972 | 797 / 2212 / 3621 / 9238 | 737 / 1823 / 3460 / 8537 | 8.65% |
| M04 · upper deck | 1,816 | 757 / 1489 / 2095 / 3719 | 721 / 1407 / 1816 / 3392 | 5.25% |
| M04 · captain | 880 | 793 / 1517 / 2196 / 3719 | 748 / 1370 / 1816 / 3392 | 6.06% |
| M02 · power plant | 1,842 | 528 / 973 / 1417 / 2714 | 515 / 955 / 1353 / 2646 | 2.51% |
| M04 · whole run | 27,718 | 481 / 1339 / 2212 / 56937 | 458 / 1230 / 2029 / 52717 | 6.03% |
| M02 · whole run | 42,508 | 436 / 892 / 1472 / 22474 | 429 / 864 / 1455 / 21380 | 1.98% |

Both paired passes favored the new median in each section. The captain is part of the upper deck. The host does not run the handheld GPU path. These figures measure the simulation only.

### How much data moved

A follow-up counted each surviving record copied to a new slot. It agreed with all 35,118 per-update counts from the earlier particle test. On the M04 upper deck, the loop moved 4,633,249 of 4,640,756 survivors (99.84%). The median update copied 349,272 bytes of particle records and the maximum copied 521,064. At the M02 plant, 97.03% moved and the median was 190,728 bytes.

These counts describe assignments in the simulation. They cannot measure cache misses or DRAM traffic on the Vita. Avoiding copies only at the start of the array would still have left 4,408,905 moves on the upper deck. A future test should keep live records in place, preserve blending order and measure total costs on the device.

## Correctness

At [the tested commit](https://github.com/TheGh0stShip/RenegadeVita/commit/f75f946bc00192827f5f7fce9d7e147f8eb3941c), the draw test compared the complete vertex stream and batches with the original engine across 360 scenes, 664,524 input particles and 947,823 submitted vertices. The ray test covered 960 updates, 1,094,680 rays, 3,193,474 live particles and 249,795 random draws with sanitizers and again under optimization. The tests also exercise the full allocation limit, release and regrowth, repeated changes of density, wind and camera changes, ages, landing and expiry. A deliberately broken compaction step must fail the comparison.

```bash
python3 -B -m unittest tools.test_weather_render tools.test_weather_rays tools.test_nearest_first_ray
```

## Verification and reuse

The [experimental revision](https://github.com/TheGh0stShip/RenegadeVita/commit/f75f946bc00192827f5f7fce9d7e147f8eb3941c) matches all 43 recorded inputs. It used 946 ordered patches and passed 147 focused tests, 84 ASan/UBSan probes and 20 identity checks. All nine files installed in Vita3K matched the VPK. Vita3K was not launched.

The [retained default](https://github.com/TheGh0stShip/RenegadeVita/commit/5ba69c5ee8dd3c3e4e543bfa7e0cc6d77fc758f2) has 945 ordered patches. Regeneration reproduced the original staged bytes and the dev534 inputs. The default passed the same focused checks and all 84 sanitizer probes again. The host manifest now registers the gameplay counter, shader audit and static lookup tests that were missing from the dev534 CI run. Across 460 runnable modules, 2,463 tests ran with 26 skips and no failures.

| Dev535 artifact | SHA-256 |
| --- | --- |
| ARM ELF | `95db95e59cf02440dac5493d5b8ccf22ca80d593f73bf1d48248f86ff31ae687` |
| Private VPK | `7ff5cb6a0ffd146a0eaedb54c4570ef3f67e24dcdf63fbbf5e8345855ce6e92d` |
| Installed SELF | `4b50bf1c650d26797e455b38a9466d57272d6d850908ced78ca074159f9dda82` |

The recording machine stores clips in a private review folder. The dev535 ship MP4 decoded all 45,319 video frames and both audio channels. Only the plant excerpt is retained as an MP4 from the failed dev535 M02 attempt. It decoded 8,450 video frames with stereo audio. These counts describe the recordings. The game counter supplies the performance numbers.


The dev534 M02 retake decoded 65,490 video frames and stereo audio. The final audio and video timestamps were 11.5 ms apart. On both M02 runs the first USB capture failed to start. The second opened before gameplay. The private playback index links eleven recordings and identifies the lowest sustained readings on each clip’s own timeline. That timeline differs from raw capture time when a clip starts after the menu. Sampling the exported clip from zero shifts the five-per-second sampling points slightly. For example, the dev534 plant low is 17.90 FPS at 12:06.4 in the MP4 and 17.85 at 12:34.0 in the raw file.

The handheld was stopped under control after the score screens or the interrupted retry. The restoration checks confirmed the original executable, the state of all 29 tracked files and an idle device. These runs do not establish clean exit.

### Shader coverage

Across 16 handheld sessions from 12 builds, the audit matched each log to its executable and shader pack. Fifteen captured a complete startup. The earliest dev522 session ended too soon to count. The 25 closed level summaries cover M13 and M01 through M05. All 135 recorded program events were links. There were no recorded fixed-function compiler calls, disk loads or new program keys to distribute. These counters cannot rule out other sources of first-use stalls.

All tested packs match the [dev433 prerelease bundle](../docs/SHADERS.md), with six vertex and 1,380 fragment programs in 84,344 compressed bytes. The pack SHA-256 is `1d20b9cfa160b77377b5e8c516c57cbdd7f90e6df9bfce8952be982780450903`. The dev419 main download has a different cache tag and a smaller starter set.

# Petra Canyon, campaign inventory and speech preparation

**December 29, 2026 · A3.5-dev515 · Internal alpha**

The original engine again completed M13 and M01–M11 in one assisted host process. The most useful result for players is narrower. The previous reader lost inventory state on six of 11 identical new files. The revised reader preserved it on all 11. Previously affected saves still carry ambiguous data.

## Three Petra Canyon sequences

The [M08 controller patch](../port/patches/scripts-m08-petra-controller.patch) corrects the three X8I sequences in Petra Canyon. The [dev514 escort](DEV514_PETRA_AND_AIRSTRIP.md#m08-escort) and two X8D prison drops are separate. The prison triggers still need ordinary gameplay evidence.

Five entry zones and five exit zones share controller 109626 on the supplied level. The released code addresses 100389, absent on this map. The original controller now uses 109626 when present and retains the earlier address as a fallback. All three cinematics still run through the original script, at zero, one and two seconds, alternating between their own pairs of locations.

A simple address correction allowed repeat entries to start extra cinematics. The [authored files and events](../tools/test_m08_petra_controller.py) attach the flight observer on frame zero and the participant on frame 401. The controller tracks the cinematic owner until the first callback and then tracks the flight. Only that flight can release the pending slot before registration. A delayed callback from an older flight cannot clear its replacement. A unit retains one pending 20-second follow timer. Deactivation prevents that timer from restarting the action.

| Host check | Observed result |
| --- | --- |
| Address correction alone, 33 ms | Four starts on the ordinary assisted route and nine after two rapid exit and entry pairs. This was a private comparison build. |
| Final code with trace, 16, 33 and 50 ms | All nine paired comparisons agreed between ordinary and repeated entry. Checkpoint 13 had one start. Both 14 and 16 recorded lanes 1, 2, 3, 1 including one legitimate retry. No teleports or route skips were reported. |
| Final host binary, three cold starts | At checkpoint 13, the saved pending ID matched the live flight in each file. Each continuation followed the route to the next three goals. All three saves then had one participant per lane, no pending flights, an inactive controller and no active following. Each reloaded for a further 120 frames. |

Controller fields 1–9 remain intact. The three pending IDs use 10–12. The participant saves the follow and timer flags separately. Loading an older active-zone save does not synthesize a missing sequence. Leave the area and enter again to give it a new activation. These checks establish script state. Visual timing and a full unassisted traversal remain open.

## Inventory compatibility

The [original serializer](../port/patches/combat-inventory-empty-save.patch) had two meanings for the same stored pair. Loading a live empty slot could apply an old default. The writer retains fields 18 and 19 and adds a three-byte optional record only for that ambiguous case. The reader checks the version, sizes, required fields and values. Old unmarked saves keep the original conversion. The [regression test](../tools/test_inventory_persistence.py) covers order changes, unrelated fields, duplicates, short reads and conflicting values.

The two host readers used the same executable objects except for the inventory translation unit. The comparison linked that unit from [dev514](https://github.com/TheGh0stShip/RenegadeVita/commit/77ca7aee) and loaded byte-identical private copies of the 11 new files. Neither the reference state nor the strict comparator changed. We verified the file bytes before and after. Health, armor and mission checks passed in both readers.

| Newly written checkpoint | Timing in ms | Prior reader inventory matches | Current reader inventory matches |
| --- | --- | ---: | ---: |
| M03 goal 1, unassisted | 16, 33, 50 | 3/3 | 3/3 |
| M08 goals 10, 12 and 16, assisted | 33 | 0/3 | 3/3 |
| M08 goal 13, assisted | 16, 33, 50 | 2/3 | 3/3 |
| M10 goal 16, assisted | 33, 50 | 0/2 | 2/2 |

**Older files are a separate result.** Two archived M03 cases passed. The archived 33 ms M03 case, three M08 cases and two M10 cases still differed. The new M03 sample at 33 ms did not contain an ambiguous field. Its success cannot establish recovery of the older case. No original saves were rewritten.

## Speech planning measurements

The [definition resolver](../port/platform/a35_level_sound_plan.h) now lends a filename only for immediate use on the game thread. [Speech preparation](../port/platform/a35_sound_foresight.h) reuses a temporary lookup string per scan while the indexed entries own their names. Each translated remark still resolves its current sound definition. The [read-ahead queues](../port/platform/a35_sound_readahead.h) advance a cursor instead of shifting all remaining entries on each removal. They preserve blocked reads, priority promotion and dispatch order. Three cursors add 12 bytes per instance on ARM.

The paired host probe sampled the current game state at frame 16 with a 24 MiB read-ahead budget. It discarded the completed plan, then restored the entries, index, pending queues, statistics and visited set before each trial. It compared five warm-up pairs and 101 measured pairs per mission in alternating order. The first harness stopped on M05 because a queue already had a consumed prefix. The corrected comparison initialized both sides with the same pending suffix before timing. All 909 measured pairs agreed on visited definitions, entry state and queue order.

Times below are median, p95, p99 and worst in microseconds for the nearby character scan. The last column counts faster trials out of 101.

| Map | Remarks checked | Promotions | Dev514 | Dev515 | Faster |
| --- | ---: | ---: | --- | --- | ---: |
| M03 | 104 | 88 | 18.119 / 20.869 / 33.540 / 38.460 | 14.750 / 17.510 / 32.269 / 47.579 | 98 |
| M04 | 398 | 258 | 61.629 / 72.359 / 99.759 / 105.118 | 49.889 / 64.539 / 77.959 / 90.998 | 96 |
| M05 | 208 | 177 | 31.839 / 37.109 / 49.079 / 52.499 | 25.169 / 32.300 / 42.509 / 56.169 | 96 |
| M06 | 0 | 0 | 2.590 / 3.760 / 4.350 / 4.400 | 2.620 / 3.430 / 3.750 / 4.029 | 46 |
| M07 | 0 | 0 | 3.220 / 4.170 / 5.530 / 5.760 | 3.270 / 4.120 / 5.610 / 6.130 | 32 |
| M08 | 410 | 345 | 74.568 / 90.549 / 124.209 / 139.888 | 59.389 / 64.009 / 79.108 / 128.328 | 99 |
| M09 | 137 | 121 | 23.800 / 46.089 / 51.469 / 72.239 | 20.070 / 25.970 / 29.729 / 50.219 | 101 |
| M10 | 0 | 0 | 3.690 / 4.680 / 6.200 / 16.950 | 3.600 / 4.790 / 5.830 / 12.860 | 55 |
| M11 | 481 | 271 | 83.769 / 105.149 / 124.908 / 142.568 | 66.569 / 73.819 / 89.139 / 110.520 | 99 |

All six scans with remark lookups had a lower median. The worst M03 and M05 samples increased. M06, M07 and M10 did no remark lookups in this sample. These figures measure CPU work in the host process. No claim about playback quality, whole-game memory or console FPS follows from them.

The independent dispatch test timed 101 alternating pairs without file I/O. One entry in eleven was promoted. The two implementations produced identical order and exhausted the urgent queue. Times are median, p95, p99 and worst in microseconds.

| Entries | Erase first | Cursor |
| ---: | --- | --- |
| 265 | 4.29 / 4.48 / 4.56 / 4.69 | 1.17 / 1.27 / 1.31 / 1.31 |
| 345 | 6.27 / 6.49 / 6.66 / 6.70 | 1.50 / 1.58 / 1.62 / 13.099 |
| 4,096 stress | 507.323 / 537.652 / 542.683 / 699.050 | 17.260 / 19.080 / 32.779 / 32.930 |

The cursor removes quadratic movement. The worst 345-entry sample regressed and remains in the record. The [retained test](../tools/sound_readahead_test.cpp) checks promotion, blocking, reuse of temporary storage and clearing a partially consumed queue.

## Campaign and verification

At a simulated 33 ms step, the final run won all 12 missions, recorded all 11 inventory handoffs and returned to the main menu. It used protection, grants and **45,341 restored health and armor points**. It reported no restarts, teleports or skipped goals. M08 retained the original inventory reset. The host skipped 36 movie requests. All nine independent M03–M11 runs completed 600 frames, saved and completed 600 more in a new process with 24 MiB of read-ahead.

The first suite crossed a relink and reported a storage failure. Two tutorial checks also caught the combat patch order. The inventory patch now precedes the final instrumentation patch. The unchanged tutorial and storage assertions passed on the stable binary. The final uncached suite passed 451 modules, including 176 sanitizer modules. It recorded 2,417 cases including 20 skips. Three command-line drivers were excluded. The package workflow retained the historical dev318 integration log alongside the fresh checks.

The [12-hour report](2026-12-29_1206_CST_STATUS.md) ends before this revision finished testing.

### What happens without input

All three mid-flight fixtures survived 120 frames at their original timing. With no input over 600 frames, only the 16 ms fixture at the 16 ms step survived. The others ran longer in simulated time and the player died. At a fixed 33 ms step, the three fixtures all survived 480 frames. At 600, the 16 and 50 ms fixtures survived and the 33 ms fixture did not. All of these loads passed the initial state comparison. A successful load does not guarantee survival.

### Unassisted attempts

We also started each later mission separately using the unchanged campaign routes and [existing runner](../tools/run_campaign_pilot.py) with assistance off, no restarts and a limit of 1,400 simulated seconds. **None of the 27 attempts won.** The logs reported 23 player deaths, three mission failures with the M07 player at zero health and one M03 timeout. These outcomes describe the automated player. They do not establish that a human cannot finish or that the engine caused the losses.

Each cell gives the outcome and the active route step when the run ended. The denominator counts route steps, not retail objectives. Simulation timing is independent of the display frame rate.

| Map | 16 ms | 33 ms | 50 ms |
| --- | --- | --- | --- |
| M03 | death 14/45 | time limit 20/45 | death 14/45 |
| M04 | death 4/64 | death 2/64 | death 2/64 |
| M05 | death 16/43 | death 24/43 | death 23/43 |
| M06 | death 2/25 | death 9/25 | death 3/25 |
| M07 | mission failure 14/34 | mission failure 6/34 | mission failure 14/34 |
| M08 | death 6/38 | death 6/38 | death 7/38 |
| M09 | death 10/68 | death 9/68 | death 7/68 |
| M10 | death 4/25 | death 4/25 | death 5/25 |
| M11 | death 1/60 | death 1/60 | death 2/60 |

**Paired regression check.** We repeated all 27 attempts after compiling the three changed translation units against the earlier source at [77ca7aee](https://github.com/TheGh0stShip/RenegadeVita/commit/77ca7aee). The other objects, data, routes and run settings stayed fixed. All 8,254 lines beginning with `A4 campaign pilot:` matched byte for byte, including the outcomes. The routes still stop in the same places. They give no evidence of a new regression in these attempts.

The comparison executable SHA-256 is `7fc15ea1e35ccada9bcddbeb78f9416abf4060e691e388a9eec6a94e8c8fa444`. Its full hash differs from the original dev514 host binary. As a control, the same build method with current source produced identical copies of all three dev515 object files after excluding debug sections. The linked dev515 control also matched when compared without debug information and the generated build ID. This is a source comparison, separate from the archived binary and physical evidence.

The unassisted M08 attempts ended before the in-flight checkpoint. The next meaningful comparison is ordinary play through that area on hardware. No route, protective grant or mission condition was changed to improve the results.

### Native build

The ordinary ARM package has development checkpoint launch disabled. All 19 identity checks, 18 manifest entries and 919 registered patch hashes verified. The engine linked 1,637 script factories. Upstream remained unchanged. The VPK held seven application files without retail data. Every installed file in Vita3K matched the package. Vita3K stayed closed. The linker retained the existing warnings about wchar_t sizes.

| Artifact | SHA-256 |
| --- | --- |
| VPK · 6,779,138 bytes | `833e7ed509a500c64bdf50bf1dfe6d74a5a67bd52d772f833cc7134ddd17ddff` |
| Executable | `ebc1aacb9f3d10d78e7c3a849e5d4e9298deba5d2c882a80eb549bf79b96e91b` |
| ARM ELF | `26656a351160cee8ea1a04534b2bfbfe222296788ef00ee11d8f190b4fbdeb75` |
| Diagnostics | `051dd6a5756f4db8eded56fa1ac5c9be113048808c2df2e412d5d5ee7b309a16` |
| Host binary | `54f383b5746c3afc71fda46774784cacdbe15a69a270a931c183a29d23101066` |
| Patch inventory | `3d1a03593a42e2d7c12a1d1f14715592f9c033f9b394563a37bf46e3ca8313e5` |

## PlayStation TV

### M08 in-flight reload

**December 29, 12:19–12:22 p.m. CST.** The console played the two intro movies with zero recorded drops. It loaded the assisted 33 ms goal 13 fixture through the ordinary slot 2 menu. The source save contained controller 109626 with pending ID 1500000451 matching its live lane 1 flight. The PSTV counted 581 physical objects and 553 observer references at load, matching the host counts. At frame 120 the player was upright, grounded and at full health. The log also recorded the separate friendly helicopter on path 100800. The console log does not identify the Petra C participants or establish their flight counts.

EVA displayed three objective rows according to the log. The first row was pending objective 804. All 108 primary sound entries remained paused on Quit. The mixer reported 5,534 writes with no failures, recoveries or silent blocks. There was no listening or visual review.

The player remained stationary. One of 119 opening intervals exceeded 33.333 ms. Across all 190 intervals, median, p95, p99 and worst were 20.267, 29.097, 30.957 and 33.919 ms, averaging 47.87 FPS. Sampled heap in use was 109,426,992 bytes at frame 120 and 107,649,736 at frame 191. Those are spot measurements. All 191 frame records matched this mission and build. The game exited normally. All 14 inputs were released and the prior executable and 23 files verified at idle.

Private log SHA-256 `10a12ad2ccebbe87065df8ff41bc849a6e7ca3b41acf925109b5d3d3fc1e1e7f`.

### M11 movement

The first M11 preflight found another application in the foreground and stopped before a launch, file change or input. After two idle checks more than a minute apart, a fresh test ran from 12:25 to 12:27 p.m. CST. The same starting save and camera produced 229 first-frame draws and two hidden updates on both dev514 and dev515. The player stood still for the first 120 visible frames. A 650 ms forward input followed by 180 ms neutral moved the player along a 4.055-metre path. Only intervals with changed player coordinates count below.

| Build | Moving intervals | Late | FPS | Median / p95 / p99 / worst, ms | Mean simulation / render, ms | Draws per moving frame |
| --- | ---: | ---: | ---: | --- | --- | ---: |
| [Dev512](DEV512_ANIMATION_AND_EVACUATION.md#matched-pstv-openings) | 22 | 5 | 31.84 | 30.930 / 34.487 / 35.069 / 35.223 | 11.054 / 20.164 | 208.4 |
| [Dev514](DEV514_PETRA_AND_AIRSTRIP.md#matched-m11-and-m03-openings) | 20 | 11 | 29.53 | 33.492 / 37.656 / 41.665 / 42.667 | 11.778 / 21.663 | 221.4 |
| Dev515 | 19 | 12 | 28.41 | 35.296 / 40.526 / 41.600 / 41.868 | 12.846 / 21.941 | 229.2 |

The mean interval grew by 1.330 ms versus dev514. Simulation accounted for 1.068 ms of the difference and rendering for 0.278 ms. Mean time outside the measured frame fell from 0.421 to 0.406 ms. No texture decode or upload counter increased during any of these walks. The number of draw calls changed, and the walks were short. The result warrants a longer matched route with simulation and render timing. It cannot isolate the cost of the speech changes.

All 203 dev515 frame records matched the build and mission. Sampled heap was 101,383,344 bytes at frame 120 and 100,687,160 at frame 203. Both movies completed with zero dropped frames. The audio provider recorded 5,253 writes without a failed write, recovery or silent block. All 140 primary sounds stayed paused on Quit. The 15 input sequences were released. The original executable and all 23 files verified at idle.

Private log SHA-256 `ed1c44bd2882eea5214c54a347a6f1e60ef1a918071edf563bdb833b3a6d679c`.

### Matched stationary openings

For each map we matched the dev514 save, initial draw count, camera and player positions over the first 120 visible frames. Each interval runs from the end of one frame to the end of the next, including any work between them. A late interval exceeds 33.333 ms.

| Map | Dev514 late | Dev515 late | Dev515 median / p95 / p99 / worst, ms | Average FPS |
| --- | ---: | ---: | --- | ---: |
| M03 | 11/119 | 13/119 | 21.840 / 39.728 / 47.613 / 49.591 | 39.19 |
| M11 | 26/119 | 24/119 | 30.472 / 35.337 / 36.690 / 37.188 | 32.20 |

Both builds had 37 late intervals in 238. Both maps missed the interim 95% target. Eleven of M03’s 13 late intervals occurred by frame 25. Seventeen of M11’s 24 occurred after frame 25. M11 time outside the measured frame between frames 16 and 17 fell from 6.580 to 5.543 ms. The complete interval still took 33.487 ms. These checks do not establish a console speedup from speech preparation.

**M03 · December 29, 12:28–12:31 p.m. CST.** All 292 frames were stationary, with 170 draws in the first visible frame and three hidden updates. The intro movies reported zero drops. Heap samples at frames 120, 240 and 292 were 112,457,744, 112,781,552 and 110,732,976 bytes. The audio provider reported 5,315 writes, no failures, recoveries or silent blocks. All 279 primary sounds stayed paused on Quit. All 14 inputs were released. The original executable and all 23 files verified at idle.

Private log SHA-256 `cff5f1f9cdd53457cd3b7c7c685b2a53a44ae1118ee74557671873f4a8b071af`.

The first three clean PSTV launches yielded 686 matching frames. All 43 input sequences were released. These runs followed the [earlier cutoff](2026-12-29_1206_CST_STATUS.md).

### Longer M11 walks

Two more PSTV runs used the same save. The original executable and all 23 files verified after each. All inputs were released, temporary flags were absent and the device returned to idle.

**Profile enabled.** After 120 frames at rest, 2,500 ms forward and 180 ms neutral took the player over the edge of the starting area. The log records an airborne player at frame 240, death at 307 and the original death dialog. The operator stopped the title under guard. The mixer reported one silent block by frame 240. The 627 existing frame rows belonged to dev469 M02. We excluded them from every timing and frame total.

Private log SHA-256 `0ab3bdc67697ac798edcc864226e08f273ce9de293a76b9d46ef2467464dce2b`.

**Profile disabled.** A 1,250 ms forward input and 180 ms neutral ended with the player descending. EVA Quit succeeded. All 141 primary entries remained paused. The mixer recorded 5,180 writes, two recoveries, zero failed writes and zero silent blocks. All 228 game frames matched the build and map. The subsequent menu recorded zero gameplay frames.

| Segment | Intervals | Above 33.333 ms | Median / p95 / p99 / worst, ms | Average FPS |
| --- | ---: | ---: | --- | ---: |
| Opening at rest | 119 | 12 | 29.549 / 34.041 / 35.680 / 38.003 | 33.34 |
| Moving, frames 166–219 | 54 | 11 | 30.066 / 35.314 / 37.516 / 39.614 | 32.70 |
| Entire session | 227 | 30 | 29.756 / 34.336 / 35.783 / 39.614 | 33.21 |

The measured path covered 11.189 metres including descent. Only the first 120 stationary frames are comparable to the short walk. The difference between 12 and 24 late intervals in those two matched openings shows how much individual runs can vary. Keep the original cross-build series intact.

Private log SHA-256 `beb1c38620a21bae9ef6a08b585056cf0612d941a7dd963bb2c18ec0165ddef6`.

**Dev515 total through 12:44 p.m. CST** · Five PSTV launches, four clean exits with 914 matching frames, one guarded stop and a separate preflight that ended before installation. No handheld launch. [Engineering report](https://github.com/TheGh0stShip/RenegadeVita/blob/fe771c0d/reports/ENGINEERING_STATUS.md)

## M10 Resume

These two checks followed the 12:44 p.m. report. Both used the same prepared airstrip save as the [earlier M10 menu check](DEV514_PETRA_AND_AIRSTRIP.md). The original objective menu selected 1003 and 1010 and matched both descriptions. One Circle press returned the primary audio page, then the engine reported active gameplay and advancing input. Neither test establishes normal entry into those zones or the quality of the audio.

| Configuration | What happened after Resume | Exit |
| --- | --- | --- |
| Diagnostic, log hold disabled | All 166 entries played. The checkpoint advanced from frame 480 to 600 with full health and active control. | Reopened EVA. All 170 entries paused on Quit. All 710 records matched. The mixer reported 5,833 writes, no failures, recoveries or silence. |
| Player defaults, 30-second log hold | All 165 entries played. The live observer received the delayed response after approximately 34 seconds. The prior checkpoint was frame 360 and 15 subsequent checkpoints reached frame 2,160. Health stayed at 100 and control remained active. | The observer stopped the title because frame 1,440 in the batch showed an idle animation. Later checkpoints showed the player upright. No clean Quit. The 627 stale dev469 M02 rows are excluded. |

The runtime writes the [audio summary before updating input and reporting Resume](../port/platform/vita/a31_vita_runtime.cpp). The [storage hold](../port/platform/renegade_quiet_storage.h) can delay that second line during play. The earlier observer timed out after about 16 seconds. This explains how confirmation can arrive late. It cannot recover the missing result on dev514.

Both sessions released all input, verified the original executable and 23 files, confirmed the temporary flag was absent and returned the console to idle. Dev515 now has seven PSTV launches, five clean exits with 1,624 recorded frames and two guarded stops. The earlier foreground preflight never launched.

| Private session | Log SHA-256 |
| --- | --- |
| Diagnostic | `a44d0fe037971942654414f97343434a8d6241167c9716aaad0c36c5e667d55e` |
| Player defaults | `caafe9229d10865a124ebdcab5423bc4f823f63323da13641ec90fdb28bfa3a6` |

# Dev505 on Vita and PlayStation TV

**December 29, 2026 · Internal diagnostic alpha**

[Dev505](DEV505_ENGINE.md) ran checkpoints from M03 through M11. We verified 3,914 complete frames across nine timing sessions and the original title files after every session. Separate PSTV captures confirmed the new M04, M07 and M11 guidance at the predicted positions. M11 averaged 28.19 FPS. M04 still had an 86.88 ms opening frame. The three marker sessions and a separate M10 recording add 1,629 frames. All 13 sessions together captured 5,543 game frames. Twelve exited normally. M07’s stationary run used a guarded stop. These short runs do not establish beta readiness. Public downloads are unchanged.

## What appeared on the radar

We saved newly issued objectives through the original game after assisted host routes. Each checkpoint started a separate, stationary PSTV session on dev505. These captures are excluded from the timing table. A save from an older build can still retain an absent marker.

| Mission | Expected center at 960 × 544 | Observation |
| --- | --- | --- |
| M04 | (81.50, 436.63) | The green star covered (82, 437) at frames 21 and 58. The old target pixel (71, 432) was clear in both. |
| M07 | (110.5, 461.8) | The blue star covered (111, 462) at frames 82 and 201. The other tracked objectives clustered near (60, 495). |
| M11 | (73.2, 409.9) | The green star covered (73, 410) at frames 23 and 62. The HUD showed Infiltrate at 40 m. |

The [M07 and M11 predictions](DEV505_ENGINE.md#expected-marker-positions-on-hardware) preceded the captures. In M07 the four-row EVA list opened on objective 709. Its primary Protect direction at 350 m is separate from the secondary star for 708. The M11 list opened on pending objective 11. An incomplete M11 menu picture was excluded. These observations confirm the displayed positions at the sampled headings. They do not establish end-to-end navigation or a mission win.

For M04 the assisted host route waited for objective 800 to become pending. The standard executable and a separate build with an observer each reloaded the same save for 240 frames. At frames 0, 35, 119 and 239, the HUD destination and manual marker 801 shared the rally center (−9.461, 0.803, −8.808). The player was 24.18 game units away. The old radar position would have projected to (71.23, 431.88). Both PSTV pictures showed Protect at 20 m, consistent with the [original HUD rounding down to tens](../staging/combat/hud.cpp#L2397). The radar position distinguishes the destinations more precisely than the rounded distance. EVA opened on the pending objective 800.

| Mission | Session log SHA-256 | Save SHA-256 |
| --- | --- | --- |
| M04 | `66c3f799846c8cce9e34aebdc215f4b579d863cbda2ba6b22c2f600349f736b7` | `46b3eeb51ea6597489e1798bab3ba703a966b877bd7caa80223791de39654d10` |
| M07 | `e5465ec0c4b4cd40c0bc80bdf90c8c9a9040a691b903509298e81ab34aec04be` | `a7baf0aa8deba46b3c18d8dc863bd3e80ed0c7d745cc17083012df6d3d39b264` |
| M11 | `8576923e51ddeec025f6ba667fc603bbc5ae31ab0b854126031cdedefa2bfdbb` | `daebc22b036729f42a102f53f0cb5d10feec1d8759c95ca74193a36633e78ce3` |

The [build record](BUILD_STATE.json) lists each retained gameplay image hash. Raw saves, logs and captures stay private.

## Matched opening frames

Each pair uses the first 120 consecutive frames on the same console with matching player and camera starting positions. The earlier measurements come from [dev504](DEV504_HARDWARE.md) or, for M05, M07 and M08, [dev502](DEV502_CAMPAIGN_TIMING.md). Comparisons against dev502 include intervening changes. M04 uses the second dev504 run to match the single tick behind the loading picture. Draw counts and ticks show where workloads differ.

Across the nine opening windows, 79 of 1,080 frames exceeded 33.33 ms. M11 accounted for 61 of those frames. Frame times are milliseconds. Percentiles use inclusive linear interpolation. Late counts frames over 33,333 µs. Render and simulation are means. Load is the number of milliseconds to the first gameplay frame. Ticks shows how many simulation steps ran behind the loading picture.

| Console and mission | Build | Frame mean / median / p95 / p99 / worst | Late | Render | Simulation | Draws | Load | Ticks |
| --- | --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Vita M03 | 504 | 26.54 / 23.32 / 41.25 / 49.70 / 50.83 | 16 | 16.764 | 9.767 | 21696 | 23855 | 3 |
| Vita M03 | 505 | 26.44 / 23.12 / 41.51 / 48.86 / 50.55 | 15 | 16.627 | 9.809 | 21804 | 23909 | 3 |
| PSTV M04 | 504 | 16.93 / 16.59 / 17.63 / 18.88 / 86.32 | 1 | 9.765 | 7.165 | 7200 | 24116 | 1 |
| PSTV M04 | 505 | 16.94 / 16.61 / 17.70 / 19.23 / 86.88 | 1 | 9.794 | 7.139 | 7200 | 24057 | 1 |
| PSTV M05 | 502 | 17.54 / 16.70 / 21.27 / 22.84 / 23.56 | 0 | 12.127 | 5.41 | 14468 | 22475 | 2 |
| PSTV M05 | 505 | 17.55 / 16.60 / 21.27 / 23.17 / 25.93 | 0 | 12.152 | 5.399 | 14460 | 22558 | 2 |
| PSTV M06 | 504 | 17.52 / 16.96 / 20.71 / 24.24 / 37.91 | 1 | 12.451 | 5.064 | 10093 | 20977 | 1 |
| PSTV M06 | 505 | 17.39 / 16.82 / 20.25 / 22.90 / 39.28 | 1 | 12.304 | 5.08 | 10135 | 21619 | 1 |
| PSTV M07 | 502 | 17.81 / 16.65 / 23.78 / 25.24 / 25.68 | 0 | 10.787 | 7.019 | 14321 | 22089 | 2 |
| PSTV M07 | 505 | 17.87 / 16.75 / 23.62 / 24.72 / 25.43 | 0 | 10.875 | 6.991 | 14280 | 22534 | 2 |
| PSTV M08 | 502 | 17.22 / 16.43 / 22.34 / 23.68 / 36.44 | 1 | 7.823 | 9.394 | 3000 | 28024 | 2 |
| PSTV M08 | 505 | 17.21 / 16.40 / 21.52 / 24.15 / 34.39 | 1 | 7.875 | 9.333 | 3000 | 28370 | 2 |
| PSTV M09 | 504 | 17.18 / 16.60 / 20.48 / 22.00 / 24.34 | 0 | 11.184 | 5.99 | 10916 | 24287 | 2 |
| PSTV M09 | 505 | 17.13 / 16.58 / 20.08 / 23.69 / 26.58 | 0 | 11.03 | 6.1 | 10910 | 24365 | 2 |
| PSTV M10 | 504 | 17.23 / 16.60 / 20.86 / 22.25 / 24.44 | 0 | 11.057 | 6.171 | 11138 | 25954 | 2 |
| PSTV M10 | 505 | 17.30 / 16.58 / 21.05 / 25.14 / 26.15 | 0 | 11.005 | 6.294 | 10983 | 26037 | 2 |
| PSTV M11 | 504 | 33.28 / 32.72 / 37.84 / 41.73 / 44.27 | 49 | 22.951 | 10.324 | 27128 | 20883 | 2 |
| PSTV M11 | 505 | 33.54 / 33.39 / 38.62 / 40.92 / 41.19 | 61 | 23.147 | 10.385 | 27364 | 20831 | 2 |

### What still costs time

- **M11 rendering.** The first 120 frames averaged 33.535 ms, with 61 over budget. Dev504 averaged 33.278 ms with 49 over budget and slightly fewer draws. The WW3D detail changes preserve output on the host replays. These console samples show no clear frame-time gain. Mesh submission averaged 13.06 ms. Its immediate pass took 6.55 ms, including direct array drawing at 1.70 ms and color preparation at 1.53 ms. There were 7,052 direct draws, 3,620 remapped draws and no fallback draws. The 712,420 material evaluations include whole lit streams, so the count cannot be interpreted as individual cache misses.
- **M03 on Vita.** Frame 12 took 50.553 ms, close to dev504’s 50.831 ms at the same point. Both logged about 32 ms of game simulation, including 16 ms of post-update work. The mean changed by less than 0.11 ms.
- **M04 and M06 weather.** On M04 weather rays took 71.141 ms of the first 86.875 ms, close to the previous 71.297 of 86.316 ms. M06 spent 16.455 ms on weather rays during its 39.283 ms first frame. A separate foreground read of 2,872 bytes took 3.543 ms later in the window.
- **M08 simulation.** The slowest opening frame took 34.388 ms. The sampled physics update accounted for 23.428 ms, including rigid bodies and vehicles. Those scopes overlap. Dev502’s peak was also frame 17, at 36.436 ms. Using the [profiler’s address origin](../port/platform/vita/renegade_vita_frame_profile.cpp) and the matching ARM ELF, we traced 2,410 suspension queries to [the original spring test](../staging/wwphys/wheel.cpp#L329). Over 120 frames, those queries used 95.603 ms of static traversal and 9.786 ms of dynamic traversal. Over the nine matched openings, this same function accounted for 8,815 calls and 329.714 ms in total. Those totals cannot tell us how many landed on M08 frame 17.
- **M09 and M10.** M09’s fifth frame took 26.584 ms. Its first 120 frames had no foreground read, seek or new texture request. The dev503 delay did not return. In M10 the first 600 stationary frames averaged 59.42 FPS, close to dev504’s 59.47 FPS, with no frame over 33.33 ms in either sample. The live control check missed its exact sample, so movement was skipped. EVA selected pending objective 1003.

## Full timing sessions

FPS uses the elapsed time between the first and last timestamps. Travel sums recorded player displacement in game units. Heap shows the highest sampled in-use memory and graphics free shows the lowest recorded vitaGL free memory, both in MiB. Short peaks may be missed. All 28 surface pictures uploaded on every load without fallback. Audio counts output writes, failed writes and silent buffers caused by lock contention.

| Console and mission | Frames | FPS | Travel | Heap | Graphics free | Decal upload (ms) | Audio |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Vita M03 | 361 | 37.4 | 6.603 | 108.19 | 145.32 | 158.516 | 3277/0/0 |
| PSTV M04 | 363 | 59.8 | 3.992 | 92.91 | 143.22 | 142.337 | 2618/0/0 |
| PSTV M05 | 290 | 57.91 | 4.053 | 100.94 | 148.54 | 143.465 | 2221/0/0 |
| PSTV M06 | 324 | 59.06 | 3.225 | 91.17 | 150.88 | 142.416 | 2343/0/1 |
| PSTV M07 | 840 | 57.61 | 0 | 96.16 | 147.06 | 148.381 | 2365/0/1 |
| PSTV M08 | 323 | 58.34 | 1.34 | 102.85 | 103.40 | 143.25 | 2787/0/0 |
| PSTV M09 | 399 | 59.22 | 3.936 | 92.26 | 120.24 | 142.766 | 2642/0/0 |
| PSTV M10 | 799 | 59.55 | 0 | 109.50 | 143.57 | 142.577 | 3127/0/0 |
| PSTV M11 | 215 | 28.19 | 4.138 | 98.40 | 148.27 | 141.968 | 2578/0/0 |

Eight timing sessions exited through the original menu. Before M07 movement, the foreground check could not confirm the active title. No motion or menu input was sent. After the game alone was confirmed and save activity settled, the agent stopped the title. Its 840 stationary frames are valid for timing. This session has no clean Quit result. The separate M07 marker session did reach EVA and quit normally.

There were two silent mixer buffers in the timing sessions. M07 logged one by the second output write at initialization. It retried for 106 µs and the next API exit came 1 µs later. M06 started with two successful writes and no missed lock. By frame 120 it had one miss with a 94 µs retry and another 530 µs to the next API exit. Both recorded zero queued frames. The counters identify contention, but cannot tell us whether either miss was audible or which caller held the lock.

## Private PSTV motion recording

In a separate M10 run the game rendered 1,296 frames at 59.68 FPS, using the time between the first and last game frames. Two short forward and reverse sequences covered 37.18 game units in total. The player retraced the same strip of ground. EVA selected objective 1003 and the game exited normally.

The recorder kept 670 gameplay pictures and dropped 626. A 480 × 272 excerpt from the first movement sequence contains 209 native pictures over 6.156 seconds, averaging 33.95 FPS. Its longest gap is 67.741 ms. Each picture retained its original relative timestamp. The second cut adds 212 pictures from the main menu and exit confirmation, for a total of 11.730 seconds. The transition is a cut.

The recording used the [effects-only setting](../port/developer/run_recorder_video.cpp#L332). The normal timing run opened a music stream on frame one. The capture had no such stream or active track. All 1,028 stereo blocks were retained. The gameplay excerpt used 295,493 stereo sample frames at 48 kHz. No menu audio was captured, so the menu section is silent. The exported files decoded with matching timestamps. This establishes the captured cadence and the presence of game audio. Listening quality remains open.

## Engineering experiments outside dev505

None of the following experiments is in the console executable. The counts describe a fixed host replay or input corpus. They cannot establish a console speedup.

- **Rain.** In a 33 ms host step, the first M04 weather pass cast 666 rays. The static traversal visited 62,085 nodes and made 26,720 object casts. Of 20,930 mesh calls reaching the world transform, 4,487 reached the model cast. The dynamic grid produced no object casts in this pass. Keep the dynamic query because object membership and collision groups can change.
- **Identity transforms.** A host prototype reused the original line for validated identity meshes when all endpoint and direction components were normal floats. Aligned and oriented models and all-type queries kept the original path. All 666 hits or misses, result bytes and object pointers matched across five warm and 101 timed pairs at each step. The table gives microseconds per complete batch, median / p95 / p99 / maximum. One repeat at 50 ms increased p99 from 2,370.5 to 2,468.6 µs. Defer adoption until more scenes, line mutations, zero components and transform invalidation are covered.

| Step (ms) | Original | Identity path |
| ---: | --- | --- |
| 16 | 1,907.1 / 1,997.4 / 2,024.8 / 2,045.0 | 1,810.9 / 1,913.9 / 1,934.6 / 1,948.0 |
| 33 | 1,843.7 / 1,929.5 / 1,956.1 / 1,964.9 | 1,747.8 / 1,842.6 / 1,886.7 / 1,899.6 |
| 50 | 1,849.1 / 1,933.2 / 1,996.8 / 2,026.0 | 1,771.7 / 1,858.0 / 1,908.8 / 1,937.4 |

- **Vehicle suspension.** At 33 ms on the M08 host checkpoint, the existing endpoint check skipped 2,441 queries. All 2,433 remaining casts used distinct endpoint pairs for their vehicle. A second exact-result cache would have found no duplicates. The identity shortcut above preserved all results and both object pointers on 8,208 casts across three step sizes. Each cast was checked against one warm pair and eight alternating timed pairs. The table summarizes the per-cast medians in nanoseconds. None of these experiments changes a physics step or saves a previous contact for a new ray.

| Step (ms) | Casts | Original median / p95 / p99 / maximum | Identity path |
| ---: | ---: | --- | --- |
| 16 | 3,687 | 970 / 1,773.5 / 2,142.8 / 2,540 | 955 / 1,690 / 2,069.1 / 2,520 |
| 33 | 2,433 | 975 / 1,667 / 2,078.4 / 2,660 | 950 / 1,595 / 2,000 / 2,525 |
| 50 | 2,088 | 965 / 1,573.2 / 2,090.2 / 2,970 | 935 / 1,533.2 / 1,963.9 / 2,710 |

- **Vertex lighting.** With round-to-nearest, the square roots of the two binary32 values 1 and 1 + 2⁻²³ both round to 1. A four-lane [normal transform](../port/platform/vita/renegade_vita_kernels.cpp) prototype skipped square roots and divisions only when every squared length was one of those two values. The original multiplies and fallback masks stayed in place. Of 667,089 stored normals across M03–M11, 85,176 of 164,261 complete groups qualified before world transforms. M11 contributed 8,804 of 14,632. The actual submitted groups depend on transforms, materials and draw order. The host vector model matched all 4,800,136 lighting values. Its existing inputs missed a deliberately widened test. A further 69,904 groups near the rounding boundary matched and caught that error. The ARM object grew by 132 bytes of text. Measure actual eligibility and total lighting time before adopting it.
- **Audio startup.** With forced scheduling, the worker in the [Miles provider](../port/audio/vita/renegade_miles_provider.cpp) missed its first nonblocking lock in all 12 early starts and all 12 starts nested under the outer audio lock. The first fix held a latch across setup. A callback during source preparation exposed premature release and ThreadSanitizer flagged a lock-order inversion. A condition variable signalled after the outermost unlock, with suspended preparation tracked across callbacks, passed both ThreadSanitizer and AddressSanitizer with UndefinedBehaviorSanitizer. It recorded zero misses in the same cases and handled 16 creation failures followed by retry, close, reopen and shutdown under nested locks. Eight forced lock holds after playback began still triggered eight observable stalls in each sanitizer run. The ARM object grew by 524 bytes of text, 8 bytes of initialized data and 5 bytes of zero-initialized data. The prototype has no effect on contention once playback starts. Validate both the start and steady playback separately before integration.

## Evidence and limits

[GitHub Actions](https://github.com/TheGh0stShip/RenegadeVita/actions/runs/52501117652) passed the ARM, ThreadSanitizer and AddressSanitizer with UndefinedBehaviorSanitizer jobs for [the tested source](https://github.com/TheGh0stShip/RenegadeVita/commit/d086e3e8638e6d4fd809e3dcf15f44508724eda0). The public documentation and hygiene check also passed.

The installed SELF matched `cb5c31bf8b56fe52d49efec48a1836c0476774a3f8a559c60bc3980970b1d21e` before each launch. Each frame archive matched the candidate, mission, contiguous frame numbers and increasing timestamps. Recomputing all 29 complete 120-frame windows reproduced the console’s integer mean and maximum frame times. The eight clean sessions had matching final frame counts. M07 had a matched checkpoint at frame 840. We checked the original 29 files on Vita and 23 on PSTV after use. No timing session reported a missing texture, incomplete draw, backend error, failed stream open, silent stream start or failed output write.

| Console and mission | Timing log SHA-256 |
| --- | --- |
| Vita M03 | `de208208545bffa5259b8be2050f22919674dcadfd893748b13bf4070a402d3d` |
| PSTV M04 | `6e0da50319c57ed8c501b6abe593dfdd8120be496ef3424f93380250466f46cd` |
| PSTV M05 | `bdd1d51284ee4d87fd4cf96ae09aff9122cd393db4edd4ab747133e670b0eed6` |
| PSTV M06 | `c0540bb5886d85a6d78a7f4aa7a55f2994480370e95269be51fad0ea748fb359` |
| PSTV M07 | `2e8259d82fe4228e058310ddd6623757d1d0446ff29957872d95c3604465fc03` |
| PSTV M08 | `326e48db31b36bf5dd2d55486a772e818de790c032cbc9d856165550943a8da5` |
| PSTV M09 | `c0012a692728420e222f2cb542c4c65fa185a48826dcd17d2aaeb77896c3b4d4` |
| PSTV M10 | `7f49083d2f958d6941e6e0b136737ec5b4119ed68c826f06f35da5de4973161b` |
| PSTV M11 | `c86285fffe63cecdce85e62172b78532896bcbad462bd85292cb6707aa1e0c61` |

The next release checks are sustained play through the M06 and M11 escorts, normal mission transitions, audio listening, frame pacing under load, suspend and long sessions. Older saves need separate review. Neither a brief hardware run nor a host replay establishes full campaign parity.

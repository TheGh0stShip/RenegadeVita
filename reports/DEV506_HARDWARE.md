# Dev506 on Vita and PlayStation TV

**December 29, 2026 · Internal diagnostic alpha**

Seven timing sessions across six missions produced 2,082 complete frames. Both stationary M04 runs cost more on PSTV than the previous build. Withdraw the new box test. The M11 opening still runs below 30 FPS on average and the player build has a shorter audio retry window than this diagnostic build.

PSTV verified the M11 score, rank 4, finale unlock and return to the main menu from a late checkpoint.

This is a check of [dev506](DEV506_ENGINE.md) against [dev505](DEV505_HARDWARE.md). No public build or retail data changed.

## Console timings

The two builds started from the same mission checkpoints with matching initial camera and player coordinates. Each row covers 120 presented frames. Hidden simulation ticks behind the loading picture are separate. Timing values use milliseconds and inclusive linear interpolation. Late frames exceeded 33,333 µs. Render and simulation are means. Load runs from the beginning of loading to the first frame.

| Session | Dev | Mean / median / p95 / p99 / worst | Late | Render | Sim | Draws | Load | Hidden ticks |
| --- | ---: | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Vita M03 #2 | 505 | 26.44 / 23.12 / 41.51 / 48.86 / 50.55 | 15 | 16.627 | 9.809 | 21804 | 23909 | 3 |
| Vita M03 #2 | 506 | 26.27 / 22.99 / 41.29 / 44.29 / 49.94 | 17 | 16.566 | 9.701 | 21730 | 23702 | 3 |
| PSTV M04 | 505 | 16.94 / 16.61 / 17.70 / 19.23 / 86.88 | 1 | 9.794 | 7.139 | 7200 | 24057 | 1 |
| PSTV M04 | 506 | 17.03 / 16.58 / 18.22 / 19.60 / 91.97 | 1 | 9.7 | 7.329 | 7200 | 24048 | 1 |
| PSTV M04 #2 | 506 | 17.02 / 16.59 / 17.62 / 19.07 / 91.44 | 1 | 9.674 | 7.345 | 7200 | 24035 | 1 |
| PSTV M06 | 505 | 17.39 / 16.82 / 20.25 / 22.90 / 39.28 | 1 | 12.304 | 5.08 | 10135 | 21619 | 1 |
| PSTV M06 | 506 | 17.50 / 16.83 / 20.52 / 23.53 / 39.64 | 1 | 12.412 | 5.087 | 10119 | 20539 | 1 |
| PSTV M07 | 505 | 17.87 / 16.75 / 23.62 / 24.72 / 25.43 | 0 | 10.875 | 6.991 | 14280 | 22534 | 2 |
| PSTV M07 | 506 | 17.80 / 16.71 / 23.84 / 24.46 / 25.49 | 0 | 10.853 | 6.947 | 14280 | 23093 | 2 |
| PSTV M08 | 505 | 17.21 / 16.40 / 21.52 / 24.15 / 34.39 | 1 | 7.875 | 9.333 | 3000 | 28370 | 2 |
| PSTV M08 | 506 | 17.17 / 16.38 / 21.92 / 24.26 / 34.47 | 1 | 7.785 | 9.379 | 3000 | 28215 | 2 |
| PSTV M11 | 505 | 33.54 / 33.39 / 38.62 / 40.92 / 41.19 | 61 | 23.147 | 10.385 | 27364 | 20831 | 2 |
| PSTV M11 | 506 | 32.99 / 32.40 / 36.80 / 40.64 / 41.54 | 39 | 22.723 | 10.261 | 27083 | 21553 | 2 |

The seven dev506 openings had 60 late frames out of 840, including 39 in M11. The M04 repeat counts separately.

| Session | Frames | FPS | Travel | Heap MiB | Free graphics MiB | Decals ms | Output written / failed / starved |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Vita M03 #2 | 379 | 37.9 | 6.616 | 108.33 | 145.32 | 156.498 | 3348/0/0 |
| PSTV M04 | 315 | 59.71 | 0 | 92.65 | 143.22 | 141.936 | 2598/0/0 |
| PSTV M04 #2 | 229 | 59.62 | 0 | 92.70 | 143.22 | 145.259 | 2247/0/0 |
| PSTV M06 | 335 | 58.93 | 3.161 | 91.18 | 150.88 | 141.686 | 2221/0/0 |
| PSTV M07 | 321 | 57.7 | 1.143 | 96.16 | 147.06 | 143.039 | 2340/0/1 |
| PSTV M08 | 290 | 58.28 | 1.342 | 102.83 | 103.40 | 155.963 | 2786/0/0 |
| PSTV M11 | 213 | 28.98 | 4.174 | 98.57 | 148.27 | 141.288 | 2441/0/0 |

These figures cover each full timing session through Quit. FPS uses frame intervals divided by elapsed time between the first and last timestamps. Travel sums player displacement in engine units. Memory columns report the largest sampled heap use and the least recorded free vitaGL memory. All seven runs loaded 28 surface decals, closed every recorded frame and reported zero missing textures, backend errors or failed audio writes. The timing runs did not include a visual comparison or listening test.

The first handheld M03 attempt stopped before the last menu confirmation when the input service timed out. The last accepted input was released. The log reached frame 360 with 2,192 successful audio writes and no starvation. Its frame file contained only a header, so the table uses the clean retry. The first attempt contributes no frames or FPS to the comparison.

## Decisions

- **Restore the dev505 weather traversal.** On the same PSTV, each M04 run had one hidden tick and identical recorded camera and player coordinates, draw counts and vertex counts at every opening frame. All three reached 7,200 draws and 423,480 vertices. Frame one took 86.875 ms on dev505 and 91.971 and 91.441 ms on dev506. The weather rays accounted for 71.141, 77.290 and 76.648 ms respectively. A host replay of 666 segments found 34,568 extra comparisons in the prepared sweep. ARM code also moved one child test out of line. M06 weather rose from 16.455 to 16.938 ms, though the M06 draw workload differed. The host median gain did not carry over. Retain the expanded collision checks.
- **Bound the lighting claim.** Of 82,392 four-normal groups in M11, 8,016 could skip scaling. In M03 the figure was 3,317 of 36,546, and in M08 it was 240 of 240. M11 had fewer late frames and 281 fewer draws in the first 120 frames. Those differences prevent assigning the timing change to the lighting kernel alone. The worst frame rose from 41.19 to 41.54 ms.
- **Keep audio timing under review.** All 15 frame-zero snapshots across the eight timing attempts, including returns to the menu, recorded one recovery beyond the ordinary retry limit. The measured peaks ranged from 59 to 110 µs. Deadline checks run between attempts. None recorded a silent buffer at that point. The diagnostic build allows 128 attempts or 96 µs, while the player build allows 32 attempts or 16 µs. The output thread can still contend with 3D initialization after the 2D driver opens.
- **Separate M07 playback from setup.** M07 recorded one silent fallback after initialization and by frame 120, then none through frame 321. The hardware queue was empty. The retry took 106 µs and the next recorded API exit came 208 µs later. This identifies neither the lock owner nor whether an audible sound was interrupted. The session reached EVA selection 709 and Quit, resolving the interrupted dev505 exit check on this route.
- **Check M03 attachment bounds.** The first attempt and retry both peaked on visible frame 12. Host replay using the rounded retry cadence found 86 redundant identity-pose evaluations among 173 hierarchy bounds calls at that point. Reuse was rare later. Preserve per-attachment bounds, animated poses, visibility and user-controlled bones.

## M11 score, ending and return to the menu

A separate PSTV launch loaded a late save of assisted origin and produced 206 gameplay frames. These frames are separate from the timing table. The original campaign controller accepted victory and wrote rank 4. The score dialog reported focus 2 and ready. A single 125 ms Cross press advanced the score. The ending played without further input until the original menu returned. Quit completed cleanly.

The source header specifies 5,433 frames at 15 FPS with one audio track. The decoder reached the last frame and the renderer drew frame 5,433. It uploaded 5,418 frames and dropped 15 during the 362.244-second movie. The audio queue drained to zero, with no audio waits and one partial final buffer. Playback counters cannot establish audible quality or visual fidelity. The movie frame rate is independent of gameplay performance.

The [finale checker](../tools/check_m11_finale.py) matched the M11 rank and movie unlock to the saved profile. Comparing the two files to the verified preflight hashes also confirmed that all unrelated entries survived. The game added a new M11 rank. The game added the finale to the unlocked movies. The original profile was restored after verification. This checkpoint result leaves the ordinary escort route open.

## Host progression checks

Six assisted runs used the [same host executable](DEV506_ENGINE.md) at fixed steps without restarts. These are separate from the console timings. The original engine restored inventory on 18 handoffs. Assistance recorded 76,940 health and armor points restored, one teleport in M05 and zero skipped goals. All six attempts ultimately ended in a mission loss.

| Start | Step | Successful handoffs | Last observed event |
| --- | ---: | ---: | --- |
| M03 | 16 ms | 4 | M07 objective 702 failed while 701 was pending. |
| M03 | 33 ms | 3 | M06 lost Sydney at route point 12. |
| M03 | 50 ms | 3 | M06 lost Sydney at route point 19. |
| M07 | 16 ms | 2 | M09 lost the escort before the fourth lift at route point 44. |
| M07 | 33 ms | 4 | M11 lost the escort at route point 51. |
| M07 | 50 ms | 2 | M09 lost the escort at the same point as the 16 ms run. |

The M11 loss exposed a HUD problem. In a replay instrumented at the original mission callbacks, the escort died at engine time 621,258 ms. Protect and Sabotage were both still pending at failure dispatch at 626,241 ms. Protect stayed on screen for the full 4,983 ms. A correction must leave the original delay, loss, unrelated objectives and any prior victory intact. M06 and M09 fail the escort objective immediately in their original scripts, so the M11 display problem does not apply to those losses. The other losses remain route evidence. They do not establish that the game is defective or that ordinary campaign play is complete.

### M11 spawner activity

Three additional assisted starts used a private relink of the dev506 host build. The probe counted every [automatic check, explicit enable request and spawn call](../staging/combat/spawn.cpp), including direct calls while a spawner was disabled. Each of 100581, 100582 and 100586 stayed disabled at all 1,286 checks. None received an enable request or attempted a spawn. Positive controls 100323 and 105889 attempted six and nine spawns respectively. This narrows the [three unresolved bindings](campaign/SCRIPT_BINDING_CLOSURE.md) on these routes. It does not establish their retail behavior or cover other routes.

| Step | Checks per ID | Control attempts 100323 / 105889 | Health and armor points restored / teleports / skipped goals | Original result |
| ---: | ---: | --- | --- | --- |
| 16 ms | 699 | 2 / 3 | 9,002 / 1 / 1 | Won at 1,396.71 s |
| 33 ms | 314 | 2 / 4 | 8,405 / 0 / 0 | Won at 631.03 s |
| 50 ms | 273 | 2 / 2 | 7,853 / 0 / 0 | Lost Sydney at route point 56 |

The mission-only runs began from M11. They do not replace the longer M07–M11 loss or establish an unassisted finish.

## Evidence identity and scope

The verified executable came from [source revision f26166d7](https://github.com/TheGh0stShip/RenegadeVita/commit/f26166d70de136a151dabb23b74ef4fac900a5c4). Its SELF SHA-256 is `fb979d40b41d7cae5db66a5f73d5cd2ec070a6f3e1b948bd7eab4d3e0440cf78`. Each session used a backed-up title, verified the installed executable, then restored the original executable and tracked state. File checks covered 29 entries per handheld run and 23 per PSTV run. Devices returned to idle. The logs, checkpoints, profiles and captures stay private.

| Session | Verified session log SHA-256 |
| --- | --- |
| Vita M03 interrupted | `73a1e0e5342de1cf30d774c917173a709d394caa7a5ee6bf11f912bd51185162` |
| Vita M03 #2 | `a85582d8eeebfe41bc4f03214facea98a585c7795fc0c3309f362732ca56e330` |
| PSTV M04 | `561f2f4e5e37be3d6306a2f8817a49ece24f3e46ec50272a2268024d3d60b102` |
| PSTV M04 #2 | `f83cba07e9ad5e9b59f5b69e345bd64f48a2a31a8d70bf02a421da78a94270f1` |
| PSTV M06 | `4afcbe9e427d884d5ea4ebcc4ef41293f88baf5c1dd5910f14c6e39f671daac7` |
| PSTV M07 | `a0aec4c33da6d3fa1916547bdeb3ca0de73a2b7be005572cedb96d572ade189a` |
| PSTV M08 | `d600ed606881f8e23f58ce692c1cb3a628babbbf93001ae386f65b174b6ba6b2` |
| PSTV M11 | `62ad04cdbc84e6b7a95059d313b0392fe4012ffe1c3e99c96a62fd779ace8ed0` |
| PSTV M11 finale | `70ad2aed397039982d6e9a11dc8ac21899efe6ad62524489f17f33d1935c0b88` |

The six engineering checks cover source staging, host linking, current tests, host campaign replays, native packaging with emulator readback, and physical evidence. They do not confer physical acceptance. Normal play through the escort routes, full campaign coverage, player audio, sustained performance, visual fidelity, suspend and resume, and long sessions remain open.

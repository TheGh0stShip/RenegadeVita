# Dev507 console checks and campaign transitions

**December 29, 2026 · Internal diagnostic alpha**

Two stationary PSTV runs confirmed that [restoring the previous weather traversal](DEV507_ENGINE.md) reduced the M04 opening stall. All 12 mixer startup snapshots recorded zero retries and zero silent buffers. A separate assisted host run completed M03–M11 in one process. These checks establish neither normal campaign completion nor a public beta.

## PSTV timings

Six sessions produced 1,863 complete frames. All returned through Quit and passed restoration checks. Each timing session covered the first 120 presented frames before movement. There were 90 frames over 33,333 µs among those 720 frames. The table compares the same initial camera and player coordinates on the same PSTV where available. Dev506 M03 was on handheld, so M03 has no paired baseline here. Percentiles use inclusive linear interpolation. Frame, load, mean simulation and mean render times are in milliseconds.

| Session | Dev | Mean / median / p95 / p99 / worst | Late | Render | Sim | Draws | Load | Hidden ticks |
| --- | ---: | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| PSTV M03 | 507 | 28.07 / 25.95 / 43.85 / 46.23 / 51.54 | 17 | 19.236 | 8.831 | 19830 | 24749 | 3 |
| PSTV M04 | 506 | 17.03 / 16.58 / 18.22 / 19.60 / 91.97 | 1 | 9.7 | 7.329 | 7200 | 24048 | 1 |
| PSTV M04 | 507 | 16.92 / 16.60 / 17.54 / 19.15 / 88.23 | 1 | 9.781 | 7.136 | 7200 | 24369 | 1 |
| PSTV M04 #2 | 507 | 16.98 / 16.59 / 17.84 / 19.34 / 87.01 | 1 | 9.74 | 7.236 | 7200 | 23932 | 1 |
| PSTV M06 | 506 | 17.50 / 16.83 / 20.52 / 23.53 / 39.64 | 1 | 12.412 | 5.087 | 10119 | 20539 | 1 |
| PSTV M06 | 507 | 17.52 / 16.98 / 20.29 / 23.21 / 38.85 | 1 | 12.468 | 5.05 | 10083 | 20351 | 1 |
| PSTV M07 | 506 | 17.80 / 16.71 / 23.84 / 24.46 / 25.49 | 0 | 10.853 | 6.947 | 14280 | 23093 | 2 |
| PSTV M07 | 507 | 17.79 / 16.57 / 24.15 / 25.14 / 25.30 | 0 | 10.801 | 6.989 | 14280 | 22286 | 2 |
| PSTV M11 | 506 | 32.99 / 32.40 / 36.80 / 40.64 / 41.54 | 39 | 22.723 | 10.261 | 27083 | 21553 | 2 |
| PSTV M11 | 507 | 34.38 / 33.78 / 39.42 / 40.40 / 40.53 | 70 | 23.347 | 11.028 | 27541 | 21408 | 2 |

| Session | Frames | FPS | Travel | Heap MiB | Free graphics MiB | Decals ms | Output written / failed / starved |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| PSTV M03 | 370 | 35.77 | 25.162 | 110.68 | 145.72 | 161.388 | 2670/0/0 |
| PSTV M04 | 324 | 59.8 | 0 | 92.71 | 143.22 | 146.447 | 2679/0/0 |
| PSTV M04 #2 | 248 | 59.65 | 0 | 92.73 | 143.22 | 142.406 | 2525/0/0 |
| PSTV M06 | 360 | 58.97 | 3.225 | 91.21 | 150.87 | 142.272 | 2456/0/0 |
| PSTV M07 | 368 | 57.71 | 1.152 | 96.17 | 147.06 | 141.664 | 2573/0/0 |
| PSTV M11 | 193 | 27.73 | 4.259 | 99.06 | 148.27 | 143.541 | 2270/0/0 |

FPS uses all intervals between the first and last frame timestamps. Travel sums displacement in engine units. Memory shows sampled peak heap use and minimum recorded free vitaGL memory. Each run uploaded all 28 surface decals and closed every recorded frame. There were no recorded missing textures, backend errors or failed audio writes. No recorder ran during these measurements. M11 accounted for 70 of the 90 late frames, M03 for 17, M04 for two and M06 for one.

### M04 and M06 weather

| PSTV run | First frame ms | Weather rays ms |
| --- | ---: | ---: |
| dev505 M04 | 86.875 | 71.141 |
| dev506 M04 | 91.971 | 77.290 |
| dev506 M04 repeat | 91.441 | 76.648 |
| dev507 M04 | 88.225 | 73.075 |
| dev507 M04 repeat | 87.005 | 72.374 |

Both dev507 samples beat both dev506 samples but remained above the dev505 result. Every M04 run had one hidden tick and the same camera coordinates and submission counts in every one of the first 120 presented frames. Each reached 7,200 draws and 423,480 vertices. Mean weather time for the two runs per build fell from 76.969 to 72.725 ms. Keep the restored traversal. The first frame still misses a 33.33 ms budget by a wide margin.

PSTV M06 took 38.846 ms on its first frame, with 16.445 ms in weather queries. Dev506 spent 16.938 ms on those queries. The first frame drew 93 batches against 88 previously, so the effect of traversal alone is unclear.

### Audio, movement and frame pacing

The comparison uses startup snapshots from matching M04, M06, M07 and M11 timing sessions, including both M04 runs and returns to the menu. All ten dev506 samples used a recovery outside the player retry limit. All 12 mixer startup snapshots recorded zero retries and zero silent buffers. Two of those snapshots came from the additional PSTV M03 session. The earlier [bounded mixer trial](PERFORMANCE_HYPOTHESIS_LEDGER.md) remains active on this diagnostic build. The final counters across all six sessions recorded 15,173 output writes, no failures and no starvation. M07 accounted for 2,573 of those writes. One earlier fallback does not establish repeatability or audibility. A listening test and the release configuration remain open.

M03 covered 25.162 game units during a 4.265-second walk. The slowest frame was still frame 12 at 51.537 ms, with 17 of 120 frames over budget. The host comparison below checks the safety of pose reuse. These sessions cannot isolate its cost on the handheld.

The PSTV M11 opening averaged 34.379 ms across the first 120 frames, with 70 late frames. Over 193 recorded frames the session averaged 27.73 FPS. The first 120 frames had 27,541 draw calls, up from 27,083 in dev506, and 24,862 mesh submissions, up from 24,533. The mean exceeded the 30 FPS budget. Different workloads limit the comparison.

## Assisted host progression

One fixed 33 ms repeat of the current [host executable](DEV507_ENGINE.md) completed M03 through M11, including all nine original success callbacks and the M11 terminal state reset. Inventory restored after all eight handoffs. The run used **zero teleports, zero skipped route goals and no restarts**. The existing [assistance mode](../port/developer/campaign_pilot.cpp) protected the player and current vehicle and restored 35,416 health and armor points. The total sums rounded mission counters. This establishes that those engine transitions can run in one process. It leaves unassisted progression and a complete console playthrough open.

| Mission | 33 ms victory at elapsed simulation seconds | Health and armor points restored |
| --- | ---: | ---: |
| M03 | 440.01 | 1,518 |
| M04 | 916.75 | 1,538 |
| M05 | 1,529.33 | 2,790 |
| M06 | 1,864.66 | 752 |
| M07 | 2,478.74 | 8,279 |
| M08 | 2,923.22 | 2,423 |
| M09 | 3,346.22 | 1,792 |
| M10 | 4,009.81 | 5,873 |
| M11 | 4,606.93 | 10,451 |

The corresponding 50 ms repeat also crossed all eight handoffs. The M11 escort died at route point 40. That run used 32,008 restored points and no teleports or skipped goals. Both long repeats began in M03. The first attempts and the shorter runs are important context.

| Host start | Simulation steps | Initial outcomes |
| --- | --- | --- |
| M03 | 16 / 33 / 50 ms | All advanced through M06, then lost M07 at route points 17, 18 and 18. The three runs used two teleports and one skipped goal in total. |
| M07 | 16 / 33 / 50 ms | The outer two steps lost the M09 escort at point 44. The middle step reached M11 and lost Sydney at point 51. |
| M11 | 16 / 33 / 50 ms | Won, won, lost at point 56. The 16 ms win used one teleport and one skip. The 33 ms win used neither. |

For a fresh comparison, supply local retail files and the current host executable to the existing runner. Use a new output directory for each repetition.

```sh
python3 -B tools/run_campaign_pilot.py M03 --missions 9 --assist --step 33 \
  --restarts 0 --timeout 1000 \
  --binary build/host-a30-definitions/a31_m00_interactive_runtime \
  --output "build/beta-ci/m03-through-m11-$(date +%s)"
```

### What changed in the loss display

In the 33 ms run from M07 and the 50 ms run from M11, comparing every logged route event to dev506 found exactly two insertions in each loss. Objective 14 failed and the original HUD emitted the failure message. The M07 start recorded these at 2,729.66 seconds and the mission ended at 2,734.61. The M11 start recorded them at 553.99 and ended at 558.89. The two successful M11-only runs matched their earlier 1,282 and 945 event lines exactly. These checks cover game state and message delivery. They do not establish what a player saw on a console.

### Repeatability and bounds

The 33 ms full repeats first differed in a logged discovery message in M05 at 919.03 and 919.82 seconds. At 50 ms the corresponding times were 1,010.78 and 1,011.78. The earlier dialogue, player position at the differing message and issue time of objective 503 matched within each step. An earlier event lacked a timestamp, so the first differing log line cannot pinpoint the cause. Treat the later outcomes as variable. No change in mission success rate can be attributed to the patch.

A separate private relink recomputed the pose on every reuse in two three-mission runs at 33 and 50 ms. Across 5,561 and 5,891 hits respectively, all 81,609 and 88,402 pivot transforms matched byte for byte. Visibility matched as well. Private comparisons with the old weather, pose or audio code also varied at this event. None of those private binaries ran on a console.

### Directional audio experiment

**Deferred.** The current native 3D provider divides the lateral component by the sound's maximum distance. [WWAudio's pseudo-3D path](../staging/wwaudio/SoundPseudo3D.cpp) uses the horizontal angle. The two models can produce very different stereo separation at the same bearing. A synthetic mono source one unit to the right with a 40-unit radius produced left/right values of 984/1,000 on the current provider and 0/1,000 in a private angle-based trial.

The trial kept distance attenuation, center 64 and explicit pan ownership. It centered sources within 0.0001 game units of the vertical axis. Across 199,692 synthetic positions, the current provider differed from the pseudo-3D reference by more than one pan step in 168,624 cases. The trial stayed within one step for all cases and kept all 54,720 simulated above and below positions centered. Manual mixing, deferred position tests and a separate ARM object build passed. The angular model uses different arithmetic on each position update. Its CPU cost and the original true-3D mix remain unverified. No pan change is in dev507.

## Evidence identity

The [GitHub source revision](https://github.com/TheGh0stShip/RenegadeVita/commit/a42b37eeacbe7d374b07ca3aabf4581c3b228b9b) produced SELF SHA-256 `9aed64f5e182ccfcaee1da29bc52ce1326ab3f82157043a4f18688cd255ece61`. Each test verified that executable, released inputs and restored the original executable and all 23 tracked title files. Launch flags were absent and the system returned to idle. The handheld remained idle during this build’s checks.

| Session | Session log SHA-256 |
| --- | --- |
| PSTV M03 | `4abf990cb7e90818b4cc2a7099aebf318b866de861b383b2a83c6af19670dc97` |
| PSTV M04 | `9a0eec4c090962fe140c08d1ad8ac102d2bae8f852da5bf2c42032aee380fec3` |
| PSTV M04 #2 | `aaeaf789df74769a1256fd3b8738e884d19fbde0c577a77532f832014405360c` |
| PSTV M06 | `d8f75a76824cad6a72e7b79d16833c64e98cbc63b8e8f402133fee9c99d564ea` |
| PSTV M07 | `04a6cae6591a53468d958602548781850e53a9faa3e71cef6474cd419cf3740c` |
| PSTV M11 | `be3341d0fe4ce2f3ea0ae7dbded01f7dc89951bdd1e1fa9a57efedec9989359e` |
| Host M03–M11 repeat, 33 ms | `67f7db8e514480f3140c50c1701dadd54d387f9feadebfe2c42867b83bc3d212` |
| Host M03–M11 repeat, 50 ms | `065a56038a23483ba195caf5ea146753ae16a4badde93c07e4580851569f833e` |

These logs, user profiles, saves and diagnostic packages remain private. Six engineering checks cover staging, host linking, current tests, campaign replay, the native package with Vita3K readback, and physical evidence. Full player-build coverage, normal play, console listening and visual comparison, long sessions and lifecycle checks are still open. Public downloads are unchanged.

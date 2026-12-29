# Dev502 campaign timing on PlayStation TV

**December 29, 2026 · Internal diagnostic alpha · [Build](DEV502_SCENE_LOADING.md) · [Video, handheld and repeat trials](DEV502_HARDWARE.md)**

9 short checkpoint runs from M03 through M11 produced 3,199 complete renders. 189 exceeded 33.33 ms. M11 had the most sustained trouble. M04 and M06 showed a different issue on their first displayed frame. No trial recorded an incomplete render, missing texture, backend error, failed stream open or failed audio output write.

The table uses one default session per map. M03 used the real M02 transition and the menu recorder. M04–M11 used separate early host checkpoints in an unused slot, with recording off. Each used short, timed controller inputs with the original engine in control. Travel is the sum of the lengths of successive position changes in game units. An EVA number identifies the selected objective. M03's Objectives tab was empty. These samples include stationary time and say nothing about full mission completion.

## Full sessions

Elapsed FPS divides intervals by the time from the first to the last recorded frame. Heap values are the largest sampled gameplay allocations in use, in bytes. The last column gives the provider's final blocks written / failed / silent. Silent blocks are included in written blocks.

| Map | Load to first frame (s) | Frames | Elapsed FPS | Over 33.33 ms | Travel | EVA ID | Heap | Audio blocks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| M03 | 22.012 | 236 | 36.35 | 17 | 25.27 | None | 130,092,448 | 5564/0/0 |
| M04 | 23.818 | 279 | 59.74 | 1 | 4.12 | 100 | 97,521,544 | 2292/0/1 |
| M05 | 22.475 | 322 | 57.77 | 0 | 3.99 | 503 | 105,869,120 | 2572/0/0 |
| M06 | 20.258 | 338 | 59.02 | 1 | 3.22 | 601 | 95,626,688 | 2487/0/0 |
| M07 | 22.089 | 307 | 57.74 | 0 | 1.11 | 709 | 100,787,672 | 2506/0/0 |
| M08 | 28.024 | 339 | 58.46 | 1 | 1.34 | 801 | 107,852,368 | 2645/0/0 |
| M09 | 23.783 | 308 | 57.87 | 1 | 3.91 | 900 | 96,812,064 | 2596/0/0 |
| M10 | 26.125 | 844 | 59.59 | 0 | 4.01 | 1003 | 115,109,848 | 3092/0/0 |
| M11 | 20.589 | 226 | 27.09 | 168 | 4.16 | 8 | 103,104,776 | 2557/0/1 |

## First 120 frames

The player remained stationary in all these windows except M03. These are separate scenes, with different cameras, actors and effects. Frame times are median / p95 / p99 / worst, using inclusive percentiles. Simulation, render and mesh submission times are per-frame means. Mesh submission is included within rendering. Draw and vertex counts are totals.

| Map | Frame (ms) | Over 33.33 ms | Simulation (ms) | Render (ms) | Submit (ms) | Draws | Vertices |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| M03 | 24.71 / 42.69 / 48.19 / 53.54 | 14 | 9.48 | 17.81 | 8.45 | 19,685 | 1,149,310 |
| M04 | 16.60 / 17.89 / 19.56 / 94.27 | 1 | 7.34 | 9.70 | 2.61 | 7,200 | 423,480 |
| M05 | 16.70 / 21.27 / 22.84 / 23.56 | 0 | 5.41 | 12.13 | 5.49 | 14,468 | 1,279,320 |
| M06 | 16.88 / 20.29 / 23.34 / 40.51 | 1 | 5.14 | 12.32 | 6.71 | 10,103 | 682,209 |
| M07 | 16.65 / 23.78 / 25.24 / 25.68 | 0 | 7.02 | 10.79 | 6.24 | 14,321 | 1,313,096 |
| M08 | 16.43 / 22.34 / 23.68 / 36.44 | 1 | 9.39 | 7.82 | 0.72 | 3,000 | 69,600 |
| M09 | 16.86 / 21.73 / 25.37 / 72.27 | 1 | 6.18 | 11.86 | 4.38 | 11,309 | 962,781 |
| M10 | 16.62 / 20.88 / 24.45 / 26.05 | 0 | 6.19 | 11.06 | 4.84 | 11,086 | 1,457,558 |
| M11 | 33.74 / 39.43 / 42.34 / 44.65 | 66 | 10.86 | 23.41 | 13.26 | 27,663 | 2,115,110 |

- **M04 and M06** had one 42 or 49 ms warm-up frame behind the loading picture. Both met the [50 ms cutoff](../port/platform/a35_first_frames.h). The next frame took 94.270 ms in M04 and 40.505 ms in M06. Weather rays alone accounted for 78.706 and 18.108 ms respectively. Investigate when the initial ray field becomes available. Extending hidden simulation changes when the player gets control.
- **M08** took 36.436 ms on frame 17, including 23.609 ms in vehicle physics. This was the early checkpoint, distinct from the [dev501 stationary test](DEV501_HARDWARE.md).
- **M09** reached 72.269 ms on frame 5, including 59.107 ms of render time. Two seeks took 24.440 ms and one 5,616-byte read took 9.487 ms within that frame. The trace does not identify the file. The four observed sound loads in the 120-frame interval totaled 3.697 ms. These measurements can overlap.
- **M11** averaged over 13 ms of mesh submission in the opening window. The [optional draw-state comparison](DEV502_HARDWARE.md) did little for frame time. Keep it disabled.
- **Mixer contention** caused one silent 21.33 ms output buffer by frame 120 in M04 and one in M11. Both queues had zero remaining frames. The mixer retried for 97 and 105 µs respectively. The next observed API exits came 446 and 136 µs later. That timing cannot identify the lock holder. M05 and M09 each recorded a separate silent block during frontend reinitialization after gameplay had ended.


## Loading and scene state

The object figures come from the original game object manager at load. The recorded first-use column is missing / requested. It is distinct from the separate view preparation and the 1,908-entry shared list. The final column is failed / unavailable in the speculative sound plan. An unavailable file is counted as a failure. These counts alone do not establish whether a cue was heard.

| Map | Physical objects / observer references | First-use | Shared failures | Audio plan |
| --- | ---: | ---: | ---: | ---: |
| M03 | 258 / 576 | 0 / 3 | 1 | 13 / 13 |
| M04 | 197 / 290 | 0 / 1 | 1 | 12 / 12 |
| M05 | 384 / 345 | 0 / 0 | 1 | 15 / 15 |
| M06 | 254 / 361 | 1 / 13 | 1 | 12 / 12 |
| M07 | 371 / 357 | 0 / 1 | 1 | 12 / 12 |
| M08 | 551 / 524 | 0 / 5 | 1 | 19 / 19 |
| M09 | 377 / 652 | 0 / 1 | 1 | 17 / 17 |
| M10 | 362 / 541 | 0 / 2 | 1 | 16 / 16 |
| M11 | 325 / 518 | 0 / 5 | 1 | 19 / 19 |

## M06 collapse effects

[The host check](../tools/host_a30_definitions/m06_collapse_probe.h) starts after 120 normal simulation and draw ticks. Calling the zones earlier, before the first script initialization, gave a misleading result. The check sends Sydney the original relocation event 6027, allows the authored two-second destruction timer to run, invokes the map's zone callbacks twice and watches the particle buffers for 90 frames. It uses the mission's actual objects and camera. It does not walk the route, play the preceding cinematic or verify the picture on a console.

| Zone | Object | Model | Result through that dispatch |
| --- | ---: | --- | --- |
| 2 | 105635 | L6_FALLFIRE01 | One animated effect. Travel exceeded five units. |
| 3 | 105639 | L6_FALLFIRE02 | One fixed emitter at (56.950, 3.194, −1.407). |
| 6 | 101583 | L6_FALLFIRE03 | Stayed inactive. The destruction script does not send this zone the arming event. |
| 8 | 105641 | L6_FALLFIRE05 | One fixed emitter at (6.476, −32.778, 9.858). |

All four were inactive before the event. None duplicated on re-entry. The two fixed emitters produced particles by the third frame at 16 ms and second frame at 33 and 40 ms. A separate direct model check also saw 03 emit at its authored position. Removing the relocation event in a temporary negative control failed the test at zone 2. The strict lookup for the absent 02 animation remains a failure. The zone tests establish particle activity independently. No track was substituted and no mission conditions changed.

To reproduce with local retail data, run the host interactive executable with the usual retail, user, cache and mods directories followed by `M06.mix CAMPAIGN_RESUME`. Set `A31_HOST_M06_CHATEAU=collapse` and `A31_HOST_REPLAY_FRAME_MS` to 16, 33 or 40 in a fresh process for each case. This host-only check postdates the native package. The tested host executable SHA-256 is `631a2c0566323cc40b823b8a03d27f925933f6398d23ffa76f894333b8f2e845`.

## Additional evidence identities

The [earlier device record](DEV502_HARDWARE.md) identifies M03, M10, M11 and the common native SELF. Each additional run ended with an idle title, the original executable restored and all 23 tracked files verified. No saves, logs, retail data or device configuration are published.

| Map | Input checkpoint SHA-256 | Verified session log SHA-256 |
| --- | --- | --- |
| M04 | `3cd1a59e413261fbfcb3dbed25818a48e84e1d98e842d5c571ae4d8821e13fa2` | `8c818c6078d74daf81ad8e2fe3794d2a516f0a12ba02d962997c762f0f06cf10` |
| M05 | `6fe6ed2bf17cf9e67e951da08b947b6de57251f9a40811a32c31afcb5ba9ada5` | `c028155978ffdada614c54df343822d8f9549b386a144c51c67dd093491c7632` |
| M06 | `7362986f4a5baf919c9cd2394e13af7b15e1dfb328b75f284ce02892ca6498aa` | `b8fedea95191f834ffbf9204a65bb12c19978f7820345deff505acd6b0c9cb6d` |
| M07 | `6d78e1ab1e6963046306214326f419e5ed535a1dfb3616d115e7e6c1caaa43fe` | `ecb1958c0cdd377e7cbbc40da17f57e1f5170c0c0440425dd25512ee6a0da278` |
| M08 | `1f8492bb3d9e59bc73d0c319a14aa39c652ecbb505b98e7a62e1d16db15c106f` | `60e7e57616343fb3fea521e295cc0b1e152dd670742c8bd998b4a553e304a0b2` |
| M09 | `d1555a793768a893b775909bdd746a99158eae6cf36cb72ad3a49df58ac08e44` | `57a6a5e4e53a741b35e1d47045746fb178df31b14368c967b96d485899b5be38` |

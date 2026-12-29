# Dev503 on PlayStation Vita and PlayStation TV

**December 29, 2026 · Internal diagnostic alpha**

Eight restored checkpoint sessions produced 2,703 complete render records on the [dev503 executable](DEV503_ENGINE.md). All eight exited cleanly. The results point to three different problems. M04 spends most of its first frame setting up weather. M09 still waits for a small file near the start of play. M11 stays below 30 FPS even when no foreground reads are recorded.

## Matched opening frames

Each row uses the first 120 consecutive frames after loading the same checkpoint on the same console. Starting player and camera positions matched. Draw counts give a check on scene variation. The simulation, timing of effects and later inputs can differ. Frame times are in milliseconds, with inclusive linearly interpolated percentiles. Late counts frames over 33,333 µs. Render and simulation are arithmetic means. Load is the logged time from load start to first frame in milliseconds.

| Console and mission | Build | Frame mean / median / p95 / p99 / worst | Late | Render | Simulation | Draws | Load |
| --- | --- | --- | ---: | ---: | ---: | ---: | ---: |
| Vita M03 | 502 | 26.02 / 22.43 / 41.69 / 48.78 / 50.03 | 16 | 16.267 | 9.755 | 20468 | 23658 |
| Vita M03 | 503 | 26.14 / 22.77 / 41.49 / 49.32 / 50.59 | 15 | 16.377 | 9.755 | 20863 | 23982 |
| PSTV M04 | 502 | 17.03 / 16.60 / 17.89 / 19.56 / 94.27 | 1 | 9.695 | 7.336 | 7200 | 23818 |
| PSTV M04 | 503 | 17.06 / 16.60 / 17.92 / 20.42 / 92.01 | 1 | 9.721 | 7.336 | 7200 | 24046 |
| PSTV M06 | 502 | 17.46 / 16.88 / 20.29 / 23.34 / 40.51 | 1 | 12.319 | 5.136 | 10103 | 20258 |
| PSTV M06 | 503 | 17.50 / 16.99 / 20.63 / 23.19 / 39.30 | 1 | 12.324 | 5.169 | 10120 | 20594 |
| PSTV M09 | 502 | 18.04 / 16.86 / 21.73 / 25.37 / 72.27 | 1 | 11.864 | 6.176 | 11309 | 23783 |
| PSTV M09 | 503 | 17.99 / 16.78 / 21.98 / 25.81 / 67.51 | 1 | 11.892 | 6.094 | 11316 | 23412 |
| PSTV M09 #2 | 503 | 17.92 / 16.63 / 21.43 / 24.49 / 79.55 | 1 | 11.767 | 6.153 | 11319 | 23538 |
| PSTV M10 | 502 | 17.25 / 16.62 / 20.88 / 24.45 / 26.05 | 0 | 11.06 | 6.188 | 11086 | 26125 |
| PSTV M10 | 503 | 17.24 / 16.60 / 21.12 / 23.96 / 26.28 | 0 | 11.031 | 6.206 | 10987 | 25975 |
| PSTV M11 | 502 | 34.27 / 33.74 / 39.43 / 42.34 / 44.65 | 66 | 23.406 | 10.858 | 27663 | 20589 |
| PSTV M11 | 503 | 34.34 / 33.85 / 39.89 / 41.17 / 41.52 | 68 | 23.545 | 10.795 | 27544 | 21936 |
| PSTV M11 #2 | 503 | 33.57 / 33.26 / 38.10 / 40.95 / 41.68 | 56 | 23.07 | 10.499 | 27004 | 21828 |

## What changed

- M03 on handheld reached 38.08 FPS over the full session, compared with 38.44 on dev502. Both runs moved the player. This sample does not establish a gain.
- The first M04 frame took 92.012 ms, including 77.329 ms of weather rays. Dev502 measured 94.270 and 78.706 ms. M06 measured 39.300 and 17.290 ms, down from 40.505 and 18.108 ms. Keep the original simulation step and investigate work per ray.
- M09 again read 5,616 bytes on frame five. Dev502 took 72.269 ms for that frame. Dev503 took 67.507 ms and 79.545 ms. The first dev503 run spent 21.537 ms reading and 12.981 ms on two seeks. The repeat spent 3.186 ms reading and 35.539 ms on two seeks. Find the calling effect before expanding what the loader prepares. The console totals do not identify a filename.
- M10 ran 600 opening frames without a late frame at about 59.45 FPS. Its 5,616-byte read moved from frame 35 to 99. The checkpoint resumed a conversation and recorded objective 1003. No walk was recorded.
- M11 recorded no foreground read or seek rows and no texture requests in either opening window. Both runs still spent over 23 ms per frame rendering. The first run stopped without a walk after the player took damage. The repeat moved 4.043 units. Neither result supports a claim of sustained 30 FPS.

## Full dev503 sessions

FPS uses the difference between first and last frame timestamps. Travel is the sum of frame-to-frame movement in game units. Heap is the largest sampled checkpoint or final in-use value. Graphics free is the smallest recorded vitaGL free value. Both memory columns use MiB and can miss short peaks. All 27 surface pictures uploaded during each load without fallback. Audio lists output writes, failures and starvation events.

| Console and mission | Frames | FPS | Travel | Heap | Graphics free | Decal time (ms) | Audio |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Vita M03 | 370 | 38.08 | 6.609 | 108.17 | 145.33 | 144.252 | 3285/0/0 |
| PSTV M04 | 272 | 59.66 | 4.106 | 92.97 | 143.22 | 133.443 | 2287/0/0 |
| PSTV M06 | 331 | 58.94 | 3.251 | 91.18 | 150.88 | 134.149 | 2311/0/0 |
| PSTV M09 | 260 | 57.46 | 4.027 | 92.33 | 120.24 | 132.893 | 2542/0/0 |
| PSTV M09 #2 | 311 | 58.07 | 3.974 | 92.29 | 120.24 | 167.267 | 2599/0/0 |
| PSTV M10 | 776 | 59.57 | 0 | 109.62 | 143.58 | 134.042 | 3025/0/0 |
| PSTV M11 | 151 | 28.33 | 0 | 98.06 | 148.27 | 133.254 | 2531/0/0 |
| PSTV M11 #2 | 232 | 28.14 | 4.043 | 99.20 | 148.27 | 133.229 | 2542/0/1 |

One M11 repeat starvation was already present at the post-initialization sample on frame zero. The count did not grow in play. No session recorded a failed output write, missing texture, backend error, failed stream open or silent stream start in the frame counters. No image or listening comparison was made. Visual quality, audio fidelity, full mission progression, suspend and long sessions remain open. The public builds are unchanged.

## Reproducibility

The installed SELF matched `fdd6ac96f31c74bf42bc0b8dae2110703931e408399983b0a28e8df9eef65f1e` before each launch. The session log digests below identify the local records. Each frame archive matched the build, mission, frame sequence, final count and increasing clock. The temporary input was released and the original 29 handheld files or 23 PSTV files were verified after each session. An intervening unrelated application on PSTV was left alone. The next run proceeded after the title and idle checks passed again.

| Console and mission | Session log SHA-256 |
| --- | --- |
| Vita M03 | `0b9f27de42b6073ed510934e2a292f0522374eb777f3e548720a02e71ee45588` |
| PSTV M04 | `92951fd505a4a5ca22f2ab66c908a9ee78c99d2d5d27ba02c87faa82bb5d09dc` |
| PSTV M06 | `defc7acec3a1a7abaefb248ce6ae8141bb450707d4a3fcc1ca3a38f0f2154ee1` |
| PSTV M09 | `880a7fb8d4a58643f023a1a7bf877500af853f08f2028e96db865c2543cb2a79` |
| PSTV M09 #2 | `2cfbb61f6f95e565ef324343d7c0ac12438c361f42679373c1a408bb148a69de` |
| PSTV M10 | `a3ca9b4a5640002730cd135d94ec963d8d87563a42ea4b850febf27733ba3196` |
| PSTV M11 | `ab43160bbb6843022210e99ac1b0c3823a091b482ee98970c43d8706eac2637b` |
| PSTV M11 #2 | `7ad389096fe22a952949a79b4165419ab6b77cb74a401b9ffdb19ce06778bdb3` |

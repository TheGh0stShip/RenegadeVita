# Dev504 hardware results

**December 29, 2026 · Internal diagnostic alpha**

Nine timing sessions on PlayStation Vita and PlayStation TV recorded 3,280 complete frames on [dev504](DEV504_ENGINE.md). All nine returned through the original quit path. The early M09 storage stall did not recur. M04 still hit a costly weather update and M11 still ran near or below 30 FPS.

## Matched opening frames

Each comparison uses the first 120 consecutive frames from the same checkpoint on the same console. Player and camera start positions matched. The number of ticks behind the loading picture, effect timing and geometry can vary. Draw counts show differences in submitted work. Times are in milliseconds with inclusive linearly interpolated percentiles. Late counts frames over 33,333 µs. Render and simulation are means. Load measures the time from load start to first frame. The second dev504 M11 run alone enabled the optional white vertex stream in this table.

| Console and mission | Build | Frame mean / median / p95 / p99 / worst | Late | Render | Simulation | Draws | Load |
| --- | --- | --- | ---: | ---: | ---: | ---: | ---: |
| Vita M03 | 503 | 26.14 / 22.77 / 41.49 / 49.32 / 50.59 | 15 | 16.377 | 9.755 | 20863 | 23982 |
| Vita M03 | 504 | 26.54 / 23.32 / 41.25 / 49.70 / 50.83 | 16 | 16.764 | 9.767 | 21696 | 23855 |
| PSTV M04 | 503 | 17.06 / 16.60 / 17.92 / 20.42 / 92.01 | 1 | 9.721 | 7.336 | 7200 | 24046 |
| PSTV M04 | 504 | 16.32 / 16.59 / 17.48 / 18.94 / 19.14 | 0 | 9.865 | 6.45 | 7200 | 24162 |
| PSTV M04 #2 | 504 | 16.93 / 16.59 / 17.63 / 18.88 / 86.32 | 1 | 9.765 | 7.165 | 7200 | 24116 |
| PSTV M06 | 503 | 17.50 / 16.99 / 20.63 / 23.19 / 39.30 | 1 | 12.324 | 5.169 | 10120 | 20594 |
| PSTV M06 | 504 | 17.52 / 16.96 / 20.71 / 24.24 / 37.91 | 1 | 12.451 | 5.064 | 10093 | 20977 |
| PSTV M09 | 503 | 17.99 / 16.78 / 21.98 / 25.81 / 67.51 | 1 | 11.892 | 6.094 | 11316 | 23412 |
| PSTV M09 | 504 | 17.18 / 16.60 / 20.48 / 22.00 / 24.34 | 0 | 11.184 | 5.99 | 10916 | 24287 |
| PSTV M09 #2 | 504 | 17.10 / 16.59 / 20.43 / 21.77 / 24.16 | 0 | 11.137 | 5.957 | 10905 | 23445 |
| PSTV M10 | 503 | 17.24 / 16.60 / 21.12 / 23.96 / 26.28 | 0 | 11.031 | 6.206 | 10987 | 25975 |
| PSTV M10 | 504 | 17.23 / 16.60 / 20.86 / 22.25 / 24.44 | 0 | 11.057 | 6.171 | 11138 | 25954 |
| PSTV M11 | 503 | 34.34 / 33.85 / 39.89 / 41.17 / 41.52 | 68 | 23.545 | 10.795 | 27544 | 21936 |
| PSTV M11 | 504 | 33.28 / 32.72 / 37.84 / 41.73 / 44.27 | 49 | 22.951 | 10.324 | 27128 | 20883 |
| PSTV M11 #2 | 504 | 33.36 / 32.98 / 37.36 / 40.16 / 42.89 | 50 | 23.082 | 10.272 | 27460 | 20909 |

## Decisions

- **Keep the effect preload.** On frame five of M09 both [dev503 runs](DEV503_HARDWARE.md) read 5,616 bytes and sought twice on the game thread. The frames took 67.507 and 79.545 ms. Dev504 took 24.341 and 24.163 ms with no foreground reads, seeks or texture requests in either opening window. All four runs had two warm-up ticks. Host replays identified the previously cold picture. The console counters do not identify the filename. The new load took 24.287 s then 23.445 s, versus 23.412 s and 23.538 s before. Measure the load cost over more runs.
- **Keep the weather change under review.** On M04 three ticks behind the loading picture hid the long update on the first run. The repeat matched dev503's single tick. Weather rays then took 71.297 ms of an 86.316 ms first frame, down from 77.329 of 92.012 ms. M06 took 16.054 of 37.907 ms, previously 17.290 of 39.300 ms. A new 2,872-byte foreground read at M06 frame 19 took 3.268 ms. Neither scene meets the first-frame target.
- **Keep the white stream off.** The M11 trial reused 126,451 of 268,344 eligible vertices in 831 hits and avoided 2,023,216 bytes of writes. Mean render time went from 22.951 to 23.082 ms. Late frames went from 49 to 50. Geometry differed and the trial does not establish a net gain. Both [earlier M11 runs](DEV503_HARDWARE.md) also had frequent late frames, 68 and 56 of 120.
- M10 sustained 59.47 FPS over the first 600 frames with no late frames, close to 59.45 before. The previous 5,616-byte read at frame 99 did not recur in the opening window. During a later menu check, input paused when another app appeared. Testing resumed after verifying the game was in front and the menu was still open. The other app was left alone.
- The handheld M03 run averaged 36.94 FPS, versus 38.08 previously. It submitted more draws. These samples do not establish a speedup.

## Full timing sessions

FPS uses the difference between first and last frame timestamps. Travel sums the distance between consecutive player positions in game units. The stationary M04 repeat was used to compare startup. Heap is the largest checkpoint or final in-use sample. Graphics free is the lowest recorded vitaGL free value. Both are MiB and can miss short peaks. All 28 pictures uploaded on every load without fallback. Audio lists writes, failures and starvation events.

| Console and mission | Frames | FPS | Travel | Heap | Graphics free | Decal time (ms) | Audio |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Vita M03 | 406 | 36.94 | 6.615 | 108.47 | 145.32 | 154.823 | 3330/0/0 |
| PSTV M04 | 354 | 59.81 | 3.908 | 93.04 | 143.72 | 142.172 | 2349/0/0 |
| PSTV M04 #2 | 320 | 59.75 | 0 | 92.69 | 143.22 | 142.226 | 2481/0/0 |
| PSTV M06 | 280 | 58.69 | 3.314 | 91.12 | 150.88 | 141.365 | 2347/0/0 |
| PSTV M09 | 379 | 59.1 | 3.966 | 92.29 | 120.24 | 141.505 | 2503/0/0 |
| PSTV M09 #2 | 279 | 58.92 | 3.925 | 92.22 | 120.24 | 141.429 | 2263/0/0 |
| PSTV M10 | 825 | 59.6 | 4.01 | 109.79 | 143.57 | 142.747 | 5685/0/0 |
| PSTV M11 | 209 | 29.2 | 4.121 | 98.49 | 148.27 | 141.412 | 2368/0/0 |
| PSTV M11 #2 | 228 | 28.01 | 3.861 | 98.27 | 148.27 | 141.162 | 2469/0/0 |

No timing run logged a missing texture, backend error, failed output write, failed stream open, silent start or starvation. These counters cannot establish what a player hears. Campaign completion, long play, suspend and audio fidelity remain open. Public downloads are unchanged.

## Separate PSTV captures

Two more M11 sessions recorded stills on the same executable. Both exited cleanly and restored the original files. Their 215 and 193 frames are excluded from the timing sample because recording adds readback and storage delays. The default session had one audio starvation already logged at frame zero. The count did not increase during play. The trial recorded none.

I inspected both 960 × 544 gameplay frames at frame 38. The room, floor opening, crosshair, radar and other HUD elements appear in the same places. The wall displays, lighting and some foreground details differ. A pixel comparison found 29,967 differing pixels out of 522,240. The two main-menu transition pictures matched byte for byte. This pair does not establish continuous visual parity.

| Setting | Gameplay BMP SHA-256 | Session log SHA-256 |
| --- | --- | --- |
| Default | `e1f376c55abcceb3bf6c5ee48e832fec87c88321a7d5be5564b7b3a3edbcd51d` | `92266f3ebd81a82a1b1a35f3d64f46e6ad5a1c41cad8c3ca78556746bfca194c` |
| White stream | `0f857270c15572c9b8c59dd7284a039cb44489014730d2550fb3f633886f6d0e` | `d7400cd3b1457b5124d8c7cdc351356223bd0ff013428012da852bb2f1580ff2` |

## Evidence

The installed SELF matched `25b5666ede1f3d35cab81cfabc796303299f38b0c5dd1596471050a28f1054b9` before launch. Every frame archive matched the build, mission, contiguous sequence, increasing clock and final count. Each session ended with controls released and the original 29 handheld or 23 PSTV files verified. The experimental setting was absent before and after the trial. Checkpoints, pictures, device settings and raw logs stay private.

| Console and mission | Session log SHA-256 |
| --- | --- |
| Vita M03 | `e40aba4339199b20bb491f6a0b1b404b2d5df8d36d9beae5f9e915ac5d32cf1a` |
| PSTV M04 | `566d76552e495cc442186d44a4bb95aba060115130cc3dfff7f2b90a0c9e8fd0` |
| PSTV M04 #2 | `a03c997e88af5c181c4eda8aeb77a2305b9598af89fab576399b36dccc6c43de` |
| PSTV M06 | `11d28b016aea81dcb3600588aaa652fbf4b02fa79cf7578a31a13dcca3bfd382` |
| PSTV M09 | `934737d7c2e153e0fc8a04ecef2d32f3f6ba2089e27c077ba9fa18ee2fb5d2f9` |
| PSTV M09 #2 | `db11669f4d0058a07fa1aa42352a31242021ff338e514ef7dfd78339abb619f7` |
| PSTV M10 | `eb6dd504370acee0a90c0578405162503f8f451c0a35eb8a567de8b75cc89d12` |
| PSTV M11 | `d86812c00d30bc05f725cdf3867daef2926b176a538283b9ea6c5cd76e29bbe1` |
| PSTV M11 #2 | `4d9bc5743869c7ee32b0d306116db5234534acbe53205c5d3d3f818b7eedcd2e` |

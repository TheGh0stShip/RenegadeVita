# Weather, decals and memory across restarts

**December 29, 2026 · A3.5-dev511 · Internal player build**

Across five matched PSTV openings, the count of intervals longer than 33.333 ms fell from **46 to 34 of 595**. M11 improved from 26 to 9. M03 worsened from 20 to 25. The two M04 runs finished the expensive rain step behind the loading picture. The first visible frame on a shorter loading sequence remains an open test. The M11 restart tests held the same capacity for 11,843 string buffers. The port remains in alpha.

[Read the 12-hour review](2026-12-29_OVERNIGHT_REVIEW.md) for earlier builds, the handheld checks, the campaign results and the remaining beta work.

## M04 rain

On the [previous build](DEV510_LOADING.md), M04 spent 78.809 ms in simulation on the first recorded frame. The initial hidden frame had created rain and finished in 49 ms. That left 666 rays to initialize after the loading picture. With a slightly slower initial frame the same work can occur behind the picture. The loading cutoff, clock, control sampling, script order and particle count remain unchanged.

The [weather owner](../staging/combat/WeatherMgr.cpp) requests a check only for a large initial fill. The [physics scene](../staging/wwphys/pscene_collision.cpp) compares every dynamic object's group with the actual collision rules, including ignored and distant objects. Only a complete list matching the active grid with **no eligible object** can avoid the repeated grid walk. Every ray still visits the static tree. A group, rule or insertion change cancels the result before the dynamic decision, even during the current static cast. It expires before the rotating refresh. The ordinary and cached-region ray paths retain their behavior.

In the M04 host sample, none of the 323 dynamic objects belonged to an eligible group. The 33 ms run would otherwise have checked 69,469 candidates across the initial batch. The paired test used the same scene and 666 segments, including the new list scan in its timing. Five warm-up pairs and 101 timed pairs per step matched on result bytes, hit status and both object references. All 303 timed pairs were faster. The next update included 11 refreshes outside the batch. Times below are microseconds for the complete batch, with nearest-rank percentiles.

| Host step | Original median / p95 / p99 / worst | With group check |
| --- | ---: | ---: |
| 16 ms | 1917.1 / 2074.4 / 2547.9 / 2922.8 | 1502.6 / 1599.8 / 1702.9 / 2243.6 |
| 33 ms | 1880.6 / 1970.8 / 1998.1 / 2033.3 | 1479.3 / 1589.0 / 1609.2 / 1691.7 |
| 50 ms | 1876.2 / 1973.7 / 2008.9 / 2036.1 | 1445.7 / 1569.6 / 1617.9 / 1680.6 |

The [scene test](../tools/weather_dynamic_groups_test.cpp) changes eligibility from a static callback, checks nested scans, unavailable members, foreign grids and other groups. The engine's weather test compared 960 frames and 38,607 casts with the original particle and ray order. A separate identity-transform experiment had mixed tail latency and was left out.

## Rendering

Two preliminary M11 runs each reached session 44, completed both restarts and ran 300 frames, then failed the first-frame geometry check. The host-only decal stub marked a draw unsupported. The printed control result included this same failure. Dev510 had logged the same stub outside the first-frame check. On Vita the original draw path was already present.

Both host [decal render methods](../staging/ww3d2/decalmsh.cpp) now match the original render bodies. Both platforms also group adjacent polygons by the material of each polygon’s first vertex. Using the face number to read the per-vertex material array could merge different materials that shared a shader and texture. The [regression cases](../tools/test_original_decal_submission.py) cover a clipped fan and a skinned decal, including replay after removal. The corrected M11 profile recorded 60 rigid render calls with decals enabled. A separate M03 replay checked calls on both sides of the DX8 boundary. The two 600-frame cycles submitted 235 and 1,289 rigid draws on 235 and 584 frames respectively. The renderer accepted all 9,130 triangles with matching textures, shader bits, vertex materials and offsets. Both dynamic offsets were nonzero on 1,518 draws. Skinned decals and multiple material runs within one mesh remain synthetic cases.

Both [cached mesh paths](../port/renderer/vita/ww3d_vita_renderer.cpp) share one draw routine. A changed vertex buffer still rebinds all four pointers. The routine leaves unchanged texture arrays alone and skips two discarded DX8 matrix readbacks per state change. It still applies the mapper, resets the matrices and invalidates the DX8 records. In the [8,192-draw fixture](../tools/vita_static_batch_test.cpp), texture array enable and disable calls fell from 16,384 to 4,300, with 4,096 state changes and 8,192 matrix reads avoided. This counts calls in a controlled sequence. The console timings include other work. The default opaque sort mode remains off.

The [runtime](../port/platform/vita/a31_vita_runtime.cpp) reuses the graphics budget reading for the depth record. It checks purge age before another allocator walk. After at least eight frames and eight purge cycles, it tries to take the follow-up on a frame with less than 26 ms elapsed. The 120-frame checkpoint remains the fallback. The measurement logs the actual frame and query duration. Compare both the following completion interval and the one after the checkpoint.

## M11 memory

A hash clear used to put slots back in bucket order. Loading the same file then assigned different names to the retained buffers. Between sessions 5 and 45 on dev510, the translation keys accounted for 49,573 bytes of extra capacity, animated sound for 49 and camera profiles for 41. These three loaders now [reuse slots in table order](../staging/wwlib/hashtemplate.h). Ordinary hash clear and removal semantics are unchanged. [Reload tests](../tools/test_name_table_reload.py) compare collisions, duplicates, iteration, growth, removal and lookup results with the original table.

| Session | Dev510 string bytes | Dev511 string bytes | Dev510 live heap | Dev511 live heap |
| ---: | ---: | ---: | ---: | ---: |
| 5 | 481,402 | 457,907 | 39,774,224 | 39,663,381 |
| 15 | 499,078 | 457,907 | 39,797,796 | 39,756,529 |
| 25 | 512,223 | 457,907 | 39,815,413 | 39,760,225 |
| 35 | 522,635 | 457,907 | 39,826,521 | 39,761,693 |
| 45 | 531,065 | 457,907 | 39,835,631 | 39,762,965 |

All five samples had 11,843 tracked buffers. Session 45 used **73,158 fewer string bytes**. Overall live heap grew by 99,584 bytes from session 5. One extra [512-node pathfinding block](../staging/wwlib/mempool.h) accounts for 86,024 bytes. Dev510 already had four blocks by session 5. Dev511 had three then and four at every subsequent sample. Recording 60 more archive locations in the [host tracker](../tools/host_a30_definitions/a31_shared_files.h) accounted for 9,360 bytes. The other 4,200 bytes were smaller list, entry and vector changes. These snapshots do not establish a flat heap or a console memory limit.

## M08 cinematic timing remains open

An isolated M08 host run invoked the original mid-mission zone callback at tick 120. At tick 150 a test advanced only WW3D time in steps of at most 33 ms, for zero, one or five extra seconds. This models a clock difference during pause. It did not operate the native EVA menu. The [cinematic director](../staging/scripts/Test_Cinematic.cpp) uses the Combat clock. The [subobject animation](../staging/ww3d2/animobj.cpp) uses WW3D time.

All 2,060 observed ticks matched on Combat time, Havoc’s body animation frame and cinematic camera status across the three runs. All 11 audio commands dispatched at the same simulation times. At the cue for authored frame 295, the first Petrova facial frame sampled after the command was **295.02, 325.02 or 445.02** respectively. All three runs left the cinematic at tick 2,084. Both face animations resolved. A clock split can therefore move a face ahead of the dialogue even when progression matches.

Compare the same sequence continuously and after pausing one second into the cinematic on retail and native hardware. Check the face and voice together around the first post-pause cue and verify camera handback. The [original timing analysis](campaign/CINEMATIC_LOW_FPS.md) identifies similar behavior on the source path. This build retains that timing pending visual and listening evidence.

## Host verification

The final host executable passed 27 sessions cycling through M03–M11 and 45 consecutive M11 sessions, each with two restarts. The separate M11 allocation profile used the same string, decal and weather fixes with a host entry probe and AddressSanitizer linked for heap snapshots. Those 45 sessions add 90 restarts. The three passing runs total 117 sessions, 234 restarts and 35,100 frames. Neither earlier failure is counted. The snapshot probe is separate from the sanitizer suites.

Each M03–M11 checkpoint passed 600 frames, a save and a further 600 frames after a fresh-process load. The nine loads restored 94 signal registrations with no loss or excess repeats. The assisted late M11 save reached victory with the player alive at steps of 16, 20, 25, 33, 40 and 50 ms. This covers the finale from that save. Ordinary end-to-end campaign completion remains open.

The focused selection ran 401 cases in 66 modules with one skip. The general suite ran 1,423 cases in 188 modules with 17 skips. Fifteen modules overlap. The host tests for hash reloads, dynamic groups, array state and decal materials also rejected nine deliberate faults in temporary copies.

## PSTV player sessions

The paired console ran the ordinary player package with development checkpoints off. Both opening movies ran before Single Player → Load Game and the temporary slot selection. M03 used the dev494 transition save. The other openings used host checkpoints. The comparison checks save hashes, load paths and stationary player and camera positions for 120 frames. M04 ran twice to capture the variable amount of hidden work. M05, M07, M08 and M10 extend coverage. A dash indicates no matched dev510 player run. The five-save comparison counts the M03 retry and the first M04 run. All 10 completed sessions returned through EVA and Quit. Each attempt, including the interrupted one below, restored the prior executable and 23 files, released inputs and left the console idle. The handheld was untouched.

M04’s first run remained stationary while checkpoint output was delayed. The player died at frame 1,195. EVA and Quit completed at 1,299 frames. M11 included a controlled walk. The first M03 attempt timed out waiting for the live frame-120 record. The session log later showed the checkpoint and player death at frame 1,171. A title-scoped stop and full restoration followed. Its flight CSV still contained dev469 M02 data. It is excluded from every timing and audio total. The verified log hash was `c18efe785e634cdcfff3f860f494e0121f535d2109947df8403f28ee988e3787`.

The player build can hold ordinary log writes for 30 seconds. The M03 retry and subsequent runs kept this default, waited at neutral after confirmed player control, then checked the saved frames after exiting. Menu inputs required confirmed original focus. Full-session totals therefore cover different lengths and movement. The comparison uses the stationary openings.

M11’s median completion interval fell from 30.697 to 29.536 ms and its p95 fell from 35.246 to 34.195 ms. Mean render time went from 21.509 to 20.858 ms and simulation from 9.495 to 9.058 ms. M03’s mean render time also fell, from 19.673 to 19.393 ms, but p99 completion time increased from 44.298 to 48.649 ms. Draw counts differ between runs. These single pairs cannot isolate the renderer change.

On M03, both builds missed the same 11 deadlines in frames 2–30. Those accounted for 95.830 of 100.787 ms of total time over budget on dev510 and 98.447 of 103.061 ms on dev511. The largest dev511 gap ended on frame 20, with 31.606 ms in simulation and 17.874 ms in rendering. The increase in missed deadlines came from frames 61–90, where the count went from four to nine. The sum over budget in that window rose by only 0.334 ms. Profile the opening simulation spikes first. On M11, total time above budget fell from 33.610 to 13.945 ms, although its single worst interval increased by 0.799 ms.

The game timer covers each frame through render completion. Late means over 33,333 µs. The first table uses the first 120 frames per session. PSTV percentiles use inclusive linear interpolation. Render and simulation are means in ms. Draw counts are cumulative through frame 120. Load ends at the first recorded frame.

| PSTV | Mean / median / p95 / p99 / worst, ms | Late | Render | Sim | Draws | Load, s | Hidden ticks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| M03 #2 | 27.470 / 27.293 / 40.252 / 48.359 / 49.483 | 21 | 19.393 | 8.074 | 19,474 | 24.214 | 3 |
| M04 | 16.404 / 16.651 / 17.586 / 18.415 / 18.478 | 0 | 10.587 | 5.813 | 7,200 | 24.080 | 3 |
| M04 #2 | 16.366 / 16.646 / 17.249 / 18.520 / 18.649 | 0 | 10.485 | 5.879 | 7,200 | 23.563 | 3 |
| M05 | 17.077 / 16.668 / 19.954 / 20.467 / 21.320 | 0 | 12.424 | 4.651 | 14,476 | 20.559 | 2 |
| M06 | 16.699 / 16.587 / 18.825 / 21.808 / 24.953 | 0 | 12.36 | 4.336 | 10,223 | 20.205 | 2 |
| M07 | 17.414 / 16.652 / 21.903 / 23.337 / 23.901 | 0 | 11.2 | 6.211 | 14,280 | 20.681 | 2 |
| M08 | 17.096 / 16.476 / 20.882 / 22.001 / 24.122 | 0 | 8.618 | 8.475 | 3,000 | 28.899 | 2 |
| M09 | 16.998 / 16.684 / 19.510 / 21.883 / 23.464 | 0 | 11.502 | 5.492 | 11,322 | 21.836 | 2 |
| M10 | 16.947 / 16.640 / 19.088 / 20.305 / 23.274 | 0 | 11.395 | 5.55 | 11,009 | 25.562 | 2 |
| M11 | 29.918 / 29.367 / 34.039 / 34.921 / 38.735 | 7 | 20.858 | 9.058 | 27,274 | 19.423 | 2 |

The 119 intervals between consecutive completions include work outside the game timer. These timestamps do not measure display scanout. Across the five matched saves, 34 of 595 intervals were late, compared with 46 on dev510. The table also includes the interval immediately after the depth sample and the time outside the game timer after frame 120. Frame 121 falls outside the 119 intervals.

| PSTV | Interval median / p95 / p99 / worst, ms | Late before → after | First frame / sim, ms | Depth frame / query, ms | Next interval / outside, ms | After 120 outside before → after, ms | Intro drops |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| M03 #2 | 27.512 / 40.759 / 48.649 / 49.741 | 20 → 25 | 41.238 / 22.891 | 23 / 2.177 | 27.704 / 2.478 | 4.164 → 2.195 | 0 |
| M04 | 16.686 / 17.633 / 18.466 / 18.497 | 0 → 0 | 14.412 / 6.431 | 8 / 1.304 | 16.721 / 1.432 | 3.269 → 2.902 | 0 |
| M04 #2 | 16.678 / 17.567 / 18.662 / 18.692 | 0 → 0 | 14.066 / 6.448 | 8 / 1.419 | 16.636 / 1.526 | 3.269 → 1.800 | 0 |
| M05 | 16.704 / 20.388 / 21.686 / 24.497 | — → 0 | 20.444 / 8.116 | 8 / 1.883 | 21.703 / 1.991 | — → 1.874 | 1 |
| M06 | 16.674 / 18.886 / 21.894 / 24.992 | 0 → 0 | 17.374 / 4.526 | 8 / 1.368 | 16.839 / 1.503 | 3.301 → 2.082 | 0 |
| M07 | 16.677 / 21.960 / 23.497 / 26.183 | — → 0 | 23.901 / 13.109 | 8 / 1.735 | 23.708 / 1.860 | — → 2.478 | 0 |
| M08 | 16.712 / 21.234 / 24.203 / 28.031 | — → 0 | 19.896 / 15.203 | 8 / 1.334 | 23.389 / 1.463 | — → 1.944 | 0 |
| M09 | 16.718 / 20.459 / 21.976 / 23.493 | 0 → 0 | 17.130 / 7.323 | 8 / 1.733 | 19.341 / 1.853 | 3.457 → 1.899 | 0 |
| M10 | 16.701 / 19.416 / 20.387 / 23.306 | — → 0 | 19.296 / 9.404 | 8 / 2.019 | 20.013 / 2.143 | — → 1.946 | 0 |
| M11 | 29.536 / 34.195 / 34.960 / 38.776 | 26 → 9 | 31.461 / 9.139 | 120 / 2.515 | 34.281 / 4.602 | 4.735 → 4.602 | 0 |

With the same M04 save and camera, dev508 and dev509 spent about 78 and 76 ms in simulation on the second hidden step. Dev511 spent 70 and 69 ms. The first recorded frames took 14.412 and 14.066 ms. Their improvement over dev510’s 87.179 ms includes an extra two hidden steps. A run with one hidden step is still needed. The M11 depth query used the frame-120 fallback. Its 2.515 ms contributed to 4.602 ms outside the timer and a 34.281 ms interval. The M03 check ran after frame 23, with a 27.704 ms interval. Its outside time after frame 120 fell from 4.164 to 2.195 ms.

### Visible preparation

Both preparation passes retained the same archive and required-file checks. Times below are milliseconds. Compare matched saves separately from the expanded mission set.

| PSTV | Startup before → after | Return before → after | Repaints on startup / return |
| --- | ---: | ---: | ---: |
| M03 #2 | 617 → 1451 | 534 → 1584 | 10 / 12 |
| M04 | 600 → 1485 | 600 → 550 | 12 / 8 |
| M04 #2 | 600 → 1485 | 600 → 1585 | 10 / 11 |
| M05 | — → 600 | — → 550 | 9 / 8 |
| M06 | 583 → 550 | 767 → 867 | 8 / 9 |
| M07 | — → 617 | — → 534 | 10 / 8 |
| M08 | — → 550 | — → 567 | 8 / 8 |
| M09 | 600 → 600 | 617 → 633 | 9 / 8 |
| M10 | — → 600 | — → 567 | 9 / 8 |
| M11 | 934 → 550 | 567 → 567 | 8 / 9 |

For the five matched saves, median startup stayed at 600 ms and median return rose from 600 to 633 ms. M03 stands out. Its startup and return took 1,451 and 1,584 ms, compared with 617 and 534 ms. Preserve the file checks and investigate the slow passes before claiming a durable loading improvement.

### Complete sessions

The 3,680 complete gameplay frames all closed with the player, camera and scene present. The captured frames reported no missing texture or backend error. FPS uses elapsed time between first and last recorded completions. Travel sums position changes in game units. The memory figures are samples. They cannot establish a continuous peak.

| PSTV | Frames | FPS | Travel | Heap, MiB | Free graphics, MiB | Recoveries | Written / failed / starved |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| M03 #2 | 265 | 36.74 | 0 | 108.82 | 146.53 | 0 | 5358/0/0 |
| M04 | 1299 | 59.99 | 0 | 93.77 | 144.53 | 2 | 6099/0/0 |
| M04 #2 | 266 | 60.26 | 0 | 92.86 | 144.53 | 0 | 5223/0/0 |
| M05 | 309 | 59.26 | 0 | 101.14 | 149.32 | 2 | 5075/0/0 |
| M06 | 249 | 59.72 | 0 | 90.88 | 151.68 | 1 | 5168/0/0 |
| M07 | 221 | 58.53 | 0 | 96.14 | 147.87 | 0 | 5048/0/0 |
| M08 | 278 | 58.91 | 0 | 102.81 | 104.21 | 2 | 5440/0/1 |
| M09 | 357 | 59.42 | 0 | 92.37 | 121.05 | 0 | 5121/0/0 |
| M10 | 212 | 59.21 | 0 | 109.37 | 144.38 | 0 | 5271/0/0 |
| M11 | 224 | 32.51 | 4.134 | 98.72 | 149.08 | 0 | 5114/0/0 |

The mixer wrote 52,917 blocks with no failed writes. It recovered seven low-queue waits and substituted one silent block. M08 logged that decision 9.643 seconds after the last gameplay frame and 11.558 ms before the pre-exit record, during the exit interval. All 20 startup and return snapshots were free of retries and silence. The two opening movies uploaded 7,049 of 7,050 frames. The second intro before M05 dropped one frame. These results leave the zero-drop and silence checks open. No listening or visual assessment was made on dev511. The M08 opening did not exercise the mid-mission pause.

### Private session log checksums

| PSTV | Session log SHA-256 |
| --- | --- |
| M03 #2 | `cb65b4710b1002a1c72c82663b47482986d20ed794ea90c86cc85bbf9bea594a` |
| M04 | `d7cf5ec9ca6b8a7188f4418485ab25bc4df267a564037a834ee659c62c16c2af` |
| M04 #2 | `6e402459d3e1d136c9bc988be325a498ce1e428f2e2c049b29137994a68c4dd9` |
| M05 | `65c2536dd437b9d4341eaa566cf4f603605747340598a1ca7b63d43190267772` |
| M06 | `e68fccded611adc4ce310bef3afdf93da71ee107707cf16d425361e73e9f7db5` |
| M07 | `c49336a4708e4986f7ff85393c7bc41cca5d1e87d716b3b51d4e7bf144207fea` |
| M08 | `5572f56bf5bcfdfd3a8c966875f7f7107781ba2fdba3274f5b9f0af478c0b725` |
| M09 | `7adaf88b218d02d4fdf2cf7d6e6c63adfbc2834c2beb1b3d24b96219c32d6ccb` |
| M10 | `4c7fc74165067a3d83880278f66b26e9b58a469a7519d871b137ecf64bbe5e13` |
| M11 | `861946b38f6099e9977682e54b710977339b64534275adacb793c5fa842a97fc` |

## Package and evidence

The canonical build reused the retained dev318 host validation log. The host checks above were fresh. Packaging ran 606 cases with one skip, followed by passing groups of 5, 32, 1 and 1. Local HTTP test fixtures logged a connection reset and a broken pipe during the passing group. The build verified 910 ordered patches, 1,637 script factories, 18 checksums and 19 identity checks. The VPK grew by 4,032 bytes from dev510. All seven files matched the installation in Vita3K byte for byte. Vita3K stayed closed.

| Artifact | SHA-256 |
| --- | --- |
| VPK · 6,778,280 bytes | `31d5839c9690a90e7ee94aef8446e47e2921473889fed9148a831d923f334626` |
| SELF | `f913d8f527a68ca7a9bbe929a30ea2ced62e4737268631123601aa1ca77277aa` |
| ARM ELF | `d346da54499462c0548d29d8a7d4f2d48285dbb0b15e6c201809619b793f8888` |
| Diagnostics | `b8f9c24e22ebb2e5d0fbe6a295c3fe3b1ca37b8d245a309ad6280751aee88276` |
| Host runtime | `5aff5cef40ab779b47c71670b92135d8ba41d34c059bed74e420b1c28dd3dcc7` |
| Patch registry | `db24fc26ab70e360aeaebce058baa912bdbd0c0078a894411141393b0c6114af` |

No retail data, saves or private recordings are included. Public downloads are unchanged.

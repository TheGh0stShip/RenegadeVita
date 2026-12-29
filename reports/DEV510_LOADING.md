# Loading, collision checks and audio playback

**December 29, 2026 · A3.5-dev510 · Internal player build**

The median visible preparation time on PSTV fell from **951 to 600 ms at startup** and from **934 to 600 ms after leaving a mission**. The archive checks stayed in place. Across five player sessions, the mixer wrote 26,126 buffers without substituting silence. Gameplay pacing was mixed. Late opening intervals rose from 36 to 46 of 595, and the intro before M03 dropped two video frames.

## Preparing the game

The player sees the same preparation screen at startup and after leaving a mission. [Dev509](DEV509_FRAME_PACING.md) built a temporary list of 15,161 names in Always.dat, kept its length and discarded every string. Growing the list by 1,000 slots at a time also copied 120,000 strings that had already been read. The screen made 21 explicit waits for a display refresh, even if the display was unavailable.

The [original MIX reader](../staging/wwlib/mixfile.cpp) now reads each length and name through the original buffered file in both modes. Callers that only need a count can skip allocating strings. When names are needed, an empty growable list can reserve space once for up to 32,768 names if the table and index counts agree. Larger lists can still grow normally. Truncated reads, negative counts, missing terminators and failed appends no longer return a partial list as a success. The two counts can still differ. This scan does not certify that every indexed member has a name.

The [Vita startup routine](../port/platform/vita/a31_vita_runtime.cpp) uses the original M00 list twice, for the archive count and for the cache file. Diagnostic builds still collect the Always.dat flyover names. The first and last screens remain. Intermediate refreshes follow the work at most once per 50 ms. A missing display no longer adds waits to this part of loading. The original four archive checks, all required and optional file probes and the cache receipt remain active on every pass.

A host comparison of 31 local MIX archives found the same counts and ordered name fingerprints for 18,836 entries. The [sanitizer fixture](../tools/retail_mix_mounts_test.cpp) also checks repeated and mixed-case names, a 254-character name, appending, fixed capacity and five malformed tables.

| Always.dat on host, 108 samples per path | Median | p95 | p99 | Worst |
| --- | ---: | ---: | ---: | ---: |
| Previous list, ms | 13.829 | 14.586 | 14.998 | 15.071 |
| Preallocated list, ms | 9.255 | 9.973 | 10.253 | 10.276 |
| Count only, ms | 8.338 | 8.947 | 9.102 | 9.126 |

The host benchmark rotated the three paths over nine rounds. Each process discarded its first three passes and timed twelve reads including opening, enumeration and cleanup. Percentiles use nearest rank. Storage, allocation and display costs differ on PSTV.

## Paired PSTV tests

Each player build ran both intro movies, then loaded the same temporary save from Single Player → Load Game on the same PSTV. The M03 save came from a PSTV transition. The others were early host checkpoints. The camera and player stayed at the same positions for the first 120 frames in both builds. Development checkpoints and the frame profiler were off.

All times compare **dev509 → dev510**. Boot and return cover the visible preparation phase, excluding the movies, gameplay and other menu setup. The redraw column counts attempts at boot and on return. The recorder cannot verify what appeared on the screen. Late counts use the 119 intervals between recorded completions per opening, with a threshold of 33,333 µs. Simulation and render columns show mean milliseconds.

| PSTV | Boot, ms | Return, ms | Redraws | Late intervals | Simulation, ms | Render, ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| M03 | 1,435 → 617 | 917 → 534 | 9 / 8 | 19 → 20 | 7.817 → 7.862 | 18.901 → 19.673 |
| M04 | 951 → 600 | 934 → 600 | 9 / 9 | 0 → 0 | 5.789 → 6.448 | 10.702 → 10.570 |
| M06 | 1,151 → 583 | 1,868 → 767 | 9 / 10 | 0 → 0 | 4.295 → 4.320 | 12.340 → 12.258 |
| M09 | 917 → 600 | 917 → 617 | 9 / 8 | 0 → 0 | 5.350 → 5.379 | 11.421 → 11.438 |
| M11 | 934 → 934 | 1,184 → 567 | 10 / 8 | 17 → 26 | 9.552 → 9.495 | 21.143 → 21.509 |

| Preparation across five sessions | Dev509 median / p95 / p99 / worst, ms | Dev510 median / p95 / p99 / worst, ms |
| --- | ---: | ---: |
| Boot | 951 / 1,378.2 / 1,423.64 / 1,435 | 600 / 870.6 / 921.32 / 934 |
| Return | 934 / 1,731.2 / 1,840.64 / 1,868 | 600 / 737 / 761 / 767 |

Each of the ten new preparation passes recorded the same archive, file, byte and cache totals as its earlier counterpart. Percentiles use linear interpolation between the observed samples. Five sessions per path give limited information about the slowest cases. The comparison includes all of the archive and display changes together.

The return was quicker on all five saves. Boot was quicker on four and unchanged on M11. M03 and M11 accounted for all 46 late intervals, ten more than in dev509. Mean rendering time rose by 0.772 ms on M03 and 0.366 ms on M11. The camera positions matched, but the initial M06 draw count changed from 94 to 89. As a result, the gameplay workloads were not identical. Keep the loading improvement and measure rendering separately before claiming a gameplay speedup.

### Dev510 opening measurements

Frame time covers the engine timer on 120 frames. Completion intervals include work that happens outside that timer. Neither measures display scanout. Load time ends at the first gameplay frame. Hidden ticks are simulation steps behind the loading picture.

| PSTV | Mean / median / p95 / p99 / worst, ms | Late | Render | Sim | Draws | Load, s | Hidden ticks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| M03 | 27.538 / 26.793 / 40.559 / 44.227 / 48.090 | 20 | 19.673 | 7.862 | 19,754 | 24.610 | 3 |
| M04 | 17.021 / 16.646 / 17.579 / 18.439 / 87.179 | 1 | 10.57 | 6.448 | 7,200 | 24.173 | 1 |
| M06 | 16.580 / 16.480 / 18.504 / 20.604 / 22.676 | 0 | 12.258 | 4.32 | 10,257 | 19.170 | 2 |
| M09 | 16.820 / 16.680 / 19.237 / 20.267 / 23.444 | 0 | 11.438 | 5.379 | 10,892 | 22.526 | 2 |
| M11 | 31.006 / 30.504 / 35.207 / 36.793 / 37.936 | 20 | 21.509 | 9.495 | 27,207 | 21.245 | 2 |

| PSTV | Median / p95 / p99 / worst interval, ms | Late | 16 → 17, ms | Outside timer, ms |
| --- | ---: | ---: | ---: | ---: |
| M03 | 26.876 / 41.900 / 44.298 / 48.309 | 20 | 42.556 | 2.06 |
| M04 | 16.685 / 17.591 / 18.370 / 18.468 | 0 | 17.619 | 5.246 |
| M06 | 16.657 / 18.701 / 20.816 / 22.720 | 0 | 20.739 | 0.134 |
| M09 | 16.717 / 19.339 / 21.296 / 23.502 | 0 | 21.443 | 2.254 |
| M11 | 30.697 / 35.246 / 36.829 / 37.977 | 26 | 34.376 | 6.634 |

### Whole sessions and restoration

FPS uses the time from the first to the last recorded completion. Travel sums distances between recorded player positions in game units. Heap shows the largest checkpoint or final reading. Free graphics shows the lowest sampled value. These short runs cannot establish peak memory use.

| PSTV | Frames | FPS | Travel | Heap, MiB | Free graphics, MiB | Recoveries | Written / failed / starved |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| M03 | 399 | 37.03 | 25.114 | 111.19 | 146.53 | 0 | 5523/0/0 |
| M04 | 238 | 60.23 | 0 | 92.80 | 144.03 | 0 | 5315/0/0 |
| M06 | 302 | 59.95 | 3.303 | 91.37 | 151.69 | 0 | 4945/0/0 |
| M09 | 213 | 59.48 | 0 | 92.07 | 121.05 | 0 | 5101/0/0 |
| M11 | 184 | 30.92 | 0 | 98.72 | 149.08 | 1 | 5242/0/0 |

All 1,336 frames completed with a player, camera and scene. The recorder reported no missing textures, renderer errors or failed audio writes. Each run matched 4,096 normal scales and reported no skin or lighting differences. The two opening movies completed on all five runs. Of their 3,525 video frames, 3,523 uploaded. The second movie before M03 dropped two frames. This fails the zero-drop check. No display or listening assessment was made.

The ten audio snapshots at setup and on return recorded zero retries or silent blocks. In gameplay M11 recovered one contention event. The mixer reported zero silent substitutions across 26,126 writes. The one silent block from the earlier M11 run did not recur in this sample. That alone cannot prove a fix or establish audible quality. M03 and M06 completed their movement checks. M11 reported the wounded animation at the movement check, so the test held position. Only the stationary openings are compared for pacing.

All 5 sessions left the mission through EVA and quit normally. After each run the test released inputs, restored and verified the prior executable and 23 backed-up files, then confirmed the console was idle. This comparison used only the dedicated PSTV.

One additional M03 attempt stopped before launch when the preflight check could no longer confirm an idle console. It sent no input. The device reported idle again on two paired checks. The original executable, all 23 file hashes, the absence of the temporary slot and the test flags were verified before starting a fresh attempt. The cause of the transient status is unknown. The table contains only the completed M03 run.

| PSTV | Session log SHA-256 |
| --- | --- |
| M03 | `31cf4e71fb8add0262545738915a78cbba646123c587be3775c671295ecd1a26` |
| M04 | `508e6cd0b74fa6ca5f2aae788d4eed31dbd6fe611fcc794c189ebcc67ea152b0` |
| M06 | `e2617052fb41fc6c1368541f27ade0b550812dd9763e4c10656ea93881f18735` |
| M09 | `63cedd90b1120df6c2beb773461acd2f6975b9d7ea801b339b287fd12a70be35` |
| M11 | `717a9f686493eff7dcf172748a74a02e28a01c2c5a46455f2c3810ebc2e6087c` |

## First visible frame in M04

On M04 the [loading screen](../port/platform/a35_first_frames.h) can release control after a single simulation step if the first hidden frame takes at most 50 ms. Dev509 ran three hidden frames of about 50, 83 and 13 ms. Dev510 ran one at roughly 49 ms. The first recorded gameplay frame rose from 13.185 to 87.179 ms, including 78.809 ms of simulation. The 119 completion intervals start after that frame and therefore miss this stall.

Across 13 archived PSTV sessions from dev502 through dev510, all nine M04 openings with one hidden step took 86.316–94.270 ms for the first recorded gameplay frame. Four with three hidden steps took 13.185–44.108 ms. Those observations include different builds and two starting positions. They support testing the handoff between loading and play. Running extra hidden ticks can advance scripts, speech and actors, so any change needs a check of what the player actually sees and hears.

## Collision results

In the [mesh tree](../staging/ww3d2/aabtree.cpp), sweeping a box used to normalize the face normal of every candidate triangle. The [original triangle test](../staging/wwmath/colmathaabtri.cpp) already forms the same ordered cross product. It only needs a separate unit face normal when the box starts inside the triangle contact region. The tree can now defer normalization until that branch. Other callers retain their supplied normals, including normals that differ from the geometric one. Traversal order, plane storage, the contact calculation and the rules for ties are unchanged.

| Host mission | Tree leaves | Candidate triangles | Normals needed |
| --- | ---: | ---: | ---: |
| M03 | 12,900 | 44,118 | 0 |
| M04 | 9,371 | 27,824 | 0 |
| M11 | 28,711 | 97,336 | 1,496 |
| Total | 50,982 | 169,278 | 1,496 |

These counts cover 120 starting frames plus 600 frames after a reload on each mission. In the instrumented host comparison, both versions received identical inputs for each triangle and tree leaf. Every hit result, starting overlap, fraction, normal, surface, contact flag and point matched. The leaf comparison also checked object identity. The comparison included 11,492 results containing negative zero. A separate pass changed the input result state and enabled contact points. Another supplied a different normal. All 1,496 overrides were retained. The [permanent sanitizer test](../tools/host_aabox_triangle_test.cpp) compares 100,000 sweeps, including degenerate triangles.

A second host replay timed only the triangle tests. For each frame it used the original inputs and result seeds, ran seven warm-up pairs, then alternated the two implementations for 101 measured pairs. Each batch repeated that frame’s work to at least 1,024 tests. Setup, comparison and traversal were outside the timer. The table summarizes the 120 opening frame medians on one pinned x86 CPU. Times are µs per frame at median / p95 / p99 / worst.

| Mission | Eager calculation | Deferred calculation | Mean saving, µs |
| --- | ---: | ---: | ---: |
| M03 | 1.954 / 8.203 / 10.767 / 31.920 | 1.692 / 7.080 / 9.137 / 27.159 | 0.464 |
| M04 | 1.256 / 3.929 / 4.207 / 24.680 | 1.121 / 3.372 / 3.618 / 21.310 | 0.224 |
| M11 | 8.557 / 13.111 / 15.808 / 38.949 | 7.426 / 10.695 / 13.281 / 33.419 | 1.157 |

This reduces the cost of the individual calculation, but the absolute savings on host are small. The PSTV measurements combine the whole engine and cannot attribute a frame-time change to this optimization alone.

## Keeping the mixer available

The previous M11 log placed a silent block 11.186 seconds before the first gameplay frame. It did not identify the thread or function that held the mixer lock. One operation in that loading path examined a private 4 KiB header while holding both audio locks. MPEG headers can require opening a temporary decoder and scanning the prefix.

[WWAudio](../staging/wwaudio/SoundBuffer.cpp) now finishes inspecting the private prefix before it clears or replaces the old stream information. The [Miles provider](../port/audio/vita/renegade_miles_provider.cpp) keeps other API clients excluded, lets the output thread run during the parse and restores the mixer lock before publishing metadata or recording errors. Borrowed buffers retain the previous locking behavior. The retry limit is unchanged.

- An address and undefined behavior sanitizer comparison exercised 168 file and nested-lock cases against the prior stream loader. File ownership, metadata, errors and length matched. At all 60 parser calls, the previous loader blocked a concurrent output tick. The changed loader mixed nonzero samples on all 60 calls from an unrelated synthetic voice.
- A separate host run across M03–M11 checked both locks at 214 actual stream inspections. The mixer lock became available and other API clients stayed excluded every time. The 56 MPEG parses took 54.754 / 79.214 / 89.948 / 99.128 µs at median / p95 / p99 / worst. The other 158 took 0.380 / 1.054 / 1.196 / 1.690 µs. These timings exclude the checking thread. The [mixer test](../tools/vita_audio_deferred_position_test.cpp) also passed ThreadSanitizer.

## Restarts and retained host memory

One process loaded M03 through M11 in order three times. Each of its 27 sessions ran 300 frames, using the original restart path after two simulated deaths. All 54 restarts rebound the player. Each teardown reported zero spawners and released the original audio handles. The heap readings at the end of M11 were 44,282,288, 44,334,256 and 44,368,000 bytes.

The follow-up repeated M11 with the normal allocator, with the thread cache disabled and with host allocation profiling. Across the campaign test and five repeat runs, the host completed **236 restarts in 118 sessions** and recorded 35,400 complete frames. These totals cover the standard executable and allocation probes. They measure repeatability without player input, separate from a console soak.

The longest run used the host allocation sanitizer at link time to count live bytes at the same point after each session. This does not instrument every instruction in the game. The campaign test above used the system allocator. The absolute readings from the two runs are not directly comparable.

| M11 session | Live bytes after session | Increase over previous ten sessions | Distinct archive locations logged |
| --- | ---: | ---: | ---: |
| 5 | 39,774,224 | — | 148 |
| 15 | 39,797,796 | 23,572 | 166 |
| 25 | 39,815,413 | 17,617 | 184 |
| 35 | 39,826,521 | 11,108 | 190 |
| 45 | 39,835,631 | 9,110 | 194 |

The increase slowed but continued. Between sessions 5 and 45, live allocations rose by 61,407 bytes. Of that, 49,663 bytes came from larger [StringClass buffers](../staging/wwlib/wwstring.cpp) with no increase in the number of buffers at that allocation site. The [host storage logger](../tools/host_a30_definitions/a31_shared_files.h) also remembers archive locations across sessions. In a separate 13-session run, a [camera shake pool](../staging/wwphys/camerashakesystem.cpp) appeared for the first time in the last snapshot and held 18,440 bytes. The data does not establish a leak, a steady ceiling or equivalent growth on a console. The next memory check should identify which owners retain the larger strings and compare like-for-like teardown readings on hardware.

## Campaign and build checks

The host ran M03–M11 for 600 frames each, saved, then loaded into a fresh process for another 600 frames with the storage plan and 24 MiB audio read-ahead enabled. All nine runs passed. Across 94 listener registrations, the game lost zero signals and made 16 permitted repeats with no excess. All nine replacement sound IDs changed and all nine end callbacks arrived on frame 84.

A separate late M11 checkpoint reached victory with the player alive at all six simulation steps. The checkpoint originated from an assisted run. These tests used no pilot after loading and do not establish a full unassisted mission clear.

| Simulation step, ms | 16 | 20 | 25 | 33 | 40 | 50 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Victory frame | 246 | 197 | 158 | 120 | 99 | 80 |

The focused suite ran 284 cases across 49 modules with one skip. The general suite ran 1,425 cases across 189 modules with 17 skips. Both passed and the selections overlap.

The canonical build reused the retained dev318 host validation log. The host runs above were fresh and separate. During packaging, 606 tests ran with one skip, followed by passing groups of 5, 32, 1 and 1. The build verified 907 ordered patches, 1,637 script factories, 18 checksums and 19 identity checks. The package was 878 bytes smaller than dev509. All seven VPK entries matched the installed Vita3K files. No emulator launch was requested.

| Artifact | SHA-256 |
| --- | --- |
| VPK · 6,774,248 bytes | `9a47efc41d9637cf5873c366c6eea6114008d76606bff26fe7438c192bbd78f6` |
| SELF | `f7d73a61d90ef8764c74fa2f74dceba2b7b8967fe5d65aff8f9d1adbc3a1b4cc` |
| ARM ELF | `a21420bd7165237760354c17e25bafa2e1ef201fa699ff1101dcfec06c15de7f` |
| Diagnostic bundle | `d27c3eed9f1cd3dce047e39b2736857a40675a2389fc59886b359b562dec8e65` |
| Allocation profile host | `e570fb5a6b96209170a734cc54d0cccbed450f11b79e5ff668b545cfd11af3c6` |
| Integrated campaign host | `25888d259675e569329ab7784ddc13ee2da5ec21662b61c0cd7eebf6359c409d` |
| Collision comparison host | `ae57e35ff2ace1f05237873c2c2b9f8f5913ff6a186fb67b4ccdc5accbce1506` |
| Audio inspection host | `46f6550f90aaf776241825eb0cc0fc91700b773e7ef9a708f9a515efefc40ef0` |

Retail data, saves, raw logs and test executables stay private. Public downloads are unchanged. The port remains in alpha. Ordinary campaign completion, player-visible retail parity, listening and visual checks, sustained pacing, suspend and long sessions remain open.

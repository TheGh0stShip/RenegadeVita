# Dev560 · Match loading and TT objectives

This development build covers the first match load, the WW3D detail loader and 23 more Tiberian Technologies events. [Dev541](../docs/releases/A3.5-dev541.md) remains the public download. The [beta requirements](campaign/BETA_READINESS.md) remain open.

## The Field hitch

On Field the Vita and PS TV both showed a large frame in the same portion of a four-minute LAN match. Each affected 120-frame window added exactly 17 direct read streams. The frame number is the end of the observation window on that console. The peak is the new high for the session.

| Build | Host | Host frame and peak | Client frame and peak |
| --- | --- | --- | --- |
| dev558 | PS TV | 9,960 · 201.74 ms | 7,560 · 197.55 ms |
| dev559 | Vita | 10,080 · 199.68 ms | 9,360 · 193.19 ms |

The host file trace identified one expensive character model. The parent model asks for 20 children in `C_NOD_SNIPER_L1.w3d`. Its 48,656 bytes contain just three of them. Each of the other 17 requests could parse the same file again, reject duplicate prototypes and try the parent directory. The engine did this even when the level dependency list had already read that file.

WW3D now remembers up to 320 exact bare detail-file names following a successful parse. It can skip the duplicate primary read during a hierarchical model lookup. It still looks up each prototype, checks the parent path and reports missing parts. Failed parses and long or unfamiliar names follow the old path. Changing the asset manager, file factory, mount order or search root invalidates the result, as does freeing assets or removing a prototype. The name storage costs 6,400 bytes. An earlier direct-mapped experiment lost the entry when an animation replaced it.

## Match preparation on the host

The [map lists](../port/platform/a35_match_preparation.h) describe the files first needed during play after the retail dependencies and shared store. The normal loader creates and releases parent models so the engine can resolve its own detail levels. HUD logos keep one mip level and the two observed effects keep their full chains. The console limits extra model loading to two seconds and checks memory before every attempt. Unknown maps use normal demand loading.

Each comparison ran two rounds on all 14 retail Practice and C&C maps with 8, 12 and 24 bots. The 8- and 12-bot cases ran 15,000 frames per round and the 24-bot cases ran 7,200. The host ran the console preparation sequence before **each** round. It does not have the console time or memory limit. Distinct member counts reset at the start of each round. Picture sampling covers every 16th frame and the final partial interval.

| Host observation, 84 rounds per build | Before | Dev560 |
| --- | ---: | ---: |
| First model reads during play | 687 | 0 |
| First DDS texture reads during play | 203 | 0 |
| First picture uses after loading | 224 | 0 |
| First audio member reads | 15,166 | 15,166 |
| Game-thread member opens including repeats | 17,951 | 16,661 |

All 42 cases passed. All 9,044 bot and match observations agreed and both rounds reported unchanged random state and live object counts. Of 612 model preparations, six were already present, 606 succeeded and none failed. The shared list still reports the same `p_pist.w3d` rejection on both sides of the comparison. The console evidence below separates initial loads from rotation, which skips most preparation.

To rerun against an installed game with the updated host executable, give the runner a new output directory.

```sh
python3 tools/run_match_bot_matrix.py \
  --binary build/host-a30-definitions/a31_m00_interactive_runtime \
  --retail "$RENEGADE_RETAIL_ROOT" --output build/dev560-match-repeat \
  --cases natural economy multi --jobs 6 --check-preparation
```

The runner requires both rounds, matching archive names and counts, full preparation, unchanged game state and a complete storage trace for each round. Audio remains a separate measurement.

## Script handling and save compatibility

The native provider adds [23 TT event handlers](TT_PATCH_INTEGRATION.md), including objectives, HUD help, radar and local timer events. The linked fixture exercised 1,741 factories and 2,423 saved fields. TT Scripts 4.8 Update 4 has 2,090 distinct core names. There are now 117 name matches, 113 identical parameter lists and 1,973 names still absent. An event command recorded on the host does not establish custom-map or remote compatibility.

The provider now looks up a named parameter without copying the full description onto the stack on every query. It retains the original 511-byte boundary, including truncated fields. Differential checks covered 32,768 generated inputs and the previous registry and TT declarations. Two previous registrations and 30 TT declaration shapes contain fields beyond that boundary. Extending it could change what maps do and needs a separate compatibility check.

| Host lookup corpus · 65 paired samples | Median ns | p95 ns | p99 and worst ns |
| --- | ---: | ---: | ---: |
| Previous registry, original | 124.212 | 127.158 | 132.370 |
| Previous registry, dev560 | 57.315 | 60.958 | 62.103 |
| Unmatched TT declarations, original | 150.432 | 151.970 | 155.011 |
| Unmatched TT declarations, dev560 | 80.107 | 81.850 | 83.190 |

Both corpora improved in every pair. These are timings for the lookup in isolation on the host. The game frame includes many other costs.

## Physical LAN test

PS TV hosted four-minute rounds with normal purchases and eight bots selected on the host page. Vita joined from the game list. Both consoles observed two people and eight bots on Field, after rotation to Walls and after the Vita left Walls and joined Field again. The host kept running with eight bots while the client was away. Both teams fielded bot drivers and both recorded vehicle fire on Field and Walls. This test did not measure navigation quality for every bot.

VitaStream showed all ten players on the Field results screen and Walls as the next map. A Walls spawn faced the edge of a purchase terminal at very close range. The terminal opened and closed, returning to play. The screen included a power plant warning and a bot reporting a repair. Spoken warnings, door motion and terminal texture quality still need separate checks.

For the first Field round, PS TV took 275 ms preparing three extra models and Vita took 245 ms. Total preparation took 4.64 and 4.73 seconds respectively. Each row below uses the median of 79 rolling percentiles reported at frames 1,200 through 10,560, inclusive. The maximum is the running peak through frame 10,560. Heap headroom is the lowest reported over the full session. Both runs used PS TV as host with the detailed frame profiler off. Spawn positions and cameras varied.

| Console | Build | p50 ms | p95 ms | p99 ms | Peak ms | Heap headroom MiB |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| PS TV | dev558 | 16.65 | 18.99 | 20.94 | 201.74 | 114.75 |
| PS TV | dev560 | 16.66 | 19.22 | 20.96 | 192.11 | 115.48 |
| Vita | dev558 | 20.39 | 22.56 | 25.08 | 197.55 | 125.78 |
| Vita | dev560 | 16.66 | 16.92 | 17.48 | 191.19 | 129.15 |

**The hardware hitch remains open.** Both consoles still added 17 read streams in their peak windows. PS TV also reached 162.99 ms in a separate window with no additional direct streams. On Walls the client peak reached 3,208.73 ms alongside 76 reads and the host reached 2,029.99 ms alongside 67 reads. Both spikes occurred during play, well after the map change. The different views prevent attributing the Vita median to the code change.

The Field spikes also added exactly 827,152 bytes and 62,934 logical reads on both consoles. That byte count equals 17 complete reads of the 48,656-byte detail file. The host result alone cannot establish which call site still repeats them on the ARM build.

### Follow-up with the Vita frame profiler

A second session kept the same PS TV settings. Both consoles stayed connected through Field → Walls → Field. The 17-read spike did not recur in the initial round. The Vita measured 56.25 ms loading `hud_winscreen.tga` during the first results screen. That screen's slowest frame took 120.14 ms. The first frames after the two map changes took 294.60 and 356.13 ms. Their loading gaps are separate from those frame times.

The larger stall returned during play on the second Field round. The profiled Vita took **2,940.34 ms** on frame 31,903. The original client network update accounted for 2,642.38 ms. The frame issued 832 storage reads totaling 1,591.39 ms and 899 seeks totaling 632.75 ms. The input scope took 284.96 ms during a remote button press. The timings overlap. Two earlier remote presses alone spent 237.49 and 246.83 ms sampling front touch. This input cost needs a comparison with a physical button.

The same window added 67 direct streams and left exactly 67 unmatched file acquisitions on Vita. The PS TV showed a 2,070.10 ms frame in a 67-stream window. The original soldier network check reads a collection of this size on first use and leaves the factory references outstanding. The next experiment should prepare the same check with the original mounted data during loading, keep all existing comparisons and release the files. This is a separate path from the repeated model load.

The frame profiler reached its 4 MiB detailed log allowance after the spike. It suppressed 2,969 subsequent lines. VitaStream confirmed that when PS TV ended the match, the handheld returned to its empty LAN browser, then the main menu and quit prompt. The compact end record survived.

Both sessions used the verified executable below. All four exits were clean. Every synthetic tap was released. After each session the original executables and all 23 tracked PS TV files and 29 tracked Vita files matched the backups. The available shader coverage windows showed nine links per run, no compiles, no failures and no reported lost events.

| Run | Console | Samples with both humans and eight bots by round | Released taps | Session log SHA-256 |
| --- | --- | --- | ---: | --- |
| L01 | PS TV | 46 / 41 / 13 | 26 | `3b74323e27ac303261e437ac184fff04219e388b259d55a1158adda3477a9c94` |
| L01 | Vita | 47 / 36 / 4 | 47 | `db001623293db982d8a13e7e403f1a7c06077882cfef33f0cb75aaea7a763bdb` |
| L02 | PS TV | 45 / 51 / 34 | 26 | `1e66d3b98d8986df89b4beefc7b1e0825c36c15be8fad97e153cce2dad9e279c` |
| L02 | Vita | 47 / 51 / 23 | 24 | `bf5a4394ddc67de95884d60ba791d30bb3510a1243e7ff1a6dc487b47fab44f5` |

## Audio experiment for the next candidate

The general campaign plan was an expensive way to cover match sounds. A host experiment ranked short WAV files by their observed frequency, including a weight for the current map and a penalty for larger files. It used only the eight-bot rounds to select names. Original data stays with the player. The experiment read archive members behind the loading screen and left sound choice and mixing to WWAudio.

| 20 host rounds on Field, Walls, Hourglass, Glacier Flying and Practice | Remaining game-thread sound requests | Reads ahead | Served | Evicted |
| --- | ---: | ---: | ---: | ---: |
| Dev560 | 4,162 | 0 | 0 | 0 |
| General plan, 4 MiB | 3,161 | 3,439 | 1,001 | 1,933 |
| General plan, 8 MiB | 1,906 | 7,428 | 2,256 | 1,437 |
| Map lists, 4 MiB | 1,406 | 3,212 | 2,756 | 0 |
| Map lists, 6 MiB | 991 | 4,068 | 3,171 | 0 |
| Map lists, 8 MiB | 755 | 4,836 | 3,407 | 0 |

On all 14 maps, 6 MiB reduced 18,431 requests to 4,582. The separate 12-bot and 24-bot runs went from 6,445 to 1,974 and 6,114 to 1,538 respectively. All 42 cases passed again with unchanged match observations. The hardware tradeoff is extra loading time and heap occupancy. Dev560 does not include these experimental sound lists.

The host also ran a separate comparison using the console's background sound index and asynchronous arrival mode. The same ten pairs of rounds used eight or twelve bots. All 2,520 bot observations agreed. With the reader active, the count of WAV lookups through the archive factory is distinct from opening a file on the game thread. The direct open counter stayed at zero in every trial.

| Preparation | WAV lookups | Requests waiting for audio | Failed |
| --- | ---: | ---: | ---: |
| Ordinary cache | 3,967 | 1,062 | 0 |
| 6 MiB WAV allowance | 991 | 1,034 | 0 |
| 8 MiB decoded cache, no warming | 3,958 | 1,046 | 0 |
| Fill decoded cache, drop source copies | 3,861 | 434 | 0 |
| Fill decoded cache, retain source copies | 991 | 417 | 0 |

Counts vary with scheduling. Waiting measures the number of requests handed to the worker, with no minimum duration. The PS TV in the first hardware run recorded eight waits above 50 ms through frame 13,800. Prepare decoded audio in the next experiment and measure the actual delay, heap use and load time on the consoles. The source reads alone have little effect on the number of waits.

## Checks and build identity

The strict suite passed 2,547 cases in 468 modules with no skips. The three command-line drivers are outside the suite. The retained 84 ASan/UBSan and five TSan probes passed. All seven files in the 7,044,584-byte VPK matched the Vita3K installation. The emulator stayed closed. The package contains the existing shader pack and excludes retail content and fonts.

| Artifact | SHA-256 |
| --- | --- |
| Host comparison before | `2d320e28aff4f43059d6cf6ab88a90c0a14e12bdc7db178a086b992d7f1c2e00` |
| Host dev560 | `ac810894d609eefcfaf4a2dbf4079c672c03cfaf6b28bd9c5ff9037aa7364e49` |
| Host sound experiment | `a64b7c693aee803bdab7dc4bd20613424ed2db81f7e0272b51bd511c4cfa336b` |
| Host decoded audio experiment | `de8fae9095534b7c4e4555ca44d5e186c81ee5d3d9a3d6f7917030105add3c9a` |
| Patch registry, 1,002 entries | `736b42dbefe4a318807b127771eb7e996676089df4897d51bb64c54a474b1359` |
| ARM ELF | `70d0f63d5de39fdab7e5539d9e304c8b61def9a3fb710c44d55c6ad98454b3bb` |
| Vita executable | `c4ec25f323ae4bba1b89901e35c2dd095f403fd332c48e28cd50afc50a716e0b` |
| VPK | `3d6be5330c8d7fe381e6fea7a4388c6bfe406ff84feabe2af98ee417186fd8ce` |
| Embedded shader pack | `1d20b9cfa160b77377b5e8c516c57cbdd7f90e6df9bfce8952be982780450903` |

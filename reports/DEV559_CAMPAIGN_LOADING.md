# Dev559 · Campaign loading and LAN rotation

Internal hardware build, January 2, 2027. The [public download](../docs/releases/A3.5-dev541.md) remains dev541.

## Why the M09 lift slowed down

The player starts outside a visibility table. Westwood keeps soldiers active when it lacks visibility data. That is correct during play. During texture preparation, however, every completion could call the network update. A local campaign session used the last time step again and again. The [dev558 profile](DEV558_LAN_AND_ACTIVITY.md) showed all 123 soldiers accumulating almost 30 seconds of activity before reaching a usable visibility sector.

Dev559 lets the original texture loader finish its work without calling the network simulation in campaign loading screens. The same rule applies to skipped pictures and reuse of the previous loading screen. It leaves the hibernation rules, visibility queries, AI updates and drawing quality unchanged. Practice and LAN retain the original update callback. The regression test compiles the production presenter and counts calls with and without a new picture, a peer session and explicit suppression of network updates.

The number of soldiers asleep on the lift at check 120 rose from 0 to 92. Across three complete 120-frame profiling windows, mean AI sight tests fell from 68.6 to 13.2 calls per frame and from 15.19 to 2.71 ms. The time saved in simulation accounts for most of the improvement.

## Fixed campaign checkpoints on the consoles

Each test reloads its own fixed checkpoint without movement input. The PS TV runs the M09 lift. The Vita starts in the M11 control room. The game counts completed frames independently of USB video timing. For frame intervals the sample is frames 121–480, measured between successive monotonic timestamps. Each sample had 360 completed frames and zero reported backend errors.

### With frame profiling enabled

| Console and build | FPS, 1–480 | FPS, 121–480 | Median ms | p95 ms | p99 ms | Worst ms | Mean simulation ms | Mean drawing ms | Minimum free MiB |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| PS TV M09 dev558 | 16.66 | 16.56 | 60.30 | 74.71 | 81.47 | 84.92 | 39.01 | 21.15 | 119.07 |
| PS TV M09 dev559 | 27.87 | 31.71 | 30.95 | 38.12 | 41.31 | 44.74 | 11.93 | 19.42 | 119.07 |
| Vita M11 dev558 | 29.74 | 28.75 | 33.77 | 41.50 | 44.31 | 46.77 | 10.51 | 23.98 | 157.35 |
| Vita M11 dev559 | 28.36 | 27.27 | 36.25 | 42.68 | 44.29 | 45.28 | 11.00 | 25.37 | 157.35 |

### With frame profiling disabled

The development log and flight recorder stayed enabled. The first column uses a single historic dev557 run per console. The three dev559 repetitions used the normal submission order.

| Checkpoint | Dev557 FPS, 1–480 | Dev559 FPS, 1–480 | Dev559 FPS, 121–480 | Dev559 p95 ms, 121–480 | Frames over 33.33 ms out of 360 |
| --- | ---: | --- | --- | --- | --- |
| PS TV M09 | 18.21 | 30.07, 30.12, 30.46 | 34.76, 34.83, 35.33 | 35.59, 34.90, 34.54 | 43, 36, 34 |
| Vita M11 | 30.23 | 31.31, 31.78, 31.02 | 30.33, 30.68, 29.79 | 37.85, 38.29, 38.23 | 148, 136, 196 |

M09 improved in every sample. M11 was slower in the profiled pass and slightly faster in the other runs. The tests do not establish a general M11 improvement. The draw path still dominates M11. Two further Vita runs using the existing submission queue in original order averaged 31.90 and 31.42 FPS over frames 1–480. Their later p95 times were 38.18 and 39.87 ms. Leave this option disabled. Neither room consistently meets the [beta requirement](campaign/BETA_READINESS.md) of 33.33 ms at p95.

All ten campaign sessions had a matching build, level-start image, session hash and verified restore. M09 returned through the game menu four times. The six M11 runs ended at the death dialog with a bounded stop. They give no credit for a clean game exit. One M11 wrapper returned 143 after the checks had been recorded. The original 29 Vita and 23 PS TV files matched the backup hashes. No fresh compile, link failure or lost event was recorded in 26 shader cache windows.

## Loading sensitivity across the campaign

In a separate host experiment, the same checkpoint on each map ran at a fixed 33 ms step after 0, 8 or 86 extra updates. Counts below are total scene ray tests over frames 121–480. These checkpoints differ from the hardware lift run. The extra updates simulate the loading bug. The extra calls only run in the experiment.

| Map | 0 updates | 8 updates | 86 updates |
| --- | ---: | ---: | ---: |
| M03 | 2,959 | 3,191 | 6,915 |
| M04 | 5,526 | 5,519 | 5,610 |
| M05 | 2,697 | 2,743 | 5,138 |
| M06 | 10,048 | 10,024 | 11,527 |
| M07 | 2,873 | 3,189 | 9,338 |
| M08 | 3,213 | 3,435 | 8,777 |
| M09 | 7,709 | 1,707 | 22,089 |
| M10 | 1,477 | 1,455 | 1,559 |
| M11 | 3,371 | 3,427 | 16,332 |
| **Total** | **39,873** | **34,690** | **87,285** |

The long update burst raised demand on all nine maps, especially M03, M07, M08, M09 and M11. A shorter burst reduced demand on some routes, notably M09. These counts show sensitivity to when the updates run. Only a matched hardware replay can establish the frame rate change on each map.

## Handheld hosting, PS TV joining

The Vita used Host Game to select eight bots in addition to four human slots. VitaStream showed the inline selector at eight. The server started with 400 credits, four-minute rounds and a Field → Walls rotation. Nod won Field 119–85 and Walls 317–245. The handheld showed the entire results banner and the next map on both screens.

The PS TV left through the C&C menu during Walls. The Vita kept one person and all eight bots in play. After the host loaded Field again, the PS TV rejoined through the LAN browser. It received a replicated player. Both consoles confirmed two people and eight bots. The original loading callback kept multiplayer working across these changes.

| Round | Host and client samples with 2 people and 8 bots | Nod and GDI bots while joined | Observed vehicle rounds fired, Nod and GDI | Samples with both teams firing |
| --- | --- | --- | --- | ---: |
| Field | 47 and 47 | 4 and 4 | 178 and 110 | 3 |
| Walls | 23 and 19 | 5 and 3 | 364 and 245 | 6 |
| Field after rejoin | 11 and 8 | 5 and 3 | 112 and 199 | 2 |

The teams had five people and bots combined per side. Both humans were GDI on Walls. The last two columns reflect the full host round or partial round. The counter credits only a continuous observation with the same driver, vehicle and item across 300 frames. Up to eight distinct infantry classes appeared. The samples cannot rule out individual traffic jams.

Both players stayed at spawn. At frame 7,200 on Field the Vita reported 59.74 FPS and the PS TV 59.95. Frame intervals reached 199.68 and 193.19 ms during play. The host recorded 11 missed vertical blanks in the affected window. Four texture decodes in that interval also occurred in normal windows. The longest intervals across map loads were 896.55 and 866.94 ms. These results need follow-up with a moving camera. They do not predict performance around vehicles or explosions.

The GDI Walls spawn was an extreme close-up of a working purchase terminal. The earlier [dark Nod view](DEV558_LAN_AND_ACTIVITY.md) at a different terminal remains unresolved. Host geometry placed the outer panel less than a unit from the estimated view origin at that Nod spawn. The paired bridge rejected the stick test on Vita, so moving away was unverified.

Both games closed through the original menus. The handheld monitor ended early with code 143. A replacement monitor confirmed the same active executable and finished the restore. The final receipts verified all 29 Vita files and 23 PS TV files, 33 and 25 released button taps, and clean termination on each device. All 80 LAN shader windows reported zero compiles, link failures and lost events. No renderer errors appeared in the sampled frames.

| Session | Log SHA-256 |
| --- | --- |
| Vita host | `dcaf56de58d07a3b39580791aa6e1fa993bb71c3d7727a0b529982f2fc894a28` |
| PS TV client | `6ef51500f6d3787638cdb489e061c4e44cfc8024344325df88c9b36856437214` |

## Checks and identity

* The new presentation regression failed against the old implementation. All 14 focused checks and 2,544 tests in 466 modules passed after the change. The retained validation also passed 84 ASan/UBSan and five TSan probes.
* The ARM link check found 1,718 registrations in 40 initializers and verified 41,175 dispatch slots. All 19 identity checks passed. The VPK contains 1,386 precompiled programs. It excludes game data and the retail fonts.
* The first Vita3K preflight ran out of memory while reading the installed game data. Its previous app files remained intact. Repeating the installation with the same VPK verified all seven files, including the installed executable, and preserved the retail files. The emulator stayed closed.
* The package is 7,038,917 bytes. The host executable was identical to the final dev558 host. The changed presenter runs on ARM. Host validation includes an isolated compile of the presenter.

| Artifact | SHA-256 |
| --- | --- |
| Host executable | `6420c4ea7d5dddd43701323ae78d2433e6df53d1d442a27739ff7abec99b4051` |
| Patch registry, 1,000 entries | `b2869829e5d242dca31b18ee875a113e0748291124204f8bd87690074a089740` |
| ARM ELF | `f94e53b01b60c0315211f0ad0ab40d919c36fb10a2dd0f08a73e8f1ba07d296d` |
| Vita executable | `b734cb85dbce168f41047557e60c07e687b2390f27a39face45763cd0e95bfae` |
| VPK | `e1f61b5a714b26861da7d813f9a579727fb89510f4df17378c5497f907415ae4` |
| Embedded shader pack | `1d20b9cfa160b77377b5e8c516c57cbdd7f90e6df9bfce8952be982780450903` |

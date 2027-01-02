# Dev558 · LAN rejoin, harvester traffic and campaign performance

January 2, 2027 · Internal alpha · [Player setup](../docs/MULTIPLAYER.md) · [Dev557 baseline](DEV557_BOT_DRIVERS.md)

## Why a free server said it was full

On dev557, a Vita left Walls and could not rejoin the PS TV on Field. The host still had four network connections allocated. The round change read the four human seats from the server file and used them as the total player limit. The eight bots alone exceeded it.

In the two-process reproduction, disconnect left eight bots, four peer slots and a roster limit of 12. The end of the round reduced the limit to four. Dev558 keeps the configured human seats separate from the live roster, including when the host saves its settings. The original server still reloads its file, validates it and rotates maps. A lower human limit takes effect on reload. A higher limit than the connections allocated at startup requires restarting the host.

Field with eight bots and Walls with 24 passed the disconnect, round end, save and reload checks over local UDP. The four human seats persisted on disk. The live limits were 12 and 28. An independent change to the time limit from six minutes to four took effect in both cases.

## Rejoining on hardware

The PS TV hosted a four-minute Field → Walls rotation with four configured human places, 400 starting credits and eight bots selected on the Host Game screen. The Vita joined through the LAN browser. The handheld showed Nod winning the first Field round 289–274 and listed Walls next. Both consoles loaded Walls and again reported two people and eight bots.

The Vita used Quit in the C&C menu to return to the browser during Walls. The host counted one person and eight bots. After the PS TV loaded Field again, the Vita used Join Game. **The returning player spawned successfully.** Both consoles recorded two people and eight bots and VitaStream showed the playable HUD and a running match clock.

The returning player and host were both GDI on Field. The scoreboard showed five players per side. The host had assigned three bots to GDI and five to Nod. Nod won 284–246. Both consoles loaded Walls a second time and still counted ten players.

**Open visual issue on Walls.** The first Walls view on Vita showed the world. On the second visit, three VitaStream captures 38 seconds apart from first to last showed a dark view behind the HUD. The timer counted down from 3:45 to 3:07. The client reported a player position near (15.91, 213.83, −3.49). The view could be obstructed at that spawn. The counters alone cannot establish what the player saw or why.

The frame profiler was off. With stationary players, the first 7,200 engine frames of the first Field round averaged 47.41 FPS on the Vita client and 59.31 FPS on the PS TV host. The slowest frames reached 90.14 and 53.05 ms respectively. These spawn views cannot establish the cost of moving through a battle. The PS TV recorded vehicle fire by both teams during the first full rounds on Field and Walls.

The PS TV used a temporary server file. Neither the handheld-host direction nor a PC join was exercised in this test.

Both titles exited cleanly. The background processes ended early. The PS TV had finished restoring its files. A separate paired restore finished on the Vita. Both original executables and all tracked files matched afterward, 29 on the Vita and 23 on the PS TV. All 80 button taps had release receipts. Across 106 recorded shader windows there were no compiles, failures or lost events.

## Practice and LAN traffic

When a friendly harvester approaches head on and a driver cannot pass, the driver can reverse toward a clear shoulder. A vehicle farther back in the queue can make room for the lead driver to reverse. Each route must fit the vehicle and have ground support. The original game handles steering, collision and damage.

The host ran 280 two-round Practice cases across 14 maps with the human on each side. All passed. A separate traffic comparison repeated 168 rounds per version. Each map and side contributed two rounds in each of three conditions, with eight bots on ordinary income, 12 starting from zero credits and 24 in the team exercise.

| Distance from a friendly harvester | Stops before → after | Total driver seconds | Longest stop in seconds |
| --- | ---: | ---: | ---: |
| Under 8 units | 8 → 5 | 59.52 → 36.96 | 8.64 → 9.60 |
| Under 10 units | 27 → 13 | 281.28 → 120.00 | 20.16 → 11.52 |
| Under 12 units | 32 → 18 | 336.96 → 177.60 | 20.16 → 14.88 |

A stop requires both vehicles to remain within two units of their respective starting positions for at least ten consecutive sample intervals. The host sampled every 30 simulation frames at a fixed 16 ms step. Overlapping intervals for one driver count once. The longest stop is the longest qualifying span from a single starting point. These observations can include deliberate waiting. They do not establish the cause of every stop.

There were 917 driver and vehicle pairs after the change, up from 913. The number that fired fell from 752 to 749, while observed shots increased from 59,848 to 60,067. Both teams fired from vehicles in 165 of 168 rounds, down from 166. The three one-sided rounds were all on Hourglass. The longest close-range stop increased on Volcano. Both maps still need attention.

## Campaign comparison

The development profile now samples the existing visibility and hibernation decisions. It reads the timers without asking the engine for a second visibility lookup. A second lookup can change a moving object's cached visibility sector.

### Same checkpoints as dev557

The PS TV resumed on the M09 lift. The handheld resumed in the M11 control room. No navigation script ran. The first column uses the engine's elapsed time for 480 frames. The other timing columns use 360 consecutive flight-recorder intervals ending on frames 121–480, with profiling on. All 720 frames closed without a reported backend error.

| Console and build | FPS, 1–480 | FPS, 121–480 | Median ms | p95 ms | p99 ms | Worst ms | Mean simulation ms | Mean drawing ms | Minimum free MiB |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| PS TV M09 dev557 | 16.80 | 16.73 | 59.58 | 74.54 | 79.79 | 90.71 | 38.51 | 21.02 | 119.07 |
| PS TV M09 dev558 | 16.66 | 16.56 | 60.30 | 74.71 | 81.47 | 84.92 | 39.01 | 21.15 | 119.07 |
| Vita M11 dev557 | 28.69 | 27.75 | 35.41 | 42.33 | 45.36 | 49.29 | 10.86 | 24.90 | 157.35 |
| Vita M11 dev558 | 29.74 | 28.75 | 33.77 | 41.50 | 44.31 | 46.77 | 10.51 | 23.98 | 157.35 |

One dev557 repeat with the frame profile off averaged 18.21 FPS on M09 and 30.23 FPS on M11 over the first 480 frames. Ordinary logging remained enabled. This pair cannot predict the benefit of removing all diagnostics. The M11 repeat had only a CSV header after the bounded stop, so it has no percentile comparison. All six checkpoint runs restored the original executables and tracked files. PS TV exited through EVA and the main menu. Vita reached its original death dialog before a bounded stop. The dev558 stills showed the lift interior and the control room with the HUD. A separate VitaStream view confirmed M11 during play. The captures do not establish complete visual parity.

### Where the M09 time went

The lift starts outside a visibility table. That is a valid reason to refresh nearby soldiers until Havoc reaches a known sector. The PS TV checked all 123 soldiers during texture preparation, before the frame-zero control message. Their mean timer started at 2.175 seconds and reached 23.155 seconds at check 60. By check 120 all 123 were within one second of the 30-second cap. By check 180 only 25 were visible, yet all 123 remained awake at check 600. At check 660, 98 were asleep.

In the first three complete 120-frame profiling windows, AI sight tests took 15.19 ms per frame on M09, averaging 68.6 calls. On M11 they took 0.61 ms at 2.6 calls. M11 spent 13.42 ms per frame submitting meshes. Neither scene clears the [beta frame-time target](campaign/BETA_READINESS.md).

The loading presenter passes the local session update to the texture loader, which can call it several times per picture. Once loading has released the game's loading flag, each call runs the visibility refresh with the previous frame step. The matching simulation step that normally decreases the timers has yet to run.

A host replay of the same M09 checkpoint added 0, 8, 36 or 86 calls to the original session update before control. The first two steps were 1 and 18 ms, followed by 200 ms as observed during loading. Gameplay used a fixed 56 ms. This isolates the mechanism. The counts are experimental. A console can make a different number of calls.

| Extra calls | Scene rays in 800 frames | Scene rays in frames 121–480 | Mean simulation CPU ms in frames 121–480 |
| ---: | ---: | ---: | ---: |
| 0 | 26,089 | 10,353 | 0.637 |
| 8 | 27,464 | 10,390 | 0.661 |
| 36 | 39,667 | 22,715 | 1.272 |
| 86 | 56,256 | 32,864 | 1.737 |

A separate host experiment grouped dynamic ray checks four at a time. Six paired passes over 15 scenes preserved all 80,496 recorded ray results per pass. Total simulation time rose by 0.95% across the set and by 5.15% in a late lift window. The experiment stayed out of the port. The next test keeps campaign texture processing separate from network updates during loading. It must preserve the multiplayer service cadence.

## Build checks

* The first build passed packaging but missed the activity code because its source lacked the development define. The strict suite caught it before hardware use. The first build remains archived locally. Four host modules ran during restaging and failed. All 12 tests in the five affected modules passed against the corrected, stationary tree.
* The complete repeat passed 2,543 tests in 466 modules, 84 ASan/UBSan probes and five TSan probes. The two UDP reload cases, the script save and load checks and 18 two-round Practice cases on six maps also passed under ASan/UBSan. The additional gameplay runs disabled leak detection.
* The build reused the historical dev318 integration log for the retained M00 checks. Fresh builds and tests above are separate evidence. The link check found 1,718 script factories. All 19 identity checks passed. The Vita3K installation matched all seven files. The emulator stayed closed.
* The 7,038,872-byte development package excludes retail fonts and game data. It carries 1,386 precompiled shaders. The [current public package](../docs/releases/A3.5-dev541.md) is unchanged.

| Artifact | SHA-256 |
| --- | --- |
| Practice matrix host | `38601642785422b3aff7085d7fcbd2383f9c514f3593e1c409d611019d7ecdb2` |
| Final host, identical code and data sections | `6420c4ea7d5dddd43701323ae78d2433e6df53d1d442a27739ff7abec99b4051` |
| Patch registry, 1,000 entries | `b2869829e5d242dca31b18ee875a113e0748291124204f8bd87690074a089740` |
| ARM ELF | `a88c6633d228a9b875017e72f27207ecf6e61a8dc13d1ac131347c4cf1c42ec9` |
| Installed SELF | `09ae588b2211e8f489063ae846f082e55c7e5b7e65a0235c31e380ed6e72c43b` |
| VPK | `c21fe5d194435c97cfdba3c92e73158eaca1d1383c525a69c5a2209c09d182b7` |
| Embedded shader pack | `1d20b9cfa160b77377b5e8c516c57cbdd7f90e6df9bfce8952be982780450903` |

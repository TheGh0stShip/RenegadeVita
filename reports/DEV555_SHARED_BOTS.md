# Dev555 · Practice and LAN teammates

January 2, 2027 UTC · Internal build · [Public alpha](../docs/releases/A3.5-dev541.md) · [Beta checklist](campaign/BETA_READINESS.md)

**Multiplayer Practice and LAN share the same AI for extra players.** Choose zero to keep the map’s original actors. The new decisions run on the host. Clients receive the original WWNet player, vehicle, team chat and building updates.

## Choosing a game

- **Multiplay LAN → Host Game** has a **Bot Count** control along the bottom. From **Start Game**, press **Down**. **Left** from zero selects the available maximum. Tap **Left** or **Right** to step, or press either half of the control. **Cross (✕)** returns to **Start Game**. Press **Cross** again to start.
- **Map Cycle** is one **L** press from the Basic tab when the footer has focus. **Down** enters the maps. Use **Left** and **Right** between lists, **Cross** to add or remove and **L** / **R** to reorder the selected map in the rotation.
- **Multiplayer Practice** keeps its **Practice bots** selector. Set the count there. Practice and LAN remember separate choices while the app runs. Zero through 24 extra bots are available, subject to the engine’s player limit and human slots. The original map actors remain separate.

## What bots do

The [match director](../port/platform/renegade_match_bots.cpp) assigns jobs after the game creates a player. A team can choose a new objective after a sustained stalemate. Recently active teammates respond to a damaged building or harvester by distance and availability. At most half the squad, rounded up, leaves its current objective to answer. Engineers can split repairs and move on when a job stalls. Small squads can fill missing jobs at a terminal. A tie in size and score favors the side with fewer bots in a small game.

Bots receive the same refinery income as teammates and spend their own credits. They must reach a working purchase terminal and pass the normal catalog, price and availability checks. Drivers leave a vehicle slot for a human and follow the factory’s ownership and entry rules. They can retrace a failed exit and approach a nearby door. This never opens a locked door for them. Ground vehicles are supported. There is no bot flight controller.

Team messages identify the objective or the asset in trouble. The same call for the same type of asset has a 60-second cooldown. An urgent message can follow an attack call after five seconds. The team then waits longer before the next call. This keeps the usual four-per-minute pace over time.

## Two-round host tests

The [matrix runner](../tools/run_match_bot_matrix.py) ran both rounds in a single process for each combination. It used the original Skirmish00 practice map and 13 C&C maps. Each row counts the maps that passed twice.

| Extra bots | Setup | Frames per round | Maps | Rounds |
| ---: | --- | ---: | ---: | ---: |
| 4 | Team play | 3,600 | 13/14 | 27/28 |
| 8 | Team play | 3,600 | 14/14 | 28/28 |
| 12 | Team play | 3,600 | 14/14 | 28/28 |
| 24 | Team play | 3,600 | 14/14 | 28/28 |
| 24 | Two damaged buildings per team | 7,200 | 12/14 | 26/28 |
| 12 | Zero starting credits | 15,000 | 14/14 | 28/28 |

**81/84 cases passed, covering 165/168 rounds.** Dev554 and dev555 returned identical counters in all 84 cases. Practice passed all 12 rounds. The three misses occurred in round two. On Under, the engineer died during repairs and the replacement ran out of time. On Canyon the Nod refinery and on Volcano the Nod airstrip did not reach full health. The original deadlines and failures remain in the totals.

The team test starts at 400 credits and damages both vehicle factories at frame 1,200. It requires movement from at least 75% of the roster, paid engineer upgrades, full repairs with a bot contribution, driving more than ten metres on each team and friendly objective and response calls. The simultaneous case also damages the refineries. The zero-credit run leaves the buildings alone and requires income without scoring, paid class changes and driving. These are host simulations. They do not establish human-like play, win rates, reliable handling of every map or frame rates on a console.

Two defects affected movement. On Mesa, a path joined different authored waypaths, 1500020 and 1500032. Using them as the ends of one segment could dereference a missing point. The path conversion now keeps the original route nodes if the pair is invalid. In Practice an idle bot could keep right of way to an obsolete destination. A driver on Walls waited behind one for about 38 seconds. The fix applies only to two added bots. The original collision checks remain active.

## What happened on the consoles

### Dev554 · LAN worked and Practice failed to launch

The Vita selected **Bot Count ‹ 24 ›** on Host Options. The same screen showed four human slots and the high-load warning. The PS TV joined Field. The two devices agreed on the result, Nod 160–150, with 13 ranks per side. Both reloaded Walls, drew the world again and showed two people and 24 moving or idle AI characters. A Field screenshot showed a teammate calling out the base defense. A PS TV screenshot after the map change showed a different teammate calling out the power plant. The PS TV also displayed the original warning about an attack on the Nod Obelisk.

After Walls, the PS TV returned to the LAN browser and opened Practice from the main menu. Confirming 24 returned to the menu. Reopening the selector showed zero. The previous host test used a dialog with no return animation. In the retail menu, WWUI delayed activation until the animation finished. The confirmation check ran before the menu was active and dropped the request.

Dev555 skips the return animation only when that exact Practice selector confirms to its owner. The game still waits for the menu to take focus and shut down the previous session before it creates the next one. Cancel and the LAN nickname dialog keep their transitions. The new test reproduced the failure with a one-frame transition before the fix. Afterward the same test passed two cycles with Vita controls and two with PS TV controls under AddressSanitizer and UndefinedBehaviorSanitizer.

The PS TV exited cleanly. The handheld missed the synthetic exit during the results screen and continued into another round. Its supervisor stopped the title. Both consoles returned to idle. Hash checks covered the original executables, 29 tracked files on Vita and 23 on PS TV. Neither device compiled a new shader, lost a shader event or reported a link failure.

### Dev555 · Multiplayer Practice on both consoles

On both consoles the main menu launched Skirmish00 with 24 extra bots, one human and no LAN preset. The devices ran separate games. Team selection initially focused a list. Moving focus to **Start** with the D-pad or **Select**, then pressing **Cross**, reached the first-person view at the Hand of Nod. PS TV also responded to movement up the ramp. The handheld accepted digital controls but its bridge rejected two analog input methods. No handheld movement claim follows from that run.

Each console returned to the main menu through the C&C reference screen and quit cleanly. The executable, original settings and tracked files matched again after restoration. There were no shader compiles, lost shader events or link failures.

| View | Frame range | Mean FPS | Median ms | p95 ms | p99 ms | Simulation ms | Render ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Vita, team selection | 361–6,240 | 22.45 | 42.77 | 50.58 | 53.27 | 22.04 | 22.51 |
| Vita, in play | 8,761–10,800 | 22.11 | 43.78 | 52.62 | 62.88 | 27.10 | 18.12 |
| PS TV, team selection | 361–6,240 | 21.08 | 46.73 | 55.87 | 57.74 | 22.55 | 24.89 |
| PS TV, in play | 6,841–11,280 | 23.40 | 42.27 | 51.24 | 52.80 | 25.11 | 17.61 |

The in-play ranges start at the first full 120-frame window following a confirmed gameplay screenshot. The intervening frames are excluded. FPS and stage means are estimates from differences in cumulative timings. The percentiles are medians across complete windows. Timed screenshots were enabled every four seconds. All 17 Vita windows and all 37 PS TV windows in play missed the 33.33 ms p95 target. Peak sampled heap use across the round reached 79.46 MiB and 84.00 MiB respectively. The worst frames were 335.36 and 106.36 ms. This is a stress setting. Simulation cost needs a separate profile with screenshots disabled.

The [frame and thread counters](../port/developer/frame_load.cpp) point to CPU work. Separate 120-frame windows fully inside these ranges covered 1,920 Vita and 4,320 PS TV frames. The median window had 45.85 ms of CPU work and 6.59 ms of GPU work on Vita, and 43.60 ms and 6.75 ms on PS TV. The game thread consumed 98.8% and 98.2% of wall time respectively. Core 1 was idle 90.6% and 88.8% of the time, core 2 about 80% on both. These are overlapping measurements. They do not add up to the frame time. Profile the simulation and CPU side of drawing before changing fidelity or moving mutable state to a worker.

### Field timing before the first rotation

These are diagnostic runs at the opening purchase terminals. Results include part of the scoreboard and stop before the first map change. Each row uses complete 120-frame windows. The middle three columns report the median of the corresponding per-window statistics in milliseconds. Miss counts use p95 above 33.33 ms and p99 above 50 ms. The game records these times internally. The two views and join times differ.

| Build and role | Frames | Mean FPS | Median | p95 | p99 | Worst ms | p95 / p99 misses |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 554 Vita host, timed stills | 11,760 | 46.93 | 19.49 | 28.01 | 30.60 | 215.66 | 20 / 0 of 98 |
| 554 PS TV client, timed stills | 10,200 | 45.90 | 19.23 | 24.10 | 28.60 | 3,101.01 | 0 / 4 of 85 |
| 555 Vita host, no timed stills | 11,640 | 45.94 | 19.53 | 28.03 | 31.26 | 225.88 | 20 / 0 of 97 |
| 555 PS TV client, no timed stills | 10,440 | 44.35 | 21.69 | 26.00 | 28.05 | 220.91 | 8 / 1 of 87 |

With a still every three seconds, simulation and rendering averaged 12.73 and 8.58 ms on the Vita and 15.13 and 6.66 ms on PS TV. The highest sampled heap use was 78.41 and 70.72 MiB respectively. The client’s longest frame overlapped a 3.82-second diagnostic screenshot write and a measured 3.10-second stall. Recorder overhead is a confounder. These results cannot establish release performance.

The dev555 repeat used the same four-minute preset, four human slots, zero starting credits, Field → Walls rotation and 24 extras. It captured only the level start and restart. Both roles reached the results screen and resumed play on Walls. Both logged two humans, 24 bot bodies and ongoing movement. Simulation and rendering averaged 12.18 and 9.58 ms on Vita and 13.92 and 8.62 ms on PS TV during the Field interval. The highest sampled heap readings were 76.85 and 71.76 MiB.

The multi-second frame did not recur. The host and client spawned at different terminals than in the first run, and the builds differ. Average FPS fell slightly. A matched camera replay is needed to isolate the effect of screenshots. Neither run establishes the cost of the new AI on its own.

### Walls after rotation

Both roles resumed at a terminal, with the host looking mostly at a wall. The rows below start after respawn and end before results. The Vita held one sampled position. PS TV shifted by roughly ten centimetres. No camera traversal was attempted in this sample.

| Device | Frames | Mean FPS | Median ms | p95 ms | p99 ms | Over 33.33 / 50 ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Vita host | 12,001–24,000 | 59.17 | 16.65 | 17.79 | 19.18 | 3 / 2 |
| PS TV client | 10,801–23,880 | 59.69 | 16.64 | 17.10 | 20.77 | 24 / 14 |

The game logged 24 added players and movement on both sides of the connection. The PS TV left from the second scoreboard. The host’s buffered results log arrived after the next Field load began. The handheld continued alone and left through the C&C reference menu. Both returned to the LAN browser and quit cleanly. The two exit paths need separate tests with the roles reversed.

## Vehicle updates on LAN

A client could see a bot enter a vehicle and never receive the next position while it was outside the normal visibility set. WWNet now schedules a low-priority refresh for a vehicle with a current bot driver. It still accounts for those bytes in the original peer budget. On an uncongested connection above 100 kbit/s the starting interval is 500 ms. With a tight budget the server can slow down. Visible vehicles keep their original priority. There are no new packet types.

The comparison below used two local processes, an unchanged test build and three intervals. Each number is the 95th percentile of the position difference in metres for samples in the slow update tier. The five-second case is the slowest **scheduled** control. Before scheduling the vehicle could stop updating entirely.

| Map | Extra bots | 5,000 ms | 1,000 ms | 500 ms | Final 500 ms rerun |
| --- | ---: | ---: | ---: | ---: | ---: |
| City | 12 | 48.24 | 10.14 | 5.55 | 5.63 |
| Field | 24 | 47.24 | 6.33 | 5.09 | 6.08 |
| Walls | 8 | 33.91 | 10.02 | 6.25 | 6.72 |

Samples match the team, vehicle and driver's roster ID. Both processes use the same steady clock. The comparison interpolates between the adjacent server positions when at most 935 ms apart. It excludes points outside the measured interval. This is a position estimate, subject to sampling and simulation differences. It is independent of console frame rate. The engine estimated 44–45 bytes per frequent update, or 88–90 bytes per second per distant occupied vehicle per client at 500 ms before transport overhead.

The [two-process test](../tools/test_remote_world.py) samples every 30 frames. It checks both sides for a matching driver, repeated imports, missing seat samples and a stalled tail. It rejected the three five-second controls. The final City, Field and Walls runs completed 3,600 frames each. Their longest observed gaps between imports were 30, 30 and 60 frames. The separate zero-credit Field run lasted 15,000 frames. These checks exercise the port on loopback. Stock and TT PC clients need separate tests.

## Build and test evidence

The strict host run passed 2,517 tests across 465 modules, including the content and artifact checks with their local inputs. All 84 AddressSanitizer and UndefinedBehaviorSanitizer probes and five ThreadSanitizer probes passed. A separate two-round sanitizer run on Field, Mesa and Practice passed at 4, 12 and 24 extra bots. The longer 84-case behavior matrix above has its own pass criteria and still has three failures.

All 979 staging patches applied with zero fuzz. The build used the pinned dev318 validation record required by the build script. The full host and sanitizer results above came from separate runs of the current source. The ARM package passed 19 identity checks, and all seven installed files matched in Vita3K. The emulator was left closed. The VPK contains no retail game data or fonts. The embedded shader pack matched its expected digest and the portable archive contained 1,386 compiled shaders.

| Artifact | SHA-256 |
| --- | --- |
| Dev555 host | `3689673d4f0615b98cfa1c690696e3602dd8cd68d7c067e4bffcafee72defd1a` |
| Dev555 ARM ELF | `f914e387d555cfc3fa5cb7398e8141ad8742b2282f2368b1a668e84cf6e39c1e` |
| Dev555 eboot.bin | `88ac507cd2021ac467d3be06724dd3488a9be3e10073aa5e67451cc29885aa0f` |
| Dev555 VPK | `2730cec2f9942415113b920c249debc5cc2cd9d3c1c4dca12aae694f7693a260` |
| Vita Practice log | `4c86fc90e2a7cfd3ed67720689fc40f1739953d20b8dce7b2b797949acbb5a4c` |
| PS TV Practice log | `e492bcc803361dcf61724f004ecfee393f1392fbec8f221698da387c60b5d250` |
| Vita LAN log | `2376a7e43f0ff5bd0d9b99cf0468296f8593f731976393cfbe6d686f9efcba5f` |
| PS TV LAN log | `d7b4c922f6ada2e617ddb0087a96a3292e2e82ff962c4a65cb52e8c3350695db` |

After both sessions, the consoles were idle and the original executables, settings and tracked files matched their backups. There were 29 tracked files on the handheld and 23 on PS TV. The two LAN logs also recorded zero shader compiles, link failures and lost shader events.

## Repeating the host tests

Use a locally built `a31_m00_interactive_runtime` and an installation that you own. Set `HOST` to the executable, `RETAIL` to the game directory containing `Data` and `OUT` to a fresh local directory outside the installation. Keep its logs and generated files local.

```bash
python3 -m unittest tools.test_match_bot_regressions tools.test_sleeping_soldier_in_the_way
python3 -B tools/run_match_bot_matrix.py --binary "$HOST" --retail "$RETAIL" --output "$OUT/matrix" --jobs 4
python3 -B tools/test_remote_world.py --binary "$HOST" --retail "$RETAIL" --map 'C&C_Field.mix' --bots 24 --teamplay --output "$OUT/lan"
python3 -B tools/test_remote_world.py --binary "$HOST" --retail "$RETAIL" --map 'C&C_Field.mix' --bots 12 --economy --output "$OUT/income"
```

For a shorter Practice test, append `--levels Practice --cases standard economy` to the matrix command. The runner writes a local `result.json` with the executable hash and each round’s counters. It returns a failure if any case misses a requirement. The equipment and damage checks only run in the test executable.

## Review decisions

- Navigation and pickup work used the engine’s own sector graph, body sweeps, doors, entry animation and ownership. A forced vehicle reversal and changes to the terminal activation radius were excluded.
- Repairs and purchasing use actual building condition, prices and class definitions. A soldier who is killed gets a new body and fresh orders. A driver can give up an inaccessible delivery.
- Strategy and messaging use friendly distress and shared objectives. The host keeps a bounded roster and schedules at most one decision each tick. It still relies on the game’s observer for enemy contacts.
- Replication and performance changes were tested against the host implementation. The test suite includes a respawn, map rotation, the 25-player results path and probes for stale client movement. Longer matches, changing player counts and moving camera tests remain open.

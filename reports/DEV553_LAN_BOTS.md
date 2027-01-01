# Dev553 LAN and Practice bots

January 1, 2027. Internal hardware candidate. The public alpha remains dev541.

To set extra LAN players in dev553, choose **Multiplay LAN → Host Game**. Highlight **Start Game** at the bottom right and press **Cross (✕)**. This opens **LAN bots**. The first choice is zero. Right adds one and Left from zero selects 24 if enough slots are available. Cross on **OK** starts the match. Circle cancels. The handheld check confirmed this sequence through the popup. Host Options has no separate Bot Count row in dev553.

**Map Cycle** in Host Options shows the available maps on the left and the rotation on the right. **Add** appends a map, **Remove** returns it to the available list and **Loop Maps** repeats the rotation. The first map on the right plays first. USB video on the handheld showed Field, Walls and the loop setting from the test preset. Right stepped through the tabs once focused. Down from the tab selector moved to Back. Test editing the whole list with the pad.

The host preserves the configured human connection allocation and limits extras against the original engine's total player bound. Practice retains the map's original scripted actors.

The original cGod creates AI players, assigns teams, creates replacement bodies and replicates them through WWNet. Arrivals are spaced to reduce spawn congestion. If all authored starts are occupied, original human physics looks for nearby standing room. Original actions send idle bots toward the other team's starts. The original AI's higher priority combat reactions remain active. This provides infantry opponents. Vehicle strategy, purchases and a complete skirmish commander are outside the implemented behavior.

The bot choice lasts for the current application session. Campaign and remote server joins do not enable local bot creation.

## Retained validation

- Original WWUI tests exercised confirmation, cancellation, wrapping, separate mode selection and text fitting in two application cycles.
- Two-process UDP tests replicated one AI on City, four on Field and 24 on Walls. All expected players and bodies were observed.
- A 24-bot Field test and a four-bot City test replaced one AI body while retaining its player and allowing the human client to disconnect.
- Practice ran two 3,600-frame cycles with 24 extras. A separate 24-bot rotation run checked the 25-player results screen and loading City.
- Strict address and undefined behavior sanitizer tests reproduced an uninitialized static shadow flag in a remote client, including with zero bots. The physics scene now initializes that flag. Field with zero and 24 extras and City with four passed after the fix. Practice rotation and the dialog checks also passed.
- Fourteen ARM syntax checks passed across development diagnostics enabled and disabled.
- The canonical dev553 ARM build succeeded. Package identity passed 19 checks and the Vita3K installation passed seven checks. The emulator was installed without launching.

The first paired hardware run selected four extra bots on the PSTV through the LAN menu. The host reported eight total slots and the handheld joined as the second human. Both devices reported four AI bodies and sampled movement. The handheld gameplay image was retained. This confirms a real device pairing with extras enabled.

Early Field timing windows varied with the view. A PSTV sample had median 16.65 ms, p95 16.80 ms and p99 17.77 ms. A handheld sample had median 16.59 ms, p95 19.07 ms and p99 23.50 ms. These are individual windows from different views. They do not measure an improvement or isolate bot overhead. Long frames also occurred, including a handheld maximum of 718 ms across the run.

Both devices displayed the complete GDI victory banner and the same six-player 37–12 scoreboard. The bots recorded kills. Both loaded Walls through the original round transition. The host rebound its local player and recreated four bot bodies, with all four moving in a sample.

The bounded test ended through the supervisor's title stop. It does not prove a clean in-game exit. Short handheld input taps were inconsistent during gameplay. Both consoles returned idle. Hash checks verified all 29 tracked handheld files and 23 tracked PSTV files against their backups. The retained logs match their hash receipts. Sampled shader coverage reported zero compilations, failures or lost events in 22 handheld and 23 PSTV windows.

## Maximum setting on Field

The PSTV host kept its four human slots when the selector wrapped from zero to 24. The handheld joined the running game. Both sides reported two humans, 12 bots on each team and 24 AI bodies. At frame 900 all 24 moved in the host sample. Both final screens displayed the same GDI 195–122 win, 13 ranks per side, the full banner and the Quit button. Circle returned each device to its own LAN list. Both games exited cleanly. The handheld needed repeated synthetic confirmation on the quit prompt.

These numbers describe the L02 diagnostic run. Each console captured a still every three seconds. The host started earlier, the two players faced different scenes and the average includes the results screen. The timing comes from the game. Each percentile below is the median of that percentile across complete nonoverlapping 120-frame windows. The slow counts and maximum include the final partial window.

| Device | Frames | Mean FPS | Median ms | p95 ms | p99 ms | Worst ms | Frames over 33.33 / 50 ms | Windows above p95 / p99 goals |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| PSTV host | 8,391 | 33.73 | 30.36 | 40.65 | 44.02 | 980.62 | 2,592 / 113 | 56 / 11 of 69 |
| Vita client | 8,895 | 44.26 | 21.86 | 26.97 | 29.66 | 201.64 | 107 / 17 | 0 / 0 of 74 |

Host simulation averaged 18.07 ms and drawing 11.58 ms. The corresponding client values were 14.50 and 8.10 ms. At frame 6,000 the host used 74.52 MiB of heap. At frame 7,920 the client used 64.05 MiB. The lowest reported free graphics memory through those samples was 149.04 and 158.30 MiB respectively. A single memory sample per device cannot establish stability. The host's 981 ms frame occurred in the same window as a 759 ms peak background log write. Timed captures and storage are possible contributors. This run cannot establish a cause or a player-build frame rate.

Both devices returned idle. The original executables and all 23 tracked PSTV and 29 handheld files passed hash checks. There were zero new shader compilations, link failures or lost events across 14 reported host windows and 20 client windows. The bot limit is selectable with a performance warning. It exceeds the host's frame budget on this map.

## Repeat without timed screenshots

L03 kept the same build and Field preset. It took one level-start picture per device. The handheld joined much later, at a different terminal. Both reported 24 bots and two humans, with 11 AI on Nod and 13 on GDI. The handheld displayed GDI 164–113 and 13 ranks per team. Both consoles returned to the LAN browser.

| Device | Frames | Mean FPS | Median ms | p95 ms | p99 ms | Worst ms | Frames over 33.33 / 50 ms | Windows above p95 / p99 goals |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| PSTV host | 9,108 | 36.11 | 28.63 | 37.46 | 40.33 | 177.93 | 2,053 / 25 | 57 / 3 of 75 |
| Vita client | 4,531 | 53.99 | 18.05 | 22.48 | 24.19 | 272.13 | 6 / 3 | 0 / 0 of 37 |

The largest L02 host stall did not repeat. The host still missed the p95 target in most windows. The timing of the join, resulting simulation and camera differences prevent attributing the change to recording. This leaves the performance gate open.

The handheld then opened the hosting menu. Its LAN bots popup reported all counts from zero through 24. Both consoles exited cleanly. Restoration verified the original executables and all 52 tracked files. The 49 reported handheld and 15 PSTV shader windows contained zero new compilations, link failures or lost events.

## Build checks

The current suite passed 2,510 tests across 464 modules. The retained sanitizer probes passed 84 address/undefined behavior checks and five thread checks.

| Artifact | SHA-256 |
| --- | --- |
| ARM ELF | `a6f0efa3173eb569bfdafc048824f2d861ae47cf5c1213add4d8162852a809b3` |
| SELF | `f16205639db0a9c5af77bf1e90bef170978a7040dd8d65352ad5e8b8f9b7dbdd` |
| VPK | `1a617dc34e4dfdec28d7b5ebb007b1d36dabcf9dd829ddfe9ad153b9005c9135` |
| Shader pack | `1d20b9cfa160b77377b5e8c516c57cbdd7f90e6df9bfce8952be982780450903` |

See the [campaign co-op review](DEV553_COOP_REVIEW.md) for the separate source investigation and admission requirements.

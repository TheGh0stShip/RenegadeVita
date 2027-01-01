# Dev553 LAN and Practice bots

January 1, 2027. Hardware validation is in progress. Public alpha remains dev541.

LAN hosts and Practice players can select 0–24 extra AI players before starting. Left and Right adjust the count. Circle cancels. The initial count is zero. Practice retains the map's original scripted actors. The LAN choice preserves the configured human connection allocation and limits extras against the original engine's total player bound.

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

The bounded test ended through the supervisor's title stop. It does not prove a clean in-game exit. Short handheld input taps were inconsistent during gameplay. Both consoles returned idle. Hash checks verified all 29 tracked handheld files and 23 tracked PSTV files against their backups. The retained logs match their hash receipts. Sampled shader coverage reported zero compilations, failures or lost events in 22 handheld and 23 PSTV windows. The 24-bot limit still needs physical evidence. It is a selectable ceiling with a performance warning, and is not a recommendation for every map or device.

The current suite passed 2,510 tests across 464 modules. The retained sanitizer probes passed 84 address/undefined behavior checks and five thread checks.

| Artifact | SHA-256 |
| --- | --- |
| ARM ELF | `a6f0efa3173eb569bfdafc048824f2d861ae47cf5c1213add4d8162852a809b3` |
| SELF | `f16205639db0a9c5af77bf1e90bef170978a7040dd8d65352ad5e8b8f9b7dbdd` |
| VPK | `1a617dc34e4dfdec28d7b5ebb007b1d36dabcf9dd829ddfe9ad153b9005c9135` |
| Shader pack | `1d20b9cfa160b77377b5e8c516c57cbdd7f90e6df9bfce8952be982780450903` |

See the [campaign co-op review](DEV553_COOP_REVIEW.md) for the separate source investigation and admission requirements.

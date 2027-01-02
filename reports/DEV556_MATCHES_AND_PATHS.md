# Dev556 · Practice, LAN and TT scripts

January 2, 2027 UTC · Internal alpha · [Current public build](DEV541_PLAYER.md)

**Practice team selection now starts on Play.** Press Cross to join, or select a side first. Both consoles entered Practice with 24, zero and eight added players. A live play session exposed problems the automated checks missed. Bot drivers followed the harvester too closely and rarely changed their plans. The Nod guard walked into the refinery wall. Replays on the host confirmed that a moving vehicle could go an entire match without firing.

## Gameplay and network changes

- Practice and LAN share the match director. It handles team radio, chooses nearby responders, assigns multiple repair jobs and coordinates a group before it leaves the base. The host retains the original player, purchase and physics systems. [Controls](../docs/CONTROLS.md#team-commands-for-added-bots-in-dev556) lists the calls.
- Purchase offers honor power, catalog availability and the current balance. The factory and buyer track delivery separately. Drivers can recover the same paid vehicle after a respawn, with limits on waits and retries. The server keeps one vehicle slot available for people.
- Other changes cover late seat and owner references, updates to damaged buildings, destroyed-asset notifications, duplicate round results, and duplicate or missing soldier observer timers. These still need a new session on two consoles with the current executable.
- The [TT audit](TT_PATCH_INTEGRATION.md) checks 2,091 declarations in Scripts 4.8 Update 4. One public name occurs twice. The local provider grew from 1,637 to 1,718 registered names, including 94 of the 2,090 unique upstream names. **1,996 names still lack a local factory.** Name agreement alone does not establish compatible behavior.
- The 81 additions comprise two MS_AI map points, 78 JFW event handlers and one cinematic entry. The original cinematic player handles a paused start and resumption after a save. Audio listeners rebuild their configuration when an older save has no creation callback. The script math code now reads the actual float representation and avoids invalid shifts.
- Tests of 27 maps resolved 8,301 of 8,304 script references. Three M11 references and the structural gaps in the [binding review](campaign/SCRIPT_BINDING_CLOSURE.md) remain open. No scanned map used the new bot markers. The host placed temporary test points to exercise those paths.

## Measurements on the consoles

These are profiled snapshots from Skirmish00. The 24-player setting below means 24 extras plus the person playing. The table uses 1,800 frames per row, frames 1,801 through 3,600. FPS comes from game frame time. The p95 and p99 columns are medians of 15 rolling 120-frame percentiles, in milliseconds. The last column counts windows whose p95 exceeded 33.33 ms.

| Device | Extras | FPS | p95 | p99 | Misses |
| --- | ---: | ---: | ---: | ---: | ---: |
| Vita | 24 | 22.79 | 52.98 | 55.66 | 15 |
| PS TV | 24 | 19.68 | 59.81 | 62.38 | 15 |
| Vita | 0 | 33.51 | 35.37 | 36.32 | 10 |
| PS TV | 0 | 34.76 | 32.51 | 33.59 | 6 |
| Vita | 8 | 35.50 | 34.63 | 36.32 | 11 |
| PS TV | 8 | 27.90 | 42.20 | 43.16 | 15 |

Selection still occupied part of the early PS TV window at 24 extras. Moving both windows to frames 2,401 through 4,200 gave 22.55 and 19.50 FPS respectively. At eight extras the handheld received physical input while PS TV stayed at spawn. The teams and cameras also differ from some previous builds. Direct comparisons between unmatched views would be misleading.

At 24 extras the median time resolving paths was 4.67 ms per frame on Vita and 4.05 ms on PS TV. Sight rays alone averaged 2.93 and 3.36 ms. The profile includes instrumentation costs. The [beta target](campaign/BETA_READINESS.md) remains open. In the third round the Vita reported 109,270,904 bytes of minimum application heap headroom at frame 74,640. That measurement covers the application heap only.

Both consoles exited cleanly. All 29 tracked Vita files and 23 PS TV files passed the backup comparison. The last Vita match included manual play and ended after 76,212 frames. The session log hit its size cap, so only priority events cover the final stretch. VitaStream showed the return to the menu. The table uses the verified logs. The shader telemetry recorded no new compilations or failures in 42 Vita and 31 PS TV windows.

## Host performance experiments

Each comparison used five interleaved repeats in eight configurations. Practice used 4, 8, 12 and 24 extras. Field, City and Under used eight each, and Volcano used 24. Each process ran two 3,600-frame rounds. Only the second half of each round contributed timing samples. The table gives pooled simulation time in **microseconds** for 144,000 frames per row. Each pair is a separate experiment. Host timing does not predict console FPS.

| Pair | Version | Median | p95 | p99 | Worst |
| --- | --- | ---: | ---: | ---: | ---: |
| Path heap and portals | Before | 380.9 | 1,549.7 | 2,598.5 | 6,616.8 |
| Path heap and portals | After | 378.0 | 1,231.8 | 1,759.0 | 5,832.9 |
| Path work including load-time reachability | Before | 399.1 | 1,653.4 | 2,727.4 | 8,709.9 |
| Path work including load-time reachability | After | 393.6 | 1,131.6 | 1,756.1 | 8,066.0 |
| Swept collision boxes | Before | 398.8 | 1,164.0 | 1,787.0 | 7,902.3 |
| Swept collision boxes | After | 395.1 | 1,137.9 | 1,793.0 | 7,197.9 |

**Paths.** Specializing the original heap and reusing portal widths cut the median of the eight scene-level path cost ratios by 38.39%. Every paired repeat improved. The removal order matched across 4,452,891 entries in Practice and 113,852 in bounded campaign samples.

**Loading.** One directed walk follows every outgoing portal from a connected sector. A request from the visited set to a sector outside it is impossible even before applying restrictions on actor size and doors. Incomplete input keeps the regular solver in charge. The temporary pointer queue lasts only during construction. In 83,872 comparison requests there were 1,938 predictions, 1,933 confirmed failures and five cancellations, with no successful route contradicted. The combined path change reduced median scene-level path cost by 44.73% and simulation cost by 8.88%. Early failures can change retry timing. Bounded campaign tests cannot establish full mission parity.

**Sight and collision.** The sight walk preserved 518,157 ordered rays. Recorded results matched for 518,914 ray, 307,843 axis-aligned box and 173,100 oriented box casts in five Practice cases and 15 campaign windows. Swept-box math passed another 400,000 comparisons. The median scene-level simulation gain from the box change alone was 0.73%, with gains in 25 of 40 repeats and a regression on Field. Inspect heavy scenes on both consoles before crediting it with a device gain.

## Validation and gaps

The host completed 126 two-round cases per team across all 14 maps. The 252 cases include counts from four to 24, two damaged assets, zero-credit starts, map markers and radio calls. They check orders, movement, economy, repairs and server state. A purchased vehicle and a moving driver can pass while the other team goes unchallenged.

A separate diagnostic build used the same director and sampled the engine's cumulative rounds-fired counter with a bot in both the driver and firing roles. Across 24 rounds on Practice, City and Field **zero of 60 driver and vehicle pairs fired**. One Practice driver stayed within eight game units of the friendly harvester for 166 consecutive half-second samples. The refinery guard repeated its approach at the same wall in both eight-bot rounds. These are regression cases for the next build. Dev556 should stay internal.

The strict host suite passed 2,537 tests across 466 modules. Separate runs passed 84 ASan/UBSan and five TSan probes. Script tests exercised all 1,718 factories and 2,393 save fields, recorded commands for 78 JFW handlers, and covered 256 randomized dialogue checks, 40 visibility packets, 5,728 incomplete inputs, 20 archive cases and a million numeric conversions. Fixture results cover the exercised commands and data. Visual review, network delivery, suspend and long play remain separate gates.

The ARM link check first caught two missing sound creation callbacks. After correction it verified all 1,718 factories and 41,175 callback slots. The canonical package reused the pinned dev318 legacy host validation log. Current host and sanitizer results above were obtained independently. All 996 staging patches applied with zero fuzz. The package passed 19 identity checks and the title-only Vita3K installation passed seven file checks. Vita3K was left closed. The VPK contains the reusable 1,386-program shader pack and no retail game data or fonts.

| Artifact | SHA-256 |
| --- | --- |
| ARM ELF | `e71f71c23e4f129ba8cf19e1d39a0b9845cbffdd949ab2cda3718a54a90e6c90` |
| SELF | `c4835f074eba370d29c1bc871c5bf0f38bb3d4ac3648e95af0f9ff3f54ed227d` |
| VPK · 7,030,505 bytes | `f4b561e1171b9a3b0c42378b522305f4e1d458f6450fce9a0a149d9c9168c8fd` |
| Shader pack | `1d20b9cfa160b77377b5e8c516c57cbdd7f90e6df9bfce8952be982780450903` |
| Patch registry | `10014fb326eaa41338cdc3bf9244ee99b4b2c224abf7337dd38b8b2339b2b536` |
| Host matrix executable | `4162a3d135e033f8a73a88999a37d72e425d62a66b876c55cb42ab9efa85753b` |

Use the [matrix instructions](DEV555_SHARED_BOTS.md) for a local run with the original game data. The [script inventory](TT_PATCH_INTEGRATION.md#repeat-the-inventory) includes the reference version and a reproducible name check.

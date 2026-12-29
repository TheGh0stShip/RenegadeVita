# EVA audio, vertex layouts and campaign checks

**December 29, 2026 · A3.5-dev513 · Internal alpha player build**

## Leaving EVA

The [original menu](../staging/commando/gamemenu.cpp) changed back to the mission playlist and resumed its sounds even after the player committed to leaving the game. Pausing a sound releases its playback handle. Resuming it allocates a handle and seeks back to the saved position. Quitting immediately tears down those sounds.

The [menu handoff](../port/patches/wwaudio-eva-quit.patch) flushes the secondary playlist first. It selects the primary page with the voices still paused only when the solo mission is suspended, EVA is active, the normal exit has been requested and no terminal dialog, reload or replay is pending. The original level shutdown stops and releases the voices. Resume, Practice, multiplayer and other dialogs keep the original page transition. The [runtime](../port/platform/vita/a31_vita_runtime.cpp) records page, entries, playing and paused counts once after leaving EVA. This gives a direct check on the handoff. The two silent blocks at the end of [dev512 M07](DEV512_ANIMATION_AND_EVACUATION.md#m07-on-playstation-tv) motivated the investigation. Their cause is still unknown.

- The [focused test](../tools/test_eva_audio_handoff.py) runs the staged methods with modeled sound handles under ASan and UBSan. It covers 14 cases with and without the tutorial demo define, plus a missing audio instance. Three deliberate faults failed as expected. They forced playback on Quit, omitted the reload guard and disposed of the primary playlist prematurely.
- The [linked host probe](../tools/host_a30_definitions/audio_release_probe.h) checks both 3D sound classes in the actual WWAudio scene. Resume returned the same voice with nonzero mixed samples. Quit preserved its paused state with zero active samples. The normal page push, flush and pop left no playlist entry or active sample.

## Vertex layout comparisons

Dev512’s first 120 M11 frames on PSTV requested 25,855 vertex program patches and created three new vertex links. Most requests reuse a previous link. The [VitaGL patch](../port/renderer/vita/dependency-patches/vitagl-ffp-program-set.patch) keeps the previous hash and verifies all eight attribute bytes and all four stream bytes per input in place. Fixed-size copies respect the SDK’s two-byte alignment. Neither the hash table nor its memory budget grew.

The [test](../tools/vitagl_ffp_prewarm_test.c) covers zero inputs with null pointers, halfword alignment, every input count, a mutation of each byte with the hash bypassed, cache resets and patcher failure. All 20 shader tests passed. The compiled ARM object matched the copy in the archive. Its disassembly had no memcmp call.

Each host sample averaged four batches of 25,855 synthetic hits. The prior and candidate functions alternated order for eight warm-ups and 101 measured pairs. Every lookup had to return the expected program. The count comes from M11. The layouts and their order are synthetic. Times are median / p95 / p99 / worst in µs per batch.

| Layouts | Dev512 | Dev513 |
| --- | ---: | ---: |
| 12, clustered | 240.457 / 245.024 / 249.591 / 257.964 | 180.762 / 185.757 / 189.095 / 191.900 |
| 12, shuffled | 315.558 / 324.195 / 327.148 / 329.525 | 223.957 / 230.084 / 232.264 / 233.392 |
| 32, shuffled | 334.413 / 342.708 / 345.858 / 346.123 | 233.622 / 241.522 / 247.962 / 248.192 |
| 12, differing only in an interior offset | 221.367 / 227.944 / 230.030 / 231.724 | 194.097 / 200.417 / 203.090 / 203.285 |

The full comparison won all 101 pairs in each workload. A partial hash made the last workload more than three times slower and was rejected. A library comparison introduced extra ARM calls and was also discarded. The host timing cannot establish a frame-rate gain on hardware.

**M03 collision traversal.** Two alternatives matched all 828 static ray records per replay. Six replays of each variant used the same 60 visible frames. Median host batch times per 30 frames were 1,478.95 µs for the existing traversal, 1,486.89 µs for the tail alternative and 1,500.27 µs for the child-first alternative. Neither changed the game code.

## Why the two M07 trials ended

These are the three [dev512 continuous assisted trials](DEV512_ANIMATION_AND_EVACUATION.md#host-campaign-evidence). The different losses fit the [released mission rules](../staging/scripts/Mission07.cpp). There is no basis here to relax them.

- At 16 ms, 702 had credit at 2,511.35 seconds. The second loss warning came at 2,535.60. Departure dialogue began 80 ms later. Failure arrived at 2,536.58, before 701. The controller schedules failure after one second and ignores it only after 701 is complete. Starting the dialogue does not grant 701.
- At 33 ms, the next objective, 703, appeared at 2,249.06. Departure credited 701 at 2,252.03 and 709 at 2,253.02. This agrees with the three-second departure timer and the later teammate credit.
- At 50 ms, Sydney had 40 health and no shield in her last sample before death. The route failed at 2,047.11 with the player alive. The script requests failure one second after losing Sydney.

## Petra Canyon and the two troop drops

The [M08 script](../staging/scripts/mission08.cpp) sends event 8043 to object 100356. The supplied level has no such instance. Zone 109604 owns the move script with parameter 2. Five archived assisted host saves show the zone’s entry flag changing from zero to one while its actor ID stays zero. Sakura’s saved path changed from 100774 to 100780 and stayed there in the three subsequent saves. That is the initial sequence. The second sequence would use 100795 and 100800. A comparison with the retail executable is still needed before changing the receiver.

The installed level binds the powerup and innate-control scripts to 100246. Neither level file contains the prison controller. The two drop sequences themselves attach the scripts that send event 8008 to that controller. The controller would start a drop after every second matching report. Direct invocation proved the two clips animate in dev512. It did not prove a normal campaign route starts them. No new trigger was added.

## The remaining 143 asset checks

The [13-map inventory](campaign/DEV502_ASSET_CORPUS.md) deliberately includes declarations in displaced files. We matched all 143 remaining dev512 failures to their source files and map scope. The denominator remains 293,760 checks.

| Failures | Explanation |
| ---: | --- |
| 104 | Eight names appear in four lower-priority files in `always.dat`. The selected `Always2.dat` files replace those versions and omit the exact names. These checks repeat on all 13 maps. |
| 24 | Two shared animations require the `V_COMMANCHE` hierarchy. Only M03 supplies it. Both register in M03 and fail on the other 12 maps. |
| 13 | The shared `VA_NLT_LOITER` clip refers to the absent `V_NOD_TANK` hierarchy. |
| 2 | The M01 supply drop and M03 introductory transport clips each name a hierarchy absent from the mounted files. |

The shared controls contain five references to the first loiter clip. The M03 intro control references the transport clip. This file scan does not establish which controls run. These are unresolved checks, with no forced aliases or changes to retail archive order.

## Build verification

The final host executable ran M03 through M11 in separate sessions, each with 600 frames, a save and 600 more frames in a fresh process. All nine runs passed the state, signal, observer, player and teardown checks. The focused suite ran 509 cases in 82 modules with one skip. The general suite ran 1,423 cases in 188 modules with 17 skips. The selections shared 21 modules. Two initial test modules looked for a missing default executable. Both passed with the linked runtime, followed by the full rerun.

The canonical build reused the historical dev318 integration log alongside the fresh checks above. It ran 606 cases with one skip, then passing groups of 5, 32, 1 and 1. All 915 patch hashes matched. The ARM script audit reported 1,637 factories, 38 owner initializers and 40,925 dispatch slots. Development checkpoints were off. The package passed 19 identity checks. All 18 manifest hashes and all seven installed Vita3K files matched. Vita3K stayed closed. The VPK contains 6,778,248 bytes. Public downloads have not changed.

| Artifact | SHA-256 |
| --- | --- |
| VPK | `b0c3f59dd350aea50dfc41d8c4185c22df4cc2394aaba8699b3b4f613718b221` |
| ARM ELF | `0e011e41e7f886e8c8c902f629554d736bcb5a1731648f0496fdd2242365f74a` |
| SELF | `ee41d59b7422ed71c2cc3bdcbf362acd832c2a4ca7ae4d4dde872c28b5abb920` |
| Diagnostics | `6f6cc6ef5a5b45c4dbc587440adc8ea41b72b55d71a9eb17f60735ff231347b2` |
| Host runtime | `b192968b523685a2512340950cc767960365a0e9d04c01eb0f5018792155e55c` |
| Patch registry | `d05650fbb6368d904b7c1c6eb1e5d371097f61e6496467637d512aea1ae785e0` |

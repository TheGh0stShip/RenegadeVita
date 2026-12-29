# Petra Canyon, the airstrip and material lighting

**December 29, 2026 · A3.5-dev514 · Internal alpha**

Two mission scripts used object IDs absent from the supplied levels. The corrections keep the original object if it exists and fall back to the single owner present in the retail map. They leave each original observer, conversation, objective, movement path and save layout in charge. The evidence supports the authored behavior. A comparison with the original PC executable is still open.

## M08 escort

The [original spawn and movement scripts](../staging/scripts/mission08.cpp) activate spawner 100773 at zone 100349. The spawned actor is the friendly helicopter named by the `M08_Sakura` observer. Its saved definition 3831 resolves to `Nod_Comanche` in the retail definitions. Movement zone 109604 is the sole owner of `M08_Move_Sakura`, with parameter 2. The released source registers the actor at absent object 100356. The [repair](../port/patches/scripts-m08-petra-escort.patch) delivers the registration to the existing zone.

We ran 12 pairs from the start of M08 using [the same route](../tools/campaign_pilot/M08.route) at 16, 33 and 50 ms per simulation step. Each run ended at one of four checkpoints. These assisted trials restored health and armor and could grant items. None teleported or skipped a route goal. The actor ID stored in the zone was zero before the correction. Afterward, the zone stored the live helicopter ID in all 12 snapshots, including the three before entry.

| Route checkpoint | Actual action before | Actual action after |
| --- | ---: | ---: |
| 9 · approaching the zone | 100774 | 100774 |
| 10 · entered | 100780 | 100795 |
| 12 · farther down the canyon | 100780 | 100800 |
| 16 · research facility | 100780 | 100800 |

The measurements match at all three steps. We matched each observer to its owning game object and read the active [action parameters](../staging/combat/action.cpp) from that same object. The script’s saved current patrol still reads 100780 while the helicopter is in transit on 100795. The script updates its patrol to 100800 when the transit action completes. Looking at that script field alone misses the movement.

**Reload boundary.** The new host loaded six checkpoint 9 saves into separate processes and continued through 100361. Each of the three new saves reached patrol 100800. Three earlier saves made after spawn preserved the missing registration and stayed on the earlier script patrol. Existing saves are not rewritten. Starting before the escort spawns is required to receive the corrected registration.

A neutral host reload of the 50 ms checkpoint 10 at 33 ms per step matched state. The [sampled observer](../port/platform/vita/a31_vita_runtime.cpp) reported actor 1500000323 on path 100795 at frames 0, 120 and 240, then path 100800 at 360. Its position changed across all four samples. The player remained alive at frame 450. In the 16 ms fixture the stationary player died at frame 213. This is separate from the two M08 troop drops, whose ordinary activation remains unverified.

## M10 airstrip

The level binds `M10_Airstrip` to 1154061, definition 491530018. The [two briefing zones and power controller](../port/patches/scripts-m10-airstrip-briefing.patch) previously looked up absent object 1153934. The original health check now sees the building. A destroyed object at the earlier address never redirects to a live replacement. Both conversations register their monitor before startup. Only the completion handler for 100036 requests secondary objective 1010. Failure to create that conversation follows the existing failure callback. No new objective is granted on destruction alone.

| Authored zone | Conversation | Observed result |
| --- | --- | --- |
| 2016253 | M10CON036 | One remark, then one pending objective 1010. Its script targets marker 2007450. |
| 2016252 | M10CON038 | Two remarks, no additional objective |

**Controlled original-engine comparison.** At frames 600 and 950 the probe placed the player at each zone center, called the original zone update, restored the position and updated the zone again. It repeated both visits at frames 1,300 and 1,400. Both visit orders showed one player inside and zero after leaving on each visit. Before the patch neither conversation ran and neither save contained 1010. Afterward each conversation ran once. The objective appeared at frame 654 or 1,004 according to visit order. Both final saves contained exactly one pending secondary row. Both reloaded in a fresh process with all four objectives intact and full player health through 600 neutral frames.

**Campaign routes.** All four assisted chains below also produced pending 1010 while the player crossed the base on the [unchanged M10 route](../tools/campaign_pilot/M10.route). Two additional runs included both zone locations and waited explicitly for 1010. Both finished M10 without teleports, skipped goals or a restart. They restored 5,156 and 4,966 points at 33 and 50 ms respectively. The controlled comparison establishes the specific conversation sequence. Ordinary player traversal on hardware still needs review.

**Power.** In two more pairs on the unchanged route, the power objective reached accomplished status in both versions. We decoded the original [building state](../staging/combat/building.cpp) by instance ID. At 33 and 50 ms, the pre-fix airstrip still had power while the other four targeted buildings were off. The corrected airstrip had power before shutdown and no power afterward. Its independent destruction objective remained pending.

## Assisted host campaign

| Start through end | Step | Wins | Handoffs | Retries | Restored points |
| --- | ---: | ---: | ---: | --- | ---: |
| M13, M01–M11 | 33 ms | 12 | 11 | None | 48,508 |
| M03–M11 | 33 ms | 9 | 8 | One in M06, two in M07 | 46,854 |
| M08–M11 | 16 ms | 4 | 3 | One in M11 after losing Sydney | 37,048 |
| M08–M11 | 50 ms | 4 | 3 | None | 22,397 |

**The full route finished in a single process with no retries.** All 12 missions reported victory and all 11 transitions invoked the original end-of-mission code. Ten carried all 24 tracked items. [M08 resets the inventory](../staging/scripts/mission08.cpp#L298) by design. Its narrower check saw one matching item before assistance replenished the inventory. The M11 score dialog and return to the main menu succeeded. The host skipped all 36 movie requests, including the finale, because its decoder was unavailable.

All four runs reached the final score screen. Totals include failed attempts. The runner reported zero teleports and zero skipped route goals. M04 and M09 in the full run ended before their final listed steps, at 63 of 64 and 67 of 68 respectively. Player and vehicle protection, restored health and armor, equipment, supplies and key grants were active. The simulation step is independent of display speed. These results establish assisted progression only.

### Strict checkpoint discrepancies

All nine separate M03–M11 baseline checks passed 600 frames, a save, then 600 frames in a fresh process. These used the final host with scene preparation and 24 MiB sound read-ahead.

Five additional assisted saves failed strict inventory comparison. The three M08 checks were at 33 ms, goals 10, 12 and 16. The M10 checks were at goal 16, at 33 and 50 ms. Both M10 checks matched all 17 objectives. In each case the first inventory difference follows the original loader’s conversion of a legacy empty value to the item’s default quantity. The comparator reports only the first difference.

Across five M08 input files, including the two matching 16 and 50 ms inputs, all 24 inventory rows and the selection matched their own pre-save records on disk. The 33 ms goal 10 snapshot contains two rows eligible for that conversion. We retained the strict failures. The movement route and the strict neutral reload are separate checks.

## Renderer measurements

The [Vita renderer](../port/renderer/vita/ww3d_vita_renderer.cpp) omits black directional lights from a draw’s temporary light list when the base is positive and diffuse is white. It omits the full list if the base is already saturated and all contributions are nonnegative. The original ordering of retained lights is unchanged. Batches under 32 vertices, per-vertex sources and unsupported or nonfinite inputs keep the original path. Cached materials are never edited.

The [dispatcher test](../tools/host_vita_kernels_test.cpp) compared 5,850 cases bit for bit across one to four lights, all masks, five vertex counts, identity, nonidentity and singular transforms and 13 input variants. Another 40,000 adversarial host cases matched, with 16,791 reduced lists and 7,288 fully eliminated lists. The standalone ARM renderer object grew by 300 bytes of code. Static data and BSS were unchanged.

The replay used two overlapping subsets of a 120-frame M11 host capture. Each pair compared the same input packets and output bytes with the previous kernel. Five warm-ups preceded 101 alternating pairs. The host model used flush-to-zero and disabled contraction. Values below are median / p95 / p99 / worst in microseconds per frame of lighting work. These results cover the kernel only. The broader sample includes potentially cached draws.

| M11 packets | Before | After | Four-lane light evaluations avoided |
| --- | --- | --- | ---: |
| 3,166 with changing transforms | 43.377 / 44.225 / 44.938 / 45.207 | 39.885 / 40.720 / 41.189 / 41.458 | 66,270 of 286,750 |
| 9,682 in the wider set | 69.527 / 71.100 / 71.757 / 124.637 | 63.926 / 65.160 / 67.157 / 119.354 | 94,224 of 450,616 |

The filter remains in this candidate for hardware assessment. Neither host timing nor identical output from the model establishes a native frame-rate gain or visual acceptance.

## Verification

The [M08 tests](../tools/test_m08_petra_escort.py) and [M10 tests](../tools/test_m10_airstrip.py) check the independent retail bindings, ordered patch replay and staged C++ callbacks under ASan and UBSan. Eight deliberate failures were detected, including missing registration, overriding the earlier map, selecting a stale route, missing power delivery, substituting a live building for a destroyed one and registering the conversation monitor too late.

The host suite passed all 449 executable modules, including 174 sanitizer modules. It ran 2,412 cases with 20 skips. Three command-line modules were outside that selection. The native-only escort log was added afterward and separately compiled for ARM and exercised in the host comparison above. The canonical build uses the retained dev318 integration log alongside the fresh tests.

| Read-only input | SHA-256 |
| --- | --- |
| M08.mix | `b95c738add5ce7887ec386d839838d595986a05c2f5240b90fe2cebaa7075429` |
| M10.mix | `c9bdaa94686f29a69a16c148671c7a6c05c617f61694fb4aec01185e4c3720ec` |
| always.dbs | `4ba605de546505f42c7db04be64cfdd46251511fe1318d6f2fd343204575ff1b` |
| Host runtime | `a9db0eecdf2b3298eb9931627a9f0922a44c9fd1a0025928be993e4f7b5f1ebb` |

## ARM package and installation

The player build has development checkpoint launch disabled. It passed 19 identity checks. We verified the 18 manifest entries, all 917 patch hashes, zero upstream modifications, the matching staging report and the ARM executable. The package contained seven application files and no retail content. All seven installed files in Vita3K matched. The emulator stayed closed. The build registered 1,637 script factories. Link warnings about wchar_t size remain visible in the build log.

| Artifact | SHA-256 |
| --- | --- |
| VPK · 6,778,336 bytes | `07f894e51a464c4404105bb409d85f2e88a02378b01016061d61dd50831b62d6` |
| Packaged executable | `457aed464232f6812401c4d12bb1b576b52dfdda2b155f31fbecb436e1a2fd0b` |
| ARM ELF | `5c8cc44c51482c80d33a5ac06cc1c8b60e2c0cec181891ccb24dc7d8626497b8` |
| Diagnostics | `406a9401a64149fb423b0349e8b2b33957908cf1e9e203e9e51f5ca5703b04d3` |
| Patch inventory | `f8567b796a713344815b9c86fb2dbe704a89450ac5d83b4614a88c4abf949f54` |

The [12-hour report](2026-12-29_1139_CST_STATUS.md) closes before the first dev514 console test. Public downloads remain unchanged.

## PlayStation TV after the cutoff

**M10 · December 29, 11:40–11:43 a.m. CST.** The player build ran both intro movies without a dropped frame. We loaded slot 2 from the controlled host test in which both zones had already fired. Select and Down opened the original EVA objectives. It showed two rows. Focus moved from primary 1003 to secondary 1010, both pending. Both rows had nonempty labels and status text. The focused descriptions matched their translations. This was a log check without visual review. This verifies menu navigation and a saved objective on hardware. The console did not activate the briefing zones during this trial.

Circle returned the primary sound page with 166 entries playing and none paused. This was the last line in all three log copies. The next confirmation of resumed play never appeared during the 16-second wait. The [runtime](../port/platform/vita/a31_vita_runtime.cpp#L3804) samples the audio state before it updates input and reports gameplay Resume. The evidence leaves the cause open. We stopped without sending further input. The test produced no verified gameplay Resume or normal Quit, and the old dev469 frame file was excluded. Through frame 360, the mixer reported 4,849 writes, no failures and no silent blocks.

All eight inputs were released. The original executable, all 23 tracked files and absence of temporary flags were verified at idle. Private log SHA-256 `5259f77a706e597271bf25c152f991013e84f9df58121996d0e626304cc9411b`.

**M08 · December 29, 11:44–11:47 a.m. CST.** The player build loaded the assisted 50 ms checkpoint 10 save through the original menu. This save starts with the helicopter in transit. The same active vehicle, ID 1500000323, changed position at each sample. At frames 120, 240, 360 and 480 its active path was 100795. By frame 600 it was following 100800. This establishes the transition on PSTV from the prepared save. The console did not test the initial trigger. The separate troop drops and visual appearance remain open.

All 707 frame records matched the mission, executable label and slot. The camera and player remained still. Seven of the first 119 intervals exceeded 33.333 ms. None of the remaining 587 did. Median, p95, p99 and worst across all 706 intervals were 19.058, 23.258, 33.317 and 36.350 ms. The average was 51.17 FPS. The save differs from earlier M08 opening checks, so this is an isolated observation.

Both intros completed with zero recorded drops. All 140 primary entries stayed paused on EVA Quit. The mixer recorded 5,809 writes, two recoveries, no failed writes and zero silent blocks. Audio quality still needs listening review. The player exited cleanly. All 14 inputs were released and the original executable and 23 tracked files verified at idle. Private log SHA-256 `2411e99b336c2dd4b34dba8676f27c52453254396d88392878141aa905701079`.

## Matched M11 and M03 openings

**December 29, 11:49–11:56 a.m. CST.** The fixtures and all 120 player and camera positions matched the corresponding dev513 openings. Each sample starts at frame 1 and measures 119 consecutive intervals. Both missed the interim goal of at least 95% within 33.333 ms.

| Map | Median / p95 / p99 / worst in ms | Late on dev513 | Late on dev514 | Total frames | Mixer writes | Paused on Quit |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| M11 | 30.740 / 35.447 / 37.963 / 38.166 | 21 | 26 | 202 | 5,062 | 143 of 143 |
| M03 | 21.658 / 39.999 / 47.373 / 49.368 | 14 | 11 | 255 | 5,341 | 277 of 277 |

M11 received 650 ms of forward input after the stationary sample. The position changed over 20 intervals ending at frames 163–182. The path covered 4.109 metres and averaged 29.53 FPS. Eleven intervals were late. Median, p95, p99 and worst were 33.492, 37.656, 41.665 and 42.667 ms. [Dev512](DEV512_ANIMATION_AND_EVACUATION.md#matched-pstv-openings) averaged 31.84 FPS with five of 22 moving intervals late. M03 remained still because the movement check arrived too late. These brief tests leave sustained movement performance and the effect of the lighting change open.

Both sessions exited through EVA with no reported mixer failures, recoveries or silent blocks. M11 dropped one intro frame. M03 dropped none. The original executable and all 23 files verified at idle after each session. All inputs were released.

| Private session log | SHA-256 |
| --- | --- |
| M11 | `69fad006d3ae704cd978ec307a3b2e07ef16d6e8bb3f8c1360ccb62857079555` |
| M03 | `cb68fa770a243864730603959ecb1064c0635fb7700965986c3719e1310b894c` |

The [12-hour report through 12:06 p.m. CST](2026-12-29_1206_CST_STATUS.md) includes all four dev514 sessions.

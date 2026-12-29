# Renegade Vita · 12-hour engineering report

**December 29, 2026 · 01:13–13:13 CST (UTC−6) · [Main through ea1f21af](https://github.com/TheGh0stShip/RenegadeVita/compare/1341e3e6...ea1f21af)**

**A3.5-dev516 is an internal alpha.** The original engine finished the campaign with assistance on the host. No unassisted automated attempt on M03–M11 won. The latest collision optimization saved CPU time in host tests. The matched M11 walk on PlayStation TV was slower. A complete campaign on a single handheld build remains the central beta requirement.

| Delivered or measured | Result in the window |
| --- | --- |
| Native builds | 15 internal packages, dev502–516. All 285 package identity checks passed. |
| GitHub | 33 commits on main, all verified as authored and committed by TheGh0stShip. Fifteen changed port code, two changed tooling and reports, and 16 changed documentation alone. |
| Physical testing | 111 launches across nine maps. 101 clean exits and 10 guarded stops. The handheld ran M03. PSTV ran M03–M11. |
| Player-facing changes | Mission guidance and credit, facial and vehicle animation, positional sound, EVA Quit and Resume, inventory restoration and shorter startup preparation. |
| Public downloads and video | [Dev419 and the dev433 prerelease](../README.md) remain available. The site still shows [dev483 M02 with sound](DEV483_PSTV_VIDEO.md). No new public build or recording shipped. |

## What changed in each build

Times are local package verification times. The last column counts clean exits from physical sessions launched in the window. Some started from prepared checkpoints. A clean exit does not imply a mission win.

| Build | CST | Implementation and results | Clean exits |
| --- | --- | --- | ---: |
| [502](DEV502_SCENE_LOADING.md) | 01:54 | Recovered two particle definitions and a transport animation. Reduced repeated sampler changes. [Tested all nine later maps on PSTV](DEV502_CAMPAIGN_TIMING.md). | 11 |
| [503](DEV503_ENGINE.md) | 03:00 | Reduced repeated shader, collision ray and audio sample lookups. Prepared campaign decals earlier. | 8 |
| [504](DEV504_ENGINE.md) | 03:40 | Prepared directly requested decals, reduced weather traversal and restored positional audio after loading. | 11 |
| [505](DEV505_ENGINE.md) | 04:27 | Avoided repeated scene detail calculations and corrected guidance. [PSTV captures](DEV505_HARDWARE.md) verified three radar positions. | 12 |
| [506](DEV506_ENGINE.md) | 05:31 | Revised lighting and mixer startup. Guarded late M11 callbacks. A weather change slowed M04. [PSTV played the ending](DEV506_HARDWARE.md) from a late save. | 8 |
| [507](DEV507_ENGINE.md) | 06:17 | Reverted the M04 regression. Corrected mixer startup order, reused unchanged attachment poses and fixed M11 defeat presentation. | 6 |
| [508](DEV508_PLAYER.md) | 06:55 | Restored stereo direction and distance fades. Switched console testing to the normal menus with development checkpoint launch disabled. | 6 |
| [509](DEV509_FRAME_PACING.md) | 07:29 | Reused dialogue lookups, reduced decoded audio cache scans and measured mixer misses. | 5 |
| [510](DEV510_LOADING.md) | 08:06 | Streamed archive checks, deferred contact normal calculations and kept the mixer running during header reads. | 5 |
| [511](DEV511_WEATHER_AND_RENDERING.md) | 08:51 | Reused strings across reloads, restored decal materials and reduced repeated weather, texture and graphics memory checks. | 10 |
| [512](DEV512_ANIMATION_AND_EVACUATION.md) | 10:13 | Restored facial and transport animation, corrected M07 boarding, shortened audio locks and repaired a missing host loading-screen link. | 4 |
| [513](DEV513_EVA_AUDIO_AND_RENDERING.md) | 10:58 | Kept mission sounds paused during EVA Quit, preserved Resume and removed extra vertex layout copies. | 3 |
| [514](DEV514_PETRA_AND_AIRSTRIP.md) | 11:37 | Reconnected the M08 escort, restored M10 briefings, objective 1010 and airstrip shutdown, and reduced lighting work. | 3 |
| [515](DEV515_PETRA_AND_SOUND.md) | 12:17 | Corrected three Petra Canyon sequences and re-entry, preserved ambiguous inventory slots in new saves and reduced speech planning and queue work. Confirmed M10 Resume on PSTV. | 5 |
| [516](DEV516_DENSE_GRID.md) | 13:05 | Kept collision candidates in original order while scanning crowded cells more efficiently. Passed 674,744 ordered comparisons. First PSTV walk exited cleanly. | 1 |

Dev501 had already been packaged at 01:09. Its three launches inside the window also exited cleanly. The resulting total is 101. A fourth dev501 session started before the window and is excluded.

The 254 changed paths include 54 under the port, 56 under staged source, 86 under tools, 54 under reports and four elsewhere. Port changes span 30 source patches, 15 platform files, five renderer files, three audio files and one compatibility file. Staging repeats some source changes. Of the 86 tool paths, 75 contain “test” or “probe”. **The campaign pilot and its routes were unchanged.** File counts do not measure hours spent.

## Campaign and player experience

The [dev516 host run](DEV516_DENSE_GRID.md#correctness-and-regression-checks) won M13 and M01–M11, completed all 11 inventory handoffs and returned to the menu. The 33 ms route used protection, equipment and key grants, and restored **45,341 health and armor points**. It reported no retries, teleports or skipped goals. The host skipped 36 movie requests. M08 used a narrower inventory check for its authored reset. All 9,553 pilot lines matched dev515.

**Unassisted automation won 0 of 27 separate trials** at 16, 33 and 50 ms. There were 23 deaths, three M07 mission failures and one M03 timeout. All 8,254 pilot lines matched dev515. These failures identify gaps in the evidence for ordinary play. They do not prove that a human player is unable to finish a mission.

| Map | Launches | Clean | Evidence and unfinished work |
| --- | ---: | ---: | --- |
| M03 | 18 | 16 | Measured beach movement on both devices. Sustained play and opening hitches need follow-up. |
| M04 | 15 | 15 | Verified the corrected rally marker. Removed a weather regression. Recheck rain during entry, rescue and retry. |
| M05 | 3 | 3 | Gunner’s face advanced 321 times on the assisted host route, previously zero. Verify speech timing and extraction on hardware. |
| M06 | 10 | 10 | Checked bonus accounting and fifth-floor effects. Verify alternate escort routes and the visible collapse. |
| M07 | 8 | 7 | Nine paired replays kept 44 genuine boarding events and removed nine false ones. PSTV reached pending objective 703. Verify recruitment, losses and final evacuation credit. |
| M08 | 10 | 8 | PSTV showed a patrol change and loaded a mid-flight save. Three host saves continued correctly. Verify ordinary Petra entry, the two prison drops and Raveshaw transitions. See the separate prison exit test below. |
| M09 | 10 | 10 | Checked escort and rendezvous credit. Verify ordinary keycard and extraction routes, including escort loss and retry. |
| M10 | 10 | 8 | [EVA selected 1003 and 1010 and resumed gameplay](DEV515_PETRA_AND_SOUND.md#m10-resume) under both logging configurations. Only the diagnostic run quit cleanly. Verify normal entry and the transition to M11. |
| M11 | 27 | 24 | A late assisted-origin save reached rank 4 and played the ending, dropping 15 of 5,433 decoded frames. Full escort play and longer level-ground movement tests remain open. |

M13, M01 and M02 had host coverage only. All nine M03–M11 baseline saves ran for 600 frames, saved and ran for another 600 frames in fresh processes. The [inventory reader](DEV515_PETRA_AND_SOUND.md#inventory-compatibility) matched 11 of 11 fresh saves, up from five on the same files. Six of eight older saves still differed, one M03, three M08 and two M10. The checks left those files unchanged.

## Hardware accounting

| Device | Launches | Clean exits | Guarded stops | Frames in clean sessions | Retained rows |
| --- | ---: | ---: | ---: | ---: | ---: |
| PS Vita handheld | 7 | 6 | 1 | 2,279 | 2,279 |
| PlayStation TV | 104 | 95 | 9 | 52,282 | 44,299 |
| **Total** | **111** | **101** | **10** | **54,561** | **46,578** |

Of 114 attempts that started in the window, two stopped before installation because another application was active. One dev510 installation rolled back before launch. All 112 installations verified the original executable and tracked files on return to idle, 29 files on the handheld or 23 on PSTV. One additional dev501 M03 run launched at 01:11:45 and finished restoring at 01:16:58. Its 266 frames are excluded. Including this earlier launch, 113 restorations finished during the window.

The guarded stops were two dev502 M11 runs, dev505 M07, handheld dev506 M03, dev511 M03, two dev513 M08 runs, dev514 M10, dev515 M11 and dev515 M10. Some involved player death or delayed observation. Counting them as crashes would be misleading. Three clean runs exceeded the 4,096-row recording limit. Only clean sessions with matching build, map and continuous retained frame numbers count toward the frame totals.

## Performance and tradeoffs

- **Simulation.** Twelve paired host trials per map measured median game-thread CPU reductions of 19.38% on M11, 3.92% on M03 and 2.02% on M10. The new grid used up to an estimated 51,808 extra bytes on ARM before allocator overhead. The sanitizer fixture caught all six deliberate faults.
- **PSTV movement.** With the same save, camera and 1,250 ms forward input, [dev515](DEV515_PETRA_AND_SOUND.md#longer-m11-walks) and [dev516](DEV516_DENSE_GRID.md#playstation-tv) both missed 12 of 119 opening intervals. In movement the mean fell from **32.70 to 31.07 FPS**. Late intervals rose from 11 of 54 to 14 of 51. Both paths included a descent and ended about a quarter metre apart. One short pair cannot establish a sustained change.
- **Frame pacing.** The interim target allows at most 5% of intervals above 33.333 ms. On the separate short-input series, dev515 missed 13 of 119 opening intervals on M03 and 24 of 119 on M11. The short M11 walk averaged 31.84, 29.53 and 28.41 FPS on dev512, dev514 and dev515 respectively. These trials use different input from the longer walk above.
- **Storage and memory.** In dev510, median visible preparation on PSTV fell from 951 to 600 ms at startup and 934 to 600 ms on return. These measurements exclude level loading. Tracked string storage stabilized across M11 restarts. Sampled live heap still grew 99,584 bytes between sessions 5 and 45.
- **Rendering and sound.** Handheld M03 sampler writes fell from 35,296 to four, while the worst frame rose from 49.37 to 50.03 ms. All 909 paired host speech scans agreed on state and queue order. M11 median scan time fell from 83.769 to 66.569 µs. Worst M03 and M05 scan times increased. Mixer counters cannot establish audible quality.
- **Rejected changes.** The slower M04 weather change was reverted. Two slower collision experiments and a partial vertex-layout hash stayed out of the build.

## Local work after packaging dev516

Four M08 prisoners were given route identifiers where the original script expected game objects. All 12 releases across three host timings returned an invalid destination. A local change reads the first authored waypoint, walks there and then follows the route. In the instrumented test all 12 reached the entry point and six finished the path. The other six died before finishing. All 24 focused checks and nine baseline reloads passed. The separate prison drop triggers remain unresolved. **This work is outside the dev516 package.**

**After the cutoff** · At 13:14 the assisted campaign with the local change finished M08, then failed in M09 at goal 43 of 68 after losing the escort. The M09 handoff had restored inventory and the escort started with full health. The run attributed Mobius’s death to the player. In separate M09 starts with dev516 and the local change, all 2,189 pilot lines matched across three timings. Both won at 33 and 50 ms and both failed at goal 56 at 16 ms. The difference after playing through M08 remains open. The failed run is excluded from the dev516 results.

## Verification and next priorities

Dev516 passed 451 host modules including 176 sanitizer modules. The runner counted 2,418 cases including 20 skips, with three command-line drivers excluded. The canonical build reused a historical dev318 integration log. Current host and campaign tests were run separately. All 19 package checks, 18 manifest entries and seven installed Vita3K files verified. The emulator remained closed. The ARM linker still reported differing wchar_t sizes.

GitHub’s 33 repository hygiene runs all passed. Of the 33 compile and runtime runs, 21 passed, 10 failed and two were in progress at cutoff. Nine failures were in Python contracts and one in the sanitized host probes. Multiple commits tested the same source. Both dev515 runs passed. The [previous report](https://github.com/TheGh0stShip/RenegadeVita/actions/runs/52589681395) and [dev516 source](https://github.com/TheGh0stShip/RenegadeVita/actions/runs/52593250779) were still running.

1. Isolate the M09 escort failure and verify M08 entry, exits and drops without bypassing failure conditions. Check M06, M07, M09, M10 and M11 through normal progression, loss and retry. Complete the campaign on one handheld build without grants or recovery assistance.
2. Repeat comparable sustained play on both devices. Measure simulation and rendering separately during movement, and investigate M03 spikes, M04 rain, audio gaps and long-session memory. Keep 60 FPS as the target.
3. Determine the player impact of the [143 remaining asset checks among 293,760](DEV513_EVA_AUDIO_AND_RENDERING.md#the-remaining-143-asset-checks) and [19 script bindings among 7,663](campaign/SCRIPT_BINDING_CLOSURE.md). Test older-save compatibility separately.
4. Verify install, upgrade, low storage, recovery, suspend, resume and exit. Review sound and visuals together before replacing the public recording. No new Practice or multiplayer acceptance or verified WSL storage reduction was recorded.

[Beta checklist](campaign/BETA_READINESS.md) · [Performance ledger](PERFORMANCE_HYPOTHESIS_LEDGER.md) · [Retail parity requirements](RETAIL_CONTENT_PARITY_CONTRACT.md) · [Previous snapshot](https://github.com/TheGh0stShip/RenegadeVita/blob/fe771c0d/reports/ENGINEERING_STATUS.md)

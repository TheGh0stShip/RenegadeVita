# Renegade Vita · Engineering status

**December 29, 2026 · 12:44:04 a.m. to 12:44:04 p.m. CST**

**A3.5-dev515 is the latest packaged internal alpha.** The original engine completed all 12 campaign missions in an assisted host run. The physical tests covered M03–M11 on PlayStation TV and M03 on the handheld. The biggest gaps are an ordinary campaign on one handheld build and consistent frame pacing during play. **Beta remains open.**

| Question | Evidence at cutoff |
| --- | --- |
| What reached GitHub? | [33 commits on main](https://github.com/TheGh0stShip/RenegadeVita/compare/a8fa1b94...231025e8), all verified through GitHub as authored and committed by TheGh0stShip. Sixteen touched the port, two changed tools and reports, and 15 changed documentation alone. |
| What ran? | 15 internal ARM packages, dev501–515. All 285 identity checks passed. There were 109 physical launches, 100 clean exits and nine guarded stops. |
| What changed for players? | Repaired mission credit, radar guidance, animation, positional sound, EVA behavior and new-save inventory. Startup preparation shortened on PSTV. Moving performance in the matched M11 test regressed. |
| What is public? | [Dev419 and the dev433 prerelease](../README.md) remain available. The site still uses the [dev483 M02 recording with sound](DEV483_PSTV_VIDEO.md). No replacement recording or new public build shipped. |

## Work by build

Times are local package verification times. Clean exits include prepared checkpoints and separate trials on different builds. They count orderly returns from the game, even if the mission was unfinished.

| Build | CST | What changed | Clean exits |
| --- | --- | --- | ---: |
| [501](DEV501_CAMPAIGN_AUDIO_AND_RENDERING.md) | 01:09 | Bounded long audio streams, deferred hidden EVA previews, repaired M06 and M11 presentation, and integrated [scoring, native texture uploads and movie audio](BETA_TEXTURES_AND_PLAYBACK.md). | 4 |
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
| [515](DEV515_PETRA_AND_SOUND.md) | 12:17 | Corrected three Petra Canyon sequences and re-entry, preserved ambiguous inventory slots in new saves and reduced speech planning and queue work. | 4 |

The 297 changed paths include 72 under the port, 62 under staged source, 102 under tools, 57 under reports and four elsewhere. Of the 72 port paths, 40 were source patches, 18 platform code, eight renderer code, five audio and one compatibility. Staged files can repeat patch changes. Of the 102 tool paths, 88 contain “test” or “probe”. The campaign pilot and its routes were unchanged. Counts cannot establish hours spent on each task. Earlier dialogue and objective work committed at 12:18 a.m. was already present before this window and shipped internally in dev501.

## Campaign evidence

The [dev515 host campaign](DEV515_PETRA_AND_SOUND.md#campaign-and-verification) completed M13 and M01–M11, made all 11 handoffs and returned to the main menu. At a 33 ms simulation step, the runner reported no retries, teleports or route skips. It granted protection, equipment and keys, restored **45,341 health and armor points** and skipped 36 movie requests. M08 used the narrower inventory check for its authored reset.

**Without assistance, zero of 27 separate M03–M11 automated attempts won.** The results were 23 deaths, three M07 failures and one M03 timeout. All 8,254 pilot lines matched a comparison against the previous source. The comparison shows that the automation stopped in the same places. It does not establish whether a human player can finish.

| Map | Launches | Clean | Evidence and remaining check |
| --- | ---: | ---: | --- |
| M03 | 19 | 17 | Recorded beach movement on both devices. Repeat sustained movement and combat. |
| M04 | 15 | 15 | Verified the corrected rally marker. Recheck early rain, rescue, failure and retry. |
| M05 | 3 | 3 | Gunner’s face advanced 321 times on the assisted host route, previously zero. Verify voice timing and extraction on hardware. |
| M06 | 10 | 10 | Repaired bonus accounting and fifth-floor effects. Check alternate escort routes and the visible collapse. |
| M07 | 8 | 7 | Nine paired replays kept 44 real boarding events and removed nine false ones. PSTV reached pending objective 703. Recruitment, losses and final evacuation credit remain open. |
| M08 | 10 | 8 | PSTV showed a patrol change and later loaded a mid-flight save. Three host saves continued correctly. Verify ordinary entry, Petra participants, both separate prison drops and Raveshaw transitions. |
| M09 | 10 | 10 | The escort and rendezvous receive credit before victory. Verify the ordinary keycard and extraction routes. |
| M10 | 8 | 7 | EVA selected objectives 1003 and 1010 on PSTV. The test stopped after audio resumed, before gameplay Resume was confirmed. Test ordinary entry and the transition to M11. |
| M11 | 26 | 23 | A late assisted-origin save reached rank 4 and played the ending. The decoder dropped 15 of 5,433 frames. Full escort play and a longer safe movement comparison remain open. |

M13, M01 and M02 had host campaign coverage only in this period. All nine M03–M11 host baselines completed 600 frames, saved and completed 600 more in a fresh process. The [new inventory reader](DEV515_PETRA_AND_SOUND.md#inventory-compatibility) matched 11 of 11 fresh saves, up from five on the same files. Six of eight older files still differed, one M03, three M08 and two M10. No old save was rewritten.

## Console accounting

| Device | Launches | Clean exits | Guarded stops | Frames in clean sessions | Retained rows |
| --- | ---: | ---: | ---: | ---: | ---: |
| PS Vita handheld | 7 | 6 | 1 | 2,279 | 2,279 |
| PlayStation TV | 102 | 94 | 8 | 51,615 | 43,632 |
| **Total** | **109** | **100** | **9** | **53,894** | **45,911** |

Of 111 attempts, one dev515 preflight stopped before changing anything because another application was active. One dev510 installation rolled back before launch. All 110 installations ended idle after verification of the original executable and tracked files, 29 on handheld or 23 on PSTV. The final restoration completed at 12:43:32 p.m.

The nine guarded stops were two dev502 M11 sessions, dev505 M07, handheld dev506 M03, dev511 M03, two dev513 M08 sessions, dev514 M10 and the [profiled dev515 M11 walk](DEV515_PETRA_AND_SOUND.md#longer-m11-walks). Some stopped because observations arrived late or the player died. These results cannot establish a crash rate. The recorder retains 4,096 rows per session. Three runs exceeded that limit. Only clean sessions with matching candidate and mission records contribute frames above.

## Performance and tradeoffs

| PSTV opening at rest | Dev512 late | Dev513 late | Dev514 late | Dev515 late | Dev515 median / p95 / p99 / worst, ms |
| --- | ---: | ---: | ---: | ---: | --- |
| M03 | 11 | 14 | 11 | 13 | 21.840 / 39.728 / 47.613 / 49.591 |
| M11 | 13 | 21 | 26 | 24 | 30.472 / 35.337 / 36.690 / 37.188 |

Each opening compares the first 119 intervals for a matched player and camera. The interim target allows at most 5% above 33.333 ms. Dev515 missed 37 of 238, the same as dev514. The short M11 walk averaged **31.84 → 29.53 → 28.41 FPS** on dev512, dev514 and dev515. The latest sample was 19 moving intervals over 4.055 metres, with 12 late. Draw counts changed. A longer dev515 walk averaged 32.70 FPS over a different path that descended from the starting area. Neither test establishes sustained gameplay speed.

- **Loading and memory.** Median visible PSTV preparation fell from 951 to 600 ms at startup and 934 to 600 ms on return in dev510. These figures exclude level loading. A single host M03 audio stream fell from 1,871,392 to 475,380 bytes. Across M11 restarts the tracked string storage stabilized, while sampled live heap still grew 99,584 bytes between sessions 5 and 45.
- **Rendering and audio.** On handheld M03, sampler writes fell from 35,296 to four, while the worst frame rose from 49.37 to 50.03 ms. All 909 paired host speech scans agreed on state and queue order. M11 median scan time fell from 83.769 to 66.569 µs. Worst M03 and M05 scan times increased. Mixer counters cannot prove audible quality.
- **Rejected changes.** The slower M04 weather change was removed. Two slower collision experiments and a partial vertex-layout hash stayed out of the build.

## Local work and verification

The uncommitted **dev516** prototype keeps a compact copy of collision bounds in crowded grid cells. It preserves original linked-list traversal order and falls back to that list when storage is unavailable. Review identified a sparse case after removals. The revision compacts and shrinks the copied rows. Allocation failure, heavy removal and restored bounds still need targeted tests.

Ten paired host probes across M03–M11 produced **674,744 matching ordered query results** including setup and teardown. Across the first 240 frames per probe, median M11 walking query time including measured maintenance fell from 197.81 to 82.04 µs. M10 rose from 3.02 to 3.54 µs. The largest estimated extra ARM payload was 51,808 bytes before allocator overhead. The M08 and M11 movement probes recorded deaths later in the run. These are CPU comparisons only. Nine ordinary host reload checks passed. The full assisted replay was running at cutoff. There was no dev516 ARM package or console test.

**After the cutoff** · At 12:46:35 p.m. the local dev516 assisted replay completed all 12 missions and 11 handoffs. All 9,553 pilot lines matched dev515, including the 45,341 restored points. This result is separate from the 12-hour totals.

The final dev515 local run passed **451 modules including 176 sanitizer modules**, with 2,417 cases including 20 skips. Three command-line drivers were excluded. All seven installed Vita3K files matched the package. The emulator remained closed. Local checks caught patch ordering and a storage failure during relinking. They passed on the final stable executable.

At cutoff, the 33 GitHub hygiene checks passed. Of 33 compile and runtime runs, 19 passed, 11 failed and three remained active. Several commits exercised the same code. The two dev514 runs passed. The [preceding report](https://github.com/TheGh0stShip/RenegadeVita/actions/runs/52582481663), [dev515 source](https://github.com/TheGh0stShip/RenegadeVita/actions/runs/52585052478) and [dev515 results](https://github.com/TheGh0stShip/RenegadeVita/actions/runs/52586718500) were still running.

## What would move this to beta

1. Verify ordinary M08 entry and M10 Resume, then exercise M06, M07, M09 and M11 through their escort, failure, retry and extraction paths. Complete a full campaign on one handheld player build without grants or recovery assistance.
2. Test the grid change against sparse cells, movement and restored objects. Measure comparable sustained play on both devices. Investigate M04 rain, M03 opening spikes, M11 simulation and drawing costs, audio gaps and long-session memory. Retain 60 FPS as the target.
3. Determine the player impact of [143 asset checks among 293,760](DEV513_EVA_AUDIO_AND_RENDERING.md#the-remaining-143-asset-checks) and [19 script bindings among 7,663](campaign/SCRIPT_BINDING_CLOSURE.md). Resolve older-save compatibility separately from new saves.
4. Verify install, upgrade, low storage, recovery, suspend, resume and exit. Review sound and visuals together before replacing the public video. No new Practice or multiplayer acceptance or verified WSL storage reduction was recorded.

[Beta checklist](campaign/BETA_READINESS.md) · [Performance ledger](PERFORMANCE_HYPOTHESIS_LEDGER.md) · [Retail parity requirements](RETAIL_CONTENT_PARITY_CONTRACT.md) · [Earlier snapshot](2026-12-29_1206_CST_STATUS.md)

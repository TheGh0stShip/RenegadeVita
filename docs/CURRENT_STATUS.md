# Current status

Updated December 28, 2026 · [Install A3.5-dev419](INSTALLING.md) · [Controls](CONTROLS.md) · [Known problems](TROUBLESHOOTING.md)

## Campaign status

**[A3.5-dev433](releases/A3.5-dev433.md) is the prerelease.** A PSTV completed M13 unassisted. Some missions load more slowly. Back up saves before testing.

**[Dev419](releases/A3.5-dev419.md) is the public VPK.** The handheld reached the menu with its existing shader cache. Full campaign completion, first-launch performance and a PSTV run on this build remain unverified.

**Development remains in alpha.** Internal dev442 fixes the tutorial's final objective and keeps Load Game from opening an older copy while a quicksave is still being written. The host pilot completed three fresh tutorials and resumed four archived checkpoints without assistance. Fresh M02 and M08 attempts ended in player deaths. The [integration review](../reports/campaign/CLAUDE_INTEGRATION_REVIEW.md) and [beta checklist](../reports/campaign/BETA_READINESS.md) separate those automated results from hardware testing.

| Build | Physical Vita evidence | Limits |
| --- | --- | --- |
| [Dev442 · internal](../reports/campaign/M02_READINESS.md) | PSTV loaded a mid-cinematic M02 save through Load Game. Player control returned and the objective count advanced. | The save came from an assisted host setup. Normal M02 completion and the transition into M03 still need a player run. |
| [Dev440 · internal](../reports/campaign/M08_READINESS.md) | PSTV loaded one M08 save five times in a single launch. Free video memory held steady across the four EVA reloads. | The handheld death-restart path below still needs a separate test. |
| [Dev433](releases/A3.5-dev433.md) | Free graphics memory in M08 fell from 11.76 MB to 9.20 MB after two restarts. M08 and M11 recorded shorter worst frames than dev432. | Different play routes prevent a controlled speed comparison. Longer restart tests are needed to see whether memory use stabilizes. |
| [Dev419](releases/A3.5-dev419.md) | Paused startup for 50 seconds, continued to the menu and loaded 18 cached programs. Three saves stayed unchanged. | Startup only. The reported exit to LiveArea did not occur on this device. |
| [Dev265](../reports/DEV265_PHYSICAL_CAMPAIGN.md) | Mission handoff, M02 quicksave and Quit to LiveArea | Hitches, loud ambience, vehicle audio gaps, PC prompts and waterfall visibility |
| [Dev269](../reports/DEV269_PHYSICAL_CAMPAIGN.md) | M01 to M02 and a separate M02 quicksave reload | The tester paused before reaching the scientists. |
| [Dev282](../reports/DEV282_PHYSICAL_STARTUP.md) | Installed executable verified, both movies completed, main menu activated, normal Quit, unchanged saves | No campaign loaded. No screenshot or listening assessment. |
| [Dev285](../reports/DEV287_STATIC_ALPHA.md) | Logo visible, M02 quicksave resumed, two successful save writes | Glass, lift floor and gantries disappeared. The new saves still need reload tests. |

A3.1.4 is the accepted bounded M00 baseline. [Dev197 PSTV captures](media/pstv/dev197-m13-loading.png) and [earlier Vita3K recordings](https://thegh0stship.github.io/RenegadeVita/#footage) have separate provenance.

## Where frame time goes

In [dev285 on M02](../reports/DEV287_STATIC_ALPHA.md), the engine reported 36.32 FPS through frame 39,480. Across 39,574 captured frames, median frame work was 26.57 ms and the 99th percentile was 52.64 ms. There were 545 frames over 50 ms. Sound reads, weapon loading and quicksaves contributed to stalls. The mixer recorded 26 silent blocks. The runs below followed different routes and cannot establish a speedup.

Dev269 recorded 494 frames over 100 ms across 84,124 rows. Simulation took longer than rendering in 461 of those frames. In one sustained M02 slowdown, rendering dominated 109 of 117 frames over 50 ms. The two observations cover different workloads.

| Dev269 route | Mean interval FPS | Slowest sampled 120-interval window |
| --- | ---: | ---: |
| M01 quicksave A | 30.84 | 14.75 |
| M02 from M01 | 26.38 | 15.54 |
| M02 quicksave B | 35.68 | 18.96 |

These routes include noninteractive frames. The two recorded EVA pauses are excluded. [Timing method and frame ranges](../reports/DEV278_PERFORMANCE.md). The mixer recorded 238 silent blocks. Hardware underrun counts are unknown.

## Changes in dev287 since dev265

- [Audio](../reports/DEV277_PERFORMANCE.md), [archive reads](../reports/DEV278_PERFORMANCE.md), [lighting](../reports/DEV279_PERFORMANCE.md) and [mesh submission](../reports/DEV280_PERFORMANCE.md) have host measurements. Dev287 gameplay timing remains unmeasured.
- [Soldier targeting](../reports/DEV281_NPC_TARGETING.md) and [escort, recall and cover behavior](../reports/DEV282_SQUAD_MOVEMENT.md) passed isolated host checks. Older M02 saves may retain an incorrect home position.
- [M10 dialogue](../reports/DEV283_CAMPAIGN.md) and [M06 and M08 boss attacks](../reports/DEV284_BOSS_ANIMATION.md) have focused tests. Campaign completion still needs hardware evidence.
- [Weapon preparation and moving glass](../reports/DEV286_CAMPAIGN_LOADING.md) and [static catwalks](../reports/DEV287_STATIC_ALPHA.md) need a repeat M02 run.
- [Campaign scripts](../reports/campaign/SCRIPT_BINDING_CLOSURE.md) and [asset lookups](../reports/campaign/ASSET_CLOSURE.md) still have unresolved entries. The M04 mess hall reinforcement handler is one example. An unresolved name alone cannot establish a missing event or visual defect.

## What to report

Include the exact build, hardware, mission, last objective and whether you started fresh or reloaded. For a hitch, describe the line of dialogue, vehicle or encounter. For a visual issue, include the camera position and direction. Use the [report forms](https://github.com/TheGh0stShip/RenegadeVita/issues/new/choose) and keep saves, private logs and retail files local.

[Multiplayer limits](MULTIPLAYER.md) · [Evidence policy](EVIDENCE.md) · [Historical campaign captures](HISTORICAL_CAPTURE_CAMPAIGN.md) · [Build history](../CHANGELOG.md)

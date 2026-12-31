# Repeat conversations and visibility in crowded scenes

**A3.5-dev520 · Internal alpha · December 31, 2026**

[Source at build time](https://github.com/TheGh0stShip/RenegadeVita/commit/abf67bd5b0935898d8103e64d1bbe7e2dd8879f7) · [Campaign readiness](campaign/BETA_READINESS.md) · [Public downloads](../README.md)

## Campaign

In [M05, M07 and M08](campaign/M05_READINESS.md#repeat-conversations-in-m05-m07-and-m08), speakers now receive the end of their own conversation. A civilian or prisoner can answer again after a line finishes or gets interrupted. Second requests started a line in 15 of 15 paired host tests, up from zero. M08 prisoners can now use all three groups of ten replies.

### Repeat dialogue on PSTV

I loaded the same save three times beside each speaker. One run left the controller centered. The other runs pressed Triangle once or twice. Each press lasted 125 ms. The second press started 4.075 seconds after the first. I read the speaker’s last selection from each quicksave with the original engine before the next gameplay update.

| Speaker | No press | One press | Two presses |
| --- | --- | --- | --- |
| M05 resistance civilian 100097 | No reply | `M05_CON051` | `M05_CON046` |
| M08 prisoner 100193 | No reply | `M08_CON017` | `M08_CON011` |

The second M05 line was still active under action 300581 at save time. The prisoner had finished the second line. The host had placed the player on valid ground facing each existing character, 1.3 game units away. The game selected the interaction target. The test did not move the speakers or set their conversation state. The same choices of zero, one or two presses produced the expected number of responses in 54 host trials with three different input delays and three simulation steps.

All six matched PSTV runs exited cleanly. The host process driving an earlier M08 attempt stopped before it confirmed the input. I stopped that session, restored the executable and files, checked that the device was idle and repeated it. That first attempt is excluded. These checks leave audible playback, ordinary approaches and the M07 bridge civilian open.

## Conversation ownership

The [fourth M10 conversation zone](campaign/M10_READINESS.md#m10-conversation-cleanup--december-31-2026) uses a name present in both the global catalog and the level. The game already chose the level line. It also kept the unused global definition alive. The corrected lookup retains only the definition it returns.

At 16, 33 and 50 ms steps, each assisted M10 run formerly leaked 1,214 bytes across five allocations. All three finished cleanly with the fix under AddressSanitizer, LeakSanitizer and UndefinedBehaviorSanitizer. A focused ownership test failed with the old code and passed with the fix.

A separate host comparison exercised the global catalog of 3,606 entries on all 12 maps and 1,141 level entries. It looked up each definition by name and by ID, then tried two missing keys per map. All 88,850 results matched the previous selection, including both lookups by name for `M10CON004`. Every reference count returned to its starting value. The lookup examined 164,643,186 list entries, down from 172,870,106 across this exhaustive check.

## Visibility

The dynamic grid can use the box copies it already keeps in crowded cells. It visits them in the same order as the linked list and skips removed entries. A visibility ID can refresh on access, so the engine still checks the visibility table before testing the camera. At a leaf, the near corner alone can prove a box is outside. Tree nodes still need both corners to decide whether to descend.

I compared the previous and new collectors on the same objects and cameras. Each M03–M11 save ran for 360 frames at a 33 ms step, once standing still and once with forward input on frames 163 through 238. Every fourth frame, the host alternated which collector ran first and measured thread CPU time over 32 calls each. The table shows microseconds per call.

| Camera sample | Before, median / p95 / p99 / worst | After, median / p95 / p99 / worst |
| --- | --- | --- |
| All 1,620 | 2.420 / 8.145 / 9.268 / 11.702 | 1.484 / 4.543 / 5.419 / 8.573 |
| M03 | 4.502 / 5.570 / 9.838 / 10.142 | 2.873 / 3.538 / 7.458 / 7.496 |
| M11 | 8.029 / 9.559 / 11.690 / 11.702 | 4.479 / 5.595 / 7.769 / 8.573 |

The median reduction within a pair was 35.0% for this query. The absolute savings are small. These timings cover one part of one frame on the host.

The collectors returned the same 66,696 objects in the same order. Repeating 1,606 queries with the visibility table removed raised the total to 272,040 matching results. Another 674,744 axis-aligned and oriented box queries matched in order. Those queries had mixed timings. For example, M11 walking costs per frame went from 74.05 to 73.00 µs at the median and from 118.38 to 127.27 µs at p95. The change adds no grid allocation. The largest observed box array footprint was 51,808 bytes in M08.

## Checks

- All 455 host modules (2,430 cases) passed without cached results. The 33 visibility tests included 209,260 frustum cases, 789,774 grid bounds and a recording visibility table that checks lookup order as well as the objects returned.
- The conversation suite passed 61 focused checks. All 84 sanitizer probes passed, including the original audio provider.
- Nine M03–M11 saves reloaded in fresh host processes with the original audio provider and 24 MiB of read-ahead. Each ran for 600 frames before saving and another 600 after loading.
- Staging replayed 937 patches. The isolated ARM link included the two campaign files, conversation manager, mesh, grid and physics grid. The 22 reference artifacts retained their hashes.

## Invert Look in gameplay

The [public dev433 menu check](DEV519_LOOK_AND_OBJECTIVES.md#right-stick-direction) produced two input profiles that differed only in `MouseInvert`. I loaded each on the same PSTV with dev520, at the same M06 starting position and sensitivity 0.5. Each of six launches held the right stick fully in one direction for 320 ms, returned it to center, saved and exited.

| Stick | Normal, change in radians | Inverted, change in radians |
| --- | ---: | ---: |
| Up | Tilt −0.5678 | Tilt +0.5661 |
| Down | Tilt +0.5678 | Tilt −0.5678 |
| Right | Heading −0.6680 | Heading −0.6340 |

In the engine’s camera convention, negative tilt looks up. The two vertical inputs reversed direction and left heading unchanged. Both rightward inputs turned right and left tilt unchanged. The angles varied slightly with frame timing. Position, health and objective 609 stayed unchanged. All six runs restored the prior profile and files. One required a separate idle check after exit.

This verifies in-game movement on dev520 and the menu setting on dev433. The [controls guide](../docs/CONTROLS.md#invert-vertical-look) also covers dev419, whose touch input still needs a hardware check.

## M06 panels on PlayStation TV

The greenhouse and shower panels share secondary objective 609. I used a separate save at each panel and loaded it twice through Single Player → Load Game. On one visit I left the controls alone. On the other I pressed Triangle once. I then pressed Select + Square, exited through EVA and read the resulting quicksave with the original engine before any further input.

| Panel | Input | Recorded frames | Objective 609 | Greenhouse / shower prompts enabled |
| --- | --- | ---: | --- | --- |
| Greenhouse | No action | 654 | Pending | Yes / yes |
| Greenhouse | Triangle | 657 | Complete | No / no |
| Shower | No action | 661 | Pending | Yes / yes |
| Shower | Triangle | 661 | Complete | No / no |

Each quicksave contained exactly one copy of 609. Position and health matched the starting save. The host used the mission’s alarm trigger and positioned the player on valid ground in front of each panel. It left objective credit and target selection to the game. Twelve separate host runs covered both panels, both inputs and 16, 33 and 50 ms steps.

The four PSTV sessions exited cleanly. The checks cover the saved state. The walk to each panel, the appearance of the HUD and audible dialogue still need a player check.

## M10 gate order on PSTV

The game checks which objectives are already complete when the player uses a console. On PSTV, a single Triangle press gave the correct credit in both orders. The quicksaves captured the two confirmation lines only in the order that calls for them.

| Completed before the press | Console used | Newly complete | Gate line active in the quicksave |
| --- | --- | --- | --- |
| 1005 | Northwest | 1007 | `M10CON008` |
| 1005 and 1007 | Northeast | 1006 | `M10CON017` |
| 1005 | Northeast | 1006 | Neither |
| 1005 and 1006 | Northwest | 1007 | Neither |

All four presses disabled the used console’s interaction prompt in the save. Four matching runs without a press kept the prompt enabled, gave no new gate credit and left both confirmation lines inactive. In reverse order, visiting the northeast console first credited 1006 even though it had no entry in the objective list yet. A separate attempt stopped before launch because the device was busy. It restored the original files before the retry.

These were separate loads at the panels. The host generated each save when the game selected the console in range, before the action. The normal route used assistance with no position jumps. The reverse route needed one assisted relocation. Both completed all 25 route goals at 16, 33 and 50 ms.

An early test counted temporary host death-report listeners as if they were saved scripts. All 60 reload comparisons rejected the mismatch before any input. I generated fresh saves without attaching those diagnostic listeners, leaving the engine and the strict observer comparison intact. All 60 fresh comparisons then matched. Forty actions and 20 no-action checks produced the expected objective and dialogue states. Six runs lost the player later in the observation window. They count only toward the console check. Neither a continuous PSTV route nor the sound coming from the speakers was verified.

## Longer campaign runs

The fixed runtime finished M07 through M11 in one process at all three simulation steps with memory checks enabled. That includes the route that exposed the M10 leak. Starting each run on M03, M05, M07 or M09 gave 12 assisted runs in total. Five reached the end. Three stopped in M07, one in M09 and three in M11. Across the 58 missions started, 51 ended in victory.

Another 27 assisted runs started each mission from M03 to M11 separately at the same three steps. Twenty-five finished. M09 lost Mobius at 16 ms and M11 lost Sydney at 50 ms. None of the 39 runs produced a sanitizer finding. Assistance includes protection and replenishment, so these results establish no unassisted completion.

In 27 separate automated attempts without assistance or restarts, the player died 24 times and M07 ended in mission failure three times. Repeating those attempts under the sanitizers produced the same outcome and stopping point in every case. Automated losses do not establish that a person cannot finish the missions. Unassisted campaign completion on hardware remains open.

## PSTV performance

M11 improved slightly in the first part of the walk. Across the entire movement, M11 averaged 25.98 FPS and M03 averaged 36.56 FPS. The differences between runs were larger than the change in either average. **M11 still misses 30 FPS in most moving frames.**

I compared dev519 and dev520 on the same PSTV. Each scene used the same save, initial position, camera, graphics settings and 30-second storage hold. In four pairs per map, dev519 ran first in pairs one and four. Dev520 ran first in pairs two and three. Every run waited 4.5 seconds after control was reported, pushed the left stick forward for 2.5 seconds and returned it to center. The first 120 frames were stationary in every run.

The table pools elapsed time between consecutive frame completions. These are engine timings. A late interval exceeded 33⅓ ms. The first 60 moving intervals were consecutive in every trial. The full movement window includes the rest of the motion after that sample. Distance and the number of frames spent moving can vary with simulation timing.

| Scene | Build | FPS | Late / intervals | Median / p95 / p99 / worst, ms | Mean simulation / render, ms |
| --- | --- | ---: | ---: | --- | --- |
| M03 opening | dev519 | 40.06 | 57 / 476 | 21.80 / 40.88 / 45.08 / 49.56 | 7.92 / 16.82 |
| M03 opening | dev520 | 41.44 | 42 / 476 | 21.48 / 39.20 / 44.54 / 51.47 | 7.76 / 16.15 |
| M03 first 60 moving | dev519 | 37.22 | 19 / 240 | 26.33 / 33.58 / 36.85 / 40.79 | 7.44 / 19.25 |
| M03 first 60 moving | dev520 | 37.82 | 12 / 240 | 26.01 / 33.22 / 36.44 / 39.09 | 7.67 / 18.60 |
| M03 full movement | dev519 | 36.77 | 19 / 382 | 26.94 / 33.32 / 35.61 / 40.79 | 7.51 / 19.50 |
| M03 full movement | dev520 | 36.56 | 19 / 382 | 27.04 / 33.24 / 36.63 / 39.09 | 7.66 / 19.50 |
| M11 opening | dev519 | 32.40 | 81 / 476 | 30.51 / 34.72 / 37.16 / 38.60 | 9.40 / 21.28 |
| M11 opening | dev520 | 33.10 | 47 / 476 | 29.74 / 34.52 / 37.12 / 40.06 | 8.90 / 21.14 |
| M11 first 60 moving | dev519 | 26.05 | 221 / 240 | 38.05 / 45.28 / 49.37 / 52.80 | 13.72 / 24.52 |
| M11 first 60 moving | dev520 | 26.71 | 194 / 240 | 36.94 / 43.80 / 47.35 / 48.45 | 12.95 / 24.34 |
| M11 full movement | dev519 | 25.72 | 293 / 316 | 38.44 / 45.83 / 52.74 / 60.31 | 13.74 / 24.99 |
| M11 full movement | dev520 | 25.98 | 272 / 319 | 38.55 / 45.33 / 48.91 / 58.53 | 13.13 / 25.22 |

For the full walk, dev520 was faster in one of four M03 pairs and three of four M11 pairs. Minimum free memory was identical across builds. M03 had 15 MiB free in the system user pool and 153,649,536 bytes in vitaGL. M11 had 14 MiB and 156,317,344 bytes respectively. All 16 trials reached the original Quit path with no reported incomplete renders, missing textures, backend errors, output write failures or stream start failures. Seeing the actual frames is still necessary to check visibility.

Two earlier dev519 runs are excluded. One M11 launch waited at the menu for a separate device check. One M03 launch stopped under guard when the test waited 28 seconds for a line the game could buffer for 30 seconds. The log then showed continued play. Both runs restored the original installation. The matched trials use the clock for input and the saved frame records to check the stationary window.

### Time outside the measured frame

On dev520 the [gap between timed frames](../docs/DEVELOPMENT.md#measure-diagnostic-overhead) averaged 0.183 ms during M03 movement and 0.146 ms during M11 movement. If every gap disappeared and nothing else changed, the same intervals would average 36.81 and 26.07 FPS. The four gaps after frame 120 averaged 2.15 ms in M03 and 4.67 ms in M11. All four M11 intervals at that checkpoint exceeded 33⅓ ms.

The gaps include other work. Some diagnostics run inside the timer. Both builds kept logging enabled, so this calculation cannot predict the effect of disabling all telemetry. The M11 moving average still includes 25.22 ms of rendering and 13.13 ms of simulation per frame.

## PSTV session accounting

I used 40 controlled sessions for these comparisons. Dev520 contributed 32, with 18,411 recorded frames. Dev519 supplied eight timing comparisons, with 3,050 frames. Every included session exited cleanly through the game. Across both builds, two additional launches stopped under guard and one used different menu timing. An additional device check stopped before launch. I excluded all four from the comparisons.

After each trial I checked the original executable, 23 tracked files including the existing saves, and the previous startup receipt. The temporary save slots and profiles were removed. The PSTV was idle at the final check. No handheld was used for this build.

## Build and validation

The canonical package used 937 staging patches and linked 1,637 script factories. All 19 identity checks and all 18 manifest entries matched. I checked all seven installed files against the VPK in Vita3K and left the emulator closed. The VPK is 6,784,702 bytes and contains no retail data or player files.

The build still uses the retained dev318 integrated validation log while full retail content admission is open. Its separate current run counted 606 contract tests with one skip. The independent uncached suite ran all 2,430 cases without skips, including 655 across 181 sanitizer modules. The [GitHub checks on the source commit](https://github.com/TheGh0stShip/RenegadeVita/actions/runs/52915865203) passed ARM, AddressSanitizer with UndefinedBehaviorSanitizer, and ThreadSanitizer.

| Artifact | SHA-256 |
| --- | --- |
| VPK | `742e2c3ab12291a6227ec90bccb9e56af1a2e9a3b35154f2bb2159fba7aecf45` |
| ELF | `4a371bd040bfca7b6778fc66fe5e3d1426f5135d56828193439cc8c785dd0075` |
| SELF | `390f8f9a2159effb1e27bce4b74d4ea4c56f01e1487955be4b41cde410537401` |
| Diagnostics | `7128d8c49b8be2ad8a013138bb2fa5f6a6f974806e18b1ba2515bd1d7d2fd707` |
| Host runtime | `6b839064d435a8aae8e6e4643eb2d2e3bb249451bb4018bc567c9440f073c885` |

Dev419 remains the main download. Dev433 remains the public playtest prerelease.

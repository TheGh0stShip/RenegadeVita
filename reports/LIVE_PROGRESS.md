# Live engineering progress

Dev560 · January 2, 2027 · [██████] 6/6 development checks complete. The 2,547 strict tests, 84 ASan/UBSan probes and five TSan probes passed. All seven installed files matched in Vita3K. Both consoles held two humans and eight bots across Field, Walls and a fresh Field join, exited cleanly and restored all 52 tracked files. The 84 host rounds removed first model and DDS reads during play, but the first Field round still showed a 17-read burst and a 191–192 ms frame. Walls peaked at 3.21 seconds on Vita and 2.03 seconds on PS TV. A second run isolated 2.64 seconds of networking during a 2.94-second frame. Both runs exited and restored cleanly. Prepare the existing file check during loading and measure decoded audio on hardware. Dev541 remains the public download.

[Dev559](DEV559_CAMPAIGN_LOADING.md) · January 2, 2027 · [██████] 6/6 development checks complete. The median first 480 frames on the PS TV M09 lift rose from 18.21 FPS in a single dev557 run to 30.12 across three dev559 runs. Vita M11 reached 31.31. Both exceed the beta frame-time limit at p95. A PS TV left a Vita host on Walls and rejoined on Field with eight bots. Both titles exited cleanly and restored all 52 files. No new compiles appeared in 106 shader windows. Investigate the isolated in-play stalls and M11 drawing cost. Dev541 remains the public release.

[Dev558](DEV558_LAN_AND_ACTIVITY.md) · January 2, 2027 · [██████] 6/6 development checks complete. The PS TV retained four human seats and eight bots through rotation. The Vita left Walls and rejoined Field through the LAN browser. Both consoles exited cleanly and were restored. A dark view on the second Walls load needs a spawn check. All 2,543 host tests passed, with additional sanitizer and two-process reload checks. On 168 paired host rounds, sustained stops near a harvester fell from 27 to 13. Check Hourglass and Volcano again. Next, isolate campaign loading updates and repeat the M09 and M11 saves. The PS TV reached only 16.66 FPS across the first 480 frames on the M09 lift.

[Dev557](DEV557_BOT_DRIVERS.md) · January 2, 2027 · Internal alpha. Both consoles played Field and loaded Walls with two people and eight bots. The host recorded both teams firing from vehicles on both maps. Rejoining failed with “game is full” after the Vita left and the PS TV rotated back to Field. A two-process follow-up found the total limit dropped from 12 to four after a settings reload. Preserve the original four human slots and eight extra bots through rotation.

Both titles quit cleanly. The paired restores verified 29 Vita files and 23 PS TV files. All 70 input events were released. No new shader compiles appeared in 79 cache windows. The strict host suite passed 2,541 tests in 466 modules plus 84 ASan/UBSan probes and five TSan probes. In profiled Practice with eight extra players, Vita averaged 31.50 FPS and PS TV 27.29 FPS. Both missed the p95 target.

Field passed the two-process host checks with 24 extras and with 12 extras starting at zero credits. The 20 TT lists cover 1,996 distinct names. Reviewers proposed 1,322 handlers, marked 322 partial and 352 blocked. The runtime stays at 94 matching names pending independent integration and behavior checks.

Dev556 · [█████░] 5/6 checks complete. Dev555 profiling covered both consoles with 0, 4, 6, 8, 12 and 24 extra players. With eight extras and the frame profiler off, late Practice samples averaged 30.29 FPS at the Vita’s Nod spawn and 25.96 FPS near PS TV’s GDI spawn. Both systems passed file restoration. The frame target remains open.

The TT 4.8 Update 4 inventory and host registry check found 2,090 unique names in the upstream project and 1,637 in the pre-dev556 runtime. Thirteen names overlapped at baseline. Dev556 now registers 1,718 names including 94 TT matches. Of 2,090 upstream names, 1,996 still lack a matching factory. The port resolves 8,301 of 8,304 inspected map bindings. Three M11 references remain unresolved. Name checks do not prove behavior.

The staged queue, seat, factory and purchase fixes passed 126/126 two-round cases from each team on the host (252 total). The host script registry now instantiates MS_AI_Rally_Point and MS_AI_Patrol_Point. On all 14 stock Practice/LAN maps the host fixture placed walkable markers and observed both sides issuing and following orders in two rounds each. These synthetic markers are absent from the inspected retail bindings. The cinematic and sound save/load probes passed, including paused resume and a single start. Host command traces exercise 78 additional JFW scripts. Forty TT visibility packets passed, including rejection of unsupported modes, alongside 5,728 truncations. Team and radar drawing rules passed the host sanitizer fixture. Separate radio tests exercised both teams. Staged ASan/UBSan checks cover early object destruction, late and repeated match results, purchase prices, charges, delayed handover, damage and repair reports. Swept-box tests matched the original on 400,000 host comparisons, plus 999,857 recorded casts in five Practice cases and 15 bounded campaign windows. The engine passed 256 randomized dialogue checks, 20 focused archive tests and a read-only check of all 27 installed maps. The Scripts copy of WWMath now handles float and double storage correctly and passes one million integer conversions. Both menu variants passed two ASan/UBSan cycles each. Both paired devices matched their previous tracked files and backup hashes. The ARM check caught two missing audio creation callbacks on the first link. After restoring them the host exercised six fresh and restored audio cases and the native check verified 1,718 factory entries, 41,175 shared and individual callback slots and two extended cinematic commands. The ARM build and identity checks passed. Vita3K installed the matching SELF without launching it. The full sanitizer set passed on host, including six sound listener cases. The strict test run flagged two outdated collision inventories. After separately pinning the swept-box code and preserving the ray hashes and byte-for-byte visibility checks, the 20 focused tests passed. The strict run passed 2,537 checks in 466 modules. Practice opened on both devices with 24, zero and eight extras. Both selected Play with Cross. Both systems exited cleanly and passed restoration after the last handheld match ended at 76,212 frames. Dev556 passed both GitHub workflows. Frame time remains open.

In a recorded Practice replay the Nod guard repeatedly walked into the refinery wall. One driver stayed within eight game units of the moving harvester for 83 seconds. Across 24 rounds on Practice, City and Field the host found no shots from 60 bot driver and vehicle pairs. These are open gameplay defects. Dev557 experiments are checking individual loadouts, missed purchases, jams and shots on both teams before another hardware run.

The 1,996 missing TT names now have 20 disjoint implementation lists. Both declarations of the duplicated custom credit script are under one owner. Each candidate must pass independent source and behavior review before integration.

[Dev555](DEV555_SHARED_BOTS.md) · [█████░] 5/6 checks complete. Host suite, sanitizer probes, package and install hashes, separate 24-bot Practice games and two-device LAN rotation passed. All four sessions exited cleanly. Both consoles matched their backups each time. Performance remains open at 22–23 FPS in Practice. The longer behavior matrix passed 165 of 168 rounds.

Dev553 L02 and L03 · [██████] 6/6 hardware checks complete. Both 26-player Field runs ended cleanly. Both devices passed restoration. PS TV missed the p95 target in 56/69 and 57/75 windows. The handheld opened the selector after Start Game and showed the full range. Both GitHub workflows passed on 32c7c001. Test TT and stock retail separately.

Dev554 · [█████░] 5/6 checks complete. The Vita hosted Field and Walls with 24 added players. Both screens showed 26 ranks and a Nod 160–150 result. Both devices displayed team calls. The PS TV exited cleanly. The Vita needed a title stop. Both sets of original files matched after restoration. Practice confirmation returned to the main menu. Dev555 will repeat the test with the animation fix. The host suite passed all 465 modules. Three of 168 gameplay rounds still missed a repair deadline.


[Dev553](DEV553_LAN_BOTS.md) · [██████] 6/6 bounded match checks complete. ARM packaging, 2,510 host tests and 89 sanitizer probes passed. Both consoles played Field with two humans and four AI, showed the GDI 37–12 result and loaded Walls. Both titles were stopped and 29 handheld plus 23 PSTV original files passed restoration. A clean in-game exit and 24-bot hardware performance remain open. Campaign co-op has a source review.

[Dev552](DEV552_LAN_GAMEPLAY.md) · [██████] 6/6 door checks complete. The handheld showed the Field door opening on USB. The PS TV crossed the Walls refinery threshold in both directions. All 11 door updates matched. Both builds exited cleanly and both devices were restored. The corrected build passed 2,510 tests, 89 sanitizer probes and 19 + 7 artifact checks. Next, test original AI players in LAN and Practice, then audit shared campaign state. Attack alerts still need live audio evidence.

[Dev550](DEV550_LAN_JOIN.md) · [██████] 6/6 LAN join checks complete. The handheld joined the PS TV. Both showed the same 28–0 score and bound players after six map changes. A TT 4.8 PC joined Walls. Both consoles passed restoration. The supervisor ended both titles at the test limit. All six full pairing checks remain open. Next, trace the closed door, reduced detail, cropped results and missing damage alerts.

[Dev549](DEV549_LAN_DISCOVERY.md) · [██████] 6/6 discovery and exit checks complete. Both consoles found an adapter, opened discovery sockets and exchanged announcements. The PSTV hosted Field, the Vita displayed the game and the PSTV returned to the browser. Both consoles exited cleanly and passed restoration. The handheld did not load the map. The PC game exited at startup. Next, service pending LAN clients in the original menu, then check both host directions.

Also check colored button prompts in loading tips and on-screen help for each controller, plus a separate LiveArea entry for optional tests and settings.

Beta review · [██████] 6/6 dev548 engineering checks complete. [Beta admission](campaign/BETA_READINESS.md) remains open. [Dev548](DEV548_MESH_BOUNDS.md) completed the paired mesh test. Leave grouping disabled. Dev541 remains the public alpha.
LAN priority · [░░░░░░] 0/6 host and client pairings verified. Exercise PS Vita and PSTV together with each as host. Repeat with the retail PC game hosting each console, then with each console hosting the PC. Require discovery, a valid join, replicated play, round changes, return to the browser and reconnect. Track retail PC 1.037 and the installed community launcher separately. Local play only.

Beta review · [█████░] 5/6 dev548 engineering checks complete. [Beta admission](campaign/BETA_READINESS.md) remains open. Finish the controlled comparison and switch paired testing to local multiplayer. Dev541 remains the public alpha.

Map-specific work is part of the performance gate. Compare time to player control, steady play, stalls, free memory and matched images for each route. Move repeatable preparation into loading when measurements support it. Preserve the original detail, object ordering and simulation. The first host profile covers 1,300 simulation frames per mission and two later M09 windows. The lift and M11 are the first targets for dense object searches.

Nine PSTV and three handheld checkpoint pairs confirmed restoration after both builds. Without recording, the PSTV lift improved from 16.91 to 18.14 FPS. Every measured interval still exceeded 33.33 ms. M03 slowed slightly on the handheld. Check AI sight cost, repeat the slow scenes and resolve the M03 lighting difference. The host matched 519,951 mesh submissions and 145,692 ray records over 6,660 frames. Eight pairs reduced simulation time by a median 0.94% overall. Track the slower M01 and M05 results separately.

Dev548 passed 19 identity checks, seven Vita3K installation checks, 2,505 host tests, 84 address and undefined-behavior probes and five thread probes. The first M09 PSTV and M11 handheld checks ended with both original executables and the tracked files verified. Across 6,660 host frames, 522,853 mesh submissions and 144,214 ray records matched. Mesh grouping remains off by default. See [dev546](DEV546_PATHS_AND_PROFILING.md) and [dev547](DEV547_GRID_AND_SOUND.md).

[Dev544](DEV544_MESH_RAYS.md) · [█████] 5/5 comparison checks complete. The mesh test matched 32,768 cases, the host replay matched 41,486 queries per pass and the ARM package passed verification. Inspected both PSTV scenes. M09 averaged 15.01 FPS and M08 averaged 59.94. No campaign speedup is established. Both runs restored the original executable and 23 tracked files.

[Dev543](DEV543_STATIC_RAYS.md) · [█████] 5/5 comparison checks complete. Six paired host passes agreed on 41,486 queries each. The ARM package, PSTV runs and inspection of the two lift frames are complete. The busy M09 sample averaged 14.89 FPS before and 14.59 after. The simulation ran different numbers of contact checks. Dev541 remains the public build.

[Dev542](USB_STREAMING_20261231.md) · The optional USB loading experiment passed host tests and package verification. Vita3K installed all seven files without a launch. The experiment remains off during performance testing.

[USB capture](USB_STREAMING_20261231.md) · [████░░░░░░░░] 4/12 mission videos passed review. All four passed another full decode. The PC checker rejected eight damaged samples. Dev540 crossed the M03 pool and later stalled at waypoint 25. Dev541 loaded M05 on Vita and returned through EVA. The test stopped the title at Quit and verified restoration of the executable and 29 tracked files. The [gallery](../docs/HISTORICAL_SCREENSHOT_TIMELINE.md) now includes the M03 crossing and four M05 frames. Check the intermittent dark loading frames and final Quit with physical input.

[Dev541](DEV541_PLAYER.md) · [████░░░░░░░░] 4/12 mission videos passed review. The [public VPK](../docs/releases/A3.5-dev541.md) passed all 19 identity checks. The handheld reached Single Player and quit. PSTV loaded M05 and returned through EVA. Both original executables and all 52 tracked files were restored. Next, test longer sessions, reloads and late missions on the player build.

[Dev540](DEV540_TEXTURES_AUDIO_AND_WEATHER.md) · [████░░░░░░░░] 4/12 mission videos passed review. Both handheld profiles are archived and the original executable and 29 tracked files matched after each. M04 used 40% less texture memory at level start, M09 20% less. The M04 opening showed no clear FPS change. Repeat the M09 lift with recorded controls to isolate the AI cost.

[Dev539](DEV539_RENDERING_AND_ESCORTS.md) · [████░░░░░░░░] 4/12 mission videos passed review. The Vita ran M09 through both containment keys. The 90-second lab excerpt has stereo sound and a 42.8 FPS median on the displayed counter. The attempt ended during step 11. The original executable and 29 tracked files matched after restoration.

[Dev538](DEV538_MENU_AND_CLIFF.md) · [████░░░░░░░░] 4/12 mission videos passed review. On the third handheld attempt Havoc cleared the M08 cliff in 7.5 seconds, entered the research facility and rode the great lift. The 90-second clip is an excerpt. We verified the original executable and all 29 tracked files after the test. Early menu timing still needs a hardware test.

[Dev536](DEV536_USB_CAMPAIGN.md) · [████░░░░░░░░] 4/12 mission videos passed review. The full dev534 M06 recording and the dev536 château excerpt stay in review. The handheld and all 29 tracked files were restored after each test. All 18 USB sessions matched the embedded shader pack.

[Dev535](DEV535_WEATHER_PARTICLES.md) · [████░░░░░░░░] 4/12 mission videos passed review. The M04 weather experiment remains out of the default engine. The dev534 M02 retake passed video and stereo checks. All 29 tracked files were restored. The default passed all 460 runnable host modules with 26 individual test skips.

[Dev534](DEV534_GAMEPLAY_PERFORMANCE.md) · [████░░░░░░░░] 4/12 mission videos passed review. The M04 retest finished with both secondary objectives. The slowest ten seconds of the completed take measured 19.9 FPS. The original executable and 29 tracked files were restored and verified.

[Dev533](DEV533_ARCHIVE_AND_VALLEY.md) · [████░░░░░░░░] 4/12 mission videos passed review. The archive recovery test and all four M03 host runs passed. The ARM build passed identity checks and Vita3K installation. The revised valley and tunnel need a handheld run.

[Dev532](DEV532_M03_OPEN_ROAD.md) finished Stowaway on the first handheld attempt with four stars. The M04 MP4 passed full decode and stereo checks. M03 also finished, but two pickup detours keep that recording in review.

[Dev528 dam route](DEV528_M02_DEPOT.md) · The first handheld attempt completed M02. Both audio channels and all 78,519 video frames decoded. The PC capture stopped during M03. The original executable and all 29 tracked files were restored and verified.

[Dev527 M01 recording](DEV527_M01_CLIFF.md) · [████░] 4/5 capture checks complete. The handheld cleared the cliff twice. The second take reached the original score screen and continued to M02. Reviewed stereo recordings now cover M13 and M01, two of twelve campaign missions.

[Dev526 gameplay FPS](DEV526_GAMEPLAY_CAPTURE.md) · [████░] 4/5 capture checks complete. The handheld passed the M13 route check and the game's counter visibly updated every quarter second. The first mission MP4 passed a full decode with stereo audio. The remaining check covers the other eleven campaign videos.

[Dev525 handheld capture](DEV525_USB_CAMPAIGN.md) · [███░░] 3/5 capture checks complete. Verified USB stereo, a menu-to-game recording with live FPS, and the revised M13 route at three host simulation steps. The dev524 take reached M01 but failed visual review. Next, repeat M13 on the handheld and verify each remaining mission before exporting it.

[Retail fonts, controls and campaign interactions](DEV522_RETAIL_FONTS.md) · [██████] 6/6 focused checks complete. Dev522 passed all 455 host modules, nine M03–M11 reloads, 20 identity checks and nine installed-file comparisons. The handheld and PSTV both displayed all 15 styles. I verified 40 handheld and 43 PSTV captures. The handheld capture stopped after an input transfer failed in EVA. A separate handheld test and the PSTV run exited cleanly. Restoration checks passed on both devices. Campaign acceptance remains open.

[Dev520](DEV520_DIALOGUE_AND_VISIBILITY.md) · All 455 host modules, 84 sanitizer probes, nine reloads and 19 package checks passed. M10 released its unused dialogue definition in three paired sanitizer runs. PSTV checks recorded second replies, both M06 panel choices, camera inversion and both M10 gate orders. Across 16 matched runs, M03 averaged 36.56 FPS in motion and M11 averaged 25.98 on dev520. A complete unassisted campaign remains open.

## December 30, 2026

[Repeat dialogue after dev519](campaign/M05_READINESS.md#repeat-conversations-in-m05-m07-and-m08) · In 15 matched host trials across M05, M07 and M08, speakers answered the second request 15 times, up from zero. M08 prisoners now use all three voice groups. All 455 host modules and nine campaign reloads passed. Both scripts linked on ARM. Console confirmation remains open.

[Dev519](DEV519_LOOK_AND_OBJECTIVES.md) · 455 host modules, nine campaign reloads, 19 identity checks and seven Vita3K files passed. On PSTV an M06 save loaded and the game exited cleanly after 277 frames. [Dev518](DEV518_CAMPAIGN_AND_SHADERS.md) recorded 240 M11 frames on PSTV and exited cleanly. The [optional dev433 cache](../docs/SHADERS.md) still reproduces the embedded table.

## [12-hour report](ENGINEERING_STATUS.md) · December 29, 2026 · 01:13–13:13 CST

15 internal packages and 111 physical launches. Of those launches, 101 exited cleanly and 10 ended under guard. All 112 installs started during the window were restored, including the rollback before launch. Dev516 finished 12 missions on the host with assistance. None of the 27 unassisted later-map attempts won. The M03 dev516 result below arrived after cutoff.

## M08 prison routes · December 29, 2026

[████░░] 4/6 checks complete. The [local M08 change](campaign/M08_READINESS.md#prison-exits-under-test) passed 452 host modules and an isolated ARM link. All 12 prisoner attempts reached the first waypoint and six finished. The 50 ms unassisted late reload lost the player at frame 109. The full assisted campaign failed after losing Mobius in M09. Independent M09 starts matched dev516 at three timings. Keep both failures open. Separately, [dev516 on PSTV](DEV516_DENSE_GRID.md#m08-after-the-reporting-window) closed three sessions cleanly with 802 verified frames and three verified restorations. The M08 escort moved during the final 275-frame session.

## Crowded grid cells and movement · December 29, 2026

[██████] 6/6 checks complete. [Dev516](DEV516_DENSE_GRID.md) matched 674,744 ordered grid results. All nine later mission reloads, 451 host modules, 19 package checks and seven Vita3K files verified. The first PSTV preflight found another application and stopped before installation. The M11 retry exited cleanly. Movement slowed from 32.70 to 31.07 FPS. M03 missed 37 of 119 opening intervals, up from 13. Both sessions restored the previous executable and 23 files. These results complete the comparison and leave the performance target open. On [dev515](DEV515_PETRA_AND_SOUND.md#m10-resume), M10 resumed after selecting both objectives with both logging configurations. Only the diagnostic test reached clean Quit.

## Campaign sequences and save compatibility · December 29, 2026

[██████] 6/6 dev515 checks complete. The [ARM player build](DEV515_PETRA_AND_SOUND.md) passed 19 identity checks and all seven installed files matched in Vita3K. All 451 host modules passed. Eleven new saves matched, including six that failed with the previous reader. Six older files still differed. The assisted host finished all 12 missions with 45,341 points restored. None of the 27 unassisted M03–M11 attempts finished. All 8,254 pilot lines matched the earlier source comparison. PSTV loaded the M08 mid-flight save, recorded 191 stationary frames and exited cleanly. Across M08, M11 and M03 four of five launches exited cleanly with 914 matching frames. A profiled M11 walk ended in a fall and a guarded stop. M03 and M11 recorded 37 late opening intervals out of 238, unchanged from dev514. The short M11 walk slowed to 28.41 FPS. All 23 files and the prior executable were restored each time. These checks cover this build. The campaign still needs unassisted hardware evidence.

## Petra Canyon, airstrip briefings and lighting · December 29, 2026

[██████] 6/6 dev514 checks complete. The original engine reached the second M08 patrol in all three fresh timing trials and after all three new checkpoint reloads. M10 added objective 1010 in both controlled zone orders. M03–M11 passed nine fresh-process reloads. All 449 host modules passed, including 174 sanitizer modules. The [ordinary ARM build](DEV514_PETRA_AND_AIRSTRIP.md) passed 19 identity checks. All seven Vita3K files matched. The assisted host completed M13 and M01–M11 with no retries and 48,508 restored points. Five extra assisted snapshots failed strict inventory checks. [PSTV results](DEV514_PETRA_AND_AIRSTRIP.md#playstation-tv-after-the-cutoff) include the M08 patrol change and a clean exit. M10 selected both objectives, then stopped without confirmed gameplay Resume. Both tests used prepared saves and both restorations verified. These six checks cover evidence collection. Physical acceptance remains open.

## Mission audio, scene submission and campaign checks · December 29, 2026

[██████] 6/6 dev513 checks complete. [Player package](DEV513_EVA_AUDIO_AND_RENDERING.md) · All nine M03–M11 host reloads passed. The ARM player package passed 19 identity checks and all seven installed Vita3K files matched. On PSTV, M07, M11 and M03 kept all primary sounds paused on Quit. M11 and M03 recorded 35 late intervals in 238, up from 24 in dev512. Both recorded a silent block before Quit. The second M08 attempt resumed all 87 voices. Both M08 attempts required guarded stops and all five trials restored the original files. [12-hour report](2026-12-29_1110_CST_STATUS.md)

## Campaign evacuation, assets and frame pacing · December 29, 2026

[██████] 6/6 dev512 evidence checks complete. [PSTV results](DEV512_ANIMATION_AND_EVACUATION.md#matched-pstv-openings) · Four dev512 PSTV sessions exited cleanly. M07 reached pending objective 703 and logged two silent blocks by exit. Across three matched openings, late intervals fell from 34 to 25 of 357. M03 improved from 25 to 11, M11 rose from 9 to 13 and M08 from zero to one. Compare longer movement routes and check audio during the transition from EVA to Quit. The port remains in alpha.

## Restart memory, frame pacing and M04 rain · December 29, 2026

[██████] 6/6 dev511 evidence collection steps complete. [Dev511](DEV511_WEATHER_AND_RENDERING.md) recorded 34 late intervals out of 595 across five matched PSTV openings, down from 46 on dev510 and 35 on dev508. M11 improved from 26 to 9, M03 worsened from 20 to 25 and both M04 runs initialized rain behind the loading picture. M08 recorded one silent block on exit. The player build completed 3,680 frames across 10 PSTV sessions with verified restoration. The port remains in alpha. Public downloads are unchanged. Repeat M03 and M11 with matched movement, check M04 after one hidden step and compare M08 facial timing across a real pause.

## Archive startup, collision and sound loading · December 29, 2026

[██████] 6/6 dev510 evidence collection steps complete. [Dev510](DEV510_LOADING.md) reduced median preparation time on PSTV from 951 to 600 ms at startup and from 934 to 600 ms on return. There were no silent mixer blocks. Late opening intervals rose from 36 to 46 of 595. Two intro frames dropped before M03. The player build completed 1,336 frames across five PSTV sessions with verified restoration. The port remains in alpha. Public downloads are unchanged. Measure sustained rendering on M03 and M11, check the first visible frame on M04 and trace the larger retained string buffers.

## Dialogue lookups and mixer contention · December 29, 2026

[██████] 6/6 dev509 engineering checks complete. [Dev509](DEV509_FRAME_PACING.md) shortened the frame 16–17 interval on all five PSTV saves. M03 and M11 had more late intervals overall. The player build completed 1,345 frames across 5 PSTV sessions with verified restoration. The port remains in alpha. Public downloads are unchanged. Measure the M03 render cost and occasional slow simulation frames, sustained M11 frame pacing and mixer contention during level loading. Continue ordinary campaign routes.

## Player audio and lighting · December 29, 2026

[██████] 6/6 dev508 engineering checks complete. [Dev508](DEV508_PLAYER.md) fixes stereo direction and restores 3D sound levels when the listener returns. The player build completed 6 PSTV sessions and 1,502 frames. The mixer substituted silence for 2 blocks. Nine unassisted automated host runs ended at zero health. The port remains in alpha and public downloads are unchanged. Next, measure the recurring gap between frames 16 and 17 and capture mixer misses under the player retry limits.

## Weather rollback, driver initialization and mission display · December 29, 2026

[██████] 6/6 dev507 engineering checks complete. [Dev507 console and campaign results](DEV507_HARDWARE.md) cover 1,863 PSTV frames across six sessions. Both M04 repeats improved after the weather rollback. All 12 mixer startup snapshots recorded zero retries and zero silent buffers. An assisted 33 ms host run completed M03–M11 with eight inventory handoffs. The initial run stopped in M07. Normal progression and physical acceptance remain open. Public downloads are unchanged.

## Audio startup, weather and lighting · December 29, 2026

[██████] 6/6 dev506 engineering checks complete. [Dev506 hardware results](DEV506_HARDWARE.md) cover 2,082 complete gameplay frames across six missions on Vita and PSTV. PSTV verified the M11 score, rank 4, finale unlock and return to the main menu from a late checkpoint. Repeated M04 checks show a slower first frame. The M11 opening averaged 28.98 FPS. This internal alpha leaves public downloads unchanged. The first M03 attempt ended under an input guard. Both consoles returned to their original idle state. Ordinary progression, visual fidelity, player audio and endurance remain open.

## Campaign guidance and scene detail · December 29, 2026

[██████] 6/6 dev505 engineering checks complete. [Dev505 hardware results](DEV505_HARDWARE.md) cover 3,914 complete frames across M03–M11 on Vita and PSTV. Separate PSTV captures confirmed the M04, M07 and M11 markers. Eight timing sessions exited normally. M07 stopped under a foreground guard. M04 still hit 86.88 ms on its first frame and M11 averaged 28.19 FPS. This is an internal alpha. Public downloads are unchanged. Host tests, native package and Vita3K readback passed. Normal campaign progression, audio fidelity and long play remain open.

## Native campaign loading, weather and sound · December 29, 2026

[██████] 6/6 dev504 engineering checks complete. [Dev504 hardware results](DEV504_HARDWARE.md) cover nine clean timing sessions and 3,280 complete frames on Vita and PSTV. The M09 opening stall did not recur in either repeat. M04 still had an 86 ms first frame and M11 averaged 29.2 FPS on default settings. This remains an internal alpha. Public downloads are unchanged. Host tests, native package and Vita3K readback passed. Full campaign, visual and listening gates remain open.

## Renderer, weather, storage and mixer · December 29, 2026

[██████] 6/6 dev503 engineering checks complete. [Dev503 hardware results](DEV503_HARDWARE.md) cover eight clean checkpoint exits and 2,703 complete frames. The handheld ran M03. PSTV ran M04, M06, M09, M10 and M11. M09 still paused on frame five in both runs and M11 averaged below 30 FPS. The public downloads are unchanged. Earlier checks covered the host suite, ARM package and Vita3K file readback. Visual and listening checks and campaign completion remain open.

## Scene loading and rendering · December 29, 2026

[█████░] 5/6 local gates complete. [M03–M11 on PSTV](DEV502_CAMPAIGN_TIMING.md) now have nine clean checkpoint sessions. All paired restores matched. The M06 host check confirmed the original zone and emitter behavior at three simulation steps. Normal progression, visual parity and M11 performance remain open.

## Campaign, EVA, renderer and WWAudio · December 29, 2026

[█████░] 5/6 [local checks](DEV501_CAMPAIGN_AUDIO_AND_RENDERING.md) passed. The assisted 16 ms route still lost Sydney in M06.
The [physical tests](DEV501_HARDWARE.md) covered M03 on both devices and M10 on PSTV. The stationary M08 test reached 10,800 frames with 12.14 MB of video memory free.
All trials ended with original files restored. Unassisted progression, moving
late-game performance and content parity remain open.

## Escort, movie and texture work · December 29, 2026

[█████░] 5/6 [local checks](BETA_TEXTURES_AND_PLAYBACK.md) passed.
Staging, host and ARM links, 251 focused tests and 1,423 pure host tests
passed. Repeatable progression from M03 through M11 at both steps remains
open. The final 16 ms run lost Sydney in M06. At 33 ms the M03 start
lost Sydney in M11, then completed all nine missions on a repeat. None of the 18
unassisted starts finished. Dev500 remains the last internal package.
No hardware or emulator work was performed.

## Campaign and engine checks after dev500 · December 29, 2026

[█████░] 5/6 [local checks](BETA_CAMPAIGN_AND_ENGINE.md) passed.
Staging, host linking, 144 focused tests, 1,433 pure tests and native
linkage passed. The continuous M03–M11 check at both simulation steps
remains open. The final M08 start cleared M11 at 33 ms and lost Sydney
at step 49 of 60 at 16 ms. Both M08 reloads and the M09 handoff passed.
Review the remaining content gaps and escort outcomes. Device testing
remains paused. Dev500 is still the latest internal package.

## Dev500 engine and campaign work · December 28, 2026

[████░] 4/5 [local checks](DEV500_ENGINE_AND_CAMPAIGN.md) passed.
Staging, host linkage, regression tests and native packaging passed.
The combined suite passed 174 focused and 1,431 pure tests. All seven
Vita3K files matched. The emulator remained closed. Continuous M03–M11
completion stays open. At 33 ms the sequence lost Sydney at the final
M11 platform. At 16 ms it ended in M06. Both direct assisted M11 starts
won. Compare arrival state across the different starts and check the
M10 heap peak. Handheld and PSTV work remains paused.

## Campaign movement and objectives · December 28, 2026

[████] 4/4 [local checks](DEV498_CAMPAIGN_ESCORT.md) complete. Staging,
regression tests, the M04 rescue after M03 and the ARM package passed.
An assisted host run at a 33 ms step cleared M03–M11 in one session.
The 16 ms chain lost Sydney in M06. All 18 unassisted mission starts
ended before victory. Next, check the M06 and M07 escorts under ordinary
play conditions. Device work remains paused.

## Campaign objectives · December 28, 2026

[████] 4/4 [local checks](DEV497_CAMPAIGN_OBJECTIVES.md) complete. Staging,
regression tests, assisted host routes for the three fixes and the
dev497 ARM package passed. The broader 33 ms run left M05 open after
two early deaths. M03 covered travel only. The next checks concern
the M05 approach and M03 progression. Device work remains paused.

## Mapped textures · December 28, 2026

[████] 4/4 local checks on dev496. Original coordinate math, draw
comparisons, broader host tests and ARM packaging passed. Dev497
also protects the first camera-position diagnostic on mixed draws.

## Renderer · December 28, 2026

[████] 4/4 [local checks](PERFORMANCE_HYPOTHESIS_LEDGER.md#dev495-renderer) complete. Dev495 removes two
GL calls per cached texture reset. Mesh visibility agreed with WWMath
on 209,260 cases. The ARM build passed all 19 identity and 18 checksum
checks. Vita3K installed the matching executable without launching.
Physical testing is paused. Console frame time and visuals are open.

## M02 dam walk · December 28, 2026

[████] 4/4 [PSTV checks](DEV494_DAM_WALK.md) complete. The player
build averaged 26.57 FPS on the M02 dam walk versus 25.52 on dev491.
The lowest rolling second stayed at 22 frames. Three launches from
a later checkpoint reached rank 2 and saved on the M03 beach. The
player died twice after the walk. The third run averaged 31.78 FPS
during the short walk and exited cleanly through EVA and Quit. All
seven launches restored the PSTV. Repeat the final dam leg and cover
the rest of M02 and M03. Handheld validation remains open.

## M02 snowfall · December 28, 2026

[████] 4/4 [weather checks](DEV493_WEATHER_PARTICLES.md) complete.
The original and revised loops agreed on 324,289 particle samples
and 947,823 ordered vertices. Both builds passed the package and
Vita3K install checks. In four PSTV launches, weather work fell
from 7.27 to 6.01 ms per frame. Total frame work fell from
41.81 to 40.71 ms. All 1,920 samples exceeded 33.33 ms. Snow
remained visible in both views. The PSTV is restored. The subsequent player
build and route measurements are in the dev494 report above.

## Analog movement · December 28, 2026

[████] 4/4 [dev491 checks](DEV491_ANALOG_CONTROLS.md) complete.
The host reproduced both faults. The fix passed 31 focused tests,
1,431 pure cases and all package checks. The installed Vita3K
executable matched. On PSTV, gentle strafing worked both ways and
the diagonal improved from 12.36° to 45.25°. Sixteen small nudges
changed the next walk by 1.27°. Both full runs exited cleanly.
The console is restored. Check stick drift, driving and the M02 to M03 route with the revised controls. Repeat on handheld.

## Gameplay recording · December 28, 2026

[███] 3/3 [playback checks](DEV483_PSTV_VIDEO.md) complete.
All 522 gameplay pictures matched the edit times within 0.5 ms.
Chromium reported zero dropped frames. The paired PSTV averaged
25.04 fps during movement with recording on and 25.15 with it off.
The game quit cleanly and the previous state was verified.

## Campaign sound loading · December 28, 2026

[████] 4/4 [dev490 checks](DEV490_SOUND_LOADING.md) complete.
The engine regression, sanitizer checks, 1,431 pure tests,
canonical ARM package and Vita3K installation passed. The PSTV
reached M03 and saved. Through frame 600, late read-ahead requests
fell from 26 to 18. Walking averaged 30.9 fps versus 32.8 before.
The console quit cleanly and restoration passed. Check the last
spoken line and repeat the walk at the same point in the dialogue.

## Player build · December 28, 2026

[████] 4/4 [dev489 checks](DEV489_PLAYER_BUILD.md) complete.
The canonical package, Vita3K installation, M02 score and M03
session passed. The first test stopped during a log delay. The
repeat dropped one of 1,631 briefing pictures. The PSTV saved
on the beach, accepted movement and reached two objectives.
All 1,215 renders closed. Quit and restoration were verified.
Check the lift route, continue through M03 and repeat on handheld.

## Movie proportions · December 28, 2026

[████] 4/4 dev488 checks complete. The original 4:3 picture matched
six PSTV stills with 117 black pixels per side. Three other pictures
matched full-screen playback. The game opened M03, showed the first
objective in EVA and quit cleanly. All 21 pictures and the restored
files were verified. The recorder run dropped nine movie pictures.
Dev489 checked the same controls and the M02 to M03 transition
with development checkpoints and media recording off.

## Combat camera · December 28, 2026

[████] 4/4 checks complete for [dev487](DEV487_COMBAT_CAMERA.md).
The host projection test, ARM package, Vita3K installation and
PSTV comparison passed. Three matched views in M02 and M03 measured
0.756 times the earlier width at the same height. The first attempt
ended in player death. The repeat reached M03, returned to the menu
and quit normally. The original files were restored and verified.
Check the moving cinematic, edges of the new view and handheld framing.

## Quit from M03 on dev486 · December 28, 2026

The PSTV opened a copy of its M03 autosave in slot 02, moved 8.96 game
units, returned through EVA and quit cleanly. All 460 renders closed.
The earlier interrupted run remains separate. The original executable,
saves, settings and diagnostics were restored and verified.

## Mission text on the M03 beach · December 28, 2026

[████] 4/4 HUD checks complete for [dev486](DEV486_LEVEL_HELP.md).
The port no longer shows M02’s completion text on the M03 beach.
The paired PSTV captured the same view after the full briefing.
All 13 stills and the restored player files were verified. The
test script stopped the title during return to the menu. The separate Quit check
is above. The handheld transition remains open.

## M02 to M03 on PSTV · December 28, 2026

[████] 4/4 checks complete for [dev485](DEV485_MOVIE_PLAYBACK.md).
The PSTV finished M02 from a checkpoint, played the full briefing,
created the M03 autosave and accepted movement on the beach. The
previous build, player files and diagnostics were restored. The
M02 completion message carried into M03. Fix the level reset and
check the same beach view on hardware.

## M02 rooftop and HUD · December 28, 2026

[████] 4/4 checks complete for [dev484](DEV484_OBJECTIVE_HUD.md).
The HUD passed 14 focused checks. Four host checkpoint runs reached
M03. The ARM package passed 19 identity checks and Vita3K matched.
PSTV footage shows all 11 selections and a 0.98-second wall view
on entry from outside the scene. Dev478 is restored. Two longer
host runs ended in player deaths. Compare the timing with retail
and continue into M03 on both devices. Campaign beta remains open.

## Native PSTV recording · December 28, 2026

[████] 4/4 checks complete. [Dev483](DEV483_PSTV_VIDEO.md) passed
16 recorder tests, 1,431 pure host tests, 19 package identity checks
and a physical PSTV run. The [video](https://thegh0stship.github.io/RenegadeVita/#pstv)
shows menu selection and 522 consecutive frames of M02 at 25.3 fps
with stereo game sound. Desktop and mobile playback checks passed.
Dev478 is restored. Next, verify fresh entry to the M02 scientist
scene and the return of control.

## Cinematic loading · December 28, 2026

[████] 4/4 checks complete. [Dev481](DEV481_CINEMATIC_LOADING.md)
passed the archive comparison, focused tests, ARM package checks
and PSTV comparison. M02 resolved 77 of 91 animations, up from 73.
The camera stayed at the original position for about 0.91 seconds
before moving to the roof. The PSTV is back on dev478. Check fresh
entry, both drop sequences and continuous play into M03.

## M02 scientist handoff · December 28, 2026

[████] 4/4 evidence checks complete. Traced the original commands,
verified the paired PSTV and backups, captured the interior wall and
the later rooftop objective, then verified camera input and restoration.
The visible jump remains open. The new loading work is separate.

## Adversarial review · December 28, 2026

[████] 4/4 review checks complete. No release gates closed.

The [adversarial review](DEV480_ADVERSARIAL_REVIEW.md) traced the port's
save changes, reproduced two host-only gaps, rechecked PSTV evidence and
set aside the dev481 draft. All 13 retained save tests passed. All 4,800
M02 dam samples exceeded 33.33 ms. Dev478 remains the internal player
build. Next, check the M02 scientist sequence, return of control and
transition to M03 in normal play.

## Dev480 · December 28, 2026

[████] 4/4 camera normal checks complete.

[Dev480](DEV480_CAMERA_NORMALS.md) passed host and ARM checks, Vita3K
installation and the M02 PSTV comparison. Fallback drawing fell by
4.5% in aggregate and improved in all four windows. Overall frame time
rose from 41.90 to 42.22 ms. Keep dev478 as the internal player build.
The original PSTV files were restored. Handheld and beta remain open.
Check the remaining CPU costs and moving-camera frame times.

## Dev479 · December 28, 2026

[████] 4/4 mesh colour checks complete.

[Dev479](DEV479_BATCH_COLORS.md) passed the host, ARM package, Vita3K
install and paired PSTV checks. Timed work averaged 41.90 ms with the
default and 42.21 ms in the trial. All 960 frames missed 33.33 ms. Keep the
default and address repeated normal transforms in the fallback path.
The PSTV is idle on dev478. Handheld and beta remain open.

## Dev478 · December 28, 2026

[████] 4/4 profile deletion checks complete.

[Dev478](DEV478_PROFILE_DELETION.md) passed the original host dialogs,
ARM packaging, Vita3K install and PSTV startup with the surviving profile.
A secondary-only forward binding moved the M02 player 2.099 game units.
Both files survived Quit. Test Delete itself on hardware when the selected
row can be verified. Handheld and beta remain open. Next reduce M02 frame
time. All 600 measured PSTV frames exceeded 33.33 ms.

## Dev477 · December 28, 2026

[████] 4/4 control recovery checks complete.

[Dev477](DEV477_CONTROL_RECOVERY.md) passed the host dialogs, ARM package,
Vita3K installation and PSTV trial. With the selected custom file missing,
the M02 player moved 2.064 game units and stopped. Quit preserved the list.
The original saves and settings were restored. Check failure during
profile deletion next. Handheld verification and beta remain open.

## Dev476 · December 28, 2026

[████] 4/4 indexed rendering checks complete.

[Dev476](DEV476_INDEXED_RENDER.md) passed the host comparison, ARM packaging,
Vita3K installation and two 480-frame PSTV trials. At the M02 dam on PSTV, timed work averaged 41.11 ms with the original draw and 40.68 ms with sequential batches.
Keep the change opt-in. All 960 frames missed 30 FPS. The test ended on dev475.
Measure mesh setup and batches that still copy individual vertices. Repeat with a moving camera and on handheld.

## Dev475 · December 28, 2026

[████] 4/4 control profile checks complete.

[Dev475](DEV475_CONTROL_PROFILES.md) passed host, ARM package,
Vita3K installation and PSTV checks. The host kept the active profile
after deletion. PSTV returned from M02 and quit without rewriting the
default list. Test disposable custom profiles and storage failure
on hardware. M02 still misses the 30 FPS budget.

## Dev474 · December 28, 2026

[████] 4/4 comparison checks complete.

[Dev474](DEV474_WEATHER_RENDER.md) passed host, package and Vita3K installation checks.
At the dam on PSTV, timed work averaged 41.27 ms with the original draw and 41.25 ms with camera reuse.
PSTV returned to dev473.
Time vertex preparation and draw calls separately. Check moving views and handheld frame pacing.

## Dev473 · December 28, 2026

[████] 4/4 save checks complete.

[Dev473](DEV473_SAVE_ORDER.md) protects manual progress when a quicksave
finishes in the pause menu.
PSTV preserved B through a quicksave to A. A fresh launch loaded a copy of B.
Verify a naturally slow write on hardware and continue measuring M02 frame time.

## Dev472 · December 28, 2026

[████] 4/4 Load Game checks complete.

[Dev472](DEV472_LOAD_GAME.md) passed host checks, ARM packaging, Vita3K
installation and PSTV trials from pause and after death. M02 resumed
after both refusals from pause. After death in M03, a valid selection
loaded M02 in the same process. Handheld checks remain open.

## Dev470 · December 28, 2026

[████] 4/4 comparison checks complete.

[Dev470](DEV470_SKIN_COLORS.md) passed host and ARM colour checks,
Vita3K installation and a paired PSTV comparison. The immediate
mesh pass still took about 7.36 ms per frame. Keep the original
default. Next, protect a paused mission against unusable saves.

## Dev469 · December 28, 2026

[████] 4/4 recovery checks complete.

[Dev469](DEV469_SAVE_RECOVERY_AND_M02.md) passed host, ARM, Vita3K installation and
PSTV checks. Both files survived Save Game overwrite and delete
requests. The extra visibility scan was absent. The dam still
ran below 30 FPS. Verify Load Game deletion on hardware and
measure the immediate mesh pass with matching camera captures.

## Dev468 · December 28, 2026

[████] 4/4 manual overwrite checks complete.

[Dev468](DEV468_MANUAL_QUICKSAVE.md) passed host, ARM, Vita3K
installation and PSTV checks. Save Game wrote A, the next quicksave
wrote B and A stayed byte-identical. Both files retained all 18
objectives. Verify the reverse on hardware. The M02 dam took
42.88 ms at p95. Compare scene and HUD costs in a fixed view.

## Dev467 · December 28, 2026

[████] 4/4 native EVA checks complete.

The [EVA changes](DEV467_EVA_OBJECTIVES.md) passed host, ARM,
Vita3K installation and PSTV checks. The M02 list opened at 203.
Down and Up selected 202 and 203 with matching descriptions. After
resuming and cycling the marker, 202 led the list. Start retained
the original focus. Inspect both displays and map positions next.

## Dev466 · December 28, 2026

[████] 4/4 quicksave feedback checks complete.

The [quicksave messages](DEV466_QUICKSAVE_FEEDBACK.md) passed host,
ARM, Vita3K installation and PSTV checks. A host mission hint survived
success, refusal and a busy card. On PSTV one refusal reached the
campaign window before dialog 196. No save or rotation record changed.
Check the actual text on both displays.

## Dev465 · December 28, 2026

[████] 4/4 native display and restart checks complete.

The [native display and restart changes](DEV465_NATIVE_DISPLAY.md)
passed host, ARM, Vita3K installation and PSTV checks. All three
console reads moved from byte 276 to byte zero. The display ran
through an M03 restart and shut down cleanly after 2,590 frames.
EVA listed two objectives and identified 1001. Check actual text
on each display and repeat Restart with a delayed write on hardware.

## Dev464 · December 28, 2026

[████] 4/4 native warning checks complete.

The [warning fix](DEV464_AUTOSAVE_WARNING.md) passed host contracts, ARM
verification, Vita3K installation and a forced failure on PSTV.
After the hidden loading frames the original campaign window
accepted one warning, and the first gameplay render completed.
The old autosave survived. Check actual text placement on each
display before signing off on the presentation.

[████] 4/4 dev463 recovery checks complete.

The host, ARM package, Vita3K install and [PSTV recovery](DEV463_SAVE_RECOVERY.md)
passed. Startup put the intact backup from slot 93 into free slot 01.
The original menu loaded M03 and restored player control. All five
original files were verified after cleanup.

[█████░] 5/6 dev462 checks passed.

Host contracts, packaging, installation, a native write and a cold
load passed. The [refusal test](DEV462_NATIVE_AUTOSAVE.md) preserved
the previous save and manual saving worked. The warning failed.
The counts cover these candidate checks only.

## Dev461 campaign follow-up · December 28, 2026

[Campaign continuity](DEV461_CAMPAIGN_CONTINUITY.md) · [█████] 5/5 follow-up checks complete.

The host passed 369 focused tests and 1,430 tests in 190 modules.
VitaSDK compiled the pilot in both configurations. The stripped player
object matched dev461. Thirteen paired save checks passed. PSTV
restored both pending M03 objectives through a manual slot. The final
assisted campaign saved all 12 ranks with two retries and no teleports.
These checks leave the campaign in alpha. Next, trace prisoner 3 at
the M04 rally and repeat the earlier missions from a fresh profile.

## Dev461 · December 28, 2026

[Candidate verification](DEV461_RANK_RECOVERY_AND_M02.md) · [█████] 5/5 checks complete for this candidate.

The host passed 365 focused tests, 1,430 tests in 190 Python modules
and five real score-dialog cases. The ARM build reused the dev318
integrated host log. All 837 patches staged, 18 checksums matched
and the Vita3K executable matched the package. On PSTV, choosing No after two failed writes preserved the original rank through a cold launch.

Both unassisted host runs targeting M03 from New Game ended in M02 after ten retries, at goals 17 and 15. The assisted campaign saved 12 ranks with three retries
in M07, one teleport and a skipped ending movie.

## Dev460 · December 28, 2026

[Candidate verification](DEV460_ZONE_AND_RANK_RETRY.md) · [█████] 5/5 checks complete for this candidate.

The host passed 352 focused tests and 1,430 tests in 190 Python modules.
The ARM build reused the dev318 integrated host log. All 837 patches
staged, 18 checksums matched and Vita3K received the verified executable.
PSTV retried a failed rank write and kept M02 rank 2 and M13 rank 3 after a cold launch.

The assisted campaign saved 12 ranks with one M07 retry and one teleport.
All four fresh unassisted profiles stopped in M02. The primary lead
and coordinator are following objective 203. One hardware specialist
covers PS Vita and PSTV with separate records. The other specialist
investigates campaign saves, starting with the M03 reload mismatch.

## Dev459 profile recovery · December 28, 2026

[Candidate verification](DEV459_PROFILE_RECOVERY.md) · [█████] 5/5 checks complete for this candidate.

The host passed 351 focused checks and 1,428 tests in 190 pure Python
modules. The build reused the dev318 integrated host log. All 835 patches
staged and 18 checksums matched. Vita3K received the verified executable.
PSTV retained M02 rank 2 and M13 rank 3 after removing the temporary starting save and restarting the game.

The assisted run completed 12 missions. All four fresh unassisted
profiles stopped in M02. See the [eight-hour breakdown and beta plan](DEVELOPMENT_2026-12-28_0708.md).

## Dev458 saved missions · December 28, 2026

[Candidate verification](DEV458_SAVE_IDENTITY.md) · [█████] 5/5 checks complete for this candidate.

The final run passed 350 focused tests and 1,428 Python tests in 190
modules. The build reused the dev318 integrated host log, verified 834
patches and all 18 package checksums, and installed a matching SELF in
Vita3K. PSTV loaded M07 from slot 03 after the player died in M03 from slot 02.

The four fresh host profiles reached M02. None completed it.
See the [eight-hour review](DEVELOPMENT_2026-12-28_0708.md) for the beta plan.

## Dev457 Restart · December 28, 2026

[Candidate verification](DEV457_RESTART.md) · [█████] 5/5 checks complete for this build.

The host verified the saved level after a missed metadata read and the
pilot’s walking path after vehicle exit. The focused suite passed 347
tests. The 190 pure host modules passed 1,428 tests. The ARM build
reused the dev318 integrated host log and passed all 18 checksums.
Vita3K installation matched. PSTV restarted M03 after death and showed primary 1000 pending in EVA.

All four fresh host profiles reached M02. Two reached 405117. None finished M02. The
[beta checklist](campaign/BETA_READINESS.md) remains open.

## Dev456 Load Game · December 28, 2026

[One Cross](DEV456_LOAD_REQUEST.md) now produces a single validation and a
single start request on the host. The populated and empty menu checks
reached every enabled control. PSTV suppressed duplicate callbacks on both
the first M07 load and a reload after mission failure.

Three fresh host profiles reached M02 goal 11 and reloaded the same driver
seat. The uneven timing run stopped in M01. All 317 focused tests and 1,442
tests in the 191 pure host modules passed. The canonical build reused the
dev318 integrated host log. The
[beta checklist](campaign/BETA_READINESS.md) stays open.

## Dev455 recovery · December 28, 2026

[M03 on PSTV](DEV455_LOAD_RECOVERY.md) passed five checks. Dev454
reproduced the two-Quit defect. The staged callback regression, current
host rebuild, ARM package verification and dev455 PSTV repeat passed. The
mission was released before the menu became active. PSTV recorded a mission
failure without player death at frame 7,075 in M07. Cancelling Load Game
from dialog 197 released the mission before the main menu became active.

Three fresh campaigns stopped in M01. With earlier saves the pilot passed
cold reloads from M01 into M02 and separately from M02 into M03. A
standalone M03 inventory mismatch at 33 ms remains open. The focused suite
passed 332 tests. All 1,442 tests in the 191 pure host modules passed. The
canonical build reused the dev318 integrated host log. The
[beta checklist](campaign/BETA_READINESS.md) still requires a fresh
uninterrupted campaign and handheld recovery.

## Dev454 recovery · December 28, 2026

[The PSTV run](DEV454_DEATH_RECOVERY.md) captured a single quicksave
request after death at frame 156. The original game rejected it before
opening dialog 196 at frame 314. The player returned to the menu and
quit cleanly. Both original saves and all three settings files matched.

A fresh host profile completed M02 objective 203 but died before
400192. An older save led to an M02 win with rank 3 and entry into
M03, where goal 15 timed out. No route or assistance change was kept.
The 319 focused checks, 1,442 final pure cases, 711 ARM steps, 18
checksums and Vita3K installation passed. The build reused the dev318
integrated host log. The [23-log comparison](DEV454_DEATH_RECOVERY.md#comparing-arrivals-at-405117)
found all 18 reported objective rows and the same position at 405117
in both the older win and the fresh death. Next compare events from
405117 to 400192 and test mission failure separately from death.

## Dev453 campaign recovery · December 28, 2026

The [new checkpoint tests](DEV453_RECOVERY.md) retain the original
score and inventory handoffs. All three M01 terminal saves and the
50 ms M02 dam save passed 120 frames in a new process. Repeating
the M02 save at all three steps confirmed 203 and key 6. None of
nine later continuations reached 400192. An extra walking point
did not change that outcome and was dropped.

On PSTV, dev453 retained all 21 inventory values in an M03 quicksave.
A fresh launch restored 45 health, control and three objectives.
Dev452 also reloaded the M03 manual slot from
the death dialog. Current validation passed 302 focused tests, 1,437 pure
cases, 711 ARM steps, 18 checksums and the Vita3K install check.
The integrated host log came from dev318. Next compare the failed
approaches to 400192 with the earlier successful route and test
mission failure separately from death.

## Dev452 saves and pending script events · December 28, 2026

PSTV loaded the M03 village checkpoint, saved to the next free
slot and restored control on a fresh load of that save. All three
objectives and four script fields matched. One inventory value
changed from 0 to 12, as on the host.

The [combined recovery test](DEV452_SAVE_VALIDATION.md) passed 14
checks on each of 12 maps. The 286 focused tests passed. A renderer
test read incomplete staging. Its 13-test module and all 1,437 pure
cases passed after staging completed. The canonical build retained
the dev318 integrated log, ran 583 current checks and completed 711
ARM steps. All 18 checksums and the installed Vita3K executable
matched. No emulator launch. Next check the full route and handheld
recovery, presentation and lifecycle.

## Dev451 save menus and campaign replay · December 28, 2026

PSTV created a manual M02 save through Empty Slot and loaded it
in a fresh process. The file kept both keys and all 23 objectives.

The host reproduced the two [save menu failures](DEV451_SAVE_MENU.md)
before the fixes. All 26 focused storage checks passed. The 829
zero-fuzz patches staged cleanly. The build ran 583 current checks,
retained the dev318 integrated log and completed 711 ARM steps. All
18 checksums and the Vita3K executable matched without emulator launch.

PSTV verified the [scientist sequence](campaign/M02_READINESS.md)
on dev450. Two unassisted host continuations reached [M03 goal 20](campaign/M03_READINESS.md).
Keep the failed exact inventory check separate from successful normal
loads. Next compare that save on hardware and repeat the approach
from a fresh profile.

## Dev450 save discovery and pilot review · December 28, 2026

PSTV restored a missing M03 save at startup and loaded it through the original menu. All 12 host maps passed the [interrupted-save
probe](DEV450_SAVE_RECOVERY.md). Both dev449 PSTV quicksaves retained
pending [M03 objectives 1000 and 1001](campaign/M03_READINESS.md).

The [campaign pilot](campaign/CLAUDE_INTEGRATION_REVIEW.md) counted
10,000 simulated milliseconds in a test that formerly reached 31.20
seconds. The new assisted chain saved 12 ranks. Fresh unassisted
profiles stopped in M01 or M02. Check ordinary play from the start,
handheld recovery, frame pacing, audio, visuals and lifecycle.

The current 583 checks passed alongside the retained dev318 integrated
host log. The final 76 focused checks and 1,431 pure cases passed.
The ARM build completed 711 steps with 828 zero-fuzz patches.
All 18 package checksums and the installed Vita3K executable matched.
Vita3K was not launched. Public downloads remain unchanged.

## Dev449 compatibility and dev448 campaign progress · December 28, 2026

Dev448 reached the original [M02 score screen](campaign/M02_READINESS.md)
on PSTV from a late save and wrote rank 2. The briefing finished with one
dropped frame. M03 restored control and wrote an autosave. On dev449,
PSTV loaded both old host and native path records, wrote both slots
and preserved the first. The host loaded both new saves. The three
short host replays at the dam retained all fields
of the two action records. Path timing changed after gameplay on PSTV.

On [M03](campaign/M03_READINESS.md), PSTV restored the beach autosave.
A native quicksave contained pending primary 1000. EVA then reported
pending secondary 1001. The host verified both in another saved file.
All four dev449 PSTV sessions exited cleanly and the original saves
and configuration matched after testing. The title is idle on dev449.

The [fresh host profiles](campaign/M01_READINESS.md) all won M13 and
two passed M01. None cleared M02. From the dam save the host reached
M03 and stopped at goal 15. Check the full approach, handheld controls,
storage delay, visuals, audio, subtitles and lifecycle before beta.

Dev449 passed 268 focused checks and 1,431 pure host cases before
packaging. The canonical build reused the dev318 integrated host log.
Its separate 583 current tests passed. All 828 patches, 711 ARM steps
and 18 package checksums passed. Vita3K verified installation without
launch. After adding the M03 checkpoint test, 107 focused checks and
1,431 pure host cases passed. The public builds remain unchanged.

## Dev447 quicksave rotation and campaign replay · December 28, 2026

The [M02 controls test](campaign/M02_READINESS.md) recorded an original
Triangle exit, EVA resume and movement on foot. PSTV quit cleanly
after 759 frames. All original files matched after cleanup. The host
checkpoint fix passed six paired reloads, three goal 11 road reloads,
212 focused tests and 1,423 pure cases. All three affected ARM objects
matched dev447 after stripping debug information. The new goal 11
replays reproduced the same deaths before 400990.

PSTV loaded a native M02 save and [rotated B to A](DEV447_QUICKSAVE_ROTATION.md)
across a failed preference write and a restart. All pre-test saves and
configurations matched after cleanup. The title is idle on dev447.
Vita3K verified the installed executable without launch.

All 209 focused tests and 1,423 pure host cases passed. The canonical
build reused the dev318 integrated host log and ran a separate group
of 583 tests with no skips. All 711 ARM steps and 18 checksums passed.
Three unassisted campaigns completed M13 and M01 with retries and
then failed in M02. Next check the [road to the dam](campaign/M02_READINESS.md)
under ordinary controls and verify handheld input and save feedback.

## Dev446 beach, EVA and host handoffs · December 28, 2026

PSTV recorded [M01 primary 106](campaign/M01_READINESS.md), the
requested EVA tabs, two resumes and a clean exit after 3,236 gameplay
frames. Both saves and three configs matched their backups. The title
is idle with dev446 installed. No handheld test or visual acceptance.

PSTV also loaded an [M02 road checkpoint](campaign/M02_READINESS.md)
from an unassisted host run. In-vehicle control returned and the
original EVA list filtered out two hidden objectives. The title quit
after 415 gameplay frames and the temporary save was removed. Six
host reloads preserved vehicle occupancy. The new strict check rejected
the on-foot M01 control case.

All 203 focused tests and 1,423 pure host cases passed. The build
reused the dev318 integrated host log. The separate 583-case group
skipped one TTFS probe, which passed with the rebuilt host in the
focused run. All 711 ARM steps and 18 package checksums passed.
Vita3K verified installation without launch.

The [pilot](campaign/CLAUDE_INTEGRATION_REVIEW.md) restored the first
M01 objective at three speeds. Two longer unassisted runs made it
through M01 into M02. Next, compare the 16 ms M01 deaths and
[M02 goals 12–17](campaign/M02_READINESS.md) with player movement,
and verify interrupted drags on an actual handheld.

## Dev445 campaign saves and ending · December 28, 2026

PSTV restored both [M08 formats](campaign/M08_READINESS.md), including
the original failed file. The two EVA reloads matched at frame 120.
The [M11 ending](campaign/M11_READINESS.md) reached natural EOF, returned
to the menu and persisted the score and unlock. Six frames dropped.
The test started from a late assisted save. The title is idle with
dev445 installed and original saves and configs verified.

The [pilot review](campaign/CLAUDE_INTEGRATION_REVIEW.md) now covers
cold loads, the dam grant, rooftop lift, evacuation timing and saved
ranks. Two assisted runs at 33 and 50 ms completed all 12 missions
without skipped goals or teleports. A third run at 16 ms finished with
four teleports, a skipped goal and an M11 retry. All 262 focused tests, 1,423
pure test cases, 711 ARM steps and 18 manifest checks passed.
Vita3K verified installation without launch. No new handheld run.

Next split the [M01 approach](campaign/M01_READINESS.md) at the
unassisted deaths. Compare moving handheld restarts, observe movie and
mission presentation and verify a continuous campaign on one player build.

## Dev444 campaign ranks and M08 restarts · December 28, 2026

The [host runner](campaign/CLAUDE_INTEGRATION_REVIEW.md) now checks
each score handoff and the saved ranks. Two assisted runs completed
all 12 missions and 11 handoffs with no skipped goals and 12 ranks
each. The 33 ms run needed no teleports. The 50 ms run needed one in
M02. The host skipped the finale movie in both runs.

All 230 focused tests, 711 ARM steps and 18 checksums passed. The build
reused the dev318 integrated host log. Vita3K verified the installation
without launch. PSTV returned control after two [M08](campaign/M08_READINESS.md)
death restarts. The short walks stayed near spawn. The original saves
and configurations were unchanged. There was no new handheld test.

Next, repeat the longer route into the yard and compare depth memory
before and after restart. Campaign beta still needs an unassisted
physical run with player controls, sound, visuals and the ending verified.

## Dev443 and the M08 comparison · December 28, 2026

PSTV loaded tutorial checkpoint 4 through Load Game. Control returned
and objective 6 became pending at frame 2,556. EVA and Quit completed
after 4,154 frames. The test slot was removed and two saves and three
configurations were unchanged. Full completion and ladder play remain open.

Dev443 initializes the extent at each ladder exit before combining it
with the entrance. The test failed on the original code. The log now
keeps reload decisions with the memory samples after the ordinary cap.

All 174 focused tests passed. The host tutorial pilot completed 112
goals in four unassisted runs with the health lesson once and the
refinery introduction present. Four archived saves also finished.
The [review](campaign/CLAUDE_INTEGRATION_REVIEW.md) distinguishes these
from the two assisted runs. All 711 ARM steps and 18 checksums passed.
Vita3K verified the installation without launch. The canonical build
reused the retained dev318 integrated host log.

On dev442 PSTV, four stationary M08 death restarts returned control.
Free VRAM was stable at the last three starts. Eight earlier stationary
handheld restarts also stabilized. The [three moving runs](campaign/M08_READINESS.md)
showed larger first-restart reductions and need a matched repeat.

## Diagnostic follow-up · December 28, 2026

Submission 184 fixed the development benchmark's late-wakeup failure.
Ten delayed and ten accelerated clock repetitions passed. The device
text test now handles absent retail archives in CI. Both ARM object
configurations compiled. No new player package was needed.

## Dev442 tutorial and save selection · December 28, 2026

PSTV dev442 loaded the same M02 cinematic save through the normal menu.
Control returned at frame 1,546 and objectives advanced at 1,579. EVA
and Quit completed after 2,304 frames. The temporary slot was removed
and both original saves and three configuration files were unchanged.

The final tutorial objective stays completed after a late reply. The
new Load Game check prevents an in-flight slot from loading its older
copy. Both bugs were reproduced before the fixes. The host pilot won
three fresh tutorials and resumed four archived checkpoints without
assistance. The 50 ms run repeated Sydney's lesson.

All 162 focused checks passed without skips, including 102 tutorial and
pilot tests, 54 save and frontend checks and six memory-report tests.
The combined run used the archived dev208 discovery receipt and 16
private save copies.
All 711 ARM steps and 18 package checks passed. Vita3K verified dev442
without launch. Packaging retained the dev318 integrated host log.

Dev441 handheld restored two M02 saves and quit cleanly using diagnostic
input. The original dev440 executable, saves and settings were restored.
Dev440 PSTV completed five M08 loads through the same slot. The four
reloads had identical free VRAM. Death restarts remain unverified.

## Dev440 bounded flush and input timing · December 27, 2026

The log ring now bounds its asynchronous flush wait, preserves queued data
and reports terminal writer failure. Reopening a writer handle must be
followed by a successful sync. The caller distinguishes direct sync,
completed async data, a live timeout and terminal failure. Direct I/O
itself is not deadline-bounded.

The opt-in frontend timing probe preserves input reads and return values,
with at most eight records over 3,600 polls. Ten focused tests passed,
including ASan/UBSan, TSan and eleven input scenarios. All 711 ARM steps,
18 manifest checks and Vita3K installation without launch passed.
PSTV dev440 passed a 503-frame M01 load and clean Quit with stable final
log and unchanged saves/configs. No blocked-log storage was induced.
Handheld measured ctrl/front/rear 17/645584/76 microseconds during the
650 ms Start. Circle later measured front touch 266573 microseconds.
Normal front baselines were 21–28 microseconds. The intro did not skip,
and Circle opened no Quit dialog. The title-only stop and profile cleanup
left all three saves and nine configurations unchanged.

Dev439 PSTV contained a quicksave commit failure, retried successfully
and cold-loaded the generated save in three separate processes. Both
original saves, three configs and the executable were unchanged after
test-only cleanup. The earlier write-complete phase described serialization,
not successful background commit.

## Dev439 logging and device lifecycle · December 27, 2026

The logger now waits for the end of a wrapped complete line before
inserting a drop notice. The old header failed the new gated regression;
the corrected ring passed all five logger tests under ASan/UBSan and TSan.
No clock substitution was used. All 711 ARM steps, 18 manifest checks
and Vita3K installation without launch passed for dev439.
PSTV dev439 then passed a normal M01 load, paused application round trip,
at least 2,040 resumed combat frames, second EVA and clean Quit. Both
saves and the executable matched. Logger overflow was tested on the host.

PSTV dev438 returned to the same process after a PS-button application
round trip while EVA was paused. Application resumes increased to one;
system resumes stayed zero. Quit completed with both saves unchanged.
Handheld dev434 received no raw Start edge during the movie probe.
Its correlated 40-vblank gap contrasts with two in four earlier starts.
The bridge's private input-writer lock does not itself establish why
controller polling paused. Both devices ended idle with saves unchanged.

## Dev438 selection and escort recovery · December 27, 2026

The required-subsystem preflight uses the original registry and local
tracking. Twenty save and rejected-load tests passed, including sanitizer
probes, as did 17 pilot route checks. Copies of 16 real saves were accepted while
malformed, missing-owner and duplicate-owner fixtures were rejected.
The autosave probe now verifies 1,636 retail factories plus the named
tutorial extension and passed all 2,353 fields.

PSTV passed the dev437 M01 reload, 358 gameplay frames, EVA exit and
Quit. Saves and executable hashes matched. Dev438 passed 711 ARM steps,
18 manifest checks and Vita3K installation without launch.
The corrected host binary passed all 12 fresh-process reloads and their
hash checks. Eighteen additional save and registry regression tests passed.
The final focused run passed 37 tests, including the 16 real save copies.
PSTV restored M01 on dev438, ran 366 frames and exited cleanly. Both
saves and the executable matched. This hardware check used a valid save.

## Archived work integration and assisted campaign · December 27, 2026

The [review](campaign/CLAUDE_INTEGRATION_REVIEW.md) inventories 226 submitted
diffs and 213 numbered changes. The imported dev433 source matches the
archived baseline. A new assisted host chain completed 12 missions and
11 original handoffs in one process, with three mission restarts.
The isolated conversation cleanup guard from submission 195 passed
20 focused sanitizer checks. All 711 ARM build steps and 18 package manifest
checks passed for dev437. Physical acceptance remains open.

## Dev436 save selection · December 27, 2026

The selected-save preflight now checks immediate subsystem boundaries
before ending the current game. Twenty-four focused sanitizer checks
passed with copies of 16 real saves. The rebuilt desktop probe passed
fresh-process save and reload on all 12 campaign maps. All binary, save
and log hashes matched. Missing or duplicate required subsystems in
unsealed saves remain open. All 711 ARM build steps and 18 manifest
checks passed. Vita3K installed the matching SELF without launch. The
PSTV restored the M01 autosave, ran 302 frames and exited through EVA and
Quit with both saves unchanged. Packaging reused the dev318 integrated log.

The handheld follow-up did not reach Load Game reliably, so no Start
test was sent. The title is idle with all saves, settings and the
executable unchanged. See [Beta readiness](campaign/BETA_READINESS.md).

## M00 host validation and M01 recovery · December 27, 2026

The [four-way M00 comparison](campaign/BETA_READINESS.md#m00-host-submission-order)
reproduced the historical checksum by disabling both translucent deferrals
in isolated host experiments. Both current probes passed 46 checks each
in regular and ASan/UBSan builds. Twenty-six focused tests passed.
Dev434 on PSTV restored the new M01 autosave in a fresh process, ran
404 frames, returned through EVA and quit with both saves unchanged.
The handheld M02 retry showed no EVA entry after three remote Start taps.
The assisted host M02 scientist checkpoint passed through 600 M03 frames.
No player binary changed during these checks.

## Dev435 and dev434 device checks · December 27, 2026

Dev435 passed 711 ARM steps, 18 manifest checks and Vita3K installation
without launch. The host suite ran 583 tests with one skip plus 39
supplemental tests. All 12 early saves reloaded in fresh desktop processes.
Packaging reused the dev318 integrated log. The newly linked M00 static
probe failed the geometry checksum in both regular and sanitizer builds.
Investigate submission order before accepting a new baseline.

Both devices remain on dev434. The handheld restored M02 but the in-game
exit check was inconclusive. PSTV advanced from a late M13 save into M01
and exited cleanly. [Beta readiness](campaign/BETA_READINESS.md) records
the evidence and remaining checks.

## Beta preparation · December 27, 2026

Corrected the missing platform include in the host loading backdrop target.
The 19 retail backdrop checks passed under ASan/UBSan. All 12 early
campaign saves reloaded in separate host processes and six M08 host
restarts rebound the player. The [Beta review](campaign/BETA_READINESS.md)
records the limits and separate dev433 handheld traces. Both paired
devices were idle on dev433 when backed up. Dev434 passed 711 ARM steps,
18 manifest checks and the Vita3K install without launch. The main host
suite ran 583 tests with one skip. The integrated log is retained from
dev318. Development checkpoints were off. Physical checks remain separate.

## December 27, 2026

Verified the downloaded dev419 and dev433 VPKs and embedded executables against their published SHA-256 values. Dev419 remains the main download. [Dev433](../docs/releases/A3.5-dev433.md) is a prerelease. The new [restart report](../docs/DEVELOPMENT.md#comparing-memory-across-campaign-restarts) passed synthetic host checks. A longer handheld M08 trace is still needed. No new ARM build, emulator run or physical acceptance.

## Dev419 · 2026-12-23

Issue #15 startup diagnostics and fixed-function shader prewarming. All 31
focused host tests passed. A separate sanitizer harness exercised 512 screen
and timeout cases. The canonical host suite ran 574 tests with one skip and
37 supplemental tests passed. The integrated host replay log is retained
from dev318. All 700 ARM steps passed and the Vita3K installation matched
the packaged executable. The emulator was not launched.

On the handheld, Triangle held the display and X continued after 50.432 s.
All 15 required files and 30 font probes passed. The main menu activated.
The three saves, 18 cached programs and key list matched their backups.
The 41.096 ms prewarm used an existing cache. Cold startup and the reported
exit to LiveArea remain unverified.

## Dev414 · 2026-12-21

Dev414 passed 95 focused checks, the original archive probe, canonical 573 (one skip) plus 36 supplemental, 699 ARM steps and Vita3K install verification. PSTV M01 paired runs and M13 capture retained under build/dev414-ci/pstv. M13 served seven requests from eight prepared remarks. All four engineer variants appeared. Control at 3446, captures at 5474 and 6040. Worst frame 337 ms in this one run. Save hash unchanged.

## Dev413 · 2026-12-21

Dev413 passed 95 focused checks plus archive probe, canonical 573 (one skip) and 36 supplemental, 699 ARM steps and Vita3K install verification. PSTV M01 trials and M13 captures retained under build/dev413-ci/pstv. Target MX0CON003 alternatives and w_chem next.

## Dev412 · 2026-12-21

Dev412 passed 92 focused checks, the separate archive probe and 699 ARM steps. Vita3K installed without launch. Two M01 runs and an M13 capture on PSTV retained in build/dev412-ci/pstv. The worst M01 frame spent 693 of 739 ms in reads. Revert the table experiment for dev413.

## Dev411 · 2026-12-21

Dev411 passed 68 focused tests and the engine archive probe. Canonical suite ran 573 (one skip) plus 36 supplemental, reused dev318 integrated validation and completed 699 ARM steps. Vita3K installed and verified without launch. PSTV paired M01 trials and debug replay retained under build/dev411-ci/pstv. Save unchanged. Check exact mesh costs against arithmetic in the ARM binary.

## Dev410 · 2026-12-20

Dev410 passed 60 focused checks and 699 ARM steps. Vita3K installed and verified. Two PSTV M01 launches reached 4920 frames, each with four flyover window reads versus a median of twelve on dev402–409. Preloading cost 0.78 seconds. Vehicle startup sounds remain on the critical path.

## Dev409 · 2026-12-20

Dev409 passed 60 focused tests, 699 ARM steps and Vita3K installation checks. M01 PSTV runs reached frames 4920/4800. Explosion waves served from RAM, mesh timings consistent. Two delayed timer calls at frame 3266 coincided with runtime logging. See performance ledger.

## Dev408 · 2026-12-20

Dev408 passed 60 focused tests, 699 ARM steps and Vita3K installation checks. Both M01 trials matched 480 markers and 38 X1C/X1H commands. M13 reached control and used the snow cache. One M01 trial stalled during an explosion sound and the following draw. See performance ledger.

## Dev407 · 2026-12-20

Dev407 passed 55 focused tests, 699 ARM steps and Vita3K installation verification. Both PSTV M01 runs reached 5040 frames. Through frame 4200 neither run recorded writer drops, failures or audio starvation. M01 start intervals and residual stalls are in the performance ledger.

## Dev406 · 2026-12-20

Dev406 passed 54 focused checks, 699 ARM steps and Vita3K installation verification. Two PSTV runs per mission. M13 averaged 46.79/46.90 engine FPS through frame 5160. M01 first 119 intervals took 5.73/4.17 s. Verified wrapped checkpoint against frame 5040 and 11 validator tests. See performance ledger.

## Dev405 · 2026-12-20

Dev404 and dev405 each passed 48 focused tests, 699 ARM steps and Vita3K installation checks. Two M13 and two M01 runs each preserved the recorded commands and post-control visuals. Both experiments rejected after timing comparison. Restored and verified dev403 on PSTV and passed 48 tests again. The profiler now compares complete intervals across 12 hardware logs. Save unchanged.

## Dev403 · 2026-12-20

Dev403 passed both orders on the host for M13 and M01, 86 focused tests, 699 ARM steps and Vita3K install verification. Four PSTV runs had no observed audio starvation or writer drops through the comparison frames. Both M01 runs matched the recorded intro command sequence. Later thunder cost 633 ms in one. See the performance ledger.

## Dev402 · 2026-12-20

Dev402 passed 67 focused tests including ASan/UBSan and TSan log checks, 699 ARM steps and Vita3K install verification. Two PSTV M13 and two M01 trials had zero writer drops or failures. M13 B recorded one early starvation. Save unchanged. Keep development batching and continue first-use asset work. See the performance ledger.

## Dev401 · 2026-12-20

Dev401 passed both host test orders, 48 focused tests, the independent archive test, 699 ARM steps and Vita3K installation verification. Updated the dev399 CI assertion for the shared profile reset and passed all 18 script-cost tests locally. Two PSTV runs verified the M13 music handoff and original save hash. Continue with diagnostic writer contention and ambush rendering measurements.

## Dev400 · 2026-12-20

Dev400 passed 48 focused tests, both host playback orders with original wave byte checks, 699 ARM steps and Vita3K install verification. Two PSTV runs verified the four patrol lines, rifle state and control. One startup starvation on A. The performance ledger separates voice improvements from the stream hitch.

## Dev399 · 2026-12-20

Dev399 passed 33 focused tests, the 699-step ARM build and Vita3K install verification. PSTV replay from M13 to M01 returned two captures and independent frame profiles. See the performance ledger for the earlier mixed window, shader key persistence and remaining stalls.

## Dev398 · 2026-12-20

Dev398 passed 699 ARM steps, Vita3K install verification and two PSTV M13 opening checks. Both runs had more frames above 50 ms than dev397. The host report now lists VitaGL shader cache deltas separately. See the performance ledger for details.

Dev397 profiling follow-up · The ten PSTV M13 windows at 2161–2280 missed
612 deadlines. Even free measured reads and seeks leave at least 388 misses
with other costs unchanged. Rendering accounted for 65.5% of late wall time.
See the performance ledger for the tested method and limitations.

## Dev397 · 2026-12-20

Dev397 passed 33 focused checks, 699 ARM steps and Vita3K install verification. Two M13 and one M01 PSTV tests returned four post-HUD captures. Rifle and ammo matched, but 35/47 M13 frames exceeded 50 ms. See the performance ledger and campaign beta readiness for scope.

## Dev396 · 2026-12-20

Dev396 passed 65 focused checks, 699 ARM steps and Vita3K install verification. PSTV M13 control returned twice. Median frames above 50 ms fell from 84 on dev367–370 to 40 on dev393–396. See performance ledger for limitations.

## Dev395 · 2026-12-20

Dev395 passed 42 focused checks and the 699-step ARM build. Both PSTV captures matched dev394 camera poses. Control returned twice. Compare immediate mesh processing before changing deformation or collision.

## Dev394 · 2026-12-20

M13 dev394 recorded 47/51 seeks versus 65/61, with 210/214 late frames. Both trials missed 64 budgets during frames 2161–2280. The host report now pairs those windows with combat casts, awake soldiers, deformed vertices, draw counters and percentiles. See the performance ledger for timing and limitations.

## Dev393 · 2026-12-20

PSTV M13 had 214/212 late frames through 5160, M01 had 47 through 4200. All 26 authored idle files matched and none appeared among recorded load peaks. The host report exposes per-frame seeks alongside reads and engine scopes. Eight report tests passed. See the performance ledger for the regression and scene costs.

## Dev392 · 2026-12-20

Both ARM capture units received the development flag. PSTV M01 frames 4881/5502 and M13 frames 6248/6768 have orthogonal transforms and matching positions. Script audit still has 19 unresolved attachments. Asset scan still reports 206 unresolved pairs.

## Dev391 · 2026-12-20

M13 jump-up variants were loaded in both runs. At frame 1254 the repeat spent 517 ms on h_a_a0a0_l70.w3d. Investigate the original animation owner. No claim of steady-state FPS improvement.

## Dev390 · 2026-12-20

Verified both Chinook file handoffs and rejected two zero camera matrices in M01. Inspect the ARM build.ninja rule for a31_gameplay_boundary.cpp. Capture test used a forced flag and missed this integration defect.

## Dev389 · 2026-12-20

Two M13 trials, controls restored and both engineers present. H_A_D3J0.w3d took 747 ms in the repeat. Investigate animation warmup. Frame report now ranks sustained misses with sampled combat and rendering context.

## Dev388 · 2026-12-20

Two PSTV runs per mission. M13 late frames fell from 232/233 to 213/223 through 5160. M01 stayed near baseline at 45/40 through 4200. One M13 audio starvation and an M01 animation stall remain. See the performance ledger.

## Dev387 · 2026-12-20

Dev387 passed 24 focused tests, 570 primary plus one deferred fixture separately, 33 supplemental, ARM packaging and Vita3K installation verification. Two M01 and two M13 PSTV launches retained all observed intro command signatures and save hashes. No full mission, listening or handheld acceptance.

## Dev386 · 2026-12-20

Dev386 passed ARM, host and Vita3K installation checks. PSTV returned all 480 M01 intro phase records in each run and the same 18 traced X1C_Intro commands in order. Two beach frames retrieved after timing. Both M13 controls retained the same position. No handheld deployment.

## Dev385 · 2026-12-20

Dev385 passed 21 focused tests, 570 primary plus one deferred fixture separately, 33 supplemental and 699 ARM steps. Vita3K install verified without launch. Matched two PSTV prefixes, retrieved M13 frames 6646 and 7180, removed the marker and verified the save hash. Handheld untested.

## Dev384 · 2026-12-20

Dev384 packaged and Vita3K install verified. Two quiet M13 runs matched the recorded music names. Seek timing isolated a 710 ms WWLib seek on frame 1960. Compare small-member positional refills against both runs.

## Dev383 · 2026-12-20

Dev383 passed 18 focused tests, 570 primary with one deferred pass separately, 33 supplemental, 699 ARM steps and Vita3K installation. Both PSTV runs preserved the save hash. See the performance ledger for matched measurements. No handheld or visual acceptance.

## Dev382 · 2026-12-20

Dev382 packaged and installed in Vita3K without launch. Two quiet M13 PSTV runs through frame 5160. A 9,834-byte ricoflsh3.wav read took 556 ms at frame 4855 with no tracked overlap. Test preloading sounds and distinguish the worst frame from the peak read.

## Dev381 · 2026-12-20

Dev381 ARM and Vita3K install verified. 570 primary passes, one deferred fixture passed separately, 33 supplemental and 18 focused passes. Two PSTV M13 runs preserved the save hash. See the performance ledger for the 2.226 s stall. Handheld and visual comparison pending.

## Dev380 · 2026-12-20

Dev380 verified ARM packaging, Vita3K installation, deferred host fixture and two 5160-frame PSTV prefixes. The profiler now records native game-thread counters for peak requests and bounded failure labels. No handheld deployment.

## Dev379 · 2026-12-20

Dev379 passed 18 focused tests, 570 primary plus one deferred fixture separately, 33 supplemental, 699 ARM steps and Vita3K install verification. Both PSTV runs ended with the original save hash intact. Two post-HUD frames captured. Temporary capture marker removed. Further diagnosis needed for 48 opening WW3D misses, variable resident audio reads and weapon handoff.

## Dev378 · 2026-12-20

Verified the dev378 ARM timer symbols and named W3D loads on PSTV. Both builds passed 699 ARM steps, Vita3K install verification and the native MIX fixture after its suite skip. Original save hash verified. No handheld change or public adoption.

## Dev377 · 2026-12-20

Dev377 PSTV M13 and M01 loaded all 19 measured footstep variants. File reader and frame profile checks passed. One silent M13 write by frame 120. No visual acceptance.

## Dev376 · 2026-12-20

ARM 699 steps and Vita3K install verified. 570 primary passes, one skip subsequently passed separately, 33 supplemental passes. Focused reruns covered 13 archive/profile and eight sound audit cases. PSTV M13, M01 and M13 repeat stopped with original save hash verified. Next measure W3D loads at control handoff and test surface sound caching without changing randomized selection.

## Dev375 · 2026-12-20

Dev375 passed 35 focused tests, 571 primary with one skip, 33 supplemental and the deferred engine fixture separately. ARM 699 steps and Vita3K install hash verified without emulator launch. PSTV quiet M13 and standalone M01 captures retrieved. Original save hash matched and temporary capture marker removed. Next compare end-to-end archive access on identical offsets.

## Dev374 · 2026-12-20

ARM 699, title-only Vita3K install verified. 23 focused checks passed. The separately enabled engine fixture passed all 16 tests. PSTV stopped after two M13 runs. Both save checks matched.

## Dev373 · 2026-12-20

ARM 699, Vita3K installation verified, 15 focused tests and both M13 host orders passed. PSTV 6000 frames, 50 windows, stopped and save unchanged.

## Dev372 · 2026-12-20

Dev372 ARM and Vita3K install verified. All 48 PSTV windows reconciled. 64 focused tests passed. No handheld run.

## Dev371 · 2026-12-20

64 focused checks passed. ARM 699, Vita3K install verified, PSTV stopped and save matched. All 50 M13 windows reconciled with tools/frame_budget_report.py.

## Dev370 · 2026-12-20

ARM 699 and Vita3K install verified. Host M13 AB/BA and lifetime checks passed. Quiet PSTV reached control at 3395 and save matched. See campaign/INPUT_AND_AUDIO.md.

## Dev369 · 2026-12-20

13 focused tests and both M13 voice orders passed. ARM 699 steps, Vita3K install verified. PSTV save unchanged. See campaign/INPUT_AND_AUDIO.md for frame tails and limits.

## Dev368 · 2026-12-20

Dev368 passed 699 ARM steps, 570 primary tests with one skip and
33 supplemental tests using the retained dev318 integrated log.
Vita3K installed without launch. The capture tests passed 27 native
host checks and 37 focused tests. [PSTV](campaign/M13_READINESS.md)
ran M13 twice. Three lossless samples were transferred and decoded.
The original save matched after both runs. No campaign completion claim.

## Dev367 · 2026-12-20

Dev367 passed three assisted M06 host reloads, two M07 handoffs,
nine M01/M02/M07 rechecks, five self-tests and 81 focused checks.
The build ran 570 primary tests with one skip, 33 supplemental tests
and 699 ARM steps using the retained dev318 integrated validation log.
Vita3K installed without launch. [PSTV M13](campaign/M13_READINESS.md)
returned two verified frames. The original save hash matched afterward.

## Dev366 · 2026-12-20

Dev366 passed 40 stationary M02 checks, four fresh-process M03
handoffs, five host self-tests and 81 focused tests. Seven scenarios
used shield assistance. See [M02](campaign/M02_READINESS.md) for nine
separate long-distance teleport discrepancies. The canonical development
build ran 570 primary tests with one skip, 33 supplemental tests and 699
ARM steps using retained dev318 integrated validation. Vita3K verified
installation without launch. No physical device or public joins.

## Dev365 · 2026-12-19

A fresh process lost the pre-scene zoom despite passing the same
save in-process. Dev365 stores camera return state in new cinematic
saves. Nine M02 reloads and four fresh-process M03 handoffs passed,
plus 12 short map reloads, five self-tests and 59 focused tests with
Steam data. The canonical development build ran 570 primary tests
with one skip, 33 supplemental tests and 699 ARM steps using retained
dev318 integrated validation. Vita3K verified installation without launch.

## Campaign resource audit · 2026-12-19

Two identical scans of twelve Steam maps found 206 unresolved
name/category pairs after correcting the W3D aggregate header offset.
All 18 asset and geometry tests passed with retail data. The
[Beta review](campaign/BETA_READINESS.md) separates these references
from observed gameplay issues. The packaged executable is unchanged.

## Dev364 · 2026-12-19

Dev364 restored M07 resistance recruitment across an interrupted
logical sound. Nine rescue cases, one evacuation, nine M01 regressions,
five host self-tests and 60 focused tests passed. The development build
ran 570 primary tests with one skip, 33 supplemental tests and 699 ARM
steps using the retained dev318 integrated validation log. Vita3K
verified installation without launch. No hardware or public joins.

## Dev363 · 2026-12-19

The [M01 detention save fix](campaign/M01_READINESS.md) passed
seven cases each at 16, 33 and 50 ms, five host self-tests and 60
focused tests. The canonical build ran 570 primary tests with one
skip, 33 supplemental tests and 699 ARM steps, with the retained
dev318 integrated host log. Vita3K verified installation without
launch. No hardware access or server joins. A separate M07 host
comparison found missed resistance rescue signals after immediate saves.

## Dev362 · 2026-12-19

[Dev362](campaign/M03_VEHICLE_AUDIO.md) passed three assisted
M02 transitions, both M03 radio cases, six assisted withdrawals and
24 original-byte comparisons. All twelve audio probes and 56 focused
tests passed. The canonical build ran 570 primary tests with one skip,
33 supplemental tests and 699 ARM steps. The retained integrated
host log is dev318. Vita3K verified installation without launch.
No hardware access or server joins.

## Dev361 · 2026-12-19

[Dev361](campaign/REPEATED_SOUND_LOOKUP.md) passed 41 focused tests,
12 audio probes and 24 short host campaign cycles with no decode failures.
A rank capacity test exceeded 30 seconds during concurrent diagnostics.
It passed alone and in the full rerun without a timeout change. The rerun
completed 570 primary tests with one skip, 33 supplemental tests and
699 ARM steps. The canonical build reused the dev318 integrated host log.
Vita3K verified installation without launch. No device access or joins.

## Dev360 · 2026-12-19

[Dev360](campaign/BETA_READINESS.md) passed all 12 short host reloads,
the M04 and M05 reinforcement checks and four assisted checkpoint
routes to victory. The canonical run completed 570 primary tests with
one skip, 33 supplemental tests and 699 ARM steps. Vita3K installed
the matching SELF without launch. No physical access or server joins.

## M05 host investigation after dev359 · 2026-12-19

[M05](campaign/M05_READINESS.md) passed assisted reinforcement reloads
at 16 and 40 ms and an ordinary control run. The park uses the updated
sniper script. The four inn attachments still need retail comparison.
The [beta audit](campaign/BETA_READINESS.md) now separates displaced
shared controls, leaving 19 unresolved bindings and two source calls.
All 23 focused checks passed. Dev359 remains the last Vita package.

## Dev359 · 2026-12-19

[Placed panel tests](campaign/M02_PLACED_PANELS.md) reduced lost glass
contributions from 1,272 to zero across 2,544 overlap samples. The lift
had worse host p99. All 12 host reloads, 32 focused checks, 570 primary
tests with one skip, 33 supplemental checks, 699 ARM steps and Vita3K
install verification completed. No emulator launch or physical access.

## Dev358 · 2026-12-19

[M02 mixed glass](campaign/M02_MIXED_GLASS.md) passed 216 host overlap
samples. Dev358 passed 31 focused checks, 570 primary tests with one
skip, 33 supplemental checks, 699 ARM steps and Vita3K install readback.
The original sorter is linked. No emulator launch or physical access.

## Dev357 · 2026-12-19

The [campaign model loader](campaign/HLOD_SIBLING_LOAD.md) eliminated
34 repeated M03 sniper parses in the host comparison. The native build
passed 699 steps and Vita3K verified the install without launching.
Sanitized host runs completed 24 cycles across all twelve maps.
No physical device access.

## Campaign beta assessment · dev356

[Steam re-audit](campaign/BETA_READINESS.md) found 21 unresolved bindings,
two additional source calls and ten fewer persisted M09 bindings than the
earlier audit. M04 and M09 retail outcomes remain unverified. Campaign
beta remains open. No device access or server join.

## Dev356 · 2026-12-19

Dev356 passed 222 focused checks, 570 primary tests with one skip,
33 supplemental checks, 699 ARM steps and Vita3K install readback.
Twelve fresh sanitized M13 and M03 host cycles reported zero decode
failures. M01, M03 and M11 host asset traces found the same two absent
Visceroid sounds. [Trace and reproduction results](campaign/INPUT_AND_AUDIO.md).
No physical deployment or measured FPS change.

## Dev355 · 2026-12-19

Dev355 passed 99 focused tests and 699 ARM steps. Vita3K verified the
installed executable without launching. Both M11 callback failures
reproduced before correction. Eight emitters and one explosion controller
maintained single queues through rapid floor changes and reload in the
host diagnostic. Stationary 50 ms lift failures remain recorded separately
from assisted successes. No Vita timing or audiovisual acceptance.

## Dev354 · 2026-12-19

Dev354 passed 92 focused tests, 570 primary tests with one skip,
33 supplemental checks, 699 ARM steps and Vita3K install hash readback.
The checkpoint build retained dev318's integrated host log. Fresh
sanitized runs covered both M03 shore warnings, six assisted withdrawal
routes, M04 to M05 and M04 checkpoint recovery with combat assistance.
Three of four runs without return fire ended in player death. No Vita
deployment or frame-rate claim.

## Dev353 · 2026-12-19

Dev353 passed 80 focused tests, 699 ARM steps and Vita3K hash readback.
Five sanitized M02 runs passed. The host-only M03 timing adjustment
followed packaging and was linked and tested separately. No Vita change.
Early cannon reachability and physical progression remain open.

## Dev352 · 2026-12-19

Dev352 passed 75 focused checks and 699 ARM steps. The Vita3K install
matched the packaged SELF. Twelve isolated campaign death and restart
runs passed on the host. Six M13 intro streams reused cached PCM in all
36 prepared trials with matching decoded frame counts. See the
[campaign beta assessment](campaign/BETA_READINESS.md). No hardware
deployment or public join. Natural progression remains open.

## Dev351 · 2026-12-19

Both archived replays restored the saved player before cGod ran.
M01 completed 1,800 frames twice and M13 completed 600 twice. Empty
profiles failed as expected. Twelve fresh manual reloads, eleven autosave
reloads and eleven assisted rank writes passed. The M11 finale returned
to the menu. Assisted transitions leave mission objectives unverified.
57 focused checks and 699 ARM steps passed. Vita3K install verified.

## Dev350 · 2026-12-19

The dev350 campaign build passed 48 focused checks and 699 ARM steps.
The isolated M01 to M11 sequence retained all 11 scores after creating
the same user/config directory as Vita. M13 and M01 fresh intros passed.
Archived saves failed in host Combat loading. The legacy M01 fixture also
passed an empty level when its save was missing. Fix both before counting
any legacy replay. No device or public session.

## Dev349 · 2026-12-19

Dev349 verified the ARM package and Vita3K installation without launch.
18 preparation and 43 replication checks passed. A local Practice rerun
stopped at a relative hash path before launch. Ten separate benchmark
processes completed two Practice cycles each. No public joins.
Next check the fresh campaign inventory after original player creation.

## Dev348 · 2026-12-19

Dev348 passed 698-patch staging and 699 ARM steps. Vita3K verified
the installed executable without launch. The host passed 37 input and
UI checks, 43 replication checks, 24 file cases, two Practice team
switch cycles and both Practice rotations. The delayed and 3,600-frame
loopback runs delivered public and team echoes and a broadcast with no
named recipient to the original message window.

Assisted M01 through M11 handoffs restored inventory ten times.
The M11 terminal state returned to the menu without movie decoding.
Live Marathon chat and full campaign play remain unverified.

## Dev347 · 2026-12-19

Dev346 reached 708,578 ms on Iceberg with four player records. The
pause menu exit completed teardown after 26,327 frames. At frame
23,280 the last 120 frames had p95 66.163 ms. Remote bodies and
building health need the new dev347 measurements.

Dev347 passed 697-patch staging, 43 replication tests, 47 frontend and
round checks, three client tests, defense vectors, 24 resource cases,
delayed and sustained loopback purchases and two Practice cycles.
699 ARM steps and the Vita3K install passed. No emulator launch or
hardware replacement.

## Dev346 · 2026-12-19

Executable and three saves hash checked on the Vita. Marathon loaded
Iceberg after 93,556 ms of file verification. The client accepted two
matching live options refreshes, bound a player and kept two-way traffic
for at least 222 seconds. Investigating empty building target health bars.

Dev346 includes dev345's collision changes and the early win-event fix.
All 696 patches staged with zero fuzz. The dedicated team test passed
under ASan/UBSan. Three client self-tests, 24 resource cases, 41 focused
tests, two local purchase sessions and two Practice cycles passed.
Canonical development checkpoint retained dev318 integrated evidence.
570 current tests with one skip, 32 supplemental and 699 ARM steps passed.
Verified the Vita3K install without launching the emulator.

## Dev345 · 2026-12-19

Dev345 passed 24 TT file cases, 41 focused checks, three connection
tests, both purchase sessions, 570 canonical checks with one skip and
32 supplemental checks. All 699 ARM steps and Vita3K installation passed.
No physical run. Retained dev318 integrated evidence.

The boolean oriented-box tree search computes query bounds once and
stops at the first hit. Nearest-hit casts and contact calculation are
unchanged. ARM disassembly shows the original history update remains
without the two debug transform calls in release Timestep.

On 200 fixed batches of 2,048 synthetic queries with deterministic leaf
outcomes, all results matched the upstream traversal including an ASan
and UBSan run. Leaves tested per batch fell from 29,148 to 14,352.
Optimized host p50/p95/p99/worst in microseconds were 265.866/289.846/
316.645/413.094 before and 165.088/182.728/210.294/224.697 after.
This isolates traversal and does not benchmark actual triangle tests.
Three two-cycle Skirmish00 Practice runs per build at 150 ms fixed steps
passed. AI snapshots varied even within a build. Host user CPU time
was 8.47/8.75/8.72 s before and 8.60/9.00/13.58 s after under varying
build load. Peak RSS reached 130,044 and 130,324 KiB respectively.
Retain the reduction in redundant work for evaluation. No whole-game
speedup, physical FPS improvement or visual result established.

## Dev344 · 2026-12-19

The physical Vita verified six files in 172,398 ms and loaded Uphill RxD.
The win event arrived before player binding. The tester reported a dump.
Matching dev344 symbols identify a null team read. See TT_PATCH_INTEGRATION.md.

The pre-fix host replay ended with signal 11 after mounting the synthetic
level. Dev344 applied the repeated event and retained the level, provider,
hosted game and updated timer. All 24 file cases, 40 focused tests,
three direct-client tests, two local purchase sessions and two 3,600-frame
Practice cycles passed. Retained dev318 integrated host evidence plus
570 checks with one skip, 32 supplemental and 699 ARM build steps.
Vita3K install hash verified without launch.

## Dev343 · 2026-12-19

Dev342 reached Hourglass Flying after 158,940 ms of file checks on
the uninterrupted retry. It lost contact after about 22 seconds.
Dev343 passed 38 focused checks, 23 resource scenarios, three client
self-tests and two loopback purchases including a 3,600-frame soak.
The development checkpoint retained dev318 integrated host evidence.
570 current checks ran with one skip. All 32 supplemental checks and
699 ARM steps passed. Vita3K installation verified without launch.
The Vita executable and three saves were backed up and checked.
Marathon on Hourglass Flying reached 451 gameplay frames. At 65.755 s
the local soldier was bound with fresh contact and zero pending sends.
The tester reported Missing map and the runtime returned to the menu.

## Dev342 · 2026-12-19

The host CI corrections passed 1,757 local tests with 19 skips.
For the subsequent TT changes, 23 isolated resource cases, 37 focused
tests and two local purchase sessions passed. The longer session received
updates through 3,600 frames. See TT_PATCH_INTEGRATION.md for scope.
The development checkpoint retained dev318 integrated evidence and ran
570 current checks with one skip, 32 supplemental checks and 699 ARM steps.
Verified the TT credit, diagnostics and error text in the linked ELF.
VPK executable matched the build and the Vita3K install. No emulator
launch. Logs in build/dev342-ci.

Current Steam data with the TT updates passed all ten assisted mission
transitions M01 through M11, inventory restoration and the terminal
M11 menu route. The host does not decode the finale movie. Both directions
of the City and Skirmish00 rotation passed twice. All 25 unloads had zero
spawners. Local logs/dev342-replays-175900/transitions-180707 contains
the map and log hashes. In practice-180745, two 3,600-frame cycles at a
simulated 150 ms per frame each sampled 14 paths and 23 distinct bots
firing. Both old player objects were absent by frame 122 after switching.
The initial isolated M09 save attempt lacked user/save. With Vita's
directory layout, m09-escort-180934 restored Mobius at frame 7200 with
zero displacement, action 40046 and four observers. Victory at frame
13370. Assisted host evidence only.

Physical dev342 installed and launched with one Marathon request.
Verified dev341 backup and three unchanged saves in
build/device-backups/dev342-181005. No synthetic gameplay input.

## Dev341 · 2026-12-18

Dev340 reproduced the packed receive failure on loopback. Dev341 passed
the intact and truncated-then-retried cases plus 17 other TT resource
scenarios, 21 focused checks and both original client/server purchase
runs. See TT_PATCH_INTEGRATION.md. Canonical development checkpoint used
the retained dev318 integrated host log. Current 570 tests with one skip,
32 supplemental checks, 699 ARM steps and Vita3K installation verified
without launch. Evidence in build/dev341-ci and logs/dev341-replays-221728.
The subsequent host-only soak extension passed 3,600 simulation frames
with active replication and purchases. Physical dev341 executable verified
against the package after backing up dev340 and all three saves under
build/device-backups/dev341-222340. The saves matched after replacement.
The approved Marathon join ended before gameplay after 45,526 ms in
server file preparation. No synthetic gameplay input. See TT_PATCH_INTEGRATION.md.

## Dev340 · 2026-12-18

Physical dev339 reached 402 Marathon frames, then a broken connection.
The later Configuration crash is separate. The temporary PSP2 dump at
21:52:05 was the only matching entry in two paginated device inventories.
Local build/device-evidence/dev339-213903-marathon contains the original,
partial.core, partial-thread-report.json and partial-symbolication.txt.
Compressed SHA-256 36213680961540cf2229e015deeddf8e9426f3c6e9d30b68949a4428cac2d773.

The 4608-byte truncated gzip retained both thread and register notes.
RNEGA3101 data abort PC 0x811184d0 matched both records, LR 0x8128eba1,
r0 zero. The module note is absent. The inferred 0x58000 relocation
matches independent power and audio thread calls and the main thread's
branch from DlgConfigPerformanceTabClass::Load_Values to
PhysicsSceneClass::Are_Static_Projectors_Enabled. The matching dev339
ELF loads a byte at r0+240 immediately after CombatManager::Get_Scene.
The earlier provisional process ID was from the preceding build.

Dev340 uses saved/default performance fields when no scene exists.
The original host dialog opened three times before scene creation,
saved surface and geometry edits and preserved custom budgets on unrelated
edits. Live settings tests, both local joins, purchases, 17 TT resource
cases and 21 focused checks passed in logs/dev340-replays-215843.
Canonical checkpoint retained dev318's integrated host log.
570 tests with one skip, 32 supplemental passes, 699 ARM steps and
Vita3K install with hash verification and no emulator launch.
Backed up dev339 and verified three saves in build/device-backups/dev340-220519.
Physical dev340 SELF matched. The tester opened Configuration once and
joined Marathon manually at minimum detail. No synthetic input or retail
changes. See TT_PATCH_INTEGRATION.md for the reliable stream stall at 1450.

## Dev339 · 2026-12-18

TT receive scheduling and ordered queue insertion passed sanitizer and
offline fixtures. 570 primary tests with one skip and 32 supplemental
passes. Retained dev318 integrated host log. 699 ARM steps, Vita3K
install hash verified without launch. No physical dev339 test yet.

## Dev338 · 2026-12-18

Host loopback passed player replication and purchases with an 18.25 s
serviced delay. A suspended control failed with zero verified frames.
See TT_PATCH_INTEGRATION.md. Updated the frontend test to check service
before world completion and keep the original timeout assertions.
569 primary tests with one skip, 32 supplemental passes, retained dev318
integrated log, 699 ARM steps and verified Vita3K install without launch.
Build log in build/dev338-ci/canonical3.log. Approved physical dev338
join reached user-controlled Marathon gameplay on Complex. Frame 358
took 29.55 s. Broken connection returned to menu after 491 frames.
Investigating receive queue cost and bounded service under sustained load.

## Dev337 · 2026-12-18

569 primary tests with one skip, 32 supplemental passes, 699 ARM steps,
verified Vita3K install without launch. Two dev334 Marathon attempts timed
out at player assignment. Dev337 installed by VDB staged replacement with
three saves verified unchanged. Marathon resources took 90449 ms. Autumn
Valley reached WaitingPlayer and timed out with no players after 60 seconds.

## Dev336 · 2026-12-18

Six focused sanitizer probes passed. Canonical checkpoint ran 569 primary
tests with one skip and 32 supplemental passes, retained dev318 integrated
validation, built all 699 steps and verified the installed Vita3K SELF
without launch. Separately rebuilt host trace exercised 14 routes in each
of four Practice cycles. Physical dev334 returned to menu after 40438 frames.
32 silent buffers and vehicle views near 15 FPS remain open. No deployment.

## Dev335 · 2026-12-18

569 primary tests with one skip, 32 supplemental passes, retained dev318
integrated log, 699 ARM steps, Vita3K installed and SELF verified without
launch. Rebuilt the host-only driver separately for both switch directions.
Dev334 Practice artwork confirmed on device. Investigating repeated Obelisk
charges and stopped music. No dev335 physical deployment.

## Dev334 · 2026-12-18

The 699-step build and Vita3K install verified without launch. One of 569
main tests was skipped and 32 supplemental tests passed. The integrated
host log was retained from dev318. The fresh LAN sanitizer fixture passed.
The physical Vita verified the installed dev334 SELF and all three previous
save hashes. Both startup movies completed, the menu activated and the
title remained running. No input was sent. LAN enumeration, Practice
screens and performance are outside this startup result.

## Dev333 · 2026-12-18

699 ARM steps and the package manifest passed. The linked development ELF
includes the mixer wait diagnostic. Retry timing is unchanged. Three focused
checks passed, including sanitizer coverage. An isolated assisted M11 host
route reached terminal reset and menu return. This does not establish normal
campaign play or activation of the three disabled fodder spawners.
Vita3K verified the installed SELF without launch. After resumption the
physical Vita verified the same SELF and all three saves. The title crashed
before the intro. No dev333 Practice or menu acceptance.

## Dev330 Practice audio follow-up · 2026-12-18

The physical recording reached 36,360 frames at 47.407 FPS cumulative.
One silent buffer was already counted at frame zero. Across the following
19 silent buffers, nine occurred in 120-frame windows with no frame over
33 ms. From frame 26,040 to 36,360, all four new mixer lock misses occurred
in separate windows from the four frames over 50 ms. No output writes failed.
The counters cannot identify the lock owner. Keep retry timing unchanged
until contention duration and queue depth are measured. Five host tests
errored in the sandbox. All 24 audio checks and the output lifetime test
passed on an untraced rerun. See `build/dev332-ci/audio-native.log`.

## Dev332 · 2026-12-18

LAN now refreshes the WLAN address through NetCtl. VDB preflight checks the
target list as well as process status. The first 699-step build omitted menu
focus logging. After correcting the development flag, the 674-step rebuild
passed with both diagnostic strings in the ARM ELF. All 42 focused checks
passed. The main suite ran 569 tests with one skip and 32 supplemental tests
passed. Integrated host validation retained dev318 evidence. Vita3K installed
the rebuilt VPK and verified the SELF hash without launching.

Dev330 was still active at frame 26,040 in Practice. The GDI soldier was
stationary. See MULTIPLAYER_COMPATIBILITY.md for frame and audio timings.
Dev332 visual checks and LAN enumeration remain pending on hardware.

## Dev331 · 2026-12-18

The original team and purchase menus both render MenuBackDrop. WW3D now
forwards the requested clear after camera setup and restores the previous
vitaGL depth mask. The TT popup reports a missing identity before submission.
699 ARM steps, artifact checks and Vita3K install passed without emulator
launch. 22 focused checks passed. The host ran Skirmish00 purchases, soak
and round transition twice each. Physical visual review remains pending.

## Dev330 · 2026-12-18

Dev330 passed ARM packaging, the artifact manifest and Vita3K installation
without launch. Canonical validation retained dev318 integrated host evidence.
The main suite ran 569 tests with one skip plus 32 supplemental tests. All 16
TTFS tests passed separately with the engine factory and sanitizers enabled.
Four focused sanitizer tests passed. The native directory reader on Linux
returned 26 Renegade rows with TT addresses, maps and clocks. Jansson from
VitaSDK required an unsupported relocation. JsonCpp passed ELF conversion.

The paired Vita verified the installed SELF and unchanged hashes for all three
saves. The missing CA bundle was provisioned from the host's public Mozilla
roots. The browser logged 26 rows and opened review for rows 0 and 22. User
join attempts ended in ConnectionLost. The required TT identity was absent.
No automated game connection was requested. The physical Practice run loaded
Skirmish00 in 20.913 seconds and reached frame 6,840. The first frame took
729,981 microseconds. Six audio buffers missed the mixer lock by that point.
The user reported a transparent team selection background and LAN address
failure. See [evidence](MULTIPLAYER_COMPATIBILITY.md).

## Dev329 · 2026-12-18

Renegade Vita v3.5 [████████░░] 8/10 current evidence gates complete

The verified dev329 executable completed EA_WW (230 uploads, no drops)
and R_INTRO (474 uploads, one drop) on Vita. Both reported zero audio waits.
The main menu activated. The staged VPK matched the local package. Three
save hashes were unchanged. LiveArea refresh requires the full VPK.

The ARM build passed 698 steps and Vita3K installation without launch.
The primary suite ran 569 tests with one skip, plus 32 supplemental checks.
The retained integrated host log was dev318. Ten focused resource, popup
and IME checks passed separately. Visual review of movie geometry, footer,
credits and Direct IP focus is pending. No live join was attempted.

## Dev327 · 2026-12-18

Renegade Vita v3.5 [████████░░] 8/10 current evidence gates complete

The [dev326 physical cycle](DEV326_PHYSICAL_CYCLE.md) reached player control
in 13 mission replays and three checkpoints. Dev327 fills the Vita display
using the original frontend and loading layouts. Physical M02 QuickSave B
captures show content width increasing from 722 to 956 pixels. Saves matched
after both runs. Full campaign progression and live TT admission remain open.

## Dev326 LiveArea follow-up · 2026-12-18

The executable-only install left dev79 (03.51) in the installed SFO.
The full dev326 (03.55) VPK now uses the GitHub PNG verbatim. Only icon0
changed between packages. The canonical repack, Vita3K install and physical
VPK upload hash passed. VitaShell installation over the existing title and
visual confirmation are pending. Do not uninstall the title.

## Dev326 · 2026-12-18

Renegade Vita v3.5 [████████░░] 8/10 current evidence gates complete

Original client bandwidth event restored for LAN server receipt. Three
loopback cycles passed per normal and sanitizer run. The primary suite ran
568 tests with one skip. All 23 offline TTFS and navigator checks passed
separately with the engine probe enabled. Dev325 is superseded diagnostic
evidence only. Dev326 has the remote navigator enabled. Paired VDB verified
the dev306 backup and three saves with no pending startup or jump request.
After a segment layout correction the canonical retry passed 675 steps,
artifact checks and Vita3K installation without launch. Paired VDB installed
the matching SELF and reverified all saves. No physical gameplay run yet.

## Dev324 host diagnostics · 2026-12-18

Renegade Vita v3.5 [████████░░] 8/10 current evidence gates complete

Six accelerated Practice rounds now require the original win screen, populated
team lists, score/reason/next-map text, dialog closure, original core restart
and retained player binding.  Production and ASan same-map Skirmish00 replays
passed; a distinct-map rotation reached `C&C_City.mix` with both vehicle
factories, active audio and no decode failures.  No replacement victory or
round logic was added.  Dev318 remains the latest ARM/Vita3K package and dev306
the physical baseline.  Next exercise offline TT/LAN session boundaries;
Practice pixels, physical pacing and live interoperability remain open.

## Dev323 host diagnostics · 2026-12-18

Renegade Vita v3.5 [████████░░] 8/10 current evidence gates complete

Two complete assisted [M11 finale routes](campaign/M11_READINESS.md) passed
through Petrova, the keycard, Sydney's original rally choices, all four missile
silo lifts, the console, mission success, Score dialog, finale-movie boundary,
terminal reset and main-menu return. Two active-escort save/reload runs restored
Sydney's identity, action, observers, health and exact position and then reached
the same victory. An ASan build completed the route without an address error;
LeakSanitizer remains unavailable under the traced execution wrapper and is not
claimed. Dev318 remains the latest ARM/Vita3K package and dev306 the physical
baseline. Next retain the evidence and continue campaign/mode closure; M11
visual and physical acceptance remain open.

## Dev322 host diagnostics · 2026-12-18

Renegade Vita v3.5 [████████░░] 8/10 current evidence gates complete

Two assisted [M10 routes](campaign/M10_READINESS.md) completed the original
key, three-gate, three-building, cinematic beacon and victory chain, then
loaded M11 with carried inventory. Two mid-base save/reload routes restored
all 548 observers, objectives, building health and gate animation state before
the same victory under ASan/LSan. Dev318 remains the latest ARM/Vita3K package
and dev306 the physical baseline. Next close the complete M11 authored finale
route and checkpoint behavior; M10 visual and physical acceptance remain open.

## Dev321 host diagnostics · 2026-12-18

Renegade Vita v3.5 [████████░░] 8/10 current evidence gates complete

Two assisted [M09 active-escort reloads](campaign/M09_READINESS.md) restored
Mobius's identity, transform, health, action, observer/follow scripts, objective
state and both containment keys, then reached original surface, evac and
victory under ASan/LSan. Dev318 remains the latest ARM/Vita3K package and
dev306 the physical baseline. Next begin M10's authored path and checkpoint
coverage; M09 visual and physical acceptance remain open.

## Dev320 host diagnostics · 2026-12-18

Renegade Vita v3.5 [████████░░] 8/10 current evidence gates complete

Two assisted [M09 routes](campaign/M09_READINESS.md) crossed both containment
keys, the lab door, three original elevators, suit/midtro, surface and evac,
then reached M10 with carried inventory under ASan/LSan. A separate fresh M09
save/reload passed, but active-escort reload and physical/visual evidence remain
open. Dev318 remains the latest ARM/Vita3K package and dev306 the physical
baseline. Next exercise an active Mobius-escort checkpoint before moving to
M10's authored path.

## Dev319 host diagnostics · 2026-12-18

Renegade Vita v3.5 [████████░░] 8/10 current evidence gates complete

Three assisted [M08 routes](campaign/M08_READINESS.md) passed under sanitizers:
uninterrupted M09 handoff, midtro save/reload and live-Raveshaw save/reload.
Captivity loadout, objectives 801–803, the full midtro and the original boss
death owner were observed. Dev318 remains the latest ARM/Vita3K package and
dev306 the physical baseline. Next exercise M09's lab, Mobius escort, suit,
weather, save/reload and M10 handoff.

## Dev318 · 2026-12-18

Renegade Vita v3.5 [████████░░] 8/10 current evidence gates complete

Three assisted [M07 routes](campaign/M07_READINESS.md) passed under sanitizers:
uninterrupted M08 handoff, mid-evacuation save/reload and countdown save/reload.
The last route recorded all five climbs, departure, both park targets and
victory. An LP64 host over-read in save-description UTF-16 parsing was fixed at
the libc boundary, and selected short-wchar imports were eliminated. All 697
ARM steps and Vita3K install/hash verification passed. Dev306 remains the last
physical baseline; dev318 was not deployed or launched. Next exercise M08's
captivity, escape and mission handoff through fresh save/reload routes.

## Dev317 host diagnostics · 2026-12-18

Renegade Vita v3.5 [███████░░░] 7/10 content evidence gates complete

Two assisted [M06 runs](campaign/M06_READINESS.md) recorded all thirteen
Sydney arrivals, Mendoza victory and five weapons restored in M07. Lab
and boss reloads also reached victory on the shorter route. Dev312 remains
the latest ARM package and dev306 the physical baseline. Next test M07
Dead6 assembly, the nuclear countdown and checkpoint continuity.

## Dev316 host diagnostics · 2026-12-18

Renegade Vita v3.5 [███████░░░] 7/10 content evidence gates complete

Two assisted [M05 runs](campaign/M05_READINESS.md) completed Town Square,
Gunner's cinematic, the other rescues and cathedral victory. M06 loaded
with all three weapons. [M04](campaign/M04_READINESS.md) reached M05 with
assisted return fire after three attempts without it stopped. Dev312 is
the latest ARM package and dev306 the physical baseline. Next test the
M06 war room computer, keycard, scientists and Sydney's escort.

## Dev315 host diagnostics · 2026-12-18

Renegade Vita v3.5 [███████░░░] 7/10 content evidence gates complete

Two assisted [M05 checkpoint runs](campaign/M05_READINESS.md) preserved
Hotwire and Deadeye rescues and completed Patch's briefing and the cathedral
battle after reload. Standard M05 reload passed. Dev312 remains the latest
ARM package and dev306 the physical baseline. Next test Town Square and
Gunner's departure through the original mid-mission cinematic.

## Dev314 host diagnostics · 2026-12-18

Renegade Vita v3.5 [███████░░░] 7/10 content evidence gates complete

The [M04 rescue and rally](campaign/M04_READINESS.md) reached the original
win callback and M05 loaded with both weapons. Two of three separate
cinematic reload runs won. One ended in enemy fire. The host supplied
positioning and damage. Dev312 remains the latest ARM build and dev306
the physical baseline. Next test the M05 rescues, Patch's conversation
and the cathedral battle.

## Dev313 host diagnostics · 2026-12-18

Renegade Vita v3.5 [███████░░░] 7/10 content evidence gates complete

Four [M04 sabotage tests](campaign/M04_READINESS.md) passed across reload
with the player alive. The [M03 beach rays](campaign/M03_READINESS.md)
were obstructed. Other firing positions remain untested. Dev312 remains
the latest ARM package and dev306 the last physical test. Next exercise
M04 prisoner rescue, officer objectives and the rally check.

## Dev312 · 2026-12-18

Renegade Vita v3.5 [███████░░░] 7/10 content evidence gates complete

Both [M03 cannon outcomes](campaign/M03_READINESS.md) left the boat idle
inside the withdrawal radius in assisted host runs. The pending Orca strike
survived reload. Early withdrawal from the beach still stopped short.
All 697 ARM steps and Vita3K installation passed. Dev306 remains on the
physical Vita. Next verify where ordinary play can trigger early withdrawal.

## Dev310 · 2026-12-18

Renegade Vita v3.5 [███████░░░] 7/10 content evidence gates complete

The [M03 gunboat](campaign/M03_READINESS.md) now uses direct offshore
steering on both route legs. Both cannon entrances passed short host
runs. The full navigation test needed player health refills after reload.
The ARM build and Vita3K install passed. Dev306 remains on the physical
Vita. Normal campaign progression and the cannon outcome remain open.

## Dev309 · 2026-12-18

Renegade Vita v3.5 [███████░░░] 7/10 content evidence gates complete

The [M03 gunboat](campaign/M03_READINESS.md) keeps its beach order through
two inlet target deaths spanning a host save and reload. Both objectives
appeared in sequence. All 697 ARM steps and Vita3K install verification
passed. Dev306 remains the last physical test. Next trace the authored
village and cannon orders through normal mission progression.

## Dev306 · 2026-12-18

Renegade Vita v3.5 [███████░░░] 7/10 content evidence gates complete

[Physical navigator test](DEV305_NAVIGATOR.md) passed M02 QuickSave B to
M03 replay and back via title-local Start. All three save hashes matched.
Dev306 remains installed and stopped. Canonical build and Vita3K readback
passed. Next verify normal M03 objective progression separately from replay.
The remote input flag must be enabled before a new diagnostic launch.

## Dev304 · 2026-12-18

Renegade Vita v3.5 [███████░░░] 7/10 current evidence gates complete

Implemented an opt-in remote mission/checkpoint navigator that performs normal
session teardown before original replay/save re-entry. Eleven focused tests, ARM
compile/link, SELF/VPK packaging, identity and Vita3K hash readback passed. The
canonical host suite is not accepted: the traced runner blocked LSan and the
TTFS host probe lacked curl headers. No physical deployment occurred. Next:
authorize a title-scoped dev304 hardware test, jump to one later mission and
one existing checkpoint, then verify matching runtime logs and preserved saves.

## Dev303 · 2026-12-18

Renegade Vita v3.5 [███████░░░] 7/10 current evidence gates complete

The original M11 Score dialog, exact finale movie request, terminal campaign
reset and main-menu return passed under ASan. Sixty-eight focused tests, 555
canonical tests, 31 supplemental checks and all 697 ARM steps passed. Vita3K
installed and hash-verified the package without launch. No physical deployment.
Next close full-mission authored behavior and physical finale playback evidence.

## Dev301 · 2026-12-18

Renegade Vita v3.5 [███████░░░] 7/10 current evidence gates complete

Validated twelve campaign save pairs, eleven original autosaves, five
M11 reload soaks and invalid inventory recovery. ARM packaging and Vita3K
installation passed. Next exercise the authored campaign intermission chain
and continue later-mission gameplay closure.

## Dev300 · 2026-12-18

Renegade Vita v3.5 [███████░░░] 7/10 current evidence gates complete

The M02 host benchmark avoided 32 first-use archive lookups in eight
paired trials. All campaign map sound comparisons, Practice rotation,
offline TT vehicle checks and Vita3K installation passed. Next verify
campaign identity in host saves.

## Dev299 · 2026-12-18

Renegade Vita v3.5 [███████░░░] 7/10 current evidence gates complete

Fixed WWAudio bucket growth and repeated 24 host campaign restarts under
sanitizers. ARM packaging and Vita3K verification passed. Next measure
first-use audio reads on M02.

## Dev298 · 2026-12-17

Renegade Vita v3.5 [███████░░░] 7/10 current evidence gates complete

Cleared stale spawners on unload. Six Practice transitions and twelve
campaign save/reload pairs passed under sanitizers. ARM packaging and
Vita3K install verification passed. Next exercise campaign Restart.

## Dev297 · 2026-12-17

Renegade Vita v3.5 [███████░░░] 7/10 current evidence gates complete

Offline delayed owner and purchase lock tests passed alongside M09,
Practice and purchases. ARM packaging and Vita3K installation passed.
Next verify player continuity and archive changes across different maps.

## Dev296 · 2026-12-17

Renegade Vita v3.5 [███████░░░] 7/10 current evidence gates complete

M09 now suppresses an old timer's duplicate door check after re-entry.
All twelve host reloads matched player state, inventory, objective records
and 5,678 script bindings. Four extended unattended routes lost the player
after death. Next investigate TT vehicle ownership when soldiers arrive late.

## Dev295 · 2026-12-17

Renegade Vita v3.5 [███████░░░] 7/10 current evidence gates complete

The borrowed path solver remap fixed the M03 reload leak. All twelve campaign
reloads and 28 offline restarts across 14 maps passed ASan and LSan.
Next compare objectives, inventory, player vitals and script bindings.

## Dev294 · 2026-12-17

Renegade Vita v3.5 [███████░░░] 7/10 current evidence gates complete

Two Skirmish00 restarts and 7,200 soak frames passed ASan and LSan.
All 697 ARM steps and Vita3K installation passed. No physical deployment.
Next work covers the M03 reload leak and City base continuity.

## Dev293 candidate · 2026-12-17

Restore host-verifiable retail-width campaign saves without changing Vita wire semantics. The 64-bit host now assigns deterministic 32-bit tokens to pointer identities, uses the same token for factories and references, and retains native four-byte pointer behavior on Vita. The migrated staging tree also normalizes source-file modes.

Renegade Vita v3.5 [███████░░░] 7/10 current evidence gates complete

All twelve retail campaign entries (M01–M11 and M13) completed a fresh 600-frame run, wrote a new isolated save, reloaded it, restored the player, completed another 600 frames and tore down with ASan enabled. All exits were zero. 66 focused checks and 20 host self-tests passed. Canonical validation passed 555 primary and 26 supplemental checks; all 697 ARM steps and the 18-entry package manifest passed. Vita3K installed SELF `31b0973d…0a545e` and verified it without launch. VPK `ae659a85…46674f`; ELF `f42685e4…6ef51`. Daybreak's traced execution wrapper prevents LeakSanitizer completion, so leak-enabled acceptance remains pending under Astra. No physical deployment.

## Dev292 · 2026-12-17

Release Sakura’s weapons and restore Practice dialog input on the host. See [DEV292_SAKURA_AND_PRACTICE.md](DEV292_SAKURA_AND_PRACTICE.md). Dev287 remains the public release. Dev285 remains the latest physical run.

Renegade Vita v3.5 [██████░░░░] 6/10 content evidence gates complete

64 focused checks, 20 host self-tests, 583 canonical checks and 697 ARM steps passed. Vita3K verified the install without launch. No hardware result. New host saves in the experimental dev293 M02 and M03 reload probe still fail during restoration. Full campaign progression, extended Practice matches, physical performance and live TT play remain open.

## Dev291 · 2026-12-17

Recover delayed TT vehicle occupants. See [DEV291_TT_VEHICLE_SEATS.md](DEV291_TT_VEHICLE_SEATS.md). Dev287 remains the public release. Dev285 remains the latest physical run.

Renegade Vita v3.5 [██████░░░░] 6/10 content evidence gates complete

64 focused checks, 20 host self-tests, 583 canonical checks and 697 ARM steps passed. Vita3K verified the install without launch. No hardware result. TT seat order is covered by isolated tests. Cross-round ownership and late arrivals in a live TT session remain unverified. Dev290 host runs exposed M03 weapon leaks and missing host WWUI setup in Practice and purchase tests.

## Dev290 · 2026-12-17

Campaign, Practice and multiplayer shortcut releases. See [DEV290_SELECT_SHORTCUTS.md](DEV290_SELECT_SHORTCUTS.md). Dev287 remains the public release. Dev285 remains the latest physical run.

Renegade Vita v3.5 [██████░░░░] 6/10 content evidence gates complete

63 focused checks, 20 host self-tests, 583 canonical checks and 697 ARM steps passed. Vita3K verified the install without launch. No hardware result. Physical controller timing, PSTV, live TT chat and radio delivery remain unverified. Later missions and full Practice matches still require integrated testing.

## Dev289 · 2026-12-17

Campaign save restoration and alarm targeting. See [DEV289_CAMPAIGN_RESUME.md](DEV289_CAMPAIGN_RESUME.md). Dev287 remains the public release. Dev285 remains the latest physical run.

Renegade Vita v3.5 [██████░░░░] 6/10 content evidence gates complete

48 focused checks, 20 host self-tests, 583 canonical checks and 697 ARM steps passed. Vita3K verified the install without launch. No hardware result. Full save reloads, audio callbacks, AI behavior in later missions, Practice and live TT compatibility remain unverified. Old saves cannot reconstruct dynamic state they never recorded.

## Dev288 · 2026-12-17

M07 tank orders, base defense audio and multiplayer spawn readiness. See [DEV288_CAMPAIGN_AND_ROUNDS.md](DEV288_CAMPAIGN_AND_ROUNDS.md). Dev287 remains the public release. Dev285 remains the latest physical run.

Renegade Vita v3.5 [██████░░░░] 6/10 content evidence gates complete

46 focused checks, 20 host self-tests, 583 canonical checks and 697 ARM steps passed. Vita3K verified the install without launch. No hardware result. Verify M07 tank targeting, Skirmish defenses, LAN hosting and TT round changes on hardware. The script audit still has 21 unresolved bindings. Save and reload coverage is incomplete.

## Dev287 packaged — 2026-12-17

Renegade Vita v3.5 [██████░░░░] 6/10 content evidence gates complete

Dev287 defers single-pass static source-alpha meshes with depth writes disabled. See DEV287_STATIC_ALPHA.md. Dev285 is the latest physical run on M02. The tester confirmed the logo.
35 focused checks and 583 canonical checks passed with the retained dev258 archive probe. All 697 ARM steps passed. Vita3K installed the hash-matched SELF without launch.

Hardware comparison remains open for M02 gantries, lift, door and weapon loading. Profile sound reads, C4, impacts and save latency.

## Dev286 packaged — 2026-12-17

Renegade Vita v3.5 [██████░░░░] 6/10 content evidence gates complete

Dev286 prepares carried weapon views and delays translucent door and lift draws. See DEV286_CAMPAIGN_LOADING.md. Dev285 is the latest physical run on M02. The tester confirmed the logo.
33 focused checks and 583 canonical checks passed with the retained dev258 archive probe. All 697 ARM steps passed. Vita3K installed the hash-matched SELF without launch.

Verify M02 weapon switching, glass and lift floor. Investigate the Obelisk catwalk and first-frame audio spike.

## Dev285 packaged — 2026-12-17

Renegade Vita v3.5 [██████░░░░] 6/10 content evidence gates complete

Dev285 queues the main-menu logo after the opaque background using WW3D static sorting. See DEV285_LOGO_ORDER.md. The tester confirmed the logo on the physical Vita. QuickSave B was selected after activation. No automated input or campaign assessment. Dev269 remains the last analyzed gameplay run.
53 focused checks and 583 canonical checks passed with the retained dev258 archive probe. All 697 ARM steps passed. Vita3K installed the hash-matched SELF without launch.

The logo defect is closed for dev285 main menu startup. Verify M06 and M08 bosses, M10 dialogue, gameplay timing and the complete campaign separately.

## Dev284 packaged — 2026-12-17

Renegade Vita v3.5 [██████░░░░] 6/10 content evidence gates complete

Dev284 corrects crossed M06 and M08 boss animation events, stale WW3D bone access and post-damage player checks. See DEV284_BOSS_ANIMATION.md. Physical dev284 startup and Quit verified. Tester confirmed the logo is missing. Dev269 remains the last physical campaign run.
198 focused checks and 583 canonical checks passed with the retained dev258 archive probe. All 697 ARM steps passed. Vita3K installed the hash-matched SELF without launch.

Verify M06 and M08 boss attacks, contact, explosions and mission handoff on hardware. M10 dialogue and gameplay performance still require physical comparison.

## Dev283 packaged — 2026-12-17

Renegade Vita v3.5 [██████░░░░] 6/10 content evidence gates complete

Dev283 fixes M10 dialogue selection, positional audio after radius changes and invalid lighting inputs. See DEV283_CAMPAIGN.md. Dev282 verified startup and Quit on hardware. Dev269 remains the last physical campaign run.
71 focused checks and 583 canonical checks passed with the retained dev258 archive probe. All 697 ARM steps passed. Vita3K installed the hash-matched SELF without launch.

Check M10 troop dialogue, left/right balance and material rendering on hardware. No frame-rate improvement or full campaign completion is established.

## Dev282 packaged — 2026-12-17

Renegade Vita v3.5 [██████░░░░] 6/10 content evidence gates complete

Dev282 restores M02 home orders, redirects active escort movement and frees abandoned cover. See DEV282_SQUAD_MOVEMENT.md.
Physical dev282 installed and verified. Both movies completed, the main menu activated and Quit exited cleanly. Saves unchanged. Dev269 remains the last gameplay run. See DEV282_PHYSICAL_STARTUP.md.
22 focused checks and 583 canonical checks passed with the retained dev258 archive probe. All 697 ARM steps passed. Vita3K installed the hash-matched SELF without launch.

After hardware approval compare M01 escorts, fresh M02 recalls and M08 patrols. Older saves may contain invalid home positions. The M04 mess hall reinforcement handler is unresolved.

## Dev281 packaged — 2026-12-17

Renegade Vita v3.5 [██████░░░░] 6/10 content evidence gates complete

Dev281 fixes innate soldiers retaining dead targets over living opponents. See DEV281_NPC_TARGETING.md. Dev269 remains the latest physical run.
20 focused checks passed. Canonical validation passed 582 checks and skipped one archive test. All 16 archive tests passed separately with the dev258 engine probe. All 697 ARM steps passed. Vita3K installed the hash-matched SELF without launch.

Verify replacement attack timing, cover use and dialogue on M01 and M02 after device approval. Retail equivalence and the scripted AI gaps remain open.

## Dev280 packaged — 2026-12-17

Renegade Vita v3.5 `[██████░░░░] 6/10 current content evidence gates complete`

Dev280 reuses uniform WW3D pass state and clears stale constant material colors on generation wrap and shutdown. Host median submission time fell 28–29% on uniform and about 6% on mixed fixtures. See DEV280_PERFORMANCE.md.
55 focused tests, 583 canonical checks and 697 ARM steps passed. Vita3K verified without launch. Latest physical run is dev269.

Compare matched M01 and M02 routes on hardware after authorization. Check swap time, simulation, render cost, audio gaps, memory and materials.

## Dev279 packaged — 2026-12-17

Renegade Vita v3.5 `[██████░░░░] 6/10 current content evidence gates complete`

Dev279 validates cached mesh lighting directly. The existing presentation window now reports total and peak swap time per 120 presents. See DEV279_PERFORMANCE.md.
88 focused tests, 583 canonical checks and 697 ARM steps passed. Vita3K verified without launch. Latest physical run is dev269.

Check uniform mesh passes and cache lifetime. Compare the dev269 route against a matched physical candidate when authorized.

## Dev278 packaged — 2026-12-17

Renegade Vita v3.5 `[██████░░░░] 6/10 current content evidence gates complete`

Dev278 reuses logical MIX member positions. M01 host raw position queries fell from 47,395 to 18,172. The asset audit now accounts for the campaign’s full MIX mount set. See DEV278_PERFORMANCE.md.
35 focused tests, 583 canonical checks and 697 ARM steps passed. Vita3K verified without launch. Latest physical run is dev269.

Compare M02 at frames 962 and 5042, isolate the submission and presentation costs, then repeat the same campaign routes on authorized hardware.

## Dev277 packaged — 2026-12-17

Renegade Vita v3.5 `[██████░░░░] 6/10 current content evidence gates complete`

Dev277 reduces audio peak calculations while holding the mixer lock. The ARM compiler vectorized both reductions. Median host mixer cost improved in 71 of 72 paired runs. See DEV277_PERFORMANCE.md.
50 focused tests, 583 canonical checks and 697 ARM steps passed. Vita3K verified without launch. Latest physical run is dev269.

On authorized hardware, compare M01 and M02 saves with dev269, including silent blocks per write, recovery counts, frame times, stream reads and the menu logo.

## Dev276 packaged — 2026-12-17

Renegade Vita v3.5 `[██████░░░░] 6/10 current content evidence gates complete`

Dev276 refreshes audio and memory on level entry, defers optional samples during mixer contention and times stream reads and preparation. See DEV276_PERFORMANCE.md.
50 focused tests, 583 canonical checks and 697 ARM steps passed. Vita3K verified without launch. Latest physical run is dev269.

Compare the dev269 M01 and M02 save routes on authorized hardware, including the menu logo, sample deferrals and stream timings.

## Dev269 physical session closed on host — 2026-12-17

The player reached M02 before the scientists and Möbius and confirmed pause and sleep. The last reload checkpoint covered 31,080 frames. No exit or M02 completion was verified. See [physical session](DEV269_PHYSICAL_CAMPAIGN.md).


## Dev275 packaged — 2026-12-17

Renegade Vita v3.5 `[██████░░░░] 6/10 current content evidence gates complete`

Dev275 reads the four internal vitaGL pools once per snapshot and preserves the mesh reserve check. See DEV275_PERFORMANCE.md.
8 focused tests, 583 canonical checks and 697 ARM steps passed. Vita3K verified without launch. Latest physical run is dev269.

Compare physical sample peaks, audio lock recovery, visible logo, mesh allocation and frame intervals against dev269.

## Dev274 packaged — 2026-12-17

Renegade Vita v3.5 `[██████░░░░] 6/10 current content evidence gates complete`

Dev274 releases WWAudio file objects after failed opens. Both original M01 host cycles passed. See DEV274_PERFORMANCE.md.
2 focused tests, 583 canonical checks and 697 ARM steps passed. Vita3K verified without launch. Latest physical run is dev269.

Consolidate repeated VitaGL memory walks, preserve pool totals and reserve decisions, then measure on the same route.

## Dev273 packaged — 2026-12-17

Renegade Vita v3.5 `[██████░░░░] 6/10 current content evidence gates complete`

Dev273 retries a mixer lock released during a low queue reading without sleeping. See DEV273_PERFORMANCE.md.
42 focused tests, 583 canonical checks and 697 ARM steps passed. Vita3K verified without launch. Latest physical run is dev269.

Compare recovered_low and silence on a matched route and check stream file ownership on open failure.

## Dev272 packaged — 2026-12-17

Renegade Vita v3.5 `[██████░░░░] 6/10 current content evidence gates complete`

Dev272 retains interleaved sound images within the same 320 KiB budget. See DEV272_PERFORMANCE.md.
41 focused tests, 583 canonical checks and 697 ARM steps passed. Vita3K verified without launch. Latest physical run is dev269.

Test contention recovery and compare frame tails, memory and visual fidelity on the same route.

## Dev271 packaged — 2026-12-17

Renegade Vita v3.5 `[██████░░░░] 6/10 current content evidence gates complete`

Dev271 reuses complete repeated MIX WAVE reads and preserves idle PCM effects when admission cannot succeed. See DEV271_PERFORMANCE.md.
41 focused tests, 583 canonical checks and 697 ARM steps passed. Vita3K verified without launch. Latest physical run is dev269.

Compare dev271 against the dev269 M01 quicksave route and M02 entry, including logo, memory and sound.

## Dev270 packaged — 2026-12-17

Renegade Vita v3.5 `[██████░░░░] 6/10 current content evidence gates complete`

Dev270 enables direct retail reads and archive size reuse. The original menu logo plane uses per-corner submission. See DEV270_PERFORMANCE.md.
27 focused tests, 583 canonical checks and 697 ARM steps passed. Vita3K verified without launch. Latest physical run is dev269.

Compare the same M01 quicksave. Check the menu logo, Add_Sound spikes and audio submission results.

## Dev269 packaged — 2026-12-17

Renegade Vita v3.5 `[██████░░░░] 6/10 current content evidence gates complete`

Dev269 reduces MPEG refill bursts and speeds up small save writes. The player is testing on Vita. See DEV269_PERFORMANCE.md.
25 focused tests, 583 canonical checks and 697 ARM steps passed. Vita3K verified without launch. Paired VDB confirmed the executable hash and launch.

Inspect the captured frame and audio logs and trace the logo through the renderer.

## Dev268 packaged — 2026-12-17

Renegade Vita v3.5 `[██████░░░░] 6/10 current content evidence gates complete`

Dev268 lets idle effect decodes yield the mixer, reuses cached PCM, reserves ADPCM space and defers new static mesh cache work after 2 ms. See DEV268_PERFORMANCE.md.
74 sanitizer probes, 1,693 Python contracts, 583 canonical checks and
697 ARM steps passed. Vita3K verified without launch. No dev268 deployment.

Compare dev268 on the same M13 and M01 device route including dialogue, tank entry, the Nod base and saves. Check audio write and silent counts, deferred meshes and upload timing.

## Dev267 packaged — 2026-12-17

Renegade Vita v3.5 `[██████░░░░] 6/10 current content evidence gates complete`

Dev267 lets existing voices play during nested stream reads and decoding. The forced host replay mixed 3,420/3,420 buffers, up from zero. See DEV267_AUDIO.md.
74 sanitizer probes, 1,693 Python contracts, 583 canonical checks and
697 ARM steps passed. Vita3K verified without launch. No dev267 deployment.

Compare silent buffers per write, dialogue onset, tank entry and destruction on the dev265 route. Evaluate cache mode 2 separately.

## Dev266 packaged — 2026-12-16

Renegade Vita v3.5 `[██████░░░░] 6/10 current content evidence gates complete`

On physical Vita, dev265 completed M13 and M01, entered M02 and returned to LiveArea via Quit. Dev266 maps the M01 ladder prompt to Triangle locally. See DEV265_PHYSICAL_CAMPAIGN.md.
74 sanitizer probes, 1,693 Python contracts, 583 canonical checks and
697 ARM steps passed. Vita3K verified without launch. No dev266 deployment.

Time audio preparation under outer locks and compare the same dialogue and destruction sequences before changing synchronization.

## Dev265 packaged — 2026-12-16

Renegade Vita v3.5 `[██████░░░░] 6/10 current content evidence gates complete`

Dev265 restores the stock medium gun material at middle distance, resolves tank effect filenames and expands frame profiling. See DEV265_TANK_EFFECTS.md.
74 sanitizer probes, 1,693 Python contracts, 583 canonical checks and
697 ARM steps passed. Vita3K verified without launch. No dev265 deployment.

Compare dev265 against the physical dev259 campaign route and retain the existing autosave.

## Dev264 packaged — 2026-12-16

Renegade Vita v3.5 `[██████░░░░] 6/10 current content evidence gates complete`

Dev263 moved sound storage reads outside the mixer lock. Dev264 repaired ring and sphere cleanup and aligned host effect loaders with Vita. See DEV264_AUDIO_EFFECTS.md.
74 sanitizer probes, 1,691 Python contracts, 583 canonical checks and
697 ARM steps passed. Vita3K verified without launch. No dev264 deployment.

Check authored effect paths and medium tank materials.

## Dev262 packaged — 2026-12-16

Renegade Vita v3.5 `[██████░░░░] 6/10 current content evidence gates complete`

Dev262 restores the original Quit confirmation and shares the menu
coordinate system during death and failure popup creation. Back and Quit
dispatched correctly across two sanitized host cycles with 1,800 M01
frames each. See [the popup and performance review](DEV262_POPUPS.md).
74 sanitizer probes, 1,690 Python contracts, 583 canonical checks and
697 ARM steps passed. Vita3K verified without launch. No dev262 deployment.

Compare original sound-buffer loads and dynamic rendering under a fixed
replay. Test the physical popup routes and M01 → M02 on the next approved run.

## Dev261 packaged — 2026-12-16

Renegade Vita v3.5 `[██████░░░░] 6/10 current content evidence gates complete`

The tester reached M01 on dev259. Session 2 ran 20,309 frames before
the return to the menu. Quit required manual LiveArea closure.
Dev261 adds bounded audio retries, mix telemetry and Vita/PSTV hints.
See [campaign review and timing](DEV261_CAMPAIGN_REVIEW.md).
74 sanitizer probes, 1,690 Python contracts, 583 canonical checks and
697 ARM steps passed. Vita3K verified without launch. No dev261 deployment.

Restore the original Quit template and align popup creation with menu rendering.

## Dev260 packaged — 2026-12-16

Renegade Vita v3.5 `[██████░░░░] 6/10 current content evidence gates complete`

Physical dev259 progressed from New Campaign through M13 and the
tester-observed cinematic into M01 in one process. The Vita created an
863,983-byte autosave. Dev260 changes first-use logging only. It has
not replaced the running dev259 game. See [physical campaign evidence](DEV260_RENDERER_LOG.md).
74 sanitizer probes, 1,690 Python contracts, 583 canonical checks and
697 ARM steps passed. Vita3K verified without launch. Dev260 was not deployed.

Continue monitoring the dev259 hardware session. Preserve the
flight recorder before a new level or relaunch replaces it.

## Dev259 physical campaign started — 2026-12-16

Renegade Vita v3.5 `[██████░░░░] 6/10 current content evidence gates complete`

The user authorized the physical run and owns all gameplay input.
The paired Vita launched the verified dev259 SELF after a hash-checked
backup of the prior executable, two quicksaves and the input config.
The frontend selected M13 without loading a save. Level loading took
33,138 ms to first frame. The flight recorder showed control enabled
at frame 6,954. No campaign acceptance yet. Hardware evidence is under
`build/device-evidence/dev259-20261216-202029/`.

The 4 MiB runtime log capped after the frame 5,880 sample. Repeated
first-use renderer messages used 3,410,837 bytes beyond their first
occurrences. Continue monitoring the separate flight recorder. No
device restart or change to gameplay input for the logging fix.

## Dev259 packaged — 2026-12-16

Renegade Vita v3.5 `[██████░░░░] 6/10 current content evidence gates complete`

Two sanitized Steam host diagnostics reached M02 selection through
M13 and M01 with a single nearby gate interaction. The host supplied
M13 timer events, M01 interactions and movie completion. No M02 load.
See [the campaign handoff report](DEV259_CAMPAIGN_TRANSITIONS.md).
74 sanitizer probes, 1,690 Python contracts, 583 canonical checks and
697 ARM steps passed. Vita3K verified without launch. No deployment.

Next, verify the no-responder M01 case against original behavior.
M02 loading and device play remain outside the diagnostic permission.

## Dev258 packaged — 2026-12-16

Renegade Vita v3.5 `[██████░░░░] 6/10 current content evidence gates complete`

Stock Steam M13 and M01 each ran two host startup and reload cycles.
Retail load widths, post-load callbacks, speech lookup and WWUI sizing
are corrected. See [the diagnostic report](DEV258_CAMPAIGN_STARTUP.md).
74 sanitizer probes, 1,690 Python contracts, 583 canonical checks and
697 ARM steps passed. Vita3K verified without launch. No deployment.

Next, integrate the score dialog fix and preserve 32-bit logical sound IDs.

## Dev257 packaged — 2026-12-16

Renegade Vita v3.5 `[██████░░░░] 6/10 current content evidence gates complete`

[Dev257](DEV257_CAMPAIGN_TEARDOWN.md) restores the original teardown
after split Vita loads. Three aborted host loads left zero radar markers
after each cleanup. Dev256 retained one, two and then three.
74 sanitizer probes, 1,690 Python contracts, 583 canonical checks and
697 ARM steps passed. Vita3K verified without launch. No deployment.

Next trace the M13 score to M01 load handoff and the first M01 mission
callbacks against the last recorded stall. Keep the Hand of Nod exit
events separate from the church evacuation. Preserve the play-test hold.

## Dev256 packaged — 2026-12-16

Renegade Vita v3.5 `[██████░░░░] 6/10 current content evidence gates complete`

[Dev256](DEV256_CONVERSATION_TIMING.md) defers dialogue created by
a completion callback to the next frame. All ten host cases passed.
74 sanitizer probes, 1,690 Python contracts, 583 canonical checks and
697 ARM steps passed. Vita3K verified without launch. No deployment.

Next integrate build/dev257-ci/desired.patch. Compare the staged file
with build/dev257-ci/combatgmode.cpp and rerun ownership.py.

## Dev255 packaged — 2026-12-16

Renegade Vita v3.5 `[██████░░░░] 6/10 current content evidence gates complete`

First-run audio levels and interrupted save recovery are in the native
package. 74 ASan/UBSan probes with leak checks, 1,690 Python tests and
583 canonical checks passed. All 697 ARM steps and the Vita3K installed
SELF verified. Paired VDB responded with the title stopped. No launch or
deployment. Integrated play remains held.

Next integrate the isolated dialogue timing correction. The new host probe
failed one of ten cases before the correction and passed all ten after it.

## Dev254 packaged — 2026-12-16

Renegade Vita v3.5 `[██████░░░░] 6/10 current content evidence gates complete`

The registry now keeps the next quicksave slot under user/config. The
dev253 failure and dev254 recovery were reproduced across host processes.
73 ASan/UBSan probes with leak checks, 1,690 Python tests and 583 canonical
checks passed. The 697-step native build and Vita3K install verified.
No launch. The paired Vita check recovered at 21:54 UTC with broker 1.6
and RNEGA3101 stopped. No deployment. Integrated play remains held.

Next restore original first-run audio volumes. The candidate-local host
experiment preserved saved settings while correcting all four defaults.

## Dev253 packaged — 2026-12-16

Renegade Vita v3.5 `[██████░░░░] 6/10 current content evidence gates complete`

Host audio timing passed on 49 of 49 looped M01 files. WWAudio retained
10 ms without replaying the previous sound after a failed load. All 73
sanitizer probes, 1,689 Python tests and 582 canonical checks passed.
The 697-step ARM build and Vita3K install verified. No launch. The paired
VDB status check failed before deployment.

Next trace the unresolved M01 evacuation attachments back to their
original owners. Keep the 23 script items open and integrated play held.

## Dev252 packaged — 2026-12-16

Renegade Vita v3.5 `[██████░░░░] 6/10 current content evidence gates complete`

Dev252 recovered startup callbacks for 27/27 isolated retail records and
restored six vehicle animations. The host passed 72 ASan/UBSan probes with
leak checking, 1,689 Python tests and 582 canonical checks. The 697-step ARM
package and Vita3K installation verified. No launch. The latest paired VDB
check could not reach the Vita. Keep integrated play held.

Next verify mixer timing across loop boundaries. The 49 M01 looping files
showed fractional drift on the host. The M13 cached effect experiment could
not establish an emitter defect because its objects lacked visible emitters.

## Dev251 packaged — 2026-12-16

Renegade Vita v3.5 `[██████░░░░] 6/10 current content evidence gates complete`

Dev251 restores moving sound and the secondary camera listener. Five close
M01 trials recovered the full sample output. The distant control stayed
silent. 68 sanitized host probes, 582 canonical checks and 697 ARM steps
passed. Vita3K installed the matching SELF without launch. Next address
tutorial dialogue replacement, button flush and mission mode. The 23 open
script items still hold play. Remote CI on 621bee0 stalled at SDK image
acquisition on both attempts. Local ARM and sanitizer results are separate.

## Dev250 packaged — 2026-12-16

Renegade Vita v3.5 `[██████░░░░] 6/10 current content evidence gates complete`

The ARM comparison confirmed exactly 23 saved enums changed from one to four
bytes. Host checks passed all 66 ASan/UBSan cases, including old Vita and
PC-width field loads. All 697 build steps and 18 artifact hashes passed.
Vita3K installed the matching SELF without launch. The existing dev211
integrated log was reused. See [mission state](DEV250_MISSION_SAVES.md).

The next work is the M01 moving sound dropout, camera listener, and continued
campaign parity investigation. The accepted physical baseline is A3.1.4.
The play-test hold and 23 unresolved attachments remain.

## Dev249 packaged — 2026-12-16

Renegade Vita v3.5 `[██████░░░░] 6/10 current content evidence gates complete`

Completed 697 ARM steps, 18 manifest checks and a hash-matched Vita3K
install without launch. The linked ELF passed 40,900 script dispatch
checks. The full Python suite passed 1,688 tests. Fresh retail-free host
probes passed 65 ASan/UBSan and five TSan cases. The integrated host log
is retained dev211 evidence. See [the build record](DEV249_NATIVE_AND_HOST.md).

Next verify mission enum widths and compatibility with earlier Vita saves.
The 23 unresolved script bindings, content hold and accepted physical A3.1.4
M00 baseline remain unchanged. No deployment or play test.

## WSL recovery and dev248 — 2026-12-16

Renegade Vita — v3.5 active
`[██████░░░░] 6/10 current content evidence gates complete`

Recovered dev247 ARM ELF and map hashes are in BUILD_STATE.json. The active
main branch includes the newer original subtitle restoration. Dev248 computes
60 Hz ticks directly from stream time units and publishes them on upload.
All 15 focused tests passed, including parser and mixed-ABI sanitizer cases.
The extended seven-case suite also passed after adding actual frame receipt.
Paired VDB1.1 preflight passed. A3.1.4 remains the accepted hardware baseline.
No launch, hardware deployment or physical gameplay test.

Vita3K retail repair matched all 53 November reference hashes, passed 31
archive index checks and preserved verified backups in
`build/dev248-retail/repair`. Only the older non-Steam PC root lacks M09.
The active unpatched Steam root passes campaign file checks and supplies the
new script audit. After the reference check, Vita3K received 14 Steam
archives. All 49 Steam files match and four additional files remain.
PC and hardware data stayed unchanged.

Dev248 completed 690 ARM steps. Current canonical suites passed 571 tests
with one skip. Integrated host evidence comes from dev211. All 17 manifest
entries and the installed Vita3K SELF verified. No emulator launch.
The campaign audit leaves 21 authored bindings and two literal attachments
open. Next, check independent retail evidence for M01 escort evacuation.

## General retail MIX mounting implemented — 2026-11-04

Renegade Vita — v3.5 active
`[██████░░░░] 6/10 current evidence gates complete`

Now: reconcile duplicate/archive-provider semantics after native compilation.
Completed: all top-level retail MIX files enter the original factory list;
session lifetime, failure rollback and original priority owners are preserved.
Evidence: actual original-owner ASan/UBSan fixture passes valid/invalid/missing/
empty trees. Read-only reference lookup mounts 27 MIX files and reads the
cross-mission DDS header. Five membership fixtures PASS. No game loop ran.
Final runtime ARM object compilation PASS with ARMv7/VFP-register/small-enum/
two-byte-wchar attributes and matching source/log receipt. No full link/package.
The M01/M04-specific M08 supplement is removed. Selected/Glacier duplicate
indices remain a cleanup item. Research: 39/100; round39 identifies always3.dat
as a provider/version branch with 12 unique and 26 byte-different overlapping
entries. Exact installed version/precedence is OPEN. Next: duplicate payload
precedence, provider equivalence and remaining content semantics.
Blocker: no external blocker. Full inventory OPEN; play tests remain held.

## Archive resource reachability — 2026-11-04

Now: restore original general archive search contract; correction OPEN.
Completed: independent CRC/provider audit across 13 initial SP routes. Original
all-top-level-MIX mounting exposes keys outside current selected-map routes;
2,705–3,222 per route are leads, not missing-gameplay counts.
Evidence: four isolated tests PASS; catalogue/source hashes and 161 duplicate
provider groups retained. See RETAIL_ARCHIVE_ROUTE_AUDIT.md. Research: 38/100.
Next: original-factory mount/lifetime correction, M09/temp-provider checks,
focused non-play lookup checks and ARM compilation. No external blocker.
No play tests/device mutations/new physical gates; existing hold remains.

## Missing-content scope clarification — 2026-11-04

Current continuation: retail-first collector and campaign-derived asset
preflight implemented; 50 focused fixture/reader/manifest/hold checks PASS. The
Steam-linked dataset is missing M09; a reference root contains it and all
30 common archives match. Default general manifest/repair validation now
rejects that omission instead of accepting tutorial-only prerequisites.
Reference discovery includes 54 level members, 7,446 script bindings and
10,397 timed-command leads. They remain unreviewed, not feature-complete.
Fifty publisher-manual feature seeds are OPEN. Full semantic admission is
unfinished; generated package reports now retain diagnostic-only/play-held
wording, and fresh canonical integrated gameplay validation is blocked during
the hold. Research is 37/100. See RETAIL_CONTENT_BASELINE.md.

Now: establish retail gameplay/content parity independently of the port graph.
The user means absent real gameplay, not only missing files or symbols. The
1,490-unit source inventory is supporting evidence, not content completeness.
Completed: retail-parity contract added to charter and durable instructions;
existing M13 retail-equivalence inferences explicitly reopened for verification.
Next: derive the all-mission feature/sequence catalogue from retail references,
authored data and original owners; reconcile every readiness report and stub
against it, then enforce the same requirements in canonical/fast admission.
Blocker: catalogue and content-impact classification remain OPEN. Play-test
hold stays active; the user must not discover absent content by playing retail.

## Full-port closure and play-test hold — 2026-11-04

Renegade Vita — v3.5 active
`[██████░░░░] 6/10 current evidence gates complete`

Now: continue source, dependency and link closure. The user's current hold
supersedes older requests below for emulator/device or interactive play tests.
Completed: restored original AnimatedSoundMgr, PointGroup and statistics owners
to the retained A2.2 host graph, with a host-only audio-device boundary that
aborts unexpected playback. Added configured-target selection to the complete
1,490-unit original-source inventory. Corrected sorting triangle-fan translation
to preserve anchor/winding through list expansion. Research: 36/100 documented rounds.
Evidence: A2.2 host link and headless asset checks PASS (19 bitpack, 10 filesystem,
14 chunk checks; 8 meshes, 324 triangles, checksum 5704AB7D); two inventory tests
PASS. Sorting translation/window sanitizer checks PASS, including all 65,535
polygon counts for three topologies; changed boundary ARM object compiled with
ARMv7/VFP-register ELF attributes. Configured native target selects 632 original translation units; this is
selection evidence, not final linked retention or functional completeness.
Current continuation: mandatory FFmpeg installed identity/content receipts,
fresh source extraction, and target-flagged compiler queries implemented;
29 focused inventory/dependency tests PASS and actual SDK identity probe PASS.
Claude and DeepSeek independent reviews were checked locally; accepted and
rejected findings are retained in INDEPENDENT_REVIEW_2026-11-04.md. Inventory
now records staged hashes, rejects ambiguous case mappings and traces the
derived loading-screen TU to its original CombatGameMode owner. Zero unmapped
staged inputs remain for this target; functional classification is still OPEN.
The revised dependency rebuilt successfully after the native consumer ended.
Its 173-file receipt and unchanged second-invocation reuse pass; all five archive
hashes match the native ELF's linked dependencies. Full input identity is retained.
Direct ARM build has now completed all 681 steps with exit 0. Matching ELF/map,
all selected input/object hashes and confirmed original-owner symbols are
retained in DEV246_NATIVE_LINK_CLOSURE.md. Its 140 scoped FFmpeg/Bink enum-link
warnings remain an ABI audit item; no complete ABI or runtime claim is made.
Next: classify exclusions and missing
owners, and restore subtitle owners through an engine-ABI adapter. Canonical
dev246 failed earlier at host linking; this is a separate unpackaged ARM result.
Blocker: no external blocker for source work. Play tests remain held until port
and inventory completion; no new physical evidence gate closed here.

# A3.5-dev243 — retail level-load fix — 2026-10-07

Renegade Vita — v3.5 active

dev242 in Vita3K (user): main menu reached; Tutorial and Campaign returned to the menu (level load
code=13 at "Load definition databases"); main-menu Renegade logo missing.
Cause: A36 DefinitionMgr admission rejected records without a registered factory, but retail
objects.ddb carries ~1,350 level-editor-only definitions the original game skips. Also: chunk
structural admission seeked a closed handle when a missing optional file was loaded.
Fix: wwsaveload-a39-skip-unregistered-definition-factories, wwlib-a39-chunk-unopened-file (626 patches).
Evidence: repaired host original M00 world runtime loads retail definitions + M00 and renders 652
meshes / 16,939 triangles PASS; VPK `f328bea8…54f3eb`; eboot `585ad6a5…46fad4` installed and hash
verified on Vita3K and on the physical Vita (VPK also in ux0:/data/renegade/user/). Not launched.
Open: missing main-menu logo — first mesh through the round-4 static-mesh cache; A/B RVSM1/RVVA1/RVGS1.

# A3.5-dev242 — CONV10.CDB startup fix — 2026-10-07

Renegade Vita — v3.5 active

Vita3K run of dev241 (user): controlled failure before the intro movies, global conversation load=0.
Cause: A36 chunk structural admission made Peek_Next_Chunk set the sticky error; ConversationMgr's
legacy one-byte category probe peeks at a misaligned header in the retail CONV10.CDB, rejecting it.
Fix: wwlib-a39-peek-next-chunk-speculative (624 patches); sanitizer host test reproduces and passes.
Evidence: VPK `681d7436…af706`; Vita3K installed eboot `0abef9f9…1059c`; physical Vita eboot replaced
(dev238 `613e92c8…` backed up), hash verified over VDB1, VPK in ux0:/data/renegade/user/. Not launched.
Next: user launch on Vita3K and Vita; later load stages are now reached for the first time.

# Cross-session integration A3.5-dev241 — 2026-10-07

Renegade Vita — v3.5 active

Completed: campaign pushes 1–5 (main), FPS round 4 (dev240) and tutorial round 1 merged on one tree;
merge and host-test regressions fixed; staging 623 patches PASS; pure lane PASS; 97 compiled/sanitizer
modules pass apart from pre-existing failures; ARM fast-candidate build, package, identity PASS.
Evidence: VPK `67860e22…952603`, ELF `5d6348ca…755b62`; Vita3K installed, hash verified, not launched.
See [session integration](SESSION_INTEGRATION_2026-10-07.md).
Next: physical Vita run of A3.5-dev241 (dev240 FPS plan + tutorial benchmark A/B).
Blocker: physical evidence. Pre-existing gaps: canonical `tools/build.sh` host self-test no longer links;
the M00 demo profile (`RENEGADE_M00_DEMO=1`) does not compile on main.

# Tutorial round 1 (20 agents, no build) — 2026-10-07

Renegade Vita — v3.5 active

Completed (source/host evidence only; nothing compiled, emulated or run on hardware):
- 20 tutorial/dev-loop work items integrated on `tutorial-r1/integration` (base = main 6528a8e + FPS
  round 4 dev240). Fifteen runtime items; three are default-on and coordinator-reviewed as
  state-identical (RVPF1 ghost probe skip, RVPE1 undrawn-particle skip, RVAL1 scratch reuse). The rest
  are behind new switches: RVTX1 RVTP1 RVSC1 RVAU1 RVHD1 RVIO1 RVFR1 RVCK1 RVSO1 RVTB1 RVTC1.
- Build/dev loop: shared/relocatable ccache opt-ins, gamedata.h direct includes (63 uncached TUs),
  staging 16.5 s to 5.9 s plus a fingerprint skip, an opt-in dependency cache, a parallel host-test runner,
  the tutorial perf log analyzer and a fixed tutorial benchmark.
- Fixed a main defect: M00 demo builds called the undefined Read_Vsync_Enabled() (since 5b25988).
Evidence: staging 585 patches, inventory PASS, byte-identical regeneration; pure host lane 171 modules /
1,301 tests PASS (5 known pre-existing failures). See reports/tutorial/TUT_R1_INTEGRATION.md.
Next: ARM build plus the compiled/sanitizer host lanes, Vita3K install, then the tutorial benchmark A/B.
Blocker: building was out of scope for this round; merging to main also lands unaccepted dev240.

# Campaign development push 5 (follow-ups and hardening) — 2026-10-07

Renegade Vita — v3.5 active

Completed (static evidence, ARM -fsyntax-only and host tests only; nothing linked, emulated or run on
hardware). Mission reports carry dated "Follow-up fixes" sections.
- Conversation gates: M04 (7) and M11 (5) objective conversations now deliver on key-conversation
  preemption; M05 Escapee/Babushka, M06 hidden talks, M08 802–807 monitor-first; M10 NE gate briefing.
  Only cosmetic/LOW gates remain.
- Mission fallbacks: M03 gunboat any-killer outcome, west-route Comm Center at terminal, escape 1010 at
  exit; M05 Town Square >= counts and Black Hand re-drop on non-kill removal; M06 Mendoza end-position
  15 s timeout; M07 rope-climb save/load, CON001 briefing, evac retry, para-drop save; M09 one-way lift
  Mobius recovery, catch-up timer restart, midtro reposition fallback; M10 stale primaries, attack
  table saves; M11 rally-leg retry and rally-zone recheck; M13 Area 4 monotonic star area; M01/M02
  save gaps, turrets fallback, midtro latch, Mendoza conversation leak; Raveshaw thrown-object liveness.
- Engine/port: objectives completed before they are added replay their status (saved, bounded);
  rejected-load discard unlinks referencers/carriers/NULL observers (F4, ASan host probe); first real
  frame after resume capped; missing cinematic model keeps the placeholder model; model-less
  animation guard; pointer-remap tables and release asset-status names freed per load; crouch latch
  released on vehicle/cinematic/death/load/C4/beacon; script zone swept entries logged on Vita.
- QA: A38 interplay review applied (M03 speaker save id, M05 Deadeye alive-only re-arm, M09 single
  keycard loop). Path following at low FPS measured: slower, never unsafe (no change).
- Test plan: reports/campaign/PHYSICAL_CAMPAIGN_TEST_PLAN.md + tools/extract_campaign_log_signatures.py.
  Note: Debug_Say lines are compiled out on Vita; grep the A3.x/A4 runtime lines instead.
Staging: 608 patches, inventory PASS. CONVERSATION_GATED_OBJECTIVES.md predates these fixes.

Next: full ARM build from HEAD (vitaGL rebuild), Vita3K install, then the physical test plan legs.

# Campaign development push 4 (soft-lock hunt) — 2026-10-07

Renegade Vita — v3.5 active

Completed (static source/retail-data evidence, ARM -fsyntax-only and host tests only; nothing linked,
emulated or run on hardware). Each mission report has a dated "Soft-lock hunt" section.
- M10 (owner-approved): objectives 1001/1002/1004/1005 are delivered when a key conversation preempts
  their follow-up conversation (monitor before start, exactly-once saved flags).
- Hand-tailored mission fixes: M01 terminal-unlock watchdog and open-gate objective fallback; M03 five
  late-add/pre-empted objective fixes; M04 torpedo objective race and missile briefing drop; M05 Deadeye
  and Gunner poke re-arm; M07 Hotwire SAM-capture fallback and path-failure fallback; M08 Raveshaw
  grounded-landing fallback (jump state never left JUMPING after a >67 ms frame); M09 intro escort
  resume and keycard-door distance re-check; M11 end-conversation replay, monotonic Sydney route, cryo
  spawn recursion bound; M13 fire-in-the-hole engineer registration race.
- Engine/port: script zones fire Entered for star moves that cross a thin zone between Thinks (low-FPS
  tunnelling); Vita elevator ENTERING timeout for AI riders (M11 Sydney); restored face-action end time
  bounded after load; HUD objective index bounds; encyclopedia save bit-cache flush; boss slow-motion
  reset on death popup/restart; default control profile keeps Vita bindings; Circle tap crouch latch.
- Audits with no defect: cinematic command scheduling at 5–30 fps (host test over all 425 cinematic
  files), script timers at low FPS, fail/retry flow. Conversation-gated objective audit tool: 292 gates,
  9 fixed, 9 remaining AT RISK (M04 x5, M11 x4) only hide objective entries; none blocks completion.
Staging: 570 patches, inventory PASS.

Next: full ARM build (vitaGL rebuild), Vita3K install, physical M01–M11 routes from the readiness reports.

# Campaign control coverage audit — 2026-10-07

Renegade Vita — v3.5 active

Completed (source audit, ARM -fsyntax-only and host tests only; nothing linked, emulated or run on hardware):
- Every campaign action (poke, vehicles, ladders, jump/crouch, C4 place/detonate, beacon deploy/cancel,
  scope/zoom, weapon cycle, reload, EVA/pause, quicksave, death dialog, movie skip) mapped to a produced Vita
  control; table in reports/VITA_CONTROLS.md, locked by tools/test_vita_campaign_control_coverage.py.
- Fix: choosing the default profile on the Controls Save/Load page, or deleting the current custom profile,
  reloaded the retail keyboard map and left stick/triggers/crouch/weapon cycle/zoom unbound;
  commando-a37-default-input-profile-vita-mapping.patch reapplies the Vita mapping. Staging: 544 patches, PASS.
- Handheld crouch: a quick solo Circle tap now latches the original crouch key (hold still works); Action,
  another Circle press or any dialog releases it.

Next: hardware check of the crouch tap window and the Save/Load default-profile route.

# M10 objective conversation preemption fix — 2026-10-07

Renegade Vita — v3.5 active

Now: the owner-approved, M10-only fix for the open decision below is staged.
Completed: `scripts-a38-m10-objective-conversation-resend.patch` registers the monitor before
`Start_Conversation` at the four follow-up sites (M10CON014/005/011/002). A key-conversation preemption
then delivers 1001/1002/1004/1005 at once. Each send is behind a saved send-once flag. The normal path,
the engine and other missions are unchanged.
Evidence: staging 544 patches, inventory PASS, only `Mission10.cpp` changed; ARM `-fsyntax-only` exit 0
with unchanged warnings; `tools/test_m10_objective_conversation_resend.py` 5/5 OK.
Details: reports/campaign/M10_READINESS.md "Key-conversation preemption fix".
Next: an ARM build, then a physical M10 run that pokes the SE gate during a key conversation.
Blocker: none (no build or device in this unit).

# Campaign development push 3 (full mission audits) — 2026-10-07

Renegade Vita — v3.5 active

Completed (static source/retail-data evidence, ARM -fsyntax-only and host tests only; nothing linked,
emulated or run on hardware). Full audits of M13 and M01–M11 (bindings, events, ids, assets, crash code,
objective chain, port patches) are in each reports/campaign/Mxx_READINESS.md "Full audit" section.
- Link: LAN team-select helpers were compiled out but still referenced (would fail the next ARM link); fixed.
  vitaGL must be rebuilt for vglRenegadeInvalidateVertexAttributes (normal build.sh does this).
- Crash/hang fixes: ScriptCommands NULL guards (Has_Key, 3D sound at bone, missing models/anims, text files);
  10-digit dynamic-id buffer overflows in M03 paradrop, M07 inn evac, M09 evac gunner; M05/M07 resistance
  poke infinite loop; M10 stealth attack loc=100 read; M07 vehicle drop index; M02 respawn area 99 write;
  Raveshaw strike modulo-by-zero and fodder create; weaponless vehicle with control disabled.
- State: script factory value-initialises every DECLARE_SCRIPT (new T()), plus explicit id init in M01
  controller, M11 Sydney/controller, M13 area-4 controller; M01 position tables rebuilt after load; M05
  fire_loc saved.
- Session chain: movie and DX8 scratch buffers released between missions; per-session [LIFECYCLE]
  SESSION residual memory line.
- Assets: M08.mix fallback for lv8_hbag.tga in M01/M04. Tools: campaign asset closure, script binding
  closure, text/conversation closure. Fix-ledger: registry clean; dialog template style flags fixed
  (seven MP/credits dialogs change — needs a Vita3K look); 15 stale host test files repaired.
- Open decisions: M10 objective conversations can be dropped if a key conversation is playing
  (retail behaviour; fix needs an owner choice). Elevator entry timeout deferred.
Staging: 543 patches, inventory PASS.

Next: full ARM build (vitaGL rebuild), Vita3K install, M01 intro breadcrumbs and campaign routes.

# Campaign asset closure audit — 2026-10-07

Renegade Vita — v3.5 active

Completed (host Python over the unchanged retail archives; nothing built, linked, emulated or run on hardware):
- `tools/audit_campaign_asset_closure.py` (+13-case unittest) resolves M13 and M01–M11 the way the Vita
  FileFactoryList does (loose, Always2.dat, always.dbs, always.dat, M00, mission MIX; M09 first) and, side by
  side, the PC order (every `data\*.mix` mounted). Covers always.dep + mission .dep preload lists, mission W3D
  members, HLOD/aggregate children, hierarchy names, mesh/emitter textures under the Vita DDS-then-TGA rule,
  cinematic models/animations/audio, level static sounds and music, reachable sound presets, conversation
  text/voice and the 12 campaign movies. Report: reports/campaign/ASSET_CLOSURE.md.
- Result: 470 distinct unresolved name/category pairs (2,811 mission-level occurrences), all retail-data
  defects the PC game shares except one port-side gap: `lv8_hbag.tga` (prop `DSP_H-BAG`, preloaded by M01 and
  M04) ships only in M08.mix, which the PC mounts and the Vita does not for those missions. Every miss class
  degrades without a crash on the Vita code path. Static sounds, music, conversation text/voice, always.dep
  records, mission members, hierarchy names and all 12 movies resolve; no unresolved name has a case or
  mangling look-alike. The preload is not needed for resolution (0 preload-dependent prototypes).
- Follow-up applied: a31_vita_runtime.cpp mounts M08.mix as the lowest-priority fallback for M01/M04
  (ARM syntax-checked only).

# Campaign script binding closure — 2026-10-07

Static evidence only (nothing built, linked, emulated or run). New deterministic
`tools/audit_campaign_script_closure.py` (+ 8-case unittest) joins M00/M01..M11/M13 level
data, all objects.ddb presets and every always.dat/Always2.dat/mission cinematic
`Attach_Script` against the CMake-selected Vita script units: 7,667 authored bindings, 1,636
compiled registrations (no case-insensitive name collisions), 44 selected units. All 21
unresolved names (M01 HON-escort evac cinematic x3, M11 fodder spawners x3, 7 unplaced presets,
8 shared-cinematic attachments) are absent from the retail Scripts2.dll/scripts.dll while all
1,636 compiled names are recognised there, so they are retail-identical; zero block completion
and no CMake gap exists (the 3 unselected registrations are not in Scripts.dsp or the retail
DLLs). Custom-event closure: staging event surface equals upstream, no sender lacks a receiver.
See [campaign/SCRIPT_BINDING_CLOSURE.md](campaign/SCRIPT_BINDING_CLOSURE.md).

# Campaign development push 2 — 2026-10-07

Renegade Vita — v3.5 active

Completed (source/data evidence and ARM -fsyntax-only only; nothing linked, emulated or run on hardware):
- Boss completion paths: Raveshaw arc-effect/lightning-rod null guards; Mendoza death-camera
  and Raveshaw death-facing/catwalk waypath guards that still reach Mission_Complete(true).
- Save state: all remaining duplicate SAVE_VARIABLE ids fixed (MX0, M03, M04, M05, M11; audit
  reports 0); M09 objective[3] and M02 rocket_soldier_speech saved; M05 APC id buffer bounded.
  Script pointer sweep found no further stale-pointer reads. Admission-rule coverage review
  found no rule that rejects a valid mid-mission quicksave (remap-failure risk noted).
- Campaign chain: unconsumed autosave request dropped at non-handoff session end; mission rank
  writes log key/value; difficulty, score/rank and conversation-completion traces found no defect.
- Camera: cinematic sniper latch cleared on host release; look input ignored while a host
  model owns the camera (M02 midtro).
- Timing: timeGetTime uses CLOCK_MONOTONIC on Vita (RTC could step backward).
- Memory/render: campaign texture prepare budget scales with vitaGL RAM+VRAM headroom
  (48–96 MiB; M08 closure ≈63 MiB); M01 finale o_crate_sm warmed.
- Diagnostics: bounded M01 intro command/frame-phase breadcrumbs for the X1C_Intro freeze.
- Reports: ESCORT_PATHING_REVIEW, ELEVATORS, WEATHER_BY_MISSION, STEALTH_RENDERING,
  CINEMATIC_PRESENTATION, LEVEL_LOAD_MEMORY, AUTOSAVE_CHAIN, DIFFICULTY_CHAIN,
  SCORE_AND_RANKS, CONVERSATION_COMPLETION, SAVE_ADMISSION_COVERAGE, SCRIPT_POINTER_STATE,
  M02_SNIPER_CONTROL. Staging: 525 patches, inventory PASS.

Next: full ARM link + VPK, Vita3K install, then the M01 intro run to read the new breadcrumbs.

# Campaign M01–M11 readiness push — 2026-10-07

Renegade Vita — v3.5 active

Completed (source/data evidence only; nothing ARM-linked, emulated or run on hardware):
- Per-mission readiness traces for M01–M11 in reports/campaign/Mxx_READINESS.md,
  each with the objective chain to Mission_Complete(true) and a physical test route.
  No port blocker found; every level-data script binding resolves.
- Campaign chain M13 → M01…M11 → R_Finale → main menu traced (CAMPAIGN_CHAIN_READINESS.md).
- Fixes: boss classes (void Load used as bool), M01 duplicate save-variable ids,
  M05/M09/M10 save-state, M08 mobile-vehicle out-of-bounds slot, session time-scale
  reset after Mendoza slow motion, PrimitiveAnimation Set_Time return, restored 3D pan,
  archive TGA CPU copy dropped (M08/M09 memory), per-level loading preparation for all
  missions (and after campaign restarts).
- ARM -fsyntax-only sweep of every compiled unit (scripts 44, combat 125, ww3d2/wwphys 174,
  core libs 131, commando/wwui 159, port 58): first-compile breaks from the 10-05/06
  patch batch fixed (combat.cpp include, control-label header, translatedb access,
  port headers/defines, LAN frontend sources). Staging: 513 patches, inventory PASS.

Next: full ARM link + VPK, Vita3K install, then physical campaign routes per report.

# Source-only hardening since 2026-10-05 — 2026-10-06

The 54 commits since 2026-10-05 change only source, host tests and reports.
None of it is ARM-built, installed in Vita3K or verified on hardware.

- Memory: release retained and unconsumed render objects at session teardown
  and before campaign intermission; vitaGL free-memory floor on M00 texture
  prewarm; reuse RGBA and strip-index scratch; cache missing font faces;
  pool-gating analysis.
- Saves: atomic replace through the Vita rename helper for options,
  rank/movie unlock stores and TTFS manifest; restore a slot left aside by an
  interrupted replace; stale `.pending` overwrite test; bounded CONFIG.DAT
  input profiles.
- Audio: spatial Miles samples ignore pan; non-fatal sample-registry
  allocation failures; WAV stream memory reporting; Bink setup-stage labels
  and power ticks; cinematic listener-vs-camera log.
- Renderer: DX8 viewports mapped in render-target space; DDS/TGA truncation
  bounds; depth-sort fallback arity fix; cinematic weapon warm-up; fog,
  orientation and render-target analyses.
- Input: carry sub-unit right-stick delta across frames; touch cursor follows
  the originating finger; HUD readouts round like PC x87.
- Suspend/lifecycle: system resume routed to the original EVA pause owner;
  power ticks during loading and Bink; failed reloads use shared recovery;
  unowned restart/quit requests dropped.
- Networking: LanBeacon layout static_asserts; truncated beacon rejection;
  Direct IP entry trimming; short-enum serialization audit.
- Diagnostics: FPSCR startup log; captures capped at 64 per session; hook cost
  and M13 Think audits; chunk string clamping and termination audit.
- Tests: log contract, frame-profile stubs, demo menu return and mesh cache
  updates; staging refreshed to 506 patches.

Next evidence gates: ARM build; Vita3K install with verified SELF hash; M13
physical run reading the A3.6 frame-profile lines; physical repeat quicksave.
These stay open in `KNOWN_GAPS.md` until hardware evidence returns.

# Save writer: atomic replace actually atomic, Vita rename — 2026-10-05

Renegade Vita — v3.5 active
`[██████░░░░] 6/10 current evidence gates complete`

Completed: found that `RawFileClass::Open`'s leading virtual `Close()` reset
the atomic-save state, so every save wrote directly over its slot, and that
Vita `sceIoRename` cannot replace an existing file. Both fixed; details in
`M13_QUICKSAVE_HANG.md`. M13 finale script state and timers reviewed: fully
saved, no defect.

Evidence: file-factory staging host tests 4/4 pass, including a simulated
Vita rename; mutation checks confirm each test catches its defect. Not built
for ARM.

Next: physical quicksave twice into each slot, confirm `.pending`/`.previous`
are absent and Load Game restores the newest save.

# Per-frame subsystem timing for ambush frames — 2026-10-05

Renegade Vita — v3.5 active
`[██████░░░░] 6/10 current evidence gates complete`

Completed: dev236 counters put ambush frames at about 190 ms (about 97 ms
simulation, 104 ms render) for only about 135 meshes and 6.5k triangles per
frame, which the existing logs cannot attribute. The original engine already
brackets its subsystems with 353 `WWPROFILE` scopes (CombatManager Think,
Bullets, Game Obj Think, Scene, Soldier/Vehicle Think, PhysicsScene, WWAudio,
...), compiled out in release. Staging patch
`wwdebug-a36-vita-frame-profile.patch` (498 patches) routes them on Vita to a
new flat, inclusive, game-thread-only accumulator
(`port/platform/vita/renegade_vita_frame_profile.cpp`). Vita-owned scopes add
the native sim stages, render pre/begin/CombatManager::Render/overlays/
End_Render/post, `vglSwapBuffers` and the WWAudio frame update. Every 120
frames the log gets `A3.6 frame-profile:` (top 16 scopes: avg us and calls per
frame) and `A3.6 frame-profile-worst:` (the window's worst frame, largest
scopes). Enabled by default (`-DRENEGADE_VITA_FRAME_PROFILE_DEFAULT`);
`ux0:data/renegade/user/config/frame-profile-v1.flag` = `RVFP1 0` disables it.
`scopes_per_frame` is logged so profiler overhead can be estimated.

Evidence: vitasdk g++ syntax check of the profiler; patch applies to pristine
EA source with zero fuzz; patch inventory receipt regenerated. Not built.

Next: build a candidate, run M13 through the ambush, and read the
`frame-profile` lines to choose the next optimization.

# Cinematic first-spawn spikes: level preset model warm-up — 2026-10-05

Renegade Vita — v3.5 active
`[██████░░░░] 6/10 current evidence gates complete`

Completed: dev236 physical M13 slow-command records show the first
`Create_Real_Object` of each new soldier preset in authored cinematics costing
0.20-0.59 s (`Nod_minigunner_2sf`, `gdi_rocketsoldier_0`, `GDI_Engineer_0`,
`GDI_Engineer_0_B`, `Nod_FlameThrower_0`, `MX0_Area4_GDI_Reinforcement`),
while later instances of the same preset were not slow. The hand-maintained
M13 list warmed vehicles and trajectories but no soldier models. The loading
screen now reads the level archive's own cinematic scripts, collects every
`Create_Real_Object` preset, and creates/releases the physics model of each
soldier or vehicle preset once. Applies to every non-tutorial level (M13 has
27 such presets, M01 16). No game objects are created; script and timing
behaviour are unchanged.

Evidence: dev236 runtime log and retail script inspection. Source only; not
compiled. Expected runtime receipt: `A4 cinematic preset preparation:`.

Next: on the next candidate compare the `A4 slow campaign cinematic command`
records and loading time against dev236. Weapon models of armed presets are
not yet warmed (their definition IDs are protected).

# Application memory budget: newlib heap and extended user memory — 2026-10-05

Renegade Vita — v3.5 active
`[██████░░░░] 6/10 current evidence gates complete`

Completed: disassembly of dev238 `_init_vita_heap` shows the weak
`_newlib_heap_size_user` was undefined, so the whole engine ran on newlib's
fixed 128 MiB default. Dev230 physical logs show 108 MiB user memory free
before `vglInit` and 15 MiB still idle afterwards, while the M13 gate crash
aborted on operator-new inside the WAVE decoder. The SFO also lacked
`ATTRIBUTE2=12`, so the extended application budget was never requested.
Source now defines a 192 MiB heap and requests extended memory; vitaGL's RAM
pool continues to take the remainder above its 16 MiB reserve. Each audio
checkpoint now also logs `A3.5 heap:` arena/in-use/free from `mallinfo`.

Evidence: ELF disassembly and dev230 runtime log. Source only; not built,
not run in Vita3K or on hardware.

Next: on the next candidate confirm in the runtime log that free user memory
before `vglInit` is about 121 MiB or more and that the vitaGL RAM pool
exceeds the dev230 86 MiB. Check `A3.5 heap:` through the M13 ambush and gate.

Blocker: none for source work; physical acceptance pending.

# Original Options routing ownership — 2026-10-05

Renegade Vita — v3.5 active
`[██████░░░░] 6/10 current evidence gates complete`

Completed: reconciled every control in the original `IDD_MENU_OPTIONS` template
against the combined Vita frontend. Controls, Movies and Credits retain the
dialog manager's original factory routes. Technical Options deliberately does
not need a factory entry: `OptionsMenuClass::On_Command` directly starts the
linked `TechOptionsMenuClass`, which owns the linked Audio, Video and
Performance tabs. The multiplayer-options button remains hidden because that
separate desktop/WOL options surface is not part of the supported LAN or
Direct-IP provider boundary.

Evidence: canonical resource, command-handler, factory-array and CMake source
inspection. No source change is required. No compiler, test suite, emulator,
device, GitHub, or GitHub Actions runner was used.

Next: continue caller-level reconciliation of reachable original frontend and
gameplay lifecycle owners without treating null factory slots as missing code.

Blocker: executable validation remains paused.

# Original Controls-tab resource closure — 2026-10-05

Renegade Vita — v3.5 active
`[██████░░░░] 6/10 current evidence gates complete`

Completed: the five original Controls tabs selected by `ControlsMenuClass` now
have strict generated-resource contracts for every primary/secondary hotkey
control and every directly accessed movement, attack, weapon, look and
multiplayer option. This complements the restored `InputConfigClass` record
owner and prevents an incomplete child template from silently dropping scope,
zoom, movement, combat or multiplayer bindings.

Evidence: original tab-construction/function-map inspection and canonical
resource selection; combined campaign/multiplayer canonical template
generation passes with every new tab contract. No compiler, test suite,
emulator, device, GitHub, or GitHub Actions runner was used.

Next: run the canonical template generator and deterministic integrity checks,
then continue the next lifecycle owner.

Blocker: executable validation remains paused.

# Active retail W3D mesh-load artifact gates — 2026-10-05

Renegade Vita — v3.5 active
`[██████░░░░] 6/10 current evidence gates complete`

Completed: canonical and fast packaged-build checks now require the active
original `MeshLoaderClass::Load_W3D` and `MeshModelClass::Load_W3D` owners.
These are the retail prebuilt-W3D path that replaces the false obsolete
`MeshBuilderClass` lead, and complement the existing original `MeshClass`
render and native submission gates.

Evidence: caller/implementation/link-manifest inspection. Gates are added but
unexecuted under the validation hold; no compiler, test suite, emulator,
device, GitHub, or GitHub Actions runner was used.

Next: finish reachable frontend resource closure and verify deterministic
staging/inventory integrity.

Blocker: executable validation remains paused.

# Original options dialog resource closure — 2026-10-05

Renegade Vita — v3.5 active
`[██████░░░░] 6/10 current evidence gates complete`

Completed: added strict canonical-resource contracts for the original
technical-options shell and its audio, video and performance tabs. Generation
now rejects missing tab, volume, device, fixed-display, performance, LOD,
texture and effects controls before those linked original owners can
dereference them. Existing Vita adaptations remain limited to unavailable
hardware settings and durable native option storage.

Evidence: original options caller/control inspection and canonical resource
selection; the combined campaign/multiplayer canonical template generator
passes with all new contracts. No compiler, test suite, emulator, device,
GitHub, or GitHub Actions runner was used.

Next: continue through the remaining reachable frontend dialogs and lifecycle
edges, then rerun deterministic source/inventory checks.

Blocker: executable validation remains paused.

# Multiplayer Help resource contract — 2026-10-05

Renegade Vita — v3.5 active
`[██████░░░░] 6/10 current evidence gates complete`

Completed: followed the restored C&C reference menu's Help action into the
linked original `HelpScreenDialogClass`. Dialog generation now rejects a
template missing any of the 17 key-label controls that the original screen
addresses directly. This preserves the original help owner and the existing
Vita control-label translation while preventing a partial resource from
silently admitting a blank or incomplete screen.

Evidence: original dialog caller/control inspection and canonical resource
selection; the combined campaign/multiplayer canonical template generator
passes with the new Help and chat contracts. No compiler, test suite, emulator,
device, GitHub, or GitHub Actions runner was used.

Next: audit the other newly reachable full-profile options and multiplayer
dialogs for unchecked required controls and incomplete lifecycle owners.

Blocker: executable validation remains paused.

# Practice/LAN multiplayer dialog closure — 2026-10-05

Renegade Vita — v3.5 active
`[██████░░░░] 6/10 current evidence gates complete`

Completed: restored the original C&C reference pause route for full-profile
Practice, LAN and Direct-IP sessions without enabling retired WOL siblings.
The LAN connect-failure path no longer compiles a WOL refusal fallback after
its WOL type and header are intentionally excluded. Resource generation now
requires the three controls dereferenced by the original in-game chat module.
Original Practice completion, win/intermission, restart and looping map-cycle
ownership remain unchanged.

Evidence: source/CMake/preprocessor and dialog-resource reachability
inspection; deterministic reconstruction and staging consistency pass for 497
ordered patches with inventory SHA-256
`b5bdbe7ff8fcd544749e29a0e92f6e3eda3198a5ddc068fc64bc2c900e98c751`;
`git diff --check` and staging debris inspection pass. No compiler, test suite,
emulator, device, GitHub, or GitHub Actions runner was used.

Next: restage all deterministic patches, verify inventories and continue the
next proven original-owner gap.

Blocker: executable validation remains paused.

# Campaign save/script source closure — 2026-10-05

Renegade Vita — v3.5 active
`[██████░░░░] 6/10 current evidence gates complete`

Completed: reconciled the complete campaign save/load, INI, script registrar
and mission-completion graph. All 83 selected persistence factory/subsystem
implementation units have owners, the released 44-unit static Scripts graph
contains all 13 campaign mission units, and the original CampaignManager,
score, movie and next-level owners are selected. CMake now also rejects any
future campaign mission list entry that is absent from the released
`Scripts.dsp` inventory instead of relying on two independent counts.

Evidence: source/CMake reachability inspection and configure-time manifest
assertion. Source evidence only; no compiler, test suite, emulator, device,
GitHub, or GitHub Actions runner was used.

Next: finish the parallel Practice/multiplayer closure audit, then continue
the next proven missing original owner.

Blocker: executable validation remains paused.

# WW3D MeshBuilder omission reconciled — 2026-10-05

Renegade Vita — v3.5 active
`[██████░░░░] 6/10 current evidence gates complete`

Completed: reconciled the apparently omitted released `meshbuild.cpp` against
the active WWPhys graph. The only runtime-tree construction caller found in
`wwphys/bpt.cpp` is enclosed by the file's top-level
`#if 0 // OBSOLETE!!!` together with the corresponding declarations in
`bpt.h`. Remaining `MeshBuilderClass` references use header constants or
forward declarations. `polyinfo.cpp` has no active out-of-line caller in the
selected `dynamesh.cpp`, while `stripoptimizer.cpp` serves the excluded desktop
`dx8renderer.cpp`. Adding these units would therefore expand dead or replaced
renderer code rather than close a live game owner.

Evidence: current source, preprocessor and CMake reachability inspection.
Source evidence only; no compiler, test suite, emulator, device, GitHub, or
GitHub Actions runner was used.

Next: continue the save/script, Practice/multiplayer and non-obsolete renderer
source-closure audits and integrate only callers with a proven missing owner.

Blocker: executable validation remains paused.

# Original input-configuration record owner — 2026-10-05

Renegade Vita — v3.5 active
`[██████░░░░] 6/10 current evidence gates complete`

Completed: added the omitted released `inputconfig.cpp` translation unit to
the full frontend. `InputConfigMgrClass` and the restored Controls Save/Load
dialog already construct, copy, serialize and deserialize
`InputConfigClass`; only the record implementation that owns
`Save`, `Load`, `Load_Variables` and assignment was absent. Canonical and
fast artifact gates now require both chunk serialization entry points.

Evidence: exact source/caller/link-list inspection. Deterministic staging still
passes at 495 patches with inventory SHA-256
`6392bf3f224d18bc8798f067b327436c00df124b58f6f8ed9d9ac2aa9d37c826`.
Source selection is uncompiled and unvalidated; no build, test, emulator,
device, GitHub, or GitHub Actions runner was used.

Next: continue reconciling active callers against omitted original Commando
translation units.

Blocker: executable validation remains paused.

# Original LAN host preset Save/Load — 2026-10-05

Renegade Vita — v3.5 active
`[██████░░░░] 6/10 current evidence gates complete`

Completed: restored the released server-settings Save/Load dialog behind the
visible LAN host control. Original game-data validation, settings descriptions,
numbered preset allocation, list/edit/load/save/delete flow and message boxes
remain the owners. Vita adapts only the retired slave/WOL dependency, WWUI's
32-bit list-data pointer boundary, and desktop `data\\` file access. Custom
presets now use the existing rooted `user/` server-config boundary; the
shipped default remains a read-only retail fallback. Canonical dialog 250 and
the host trigger are required by generated-resource checks, and packaged symbol
gates require `ServerSaveLoadMenuClass::On_Init_Dialog`.

Evidence: deterministic reconstruction passes for 495 ordered patches with
inventory SHA-256
`6392bf3f224d18bc8798f067b327436c00df124b58f6f8ed9d9ac2aa9d37c826`.
This is source/staging evidence only; no compiler, test suite, emulator,
physical device, GitHub, or GitHub Actions runner was used.

Next: reconcile the parallel campaign and Practice completion audits, then
continue the highest-impact original-engine wiring.

Blocker: runtime validation remains paused; GitHub Actions runners are
prohibited.

Follow-up: server-config writes now accumulate success across the original
base and derived game-data saves, inspect `Has_Write_Failed()` after final
close/atomic replacement, and return the result to the preset dialog. The
dialog remains open and shows the released no-disk-space error when persistence
fails instead of reporting success.

# Original LAN/Direct-IP team-selection owner — 2026-10-05

Renegade Vita — v3.5 active
`[██████░░░░] 6/10 current evidence gates complete`

Completed: replaced the full-profile no-op `DlgMPTeamSelect` selection with a
narrow adaptation of the released dialog. LAN and Direct-IP clients retain the
original menu/list controls, live `PlayerMgrEvent` population, preferred/auto
side controls, `MPChooseTeamSignal`, `cGameData::ReceiveSignal` and
server-authoritative `cChangeTeamEvent`. Only the retired WWOnline
session/channel/profile bases, members and handlers are excluded. The LAN path
shows the released WOL-gated confirmation control, and canonical dialog 246 now
joins the generated multiplayer templates with required-control checks. Both
canonical and fast artifact gates now require the linked
`DlgMPTeamSelect::DoDialog` symbol so later source-selection regressions fail
before packaging.

Evidence: deterministic reconstruction passes for 494 ordered patches with
inventory SHA-256
`dbd1ccf93ec6c760dd256f75ffc67121b3604db3810f6d355f20e0a7ffdd7a61`.
This is source/staging evidence only; no compiler, test suite, emulator,
physical device, GitHub, or GitHub Actions runner was used.

Next: continue the remaining full-profile compatibility audit, then validate
this dialog's compile/link and LAN/Direct-IP behavior when the runtime hold is
lifted.

Blocker: runtime validation remains paused; GitHub Actions runners are
prohibited.

## 2026-10-05 terminal-save status reconciliation

The authoritative staged source already prevents creation of ambiguous
terminal saves. `cGod::Can_Save_Current_State` admits only
`SINGLE_RUNNING`; manual save reports a WWUI error and stays open, quicksave
returns before slot mutation, autosave waits, and `cGod::Save` enforces the
same rule at the serialization owner. The prior report claiming this remained
unresolved was corrected. No new saved field or invented death/failure popup
identity was added. Legacy terminal saves and physical behavior remain
unverified.

Deterministic staging remains at 493 ordered patches with inventory SHA-256
`42c8ca2afacc6f7f42adbab6c7bb42aa71cf209ce9f815c8536fef140bf81361`;
inventory consistency and `git diff --check` pass. No compiler, test, emulator,
device, GitHub, or GitHub Actions runner was used.

## 2026-10-05 Direct-IP connecting-dialog input ownership

The Direct-IP wait loop now continues dispatching frontend WWUI key edges while
its Vita provider popup remains visible in a disabled `Connecting` state.
Circle reaches the popup's `VK_ESCAPE`/`IDCANCEL` route, which explicitly
signals cancellation to `A31ClientConnect`; the classified network-join failure
path then performs strong teardown and returns to the main menu. The released
`DlgMPConnect` remains owned by LAN/WOL and is deliberately not introduced here
because it would compete for `Start_Game` ownership. Previously Direct-IP
closed its endpoint popup and stopped all WWUI dispatch once the join began,
leaving no ordinary user-facing cancel action.

Deterministic incremental staging remains at 493 ordered patches with inventory
SHA-256 `42c8ca2afacc6f7f42adbab6c7bb42aa71cf209ce9f815c8536fef140bf81361`;
the staging inventory, debris scan and `git diff --check` pass. Source evidence
only: no compiler, tests, emulator, physical device, GitHub, or GitHub Actions
runner was used.

## 2026-10-05 Direct-IP failure recovery

Direct-IP parse/initialization failure, refused or failed admission, 30-second
timeout, and user cancellation now set a durable frontend failure observation.
If no original world was requested, the runtime assigns the distinct
`A35_LOAD_NETWORK_JOIN_FAILED` classification, completes the same strong
session teardown gate used by rejected loads, and reopens the original main
menu. It no longer treats a failed Internet-menu join as an application exit or
as a successfully loaded game.

The shared remote-network ownership check also distinguishes a failed LAN
selection. LAN client/host flags retain `LOC_LAN_MAIN` as the recovery
destination and use a LAN-specific phase; Direct-IP returns to the ordinary
main menu. This prevents the shared initialized-network flag from relabeling or
misrouting LAN failure.

Deterministic incremental staging remains at 493 ordered patches with inventory
SHA-256 `42c8ca2afacc6f7f42adbab6c7bb42aa71cf209ce9f815c8536fef140bf81361`;
the staging inventory, debris scan and `git diff --check` pass. Source/staging
evidence only: no compiler, tests, emulator, physical device, GitHub, or GitHub
Actions runner was used.

## 2026-10-05 original Internet control to Direct-IP

The enabled original main-menu Internet control now opens a Vita-owned popup
made from the existing WWUI popup/edit controls. Cross on its edit field uses
the established native IME path. Input is ASCII-bounded and admitted by the
shared strict Direct-IP/optional `tt://` parser before the frontend latches it.
The same menu generation then enters the existing original
`GameInitMgr::Initialize_Direct_IP`, `cNetwork` and `A31ClientConnect` lifecycle;
no obsolete GameSpy service or replacement gameplay loop owns the session. A
bare IPv4 address uses port 4848, while the private one-shot compatibility file
retains its previous explicit-port requirement.

Deterministic incremental staging passes with 493 ordered patches and inventory
SHA-256 `42c8ca2afacc6f7f42adbab6c7bb42aa71cf209ce9f815c8536fef140bf81361`;
the staging inventory and `git diff --check` pass. Source/staging evidence only:
no compiler, tests, emulator, physical device, GitHub, or GitHub Actions runner
was used. Connection-failure recovery and physical IME behavior remain runtime
acceptance items.

## 2026-10-05 ordinary-save campaign/source binding

An accepted original save now reaches post-load publication only when its
restored campaign state is compatible with the map named by its original save
header. Normal campaign states must resolve to the same retail archive;
Tutorial's non-campaign sentinel is admitted only for `M00_Tutorial.mix`, the
active Replay sentinel retains its header-owned non-advancing route, and the
intermission-only replay-score sentinel is rejected. A mismatch discards
post-load callbacks, aborts partial level finalization, and enters the existing
classified local-load recovery path.

Deterministic incremental staging passes with 492 ordered patches and inventory
SHA-256 `8f44da574ac3e926a5061edb80927e3aedfb0461cb6fd09316b77173c7f468cd`;
the staging inventory, debris scan and `git diff --check` pass. Source/staging
evidence only: no compiler, tests, emulator, physical device, GitHub, or GitHub
Actions runner was used.

## 2026-10-05 campaign movie-unlock write status

The original campaign movie directive now uses a checked string-write boundary.
The Vita Movies provider reports invalid/locked registry state, rejected keys,
allocation failure and durable-file replacement failure to
`CampaignManager::Continue`; the campaign records a diagnostic and continues
the released progression rather than silently losing the unlock or rolling back
an already completed mission.

Deterministic incremental staging passes with 491 ordered patches and inventory
SHA-256 `6be2fc715c9bcbb9cd090005ec53da7cd27bd5704b5c23070e52ea9e326a3697`;
the staging inventory, debris scan and `git diff --check` pass. Source/staging
evidence only: no compiler, tests, emulator, physical device, GitHub, or GitHub
Actions runner was used.

## 2026-10-05 campaign intermission owner loss

Campaign intermission now classifies sustained absence of both dialogs and an
active original Movie mode. This closes an infinite pump after failed score
construction, a lost movie callback, or an unexpectedly vanished end menu,
while preserving unlimited valid dialog dwell and full movie duration.

Source inspection and `git diff --check` are the available evidence. No
compiler, tests, emulator, physical device, GitHub, or GitHub Actions runner was
used.

## 2026-10-05 campaign backdrop selection

Campaign backdrop lookup now distinguishes a valid match at catalog index zero
from a real lookup miss and stops at the first matching retail record. The
released index-zero fallback remains in place for missing states.

Deterministic incremental staging passes with 490 ordered patches and inventory
SHA-256 `389ebb97b2aa993a9b460f28f31c5132ab360527598b21cd2832f76bb298f9e6`;
the staging inventory, debris scan and `git diff --check` pass. Source/staging
evidence only: no compiler, tests, emulator, physical device, GitHub, or GitHub
Actions runner was used.

## 2026-10-05 load and replay inventory commit

The Vita frontend no longer resets original carried inventory merely because
the load dialog was invoked. Ordinary saves reset after their request is
latched; replay retains the existing reset in `CampaignManager::Replay_Level`
after difficulty acceptance. Cancel and no-selection paths preserve the
suspended campaign.

Deterministic incremental staging passes with 489 ordered patches and inventory
SHA-256 `0c7850abe0fd95f967e88d1771918b22b1b13907d8e1de0a9e28a96dc43007af`;
the staging inventory, debris scan and `git diff --check` pass. Source/staging
evidence only: no compiler, tests, emulator, physical device, GitHub, or GitHub
Actions runner was used.

## 2026-10-05 mission dependency preload admission

Original dependency preloading now reports optional absence separately from
malformed dependency chunks and rejected listed W3D assets. File open, chunk
closure, filename reads, child asset results and final stream status feed a new
dependency-preload failure code. The native failure latch now resets before
preload so that result survives into established level-load cleanup.

Deterministic incremental staging passes with 488 ordered patches and inventory
SHA-256 `e59bda7d9e17fe0f76e74fcb2ff712223c7f8316e5b4539a83488d31df3ee474`;
the staging inventory, debris scan and `git diff --check` pass. Source/staging
evidence only: no compiler, tests, emulator, physical device, GitHub, or GitHub
Actions runner was used.

## 2026-10-05 campaign state/source binding

The next-session campaign restore now requires the loaded original campaign
state to point at a `Level` directive matching the separately resolved archive.
Catalog, source, state-read, state-load and mismatch failures are classified
before world creation and routed through existing cleanup-gated menu recovery.

Deterministic incremental staging passes with 486 ordered patches and inventory
SHA-256 `9a0e690b9c4907c982e62c26a26f898338827bfc6e98ebbb1614b2a9fcb7eda9`;
the staging inventory, debris scan and `git diff --check` pass. Source/staging
evidence only: no compiler, tests, emulator, physical device, GitHub, or GitHub
Actions runner was used.

## 2026-10-05 original LAN browser routing

The Vita frontend now restores the linked original
`MPLanGameListMenuClass` factory during every dialog-manager initialization.
The LAN main-menu command can therefore route from original network
initialization into the original LAN browser instead of hitting a null factory.

Deterministic incremental staging passes with 485 ordered patches and inventory
SHA-256 `9ab8f19ef67bedabc43acbcb449b0d6abf23a86c317b6c2c088f757c944db056`;
the staging inventory, debris scan and `git diff --check` pass. Source/staging
evidence only: no compiler, tests, emulator, physical device, GitHub, or GitHub
Actions runner was used.

## 2026-10-05 configured Practice map-cycle names

The native next-round resolver no longer imposes an extra `C&C_` or
`Skirmish` prefix on original configured map-cycle entries. It accepts bounded
MIX basenames while still rejecting control characters, separators and colons;
the rooted file factory remains the availability owner. This preserves legal
later-slot maps selected by original `Rotate_Map`.

Source inspection and `git diff --check` are the available evidence. No
compiler, tests, emulator, physical device, GitHub, or GitHub Actions runner was
used.

## 2026-10-05 animated primitives and Practice menu handoff

Sphere and ring W3D prototypes now require one exact definition and unique
animation-channel records, retain child stream failure, and publish only after
successful admission. Separately, a Practice intermission that completes while
the original C&C reference menu is open now exits that nested pump when the
original restart, exit, or client-quit request appears, allowing the existing
outer transition owner to rotate/reload or cleanly leave the session.

Deterministic incremental staging passes with 484 ordered patches and inventory
SHA-256 `5df10056c72816b157e0c92b0640c01f8c5b9c03108c3ff023dbef36940a0192`;
the staging inventory, debris scan and `git diff --check` pass. Source/staging
evidence only: no compiler, tests, emulator, physical device, GitHub, or GitHub
Actions runner was used.

## 2026-10-05 fixed W3D prototype admission

Box and null-object prototype loaders now require their exact released record
size, a complete stream read and a nonempty terminated name. Truncated records
return through the existing WW3D failure path instead of publishing partially
initialized render prototypes.

Deterministic incremental staging passes with 483 ordered patches and inventory
SHA-256 `059da1e58c8bab9535c53b21b7301c4b97ccad3ec0a1f119d16b62b583624385`;
the staging inventory, debris scan and `git diff --check` pass. Source/staging
evidence only: no compiler, tests, emulator, physical device, GitHub, or GitHub
Actions runner was used.

## 2026-10-05 Dazzle definition admission

Original Dazzle prototypes now require exactly one nonempty name and registered
type. Duplicate, missing, truncated and unknown type records fail through the
existing W3D loader instead of publishing a prototype with an arbitrary type
zero. Dazzle rendering and the retail type registry remain the owners.

Deterministic incremental staging passes with 482 ordered patches and inventory
SHA-256 `ea7590dcc843d5ae08085953218b9cbcc22d8c2d0b9d29a54e85542bcfd26a53`;
the staging inventory, debris scan and `git diff --check` pass. Source/staging
evidence only: no compiler, tests, emulator, physical device, GitHub, or GitHub
Actions runner was used.

## 2026-10-05 WW3D aggregate load status

The original WW3D asset manager now propagates failures from hierarchy,
animation and prototype loaders and includes the chunk reader's sticky status
in its result. A required W3D file can no longer be reported as successfully
loaded after one of those original child owners rejected content. Publication
and failure cleanup remain with the existing asset manager and level lifecycle.

Deterministic incremental staging passes with 481 ordered patches and inventory
SHA-256 `6c51e64c9bd530866af09836377a4d20ef13b1e2e5959bc41e5a90bf36c34b1b`;
the staging inventory, debris scan and `git diff --check` pass. Source/staging
evidence only: no compiler, tests, emulator, physical device, GitHub, or GitHub
Actions runner was used.

## 2026-10-05 campaign catalog reinitialization

Source review closed a repeated-frontend-generation defect in the original
campaign owner. `CampaignManager::Init` now clears its process-global flow and
backdrop catalogs before reparsing retail `campaign.ini`, preventing duplicate
score/movie/level directives after recovery or reinitialization. Retail data
continues to own the complete sequence.

Deterministic incremental staging passes with 480 ordered patches and inventory
SHA-256 `474d34cab6a8e72e51016cfb9e875ae52ff9eaa7b37783d1ad6580bad492f74f`;
the staging inventory, debris scan and `git diff --check` pass. This is source
and staging evidence only. No compiler, tests, emulator, physical device,
GitHub, or GitHub Actions runner was used.

## Native retained procedural material passes

Renegade Vita — v3.5 active
[░░░░░░░░░░] 0/10 new runtime evidence gates complete

Now: review the source-only native projector/APT implementation and identify the
next original material-effect boundary without linking the incompatible desktop
FVF renderer.
Completed: existing `Submit_Mesh` callers retain their null/base behavior; the
native renderer now retains both MaterialPass and Mesh owners in separate rigid,
skinned and delayed-rigid FIFO queues, drains them in the original broad order
around decals, and releases them on flush, invalidation and shutdown. The
internal emitter selects the retained pass's shader, textures and material while
reusing original transforms, skin deformation, UV generation and material
lighting. Static-sort levels flush their own queued passes. TransitionEffect's
original Push/Pop route is restored. Rigid projected passes now transform the
original world cull box into model space, invoke the original cull-tree/backface
APT generator, and emit triangles in returned APT order. As in the original
`Render_Material_Pass`, skinned meshes keep their whole-mesh procedural path.
Evidence: source inspection, delegated read-only ownership review, deterministic
zero-fuzz patch replay and `git diff --check` only; no build, test, emulator,
device, GitHub or GitHub Actions runner.
Next: reconcile delegated source review, close any remaining mapper/projector
state gap, and then compile and validate when the runtime-test hold is lifted.
Blocker: runtime validation remains paused; changes local/uncommitted/unvalidated.

## Direct-IP two-generation round resources

Renegade Vita — v3.5 active
[░░░░░░░░░░] 0/10 new runtime evidence gates complete

Now: preserve original Direct-IP intermission and repeated-round ownership across
stock maps, TT-provided levels, override-only groups and Glacier supplementation.
Completed: `cWinEvent` hands map/mod CRC identity to the native client seam
without mounting original `.pkg` state; incomplete TT offers remain pending;
validated resources mount into an unpublished second factory; a latched restart
publishes the next stock/TT/Glacier provider set only after original
`Core_Shutdown`; and the new generation waits for reciprocal replicated
player/star binding. Direct round map validity fails closed while resources are
pending or failed, preventing stale stock files from authorizing a restart.
Cycle-over win events are claimed without preparing or downloading another
generation, leaving original intermission exit ownership intact. With no
end-of-offer packet in the admitted TT subset, selection uses a frozen resource
snapshot at the reliable win event and fails if its generation mutates before
publication; the remaining event-boundary protocol assumption stays explicit
in KNOWN_GAPS.
Evidence: source inspection, delegated read-only review, `git diff --check`, and
zero-fuzz reverse/forward patch structure checks only. No build, test suite,
emulator, physical device, GitHub or GitHub Actions runner was used.
Next: resolve final source review findings, then retain this batch for later ARM
compile/link and bounded Direct-IP repeated-round validation when the hold lifts.
Blocker: runtime validation remains paused; changes local/uncommitted/unvalidated.

## Fallible round-provider publication

Renegade Vita — v3.5 active
[░░░░░░░░░░] 0/10 new runtime evidence gates complete

Now: prevent a failed next-round provider transaction from loading against a
partial or stale resource set.
Completed: the original Combat core-restart callback now returns success or
failure after old-world shutdown. Failure records a dedicated resource-provider
load code and stops before Load_Level, player re-admission, loading-finished
events, MultiHUD initialization and waiting-player enablement. The current
Practice archive swap callback follows the new contract.
Evidence: source inspection and zero-fuzz deterministic patch application only;
no build, test suite, emulator, hardware, GitHub or GitHub Actions runner.
Next: compile and validate the current/pending Direct-IP generations now wired
through this fail-closed seam.
Blocker: runtime validation remains paused; changes local/uncommitted/unvalidated.

## Development campaign-save launch

Renegade Vita — v3.5 active
[░░░░░░░░░░] 0/10 new runtime evidence gates complete

Now: remove the tutorial-only bottleneck from the opt-in development save route.
Completed: full-port development builds accept sanitized original campaign save
requests only after the existing SaveGameManager-backed resolver validates the
save map and derives its retail archive name. The original load path still owns
archive availability and deserialization. Campaign death restart now supplies
the resolver's required save-classification output and rejects save sources in
that map-only reload envelope; the prior null output rejected every restart.
M00 demo remains tutorial-only and standalone mission requests
remain map-only.
Evidence: source inspection and local contract edits only; no tests, staging,
build, emulator, hardware, GitHub or GitHub Actions runner.
Next: compile the Direct-IP next-round provider transaction and continue
procedural material passes.
Blocker: runtime validation remains paused; changes local/uncommitted/unvalidated.

## Beacon checkpoint state and Direct-IP exit ownership

Renegade Vita — v3.5 active
[░░░░░░░░░░] 0/10 new runtime evidence gates complete

Now: preserve original beacon checkpoint state and consume remote terminal exits.
Completed: beacon save/load now retains warning time and weapon-definition
identity, restores legacy state conservatively, and reconstructs armed audio
without resetting original detonation state. Its two zero-fuzz staging patches
reproduce the active source byte for byte. Direct-IP broken-connection and
original pending-exit edges now enter the shared GameInitMgr teardown owner.
Evidence: source inspection, deterministic patch replay and diff inspection
only; no build, test suite, emulator, device, GitHub or GitHub Actions runner.
Next: validate the two-generation Direct-IP resource transaction before claiming
remote repeated-round restart; continue native procedural material-pass work.
Blocker: runtime validation remains paused; changes local/uncommitted/unvalidated.

## Per-generation player-binding evidence

Renegade Vita — v3.5 active
[░░░░░░░░░░] 0/10 new runtime evidence gates complete

Now: prevent a prior world's player evidence from admitting a later round.
Completed: interactive results now count loaded, reciprocally player-bound and
first-rendered world generations separately. Final success requires all three
nonzero counts to match. Campaign restart advances binding only after its
immediate original star contract succeeds; Practice/LAN advances only after the
post-restart simulation or replication frame establishes player/star/control
ownership.
Evidence: source inspection and local edits only; no staging, compilation,
tests, emulator, hardware, GitHub or GitHub Actions runner.
Next: Direct-IP next-round resource identity/preparation and procedural pass
rendering.
Blocker: runtime validation remains paused; changes local/uncommitted/unvalidated.

## M13 finale retail-to-source linkage

Renegade Vita — v3.5 active
[░░░░░░░░░░] 0/10 new runtime evidence gates complete

Now: the original M13 finale target/type is confirmed across private retail
data and released source.
Completed: read-only `M13.mix` inspection resolves `x0z_finale.txt`; its final
frame sends custom 445009 to placed object 1500017, matching
`MX0_MISSION_SUCCESS` and `MX0_Area4_Controller_DLS::Custom`, which owns
`Mission_Complete(true)`. The authored 22/25-second timer chain and final
camera/HUD restoration remain intact. No retail bytes or inventory were added
to tracked files, and no completion fallback was fabricated.
Evidence: local source and private retail inspection only; no staging, test,
build, emulator, device or GitHub Actions operation.
Next: eventual candidate evidence must distinguish Area4 FINALE timer delivery,
control-file open, target resolution, custom dispatch and completion callback.
Blocker: runtime validation remains paused; source work continues elsewhere.

## Frame-rate-independent stuck animation recovery

Renegade Vita — v3.5 active
[░░░░░░░░░░] 0/10 new runtime evidence gates complete

Now: the retained one-shot action recovery measures stalled gameplay time.
Completed: removed the 300/1,800 `Act()`-call thresholds that changed authored
completion timing with frame rate. The existing `Frame >= NumFrames-1`
completion correction remains authoritative; fallback completion now requires
five logical seconds with no frame advance, does not accumulate while paused,
and explicitly resets for objects under active cinematic freeze. The diagnostic
reports logical stalled time instead of misleading frame counts.
Evidence: source inspection and local source/patch/contract edits only; no test,
staging, build, emulator or device operation was performed.
Next: retain this in the eventual death/cinematic action acceptance matrix and
continue renderer/projector and complete-game lifecycle closure.
Blocker: testing/device hold; changes local/uncommitted/unvalidated.

## Procedural material-pass adapter rejection

Renegade Vita — v3.5 active
[░░░░░░░░░░] 0/10 new runtime evidence gates complete

Now: reject an adapter that depended on desktop renderer symbols absent from
the Vita link graph.
Completed: traced the proposed Mesh registration route through CMake and found
that Vita links the reduced `ww3d_dx8_boundary.cpp` implementation instead of
`dx8renderer.cpp`. `Register_Mesh_Type`, FVF material queues and skin-container
methods therefore have no linked implementation in the native graph. The
invalid source/patch changes were removed and the established transition guard
restored before they could become candidate state.
Evidence: source/link-graph inspection only; no staging, compilation, test,
emulator or device work was performed.
Next: implement a native queue with explicit Mesh/MaterialPass references,
uniform-pass geometry submission, skin deformation, APT selection, delayed
ordering and state restoration, or prove that the complete original renderer
can replace the reduced boundary without duplicate definitions.
Blocker: testing/device hold; changes local/uncommitted/unvalidated.

## Native DXT CPU/mip contract

Renegade Vita — v3.5 active
[░░░░░░░░░░] 0/10 new runtime evidence gates complete

Now: native DDS acceleration fails explicitly when lazy CPU reconstruction fails and preserves complete requested mip chains.
Completed: `GetSurfaceLevel`/`LockRect` no longer manufacture or expose blank surfaces after a failed lazy decode; native compressed upload is selected only when it represents every requested mip, otherwise the existing decoded path retains sub-4x4 tail levels.
Evidence: GPT-5.6 source audit and local source edits only; no staging/tests/build/device work.
Next: reconcile texture/static-geometry/audio residency under a shared measured resource budget.
Blocker: testing/device hold; changes local/uncommitted/unvalidated.

## Static-mesh mutation invalidation

Renegade Vita — v3.5 active
[░░░░░░░░░░] 0/10 new runtime evidence gates complete

Now: cached rigid-mesh streams are forgotten before released engine mutation entry points change their source data.
Completed: connected pass, material, texture and shader setters; writable colour/material/texture/shader array acquisition; geometry/UV/colour uniqueness; and alternate-material switching to model-scoped cache invalidation. Existing reset/destruction and user-lighting invalidation remain intact.
Evidence: GPT-5.6 source audit and local source/patch edits only; no staging/tests/build/device work.
Next: cover retained writable-array aliases and lazy DXT source/mip correctness, then reconcile the unified resource budget.
Blocker: testing/device hold; changes local/uncommitted/unvalidated.

## Transparent-sort low-memory correctness

Renegade Vita — v3.5 active
[░░░░░░░░░░] 0/10 new runtime evidence gates complete

Now: radix workspace growth no longer destroys the old workspace before allocation succeeds.
Completed: changed all five native sort-buffer allocations to non-throwing transactional replacement; allocation pressure retains the prior workspace and falls back to the original sorter instead of aborting under the target's `-fno-exceptions` build.
Evidence: GPT-5.6 source audit plus local patch/staged-source inspection; no executed tests/build/device work.
Next: close static-mesh cache mutation/lifetime validity before accepting the renderer optimizations.
Blocker: testing/device hold; changes local/uncommitted/unvalidated.

## Original Movies teardown ownership

Renegade Vita — v3.5 active
[░░░░░░░░░░] 0/10 new runtime evidence gates complete

Now: the original Movies dialog balances Bink and main-audio ownership on every teardown path.
Completed: added dialog destruction cleanup so frontend flush/session transition stops an active replay and releases temporary main-audio suppression even when Escape or a final render callback is not delivered.
Evidence: source inspection and local patch edit only; no staging/tests/build/device work.
Next: reconcile campaign, LAN/direct-IP and renderer/performance completion audits.
Blocker: testing/device hold; changes local/uncommitted/unvalidated.

## Atomic rooted save replacement

Renegade Vita — v3.5 active
[░░░░░░░░░░] 0/10 new runtime evidence gates complete

Now: interrupted save/config writes preserve the previous visible file.
Completed: current staged writer targets a sibling, closes it, then renames on
success; failed flush/close/rename removes the sibling and retains failure state.
Evidence: dev236 partial-save/source reconciliation and local edits only; no
staging/tests/build/device work.
Next: stale pending cleanup, terminal-save admission and invalid-save listing.
Blocker: testing/device hold; changes local/uncommitted/unvalidated.

## Original Practice win-screen resource closure

Renegade Vita — v3.5 active
[░░░░░░░░░░] 0/10 new runtime evidence gates complete

Now: canonical C&C victory dialog is selected for full-port generation.
Completed: added original dialog 248 required by restored CNCWinScreenMenuClass;
added its required-control generation gate; documented persisted higher
map-cycle entries and unchanged default looping.
Evidence: source inspection/local edits only; no generator/tests/build/device work.
Next: critical-control resource gate and remaining delegated audit integration.
Blocker: testing/device hold; changes local/uncommitted/unvalidated.

## Original campaign catalog readiness

Renegade Vita — v3.5 active
[░░░░░░░░░░] 0/10 new runtime evidence gates complete

Now: full-port New Campaign requires a non-empty original parsed catalog.
Completed: exposed read-only CampaignManager readiness and gated native startup;
retail campaign.ini remains the sole sequence/order owner and teardown stays balanced.
Evidence: source inspection/local edits only; no staging/tests/build/device work.
Next: integrate remaining campaign, Practice and full-game subsystem audits.
Blocker: testing/device hold; changes local/uncommitted/unvalidated.

## Practice map-cycle archive lifetime follow-up

Renegade Vita — v3.5 active
[░░░░░░░░░░] 0/10 new runtime evidence gates complete

Now: changed-map Practice archive publication occurs inside original restart.
Completed: confirmed one-map replay semantics; moved multi-map factory swap to
the post-Core_Shutdown/pre-Load_Level seam so old resources cannot outlive their
provider. Same-map replay and original rotation remain unchanged. Post-reload
player identity now rejects a missing/inactive/stale Practice binding while
leaving next-frame commando creation with original cNetwork/cGod ownership;
the first normal post-reload frame must then produce a mutually bound local star
with the expected control owner. Campaign restart requires cGod's immediate
original star binding.
Evidence: source inspection/local edits only; no staging/tests/build/device work.
Next: remaining original restart/player/resource ownership and campaign gaps.
Blocker: testing/device hold; changes local/uncommitted/unvalidated.

## Original gameplay overlay source consumers

Renegade Vita — v3.5 active
[░░░░░░░░░░] 0/10 new runtime evidence gates complete

Now: native frame calls shared original name/list and game-limit presentation.
Completed: original CombatGameMode overlay groups extracted and shared with
native simulation/render; existing cNetwork/cGod spawn owner traced and retained;
original non-mission player-list format action connected to Select release.
Original local-server bandwidth-budget adaptation now receives native frame
network/Combat intervals through the linked cSbboManager owner.
Missing original player/team/game-data process initialization and shutdown are
now connected around the native gameplay session under HUD coordinates.
Original player-name construction now treats the optional WOL presenter as
nullable while preserving its service-specific recruit tag.
Evidence: source inspection/local edits only; no staging/tests/build/device work.
Next: repeated-round progression and remaining original input/session gaps.
Blocker: testing/device hold; changes local/uncommitted/unvalidated.

## Original reload loading-screen source lifetime

Renegade Vita — v3.5 active
[░░░░░░░░░░] 0/10 new runtime evidence gates complete

Now: original Combat reload's fresh screen supplies scoped native callbacks.
Completed: first-load callback/model/font references released before full-port
gameplay; borrowed reload screen disarms before destruction; local reload uses
loading layout scope before existing gameplay rebind. Demo lifetime retained.
Evidence: source inspection/local edits only; no staging/tests/build/device work.
Next: remaining original restart/resource and campaign progression gaps.
Blocker: testing/device hold; changes local/uncommitted/unvalidated.

## Skirmish next-round rejection source classification

Renegade Vita — v3.5 active
[░░░░░░░░░░] 0/10 new runtime evidence gates complete

Now: next-round source/archive rejection retains failure before original restart.
Completed: original default map-cycle and Practice launch re-inspected; missing
failure classification connected to existing cleanup-gated menu recovery.
Evidence: source inspection/local edit only; no staging/tests/build/device work.
Next: remaining original restart/loading/resource ownership gaps; repeated-round
acceptance and campaign completion stay open.
Blocker: testing/device hold; source work continues. Changes uncommitted.

## Manual save and restored-player failure source wiring

Renegade Vita — v3.5 active
[░░░░░░░░░░] 0/10 new runtime evidence gates complete

Now: manual-save errors retain the original dialog; invalid restored bindings
request guarded original-menu recovery after cleanup.
Completed: writer status connected to manual dialog, original error popup,
null-factory slot-search exit, free-space-query feedback; four existing player
binding rejections retain failure code11. Original terminal-state save reviewed.
Evidence: source inspection only; no staging/tests/build/device work.
Next: original save/state/frontend gaps; terminal popup restoration remains open.
Blocker: testing/device hold; source work continues. Changes uncommitted.

## Initial mission/save failure recovery source wiring

Renegade Vita — v3.5 active
[░░░░░░░░░░] 0/10 new runtime evidence gates complete

Now: known local initial-load failure routes request original-menu recovery.
Completed: rejected selections/missing selected MIX and original reported load
failures retain distinct evidence; pre-load owns partial teardown; loading gates
unwind; early SP/partial network/server-FPS ownership retained for cleanup.
Recovery requires null game data/transport/server-FPS as well as world resources.
Evidence: source inspection only; no staging/tests/build/emulator/device work.
Next: save/death-state and remaining original frontend/session ownership gaps.
Blocker: testing/device hold; source work continues. Changes uncommitted.

## Original mission replay frontend source wiring

Renegade Vita — v3.5 active
[░░░░░░░░░░] 0/10 new runtime evidence gates complete

Now: original unlocked-map difficulty and deferred replay source route connected.
Completed: LoadSPGame bypass restricted to demo; difficulty callback records
replay; selection retained across pause/death cleanup; startup invokes original
CampaignManager replay. Final-score/menu save/replay choices use their own
load handoff. Original difficulty load semantics inspected.
Evidence: source inspection only; staging/compile/runtime behavior unverified.
Next: remaining initial-load failure and save/frontend ownership gaps.
Blocker: testing/device hold; source work continues. Changes uncommitted.

## Original campaign death/failure source wiring

Renegade Vita — v3.5 active
[░░░░░░░░░░] 0/10 new runtime evidence gates complete

Now: original death/failure UI and deferred restart/load/quit are source-wired.
Completed: real popup handlers and cGod/frontend includes selected; restart
request consumed between frames through original cGod; original load-menu
location and selected-source retention restored; terminal evidence retained
until actual reload. Shared reload presentation references are rebound.
Evidence: source inspection only; no executed staging/tests/build/device work.
Next: remaining original session/frontend ownership gaps.
Blocker: validation/device hold; source development continues.

Reload callback follow-up: original Load_Level preserves an active native
observer before object/script creation; new callbacks are no longer reset
after reload. The first terminal-event consumer offers deferred failures/death
to original cGod with its duplicate/state guards. Source-only wiring; startup
callback behavior remains unverified.

## Original Practice victory screen source wiring

Confirmed original DoMapsLoop true: one-map cycles replay, longer cycles
advance and wrap. Restored source selection/creation and real close callbacks
for the original CNC win dialog. Optional WOL lookup is guarded and native
cancel requests deferred original teardown; automatic countdown close still
leads to original cycle restart. Also replaced messages.cpp's empty GameInit
include in the full frontend so cycle-end/manual-exit requests reach the real
owner. No original round rule changed. Source only,
local/uncommitted/unvalidated; no tests/build/staging/device actions.

## Failed Practice reload recovery source wiring

Separated known required-load failure from renderer failure in the native
result. Original menu re-entry now requires released world/player/network,
renderer and audio state; the failed session remains excluded from PASS.
Recovery logs retain code/count and menu re-entry primes existing held-key
tracking. Local/uncommitted/unvalidated; no tests/build/staging/device actions.

## Required Practice reload failure propagation

Reused the existing native required-load status at original Combat Load_Level.
Known failures now skip post-load gameplay finalization; the shared restart
owner suppresses in-game/loading-success handoff and native cleanup observes
the failure. Corrupt-level menu recovery remains open. Local source only;
no staging, tests, builds or device actions.

## Original pending game-exit source wiring

Connected local map-cycle/manual-exit requests to original GameInitMgr::Think
between native frames. Read-only request query, presentation reference release,
and observed Combat inactivity preserve original teardown ownership; full exit
and menu return remain distinct. Source only, uncommitted/unvalidated; no
tests/build/staging/device actions. See PRACTICE_COMPLETION_WIRING.md.

## Practice completion source trace

Local source now connects a shared original Combat restart consumer between
Practice frames. It mounts changed-map data, releases old presentation references,
restores completion/HUD bindings and resets cached observations after original
reload. Unsupported/missing next archives return through normal cleanup.
Patch application, compile and runtime behavior remain unvalidated; all edits
local/uncommitted. Remote restart remains separate and incomplete.

Confirmed existing original network win/intermission owner and missing native
core-restart consumer. Remote handling currently treats restart as menu exit.
Original restart unloads level/resources; native cached state must be reconciled
before connecting it. Source evidence only; no tests/build/device actions.
See [Practice completion](PRACTICE_COMPLETION_WIRING.md).

## Single-player completion priority

M13 finale source trace identifies the Area 4 controller in Test_DLS.cpp,
its 25-second FINALE timer, Test_Cinematic control file and custom success
event. Area 3's end zone and the beacon planter do not own mission success.
Current retail control-file target and live delivery remain unverified;
no forced-success workaround or authored timing change was made.

Source review traces the existing original CampaignManager intermission route
and finds a missing native consumer for its next-level autosave request.
Local source now connects a shared original Combat autosave consumer after
simulation, retaining request clearing and checking close-time write status.
M13 finale, score/next-level behavior and Practice restart remain unverified.
No tests, builds or device actions under the hold. See
[completion review](SINGLE_PLAYER_COMPLETION_WIRING.md).

## Native text-entry provider correction and chat controls

Inspection found the existing SceImeDialog provider and EditCtrl/session/input/
renderer hooks; earlier missing-provider wording was incorrect. Added local
non-mission chat chords (Select+Triangle public, Select+Circle team), Square
submission to original focused-edit Enter handling, and a generic keyboard
title. Source only; no executed checks, builds or device actions. See
[chat route](ORIGINAL_CHAT_ROUTE_WIRING.md).

## Original public/team chat entry source wiring

Extracted the original chat-entry block into a shared Combat method and called
it from native input processing. Existing popup/dialog/text-event owners are
preserved. Vita text entry and bindings remain absent; no usable-chat claim.
No executed validation or device actions under the hold. See
[chat entry](ORIGINAL_CHAT_ROUTE_WIRING.md).

## Original radio route source wiring

Selected the original radio display unit, separated original radio command
processing from online-UI guards, and connected its shared original input owner
and HUD rendering to native frame boundaries. Source edits only; staging,
compile/link, Vita controls and controlled peer acceptance remain open.
No tests or device actions. See [radio route](ORIGINAL_RADIO_ROUTE_WIRING.md).

## A3.6 source follow-up

Save-owner continuation carries native provider close-time status through
SaveGameManager to original Quick_Save. Failed open/write now suppresses the
success HUD and slot toggle. New staging patches are selected but unexecuted;
native FileClass interface changes require a coherent rebuild. No tests,
builds, device actions or acceptance claims. Changes remain local.

Reviewed main through9f05633 and preserved the performance overhaul. Local
corrections check log sync deadlines while producers remain active, stop the
writer on sink failure, wake flush waiters, and retain staged-save write failure
until successful reopen. Source inspection only; no tests/build/device actions
under the user's current restriction. Final save failure propagation into the
original caller and GPU-cache/render/audio review remain open. No new physical
gate or performance acceptance. See
[source review follow-up](A36_SOURCE_REVIEW_FOLLOWUP.md).

## Dev238 M13 performance candidate — 2026-10-04

Performance is the active development priority. Dev236 physical combat records
15.052 cumulative FPS and rolling p95/p99=301.962/490.461 ms near frame3840.
Sampled mesh submission dominates renderer CPU time. Dev238 prepares the
unchanged inverse-transpose normal arithmetic once per original mesh pass.
Focused production material/normal checks pass, including sanitized testing;
host improvement is directional only. All502 host and13 ARM/package actions
pass; Vita3K installed hashes match without launch. Final isolated host median
is16.1% lower. Authorized physical candidate staging begins after confirming
only VitaShell is running and installed dev236 matches rollback identity.
Dev238 executable is now replaced with both hash guards and independently
hash-verified; physical performance and pixels remain unverified.
Launch process153561863 is confirmed. User requested to observe the untouched
scripted opening and first fight; no synthetic input was sent.
No physical performance acceptance. See
[normal preparation](M13_NORMAL_PREPARATION_PERFORMANCE.md).

## Dev236 physical quicksave freeze — 2026-10-04

User confirms opening combat overlap is gone, then reports quicksave freeze
and absent finale/repeating beacon. Matching log proves original save entry;
private checkpoint grew then stalled at 212383 bytes with unfinished outer
and conversation chunks. It is not a verified save. Process remains present;
bounded bridge capture lacks required registers/stack/stop capabilities.
Dev237 adds bounded original save-phase diagnostics; 502 host checks and ARM/
package identity pass. Vita3K installed hashes match without launch. No physical
deployment or corrected save/reload result. Original
finale timers cannot advance during synchronous saving. Whether the finale
failed independently before saving remains unknown. See
[quicksave evidence](M13_QUICKSAVE_HANG.md).

## Dev234 pause-route allocation lead — 2026-10-04

The user confirms crash-dump screen after Select+Start. The process-matched
temporary dump is incomplete; four ELF segments exceed its bounds. Intact
bounded notes and available stack bytes support another allocation-failure
lead in AIL_open_stream_by_sample's encoded image allocation. Dev236 uses
checked non-throwing image storage, closing the source on failure and retaining
original callback/decoder ownership. Two audio tests pass, including forced
image failure/close/retry and sanitized mixer validation. All 502 host checks,
six ARM compile/link and seven package actions pass. Vita3K installed hashes
match without launch. Dev236 physical executable replacement is independently
hash-verified; corrected hardware behavior remains pending.
Pause, checkpoint write/reload, heap pressure and severe M13 costs remain open.
See [partial-dump evidence](M13_PAUSE_STREAM_ALLOCATION.md).

## M13 cinematic ordering — 2026-10-04

User confirms dev234 Recruit mission starts, closing the earlier null-viewer
crash checkpoint. Intro camera/event order is still incorrect. Matching log
proves port-added dispatch yielding exposes Havoc's ground view with control
enabled while zero-time cinematic commands remain pending. Dev235 restores
original complete due-command batches; eight focused preparation tests pass,
including actual compiled parser ordering/timer/FrameSync checks. All502 host
and ARM/package checks pass; Vita3K installed hashes match without launch.
User subsequently reports Select+Start crash/dump; log ends at original pause
entry, no new dump available yet. Recorded cumulative FPS13.382 at frame3960
and continuing audio allocation failures confirm serious open costs.
No new physical candidate deployed. Physical cinematic ordering,
audio, final-gate recovery and save/reload remain open.
See [dispatch evidence](M13_CINEMATIC_DISPATCH.md).

## Fresh Recruit start crash — 2026-10-04

Dev233 failed on the fresh New Game/Recruit route before M13 loading. The
matching process dump relocates to TextWindowClass::Display, called by the
original objectives viewer, whose window has not yet been initialized.
Combat suspension unconditionally hid that window; the earlier dev230 route
had first initialized it through Tutorial. Dev234 patches original Suspend
to hide only a displayed viewer, preserving message-window and base-mode
suspension. All502 host tests and ARM/package checks pass. Vita3K installed
hashes match without launch. Dev234 is installed by hash-guarded executable
replacement and independently hash-verified; process44638429 launch confirmed.
Corrected New Game/Recruit gameplay and save/reload remain unverified.
This is separate from the dev230 end-gate audio allocation lead. Development
save write/reload testing is pending startup recovery.

Private dev233 log SHA-256:
`c34069a984823febf84bf542bd8af90240c135fa0ab1ce2e3215407c82b993ac`;
dump SHA-256:
`95195162bd97e0a451f8253bcc0a41db1412b1f055b8ef306a937e37b986007b`.

## Dev233 installed; development checkpoints — 2026-10-04

At the user's request, dev233 replaced only the Renegade executable after
old/new hash checks, with a matching dev230 rollback artifact retained locally.
Independent remote hash matches SELF
`dea8ae6ea2a389da0992e7838183145f7cb55770b83223e083c4ebd1b12a77db`.
Launch was accepted and process38281373 confirmed running. Corrected gameplay
and final-gate behavior remain unverified; no synthetic inputs were sent.

Original development checkpoint route already exists: Select+Square produces
F5, original edge-triggered Quicksave calls CombatGameModeClass::Quick_Save,
alternating `save/quicksaveA.sav` and `save/quicksaveB.sav`. Writes and reads
resolve under `ux0:data/renegade/user/save/`, and the original Load Game dialog
enumerates saves. The directory is currently empty on the device; no save
write/reload success is claimed. User has been told the chord. Next hardware
step is create one at a safe gameplay point, verify the written file, retain
a distinct development copy and reload it through the original frontend.
Saves remain private and excluded from Git and packages.

## Recruit M13 final-gate crash — 2026-10-04

User-observed rope/ambush/NPC/script/tank progression was mostly intact,
with slowdowns and unexpected cutscene combat/chatter/reload audio. Dev230
crashed before mission completion. Matching new process dump and log are
retained privately; relocated PC is libc's abort trap. A bounded heuristic
stack scan and matching disassembly support uncaught allocation failure in
production WAVE decoding. Dev233 returns the existing provider failure result
on bad allocation, preserving prior output. Forced-failure and sanitized audio
tests and all501 host checks pass. Decoder-only exception handling closes the
initial ARM compile failure; repeated ARM/package checks pass and Vita3K
installed hashes match without launch. Heap pressure,
unexpected audio, final score screen and M01 transition remain open.
See [crash evidence](M13_GATE_CRASH.md). No device mutation or PSTV claim.

## Physical tutorial completion — 2026-10-04

The user reports completing Tutorial on dev230. The retained candidate log
corroborates all six original objectives accomplished at frames27904–27905;
subsequent multiplayer-primer conversations continue. This is physical Vita
completion evidence for this run, not full-game or PSTV acceptance. The
reported scope binding and rotating-light defects remain open on dev230.
Dev232 is packaged but not deployed. The intended M13 ion-beacon save was
not present according to the user; save loading and M13-to-M01 transition
were not tested. Next route is original New Game campaign progression.

Private log: `build/device-evidence/A3.5-dev230-20261004/runtime-tutorial-finished.log`,
SHA-256 `bf071dcd591b9915be35e159e2593ee8384393b7a92cc8ea423ef01feee5b495`.

## Sniper scope binding — 2026-10-04

Dev232 removes the Vita override that moved original UseWeapon from L to
Triangle after the original secondary-fire setter bound both actions to L.
Triangle remains Action for interactions; D-pad Up/Down remains scope zoom.
A compiled regression uses the actual original setter and Vita assignments
and verifies those bindings. All 500 host tests pass, followed by six ARM
compile/link and seven package actions. Vita3K installed hashes match without
launch. The physical dev230 run remains untouched. Scope behavior
on corrected Vita/PSTV hardware remains unverified.

Evidence: `staging/combat/input.cpp` couples secondary fire to UseWeapon and
keeps secondary fire held while UseWeapon uses BUTTON_HIT. Original
`staging/combat/soldier.cpp` toggles SNIPING_FLAG when the selected weapon can
snipe; the same weapon-use action detonates C4. These original semantics are
preserved. `tools/test_vita_camera_input_contract.py` compiles the actual
original setter with production Vita assignments; the earlier override fails
its L-binding assertion. Hardware checks still require one toggle per L edge,
no repeated toggles while held, release/repress toggling, zoom while scoped,
Triangle interactions, and C4 detonation. First full dev232 validation failed
under tracer because LeakSanitizer cannot run under ptrace, plus the stale
Triangle expectation; that expectation is corrected and sanitized validation
passed outside the tracer with sanitizers enabled.

2026-10-05 source continuation: the original controls UI now describes the
already-restored Vita bindings for primary fire, secondary fire/UseWeapon,
reload, both weapon-cycle directions, sniper zoom and camera toggle instead of
falling through to `Unbound`. This changes labels only; the original Input
action map and Dev232 L-edge scope behavior remain the owners. The update is
uncompiled and has no new Vita/PSTV evidence.

PSTV continuation: original `FirstPersonToggle` now also receives a
campaign-only Select+Circle chord because PSTV cannot emit rear-touch input.
The chord suppresses Circle crouch for that edge. Practice/LAN retain their
existing Select+Circle team-chat route, plain Circle remains crouch, and Vita
rear touch remains available. This is source-only and physically unverified.
Both original control-description routes now show that composite camera-toggle
label, and the configurable-controls key-name route identifies F5 as
Select+Square instead of an untranslated keyboard key.

## Animation clock regression — 2026-10-04

The user observed occasional smoke-stack light-cycle restarts during dev230
play. Source inspection found a second native WW3D clock writer before the
original TimeManager advancement, including pause. The actual original
animation method reproduces1,536 backward events/resets over4,096 irregular
frames; original-only ownership passes pause/rollover checks. Dev231 removes
the duplicate writes and passes two focused tests. Full host/ARM/package
checks pass (499 host tests, five ARM actions, seven package actions), with
Vita3K installed hashes verified without launch. The physical dev230 run remains untouched; the specific
light's corrected behavior is unverified. See [clock evidence](ANIMATION_CLOCK_OWNERSHIP.md).

## Dev230 passes prior crash checkpoint — 2026-10-04

Continued manual testing: the user reports gameplay is working well. The
user subsequently reports reaching Mobius while continuing the tutorial;
this is user-observed progression, not a completed tutorial acceptance gate.
The
retained log shows movement/ladder use, streamed Logan/Sydney dialogue, the
first two original objectives accomplished, nine pistol shots and Gunner's
sniper-rifle lesson. These are partial progression checkpoints; mission
completion and broader correctness/soak remain open. Dev230 remains installed.

Installed SELF hash matches dev230. The original movies/menu route completed;
manual Cross entered Tutorial after acknowledged automated taps failed to
activate the menu. The user confirms Logan's conversation started, matching
`MTU_LOGAN_START` at frames31–33 in the candidate log. The dev229 particle-table
crash did not recur before that checkpoint. Dialogue/audio, movement/camera,
progression, repeat transitions and soak remain pending; no overall native
mission/runtime gate is closed. See [physical repeat](POINTGROUP_LIFECYCLE_CRASH.md).

## Dev229 tutorial crash; Dev230 correction — 2026-10-04

The user reported a crash before Logan's conversation. The matching runtime
log and process-matched PSP2 dump are retained privately. Source-derived dump
registers and relocated disassembly point to a null triangle UV table read in
original PointGroup rendering. Native startup omitted the original PointGroup
initialization after the material pool. Dev230 restores initialization and
paired shutdown; 494 full contracts, three lifecycle source tests and ARM/
package identity pass. Vita3K title installation is hash verified without
launch; the physical repeat result is recorded above.
Movie/menu success remains separate; mission/runtime
acceptance remains 0/10. See [crash evidence](POINTGROUP_LIFECYCLE_CRASH.md).

## Dev229 physical frontend test — 2026-10-04

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

PS Vita testing resumed with user authorization. Dev229 SELF/VPK identity
passed; all seven installed Vita3K title members match the VPK, without an
emulator launch. The original physical executable was backed up and verified
before hash-checked replacement. Installed SELF SHA-256:
`78e59ac9795e13983d4c70f871e1f88b81c8637c3fa8b759ecddf38d5c192fef`.

Physical launch was confirmed. Candidate logs show both original startup
movie routes and subsequent main-menu activation. The user observed movies
playing correctly without audio issues or slowdown and confirmed the menu
was visible and readable. This is user-observed frontend evidence, not a
measured performance result or proof of projected shader execution.
One automatically released 100 ms Down tap moved the highlight to Multiplayer
Internet, confirmed by the user. Subsequent 100 ms Up and Cross taps completed;
the user confirmed Tutorial highlighted in the Single Player dialog. A further
100 ms Cross tap entered original M00 tutorial loading; the candidate log
records CombatGameMode preload and retail dependency loading. Gameplay
rendering, controls and mission progression remain pending. Local evidence is retained under
`build/device-evidence/A3.5-dev229-20261004/`; original executable backup is
under `build/device-backups/A3.5-dev229-20261004/`. PSTV remains untested.

## Projective coordinate storage and shaders — 2026-10-04

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Completed: original projected S/T/divisor survives opt-in immediate/indexed
storage and fragment division; ordinary layouts/cache keys are retained.
Evidence: previous production assertion fails;1,000 interpolation cases,
24 storage/draw cases, pool/null failure checks and48 shader-source interfaces
pass. Dev229 passes494 contracts,30 archive ABI checks and six ARM actions.
Next: native shader compilation and fixed-scene pixels, then original additional
material-pass/projector execution. Runtime resumed in the test above; mixed wchar_t ABI,
memory/frame-time and physical acceptance remain open. See
[projective evidence](PROJECTIVE_TEXTURE_COORDINATES.md).

## Surface normal transformation — 2026-10-04

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Completed: direct lighting and direct/indexed generated coordinates use inverse
transpose normals, preserving matrix conventions and translation independence.
Evidence: original nonuniform-scale assertion fails;1,000 production-body normal
cases pass sanitizers;492 focused contracts and six Dev228 ARM actions pass.
Next: projective texture divisor must survive dependency storage/shader paths;
pinned vitaGL only exposes two-component immediate coordinates. Physical pixels,
performance and mixed wchar_t ABI remain open. See
[normal and projective boundary](NORMAL_TRANSFORM_AND_PROJECTIVE_BOUNDARY.md).

## DX8 ambient state identifier — 2026-10-04

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Completed: ambient state uses API identifier 139; literal-state regression
rejects the former identifier 26 without changing the color. Evidence: two
pre-fix failures;13 executable checks,492 focused tests and136 Dev227 ARM
compile/link actions pass. No device action or visual acceptance is claimed.
See [ambient state evidence](DX8_AMBIENT_STATE_ID.md).

## Surface raster lock cleanup — 2026-10-04

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Completed: invalid raster pitches release acquired provider locks; rectangle
copy validates both pitches without changing valid padded rows or conversion.
Evidence: pre-fix production-method assertion reproduced;19 cases pass
ASan/LSan/UBSan outside tracing;492 focused contracts and651 Dev226 ARM
compile/link actions pass, with artifact hashes retained. Next: original
material/UV/specular and retained native surface/pixel acceptance.
Blocker:none for source work;physical behavior remains unverified.
See [surface cleanup](SURFACE_RASTER_PITCH_CLEANUP.md).

## Selected script warning closure — 2026-10-04

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Completed: two live M03 RMV bindings keep integer payload/save semantics while
dropping a dead pointer round trip; the unbound PDS test warning is excluded
with all-map and caller proof. Evidence:45-unit denominator reconciles;491 fast
contracts and634 ARM actions pass as Dev225. Next: resume S1 skipped-behavior
classification and S2 renderer gaps. Blocker:mixed wchar_t ABI/native acceptance.

## Mission08/Mission10 Apache controller bounds — 2026-10-04

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Completed: duplicated three-slot controllers now bound event/timer indices and
reload the sender's authored area after the player exits; int text fits ILP32.
Evidence: eight original callback failures reproduced; corrected/valid/high-ID
routes pass ASan/UBSan. Dev224 passes 491 contracts and all 634 ARM actions.
The refreshed 45-unit compiler denominator falls from five to three warnings.
Next: classify the retained PDS/RMV host pointer casts, then continue S1/S2
coverage clusters. Blocker:none; wchar_t ABI and native acceptance remain open.

## Mission09 camera bounds correction — 2026-10-04

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Completed:original callback overrun reproduced;five-slot correction passes
all/empty/sparse/last-slot and repeated-entry cases.27 maps retain15 M09 bindings.
Evidence:host617/ARM634 actions;485 fast contracts;four new and48 focused tests.
All44 selected scripts recompile;five remaining compiler warnings stay open.
Next:pointer sender/lifetime and Apache array/range review, then real callbacks.
Blocker:none for source work;wchar_t ABI and native acceptance remain open.

## Whole-script optimized compiler diagnostics — 2026-10-04

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Completed:45 DSP rows retained;44 selected units compile in isolated outputs.
Evidence:all GCC JSON parses succeed;seven tests include a real warning fixture.
Source confirms M09 camera[5] is read through ten loop iterations;five further
warnings need range/pointer-lifetime review. Runtime source remains unchanged.
Next:actual M09 camera callback sanitizer and all-map activation provenance.
Blocker:none for source investigation;native acceptance remains open.

## Mission03 host pointer exchange fix — 2026-10-04

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Completed:three original synchronous pointer exchanges use scoped host tokens;
native preprocessing stays identical. Actual senders/receivers pass sanitizers.
Evidence:host runtime compile/link;Dev222 ARM six actions and485 contracts pass.
S1/command joins/portability/gap register refreshed;312 zero-fuzz patches retained.
Next:remaining whole-script dataflow and actual all-map gameplay/callback evidence.
Blocker:none for source work;native acceptance and wchar_t ABI remain open.

## Original custom-event timing — 2026-10-04

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Completed:unchanged original command verifies inline/reentrant observer delivery
and stack mutation before return;positive delays preserve queue arguments.
Evidence:nine host ASan/UBSan contracts;ARMv7 hard-float object compile passes.
Next:host pointer-exchange compatibility and actual Mission03 callback evidence.
Blocker:none for source work;real timers/observers and native acceptance remain open.

## Whole-script compiler assumptions — 2026-10-04

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Completed:45 DSP units and45 headers inventoried on original/staged sides;
nine syntax categories retained with unknown status and explicit coverage limits.
Evidence:source inspection links three M03 address-to-int events to pointer
receivers;installed toolchains confirm distinct ILP32/LP64 widths.
Thirty-four tests and exact inventory regeneration pass;53,066 records retained.
Next:original callback timing and host compatibility ownership, then dataflow
and remaining all-map/mode behavior closure.
Blocker:none for source work;native mission/performance acceptance remains open.

## Cinematic alternative/failure execution — 2026-10-04

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Completed:25 additional original dispatch cases cover audio/detachment/creation,
failed creation, guarded no-effect paths and slot preservation.
Evidence:retained host ASan/UBSan executable/logs and matching public receipt.
Next:real engine object/callback integration and remaining system coverage.
Blocker:none for source work;native acceptance remains open.

## Command and dispatch gap reconciliation — 2026-10-04

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Completed: four command/dispatch inventories and nested candidates retained in
the full register; parent identities and measured partitions checked.
Evidence:22 consolidation tests pass;46,695 overlapping records reconciled.
Next:real engine object/callback integration and alternative dispatch paths.
Blocker:none for source work;native effects and full-game acceptance remain open.

## Original cinematic dispatch execution — 2026-10-04

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Completed:18 original title branches pass bounded callback routing/arguments,
slot changes and max32-bit primary ID;camera release/prefix/unknown checks pass.
Evidence:retained host ASan/UBSan executable/logs/receipt;seven tests pass.
Next:alternative/failure paths and real engine object/callback integration.
Blocker:none for source work;native effects/acceptance remain open.

## Cinematic dispatch dependency denominator — 2026-10-04

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Completed:18 original dispatch branches retain handler hashes/lines and32 engine
command dependencies. Existing control vocabulary reconciles exactly.
Evidence:33 focused tests pass;independent regeneration matches.
Next:bounded branch execution and slot/object/callback dependencies.
Blocker:none for source work;runtime/Dev221 unchanged,native effects unverified.

## All-archive original cinematic scheduling — 2026-10-04

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Completed:426 text occurrences in31 archives match original compiled scheduling;
10,955 records agree on timestamp bits/order/command fingerprints under sanitizers.
Evidence:retained executable/logs/metadata receipt;four focused tests pass.
Reference signed-char token handling corrected;retail data/runtime unchanged.
Next:command dispatch dependencies and native presentation/playback evidence.
Blocker:none for source work;native acceptance remains open.

## All-map local text transport — 2026-10-04

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Completed:27 archives inventoried;142 local text members across11 maps match
original host FileFactory/MIX text transport.16 zero-member maps remain explicit.
Evidence:bounded debugger runs,four tests and exact retained-receipt replay pass.
Next:original cinematic parsing/dispatch and full all-map dependency closure.
Blocker:none for source work;native playback and gameplay remain open.

## Shared retail MIX text transport — 2026-10-04

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Completed: original host FileFactory/MIX plus text commands match all 283 unique
shared text members against archive line hashes/counts. Public metadata only.
Evidence: bounded debugger run and four reference/boundary tests pass.
Next: per-map controls, original cinematic dispatch and startup integration.
Blocker: none for source work. No native/playback acceptance or device action.

## Original text-file command boundary — 2026-10-04

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Completed: three original commands pass ASan/UBSan with real host pointer tokens;
line/EOF/truncation/open/close behavior is retained, including original size+1
buffer convention. Cinematic caller uses the matching 200/199 allocation.
Evidence: retained compiled fixture, runtime logs and public source-hash receipt.
Next: actual file-factory/MIX transport and remaining changed command owners.
Blocker: none for source work; native I/O/playback remain unverified.

## Command-to-port dependency candidates — 2026-10-04

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Completed: all 202 command records joined to port function/macro candidates;
47 commands have 76 matched call names. Collisions/unmatched calls stay explicit.
Evidence: nine tests pass; regeneration matches. Runtime/Dev221 unchanged.
Next: qualified original downstream methods, macro branches and transitive calls.
Blocker: none for source work; behavior statuses and native acceptance remain open.

## Original command table initialization — 2026-10-04

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Completed: original host table initializes 202/202 non-null assigned functions;
both overloaded selections resolve. All 202 exact signatures are retained in
Dev221 ARM symbols. Receipt pins binary, source, probe and symbols.
Evidence: bounded host debugger execution; no command callbacks or retail data.
Next: downstream owner guards and normal startup/ARM initialization evidence.
Blocker: none for source work; native gameplay acceptance remains open.

## Command definition identity correction — 2026-10-04

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Completed: exact function identity eliminates one false ambiguity; both real
overload sets retain their definitions. Current 202 rows: 192 equal, eight
changed, two assigned-overload selections unresolved; all statuses unknown.
Evidence: seven tests pass; independent regeneration matches exactly.
Next: signature selection and downstream platform-owner joins.
Blocker: none for source work. Runtime code/Dev221 unchanged; no device action.

## Script command body denominator — 2026-10-04

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Completed: all 202 command slots have original/staged body records: 191 equal,
eight changed, three unresolved; all behavior statuses remain unknown.
Evidence: six tests pass; regeneration matches exactly. Runtime source and
Dev221 host/ARM artifacts remain unchanged.
Next: overload resolution and downstream owner/guard joins across all commands.
Blocker: none for source work; physical acceptance remains open.

## Script save-data boundary inventory — 2026-10-04

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Completed:all45 shipped units yield eight explicit Load_Data destinations.
Source review identifies assertion-only shared capacity validation and missing
positive-length/termination checks in the cinematic saved-command caller.
Evidence:22 focused tests pass; source and original shared-owner hashes retained.
Next:shared bounds/cinematic buffer fix with sanitizer regressions and ARM link.
Blocker:none for engineering. Existing round trips do not prove malformed loads.
No runtime source change, device action or emulator launch.
See [script ledger](SCRIPT_LAYER_SWEEP.md).

## Original cinematic parser sanitizers — 2026-10-04

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Completed:seven original parser cases and independent cursors pass under
ASan/UBSan, alongside camera/clock/slot/control save-load and pending audio once.
Evidence:retained matching host executable, compiler/runtime logs and source-hash
receipt. Runtime sources and retained ARM candidate are unchanged.
Next: cinematic command dispatch and malformed-save bounds; startup modes.
Blocker:none for engineering; retail playback/native acceptance remain open.
No device action or emulator launch.
See [script ledger](SCRIPT_LAYER_SWEEP.md).

## Parameter-method surface breadth — 2026-10-04

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Completed:45 shipped units and45 headers yield1,285 parameter syntax candidates;
1,201 match prior live-body reads and84 are additional helper/parser/header syntax.
Evidence:21 focused tests pass; source/project/parent hashes retained. Definitions
and declarations are distinguished from call candidates; no runtime proof added.
Next: cinematic parser bounds/command semantics and startup game modes.
Blocker:none for engineering; native acceptance remains open.
No runtime source change, device action or emulator launch.
See [script ledger](SCRIPT_LAYER_SWEEP.md).

## Original script parameter execution — 2026-10-04

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Completed:14/14 synthetic cases exercise original script creation and parameter
APIs. Underscore mismatch, missing values, empty-set retention, trailing commas
and numeric/vector conversions are verified on host; mission callbacks are open.
Evidence:matching retained host ELF and seven source hashes;17 consolidation
tests pass. No runtime source change, device action or emulator launch.
Next: helper/macro parameter coverage and startup game-mode activation.
Blocker:none for engineering; full mission/native acceptance remains open.
See [script ledger](SCRIPT_LAYER_SWEEP.md).

## Original script parameter reads — 2026-10-04

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Completed:1,201 call sites across1,636 live bodies partition into1,146 matching
names,35 literal indices and20 absent names in eight scripts. Original typos
remain preserved; direct authored map references are recorded separately.
Evidence:20 focused tests pass; registry/retail/source identities retained.
Next: original parameter conversion probes and helper/macro coverage; startup modes.
Blocker:none for discovery; callback effects and native acceptance remain open.
No runtime source change, device action or emulator launch.
See [script ledger](SCRIPT_LAYER_SWEEP.md).

## All-map script parameter shapes — 2026-10-04

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Completed: all 1,636 live descriptors match original source hashes. Across 27
maps,8,314 bindings partition into3,287 equal counts,5,017 excess-value leads,
one fewer-value lead,six unrecorded strings and three unregistered M11 names.
Evidence:19 focused tests pass. Original trailing-comma semantics remove seven
false M07 shortages; no authored parameter values or retail payloads published.
Next: named parameter lookups and original conversion probes; mode activation.
Blocker:none for discovery; callback/mission/native behavior remains open.
See [script ledger](SCRIPT_LAYER_SWEEP.md).

## Original prototype registration — 2026-10-04

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Completed: nine original constructor loaders pass host lookup, including Dazzle;
absent chunk lookup returns null. WW3D init alone does not create the manager.
Evidence: original constructor/virtual lookup receipt and 14 consolidation tests.
Next: native extra-loader and game-mode activation, then parameter coverage.
Blocker: none for discovery; native startup/rendering acceptance remains open.
No runtime source change, retail loading, device action or emulator launch.
See [registration ledger](LINK_REGISTRATION_SWEEP.md).

## Live network factory registration — 2026-10-04

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Completed: 29/29 template IDs pass original host lookup; a bounded traversal
verifies 32 live factories, including three custom IDs. ARM template IDs agree.
Evidence: 16 focused tests pass; binary/symbol/source hashes retained. No runtime
source change, packet handling, traffic, emulator launch or device action.
Next: game-mode/prototype activation and remaining all-map parameter coverage.
Blocker: none for discovery; ARM execution and protocol behavior remain open.
See [registration ledger](LINK_REGISTRATION_SWEEP.md).

## Live script registration and bindings — 2026-10-03

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Completed: original Count/index APIs verify1,636 factories. Source matches1,636
of1,745 candidates;49 selected misses are original disabled declarations.
Across27 maps,8,311/8,314 authored bindings match; three M11 spawner names remain.
Evidence:17 focused tests pass; original indexed lookup, negative controls,
retail receipt identities and stale-parent checks retained. No runtime change.
Next: other registries and retail DLL/activation evidence for the M11 names.
Blocker:none for discovery; valid creation/callbacks/native registration open.
See [registration ledger](LINK_REGISTRATION_SWEEP.md).

## Missing-definition original callers — 2026-10-03

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Completed: 28 missing targets grouped into14 muzzle effects,10 shell effects
and4 twiddler choices. Six original caller bodies match pristine upstream;
null checks preserve conditional skips/returns. Runtime impact remains open.
Evidence: 15 focused tests pass; body/parent hashes and affected maps retained.
Register: 41,582 overlapping records,41,318 unknowns. No runtime code changed.
Next: other registrar forms and broader all-map asset/field coverage.
Blocker: none for discovery; native effects and actual twiddler choices unverified.
See [registration ledger](LINK_REGISTRATION_SWEEP.md).

## Definition instance graph breadth — 2026-10-03

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Completed: whole database graph separated from 27 serialized/global-root map
graphs. Database: 374 absent IDs/406 edges; map-rooted union: 28 absent IDs.
No parsed edge targets an editor definition. Unparsed/script-computed edges open.
Evidence: 14 graph/consolidation tests pass; private full graphs and public
field/hash provenance retained. Register: 41,554 records,41,290 unknowns.
Next: original field callers and required-versus-optional missing-target behavior.
Blocker: none for source work; gameplay impact and native loading remain unverified.
See [registration ledger](LINK_REGISTRATION_SWEEP.md).

## Definition registry and consolidation — 2026-10-03

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Completed: 57/57 original host definition class lookups match; ARM exposes the
same IDs. Fifty-five database persistence IDs map to those definition classes;
ten editor IDs remain open. Metadata/registry receipts now join the gap register.
Evidence: 14 focused tests pass; stale parent identities reject. The register
retains 41,526 overlapping records, including 41,262 unknowns. No runtime change.
Next: definition instance references and skipped-editor runtime relevance.
Blocker: none for discovery; native registration and actual loading remain open.
See [registration ledger](LINK_REGISTRATION_SWEEP.md).

## Database persistence denominator — 2026-10-03

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Completed: 31 archives, two DDB members, 28,414 candidate envelopes and 65 IDs.
Fifty-five IDs match ARM symbols/host lookups; ten unmatched IDs map to original
editor owners and remain open leads. All 65 behavior rows are unknown.
Evidence: nine focused tests pass; parser/source/member identities retained.
Next: definition class IDs and runtime references to skipped editor definitions.
Blocker: none for discovery; no runtime or physical acceptance claimed.
See [registration ledger](LINK_REGISTRATION_SWEEP.md).

## All-map persistence reconciliation — 2026-10-03

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Completed: 27 maps yield 83,622 candidate persistence envelopes and 33 chunk IDs;
all have ARM template Load symbols and matching original host registry lookups.
Evidence: eight focused parser/reconciliation tests pass; source receipt hashes
match. All 33 behavior rows remain unknown. No runtime code changed.
Next: objects.ddb, definition-class and non-template registry reconciliation.
Blocker: none for discovery; actual loading and physical acceptance remain open.
See [registration ledger](LINK_REGISTRATION_SWEEP.md).

## Original host persistence lookup — 2026-10-03

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Completed: all 140 template factory IDs exposed by the retained host binary
resolve through the original live registry with matching virtual chunk IDs;
an absent-ID control returns null. Two parser tests pass. No runtime code changed.
Evidence: host registry receipt in the registration ledger, separate from ARM.
Next: all-map chunk-ID reconciliation and other original registry execution.
Blocker: none for discovery; physical acceptance remains unverified.

## Registration discovery expansion — 2026-10-03

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Completed: S3 scans headers/fragments and port startup replacements, retaining
console, prototype, game-mode and manual factory calls. Same-line candidate IDs
are distinct; header target membership remains unknown. Dependent W3D consumer
identities and the consolidated gap register reconcile.
Evidence: 21 focused tests pass; Dev220 matching map/symbols show605 selected
staged units and1,878 defined-symbol candidate matches. No runtime code changed.
Next: original-engine live factory lookup and all-map numeric-ID reconciliation.
Blocker: none for source work; registration execution and native acceptance open.
See [registration ledger](LINK_REGISTRATION_SWEEP.md).

## Indexed primary lighting batch — 2026-10-03

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Completed: indexed primary colors consume original material/light state; original
color-source, opacity and normal-normalization controls are preserved. Unsupported
light types reject before drawing; secondary specular remains open.
Evidence: host build129 actions and eleven ASan/LSan/UBSan cases pass; 43 focused
tests pass. Dev220 passes138 ARM actions, link and artifact identity. S1/S2 source
reviews reconcile. See [renderer ledger](RENDERER_FEATURE_SWEEP.md).
Next: coordinate renderer coverage with the adjacent D3D variant, preserve all
remaining layout/UV/specular prerequisites, then broaden original-owner closure.
Blocker: none for source work; runtime session and native acceptance remain open.

## Original light-state boundary batch — 2026-10-03

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Completed: original light-environment method replaces the native empty setter;
host and native share the owner. DX8 light types and layout assertion restored.
Evidence: eleven original-engine host cases pass ASan/LSan/UBSan; 41 focused
checks pass. Dev219 completes 134 ARM actions and artifact identity checks.
S1: 3,574 rows, 51 stubs, one original-patched method, one boundary, six disabled
guards and 3,515 unknown. S2: 3,161 rows; source-fragment and light/material value
coverage added. Both review inventories reconcile without identity mismatches.
Next: indexed material/light consumption, all-UV handling and category activation.
Blocker: none for source work; native pixels and mission acceptance remain open.

## Original procedural renderer compiler and link prerequisites — 2026-10-03

Six original dx8renderer GCC syntax failures are corrected by a hash-checked
zero-fuzz patch. Host and ARM excluded-source checks compile both renderer and
texture-worker units; CI now retains renderer compilation. The reusable checker
reports original-object absent/overlapping symbols against a supplied ELF.
For renderer versus Dev212: 78 undefined references, 14 absent candidates and
nine strong overlaps. These are integration leads, not unique visual defects.
Eight tool/staging tests and 25 additional inventory/consolidation checks pass;
Dev213 focused contracts pass 473 tests and ARM compile/link passes 633 actions
with matching ELF identities. No new package, launch or physical acceptance.
Next: replace duplicate native owners and close original queue/resource/draw
dependencies as one cluster. Native gates remain 0/10. See
[renderer ledger](RENDERER_FEATURE_SWEEP.md).

## S1 renderer/audio boundary review batch — 2026-10-03

Fifteen unchanged boundary bodies are classified with original caller and
definition hashes: four render-target binding overloads, two light-environment
methods and nine Miles provider methods. S1 reconciles 3,531 rows: 54 stubs,
one replaced boundary, six disabled guards and 3,470 unknown. Review identities
match; 27 pinned-parser/inventory tests pass. Dev212 already compiles and links
these unchanged bodies. Original material queues, filtering dependencies and
caller gates are retained; no source-only exclusion or native behavior claim.
Next: complete the original procedural-renderer dependency cluster and remaining
boundary classifications. Native acceptance remains 0/10. See
[S1 ledger](PORT_GUARD_SWEEP.md).

## Empty PCM compatibility batch and Dev211 receipt — 2026-10-03

Valid empty PCM is admitted without activating native mixer voices. Five
compiled ASan/LSan/UBSan tests pass, including retained empty-format, invalid
format, active replacement, 3D duration and looping-silence regressions.
The refreshed source-bound scan decodes 10,241/10,241 WAV entries in all 31
archives with zero sanitizer stderr. Archive acceptance remains unknown.
Dev211 canonical build, complete manifest and installed SELF hashes pass;
Vita3K was installed without launch. Dev212 ARM compile/link passes 634 actions
and ELF identity checks; this latest fix has not been packaged or launched.
Original audio owners and retail assets are unchanged. Native gates remain
0/10; no physical device was touched. See [WAV sweep](ALL_ARCHIVE_WAVE_SWEEP.md).

## Mono IMA final predictor and sample-count compatibility — 2026-10-03

All ten formerly rejected IMA files now match the original Miles decoder's
complete PCM SHA-256 and frame counts. The bounded final predictor and zero
padding correction passes five compiled sanitizer tests and forty inventory
regressions. All-archive decoding passes 10,240/10,241 with empty wind4r.wav
the sole rejection and no sanitizer stderr. Dev211 fast ARM compile/link and
artifact checks pass all 634 actions; canonical packaging is running.
No launch or physical acceptance. See [WAV sweep](ALL_ARCHIVE_WAVE_SWEEP.md).

## Bounded WAV compatibility and Dev210 package — 2026-10-03

The provider now decodes 10,230 of 10,241 archive WAV entries under sanitizers,
recovering 255 rejections while retaining bounded payload checks. Ten short
IMA tails and one empty PCM sample remain open. Forty-five focused tests,
fast ARM compile/link and the 661-action canonical Dev210 build pass.
Package identity, diagnostics, manifests and Vita3K installed SELF agree.
No launch or physical device access occurred; native gates remain 0/10.
The audio fix is pushed as 1e96055; hygiene and TSan CI pass, with other jobs
still pending at this checkpoint. See [WAV sweep](ALL_ARCHIVE_WAVE_SWEEP.md).

## Original Miles WAV contract comparison — 2026-10-03

Identity-pinned original DLL accepts eight authored PCM/IMA WAV-info fixtures;
current C++ decoder rejects six oversized/trailing-content variants under
sanitizers. Payload offsets, lengths and frame counts are retained. Ghidra
export/backend addresses are recorded; proprietary bytes/output stay private.
No game or device launched. This establishes a compatibility defect class,
not playback acceptance. Next: bounded provider correction and regressions.
See [WAV sweep](ALL_ARCHIVE_WAVE_SWEEP.md). Native gates remain 0/10.

## S4 compiled all-archive WAV decoder — 2026-10-03

Current C++ decoder under ASan/LSan/UBSan: 9,975 of 10,241 WAV entries decode;
266 reject, including the 265 header/trailer findings and empty wind4r.wav.
No sanitizer stderr; PCM is discarded, not exported. Host-only probe also
compiles as ARMv7 with VFP argument ABI; no native execution or package change.
Next: retail compatibility handling for the rejected set. Playback, timing and
physical acceptance remain open. See [WAV sweep](ALL_ARCHIVE_WAVE_SWEEP.md).

## S4 flagged WAV translation/conversation chains — 2026-10-03

Both translation databases and 55 LDD/LSD/CDB entries are inspected: 207
flagged files have direct translation sound-ID candidates; 36 have authored
conversation remarks across eight campaign maps and global conversations.
IDs, hashes and remark ordinals/offsets are retained without dialogue payloads.
Thirty-nine focused tests pass. Database precedence, triggers, twiddler/direct
audio routes and retail post-data handling remain open; native gates stay 0/10.
See [WAV sweep](ALL_ARCHIVE_WAVE_SWEEP.md).

## S4 flagged WAV definition references — 2026-10-03

215 of 265 flagged files have authored filename-basename references in the
supplied objects.ddb; 50 remain unresolved in this reference class. All 9,509
nonempty sound filename definitions were considered. IDs, offsets, database
hashes and explicit match types are retained; execution and mission usage remain
open. Thirty-eight focused tests pass. No audio or engine behavior changed.
Next: conversation/caller chains and retail trailing-content handling evidence.
See [WAV sweep](ALL_ARCHIVE_WAVE_SWEEP.md). Native gates remain 0/10.

## S4 physical WAV chunk bounds — 2026-10-03

All 265 flagged files have data payloads within their actual source bounds.
Failure occurs in post-data trailing content; 264 outer RIFF sizes additionally
exceed source length by seven or eight bytes. This is a concrete compatibility
lead, not evidence of truncated audio or accepted playback. Thirty-seven
focused tests pass; original duration and 3D loading owners are traced.
Next: exact reference reconciliation and retail post-data handling evidence.
No engine or device mutation; native gates remain 0/10.
See [WAV sweep](ALL_ARCHIVE_WAVE_SWEEP.md).

## S4 WAV reconciliation and compiled boundary check — 2026-10-03

Completed: 31 archive rows and 265 nested findings reconciled into 39,994
overlapping gap records; format, status and finding partitions fail closed.
Evidence: 34 Python tests and compiled audio-provider ASan/LSan/UBSan regression
pass. Strict playback decoding rejects oversized RIFF; duration inspection has
a separate explicit truncation mode. No engine change or runtime acceptance.
Next: actual chunk bounds and active retail callers for the 265 findings.
See [WAV sweep](ALL_ARCHIVE_WAVE_SWEEP.md). Native gates remain 0/10.

## S4 all-archive WAV metadata batch — 2026-10-03

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Completed: 31 archive rows enumerate 10,241 WAV index entries; strict checks
flag 264 RIFF length mismatches and one chunk overrun, all in always.dat.
Evidence: 28 focused metadata/parser tests pass; no decoding or playback proof.
Next: consolidated-register reconciliation and original decoder behavior probes.
Blocker: none for host discovery; runtime acceptance remains open.
See [all-archive WAV sweep](ALL_ARCHIVE_WAVE_SWEEP.md).

## S4 original-owner root traversal batch — 2026-10-03

106 clear nesting flags across mesh/hierarchy/raw-animation roots hid 354 child
chunks. Reviewed original-owner traversal now inventories 1,295,255 occurrences
and 98 distinct IDs without parser errors. New DEFORM metadata matches an
original obsolete logging/skip case. All dependent inventories and the register
were refreshed together. Other owner overrides and runtime behavior remain open.
Thirty-five focused/shared tests pass; all-archive chunk output reproduces.

## S4 all-archive HLOD name reconciliation — 2026-10-03

49,071 child occurrences across 3,999 W3D records are compared with reviewed
original prototype-header name fields. Seventy lack candidates; full schema
validation and runtime loading remain open. Retail clear nesting flags exposed
a parser omission; explicit mesh-owner traversal fixes it. Twelve focused
checks pass and all members parse. No engine behavior or device state changed.

## S4 all-archive nested W3D dependencies — 2026-10-03

31 archives and 3,999 W3D records yield 117,411 texture and 50,186 HLOD references,
with zero parse errors. Fifteen texture names (298 occurrences) lack filename/DDS
candidates in supplied indices and loose names. Compact public counts/provenance
and a full local receipt are retained. Nineteen focused/shared tests pass.
Runtime selection and internal HLOD resolution remain open; no engine change.

## Consolidated supplemental evidence — 2026-10-03

The gap register now includes six supplemental retail inventories with original
JSON pointers and input hashes. Nested records and overlapping evidence remain
explicit; stale parent identities fail generation. DDS headers were refreshed
over all 31 archives: 3,463 members, zero archive errors. Evidence counts are not
unique defects or accepted features. No engine change or device access.

## S4 W3D consumer candidates — 2026-10-03

All 97 retail chunk IDs reconciled: 61 have symbolic case candidates; four
globally unnamed IDs have exact-parent primitive-local consumers. Two named
IDs lack symbolic references and need original skip-path review. Seventeen
focused/shared checks pass. Registration/execution and visual proof remain
open; all statuses stay unknown. No engine change or device access.

## S4 all-archive W3D chunk denominator — 2026-10-03

31 archives, 3,999 W3D index records, 1,294,901 chunk occurrences and 97 distinct
IDs parse without bounds errors. 2,181 per-archive parent paths retain first
occurrence provenance. Fourteen focused/shared checks pass. Loader mapping and
mission asset reachability remain open; no engine change or runtime acceptance.

## S4 all-map visibility decompression — 2026-10-03

Host liblzo2 safe decoding passes all 25,784 tables across 27 maps with zero
decode errors or decoded-size mismatches against original 32-bit word rounding.
Eight focused tests pass. ARM decoder, post-load linkage and visual culling
remain unverified. No engine change or device access.

## S4 visibility serialization bounds — 2026-10-03

27 visibility chunks pass variable/ID/pairing/compressed-size checks with zero
parser errors or findings. Duplicate variables and unknown compressed-table
children are explicitly reported; six focused parser checks pass. Every matching
occurrence is checked and reconciled against the parent inventory, with archive
index identity retained. Original ARM decompression, linkage and runtime culling remain
unverified. No engine change.

## S4 spatial chunk owner reconciliation — 2026-10-03

81/81 map/family pairs locate original-context visibility, static culling and
pathfind database chunks. Parent-sensitive signatures reject unrelated local
IDs. Member/source hashes and offsets retained; three tests pass and output
reproduces. All unknown pending semantic/runtime validation. No runtime change.

## S4 all-map level chunk denominator — 2026-10-03

27 maps and 54 LSD/LDD members scanned; 12,687 per-member chunk-ancestry paths
retained with counts/offsets/sizes/hashes. No parser bounds errors. Two tests
pass; all records remain unknown pending loader and content semantics. Raw
payloads remain private; ConversationMgr stays deliberately opaque. No runtime
change or visibility/pathfinding validity claim.

## S6 control-lock owner trace — 2026-10-03

Original command forwards to SmartGameObj control flag; original Think resets
controller/weapon triggers when disabled, and camera movement checks the flag.
Vita touch feeds original mouse/key bindings; dialog gating is separate. Native
explicit unlock belongs to guarded M13 development field setup. Source evidence
does not close balanced restoration, action side effects or physical input gates.
No speculative provider-wide input suppression or runtime behavior change.

## S6 input-lock occurrence denominator — 2026-10-03

23 Control_Enable occurrences retained across staged/port sources, including
17 Commands-member candidates and native restoration. Line/hash/selection
evidence preserved; declarations and inactive branches are not execution proof.
Four S6 tests pass; 13 combined sweep tests passed before this extension.
Balanced locks, controller/touch enforcement and affected scenarios remain open.

## S6 original-owner and ARM selection reconciliation — 2026-10-03

Corrected base-defense candidates to original Toolkit/M10 script owners and
elevator/door candidates to Combat. Candidate staged selection and map mentions
are retained separately via S3; neither proves behavior. Three tests pass,
including case-sensitive host paths and independent selection/map evidence.
All 27 system groups remain unknown. No runtime change.

## S6 gameplay and platform owner groups — 2026-10-03

27 owner groups added beyond dialogs: AI/actions/pathfinding, bosses, physics,
combat/buildings, cinematics/conversations, audio, frontend, input, networking,
files/threads/timers/memory. Source hashes, unresolved patterns and S3 source keys
retained. All unknown; candidate patterns do not prove complete system closure.
Two existing parser tests pass; regenerated S6/register reproduce. No runtime change.

## Gap review deduplication and issue clusters — 2026-10-03

134 embedded renderer review statuses merged with their parent findings;
16,852 records remain: 16,672 unknown, 92 missing, 43 replaced boundaries,
39 stubs and six disabled guards. Review owners, affected scope and acceptance
requirements are retained. Three tests pass; outputs reproduce. Eight sweep
clusters tracked in GitHub issues 5–12 with owners, evidence, acceptance and
dependencies. Per-gap severity/impact and inventory completion remain open.

## Initial full-port gap consolidation — 2026-10-03

Eight inventory root denominators/status counts reconcile. 16,986 non-original-
compiled status records retained, including nested review/factory/unit records:
16,672 unknown, 184 missing, 85 replaced boundaries, 39 stubs and six disabled
guards. Counts are evidence records, not unique defects. Unknown severity and
mission/mode impact remain explicit; sweep completion, issues and dependencies
remain open. Two tests pass and both outputs reproduce; no runtime change.

## S8 pinned OpenW3D file denominator — 2026-10-03

3,782 unknown rows compare pinned EA/OpenW3D trees: 2,830 different blobs,
652 identical, 145 EA-only and 155 reference-only. Truncated/duplicate/mismatched
inputs rejected; two tests pass and output reproduces. No source imported,
adoption or behavior claim. Per-fix, TT/changelog/mod and retail-binary coverage
remain open. Native gates remain 0/10.

## S7 initial performance and memory denominator — 2026-10-03

80 unknown rows retain 43 ledger sections, 23 table records, nine required cost
families and five physical budget gates. Source owners and clock/memory probe
locations retained; two tests pass and output reproduces. Historical measurement
artifacts and costs outside the ledger remain unreconciled. No optimization or
runtime acceptance; physical gates remain 0/10.

## S5 retained command function-symbol reconciliation — 2026-10-03

All 202 command assignments have retained ARM function candidates; symbols,
addresses/types and input identity preserved. Eight tests pass. Overloads,
ABI/signatures, command bodies and initialized runtime pointers remain open;
no behavior or native acceptance claim follows from symbol presence.

## S5 complete script command and project-unit denominator — 2026-10-03

202 command slots retained with one staged assignment each; 179 directly used
by declared shipped-script bodies. 45 project units enumerated, 44 selected,
DLLmain unselected. All statuses unknown pending behavior/initialization/ABI
and parameter checks. Seven tests pass; no engine behavior changed.

## S6 dialog reference and build-selection reconciliation — 2026-10-03

Resource-ID definitions separated from source uses. Seven of 81 absent-template
dialogs have uses in selected Commando units; branches/providers remain open,
as do included headers and dynamic routes. Source hashes and parent link
identity retained. Two authored tests pass; no frontend behavior changed.

## S6 complete Commando dialog declaration denominator — 2026-10-03

112 original dialogs retained; Dev209 templates contain 31 and omit 81.
All statuses unknown pending providers/factories/actions/display evidence.
Nine tests pass including 31-dialog/389-control equivalence; inventory
reproduces exactly. No runtime/resource selection change or native gate closed.

## S4 missing cinematic-name verification — 2026-10-03

19 names absent from all 31 archive indices (18,836 records) and diagnostic
loose files; zero archive parse errors. Every name has an original mission
source reference. Hash-pinned metadata retained; runtime selection and other
data editions remain open. No content replacement or exclusion adopted.

## S3/S4 numeric persist-factory reconciliation — 2026-10-03

140 retained ARM Load methods now carry numeric chunk IDs. All 27 maps compare
their level and discovered-definition factory requirements against these IDs;
1,506 requirements span 79 IDs, all matched to Load methods.
matching methods do not prove initialization or registration execution.
44 driver/shared-parser tests pass. Cinematic candidate counts retained;
remaining asset classes and deliberately unparsed subsystems stay open.

## S4 M09 coverage and unresolved-name provenance — 2026-10-03

All 27 maps scanned after private hash-verified M09 input recovery; edition
provenance remains unverified. Level bindings total 7,456. Six missing-name
leads traced to three M11 serialized bindings, two M05 cinematic controls and
one original M04 attachment. Thirteen tests pass; no retail payload published,
runtime change or native acceptance. Next: full asset/factory coverage.

## S4 first all-map binding reconciliation — 2026-10-03

26 supplied maps audited: 12 campaign/tutorial, 13 multiplayer and Skirmish00.
27 rows retained with missing M09 input explicit. Six script-name leads in
M04/M05/M11 lack matching registrar symbols. Detailed metadata stays private;
public summary contains counts/hashes/leads. Two tests pass. No runtime gate
closed; verify locally found M09 backup, then expand full asset/factory closure.

## S3 factory and unmatched-script classification — 2026-10-03

Defined-symbol matches now total 1,861: 1,636 script, 140 persist, 57 definition,
28 network. The 49 selected-unit unmatched scripts lie in original #if0 regions;
59 are in unselected units. Eleven unselected network factories remain leads.
Five tests pass; no behavior exclusion or runtime acceptance is claimed.

## S3 retained registrar symbols — 2026-10-03

Dev209 symbols match 1,636 script and 140 persist registrar candidates.
108 script candidates lack exact expected symbols; classification remains open.
Defined storage is not runtime registration proof. Five tests pass; original
runtime behavior is unchanged and native acceptance remains unverified.

## S3 upstream and registration denominators — 2026-10-03

Inventory expanded to 1,490 original C/C++ units, including editor/tools;
654 lack staged candidates. Source candidates: 1,744 script, 140 persist,
58 definition and 39 network registrations. All remain unknown pending
runtime/tool classification, branch/section retention and retail-ID checks.
Three tests pass; no runtime code, build or physical gate changed.

## Clean CI and S1 inventory foundation — 2026-10-03

DXT3 HUD reachability batch: 18,651 member payloads scanned for four icon
basenames; zero literal hits. Hash-pinned negative evidence retained without
excluding content. Three streaming-boundary tests pass; computed/runtime names
remain open.

DDS evidence batch: metadata-only JSON now retains 3,459 uniquely identified
records, hashes for all 30 archives and scanner sources. Two scans reproduce
byte-for-byte; four tests pass. Runtime statuses remain unknown; no payloads.

DDS denominator hardening: duplicate archive records retained and CRC/name
identity checked. Retail rescan unchanged at 3,459 DDS records. Four scanner
tests plus 145 shared-reader tests pass. Retail payloads remain local.

Retail DDS batch: all 30 supplied archives scanned, 3,459 DDS headers counted.
Four DXT3 HUD icons in always3.dat are candidates for the white-decoding defect;
runtime display remains unverified. Three authored tests pass. No retail bytes
published; detailed metadata retained locally.

S2 DDS batch: accepted DXT2/3/4 reach original per-pixel branches returning
opaque white. DXT1/5 decode/compressed upload paths exist. Retail format usage
and pixels remain open. Both enum namespaces reviewed; totals 92 missing,
42 replaced, 2,985 unknown. Eleven tests/reproduction pass.

S2 indexed-layout batch: ten original named layouts reviewed; two match accepted
FVF/stride pairs and eight fail that gate. Other submission routes remain open.
Compound tokens added to discovery. Eleven tests/reproduction pass; totals
3,119 rows: 86 missing, 38 replaced, 2,995 unknown.

S2 surface gaps: five formats have byte-size handling but lack RGBA conversion
and fail dimension-based allocation gates. Alternate loaders and retail usage
remain open. Totals 78 missing, 36 replaced, 2,965 unknown; ten tests pass.

S2 surface conversion batch: eight CPU decode/encode format paths pinned to
source evidence. GPU upload and original value fidelity remain open. Totals
73 missing, 36 replaced, 2,970 unknown; ten tests/reproduction pass.

S2 engine-format expansion: 26 previously omitted WW3D_FORMAT_* symbols and
461 references added, including sentinels. Conversion/upload support remains
unclassified. Totals 3,079 rows: 73 missing, 28 replaced, 2,978 unknown.
Ten tests and reproducibility pass; no native behavior changed.

S2 texture-stage selector closure: four missing mappings recorded; symbol roles
separate selectors from coordinate-generation values. Nine tests/reproduction
pass. Totals 73 missing, 28 replaced, 2,491 unknown; retail use remains open.

S2 direct-handler closure: remaining 44 render-state symbols lack direct cases.
Independent rendering routes and active retail setters remain open; no whole
feature absence is inferred. Totals 69 missing, 28 replaced, 2,495 unknown.
Eight tests/reproduction pass. Latest CI runs 37159145790/37159145719 queued.

S2 value-domain expansion: 91 more distinct symbols and 449 references now
enumerated, including operations, modifiers and address/filter values. New
discovery rows remain unknown. Denominator 2,592; 25 missing, 28 replaced,
2,539 unknown. Eight tests and byte-for-byte reproduction pass.

S2 texture-coordinate batch: two retained-state/CPU-emulation paths reviewed.
Projected/count domains, indexed UV fallback and matrix route ownership remain
open. Totals: 25 missing, 28 replaced, 1,999 unknown. No native behavior changed.

S2 combiner/sampler batch: eleven partial native mappings source-reviewed.
Address/filter and argument/operation fallbacks are explicit risks, not support
claims. Totals reconcile at 25 missing, 26 replaced and 2,001 unknown; seven
inventory tests pass. Required retail value domains and native pixels remain open.

S2 texture-stage batch: ten unapplied direct requests now carry source-pinned
JSON evidence, including bump matrices and anisotropy. Duplicate classifications
are rejected. Seven tests pass; totals reconcile at 25 missing, 15 replaced and
2,012 unknown. Per-map reachability and native pixels remain open.

S2 direct-state batch: 15 native GL translation paths source-reviewed as replaced
boundaries. Fourteen additional fog/stencil/clip requests lack direct mappings;
independent rendering routes and actual retail use remain open. Including ZBIAS,
S2 totals are 15 missing, 15 boundary-replaced and 2,022 unknown. Six tests pass.

S2 state mapping batch: 176 per-symbol rows added alongside token references.
Native decal ZBIAS is source-reviewed missing: unsupported handler reports
success without applying bias. Four source hashes bind the review; runtime
pixels remain open. S2 totals: one missing mapping, 2,051 unknown. Six tests pass.

S2 coverage cross-check batch: 28 explicit feature rows preserve helper-owned
rendering requirements outside RenderObj ancestry. Snapshot/streak ownership
remains unresolved. Identical case-alias headers are recorded without merging
provenance. S2 now has 1,876 unknown rows; five pinned-parser tests pass.

S2 denominator batch: 1,848 source records, all unknown: 467 class definitions,
391 parse uncertainties and 990 draw-state references (176 distinct symbols).
Candidate ancestry includes 25 render-object, 14 loader and 14 prototype
definitions including roots. Four pinned-parser tests pass. S2 feature mapping,
all-map effects and S1 closure remain open; no new native gate closes.

Renderer diagnostics batch: six mesh-debugger methods and two texture/sorting
accounting hooks reviewed as empty compatibility methods. Original console,
frame-update and macro references retained; native telemetry equivalence and
gameplay dependence remain unverified. S1 totals: 39 stubs, one replaced
boundary, six disabled guards, 3,485 unknown. Twenty-seven tests pass.

Review validity batch: function classifications now bind surrounding build
conditions as well as body/definition identity. A changed branch invalidates
an unchanged body review. Inventory records generator and parser-input hashes.
Twenty-seven tests pass; counts remain 3,531 rows with 3,493 unknown.

Native material batch: two transition guards and the mesh procedural-pass guard
classified. Original spawn/death/healing/electrocution producers and stealth
base-suppression path are retained as caller evidence. S1 reconciles at 31 stubs,
one replaced boundary, six disabled guards and 3,493 unknown. No behavior repair
or physical visual acceptance is claimed.

Dazzle/decal guard batch: three headless-host early returns classified with
exact directive/location and whole-source hash binding. Native selects original
bodies; queue execution, depth bias and pixels remain open. S1 reconciles at
31 stubs, one replaced boundary, three disabled host guards and 3,496 unknown.
Twenty-six tests pass, including guard-review invalidation.

Audio fallback batch: 20 no-output methods reviewed, including four sound-scene
serializers returning success without chunk I/O. Native original-audio selection
excludes these bodies; exact callers and physical audio/save behavior remain
open. S1 totals reconcile at 31 stubs, one replaced boundary and 3,499 unknown.
Movie reviews now bind build/caller input hashes as well as function identity.

Movie fallback review batch: eight additional functions (seven BINKMovie
methods and their logging helper) classified as stubs for fallback profiles.
Native FFmpeg profile selects the alternative branch; playback remains
unverified. S1 now has 11 stubs, one replaced boundary and 3,519 unknown rows.
Twenty-five tests validate hash-bound branch distinction and parser behavior.

Returned canonical evidence: A3.5-dev209 passes ARM/package identity, retail
exclusion, manifests and diagnostics checks. Vita3K installed and verified SELF
56ae95dda1221d75563c0272eeb597905b0fc547a3713266cf580bf670ce0cb9;
no emulator launch or physical deployment occurred. Build gates pass; native
mission/runtime acceptance remains 0/10.

Completed: clean-checkout CI 37156208052 passed ARM compile/link, 60 ASan/UBSan
cases, five TSan cases and 793 Python tests. All 88 returned artifacts are
retained with hashes. S1 tooling enumerates 3,531 records: three reviewed stubs,
one replaced capability boundary and 3,527 unknown records. Twenty-four parser
tests pass; row totals and unique source locations reconcile. Macro definitions,
native guards, branch context and review identity are retained.
Evidence: [compile ledger](COMPILE_CLOSURE.md), [partial S1 ledger](PORT_GUARD_SWEEP.md)
and its generated JSON. S1 is not complete; owner/caller/mode classification and
remaining coverage risks are explicit. Canonical build remains live.
Next: canonical packaging and install-only identity, then finish S1 and S2–S8.
Native acceptance remains 0/10; no emulator launch or physical-device mutation.

## Prewarmed retail validation and build prerequisites — 2026-10-03

Completed: fast ARM link/artifact checks and all 473 focused contracts pass.
M13 prewarmed destruction/teardown passes two ASan/LSan cycles in 3.25 seconds
using a private WSL diagnostic root under the original 180-second limit.
All 51 Data files plus two loose runtime fonts independently SHA-256 match;
original retail installation is unchanged. The E: route timed out at 180/300
seconds. Storage and loose-root directory contents differ in this comparison;
no native performance improvement or engine change is claimed.
Clean ARM CI exposed absent project-local HTTPS preparation after its RC tests
passed. ARM CI and fast builds now invoke the pinned prerequisite builder.
Evidence: [compile ledger](COMPILE_CLOSURE.md) and its generated JSON.
Now: canonical validation with WSL retail root; clean host/ARM CI.
Next: packaged artifact identity and install-only verification, then S1–S8.
Native acceptance remains 0/10; no emulator launch or device mutation.

## Shared trim and clean CI validation batch — 2026-10-03

Completed: inspected all three original trim bodies; repaired two remaining
overlapping moves while preserving whitespace and parameter-name quirks.
Original-owner regression, 60 refreshed ASan/UBSan cases, host compilation,
and ARM compilation/link pass. All 652 native source/object pairs are retained.
M13 damage/destruction/teardown passes two ASan cycles through bounded player
hits; the fixture now respects the two distinct retail damage modifiers.
Remote main host ASan/UBSan, TSan, 793 Python tests and excluded-owner compile
pass. ARM resource preprocessing needs Clang; workflow dependencies corrected.
Evidence: [compile ledger](COMPILE_CLOSURE.md) and generated hash receipts.
Next: prewarmed M13 return, canonical packaging retry and clean ARM CI, then S1.
Native acceptance remains 0/10; no emulator launch or device mutation.

## Compile closure publication — 2026-10-03

Completed: current sources match all652 retained ARM source/object hashes;
31 host binaries compile,60 ASan/UBSan invocations and5 TSan probes pass.
Full Python suite passes793 tests;21 publication-focused checks also pass.
All45 script-project units pass strict call auditing. Seventeen current build
states now record compiled evidence, with runtime acceptance still unverified.
Evidence: [compile ledger](COMPILE_CLOSURE.md) and its generated JSON.
Published: compiled cluster committed; work now continues on main as requested,
without a PR. First clean-checkout TSan CI passed; host contracts exposed missing
runner prerequisites. Their setup and ordering are corrected for the next run.
Canonical packaging is still running.
Next: clean-checkout CI, canonical artifact identity, then S1 inventory.
Native acceptance remains0/10.

## Windows builder storage migration — 2026-10-03

Completed: entire former Windows Local builder moved into ignored
`local-builder/` under the active WSL project. All4210 files independently
SHA-256 matched (8834123579 bytes);676 directories and one symlink matched.
Internal absolute symlink rebased to its copied target. Verified Windows source
deleted; C: recovered approximately8.23GiB. Future build/diagnostic defaults
and historical evidence discovery now use the WSL location. Shell syntax and
diff checks pass. No migrated content published or committed.
Evidence: ignored build/windows-builder-migration-verification.json.
Now: canonical validation restarted with WSL output paths; editing its running
shell script during path
migration caused EOF after successful fresh ASan M00 checks. Failure retained.
Native acceptance gates remain0/10.

## Procedural task lifetime and skin ordering — 2026-10-03

Completed: original task ref ownership verified for mesh and MaterialPass;
FIFO category queues and separate delayed rigid queue traced. Skin delayed
entry delegates to ordinary queue after original dynamic deformation/UV/color
buffer construction. Native Submit_Mesh consumes model base passes only.
Evidence: source inspection; no procedural rendering closure claimed.
Next: retain these original owners while integrating native geometry/state.
No build or launch; gates0/10.

## Effect restoration checks independent of active staging — 2026-10-03

Completed: retained dazzle/decal source tests now replay four pristine original
files through the ordered touching patches, verify5 input anchors and require
both restorations with zero fuzz/no offset. They no longer require stale staging
to remain unchanged. Temporary tree only; staging script is parsed, not executed.
Evidence:13 combined source checks pass. Procedural pass restoration remains open.
Next: original additional-pass geometry/state and delayed owner integration.
No build or launch; gates0/10.

## Required procedural effect omissions — 2026-10-03

Completed: transition omission linked to original spawn/death/healing/shock;
stealth base suppression linked to rejected added pass. Original translucent
filtering, delayed order, skin and cull-volume dependencies identified.
Evidence: source inspection only; physical disappearance not claimed.
Next: preserve original pass owners and connect their geometry/state boundary.
See [procedural material review](PROCEDURAL_MATERIAL_OWNER_REVIEW.md).
No build or launch; gates0/10.

## Dazzle/decal pristine source composition — 2026-10-03

Completed: four original files replayed through11 ordered touching patches in
private temporary tree. All5 restoration input anchors match; both new patches
apply zero-fuzz/no-offset. Two historical offsets retained separately.
Evidence: private patch/input/output identities and4 focused source checks.
Next: native bias/resource semantics and other required rendering omissions.
No stage-script execution, active staging, build or launch; gates0/10.

## Original rigid decal depth fallback — 2026-10-03

Completed: original rigid Create_Decal capability fallback located: parent-local
generator-normal offset0.01; current native capabilities select it. Skinned
generation has no corresponding branch. Pinned VitaGL polygon-offset inputs
cast to integers before GXM; no desktop-equivalence assumption adopted.
Evidence: original/staged/provider source inspection; no pixel prediction proven.
Next: preserve rigid fallback and resolve skinned/native bias semantics with
matching runtime evidence when build/launch hold ends. Gates0/10.

## Original decal submission source restoration — 2026-10-03

Completed: traversal/distance gate, original list owner/flush/reset, and original
rigid/skinned draw bodies restored in source. List ownership moved to shared
renderer boundary so optional frontend selection does not control availability.
Evidence: four source-only decal/dazzle checks; temporary zero-fuzz replay;
unchanged upstream draw bodies; shell syntax. Uncompiled, active staging unchanged.
Next: D3DRS_ZBIAS platform mapping and native resource/visual validation.
Depth placement remains open. No build/launch; gates0/10.

## Decal queue and depth placement dependencies — 2026-10-03

Completed: source restoration prerequisites traced beyond early returns: native
WW3D flush omits the decal owner; compatibility mesh renderer lacks queue/flush;
D3DRS_ZBIAS is unhandled despite returning success. Original queue order,
distance gate, skin deformation and material-run owners retained in review.
Next: connected original-owner restoration with verified platform depth mapping.
See [decal owner review](DECAL_OWNER_REVIEW.md). No build/launch; gates0/10.

## Native decal omissions found — 2026-10-03

Completed: traced explosion decal creation to original mesh ownership and found
two retained rendering blocks: native traversal rejects populated decals; rigid
and skinned draw methods return unsupported. Release-range patch is separate.
Evidence: original/staged source inspection; no runtime claim.
Next: restore original decal queue/flush and draw bodies with transform,
deformation, material-run and index-range semantics retained.
No build or launch; native effect evidence gates remain open.

## Dazzle retail definition and texture candidates — 2026-10-03

Completed: both core INI versions inspected; 27 texture references each have
core archive candidates. Original factory order traced: loose overrides before
Always2, then other core factories; mission append follows WW3D initialization.
Evidence: read-only bounded archive metadata and member/source identities.
Next: native type loading, actual texture selection/residency and visibility.
Candidate presence is not loader or pixel proof. No build/launch; gates0/10.

## Dazzle shader state boundary — 2026-10-03

Completed: original additive blending, separate dazzle/halo depth comparisons,
disabled depth writes/culling/fog traced to native shader translation. Texture
binding precedes original shader/combiner replay. Source hashes retained.
Evidence: source inspection; no mismatch established in these mappings.
Next: retail type/texture mount precedence and native visibility/draw evidence.
See [dazzle owner review](DAZZLE_OWNER_REVIEW.md). No build or launch; gates0/10.

## Dazzle indexed geometry boundary — 2026-10-03

Completed: original halo/dazzle/lensflare draws traced through dynamic buffer
offsets and indexed submission. Native boundary accepts the original TEX2
44-byte layout; relative indices are checked with base offsets against backing
capacity. Identity projection still receives D3D 0..W to GL -W..W depth mapping.
Original dazzle restores world/view/projection after its draws.
Evidence: source inspection only; no buffer/state mismatch established here.
Next: shader blend/depth/fog ownership and retail type/texture selection.
No build or launch; visible effects and native runtime gates remain open.

## Original dazzle lifecycle restoration — 2026-10-03

Completed: anchored source patch restores original Vita dazzle visibility/render
body and WW3D type initialization/teardown; interactive runtime requests full
initialization. Existing Combat layer creation/flush ownership is retained.
Evidence: eleven source-only checks, zero-fuzz temporary replay, shell syntax.
Retail inspection: both core archives contain DAZZLE.INI with vehicle/blinking
types; member hashes retained privately. Contents differ; live mount precedence
and type/texture loading remain unverified. Cleanup tolerates empty type tables.
Next: verify retail type initialization and native draw/state boundaries.
Uncompiled; no active staging, build, launch or retail mutation. Gates0/10.

## Confirmed native dazzle presentation omission — 2026-10-03

Completed: original dazzle native early return traced to15 authored M01 helicopter
light records; durable known gap recorded. Particle point/line submission traced
separately through indexed boundary. Located assets do not close rendering.
Evidence: original/staged patch/source and private affected-record hashes.
Next: original dazzle layer visibility/state/geometry boundary completion.
No build, launch or retail mutation; native/runtime gates0/10.

## Cinematic HLOD emitter/dazzle declarations — 2026-10-03

Completed:15 embedded M01 dazzle names plus31 emitter fallback records located;
all200 inspected child records have declaration candidates, repeated rows retained.
Evidence: nine combined tests and private member/declaration receipt.
Limits: bounded cinematic set, not registration/mount/particle/dazzle proof.
Next: original particle/dazzle resource and native rendering owners.
No build, launch or retail mutation; native/runtime gates0/10.

## Same-member HLOD child names — 2026-10-03

Completed: mesh container/name, box and HLOD declarations matched before external
filename assumptions.154 of200 child records have same-member name candidates.
Evidence: eight combined tests and unchanged member hashes.
Open:29 M13/17 M01 other-name leads, prototype types/cache/order/fallback.
Declarations are not runtime registration or geometry proof.
No build, launch or retail mutation; native/runtime gates0/10.

## Cinematic HLOD child discovery — 2026-10-03

Completed: read-only fixed-width/count-checked LOD/aggregate decoder; proxy names
excluded from render-object dependencies, repeated child records retained.
Evidence: seven combined tests; matching member hashes;6/43/56 HLOD owners with
3/93/104 child records by map, no parse findings.
Next: original asset-cache/name resolution and child geometry dependencies.
No build, launch or retail mutation; native/runtime gates0/10.

## Cinematic shared-model candidates — 2026-10-03

Completed: reached control hashes checked;6/48/65 Create_Object filename candidates
located across inspected mission/core archives. Shared member counts6/11/48.
Evidence: private member/control identities; no parse findings.
Gap:4/38/57 members lack root mesh headers; hierarchy children remain uninspected,
so empty rows are not a pass. Next: original hierarchy child-model resolution.
No build, launch or retail mutation; native/runtime gates0/10.

## Ordered root/prelit pass discovery — 2026-10-03

Completed: root passes included in file order with selected wrapper passes;
load index/source scope and cross-container illumination state retained.
Evidence: five tests; unchanged member hashes;467/329/832 additional root passes
by map in each mode. Candidate totals remain111/0/62.
Open: legacy color initialization, indices, complete loader flow and native pixels.
No build, launch or retail mutation; native/runtime gates0/10.

## Expanded alternate-material field discovery — 2026-10-03

Completed: shader/color/illumination and stage-owned texture/UV candidates added;
legacy UV aliases and cross-pass illumination retained, no-op specular excluded.
Evidence: four counterexample tests; fresh196-member scan retains111/0/62 mesh
candidates by map in each requested mode, no parse findings.
Open: root/cross-container loader state, shared models, indices and native pixels.
No build, launch or retail mutation; native/runtime gates0/10.

## Three-map archive-local prelit sweep — 2026-10-03

Completed:196 W3D members and2,709 mesh headers inspected across Tutorial/M13/M01.
Evidence: private scanner/archive/member hashes; no parse/selected-wrapper findings.
Repeated-material candidates:111/0/62 for each hypothetical supported mode.
Limits: narrow predicate and local archives only; shared/dynamic dependencies,
actual load/association and native pixels remain open. No completeness claim.
No build, launch or retail mutation; native/runtime gates0/10.

## Prelit representation discovery — 2026-10-03

Completed: reusable read-only header-mode/pass scanner with conservative missing
fallback/wrapper handling. Three counterexample tests pass. All three supported
requested modes retain alternate candidates in23 tutorial powerplant meshes.
Evidence: private mode/member receipt; default multi-pass and setting owner traced.
Open: actual runtime selection, original loader execution and visual correctness.
No build, launch or retail mutation; native/runtime gates0/10.

## Tutorial powerplant alternate payload candidates — 2026-10-03

Completed: retail powerplant interior inspected read-only;23 meshes contain
repeated vertex-material fields in prelit passes, matching original alternate
material routing. Explicit bounded pass parsing handles unflagged containers.
Evidence: private archive/member hashes and structural field counts.
Open: selected prelit representation, actual installation/association and pixels.
No build, launch or retail mutation; native/runtime gates0/10.

## Native tutorial alternate-material consumption — 2026-10-03

Completed: MeshClass submission→current-description getters→per-triangle native
material selection traced; optional color scratch renews generation each pass.
Evidence: six private source hashes. Omitted DX8 category invalidation alone
does not establish a native stale-material defect; no speculative change.
Open: actual alternate mesh payloads, lighting and power-toggle pixels.
No build, launch or retail mutation; native/runtime gates0/10.

## Tutorial building-power and vehicle station owners — 2026-10-03

Completed: four generic building presets and original power/material/light owners
checked; Petrova speech-dependent power transitions and vehicle-enter custom
payload traced. Original damage-gate/save and entry-filter behavior retained.
Evidence: read-only definition/source hash receipt; no omitted generic owner found.
Open: native material-cache/light behavior, conversations and station progression.
No build, launch or retail mutation; native/runtime gates0/10.

## M13 engineer destination state — 2026-10-03

Completed: controller registration/check→authored LEAD→saved point_id→retry
movement traced. Six binding pairs inspected; ordinary destinations are placed
objects, count5's99 pair remains conditional with separate entry/send handling.
Evidence: private archive/database/input-receipt identities and original source.
Open: initial fixed movement does not update retry point_id; event order and
save/reload behavior require native evidence. No speculative data correction.
No build, launch or retail mutation; native/runtime gates0/10.

## Action request and engineer recovery query — 2026-10-03

Completed: original request acceptance/callback ordering and void script wrapper
traced. Existing pathfind query discards Is_Busy and returns false; two M13
engineer handlers depend on its negation plus separate ID/reason conditions.
Evidence: original/staged source inspection and private hash receipt.
Decision: preserve shipped behavior; no speculative escort correction.
Next: bounded request-outcome diagnostics and actual recovery delivery evidence.
No build, launch or retail mutation; native/runtime gates0/10.

## Logical diagnostic ordered source replay — 2026-10-03

Completed: pristine-upstream ordered replay for three affected source files,
18 selected patches and three verified late input hashes; zero fuzz.
Evidence: private hashed receipt includes staging-owned newline transformation
and historical offsets; new hooks/buffer patch apply without offsets.
Scope: focused composition only; active staging unchanged, C++ uncompiled.
Next: remaining request-outcome and native callback/progression evidence.
No build, launch or retail mutation; native/runtime gates0/10.

## Logical stimulus offline analysis — 2026-10-03

Completed:typed configuration/hearing records added to offline analyzer with
strict widths, event types, booleans, identity and creation-shape checks.
Evidence:42 consumer/source/bundle tests. Repeated IDs and shared losses retained;
entry records do not prove prisoner callback completion or mission progression.
C++ hooks uncompiled; no build, launch or retail mutation; native gates0/10.

## Focused logical stimulus source diagnostics — 2026-10-03

Completed:opt-in numeric M01 detention stimulus configuration/hearing-entry
hooks added to original owners, sharing bounded128-entry queue and owner drain.
Evidence:9 source checks, anchored zero-fuzz/no-offset replay;302 registered
patches. C++/typed consumer/native delivery unverified; save/scheduling unchanged.
No build, launch or retail mutation; native/runtime gates0/10.

## Logical hearing and prisoner rescue ownership — 2026-10-03

Completed:original logical stimulus→four-listener scene budget→SmartGameObj
observer chain traced. M01 gate/SAM sounds drive GDI/civilian prisoner actions,
independently of audible playback and innate reaction switches.
Evidence:selected original source owners and private hashed binding receipt.
Actual listener/event/action delivery and rescue progression remain unverified.
No build, launch or retail mutation; native/runtime gates0/10.

## Shared source discovery regression — 2026-10-03

Completed:218 source/Python tests across16 modules pass after the recent shared
discovery changes. Authoritative build/status records updated;301 registered
patches, primary-ID buffer fix remains uncompiled. Current receipts preserve
unresolved content findings. No native visual/gameplay acceptance claimed.
No build, launch or retail mutation; native/runtime gates0/10.

## Default loiter internal animation identity — 2026-10-03

Completed:authored path→basename→skeleton prefix→WW3D load-on-demand route traced;
default file header matches skeleton-A name,31 frames at15Hz.
Evidence:private member/header/source-hash receipt. Other skeletons, per-actor
collection selection and live animation playback remain open.
No build, launch or retail mutation; native/runtime gates0/10.

## Default soldier loiter dependency — 2026-10-03

Completed: active default Loiter root and ordered animation entries added to
authored discovery. Disabled weapon/weaponless alternatives remain excluded.
Evidence:45 focused checks; fresh three-map receipts add one resolved definition
and one animation entry per map. Native idle state/animation playback open.
No build, launch or retail mutation; native/runtime gates0/10.

## Fixed HUD texture members — 2026-10-03

Completed:six original HUD/radar/weapon/objective/sniper fixed texture dependencies
checked across all three maps; each has a located DXT5 DDS member. Original
suffix selection/fallback and native DXT5 path traced.
Evidence:private hashed member/source receipt; file presence does not establish
upload, UV, alpha or rendered correctness. Dynamic image dependencies remain open.
No build, launch or retail mutation; native/runtime gates0/10.

## Global audio preset-to-member routes — 2026-10-03

Completed: three-map global sound chains and WAV structures inspected; original
soldier fallback and objective-viewer callers traced. EVA sound resolves; death
twiddler15 located leaves plus unresolved3413 choice. Help/radar IDs0.
Evidence:private archive/database/member identities; no WAV header/block findings
on located leaves. Decode/playback and branch outcomes remain unverified.
No build, launch or retail mutation; native/runtime gates0/10.

## Restricted integer discovery reconciliation — 2026-10-03

Completed: integer-only restricted expression evaluator replaces eval;
unsupported operators stay unresolved and division truncates toward zero.
Evidence:46 focused checks; fresh three-map scans preserve prior data hashes,
roots, closures and unresolved findings. No full C++ evaluator claim.
No build, launch or retail mutation; native/runtime gates0/10.

## Source enum discovery uncertainty — 2026-10-03

Completed: unknown initializer chains stay unresolved; unsupported punctuation
is rejected; global factory IDs derive from seeded original headers. Combat
chunk inventory uses actual lowercase filename. Evidence:45 focused Python
checks; correct0x40602/0x40603 derivation. Native/runtime gates remain0/10.
No build, launch or retail mutation.

## HUD settings and radar sound roots — 2026-10-03

Completed: HUD settings root and factory-scoped radar sound fields added.
Evidence:fresh three-map receipts add one resolved definition per map; both
authored sound IDs0, matching original conditional no-sound handling. Reused
general/HUD field layouts remain separate. Native visibility/playback open.
No build, launch or retail mutation; native/runtime gates0/10.

## General-settings sound dependency roots — 2026-10-03

Completed: original global settings and three named sound fields added to
authored dependency discovery, qualified by factory to avoid reused HUD layouts.
Evidence:31 focused Python checks; fresh three-map retail metadata receipts add
two resolved definitions per map. Existing unresolved findings remain intact.
Sound waveform/playback and runtime settings selection unverified.
No build, launch or retail mutation; native/runtime gates0/10.

## Mission HUD help and map ownership — 2026-10-03

Completed: original command→HUDInfo→sentence rendering, objective/radar owners
and map cloud/reveal notifications traced through native presentation scope.
Evidence:hashed source-owner receipt; help duration advances during HUD render,
so script logs do not establish visible instructions. Pixel/timing and live
objective/map persistence remain open. No source behavior change.
No build, launch or retail mutation; native/runtime gates0/10.

## Primary actor delayed damage callbacks — 2026-10-03

Completed: M13 helicopter23-second observer timer and M01 hovercraft5–8-second
self-event damage paths traced; immediate M01 registration queues turret events.
Evidence:original source hashes and retained authored ordering; neither inspected
attachment establishes immediate primary death. Actual timer/damage/observer
delivery and unrelated callback chains remain open. No source behavior change.
No build, launch or retail mutation; native/runtime gates0/10.

## Authored cinematic primary actor routes — 2026-10-03

Completed: primary selections joined to script attachments by possible creation
producer, preserving chronology and identity uncertainty. Retained receipts
contain1/10/10 Tutorial/M13/M01 routes; one post-primary attachment, no direct
Created-damage candidate in that join. Later/external callbacks remain open.
Evidence:27 focused cinematic Python checks; private hashed-input join receipt.
No build, launch or retail mutation; native/runtime gates0/10.

## Cinematic primary-death dispatch ownership — 2026-10-03

Completed: original saved helper latch, synchronous custom dispatch, parser
command/removal order, null-safe removal and deferred object deletion traced.
Evidence:source-backed contract; reachable nested same-controller parsing
remains unproved. No speculative parser rewrite or authored control changes.
No build, launch or retail mutation; native/runtime gates0/10.

## Cinematic primary callback ID formatting — 2026-10-03

Completed: original primary-death callback ID buffer expanded10→12 bytes,
covering signed32-bit decimal IDs including terminator. No callback/save changes.
Evidence:anchored zero-fuzz/no-offset replay and3 focused source tests;
301 registered patches. Original buffer insufficient at signed32-bit extremes;
no actual mission overflow observed. C++/native validation remains open.
No build, launch or retail mutation; native/runtime gates0/10.

## Cinematic custom-slot fallback distinction — 2026-10-03

Completed: read-only tracer retains original invalid destination (-1) and
parameter (0) fallbacks without claiming event delivery or suppression.
Evidence:25 focused Python/source checks, including an original-handler
counterexample. Four normal producer leads remain open. Prior ordered replay
also passed21 selected patches across eight files; full staging/build unproved.
No build, launch or retail mutation; native/runtime gates0/10.
See [cinematic slot lifetimes](CINEMATIC_SLOT_LIFETIMES.md).

## M01 missing-control failure and diagnostics — 2026-10-03

Completed: ConDrop's failed control-open/empty-parser disposal path traced;
unused80-byte diagnostic path and pointer-to-int casts removed in source.
Evidence:15 source/Python checks; anchored zero-fuzz/no-offset patch replay;
300 registered patches. Missing control content remains unresolved; no alias.
C++/native behavior unverified, staging receipt unchanged under the hold.
No build, launch or retail mutation; native/runtime gates0/10.
See [mission research review](MISSION_RESEARCH_REVIEW.md).

## Alternate definition databases — 2026-10-03

Completed:30 top-level local archive/loose-file candidates inspected; both
definition members contain none of the27 distinct unresolved IDs. No loose
definition override present; optional Always3 contains no DDB.
Evidence:private inventory/member-hash receipt and original archive/ID lookup
owners. Findings remain installed-data references, not proved port omissions.
Visual/audio comparison remains open; no build, launch or retail mutation.
Native/runtime gates0/10.
See [mission research review](MISSION_RESEARCH_REVIEW.md).

## Unresolved definition provenance — 2026-10-03

Completed: unresolved dependencies retain referring presets, named typed fields
and twiddler choices; repeated/null choice provenance remains intact.
Evidence:40 Python checks; fresh Tutorial/M13/M01 receipts. All11/20/14 missing
IDs have inbound provenance, exclusively shell-eject/muzzle-flash/twiddler edges
in this scope. Findings retained; original null-effect behavior is not visual proof.
No build, launch or retail mutation; native/runtime gates0/10.
See [mission research review](MISSION_RESEARCH_REVIEW.md).

## Combat startup script roots — 2026-10-03

Completed: authored Combat start/respawn selection added to binding discovery;
Tutorial now includes startup/commando scripts omitted by placed-binding scans.
Evidence:37 Python checks; fresh matching archive/global/source identities;
Tutorial discovered scripts25→27, M13/M01 unchanged by these roots.
Original cGod/input-follow/vehicle owners traced, no replacement controller.
No build, launch or retail mutation; native delivery gates0/10.
See [AI/action owner review](AI_ACTION_OWNER_REVIEW.md).

## Required-load failure propagation — 2026-10-03

Completed: native required dynamic/static open and subsystem failures, missing
required dynamic chunks, first-error latch and pre-finalization failure exit in
source. Optional definition lookups stay outside the fatal required-file policy.
Evidence:30 source/Python checks; zero-fuzz/no-offset replay;299 registered patches.
C++ latch test prepared, unrun. Partial-world cleanup and valid-file behavior
remain unverified; staging receipt unchanged. No build, launch or retail mutation.
Native/runtime gates0/10.
See [mission research review](MISSION_RESEARCH_REVIEW.md).

## Required level members and load outcome — 2026-10-03

Completed: Tutorial/M13/M01 authored dynamic-to-static member links verified
read-only with archive/member/source hashes; each has one info/data chunk.
Evidence: required static members present; original loader return/open handling
traced. Worker completion is not load success; failure propagation remains open.
No build, launch or retail mutation; native/runtime gates0/10.
See [mission research review](MISSION_RESEARCH_REVIEW.md).

## Zone saved-reference ownership — 2026-10-03

Completed: original referenceable token registration, pointer remapping and
post-load relinking traced through native load finalization. Missing mappings
clear references and do not guarantee Exited; pointer tokens are not object IDs.
Evidence: source inspection; no omitted relink step found. LP64 save identity
and physical checkpoint/mission progression remain open. No build or launch.
Native/runtime gates0/10.
See [script-zone owner review](SCRIPT_ZONE_OWNER_REVIEW.md).

## Zone identity ambiguity — 2026-10-03

Completed: duplicate base-object fields rejected before metadata identity lookup;
valid synthetic factories verify unsigned32 IDs and original zone field widths.
Evidence:33 focused Python checks; fresh read-only retail scan preserves31/16/138
zone records and original star-only/all-smart filters. No native gate closed.
Build/launch hold remains; no retail mutation.
See [script-zone owner review](SCRIPT_ZONE_OWNER_REVIEW.md).

## Zone basis and all-smart owners — 2026-10-03

Completed: zero-extent/basis-quality leads and factory-container counterexamples;
M01's eight all-smart records linked to seven original script names. Preserve
vehicle/NPC collection; a commented gunboat handler is not a port omission.
Evidence:31 Python checks; matching map/global-definition binding identities.
No geometry findings at declared tolerance; no native overlap/delivery proof.
Native/runtime gates0/10; no build, launch or retail mutation.
See [script-zone owner review](SCRIPT_ZONE_OWNER_REVIEW.md).

## Authored zone metadata — 2026-10-03

Completed: read-only definition/instance scanner with explicit native disk
widths and private identity receipts. Tutorial31/M1316 all star-only; M01
138 total,130 star-only/eight all-smart. No decoded bounds findings.
Evidence:28 focused Python tests pass; metadata is not overlap/callback proof.
Next: basis/placement and broadphase/runtime delivery after hold.
Native/runtime gates0/10; no build, launch or retail mutation.
See [script-zone owner review](SCRIPT_ZONE_OWNER_REVIEW.md).

## Script-zone membership review — 2026-10-03

Completed: original source selection, oriented point overlap, gathering filters,
entry/exit ordering and saved membership traced. No missing zone owner found.
Evidence: source inspection only; callback/runtime progression remains open.
Next: authored zone definitions and candidate-bound delivery after hold.
Native/runtime gates0/10; no build, launch or device action.
See [script-zone owner review](SCRIPT_ZONE_OWNER_REVIEW.md).

## Typed action miss assessment — 2026-10-03

Completed: separate offline action records, signed32/bounded parsing and mixed
capture rejection; repeated IDs remain unpaired. C++ encoding case prepared
but uncompiled; future build entry points select source checks, unexecuted.
Evidence:46 focused Python/source checks pass; native collection is unverified.
Next: whole-bundle validation and native action/mission significance after hold.
Native/runtime gates0/10; no build, launch or device action.
See [AI/action owner review](AI_ACTION_OWNER_REVIEW.md).

## Action observer miss source hook — 2026-10-03

Completed: bounded opt-in original lookup-miss hook and typed owner-thread
flight export. Callback order, observer0 and Request_Action remain unchanged.
Evidence:11 focused source checks; zero-fuzz/zero-offset replay passes.
Next: typed offline consumer and native collection after hold. Shared overflow
is not action-specific; C++ remains uncompiled. Native/runtime gates0/10.
See [AI/action owner review](AI_ACTION_OWNER_REVIEW.md).

## AI/action callback review — 2026-10-03

Completed: original listener/path hibernation ownership and action priority/
observer callback rules traced. Development Area3 setup identified as explicit
opt-in; it cannot prove natural preceding mission progression.
Evidence: source inspection; absent action observer diagnostic gap confirmed.
Next: bounded request-outcome/observer-miss collection through original action.
Native/runtime gates remain0/10; no build, launch or device action.
See [AI/action owner review](AI_ACTION_OWNER_REVIEW.md).

## Original command assignment sweep — 2026-10-03

Completed: source command/table audit with owner provenance and SHA identities.
Evidence:118 focus mission /179 selected declared-script commands; no missing
or unresolved table assignments. Five counterexample tests pass. Guarded movie/
headless compatibility stubs are not selected by the full-port source graph.
Next: native subsystem behavior and calls outside declared script bodies.
Native/runtime gates remain0/10; no build, launch or device action.
See [command table coverage](SCRIPT_COMMAND_TABLE_COVERAGE.md).

## M01 finale success producer — 2026-10-03

Completed: direct type0/parameter0 success producer located in original finale
control metadata, addressed to authored controller100376 at frame618 (~20.6s).
It coexists with the controller's independent20-second delayed success event.
Evidence: current map, control member, original source and binding receipt
hashes verified; controller's authored script binding confirmed.
Next: actual event order, complete finale presentation and handoff after hold.
Native/runtime gates remain0/10; no build, launch or retail mutation.
See [completion owner review](MISSION_COMPLETION_OWNER_REVIEW.md).

## Campaign handoff counterexamples — 2026-10-03

Completed: fixed category enum, authored-ID discovery indexing and vector
storage/length copy verified; inspected caller limits handoff to completed
transitions and clears pending state. Fresh initialization replaces the copy.
Evidence:11 focused source checks; no vector execution or native proof.
Next: repeated natural transitions, fresh/load/reset behavior after hold.
Native/runtime gates remain0/10; C++ correction remains uncompiled.
See [completion owner review](MISSION_COMPLETION_OWNER_REVIEW.md).

## Campaign encyclopedia handoff — 2026-10-03

Completed: source-confirmed saved-discovery overwrite corrected at native
session initialization, using original Restore_Data for validated continuation.
Original inventory scalars/weapon IDs persist separately; keys are not carried
by cross-level inventory. Fresh/checkpoint initialization remains unchanged.
Evidence: source lifecycle checks; C++ correction uncompiled under hold.
Next: native discoveries/inventory across M13-to-M01 and reset/load paths.
Native/runtime gates remain0/10; no build, launch or device action.
See [completion owner review](MISSION_COMPLETION_OWNER_REVIEW.md).

## Tutorial and M01 ending producers — 2026-10-03

Completed: original tutorial officer death/counter/endgame timer route and
M01 prisoner/SAM one-shot cinematic/delayed-success route traced in source.
Evidence: source inspection; no build, launch, callback or visual proof.
Next: additional M01 success producer provenance and original inventory lifecycle.
Native/runtime gates remain0/10; build/launch hold remains active.
See [completion owner review](MISSION_COMPLETION_OWNER_REVIEW.md).

## Observer timer expiry diagnostics — 2026-10-03

Completed: opt-in missing-observer expiry hook, bounded numeric collection,
offline parsing and prepared C++ encoding case. Original removal and timer
class save/update code remain unchanged.
Evidence:33 focused source/Python checks pass; zero-fuzz replay succeeds.
Next: native collection and mission significance after the build/launch hold.
Native/runtime gates remain0/10; no build, launch or device action.

## Scoped parameter binding provenance — 2026-10-03

Completed: authored bindings regenerated from unchanged retail data; source
and archive/database/member hashes retained privately. M13 links9 sound
Offset bindings and4 original damage-modifier bindings; M01 links23 sound
bindings. Tutorial has no finding in the current discovery scope.
Evidence:10 focused source/Python checks pass. No native callback proof.
Next: compiled original parser regression and mission progression after hold.
Native/runtime gates remain0/10; no build, launch or retail mutation.

## Vector parameter initialization — 2026-10-03

Completed: deterministic initialization before the original vector scan;
source name audit retains20 mismatch leads and original retail names.
Evidence:9 source/Python checks and6 future-entry checks pass; zero-fuzz replay.
Next: authored binding hashes and compiled parser/native mission evidence.
Native/runtime gates remain0/10; build/launch hold remains active.
See [parameter coverage](SCRIPT_PARAMETER_NAME_COVERAGE.md).

## Monitor registration and observer attempts — 2026-10-03

Completed: original registration outcomes and pre-call observer attempts now
share the bounded opt-in collector; offline parsing keeps them separate.
Evidence:34 focused Python/source checks pass; zero-fuzz replay preserves
the original callback loop. Prepared C++ cases remain uncompiled.
Next: candidate-bound native callback and gameplay evidence after the hold.
Native/runtime gates remain0/10; no build, launch or device action occurred.

## Conversation transition collector — 2026-10-03

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Completed: opt-in fixed128 queue, original remark/owner-completion hooks,
process-local instance identity absent from save chunks and explicit overflow.
Evidence:6 source contracts and10 bundle tests pass; zero-fuzz replay succeeds.
Next: uncompiled concurrency probe and candidate-bound runtime validation when
the hold is lifted; monitor registration/delivery diagnostics remain open.
Blocker: no C++ build or native evidence under the existing build/launch hold.
See [transition diagnostics](CONVERSATION_TRANSITION_DIAGNOSTICS.md).

## Separate voice statistics admission — 2026-10-03

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Completed: separate header-only statistics metadata mode and three boundary
counterexamples; same11 M01 candidates fail both admission modes.
Evidence:29 wave/bounds Python/source checks pass; receipts retained privately.
Next: original-provider compatibility and live duration/callback evidence.
Blocker: runtime validation remains under the build/launch hold.

## Authored WAV bounds — 2026-10-03

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Now: retain audio bounds findings and validate the provider correction.
Completed: metadata-only WAV audit and bounded original 3D sample call patch.
Evidence: 245 focused Python/source tests pass; temporary zero-fuzz patch replay,
shell syntax and whitespace checks pass. No compilation or launch.
Next: refresh private receipts after the provider edit, broaden source checks,
update publication state and publish the reviewed unit to both branches.
Blocker: eleven M01 WAV compatibility questions and native proof remain open.
See [audio bounds coverage](MISSION_WAVE_HEADER_COVERAGE.md).

## Soldier dialogue and voice-event provenance — 2026-10-03

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Now: publish the deeper original-owner voice-reference assessment.
Completed: 8,111 preset options and separate serialized Tutorial/M13/M01
dialogue records traced. Global/string candidates, weights, zero IDs and
speech-versus-duration sentinels retain provenance. Original event scan finds
11 literal callers plus one unresolved variable; death sound has another owner.
Evidence: 22 new counterexamples and 220 focused Python/source tests pass;
definition/overlay/member hashes verified. No C++ build or game/device action.
Next: conditional dialogue and command behavior; candidate-bound playback,
actor/AI state and complete progression only after the existing hold.
Blocker: native mission/runtime proof remains open under the build/launch hold.
See [soldier voice audit](MISSION_VOICE_ROUTE_COVERAGE.md).

## Cinematic event routing and callback provenance — 2026-10-03

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Now: publish validated event candidates and original callback lifetime findings.
Completed: read-only caller/event audit retains authored parameter contexts,
unbound mission scripts, cinematic tail contexts and unresolved forwarding.
Numeric enums/macros are derived without trusting index comments; custom type
and parameter roles remain separate. Original Created/custom synchronous
dispatch, corpse membership and conversation interruption paths inspected.
Evidence: 21 new counterexamples and 191 focused Python/source checks pass.
Definition database, map and all 166 candidate text hashes checked. Source
sites 147/242/751; binding contexts 1834/508/889; unresolved type contexts 1/3/1.
No resolved slot-fill candidate in this scope; no C++ build or game launch.
Next: global voice/command behavior and candidate-bound lifetime evidence
after the hold. Complete event delivery/lifetime and native gates stay open.
Blocker: runtime proof awaits the existing build/launch hold.
See [event/callback audit](CINEMATIC_EVENT_ROUTES.md).

## Full mission overview and loader publication — 2026-10-03

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Now: publish the full supplied-overview assessment and thread-boundary correction.
Completed: all sections accounted for, 16 system-owner groups and 13 mission
units checked. Recommendations are adopted, retained as requirements or deferred
explicitly; count discrepancies remain open. Original POSIX thread completion
polling and terminal publication, late-start cancellation and texture-worker
flag reads corrected in source. Original-owner C++ probe prepared, unrun.
Evidence: 170 focused Python/source checks; source-only zero-fuzz replays and
read-only ARM/pthread attributes. No build, launch, device or retail action.
Next: callback/external-slot lifetimes, count differences and global voice;
compiled/sanitizer and physical verification only after the existing hold.
Blocker: complete native mission/runtime coverage remains unproven.
See [full review](MISSION_RESEARCH_REVIEW.md).

## Original script lookup diagnostics — 2026-10-03

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Now: publish the bounded diagnostics implementation and source checks.
Completed: recorder starts before original threaded loading; opt-in factory,
object, conversation-name and text-file hooks retain original results. Bounded
worker collection, main-thread snapshots and load-only analysis preserve strict
timing and route gates. Microsecond ready-event timestamp corrected.
Evidence: 157 focused Python/source checks, four legacy flight contracts and
five incremental-stage contracts. C++ worker/serialization probes uncompiled.
Next: candidate-bound lookup and semantic callback evidence after the hold;
continue unresolved cinematic and mission dependency classification meanwhile.
Blocker: build/launch hold; complete native mission coverage remains unproven.
See [script lookup diagnostics](SCRIPT_LOOKUP_DIAGNOSTICS.md).

## Cinematic command ordering and slot lifetimes — 2026-10-03

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Now: cinematic source/data tracing is validated and ready for publication.
Completed: all 166 reached candidates traced with original float32 sorting,
typed slot/custom roles and separate unknown primary-death snapshots. Corrected
the custom-event inventory's parameter/type error. Four normal producer leads
and two M01 audio-signature leads remain; M13 HIT6 follows Created damage.
Evidence: 117 focused Python/source checks, including 24 new counterexamples;
32 publication guards and 24-document validation. No C++ compilation or device action.
Next: remaining event/slot external-fill and source callback lifetimes, then
candidate-bound runtime evidence when the build/launch hold is lifted.
Blocker: complete native registration, progression and physical coverage open.
See [cinematic slot lifetimes](CINEMATIC_SLOT_LIFETIMES.md).

## Direct text, control hints and computed dialogue — 2026-10-03

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Now: source prompt restoration and deeper dialogue discovery are validated.
Completed: eleven missing English M13/M01 hints use the existing Vita adapter;
direct HUD/objective IDs and original DDS texture candidates resolve. Variable,
array and cinematic-parameter tracing retains absent names and exact provenance.
M13 intro HIT6 and Area 2 wrong-way names are newly retained data/branch leads.
Evidence: 93 Python/source checks; C++ changes and extended hint test uncompiled.
Next: trace remaining event/slot lifetimes, global voice references and voiced
PC instruction timing; runtime validation after the build/launch hold is lifted.
Blocker: native coverage remains unproven and source/data leads remain open.
See [text and prompt coverage](MISSION_TEXT_AND_PROMPT_COVERAGE.md).

## Global conversations and voice dependencies — 2026-10-03

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Now: document and publish the startup restoration and read-only conversation
evidence; retain the build/launch hold.
Completed: restored the original CONV10.CDB startup load in both bootstraps,
including early-failure cleanup and required native file probing. Metadata
tracing covers 3,606 global conversations and 65/570/89 level records. All
authored level text/voice links resolve in both translation candidates.
Evidence: 74 Python/source checks pass; C++ changes remain uncompiled.
Next: trace global voice references, computed/helper conversations and direct
HUD/objective text; compile/load/playback evidence only after the hold is lifted.
Blocker: global/source-name leads and complete native mission evidence remain
open. See [conversation coverage](MISSION_CONVERSATION_COVERAGE.md).

## Authored bindings and ID provenance — 2026-10-03

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Now: publish the read-only binding tools and continue unresolved reference review.
Completed: parameters and spawner IDs retained; discovery begins at actual
attachments; cinematic-to-script provenance and fractional timing parsed.
M13 ledge drop directly uses an M08 helper. M01's missing ConYard text reference
is tied to an authored zone. No unpaired parameter vectors or unknown discovered
shipped script names; definition/object-ID leads still require classification.
Evidence: 55 Python/source checks and three hash-matched retail metadata scans.
No C++ compilation, launch, device action or retail modification.
Named definition-reference review classifies the unlocated IDs as conditional
shell/muzzle effects and sound-twiddler alternatives; runtime impact is open.
Next: callback-lifetime and conditional-effect review; candidate-bound
semantic lookup evidence when the build/launch hold is lifted.
Blocker: all reference gates and native/runtime mission coverage remain open.
See [authored bindings](AUTHORED_MISSION_BINDINGS.md).

## Static script integration and mission ranks — 2026-10-03

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Now: publish source changes and retain the build/launch hold.
Completed: isolated the original Scripts/WWLib `strtrim` symbol collision;
strengthened actual-target manifest checks and integration inventory; added
mission-rank user-file storage beneath original score/replay RegistryClass
calls. Format validation rejects structurally malformed or truncated files;
failed writes retain old in-memory data. Original-owner and sanitizer probes
are prepared, not compiled or run.
Evidence: 41 source/CMake/diagnostic checks, shell/Python syntax and diff checks
pass. Read-only toolchain/library metadata agrees on ARMv7 VFP-register ABI.
Next: classify retail object IDs, level-attached parameters and unresolved
media; after build work is permitted, compile/link and run the prepared probes.
Blocker: compiled/runtime storage behavior and complete native mission evidence
remain open. See [integration report](STATIC_SCRIPT_LINK_AND_MISSION_RANKS.md).

## Campaign source map reconciled — 2026-10-03

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Now: resolve retail-data references and validate campaign script closure after
the no-build hold is lifted.
Completed: reconciled the supplied source map against all 13 upstream mission
units (101,508 lines, 1,370 registrations, 143 of 202 script commands). Added
all 44 original `Scripts.dsp` code units to native and host target source
graphs, replacing DLL entrypoints with the existing static provider. This
selects seven previously omitted whole missions. Read-only E: retail inspection
confirmed the actual 36-entry campaign.ini flow from M13 through M11 and
hashed every available mission archive. The source report records the
3,480-versus-3,478 `Find_Object` discrepancy and apparent object-ID differences
that still require classification.
Evidence: 21 focused source/CMake/PSTV-diagnostics checks pass. PSTV Dev197
read-only collection verified device hashes; runtime evidence remains short
and candidate-specific. No native or host C++ build was run, no app launched,
and no mission gate closed.
Next: inspect retail campaign.ini, level object IDs and level-attached script
parameters; then compile and verify all static registrations when build work
is authorized by the active project direction.
Blocker: retail map/data closure and compiled/runtime mission coverage remain
open. See [source reconciliation](CAMPAIGN_SOURCE_MAP_RECONCILIATION.md) and
[runtime diagnostics](RUNTIME_GAP_DIAGNOSTICS.md).

## Source gaps narrowed; runtime evidence still open

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 mission/runtime evidence gates closed`

Now: continue source-only gap tracing across M01 content and shared UI routes;
no build work per the user's latest direction.
Completed: selected five additional original script units in native and host
targets; selected sphere/ring/sound-render owners; registered all four original
W3D loaders; restored original particle lifetime and 17 LOD defaults in Vita
bootstrap. Restored the Options template and its supported Tech Options route;
unsupported Options entries are hidden. Added static source-contract
assertions. The 17-map sweep now finds no unselected script owners or
persistence-factory owners for required map content in the configured native
source graph.
Evidence: 36 focused Python tests pass; existing Dev207 symbol reports remain
historical and do not validate these source changes. No C++ build, package,
install or launch was performed.
Next: classify remaining definition references; trace the attached but absent
M01 `X01_ConYardDrop.txt` sequence and frontend/options ownership.
Blocker: the missing M01 cinematic data has not been located; do not invent or
alias its sequence. Native compile/link/runtime evidence remains open.

## Follow-up sweep — source findings retained

Renegade Vita — v3.5 active
`[░░░░░░░] 0/7 corrected-source reference segments natively accepted`

Now: synchronize the documented audit series and tools to main and the audit
branch as requested. See [publication index](CONTENT_AUDIT_INDEX.md).
Completed: original particle lifetime/LOD bootstrap omission, non-durable
mission ranks, remote round-restart exit, excluded radio input, and unsupported
projector render targets traced. Nested scan: 53,284 texture and 32,516 HLOD
references; 14 unresolved texture names retained as leads.
Evidence: 81 Python checks pass; 3,330 W3D members parse without nested errors.
Next: original-owner restoration and remaining dynamic/mission-chain discovery.
Blocker: build/launch hold; no new native evidence. See
[follow-up findings](DEEP_AUDIT_FOLLOWUP.md).

## Cross-system deep discovery reconciled — findings open

Renegade Vita — v3.5 active
`[█████████] 9/9 requested static audit areas reviewed; no new native acceptance`

Now: findings retained in [deep audit](CROSS_SYSTEM_DEEP_AUDIT.md), which
supersedes the narrower historical counts below.
Completed: 17 maps, 3,330 W3D entries, 17 saves and all nine requested areas;
four missing loader registrations, five unselected script owners, Options and
death/failure routing gaps, save feedback and multiplayer omissions identified.
Evidence: 77 Python checks pass; coverage guard correctly fails with 73 grouped
findings. Review completion is not a passed gameplay/evidence gate.
Next: restore original WW3D bootstrap/owners, required scripts, frontend/save
routes and multiplayer owners in that order, then native validation when allowed.
Blocker: runtime verification remains held by the existing user restriction.

Tutorial sweep: Test_DAK.cpp is missing from both source lists; its camera-
shake death script is saved on four training buildings. Existing Dev207 also
lacks two factories from already source-selected Toolkit/Toolkit_Objects.
301 presets/27 scripts, 53 present persistence factories, 97 source-bound
callbacks; conservative envelope 567 presets. 25 Python checks pass. No build
or launch, no new native gate. Next: integrate Test_DAK and gate tutorial
registry coverage. See [tutorial audit](M00_AGGRESSIVE_DISCOVERY.md).

Aggressive M13 follow-up: 326 typed presets, 75 scripts, 149 physics records,
43 present factory owners/Load methods and 102 source-bound callbacks.
Conservative 1,118-preset envelope finds no fourth confirmed missing file;
Mission11.cpp is an unconfirmed shared-table lookup lead. The three previously
confirmed omissions remain unintegrated. 24 Python checks pass; no build or
launch. Next: integrate the three owners and expand the old 62-script gate.
Native reference acceptance remains 0/7. See [sweep](M13_AGGRESSIVE_DISCOVERY.md).

## Additional M13 owner audit

Now: three further missing original files identified, not yet integrated:
Mission03.cpp, Test_RMV_Toolkit.cpp, Toolkit_Sounds.cpp.
Completed: read-only LDD/LSD/preset traversal, 100 script bindings, 301
reachable definitions and 75-script closure; 41 persistence-factory owners
and defined Load methods checked. No additional non-script owner gap found
within that scope. Seventeen Python audit tests pass; no C++ executed.
Next: integrate the three owners, extend the candidate gate beyond its old
62 roots, then compile and verify when the build restriction is lifted.
Blocker: builds/launches held; 0/7 corrected-source reference segments natively
accepted. Details: `M13_ADDITIONAL_SOURCE_OWNERS.md`.

## Video reference: omitted M13 segment and dependency correction

Renegade Vita — v3.5 active
`[░░░░░░░] 0/7 reference mission segments natively verified on corrected source`

Now: five omitted original script units source-selected; no compilation.
Completed: sequential video/caption review, source/text dependency closure,
and new source/link/runtime-inventory gates. Existing host and Dev207 ARM
independently fail for the same 15 missing factories among 62 required.
Evidence: 28 Python tests, shell syntax and diff checks pass; retail inventory
and before/after source-selection receipts retained. No new physical gate.
Next: after builds are allowed, compile original units and bridges, verify
actual registry/preset attachment and the full rescue/repair/vehicle-to-ending
route with matching evidence. Extend preset/dynamic coverage separately.
Blocker: prior no-build/no-launch restriction; native content, freeze and
performance correction unverified. See `M13_VIDEO_COVERAGE_AUDIT.md`.

## Source-Only Freeze Audit

Verification blocked pending clarification of asset-free sanitizer compilation.
No live build/test process; existing executable unchanged. Three new audio
corrections are staged but unverified. M13/M01 completion and native freeze
resolution remain open; this is not completion or a claim of exhaustive safety.

Reference check: official TT 4.8.4 archive identity and existing read-only
audit pass; three Python auditor tests pass. No usable public audio-release
implementation found in that archive. No C++ compilation or game execution.
Next required evidence is sanitizer validation of the staged audio fixes;
clarification of asset-free test compilation is still unanswered.

Latest: 290 patches stage after correcting the flush/enqueue race and moving
flush destruction outside the list lock. Four-producer stress probe prepared,
not compiled or run. Clarification requested about asset-free sanitizer builds;
all game builds and launches remain held. No new native acceptance.

Current integration: both follow-up audio patches are now staged, 289 total,
with zero fuzz. Three source files changed; existing host binary is unchanged.
No compilation or launch. Shared physics/script loop inspection is recorded
in the performance ledger, distinguishing existing bounds from open callback
and synchronization risks. No new runtime or physical acceptance gate.

Follow-up: corrected duplicate borrowed entries in the audio completion queue
for stop/restart/stop before frame cleanup. Added stopped/restarted destruction
and callback-count checks; zero-fuzz patch dry-run passes. Not staged, compiled
or executed. Ordinary loop-end callback retains its playlist reference; inspected
rigid-body and rider loops already have progress/bounds and were left unchanged.

Now: no builds or launches, per the latest user restriction. Continuing the
shared ownership and synchronization audit before another candidate.
Completed: traced scene-wrapper destruction through 2D/3D removal and added
a temporary-reference correction plus a three-case regression entry point.
Evidence: zero-fuzz patch dry-run and shell syntax pass only; new regression
has not compiled or executed. Staging remains 287 patches; correction is
registered but not staged. Existing binary is unchanged.
Next: callback/playlist lifetime and shutdown locking, followed by shared
physics and script-event loops. No new acceptance gate; full M13/M01 gameplay,
native freeze resolution and performance remain unverified.

## Original Audio Mission Replays

Completed: reproduced logical-sound use-after-free and invalid iterator use,
fixed ownership/removal ordering, and passed two M01 saved replays (1,800 frames
each at 200 ms) plus two full M13 intros (5,000 frames each) with original audio
under ASan/LSan. Rappel, camera handback and engineer-state checks pass.
The asset-free three-sound cleanup probe and eleven focused tests pass;
changed audio objects compile for Vita. No new native acceptance gate.
Next: extend coverage to Ion sound persistence and remaining native/rendering
issues before the combined candidate. Performance and complete missions remain
unverified. Saves unchanged; no game package, launch or deployment this pass.

## Original Audio Deadlock

Now: original delayed-release lock inversion reproduced and corrected.
Evidence: `build/dev208-audio-release-before.log` reaches worker destruction
then times out (124); the same probe after the patch exits 0 with both objects
destroyed and ASan/LSan clean. Original-audio host links successfully.
Next: rebuild the staged sample-pointer follow-up, repeat M01/M13 audio replays,
and ARM-check the shared release-worker change. No new physical evidence gate.
M01 audio replay failed before map loading at a host pointer truncation;
the native freeze, performance, A/V and full-mission acceptance remain open.

## Original sorting path and full M13 host intro

Renegade Vita - v3.5 active
`[████████░░] 8/10 existing candidate evidence gates complete`

Now: original sorted-effect integration passes M13/M01 host regressions.
Follow-up: three sorting-capacity failures reproduced and fixed. Eight
asset-free ASan/LSan count/order/ownership cases pass; ARM objects compile.
The combined source also passes two further full M13 host intros and two
long-step M01 save replays under ASan/LSan; private saves remain unchanged.
Completed: two complete 5,000-frame M13 host intros under ASan/LSan; observed
rappel advancement, camera handback, both engineers alive/detached, and finite
physics. Four affected ARM objects compile; 280 deterministic patches stage.
M01 also passes two 1,800-frame cycles at 200 ms under ASan/LSan with the
sorting queue/draw/cleanup checks and finite physics; ten focused tests pass.
Evidence: `build/dev208-m13-original-sorting-asan.log`; performance ledger.
Next: remaining native freeze, audio/timing and tread integration review;
the integrated native candidate gate follows when the larger source pass is ready.
Blocker: native M01 freeze, A/V/performance and full missions remain unverified;
no new physical gate, game package, emulator launch or deployment.

## Dev207 zero-distance AI path, installed but unlaunched

Renegade Vita - v3.5 active
`[████████░░] 8/10 existing candidate evidence gates complete`

Now: a larger unbuilt source pass has corrected saved-path and animation
reference ownership, M13/M01 cinematic scheduling, and M01 loading-time
texture preparation.
The raw-animation translation, rotation and transform samplers now select
the lower key explicitly, correcting an x86 rounding assumption on ARM.
The numeric check passes 24,576 cases and seven source checks pass;
278 deterministic patches stage successfully. Integer conversions also pass
one million input bit patterns under UBSan after a reproduced invalid shift;
the original cinematic save/load fixture passes ASan/UBSan with retained camera
state. Original raw-animation synthetic output and its old-code negative control
pass. Two isolated Vita ARM objects compile. Native animation remains untested.
The combined host build and final borrowed VehicleDriver path-remap correction
now pass M13 (two 600-frame cycles) and M01 (two 1,800-frame cycles) with ASan/LSan;
the previously recorded saved-path/animation leaks are absent in these fixtures.
Host-only 200 ms M01 replay completes but exposes a separate 314-byte decal
resource leak. Both rigid/skinned deletion ranges are corrected; the same replay
now passes ASan/LSan through both cycles. The changed driver/decal objects compile
with the existing Vita Ninja configuration. Native timing is unchanged.
Dev207 remains installed but unlaunched.
Completed: both engineers present and finite through two 600-frame ASan
cycles; direct zero-path contract passes; M01 saved-state and smoke host runs
complete two 1,800-frame cycles each; focused contracts and ARM link pass.
Evidence: [Dev207 record](DEV207_M13_ZERO_PATH.md), ELF hash
`187cfec06117cd0549a8fbb3df387bc5f90908bbb25fe650b84bb6630f95db9d`,
VPK hash `17712335a08305af3f49c364ba99c3e6d82c6a3343d18882663e757fdf4b3e08`,
and title-scoped Vita3K install receipt in `build/vita3k-backups/`.
Next: finish source review, run one integrated host/ARM/package gate, then
compare M13/M01 against the retained saves when runtime testing resumes.
Blocker: M01 aircraft freeze and issue #1 remain unverified. This does not
add a completed evidence gate. The unbuilt source pass and measured limits
are recorded in [the performance ledger](PERFORMANCE_HYPOTHESIS_LEDGER.md).

## Dev205 Campaign-first startup boundary

2026-09-27 follow-up: Dev205 launched in Vita3K. An owned frontend test
became unresponsive before Campaign selection and was stopped; temporary
diagnostic input was disabled and the prior M13 launch marker restored with
its original hash. A later user-driven M13 run wrote `savegame05.sav` with
matching M13 header and exact top-level chunk lengths. No reload event was
observed during the three-minute watch window, so save/load, Campaign-first,
M01 intro and physical acceptance remain open. The active Vita3K session is
user-owned and was not interrupted. See [Dev205 record](DEV205_CAMPAIGN_FIRST.md).

Renegade Vita - v3.5 active
`[████████░░] 8/10 existing candidate evidence gates complete`

Now: issue #1's new PSTV report is being investigated. An empty-session guard
was added to the original Campaign-first `End_Game` boundary for the full port.
Completed: original Campaign-before-Tutorial host replay latched M13 twice;
canonical host/sanitizer/ARM/package identity passed; Dev205 installed and
hash-verified in Vita3K. Evidence: [Dev205 record](DEV205_CAMPAIGN_FIRST.md).
Next: test Campaign-first in an idle Vita3K session, then M01 transition and
save/load; obtain matching physical PSTV evidence. Blocker: a Windows Vita3K
process was already running, so the bounded launcher refused to interfere.
No Dev205 runtime pass or M01/save fix is claimed.

## Dev204 title identity and publication

Renegade Vita - v3.5 active
`[████████░░] 8/10 existing candidate evidence gates complete`

Now: Dev204 is the published artwork candidate, installed and visually
captured in Vita3K. Completed: original R/V source artwork; candidate-stamped
LiveArea rendering; seven-entry retail-free package and readback validation;
177 focused tests; GitHub release and matching artifact hashes. Evidence:
[Dev204 record](DEV204_LIVEAREA_IDENTITY.md). Next: verify presentation on
physical Vita/PSTV and continue the unfinished Practice/campaign gameplay
work. Blocker: no physical title-presentation or Dev204 gameplay acceptance.

## Dev202 Practice and multiplayer loading candidate

Renegade Vita - v3.5 active
`[████████░░] 8/10 existing candidate evidence gates complete`

Now: Dev202 is published and installed in Vita3K. A second bounded run selected
original Practice, showed backdrop 96, loaded `Skirmish00.mix`, rendered the
world/HUD and accepted brief movement. Completed: source/build integration,
177 focused tests, package identity, install readback, GitHub CI, reviewed
screenshots and a 35-second silent window recording. The user-owned M13 launch
flag was restored with its original SHA-256. Next: test Practice bots,
objectives, purchases, death/respawn and natural exit; verify remote C&C
loading separately, then physical Vita. Blocker: no full-mode or physical
acceptance; the capture run was deliberately force-stopped.

2026-09-27 visual-publication update: reviewed source-hash-matched Vita3K
window captures show Dev200's RenCorner purchase dialog/response and Dev202's
menu, Practice loading and world/HUD. A silent Dev202 Practice recording is
attached to the prerelease. The separate initial Dev202 intro frame is not
used to claim gameplay.

## Dev201 multiplayer text and Glacier texture candidate

Renegade Vita - v3.5 active
`[████████░░] 8/10 existing candidate evidence gates complete`

Now: Dev201 was published and installed in Vita3K; its live RenCorner test
joined Skatepark rather than Glacier. This is a historical candidate.
Completed: corrected ARM UTF-16 varargs player/chat call sites; added Glacier-only
user-retail M02 texture fallback. Focused tests, clean staging, package identity
and Vita3K install passed.
Evidence: managed `dev201-glacier-texture-font-01`, readable server text capture,
replicated player ID 12, runner `TIMEOUT_UNASSESSED`.
Next: capture Glacier terrain and player names in a matching live run; verify
no `l02_ice.tga` checkerboard fallback, then physical Vita.
Blocker: current RenCorner map rotated to Skatepark.

## Dev200 live RenCorner purchase response

Renegade Vita - v3.5 active
`[████████░░] 8/10 existing candidate evidence gates complete`

Now: Dev200 is installed in Vita3K. On RenCorner Glacier, the original purchase
dialog rendered for replicated player ID 30; two released touch inputs selected
zero-cost Nod Soldier and Buy. The world then displayed the original server
success response, "Purchase request granted." The client reached 1,560 frames;
the bounded runner ended at its three-minute timeout, not a clean exit.
Evidence: VPK SHA-256 `1197653f2ac16243f7dbd2cc705117d5fab46eaf5bb99b20bf63019811405ab9`,
managed `dev200-tt-purchase-01` captures/log, public listing `PSVita`, and a
separate 60-frame host join. The 60-second player wait follows original WWNet
constants; this run does not prove that change caused the stable join.
Next: full controller purchase workflow, death/respawn, vehicle use, chat and
ordinary round transition; resolve the server-visible name and heavy Glacier
frame times. Blocker: no physical Vita multiplayer or complete match coverage.

## Dev199 RenCorner purchase-menu diagnostic

Renegade Vita - v3.5 active
`[████████░░] 8/10 existing candidate evidence gates complete`

Now: Dev199 is installed in Vita3K. A one-shot diagnostic invoked the original
purchase terminal after server player ID 5 arrived on Mesa; template 236 was
instantiated. The connection later ended at frame 236 (state 5). No purchase or
visual dialog proof. A second capture replay did not receive a server player
and ended with a Vita3K host access violation during close. Both markers we
created are absent. Evidence: fast ARM/package/install checks, 35 focused
contracts, managed `dev199-tt-purchase-01/02`; VPK SHA-256
`12d95a0f7007b8fb7954ee59ae1b97304dd6f1ea16cc2005f59383a6728a1987`.
Next: distinguish server disconnect from client reliable-packet timeout using
the existing WWNet connection state, then capture original dialog rendering
and a real purchase response. Physical multiplayer and exact public name proof
remain open.

## Dev198 native RenCorner return

Renegade Vita - v3.5 active
`[████████░░] 8/10 existing candidate evidence gates complete`

Now: Dev198 canonical build and Vita3K installation passed; bounded live
RenCorner run loaded Mesa with replicated player ID 3 and reached 480 frames.
Completed: original gameplay dialog dispatch/key-routing integration, 34 focused
contracts, canonical host/ARM/package gates and installed SELF readback.
Evidence: VPK SHA-256 `2336fb7f705cedfa50dbaa5717a5d59f41e526bd23f9536eda88af7b23f7556f`;
managed `dev198-tt-native-01` ended `TIMEOUT_UNASSESSED` after the log stopped
during the next checkpoint. Next: localize the stalled frame, then activate a
real terminal and test purchase/respawn/round flow. Blocker: no proven purchase
dialog or physical Vita multiplayer result; exact public name remains unverified.

## RenCorner gameplay-dialog integration

Renegade Vita - v3.5 active
`[████████░░] 8/10 existing candidate evidence gates complete`

Now: the native gameplay loop now updates/renders original `DialogMgrClass` and pumps WWUI keys under the full-port guard, matching original mainloop/GameMode order. While a dialog exists, Vita D-pad/Cross/Circle route to WWUI and gameplay buttons are suppressed by original menu input ownership. This closes two source-level wiring gaps behind missing multiplayer purchase UI; it does not prove a terminal opens or purchases complete. Evidence: focused frontend/input contracts 21/21 passed, and both changed Vita ARM objects compiled. No new ELF/VPK or install was produced. Next: candidate link/package, mandatory Vita3K install, RenCorner terminal/purchase/respawn test, then physical verification. Exact `PS Vita` public display name remains unverified (`PSVita` was observed).

## M01 opening hang and M13 ending audio, Dev197 return

Renegade Vita - v3.5 active
`[████████░░] 8/10 existing candidate evidence gates complete`

Now: user's restarted Vita3K Dev197 run reproduced the M01 opening freeze as aircraft/vehicles entered; PSTV Dev197 also stopped during this opening. The Vita3K runtime log ends after an `X1C_Intro.txt` cinematic budget yield near time 1.167, but that completed yield does not identify the blocking call. Music continues, and neither run proves a guest crash. The user also heard the Ion-beacon sound during the M13 finale on both devices. Original `Test_DLS.cpp` starts the finale 25 seconds after starting an independently timed AI beacon; the retail beacon preset timing and actual sound owner still need confirmation. No gameplay fix or new build is claimed from these observations. Next: obtain a guest-thread stack at the frozen M01 boundary in a debugger-enabled Vita3K run, then implement the identified interface fix; verify beacon preset and sound lifetime before changing its authored sequence.

Later same-session evidence: a debugger-attached Dev197 replay of the original pre-Ion save passed M01's first aircraft entry and reached frame 387. The user made a fresh M01 manual save, walked a few feet, and reported a freeze before reaching the ladder. Flight recorder's last complete frame is 387; frames 386/387 spent 568.8/552.5 ms in render and 3.3/7.7 ms in simulation. Two CDB thread snapshots of the frozen Vita3K process place its OpenGL presentation thread in Intel `DrvSwapBuffers` -> `wglSwapBuffers` -> DWM wait. This is an emulator/host presentation observation, not proof that the physical PSTV frame-six stop has the same root cause. Vita3K's installed guest GDB stub did not respond to an interrupt request, so no valid ARM guest PC was obtained. The native save is untouched and is now the shortest known replay point. No fix/build claimed.

## Physical PSTV Dev197 return

Renegade Vita - v3.5 active
`[████████░░] 8/10 existing candidate evidence gates complete`

Now: physical PSTV M13 diagnostic save reload and EVA exit-to-menu passed.
Completed: exact Dev197 SELF identity verified; user-visible restored save and
menu return matched original load/post-load and clean-teardown log markers.
Evidence: retained PSTV runtime log, flight recorder, original loading/EVA
captures. Dependency preload 12.4 s; first 15 frames p50 146 ms, p95 473 ms,
worst 2,216 ms. No steady FPS or full campaign acceptance claim.
Next: measure repeat-load and warm gameplay, then exercise Ion completion,
M01 and remaining issue #1 symptoms on PSTV. Blocker: none external.

## Active scope: issue #1 campaign save and menu return

Renegade Vita - v3.5 active
`[████████░░] 8/10 existing candidate evidence gates complete`

Now: Dev197 M13 save reload and EVA exit-to-menu passed in Vita3K.
Completed: corrected the confirmed EVA exit handoff to reopen the frontend
after clean session teardown; retained diagnostic replay and reload routing.
Evidence: Dev196 runtime cleanly exited the app after EVA; pre-Ion save file
exists and is unchanged. Dev197 focused contracts (15), canonical host/ARM,
package/integrity and Vita3K install/hash checks pass. No Dev197 gameplay or
PSTV result yet. User confirmed the pre-Ion save restored correctly and EVA
exit returned to the main menu; matching log shows original load/post-load,
saved player/camera reuse, clean teardown and frontend reopening. Next:
continue the Ion event/transition, then verify on PSTV. Blocker: PSTV and
remaining issue #1 behaviors have no new test evidence.

## Active scope: original skirmish and RenCorner compatibility

Renegade Vita - v3.5 active
`[████████░░] 8/10 existing candidate evidence gates complete`

Now: Dev195 native RenCorner checkpoint published with verified source CI and
release-asset hash; public documentation and installation guidance are current.
Completed: native private identity/trust provisioning and one-shot TT entry;
five downloaded packages, City_U1 world, server-created player and Soldier.
Evidence: public listing PSVita, visible world/HUD captures, bounded movement,
9,723 frames and original START session teardown/menu return. No physical gate.
Publication: source e7f4875, GitHub Actions 36273078667 success; exact-tree local
checks, 13 publication guard tests and 12 build/loading/ABI tests passed.
Next: original multiplayer dialog dispatch, terminal activation/text, round flow.
Blocker: no external blocker; full multiplayer and physical acceptance remain open.

Previous packaged checkpoint:
Now: user-requested host rejoin completed; Dev195 installed, native launch pending.
Completed: six missing original Combat owners, portable state registrations,
callback/save-load executable test, narrowed prewarm source-contract boundary.
Evidence: Uphill host 60-frame and 3,600-frame player PASS; loaded replication two-cycle sanitizer
PASS; eight focused tests and 171 fast package contracts PASS. Dev195 VPK and
Vita3K installed SELF hashes match. No new physical gate or native launch claim.
Next: confirm user-visible join, native TT execution
and source-reviewed GitHub publication. Float-VIS leak/full transitions remain.
Blocker: none external; no public join-message or full-multiplayer acceptance.

Previous live-player checkpoint:
Now: live host PS Vita player verified; native launch profile compiled, untested.
Completed: native explicit tt:// selection through original WWNet, original
SpecialEffectsGameObj linkage after417-frame live failure, DDB factory audit.
Evidence: subsequent RenCorner DethRiver run passes 3,600 verified player frames
and normal teardown.14 reference/audit/ABI tests, original UDP purchase/world
and two tutorial sanitizer cycles pass. Full ARM link/no-work pass;265 patches.
No new physical gate. Native execution/full multiplayer and 1,032-byte float-VIS
leak remain open; audit finds six further unlinked Combat definition owners.
Next: close audited runtime gaps and prepare native package/isolated TT launch.
Blocker: no external blocker; no new VPK, Dev194 remains installed.

Previous catalog/C4 checkpoint:
Now: HTTP403 resolved; catalog/C4 source/ARM checkpoint, public join incomplete.
Completed: original purchase catalog2004/2005 network/lifetime/availability/UI;
C4 modern full-float suffix and typed ammunition validation through original owners.
Evidence: catalog reference/loaded purchase tests and original UDP pass; C4 four
retail vectors,1197 truncations and two loaded sanitizer cycles pass. Final20
reference/audit/ABI/stage tests and 17 downloader/TLS checks pass. Host/ARM link
and no-work repeats pass;265 patches. Hashes: tt-c4-artifacts.sha256.
Final same-binary ordinary tutorial and UDP purchase/world ASan/LSan pass.
Live catalog probe captured C4 decode failure; no post-C4 live retest yet.
Inventory identifies18 unowned float-VIS channels matching the1032-byte Glacier
leak; runtime fix remains open. No new VPK/physical gate; Dev194 installed.
Next: bounded post-C4 live capture and correct float-VIS ownership/semantics.
Blocker: remaining modern contracts/native acceptance, not HTTP.

Previous vehicle/ammo checkpoint:
Completed: modern vehicle rare/frequent/occasional state, original occupant/
aiming/control/lock owners, weapon-selection lifetime and physics-history cleanup.
Evidence: eight retail vehicle vectors, 1008 truncated prefixes, two loaded
vehicle ASan/LSan cycles, original UDP purchase/world and ARM link pass. Seven
retail client-control fixtures pass two loaded cycles. Original tutorial passes.
Live server rotated to Glacier Flying HD: fixed unsorted MIX indexes through
original in-memory factory sorting, verified against retail and 17 downloader/
TLS tests. All five packages now mount and the original world loads. Next live
failure was occasional replication. Soldier ID-only inventory without the
vehicle selection suffix now passes populated/empty loaded sanitizer tests.
Ammunition event2003 is implemented and passes two sanitizer cycles; the latest
live probe advances to missing purchase-catalog class2004. No player acceptance.
Final ARM link/no-work repeat, seven reference tests, original UDP purchase/world
and two ordinary tutorial sanitizer cycles pass. 261 staged patches; matching
hashes are in tt-ammo-event-artifacts.sha256 under build/host-m13-diagnostic.
Live teardown also reports 1032 bytes of raw-animation channel leaks, unresolved.
No new VPK or physical gate; Dev194 remains installed.
Next: implement PurchaseSettings2004 and TeamPurchaseSettings2005 as one original
owner integration; verify fields/lifetime offline before another live retry.
Blocker: incomplete modern gameplay; no external blocker.

Previous Soldier movement/outgoing-aim checkpoint:
Completed: modern frequent position/state/ladder/animation/DoTilt, original
physics correction/history behavior, outgoing sniping/full-precision aim and
Smart Re_Init active-stealth reset. Legacy/campaign branches retained.
Evidence: six reference tests (nine new incoming/two outgoing vectors), two
loaded-soldier ASan/LSan cycles with 1829 truncations each, serialized HumanState
tilt and locked-animation checks; original UDP purchase/world, network and
two-cycle tutorial regressions pass. Nine contracts, full ARM link and no-work
repeat pass. 257 patches; no new physical gate. TTFS16 pass is prior evidence.
Next: vehicle-specific state and occupant aiming/stealing, full client-control
and event contracts, then bounded live world/player test when formats are ready.
Blocker: modern gameplay incomplete, not HTTP. Scaling/team visibility/animation
and transitions also remain open. No new VPK, native execution or public player
join. Dev194 installed. Exact hashes: MULTIPLAYER_COMPATIBILITY.md.

Previous verified checkpoint:
Completed: HTTP403 fix and host download/mount verified; explicit diagnostic
world route loads negotiated Hourglass. Its replication crash is captured and
the 160-bit creation-layout mismatch identified. Modern creation/inventory and
physical rare fields, bounded reads, weapon validation and shake policy added.
Evidence: reference physical fixtures, 5728 physical truncations, 8448 bit-read
cases, greeting/options/failure tests, all16 downloader sanitizer tests, legacy
purchase/world and two-cycle M00 ASan/LSan regressions pass. Full ARM ELF links;
250 deterministic patches. No new physical evidence gate.
Next: implement/offline-test Soldier suffix and remaining
modern replication semantics before another live world probe.
Blocker: no repository blocker; modern replication remains incomplete. No
native/public-player acceptance or new VPK. Dev194 remains installed.

Previous checkpoint: modern TT negotiation and downloaded-world/player integration.
Completed: complete-set preparation with original network pumping, cancellation,
temp-factory priority across preload resets, stock overlays and flat levels;
original nested MIX/.dat/.pkg factories with bounded index validation. Reference
priority oracle and 15 sanitizer tests pass; UDP flat/archive cases pass.
Evidence: native ELF links pinned modern TLS, ARMv7 ILP32 hard-float verified;
original purchase/replication/disconnect and tutorial sanitizer regressions pass.
240 deterministic patches. One live host admission still gets zero resource
offers and no player; legacy greeting remains. No new VPK or physical gate.
Next: verify/implement modern negotiation and required packet contracts, receive
real offers, load their world and verify a server-created PS Vita player.
Blocker: no external blocker; native/runtime acceptance remains pending.

Previous checkpoint: TT resource offer fixtures and native download/load integration.
Completed: ten more original purchase/UI owners, opt-in retail dialogs, bounded
catalog access and host UTF-16 edit/chat fix. Both factions' original terminal,
character/funds/refill and vehicle orders pass two ASan/LSan cycles. Startup
harvesters finish through original simulation, not a forced factory reset.
Evidence: original UDP purchase/replication/disconnect sanitizer pass, full ARM
ELF link and ELF32 little-endian ARM EABI5 hard-float inspection, resource6/
staging5/ABI3 checks, 238 zero-fuzz patches. Dev194 remains installed; no VPK,
public join or new physical gate. Resource protocol research is recorded in
MULTIPLAYER_COMPATIBILITY; negotiation and full vehicle delivery remain open.

Previous checkpoint: TT resource negotiation and remaining multiplayer client/purchase owners.
Completed: linked 14 original full-port AOW units (eight specialized buildings,
harvester AI, Obelisk/announcement/chat/loading events, flood protection). Live
missing preset 491590001 came from omitted WarFactory registration; the next
live boundary was omitted announcement 1016. Fixed its original Get/Add typo.
Evidence: C&C_Walls separate-process replication/disconnect passes ASan/LSan;
retained metadata, announcement and missing-preset regressions pass. Tutorial
passes two sanitizer cycles. Nineteen ARM objects compile. Repeated incremental
staging leaves all 1946 files unchanged after moving sync after the final patch;
seven staging tests pass. Original harvester and cinematic leaks are fixed.
Next: capture/implement TT package negotiation, complete client event/UI paths,
verify a live player, then package/install/native test. Latest live run stops at
an unresolved map; cause not captured. No new VPK or RenCorner player-join claim.

Previous checkpoint: finish explicit network-preset creation failure handling and identify the
first unavailable server preset. A public-options-only capture plus original
offline replay proves the legacy options layout resolves C&C_Walls.mix, with all
1198 bits consumed. The earlier options-layout suspicion is superseded, not a
confirmed cause of that earlier empty map. The host loads RenCorner's negotiated
world; a stack-only live trace then proves a null preset dereference during
server-object import. Player join remains unverified. Connection-owned TT
revision/repository parsing passes 415 truncation cases and unaligned reads;
original transport/options, local world replication/disconnect and synthetic
identity UDP replay pass. Two ARM objects compile. No new package or physical
acceptance. Next: preset regression, controlled live retry, TT resource negotiation.

Previous checkpoint: verifying the executable/data compatibility fix against original PC/TT
functions. Twelve TT data-CRC vectors and sixteen original key-combiner vectors
pass in isolated x86 execution. Fixed host LP64 checksum words and ARM unaligned
loads; 832 width/stream/alignment cases pass (512 failed before the correction).
Retail wire build 838 is now separate from Vita artifact identity; no TT revision
is advertised. Data reads use TT's EOF contract with explicit failure/cleanup.
Four changed ARM objects and the full host runtime build pass. Eighteen original
transport and ten options cases, separate-world replication/disconnect,
synthetic TT response replay and M00 two-cycle regression pass.
Vita architecture is retained in global instructions and the porting skill, with
native ABI compiler guards and three passing tests in the regular host workflow.
Live comparison: RenCorner now sends server options instead of the prior version
refusal. Legacy decoding returns an empty map; TT layout remains unsupported.
Next: verify TT options/accept metadata before package negotiation. Do not
interpret the empty decoded map as missing retail data or claim a player join.
No new native package, join claim or physical evidence gate.

Previous checkpoint: original TT-named challenge event responds using a private identity. Twelve
synthetic comparisons against the installed TT routine and original UDP replay
pass, including ASan/LSan. Missing identity fails cleanly; six ARM objects pass.
Target: user-supplied RenCorner AOW `51.222.10.72:5001` as `PS Vita`.
Use TT admission, not legacy GameSpy queries, to assess compatibility.
Completed: retained the original pre-join host text through bounded redacted
diagnostics. RenCorner explicitly refused with "Version mismatch." TT's public
filter identifies its executable/data-key comparison, distinct from scripts
revision requirements. Seven ARM objects and final sanitizer UDP replay pass.
Next: verify original Compute_Exe_Key build stamp/database/data inputs against
the pinned PC reference. Upstream BuildNumber is still an unstamped placeholder;
do not blindly copy a key or advertise TT features. Identity acceptance, native
execution and package negotiation remain unverified. Dev194 is still installed.
Final checks: matching 224-patch restage, final original UDP response and
separate-world replication/disconnect pass ASan/LSan; M00 passes two sanitizer
cycles. Hash manifest retained. No jobs remain; no native performance or join
claim and no physical evidence gate added.
Previous work unit: two independent original-engine processes load Skirmish00,
preserve the accepted UDP connection and replicate the server-created player
and soldier. Normal and ASan/LSan tests pass 60 client simulation frames and
cleanup. Fixed map-cycle lookup, host UTF-16 MOTD read, timeout use-after-free,
client visibility-table leak and conversation callback-guard leak. The last
fix also protects campaign dialogue lifetime. A silent-peer timeout passes
ASan/LSan; tutorial/skirmish each pass two sanitizer cycles. Seven ARM objects,
18 conversation contracts, transport/options/codec/config regressions and
219-patch restaging pass. Final normal and ASan/LSan runs explicitly verify
server-observed disconnection (`remote-world-04`, `remote-world-asan-04`).
Native frontend adoption and TT admission remain open; no new VPK or physical
evidence gate. All work-unit jobs finished; Dev194 remains installed.
Previous work unit: original UDP server-options import now reaches a deferred,
validated original GameInitMgr start request. Corrected Data/ map existence
lookup, missing-map acceptance without a popup, and pending-start cancellation.
Ten options and 18 transport cases pass normal/ASan/LSan; 14 frontend contracts
and six ARM objects pass. Native connection-preserving world adoption is still
unimplemented and cannot fall back to local SP. No new VPK.
Final regression: tutorial and Skirmish00 each pass two host cycles; 11 TTFS
tests, packet codec and config tests pass. 215 zero-fuzz patches reproduce the
tested source hashes. No physical evidence gates added; no jobs left running.
Previous work unit: original client-only UDP acceptance/refusal/cleanup now
passes 18 sessions normally and under ASan/LSan. Fixed absent LAN/WOL mode
dereferences and disconnect before the server FPS object is replicated.
Four changed ARM objects compile; tutorial/skirmish each pass two host cycles;
214 zero-fuzz staging patches reproduce the tested sources. Retained automatic
tests cover the failures without requiring user gameplay. No new VPK.
Previous work unit: official b9000 PackageEditor ran on two self-created MIX
fixtures in an isolated Windows evidence directory. Native C++ TTFS manifest
reader, bounded HTTP downloader, transactional cache and original file-factory
adapter are implemented. Eleven tests pass under ASan/UBSan/LSan, including
original-engine reads/seeks/remount and HTTPS verification. ARM boundaries and
a standalone diagnostic link pass; M00/Skirmish00 pass two host cycles. Header
file count and metadata layout derive from differing fixtures, not a guessed
version. No retail data was converted or changed.
Completed: original skirmish launch/session connection; rooted server config
persistence; pre-load combat suspension; optional WOL logging guard; original
WWNet fixed-width packet correction cross-checked with pinned OpenW3D.
Evidence: two original Skirmish00 cycles pass normally and under ASan/LSan;
18 valid/577 malformed codec cases, config persistence, tutorial regression,
changed ARM objects and 213 zero-fuzz staging patches pass. All four official
TT archives audited with matching digests; no binary or asset imported.
Next: adopt the host-tested remote-world state machine in the native frontend
without replacing its accepted connection; branch local SP/skirmish session,
player creation and teardown together. Then validate remote round transitions
and TT package/admission negotiation. Restore
original HUD/round flow and use the pinned
PackageEditor fixtures for continued compatibility tests. Resolve current
native TLS backend/trust before linking the downloader into the game. Exact remaining
requirements are in `MULTIPLAYER_COMPATIBILITY.md`.
Blocker: native client-only world adoption and TT admission remain incomplete.
TTFS fixture downloads now work on host; live RenCorner repositories/packages
and native networking remain unverified. No Vita launch or new VPK is claimed.
M13/M01 issues remain open; the prior campaign checkpoint below is preserved.

## Paused at user request: full-script host test gap exposed

Renegade Vita - v3.5 active
`[████████░░] 8/10 existing candidate evidence gates complete`

Now: paused for the user's bedtime wrap-up; no active jobs.
Completed: host test now links original MissionX0, Mission01 and cinematic
object factories already present in Vita. Fixed the exposed host-only file
pointer truncation and an inventory traversal pointer lifetime defect. Added
a fixed-step original-intro actor probe and linked-script registry checks.
Evidence: normal host compile/link, 208-patch staging, nine focused Python
tests, and diff checks pass. Expanded M13 test starts the original intro but
aborts at the host's unsupported SortingRenderer sphere submission. ASan
build interrupted at user request, exit130; no new sanitizer pass.
Next: close that host rendering boundary, complete intro actor assertions,
regenerate full-script inventory, and run sanitizer/tutorial regressions.
Blocker: host intro coverage is incomplete; M13 NPC/visual/performance faults
remain unresolved. Prior 152-object/28-observer census omitted mission-start
scripts and must not be treated as full M13 behavior evidence. No new VPK,
installation, launch, push, or physical test. Dev194 remains installed.

## M13 intro rappel, vehicle effects, and tread source candidate

Renegade Vita - v3.5 active
`[████████░░] 8/10 existing candidate evidence gates complete`

Now: preserve the source-only M13 candidate and obtain a matching runtime
replay before claiming visual or frame-rate acceptance.
Completed: original M13 `X00_Intro.txt` creates a Havoc trajectory, attaches
the `commando_desert` actor to `BN_Havoc`, plays the authored Havoc animation,
and animates a separate rope. Full-port loading now prepares 13 authored intro
render models and 24 animations, including troop, tank, transport, rocket,
Havoc, rope, and engineer paths. The original world object definitions supply loading-time
preparation for seven distinct killed-explosion IDs, including SAMs, buggy,
mobile artillery, light tank, harvester, obelisk, and gun emplacement. The
Vita renderer's DX8 COUNT2 pass-through transform now includes the implicit
third UV coordinate required by original tread-scrolling texture matrices.
Evidence: two original M13 host cycles resolve all 13 selected intro models,
24 animations, and three trajectory attachment bones. The original W3D
Havoc trajectory moves `BN_Havoc` 13.75 units from frame 0 to 200, with Z
falling 11.975 to -1.505. Both SAM deaths complete in 0.22-0.33 ms in the
prewarmed host cycles; seven world explosion definitions prepare. The M00
tutorial passes two host cycles. The renderer lifecycle selftest passes 13/13
including forward/reverse tread UV translation. Changed Vita ARM runtime and
renderer objects compile. No new VPK, Vita3K installation, or physical run.
Next: replay M13 intro/ambush, all vehicle and turret deaths, tank movement,
Tiberium, SAMs, and Ion on a matching candidate; inspect Havoc rappel, engineer
persistence, soldier movement, medium-tank material, A/V drift, p50/p95/p99
and worst frame time, memory, and mission transition.
Blocker: visual correctness, NPC behavior, full-scene performance, and normal
M13 progression remain unverified. Host asset and damage tests do not establish
these runtime results.

Mission-wide inventory: `reports/M13_MISSION_INVENTORY.md` records a
two-cycle original-engine census and all 137 `M13.mix` entries, 315 original
`M13.dep` preload records, 22 text files, 27 resolved cinematic presets,
152 initialized objects, 28 observers, and 259 W3D names in the dependency
closure. The census is not a late-mission
gameplay replay and leaves DDB transitive references open.

## M13 randomized explosion preparation

Renegade Vita - v3.5 active
`[████████░░] 8/10 existing candidate evidence gates complete`

Now: finish the shared tutorial regression and preserve the source-only
candidate; no new package/install is presented as a completed M13 fix.
Completed: traced original Twiddler selection to a random referenced
definition, then exposed its read-only choice list for full-port preparation.
Retail M13 `Air Explosions Twiddler` has two choices, both now warmed and
released during loading. The original random choice, fresh effect spawn,
damage, decal, and scripts remain unchanged. The aggregate duplicate-load
skip preserves dotted-name fallback for correctness.
Evidence: two non-sanitized host cycles killed both SAMs with 0.27-0.64 ms
`Apply_Damage` boundaries after full-choice warming; two ASan/LeakSanitizer
cycles pass at 1.09-1.49 ms. Source staging passes 206 zero-fuzz patches;
changed Vita ARM objects compile. These are host timings, not full frame times.
Next: compare a matching M13 ambush-to-A10 route on Vita3K and physical Vita,
including p50/p95/p99/worst, original effects, NPC behavior, A/V drift,
memory, and normal mission progression.
Blocker: native frame pacing, complete M13 gameplay, and the user-reported
freeze remain unverified; no VPK or Vita3K install was produced.

## M13 SAM explosion loader diagnosis

Renegade Vita - v3.5 active
`[████████░░] 8/10 existing candidate evidence gates complete`

Now: profile the remaining original explosion-construction cost; no new
package/install is presented while the M13 lag and last-SAM freeze remain
runtime-unresolved.
Completed: a script-linked host replay reproduced second-long pauses on both
SAM deaths. Original WW3D repeatedly reparsed W3D files whose requested
explosion child prototype was absent. A bounded full-port negative cache now
skips those successful-but-unresolved reloads while preserving prototype
lookup, failed-file retries, and original fresh effect creation.
Evidence: non-sanitized two-cycle host second-SAM pauses changed from
2.26/1.78 s to 0.77/0.71 s. Two ASan/LeakSanitizer M13 cycles pass with both
SAMs killed; the changed ARM asset-manager object compiles. Prewarming alone
does not eliminate the remaining 0.7-1.1 s host pause. No Vita3K launch,
visual comparison, full Area 4/A10 transition, or physical test was run.
Next: attribute the residual SAM-death cost and verify original explosion
appearance, frame-time distribution, memory, and progression on a matching
candidate before acceptance.
Blocker: M13 cannot be called lag-free or freeze-free from host tests.

Update: the remaining repeated load was traced to original aggregate fallback
after the asset manager had already tried on-demand loading. A guarded full-port
fix preserves fallback when on-demand is disabled. With both fixes, the
non-sanitized second-SAM host pause is 0.3-0.6 ms in two cycles; the first
still takes 0.14-0.46 s depending on warming. The prewarmed ASan/LeakSanitizer
route passes twice, and the aggregate object compiles for ARM. Original decal
generation and explosion damage/collision remain in the first-use profile;
their behavior is preserved. Runtime frame pacing and visuals remain pending.

## M13 CPU render-path source review and guarded UV work

Renegade Vita - v3.5 active
`[████████░░] 8/10 existing candidate evidence gates complete`

Now: no new package/install is presented while M13 lag, A/V drift, and the
reported last-SAM freeze lack a same-route runtime pass. Current source is
ahead of Dev194 and its internal compile-only investigation.
Completed: compared Dev194 mesh-boundary samples with original EA polygon
material access and the exact pinned vitaGL FFP draw path. The measured
5521-5640 window spends an estimated 17.7 ms/frame in CPU mesh submission,
versus 1.9 ms/frame in draw ends; neither is a GPU timing. Added an exact
pass-through/no-transform UV fast path while preserving generated/projected
texture coordinates and original material ownership. Upstream vitaGL's risky
global speedhacks remain disabled pending visual and fixed-route comparison.
Checked the texture counters: `texture_decodes/uploads` include surface-backed
creation, whereas `texture_requests` covers filename loads; their divergence
cannot by itself prove repeated retail DDS decoding.
Evidence: edited renderer object compiles for ARM. Original script-linked M13
SAM damage smoke passes two host ASan/LeakSanitizer cycles with both retail SAM
IDs reduced from 100 to 0 health. This is not a scripted A10 or runtime FPS
test. Detailed source IDs and acceptance requirements are in the performance
ledger. No game package, Vita3K install, launch, or physical test in this unit.
Next: obtain candidate-matched M13 route covering ambush, Tiberium, both SAM
deaths, A10/Ion and transition; compare p50/p95/p99, mesh CPU and draw-end
costs, upload bursts, audio drift, visuals, memory, and progress. Reject any
optimization that changes original visuals or mission semantics.
Blocker: no matching post-SAM Dev194 trace; 60 FPS and full M13 behavior remain
unverified.

## M13 host script closure and WWMath representation fix

Renegade Vita - v3.5 active
`[████████░░] 8/10 existing candidate evidence gates complete`

Now: retain the no-package/no-install hold while the last-SAM Vita3K freeze
and 60 FPS target remain unverified. The current source is newer than the
internal Dev195 compile-only ELF and has no matching packaged candidate.
Completed: the original host M13 runtime now links `Test_DLS.cpp` and requires
the retail `MX0_Area4_Controller_DLS` observer on object 1500017. This makes
the harness capable of executing M13 mission scripts rather than only loading
the map. Its first ASan run exposed `WWMath::Is_Valid_Float` reading a 4-byte
float through an LP64 `unsigned long*`; the adjacent double check used the
same 32-bit-word assumption. A source-hash-guarded, zero-fuzz staging patch
now copies the 32/64-bit representation into fixed-width integers and retains
the original exponent-255/2047 validity decisions.
Evidence: 203 ordered patches stage cleanly. The value-level WWMath host test
and ARM syntax check pass. Script-linked retail M13, and M00 tutorial, each
complete two 120-frame original runtime cycles under ASan/LeakSanitizer; M13
reports the Area 4 controller script present in both cycles. An explicit
host-only `M13_SAM_DAMAGE_SMOKE` then applies original `STEEL` damage to the two
retail SAM objects; each goes from 100 to 0 health in both ASan cycles, with
clean teardown. The smoke is now registered in the canonical host runner; it
does not set Area 4 prerequisites or assert mission progress.
The older Dev192 Vita3K route independently reports 1.84 s and 0.77 s
simulation stalls around the two SAM losses, then reaches A10 dialogue. No
matching Dev194 SAM death, Vita3K launch, physical test, or performance A/B
was run in this work unit.
Next: develop an isolated, prerequisite-complete M13 SAM diagnostic state or
obtain a matching candidate run through both SAM deaths and the A10 callback;
compare frame-time distribution, memory, effects, and mission continuity.
Blocker: existing Dev194 evidence stops before SAM destruction; the last-SAM
freeze cause and remaining 60 FPS gap are still unknown.

## Internal Dev195 compile-only investigation: M13 first-use stalls

Renegade Vita - v3.5 active
`[████████░░] 8/10 existing candidate evidence gates complete`

Now: hold packaging and installation until a matching runtime route establishes
both the M13 last-SAM behavior and an acceptable frame-time result. Dev195 is
an internal ELF compile, not a presented game build.
Completed: the campaign flight recorder now appends checkpoint deltas and
replaces candidate-contaminated sidecars at reset/rollover. The shared runtime
log is serialized across threads; only its owner thread contributes to the
unsynchronized flight ring. M13 loading now prepares the two render instances
used by the measured `X0E_Obelisk.txt` creation burst and initializes referenced
original textures up to a soft 32 MiB extra-residency budget. The original
explosion spawn path is unchanged: a recycler preload attempt was rejected by
the existing fresh-effect contract before native compilation.
Evidence: Dev194 M13 frame 5678 spent 613 ms in simulation, with two authored
X0E object creations taking 258 and 304 ms. Frames 2040 and 5032 had 621 and
780 ms rendering bursts coincident with 15 and 14 texture decodes/uploads.
The new recorder host executable passes append, candidate replacement, ring
rollover, and owner-only log capture, including ASan/UBSan, and is registered
in the canonical host gate. Focused source contracts pass. Internal Dev195 ARM ELF compile/link and
ELF identity pass; no SELF/VPK was produced or installed. A separate isolated
host M13 test completed two 120-frame original-runtime load/teardown cycles,
but that harness does not link the M13 mission script or exercise SAM deaths.
Next: acquire a valid candidate-matched M13 SAM-destruction run with frame-time,
script, and visual evidence; retain or reject the first-use preparation using
the same route and memory high-water. Investigate the residual steady render
cost only after that comparison.
Blocker: the exact reported last-SAM hang is absent from the available Dev194
trace; no slowdown, SAM-freeze, A/V, or physical-Vita fix is accepted.

## No-build hold: Dev194 M13 stall and recorder write amplification

Renegade Vita - v3.5 active
`[████████░░] 8/10 current evidence gates complete`

Now: hold all campaign builds and installations while eliminating the confirmed
diagnostic I/O amplification and pursuing the M13 SAM-destruction hang.
Completed: matching Dev194 M13 telemetry reports 40.1 average FPS, p50/p95/p99
frame times 26.5/96.5/160.6 ms, and a 2.43 s startup maximum. Frames 5672,
5674, 5677, and 5678 include 291-632 ms stalls; frame 5678 is 613 ms simulation.
The last captured frame is 5726 at Havoc `(121.512,-53.200,5.250)`, 41 ms total;
the sidecars do not contain a SAM death event or the post-freeze call. Vita3K's
matching log shows the game thread repeatedly opening all four flight sidecars
and attempting directory creation every 2-3 seconds. Source confirms these
calls rewrote the entire 4096-frame ring, event ring, and log tail on each
120-frame checkpoint, mission-progress change, and >250 ms frame, on the
campaign thread. This is a confirmed instrumentation cost and plausible stall
amplifier, not proof it caused the SAM hang or all gameplay slowdown.
Change: local recorder writes append-only deltas, compact the bounded files only
at ring rollover, avoid repeated directory creation, and reserve full snapshots
for fatal/exit/shutdown. The captured `campaign-flight-events.jsonl` is
candidate-contaminated: after its last Dev194 record it contains a partial
Dev192 JSON record and stale Dev192/Dev185 data. The available runtime log and
actor snapshot stop at frame 5726 with both SAMs still present, so they do not
match the newly reported last-SAM freeze and cannot identify its failing call.
Evidence: four focused recorder contracts PASS;
`g++ -std=c++17 -Wall -Wextra -Werror -fsyntax-only` PASS; `git diff --check`
PASS. Pytest is unavailable in this WSL image; contracts were invoked directly.
No build, install, emulator launch, runtime fix, or 60 FPS acceptance is claimed.
Next: finish a candidate-isolated recorder replacement/append verification,
then use a matching trace to instrument the SAM destruction and following
mission-script callbacks while pursuing measured render and simulation costs.
Do not present a build until the slowdown and SAM freeze are resolved and
verified on the same M13 route.
Blocker: slowdowns and the SAM-destruction freeze remain unresolved.

## Dev194: fresh instances for the first M01 aircraft sequence

Renegade Vita - v3.5 active
`[████████░░] 8/10 current evidence gates complete`

Now: collect a matching Dev194 M01 startup trace after the open Vita3K process
is closed; the app was not launched by the build.
Completed: the four animated models consumed immediately before the Dev192 M01
log cutoff (`vxag_nod_heli`, `VxAG_X1Borca`, `X1c_AG_xplosion`,
`X1C_AG_Missile`) are now warmed then released, not retained as mutable live
objects. Other M01 preparation entries remain unchanged. Dev193's exact,
guarded PostThink sampler restoration is included. The two source contracts
are now registered with the canonical unittest suite.
Evidence: canonical host/sanitizer, 174 existing tests, original M00/M01 host
runtime cycles, ARM/SELF/VPK identity, diagnostics, and Vita3K installation
PASS; the two new source contracts PASS directly after build and are wired for
the next build's full test run. Dev194 VPK SHA-256
`8b7ba2c0bcb8a57eaee978041ca47765807492b09d14329e6c0652e4da61c15c`; receipt:
`build/vita3k-backups/A3.5-dev194-setup-20260924T024409349999Z/`.
Matching Dev192 evidence: M13 recorded original mission completion success at
frame 8222 and selected next source `M01.mix`. M01 initialized; its first
visible frame took 5.93 s, including intrusive PostThink measurement of
1.89 s over 443 objects. Frame 2 entered `X1H_Hover_Troop.txt`; the last
complete records then show the four retained model instances above. This is a
specific boundary, not a verified hang call. No runtime fix is accepted yet.
Next: rerun M01 startup with Dev194 and verify the aircraft sequence advances;
separately trace the M13 `X00_Havoc_Traj` rope animation and `X0Z_Finale.txt`
duplicate-Havoc presentation.
Blocker: runtime confirmation of all three user-reported issues is pending.

## Dev193: restore sampled PostThink profiler after staging preservation

Renegade Vita - v3.5 active
`[████████░░] 8/10 current evidence gates complete`

Now: wait for the active Dev192 Vita3K session to close, then run installed
Dev193 on the same M13-to-M01 route with a candidate-matched flight bundle.
Completed: canonical staging now verifies the preserved `gameobjmanager.cpp`
hash and reapplies its exact guarded PostThink sampler transform after the
Dev190 preservation patch. This restores 1-in-16 per-object timing and limits
object ID/name lookup to sampled entries; exact eligible-object counts remain.
Evidence: focused sampler regression, all 174 Python tests, host/sanitizer and
M00/M01 runtime checks, ARM/SELF/VPK identity, diagnostics hashes, and Vita3K
installation PASS. VPK SHA-256
`d373428f36dbbeb533e074464f6a72a0eea910cd522a851565b91284b4c0a8c9`; receipt:
`build/vita3k-backups/A3.5-dev193-setup-20260924T021712937253Z/`. Dev192 log
reported its first M01 frame at 5.93 s (5.03 s simulation, 0.90 s render), but
its per-object profiler itself consumed 1.89 s in PostThink; that is intrusive
measurement, not a clean baseline. The active Vita3K process was not replaced
or relaunched. No M01 plane-freeze, rope animation, finale model, or performance
fix is claimed.
Next: obtain Dev193 flight telemetry and check the first M01 aircraft event;
trace rope descent and finale Havoc against the authored cinematic runtime.
Blocker: all three reported runtime defects await matching, direct evidence.

## Dev192: campaign log durability and complete records

Renegade Vita - v3.5 active
`[████████░░] 8/10 current evidence gates complete`

Now: isolate the M13 `MX0_A04_CON012` completion boundary, then run Dev192 only
after the existing Vita3K process is closed.
Completed: campaign runtime-log records no longer call `sceIoSyncByFd` after
every append; durability is explicit at reset/startup, each 120-frame flight
checkpoint, fatal capture, and final flush. Campaign log-line capacity is
2048 bytes; M00 demo retains per-line synchronization and its 768-byte buffer.
Evidence: canonical host/sanitizer PASS; 174 tests PASS; original M00 and M01
host runtime cycles each PASS twice; ARM, SELF/VPK identity, diagnostics hashes,
and Vita3K installation PASS. Dev192 VPK SHA-256 is
`776f7fd028b666a489323be375524f2c87abd9595d4147cb603c7a2ee12e30a2`; installed
receipt: `build/vita3k-backups/A3.5-dev192-setup-20260924T011232556507Z/`.
The newly returned Dev190 persistent log reaches frame 7308: CON012 remains in
TALKING state at remark 1/2, speech is stopped, and the next-remark timer is
0.301 seconds. This narrows the reported freeze to the next conversation
completion/update, without proving that callback is the cause. Its flight bundle
is invalid: events and frames say Dev185 while summary says Dev190. The active
Vita3K process is still running and was not touched; Dev192 remains installed,
not launched. Next: after that process exits, capture the same route with Dev192
and a clean candidate-matched recorder bundle.
Blocker: runtime acceptance, NPC reload behavior, visible tread animation,
campaign lag, and the GPS-lock freeze remain unverified.

## Dev191: tracked-vehicle tread timing and Dev190 staging preservation

Renegade Vita - v3.5 active
`[████████░░] 8/10 current evidence gates complete`

Now: run the installed Dev191 campaign candidate through the M13 Ion Cannon event
with clean candidate-matched diagnostics.
Completed: corrected `TrackedVehicleClass::Render` to pass UV displacement as
distance-per-second, matching `LinearOffsetTextureMapperClass`'s milliseconds
integration; suppresses the initial origin-to-world delta and resets sampling
when the model changes. Made canonical staging preserve the already-accepted
Dev190 staged runtime changes, which the current source-patch list had omitted.
Evidence: 2 tread unit-contract tests pass; canonical host/sanitizer and 173-test
suite pass; original M00/M01 host runtime passes; ARM, SELF/VPK identity, package
hashes, and Vita3K installation pass. Dev191 VPK SHA-256 is
`4d1c39b3fa9da16fb9a352cb1fab28445e46c4e10944c3abbb10dff0b11ed4eb`; installed
receipt: `build/vita3k-backups/A3.5-dev191-setup-20260924T004113967576Z/`.
Dev190's user-run trace logged 37.9 average FPS at frame 7200 and rolling
p95/p99 of 51.8/121 ms; its 1596 ms maximum is startup frame 1 (1037 ms
simulation, 559 ms render). Later frame 6467 took 1322 ms (1309 ms simulation,
14 ms render), while frames 6760-6762 each took about 520 ms across
simulation/render. Near the reported dialogue, CON012 starts at frame 7168 while
CON011 remains active near completion; the runtime log stops mid-record shortly
after frame 7200. This is a conversation-overlap lead, not a proven freeze cause.
The associated flight bundle is mixed/corrupt and rejected.
NPC reload cadence is unverified; no reload behavior was changed. Dev191 is
installed but not launched, so tread animation and all runtime behavior remain
unverified.
Next: capture clean Dev191 M13 telemetry around CON012 and inspect the full
mission transition if the event completes; use actor weapon/ammo/state records
to determine whether reload frequency is incorrect.
Blocker: Ion Cannon freeze cause, campaign lag, NPC reload behavior, visible
treads, and Vita3K runtime acceptance remain open.

## Dev189: canonical campaign effect integration and diagnostics

Renegade Vita - v3.5 active
`[████████░░] 8/10 current evidence gates complete`

Now: use the returned matching Dev189 log to identify the next M13/M01 test
window; Dev189 was run by the user and transitioned from M13 into M01.
Completed: Dev189 canonical host/sanitizer, original M00/M01 host-runtime
scenarios, focused contracts, ARM compile/link, SELF/VPK closure, candidate
identity, and diagnostics packaging pass. The explosion recycler is now a
registered source patch rather than staging-only drift. Mesh/draw-end timer
calls sample 1/16; counts remain exact. Flight bundle validation rejects mixed
candidate IDs, malformed data, count mismatches, and non-monotonic frames.
Evidence: VPK SHA-256
`7ab645f0c33a748b98747fa4c1c187bb8a596fd1bd3de661c0a84fa4a5fbae53`; ELF
SHA-256 `241a61ba5e4d50fffca8fcaf38220712761d7a2c43c9ef11d120c93fcdd45f3e`;
200 ordered patches with registry SHA-256
`4ccdf71ded259d948d6029f73a9603d44858662887df53cab8187653d05e7beb`. Vita3K
setup receipt: `build/vita3k-backups/A3.5-dev189-setup-20260923T230006509772Z/`;
installed eboot hash matches packaged SELF and retail data is unchanged.
The shared title-scoped installer is now called by both canonical and packaged
fast build scripts after artifact hash verification, with launch kept separate.
No measured FPS/A-V improvement or NPC fix is claimed. Dev189 is not launched,
and native performance acceptance is pending.
Next: use the Dev189 flight recorder and validator on the same fixed M13 route,
then compare sampled mesh cost, frame percentiles, stalls, actor state, and
events with a valid matching baseline. Blocker: Dev186 sidecars are corrupt;
there is no clean post-change runtime capture.

## Dev188: canonical explosion recycler and sampled hot-path timing

Renegade Vita - v3.5 active
`[████████░░] 8/10 current evidence gates complete`

Now: collect a clean Dev188 M13 flight bundle and compare it with Dev186; then
trace the stationary rocket soldier to its action/animation owner.
Completed: canonical staging exposed that the Dev183 timed explosion recycler
was only present in the generated tracked tree, not as an upstream patch. Added
the zero-fuzz source patch and shutdown include. High-frequency Vita timing now
samples one of every 16 mesh and draw-end submissions while retaining exact
submission counts. Added validation for corrupt/mixed campaign flight bundles.
Evidence: canonical host and sanitizer suites passed; full 171-test suite and
focused 28 tests passed; ARM, SELF/VPK, identity, diagnostics bundle, and 200
patches passed. VPK SHA-256
`7dd9b959529e050f3d8b1b62930447867e874dcfa3252ce2f2caad64efc1978a`; ELF
SHA-256 `dc8a26aa6c933c20d44f38bd8ec386b2106e35a537bb4c20d9755bd8d4663e5b`.
Dev188 is not installed or run. No FPS, NPC, A/V, gameplay, or hardware
improvement is accepted.
Next: gather a fixed-route M13 flight bundle and validate it before profile
analysis. Blocker: available Dev186 sidecars are corrupt; no valid post-change
runtime capture exists.

## Dev187: NaN HUD freeze guard and prefixed tread discovery

Renegade Vita - v3.5 active
`[████████░░] 8/10 current evidence gates complete`

Now: Dev187 is installed in Vita3K; the same M13 route needs a runtime A/B.
Completed: Dev186 runtime evidence ended at frame 3720 while repeatedly
reporting valid engineers in the actor registry and a stationary rocket actor,
but the HUD target-box logger emitted repeated `(-nan,-nan)` projections.
That invalid geometry was allowed into the Vita 2D stream. Dev187 rejects
invalid projected target boxes before submission and records an empty box.
Tread recognition now scans the full W3D name for prefixed `TRACKL/TRACKR` and
`TREADL/TREADR` variants in addition to the original dotted/direct forms.
Evidence: M13 contracts PASS; 158 focused fast tests PASS; ARM/SELF/VPK
identity PASS; installed to Vita3K receipt
`build/vita3k-backups/A3.5-dev187-setup-20260923T210229441926Z/setup-receipt.json`.
VPK `bc9e9b0b4c6e3eab933a4a3ff5c1b755f2a2272ec36f5fa798c102d9e40d8664`;
ELF `c5b5967f5ab054d9eae0990afa61f2bfec294536eba6db1a97c5b4c07f47e8b7`.
No launch, visual, performance, A/V, mission, or physical acceptance is
claimed until the candidate is run. Next: capture whether the freeze and NaN
stream disappear and whether tank mapper counts become nonzero.

## Dev186: track mapping and render-state burst reduction

Renegade Vita - v3.5 active
`[████████░░] 8/10 current evidence gates complete`

Now: Dev186 is installed in Vita3K; runtime comparison is pending.
Completed: Dev185 flight evidence isolated three pressure points: M13
simulation spikes up to 1.90 s, render spikes up to 0.53 s, and M01 frame 1
at 6.34 s total (5.36 s simulation). The tracked-vehicle matcher rejected
direct no-dot track mesh names, leaving tread UV animation detached. The Vita
DX8 boundary also re-issued identical texture-matrix state on every mapper
application. Dev186 accepts direct track names, caches identical
texture-transform state at the Vita boundary, and reduces full-port cinematic
command batches to 4 ms or 2 commands before yielding so audio/simulation can
progress between authored bursts. No mission commands, AI, objectives, or
progression are skipped.
Evidence: focused contracts PASS (including new direct-track and transform
cache assertions); ARM compile/link PASS; SELF/VPK identity PASS; VPK installed
to Vita3K with receipt
`build/vita3k-backups/A3.5-dev186-setup-20260923T204812077071Z/setup-receipt.json`.
VPK `a4b8c225e5e5d771ec25340721e897c25a89f09b8ed39de207036ef10c79fd14`;
ELF `50a574eb5dffe42df43f6e04955b015dc42efc1253623d416f3b62d7570a7d24`.
No Vita3K launch, visual result, audio/video acceptance, M13/M01 gameplay
acceptance, or physical acceptance is claimed yet. Next: run the fixed
diagnostic route and compare slow-frame, actor, tread, and transition evidence
against Dev185. Blocker: runtime evidence pending.

## Dev185: retained cinematic/effect physics models

Renegade Vita - v3.5 active
`[████████░░] 8/10 current evidence gates complete`

Now: run installed `A3.5-dev185` through M13 ambush, tiberium field, Nod-base
explosions, Ion beacon, mission transition, and the M01 beach plane/vehicle
opening; compare slow-frame clusters and audio/video drift against Dev184.
Completed: Dev184 runtime evidence removed the rocket-soldier death freeze but
still showed severe mission-blocking stalls. Logs proved `PhysClass::Set_Model_By_Name`
spent about 2.57 s creating `X0F_AG_EFFECTS` from `X0F_Harvester.txt` and
about 2.85 s creating `X0D_AG_Explode` from `X0D_A10_Crash.txt` during live
M13 cinematic commands. The flight recorder also showed M01 frame 1 at 6.16 s
total, including 5.21 s simulation and 0.94 s render, matching the beach
plane/vehicle freeze report. Dev185 keeps Dev184's animation completion guard,
restores retained preparation narrowly for scripted cinematic/effect aggregate
models, allows duplicate retained slots, and consumes retained objects only from
`PhysClass::Set_Model_By_Name`. Bullets and surface effects remain fresh
runtime objects; objectives, mission commands, AI, and progression are not
forced or skipped.
Evidence: M13/M01 cinematic preparation assertions PASS by direct execution;
animation action completion contract PASS; development checkpoint PASS;
campaign profile defaults PASS; `git diff --check` PASS; focused fast contracts
PASS (158 tests); DDS tga-alias executable contract PASS; fast ARM/SELF/VPK
package PASS. VPK
`0d543e932c395dd3443e57bef66f1b89d8d0dd2d91bc251d4cf08a31c509bd32`; ELF
`01826b634a527d945256513d71285a7672c76cbbbc8b1c0ca403e4e023e0246c`.
Dev185 is installed into Vita3K `RNEGA3101` with receipt
`build/vita3k-backups/A3.5-dev185-setup-20260923T202342685785Z/setup-receipt.json`;
installed `eboot.bin`
`cd1db8997aff5ba43f16ecdd35615002f29124322328e2496847a9a685484639` and
`param.sfo`
`7a49192925619ec651c8a5365bd52f73a1d7b2bd2d10ee96f3bbf3ba7a8390e7`.
No Vita3K launch, visual result, M13 performance acceptance, M01 freeze fix,
campaign progression, or physical acceptance is claimed. Next: verify that
Dev184's multi-second `Set_Model_By_Name` stalls disappear and whether any
remaining lag is render submission, explosion/effect update, or audio-clock
behavior. Blocker: runtime evidence pending.

## Dev183: explosion recycler and campaign cinematic budgeting

Renegade Vita - v3.5 active
`[████████░░] 8/10 current evidence gates complete`

Now: run installed `A3.5-dev183` through M13 ambush, tiberium field, Nod-base
explosions, ion beacon blast, transition to M01, and the M01 beach/ladder route;
compare slow-frame clusters and A/V drift against Dev182.
Completed: Dev182 runtime evidence proved the unsafe prepared-object cache was
gone (`prepared render object: consumed` count 0), but user testing still found
unacceptable explosion-heavy lag, audio/video desync, ion-cannon audio leading
the visual, and an M01 beach freeze. Dev183 keeps Dev182's warm-only cinematic
object handling and adds two broader fixes. First, `ExplosionManager` now routes
animated timed-decoration explosion visuals through the original
`EffectRecyclerClass`, resets that recycler at combat shutdown, and mission
preparation pre-seeds two recyclable render objects per listed M13/M01 explosion
definition. Second, Vita full-port campaign `Test_Cinematic` batches for
X00/MX0/X0/X1/XG control files now yield after a bounded command budget so one
timestamp cannot execute seconds of object/effect creation while audio advances.
No mission commands are skipped, no objectives are forced, and demo mode is not
changed.
Evidence: Dev182 recorder showed M13 slow frames around explosion/cinematic
streams up to 3.97 s and M01 first-frame/intro stalls up to 5.8 s / 699 ms.
Dev183 validation: development checkpoint PASS; campaign profile defaults PASS;
M13/M01 preparation module returned clean; `git diff --check` PASS; focused fast
contracts PASS (156 tests); DDS tga-alias executable contract PASS; fast
ARM/SELF/VPK package PASS. VPK
`10517bba9e54b6e328756961930e71d135e5c85a80b1e91a296f91a9eb820bf5`; ELF
`22b6abf3ef3855c42491537298a521fdc97b012628b0a2336c33faceee45bfc8`.
Dev183 is installed into Vita3K `RNEGA3101` with receipt
`build/vita3k-backups/A3.5-dev183-setup-20260923T194102716860Z/setup-receipt.json`;
installed `eboot.bin`
`5a34eb1291f3f1af4ae0b5c500ff1cca15b24e268f992c758e433feed67a23de` and
`param.sfo`
`0ab756e88c1937f1c34fb8f6cc9dccfdf945279436ed1f7e1fe3f16145bd359e`.
No Vita3K launch, visual result, M13 A/V fix, M01 freeze fix, campaign
progression, or physical acceptance is claimed. Next: user or bounded emulator
route should verify whether M13 ambush/Ion and M01 beach slow-frame clusters
drop and whether the next freeze still reproduces. Blocker: runtime evidence
pending.

## Dev182: warm-only volatile campaign effects

Renegade Vita - v3.5 active
`[████████░░] 8/10 current evidence gates complete`

Now: run installed `A3.5-dev182` through M13 ambush/Ion-beacon and M01 beach
ladder/plane route, comparing actor persistence, audio drift, and slow-frame
clusters against Dev181.
Completed: Dev181 runtime evidence showed the retained live render-object cache
being consumed by original cinematic/effect paths (`vxag_nod_heli`,
`X1c_AG_xplosion`, `VxAG_X1Borca`, `X0Z_Orca01_Traj`,
`X0Z_Orca02_Traj`, `X0Z_Effects`) while the user reported disappearing
engineers, stale rocket soldier behavior, M13 ambush drift, and an M01 ladder
freeze. Dev182 keeps loading-time preparation for M13/M01 models but makes it
warm-only: created render objects are immediately released after the asset
manager/prototype path is touched. The Vita-only `Take_Prepared_Render_Obj`
injections were removed from `PhysClass::Set_Model_By_Name`, bullets, and
surface emitters, so volatile cinematic objects, missiles, trails, explosions,
and particle emitters are fresh original objects at runtime instead of aged
cached instances. Mission scripts and completion logic are unchanged.
Evidence: Dev181 recorder parse identified M13 frame 8328 at 3055.83 ms
(2841.88 ms simulation) and M01 frame 1 at 6089.91 ms, plus live prepared
object consumption during scripted real-object creation. Dev182 validation:
focused M13/M01 preparation contract PASS by direct execution (15 tests);
campaign profile defaults PASS; development checkpoint PASS; Win32 time compat
PASS; `git diff --check` PASS; focused fast contracts PASS (156 tests);
DDS tga-alias executable contract PASS; fast ARM/SELF/VPK package PASS. VPK
`f278beb9cc51c4ed12dd71487ddd72dc90b512362d299118a55b1c254be81005`; ELF
`3b3542131acd629a031f7bf55e18b686e3be2d7d5557bde3aa7f11876b3be037`.
Dev182 is installed into Vita3K `RNEGA3101` with receipt
`build/vita3k-backups/A3.5-dev182-setup-20260923T191816007832Z/setup-receipt.json`;
installed `eboot.bin`
`c176368ea894accae38fa9ad61d4140bad95e7e8bd9da46e70c28d4d604975cc` and
`param.sfo`
`8693c66e7d2ffe96805ba7142782a77e49512244332a69e8013328bc9e6d33d8`.
No Vita3K launch, visual result, M13 audio-sync fix, M13 actor behavior fix,
M01 freeze fix, campaign progression, or physical acceptance is claimed.
Next: launch the installed candidate and inspect the existing flight recorder
sidecars for changed M13 ambush/Ion and M01 ladder/plane behavior. Blocker:
runtime evidence pending.

## Dev181: shared effect/projectile cache and fast build path

Renegade Vita - v3.5 active
`[██████░░░░] 6/10 current evidence gates complete`

Now: run installed `A3.5-dev181` through the M13 ambush/Ion-beacon and M01
beach-plane route, comparing first-use effect/projectile stalls against Dev179.
Completed: Dev181 keeps Dev180's deterministic Win32 FILETIME conversion and
extends M13/M01 preparation so all listed cinematic/effect/projectile models
are retained in the prepared render-object cache. `surfaceeffects.cpp` and
`bullet.cpp` now consume a retained prepared render object before falling back
to original `WW3DAssetManager::Create_Render_Obj`, targeting the shared rocket,
trail, particle, explosion, and aircraft first-use stall path reported by
Dev179. Fast candidate tests were repaired to match the current campaign
runtime ABI, and the fast builder now checks the same six-argument runtime
symbol as the canonical builder.
Evidence: deterministic staging PASS with 199 ordered patches and registry
`89c294fd10546ad24490b89dd3a41db012116ca1cd966168d82f020160490a3a`;
`tools/test_win32_time_compat.py` PASS; campaign profile defaults PASS;
development checkpoint PASS; M13/M01 cinematic preparation PASS; `git diff
--check` PASS; focused fast contracts PASS (156 tests); DDS tga-alias executable
contract PASS; fast ARM/SELF/VPK package PASS. VPK
`8376405fd47ec8a18d3664e59723574c51bea71481a46595037bda8e5ec43885`; ELF
`2b5f3862b9e2afe76d20988a4a22efba1e0e6a83ee930cfa52e9274043348032`.
Dev181 is installed into Vita3K `RNEGA3101` with receipt
`build/vita3k-backups/A3.5-dev181-setup-20260923T185035462716Z/setup-receipt.json`;
installed `eboot.bin`
`2e954334044ef622d8a1dad11df61816e7b03de5b69595dd931236d03185471f` and
`param.sfo`
`9d973dffe593682229455a090c94cfc3e0c71e2962bff1db703512a0868f81ab`.
No Vita3K launch, visual result, route completion, audio-sync fix, campaign
progression, or physical acceptance is claimed. Compile note: the stable fast
build tree is now active; this first staged-identity build still only hit ccache
373/3371 times (11.06%), but avoids the timestamped-dir rebuild pattern for
subsequent iterations. Next: launch OpenGL Vita3K or accept user runtime
evidence, then compare recorder sidecars around M13 rockets/Ion and M01 beach
plane. Blocker: runtime evidence pending.

## Dev179: campaign flight recorder

Renegade Vita - v3.5 active
`[████░░░░░░] 4/10 current evidence gates complete`

Now: run `A3.5-dev179` through the next M13/M01 failure and collect the
recorder sidecar artifacts instead of adding another one-off logging build.
Completed: `A3.5-dev178` built cleanly as a superseded prep/timing candidate.
Dev179 adds a bounded recorder sidecar that captures frame timing, render
closure, renderer counters, backend memory samples, audio runtime state,
mission-progress/dialogue/objective transitions, file-factory resource
snapshots, slow-frame events, and a runtime-log tail into
`campaign-flight-*` artifacts under the configured capture root. The harness is
hooked through the existing Vita log path, interactive campaign loop, resource
checkpoint, clean-exit, fatal-snapshot, and shutdown paths. `A3.5-dev179`
build/package completed successfully without deployment.
Evidence: Dev178 host/ARM/package/diagnostics PASS; Dev179 source-contract
test functions PASS by direct execution because pytest is unavailable in this
WSL Python; `python3 -m tools.test_development_checkpoint` PASS;
`python3 -m tools.test_campaign_profile_defaults` PASS; focused M13/M01
preparation tests PASS; `git diff --check` PASS; deterministic staging PASS
with patch inventory `bf39b83e11ec1361f346abedd7a56a9818fa042b0180fdbfd686754672d2f65c`;
full `A3.5-dev179` ARM/VPK build PASS. VPK
`25e7aefc1ef00f7741715c0f6f675b093eb88405c8efef99b8231ef403fbc59a`;
diagnostics ZIP
`83b58a97466721f3161d2a2f527ac7333ce95855a6ce2659955c3ef2eb26f6d1`.
Artifacts are in
`<managed-dist>/`; runtime log is
expected at `ux0:data/renegade/user/logs/a35-dev179-runtime.log`. Recorder
outputs are `campaign-flight-events.jsonl`, `campaign-flight-frames.csv`,
`campaign-flight-summary.json`, and `campaign-flight-log-tail.txt` under the
configured capture root. Dev179 is installed into Vita3K `RNEGA3101` with
receipt
`build/vita3k-backups/A3.5-dev179-setup-20260923T174505585316Z/setup-receipt.json`;
installed `eboot.bin`
`c04b28780726e0b1ac6a8557471d0bc9de7a2a6b53f0152393dc37252fc386e9` and
`param.sfo`
`d2b0fbf4fc9505b5b58f81ec467e17b9fc51b9b7717ba21f5421c94fb14998ac` match the
VPK payload.
No Vita3K launch, hardware launch, visual correctness, campaign progression,
or physical acceptance is claimed. Next: launch only when requested and use
the recorder bundle to isolate the M13 ambush/Ion-beacon and M01 beach freeze
without rebuilding for missing diagnostics. Blocker: runtime evidence pending.

## Dev177: restore full-port campaign profile

Renegade Vita - v3.5 active
`[░░░░░░░░░░] 0/10 release acceptance gates complete`

Now: run the installed Vita3K `A3.5-dev177` candidate from the Campaign menu
path and verify campaign remains selectable before resuming the M13 hidden-base
route.
Completed: full-port/campaign is restored as the default profile in CMake and
both build wrappers; the M00 demo profile remains available only by explicit
opt-in. The replacement `A3.5-dev177` package was built from a fresh full-port
build directory, copied to managed dist, and installed over Vita3K `RNEGA3101`
after backing up the previous dev176 eboot and param.sfo.
Evidence: `python3 -m tools.test_campaign_profile_defaults` PASS;
`python3 -m tools.test_script_provider_contract` PASS; selected original
frontend contract tests PASS; `git diff --check` PASS before package. ARM
package PASS. CMakeCache records `RENEGADE_VITA_M00_DEMO:BOOL=0`; build.ninja
generated dialog templates with `--campaign-dialogs`; ELF strings contain
`A3.5-dev177` and `FULL-PORT-DEVELOPMENT`; packaged param.sfo says
`Renegade Vita A3.5-dev177` / `RNEGA3101`. VPK
`8c344fb31496e0f0742c9088ae2301ab50ead1cf109f7da48567384406f6faba`;
ELF `9310788a7ff81191ff15b683ff031095db3321aa0e39da65ef0cef3793bd3555`;
installed Vita3K eboot
`a6e7068885f0f7a40f4e496bd9b71286a3811c6980e8955de72a5d4b2748131c`;
install receipt
`build/vita3k-backups/A3.5-dev177-20260923T113422/install-receipt.txt`.
No Vita3K launch, Campaign menu selection, M13 objective completion,
transition, save/load, visual, performance, audio-sync, or physical acceptance
is claimed. Next: launch dev177 and verify Campaign selection reaches the
normal full-port path, then continue M13 runtime evidence. Blocker: runtime
evidence is pending.

## Dev176: M13 MX0 script runtime link

Renegade Vita - v3.5 active
`[░░░░░░░░░░] 0/10 release acceptance gates complete`

Now: run the installed Vita3K `A3.5-dev176` candidate through the hidden Nod
base / rocket launcher / vehicle-kill / ion beacon finale route and check the
original `MX0_Area4_Controller_DLS` flow.
Completed: the Vita target now links original `MissionX0.cpp`, `Test_DLS.cpp`,
and `Mission01.cpp` together; the script-call default bridge covers the
legacy arities required by those script units; the Vita frontend boundary no
longer duplicates `ScoreScreenGameModeClass::Save_Stats()` now that the
original score screen is linked. `A3.5-dev176` was packaged and installed over
the Vita3K `RNEGA3101` title slot after backing up the prior installed eboot
and param.sfo.
Evidence: `python3 -m tools.test_script_provider_contract` PASS;
`git diff --check` PASS; ARM package PASS. The linked ELF contains runtime
script names and registrants for `MX0_Area4_Controller_DLS`,
`MX0_Area4_Zone_DLS`, `MX0_Vehicle_DLS`, `MX0_GDI_Soldier_DLS`,
`MX0_Obelisk_Weapon_DLS`, `MX0_Gun_Emplacement_DLS`,
`MX0_Nod_RocketSoldier_DLS`, `MX0_SAM_DLS`, and
`MX0_Plant_Ion_Beacon_DLS`. VPK
`a5cf72f639ff609e0bbcc052c4ef5a889c591136884404a35b75a1597378e1b1`;
ELF `ce9a4f7396bee76dc17bc5fd928d8a6608bff2e0381ea2592966e4380e9e3d20`;
installed Vita3K eboot
`62b3ea7ed502ca1ce192404a64aebd06d7f486887788132dc6e2919c95af0df3`;
install receipt
`build/vita3k-backups/A3.5-dev176-20260923T111427/install-receipt.txt`.
No Vita3K launch, M13 objective completion, transition, save/load, visual,
performance, audio-sync, or physical acceptance is claimed. Next: launch the
installed candidate and verify the normal Area 4/finale event chain reaches
the ion beacon and mission success without forcing objectives. Blocker:
runtime route evidence is pending.

## Dev175: M13 Duncan ion beacon handoff

Renegade Vita - v3.5 active
`[░░░░░░░░░░] 0/10 release acceptance gates complete`

Now: run M13 through the hidden Nod base / rocket launcher / vehicle-kill route
and verify Duncan's original ion beacon handoff through gameplay logs.
Completed: `Mission01.cpp` now logs the original Duncan/GDI04 handoff chain and
adds a guarded delayed fallback that grants the original
`POW_IonCannonBeacon_Player` only if the authored animation-complete callback is
missed. This preserves the original conversation and normal callback as the
primary path and does not auto-complete objectives or advance the mission.
Evidence: development checkpoint PASS; mission conversation diagnostics
contract PASS; M13 cinematic preparation PASS; deterministic staging PASS with
198 patches and registry
`2f6db3a5593a373a7f1992ed8d68f4116dbbd43a3a826a99972d49d107619c24`; full
`A3.5-dev175` build/package PASS. VPK
`11b26fdd8bb80cd40de7c0701b2a1303912951b84f72011dd880fb7289dae205`; ELF
`e160bd63e12cca60713fbd9656ac203e2ac22f54ae89eabe5f1b69b928e2fc29`;
diagnostics ZIP
`142c8e11b94c83cc70b8c06d34108168e74a245b8c86a64507c2ac2b676cc09b`.
No Vita3K route proof, physical run, visual correctness, objective completion,
transition, save/load, or campaign acceptance is claimed. Next: run the route
and check for `A4 M01 Duncan: beacon handoff reason=animation-complete` or
`animation-timeout`, then verify the ion cannon beacon can be used to complete
M13 normally. Blocker: runtime evidence is pending.

## Dev169: M13 render fast path and actor snapshots

Renegade Vita - v3.5 active
`[░░░░░░░░░░] 0/10 release acceptance gates complete`

Now: run the packaged dev169 candidate through the launch-proof M13 route and
compare material counters, weapon-view log volume, actor snapshots, and timing
windows against dev168's preserved freeze evidence. Completed: an unlit
constant-material renderer fast path is implemented behind original-equivalence
host checks; M13-only actor-neighborhood snapshots now log nearby
soldiers/vehicles, definitions, positions, velocity, action state, human state,
health, and cinematic-freeze status; weapon-view fire/idle diagnostic spam is
bounded. Evidence: development checkpoint PASS; mission conversation
diagnostics contract PASS; material-cache host equivalence PASS; full
`A3.5-dev169` campaign-profile build/package PASS; VPK
`042c1f7a67f6cfbb1764520f31162e8bdda3d290951dea08e1ad9cd7e7e3afc4`; ELF
`4e20eb40c5c58abd7a8d1e9e17e1189159d2e15ff22471deb4146a9eac761a80`;
diagnostics ZIP
`1d675da9786ca3eaf414272cb7c7e9b148c4e30b7ccbef7f55f559e48dc0e4b1`.
No Vita3K run, physical run, visual correctness, M13 A/V sync, stuck
rocket-soldier, tiberium-field freeze, objective, death/reload, transition, or
campaign acceptance is claimed. Next: run M13 and inspect `A4 M13 actor
snapshot`, `A4 M13 actor nearby`, material cache hits/evaluations, and timing
windows around first rocket launch, ambush initiation, and the last pre-freeze
frame. Blocker: runtime evidence is pending.

## Dev168: M13 runtime object/load summary

Renegade Vita - v3.5 active
`[░░░░░░░░░░] 0/10 release acceptance gates complete`

Now: use the next M13 runtime run to compare original mission object load
state, scripted observers, cinematic object creation and post-think/script
timing before changing more behavior. Completed: `A30_Vita_Log_Reset()` now
preserves append-mode persistent runtime logging; `dev168-m13-loader-summary`
adds campaign-profile diagnostics at `GameObjManager::Load`, selected M13
cinematic object/model operations, and selected X00_Intro real-object creation.
Evidence: deterministic staging PASS with 196 patches and registry
`3eac24d0025e9fbfacb07483543e2f7d22113fcc461b0b0dee00ce8e2b73a3a1`;
focused runtime-log, mesh-batch, development-checkpoint and M13 preparation
tests PASS; `git diff --check` PASS; no staging `.rej/.orig` debris. Default
canonical package `A3.5-dev110` PASS, VPK
`88c291ee464585c777f2ef08cddb49840cb06665ae74123b7d79a706f3e303f4`.
Full-port campaign-profile build in `build/vita-dev135-campaign` with
`RENEGADE_VITA_M00_DEMO=0` and title `RNEGC3101` PASS, VPK
`fff51c9d26fa63b0cfbf9e5717523d7c109403455e839ae803a89c50c2c86181`.
No Vita3K launch, physical launch, visual correctness, audio sync, M13
objective, death/reload, transition, performance or campaign acceptance is
claimed.
Next: run the launch-proof M13 route and compare `A4 mission object summary`,
`A4 mission object sample`, `A4 M13 cinematic object create/model`, real-object
creation and existing script/post-think timing against the M13 inventory.
Blocker: runtime evidence is still pending.

## Dev167: M13 object class count inventory

Renegade Vita - v3.5 active
`[░░░░░░░░░░] 0/10 release acceptance gates complete`

Now: turn M13 SaveLoad ownership into class-count evidence for mission-critical
objects before more runtime guessing. Completed:
`tools/renegade_cinematic_dependency_scan.py` now records
`persist_factory_chunk_counts` per `.ldd/.lsd` file. The generated
`build/dev167-m13-mission-inventory.json` reports M13 dynamic counts including
117 `DecorationPhysClass`, 13 `HumanPhysClass`, 8 `Phys3Class`, 2
`WheeledVehicleClass`, 3 `TrackedVehicleClass`, 8 `PowerUpGameObj`, 111
`SimpleGameObj`, 13 `SoldierGameObj`, 11 `VehicleGameObj`, 16
`ScriptZoneGameObj`, and 12 `SoldierObserverClass`; static counts include 421
`StaticPhysClass`, 42 `LightClass`/`LightPhysClass`, 16 `WaypathClass`, 66
`WaypointClass`, 8 `Sound3DClass`, and 4 `SoundPseudo3DClass`.
Evidence: `python3 -m tools.test_development_checkpoint` PASS; direct
execution of all functions in `tools/test_vita_m13_cinematic_preparation.py`
PASS; mission inventory generation and JSON validation PASS. No ARM, Vita3K,
physical, visual, performance, A/V-sync, script-sequence, objective,
death/reload, or campaign acceptance is claimed.
Next: add bounded object-instance/runtime inventory for those M13 classes,
including object IDs, presets/scripts/timers where available, and compare intro
start, ambush initiation, Havoc death and cleanup state.
Blocker: specific object payload fields, old-pointer fixups, observer internals,
script timer values, DDB preset transitive references and W3D internals are not
decoded yet.

## Dev166: M13 SaveLoad ownership inventory

Renegade Vita - v3.5 active
`[░░░░░░░░░░] 0/10 release acceptance gates complete`

Now: use source-owned SaveLoad/factory ownership to target M13 script/object
correctness and performance fixes instead of treating `.ldd/.lsd` as opaque
hex. Completed: `tools/renegade_cinematic_dependency_scan.py` now evaluates
checked-out chunk-ID enum sources, scans registered `SimplePersistFactoryClass`
owners, and annotates M13 binary chunk inventories with original subsystem and
persist-factory names while remaining metadata-only. The generated
`build/dev166-m13-mission-inventory.json` resolves 191 source chunk symbols and
127 persist factories. `m13.ldd` top-level chunks now resolve to
`CHUNKID_LEVEL_INFO` and `CHUNKID_LEVEL_DATA`, with common dynamic owners such
as Combat, dynamic WWPhys, dynamic audio, ConversationMgr, MapMgr,
EncyclopediaMgr, Soldier/Vehicle/Simple/PowerUp/ScriptZone objects, observer
objects, and WW3D render objects. `m13.lsd` top-level chunks resolve to
static WWPhys data, static WWPhys objects, static audio, BackgroundMgr, MapMgr,
and WeatherMgr.
Evidence: `python3 -m tools.test_development_checkpoint` PASS; direct
execution of all functions in `tools/test_vita_m13_cinematic_preparation.py`
PASS; mission inventory generation and JSON validation PASS. `pytest` is not
installed in this WSL Python, so the focused pytest-style file was executed
directly. No ARM, Vita3K, physical, visual, performance, A/V-sync, objective,
death/reload, or campaign acceptance is claimed.
Next: add bounded object-semantic/runtime inventory for the resolved M13
critical owners at intro start, ambush, death/reload and cleanup so the next
runtime fix addresses the actual missing/stale script and cinematic state.
Blocker: object payload fields, pointer fixups, script observer state, DDB
preset transitive references and W3D internals are still not decoded.

## Dev165: M13 mission inventory tooling before another runtime loop

Renegade Vita - v3.5 active
`[░░░░░░░░░░] 0/10 release acceptance gates complete`

Now: use mission-wide authored-data inventory to drive M13 and then campaign
mission fixes instead of one-off hitch guessing. Completed:
`tools/renegade_cinematic_dependency_scan.py` now inventories a mission MIX
without exporting retail payloads, parses every M13 cinematic `.txt`, compares
`x00_intro.txt` dependencies against runtime prep arrays, and records static
source coverage for referenced script names. The first M13 inventory found 137
archive entries, 22 text scripts, 760 parsed command records, 53 cinematic
models, 27 real-object presets, 92 animation names, 5 audio cues and 15 script
classes; all 15 data-referenced script class names have matching source
registrations. A broad runtime prep experiment was rejected after Sony ELF
conversion failed with a 3936-byte segment overlap, so Dev165 keeps the prior
packageable narrow runtime prep and records the remaining intro prep gaps:
15 models, 36 animations, and 16 real-object presets. Follow-up chunk
inventory now records `m13.ldd` at 4,490 chunk headers with top-level
`0x3c51c460`/`0x3c51c461` and `M13.lsd` named by level-info microchunk 1;
`m13.lsd` has 19,316 chunk headers and six top-level save subsystems.
Evidence: `build/dev165-m13-mission-inventory.json`,
`build/dev165-m13-cinematic-dependencies.json`, and
`reports/DEV165_M13_MISSION_INVENTORY.md`. ARM/package evidence:
ELF `51f768c9fe4e45cafc329df149833271657732db347f85f7e6decaf859178594`,
SELF `e10b7b56606a839933e18710a8b1c85bf3021c1fc00cd49093ab1e5f0be07ed8`,
VPK `b31e23bd707eb7ce3f4d5293e54c9596241a1a29e66d383cf6ed531a661f38d2`.
No Vita3K, physical, performance, visual, A/V-sync, or campaign acceptance is
claimed.
Next: add binary LDD/LSD/DDB and W3D transitive inventory, then use those
results to drive M13 runtime preparation and mission gates before a broad
runtime run.
Blocker: binary mission object semantics, DDB preset transitive references, and
W3D internals are not inventoried yet.

## Dev160 tooling: Vita3K runner now rejects emulator-only launches

Renegade Vita - v3.5 active
`[░░░░░░░░░░] 0/10 release acceptance gates complete`

Now: resume renderer/scene and simulation-spike work using only launch-proven
Vita3K evidence. Completed: `tools/run_vita3k_demo_windows.ps1` now records the
candidate runtime-log path and requires a changed runtime log containing the
candidate label before a run can remain `TIMEOUT_UNASSESSED` or exited
unassessed. Missing, unchanged, or wrong-candidate logs become
`TITLE_NOT_LAUNCHED` with exit code 2, so opening Vita3K alone cannot be
mistaken for running Renegade.
Evidence: focused launch-proof test, development checkpoint tests, and Windows
PowerShell parser check pass. No ARM build, Vita3K gameplay run, physical
evidence, or performance acceptance is claimed for this tooling-only change.
Next: run the next M13 candidate through the launch-proof runner and continue
measured render/scene traversal plus frame-703 simulation spike isolation.
Blocker: route-level cinematic pacing remains far below 60 FPS.

## Dev159: persistent runtime-log handles reduce console flood; performance still failed

Renegade Vita - v3.5 active
`[░░░░░░░░░░] 0/10 release acceptance gates complete`

Now: target measured render/scene and residual simulation spikes in the M13
intro rather than repeating title-launch or logging guesses. Completed: both
runtime-log paths now retain their file handles after first open while syncing
completed records; the invalid custom-VFS Vita3K package/autoboot path was
rejected, and the valid installed-title route was used instead. The temporary
default-VFS eboot mutation was restored to the prior Dev134 hash.
Evidence: asset-free ARM SELF/VPK, focused checkpoint tests, `git diff --check`,
and managed AppData `campaign-dev159-persistent-all-logs-m13-installedtitle-1`.
Runtime-log open records dropped from Dev158's 52 to 2; M13 reached frame 720
with avg FPS 15.266 and p50/p95/p99/max 68666/178292/397428/2028056 us. No
physical, visual, A/V-sync, script-sequence, or campaign acceptance.
Next: measured renderer/scene traversal and frame-703 simulation spike.
Blocker: route-level cinematic pacing remains far below 60 FPS.

## Dev157: fiery HLOD live create removed, route still failed

Renegade Vita - v3.5 active
`[░░░░░░░░░░] 0/10 release acceptance gates complete`

Now: target the renderer/audio pacing path directly instead of widening
one-off HLOD caches. Completed: M13 loading retains original `ag_fiery_ex06`
and later live slow-create records for that model disappear. This is only a
narrow 92 ms loading tradeoff; the M13 intro remains about 18-21 FPS in
Vita3K, frame 784 still costs 642.050 ms, and audio remains unaccepted.
Evidence: asset-free ARM SELF/VPK and managed AppData
`campaign-dev157-fiery-hlod-m13-1` Vita3K/OpenGL receipt/log. SELF
`de39b87f8e55c616891835db8f6f35013e93891ff18e3cbf80d4b89f48a4f714`.
No physical, visual, A/V-sync, script-sequence, or campaign acceptance.
Next: measured renderer/scene traversal and audio stream timing.
Blocker: route-level cinematic pacing remains far below 60 FPS.

## Dev156: M13 rocket aggregate live creates reduced

Renegade Vita - v3.5 active
`[░░░░░░░░░░] 0/10 release acceptance gates complete`

Now: identify the non-aggregate fiery-effect path and remaining simulation
owners. Completed: M13 loading retains original `ag_rocketl`; fresh live
clones take 81-162 us versus Dev155's roughly 101-151 ms creates. The
ineffective `ag_fiery_ex06` experiment was removed. Explosion live setup
remains 7.090 ms.
Evidence: matching asset-free ARM SELF/VPK and managed AppData
`campaign-dev156-final-m13-1` Vita3K/OpenGL receipt/log. Whole-route frame
percentiles did not improve; no A/V, physical or campaign acceptance.
Next: fiery-effect ownership and >400 ms simulation frames.
Blocker: overall cinematic pacing remains far below 60 FPS.

## Dev155: M13 explosion stall moved to loading; A/V still open

Renegade Vita - v3.5 active
`[░░░░░░░░░░] 0/10 release acceptance gates complete`

Now: isolate remaining ambush asset-create and simulation spikes, then
validate authored actor/camera/audio sequence. Completed: an untouched
`X00_AG_Explode` aggregate template is built once during M13 loading;
fresh original `Clone()` instances reduce the first live rocket `Set_Model`
from Dev154's 6.638 s to 9.016 ms in matching final-hash Vita3K evidence.
Full-port M00 direct entry reached 360 frames. The demo profile is unchanged.
Evidence: asset-free ARM SELF/VPK, 193-patch staging, parser tests,
`campaign-dev155-final-m13-1` and `campaign-dev155-final-m00-1` managed
AppData receipts. No physical or full-cinematic acceptance.
Next: remaining >500 ms ambush frames, A/V sync and memory high-water.
Blocker: overall cinematic frame pacing remains far below 60 FPS.

## Dev154 diagnostic: aggregate child creation, not attachment

Renegade Vita - v3.5 active
`[░░░░░░░░░░] 0/10 release acceptance gates complete`

Now: test a retained, assembled original WW3D template for M13 explosion
instances, preserving fresh per-use clones. Completed: original aggregate
`X00_AG_Explode` creates 91 children; child creation totals 6,634,366 us,
attachment 207 us, base 184 us. Class ID 25 did not establish prototype type;
the earlier HLOD-constructor assumption was wrong. Reject attachment-update
batching as a freeze fix.
Evidence: matching asset-free ARM SELF/VPK, 195-patch staging, managed AppData
`campaign-dev154-children-m13-1` Vita3K/OpenGL receipt/log. No physical or
accepted performance evidence. Next: retained-template A/B and M00 regression.
Blocker: live cinematic still freezes for multiple seconds.

## Dev153 diagnostic: M13 HLOD constructor owns repeated create cost

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 release acceptance gates complete`

Now: time original `HLodClass(const HLodDefClass&)` phases for
`X00_AG_Explode`; retain original instances and animation semantics.
Completed: WW3D asset-manager trace shows its prototype already present;
lookup 4 us, on-demand load 1 us, `proto->Create()` 6,122,860 us.
Class ID 25 is original HLOD. No nested child create exceeded the bounded
100 ms threshold. Pre-create/cache experiments remain rejected.
Evidence: asset-free ARM SELF/VPK, 192-patch staging, managed AppData
`campaign-dev153-assetdepth-m13-1` Vita3K/OpenGL receipt/log. No physical
acceptance or verified A/V fix.
Next: isolate constructor LOD/aggregate/bounds/LOD-factor phase, then fix
the confirmed algorithmic defect or amortize preparation without breaking
per-instance state. Blocker: live cinematic still freezes.

## Dev152 diagnostic: WW3D per-instance create owns M13 freeze

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 release acceptance gates complete`

Now: isolate recursive WW3D prototype creation versus on-demand child loads.
Completed: rejected Dev151 warmup removed. In matching Dev152 M13 run,
`PhysClass::Set_Model_By_Name("X00_AG_Explode")` spent 6,083,581 us in
`WW3DAssetManager::Create_Render_Obj`, 39 us installing the model into the
physics scene, and 1 us releasing the local reference. This explains why a
prior create/release prewarm did not remove the live cost.
Evidence: asset-free ARM SELF/VPK; 191-patch ordered staging; managed AppData
`campaign-dev152-physmodel-m13-1` Vita3K/OpenGL receipt/log. No physical
acceptance or A/V sync fix.
Next: bounded nested asset-manager timings, then a focused fix to the
confirmed repeated inner work. Blocker: live cinematic still freezes.

## Dev151 rejected: M13 WW3D pre-create does not remove live stall

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 release acceptance gates complete`

Now: remove the rejected preparation and time the original
`PhysClass::Set_Model_By_Name` inner calls. Completed: one M13-only
loading-phase `WW3DAssetManager::Create_Render_Obj("X00_AG_Explode")`
and release returned a valid object but cost 5.885 s. The same run's live
slot-19 Set_Model still cost 6.005 s. This is no performance gain, and the
candidate must not be retained as an optimization.
Evidence: asset-free ARM SELF/VPK, `campaign-dev151-modelprep-m13-1`
Vita3K/OpenGL receipt/log; unassessed watchdog, no physical evidence.
Next: split WW3D instance creation from `PhysClass::Set_Model` scene
installation, fix only the confirmed inner cost. Blocker: live cinematic
freeze and A/V desync remain unresolved.

## Dev150 diagnostic: M13 slot-19 model setup identified

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 release acceptance gates complete`

Now: prepare only the authored `X00_AG_Explode` WW3D model during M13 loading,
then A/B the first ambush rocket. Completed: original `Invisible_Object`
1500000007's timer dispatch invokes `Test_Cinematic` `Create_Object, 19`;
retail M13 data maps slot 19 to `X00_AG_Explode`. The isolated Dev150 run
measured object allocation at 377 us and original `Set_Model` at 6,166,481 us
within the 6,168,914 us script timer. No game behavior was bypassed.
Evidence: matching asset-free ARM SELF/VPK and managed AppData
`campaign-dev150-slot19-m13-1` Vita3K/OpenGL receipt/log. Timeouts are
unassessed and do not prove A/V sync, visual sequence, or physical performance.
Next: same-route loading-time WW3D preparation A/B, M00 regression, and
retain only a measured win. Blocker: live cinematic still freezes for about
six seconds at slot 19; audio desync and 60 FPS remain unresolved.

## Dev149 diagnostic: M13 ambush freeze isolated to one original object

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 release acceptance gates complete`

Now: trace object `1500000007` inside original `Post_Think`; do not claim a
performance fix. Completed: bounded, full-port-only scene/render, Combat Think,
and object timing. An isolated M13 Vita3K/OpenGL run captured a 6.778 s frame
at frame 633: 6.740 s simulation, 37.6 ms render. Original
`GameObjManager::Post_Think` consumed 6.701 s, of which one object callback
consumed 6.700 s; observer and script cleanup each took about 1 us.
Evidence: `campaign-dev149-postowner-m13-2` in managed AppData, matching
SELF SHA-256 `d4035771f2820779c6e33604fcd83d016287213ec433a43d6fcb8f59644ad482`;
189-patch staging inventory and ARM SELF/VPK build pass. Vita3K run timed out
unassessed; no physical evidence. Earlier Dev149 launch attempts with missing
package or unopened title are not runtime evidence. Demo profile logging is
unchanged.
Next: identify that object's definition and the slow inner callback/asset path,
fix it at its owner, and repeat the same M13 route plus M00 regression.
Blocker: root operation inside object `1500000007` is not yet identified;
ambush A/V sync and 60 FPS remain failed/unverified.

## Dev148 diagnostic: M13 cinematic stall and render cost

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 release acceptance gates complete`

Historical: Dev148's render-side hypothesis was superseded by Dev149's
simulation/object timing. Its diagnostic build was published explicitly
unaccepted; no cinematic clock or performance change was adopted.
Completed: isolated Vita3K M13 traces locate intermittent 0.9-1.3 s frames
inside original foreground `WW3D::Render` / `scene->Render`, across world-space
and dynamic objects; background, HUD, and final flush are not the slow phase.
The WW3D double-sync and camera-wall-clock experiments failed/reverted; the
latter disrupted authored actor sequencing. A loading-only M13 referenced-texture
prewarm moved 183 textures to loading, yet the isolated run still reached a
13.77 s worst frame by frame 480 (p50/p95/p99 100.5/275.9/389.2 ms), so it
was also rejected/reverted. Demo behavior remains unchanged.
Bounded in-memory mesh timing found 6.46 s across 10,382 submissions in
frames 361-480 but only 0.19 s across 25,450 indexed draw completions.
A repeated-color submission candidate still hit a 6.91 s frame by frame 720;
it was rejected/reverted. The diagnostic timer is full-port-only.
Evidence: ARM diagnostic SELF/VPK and isolated `campaign-dev148-textureprep-m13-1`
plus `campaign-dev148-{meshboundary,colorcache}-m13-1` Vita3K/OpenGL receipts
under managed AppData; runs timed out unassessed. No
physical Vita evidence or accepted performance win. Dev148 source commit
`ceef9c0` and its asset-free, explicitly unaccepted diagnostic VPK are
published; Dev147 remains the last performance checkpoint.
Next: distinguish scene traversal/material-state/backend costs in the long
frame with a bounded in-memory probe, then make one focused candidate.
Blocker: intermittent large original scene-render stalls still desynchronize
real-time audio from clamped cinematic/game time; root render cost unconfirmed.

## Dev145 active: original M13 intro camera restored in Vita3K

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 release acceptance gates complete`

Now: restore original player-death
dialog/restart ownership; do not use bare mission loads as progression proof.
Completed: full-port links original CinematicGameObj factory; diagnostic M13
creates retail `Generic_Cinematic`, takes camera control, hides HUD, shows
moving scripted viewpoints, then restores gameplay HUD/camera. M00 demo source
selection is unchanged. Vita3K sampled 11-14 FPS, so performance is open.
Evidence: `reports/DEV145_M13_CINEMATIC_FACTORY.md`, matching ARM/VPK hashes,
and isolated Vita3K log/captures; no physical Vita acceptance.
Next: original death/failure dialog resources and callback, targeted death/
restart/save test, then prerequisite-aware M13 mission checks.
Blocker: player death currently exits the direct runtime through a latch-only
observer instead of preserving original `cGod::Star_Killed` flow.

## Dev144 active: Score dialog fixed; M13 cinematic camera under investigation

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 release acceptance gates complete`

Now: isolate the original M13 intro camera-object/control failure; authored
letterbox and audio advance while the view remains static with HUD.
Completed: full-port Score dialog resource 239 and controls, four focused
tests, ARM provider validation, asset-free public VPK build. Diagnostic
Vita3K reached original Score then `R_L01.bik` Movie without the prior crash.
Evidence: `reports/DEV144_SCORE_DIALOG_AND_M13_INTRO.md` and matching
Vita3K capture/log bundles; no physical Vita verification.
Next: instrument camera host/HUD state at M13 intro start, fix the failing
original object/control boundary, then verify normal intro and Movie-to-M01.
Blocker: M13 cinematic camera is not visibly taking over; ordinary objectives
and full campaign continuity remain unverified.

## Dev142 active: original campaign intermission handoff candidate

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 release acceptance gates complete`

Now: full-port mission success dispatches original CampaignManager Score/Movie
flow and carries its original saved state into a rebuilt next-level session.
Completed: 19 focused tests and asset-free ARM ELF/SELF/VPK build; Dev141
Vita3K confirmed M13 first render and bounded movement. See
`reports/DEV142_CAMPAIGN_INTERMISSION.md`.
Evidence: Dev142 VPK SHA-256
`52927e6cf8f521ad025b2921343ddc2f0c678e88f2817a55eb8228694b24520e`.
Next: bounded diagnostic completion in Vita3K, then ordinary M13 objectives
and M01 continuity. Blocker: new intermission path has no runtime proof yet.

## Dev141 active: campaign Movie owner retained

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 release acceptance gates complete`

Now: original Movie mode survives full-port mission selection so the original
campaign intermission lookup can find it. Demo mode lifetime is unchanged.
Completed: 18 focused tests and full-port ARM ELF/SELF/VPK build. See
`reports/DEV141_MOVIE_MODE_LIFETIME.md`.
Evidence: asset-free Dev141 VPK SHA-256
`a59090105b74fb7c1d4c7e5bf16f2af558dcbbd547144f5e25c0b9565bb9bb8f`.
Next: Vita3K M13 startup retest, then original Combat-to-Score/Movie/M01
session handoff.
Blocker: completion is still consumed as direct-runtime exit; no normal
campaign transition evidence.

## Dev140 active: M01 direct-entry gameplay evidence

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 release acceptance gates complete`

Now: M01 can be launched through a build-gated, one-shot diagnostic request;
the public full-port build keeps that route off. M01 retains original lazy
texture loading instead of running M00's eager prewarm.
Completed: 18 focused checks, ARM ELF/SELF/VPK; diagnostic Vita3K M01 load,
first render, player movement, and pistol fire. See
`reports/DEV140_M01_DIRECT_ENTRY.md`.
Evidence: managed AppData `campaign-dev140-m01-diagnostic-trial-2/`; M01
objectives and normal transition remain unverified. The narrowed public M13
build has not passed a complete runtime retest after a transient preflight
archive failure.
Next: establish narrowed-build M13 startup, then implement the original
Combat -> Score -> Movie -> M01 session handoff.
Blocker: direct runtime still consumes mission completion as exit.

## Dev139 active: original score-screen owner

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 release acceptance gates complete`

Now: the full-port profile links original score capture/dialog callbacks;
the demo profile is unchanged. Dev138 independently reached M13 gameplay in
Vita3K with 357 registered scripts and 31 active script instances.
Completed: Dev139 ARM ELF/SELF/VPK and symbol inspection. See
`reports/DEV139_ORIGINAL_SCORE_OWNER.md`.
Evidence: Dev138 bounded M13 Vita3K runtime; Dev139 bounded Vita3K frontend
startup and M13 selection only, plus ARM build and matching published VPK.
Next: retain original campaign state across M13 completion and execute
Combat -> Score -> Movie -> M01 without double teardown, then test on Vita3K.
Blocker: direct runtime currently consumes completion as an exit event.

## Dev137 active: original M13 script family

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 release acceptance gates complete`

Now: original `MissionX0.cpp` is linked in the full-port profile. Its
`MX0_*` registrants are present in the ARM ELF; retail M13 references those
names. The demo profile keeps its prior script set.
Completed: deterministic zero-fuzz staging patch for nine MSVC callback
defaults, case-sensitive header alias, ARM ELF/SELF/VPK, and bounded Vita3K
M13 selection/load/first gameplay render. Script registrations increased
from Dev135's 37 to 68 and active instances from 12 to 31. See
`reports/DEV137_MX0_SCRIPT_CLOSURE.md`.
Evidence: `campaign-dev137-trial-1/` in managed AppData, runtime log,
window capture, and 300-second watchdog receipt. No objective completion,
transition, clean in-app exit, or physical Vita evidence.
Next: bring the remaining original campaign mission/shared script units
through their specific legacy C++ compatibility failures, then connect the
original completion -> score/movie -> next-level path and test M13 objectives.
Blocker: direct Vita simulation still observes completion and tears down;
it does not dispatch `CombatGameModeClass::Think` continuation.

## Dev136 active: campaign save handoff

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 release acceptance gates complete`

Now: full-port post-teardown reload accepts a validated original single-player
save from any numbered campaign mission; demo reload remains M00-only.
Completed: 13 focused frontend checks and full-port ARM ELF/SELF/VPK build.
The host harness exposed all 36 actual retail campaign flow entries: M13,
then M01-M11, with original Score/Movie states and finale movie. See
`reports/DEV136_CAMPAIGN_SAVE_AND_FLOW.md` for the mission checklist.
Evidence: Dev136 VPK SHA-256
`2e770738b23ba0e5d4b00b8ee6c2126025f8f02bb8c1e1403d13ec8db4ec71dc`.
No Vita3K or physical save-reload trial yet. The catalog host run stopped at
an isolated frontend font probe, before the M13 simulation gate.
Next: route mission completion through the original CampaignManager states,
including score/movie callbacks, without midframe level teardown. Then test
M13 save/reload and the first M13-to-M01 transition.
Blocker: current Vita simulation observer exits on mission completion and
bypasses original `CombatGameModeClass::Think` campaign continuation.

## Dev135 active: first original campaign-map trial

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 release acceptance gates complete`

Now: Dev135 full-port profile selects original Single Player -> Soldier ->
`M13.mix` in Vita3K. Original M13 scene, desert player, HUD, movement,
pistol fire, audio, and EVA pause were observed in a bounded five-minute run.
Completed: mission MIX routing beyond tutorial, distinct `RNEGC3101`
campaign package, 152 focused checks, ARM ELF/SELF/VPK, and two M13 host
load/update/render cycles. Earlier M00 selection is retained as a failed
input trial, not campaign evidence. See `reports/DEV135_CAMPAIGN_TRIAL.md`.
Evidence: `build/vita-dev135-campaign/` and candidate-scoped
`campaign-dev135-trial-6/` under managed AppData. Vita3K runner ended on
watchdog, released inputs, and terminated only its owned process; clean
in-app exit and mission completion were not shown.
Next: trace original M13 objective/completion and mission transition ownership.
Source and asset-free Dev135 VPK are published to GitHub. No physical
deployment or acceptance; no demo source/profile changes in Dev135.
Blocker: physical Vita evidence and later campaign progression remain open.

User steering (2026-09-15): physical Vita tests are authorized after the next
milestone. Gate: Dev134 canonical host/sanitizer/ARM/package closure and matching
Vita3K visual regression. Then recheck target identity/reachability at
10.0.0.202:1337, preserve installed matching artifacts, and conduct bounded physical
tests with frame-time evidence. No device access before that milestone. This
supersedes the earlier indefinite physical hold; emulator FPS remains irrelevant.

## Dev134 active: discarded character RGB work

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 release acceptance gates complete`

Now: Dev134 canonical and matching visual milestone PASS. Physical executable
and VPK deployed/readback verified; user launch required (command1338 refused).
Completed: Dev133 native SELECT/SELECT/Cross reaches Load Delete, controller No
preserves every save, clean Exit. Return: build/dev133-discovery-return/ (56 files).
Evidence: Dev134 24 focused checks; production material/mesh ASan/UBSan; fixed
host submitted-skin median 164.5 -> 19.6 us, unchanged alpha and scratch storage.
Evidence: build/dev134-refinery-return/return-receipt.json (42 files), native
clean exit, all14 saves intact; physical deployment receipt at
build/device-evidence/dev134-deployment-20260915T024507Z/deployment.json.
Next: physical Dev134 boot/runtime log collection and native frame-time analysis.
Local follow-up: two prewarm 64-bit printf corrections pass strict ARM format
checking and eight loading-screen contracts; deployed Dev134 stays frozen.
Blocker: manual LiveArea launch; FTP available, remote control refuses connections.
The 300-second read-only monitor ended with no Dev134 log; receipt retained next
to deployment. No active monitor remains; resume collection after physical run.
No build/emulator/GDB. No native FPS gain claimed. Earlier entries are history.

## Dev133 active: repeated Load factory lifecycle

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 release acceptance gates complete`

Now: Dev133 native runtime return retained at build/dev133-reload-return/
return-receipt.json (275 files). Four original reloads, Load Delete No/Yes,
SELECT input without capture, Help label and native clean Exit pass.
Artifacts frozen at build/dev133-closed-incremental/receipt.json (34 files).
Completed: Dev132 native IME cancel/accept/reopen, named original Save/Load,
overwrite No/Yes, Save Delete and native END clean. All 14 existing saves
unchanged; only disposable savegame03.sav removed from Dev132.
Evidence: build/dev132-keyboard-return/return-receipt.json, 168 files, 15 released
native input steps. Repeated Load FAIL confirmed by touch and Cross after reload.
Factory baseline FAIL on cycle two; corrected normal/UBSan PASS. SELECT gesture
and diagnostics/camera contracts PASS (5 focused checks).
Next: native Load list-to-Delete sequence and targeted original vehicle/building
discovery checkpoints, then FPS audit. Follow-up host focus passes both lifetimes:
SELECT from List reaches Back, Delete, Load, List. No production focus bug found.
Frozen Dev133 is running bounded Vita3K check Dev133-discovery-20260915-r2,
owned PID26488, 900-second watchdog. No GDB or build running.
Blocker: none locally. Physical testing held; native 60 FPS remains unproven.
Earlier entries below are historical.

## Dev132 active: native save-description keyboard

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 release acceptance gates complete`

Now: Dev132 incremental ARM/ELF/SELF/VPK and identity PASS; matching artifacts
frozen in build/dev132-closed-incremental/receipt.json (30 files). Prepare
native IME cancel/accept and named Save/Load tests in Vita3K.
Completed: native-width and host-width session tests pass ASan/UBSan for text
bounds, malformed UTF16, cancellation, owner destruction, failed termination,
repeated entry and release-before-menu-input. Dev131 controller checks retained.
Evidence: build/dev132-text-entry-tests.log; 181 zero-fuzz staging patches pass.
Original host and retained UBSan regression pass two M00 cycles each.
All 151 focused checks PASS. Next: native keyboard cancel/
accept/reopen and named Save/Load checks. Cycle Objectives and populated vehicle/
building pages remain; hardware optimization audit follows menu correctness.
Blocker: none locally. Physical testing held; native FPS and release unaccepted.

Earlier entries below are historical.

## Dev131 active: controller confirmation focus

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 release acceptance gates complete`

Now: Dev131 controller confirmation, Save/Delete and Exit regression passes in
the native ARM app under Vita3K. Continue native text-entry and populated pages.
Completed: Dev130 independently exercises all pause items. Map and both zooms,
statistics, Help, settings persistence, Save/Load/Delete and Exit pass functional
checks. Fresh Weapons and naturally discovered Mobius Characters show models
and descriptions. Both native runs end clean; no physical acceptance.
Evidence: build/dev130-fresh-return/return-receipt.json (200 files),
build/dev130-mobius-return/return-receipt.json (142 files). Long Mobius pause
did not reproduce the Dev129 hang; its root cause remains unresolved.
Evidence: Dev131 host baseline FAIL; corrected host and retained UBSan two-cycle
checks, 149 focused checks and incremental ARM/package closure PASS. Retained
runtime: build/dev131-controller-return/return-receipt.json. No preserves the
test save hash; Yes deletes only that save. Mobius discovery survives reload.
Native Exit Yes ends clean; owned emulator shell stops without force. Wrapper
reports null process exit separately and is not a zero-exit proof.
Next: native save-description entry, Cycle Objectives binding and representative
populated Vehicle/Building checks; then continue the hardware optimization audit.
Blocker: none for local work. Native save text entry and populated vehicle/
building checks remain. Physical testing held; native 60 FPS and full demo open.

Earlier entries below are historical.

## Dev130 active: fix independently reproduced pause failures

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 release acceptance gates complete`

Now: Dev130 native ARM build and package identity pass. Independently repeat
every pause action, fresh discovery, settings persistence and save/load.
Completed: Dev129 exercised all seven tabs and every bottom action. Map, Data,
Help and all Options pages render; Save creates a structurally valid original
M00 save. Load is blank; Exit confirmation incomplete; old checkpoint has zero
discovery entries. Mobius START enters EVA during speech, resumes, then hangs
after frame 600. Clean exit, discovery models and save/load remain unaccepted.
Evidence: build/dev129-pause-return/return-receipt.json (101 files),
build/dev129-closed-incremental/receipt.json (30 matching artifact files).
Next: original settings callbacks and disk reload pass two host M00 cycles and
retained UBSan. Install this exact package into Vita3K and start fresh M00.
Blocker: none for local work. Physical testing held; hardware 60 FPS unproven.

Latest: Dev130 retained M00 UBSan, 149 focused checks and ARM package identity
pass (incremental, not canonical acceptance). Controlled Dev129 baseline stays responsive to frame
8160, narrowing the earlier hang to the longer menu sequence or an intermittent
fault. See build/dev129-mobius-debug-return/return-receipt.json. No hang fix or
clean-exit acceptance is claimed.

Earlier entries below are historical.

## Dev129 active: independent pause-menu audit

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 release acceptance gates complete`

Now: Dev129 build and matching identities passed. Prepare bounded emulator
checks of every pause item, controller save/load, and START during Mobius speech.
Completed: matching Dev128 emulator return shows Map, statistics and objective
text, navigation to all seven tabs, and resumed Mobius gameplay. Four viewer
lists are empty. Bottom actions are disabled; touch conversion is incorrect.
Evidence: build/dev128-pause-return/return-receipt.json; 15 touch/frontend checks,
247 RC controls, 22 save/free-space cases and two M00 UBSan cycles with original
starting-weapon discovery and settings behavior pass. All 147 fast checks pass. See
DEV129_PAUSE_MENU_AUDIT.md for exact limits and remaining steps.
Next: automated all-page/button checks, then settings persistence corrections.
Physical testing remains held; no 60 FPS claim.
Blocker: none for local work.

Earlier work-unit entries below are historical.

## Dev128 active: remaining EVA pages and DDS residency

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 release acceptance gates complete`

Now: latest user reports black Map, missing statistics text and other pause
items. Trace original MapMgr, player statistics, dialog resources and viewer
reveal data; validate each page in Vita3K after correction.
User reiterates hardware-only tuning: ARM/GXM/memory/CPU specifications govern
implementation. Vita3K is for functional smoke checks, never an FPS target.
The user requires independent checks of every tab and button, including
Help/Save/Load/Options, which the current source explicitly disables.
Completed: canonical Dev127 and matching identity passed. Initial emulator
run reached movies/menu/M00; second run opened EVA and visibly confirmed a
black Map. Developer checkpoint was disabled, so Mobius was not reached.
Evidence: build/dev127-initial-return/ and build/dev127-early-pause-return/.
Dev128 DDS chain source passes ASan/UBSan: 800 compressed layouts, 12 retained
surface chains and 8 production owner transactions. ARM integration is pending.
Confirmed: lazy map/marker dimensions and omitted RC visibility/alignment are
corrected. LLVM RC comparison passes all 116 controls. The unavailable-renderer
row loop is corrected with production sanitizer coverage. Retained M00 UBSan
passes two cycles with map readiness and statistics player identity checked.
Stronger debugging found the host map uses a 2x2 fallback because a serialized
DDS pointer expands on LP64. Positive dimensions alone are insufficient;
fixed-width host parsing and a stronger real-map check are next source work.
Next: Dev128 incremental native package and all identity checks passed, along
with 146 focused checks. Bounded checkpoint and all-tab/button checks are running
in Vita3K. Matching SELF: 3830e5e57191939e33e9eac6f98a607640bcd67c903258aa6d45f761d10d1df0.
Blocker: no local blocker. Physical testing remains held; 60 FPS is unproven.

Older entries below are historical.

## Dev127 expanded optimization work; physical testing still held

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 release acceptance gates complete`

Now: user authorizes Vita3K for initial testing; physical testing stays held.
Canonical ARM build continues after host/UBSan gates. Six pinned native ports
are compared in DEV127_UPSTREAM_60FPS_COMPARISON.md; 60 FPS remains the target.
Completed: indexed mesh/generic equivalence covers 784,560 corners; pinned GXM
sink covers 540,000 more. Movie transfer/lifetime and sampler tests pass.
Evidence: build/dev127-indexed-final-tests.log; sampler-expanded-sanitizers.log.
New DXT-chain prototype compares 9,762,188 blocks in 800 cases with the pinned
swizzler, plus invalid/allocation-failure cases. It is not integrated yet.
Next: close current artifacts, back up/install only the emulator title, bounded
startup/movie/menu test; continue transactional DDS writable fallback work.
Blocker: no local blocker; native FPS and visual acceptance remain unmeasured.

Older work-in-progress entries below are superseded by this expanded scope.

## Dev127 fixes and pre-hardware FPS audit

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 release acceptance gates complete`

Now: final canonical Dev127 retry with frozen code, updated dependency and staging;
no deployment. Local optimization route ledger: DEV127_OPTIMIZATION_AUDIT.md.
Completed: bounded MPEG playback/metadata, original encyclopedia lifecycle,
native tutorial caption IDs, deferred movie colour conversion, aligned alternating
audio output with lifetime drain, checked renderer reuse and native clock policy.
Evidence: DEV127_FIX_AND_OPTIMIZATION_PLAN.md; production audio lifetime/ring,
material equivalence, sampler and indexed preparation tests pass with sanitizers.
FFmpeg speed dependency built with final -O3/NEON; compact vitaGL vertex layout
passes baseline/patched production emit/draw tests and ARM dependency build.
Two-minute MPEG test passes ASan/UBSan; native duration math uses 64-bit multiply.
Initial canonical host/ARM link passed, but the shell wrapper stopped because its
script was edited while running. Syntax verified; final stable-script retry reuses
the candidate build directory and reruns all gates. No intermediate deployment.
Next: close canonical artifact identity, warnings and optimization ledger.
Blocker: no local blocker; audible output, native timings and whole-demo progress
remain unaccepted. User requires this audit before another physical test.

## Dev126 physical Mobius/START crash and playability failure

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 release acceptance gates complete`

Now: symbolicate retained physical START/EVA crash; then measured movie/game
performance, ladder keyboard hint and missing EVA datalinks.
Completed: matching installed SELF, runtime log and new crash dump pulled.
Evidence: dev126-logan-20260914T203526Z/mobius-crash/receipt.json.
Gameplay late-run average 13.1 FPS; render ~59.7 ms, simulation ~16.5 ms.
Mapped main-thread exception PC reaches newlib _kill_r; caller diagnosis pending.
Movie conversion/receive and decode-send dominate; hardware audio API submitted
buffers without recorded errors, but user reports silence (audibility failed).
Next: identify abort caller from matching dump; fix narrow demonstrated defects.
Blocker: none for local diagnosis; native physical acceptance remains failed.

## Physical Logan progression failure — Dev126 investigation

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 release acceptance gates complete`

Now: Dev126 physical movie failure reported: under 5 FPS and no intro audio.
Timing/audio return pending; read-only FTP monitor running. Logan gate remains open.
Completed: Dev124 physical logs retrieved; controls disabled at frame 1578,
still disabled at frame 2160 with simulation advancing. Prior POKE conversation
finished at 1342. Course-exterior authored waypath 400074 is the suspected wait.
Evidence: build/device-evidence/dev124-boot-20260914T202219Z/return-203104.json.
Movie log confirms four uploads followed by at least 180 consecutive drops.
Dev125 movie fix and 135 package checks passed; superseded before deployment.
Dev126: 135 focused checks, ARM/ELF/SELF/VPK closure, identity and deployment
readback pass; prior Dev124 executable backed up. No retail mutation.
Next: user launches same dev79 bubble, repeats gate, waits 20 seconds if locked,
then returns to FTP for a35-dev126-runtime.log retrieval.
Blocker: remote launch unavailable; user physical replay needed for path state.

## Physical intros reached; movie starvation correction building

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 release acceptance gates complete`

Now: Dev125 movie presentation-progress correction and decode/draw timing.
Completed: Dev124 physically reaches intros; user reports less than 1 FPS.
Production scheduler reproduces 120 consecutive drops; guard and 19 focused
checks pass with ASan/UBSan. ARM movie unit compiles; package building.
Evidence: DEV125_PHYSICAL_MOVIE_PROGRESS.md; Dev124 physical observation record.
Next: collect Dev124 baseline when FTP returns, close Dev125 package, hardware A/B.
Blocker: physical timing log pending; no performance improvement claimed yet.

## Physical recovery complete

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 release acceptance gates complete`

Now: native pre-main/bootstrap diagnosis; Dev123 rejected physical candidate.
Completed: failed executable retained; predecessor restored with matching hash.
Evidence: recovery-20260914T201913Z receipt under Dev123 physical evidence root;
no new runtime log or recent dump in checked directories. Nothing relaunched.
Next: inspect early native startup against matching artifacts.
Blocker: failure occurs before established runtime evidence; exact cause unknown.

## Dev123 physical failure — recovery required

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 release acceptance gates complete`

Now: recover user's unresponsive Vita after Dev123 black-screen launch.
Completed: failed candidate recorded; matching installed backup preserved.
Evidence: user physical observation; both remote ports refuse connections.
Next: user power recovery/FTP, evidence retrieval, exact executable restoration.
Blocker: device unavailable; no physical log/dump or root cause yet.

## Physical full-demo test authorized

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 release acceptance gates complete`

Now: Dev123 deployed and ready for user's complete physical demo test.
Completed: installed backup; SELF/VPK/font readback hashes match; normal startup
config verified; retail M00 hash matches baseline. 134 local checks passed.
Evidence: build/device-evidence/dev123-full-demo-20260914T201320Z/deployment.json.
Next: user LiveArea launch, full Tutorial, then physical log retrieval.
Blocker: command port 1338 unavailable; launch requires user's Vita controls.
User lifts PS Vita/full-playthrough hold. PSTV testing remains unrequested.

## Connection recovery — Dev123

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 release acceptance gates complete`

Now: Dev123 capture-regression recovery evidenced; remaining visual work next.
Completed: froze Dev122 failure, reverified Dev121 rollback, same-save Vulkan
control reaches visible Weapons Factory gameplay; nine focused checks pass.
Evidence: DEV123_CAPTURE_REGRESSION_RECOVERY.md and its hashed runtime returns.
Dev123: 134 focused checks and artifact closure pass; same-save Hotwire
gameplay and Vulkan screenshot observed. Runtime ended at watchdog; F12
released. Retained build/dev123-recovery-return/; no clean-exit claim.
Next: credits atlas/layout, matched-camera world defects, repeated lifecycle.
Blocker: native capture/visual issues; final playthrough and physical hold.

## Active resume — 2026-09-14

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 release acceptance gates complete`

Now: Dev121 presented-frame readback validation, runtime runner 39946.
Completed: 134 focused checks; ARM/ELF/SELF/VPK closure and emulator setup with
Dev120 backup. Pinned Vita3K override fixed; actual Vulkan F12 captures work.
Evidence: build/dev120-vulkan-return/ and reports/DEV121_CAPTURE_SOURCE.md.
Next: compare game-owned front-buffer readback with emulator framebuffer;
continue matching-camera wall/sky/elevator and credits investigation.
Blocker: final playthrough held for known issues; physical tests held.

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 release acceptance gates complete`

Now: wall/sky/elevator rendering and reliable framebuffer capture.
Completed: Dev120 ARM/package closure; original loading bar visibly fills.
Evidence: 133 focused checks, matching Dev120 runtime; wall image retained at
build/dev120-wall-return/. r4 ended at watchdog; native PNG all black.
Next: r5 verifies corrected backend override and native Select capture input.
Blocker: known visual defects; final user playthrough and physical tests held.
Earlier building/running statements below are historical.

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 release acceptance gates complete`

Now: Dev120 engineering batch for original loading animation and menu music.
Completed: removed duplicate progress overlay; fixed original animation-name
varargs; added MP3 decoding below original WWAudio ownership. Dev119 returned
to the original menu after ending; credits body cutoff remains open.
Evidence: 133 focused checks; host decode of unchanged menu.mp3 returns
4,082,688 stereo frames at 44,100 Hz, 16,330,752 PCM bytes, nonzero audio.
Next: finish ARM package closure, then visible original loading-bar and menu
playback checks. Continue sky/elevator/credits/repeated-lifecycle corrections.
Blocker: final user playthrough held until known issues fixed; physical hold.
Details: DEV120_ORIGINAL_LOADING_AND_MENU_AUDIO.md.

Now: Dev119 original menu return, credits presentation and actual loading fill
bar, then final user-controlled full tutorial capture/profiling run.
Completed: Dev118 Power Plant reload, Maus/finale progression, original success
at frame 4200, visible thanks/credits and clean native teardown in Vita3K.
Evidence: build/dev118-finale-return/. Physical release gates unchanged.
Next: complete focused Dev119 changes, test lifecycle/replay, batch package and
capture setup. See DEV119_ENDING_AND_FINAL_RUN.md.

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 release acceptance gates complete`

Now: Dev118 package ready for original NPC movement/finale test.
Completed: restored omitted original per-frame path-resolution service.
Evidence: 18 targeted checks, 130 package contracts, ARM/SELF/VPK identity pass;
Dev117 advancing but locked finale retained at build/dev117-finale-stall/.
Next: Power Plant reload/finale observation; user authorizes proceeding without replies.
Blocker: runtime traversal unverified; physical access remains held.
See DEV118_NPC_PATH_SERVICE.md. No full-M00 or visual acceptance claim.

Power Plant checkpoint archived and structurally validated as
m00-powerplant-dev117. Latest native statuses 1/1/1/1/1/3; reload and full M00
remain unproven. Previous saves preserved, shortcut released, user retains
navigation in recovery r2. Evidence: build/dev117-powerplant-checkpoint/.

Refinery checkpoint retained: user-reported Logan objective completion, native
statuses 1/1/1/1/3/3, active Mobius Refinery conversation. Original save passes
strict archival validation at build/tutorial-checkpoints/m00-refinery-dev117;
reload pending. Prior saves preserved, shortcut released, user session remains
running. No new release gate or full-M00 completion claim.

Hang return: retained stalled Dev117 runtime, screenshot and bounded host thread
stacks after WF/tank progression and Refinery handoff. Cause unconfirmed.
At user request, stopped frozen PID and launched same-package Hotwire reload.
Debugger-enabled r1 stalled before native startup; r2 uses ordinary settings.
Original Hotwire reload now passes with saved player/camera and advancing
frames; user owns navigation in PID 17392, recovery r2.
release gates unchanged. See DEV117_REFINERY_HANG.md.

Latest return: user reports sky/elevator artifacts and objective text squares.
Hotwire/WF checkpoint archived and save shortcut released. Both original
objective-message varargs paths corrected; executable formatting regression,
zero-fuzz staging and objectives ARM compilation pass. Visual acceptance still
pending; sky/elevator causes unconfirmed. See DEV118_VISUAL_DEFECTS.md.

Crash recovery: existing Dev117 Windows process identity and immutable Mobius
checkpoint hash verified. Dev118 tutorial hints recovered; 19 focused tests
and zero-fuzz staging retained, affected scriptcommands/weaponview ARM objects
compiled successfully in the existing fast tree. No package/install/input;
user retains navigation. Evidence: DEV118_PENDING_BATCH.md. Gate count unchanged.

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 release acceptance gates complete`

Now: user controls gameplay in Dev117-progression-20260914-r1; automated
navigation stopped and development input disabled. Agent handles checkpoints
and the next coherent source/diagnostic batch. No new build.
Completed: rifle animation varargs correction, retired synthetic reload motion,
black EVA margins, latched renderer diagnostic guards, Targa header ABI fix,
and separate historical load evidence from teardown ownership. Focused tests,
two original M00 ASan cycles and ARM/SELF/VPK identity checks pass.
No canonical pipeline retry; the closure retry compiled zero objects.
Evidence: DEV117_WEAPON_EVA_CORRECTIONS.md; fixed-save Dev116 baseline has
240 samples: median 16.59 ms, p95 17.87 ms, p99 29.27 ms (Vita3K only).
Completed: matching replay clean native teardown; rifle pose/reload, black EVA
margins and resumed gameplay visible. Same package used for both runtime tests.
Completed: user-reported Mobius position archived through original quicksave;
structure validates, reload pending. 23 checkpoint/diagnostic tests pass.
Pending source batch and user-session details: DEV118_PENDING_BATCH.md.
Next: batch bounded reload diagnostics with moving/firing performance work and
original M00 progression. Do not package another isolated diagnostic change.
Blocker: full M00/ending unproven; physical Vita/PSTV testing remains held.
This current entry supersedes historical current-candidate and pause statements.

## Current: Dev113 checkpoint restoration follow-up

`[███░░░░░░░] 3/10 evidence gates complete`

Now: prove saved-player restoration after asserting mission mode at the original
checkpoint load seam; completion ending is explicitly M00-map gated.
Completed: dev113 canonical package and fresh M00 runtime; intro/menu/loading
text and gameplay reached; native pause/resume input returns to gameplay; focused
frontend and mission contracts pass.
Evidence: `build/dev113-host-evidence/canonical-rewind-retry.log`,
`D:/Vita3K/RenegadeEvidence/Dev113-Fresh-20260909T052123Z/`.
Next: canonicalize the checkpoint and M00-ending guards, reload the saved tutorial
state, then repair EVA presentation and prove M00 completion fade/credits.
Blocker: checkpoint reload and full M00 completion remain unproven; physical
access remains held. HUD correctness, elevator visuals and 60 FPS remain open.

## Historical dev111 progress, superseded above

`[..........] 0/10 full demo release acceptance gates complete`

Now: canonical r7 PASS; Dev111 running M00 in Vita3K, PID 100, runner 76938.
Completed: ARM/SELF/VPK identity and archive/hash checks. Same-directory retry
had 521 direct hits from 521 cacheable calls. Four directory-admission tests
pass; the separate debug-prefix-map experiment remains unintegrated.
Completed: report inventory and canonical checks now derive source identities
from manifests rather than fixed totals; seven inventory tests pass. The r4
attempt passed 153 contracts before its obsolete count gate. Same production
sampler replay preserves E61BC335 while reducing parameter writes 4800 to 2412.
Evidence: current source identity check returns 516 original, one extracted
owner, 26 native and six frontend units. These counts are outputs, not gates.
Retry reuses the hashed completed r3 host runtime log and reruns current
contracts. r5 passed 155 grouped and three post-staging tests. Fresh retail
reconciliation matches all 51 source files and validates 31 archive indexes;
53 installed files include the retained extras. Installed Vita3K is 4093,
not the 4074 executable associated with the earlier Windows crash.
Canonical package published under dist/. Matching VPK SHA256 begins
0b1b5da54a78b0c3; SELF begins 5ea7ae2151531e81. Full hashes are in BUILD_STATE
and the identity report. New visual/FPS acceptance remains pending.
Returned: EA logo and orange following intro visible; main/SP labels visible;
loading status/90 percent visible; gameplay reached. Original quicksaveA.sav
created and archived unchanged as initial-spawn checkpoint; reload unproven.
Health digits remain malformed. Observed initial-spawn timing is roughly
28-34 FPS, not a controlled before/after benchmark. Left-stick input moved the
original player from (-58.328,-41.527,0.588) to (-56.281,-34.801,-0.159).
Next: normal tutorial progression, further HUD/loading evidence, checkpoint
reload and original pause lifecycle. The checkpoint hook draft remains unapplied.
User lifted build/test hold; physical hold remains. Three read-only agents have
finished. Experimental files stay outside the candidate. Older hold entries
below are historical and must not block authorized validation.


## Latest: original EVA source selection

`[..........] 0/10 full demo release acceptance gates complete`

Completed in source: nine original EVA/tab/viewer units selected; native
dependency boundaries and 64-bit-safe viewer entry indices registered.
Evidence: applied source changes only, not staging/compile/link success.
Next: original pause factory, retained UI/input lifetime and safe resume/exit.
The pause route is not activated yet. No build/test or physical authorization
has changed. See M00_PAUSE_OWNER_DEPENDENCIES.md.


## Latest: original pause dependency preparation

`[..........] 0/10 full demo release acceptance gates complete`

Completed in source: demo Campaign/Load submenu controls stay visible but
disabled, including direct command gating; original EVA abandon-game path
guards absent WOL/LAN modes. EVA is not yet selected or operational.
Evidence: original source trace and registered patches only, no execution.
Next: original EVA/tab selection and correct pause UI/input/Combat lifecycle.
Build/test and physical holds remain. See M00_PAUSE_OWNER_DEPENDENCIES.md.


## Latest: M00 loading handoff and demo menu source batch

`[..........] 0/10 full demo release acceptance gates complete`

Now: user-reported loading presentation, pause crash and M00 preparation gaps.
Completed in source: hidden 60-frame scene warmup, independent loading clock,
final progress reserved for preparation, bounded original texture Init sweep,
visible-but-disabled main-menu options and disabled-control interaction guards.
Evidence: source paths and applied edits only; no builds, tests or new runtime.
Next: original pause dialog lifecycle/factory restoration and secondary menu
restrictions; later consolidated validation after user lifts the hold.
Blocker: pause crash cause remains unproven; physical hold unchanged.
See M00_LOADING_MENU_READINESS_BATCH.md. This entry supersedes the prior pause
at the validation boundary because the user supplied new concrete source work.


## Current consolidated optimization status

`[..........] 0/10 full demo release acceptance gates complete`

Current source batch is ready for consolidated review/validation; user build/test
hold remains. Approval requested for one consolidated build and host/Vita3K cycle,
not physical testing. No new source changes should be invented merely to extend
the pass. The implementation milestone is not full optimization or demo release.

Now: source-first optimization; explicit build/test and physical-device holds.
Completed in source: renderer work reuse, DDS block/palette preparation, FreeType
reuse, dynamic/skin buffer growth, audio decode preparation and resource cleanup.
Evidence: applied source/registered patches, not staging, builds or runtime gains.
Timer investigation found constant frequency plus one monotonic read; retain it.
Next: remaining presentation/submission source work, then measurements only after
the hold is lifted. Dev110 installed binary does not contain this source batch.
Blocker: none for source work; full M00/save/load/ending and visual gates stay open.


## Current: substantial performance batch; existing Dev110 installed

`[..........] 0/10 full demo release acceptance gates complete`

Now: source-only work on redundant renderer computation and sampler churn.
User direction: source optimizations first, measurements afterward; no Dev110
tests or further builds/tests during this pass. Added fused indexed bounds and
checksum preparation as mode bit 8, retaining original safety checks and hash
ordering. Selector now hexadecimal 0..F. No new runtime evidence.
Third batch component: opt-in direct original text-atlas upload avoids creating
an empty texture before copying the finished glyph atlas; modes 0..7 provide
individual and combined comparisons. Registered staging patch, not yet built.
Completed: existing Dev110 installer returned INSTALLED_NOT_LAUNCHED. Added
opt-in bounded material-color and texture-object sampler reuse for same-build
A/B comparison, not yet compiled or measured; see RENDER_WORK_REUSE_BATCH.md.
Evidence: native source trace and retained Dev109 counters, not FPS acceptance.
Next: consolidate substantial submission/save-resume work before another build.
Blocker: none for source work. Physical hold and no-small-build rule unchanged.


## Latest: Dev110 correctness batch integrated; fast build running

`[..........] 0/10 full demo release acceptance gates complete`

Stopped superseded Dev109 canonical explicitly, retaining partial evidence;
Dev108 remains last canonical success. Applied original quicksave dispatch,
font atlas format conversion, Render2D texture readiness and bounded loading
animation diagnostics. Fast Dev110 build launched. No retail files changed.
Next: matching fast package, real original save/load, HUD and loading evidence.
No M00 completion, 60 FPS+ or physical acceptance claim.


## Latest: Dev109 reached M00; Start abort prevented input automation

`[..........] 0/10 full demo release acceptance gates complete`

Matching runtime initialized the native channel, then reported Start during
the intro and disabled the channel by policy. The pending sender timed out
without sending a command. M00 basic movement is visible; HUD/glyph artifacts
remain. User-input ownership clarification is pending without interrupting play.
Dev109 canonical build is running in the background; no physical access.


## Latest: Dev109 fast package passed and emulator installation completed

`[..........] 0/10 full demo release acceptance gates complete`

Fast ARM/ELF/SELF/VPK identity and hash gates passed. Existing retail-checking
installer returned INSTALLED_NOT_LAUNCHED with a candidate-scoped backup receipt.
Requested a hash-bound 1800-second Vita3K run and first native Cross command;
acceptance/release and original UI response are not yet established. No physical
access. Canonical Dev108 closure remains distinct from Dev109 fast evidence.


## Latest: Dev108 canonical BUILD SUCCESS; Dev109 input build launched

`[..........] 0/10 full demo release acceptance gates complete`

Canonical r3 completed with final artifact hash checks. Integrated the opt-in
native input channel at DirectInput and launched Dev109 fast build in the
background. No proven menu action, original checkpoint/load, entire M00 ending
or physical acceptance yet. Next: matching Dev109 build and emulator evidence.


## 2026-09-09 UTC: 147-patch preflight/staging passed; background input prepared

`[..........] 0/10 full demo release acceptance gates complete`

Canonical r3 passed whitespace-independent preflight and staging identity;
host compilation continues. Prepared opt-in native controller input and local
sender without modifying compiling sources. Not integrated or tested yet;
next work unit wires it below original DirectInput and proves menu/save actions.
No emulator fork, physical access, FPS benchmark or full-demo completion claim.

## 2026-09-09 UTC: whitespace-independent patch-command parsing

`[..........] 0/10 full demo release acceptance gates complete`

User authorized the durable fix: parse shell arguments rather than indentation
or physical line layout. Required zero-fuzz flags, paths, uniqueness and identity
checks remain strict. Canonical retry is next; runtime/demo gates remain open.

## 2026-09-09 UTC: persistent demo goal and ordered execution gates

`[..........] 0/10 full demo release acceptance gates complete`

Persistent goal active; exact next gates are in DEMO_EXECUTION_PLAN.md.
Canonical r2 stopped at early preflight, not after compilation: the new parser
rejects 11 indented commands (136 matched / 147 references). Coordinator
disclosed the introduced bug and requested permission for the narrow whitespace
correction. Native fast/sanitizer evidence remains retained. Background input,
original save/load, entire M00 and safe ending remain open; no physical access.

## 2026-09-09 UTC: eliminate recurring patch-count drift

`[..........] 0/10 full demo release acceptance gates complete`

Removed independent report/build count constants rather than incrementing them.
The ordered staging commands now drive a shared identity inventory; both builds
preflight before expensive work. Successful staging records patch identities,
fast reuse requires a matching receipt, and integration checks exact identities
and order. See PATCH_INVENTORY_CONTRACT.md. Canonical retry pending; native
Dev108 behavior, runtime blockers and physical-test hold are unchanged.

## 2026-09-09 UTC: Dev108 dialog ABI and original checkpoint input

`[..........] 0/10 full demo release acceptance gates complete`

Dev107 ASan/leak M00 cycles passed; UBSan menu text failed on remaining libc
UTF-16 parser searches. Dev108 uses existing UTF-16 helpers and adds bounded
focus-free QuickSave chord support to the emulator helper. Dev106 prior run
reached 70,800 frames then runner timeout, not M00 completion; no save exists.
Dev108 fast ARM/package passed; canonical ASan/leak and targeted UBSan
M00/M01/City checks passed. Integration report then rejected 147 patches against
stale expected 145. Coordinator disclosed the missed inventory update and asked
whether to correct it. Background input remains unreliable at difficulty
selection; cursor movement is visible but button activation/save is not proven.
Next: inventory correction with user direction, canonical closure, real save/load.
No physical access or release claim. 60 FPS+ remains the target.

## 2026-09-08: Dev107 host UTF-16/save fix; Dev106 startup failure retained

`[..........] 0/10 full demo release acceptance gates complete`

Dev105 returned 20,175 gameplay frames, clean Start teardown, no M00 completion.
Dev106 canonical failed in host menu text validation: ASan wcslen consumed
16-bit engine text with the host wide ABI. Dev107 uses existing UTF-16 helpers
and adds the original user/save bootstrap directory without removing user/saves.
The emulator directory is created, but no actual checkpoint is proven.
Dev106 first runtime failed before frontend: Always2.dat opened, then stat/read
returned 0x80010051; three other archives passed. Root cause remains unresolved.
Same installed SELF retry (Dev106-probes-retry-20260908T230209Z) reached the
M00 jump segment; focus-free captures show loading text/percentage and gameplay.
Initial 100-second retry log has 28 missing/error entries versus the uncontrolled
Dev105 sample of 1340/60 seconds. Different content/time windows and concurrent
host build preclude a controlled performance claim. Dev107 canonical continues
in background; preserve active gameplay and establish a real original checkpoint.
First-run archive-handle failure remains unresolved. No physical access;
60 FPS+ remains the target.

## 2026-09-08: Playable Dev105 M00 return; Dev106 native probe-cost fix

`[..........] 0/10 full demo release acceptance gates complete`

Updated Vita3K now shows Dev105 M00 with readable HUD and Logan targeting.
User reports continuous missing-file errors during gameplay. Dev106 removes
redundant native file probes after confirmed read-only misses, preserving
original fallback, forced checks and writable behavior. Host and fast ARM/package
closure passed (22 filesystem, 126 fast and 11 DDS checks); canonical is running
in the background. No measured FPS gain or full tutorial completion claimed. Keep the user's
current Dev105 run intact while building. Physical hold unchanged.

## 2026-09-08: Retail source coverage repaired; original runtime reads proven

`[..........] 0/10 full demo release acceptance gates complete`

Dev105 fast passed 126 contracts and ARM/package closure. All 51 current Steam
Data files now match emulator hashes; two extras are preserved and all 31
archive indexes passed structural checks. Added missing THU files, repaired
the stale host link and native loose Data search route. Exact Dev105 startup
successfully read both loose configs and hd_reticle.dds through original MIX.
Full texture/HUD rendering and one malformed W3D-name request remain separate
runtime questions. User updated Vita3K; same SELF retry is running under its
new executable hash. See DEV105_RETAIL_DATA_RETURN.md. Physical hold unchanged.

## 2026-09-08: Dev105 first-frame correction; retail identity audit

`[..........] 0/10 full demo release acceptance gates complete`

Dev104 fast passed and matching emulator readback/prewarm progressed beyond
Dev102's crash location. The new return is native controlled failure on a NULL
shadow-target probe, not a repeated host access violation. Dev105 separates
allocation fallback from draw rejection and preserves restored player/camera.
Exact reticle DDS is present in installed always.dat; full E: Steam versus
emulator Data SHA-256 comparison is pending. Next: build and first gameplay
frame, then original checkpoints. No physical tests or full-demo acceptance.

## 2026-09-08: Dev104 native readback and original checkpoint support

`[..........] 0/10 full demo release acceptance gates complete`

Dev103 fast build passed. Focus-free emulator input reached original Tutorial
and loaded M00 through post-load finalization, then the emulator crashed before
the diagnostic capture returned. Dev104 corrects the CPU-buffer readback API
contract and restores original save-root, quicksave and selected-save loading
paths. A local immutable checkpoint vault is implemented; no gameplay checkpoint
or cross-build load is yet proven. Details: `DEV104_READBACK_AND_CHECKPOINTS.md`.
Next: build and matching route evidence. No physical tests or emulator fork.

## 2026-09-08: Resumed tutorial work; Dev103 cursor clamp integrated

`[..........] 0/10 full demo release acceptance gates complete`

Dev102 canonical log reports successful package/hash closure; its enclosing
exec session later returned 143, so preserve the log/runner distinction.
Previous Vita3K run reached its 600-second deadline at the menu, not mission
completion. Dev103 now registers the cursor-only clamp as patch 146. Resume
bounded M00 progression using installed Dev102 while Dev103 builds separately.
Foreground activation is improved without relaxing the no-input-to-other-app
guard. No physical access or full M00/60 FPS+ acceptance claimed.

## 2026-09-08: Minor cursor-edge artifact reported

User reports a vertical sliver to the right of the menu cursor. Original cursor
draws full-range UVs without edge clamping; a Vita-only cursor U/V clamp proposal
is retained in `DEV103_CURSOR_CLAMP.patch`, with scope in `DEV103_CURSOR_CLAMP.md`.
It is not yet integrated or tested. Keep the compiling Dev102 source/patch
snapshot intact, then include the fix in the next coherent candidate. Do not
delay authentic M00 progression for a cosmetic-only rebuild. No gate count or
physical acceptance changes.

## 2026-09-08: Dev102 visible menu labels and orange intro captured

`[..........] 0/10 full demo release acceptance gates complete`

Fast ARM/package closure passed 126 tests. Matching Vita3K captures now show
all six original menu labels and orange/red Renegade intro colors. EA_WW uploads
195 frames rather than Dev101's one, but complete visual/audio pacing remains
open. Canonical build continues in the background; no hardware access.
Next: tutorial entry, loading/HUD and complete M00. Windows refused automated
keyboard focus, so no input was sent; user asked to click the game window once.
Exact evidence: `DEV102_VITA3K_PRESENTATION_RETURN.md`. This supersedes the
restaged-retry state below, not frozen physical evidence or the full-port goal.

## 2026-09-08: Dev102 presentation fixes; restaged build retry

`[..........] 0/10 demo release acceptance gates complete`

Now: retry Dev102 fast build with deterministic restaging, then canonical in
the background. Completed: source-level cause for skipped original sentence
rendering identified; first-movie cold-draw lateness isolated; native readiness,
first-draw clock/audio gate, and RGBA upload implemented. Evidence: Dev101
fast/canonical closure plus matching failed Vita3K run and user observations;
Dev102 first compile failed against stale generated declarations. No new visual
gate closes. Next: exact-package emulator presentation, then full authentic M00.
Blocker: physical acceptance remains held; no complete-route/60 FPS+ proof.

ETA correction: unsupported days estimate withdrawn. Target a usable M00 alpha
this working session, not 48 hours; next concrete result within 30 minutes.
Presentation and tutorial completion take priority over optional optimization.
Public release acceptance on PS Vita and PSTV remains separate and held.
The complete native port remains the durable end-goal. Details:
`DEV102_PRESENTATION_AND_DEMO_PLAN.md`. Older entries below are history.

## 2026-09-08: Dev100 closed; Dev101 selectable demo profile and user-font fix

`[..........] 0/10 demo release acceptance gates complete`

Durable goal: complete native Renegade Vita port; M00 is an interim showcase.
Dev100 canonical closure passed 148 current contracts and ARM/package gates,
using retained host semantic evidence. A separate hash-bound fast-package
Vita3K run exposed a controlled StyleMgr failure: Arial-based glyphs had zero
width because expected font files were absent. A loading-window screenshot
is not a menu pass. No physical access or full M00/60 FPS claim.

Dev101 source now separates demo-only launch/ending policy behind a selectable
profile, identifies the Renegade Vita project in credits, and adds bounded
user-font fallback through original FileFactory/FreeType ownership. Local
Windows Arial is staged only in the emulator user namespace with provenance;
retail remains unchanged. Fast/canonical builds run in the background while
matching emulator preparation continues. Details and hashes:
`DEV101_FONT_AND_DEMO_PROFILE.md`. Non-demo ARM closure remains open.

Next: exact Dev101 package closure, bounded emulator intro/menu observation,
then authentic route progression. Both PS Vita and PSTV final gates remain
held and unaccepted. Entries below are historical work-unit updates.

## 2026-09-08: Dev100 M00-only demo; local work continues

Latest: user reaffirmed the complete native port as the durable goal; M00 is
an interim community showcase, not the endpoint. Routine corrections are
delegated. The remaining M01 cache check is removed, fast closure passed, and
canonical ARM compilation is running while Windows Vita3K preparation proceeds.
The PID-owned Windows runner is now implemented; no physical access occurred.
Next source unit will separate demo-only policy from the full-port build.
The older compile-blocker update below is retained as attempt history.

`[..........] 0/10 demo release acceptance gates complete`

Now: ARM build blocked by one remaining M01 cache-health reference; no build
is running. Completed locally: prior-work causal audit; sampler, BINK scheduler
and performance-ledger regressions; pinned no-splash VitaGL dependency build;
123 fast-build contracts; executable demo-ending policy; both real retail
intro host decodes. Evidence: `build/dev100-host-evidence/` and
`DEV100_PRIOR_WORK_AUDIT.md`. No physical access or acceptance claim.

The ten release gates are: both intro movies paced; original menu text and
tutorial entry; loading text/progress; gameplay text/HUD; NPC target alignment;
entire authentic M00 progression including HMVV; success/fade/message/credits
and clean exit; fixed-route 60 FPS+ evidence; PS Vita lifecycle/soak; PSTV
lifecycle/soak. Source tests and package closure are prerequisites, not visual
or end-to-end gate completion. Vita3K can supply preliminary route evidence
but cannot complete either physical gate.

Next: with user direction, remove the remaining reference to the deleted
`kM01CacheIndex` at `port/platform/vita/a31_vita_runtime.cpp:2211`, then resume
background ARM/package closure. Canonical build has not started. Retain hashes
and provenance, prepare
the matching title in Vita3K, and collect bounded emulator evidence. Blocking
release conditions remain full-route/visual/performance evidence and the
user's physical-test hold. Do not wait idly for builds or weaken these gates.

Older entries below are historical. At the time of this entry, Dev99 remained
the last closed package until a Dev100 closure entry was added. The earlier
50 FPS preferred-floor language does not replace the user's 60 FPS+ goal.

## 2026-08-31 — No-build performance/fidelity gate preparation

`[░░░░░░░░░░] 0/10 performance acceptance gates complete; no build, deploy, launch, provider install, or device capture`

- Source-only work continued in response to the performance/FPS scope. The
  working target is now explicit: 60 FPS top-end, 50 FPS preferred floor,
  30 FPS degraded floor, and 20 FPS critical floor. The new
  `reports/PERFORMANCE_FIDELITY_PLAN.md` records the required fixed-route
  evidence, optimization lanes, and next build/test gates.
- No renderer draw ordering, mission logic, physics, scripts, original asset
  ownership, or retail data changed. Diagnostic changes prepare the next
  candidate to report p99 frame time and 16.7/20.0/33.3/50.0 ms slow-frame
  bands, plus renderer cache-skip counters for texture binds, sampler state,
  stage enables, texture combiners, and render states.
- Tooling now compares capture bundles against the same FPS bands and parses
  current compact runtime performance lines into the performance ledger.
  Physical performance improvement remains unclaimed until a matching build,
  fixed replay/camera/content run, VDB logical-framebuffer evidence, and
  before/after comparison exist.

## 2026-08-31 — Dev99 canonical source/build candidate; VDB provider host-built; no physical action

`[██████████] 10/10 current evidence gates complete; no Vita deploy, launch, install, or capture`

- Source-only work continued without touching the Vita filesystem. Dev99
  advances identity to `A3.5-dev99`, preserves Dev98's startup/loading/
  deferred Render2D/HUD/BINK/message-window/short-wchar/UTF-16 formatter/
  WWUI/HUD presentation work, and adds one narrow startup visibility fix:
  a native debug-screen repaint worker redraws the current startup status every
  250 ms while original root and MIX file factories are constructed, then stops
  before the existing visible startup pre-cache phase.
- Focused validation passed
  `tools/test_runtime_log_contract.py`,
  `tools/test_vita_loading_screen_contract.py`,
  `tools/test_a4_original_frontend_contract.py`, and
  `tools/test_vita_indexed_state_contract.py` 39/39. Fast candidate closure
  passed 93 focused contracts and package checks in
  `logs/a35-dev99-fast-20260831-090948-build.log`. Canonical
  `bash ./tools/build.sh` passed retained host/current validation,
  deterministic 145-patch staging, 549 ARM/package actions, ELF/SELF/VPK
  identity, compressed VPK validation, diagnostics, SHA manifest, and retail
  exclusion in `logs/a35-dev99-20260831-091109-build.log`.
- Final repo validation passed full `python3 -m unittest discover tools`
  222/222, JSON syntax, `git diff --check`, public-document guardrails,
  repository hygiene, and no `.rej`/`.orig` debris.
- Artifact custody: VPK SHA-256
  `be9939594d7c25f4039f4aefbf77af631ccd6cb1200ed1a50b175cb6534b6c86`;
  packaged SELF SHA-256
  `020f210a129beaaf4d0953c6c56efc82267a52949d6883c5db313e87b0790d6d`;
  ELF SHA-256
  `fdce12071b368326c4b863547a87b58a9fb69fe7290d9425e9895371e4e9888e`;
  diagnostics ZIP SHA-256
  `f13a8f28309821a3c4d408000fccc681e955ba467d267bccab72c21b71302c68`.
- VDB `master` remains the required screenshot-provider source at
  `bc5df9e53dfca9b29c38cbd7635317bbb2aa0770`. The Dev99-matching
  exact-title provider bundle is host-built at
  `<VitaDevBridge>/build/exact-title-provider-rnega3101-020f210a-dev99-r26`.
  It targets live `capture.screen.v1`, `RNEGA3101`, and the Dev99 eboot hash
  above. It is not installed and no logical-framebuffer PNG/raw/metadata
  evidence exists yet.
- Dev99 has not been copied to, installed on, launched on, or visually accepted
  on a Vita. It does not claim menu text, gameplay subtitles, HUD numbers,
  target-box placement, intro A/V, loading-bar behavior, M00 stability, or
  Start/pause/exit correctness.

## 2026-08-31 — Dev98 canonical source/build candidate; VDB provider host-built; no physical action

`[██████████] 10/10 current evidence gates complete; no Vita deploy, launch, install, or capture`

- Source-only work continued under the user's no-physical-test window. Dev98
  advances identity to `A3.5-dev98` and targets the retained Dev87 frontend,
  dialogue, HUD, pickup, loading, intro-A/V, startup-black, target-box, HMVV,
  FPS, and Start failure set without touching the Vita filesystem. It preserves
  Dev97 and adds three focused corrections: BINK presentation timing starts
  only when audio output is armed or the first video upload is submitted; Vita
  WWUI dialog-template translation copies are bounded to the remaining original
  text buffer; and `HUDClass::Init()` runs inside the same native Vita HUD
  presentation scope used by `HUDClass::Think()`.
- Validation passed: focused BINK presentation-clock contract 10/10; combined
  frontend/loading/runtime/indexed-state/identity/source contract set 48/48;
  deterministic 145-patch staging with no `.rej`/`.orig` debris; pristine
  WWUI dialog-template patch apply proof; fast Dev98 candidate closure; and
  canonical `bash ./tools/build.sh` closure in
  `logs/a35-dev98-20260831-081728-build.log`. Final repo validation passed
  full `python3 -m unittest discover tools` 222/222, JSON syntax,
  `git diff --check`, hygiene, and no `.rej`/`.orig` debris.
- Canonical closure passed retained host/current validation, deterministic
  145-patch staging, 549 ARM/package actions, ELF/SELF/VPK identity,
  compressed VPK validation, diagnostics, SHA manifest, and retail exclusion.
  Artifact custody: VPK SHA-256
  `bb2e02eae8b28531735080214949463bcea3022859a8bf35affe33a01be2e870`;
  packaged SELF SHA-256
  `bbd96fe416f834b82054cf63a8680c9124d4c6b20e467bb98210e7241b815e35`;
  ELF SHA-256
  `dc5be03038085387bdf92225ba6a809995cc738a331e1756c320f80f76098dba`;
  diagnostics ZIP SHA-256
  `a2a079302212ef249cf58a399607a0ac48c027151dc85d4e208743dd7da088b2`.
- VDB `master` was synced to
  `bc5df9e53dfca9b29c38cbd7635317bbb2aa0770`, the exact-title framebuffer
  provider docs were read, and a Dev98-matching host-side provider bundle was
  built at `<VitaDevBridge>/build/exact-title-provider-rnega3101-bbd96fe4-dev98-r26`.
  It targets `capture.screen.v1`, `RNEGA3101`, and the Dev98 eboot hash above.
  It is not installed and no logical-framebuffer PNG/raw/metadata evidence
  exists yet.
- Dev98 has not been copied to, installed on, launched on, or visually accepted
  on a Vita. No Dev98 screenshot/video exists. The next physical gate must
  verify fast visible bootstrap, readable intro/menu text, paced intro A/V,
  loading progress during M00 load, readable gameplay dialogue/HUD/pickup
  text, target-box alignment, M00 stability including the HMVV approach, frame
  time, and Start/pause/exit behavior.

## 2026-08-31 — Dev97 canonical source/build candidate; no physical action

`[██████████] 10/10 current evidence gates complete; no Vita deploy or launch`

- Source-only work continued under the user's no-physical-test window. Dev97
  advances identity to `A3.5-dev97` and targets the retained Dev87 frontend,
  dialogue, HUD, pickup, loading, intro-A/V, startup-black, HMVV, and Start
  failure set without touching the Vita filesystem. It preserves Dev96 and
  adds a bounded UTF-16 formatted-output implementation for original
  menu/dialogue/HUD/pickup/ammo/health formatted strings, replacing the prior
  placeholder formatter. It also makes the startup-precache receipt
  candidate-scoped and emits visible status before original root/MIX file
  factory construction.
- Validation passed: short-wchar/loading/frontend/runtime/indexed-state source
  contracts 41/41; candidate identity/loading/runtime contracts 19/19; wider
  focused source contracts 63/63; UTF-16 formatter host selftest 19/19; host
  interactive M00/menu route two-cycle PASS with `STRINGS.TDB` loaded and six
  main-menu translations valid/renderable; fast Dev97 candidate closure; and
  canonical `bash ./tools/build.sh` closure in
  `logs/a35-dev97-20260831-073921-build.log`. Final repo validation passed
  full `python3 -m unittest discover tools` 222/222, JSON syntax,
  `git diff --check`, hygiene, and no `.rej`/`.orig` debris.
- Canonical closure passed retained host/current validation, deterministic
  145-patch staging, 549 ARM/package actions, ELF/SELF/VPK identity,
  compressed VPK validation, diagnostics, SHA manifest, and retail exclusion.
  Artifact custody: VPK SHA-256
  `1b7407f87b26f745deea4bf9047d1594cf14301a65c814fd53852520634ae06f`;
  packaged SELF SHA-256
  `b838cce455fc440b45c4cea4187d5f0589cb1ab97418d26f00d31c6da9b16804`;
  ELF SHA-256
  `8cf74768588f49aaa905c80bc5cbcb86216f4505c9d9c694d89025715475e814`;
  diagnostics ZIP SHA-256
  `d59e240e68b16418f30f8a12a3feaf8e9154794659add5f6321a7d01a103d1a5`.
- Dev97 has not been copied to, installed on, launched on, or visually
  accepted on a Vita. No Dev97 screenshot/video exists. The next physical gate
  must verify fast visible bootstrap, readable intro/menu text, paced intro
  A/V, loading progress during M00 load, readable gameplay dialogue/HUD/pickup
  text, target-box alignment, M00 stability including the HMVV approach, frame
  time, and Start/pause/exit behavior.

## 2026-08-31 — Dev96 canonical source/build candidate; no physical action

`[██████████] 10/10 current evidence gates complete; no Vita deploy or launch`

- Source-only work continued under the user's no-physical-test window. Dev96
  advances identity to `A3.5-dev96` and targets the retained Dev87 frontend,
  dialogue, HUD, pickup, loading, intro-A/V, startup-black, HMVV, and Start
  failure set without touching the Vita filesystem. It preserves Dev95 and
  adds UTF-16-safe Vita wrappers for `wcsncmp`, `wcsncpy`, `wcschr`, and
  `wcsstr` so original Windows 16-bit `WCHAR` text does not pass into libc
  functions that expect a different `wchar_t` ABI.
- Validation passed: short-wchar/loading/frontend/runtime/indexed-state source
  contracts 41/41; candidate identity/staging/frontend/loading/runtime/
  indexed-state/short-wchar contracts 54/54; UTF-16 host helper selftest 16/16;
  host interactive M00/menu route two-cycle PASS with `STRINGS.TDB` loaded and
  six main-menu translations valid/renderable; fast Dev96 candidate closure;
  deterministic 145-patch staging; and canonical
  `bash ./tools/build.sh` closure in
  `logs/a35-dev96-20260831-065932-build.log`.
- Canonical closure passed retained host/current validation, deterministic
  staging, 549 ARM/package actions, ELF/SELF/VPK identity, compressed VPK
  validation, diagnostics, SHA manifest, and retail exclusion. Artifact
  custody: VPK SHA-256
  `226767912ca4e6be9d582811c814155bb37a2a110dcb09c76eeaacd73202ad03`;
  packaged SELF SHA-256
  `05699ebac1ce5f19270f32dc9069e7c5e5400524f774c71135b2b69a4e821613`;
  ELF SHA-256
  `2b1498b0081c77738bf4a0450a0a938580e04af240b32fddd26d977179e2a768`;
  diagnostics ZIP SHA-256
  `6cf3885d8c52b17010230d003f98728b3602c45d0cb379d383ed21da2fbf7cea`.
- Dev96 has not been copied to, installed on, launched on, or visually
  accepted on a Vita. No Dev96 screenshot/video exists. The next physical gate
  must verify fast visible bootstrap, readable intro/menu text, paced intro
  A/V, loading progress during M00 load, readable gameplay dialogue/HUD/pickup
  text, target-box alignment, M00 stability including the HMVV approach, frame
  time, and Start/pause/exit behavior.

## 2026-08-31 — Dev95 canonical source/build candidate; no physical action

`[█████████░] 9/10 current evidence gates complete; no Vita deploy or launch`

- Source-only work continued under the user's no-physical-test window. Dev95
  advances identity to `A3.5-dev95` and targets the retained Dev87 frontend,
  loading, HUD/text, intro-A/V, and startup-black failures without touching
  the Vita filesystem. It preserves Dev94's startup framebuffer retention,
  synchronous loading-presenter callbacks, deferred indexed Render2D state,
  HUD `Think()` presentation scope, BINK audio-pressure frame dropping, and
  host main-menu translation validation. It then scopes
  `MessageWindowClass::On_Frame_Update()` and
  `MessageWindowClass::Update_Window_Rectangle()` through the Vita
  gameplay-HUD presentation guard so update-time dialogue/message layout and
  cached glyph geometry are generated in the same presentation space as render.
- Validation passed: deterministic 145-patch staging; focused identity,
  staging, loading, runtime, original-frontend/BINK, indexed-state, and
  fast-build contracts 52/52; implementation contracts 43/43; host interactive
  M00/menu route two-cycle PASS with `STRINGS.TDB` loaded and six main-menu
  translations valid/renderable; fast Dev95 candidate closure with 93 focused
  tests; and canonical
  `bash ./tools/build.sh` closure in
  `logs/a35-dev95-20260831-062728-build.log`.
- Canonical closure passed retained host/current validation, deterministic
  staging, 549 ARM/package actions, ELF/SELF/VPK identity, compressed VPK
  validation, diagnostics, SHA manifest, and retail exclusion. Artifact
  custody: VPK SHA-256
  `2c4185a62fe298184c0c0de6a83c261863f590ddeeea2732005a5b077cb5df24`;
  packaged SELF SHA-256
  `36329de9a2dc008ae199b7dee5aaba0297988e7fc74e0159b4d69830afba3cfe`;
  ELF SHA-256
  `a046df7f4820907e7468cc03c4db92aed07808f601415d234b3746d6deefa5d2`;
  diagnostics ZIP SHA-256
  `32167907c047ce977f023f1a272e8f2dfe65347d61e86aae172a03ed12b55e0e`.
- Dev95 has not been copied to, installed on, launched on, or visually
  accepted on a Vita. No Dev95 screenshot/video exists. The next physical gate
  must verify fast visible bootstrap, readable intro/menu text, paced intro
  A/V, loading progress during M00 load, readable gameplay dialogue/HUD/pickup
  text, target-box alignment, M00 stability including the HMVV approach, frame
  time, and Start/pause/exit behavior.

## 2026-08-31 — Dev93 canonical source/build candidate; no physical action

`[████████░░] 8/10 current evidence gates complete; no Vita deploy or launch`

- Source-only work continued under the user's six-hour no-physical-test window.
  Dev93 advances identity to `A3.5-dev93` and targets the retained Dev87
  frontend/HUD/startup failures without touching the Vita filesystem: native
  bootstrap/status output is held and repainted before filesystem/pre-cache
  work, original Render2DSentence text atlas allocation now uses width by
  height instead of width by width, glyph buffers are cleared before use, text
  atlas U/V coordinates scale independently, bounded text-atlas/dialog-template
  diagnostics are emitted for missing menu/dialogue/HUD glyphs, and gameplay
  HUD/TextDisplay Render2D presentation now scopes to native 960×544.
- Validation passed: deterministic 143-patch staging; focused original
  frontend/loading/runtime/texture/conversation diagnostics contracts 48/48;
  full `python3 -m unittest discover tools` 219/219 before canonical build;
  `verify_public_docs`, `verify_repo_hygiene`, JSON syntax, and
  `git diff --check` before report refresh.
- Fast candidate and canonical `bash ./tools/build.sh` both passed. Canonical
  closure passed retained host/current validation, deterministic 143-patch
  staging, 549 ARM/package actions, ELF/SELF/VPK identity, compressed VPK
  validation, diagnostics, SHA manifest, and retail exclusion in
  `logs/a35-dev93-20260831-050614-build.log`.
- Dev93 artifact custody: VPK SHA-256
  `a2af15eb6432922b4982387ccdee8261b3535e109d84714f8f47c3fadae373ac`;
  packaged SELF SHA-256
  `5244370a462065296b26fc784cbb3b5d2ce83395df7dfbab850ffd10652f2c78`;
  ELF SHA-256
  `5dc42428484c7342db229e21cea99761ecc39708b554937b289a49df25beaf61`;
  diagnostics ZIP SHA-256
  `beddfbbf4f11b63e37ed7fa8b73916a7aa99c1c456c9629efd0938d03d6c000c`.
- Dev93 has not been copied to, installed on, launched on, or visually accepted
  on a Vita. No Dev93 screenshot/video exists. The next physical gate must
  verify fast visible bootstrap, readable intro/menu text, paced intro A/V,
  loading progress, HUD/pickup/dialogue text, target-box alignment, M00
  stability including the HMVV approach, frame time, and Start/pause/exit
  behavior.

## 2026-08-31 — Dev92 canonical source/build candidate; no physical action

`[████████░░] 8/10 current evidence gates complete; no Vita deploy or launch`

- Source-only work continued under the user's six-hour no-physical-test window.
  Dev92 advances identity to `A3.5-dev92` and targets the retained Dev87
  frontend/HUD failure without touching the Vita filesystem: FreeType glyph
  measurement now includes advance plus bitmap bearings before rasterization,
  `StyleMgr` readiness probes require visible glyph columns, unchanged retail
  BINK uploads are capped at 320×240 with a lower per-update budget and bounded
  update iterations, movie audio resampling uses the decoder channel layout
  with a fallback, and target-box diagnostics now log projected clip-space,
  logical render resolution, device resolution, and camera aspect.
- Pre-build validation passed: deterministic staging, focused runtime/loading/
  original-frontend/conversation/input/gallery/texture contracts 60/60, and
  `git diff --check`.
- Canonical `bash ./tools/build.sh` passed retained host/current validation,
  deterministic 140-patch staging, 549 ARM/package actions, ELF/SELF/VPK
  identity, compressed VPK validation, diagnostics, SHA manifest, and retail
  exclusion in `logs/a35-dev92-20260831-042733-build.log`.
- Dev92 artifact custody: VPK SHA-256
  `16aa490ecbe733f6053212d8d0f9aa0dc2e3ea5e9d7a701d545c2c20b779adf3`;
  packaged SELF SHA-256
  `08e89f0788652746a7c7d7590ee1bdbfaafccfd0e8c58a33266b0f37a305dae1`;
  ELF SHA-256
  `fe945697e1bdf6165ef2afc8e23014f7a2b5cda6be3a8c4811acfd147ad3f411`;
  diagnostics ZIP SHA-256
  `5b24fbc953037ecfab48ab87a38e489ad5702c8d8d52ead15f0903ece1f324be`.
- Dev92 has not been copied to, installed on, launched on, or visually accepted
  on a Vita. No Dev92 screenshot/video exists. The next physical gate must
  verify readable intro/menu text, paced intro A/V, loading progress,
  HUD/pickup/dialogue text, target-box alignment, M00 stability including the
  HMVV approach, frame time, and Start/pause/exit behavior.

## 2026-08-31 — Dev91 canonical source/build candidate; no physical action

`[██████░░░░] 6/10 current evidence gates complete; no Vita deploy or launch`

- Source-only work continued under the user's six-hour no-physical-test window.
  Dev91 advances identity to `A3.5-dev91` and targets the returned frontend/M00
  failures without touching the Vita filesystem: FreeType empty-bitmap glyphs
  now remain valid spacing glyphs, `StyleMgr` probes require visible pixels,
  startup pre-cache artificial holds are reduced to a one-second visible delay,
  unchanged retail BIK uploads are downscaled to 480×360 with a six-buffer audio
  startup reserve and faster late-frame dropping, original loading progress gets
  bounded catch-up renders when phase progress changes, and M00 vehicle
  transition/update/proximity diagnostics are added for the reported HMVV
  freeze.
- Pre-build validation passed: focused runtime/loading/original-frontend/
  conversation/input contracts 40/40, identity precheck for `DEV91`, and
  `git diff --check`.
- Canonical `bash ./tools/build.sh` passed retained host/current validation,
  deterministic 139-patch staging, 549 ARM/package actions, ELF/SELF/VPK
  identity, compressed VPK validation, diagnostics, SHA manifest, and retail
  exclusion in `logs/a35-dev91-20260831-035521-build.log`.
- Dev91 artifact custody: VPK SHA-256
  `20f561ebcdf534ea71da6e421ab47811c99a9bdce14dac84dd7f99481f4c8768`;
  packaged SELF SHA-256
  `42e85952ce85975e05e1385414f9d43ed35e4330a2a91325737c0f412de6c219`;
  ELF SHA-256
  `47cdcc15c57b1efc8bc2da8995e902b4d0e580143091e70b6818198c1a51169e`;
  diagnostics ZIP SHA-256
  `2ac5fc16970e4b1689a91a92e90dd2e6260cd70313136a7e952b4979d6efe767`.
- Dev91 has not been copied to, installed on, launched on, or visually accepted
  on a Vita. No Dev91 screenshot/video exists. The next physical gate must
  verify readable intro/menu text, paced intro A/V, loading progress,
  HUD/pickup/dialogue text, target-box alignment, M00 stability including the
  HMVV approach, frame time, and Start/pause/exit behavior.

## 2026-08-31 — Dev90 local source/build candidate; no physical action

`[████░░░░░░] 4/10 current evidence gates complete; no Vita deploy or launch`

- Source-only work continued under the user's no-physical-test window. Dev90
  keeps Dev88/Dev89's shared indexed-glyph, BINK-audio reserve, frontend-scope,
  bootstrap, pre-cache, and Render2D texture-state work, then adds: a persistent
  debug/status screen through original engine setup before VitaGL handoff,
  aspect-preserved 640×480 maximum BINK uploads for the unchanged 800×600 retail
  movies, synchronous M00 loading-progress callbacks, hardened retail font
  reads and FreeType glyph atlas clipping/clearing, gameplay Start-to-ESC
  suppression, and rollback of Dev89's target-box native-coordinate override to
  original HUD logical-space ownership.
- Focused validation passed: 23/23 runtime/loading/original-frontend/input
  contracts. Canonical `bash ./tools/build.sh` passed retained host/current
  validation, deterministic 138-patch staging, 549 ARM/package actions,
  ELF/SELF/VPK identity, compressed VPK validation, diagnostics, SHA manifest,
  and retail exclusion in `logs/a35-dev90-20260831-032019-build.log`.
- Dev90 artifact custody: VPK SHA-256
  `76766b787869693887428272914f646f92cae50d5009eaab1bb72f8071cc3568`;
  packaged SELF SHA-256
  `35dcbff8cef5d8aa06c291364f22592e2f17c81d16019a79ae95e2a434f2f2d2`;
  ELF SHA-256
  `c48286ebdc2595584c4c2b8d68940cd739c2bd6071ca686e77479faff5d4a698`;
  diagnostics ZIP SHA-256
  `1819fb1575c27063e2cdeec07650e65b1bd889049e12227df1101ec43c0a1772`.
- Dev90 has not been copied to, installed on, launched on, or visually
  accepted on a Vita. No Dev90 screenshot/video exists. The next physical gate
  must verify readable intro/menu text, paced intro A/V, loading progress,
  HUD/pickup/dialogue text, target-box alignment, M00 stability including the
  HMVV approach, frame time, and Start/pause/exit behavior.

## 2026-08-31 — Dev89 local source/build candidate; no physical action

`[████░░░░░░] 4/10 current evidence gates complete; no Vita deploy or launch`

- Source-only work continued under the no-physical-test boundary. Dev89 keeps
  Dev88's shared indexed-glyph texture-stage fix and real BINK audio reserve,
  then adds: original frontend 800×600 render/presentation scoping, real
  `StyleMgr` font glyph validation before menu input, multiple retail
  Regatta/Arial font filename fallbacks, native bootstrap display flushing
  before filesystem/cache work, expanded UI/HUD/subtitle/pickup/shadow/POG/M00
  pre-cache touches, Render2D texture-stage-1 clearing before text/icon draws,
  late BINK video-frame dropping after the first visible frame, and
  native-WW3D coordinate scoping for camera-projected target boxes.
- Focused validation passed: 19/19 runtime/loading/original-frontend
  contracts plus `git diff --check`. Canonical `bash ./tools/build.sh` passed
  retained host/current validation, deterministic 138-patch staging, 549
  ARM/package actions, ELF/SELF/VPK identity, compressed VPK validation,
  diagnostics, SHA manifest, and retail exclusion in
  `logs/a35-dev89-20260831-024834-build.log`.
- Dev89 artifact custody: VPK SHA-256
  `e2754588124910eeea526c056d004986f48f60491ab1a529f6a513248f0757a2`;
  ELF SHA-256
  `acd2a60edb65b7cf415000ee1a114a8cbfd96c999ddbed99685900437ca165f9`;
  diagnostics ZIP SHA-256
  `7bc5d18d1f1607cf10e0aee371f51ac4d73f1fe58f69cef60ab9ac86796b9038`.
- Dev89 has not been copied to, installed on, launched on, or visually
  accepted on a Vita. The next physical gate must verify readable intro/menu
  text, paced intro A/V, loading progress, HUD/pickup/dialogue text,
  target-box alignment, M00 stability including the HMVV approach, frame time,
  and Start/pause/exit behavior.

## 2026-08-31 — Dev87 follow-up retains frontend/HUD failure

`[████░░░░░░] 4/10 current evidence gates complete; no build or Vita mutation`

- User physical observation: original menu text is still absent; ammo and
  health text are mangled; the NPC targeting/bounding-box indicator is further
  right of the NPC; and an opaque black screen remains before the pre-warm/
  pre-cache routine. These add to the retained slow/buzzy intro and empty
  dialogue-box failures.
- No source diagnosis, build, deployment, title launch, or Vita filesystem
  modification is implied by this report. Dev88 remains local-only and held.
- A full MP4 player cannot be embedded in GitHub Markdown: the authenticated
  GitHub renderer strips a tested `<video>` element. The user authorized the
  public Pages route; a dedicated `gh-pages` branch with exactly the MP4,
  player, and poster was pushed, but GitHub rejected Pages creation with HTTP
  422 because this private repository's current plan does not support it. The
  repository was not made public; no public player is live.
- The user has authorized the exact recording for unlisted YouTube hosting,
  which can supply the required functional embedded player without exposing the
  repository. This workspace currently has no connected YouTube upload
  capability; no upload has been attempted.
- Next: connect the authorized upload account, publish the exact verified MP4
  as unlisted with failure-context metadata, verify its player, and link it
  from the gallery/evidence record.

## 2026-08-31 — Dev87 finalized recorder recovered; gallery evidence in publication

`[████░░░░░░] 4/10 current evidence gates complete; no build or Vita mutation`

- The user finalized the installed recorder with L+Start and opened VitaShell
  FTP. Read-only enumeration found
  `ux0:/video/eg/2026-08-31_004224.mp4`, 44,746,182 bytes. The MP4 was pulled
  without changing the Vita and retained locally under
  `build/device-evidence/a35-dev87-video-return-20260831T060240Z/`; local
  SHA-256 is `e6f10ac1add71090bfa83246f4829b668d2d7629f25e5c0f3dfd1eb09ea44aaf`.
- Inspection confirms a 200.917-second 640x368 physical-Vita H.264/AAC
  recording with sustained M00 exterior, war-factory, and interior gameplay.
  Six settled stills are selected for the gallery. The opening black/HUD-only
  transition was reviewed and excluded rather than used as a screenshot.
- Raw video, transfer scratch data, logs, and dumps remain local-only. The
  Dev87 gallery is a record of actual gameplay evidence, not an acceptance
  claim: missing original menu/dialogue text and poor intro A/V remain failed
  physical gates.
- Publication complete: `origin/main` commit
  `efb9adeeb9d326dae04c76893680968aee0c1fb0` contains the six derived PNGs,
  gallery, inventory, and status update. Next: retain the failed Dev87 gates
  and await explicit direction; Dev88 remains held from every Vita action.

## 2026-08-31 — public documentation/GitHub reconciliation; historical capture campaign prepared

`[████░░░░░░] 4/10 current evidence gates complete; no build or Vita action`

- Public-facing status, build, install, control, evidence, capture, contributor,
  security, conduct, issue-template, and repository-hygiene documentation has
  been reconciled to the returned Dev87 failure and local-only Dev88 candidate.
  It explicitly distinguishes physical Vita evidence from host/package closure
  and does not claim a fabricated gallery update.
- The historical gallery generator now preserves the current capture-completeness
  disclosure and strips workstation-specific paths from regenerated public
  inventory/timeline output. The managed README is no longer overwritten by
  gallery generation.
- Read-only local inventory finds reusable VPKs for every A3.5 dev number from
  dev1 through dev88, plus the A3.1.x and frozen A3.2 checkpoint. The planned
  capture campaign is documented in `docs/HISTORICAL_CAPTURE_CAMPAIGN.md` and
  requires no rebuild. It captures only visibly settled, post-render M00 frames;
  old loading/black frame triggers remain diagnostic evidence, not substitutes.
- Validation: timeline/inventory regeneration, Python syntax, public-document
  link/status validation, repository-hygiene validation, and `git diff --check`
  pass. No device file, retail file, capture provider, executable, or running
  process was changed.
- Next: publish the documentation/GitHub update, then await explicit READY for
  the hash-bound historical device-capture pass. Dev88 remains separately held.

## 2026-08-31 — earlier VDB screenshot route verification; no finalized video at that check

`[████░░░░░░] 4/10 current evidence gates complete; no game rebuild or device mutation`

- The checked-in VDB screenshot client can collect repeated post-render,
  exact-title logical-framebuffer evidence through `capture.screen.v1` (up to
  16 labelled captures per bundle). This is the correct replacement for
  game-timed screenshot retuning.
- The paired Vita currently reports VitaCompanion `1.06+vdbftp1` and advertises
  `screen.v1` only. Its `screen on|off` service controls panel power; it does
  not expose `capture.screen.v1` or `capture.screen.cycle.v1`, so no VDB
  screenshot request can succeed on the current device service.
- The observed red `R` is the separately installed title-scoped
  `RenegadeDemoRecorder`, not VDB screenshot capture. It autostarts an MP4
  recording and finalizes with L+Start or clean module stop; a title crash can
  prevent a usable MP4 from being committed. At this earlier retrieval check,
  forced VDB1 search for `*.mp4` below `ux0:/video` returned no files; the
  negative receipt is retained under the Dev87 evidence root. A later user
  finalization and VitaShell FTP retrieval is recorded above.
- Next: prepare the source-matched exact-title VDB agent/gateway route without
  changing the Vita. Before a future physical session, obtain explicit
  authorization for the new device-side capture provider, then collect and
  publish actual post-render frames and any finalized recorder output. Dev88
  remains local-only until explicit physical-test direction.

## 2026-08-31 — Dev87 return fails frontend gate; Dev88 canonical local-only

`[████░░░░░░] 4/10 current evidence gates complete; no Dev88 device action`

- The Dev87 physical frontend gate fails. The user reports original menu text
  is still missing; original intro movies remain very laggy with buzzy audio;
  and the original grey gameplay dialogue/subtitle box is empty. The returned
  partial log is
  `build/device-evidence/a35-dev87-user-return-20260831T022728Z/a35-dev87-runtime.log`
  (SHA-256 `a01c0b54159fefa2fa4c4ebefdaf181f11330f23e0287f2b426e7cbb1eac911c`)
  and ends at original main-menu activation, so it cannot prove dialogue data
  presence or rendered glyph visibility in M00.
- Dev88 corrects the shared original dynamic indexed-draw state path used by
  `Render2DSentence` menu glyphs and `MessageWindow` subtitle glyphs. It now
  applies the original per-stage texture combiner before emission; no overlay,
  string substitution, or replacement UI is introduced. It also delays BINK's
  audio worker until three real decoded output buffers are queued, rather than
  one, to reduce starvation under observed frame stalls. Retail movies are
  unchanged.
- 54 focused contracts and `git diff --check` passed. Canonical Dev88 passed
  retained host validation, 115 current contracts, deterministic 136-patch
  staging, 549 ARM/package actions, identity/archive checks, diagnostics, and
  retail exclusion in `logs/a35-dev88-20260830-214253-build.log`. VPK SHA-256:
  `be78097b98a3c0a0e9e9cd1fbdb0d5cdb9d7d630145bec8736d7ebad0cf07138`; SELF:
  `cd5726251dbdd33c2d19a97aa83ccc95d992ad6800c945497ec473fe40228fce`.
- Dev88 has not been copied to, installed on, or launched on the Vita. Next:
  after Dev87 ends, retrieve every title-scoped returned screenshot/capture,
  inspect and label it accurately, regenerate the gallery/timeline, publish
  the GitHub update, then wait for explicit direction for a new physical test.
- Dev88 source, focused contracts, canonical identity, and the Dev87 physical
  failure record are published at `origin/main` commit
  `0807c1733ea45993ac8fca9f49858a0daafc83f1` (`Fix Dev88 frontend text and
  BINK audio reserve`). No Dev87 image was present in the title-owned
  `screenshots`/Dev87-window `captures` paths, so the gallery is explicitly
  still pending actual returned image evidence rather than being fabricated.

## 2026-08-31 — dev87 text/resource and BINK-upload candidate; physical observation active

`[█████░░░░░] 5/10 current evidence gates complete; hash-matched user observation active`

- Dev86 is returned physical failure evidence. Its matching runtime log proves
  original BINK, menu, loading, and M00 paths execute; the user still reports
  slow/buzzy intro A/V and missing menu labels. The returned loading-screen
  image is now in the historical gallery with that diagnostic-only label; no
  video was returned or published.
- The original UI text path creates a procedural glyph texture and writes it
  through a surface. The Vita branch was not allocating that texture. Dev87
  restores its existing DX8/Vita allocation path. This is the concrete source
  correction for blank labels, not visual acceptance.
- Dev86's EA BINK timing makes upload the leading measured cost:
  13,476,510 us/202 uploads (68,901 us worst), versus 1,561,800 us video decode
  and 671,221 us audio decode. Dev87 changes only the decoded in-memory upload
  format to RGB565; it neither converts nor modifies retail movie files.
- `tools/build_fast_candidate.sh` passes 89 focused contracts, deterministic
  staging, ARM link, identity, archive integrity, and SHA checks in
  `logs/a35-dev87-fast-20260830-204232-build.log`. VPK SHA-256:
  `7e108cffe2c5c858be66136ab0c0498c3c1ee1377aad6dbf513abf0bbbf60185`.
- Canonical `bash ./tools/build.sh` has now independently passed retained
  host/current contracts, deterministic 136-patch staging, 549 ARM/package
  actions, original-runtime symbols, ELF/SELF/VPK identity, compressed archive,
  SHA manifest, diagnostics, and retail exclusion in
  `logs/a35-dev87-20260830-204706-build.log`. VPK SHA-256 is
  `bbb48f91c879c99e2944497b97a56cbf1e015c7af4a20ed75871bf02bb86e521`; SELF is
  `d7bdadbff7296dad0d5460d0febfe70116502c9a80695bfa3577f6c629f9c596`.
- Source, tests, reports, and the explicitly diagnostic gallery item are
  published to `origin/main` at `015c83bde9653fc9bfc58f1a731eb2492e351558`.
  VPK/ELF/SELF, logs, raw capture, video, diagnostics, dumps, retail data,
  saves, and credentials remain excluded.
- Explicit READY received: dev86 was stopped, backed up locally by matching
  SHA-256, and only `ux0:/app/RNEGA3101/eboot.bin` was replaced. Dev87 VPK and
  staged SELF each hash-match their canonical artifacts in the title-scoped
  user area; installed SELF readback is
  `d7bdadbff7296dad0d5460d0febfe70116502c9a80695bfa3577f6c629f9c596`.
  Zero-input launch is accepted and the app remains running. The provider
  reported non-atomic replacement and no remote backup; the verified local
  dev86 backup is retained at
  `build/device-backups/a35-dev87-install-launch-20260831T022343Z/`.
- No runtime log, capture, recording, dump, plugin, retail-data, or synthetic
  input action has followed launch. The user reports screenshots were taken.
  Next: after the user ends the manual run and returns findings, inventory and
  pull every dev87 screenshot/capture, publish only accurately scoped gallery
  entries, regenerate the timeline, then commit and push the complete update.

## 2026-08-30 — dev86 canonical frontend diagnostic candidate; publication/physical handoff pending

`[████░░░░░░] 4/10 current evidence gates complete; hash-matched user observation active`

- The retained dev85 user return remains a frontend usability failure: very long
  black start, slow/buzzy EA movie, and an original main-menu dialog without
  visible menu items. It is not overwritten or relabeled as success.
- Dev86 removes only the Vita early returns that bypassed the original
  `MainMenuTransitionClass` control-placement path; adds a debug-screen
  bootstrap message before filesystem/retail pre-cache; and prevents BINK from
  submitting a zero-filled audio buffer while it waits for decoded samples.
  End-of-movie logs capture audio/video decode/upload time, waits, output, and
  audio-ring high water to diagnose the remaining pacing fault.
- Canonical `bash ./tools/build.sh` passed in
  `logs/a35-dev86-20260830-195426-build.log`: retained host validation (112
  tests), deterministic 136-patch staging, 549 ARM/package actions,
  original-runtime symbols, ELF/SELF/VPK identity, compressed archive/SHA,
  diagnostics, and retail exclusion. VPK SHA-256 is
  `9a9f36c15f699b72e736f2b2a4b29d4e57537e59c3cfeb5b41f206884b85aa10`; SELF
  SHA-256 is `3b20079eca192cdf2d5869fbc3bfb485ec0528cfa2969f006a60f9567b44b4a8`.
- GitHub source/evidence checkpoint `0c5c543` and canonical closure `a05478a`
  are published. After explicit READY, doctor/capability preflight passed; the
  VPK and staged SELF were VDB1 hash-verified under the Renegade user tree,
  the prior dev85 executable was pulled to a hash-verified local backup, and
  only `ux0:/app/RNEGA3101/eboot.bin` was replaced. Installed SELF readback is
  `3b20079e…7b44b4a8`; title status remained running after 15 seconds.
- No synthetic input was sent and no runtime log, dump, screenshot, or video
  has been pulled. The current user observation must visibly verify
  bootstrap/pre-cache, paced intro A/V, Start skip, and placed WWUI controls.

## 2026-08-31 — dev85 physical frontend return: BINK path reached, usability gate failed

`[█████░░░░░] 5/10 current evidence gates complete; transition/pacing repair next`

- The exact VPK (`299c5f79…33b58`) and SELF (`d26321f2…f62f1`) are VDB1
  hash-verified at the Renegade user-tree and installed-title paths. The prior
  dev84 executable is backed up by matching hash. No unrelated Vita file was
  changed and synthetic input is released.
- User physical observation: long initial black screen; pre-cache/VitaGL
  appeared; the EA intro appeared but was extremely slow with buzzy/laggy
  audio; Start skipped it to a main menu whose items are missing. This fails
  frontend usability.
- The matching `a35-dev85-runtime-user-report.log` SHA-256 is
  `409e30186303fb4cf8e3eef688f2b9104e6aaa3a229dc3c472581bd0efcf2596`.
  It proves EA_WW.BIK completion, R_INTRO.BIK decode/upload, the physical
  Start skip, and original main-menu creation/activation. It also records the
  Vita-only original-main-menu transition bypass, the concrete menu-item lead.
- Next: restore the original transition/control-placement owner, then measure
  and repair BINK pacing/audio. No physical visual claim or media publication
  will be made without returned image/video evidence.

## 2026-08-30 — capture-policy route blocked by stale optional recorder

`[████░░░░░░] 4/10 current evidence gates complete; recorder-isolated startup check next`

- User return: prolonged black screen, diagnostic pre-cache, then crash. The
  exact capture-policy SELF remains installed and hash-verified
  (`555f0c1f...0bbe`); the app is stopped and synthetic input is released.
- The retained 14,139-byte log completes startup pre-cache in 5,023/5,027 ms
  but ends before frontend/M00/capture-policy markers. Two new raw PSP2 cores
  are local-only; their verified title-thread PCs share the previous recorder
  display-hook `+0x15fa` offset, while registers are unavailable.
- Device hash readback proves the active recorder user module is stale
  `8a856e76...`, not the guarded `111d2f4f...` build. This is
  recorder-confounded crash evidence, not a capture-policy or gameplay result.
  `ux0:/video` contains no MP4 to retrieve.
- Next: publish this evidence, make a candidate-scoped backup, replace only
  the title-scoped recorder user helper, re-verify its hash, then run one
  finite zero-input startup observation. Do not infer visual correctness.

## 2026-08-30 — guarded recorder reaches interactive M00; panel evidence pending

`[████░░░░░░] 4/10 current evidence gates complete; live physical observation active`

- The stale recorder helper is locally backed up and the device now verifies
  guarded `111d2f4f...`; the Renegade SELF remains exact `555f...0bbe`. A
  rejected cross-mount replacement made no write; the completed same-mount
  replacement was not reported atomic, so the local backup is retained.
- The guarded run survived the former post-precache failure and reached
  original frontend/menu, tutorial load/finalization, 60 M00 pre-warm frames,
  original player control, Logan conversation/audio, and frame-480 checkpoints.
  Later physical stick/touch samples are observed but not attributed.
- No agent gameplay input was sent; controls were released. The automatic
  screenshot remains disabled and Select was not pressed, so there is no new
  gameplay screenshot, gallery item, or finalized MP4 to publish yet.
- Next: retain the live user observation, collect only returned media/log/dump
  evidence after the user reports it, and then use the measured frame-time/state
  data to select one renderer or pre-warm performance blocker.

## 2026-08-30 — explicit visible-gameplay capture candidate; READY received

`[████░░░░░░] 4/10 current evidence gates complete; hash-matched physical route authorized`

- Dev82 proved that `first-interactive-player-frame` at engine frame 1 is not a
  visual acceptance point. The source now disables that automatic screenshot;
  a Select rising edge is honored only after original tutorial/player control,
  scene/star/camera, all render phases, actual submitted geometry, and zero
  rejected/unsupported submissions. The retained bundle reason is
  `manual-select-visible-gameplay`.
- Canonical `bash ./tools/build.sh` passed in
  `logs/a35-dev84-20260830-182029-build.log`: retained host validation, 111
  tests, 136-patch restaging, 549 ARM actions, required symbols, ELF/SELF/VPK
  identity, compressed archive/SHA, diagnostics, and retail exclusion. New
  VPK SHA-256: `99aa5d5c295da232c535489c5e50c0d6fcc55ef9fe7e1704d63ba3ef1fa3e392`;
  packaged SELF SHA-256: `555f0c1f83b46992b0e349b8c1d2c4500daaeb2d945311926d33f3d824590bbe`.
- The user supplied `READY`. Next: publish this exact source/report identity,
  then replace only the title executable after device-side preflight and a
  hash-bound backup; run the bounded route, press Select only at the visibly
  settled gameplay checkpoint, and retain the returned capture/log/crash
  evidence without claiming any other visible issue resolved.

## 2026-08-30 — dev84 recorder crash classified; GitHub-first pause

`[████░░░░░░] 4/10 current evidence gates complete; no physical launch until READY`

- The user-returned dev84 PSP2 core is hash-retained locally as
  `c42665a0a5a10f8e235b4096d4a1d4dbc2962ca68dcd5bafa8050d7f6cb683d8`.
  Its source-derived fault PC lies in the optional title-scoped MP4 recorder
  display hook, outside the matching Renegade RX segment. It is not evidence
  that the dev84 Start-exit lifecycle repair regressed.
- The recorder patch now passes invalid display notifications through before
  dereference and leaves plain Start to Renegade; L+Start remains the recorder
  finalize control. Zero-fuzz patch application, 5/5 workflow tests, and an
  ARM user-plugin rebuild pass. No finalized MP4 exists under `ux0:/video`.
- Sanitized crash metadata is published in `reports/DEV84_RECORDER_CRASH.md`.
  Raw dumps, logs, VPKs, plugins, captures, video, retail data, saves, and
  credentials remain excluded from Git. The prior pause was released only for
  the current hash-matched capture-policy candidate after the user supplied
  `READY`.
- Next: finish the private GitHub commit/push, then
  replace only the title-scoped recorder helper and run the bounded physical
  isolation check.

## 2026-08-30 — Dev82 returned-frame gallery correction; capture policy defect

`[████░░░░░░] 4/10 current evidence gates complete; no physical launch until READY`

- The initial Dev82 gallery publication was inadequate: it had only two PNG
  copies and a diagnostic-inventory row. It did not visibly surface the
  returned physical evidence in the README or historical timeline. The
  correction now presents all four raw returned capture records, with source
  directories and SHA-256 values, in an expressly diagnostic-only section.
- Direct image/hash review shows three distinct rendered images across the
  four records: two inverted loading presentations; a first-interactive record
  (`t64590857`) that is byte-identical to the full-frame loading image; and a
  black first-interactive frame (`t88041059`) with a partial HUD. No Dev82
  image is presented as a gameplay pass.
- The captured `first-interactive-player-frame` trigger fired at engine frame
  1 (roughly six seconds in the returned summaries), which proves it is an
  engine-ownership marker rather than a visual-stability marker. The next
  source change must delay captures until post-transition world/HUD stability
  and collect several intentionally later frames; do not launch to obtain
  them before the user supplies `READY`.
- Next: validate and push the gallery correction, then trace and repair the
  capture trigger without device interaction.

## 2026-08-30 — dev84 lifecycle correction; publication and physical gate active

`[███████░░░] 7/10 current evidence gates complete; recorded physical gate active`

- User-reported Start crash returned one new candidate-scoped PSP2 dump:
  `981a48faa0b949df02b2126149c45fe379e2a208ea84ac48793ea10ab1f69651`.
  VDB reports a data abort at `0x811d4ab2`; source-derived mapping identifies
  original `cPlayer::On_Destroy()` after Combat mode was prematurely removed.
- Dev84 delays only the Combat-mode removal until after original player/session
  teardown. The focused suite passed 35/35; the fast ARM package passed 86
  contracts in `logs/a35-dev84-fast-20260830-162553-build.log`, with content
  ID `EP9000-RNEGA3101_00-RENGADEVITADEV84`.
- Added the returned loading and first-interactive physical screenshots to the
  generated diagnostic gallery. They are failed visual evidence, not an alpha
  acceptance claim. Title-scoped `ux0:/video` has no finalized MP4 currently.
- Canonical `bash ./tools/build.sh` passed in
  `logs/a35-dev84-20260830-163409-build.log`: retained host validation, 111
  tests, deterministic 136-patch restaging, 549 ARM actions, ARM/VPK identity,
  compressed archive/SHA, diagnostics, and retail exclusion. VPK SHA-256 is
  `6352b0e23a51e6943f2992843c97b8a07b9311877bffb69eeed06518e33e8051`; SELF
  SHA-256 is `3c6304cc5fe13dbaf36ea27c6f32fc5fdac9a05c852e0416e519e42eb135d896`.
- Next: commit and push source plus gallery evidence to the private GitHub
  repository, then deploy only this hash-matched dev84 candidate for physical
  confirmation.
- Deployed after the first publication: VPK
  `6352b0e23a51e6943f2992843c97b8a07b9311877bffb69eeed06518e33e8051` is
  hash-verified in the title user tree and SELF
  `3c6304cc5fe13dbaf36ea27c6f32fc5fdac9a05c852e0416e519e42eb135d896` is
  hash-verified at the installed eboot path. The prior dev82 executable and
  tai config have candidate-scoped backups. A recorder was added only to
  `ur0:/tai/` `*KERNEL` and `*RNEGA3101`, verified after reboot, and dev84 has
  launched running with all synthetic input released. Await the user’s new
  findings/Start exit before pulling logs, screenshots, or the finalized MP4.

## 2026-08-30 — dev83 visual-correction candidate; canonical build active

`[██████░░░░] 6/10 current evidence gates complete; canonical source/build gate active`

- Preserved candidate-scoped dev82 runtime log, startup-precache receipt,
  phase-labelled captures, app status, installed SELF receipt, and a
  snapshot-only crash inventory after the user reported findings. The title
  remained running with the expected dev82 SELF; no new matching dump was
  pulled.
- Physical/source correlation identified two bounded renderer corrections:
  remove the additional `loadscreen_*` V flip after the original Targa/DX8
  path, and scope the centered 640x480 presentation rect to the original 2D
  owners rather than all of `CombatManager::Render()` (which includes world
  rendering). The new Combat touch is a deterministic zero-fuzz staging patch;
  no upstream source was changed.
- `logs/a35-dev83-fast-20260830-160756-build.log` passed 86 focused contracts,
  136-patch restaging, ARM link/package, package identity/content ID,
  compressed archive/SHA checks, and retail exclusion. Dev83 is a distinct
  fast candidate; dev82 physical evidence remains immutable.
- Next: run the canonical build, retain full artifacts and diagnostics, then
  perform the next bounded hardware test only with the resulting hash-matched
  dev83 package. Bink re-enable and broader precaching remain deferred pending
  a fixed replay and measurements.

## 2026-08-30 — dev82 installed and running; awaiting user findings

`[██████░░░░] 6/10 current evidence gates complete; hands-on physical gate active`

- VDB package installation is unavailable on the current command surface
  (`CAPABILITY_MISSING app.query.v1`), but no failed package attempt replaced
  the executable. The exact VPK is uploaded and VDB1 hash-verified at
  `ux0:/data/renegade/user/RenegadeVita-A3.5-dev82.vpk`.
- Under the title-scoped authorization, the verified packaged SELF was staged
  in the same user tree and used to replace only
  `ux0:/app/RNEGA3101/eboot.bin`. The prior
  `3e9d4ad5...` executable is locally backed up; VDB1 now reports installed
  SELF `36235779e4fd94886e913a23b4ea203e728612cd90114dc5b2d8fad73145120a`.
- `RNEGA3101` launched successfully and its app-status-only check remains
  running after 15 seconds. No synthetic input was sent and no runtime logs,
  captures, recordings, or dumps have been pulled.
- Next: await the user's observed behavior. After findings are reported, pull
  only the matching runtime artifacts and update the physical evidence gate.

## 2026-08-30 — dev82 canonical CONTENT_ID package respin

`[█████░░░░░] 5/10 current evidence gates complete; physical launch gate active`

- The previous canonical VPK (`2d05da8f...`) is preserved and its VDB install
  receipt confirms `VPK_SFO_INVALID` due to an empty SFO `CONTENT_ID`; no Vita
  executable replacement occurred in that attempt.
- A narrow CMake/package correction now sets
  `EP9000-RNEGA3101_00-RENGADEVITADEV82` and checks it in both canonical and
  fast VPK workflows. The canonical run
  `logs/a35-dev82-20260830-153141-build.log` passed host fingerprints, 111
  tests, deterministic staging, ARM link/package, identity, archive/SHA,
  diagnostics, and retail exclusion.
- The current physical candidate is VPK
  `d9a0cc027be2278eb26d4d056dfeec974aff52e4f11f95c5b66fe87e982d3fad` and
  packaged SELF
  `36235779e4fd94886e913a23b4ea203e728612cd90114dc5b2d8fad73145120a`.
  It has not yet been installed or launched. The current device executable is
  backed up under
  `build/device-backups/a35-dev82-install-launch-20260830-202256/`.
- Next: re-admit the stopped device, install and verify only the exact current
  candidate, then launch without synthetic input. After user findings arrive,
  pull matching runtime artifacts; until then, poll only app/crash status.

## 2026-08-30 — dev82 read-only physical-readiness reconciliation

`[████████████] 12/12 canonical source/build gates complete; physical gate pending`

- Read-only evidence at
  `build/device-evidence/a35-dev82-readiness-20260830-201630/` proves the
  paired physical Vita is reachable and `RNEGA3101` is stopped. The control
  plane reports a read-only authenticated VDB1 debugger and the VitaCompanion
  network transport; no upload, install, launch, input, or device-side write
  was performed.
- Device identity: `ux0:/app/RNEGA3101/eboot.bin` is SHA-256
  `3e9d4ad5a7b90a2f4f4e1fed5177e096aa81851b1967fc86eb4517749e831a04`, which
  does not match the current dev82 packaged SELF
  `08a27d1c8b374171afeb1bc1f1bf1f7a1e0c914a56738a84f3ec3c2e784bf11b` or the
  current VPK SHA-256
  `2d05da8f4868cbaa6a6818c8eecf18026ac655f52ca1ca5b788953dd67d5089b`.
  The pulled runtime log is a 222,309-byte stale append log (SHA-256
  `9311414d5ffb3b4c531bfcea19c8a2158bf30c3b589989113d35e7270824063d`), and
  `a35-dev82-startup-precache.txt` is absent.
- Consequence: existing physical dev82 observations do not validate the
  current visible-precache/aspect-preservation/HUD-presentation/texture-cache
  artifact. The first next physical gate is a hash-matched current-VPK manual
  install followed by phase-labelled M00 observations and both runtime/receipt
  returns; automatic deployment remains disabled.

## 2026-08-29 — dev82 HUD-presentation visible-precache candidate

`[██████████] 12/12 canonical source/build gates complete`

- Runtime boundary: the current dev82 VPK now runs a visible
  pre-cache/pre-warm/pre-compute phase before intro movies, menu navigation, or
  M00 gameplay input. It indexes the retained original MIX filename tables,
  writes persistent M00/M01 cache-index files under
  `ux0:data/renegade/cache/`, touches critical startup movie/menu/loading/M00
  files through the original FileFactory/MIX owners, keeps input disabled
  during that phase, displays for at least five seconds, reports movie-file
  availability, and logs
  `startup-precache begin`, per-file `startup-precache touch`,
  `startup-precache visible hold`, receipt-write, and `startup-precache
  complete` breadcrumbs. It also writes
  `ux0:data/renegade/user/logs/a35-dev82-startup-precache.txt` for the
  physical return.
- Runtime visual fixes: original HUD/TextDisplay/radar/sniper/bounding-box
  owners now run under the authored 640x480 Render2D coordinate space and a
  centered aspect-preserved native presentation rect while the world remains
  native 960x544. Direct DX8/Bink GL texture uploads invalidate the renderer
  texture-bind cache before original mesh draws resume. The original loading
  screen uses the same aspect-preserved native presentation rect (`117,0
  725x544`) instead of stretching 640x480 content to the full panel. This
  specifically targets the reported wrong HUD/loading placement and stale
  character texture reuse such as face textures appearing on Havoc legs.
- Validation: focused pre-cache/loading/skin/texture/frontend/input contracts
  passed 71/71, fast candidate `logs/a35-dev82-fast-20260829-042551-build.log`
  passed 86 focused tests, `git diff --check` passed, and canonical
  `bash ./tools/build.sh` passed in
  `logs/a35-dev82-20260829-050854-build.log` with 111 host unittest checks,
  deterministic 135-patch restaging, DDS/TGA alias 11/11, render-state 13/13,
  ARM link/package, identity, compressed VPK validation, diagnostics bundle,
  SHA manifest, and retail exclusion.
- Artifact: `dist/RenegadeVita-A3.5-dev82.vpk` SHA-256 is
  `2d05da8f4868cbaa6a6818c8eecf18026ac655f52ca1ca5b788953dd67d5089b`;
  ELF SHA-256 is
  `02b20a3074ed21f3638fc1051548c512d0fce957e7be43812c5fc2e016a7e069`;
  MAP SHA-256 is
  `10a7f914e9b3d3da8c5e6c30f956f61e419b0cda79b54584dd7258687981f843`;
  diagnostics bundle SHA-256 is
  `5e8b60c8719036b96255296804a9a9d225327d5d7458db119464dd4ee8565116`.
- Boundary: this newest `2d05da8f...` VPK has not yet been uploaded to Vita. The
  earlier user-authorized `9e67b02c...` upload predates the visible startup
  pre-cache/HUD/texture-cache work and must not be treated as the current
  artifact. A 2026-08-29 upload probe at
  `build/device-evidence/a35-dev82-upload-probe-20260829-052650/` verified the
  current VPK hash, scanned known PS Vita/PSTV and ARP-visible FTP endpoints,
  and found no open VitaShell FTP service. VDB `doctor` passed locally, but
  `status` and VitaCompanion/VitaShell port probes for `10.0.0.202` and
  `10.0.0.186` were disconnected/no-route/closed, so no current VPK transfer
  occurred.
  `tools/upload_dev82_current_vpk.sh --scan-arp` now provides a repeatable
  hash-checked upload/probe path for the next reachability window.
  Dev82 remains physically pending; return both `a35-dev82-runtime.log` and
  `a35-dev82-startup-precache.txt`, and check loading telemetry for
  `native_presentation_x=117`, `native_presentation_width=725`,
  `logical_to_native_fullscreen=false`, and `aspect_preserved=true`.
- Vita3K pre-cache evidence: previous 04:28 installed-title run
  `build/vita3k-evidence/a35-dev82-20260829-044413-canonical-cache-index-precompute/`
  imported the `cc19ce1a...` VPK payload, updated installed `eboot.bin` to
  SHA-256 `eb8585c88e9425e22d12bce8195a2cbc853c4906f882f24c23d82c075dd48f5b`,
  and produced `a35-dev82-startup-precache.txt` with `pass=1`,
  `archives=4/4`, `required_files=14/14`, `movie_files=3/3`,
  `cache_indexes=2/2`, `cache_entries=315`, `elapsed_ms=5001`,
  `visible_minimum_ms=5000`, and
  `before_frontend/before_movies/before_gameplay=1`. Runtime cache health then
  reported `M00_Tutorial.mix` valid with 84 cached entries and `M01.mix` valid
  with 231 cached entries. This is emulator evidence for the pre-cache
  implementation inherited by the current build; it predates the 05:08 HUD
  native-presentation adjustment and does not physically accept dev82.

## 2026-08-28 — dev82 M00 tutorial plus retail frontend/Bink candidate

`[██████████] 12/12 canonical source/build gates complete`

- Runtime boundary: dev82 keeps the dev48-dev81 audio, dialogue, texture,
  material, and render-state chain, then expands the physical-test fixes with
  original `CombatGameModeClass` post-load finalization, building/radar
  initialization, `On_Game_Begin`, texture-loader continuation, shader-cache
  setup, single-bar loading/prewarm progress, and synchronized
  640x480-to-960x544 viewport state. It also integrates the external
  `feature/a35-dev82-retail-frontend` worker commit
  `e7a7fa82fa90981e160035a81ff029169f3412cc`, routing the original
  `MovieGameModeClass`, `MenuGameModeClass2`, `RenegadeDialogMgrClass`, main
  menu dialogs, WWUI controls, and Tutorial launch latch into the existing M00
  path.
- Movie boundary: active supersedes the worker's fail-closed Bink stub with a
  Vita FFmpeg Bink provider, but realtime playback is disabled in this physical
  candidate after black-screen/audio-underrun evidence so the original menu/M00
  route is not blocked by slow movie decode. The canonical ELF retains
  `BINKMovie::Play`,
  `avformat_open_input`, `ff_bink_decoder`, `ff_binkaudio_dct_decoder`,
  `ff_binkaudio_rdft_decoder`, `swr_convert`, and `sws_scale`. The provider
  retains pending FFmpeg packets across decoder `EAGAIN` and restores GL
  texture0 bind/enable state after movie blits for the later playback retry; no
  proprietary RAD code and no retail movie assets are packaged.
- Visual/UI fixes: gameplay DDS uploads now preserve retail top-down row order,
  passthrough texture-V correction now happens after the original DX8 texture
  transform, `Render2DClass` initializes the dynamic FVF normal and UV1 fields
  used by HUD/loading/subtitle/scope/bounding-box draws, and `Render2DClass`
  restores the previous DX8 viewport after fullscreen 2D passes. The original
  loading screen renders status/progress text, HUD/subtitle bounds are
  tightened, sniper scope/icon placement is corrected toward fullscreen Vita
  output, and a visible reload fallback keeps first-person reload motion for
  0.8 seconds while the original weapon state is reload.
- Lifecycle fixes: frontend WWUI/controller input is gated so intro/menu
  navigation cannot also drive gameplay bindings, `TextDisplayGameModeClass`
  initializes after the final `StyleMgrClass` reinitialization, and the
  no-output WWAudio boundary now supplies the original movie temp-disable
  calls used by `MovieGameModeClass`.
- Control map: Triangle is action/use/interact, Square is reload, D-pad
  Left/Right changes weapons without camera turn bindings, D-pad Up/Down zooms
  sniper in/out, front touch maps to the original 640x480 mouse cursor plus
  left click for WWUI/terminal interaction, rear touch toggles first/third-
  person camera, and shoulder buttons are not remapped.
- Validation: focused loading-screen, texture-surface, staging, indexed-state,
  mission-conversation diagnostics, camera-input, and original-frontend
  contracts passed before packaging. The full canonical build passed fresh host
  validation, deterministic restaging, 106 host unittest checks, source
  integration reporting, ARM link/package, identity verification, compressed
  VPK validation, diagnostics bundle generation, SHA manifest verification,
  retail exclusion, and symbol/string retention for Bink, render-state,
  reload, texture-V, TextDisplay diagnostics, Render2D viewport restore, and
  Bink packet/texture-state hardening.
- Source report: the canonical integration report records 506 original Westwood
  translation units plus one staged original-owner extraction, 26 Vita
  platform/renderer/validation/developer files, 6 A4 frontend/Bink boundary
  files, 52 compatibility headers, 134 active deterministic patch files, and
  pristine upstream.
- Artifact: `dist/RenegadeVita-A3.5-dev82.vpk` SHA-256 is
  `9e67b02cae9ae8d26e146d9fbd72694c5848d057e7aeb17b87a65f088240132c`;
  ELF SHA-256 is
  `4bd3f9375e9176215dcc90385f89a5f11e0810773cc98b7c5b78c6fcb001f0f6`;
  MAP SHA-256 is
  `f56321bc46805433a7826317d9953758dad4e3259c258ad34ad00b07e81b4ec9`;
  diagnostics bundle SHA-256 is
  `e157284da790e7df6492991ad78c4e9f78aaf39deac6ed9f7e5248f9fb92ddf7`.
- Minimum deliverables audit: `reports/A35_DEV82_MINIMUM_DELIVERABLES.md`
  records source/build/artifact requirements as PASS and keeps hardware-only
  observations explicitly PENDING.
- Historical visual evidence: `docs/HISTORICAL_SCREENSHOT_TIMELINE.md`
  publishes 171 GitHub-renderable PNGs from `build/device-evidence/`, read-only
  VitaShell FTP pulls, targeted Vita3K AppData checks, and older A3.1 captures
  from `/mnt/e/Projects/RenegadeVitaBuilder/Vita Logs/`. The README and quick
  timeline now show only actual gameplay/world/detail frames, including NPC
  detail crops from dev13 and dev19. Diagnostic-only builds and black/logo,
  magenta, and loading frames remain in the complete manifest and inventory,
  with only one displayed loading-screen regression reference.
- Demo capture workflow: the optional non-USB PSVITA/PSTV recorder builds from
  pinned `Rinnegatamante/Vita-MP4-Recorder@60c966a75356ea9a95f79479a3e647283586cf11`
  with a Renegade title-scoped patch and a local `sceMp4Rec` compatibility
  header when the SDK header is absent. Built artifacts are
  `dist/RenegadeDemoRecorder-A3.5-dev82.suprx`
  SHA-256 `8a856e76b99654b1d21fde65b8040c41cc29225da91076631b5ee76be564270d`
  and `dist/RenegadeDemoRecorder-A3.5-dev82.skprx`
  SHA-256 `e8a695c08fe348ab8cb1b16f2264fe67d593c3e82a7e61629f61f04d9e88eba5`.
  It is manual-install only; no tai config, plugin, retail data, or VPK content
  was pushed by the build.
- Boundary: on user request, that earlier frontend+Bink VPK was uploaded by
  VitaShell FTP to
  `ux0:/data/renegade/user/RenegadeVita-A3.5-dev82.vpk` on 2026-08-28; a
  follow-up FTP listing found the filename. No install, launch, retail-data
  transfer, or other Vita filesystem mutation was attempted. Dev82 is not
  physically accepted. The next run must check intro movie playback/skip,
  original WWUI menu navigation, Tutorial launch, loading screen
  coverage/text/progress, HUD/subtitle placement, Logan/Sydney/Gunner text and
  audio, character/door/powerup/objective texture orientation, bounding boxes,
  random ground rectangles, reload animation, Triangle gate use, sniper
  scope/icon/zoom, FPS, freeze/crash behavior, clean Start exit, and
  `ux0:data/renegade/user/logs/a35-dev82-runtime.log`.

## 2026-08-28 — dev79 M00 tutorial control/HUD/loading candidate

`[██████████] 12/12 canonical source/build gates complete`

- Runtime boundary: dev79 preserves the dev48-dev78 audio, dialogue, texture,
  material, and render-state chain, then addresses the latest physical report:
  loading-screen aspect/orientation/progress, missing HUD/TextDisplay path,
  camera-Y inversion, action/use mapping, first-person weapon/reload ownership,
  D-pad camera/weapon/objectives controls, textured-skin color handling,
  renderer texture/render-state churn, and gate transition diagnostics.
- Control map: Triangle is action/use/interact, Square is reload, D-pad Down
  toggles first/third person, D-pad Left/Right changes weapons, and D-pad Up
  uses the original EVA/objectives path. Touch and rear touch remain unmapped.
- Validation: focused conversation/loading/route/skin/camera contracts passed
  before packaging. The full canonical build passed retained host-validation
  reuse, deterministic restaging, 83 host unittest checks, source integration
  reporting, ARM link/package, identity verification, compressed VPK
  validation, diagnostics bundle generation, SHA manifest verification, and
  retail exclusion.
- Source report: the canonical integration report records 452 upstream
  original Westwood translation units plus one staged original-owner extraction
  (`staging/commando/loadingscreen.cpp`), 26 Vita
  platform/renderer/validation/developer files, 52 compatibility headers, and
  121 deterministic patch files.
- Artifact: `dist/RenegadeVita-A3.5-dev79.vpk` SHA-256 is
  `0c34f954885f097f422c4f3670ccb3d9b20fc606fb0e9416d898855c92b84d74`;
  ELF SHA-256 is
  `b3483c419750cb33821b16205e04fcc97f969e6dfb6b14290b633066325c23c0`;
  MAP SHA-256 is
  `a37cfdaf00498a0e80874cba71462cbd4cf601cc92d4ee307e60110bd9aa462a`;
  diagnostics bundle SHA-256 is
  `7a155ded66cd82b1c094817d43142a7e5099d8aeec2c888ae9ec7bda61874a37`.
- Boundary: the VPK was manually uploaded to the VitaShell FTP user tree on
  request. No retail data was transferred. Physical acceptance is pending
  returned observations, `ux0:data/renegade/user/logs/a35-dev79-runtime.log`,
  screenshots/captures, and any matching crash dump.

## 2026-08-28 — dev78 original material color authority

`[██████████] 12/12 canonical source/build gates complete`

- Renderer boundary: dev78 preserves dev77 rigid user-lighting precedence and
  removes the remaining non-original near-black textured static material
  fallback from the direct Vita mesh backend. Textured rigid meshes now submit
  the original evaluated material/user-lighting color directly instead of
  replacing black results with ambient, emissive, or forced white.
- Runtime purpose: this matches the original WW3D `Set_Material`,
  `Set_Shader`, and vertex-color authority more closely and leaves bad
  material, lighting, texture, or retail-asset state visible in runtime
  breadcrumbs rather than masking it at the Vita backend boundary.
- Validation: focused indexed render-state, texture-provenance, and skin
  submission contracts passed 24/24. The fast no-deploy candidate passed 66
  focused tests, the original `DDSFileClass` `.tga`-to-`.dds` executable
  contract 11/11, package identity checks, and VPK packaging. The full
  canonical no-deploy build passed retained host-validation reuse, the current
  lightweight render-state contract 13/13, the DDS/TGA alias contract 11/11,
  82 host unittest checks, deterministic restaging, source integration
  reporting, ARM link/package, compressed VPK validation, identity
  verification, diagnostics bundle generation, SHA manifest verification, and
  retail exclusion.
- Source report: the canonical integration report records 451 upstream original
  Westwood translation units plus one staged original-owner extraction
  (`staging/commando/loadingscreen.cpp`), 26 Vita platform/renderer/validation
  files, 119 deterministic patch files covering 238 mechanically patched
  staged upstream paths, 52 compatibility headers, and pristine upstream.
- Artifact: `dist/RenegadeVita-A3.5-dev78.vpk` SHA-256 is
  `c0779b68172d13f6ff057c010697d9b65af210719a2e827de4acbfde61ebbb27`;
  ELF SHA-256 is
  `60257b346f579fb5750fb9e92a56dfeb21b44fbe067309ecced396b62d613978`;
  MAP SHA-256 is
  `c9e3a75257a015c177732f0fa7097ac22cf60a792c229c2bf0ac3937434347c1`;
  diagnostics bundle SHA-256 is
  `ce7772d29c9ae3ed996cc795370244ea747016df6029baedb434023573d86080`.
- Boundary: dev78 has not been physically tested and no Vita deployment was
  attempted. The next hardware run should manually install dev78, verify M00
  sky/fog/ambient/material lighting, texture appearance, muzzle rectangle and
  other alpha cutouts, Logan dialogue text, Logan audible dialogue and timing,
  and route fidelity, then inspect
  `ux0:data/renegade/user/logs/a35-dev78-runtime.log`, especially
  `first original user lighting color source`,
  `first original material lighting`, `first original DX8 fog state`,
  `first original DX8 ambient state`, `texture loaded`, `loaded_dds/tga`,
  `checker_bind`, `invalid_bind`, `unsupported_stages`, and confirm
  `first static material black fallback` does not appear.

## 2026-08-28 — dev77 original user-lighting color source

`[██████████] 12/12 canonical source/build gates complete`

- Renderer boundary: dev77 preserves dev76 material-lighting evaluation and
  restores the original rigid-mesh color1 precedence used by
  `DX8FVFCategoryContainer` / `Vertex_Split_Table`: non-skinned direct
  `MeshClass` submissions now prefer `MeshClass::Get_User_Lighting_Array(false)`
  before falling back to model color array 0 and pass-specific DCG. Skinned
  meshes remain on the original model color-array path.
- Runtime purpose: this keeps precomputed/original user lighting available to
  M00 static and rigid world geometry at the Vita backend boundary without
  moving ownership out of WW3D or inventing a replacement material path.
  The runtime logs the first `first original user lighting color source`
  breadcrumb for hardware review.
- Validation: focused indexed render-state, texture-provenance, and skin
  submission contracts passed 24/24. The fast no-deploy candidate passed 66
  focused tests, the original `DDSFileClass` `.tga`-to-`.dds` executable
  contract 11/11, package identity checks, and VPK packaging. The full
  canonical no-deploy build passed retained host-validation reuse, the current
  lightweight render-state contract 13/13, the DDS/TGA alias contract 11/11,
  82 host unittest checks, deterministic restaging, source integration
  reporting, ARM link/package, compressed VPK validation, identity
  verification, diagnostics bundle generation, SHA manifest verification, and
  retail exclusion.
- Source report: the canonical integration report records 451 upstream original
  Westwood translation units plus one staged original-owner extraction
  (`staging/commando/loadingscreen.cpp`), 26 Vita platform/renderer/validation
  files, 119 deterministic patch files covering 238 mechanically patched
  staged upstream paths, 52 compatibility headers, and pristine upstream.
- Artifact: `dist/RenegadeVita-A3.5-dev77.vpk` SHA-256 is
  `0528357e6b4d47d7c1d8e49fef22faaf6e0bd9980c75403dd43c331cd5bf1252`;
  ELF SHA-256 is
  `18c91bfb2851b9515e82851b058e0dd1dd5eca7f62fb0cb774f3e6ac134e0264`;
  MAP SHA-256 is
  `92622879ef7e5747698927dce14e589ce33043e844da5e3b0cc07f5757e5006a`;
  diagnostics bundle SHA-256 is
  `b73067c8ed507fe7d7769e105bafb1d7bdefe49c8fec72168d650c7073352d38`.
- Boundary: dev77 has not been physically tested and no Vita deployment was
  attempted. The next hardware run should manually install dev77, verify M00
  sky/fog/ambient/material lighting, texture appearance, muzzle rectangle and
  other alpha cutouts, Logan dialogue text, Logan audible dialogue and timing,
  and route fidelity, then inspect
  `ux0:data/renegade/user/logs/a35-dev77-runtime.log`, especially
  `first original user lighting color source`,
  `first original material lighting`, `first original DX8 fog state`,
  `first original DX8 ambient state`, `texture loaded`, `loaded_dds/tga`,
  `checker_bind`, `invalid_bind`, `unsupported_stages`,
  `first original indexed VertexMaterial mapper`,
  `first generated texture coordinates`, `output_stream`,
  `last_output_stream`, `last_stream_mix`, active stream
  position/length/cursor/frames/loops/volume/pan, speech duration/dropoff/
  distance, stream bytes/frames/mix counters, and conversation state if
  dialogue or materials remain incorrect.

## 2026-08-28 — dev76 original material lighting/color-source evaluation

`[██████████] 12/12 canonical source/build gates complete`

- Renderer boundary: dev76 preserves dev75 scene fog/fill/ambient restoration
  and changes the direct Vita `MeshClass` path to evaluate original
  `VertexMaterialClass` diffuse, ambient, emissive, opacity, lighting enable,
  color-source, and `LightEnvironmentClass` contribution rules before emitting
  Vita vertex colors. Pass-specific DCG data remains available as the original
  color1/color2 source fallback instead of becoming an unconditional raw color.
- Runtime purpose: this removes another simplified material shortcut from the
  direct mesh backend while keeping WW3D/Scene/VertexMaterial ownership above
  the Vita boundary. The change is aimed at retail M00 material/lighting
  fidelity and the remaining wrong-color/pink-black diagnostic path without
  introducing a replacement renderer.
- Validation: focused indexed render-state, texture-provenance, and skin
  submission contracts passed 23/23. The fast no-deploy candidate passed 65
  focused tests, the original `DDSFileClass` `.tga`-to-`.dds` executable
  contract 11/11, package identity checks, and VPK packaging. The full
  canonical no-deploy build passed retained host-validation reuse, the current
  lightweight render-state contract 13/13, the DDS/TGA alias contract 11/11,
  81 host unittest checks, deterministic restaging, source integration
  reporting, ARM link/package, compressed VPK validation, identity
  verification, diagnostics bundle generation, SHA manifest verification, and
  retail exclusion.
- Source report: the canonical integration report records 451 upstream original
  Westwood translation units plus one staged original-owner extraction
  (`staging/commando/loadingscreen.cpp`), 26 Vita platform/renderer/validation
  files, 119 deterministic patch files covering 238 mechanically patched
  staged upstream paths, 52 compatibility headers, and pristine upstream.
- Artifact: `dist/RenegadeVita-A3.5-dev76.vpk` SHA-256 is
  `371ed075af325d8909a96b492411f9cbef93d5f6698e627f1aa8b1a2d14c9c38`;
  ELF SHA-256 is
  `321915aed3794fb246c1cdd3ecfd9b5d3b98553c2d41324023b9a5a6b97160cc`;
  MAP SHA-256 is
  `0d000574f7f86e956235666e7bbf581bc1fcb45ef0ee3005fbe174feff2a4b07`;
  diagnostics bundle SHA-256 is
  `a4b836233185a53a9e7f979e15cb19bd2402ad1def3eefd6de81536d44a25b7f`.
- Boundary: dev76 has not been physically tested and no Vita deployment was
  attempted. The next hardware run should manually install dev76, verify M00
  sky/fog/ambient/material lighting, texture appearance, muzzle rectangle and
  other alpha cutouts, Logan dialogue text, Logan audible dialogue and timing,
  and route fidelity, then inspect
  `ux0:data/renegade/user/logs/a35-dev76-runtime.log`, especially
  `first original material lighting`, `first original DX8 fog state`,
  `first original DX8 ambient state`, `texture loaded`, `loaded_dds/tga`,
  `checker_bind`, `invalid_bind`, `unsupported_stages`,
  `first original indexed VertexMaterial mapper`,
  `first generated texture coordinates`, `output_stream`,
  `last_output_stream`, `last_stream_mix`, active stream
  position/length/cursor/frames/loops/volume/pan, speech duration/dropoff/
  distance, stream bytes/frames/mix counters, and conversation state if
  dialogue or materials remain incorrect.

## 2026-08-28 — dev75 original scene fog/fill/ambient restoration

`[██████████] 12/12 canonical source/build gates complete`

- Renderer boundary: dev75 preserves dev74 render-state handling and removes
  the remaining Vita early-return from the original `WW3D::Render(SceneClass*)`
  path. Vita now follows the original camera apply, polygon fill-mode,
  scene ambient, scene render, and flush sequence while still excluding only
  desktop-only clear and mesh-renderer camera calls.
- Scene state: staged `SceneClass::Render` now restores the original
  `DX8Wrapper::Set_Fog(FogEnabled, FogColor, FogStart, FogEnd)` call on Vita,
  and `D3DRS_AMBIENT` is routed through the Vita render-state boundary to
  `glLightModelfv(GL_LIGHT_MODEL_AMBIENT, ...)` with a first-state runtime
  breadcrumb.
- Runtime purpose: this keeps original WW3D/Scene ownership of fog, fill mode,
  and scene ambient lighting for M00 instead of treating Vita scene rendering
  as a shortened backend-only path. The change is aimed at the black/fogless
  sky, wrong material lighting, and retail scene-state fidelity gates.
- Validation: focused indexed render-state and texture-provenance contracts
  passed 20/20. The fast no-deploy candidate passed 64 focused tests, the
  original `DDSFileClass` `.tga`-to-`.dds` executable contract 11/11, package
  identity checks, and VPK packaging. The full canonical no-deploy build
  passed retained host-validation reuse, the current lightweight render-state
  contract 13/13, the DDS/TGA alias contract 11/11, 80 host unittest checks,
  deterministic restaging, source integration reporting, ARM link/package,
  compressed VPK validation, identity verification, diagnostics bundle
  generation, SHA manifest verification, and retail exclusion.
- Source report: the canonical integration report records 451 upstream original
  Westwood translation units plus one staged original-owner extraction
  (`staging/commando/loadingscreen.cpp`), 26 Vita platform/renderer/validation
  files, 119 deterministic patch files covering 238 mechanically patched
  staged upstream paths, 52 compatibility headers, and pristine upstream.
- Artifact: `dist/RenegadeVita-A3.5-dev75.vpk` SHA-256 is
  `3d324ae1887860b57c190abe6528bcb5335ca3aa0efec55b79fc719c73b70e45`;
  ELF SHA-256 is
  `bf3e918357f5153b02ad94ee2579949f205fa4e1084e37bee4f38375e990a5b1`;
  MAP SHA-256 is
  `807db91e1c15d7ce44e678612d9b7ba8bda3a3abfe3344a92ba14384f345971b`;
  diagnostics bundle SHA-256 is
  `1289b87f0b9efc504ea31f6a1629aa2da965bab6f36f693dc7280720a6c760ae`.
- Boundary: dev75 has not been physically tested and no Vita deployment was
  attempted. The next hardware run should manually install dev75, verify M00
  sky/material fog, scene ambient/material appearance, muzzle rectangle and
  other alpha cutouts, Logan dialogue text, Logan audible dialogue and timing,
  and route fidelity, then inspect
  `ux0:data/renegade/user/logs/a35-dev75-runtime.log`, especially
  `first original DX8 fog state`, `first original DX8 ambient state`,
  `texture loaded`, `loaded_dds/tga`, `checker_bind`, `invalid_bind`,
  `unsupported_stages`, `first original indexed VertexMaterial mapper`,
  `first generated texture coordinates`, `output_stream`,
  `last_output_stream`, `last_stream_mix`, active stream
  position/length/cursor/frames/loops/volume/pan, speech duration/dropoff/
  distance, stream bytes/frames/mix counters, and conversation state if
  dialogue or materials remain incorrect.

## 2026-08-28 — dev74 original DX8 render-state and fog bridge

`[██████████] 12/12 canonical source/build gates complete`

- Renderer boundary: dev74 preserves dev73 detail-combiner behavior and routes
  original `IDirect3DDevice8::SetRenderState()` calls through the Vita renderer
  instead of treating them as no-ops. The bridge now carries original fog
  enable/color/start/end state, alpha test/reference/compare, alpha blend
  source/destination, depth compare/write, cull mode, and fill mode into the
  fixed-function GL backend.
- Runtime purpose: this keeps `DX8Wrapper::Set_DX8_Render_State()`,
  `DX8Wrapper::Set_Fog()`, and `ShaderClass::Apply()` as the original owners
  of material/render state while making the Vita backend honor the state they
  emit. `IsFogAllowed` is enabled only after the Vita path gained an actual fog
  implementation.
- Validation: focused indexed render-state and texture-provenance contracts
  passed 19/19. The fast no-deploy candidate passed 63 focused tests, the
  original `DDSFileClass` `.tga`-to-`.dds` executable contract 11/11, package
  identity checks, and VPK packaging. The full canonical no-deploy build passed
  retained host-validation reuse, the current lightweight render-state
  contract 11/11, the DDS/TGA alias contract 11/11, 79 host unittest checks,
  deterministic restaging, source integration reporting, ARM link/package,
  compressed VPK validation, identity verification, diagnostics bundle
  generation, SHA manifest verification, and retail exclusion.
- Source report: the canonical integration report records 451 upstream original
  Westwood translation units plus one staged original-owner extraction
  (`staging/commando/loadingscreen.cpp`), 26 Vita platform/renderer/validation
  files, 118 deterministic patch files covering 238 mechanically patched
  staged upstream paths, and pristine upstream.
- Artifact: `dist/RenegadeVita-A3.5-dev74.vpk` SHA-256 is
  `c65767ce6b35c693e7d3abbb0b5bf4764ab89dd2bc8e313b1b143c591f4d07ee`;
  ELF SHA-256 is
  `504718966a606646aecd197c69bb33f94878bb0b37eac358cba13bfc814c7c3a`;
  MAP SHA-256 is
  `dd7aa440c9cf9c83029838857ee0eb04ef2a3366ba2e9a03b66894b634d512c5`;
  diagnostics bundle SHA-256 is
  `81771595a4c18ba79d723d93b80b523fd17d734cbcc1b2dcd791dfc4cd062697`.
- Boundary: dev74 has not been physically tested and no Vita deployment was
  attempted. The next hardware run should manually install dev74, verify M00
  sky/material fog, material/texture appearance, muzzle rectangle and other
  alpha cutouts, Logan dialogue text, Logan audible dialogue and timing, and
  route fidelity, then inspect
  `ux0:data/renegade/user/logs/a35-dev74-runtime.log`, especially
  `first original DX8 fog state`, `texture loaded`, `loaded_dds/tga`,
  `checker_bind`, `invalid_bind`, `unsupported_stages`,
  `first original indexed VertexMaterial mapper`,
  `first generated texture coordinates`, `output_stream`,
  `last_output_stream`, `last_stream_mix`, active stream
  position/length/cursor/frames/loops/volume/pan, speech duration/dropoff/
  distance, stream bytes/frames/mix counters, and conversation state if
  dialogue or materials remain incorrect.

## 2026-08-28 — dev73 original ADDSMOOTH detail combiner

`[██████████] 12/12 canonical source/build gates complete`

- Renderer boundary: dev73 preserves dev72 supported texture-stage telemetry
  and translates original `D3DTOP_ADDSMOOTH` inverse-scale detail color/alpha
  through a fixed-function GL interpolate combiner with a white texture-env
  constant instead of plain `GL_ADD`.
- Runtime purpose: this keeps `ShaderClass::Apply()` ownership in original
  WW3D while making retail detail/lightmap materials render closer to the
  original `local + (1-local)*other` behavior when M00 assets load.
- Validation: focused indexed texture-state and texture-provenance contracts
  passed 18/18. The fast no-deploy candidate passed 62 focused tests, the
  original `DDSFileClass` `.tga`-to-`.dds` executable contract 11/11, package
  identity checks, and VPK packaging. The full canonical no-deploy build passed
  retained host-validation reuse, the current lightweight render-state
  contract 5/5, the DDS/TGA alias contract 11/11, 78 host unittest checks,
  deterministic restaging, source integration reporting, ARM link/package,
  compressed VPK validation, identity verification, diagnostics bundle
  generation, SHA manifest verification, and retail exclusion.
- Source report: the canonical integration report records 451 upstream original
  Westwood translation units plus one staged original-owner extraction
  (`staging/commando/loadingscreen.cpp`), 26 Vita platform/renderer/validation
  files, 118 deterministic patch files covering 238 mechanically patched
  staged upstream paths, and pristine upstream.
- Artifact: `dist/RenegadeVita-A3.5-dev73.vpk` SHA-256 is
  `251d9335c97056f15f69398a2bfd7c4ef9a9ec9242dab55719896d39acf67c32`;
  ELF SHA-256 is
  `a0a9b823b9434e9c7b86ce962462b9ba5bc5078d2bacfff1c3564bd8b1ccf02b`;
  MAP SHA-256 is
  `97fa72861b3598f2522ce4a06fd9f720b19022e4bdff24aa59d30710aae6d8aa`;
  diagnostics bundle SHA-256 is
  `74dee4dea56fe2c49921979c95f6358088b7bfaabdc53f8e74a330628ba48dc0`.
- Boundary: dev73 has not been physically tested and no Vita deployment was
  attempted. The next hardware run should manually install dev73, verify M00
  sky/materials, muzzle rectangle and other alpha cutouts, Logan dialogue text,
  Logan audible dialogue and timing, material/texture appearance, and route
  fidelity, then inspect
  `ux0:data/renegade/user/logs/a35-dev73-runtime.log`, especially
  `texture loaded`, `loaded_dds/tga`, `checker_bind`, `invalid_bind`,
  `unsupported_stages`, `first original indexed VertexMaterial mapper`,
  `first generated texture coordinates`, `output_stream`,
  `last_output_stream`, `last_stream_mix`, active stream
  position/length/cursor/frames/loops/volume/pan, speech duration/dropoff/
  distance, stream bytes/frames/mix counters, and conversation state if
  dialogue or materials remain incorrect.

## 2026-08-28 — dev72 supported texture-stage telemetry

`[██████████] 12/12 canonical source/build gates complete`

- Renderer boundary: dev72 preserves dev71 alpha-test reference semantics and
  changes Vita texture-stage unsupported telemetry to count only stages outside
  the original two-stage `MeshMatDescClass` material contract. DX8 boundary
  calls with stages beyond the emulated device limit are still recorded before
  returning `D3DERR_INVALIDCALL`, but ordinary retail stage-1 material traffic
  no longer pollutes `unsupported_stages`.
- Runtime purpose: this keeps the dev58-dev70 stage-1 material path visible as
  supported traffic in hardware logs, so the next M00 texture/material replay
  can separate real unsupported stage requests from expected lightmap/detail/
  generated-coordinate submissions.
- Validation: focused indexed texture-state and texture-provenance contracts
  passed 17/17. The fast no-deploy candidate passed 61 focused tests, the
  original `DDSFileClass` `.tga`-to-`.dds` executable contract 11/11, package
  identity checks, and VPK packaging. The full canonical no-deploy build passed
  retained host-validation reuse, the current lightweight render-state
  contract 5/5, the DDS/TGA alias contract 11/11, 77 host unittest checks,
  deterministic restaging, source integration reporting, ARM link/package,
  compressed VPK validation, identity verification, diagnostics bundle
  generation, SHA manifest verification, and retail exclusion.
- Source report: the canonical integration report records 451 upstream original
  Westwood translation units plus one staged original-owner extraction
  (`staging/commando/loadingscreen.cpp`), 26 Vita platform/renderer/validation
  files, 118 deterministic patch files covering 238 mechanically patched
  staged upstream paths, and pristine upstream.
- Artifact: `dist/RenegadeVita-A3.5-dev72.vpk` SHA-256 is
  `aec6c8ee0f16743133dff2f4f762470cf66f3c1c0b6deae087e270d76c7315c8`;
  ELF SHA-256 is
  `8d5f7e8ced9f004f3a6703b97a5d7c8e3059826c035a708b8e53fc394c024fa4`;
  MAP SHA-256 is
  `1438f637696c7d7e55de47ab6bbf611af3847cab6fa2f5eed0d0b3319306c53b`;
  diagnostics bundle SHA-256 is
  `901a82aa3d2f9fd6ce805fa288aaba45fc8c3c67272eb6ab2c716561f0783a4d`.
- Boundary: dev72 has not been physically tested and no Vita deployment was
  attempted. The next hardware run should manually install dev72, verify M00
  sky/materials, muzzle rectangle and other alpha cutouts, Logan dialogue text,
  Logan audible dialogue and timing, material/texture appearance, and route
  fidelity, then inspect
  `ux0:data/renegade/user/logs/a35-dev72-runtime.log`, especially
  `texture loaded`, `loaded_dds/tga`, `checker_bind`, `invalid_bind`,
  `unsupported_stages`, `first original indexed VertexMaterial mapper`,
  `first generated texture coordinates`, `output_stream`,
  `last_output_stream`, `last_stream_mix`, active stream
  position/length/cursor/frames/loops/volume/pan, speech duration/dropoff/
  distance, stream bytes/frames/mix counters, and conversation state if
  dialogue or materials remain incorrect.

## 2026-08-28 — dev71 original ShaderClass alpha-test reference semantics

`[██████████] 12/12 canonical source/build gates complete`

- Renderer boundary: dev71 preserves dev70 indexed/dynamic texture-coordinate
  replay and carries original `ShaderClass::Apply()` alpha-test reference and
  compare semantics into the Vita fixed-function backend. Normal cutout
  shaders now translate to reference `0x60` with `PASS_GEQUAL`; inverse source
  alpha cutouts translate to `0xff - 0x60` with `PASS_LEQUAL`.
- Runtime purpose: this replaces the previous zero-threshold
  `glAlphaFunc(GL_GREATER, 0.0f)` approximation below the original shader
  abstraction, reducing alpha-tested fringe or rectangle artifacts such as
  muzzle flashes, sprites, fences, and other retail cutout materials without
  moving shader ownership out of WW3D.
- Validation: focused indexed texture-state contracts passed 11/11. The fast
  no-deploy candidate passed 60 focused tests, the original `DDSFileClass`
  `.tga`-to-`.dds` executable contract 11/11, package identity checks, and VPK
  packaging. The full canonical no-deploy build passed retained
  host-validation reuse, the current lightweight render-state contract 5/5,
  the DDS/TGA alias contract 11/11, 76 host unittest checks, deterministic
  restaging, source integration reporting, ARM link/package, compressed VPK
  validation, identity verification, diagnostics bundle generation, SHA
  manifest verification, and retail exclusion.
- Source report: the canonical integration report records 451 upstream original
  Westwood translation units plus one staged original-owner extraction
  (`staging/commando/loadingscreen.cpp`), 26 Vita platform/renderer/validation
  files, 118 deterministic patch files covering 238 mechanically patched
  staged upstream paths, and pristine upstream.
- Artifact: `dist/RenegadeVita-A3.5-dev71.vpk` SHA-256 is
  `79db5808b4a5e03f1ab5ac0977970ca992ca5fdbc313167072005b7890c89c14`;
  ELF SHA-256 is
  `58d7cad97f54f9e84ce1d9f73bccdd34a6a27f3fb82fc26399a8c329bc644d3e`;
  MAP SHA-256 is
  `681617ebfb098d1ae69299460f83881f7539cbd26a7ce7690c8d204ee143c25d`;
  diagnostics bundle SHA-256 is
  `853c0164b3ba3848a452b6b356dd41c97e9fe6242eda2030c2d14e7ea16bcf16`.
- Boundary: dev71 has not been physically tested and no Vita deployment was
  attempted. The next hardware run should manually install dev71, verify M00
  sky/materials, muzzle rectangle and other alpha cutouts, Logan dialogue text,
  Logan audible dialogue and timing, material/texture appearance, and route
  fidelity, then inspect
  `ux0:data/renegade/user/logs/a35-dev71-runtime.log`, especially
  `texture loaded`, `loaded_dds/tga`, `checker_bind`, `invalid_bind`,
  `unsupported_stages`, `first original indexed VertexMaterial mapper`,
  `first generated texture coordinates`, `output_stream`,
  `last_output_stream`, `last_stream_mix`, active stream
  position/length/cursor/frames/loops/volume/pan, speech duration/dropoff/
  distance, stream bytes/frames/mix counters, and conversation state if
  dialogue or materials remain incorrect.

## 2026-08-28 — dev70 indexed dynamic texture-coordinate replay

`[██████████] 12/12 canonical source/build gates complete`

- Renderer boundary: the indexed Vita `DX8Wrapper` submit path now replays
  original `VertexMaterialClass` texture-coordinate mapper/default state before
  submitting dynamic/indexed geometry. Materials with a
  `TextureMapperClass` call the original `Apply()` path; materials without a
  mapper restore original pass-through `D3DTSS_TEXCOORDINDEX` UV source and
  disabled `D3DTSS_TEXTURETRANSFORMFLAGS` state.
- Indexed submit: the Vita renderer now preserves UV0 and UV1 for the legacy
  dynamic TEX2 layout, captures original DX8 texture-coordinate stage state,
  selects the original material UV source, and evaluates camera-space normal,
  camera-space position, and camera-space reflection-vector generated
  coordinates plus DX8 texture transforms with the submitted row-vector
  world/view matrices.
- Runtime purpose: this extends the dev68/dev69 material-mapper fix beyond the
  direct `MeshClass` path to original indexed/dynamic submissions, covering the
  remaining stage-1 and generated-coordinate cases that can present as
  pink/black or wrongly mapped retail materials without taking ownership away
  from WW3D.
- Validation: focused indexed texture-state contracts passed 10/10. The fast
  no-deploy candidate passed 59 focused tests, the original `DDSFileClass`
  `.tga`-to-`.dds` executable contract 11/11, package identity checks, and VPK
  packaging. The full canonical no-deploy build passed retained
  host-validation reuse, 75 host unittest checks, deterministic restaging,
  source integration reporting, ARM link/package, compressed VPK validation,
  identity verification, diagnostics bundle generation, SHA manifest
  verification, and retail exclusion.
- Source report: the canonical integration report records 451 upstream original
  Westwood translation units plus one staged original-owner extraction
  (`staging/commando/loadingscreen.cpp`), 26 Vita platform/renderer/validation
  files, 118 deterministic patch files covering 238 mechanically patched
  staged upstream paths, and pristine upstream.
- Artifact: `dist/RenegadeVita-A3.5-dev70.vpk` SHA-256 is
  `3693687d9608734ace67d703e5e9347e37273d09e767a91fb9fc869263b708ec`;
  ELF SHA-256 is
  `4e9038f15b13707a362b856f57bd49631fa28d5f90ad0fb0fe98dd7510b464e2`;
  MAP SHA-256 is
  `a83f95df401da2926012af69c5690074c828c9845fe7ded9f4b7ad2803639ccf`;
  diagnostics bundle SHA-256 is
  `97a58b35a2b1477686a4199f1853a68e52e2d64b4901df64bf6a9de1dba5374c`.
- Boundary: dev70 has not been physically tested and no Vita deployment was
  attempted. The next hardware run should manually install dev70, verify M00
  sky/retail texture stage-1 materials, Logan audible dialogue and timing,
  dialog/message text, material/texture appearance, and route fidelity, then
  inspect `ux0:data/renegade/user/logs/a35-dev70-runtime.log`, especially
  `first original indexed VertexMaterial mapper`,
  `first generated texture coordinates`, `texture loaded`, `loaded_dds/tga`,
  `checker_bind`, `invalid_bind`, `unsupported_stages`, `output_stream`,
  `last_output_stream`, `last_stream_mix`, active stream
  position/length/cursor/frames/loops/volume/pan, speech duration/dropoff/
  distance, stream bytes/frames/mix counters, and conversation state if
  dialogue or materials remain incorrect.

## 2026-08-28 — dev69 generated texture-coordinate evaluation

`[██████████] 12/12 canonical source/build gates complete`

- Renderer boundary: the direct Vita `MeshClass` submit path now reads back
  original DX8 texture-coordinate stage state after replaying
  `TextureMapperClass::Apply()`, including `D3DTSS_TEXCOORDINDEX`,
  `D3DTSS_TEXTURETRANSFORMFLAGS`, and the `D3DTS_TEXTURE0+n` transform matrix.
  Because the VitaGL public API available here only exposes 2D immediate
  texture coordinates, dev69 evaluates original generated coordinates on the
  CPU for camera-space normal, camera-space position, and camera-space
  reflection-vector modes, then submits the final 2D coordinates through the
  existing Vita fixed-function path.
- Transform semantics: dev69 applies the original DX8 texture transform flags
  on the CPU, including projected divide for projected mapper states, and
  resets Vita GL texture matrices for direct mesh submissions so mapper
  transforms are not applied twice. Plain pass-through stages still use the UV
  array selected by the original material state rather than the texture-stage
  number.
- Runtime purpose: this closes the next material-mapper gap behind
  pink/black or incorrectly mapped retail materials while preserving original
  WW3D material ownership. The next hardware log should show whether remaining
  visual issues are missing texture loads/fallback binds or material states
  beyond 2D generated-coordinate submission.
- Validation: focused indexed texture-state and generated-coordinate contracts
  passed 9/9. The fast no-deploy candidate passed 58 focused tests, the
  original `DDSFileClass` `.tga`-to-`.dds` executable contract 11/11, package
  identity checks, and VPK packaging. The full canonical no-deploy build passed
  retained host-validation reuse, 74 host unittest checks, deterministic
  restaging, source integration reporting, ARM link/package, compressed VPK
  validation, identity verification, diagnostics bundle generation, SHA
  manifest verification, and retail exclusion.
- Source report: the canonical integration report records 451 upstream original
  Westwood translation units plus one staged original-owner extraction
  (`staging/commando/loadingscreen.cpp`), 26 Vita platform/renderer/validation
  files, 118 deterministic patch files covering 238 mechanically patched staged
  upstream paths, and pristine upstream.
- Artifact: `dist/RenegadeVita-A3.5-dev69.vpk` SHA-256 is
  `bddc2433707a23682cefecca2c9b63c19b9276e0b612bab65da9a5babc08ed2e`;
  ELF SHA-256 is
  `366f1be5ea978a5500041e5052f6a61d95bef476fefbd6338f2031d9e330a626`;
  MAP SHA-256 is
  `07828227773fab269d8f4fa72633f32900d98637d86bddf9fb2da77a6252f114`;
  diagnostics bundle SHA-256 is
  `377016462fbbcb793e1a17b2fb805f1b963ef607204f5786724946912aaca886`.
- Boundary: dev69 has not been physically tested and no Vita deployment was
  attempted. The next hardware run should manually install dev69, verify Logan
  audible dialogue and timing, dialog/message text, material/texture
  appearance, and route fidelity, then inspect
  `ux0:data/renegade/user/logs/a35-dev69-runtime.log`, especially
  `output_stream`, `last_output_stream`, `last_stream_mix`, active stream
  position/length/cursor/frames/loops/volume/pan, speech duration/dropoff/
  distance, stream bytes/frames/mix counters, fact/estimate/untrimmed/trimmed
  values, conversation state, `texture loaded`, `loaded_dds/tga`,
  `checker_bind`, `invalid_bind`, `unsupported_stages`,
  `first original VertexMaterial mapper`, and the new
  `first generated texture coordinates` breadcrumb if dialogue remains silent
  or materials remain incorrect.

## 2026-08-28 — dev68 original material mapper texture-coordinate state

`[██████████] 12/12 canonical source/build gates complete`

- Renderer boundary: the direct Vita `MeshClass` submit path now groups base
  material submissions by original `VertexMaterialClass` as well as texture and
  shader state, then replays original per-stage texture-coordinate state before
  binding textures. If an original material has a `TextureMapperClass`, dev68
  calls its `Apply()` path; otherwise it restores the original default
  `D3DTSS_TEXCOORDINDEX` pass-through UV source and disabled texture transform
  state. The direct emitter now also selects the texture-coordinate arrays by
  that original material UV source instead of assuming stage index equals UV
  array index.
- Vita DX8 boundary: `D3DTSS_TEXCOORDINDEX` and
  `D3DTSS_TEXTURETRANSFORMFLAGS` are now retained as supported sampler-stage
  state, and texture-stage transforms are applied through the Vita texture
  matrix path when `D3DTS_TEXTURE0+n` or transform flags change. This preserves
  original mapper/default UV ownership below WW3D instead of baking a new
  renderer-side interpretation.
- Runtime purpose: the next material/texture hardware log can determine whether
  remaining pink/black or mis-mapped surfaces are caused by missing retail
  texture loads, fallback binds, or previously skipped original mapper/UV
  stage state and UV-array selection.
- Validation: focused indexed texture-state, texture provenance,
  mission-conversation diagnostics, and Vita audio-provider contracts passed
  26/26. The fast no-deploy candidate passed 57 focused tests, the original
  `DDSFileClass` `.tga`-to-`.dds` executable contract 11/11, package identity
  checks, and VPK packaging. The full canonical no-deploy build passed retained
  host-validation reuse, 73 host unittest checks, deterministic restaging,
  source integration reporting, ARM link/package, compressed VPK validation,
  identity verification, diagnostics bundle generation, SHA manifest
  verification, and retail exclusion.
- Source report: the canonical integration report records 451 upstream original
  Westwood translation units plus one staged original-owner extraction
  (`staging/commando/loadingscreen.cpp`), 26 Vita platform/renderer/validation
  files, 118 deterministic patch files covering 238 mechanically patched staged
  upstream paths, and pristine upstream.
- Artifact: `dist/RenegadeVita-A3.5-dev68.vpk` SHA-256 is
  `bccfb2e4ef99b5246331b3bb4d6c09e46364c314eedfc19b98c9fe0e236b80d8`;
  ELF SHA-256 is
  `47248ea91ecf177fe7ad38ed3373d4b68c4a628b71aaf4081b2a60db16c88c7a`;
  diagnostics bundle SHA-256 is
  `4a5707300a4b072cf10609dbf279de68ad44d2be529a423a7eb93875492e6883`.
- Boundary: dev68 has not been physically tested and no Vita deployment was
  attempted. The next hardware run should manually install dev68, verify Logan
  audible dialogue and timing, dialog/message text, material/texture
  appearance, and route fidelity, then inspect
  `ux0:data/renegade/user/logs/a35-dev68-runtime.log`, especially
  `output_stream`, `last_output_stream`, `last_stream_mix`, active stream
  position/length/cursor/frames/loops/volume/pan, speech duration/dropoff/
  distance, stream bytes/frames/mix counters, fact/estimate/untrimmed/trimmed
  values, conversation state, `texture loaded`, `loaded_dds/tga`,
  `checker_bind`, `invalid_bind`, `unsupported_stages`, and the new
  `first original VertexMaterial mapper` breadcrumb if dialogue remains silent
  or materials remain incorrect.

## 2026-08-28 — dev67 null texture stage-disable semantics

`[██████████] 12/12 canonical source/build gates complete`

- Renderer boundary: `IDirect3DDevice8::SetTexture(NULL)` now disables the
  requested Vita texture stage for every stage instead of routing stage 0
  through an invalid texture bind. This matches D3D disable semantics and keeps
  `invalid_bind` focused on real non-null invalid/unuploaded texture binds while
  checkerboard fallback binds remain independently counted.
- Runtime purpose: the next material/texture hardware log can separate
  intentional fixed-function stage disables from actual missing or bad retail
  texture submissions. This helps diagnose any remaining pink/black square
  materials without changing original `TextureClass`, `MeshClass`, or WW3D
  ownership.
- Validation: focused texture/indexed/conversation contracts passed 24/24, the
  fast no-deploy candidate passed 56 focused tests, the original `DDSFileClass`
  `.tga`-to-`.dds` executable contract 11/11, package identity checks, and VPK
  packaging. The full canonical no-deploy build passed retained host-validation
  reuse, 72 host unittest checks, deterministic restaging, source integration
  reporting, ARM link/package, compressed VPK validation, identity
  verification, diagnostics bundle generation, SHA manifest verification, and
  retail exclusion.
- Source report: the canonical integration report records 451 upstream original
  Westwood translation units plus one staged original-owner extraction
  (`staging/commando/loadingscreen.cpp`), 26 Vita platform/renderer/validation
  files, 118 deterministic patch files covering 238 mechanically patched staged
  upstream paths, and pristine upstream.
- Artifact: `dist/RenegadeVita-A3.5-dev67.vpk` SHA-256 is
  `3c6279ed13db704e2416b41ff073dace7d772da20d7424541a1846017efb9403`;
  ELF SHA-256 is
  `681c043c98c706a18f1b1a55a6b539ae19aa542db1f7d2e83d73e189a620ec92`;
  diagnostics bundle SHA-256 is
  `e11222eac9d65f7988eca42bfe71f8f91683c87086a4cabdc4f351047264cb3d`.
- Boundary: dev67 has not been physically tested and no Vita deployment was
  attempted. The next hardware run should manually install dev67, verify Logan
  audible dialogue and timing, dialog/message text, material/texture appearance,
  and route fidelity, then inspect
  `ux0:data/renegade/user/logs/a35-dev67-runtime.log`, especially
  `output_stream`, `last_output_stream`, `last_stream_mix`, active stream
  position/length/cursor/frames/loops/volume/pan, speech duration/dropoff/
  distance, stream bytes/frames/mix counters, fact/estimate/untrimmed/trimmed
  values, conversation state, `texture loaded`, `loaded_dds/tga`,
  `checker_bind`, `invalid_bind`, `unsupported_stages`, and first original
  `MeshClass` stage-1 texture breadcrumbs if dialogue remains silent or
  materials remain incorrect.

## 2026-08-28 — dev66 Vita stream-output submission telemetry

`[██████████] 12/12 canonical source/build gates complete`

- Audio boundary: the Vita Miles-compatible provider now records streamed
  audio that is actually submitted successfully to `sceAudioOutOutput` as
  `output_stream=buffers/frames/nonzero/peak` and
  `last_output_stream=active/frames/nonzero/peak`. Sample restart now rewinds
  exhausted finite sample/stream cursors before playback resumes, preventing a
  restarted handle from reporting `started` while mixing silence.
- Runtime purpose: the next Logan hardware run can separate stream decoded but
  not submitted, stream submitted as silence, and stream submitted with nonzero
  samples. This remains below original WWAudio/conversation ownership.
- Validation: focused audio/dialogue contracts passed 13/13, the fast
  no-deploy candidate passed 56 focused tests, the original `DDSFileClass`
  `.tga`-to-`.dds` executable contract 11/11, package identity checks, and VPK
  packaging. The full canonical no-deploy build passed retained host-validation
  reuse, 72 host unittest checks, deterministic restaging, source integration
  reporting, ARM link/package, compressed VPK validation, identity
  verification, diagnostics bundle generation, SHA manifest verification, and
  retail exclusion.
- Source report: the canonical integration report records 451 upstream
  original Westwood translation units plus one staged original-owner extraction
  (`staging/commando/loadingscreen.cpp`), 26 Vita platform/renderer/validation
  files, 118 deterministic staging patches, and pristine upstream.
- Artifact: `dist/RenegadeVita-A3.5-dev66.vpk` SHA-256 is
  `99ad437fc05c9a8bde760df346816a33103875f620a605ba0fa7c9ca7a316543`;
  ELF SHA-256 is
  `6a1883663e36dd4556564c05fa804307a12f641369e30c6697c2cfcf45e2ce85`;
  diagnostics bundle SHA-256 is
  `46c0cac6a9a46417e96dd5beb9942439ad5ab647dc9262dabe6ed58c4c99705a`.
- Boundary: dev66 has not been physically tested and no Vita deployment was
  attempted. The next hardware run should manually install dev66, verify Logan
  audible dialogue and timing, dialog/message text, material/texture
  appearance, and route fidelity, then inspect
  `ux0:data/renegade/user/logs/a35-dev66-runtime.log`, especially
  `output_stream`, `last_output_stream`, `last_stream_mix`, active stream
  position/length/cursor/frames/loops/volume/pan, speech duration/dropoff/
  distance, stream bytes/frames/mix counters, fact/estimate/untrimmed/trimmed
  values, conversation state, `texture loaded`, `loaded_dds/tga`,
  `checker_bind`, `invalid_bind`, `unsupported_stages`, and first original
  `MeshClass` stage-1 texture breadcrumbs if dialogue remains silent or
  materials remain incorrect.

## 2026-08-28 — dev65 per-buffer stream-mix telemetry

`[██████████] 12/12 canonical source/build gates complete`

- Audio boundary: the Vita Miles-compatible provider now reports the most
  recent streamed-audio mix buffer as
  `last_stream_mix=active/frames/nonzero/peak`, alongside the retained
  cumulative stream mix counters and dev64 active-stream cursor, length, loop,
  volume, and pan telemetry.
- Runtime purpose: the next Logan hardware run can distinguish a stream that
  is active and currently contributing nonzero samples from an active stream
  mixing silence, a paused/not-serviced stream, or a completed stream. This
  remains below original WWAudio ownership and preserves original
  `ActiveConversationClass`, `SoldierGameObj`, and conversation scheduling.
- Validation: focused audio/dialogue/runtime/build contract checks passed
  19/19, the fast no-deploy candidate passed 56 focused tests, the original
  `DDSFileClass` `.tga`-to-`.dds` executable contract 11/11, package identity
  and hash checks, and VPK packaging. The full canonical no-deploy build
  passed retained host-validation reuse, 72 host unittest checks,
  deterministic restaging, source integration reporting, ARM link/package,
  compressed VPK validation, identity verification, diagnostics bundle
  generation, SHA manifest verification, and retail exclusion.
- Source report: the canonical integration report records 451 upstream
  original Westwood translation units plus one staged original-owner extraction
  (`staging/commando/loadingscreen.cpp`), 26 Vita platform/renderer/validation
  files, 118 deterministic staging patches, and pristine upstream.
- Artifact: `dist/RenegadeVita-A3.5-dev65.vpk` SHA-256 is
  `f4d9ff1837d224a3f9a5ec995482801a4c9a21faa3b3bcc83a625787702d995f`;
  ELF SHA-256 is
  `c51f7abc55e4dcb9a7ea09f32d581fcd7dc1c944b8b0797bd0a7702dda85868b`;
  diagnostics bundle SHA-256 is
  `3c93d689ccbc3578079fc8fab006869af963753f2e71fab895d280f21d0738b4`.
- Boundary: dev65 has not been physically tested and no Vita deployment was
  attempted. The next hardware run should manually install dev65, verify Logan
  audible dialogue and timing, dialog/message text, material/texture
  appearance, and route fidelity, then inspect
  `ux0:data/renegade/user/logs/a35-dev65-runtime.log`, especially
  `last_stream_mix=active/frames/nonzero/peak`, active stream
  position/length/cursor/frames/loops/volume/pan, speech duration/dropoff/
  distance, stream bytes/frames/mix counters, fact/estimate/untrimmed/trimmed
  values, conversation state, `texture loaded`, `loaded_dds/tga`,
  `checker_bind`, `invalid_bind`, `unsupported_stages`, and first original
  `MeshClass` stage-1 texture breadcrumbs if dialogue remains silent or
  materials remain incorrect.

## 2026-08-28 — dev64 active streamed-audio telemetry

`[██████████] 12/12 canonical source/build gates complete`

- Audio boundary: the Vita Miles-compatible provider now reports the first
  active streamed sample's playback position, length, cursor frame, total
  frames, loop count, volume, and pan in bounded runtime stats. Finite streams
  that exhaust their final loop now report `loops_remaining=0` before stopping,
  so original loop-count polling no longer sees a stale final-loop value after
  playback has ended.
- Runtime purpose: the next Logan hardware run can distinguish a decoded stream
  that is active but inaudible from a stream that never advances, stalls while
  paused, finishes early, or carries unexpected loop/volume/pan state. This
  stays under the Miles-compatible Vita provider and preserves original
  `ActiveConversationClass`, `SoldierGameObj`, and WWAudio ownership.
- Validation: focused audio/dialogue contract checks passed 19/19, the fast
  no-deploy candidate passed 56 focused tests, the original `DDSFileClass`
  `.tga`-to-`.dds` executable contract 11/11, package identity and hash checks,
  and VPK packaging. The full canonical no-deploy build passed retained
  host-validation reuse, 72 host unittest checks, deterministic restaging,
  source integration reporting, ARM link/package, compressed VPK validation,
  identity verification, diagnostics bundle generation, SHA manifest
  verification, and retail exclusion.
- Source report: the canonical integration report records 451 upstream
  original Westwood translation units plus one staged original-owner extraction
  (`staging/commando/loadingscreen.cpp`), 26 Vita platform/renderer/validation
  files, 118 deterministic staging patches, and pristine upstream.
- Artifact: `dist/RenegadeVita-A3.5-dev64.vpk` SHA-256 is
  `f9c99affa44f24cfa058d1cf9c6021a932c6c61f28cdd31cbe15c78248056706`;
  ELF SHA-256 is
  `64c3b4b43208a09a20a782dd71ca803648420e690ac80f6b3b733fa47cba8efc`;
  diagnostics bundle SHA-256 is
  `800f59e911350b4dbd2f9a6bb076add9fce6451cc4fd5011255a7d7ed376fb67`.
- Boundary: dev64 has not been physically tested and no Vita deployment was
  attempted. The next hardware run should manually install dev64, verify
  Logan audible dialogue and timing, dialog/message text, material/texture
  appearance, and route fidelity, then inspect
  `ux0:data/renegade/user/logs/a35-dev64-runtime.log`, especially active
  stream position/length/cursor/frames/loops/volume/pan, speech duration/
  dropoff/distance, stream bytes/frames/mix/last_stream fields,
  fact/estimate/untrimmed/trimmed values, conversation state, `texture loaded`,
  `loaded_dds/tga`, `checker_bind`, `invalid_bind`, `unsupported_stages`, and
  first original `MeshClass` stage-1 texture breadcrumbs if dialogue remains
  silent or materials remain incorrect.

## 2026-08-28 — dev63 Vita DX8 bound-texture lifetime

`[██████████] 12/12 canonical source/build gates complete`

- Renderer boundary: `IDirect3DDevice8::SetTexture` now retains the texture
  stored in the Vita DX8 bound-stage cache with COM-style `AddRef`/`Release`
  semantics, matching the lifetime contract expected by original
  `DX8Wrapper::Set_DX8_Texture` and D3D texture binding.
- Runtime purpose: material and fallback churn can no longer leave
  `g_texture_stage_textures[]` pointing at a released `TextureClass` backend
  object. This is a narrow Vita DX8 boundary fix aimed at pink/black
  checkerboard fallback and stale retail material binds without changing
  original `TextureClass`, `MaterialPassClass`, `ShaderClass`, or mesh
  ownership.
- Validation: the texture provenance contract now covers bound-stage texture
  lifetime ordering. Focused texture provenance passed 5/5, the broader local
  texture/audio/loading/indexed/staging contract set passed 37/37, and the
  fast no-deploy candidate passed 56 focused tests, the original
  `DDSFileClass` `.tga`-to-`.dds` executable contract 11/11, package identity
  and hash checks, and VPK packaging. The full canonical no-deploy build passed
  retained host-validation reuse, 72 host unittest checks, deterministic
  restaging, source integration reporting, ARM link/package, compressed VPK
  validation, identity verification, diagnostics bundle generation, SHA
  manifest verification, and retail exclusion.
- Source report: the canonical integration report records 451 upstream
  original Westwood translation units plus one staged original-owner extraction
  (`staging/commando/loadingscreen.cpp`), 26 Vita platform/renderer/validation
  files, 118 deterministic staging patches, and pristine upstream.
- Artifact: `dist/RenegadeVita-A3.5-dev63.vpk` SHA-256 is
  `d749f1db9318ffd6b6c03c6edb591a0b1dd6fa81397e922f84d22382ff01ecd9`;
  ELF SHA-256 is
  `1ec4e648bbff13c0f3c8408e06f1fe490395104a3f56872cd4dd21b568c814c6`;
  diagnostics bundle SHA-256 is
  `c276573302ec12b4fef38b1b28a9200fc584c1ddde38c690fffff99dbbfc84bf`.
- Boundary: dev63 has not been physically tested and no Vita deployment was
  attempted. The next hardware run should manually install dev63, verify
  Logan audible dialogue and timing, dialog/message text, material/texture
  appearance, and route fidelity, then inspect
  `ux0:data/renegade/user/logs/a35-dev63-runtime.log`, especially stream
  loop-count behavior, speech duration/dropoff/distance, stream bytes/frames/
  mix/last_stream fields, fact/estimate/untrimmed/trimmed values,
  conversation state, `texture loaded`, `loaded_dds/tga`, `checker_bind`,
  `invalid_bind`, `unsupported_stages`, and first original `MeshClass` stage-1
  texture breadcrumbs if dialogue remains silent or materials remain
  incorrect.

## 2026-08-28 — dev62 WWAudio stream loop-count return

`[██████████] 12/12 canonical source/build gates complete`

- Audio boundary: staged original `SoundStreamHandleClass` now returns the
  provider value from `AIL_stream_loop_count(StreamHandle)` instead of
  discarding it and always reporting zero. The deterministic WWAudio runtime
  correctness patch carries the same fix so clean restaging preserves it.
- Runtime purpose: any original WWAudio or conversation-side caller that polls
  stream loop completion now sees the Miles-compatible provider state. This is
  a source-side correctness fix under original WWAudio ownership, not a custom
  conversation scheduler.
- Validation: focused dialogue/audio diagnostics passed 12/12, the Vita audio
  provider loop-count contract passed, the combined local provider/dialogue/
  staging contract set passed 16/16, and the fast no-deploy candidate passed
  55 focused tests, the original `DDSFileClass` `.tga`-to-`.dds` executable
  contract 11/11, ARM package identity/hash checks, and VPK packaging. The
  full canonical no-deploy build passed retained host-validation reuse, 72
  host unittest checks, deterministic restaging, source integration reporting,
  ARM link/package, compressed VPK validation, identity verification,
  diagnostics bundle generation, SHA manifest verification, and retail
  exclusion.
- Source report: the canonical integration report records 451 upstream
  original Westwood translation units plus one staged original-owner extraction
  (`staging/commando/loadingscreen.cpp`), 26 Vita platform/renderer/validation
  files, 118 deterministic staging patches, and pristine upstream.
- Artifact: `dist/RenegadeVita-A3.5-dev62.vpk` SHA-256 is
  `f501288b7bb302923502fcf89e0b74c3f35a5aaa824f0eb68531b05cf05acddd`;
  ELF SHA-256 is
  `9d16c948e3212c705333fddb50fd42cc6eed7816d8af350cdd8312e062d03ef7`;
  diagnostics bundle SHA-256 is
  `f0eda4ec27dc3c292fed92d3fc415738c069548a94951f600e4c472eaff15f9b`.
- Boundary: dev62 has not been physically tested and no Vita deployment was
  attempted. The next hardware run should manually install dev62, verify
  Logan audible dialogue and timing, dialog/message text, material/texture
  appearance, and route fidelity, then inspect
  `ux0:data/renegade/user/logs/a35-dev62-runtime.log`, especially stream
  loop-count behavior, speech duration/dropoff/distance, stream bytes/frames/
  mix/last_stream fields, fact/estimate/untrimmed/trimmed values,
  conversation state, and texture/material provenance if dialogue remains
  silent or materials remain incorrect.

## 2026-08-28 — dev61 streamed-dialogue fact runtime telemetry

`[██████████] 12/12 canonical source/build gates complete`

- Audio boundary: dev61 preserves exact RIFF `fact` frame handling and now
  carries fact, estimated, untrimmed, and trimmed streamed-dialogue frame
  metadata into Miles runtime stats. The A3.5 audio log line now includes
  `frames/fact/estimate/untrimmed/trimmed/rate/vol/pan`.
- Runtime purpose: the next Logan hardware run can prove whether streamed
  dialogue used exact `fact` frames or estimated frames, and whether padded
  decode output was trimmed, while original `ActiveConversationClass`,
  `SoldierGameObj`, and WWAudio ownership remain unchanged.
- Validation: focused dialogue/audio diagnostics passed 12/12, and the broader
  local texture/audio/loading/indexed/skin contract set passed 39/39. The fast
  no-deploy candidate passed 54 focused tests, the original `DDSFileClass`
  `.tga`-to-`.dds` executable contract 11/11, ARM package identity/hash
  checks, and the full canonical no-deploy build passed retained
  host-validation reuse, 71 host unittest checks, deterministic restaging,
  source integration reporting, ARM link/package, compressed VPK validation,
  identity verification, diagnostics bundle generation, SHA manifest
  verification, and retail exclusion.
- Source report: the canonical integration report records 451 upstream
  original Westwood translation units plus one staged original-owner extraction
  (`staging/commando/loadingscreen.cpp`), 26 Vita platform/renderer/validation
  files, 118 deterministic staging patches, and pristine upstream.
- Artifact: `dist/RenegadeVita-A3.5-dev61.vpk` SHA-256 is
  `37c0bcf7d1ffdfff45787437fd2128915bc18d83a8b7c3ac23144704b9108d23`;
  ELF SHA-256 is
  `cfae7e566d9eccbee058f5b82df5ff03fbc8d13d2d386bf32fdfc90165a0442a`;
  diagnostics bundle SHA-256 is
  `cde3d3817cfb19cd5c99d655bccd9e2d577a97cdba9e71141f806d6fc0e1b017`.
- Boundary: dev61 has not been physically tested and no Vita deployment was
  attempted. The next hardware run should manually install dev61, verify
  Logan audible dialogue and timing, dialog/message text, material/texture
  appearance, and route fidelity, then inspect
  `ux0:data/renegade/user/logs/a35-dev61-runtime.log`, especially speech
  duration/dropoff/distance, stream bytes/frames/mix/last_stream fields, the
  new fact/estimate/untrimmed/trimmed values, conversation state, and
  texture/material provenance if dialogue remains silent or materials remain
  incorrect.

## 2026-08-28 — dev60 WAVE fact-duration metadata

`[██████████] 12/12 canonical source/build gates complete`

- Audio boundary: the Vita WAVE inspector now reads RIFF `fact` chunks and
  preserves the exact decoded sample-frame count as `fact_sample_frames`.
  Streamed-dialogue `sample_frames` prefers that exact metadata before falling
  back to bounded estimates, and decoded ADPCM output is trimmed to the exact
  frame count before playback. `AILSOUNDINFO.samples` still feeds the original
  WWAudio `SoundBufferClass::Determine_Stats` duration path.
- Runtime purpose: this tightens Logan conversation timing and trims padded
  ADPCM tails without moving ownership out of original
  `ActiveConversationClass`, `SoldierGameObj`, or WWAudio scheduling.
- Validation: focused dialogue/audio diagnostics passed 12/12, and the broader
  local texture/audio/loading/indexed/skin contract set passed 39/39. The fast
  no-deploy candidate passed 54 focused tests, the original `DDSFileClass`
  `.tga`-to-`.dds` executable contract 11/11, ARM package identity/hash
  checks, and the full canonical no-deploy build passed retained
  host-validation reuse, 71 host unittest checks, deterministic restaging,
  source integration reporting, ARM link/package, compressed VPK validation,
  identity verification, diagnostics bundle generation, SHA manifest
  verification, and retail exclusion.
- Source report: the canonical integration report records 451 upstream
  original Westwood translation units plus one staged original-owner extraction
  (`staging/commando/loadingscreen.cpp`), 26 Vita platform/renderer/validation
  files, 118 deterministic staging patches, and pristine upstream.
- Artifact: `dist/RenegadeVita-A3.5-dev60.vpk` SHA-256 is
  `98c32184861058c3168f511c8bef9fe9bb9db77055626d3a506ef217f556ad51`;
  ELF SHA-256 is
  `dd7b7b02c073dc3ba75583b3178a3d0ebc79f55f214e1d0170291689444c99be`;
  diagnostics bundle SHA-256 is
  `e57bb82db926688e87b88a65e58401b4696a8c4cf4a6727424b192096a8422fb`.
- Boundary: dev60 has not been physically tested and no Vita deployment was
  attempted. The next hardware run should manually install dev60, verify
  Logan audible dialogue and timing, dialog/message text, material/texture
  appearance, and route fidelity, then inspect
  `ux0:data/renegade/user/logs/a35-dev60-runtime.log`, especially speech
  duration/dropoff/distance, stream bytes/frames/mix/last_stream fields,
  conversation state, WAVE duration behavior, and texture/material provenance
  if dialogue remains silent or materials remain incorrect.

## 2026-08-28 — dev59 streamed-dialogue duration metadata

`[██████████] 12/12 canonical source/build gates complete`

- Audio boundary: the Vita Miles-compatible WAVE inspection path now reports
  decoded sample-frame counts through `AILSOUNDINFO.samples`. The staged
  original `SoundBufferClass::Determine_Stats` path computes streamed-dialogue
  duration from `samples / rate`, falling back to the old byte-length estimate
  only when frame metadata is unavailable.
- Runtime purpose: original `ActiveConversationClass` and `SoldierGameObj`
  conversation scheduling use `speech->Get_Duration()`. For streamed ADPCM
  dialogue, using compressed RIFF byte length could skew Logan conversation
  timing and route fidelity even when the sound object and stream provider
  were present.
- Validation: focused dialogue/audio diagnostics passed 12/12, and the broader
  local texture/audio/loading/indexed/skin contract set passed 39/39. The fast
  no-deploy candidate passed 54 focused tests, the original `DDSFileClass`
  `.tga`-to-`.dds` executable contract 11/11, ARM package identity/hash checks,
  and the full canonical no-deploy build passed retained host-validation reuse,
  71 host unittest checks, deterministic restaging, source integration
  reporting, ARM link/package, compressed VPK validation, identity
  verification, diagnostics bundle generation, SHA manifest verification, and
  retail exclusion.
- Source report: the canonical integration report records 451 upstream
  original Westwood translation units plus one staged original-owner extraction
  (`staging/commando/loadingscreen.cpp`), 26 Vita platform/renderer/validation
  files, 118 deterministic staging patches, and pristine upstream.
- Artifact: `dist/RenegadeVita-A3.5-dev59.vpk` SHA-256 is
  `f183d356ae60692f88d7676e06f8077af1537bb0398c6c5766e7f1225d7e5ab4`;
  ELF SHA-256 is
  `13d823d8f2d3641e4af4e34e9ddfdfc5acb08de658750d8ce720d2c3242b227e`.
- Boundary: dev59 has not been physically tested and no Vita deployment was
  attempted. The next hardware run should manually install dev59, verify
  Logan audible dialogue, dialog/message text, material/texture appearance, and
  route fidelity, then inspect
  `ux0:data/renegade/user/logs/a35-dev59-runtime.log`, especially speech
  duration/dropoff/distance, stream bytes/frames/mix/last-stream fields,
  conversation state, and texture/material provenance if dialogue remains
  silent or materials remain incorrect.

## 2026-08-28 — dev58 stage-1 multitexture boundary

`[██████████] 12/12 canonical source/build gates complete`

- Renderer boundary: the Vita DX8/WW3D boundary now treats the original two
  texture stages as real backend state instead of declaring stage 1
  unsupported. `IDirect3DDevice8::SetTexture`, sampler state, and texture-stage
  combiner state now track both original stages, and the direct Vita
  `MeshClass` submitter binds texture units 0/1 while emitting stage-1 UVs for
  original post-detail materials.
- Runtime purpose: retail materials that depend on original detail,
  scale/invscale, add/subtract, blend, and detail-blend stage-1 texture
  semantics now reach vitaGL through a bounded fixed-function combiner mapping.
  This preserves original `ShaderClass`, `TextureClass`, `MaterialPassClass`,
  and `MeshModelClass` ownership while removing the dev57 stage-1 unsupported
  renderer gap.
- Validation: focused texture surface/provenance/loading/indexed-state and
  skin/material contracts passed 27/27. The fast no-deploy candidate passed
  the expanded 53-test focused gate, the original `DDSFileClass`
  `.tga`-to-`.dds` executable contract 11/11, and package identity/hash checks.
  The full no-deploy canonical build passed retained host-validation reuse,
  70 host unittest checks, deterministic restaging, source integration
  reporting, ARM link/package, identity verification, compressed VPK
  validation, diagnostics bundle generation, SHA manifest verification, and
  retail exclusion.
- Source report: the canonical integration report records 451 upstream
  original Westwood translation units plus one staged original-owner extraction
  (`staging/commando/loadingscreen.cpp`), 26 Vita platform/renderer/validation
  files, 118 deterministic staging patches, and pristine upstream.
- Artifact: `dist/RenegadeVita-A3.5-dev58.vpk` SHA-256 is
  `d9555d54aa3a577a8bb5a3b5ef6f32bf67aa96de4cc128e8726137a1798d0bb3`;
  ELF SHA-256 is
  `82be35efe2d243d04f29844aa0bc196573a33573f57353ab198166a4d4153ae6`.
- Boundary: dev58 has not been physically tested and no Vita deployment was
  attempted. The next hardware run should manually install dev58, verify
  audible Logan dialogue, message/dialog text, and material/texture appearance,
  then inspect `ux0:data/renegade/user/logs/a35-dev58-runtime.log`, especially
  `first original MeshClass stage1 texture`, `unsupported_stages`, `texture
  loaded`, `loaded_dds/tga`, `checker_bind`, `invalid_bind`, `speech=`, and
  `stream_mix` if dialogue is still inaudible or materials remain incorrect.

## 2026-08-28 — dev57 direct mesh base-pass replay

`[██████████] 12/12 canonical source/build gates complete`

- Renderer boundary: the direct Vita `MeshClass` submitter now replays every
  original base material pass instead of drawing only pass 0. Each pass reads
  its own stage-0 texture, shader, UV array, DCG colors, and vertex material
  from `MeshModelClass`, while the existing geometry fingerprint counters
  remain stable for host regression checks.
- Runtime purpose: retail lightmap/detail/emissive/shiny-mask material data
  that survived W3D load under original ownership now reaches the Vita draw
  boundary as pass-specific work instead of being silently skipped. Stage-1
  multitexture remains a bounded renderer gap.
- Validation: focused texture surface/provenance/loading/indexed-state
  contracts passed 24/24. The fast no-deploy candidate passed the expanded
  52-test focused gate, the original `DDSFileClass` `.tga`-to-`.dds`
  executable contract 11/11, and package identity/hash checks. The full
  no-deploy canonical build passed retained host-validation reuse,
  deterministic restaging, source integration reporting, ARM link/package,
  identity verification, compressed VPK validation, diagnostics bundle
  generation, SHA manifest verification, and retail exclusion.
- Source report: the canonical integration report records 451 upstream
  original Westwood translation units plus one staged original-owner extraction
  (`staging/commando/loadingscreen.cpp`), 26 Vita platform/renderer/validation
  files, 118 deterministic staging patches, and pristine upstream.
- Artifact: `dist/RenegadeVita-A3.5-dev57.vpk` SHA-256 is
  `b318946facbd3a732ae8bc314965985d7aebb918d09f15ea38df38a222165d90`;
  ELF SHA-256 is
  `176fc44a0139e59492c25ab1f54710290f3676b27bbb503efab51ec6b0bdb597`.
- Boundary: dev57 has not been physically tested and no Vita deployment was
  attempted. The next hardware run should manually install dev57, verify
  audible Logan dialogue, message/dialog text, and material/texture appearance,
  then inspect `ux0:data/renegade/user/logs/a35-dev57-runtime.log`, especially
  `texture loaded`, `loaded_dds/tga`, `checker_bind`, `invalid_bind`,
  `unsupported_stages`, `speech=`, and `stream_mix` if dialogue is still
  inaudible or materials remain incorrect.

## 2026-08-28 — dev56 DDS retained surface levels

`[██████████] 12/12 canonical source/build gates complete`

- Renderer boundary: DDS retail texture loads now retain decoded CPU-backed
  `D3DFMT_A8R8G8B8` surface levels for every mip while preserving DX8
  `SourceFormat` descriptor metadata from
  `WW3DFormat_To_D3DFormat(dds.Get_Format())`.
- Runtime purpose: original `GetSurfaceLevel()` callers no longer receive
  blank descriptor-only surfaces after DDS loads. The retained decoded retail
  pixels are available under original WW3D ownership for
  `SurfaceClass`, texture-loader, D3DX, missing-texture, and message/dialog
  text surface-copy paths.
- Validation: focused texture surface/provenance/loading/indexed-state
  contracts passed 23/23. The fast no-deploy candidate passed the expanded
  51-test focused gate, the original `DDSFileClass` `.tga`-to-`.dds`
  executable contract 11/11, and package identity/hash checks. The full
  no-deploy canonical build passed retained host-validation reuse,
  deterministic restaging, source integration reporting, ARM link/package,
  identity verification, compressed VPK validation, diagnostics bundle
  generation, SHA manifest verification, and retail exclusion.
- Source report: the canonical integration report records 451 upstream
  original Westwood translation units plus one staged original-owner extraction
  (`staging/commando/loadingscreen.cpp`), 26 Vita platform/renderer/validation
  files, 118 deterministic staging patches, and pristine upstream.
- Artifact: `dist/RenegadeVita-A3.5-dev56.vpk` SHA-256 is
  `ecea466be07e7648429c2f0daa653530a37aeb60c60940fe6befa444caebca17`;
  ELF SHA-256 is
  `fe25fdfa6b2dcc4e36be8c02b1defacd0e12207c4501d4d0f9ee5b086482a2ab`.
- Boundary: dev56 has not been physically tested and no Vita deployment was
  attempted. The next hardware run should manually install dev56, verify
  audible Logan dialogue, message/dialog text, and material/texture appearance,
  then inspect `ux0:data/renegade/user/logs/a35-dev56-runtime.log`, especially
  `texture loaded`, `loaded_dds/tga`, `checker_bind`, `invalid_bind`,
  `speech=`, and `stream_mix` if dialogue is still inaudible or materials
  remain incorrect.

## 2026-08-28 — dev55 DX8 surface-copy boundary

`[██████████] 12/12 canonical source/build gates complete`

- Renderer boundary: the Vita `IDirect3DDevice8::CopyRects` compatibility
  path now performs bounded CPU-backed surface copies instead of returning an
  invalid-call stub. Copies validate source/destination rectangles, preserve
  same-surface overlap with row-safe `memmove`, reject block-compressed
  formats, and upload a changed destination texture owner once after the copy.
- D3DX compatibility: `D3DXLoadSurfaceFromSurface` and `D3DXFilterTexture`
  are now declared and implemented for the original surface/mip frontier. The
  direct same-format path uses byte copies; scaled or format-converting paths
  use bounded RGBA sampling. Palette and color-key paths fail closed until an
  original caller proves they are needed.
- Runtime purpose: this restores the original `Render2DSentenceClass`
  pending-surface to texture-surface copy behavior used by message, loading,
  and dialogue text rendering, while also giving the staged original
  texture-loader frontier real surface/mip generation semantics.
- Validation: focused texture surface/provenance/loading/indexed-state
  contracts passed 22/22. The fast no-deploy candidate passed the expanded
  50-test focused gate, the original `DDSFileClass` `.tga`-to-`.dds`
  executable contract 11/11, and package identity/hash checks. The full
  no-deploy canonical build passed retained host-validation reuse, 68 host
  unittest checks, deterministic restaging, source integration reporting, ARM
  link/package, identity verification, compressed VPK validation, diagnostics
  bundle generation, SHA manifest verification, and retail exclusion.
- Source report: the canonical integration report records 451 upstream
  original Westwood translation units plus one staged original-owner extraction
  (`staging/commando/loadingscreen.cpp`), 26 Vita platform/renderer/validation
  files, 118 deterministic staging patches, and pristine upstream.
- Artifact: `dist/RenegadeVita-A3.5-dev55.vpk` SHA-256 is
  `559b91c07e871a9171f704b59433c33dee14602edeba742ff51278925a24ca4d`;
  ELF SHA-256 is
  `3fa450de230e964b6da6794d607453ec0a157c7bf2226985473e4b322f528e11`.
- Boundary: dev55 has not been physically tested and no Vita deployment was
  attempted. The next hardware run should manually install dev55, verify
  audible Logan dialogue, message/dialog text, and material/texture appearance,
  then inspect `ux0:data/renegade/user/logs/a35-dev55-runtime.log`, especially
  `texture loaded`, `loaded_dds/tga`, `checker_bind`, `invalid_bind`,
  `speech=`, and `stream_mix` if dialogue is still inaudible or materials
  remain incorrect.

## 2026-08-28 — dev54 DX8 texture surface ownership

`[██████████] 12/12 canonical source/build gates complete`

- Renderer boundary: the Vita `IDirect3DTexture8` boundary now owns
  refcounted CPU-backed surface levels for lockable textures and implements
  `GetSurfaceLevel`, `LockRect`, `UnlockRect`, `GetPriority`/`SetPriority`,
  and width/height `_Create_DX8_Texture`. `SurfaceClass(IDirect3DSurface8*)`
  now mirrors desktop COM ownership by adding a reference and reading the
  surface description, so original `TextureClass::Get_Surface_Level()` can wrap
  and release the raw D3D surface safely.
- Runtime purpose: this removes the descriptor-only texture-surface stub that
  blocked original texture surface semantics in current `texture.cpp` and the
  staged `missingtexture.cpp`/`textureloader.cpp`/`dx8texman.cpp` frontier.
  Writable texture unlocks now upload the changed mip level through the Vita
  backend instead of losing the CPU-side update.
- Validation: focused texture surface/provenance/loading/indexed-state
  contracts passed 19/19. The fast no-deploy candidate passed the expanded
  47-test focused gate plus package identity/hash checks. The full no-deploy
  canonical build passed retained host-validation reuse, 68 host unittest
  checks, deterministic restaging, source integration reporting, the original
  `DDSFileClass` `.tga`-to-`.dds` executable contract 11/11, ARM link/package,
  identity verification, compressed VPK validation, diagnostics bundle
  generation, and SHA manifest verification.
- Source report: the canonical integration report records 451 upstream
  original Westwood translation units plus one staged original-owner extraction
  (`staging/commando/loadingscreen.cpp`), 26 Vita platform/renderer/validation
  files, 118 deterministic staging patches, and pristine upstream.
- Artifact: `dist/RenegadeVita-A3.5-dev54.vpk` SHA-256 is
  `11d78031946e7e5b8becd710d7dfe3bce04d52ad5f88e347f5850feeef55a4b2`;
  packaged eboot/SELF SHA-256 is
  `82a66e1d06e244ef6a1bc1a82a3f06dd73d296f079f7f501645abfe7df0fb657`;
  ELF SHA-256 is
  `3b2afcd0337b316fff4b9a1c24a0877d94156c24b67b0596fc6d9517cd236b08`.
- Boundary: dev54 has not been physically tested and no Vita deployment was
  attempted. The next hardware run should manually install dev54, verify
  audible Logan dialogue and material/texture appearance, then inspect
  `ux0:data/renegade/user/logs/a35-dev54-runtime.log`, especially `texture
  loaded`, `loaded_dds/tga`, `checker_bind`, `invalid_bind`, `speech=`, and
  `stream_mix` if dialogue is still inaudible or materials remain incorrect.

## 2026-08-28 — dev53 texture provenance telemetry

`[██████████] 12/12 canonical source/build gates complete`

- Texture diagnostics: the Vita DX8 boundary now records successful retail
  texture loads by source path (`dds` or `tga`) and logs the first 24 loaded
  textures with size, mip count, DX8 format, resident bytes, checksum, alpha,
  fallback state, and native texture id. Checkerboard fallback binds are counted
  separately from invalid/null texture binds so pink/black visibility can be
  tied to missing/decode/upload fallback rather than generic bind failure.
- Runtime breadcrumbs: the `A3.5 perf` line now includes
  `loaded_dds/tga=%llu/%llu` and
  `source/invalid/unsupported/decode/upload_fail/checker/checker_bind/invalid_bind`.
  Capture JSON and capture-bundle comparisons now carry `texture_dds_loads`,
  `texture_tga_loads`, and `texture_checkerboard_binds`.
- Validation: focused texture provenance, loading-screen, indexed-state, and
  capture-compare contracts passed 17/17. The fast no-deploy candidate passed
  the expanded 42-test focused gate plus package identity/hash checks. The full
  no-deploy canonical build passed retained host validation reuse,
  deterministic restaging, source integration reporting, the original
  `DDSFileClass` `.tga`-to-`.dds` executable contract 11/11, ARM link/package,
  identity verification, compressed VPK validation, diagnostics bundle
  generation, and SHA manifest verification.
- Source report: the canonical integration report records 451 upstream
  original Westwood translation units plus one staged original-owner extraction
  (`staging/commando/loadingscreen.cpp`), 26 Vita platform/renderer/validation
  files, 118 deterministic staging patches, and pristine upstream.
- Artifact: `dist/RenegadeVita-A3.5-dev53.vpk` SHA-256 is
  `bf3116fb0e122edd359b3a0ce2dffaa90df0b58599e77cfd803d825fa8d85699`;
  packaged eboot/SELF SHA-256 is
  `c384aba19d06450fc8cd1f6071083028001f12d1a3252ccffa7bbf1362030b49`;
  ELF SHA-256 is
  `ea279c8848c6f9df15f20b9c582855fb5c4a252662a495ec9e320db66ca6badb`.
- Historical boundary: dev53 was not physically tested before dev54 superseded
  it. Its diagnostics remain retained for comparing texture provenance,
  checkerboard fallback binds, active speech state, and stream-mix evidence if
  a later physical log needs source-level comparison.

## 2026-08-28 — dev52 active-conversation speech object diagnostics

`[██████████] 12/12 canonical source/build gates complete`

- Dialogue diagnostics: the active conversation state now reports the original
  speech object that actually owns playback. Soldier/orator remarks are read
  from `SoldierGameObj::CurrentSpeech`; non-orator conversation sounds still
  use `ActiveConversationClass::CurrentSound`. The probe is read-only and does
  not start, stop, advance, or create sounds.
- Runtime breadcrumbs: the `A3.5 mission progress` line now includes
  `speech=speaker:%d src:%d present/scene/culled/playing=%d/%d/%d/%d`,
  `class/type/state=%d/%d/%d`, and `dur/dropoff/dist=%u/%.3f/%.3f`. Combined
  with dev51 `stream_mix`, this separates "no original speech object",
  "speech exists but is culled", "speech is in the scene but not playing", and
  "speech is playing while decoded stream samples are zero or nonzero."
- Validation: focused mission-conversation diagnostics passed 10/10, the Vita
  audio provider contract passed 1/1, the route-session runner passed 11/11,
  the fast no-deploy build passed package identity/hash checks, the executable
  original `DDSFileClass` `.tga`-to-`.dds` alias contract passed 11/11, and
  the full no-deploy canonical build passed retained host validation reuse,
  deterministic restaging, source integration reporting, ARM link/package,
  identity verification, compressed VPK validation, diagnostics bundle
  generation, and SHA manifest verification.
- Source report: the canonical integration report records 451 upstream
  original Westwood translation units plus one staged original-owner extraction
  (`staging/commando/loadingscreen.cpp`), 26 Vita platform/renderer/validation
  files, 118 deterministic staging patches, and pristine upstream. The
  conversation diagnostics patch now explicitly covers `soldier.h`.
- Artifact: `dist/RenegadeVita-A3.5-dev52.vpk` SHA-256 is
  `d411723bb38a34afb68e4e324799c0f6bccab2e61f08d02fbdf47ea8afc6d8c8`;
  packaged eboot/SELF SHA-256 is
  `536bb10b276ac2b1ead72869d8331692f419fcc2c5b8161fcb88ac29211fa666`;
  ELF SHA-256 is
  `602b35d8d9832937610e729a603d2ff871f14a1943e0d3e530ce2016364f0f9f`.
- Boundary: dev52 has not been physically tested and no Vita deployment was
  attempted. The next hardware run should manually install dev52, verify
  audible Logan dialogue and material/texture appearance, then inspect
  `ux0:data/renegade/user/logs/a35-dev52-runtime.log`, especially the
  `speech=` and `stream_mix` fields if dialogue is still inaudible.

## 2026-08-28 — dev51 streamed-dialogue mix isolation candidate

`[██████████] 12/12 canonical source/build gates complete`

- Audio diagnostics: the Vita Miles provider now marks opened streams,
  isolates their contribution into a stream-only mix accumulator, and reports
  stream buffers, frames, nonzero buffers, peak sample, and active streamed
  sample count. This preserves original WWAudio/conversation ownership while
  separating "stream decoded but silent in the output mix" from "stream mixed
  nonzero samples but still not audible on hardware."
- Runtime breadcrumbs: the `A3.5 audio` line now includes
  `stream_mix=buffers:%llu frames:%llu nonzero:%llu peak:%u` and
  `allocated/active/streams=%u/%u/%u`, alongside the existing dialogue,
  cinematic, stream-read/decode/start, and Vita output counters.
- Validation: the host Vita Miles provider test now asserts stream-only mixed
  buffer/frame/nonzero/peak behavior and post-close active-stream accounting.
  Focused audio/build-script/diagnostic contracts passed 14/14, the fast
  no-deploy candidate passed 37/37 focused contracts, the executable original
  `DDSFileClass` `.tga`-to-`.dds` alias contract passed 11/11, and the full
  no-deploy canonical build passed retained host validation reuse,
  deterministic restaging, source integration reporting, ARM link/package,
  identity verification, compressed VPK validation, diagnostics bundle
  generation, and SHA manifest verification.
- Source report: the canonical integration report records 451 upstream
  original Westwood translation units plus one staged original-owner extraction
  (`staging/commando/loadingscreen.cpp`), 26 Vita platform/renderer/validation
  files, 118 deterministic staging patches, and pristine upstream.
- Artifact: `dist/RenegadeVita-A3.5-dev51.vpk` SHA-256 is
  `5e4d371ac6f1c509a31f0b6c3fb47580dcb7dc4fef15a20aa6da01532f4f2e74`;
  packaged eboot/SELF SHA-256 is
  `10ff2488c2ea19d003c4ec328c74a683b0654b4f8a4f2917a7c3e97794293e24`;
  ELF SHA-256 is
  `e43764f3a6eacec16544c59340fa7bcadfc8f17ca3bcdf0035ad6b1fe7452e6d`.
- Boundary: dev51 has not been physically tested and no Vita deployment was
  attempted. The next hardware run should manually install dev51, verify
  audible Logan dialogue and material/texture appearance, then inspect
  `ux0:data/renegade/user/logs/a35-dev51-runtime.log`, especially the
  `stream_mix` fields if dialogue is still inaudible.

## 2026-08-28 — dev50 texture descriptor and SDK-root canonical candidate

`[██████████] 12/12 canonical source/build gates complete`

- Source correction: the Vita DX8 texture boundary now reports DDS texture
  descriptors in original DX8 `D3DFORMAT` terms instead of raw `WW3DFormat`
  enum values. This preserves the original `TextureClass::Init()` round trip
  through `D3DFormat_To_WW3DFormat()` and prevents the shipped
  `WW3D_FORMAT_DXT1` value from being misread as `D3DFMT_R8G8B8`.
- Audio contract: the Vita Miles provider mixer test now validates the whole
  four-frame mixed buffer for mono/pan-left and stream/pan-center cases, locking
  the single-rate cursor behavior needed for streamed dialogue.
- Build-system fix: the canonical and fast build scripts now default to the
  documented `/usr/local/vitasdk` via `RENEGADE_VITASDK`, and CMake detects
  vitaGL physical-contiguous memory names with declaration-aware enum matching.
  The dev50 canonical configure selected `VGL_MEM_SLOW` from `/usr/local/vitasdk`.
- Validation: focused audio/loading/build-script contracts passed 10/10, the
  fast no-deploy candidate passed 37/37 focused contracts, the executable
  original `DDSFileClass` `.tga`-to-`.dds` alias contract passed 11/11, and the
  full no-deploy canonical build passed retained host validation reuse,
  deterministic restaging, source integration reporting, ARM link/package,
  identity verification, compressed VPK validation, diagnostics bundle
  generation, and SHA manifest verification.
- Source report: the canonical integration report records 451 upstream original
  Westwood translation units plus one staged original-owner extraction
  (`staging/commando/loadingscreen.cpp`), 26 Vita platform/renderer/validation
  files, 118 deterministic staging patches, and pristine upstream.
- Artifact: `dist/RenegadeVita-A3.5-dev50.vpk` SHA-256 is
  `2c9fe46c04596171ba1bc5fa7f47b13d7b95ba565b751b9e528147d982d722b1`;
  packaged eboot/SELF SHA-256 is
  `f9df6d460599154a061a1240465ca1fcfa5ec4fd29d717384c1ff42ba1e673ff`;
  ELF SHA-256 is
  `3b5ed7597bfc36f14240cff75fbe2d4437e2ae8298eba57a4aa3ce22d0238725`.
- Boundary: dev50 has not been physically tested and no Vita deployment was
  attempted. The next hardware run should manually install dev50, verify
  audible Logan dialogue and material/texture appearance, then inspect
  `ux0:data/renegade/user/logs/a35-dev50-runtime.log`.

## 2026-08-28 — dev49 canonical dialogue telemetry and DDS-first texture candidate

`[██████████] 12/12 canonical source/build gates complete`

- Source correction: the Vita DX8 texture boundary now tries the original
  `DDSFileClass` route before the loose Targa route, so retail material names
  ending in `.tga` can resolve to the shipped `.dds` payloads through the
  original MIX/FileFactory chain. Targa remains as the fallback for real
  uncompressed `.tga` assets, and the first 16 texture fallbacks now log
  bounded reason/name breadcrumbs.
- Audio diagnostics: the Vita Miles-compatible provider now records stream
  bytes read, decoded frames, stream start success/silent/zero-volume counts,
  last stream name/rate/volume/pan, mix buffer/frame/nonzero/peak counters, and
  Vita output write counts. Runtime `A3.5 audio` breadcrumbs include those
  fields alongside dialog/cinematic category volumes.
- Build-system fix: canonical CMake now detects whether the installed vitaGL
  headers expose physical-contiguous memory as `VGL_MEM_PHYCONT` or
  `VGL_MEM_SLOW`, keeping the renderer memory telemetry portable across the
  two VitaSDK layouts present on this machine. The canonical build script also
  records the no-retail retained-host-validation fallback instead of failing
  when the local Steam retail tree is unavailable in WSL.
- Validation: focused fast contracts passed 37/37, including a new WWAudio
  stream-callback provider test and the updated DDS-first texture boundary
  contract. A new executable host contract also links original `DDSFileClass`
  and verifies `.tga` material names map to `.dds` factory lookups: 9/9. The
  full no-deploy canonical build passed retained host validation reuse,
  deterministic restaging, source integration reporting, ARM link/package,
  identity verification, compressed VPK validation, diagnostics bundle
  generation, and SHA manifest verification.
- Source report: the canonical integration report now records 451 upstream
  original Westwood translation units plus one staged original-owner extraction
  (`staging/commando/loadingscreen.cpp`), 26 Vita platform/renderer/validation
  files, 118 deterministic staging patches, and pristine upstream.
- Artifact: `dist/RenegadeVita-A3.5-dev49.vpk` SHA-256 is
  `abb0d3f8a6f895504ee78808ec834de3446d903ea912a8855d2f8e157fc75207`;
  SELF SHA-256 is
  `d6212ac5abd77f825c7d19eca3b9d549b3087d0919be7e7296d066476d0b38e0`;
  ELF SHA-256 is
  `78c76b5da8af4692a3ea20327d80b95fdc85ffd37547932e65eebe66ccd5c270`.
- Boundary: dev49 has not been physically tested and no Vita deployment was
  attempted. The next hardware run should manually install dev49, verify
  audible Logan dialogue and texture appearance, then inspect
  `ux0:data/renegade/user/logs/a35-dev49-runtime.log`.

## 2026-08-25 — broad Vita open-source reference toolkit

`[██████████] 10/10 current tooling gates complete`

- Scope: implemented the non-audio open-source reuse pass as isolated tooling
  and provenance. No gameplay/runtime source was changed, no external source
  tree was imported into the port, no retail data was packaged, and the Vita
  filesystem was not touched.
- Reference pull: `tools/vita_open_source_references.yml` pins 14 repositories
  for the current broad blockers: VitaSDK build/toolchain/samples, vitaGL,
  Vita3K, vita-crashdump, vita-parse-core, libvcp, Sokol audio,
  DaedalusX64-vitaGL, SRB2Kart Vita, Alisa-Vita, Vita Recorder, and psp2spvc.
  `python3 tools/fetch_vita_open_source_references.py` fetched 14/14 into
  `/tmp/renegade-vita-reference-cache`; the provenance report is
  `reports/generated/vita_open_source_reference_fetch.json`.
- License boundary: GPL-2.0-only and NOASSERTION projects are explicitly
  study-only. The compatible references are still fetched outside the source
  tree until a future blocker justifies a minimal copied implementation and
  reuse-ledger entry.
- Tooling added: `tools/fetch_vita_open_source_references.py` validates the
  manifest, uses the skill fetch helper with anchored sparse paths, verifies
  exact commits, counts materialized files, and writes the fetch report.
  `tools/run_vita3k_candidate.py` provides an optional Vita3K emulator-only
  runner and writes receipts with `physical_acceptance=false`.
- Source review: `reports/VITA_OPEN_SOURCE_REFERENCE_INSIGHTS.md` records the
  validated reference findings: Vita3K CLI flags, vitaGL renderer diagnostic
  flags and texture-cache conflict, Sokol's current Vita SceAudio backend,
  crash-dump parser feature targets, and license-based study-only boundaries.
- Validation: `python3 -m py_compile` passed for the new scripts; `bash -n`
  passed for the fetch helper; 62 focused Python tool tests passed, including
  `tools.test_vita_open_source_references`; the full reference fetch passed;
  the dev48 Vita3K dry-run generated
  `build/vita3k-evidence-dry-run/A3.5-dev48-20260825T174200Z/` against VPK
  SHA-256 `7830e41ef8ea98f1ce914091a292a7cceacb2b4bb5b5f20381047af446e2e067`.
- Boundary: no Vita3K executable was found; actual emulator execution remains
  unavailable until `VITA3K_EXE` or `--vita3k-exe` points to one. Emulator
  evidence will remain separate from physical Vita acceptance.

## 2026-08-24 — physical handoff read-only check

The Vita endpoint is online and exposes the admitted input/file capabilities, but
the installed executable is still the restored A3.5-dev46 SELF
`bb42fa9fbbf80e6eb90add5d3ae1bed708f1a9847f61ddc3d3fa441b4a10b244`. The device
still contains only the stale pre-dialogue route
`5ef2ee8f2ed5d4f301ec20ef95c73fe7aea9956a32e9cc41aecf84999191e895`. No app was
launched, no files were changed, and no dev48 deployment was performed. The
next approved hardware action is dev48 installation followed by a fresh
user-controlled record; the stale route remains inadmissible.

## 2026-08-25 — stale pre-dialogue replay closed

The retained route `5ef2ee8f2ed5d4f301ec20ef95c73fe7aea9956a32e9cc41aecf84999191e895`
is now explicitly rejected by the dev48 route runner. Device evidence showed
that it was recorded before the TranslateDB object-factory fix: Logan's initial
conversation ended near frame 545 in the recording but remained active to about
frame 1345 in the corrected runtime, after which the replay reached no pistol
and settled in a corner. The route checksum was valid; its mission timing was
not. A new user-controlled record on the corrected candidate is required before
another replay can be admitted. Runner syntax and the 11-case route-runner
contract pass.

## 2026-08-25 — dev48 dialog-volume source/build candidate

`[██████████] 10/10 current evidence gates complete`

- Source correction: the Vita WWAudio path now initializes
  `m_DialogVolume` and `m_CinematicVolume` to original defaults in the
  constructor path used by `application_audio.Initialize()` without the desktop
  registry/default-volume route. This is a narrow audio-category fix below the
  dev47 string/sound-id lookup repair; it does not replace WWAudio,
  ConversationMgr, or retail data ownership.
- Diagnostics: `A3.5 audio` runtime breadcrumbs now include
  `volumes_dialog/cinematic`, so the next hardware run can distinguish
  category-volume failure from stream decode/mix/routing failure if dialogue is
  still inaudible.
- Build evidence: deterministic restage applied the WWAudio constructor patch,
  focused fast contracts passed 37/37, the dev48 package completed 15
  incremental ARM/package steps, identity verification passed, compressed VPK
  validation passed, and `SHA256SUMS` verified. VPK SHA-256 is
  `7830e41ef8ea98f1ce914091a292a7cceacb2b4bb5b5f20381047af446e2e067`;
  SELF SHA-256 is
  `0e61044df081b36b1a74da88c6157149cc27e818fca26f7bde537d00f710ec23`;
  ELF SHA-256 is
  `a4416e16a4678c645e492c91f55c4fc0decae095fb4589d947d9559ee1dc63bd`.
- Automation: the route runner is updated to exact dev48 hashes and runtime
  log path. It keeps dev46 and earlier exact hashes as rollback predecessors
  and intentionally does not admit failed dev47 as a predecessor.
- Boundary: dev48 is not deployed and has no physical audio acceptance. The
  retained dev43 no-dialogue route remains invalid for acceptance after dev47/
  dev48 dialogue timing changes. Next hardware should first verify audible
  dialogue and then record a fresh route; replay should come after that.

## 2026-08-25 — dev47 physical replay failed: lookup fixed, route/audio failed

`[██████████] 10/10 current evidence gates complete`

- Physical result: the approved dev47 replay failed. User observation reported
  the retained route was not followed, the player got stuck in a corner, and
  there was still no audible dialogue.
- Evidence is under
  `build/device-evidence/a3.5-dev47-route-replay-20260825-035432/`. The run
  reached `REPLAY_ACTIVE` with route SHA-256
  `5ef2ee8f2ed5d4f301ec20ef95c73fe7aea9956a32e9cc41aecf84999191e895`, but was
  manually aborted after route divergence. The app was stopped and no new crash
  dump was recorded (`new_count=0`).
- Diagnostic split: dev47 did fix the concrete `STRINGS.TDB` object-row
  problem. Early `MTU_LOGAN_START` lines changed from dev46's `str=0` and
  `sound=-1` to `str=1` with valid sound ids such as `163849115`,
  `163849120`, `163849130`, `163849447`, and `163849137`. Audio counters also
  showed stream opens and starts with `last_error=no error`.
- Failure interpretation: because dialogue rows and durations now participate
  in runtime state, the old route recorded under no-dialogue timing is no
  longer timing-equivalent. That explains route divergence. It does not accept
  dialogue audio, because the user still heard no dialogue despite valid sound
  ids and stream counters.
- Device end state: the runner's VitaCompanion FTP rollback failed with
  `550 Could not allocate memory`, so dev46 was restored manually through a
  VDB1 staged replace. Final installed SELF is dev46
  `bb42fa9fbbf80e6eb90add5d3ae1bed708f1a9847f61ddc3d3fa441b4a10b244`; app
  status is stopped. A best-effort removal of the temporary rollback stage file
  reported file-remove failure, likely because the staged replace had already
  moved it.
- Boundary: dev47 is failed physical evidence. Next source work must diagnose
  inaudible streamed dialogue separately from SFX and must use a route strategy
  that waits for the new dialogue/control timing or records a fresh route after
  dialogue behavior is accepted.

## 2026-08-25 — dev47 TranslateDB object-factory source/build candidate

`[██████████] 10/10 current evidence gates complete`

- Diagnosis from dev46 physical replay: dialogue reached active M00
  conversations, the message-window render pass ran, and audio SFX output
  worked, but every active tutorial text lookup returned no string object and
  no sound id. Representative `MTU_LOGAN_*` entries logged
  `text/sound/str/def=<id>/-1/0/0`, while provider counters showed successful
  output start, sample-file loads, and sample starts for footsteps, weapons,
  reload, and impacts. This separates the current no-dialogue failure from the
  audio device/provider path.
- Source correction: the A31 original-source closure now links
  `wwtranslatedb/translateobj.cpp` and `wwtranslatedb/stringtwiddler.cpp`, the
  original translation database object factories required for
  `SaveLoadSystemClass::Load()` to instantiate `STRINGS.TDB` rows. No
  replacement dialogue system, asset conversion, or runtime data mutation was
  added.
- Build evidence: focused dialogue/audio/route/physical-gate contracts passed
  before packaging, then A3.5-dev47 fast package passed 35 focused contracts,
  ELF/SELF/VPK identity, compressed VPK validation, SHA manifest, and retail
  exclusion. VPK SHA-256 is
  `4845d1f5124ecab4b3c2657f3c9910bc697a65d4f3afa7e9064ba6b348a1facf`;
  SELF SHA-256 is
  `525b3d8af2f8cb44d5f1a9f05be3e0e79c1c0fc7846a11dd627e1141b197112e`;
  ELF SHA-256 is
  `cf2ed4da5107e63a026bb343bb7d8795d2f2ffa8db18b7ddf9d9aa24840e9089`.
- Automation: the route runner is locally updated to exact dev47, admits exact
  dev47 plus known exact prior dev46-through-dev7 executables, uses dev47
  runtime/evidence paths, and supplies the dev47 ELF/SHA to VDB crash reports.
- Boundary: dev47 is a source/build/package candidate only. Do not deploy or
  touch the Vita filesystem without explicit approval. The next physical gate
  is the same retained route replay, with user-observed dialogue plus returned
  text/sound/string/definition and provider counters.

## 2026-08-25 — dev46 dialogue presentation and audio-diagnostic candidate

`[██████████] 10/10 current evidence gates complete`

- Source correction: the direct Vita render envelope now restores the original
  interactive message-window pass after `CombatManager::Render()` and before
  the objective viewer/end-render path. This addresses the concrete text
  dialogue presentation gap without replacing ConversationMgr, DialogMgr, HUD,
  or Combat ownership.
- Diagnostics: mission-progress logging now records the active conversation
  remark text id, sound id, `STRINGS.TDB` object availability, and sound
  definition availability. The Vita Miles-compatible provider exposes bounded
  runtime counters for output start, sample-file load, stream open, sample
  start, active/allocated sounds, and the last provider error. The direct
  runtime logs these after audio init, periodically, and at final teardown.
- Build evidence: focused dialogue/render/audio-provider/physical-gate
  contracts passed, then A3.5-dev46 fast package passed 34 focused contracts,
  ELF/SELF/VPK identity, compressed VPK validation, SHA manifest, and retail
  exclusion. VPK SHA-256 is
  `bbf57d346ca373042cc4e2d4be0600617c6f9b4031466a4c08324e221f5aece9`;
  SELF SHA-256 is
  `bb42fa9fbbf80e6eb90add5d3ae1bed708f1a9847f61ddc3d3fa441b4a10b244`;
  ELF SHA-256 is
  `06d602aa57884f1a9d3f3e47cec0370849f6d4c87751417fc843fb28084eb680`.
- Physical replay evidence is under
  `build/device-evidence/a3.5-dev46-route-replay-20260825-034048/`. It used
  the retained dev43 route SHA-256
  `5ef2ee8f2ed5d4f301ec20ef95c73fe7aea9956a32e9cc41aecf84999191e895`,
  returned PASS, verified `SHA256SUMS`, and returned to LiveArea cleanly.
  User observation: no dialogue, only SFX such as footsteps, walking, shooting,
  reloading, bullet puffs, ricochet, and impacts.
- Runtime diagnosis: message-window render closure was active, but every
  logged tutorial conversation lookup had `sound=-1`, `str=0`, and `def=0`.
  Audio provider counters remained healthy for SFX. Dev46 therefore proves the
  no-dialogue defect is upstream of sound creation/decode/output: the
  `STRINGS.TDB` object rows were not being instantiated into TranslateDB.

## 2026-08-25 — dev45 replay auto-exit pass

`[██████████] 10/10 current evidence gates complete`

- Source fix: route replay now requests clean exit only after all recorded
  samples are consumed, and the direct Vita runtime's START-exit poll also
  accepts that bounded route-complete signal. Physical START remains a live
  abort; original Input/Combat action ownership is unchanged.
- Build evidence: A3.5-dev45 fast package passed 33 focused contracts, ELF/
  SELF/VPK identity, compressed VPK validation, SHA manifest, and retail
  exclusion. VPK SHA-256 is
  `760995ea23896216349d75fc4c20caba7caa54c3fd73311d331051a31d5e939f`;
  SELF SHA-256 is
  `950950e04e6ae541ef076a9ae017f47af846ebaab169879621c2b7ea54d741b5`;
  ELF SHA-256 is
  `fe67954914c13d66af07b45786897c22f887acbc662931c0e5f3a4140900743b`.
- Replay evidence is under
  `build/device-evidence/a3.5-dev45-route-replay-20260825-025927/`. The runner
  admitted the dev43 route SHA-256
  `5ef2ee8f2ed5d4f301ec20ef95c73fe7aea9956a32e9cc41aecf84999191e895`,
  returned PASS, and verified `SHA256SUMS`.
- Runtime evidence: `latest-session.log` records
  `replay complete: injecting clean exit sample=5958/5958`,
  `START exit request detected`, and
  `[LIFECYCLE] END status=clean candidate=A3.5-dev45`. Route validation remains
  version 2, 5,958 samples, complete, untruncated, exact-size, checksum
  matched; retail M00 remains unchanged at
  `84f14f6267dd8a88563b3d31540bf857df0b8e111144944cb582edd246f2d438`.
- Device end state: user observed automatic LiveArea return; VDB app status is
  stopped, crash delta reports `new_count=0`, and installed SELF is exact
  dev45 `950950e04e6ae541ef076a9ae017f47af846ebaab169879621c2b7ea54d741b5`.
- Boundary: this accepts the current route/replay clean-exit automation gate.
  It does not by itself accept loading-screen visual correctness, NPC material
  correctness, sky/material appearance, Havoc arm/weapon visibility, audio, or
  longer mission stability.

## 2026-08-25 — dev43 replay fidelity pass with manual-exit caveat

`[█████████░] 9/10 current evidence gates complete`

- Replay evidence is under
  `build/device-evidence/a3.5-dev43-route-replay-20260825-023903/`. The runner
  admitted explicit route source
  `build/device-evidence/a3.5-dev43-route-record-20260825-022835/input-route-v1.bin`
  with SHA-256
  `5ef2ee8f2ed5d4f301ec20ef95c73fe7aea9956a32e9cc41aecf84999191e895`.
- User-observed replay fidelity: gate, ladder, pistol obtain, and pistol
  firing were 1:1 with the recording.
- Runtime evidence: replay receipt PASS, clean lifecycle, no new PSP2DMP,
  unchanged retail M00 SHA-256
  `84f14f6267dd8a88563b3d31540bf857df0b8e111144944cb582edd246f2d438`,
  `Weapon_Pistol_Player`, `fired_total=36`, skin deformation failures `0`,
  indexed submissions rejected `0`, and loading capture validation PASS.
- Caveat: the replay froze at the end and did not return to LiveArea until the
  user pressed START manually. The log then records `START exit request
  detected` and clean teardown. Do not count this as an automatic clean-exit
  replay pass.
- End state: exact dev43 SELF remains installed on the Vita:
  `c81cf891597d97720190b997d79cb67b56fe12911349f31b7ae9e3dfffaba935`.

## 2026-08-25 — dev43 clean route recording recovered after harness false-reject

`[█████████░] 9/10 current evidence gates complete`

- Now: A3.5-dev43 is the current physical route/runtime evidence point. It
  retains the dev40 loading path and later crash/runner fixes, then corrects
  the route activation gate so the runner does not pull an active player out
  when objective states are already hidden.
- Physical run: the user pressed START after the range gate opened. Runtime
  evidence under
  `build/device-evidence/a3.5-dev43-route-record-20260825-022835/` shows
  `route_activation_observed=1`, clean lifecycle end, no new PSP2DMP, 5,958
  recorded route samples, original Combat teardown, and unchanged retail M00
  SHA-256 `84f14f6267dd8a88563b3d31540bf857df0b8e111144944cb582edd246f2d438`.
- Progression: the route reached `Weapon_Pistol_Player`, fired the pistol
  (`fired_total=36`), observed the Logan/range transition, and exited cleanly.
  The retained route SHA-256 is
  `5ef2ee8f2ed5d4f301ec20ef95c73fe7aea9956a32e9cc41aecf84999191e895`.
- Harness correction: the original dev43 runner falsely rejected the recording
  because its pistol regex required positive `rounds=N/M`; the original runtime
  logs pistol state as `rounds=-1/N`. The runner now requires
  `Weapon_Pistol_Player` plus `fired_total > 0`, and focused route/mission/input
  tests pass 21/21.
- Capture evidence: loading-screen frame/state and pre-clean-exit state were
  pulled after the false-reject. `tools/validate_vita_loading_capture.py` passes
  for the returned loading BMP/state. This remains capture/metadata evidence;
  it does not by itself accept loading-screen visual correctness.
- Device end state: the failed-run cleanup restored exact prior dev18 SELF
  `058a10a594a8038833d8cced9a4b7a5207a4100079da44beef5c645a7ca69278`.

## 2026-08-24 — dev40 original TGA orientation candidate

`[█████████░] 9/10 current evidence gates complete`

- Historical: A3.5-dev40 was the active source/build/package candidate at this
  point. No dev40 Vita deployment or runtime iteration was attempted.
- Source correction: original `TextureLoader` keeps a Targa open, toggles
  `TGAIDF_YORIGIN`, then calls `Targa::Load()`. Dev39 admitted `.tga`
  textures but closed/reopened before load and still retained a
  loadscreen-only UV flip. Dev40 restores the original TGA Y-origin ordering,
  removes `Should_Flip_Loading_Texture_V` / `flip_texture_v` from mesh and
  indexed submissions, and records `loading_texture_v_flip_enabled=false` in
  returned loading visual-gate metadata.
- Retained fixes: dev40 keeps the shared original LoadingScreenClass owner,
  CombatManager progress ownership, original `loading_screen.Render(true)`
  callback semantics, scoped 640x480 loading resolution mapped to Vita 960x544,
  the required returned loading BMP/state capture gate, dev35's heap
  `A31FrameHistory` stack-frame fix, dev36's camera-Y boundary correction,
  dev37's DataSafe invalid-handle guard, dev38's schema-v4 visual gate, dev39's
  `.tga` texture admission, and the indexed shader/texture state fix for
  original sky/star/cloud dynamic indexed submissions.
- Evidence: focused loading/capture/comparator contracts pass 13/13. Broader
  route/loading/crash no-device contracts pass 28/28. Fast package focused
  contracts now pass 27/27 including camera/input route checks. The host
  loading-backdrop probe still passes against
  local retail data at
  `/mnt/d/SteamLibrary/steamapps/common/Command & Conquer Renegade`.
- Package evidence: ARM ELF compile/link, SELF/VPK identity, packaged eboot
  match, compressed VPK validation, SHA manifest, and retail-payload exclusion
  pass; the VPK contains only `eboot.bin` and `sce_sys/param.sfo`.
- Exact hashes: VPK
  `7dcd50a14b95c5ba899ae5cc557221eff7b449ed664bf58471dccf82e4f756d7`;
  packaged SELF `f59209cdecd00dcc398e8c8a13b7af96e2a2c75ad6d737c2ec33b80069ae9461`;
  ELF `15ecc59aecc8736c1dbeffddc81d42f58e53f3715be3925ae6424a5f55fbe77d`;
  map `ddad433bdb5c03f289c4f1e3c07442c60164732a1728d8f1d20768851ade0b15`;
  symbols `a7fe14f19acc20c07140a62d31e0fe7411f17cd3ed05dbc4ba633e03d0c43123`.
- Constraint: do not claim loading-screen correctness, camera correctness,
  pistol-shot stability, or visual/audio correctness until physical Vita
  evidence returns. The first approved physical gate remains loading-screen
  visual acceptance using user observation plus the returned BMP/state metadata.
  Only after that gate passes should user manual input establish a fresh route
  recording.

## 2026-08-24 — dev39 original loading TGA route candidate

`[█████████░] 9/10 current evidence gates complete`

- Historical: A3.5-dev39 is superseded by A3.5-dev40. No dev39 Vita deployment
  or runtime iteration was attempted.
- Source correction: the original-retail host probe proves the Renegade
  multiplayer loading model `if_lvl94load.w3d` resolves
  `loadscreen_beam.tga` and `loadscreen_cnc_1..4.tga` through the original
  FileFactory/MIX/WW3DAssetManager owner with full-tile UVs. The Vita DX8
  boundary now routes `.tga` texture filenames through `_Create_DX8_Surface()`
  before creating the texture instead of sending them through the DDS-only
  archive loader. This addresses the concrete black/missing loading-texture
  cause without replacing the original loading-screen owner.
- Retained fixes: dev39 keeps the shared original LoadingScreenClass owner,
  CombatManager progress ownership, original `loading_screen.Render(true)`
  callback semantics, scoped 640x480 loading resolution mapped to Vita 960x544,
  the bounded `loadscreen_*` V correction, the required returned loading
  BMP/state capture gate, dev35's heap `A31FrameHistory` stack-frame fix,
  dev36's camera-Y boundary correction, dev37's DataSafe invalid-handle guard,
  and dev38's schema-v4 returned loading visual-gate metadata. It also retains
  the indexed shader/texture state fix for original sky/star/cloud dynamic
  indexed submissions.
- Evidence: fast package focused contracts pass 18/18. Independent
  route-runner/loading/capture contracts pass 20/20 after moving the hardware
  runner to exact dev39. A broader no-device crash/loading/route suite passed
  25/25 before the runner relabel. The host loading-backdrop probe passes
  against local retail data at
  `/mnt/d/SteamLibrary/steamapps/common/Command & Conquer Renegade`.
- Package evidence: ARM ELF compile/link, SELF/VPK identity, packaged eboot
  match, compressed VPK validation, SHA manifest, and retail-payload exclusion
  pass; the VPK contains only `eboot.bin` and `sce_sys/param.sfo`.
- Exact hashes: VPK
  `bce09a36607770bdfb4f78f22573b04637dc48bbf5f9b2ba214ee8e770bb71b1`;
  packaged SELF `ccd306883de8d18f6dd72c2d247e905727c970f31ad095aa52c8b19dde435d0f`;
  ELF `aaf5340ccc4c1b4c84414bdfa4a6af77781e85afed6b288df6f0148e08fd29a0`;
  map `ad45ee98bc2d24112ff3c4c2cd87b479c053157aa1f917c1ccb5705b0fe46c70`;
  symbols `03d712510862ac7ab6132f040c8da2b3845d39ff698b930cf465202b1048e868`.
- Constraint: do not claim loading-screen correctness, camera correctness,
  pistol-shot stability, or visual/audio correctness until physical Vita
  evidence returns. The first approved physical gate remains loading-screen
  visual acceptance using user observation plus the returned BMP/state metadata.
  Only after that gate passes should user manual input establish a fresh route
  recording.

## 2026-08-24 — dev38 loading visual-gate schema candidate

`[█████████░] 9/10 current evidence gates complete`

- Now: A3.5-dev38 is the active source/build/package candidate. No dev38 Vita
  deployment or runtime iteration has been attempted.
- Source correction: returned loading-screen capture evidence now uses schema
  v4 and writes `loading_visual_gate` metadata into `loading-screen-state.json`
  and the summary. The metadata records the expected 640x480 original loading
  logical size, 960x544 native display/framebuffer size, fullscreen mapping,
  original `LoadingScreenClass` ownership, direct VitaGL loading overlay
  disabled, `loadscreen_*` V flip enabled, and gameplay UVs unchanged.
- Retained fixes: dev38 keeps the shared original LoadingScreenClass owner,
  CombatManager progress ownership, original `loading_screen.Render(true)`
  callback semantics, scoped 640x480 loading resolution mapped to Vita 960x544,
  the bounded `loadscreen_*` V correction, the required returned loading
  BMP/state capture gate, dev35's heap `A31FrameHistory` stack-frame fix,
  dev36's camera-Y boundary correction, and dev37's DataSafe invalid-handle
  guard.
- Evidence: loading-screen capture/comparator contracts pass 7/7. Focused
  data-safe, conversation, route-runner, and VDB crash snapshot-delta contracts
  pass 19/19. Fast package focused contracts pass 17/17. ARM ELF compile/link,
  SELF/VPK identity, compressed VPK validation, SHA manifest, and
  retail-payload exclusion pass; the VPK contains only `eboot.bin` and
  `sce_sys/param.sfo`.
- Evidence-gate hardening: the returned loading capture validator now rejects
  bar-only or tiny/misplaced nonblack evidence by measuring full-frame content
  width/height extent and preserving bounding-box, edge-band, and quadrant
  diagnostics. Focused loading/comparison tests pass 12/12; the broader
  no-device crash/loading/route tooling suite passes 30/30 plus shell syntax
  and `BUILD_STATE.json` parsing. This strengthens the next physical loading
  gate but does not claim visual correctness.
- Automation prep: `tools/run_a35_vita_route_session.sh` now targets dev38,
  admits only the exact dev38 SELF plus known exact prior dev37 through dev7
  predecessors, uses dev38 runtime/evidence paths, prints a
  `LOADING_SCREEN_VISUAL_GATE` before launch, requires the loading-screen PASS
  log, pulls `loading-screen-frame.bmp` and `loading-screen-state.json`, then
  validates schema-v4/candidate/runtime-log identity, exact visual-gate
  metadata, native 960x544 24-bit BMP dimensions, nonblank/color evidence,
  broad full-frame content extent, and unchanged retail M00 hash before
  setting `new_route_retained=1`. It
  records the loading capture path and validation report in the receipt,
  snapshots VDB1 crash state before launch, takes a post-run snapshot on
  non-clean/failure paths, compares snapshots locally with
  `tools/vdb_crash_snapshot_delta.py`, directly pulls only new `ux0:/data`
  dumps through VDB1, verifies dump hashes, and supplies the dev38 ELF/SHA to
  VDB crash reports.
- Manual crash retrieval: `tools/collect_latest_vita_crash_dump.sh` now exposes
  the same read-only VDB crash snapshot/delta/pull/hash-check/report path for a
  user-driven crash that happens outside the route runner. The first dev38
  manual-crash collection under
  `build/device-evidence/A3.5-dev38-manual-crash-20260825T005958Z/` found no
  new dump beyond the 16-entry dev37 baseline and reports
  `device_mutation=false`.
- Exact hashes: VPK
  `61627ffbd4ce78d73b6d91fe6c59ab7c50ee3f2cacc77cf6e5fca1648362b34e`;
  packaged SELF `d8293dc331ee4460f5ee4527f08d05085aed263fbfb9846550cf35b575b1184b`;
  ELF `0b7b5f5d442c7e7ffae0e5e4292fc0a266dba42446290cbbdaf89d475a6aa066`;
  map `1ee5f2e1acfea715f72e4ac1f6e04a28c4d902f6b7de495664fcd470b4f54536`;
  symbols `d5ba4c8d5b869134841f7c1164d81c48ac6549ac8dcc88f22a05cc424b048401`.
- Constraint: do not claim loading-screen correctness, camera correctness,
  pistol-shot stability, or visual/audio correctness until physical Vita
  evidence returns. The first approved physical gate remains loading-screen
  visual acceptance using user observation plus the returned BMP/state metadata.
  Only after that gate passes should user manual input establish a fresh route
  recording.

## 2026-08-24 — dev37 VDB-symbolicated DataSafe pistol-crash guard candidate

`[█████████░] 9/10 current evidence gates complete`

- Historical: A3.5-dev37 is superseded by A3.5-dev38. No dev37 Vita deployment
  or runtime iteration was attempted.
- Crash evidence: the VDB PSP2 DMP analyzer was used on the retained dev19
  pistol-shot dump
  `build/device-evidence/a3.5-dev19-route-record-20260824-203126/crash-dumps/psp2core-1787603646-0x0000a634eb-eboot.bin.psp2dmp`
  with dump SHA-256
  `43490e2ed2c52a70fbb6821b3234cc30af83f5735cb373ca46146718d9c3eb90`.
  With descriptor-pinned dev19 ELF SHA-256
  `4eb15480cb7cadb926487a277b157af15326a0f200e75fe7d95b53337c69788e`
  and source-derived module base `0x81012000`, VDB maps the data-abort PC
  `0x810a2d8e` to `GenericDataSafeClass::Get_Entry` at `datasafe.cpp:350`.
- Source correction: dev37 adds deterministic staging patch
  `port/patches/commando-a35-datasafe-invalid-handle-guard.patch`. Release
  builds now fail closed before dereferencing `Safe[list]` in
  `GenericDataSafeClass::Get_Entry`, `Get_Entry_Type`, and
  `Get_Entry_By_Index`; debug `ds_assert` ownership remains intact.
- Retained fixes: dev37 keeps the shared original LoadingScreenClass owner,
  CombatManager progress ownership, original `loading_screen.Render(true)`
  callback semantics, scoped 640x480 loading resolution mapped to Vita 960x544,
  the bounded `loadscreen_*` V correction, the required returned loading
  BMP/state capture gate, dev35's heap `A31FrameHistory` stack-frame fix, and
  dev36's camera-Y boundary correction.
- Evidence: DataSafe crash contract passes 3/3. Focused data-safe,
  conversation, route-runner, and VDB crash snapshot-delta contracts pass
  19/19. Fast compile/package focused contracts pass. ARM ELF compile/link,
  SELF/VPK identity, compressed VPK validation, SHA manifest, and
  retail-payload exclusion pass; the VPK contains only `eboot.bin` and
  `sce_sys/param.sfo`.
- Automation prep at the time: `tools/run_a35_vita_route_session.sh` targeted
  dev37, admitted only the exact dev37 SELF plus known exact prior dev36
  through dev7 predecessors, used dev37 runtime/evidence paths, printed a
  `LOADING_SCREEN_VISUAL_GATE` before launch, requires the loading-screen PASS
  log, pulled `loading-screen-frame.bmp` and `loading-screen-state.json`,
  recorded the loading capture path in the receipt, snapshotted VDB1 crash
  state before launch, took a post-run snapshot on non-clean/failure paths,
  compared snapshots locally with `tools/vdb_crash_snapshot_delta.py`, directly
  pulled only new `ux0:/data` dumps through VDB1, verified dump hashes, and
  supplied the dev37 ELF/SHA to VDB crash reports. It passed shell syntax plus
  10/10 route-session runner tests and the 1/1 crash snapshot-delta comparator
  test.
- Exact hashes: VPK
  `ab2842fb52c8d8349346232d6d2c8d7e58c020aba70a441a635db7d1568d75f4`;
  packaged SELF `f4d05d0c79d0a63ec9c24a94e875f9a46555d8e813aa6272ec3eb50f20e23bce`;
  ELF `f99795324fa3dea5660d9abc750b85ae00167ea705057dbaabd4573ff56887fc`;
  map `66b1f533ebd2c85cf24dea6b1e78674110cb44737ad2ee77b0c9be43b4c7fd54`;
  symbols `a75863d852f446b27448a715b8e148bdf6d381e059816602ddb3e090afd67790`.
- Constraint: do not claim pistol-shot stability, loading-screen correctness,
  camera correctness, or visual/audio correctness until physical Vita evidence
  returns. Latest read-only VDB1 crash retry under
  `build/device-evidence/a3.5-dev37-readonly-crash-retry-20260825T003102Z`
  found 16 existing `ux0:/data` crash entries, matching the older dev34
  snapshot count, with `new_count=0`; the latest user-reported crash is not
  present in that crash root. VDB `debug crash collect --since-bundle` rejects
  both old and fresh snapshots with `crash baseline snapshot schema is invalid`,
  so the route runner intentionally avoids that VDB path and uses local
  snapshot comparison plus direct VDB1 pull/report for future approved cycles.

## 2026-08-24 — dev36 camera-Y/loading-capture source/build/package candidate

`[████████░░] 8/10 current evidence gates complete`

- Historical: A3.5-dev36 is superseded by A3.5-dev37. No dev36 Vita
  deployment or runtime iteration was attempted.
- Source correction: after the latest physical feedback still reported inverted
  camera up/down, dev36 changes only the Vita right-stick Y mouse-delta default
  from inverted to non-inverted. Original `Input::Update_Sliders()` and
  `CCamera` remain unchanged and continue to own action/camera integration.
- Retained fixes: dev36 keeps the shared original LoadingScreenClass owner,
  CombatManager progress ownership, original `loading_screen.Render(true)`
  callback semantics, scoped 640x480 loading resolution mapped to Vita 960x544,
  the bounded `loadscreen_*` V correction, the required returned loading
  BMP/state capture gate, and dev35's heap `A31FrameHistory` stack-frame fix.
- Evidence: compiled Vita controller axis contract passes 22/22. Focused
  input/route/loading/conversation contracts pass 25/25. Fast compile/package
  focused contracts pass 17/17. ARM ELF compile/link, SELF/VPK identity,
  compressed VPK validation, SHA manifest, and retail-payload exclusion pass;
  the VPK contains only `eboot.bin` and `sce_sys/param.sfo`.
- Automation prep at the time: `tools/run_a35_vita_route_session.sh` targeted dev36,
  admits only the exact dev36 SELF plus known exact prior dev35 through dev7
  predecessors, uses dev36 runtime/evidence paths, prints a
  `LOADING_SCREEN_VISUAL_GATE` before launch, requires the loading-screen PASS
  log, pulls `loading-screen-frame.bmp` and `loading-screen-state.json`, records
  the loading capture path in the receipt, and passes shell syntax plus
  route-session runner tests.
- Exact hashes: VPK
  `5fcfcce9c32cb5b09881b79c07f98720d42763659f3c7612665db19b1878ce00`;
  packaged SELF `4451964aeefd1c0e5f690852e7111986f28006dc45900aff292b06d8cdb9e636`;
  ELF `e1ff05515cff40ba224aec1782b204e3a166479b92f1e2de84aefc2aea5d36e2`;
  map `508343cecb2794079d7dda0d259eca5e2e01a6a3f1117fd4ec4b9a0e1a8dfdb1`;
  symbols `dc82fd98fa0b7b852e1bfea443b747189ae2e1d609158957c48ab118ac8e8520`.
- Constraint: do not claim visual or camera correctness until physical Vita
  evidence returns. If explicitly approved for a device run, the first gate is
  still loading-screen layout, orientation, scaling, text placement, and
  progress acceptance using both user observation and the returned loading BMP;
  stop immediately if it is still wrong.

## 2026-08-24 — dev35 stack-frame crash fix source/build/package candidate

`[████████░░] 8/10 current evidence gates complete`

- Historical: A3.5-dev35 is superseded by A3.5-dev36. No dev35 Vita deployment
  or runtime iteration was attempted.
- Crash evidence: the approved dev34 route-record attempt produced
  `psp2core-1787615083-0x0004072f45-eboot.bin.psp2dmp` under
  `build/device-evidence/a3.5-dev34-route-record-20260824-234411/`; SHA-256
  is `fd27001824bccc038c28788ec25be7f4cb51ba8183af2319f652ff05d6eab05c`.
  VDB PSP2 analyzer with module `RenegadeVitaA31` base `0x81047000` maps the
  data-abort PC to `A31_Vita_Run_Interactive_Runtime()` line 605, the function
  prologue. The runtime log stopped after retail preflight.
- Source correction: dev35 moves `A31FrameHistory` off the Vita stack, reuses
  one heap history for loading and gameplay capture, resets it between the
  loading-screen capture and interactive capture stream, and deletes it during
  teardown. The original LoadingScreenClass path and capture gate are retained.
- Evidence: focused loading/route/conversation contracts pass 18/18. Fast
  compile/package focused contracts pass 17/17. ARM ELF compile/link, SELF/VPK
  identity, compressed VPK validation, SHA manifest, and retail-payload
  exclusion pass; the VPK contains only `eboot.bin` and `sce_sys/param.sfo`.
  Objdump shows the `A31_Vita_Run_Interactive_Runtime()` prologue stack
  subtraction reduced from about 276 KB in dev34 to about 17 KB in dev35.
- Automation prep at the time: `tools/run_a35_vita_route_session.sh` targeted
  dev35, admitted only the exact dev35 SELF plus known exact prior dev34
  through dev7 predecessors, used dev35 runtime/evidence paths, printed a
  `LOADING_SCREEN_VISUAL_GATE` before launch, requires the loading-screen PASS
  log, pulls `loading-screen-frame.bmp` and `loading-screen-state.json`, records
  the loading capture path in the receipt, and passes shell syntax plus 9/9
  route-session runner tests.
- Exact hashes: VPK
  `1c6b0926e420962a6eb04518863fd0c949f63b361a403d7ed0f50a968017a709`;
  packaged SELF `1dbb00a3191b1cb11272ee1faf0ca083e480284b9e6d78d7c1c94a287ea3ec56`;
  ELF `b3f63883571dd59ed9831f6935430d02e3e8d3a0a98bd7ad94ed27665b502727`;
  map `85ce85a442890eda324bb7d82f56254d966a9581cb152378b46972006d12ee87`;
  symbols `56e6a804918c91805e6eccd24bb0b35cb7f995d8d9ebdfdf53f7c4d3972f70fa`.
- Constraint: do not claim visual correctness until physical Vita evidence
  returns. If explicitly approved for a device run, the first gate is still
  loading-screen layout, orientation, scaling, text placement, and progress
  acceptance using both user observation and the returned loading BMP; stop
  immediately if it is still wrong.

## 2026-08-24 — dev34 loading-screen capture-gated route source/build/package candidate

`[████████░░] 8/10 current evidence gates complete`

- Historical: A3.5-dev34 is superseded by A3.5-dev35. The approved route-record
  attempt crashed before first original-runtime log and before loading-screen
  capture; rollback restored the prior executable.
- Source correction: dev34 retains dev33's `loadscreen_*` V-orientation bridge
  and adds a required loading-screen capture bundle at original
  `level_ready`. The capture is labelled
  `phase=original-loading-screen reason=level-ready` and is written before
  interactive gameplay capabilities are applied.
- Reuse boundary: the loading path remains the reusable original owner:
  Campaign backdrop parsing, `MenuBackDropClass`, `Render2DSentenceClass`,
  `SaveLoadStatus`, CombatManager progress, and
  `loading_screen.Render(true)` callback behavior; Vita adds only scoped
  resolution mapping, the loading-texture orientation bridge, and the
  evidence-only capture.
- Evidence: focused loading/route/indexed/staging contracts pass 21/21. Fast
  compile/package focused contracts pass 17/17. ARM ELF compile/link, SELF/VPK
  identity, compressed VPK validation, SHA manifest, and retail-payload
  exclusion pass; the VPK contains only `eboot.bin` and `sce_sys/param.sfo`.
- Automation prep: `tools/run_a35_vita_route_session.sh` now targets dev34,
  admits only the exact dev34 SELF plus known exact prior dev33 through dev7
  predecessors, uses dev34 runtime/evidence paths, prints a
  `LOADING_SCREEN_VISUAL_GATE` before launch, requires the loading-screen PASS
  log, pulls `loading-screen-frame.bmp` and `loading-screen-state.json`, records
  the loading capture path in the receipt, and passed shell syntax plus 9/9
  route-session runner tests. It was executed once for an approved route
  recording and crashed before the capture gate; rollback completed.
- Exact hashes: VPK
  `da0a3124b280d700f331a057533b1d71b7013764ef7f889ebef36257c6be3691`;
  packaged SELF `72aa828d090d3e74180b03582378c73c25a737b0ea7ffdc728c80564c35260ef`;
  ELF `0e5a9a4dcd59165ff541f4bcf40e03d37384cffe9f88463f8f10dd14d0997cdb`;
  map `1d9cf27b682bfd9fb0c168709af86b20fcbf40ca4ac09256df38796f7b132e25`;
  symbols `dce75f31cd39b3f62d914eae04a53505a1f4dfb58f86cdebe781b8e0a3d8a188`.
- Constraint: do not claim visual correctness until physical Vita evidence
  returns. If explicitly approved for a device run, the first gate is still
  loading-screen layout, orientation, scaling, text placement, and progress
  acceptance using both user observation and the returned loading BMP; stop
  immediately if it is still wrong.

## 2026-08-24 — dev33 loading-screen texture-orientation source/build/package candidate

`[████████░░] 8/10 current evidence gates complete`

- Historical: A3.5-dev33 is superseded by A3.5-dev34. It was a source/build/package candidate only. No Vita
  filesystem was accessed and no deployment or runtime iteration was attempted.
- Source correction: dev32 kept the original `LoadingScreenClass` owner but
  still inherited a concrete Vita renderer orientation mismatch for
  `loadscreen_*` textures used by the original C&C multiplayer loading W3D.
  Dev33 keeps global gameplay/world UV semantics unchanged and flips V only
  when the bound original texture basename starts with `loadscreen_`.
- Reuse boundary: this remains the reusable loading-screen path. The original
  owner still performs Campaign backdrop parsing, `MenuBackDropClass`,
  `Render2DSentenceClass`, `SaveLoadStatus`, CombatManager progress, and
  `loading_screen.Render(true)` callback behavior; Vita adds only scoped
  resolution mapping and the loading-texture orientation bridge.
- Evidence: focused loading/indexed/staging contracts pass 12/12. Fast package
  focused contracts pass 17/17. ARM ELF compile/link, SELF/VPK identity,
  compressed VPK validation, SHA manifest, and retail-payload exclusion pass;
  the VPK contains only `eboot.bin` and `sce_sys/param.sfo`.
- Automation prep: `tools/run_a35_vita_route_session.sh` now targets dev33,
  admits only the exact dev33 SELF plus known exact prior dev32 through dev7
  predecessors, uses dev33 runtime/evidence paths, prints a
  `LOADING_SCREEN_VISUAL_GATE` before launch, records that logs cannot prove
  visual acceptance, and passes shell syntax plus 9/9 route-session runner
  tests. It has not been executed against the Vita.
- Exact hashes: VPK
  `d7a7386922ab8e8daa887890e7b3bfe71daa8e1ee9e4c03798f44dd3086c1dad`;
  packaged SELF `3f3f0519c16280137ab656d2761f7c659e54170cebeed00a09d316db0d515465`;
  ELF `b36afa9a0841f8d2b41fa808e3dc0aff4069bcd99b086c66465ca3389e4f0171`;
  map `cad0bdadfe9d0ceb0c5cb64ab9e6188fc47dec65e1b0eb895e550311d01d4de1`;
  symbols `7a84eb83de43e8b6046269e5f6433b6f04ab3a1590c98df0c2f1191068b9bb01`.
- Constraint: do not claim visual correctness until physical Vita evidence
  returns. If explicitly approved for a device run, the first gate is still
  loading-screen layout, orientation, scaling, text placement, and progress
  acceptance; stop immediately if it is still wrong.

## 2026-08-24 — dev32 restage-proven shared LoadingScreenClass source/build/package candidate

`[████████░░] 8/10 current evidence gates complete`

- Historical: A3.5-dev32 is superseded by A3.5-dev33. It was a source/build/package candidate only. No Vita
  filesystem was accessed and no deployment or runtime iteration was attempted.
- Source correction: dev31's shared original `LoadingScreenClass` extraction is
  now durable under deterministic staging. `tools/stage_sources.sh` applies
  `commando-a35-shared-loadingscreen-owner.patch`, which creates
  `loadingscreen.cpp/.h` and disables the duplicate in `combatgmode.cpp`.
  A forced-restage build no longer depends on reused staged files.
- Retained loading correction: direct Vita still creates/renders/destroys the
  shared original owner through the bridge, with original Campaign backdrop
  parsing, `MenuBackDropClass`, `Render2DSentenceClass`, `SaveLoadStatus`,
  CombatManager progress, original `loading_screen.Render(true)` callback, and
  scoped 640x480 WW3D/DX8Wrapper/Render2D loading layout mapped to Vita 960x544.
- Evidence: forced-restage A3.5-dev32 fast package passes 17/17 focused
  contracts. Staging/loading contracts pass 7/7. ELF/SELF/VPK identity,
  compressed VPK validation, SHA manifest, and retail-payload exclusion pass;
  the VPK contains only `eboot.bin` and `sce_sys/param.sfo`.
- Exact hashes: VPK
  `075682f499fd41f7783d79bcde25d1bc523224330bc58d2d3374d34288d9cb2d`; packaged
  SELF `a45d2a8b54c48e89327eab498bf9a439f497093e85719ffbce76de664a3eef12`;
  ELF `a9b3831cd6f7d296c61de26b2387e38cc3248e6623b2e787e699595c9c69dc82`;
  map `a6b4a7afcc5a221b2de1d85c752d0cf56814c45885e956391f3940e08ab7962d`;
  symbols `6b897415564fc0858d542332c57b7101f629c325e3bc72b6112581b7d1e941c1`.
- Constraint: the route runner is not updated to dev32 yet. Do not run another
  Vita iteration without explicit approval. If approved, the first gate is
  loading-screen layout, orientation, scaling, text placement, and progress
  acceptance; stop immediately if it is still wrong.

## 2026-08-24 — dev31 shared original LoadingScreenClass source/build/package candidate

`[████████░░] 8/10 current evidence gates complete`

- Historical: A3.5-dev31 is superseded by A3.5-dev32. It was a source/build/package candidate only. No Vita
  filesystem was accessed and no deployment or runtime iteration was attempted.
- Source correction: dev30 still used a Vita-side loading presenter clone.
  Dev31 links a shared original `LoadingScreenClass` implementation from
  `staging/commando/loadingscreen.cpp` and has direct Vita create/render/destroy
  that original owner through a narrow bridge. The scoped original 640x480
  WW3D/DX8Wrapper/Render2D loading layout and Vita 960x544 presentation mapping
  are retained.
- Reuse boundary: because the original owner now handles Campaign backdrop
  parsing, `MenuBackDropClass`, `Render2DSentenceClass`, `SaveLoadStatus`,
  CombatManager progress, and the original `loading_screen.Render(true)`
  callback, the same path can be bootstrapped to other original loading states
  instead of being a one-screen Vita overlay.
- Evidence: focused loading-screen and mission-conversation contracts pass 9/9.
  The final targeted loading/conversation/input-route/route-validator suite
  passes 16/16. A3.5-dev31 fast package passes 17/17 focused contracts.
  ELF/SELF/VPK identity, compressed VPK validation, SHA manifest, and
  retail-payload exclusion pass; the VPK contains only `eboot.bin` and
  `sce_sys/param.sfo`.
- Exact hashes: VPK
  `0a1fd7c2bb5b06f448970529d247c25b30f0acd0265458e2e680a2e7a26a5b83`; packaged
  SELF `8375f3f30fe57e309bcf2b68b25a1e5f4a3a99f24953bbd36bd940cc2005c424`;
  ELF `058ed16d0ed5e3e87dcf5abaaf38edafb5e3943c57a48cbd160359385e5d049d`;
  map `94e3b6154242e6b17263963da8195a671c8090c9215634e9bdf13b3d4a6413e6`;
  symbols `f66dbd7f6798deb74acb62293a6d989f6f550022cde653b6ed3961382f1046ea`.
- Constraint at the time: the route runner was not updated to dev31. The
  current route-runner constraint is governed by the dev32 section above.

## 2026-08-24 — dev30 original WW3D/DX8 loading logical-resolution source/build/package candidate

`[████████░░] 8/10 current evidence gates complete`

- Historical: A3.5-dev30 is superseded by A3.5-dev31. It was a source/build/package candidate only. No Vita
  filesystem was accessed and no deployment or runtime iteration was attempted.
- Source correction: dev29 scoped `Render2DClass` to 640x480, but original
  `Render2DClass::Render()` and `CameraClass::Apply()` still get viewport
  dimensions from WW3D/DX8 resolution queries. Dev30 scopes
  WW3D/DX8Wrapper/Render2D together to the original 640x480 loading logical
  resolution, then maps that logical viewport to the full 960x544 Vita
  framebuffer at the native boundary. Native resolution is restored before
  gameplay/HUD rendering.
- Retained loading correction: the failed direct VitaGL tile overlay remains
  absent. The path uses `STRINGS.TDB`, `StyleMgrClass`, original in-game fonts,
  `SaveLoadStatus`, original Campaign backdrop description 94,
  `MenuBackDropClass`, both `Render2DSentenceClass` text layers,
  `CombatManager::Set_Load_Progress(0)`,
  `CombatManager::Get_Load_Progress()`, and the original
  `cNetwork::Update` render callback semantics.
- Evidence: focused loading-screen and mission-conversation contracts pass 9/9.
  The final targeted loading/conversation/input-route/route-validator suite
  passes 16/16. A3.5-dev30 fast package passes 17/17 focused contracts.
  ELF/SELF/VPK identity, compressed VPK validation, SHA manifest, and
  retail-payload exclusion pass; the VPK contains only `eboot.bin` and
  `sce_sys/param.sfo`.
- Exact hashes: VPK
  `6984647ae9e8503f1ca3c2aaea7f0dbbec5191839456046f85a82809505d2741`; packaged
  SELF `c3810e776f21ce7937c6a261893aed92ed3e5e0cafadf99e15020cb91094c52b`;
  ELF `93ef8f52749375b9f815ee475f1ab66b787569ad6afa85fbe86c7c4ca7389ca8`;
  map `87021178e4f20c57b522b7f06a1780d1f3008430edc938415b0b24a42fcfc487`;
  symbols `bef4bde4c6ed0d08c90e3b243b61d006b5a33b52064e44081a4ef63fe13740c6`.
- Constraint at the time: the route runner was not updated to dev30. The
  current route-runner constraint is governed by the dev31 section above.

## 2026-08-24 — dev29 original loading logical-resolution source/build/package candidate

`[████████░░] 8/10 current evidence gates complete`

- Historical: A3.5-dev29 is a superseded source/build/package candidate only. No Vita
  filesystem was accessed and no deployment or runtime iteration was attempted.
- Source correction: dev28 restored original `loading_screen.Render(true)`
  callback behavior but still built `MenuBackDropClass` camera/view-plane math
  and `Render2DSentenceClass` text/wrap coordinates while
  `Render2DClass::ScreenResolution` was Vita native 960x544. Dev29 scopes
  `Render2DClass` to the original 640x480 loading logical resolution for
  loading-screen construction/rendering, then restores the Vita resolution
  before gameplay/HUD rendering.
- Retained loading correction: the failed direct VitaGL tile overlay remains
  absent. The path uses `STRINGS.TDB`, `StyleMgrClass`, original in-game fonts,
  `SaveLoadStatus`, original Campaign backdrop description 94,
  `MenuBackDropClass`, both `Render2DSentenceClass` text layers,
  `CombatManager::Set_Load_Progress(0)`,
  `CombatManager::Get_Load_Progress()`, and the original
  `cNetwork::Update` render callback semantics.
- Evidence: focused loading-screen and mission-conversation contracts pass 9/9.
  The final targeted loading/conversation/input-route/route-validator suite
  passes 16/16. A3.5-dev29 fast package passes 17/17 focused contracts.
  ELF/SELF/VPK identity, compressed VPK validation, SHA manifest, and
  retail-payload exclusion pass; the VPK contains only `eboot.bin` and
  `sce_sys/param.sfo`.
- Exact hashes: VPK
  `3e6b5211fb0e82214bd4ea93a6641b560559c2e232b1fc48896d84b4f8d35470`; packaged
  SELF `899df03c98153d8888d00192cf7ef40875901f77aaca96b7c7a2434883cd53f0`;
  ELF `d284b8f92861e3b8da643552bfbc0bf74999215f73ea9004b9feb77112b01d97`;
  map `1404cae05c451799e6e9e4e337f7e84874e45c12172b10cf4d55efc04327475b`;
  symbols `2f0cab60b085f4c81ca43953a954de1a6cb28261c0bbd8e983670cf3485e528f`.
- Constraint: the route runner is not updated to dev29 yet. Do not run another
  Vita iteration without explicit approval. If approved, the first gate is
  loading-screen layout, orientation, scaling, text placement, and progress
  acceptance; stop immediately if it is still wrong.

## 2026-08-24 — dev28 original loading render-callback source/build/package candidate

`[████████░░] 8/10 current evidence gates complete`

- Historical: A3.5-dev28 is a superseded source/build/package candidate only. No Vita
  filesystem was accessed and no deployment or runtime iteration was attempted.
- Source correction: dev27 restored original `CombatManager` load-progress
  ownership but still missed the callback behavior used by original
  `loading_screen.Render(true)`. Dev28 now forwards `cNetwork::Update` through
  `WW3D::Begin_Render` during loading presentation, while retaining
  `CombatManager::Set_Load_Progress(0)`, `CombatManager::Get_Load_Progress()`,
  and the original `LoadPercentage / LoadTime` progress calculation.
- Retained loading correction: the failed direct VitaGL tile overlay remains
  absent. The path uses `STRINGS.TDB`, `StyleMgrClass`, original in-game fonts,
  `SaveLoadStatus`, original Campaign backdrop description 94,
  `MenuBackDropClass`, and both `Render2DSentenceClass` text layers.
- Evidence: focused loading-screen and mission-conversation contracts pass 9/9.
  A3.5-dev28 fast package passes 17/17 focused contracts. ELF/SELF/VPK
  identity, compressed VPK validation, SHA manifest, and retail-payload
  exclusion pass; the VPK contains only `eboot.bin` and `sce_sys/param.sfo`.
- Exact hashes: VPK
  `f05e59cd0d8ad57308a819c20729859ff12dfc1be763938d758f6dc0bb036178`; packaged
  SELF `5d1226557ac8b2ce5d66c0f9ae8b59977af3fa3bc16fbb2b18ffbc39802b5aed`;
  ELF `7e6e47453987e8c18f251d2df36d4d0ce0e45e1874130c2b59ec239dec0bd7ea`;
  map `4b1515431f7d5d76b96f35fbb740fc67d18321f14db6fcb196bcd4c17cc62846`;
  symbols `0a4b2848ec685193125d98d851a1b969d574ddb6df8070f4dca03b75a7aa4808`.
- Constraint: the route runner is not updated to dev28 yet. Do not run another
  Vita iteration without explicit approval. If approved, the first gate is
  loading-screen layout, orientation, scaling, text placement, and progress
  acceptance; stop immediately if it is still wrong.

## 2026-08-24 — dev27 original loading-progress source/build/package candidate

`[████████░░] 8/10 current evidence gates complete`

- Historical: A3.5-dev27 is a superseded source/build/package candidate only. No Vita
  filesystem was accessed and no deployment or runtime iteration was attempted.
- Source correction: dev26 completed the original loading model/text/string/style
  path but still used manual terminal progress fractions. Dev27 now matches the
  original `LoadingScreenClass::Render` progress owner: it calls
  `CombatManager::Set_Load_Progress(0)` before loading-screen construction,
  samples `CombatManager::Get_Load_Progress()` inside each render after
  `TimeManager::Update_Frame_Time()`, calculates `LoadPercentageRate` from
  `LoadPercentage / LoadTime`, and removes the manual `0.985f`, `0.995f`, and
  forced-`1.0f` terminal updates.
- Retained loading correction: the failed direct VitaGL tile overlay remains
  absent. The path uses `STRINGS.TDB`, `StyleMgrClass`, original in-game fonts,
  `SaveLoadStatus`, original Campaign backdrop description 94,
  `MenuBackDropClass`, and both `Render2DSentenceClass` text layers.
- Evidence: focused loading-screen and mission-conversation contracts pass 9/9.
  A3.5-dev27 fast compile and fast package each pass 17 focused contracts.
  ELF/SELF/VPK identity, compressed VPK validation, SHA manifest, and
  retail-payload exclusion pass; the VPK contains only `eboot.bin` and
  `sce_sys/param.sfo`.
- Exact hashes: VPK
  `11a801347791528fd4ee6487e90e536dc14019474dd4c94a0b9c2e9ffe05eaa8`; packaged
  SELF `aa37b69ed826d4fbf5ad93506727a5aba4426bbddb16741afe48dfdc5bf9806d`;
  ELF `25fa4ecb6696eec1d09b786fbee8031394e08b905ecebe469ace53aa59ae81f7`;
  map `2a459ec0272c095c5da2aa20294cc0e6ef5dc217af35223ed93e21e15ecf88d6`;
  symbols `23389cf0fb397e1bd1c29b91cbfc5eb4815c0c1942d4ce922c3635bbabc6494e`.
- Constraint: the route runner was not updated to dev27. Do not run another
  Vita iteration without explicit approval. Dev28 is now the active source
  candidate; if approved, the first gate is
  loading-screen layout, orientation, scaling, text placement, and progress
  acceptance; stop immediately if it is still wrong.

## 2026-08-24 — dev26 full original loading-screen source/build/package candidate

`[████████░░] 8/10 current evidence gates complete`

- Now: A3.5-dev26 is the active source/build/package candidate only. No Vita
  filesystem was accessed and no deployment or runtime iteration was attempted.
- Source correction: dev25 restored only the original `MenuBackDropClass` model
  animation. Dev26 completes the original `LoadingScreenClass` path by loading
  `STRINGS.TDB` through the current retail MIX file factory, initializing
  `StyleMgrClass` from `stylemgr.ini`, verifying the in-game normal and big
  fonts, resetting `SaveLoadStatus`, parsing original backdrop description 94
  records (`Model`, `Text`, `Text2`, `Wrap`, `Wrap2`, `Color`, `Test`), and
  rendering the `MenuBackDropClass` plus both `Render2DSentenceClass` text
  layers. The failed direct VitaGL tile overlay remains out of the active path.
- Evidence: focused loading-screen and mission-conversation contracts pass 9/9;
  the final targeted loading/conversation/input-route/route-validator check
  passes 13/13. A3.5-dev26 fast compile links `RenegadeVitaA31`. A3.5-dev26
  fast package passes 17 focused contracts, produces ELF/SELF/VPK artifacts,
  verifies compressed VPK data, passes identity verification, and confirms the
  VPK contains only `eboot.bin` and `sce_sys/param.sfo`.
- Exact hashes: VPK
  `8b5131f97f8e80242303629fd6e2316c05faf26066da2485083de40f69899df1`; packaged
  SELF `8b2ff768f64d2f6d1ac0e79061eb734bb6c9cfa77246bdaebb82924a44de5b6f`;
  ELF `cd89110df49061af29094356bee1ba0a1b7ac7890f910c18a0f9d15f30bd31f9`;
  map `6b66e6f288031c4be7ef5676821c48b526a19ebbfca9ad83c467ef8391d61e16`;
  symbols `e1105f9d026684650492aa9e2b53483777c63f95214da71058d6180fdc888918`.
- Constraint: the route runner is not updated to dev26 yet. Do not run another
  Vita iteration without explicit approval. If approved, the first gate is
  loading-screen layout, orientation, scaling, text placement, and progress
  acceptance; stop immediately if it is still wrong.

## 2026-08-24 — dev25 original MenuBackDrop loading-screen source/build candidate

`[████████░░] 8/10 current evidence gates complete`

- Now: A3.5-dev25 is a source/build/package candidate only. No Vita filesystem
  was accessed and no deployment or runtime iteration was attempted.
- Source correction: the failed direct VitaGL four-tile loading overlay is no
  longer the active path. The direct Vita runtime initializes
  `CampaignManager`, selects original backdrop description 94 for the Renegade
  multiplayer loading screen, parses the original `Model` field, and drives
  `MenuBackDropClass::Set_Model`, `Set_Animation`, `Render`, and
  `Set_Animation_Percentage`. Runtime diagnostics identify this as
  `direct_vitagl_tiles=0` and `progress_owner=model_animation`.
- Evidence: focused loading-screen, input-route ABI, and route-validator
  contracts pass 11/11. The fast package run passes 17 focused contracts,
  produces ELF/SELF/VPK artifacts, verifies compressed VPK data, passes
  identity verification, and confirms the VPK contains only `eboot.bin` and
  `sce_sys/param.sfo`.
- Exact hashes: VPK
  `c34cabb08d56104a95032dcdda4e713ff5245140e38208963fb90bca098496fa`; packaged
  SELF `08cdf12864c0eb67d0675983f61bc7543085f4713d89975015847189f5684d4c`;
  ELF `ba882419108eb8898d8916b1c69775465a555c92d60acd1e0b1b52313e465c97`;
  map `4a2285abc89c1e7cfa511d211133ef37fcd31b188cfa9a5728225ba94f436ba3`;
  symbols `0ee73ee472682e5e52a725670b60e94a6600d05a076be3a8320a7b219db0fe72`.
- Constraint: the route runner is not updated to dev25 yet. Do not run another
  Vita iteration without explicit approval. If approved, the first gate is
  loading-screen layout/orientation/scaling/progress acceptance; stop
  immediately if it is still wrong.

## 2026-08-24 — dev24 physical loading failure; source repair only

`[████████░░] 8/10 current evidence gates complete`

- Now: dev24 is failed/unaccepted physical evidence. Do not run another Vita
  iteration until loading-screen correctness is fixed in source against the
  original Renegade loading-screen owner.
- Physical/user result: dev24 launched with matching SELF
  `1738526a3d556d56a02a077fc92ba115021d44144f4bdf1cbb0e673a0f251e30`, and logs
  under `build/device-evidence/a3.5-dev24-route-replay-20260824-220839/` show
  the four loading tiles resident (`tiles_ready=4/4`). The user-visible loading
  screen still remained wrong, invalidating the direct VitaGL four-tile
  shortcut.
- Secondary route result: the legacy replay did not arm. Runtime input telemetry
  stayed `route_mode/active/index/count/truncated=2/0/0/4880/0`; Mission00
  objective state was already `3/3/3/3/3/3`, so the activation predicate was
  too strict for this build.
- Safety/evidence: the interrupted session was killed and the runner completed
  rollback. Retail data was not mutated.
- Supersession: dev25 replaces this source action by selecting the original
  `CampaignManager`/`MenuBackDropClass` loading path. This section remains only
  as the dev24 failure record.

## 2026-08-24 — dev24 loading orientation/scale package candidate

`[████████░░] 8/10 current evidence gates complete`

- Historical package state before the failed physical replay above: A3.5-dev24
  was built as an unaccepted fast hardware candidate.
- Source review after dev23: transient local retail inspection confirmed the
  coherent original loading screen is `loadscreen_cnc_1..4.dds` in 1,2/3,4
  order with no per-tile vertical flip. Dev23 had the right four textures and
  route activation gate, but its loading draw still inverted each tile and
  cover-cropped the square 1024x1024 composition.
- Source correction: the loading presenter still initializes all four original
  CNC loading tiles and requires native non-fallback upload, but now maps them
  top-left/top-right/bottom-left/bottom-right with unflipped UVs and stretches
  the composed backdrop across the full 960x544 display behind the existing
  progress bar. The world mesh texture path is unchanged.
- Route status: original-control synchronized record/replay from dev23 is
  retained. Replay remains neutral before the gameplay activation gate except
  START abort. The runner is pinned to dev24 while admitting exact dev23/dev22/
  dev21/dev20/dev19/dev18/dev17/dev16/dev7 rollback predecessors.
- Evidence: focused loading, route ABI, validator, and route-runner contracts
  pass 19/19. A3.5-dev24 fast package passed 16 focused build contracts,
  compressed VPK validation, identity checks, SHA manifest verification, and
  retail-payload exclusion.
- Exact hashes: VPK
  `37a96dba2f19b2c3d534ff1ef60246220f9bb612e90f80226afffcd200778445`; packaged
  SELF `1738526a3d556d56a02a077fc92ba115021d44144f4bdf1cbb0e673a0f251e30`;
  ELF `39567a08fc260930fccc5574bebd1bd1eea7c8b94b0fdc71ba7f5d5774dba1d8`;
  map `5186f073a511dbac4173f925265f7efa83aff02b657c4b73d8054a2a5db6b7e1`;
  symbols `0c708ccbfec1d3f67486e71c462508a2720982b7954fad8fd4c252302bee6669`.
- Superseded result: the following physical replay invalidated dev24's loading
  screen. Do not retry dev24; repair the original loading path first.

## 2026-08-24 — dev23 four-tile loading and control-synced route candidate

`[████████░░] 8/10 current evidence gates complete`

- Now: A3.5-dev23 is the current unaccepted fast hardware candidate. A
  read-only device status check stopped because the Vita at `10.0.0.202` was
  unreachable (`No route to host`); no install, launch, route write, or
  retail-data operation occurred.
- Physical/user dev22 result: the loading screen remained wrong and the
  recording did not follow the prior path. Source review found dev22 drew only
  `loadscreen_cnc_1.dds`; retail `always.dat` contains the four 512x512 DXT1
  CNC loading tiles `loadscreen_cnc_1..4.dds`. Dev22 also admitted route
  record/replay before the same original player-control phase, so timed samples
  could still start from a different game epoch.
- Source corrections: the loading presenter now initializes all four original
  CNC loading tiles, requires native non-fallback upload for all four, logs
  tile/composed/display dimensions, and draws a centered cover-fit tiled
  backdrop behind the existing full-screen progress bar. The world mesh texture
  path is unchanged.
- Route corrections: record/replay still uses v2 `delta_us` samples, but the
  route stays inactive until Mission00 reports objective 1 pending with
  original player control enabled. Replay stays neutral before activation
  except START abort. The runner now requires the gameplay-activation log gate
  and is pinned to dev23 while admitting exact dev22/dev21/dev20/dev19/dev18/
  dev17/dev16/dev7 rollback predecessors.
- Evidence: focused loading, route ABI, validator, and route-runner contracts
  pass 19/19. A3.5-dev23 fast package passed 16 focused build contracts,
  compressed VPK validation, identity checks, SHA manifest verification, and
  retail-payload exclusion.
- Exact hashes: VPK
  `38be588b9709f628243509a8b3bc11e7e3ed2a6aeaed2ffe82145844393e3f7d`; packaged
  SELF `9dbfbce006634472aec5ce13b300d3924f14e6d24fde6e6cd3730acbe22a12cd`;
  ELF `6a0bbcd2c594ede7f7ba979862f08d8eeec93fd5cf31c1537e061684c4f7ccc8`;
  map `a6a51b29de9ac797c9f9bd503dd015469935cff00d73f904aeb02a8e257a235e`;
  symbols `3f97629638e913d04095c2ec410632488aaa1d19578639181442be6e7049608f`.
- Blocker: physical Vita network reachability is currently unavailable. Retry
  the dev23 `record` cycle when the device is awake/on-network and explicit
  install/run authorization is present.

## 2026-08-24 — dev22 loading residency and timed-route candidate

`[████████░░] 8/10 current evidence gates complete`

- Now: A3.5-dev22 is the current unaccepted fast hardware candidate. The first
  hardware record attempt stopped at the initial read-only status check because
  the Vita at `10.0.0.202` was unreachable (`No route to host`); no install,
  launch, route write, or retail-data operation occurred.
- Physical dev21 result: the retained 4,880-sample legacy v1 replay route ran
  but timed out without reaching pistol/conversation progression. Device logs
  showed the loading presenter reached the native full-screen path while the
  retail `loadscreen_cnc_1.dds` texture was not native-resident
  (`ready=0`), so dev21 is failed/unaccepted evidence.
- Source corrections: the loading presenter now calls original
  `TextureClass::Init()` before latching readiness, rejects native fallback,
  logs source and full-screen dimensions, and inverts V only for the direct
  hand-authored loading quad because the DDS upload stores source rows
  bottom-up. The world mesh texture path is unchanged.
- Route corrections: new recordings write v2 route samples with per-sample
  `delta_us`; old v1 routes remain readable only as legacy 60 Hz fallback.
  The runner pulls candidate logs before and after killing a failed session.
- Evidence: focused loading, route ABI, validator, and route-runner contracts
  pass 19/19. A3.5-dev22 fast package passed 16 focused build contracts,
  compressed VPK validation, identity checks, SHA manifest verification, and
  retail-payload exclusion.
- Exact hashes: VPK
  `530a3b22d8f6df5eb69554e842209ee1f66f21a8b8cf94254bacd128226945ae`; packaged
  SELF `528e1e87b97a88047c0b5ab65f1d7bba6d0f03a9edb37a1bca16b04bc3900bcf`;
  ELF `d9d32d84eeb28a7298369d9b6be1f235816ac0f9637e4dcf7af95ddb00185828`;
  map `8dbbf27d4104ef2e0507555eb4adf1244aa39d7f9244a3aecd77ff94d57fd863`;
  symbols `37c9acd07e046a6ce1b0a5b42e8fcb4e22c845818ef10f35ca377ee5559f5be4`.
- Blocker: physical Vita network reachability is currently unavailable. Retry
  the dev22 `record` cycle when the device is awake/on-network.

## 2026-08-24 — dev21 loading/replay correction candidate

`[████████░░] 8/10 current evidence gates complete`

- Now: A3.5-dev21 is the current unaccepted fast hardware candidate. No dev21
  Vita filesystem write has occurred.
- Physical dev20 result: the old 2,214-sample replay route was too short and
  frame-dependent; the user observed route drift and a still-wrong loading
  screen. The dev20 session was terminated and the previous executable was
  restored, so dev20 is failed/unaccepted evidence.
- Source corrections: the loading backdrop now draws the retail multiplayer
  `loadscreen_cnc_1.dds` as one native full-screen quad through the same
  top-left orthographic VitaGL path as the working progress bar, using normal
  D3D top-left UVs because DDS rows are already flipped at upload. Legacy v1
  route replay now advances by elapsed time at a 60 Hz sample timebase instead
  of one sample per current frame.
- Automation: replay can now upload a selected local route with
  `RENEGADE_ROUTE_FILE`, rejects replay routes under 4,000 samples by default,
  and restores the prior route if selected-route replay fails. The runner is
  pinned to exact dev21 SELF and admits exact dev20/dev19/dev18/dev17/dev16/dev7
  predecessor hashes for rollback-safe replacement.
- Evidence: focused loading, route, validator, and route-runner contracts pass
  17/17. A3.5-dev21 fast compile linked 14 affected actions and verified
  ELF/header/map/symbols. A3.5-dev21 fast package passed 16 focused contracts,
  compressed VPK data, identity, manifest, and two-file VPK inventory.
- Exact hashes: VPK
  `526ea4b10dc42ffae29b6010bad14e4d8fc4497249e1bcb7967a018a2dbd03eb`; packaged
  SELF `93ad509992d1f2e286dbcb56648da1bf8fe966911d6fe0707a9ca7f07b9b66ec`;
  ELF `07829f31cadef4f652c9fc25be62a01698c2a0e756a535b3cfb2b923c5f0d9a2`;
  map `784096b71f7753392ffc2356d4ee666591d302739b70df054ac808e49f0a1cb3`;
  symbols `e118d784bfe6e70846150710eea2bf1c5b66b2fbf46bb279ea6fa4fb66d69fc7`.
- Blocker: explicit authorization is required before installing/running dev21
  on the Vita. The next device cycle should be a fresh record, not the drifted
  short replay.

## 2026-08-24 — dev20 camera/loading/particle-crash candidate

`[████████░░] 8/10 current evidence gates complete`

- Now: A3.5-dev20 is the current unaccepted fast hardware candidate; no Vita
  filesystem write occurred during this work unit.
- Physical dev19 result: Logan progression and pistol acquisition were proven
  on hardware. The route reached `MTU_LOGAN_POKE` at frame 2648, restored
  control, granted `Weapon_Pistol_Player`, fired six rounds at the dummy, and
  captured the manual SELECT point. The app then crashed after the pistol-shot
  segment, so dev19 is not accepted.
- Crash evidence: PSP2 dump
  `build/device-evidence/a3.5-dev19-route-record-20260824-203126/crash-dumps/psp2core-1787603646-0x0000a634eb-eboot.bin.psp2dmp`
  has SHA-256
  `43490e2ed2c52a70fbb6821b3234cc30af83f5735cb373ca46146718d9c3eb90`.
  GDB did not recover registers; schema-inferred private thread notes point at
  `ParticleBufferClass::Reset_Size` dereferencing a suspect particle size
  keyframe pointer. The older filename-PC heuristic points elsewhere and is
  recorded only as heuristic.
- Source corrections: camera up/down is flipped back at the Vita
  device-to-mouse-delta boundary; loading now draws the retail multiplayer
  `loadscreen_cnc_1.dds` directly through original `Render2DClass` as a
  full-screen upright panel with the existing VitaGL progress bar over it; the
  particle size-keyframe path now refuses null, unaligned, out-of-range, or
  implausibly large keyframe arrays before dereference.
- Evidence: focused contracts pass 20/20 before build and 15/15 after runner
  update. A3.5-dev20 fast compile linked the ELF and validated compile
  artifacts. A3.5-dev20 fast package passed focused contracts 16/16, VPK
  compressed-data validation, identity checks, and SHA manifest verification.
- Exact hashes: VPK
  `8650d6f5cf65bef9c033551f2e14704db3411ca50867cf4ad5bf85bf36a7af26`; packaged
  SELF `5e4cc4a4ac44173158b5b897a733de6d46fb33390d7233641b760f83a86ce24f`;
  ELF `d7f6e8826cb2d6d26e4b9db70ae9776331656ff0a9052169e9b880c18e468fa0`;
  map `3202979b290677ffbec04c969dd93efb7e421f8e0e3aec1aef5c0877963f7981`;
  symbols `65c0a32a8f194fb76099b2dfd988db02948eda72e20888c7527ff15607a0e355`.
- Automation: `tools/run_a35_vita_route_session.sh` is now pinned to exact
  dev20 SELF and admits only exact dev19/dev18/dev17/dev16/dev7 predecessor
  hashes for rollback-safe replacement. It writes/reads
  `a35-dev20-runtime.log`.
- Blocker: explicit authorization is required before installing/running dev20
  on the Vita. Physical acceptance still requires camera direction, loading
  orientation/scale, pistol-shot stability, sky/materials, audio, and clean
  route exit.

## 2026-08-24 — dev19 Logan progression and camera-Y candidate

`[██████░░░░] 6/10 current evidence gates complete`

- Now: A3.5-dev19 is the current unaccepted fast hardware candidate; no Vita
  filesystem write occurred during this work unit.
- Physical diagnosis from the latest dev18 recording: the app did not crash or
  hard-freeze. Rendering and input telemetry continued to frame 3003, START
  exited cleanly, Logan jump control returned at frame 1640, and
  `MTU_LOGAN_EVA` completed at frame 2520. The first missing checkpoint is that
  `MTU_LOGAN_POKE` never became active, so the original pistol grant and
  `MTU_PARAM_CONTROL_ENABLE` never fired.
- Source correction: `MTU_LOGAN_POKE` is present in retail `M00_Tutorial.mix`.
  `ConversationMgrClass::Think()` now protects the active conversation during
  script callbacks and removes only that same pointer from
  `ActiveConversationList`, preventing a chained conversation from being
  deleted by a stale index after EVA completion.
- Input correction: Vita right-stick camera Y is flipped at the
  device-to-mouse-delta boundary based on the latest physical report; original
  `Input` and `CCamera` remain unchanged.
- Evidence: deterministic staging patch dry-run passes; focused contracts pass
  18/18; A3.5-dev19 package focused contracts pass 16/16; route-runner
  contracts pass 8/8; SHA manifest and VPK zip verification pass. Fast compile
  took 7.9 seconds; fast package took 16.9 seconds.
- Exact hashes: A3.5-dev19 VPK
  `9aa587203223d5bae22581491d67e97a8a822341f8723a5f3872d739946ad4d2`; packaged
  SELF `901fd5a0d7cb137a782ee42c666a91e9d9ca56a7f95397703468b3044f92e125`;
  ELF `4eb15480cb7cadb926487a277b157af15326a0f200e75fe7d95b53337c69788e`.
  The VPK contains only `sce_sys/param.sfo` and `eboot.bin`.
- Remaining visual blockers: loading-screen backdrop is still reported
  mis-scaled/upside-down, and NPC skin/material textures are still wrong though
  bodies are visible. These require phase-labelled physical capture after the
  progression candidate runs; no visual correctness claim is made.
- Blocker: explicit authorization is required before installing/running dev19
  on the Vita.

## 2026-08-24 — dev18 fast-candidate build path added

`[██████░░░░] 6/10 current evidence gates complete`

- Now: use `tools/build_fast_candidate.sh` for hardware-testable iteration
  builds when full canonical acceptance is not required. The canonical
  `tools/build.sh` remains the acceptance path.
- Build-overhead correction: the fast path uses a stable incremental CMake
  tree (`build/vita-fast-candidate` by default), keeps ccache stats, skips the
  full retained host/sanitizer route by default, and restages sources only when
  `RENEGADE_FAST_RESTAGE=1` or staging is missing.
- Compile-loop correction: `RENEGADE_FAST_SCOPE=compile` now builds only the
  linked `RenegadeVitaA31` ELF and intentionally skips the always-dirty VitaSDK
  SELF/VPK packaging steps. `RENEGADE_FAST_SCOPE=package` keeps the existing
  hardware-testable package path. `RENEGADE_FAST_TESTS=none` is available for a
  pure compile/link check; `focused` remains the default.
- Incremental-staging correction: `RENEGADE_INCREMENTAL_STAGE=1` now stages
  into a temporary tree and syncs only changed files into the managed staging
  subdirectories. Fast restage uses that mode by default; canonical staging
  remains destructive unless explicitly opted into incremental mode.
- Dev18 link correction: the direct Vita runtime uses the original
  `MenuBackDropClass` with retail-backed `IF_LVL94LOAD`/`IF_LVL94LOAD.IF_LVL94LOAD`
  and a VitaGL progress bar, without pulling `CampaignManager` into the direct
  runtime loading path.
- Evidence: focused contracts pass 13/13; the fast builder's internal focused
  tests pass 15/15; the existing dev18 build tree completed the final package
  path in 6 Ninja steps after the initial link; identity verification, ELF
  header, symbol, VPK zip, two-file VPK inventory, and retail-exclusion checks
  pass. ccache reported 82.16% hits.
- Incremental-staging evidence: shell syntax plus
  `tools.test_sync_staged_tree`,
  `tools.test_stage_sources_incremental_contract`, and
  `tools.test_fast_candidate_build_contract` pass 7/7. A no-op full stage
  reported `copied=0`, `removed=0`, `unchanged=1943`; the fast builder with
  `RENEGADE_FAST_RESTAGE=1` passed focused contracts 15/15 and identity/VPK
  checks. After the one-time recovery rebuild, Ninja dry-run reports only the
  six Vita SELF/VPK packaging steps and no C++ recompiles.
- Compile-scope evidence: `bash -n tools/build_fast_candidate.sh` and focused
  fast-build/staging contracts pass 8/8. A no-op run with
  `RENEGADE_FAST_SCOPE=compile RENEGADE_FAST_TESTS=none` completed in 2.1s,
  reported `ninja: no work to do`, validated ELF identity, and wrote
  `<managed-dist>/A3.5-dev18-FAST-COMPILE-SHA256SUMS.txt`.
- Route-runner update: `tools/run_a35_vita_route_session.sh` now admits exact
  dev18 SELF `058a10a594a8038833d8cced9a4b7a5207a4100079da44beef5c645a7ca69278`
  and exact predecessor hashes for dev17/dev16/dev7 only. Shell syntax and
  `tools.test_vita_route_session_runner` pass 7/7. No Vita filesystem was
  accessed by this metadata update.
- Fast candidate hash: VPK SHA-256
  `1d4daca0cca2972dcaf76714d558bb21a34fa18dd03a39a02262180e4c82d092`
  after the incremental-staging validation rebuild.
  Dist manifest:
  `<managed-dist>/A3.5-dev18-FAST-SHA256SUMS.txt`.
- Boundary: no Vita filesystem was accessed and no deployment was attempted.
  This is not physical acceptance and not a substitute for the full canonical
  build gate before milestone acceptance.
- Blocker: none for fast-build iteration; physical visual/audio/progression
  acceptance remains pending.

## 2026-08-24 — dev16 original WWAudio lifecycle candidate ready

`[████████░░] 8/10 current evidence gates complete`

- Now: await explicit authorization for the exact-hash dev16 physical replay;
  the Vita was not modified by this work unit. Read-only admission at
  `build/device-evidence/a3.5-dev16-admission-20260824-185719/` confirms the
  device is reachable, app stopped, exact dev7 is installed, retail M00 and the
  retained route match expected hashes, and no dev16 runtime log exists.
- Root cause correction: dev15 linked the complete original WWAudio/provider
  source graph but still constructed lite audio, omitted `Initialize()`, and
  never serviced it per frame. Dev16 first installs the rooted retail/MIX
  chain, creates the original basename-stripping audio adapter, then constructs
  and initializes non-lite original WWAudio before engine/world setup. It
  admits the session only with a sound scene and Vita-backed 2D/3D drivers,
  updates once after active render or during the suspended branch, and destroys
  audio before renderer/factory teardown.
- Ownership boundary: original WWAudio continues to own sounds, scene/listener
  state, callbacks, playback and events; only decode/mixing and SceAudio output
  remain platform-owned. Original ActiveConversation/TimeManager still owns
  remark progression, so Logan causality is not claimed.
- TT audit: the pinned official 4.8.4 r9000 archive/diff audit passes 5/5. It
  corroborates the constructor/frame-update interface but contains no audio,
  main-loop, or conversation implementation to import; no TT source or binary
  is included.
- Fresh retail evidence: D:-retail M00/M01/City two-cycle routes, ASan,
  LeakSanitizer, targeted UBSan, and the canonical 42-test selection pass;
  post-build full tool discovery passes 90/90. Host log SHA-256 is
  `d5503bf47ea37f184b268e18a3ec89101177fbbf8705538240ba033cabeda3fd`.
  Provider codec/mixer code has focused sanitizer coverage; the full host M00
  harness does not claim audible execution.
- Canonical evidence: deterministic 113-patch staging, all 482 ARM/package
  actions, identity 15/15, required symbols, compressed-package, manifest,
  diagnostics, and retail-exclusion checks pass. Source counts are 447
  original and 26 native boundary TUs.
- Exact hashes: ELF
  `684f15da87bb8e2d3fcdc45d7646132cb8f0ac65ec2612c0010d0365d10b8dea`;
  SELF `4dd1f7fd4a10ee26605986c58c1aad9e63986fbbf5c91e48326c9d4a0c81169f`;
  VPK `fa7903ba94442c7f18b554dd986d868bd90fe4dedfbcbcfc732b9f506e741a63`;
  diagnostics `9d7de514cb7a597ad59c037ef921770994102cd6aae57b06cc15580f6c49fabd`.
  The VPK contains only `eboot.bin` and `sce_sys/param.sfo`.
- Automation: the route runner admits exact dev16 SELF or exact installed dev7
  fallback only, retains the 4,537-sample route plus live START abort, and
  rolls back every failed deployed session.
- Blocker: physical observation must still accept audio, original sky/material
  appearance, Havoc arm/weapon geometry, Logan progression, and clean exit.

## 2026-08-24 — dev15 original WWAudio/Vita provider linkage superseded

`[████████░░] 8/10 current evidence gates complete`

- Historical state: no dev15 device write occurred. Post-build review found its
  Vita audio lifecycle inactive; dev16 above supersedes it.
- Original ownership: 15 additional EA/Westwood WWAudio translation units now
  own definitions, buffers, playlists, scene objects, callbacks, 2D/3D sound,
  priorities, looping, and timing above a narrow Miles-compatible Vita device
  boundary. The source report records all 20 WWAudio TUs selected.
- Native boundary: bounded RIFF PCM8/16, Microsoft IMA ADPCM, and Microsoft
  ADPCM decode; 48 kHz stereo rate conversion/mixing; pan, volume, loop, rate,
  encoded-byte seek/timing, and linear 3D distance attenuation; a blocking
  `sceAudioOutOutput` worker; original file callbacks for streams.
- TT integration: the official TT 4.8.4 revision-9000 reference remains pinned
  and audited out of tree. Its callback/schema/timing contracts informed the
  compatibility audit, but no TT source, binary, or Windows Miles runtime was
  imported. Five portable semantics are retained or equivalent.
- Focused evidence: PCM8/16, mono/stereo IMA, mono/stereo Microsoft ADPCM,
  bounded/truncated parsing, encoded-byte 3D seek, mixer, pan, and distance
  tests pass; ASan/UBSan and Vita ARM `-Werror` pass.
- Canonical evidence: deterministic 113-patch staging, 41 build-time contracts,
  482 ARM/packaging actions, identity 15/15, required audio symbols,
  ELF/SELF/VPK, compressed-package, manifest, diagnostics, and the post-restage
  89/89 suite pass. Unique source counts are 447 original plus 26 native TUs.
- Exact hashes: ELF
  `db96d327219e77d4df99d0a2942a635eda1872b311aa0c6dceb2b2a42d2eb0c9`;
  SELF `c4d5aaa1c04d93329617a086a7f57a423ff50ad40ee510f92a37ae9f8f9bfc1f`;
  VPK `e2036901c8edceaaee73a0bfb6d94f620476c794ab8dc94207feeb00b8ca17d3`;
  diagnostics `1cf8c7f118bb151c3308edfc11886c264bf1e95e1f303ea8399927cbb1906a6a`.
  The VPK contains only eboot and SFO.
- Validation boundary: the local retail link remains unavailable, so only the
  unchanged full retail M00 sanitizer route reused the matching retained log
  SHA-256 `97fc49202c76a04710964cf3939dd128329df88acc6b3005241632b69df5ec1e`.
  Changed audio code was tested freshly; no fresh retail sanitizer claim is
  made.
- Resource boundary: whole-track streaming is limited to 64 MiB but is not yet
  incremental or physically memory-measured; that remains v3.6 work.
- Historical automation: dev15 was formerly admitted with exact dev7 fallback,
  but is no longer in the current runner because it was never deployed and its
  activation gap is corrected by dev16.

## 2026-08-24 — dev14 host/ARM/package candidate superseded

`[████████░░] 8/10 current evidence gates complete`

- Historical state: dev14 was not physically replayed; the retained route and
  accepted dev7 fallback remained on the Vita while later candidates advanced.
- Physical dev13: exact SELF ran 4,507 frames and cleanly exited. The committed
  4,537-sample route SHA-256 is
  `39d915e02611079b29fb43cb2ea11ede583b063745e9675efe15010c606b7cf8`.
  Skin deformation recorded 37,606 submissions / 7,207,630 vertices / zero
  deformation or backend failures. The user nevertheless observed wrong NPC
  materials, no audio, black sky, and a post-ladder Logan interaction that did
  not progress; indexed draws/state applications remained zero.
- Rollback: exact dev7 SELF
  `7367b04a3fd19121e5360a0bfc8dd088d377c1063f060811a282056bbefeefd5`
  is installed and stopped. Retail M00 remains SHA-256
  `84f14f6267dd8a88563b3d31540bf857df0b8e111144944cb582edd246f2d438`.
- Source diagnosis: Vita passed rendering unavailable to original BackgroundMgr,
  preventing Sky/Dazzle construction; the mesh bridge also invented RGB from
  normals instead of using original DCG/VertexMaterial ownership.
- Dev14 correction: original background construction is enabled, unavailable
  DazzleLayer rendering is a bounded no-op, original material color/opacity is
  restored, and read-only conversation identity/state/remark timing is logged.
  No conversation is stopped or advanced and no weapon is granted by the port.
- Timing correction: `run_a35_vita_route_session.sh` now emits the play notice
  before launch; the later message is explicitly telemetry-ready.
- TT integration: official 4.8.4 revision 9000 source/diff are checksum-pinned
  and audited out of tree. Three portable semantics are already/equivalently
  in EA source; unavailable/PC-specific fixes are tracked without guessed code.
- Build evidence: deterministic 111-patch staging, 87/87 full contracts, the
  affected 504-action host target, all 465 ARM actions, ELF/SELF/VPK identity,
  compressed-package, manifest, symbol, and retail-exclusion gates pass. VPK
  SHA-256 is
  `6528991ca58877cb159a5c57b396c84e0a29c55ffa74487e5bb22f9af3e7e0e4`;
  SELF SHA-256 is
  `eda78f4f3dd57a064cb915af9cab677e3e64fc340c16ad09f0c74e6839ca6860`.
  The VPK contains only eboot and SFO; no Vita filesystem was accessed.
- Validation boundary: the local retail link was unavailable, so the package
  explicitly reused dev13's matching complete runtime/sanitizer log while
  freshly rebuilding the affected host and ARM targets. This is not a fresh
  retail sanitizer execution.
- Historical replay tooling: dev14 admitted only exact dev14 or exact dev7,
  kept the prelaunch play notice, and retained the live START abort plus
  unchanged-retail gate. The current runner is superseded by dev16 above.
- Historical blocker: dev14 had no native WWAudio output. Dev15 added provider
  source/link evidence; dev16 activates the original lifecycle. Physical
  visual, audio, and progression acceptance remains pending. The next replay
  must identify the exact original Logan conversation state; do not force
  completion.

## 2026-08-16 — v3.5 active

`[█████████░] 9/10 current evidence gates complete`

- Now: A3.5-dev2 physical Vita acceptance.
- Last focused step: A3.5-dev3 observer-loader chunk-open breadcrumb routing: deterministic WWLib `Open_Chunk` null-parent/required-root/short-read breadcrumbs and bounded contract coverage.
- Completed: A3.2 artifact identities verified; button state contract 10/10;
  axis/camera contract 22/22; weapon-style table deterministic repair; shader
  state contract 4/4; renderer lifecycle contract 11/11; bounded PSP2 note
  inventory; rate-limited deferred audio diagnostics.
- Completed: host observer-loader contract now directly exercises
  `PersistentGameObjObserverManager::Load` plus `ChunkLoadClass::Open_Chunk` null-file,
  truncated-root, parent-exhaustion, and repeated-open balance paths with `46` checks.
- Evidence: focused host tests pass and the changed ARM sources link locally.
- Retained host/sanitizer closure: PASS. The first canonical package attempt
  found and corrected a stale 14-versus-15 capture-test fingerprint; fresh ARM/VPK/hash/ZIP is next.
- ARM/VPK/hash/ZIP: PASS. Candidate VPK SHA-256 is
  `26445efb9ece7f64a86b38e6b49767233a7c3321f19c90e96ead6ef7c6073244`;
  it contains only `eboot.bin` and `sce_sys/param.sfo`.
- Remaining gate: authoritative physical Vita controls/visuals/lifecycle
  evidence.
- Blocker: user-performed physical test required; no automatic deployment was attempted.

The current package is `RenegadeVita-A3.5-dev2.vpk` SHA-256
`8ac77116c19d9eaf5093634ad9b5ff888ce9d42dcd42f34727ea52b9603a8b53` with
matching `A3.5-dev2-BUILD-DIAGNOSTICS-20260816-124825.zip`. Its packaging
reused the completed canonical host gate after only provenance/build-script
changes, then deterministically restaged and rebuilt the ARM candidate. ELF,
VPK and every SHA-manifest entry verified PASS. Physical evidence remains the
only open A3.5 gate.

Focused diagnostics, provenance, performance, asset/cache auditing, warning
trend, parser-fixture, and network-inventory work remains subject to narrow
file ownership and deterministic validation. The post-run diagnostic tool
recognizes this project's `*-SHA256SUMS.txt` manifests; its frozen VPK/ELF
manifest checks and two-run output comparison pass. A missing runtime log is
reported explicitly as `unknown`.

## 2026-08-16 — v3.6 host infrastructure

`[██░░░░░░░░] 2/10 current evidence gates complete`

- Added `tools/renegade_asset_manifest.py`: deterministic, read-only,
  content-hash inventory with required-archive validation and case-conflict
  detection. It does not extract, convert, or package retail assets.
- Unit tests: PASS (3 tests). Real local retail `Data` inventory: 51 files,
  required files present, no case conflicts, `always3.dat` present, digest
  `a3cc696b1d938c2780f1514875234a2ea9a9aac7b57bd5ac6f0d1599f01f4264`.
- This is host-only evidence; Vita cache/residency/memory/load behavior and
  second-scene validation remain open.

- Resource-boundary telemetry now accounts fixed-size `Read`/`Write` calls and
  bytes (13/13 focused host contract; ARM link PASS). No paths or file content
  are recorded, and original MIX routing remains unchanged.

The original-engine M01 archive preflight now passes: `MixFileFactoryClass`
enumerated 231 entries and found LDD/LSD/DEP content. It is integrated into the
canonical host runner but is not yet a full M01 PhysicsScene load.

M01 now has a separate original `CombatManager::Load_Level_Threaded` host proof:
two lifecycle cycles and 120 render/update frames each pass with zero rejected
or unsupported submissions. This remains host-only.

Cache-key v1 tests pass: source digest, cache/tool schema, and canonical
conversion options deterministically select a cache identity; invalid source
manifests are refused. No converted retail data is generated.

The expanded canonical host gate now passes M01 preflight and two original
Combat load/render/teardown cycles in addition to the retained M00 sanitizer
cycles. Evidence remains host-only.

Capture telemetry schema v2 is host- and ARM-link-validated. It records a
bounded periodic low-water free-memory sample for Vita system/VitaGL pools;
the capture self-test passes 17/17 and the capture comparison tests pass 2/2
with backward-compatible schema-v1 input. No device memory conclusion is made
without a returned physical capture bundle.

`C&C_City.mix` now passes a host-only original Combat load/render/teardown
smoke twice (120 frames each, first frame 43 meshes / 4,115 vertices / 2,963
triangles, zero rejected/unsupported). It is explicitly not a multiplayer
gameplay or network claim.

The host-only v1 archive-index precursor now enumerates through original
`MixFileFactoryClass` rather than a replacement parser. M01's 231-entry index
is byte-identical across two writes; City indexes 83 names. No retail content
is extracted, converted, or packaged.

The frozen A3.2 frame-2400 performance record has been re-extracted directly:
39.418 average FPS, p50/p95 21.874/24.446 ms, simulation/render 6.427/18.938
ms, and zero indexed submissions. It is now a hypothesis baseline only;
no optimization has been adopted without corrected-candidate A/B evidence.

Vita3K inspection is now recorded: the configured data root contains a
historical A3.1 `RNEGA3101` app only, with no configured emulator executable or
session logs. No emulator state changed; the documented loop remains a future
rapid-regression aid and never physical acceptance evidence.

The asset manifest now has explicit M01 and City profiles. Unit contracts pass
9/9 across capture/manifest/cache-key tools, and both real profiles are valid
against the same local 51-file content digest. The canonical host runner
regenerates them without extracting retail content.

The host cache-format precursor now writes versioned M01 index metadata and
verifies it against manifest/options identity and artifact hashes. The focused
contract suite passes 14/14; unsafe, stale, missing, and corrupt cache states
are explicit. Native device consumption is still unimplemented.

Final canonical revalidation now passes after correcting the runner to invoke
cache tools via `python3` rather than relying on their executable bits. The
retained M00 normal/ASan/LeakSanitizer/targeted-UBSan cycles, M01 two-cycle
original Combat route, and City two-cycle original Combat smoke all completed;
the complete host log is
`<managed-log-root>/a30-20260816-114055-host-runtime.log`.
The real M01 cache sidecar verifies `valid` for key
`55d93acb1240e2b7ddb4416660d0a3b0e7330eb7499eed10099fcd177c762538` and the
two generated index writes share SHA-256
`7a277d47fd50388ccec9c7841d3127cb452903b502f67b8dfa2df82605531b34`.

`[█████████░] 9/10 current evidence gates complete`

- Now: persist host v3.6 evidence and prepare the next native cache-consumer
  boundary without bypassing original MIX loading.
- Next: optional device cache validation, resource/memory/storage capture, and
  the pending A3.5-dev1 physical correctness test.
- Blocker: no engineering blocker; all device conclusions remain untested.

The next native v3.6 boundary is now implemented and host/ARM-closed. The
startup-only `Renegade_Inspect_Mix_Index_Cache` probe is constrained to the
existing `cache/` namespace and validates a bounded v1 M01 filename-index
structure. Its 9/9 contract covers absent, valid, malformed, retail-path, and
traversal cases. Invalid or absent indexes only produce a diagnostic state;
the original retail `MixFileFactoryClass` path remains authoritative.

The canonical gate including this contract passed at
`<managed-log-root>/a30-20260816-115428-host-runtime.log`:
M00 normal/ASan/LeakSanitizer/targeted-UBSan, M01, and City cycles all pass.
The current production executable ARM-links and exports the cache-health
symbols. No VPK was repackaged and no physical cache behavior is claimed.

## 2026-08-16 — v3.6 resource telemetry and lifecycle correction

`[█████████░] 9/10 current evidence gates complete`

- Completed: rooted original-file-factory telemetry contract 12/12; counters
  record Get/Return, read/write resolution, prepared-resolution hits, and
  open/availability/create/delete attempts/failures without names, payloads,
  allocations, or a replacement loader. The Vita runtime emits one teardown
  summary; original `MixFileFactoryClass` ownership is unchanged.
- Corrected: the next canonical host run exposed an 80,256-byte
  `PathSolveClass` retention after the direct harness omitted the original
  `PathMgrClass` process lifecycle. Both host and Vita paths now initialize it
  after `WWMath` and shut it down after `WW3DAssetManager`, precisely matching
  original Commando application order.
- Evidence: focused two-cycle M00 ASan/LeakSanitizer rerun is PASS at
  `build/host-a31-asan/a36-pathmgr-lsan.log` with no sanitizer finding; the
  ARM EABI5 closure links and exports `PathMgrClass::{Initialize,Shutdown}`
  and `Renegade_File_Factory_{Reset,Get}_Statistics`.
- Next: rerun the full canonical host gate once, then obtain physical A3.5
  evidence before any candidate promotion. The in-tree rebuilt VPK is not a
  candidate: it lacks a matching diagnostics package and physical validation.

Canonical revalidation is now PASS at
`<managed-log-root>/a30-20260816-122251-host-runtime.log`:
the retained M00 normal/ASan/LeakSanitizer/targeted-UBSan cycles and the M01
and City two-cycle original Combat paths all completed. The focused PathMgr
LSan proof remains at `build/host-a31-asan/a36-pathmgr-lsan.log`.

## 2026-08-16 — A3.5-dev3 hardware candidate

`[████████░░] 8/10 current candidate evidence gates complete`

- Completed: canonical host execution/sanitizer validation, ARM EABI5 link,
  VPK packaging, compressed-VPK validation, and generated-artifact hash
  verification for A3.5-dev3.
- Evidence: build log
  `<managed-log-root>/a35-dev3-20260816-135706-build.log`
  exited 0; diagnostics bundle
  `A3.5-dev3-BUILD-DIAGNOSTICS-20260816-135706.zip` is present; VPK SHA-256 is
  `286eaf0bd0bef9bd62802228df0e947c1d0310085f750320deed7bd49d837ded`.
- Next: manual physical Vita validation of controls, perspective, muzzle alpha,
  release behavior, pause/resume, and clean LiveArea exit. No physical result
  is claimed.

## 2026-08-16 — A3.5-dev3 physical-crash correction

`[████░░░░░░] 40% — exact dev3 crash reconstruction`

- Verified: the returned dump and dev3 ELF/map/symbol/VPK identities match the
  supplied SHA-256 values. VitaSDK ARM Thumb disassembly proves PC
  `0x810EAFBE` is the `bl ChunkLoadClass::Open_Chunk()` instruction in
  `PersistentGameObjObserverManager::Load`, not the historical HumanState
  crash.
- Corrected: the Vita controller boundary no longer reverses left Y and no
  longer defaults camera invert-Y on. The revised 22-check input contract
  passes on host.
- Corrected: future candidate packaging writes an explicit no-matching-dump
  status instead of copying the old A3.2 symbolication report.
- Pending: establish why the observer loader reaches an invalid FileClass or
  chunk state; no new VPK is promoted while that root cause is unresolved.
- Added: combat observer loader diagnostics patch (`combat-a35-observer-load-diagnostics.patch`)
  applied via staging (`tools/stage_sources.sh`), plus new deterministic host contract
  target `a35_persistent_observer_loader_contract_selftest` in
  `tools/host_a30_definitions/CMakeLists.txt`.
- Added: `port/validation/persistent_observer_loader_contract.cpp` directly covers
  `PersistentGameObjObserverManager::Load` with deterministic fixtures and a narrow
  registered factory hook: required-root open/ID failures, truncated headers, known
  vs. unknown children, repeated invocation, and chunk depth/close balance.
- Validation: `a35_persistent_observer_loader_contract_selftest` and `a36_file_factory_telemetry_contract_selftest`
  both pass (including ASan and UBSan build routes) with exit status `0`.
- Still pending: physical Vita breadcrumb evidence for the `0x810EAFBE` session remains
  unverified; this step intentionally validates only deterministic host fixtures.

## 2026-08-16 — A3.5-dev4 candidate identity correction

`[██░░░░░░░░] 20% — candidate integrity gate, no physical acceptance`

- Invalidated: `A3.5-dev4` physical evidence is not a valid candidate result.
  Its VPK/report filename was dev4, but the returned ELF retained dev1/A3.1
  runtime labels and the dev1 runtime-log path. The return does not prove the
  observer, axis, player, NPC, weapon, or camera paths ran.
- Returned static capture: framebuffer readback is valid, but the capture state
  records static-world rather than interactive-player conditions. The empty
  orderly-exit bundle is a failed evidence result, not a clean exit claim.
- In progress: generated-at-configure build identity, final ELF/SELF/VPK
  lineage verification, unified runtime log identity, phase-labelled capture
  metadata, post-write artifact checks, and a fixed-width overlay formatter.
- Gate: no successor VPK is called hardware-ready until a fresh ARM build and
  retained diagnostics prove candidate identity, nonempty evidence artifacts,
  and the candidate-specific runtime-log path.
- Added: the live ARM interactive path now emits a first
  `interactive-player-owned` capture only after original Combat reports both
  its player object and camera. Static-world, simulated-host-interactive, and
  device-interactive evidence remain explicitly distinct.
- Built: fresh canonical `A3.5-dev5` host/ARM/VPK candidate. The complete host
  gate and focused contracts pass; the ARM target selected 424 original plus
  21 port translation units and completed 456 build actions.
- Verified: final VPK SHA-256
  `e69919b557b8b2a807ac6437310d4c62072635ce1a493e63eee604a0c935287c`;
  final ELF SHA-256
  `bf1a250554f0666fbc3814f0a47b784cd399a410bd823bf12885c8a92ebd2e05`.
  All 15 identity/lineage checks pass and the VPK contains only `eboot.bin`
  and `sce_sys/param.sfo`.
- Physical gate: pending. The tester must stop immediately unless startup says
  `A3.5-dev5` and `a35-dev5-runtime.log` is created. No visual defect or
  milestone acceptance is claimed from host/ARM evidence.

## 2026-08-24 — A3.5-dev5 physical M00 loader isolation and recovery

`[████░░░░░░] 4/10 current evidence gates complete`

- Initial physical evidence in this work unit entered the original Combat/M00
  static-object loader but did not reach a first rendered frame. Those durable
  breadcrumbs repeatedly stopped
  inside object 116 after nested on-demand W3D loading; the last completed
  breadcrumb is the return from loading `E_FLAME01.w3d`, before the outer
  `Create_Render_Obj` returns. This is a loader blocker, not visual acceptance.
- The Vita-only original `LoadLevelThreadClass::Thread_Function` now runs
  synchronously on the vitaGL-owning main thread. Exact-source comparisons with
  vitaGL, OpenLara, vitaXash3D, and vitaRTCW support that ownership boundary.
  A physical rerun reached the same object-116 endpoint, so the correction is
  retained but is not claimed as the root fix.
- Sampled memory at objects 0, 25, 50, 75, 100, and 108-116 remained byte-for-byte
  flat across all exposed system and vitaGL free pools. A speculative vitaGL
  pool-size change is rejected as the immediate fix; internal heap pressure is
  still a separate unmeasured possibility.
- The remote-test wake blocker is resolved by the device-specific GPL
  `renegade_nolockscreen` SceShell user plugin. It fingerprinted the exact retail
  3.65 SceShell module, applied and post-validated both bounded injections, and
  the user physically confirmed that the main screen appears with the wipe
  bypassed. The active config/plugin and exact pre-change config backup are
  hash-retained; temporary probe files were removed. This closes an automation
  prerequisite and does not increment a game gate.
- Diagnostic plan at that point: trace bounded recursive
  `WW3DAssetManager::Create_Render_Obj` entry,
  prototype lookup, and `PrototypeClass::Create` return depth around object 116,
  then run one time-bounded physical diagnostic with Renegade killed afterward.

### Follow-up physical result

`[█████░░░░░] 5/10 current evidence gates complete`

- The fresh recursive trace proves object 116 is not hung. `MGWEP_AG_3`
  completes its nested depth-2 prototype work, returns through render and
  physics persistence, and the loader continues through all 495 static objects.
  `Load_Game` and the original loader-thread function return, M00 completes in
  the current direct route, and the original player/session/camera path reaches
  its first Combat frame.
- Canonical A3.5-dev5 ARM build `20260824-004956` passed all 456 actions, ELF,
  SELF, VPK, identity, inventory, and diagnostic-manifest checks. The physically
  installed SELF SHA-256 is
  `ec08e891087243a6a44da8db29ef80bf9c485d31a6ef1b0f27423ea9626b59b1`;
  the prior installed SELF was pulled and retained before replacement.
- Retail recopy was not required. On-device `M00_Tutorial.mix` is 5,802,816
  bytes with SHA-256
  `84f14f6267dd8a88563b3d31540bf857df0b8e111144944cb582edd246f2d438`;
  `always.dat` remains present at 578,539,390 bytes. The current run loads and
  renders from that unchanged retail tree.
- The first automatic interactive readback sampled a stale post-swap vitaGL
  splash buffer. A readiness-gated manual Select capture at frame 355, after
  three untouched interactive seconds, returned a clear textured original M00
  yard with the player-owned camera and first-person weapon. Raw BMP SHA-256 is
  `13f4f1173f452d039c1d14f3cc15e89bb1a9a8ef6c38ef981ec5b57f85f6607e`.
- A separate readiness-gated run exercised forward movement, camera look,
  strafe, jump-button, action-button, a second forward/look segment, and a late
  manual capture. Device telemetry records the stick states and the player moved
  from `(-58.328,-41.527,0.588)` to `(-46.290,-43.339,0.607)`. Jump and action
  input delivery are observed; their world effects are not yet accepted.
- Both physical runs reported zero rejected submissions and zero renderer
  backend errors. The spawn control ran 355 frames and the interaction run
  reached frame 1,321. Each run ended with release-all, app kill, sleep restore,
  and verified `running=false`.
- Evidence is retained under
  `build/device-evidence/a35-dev5-recursive-create-20260824/`. Remaining v3.5
  gates are collision/grounding and action-effect observation, pause/clean exit,
  and restart/repeat stability; bounded repeated-session soak remains v3.9,
  while HUD/audio and mission progression remain later capability gates.

### Clean exit and restart follow-up

`[██████░░░░] 6/10 current evidence gates complete`

- A readiness-gated clean-exit run reached 417 frames, passed the 120/240/360
  checkpoints, then responded to START by completing original Combat level
  unload, session teardown, GameInit SP shutdown, network shutdown, logical
  renderer shutdown, and application audio teardown. It self-exited within one
  second with `exit=1 render_error=0 teardown=1` and lifecycle `END status=clean`.
- A second launch proved restart/repeat: it again reached interactive M00,
  recorded forward/look/Cross/Square at frame checkpoints, completed 894 frames,
  and self-exited through the same clean teardown within one second. Neither run
  required its safety-kill fallback; both ended `running=false`, no-sleep off,
  and all synthetic input released.
- Clean-session SHA-256 values are
  `7e688b37f3103f7009fee1f2abd07418adc38dcb17b1148647881fa2878c74b4`
  and `3145a860d94cc92d370e567d799ec7cf9c5f3eb404dfce5cb7f02f3dd4230b48`.
  Remaining v3.5 physical gates are pause behavior, collision/grounding,
  and observable action effects. Repeated-session soak remains a v3.9 gate.

### Original Combat pause candidate work unit

`[██████░░░░] 6/10 current evidence gates complete`

- Source trace identified the authentic owner: desktop
  `CombatGameModeClass::Combat_Keyboard` consumes
  `INPUT_FUNCTION_MENU_TOGGLE`, then suspends the original Combat game mode;
  the base `GameModeClass` already owns the state transition.
- The minimal Vita seam maps the currently unused Triangle button to the
  original menu-toggle key, keeps START as clean exit, and makes the direct M00
  loop obey `GameModeClass::Suspend/Resume`. During suspension it continues
  input, time, and local-network servicing while preserving the last original
  Combat frame because the desktop menu presenter is not yet linked.
- Focused dev6 validation passes: the exact changed boundary/direct-input
  sources compile normally and with ASan, the runtime-log/identity tests pass
  4/4, and the static pause contract passes 6/6. A fresh full host retail run
  was unavailable without copying retail data, so the canonical package
  honestly reuses the byte-identical completed dev5 host log SHA-256
  `9f9f544a0463e6b786a003957a3c117284d5c3498339efcd92af0a495964db53`.
- Canonical A3.5-dev6 build `20260824-013626` completed all 456 ARM actions and
  passed ELF/SELF/VPK inspection, the 15-check candidate-identity gate, VPK
  integrity, retail exclusion, and the diagnostics manifest. ELF SHA-256 is
  `2b820d533815a135db020804b287affe6521ecc68ff8dc0602e9c7e74c4473a2`,
  SELF SHA-256 is
  `293768e9d79769b9872e1ad9d472c66305310032c74727d6e08a1a444ad52360`,
  VPK SHA-256 is
  `929bdbcfbf10292f250c799faf74b254384482ddc1e8cb43d6d2b21e7f573bae`,
  and diagnostics ZIP SHA-256 is
  `6c597157e5462297dd1174830059710be348d9f78c17c6035fa227d2e03d4b43`.
  The VPK contains only `eboot.bin` and `sce_sys/param.sfo`, and its eboot is
  byte-identical to the verified SELF.
- Matching physical pause/resume evidence is pending; no dev5 physical result
  is transferred to the new executable. Nothing was deployed during build.
- Device preflight failed closed before staging: the paired physical Vita at
  its last address `.202` is offline. The only VitaCompanion endpoint currently
  visible at `.186` authenticates as the separate PS TV (`model=pstv`) and has
  no Renegade data tree, so it was not modified. The dev6 eboot swap and run
  wait for the target Vita to reconnect.

### Original collision and action-effects telemetry work unit

`[██████░░░░] 6/10 current evidence gates complete`

- The physical wait remains 30 seconds after the VitaGL logo, with a bounded
  45-second readiness timeout. The paired PS Vita was retried and remains
  disconnected; no fallback device or retail-data mutation was attempted.
- The existing capture schema had fields for player identity, transform,
  velocity, health, physics registration, and ground contact, but the
  interactive route populated only position and type. The boundary now samples
  those fields from the original `SoldierGameObj` and `HumanPhysClass` owners.
- A bounded first-frame/120-frame flight-recorder record also samples the
  original weapon definition, clip/total rounds, total rounds fired, trigger
  and fire state, plus original `ActionClass` count/active/busy state. This is
  observation-only and does not modify game, physics, weapon, or mission state.
- The capture comparator now accepts the already-current schema version 3 and
  reports player position/orientation/velocity/health/physics/grounding as a
  separate gameplay category. Its three unit tests pass; normal and ASan
  capture-writer self-tests pass; both changed translation units pass the ARM
  Vita ABI syntax compile; the first-mission skill validates; `git diff --check`
  passes.
- A3.5-dev6 remains frozen byte-for-byte for the pending pause run. The new
  telemetry source will be packaged as a separate candidate so physical
  evidence cannot be transferred between executables.
- Canonical A3.5-dev7 build `20260824-020540` completed all 456 ARM actions and
  passed the 15/15 identity gate, VPK inventory, retail exclusion, and
  diagnostic manifest. ELF/SELF/VPK SHA-256 are
  `6063c5eb2c5136ee4376fe6dc0b3944c54ce728ff7b59af76b90ffdaf6e62e21`,
  `7367b04a3fd19121e5360a0bfc8dd088d377c1063f060811a282056bbefeefd5`,
  and `234139c2411fed7be8f2003a15ba015bc2270608ef8e3ec5406308e5c3c1443e`;
  diagnostics ZIP SHA-256 is
  `45d77a0378b0f06050263fda4ec602e2906e8b691cc9db3677a33c5d1b23bce2`.
  The VPK contains only eboot and SFO. No Vita deployment occurred.
- Input ownership was rechecked before automation: Cross -> `DIK_SPACE` ->
  original jump; Square -> `DIK_R` -> original action; Triangle -> original
  menu toggle; START -> clean exit. The stale build handoff text saying
  Square was reload is corrected for future packages without mutating the
  already retained dev6/dev7 artifacts.
- Added a candidate-scoped physical runner and independent log/state validator.
  The runner rejects non-PS-Vita identity, unknown installed executable hashes,
  stale readiness lines, and dev7 without an exact dev6 PASS receipt. It backs
  up the installed executable before replacement, restores it automatically on
  launch/readiness failure, uses a bounded 45-second readiness timeout, walks,
  looks, jumps, fires, attempts Square action at multiple positions, captures,
  exits with START, and unconditionally releases synthetic input. Focused pause
  and effects validator fixtures pass 2/2; the effects result explicitly does
  not infer visual correctness or environmental action success.
- The first live dev6-runner invocation at `20260824-072911` failed at the
  initial read-only status request with `DISCONNECTED` / no route to the exact
  PS Vita `.202`. It did not reach identity, application state, hash, backup,
  staging, replacement, launch, or retail data. The separate PS TV was not
  queried or modified. Offline receipt:
  `build/device-evidence/a3.5-dev6-pause-20260824-072911/status.json`.

### Original Mission00 native static provider work unit

`[██████░░░░] 6/10 current evidence gates complete`

- Replaced only the unavailable Windows script-DLL platform boundary with a
  native static provider. Original Combat `ScriptManager` remains the owner and
  now receives official `ScriptCommands`, `ScriptFactory`, `ScriptRegistrar`,
  `ScriptImp`, and `Mission00` implementations; no replacement mission system
  or asset format was introduced.
- Fixed the provider create-function binding to target the global official
  `Create_Script` implementation rather than recurse into `ScriptManager`.
  Focused provider tests pass 4/4, the current core-tool suite passes 52/52,
  diagnostics pass 29/29, zero-fuzz restaging is clean, and upstream is
  pristine.
- Canonical A3.5-dev8 build `20260824-031918` selected 430 unique original plus
  22 port translation units, completed all 463 ARM actions, passed 15/15
  identity checks, and contains the required create/registrar/M00 controller
  symbols. ELF/SELF/VPK SHA-256 are
  `3d4b1f56e82782d1958c9a82dd5f9f773ebd3f8046652caae4c8ecd01d9b4b21`,
  `7d944a8f0fe0425007cbb22b3ea039f8c173b64c4f8f6c4dce71a5670ee02c20`,
  and `86b00a0d4a07a2fde9bd1734934e9bb31bdae848a2d84da551545281ad8219ac`.
  The VPK contains only `eboot.bin` and SFO; no retail or device data changed.
- The candidate-scoped validator requires `provider_active=1`, registered and
  attached counts above zero, and capture `scripts_active=true`. The runner
  waits up to 45 seconds for the normal approximately 30-second readiness,
  then walks, looks, jumps, fires, attempts Square action, captures, exits with
  START, and releases every synthetic input.
- Physical evidence remains pending and the bar remains 6/10. The exact `.202`
  PS Vita is offline; dev8 may run only after exact dev6 pause and dev7 effects
  PASS receipts. No deployment was attempted.

### Direct Mission00 script-attachment closure candidate

`[███████░░░] 7/10 current evidence gates complete`

- Audited every literal original `Mission00.cpp` `Attach_Script` target. Fourteen
  are registered in Mission00 itself; the two missing provider dependencies are
  original `Test_Cinematic.cpp` and `Toolkit_Powerup.cpp`. Those two pinned
  EA/Westwood translation units are now linked unchanged beneath the existing
  Combat `ScriptManager`; the provider source contract proves all 16 literal
  attachment targets resolve and exactly 37 factories are compiled.
- GCC required one additional call-site-only bridge for the original MSVC
  function-pointer default in `Create_Explosion_At_Bone`. It supplies the
  omitted creator as `NULL`; the official source and ScriptCommands ABI layout
  remain unchanged. Focused ARM compile/link/package completed, then canonical
  A3.5-dev9 build `20260824-035114` completed all 465 actions.
- Dev9 selects 432 unique original plus 22 port translation units and passes
  15/15 identity, 54/54 core-tool, 29/29 diagnostics, SHA-256 manifest, archive,
  and independent candidate-provenance checks. ELF/SELF/VPK SHA-256 are
  `e5a7e0e379fba388945e02147feffa4bbbcec700e828bae7a41384b85285fa10`,
  `231fa510a9d39219df93aa2e4b442fe1cd0c9489c1f09f3596df63eea0bf0d88`,
  and `812baacb6bb482d8407fb0fc3ab33588af9a9f877cb5e4c305d790925529f8a5`.
  VPK inventory remains only `eboot.bin` and SFO; upstream is pristine.
- The offline physical gate now supports `dev9-m00-closure`. It retains the
  45-second readiness ceiling around the observed approximately 30-second load,
  performs the bounded requested walk/look/jump/fire/Square route only after
  original first-render readiness, and requires exactly 37 registered factories
  plus active attached scripts. Validator fixtures prove 37 passes and 36 fails.
- A fresh read-only `.202` status request at `20260824-090149` again returned
  `DISCONNECTED` / no route. No device identity, filesystem, app, or input
  operation followed; no deployment was attempted and physical acceptance is
  not claimed.

### Original mission-completion observer candidate

`[███████░░░] 7/10 current evidence gates complete`

- The authentic original path is `Commands->Mission_Complete(true)` into
  `CombatManager::Mission_Complete`. The direct Vita route previously had no
  `CombatMiscHandler`, so that terminal event had no lifecycle consumer.
- A3.5-dev10 installs a bounded Vita `CombatMiscHandler` immediately before
  original level pre-load, observes only original mission-complete and
  star-killed events after each original simulation frame, latches the first
  terminal result, and uninstalls before teardown. It does not call mission
  completion, mutate objectives, advance campaign state, or introduce a game
  loop.
- Canonical build `20260824-042339` passed 465 ARM actions, focused completion
  contracts, 15/15 identity, manifest and VPK checks, provenance, and retail
  exclusion. ELF/SELF/VPK SHA-256 are
  `01159d2cd4ed9dd9ac2999cb8a9d75085aada49e328c8ba587a5fddf17e76cb6`,
  `32eac8d6471d4a60689678dae854b1850682a700161a2e36c61301cfdff0d339`,
  and `7fb2d6f8df0ec1707303a2ce8a168e9dae86c799c91c01a802dee59e12e15090`.
- The new `dev10-completion-smoke` physical route requires an exact dev9 PASS
  receipt, waits up to 45 seconds around the corrected approximately 30-second
  VitaGL-to-playable load, then walks, looks, strafes, jumps, fires, attempts
  Square interaction, captures, and exits with START. Its validator requires
  exactly 37 factories, active scripts, `start_exit=1`, and no terminal mission
  event; the claim boundary explicitly excludes mission completion and visual
  correctness. All 60 tool unit tests and shell syntax pass.
- Read-only `.202` status at `20260824-093330` returned `DISCONNECTED` / no
  route. No deployment, filesystem, application, or input operation occurred;
  the evidence-gate count remains unchanged.

### Original M00 tutorial-control progress candidate

`[███████░░░] 7/10 current evidence gates complete`

- Static tracing confirmed that M00 intentionally disables player control
  during its opening tutorial conversation. The first original render frame is
  therefore a render-readiness marker, not proof that movement input is yet
  accepted by the original player owner.
- A3.5-dev11 adds a change-only, read-only flight-recorder sample of the
  original Star/control state, official ObjectiveManager IDs 1 through 6, and
  active ConversationMgr count after original simulation/render. It emits a
  dedicated automation handoff only when objective 1 is pending and the
  original player has control. It calls no objective, conversation, input, or
  mission mutator.
- Canonical build `20260824-043938` completed all 465 ARM actions and passed
  candidate identity 15/15, VPK/manifest integrity, linked-symbol inspection,
  provenance, retail exclusion, and the diagnostics bundle manifest. ELF/SELF/
  VPK SHA-256 are
  `706d94302bcde7df36a8506f1ead5928d766aa5e70371a5d4a62d284da65ff4f`,
  `ceb491c609c92657f63cf3cd978d4f7674f41d360cda86b657929210441681ad`,
  and `8cdbe4e289ffcf66e8ed5418255ccd8848484f485a4eb744d83c9638ee657c2e`.
  The VPK contains only `eboot.bin` and SFO; no retail data was copied or
  packaged.
- `dev11-progress-smoke` requires an exact dev9 PASS receipt, permits only the
  exact dev9 or dev10 installed predecessor hash, waits up to 45 seconds for
  first render and then up to 60 seconds for the original tutorial-control
  handoff, and only then performs the bounded walk/look/strafe/jump/fire/Square
  route. Its validator requires the same-session progress record and handoff,
  37 original factories, active scripts, a clean START-owned exit, and terminal
  completion/success/star `0/0/0`. Its claim boundary explicitly excludes
  mission completion, visual correctness, and environmental action success.
- The focused validator and completion contracts pass 11/11; full tool
  discovery passes 62/62 and shell syntax/diff hygiene pass. A fresh read-only
  `.202` request at `20260824-0949` again returned `DISCONNECTED` / no route.
  Nothing was deployed or written to the Vita, and the physical-evidence bar
  remains 7/10.

## 2026-08-24 — A3.5-dev6 physical original-Combat pause PASS

`[████████░░] 8/10 current evidence gates complete`

- The exact `.202` physical PS Vita returned online. Authenticated readback
  proved the installed dev5 SELF SHA-256 before replacement, retained a local
  hash-matched backup, and proved the installed dev6 SELF SHA-256
  `293768e9d79769b9872e1ad9d472c66305310032c74727d6e08a1a444ad52360`.
  Only `ux0:/app/RNEGA3101/eboot.bin` changed; the retail M00 archive remained
  byte-identical and no retail path was written.
- The physical dev6 session reached original first-render readiness, then
  original Combat suspended and resumed at frame 206 with identical player
  position `(-58.328,-41.527,0.588)` while 316 paused input frames were
  serviced. The bounded post-resume walk/look/strafe/jump/fire/Square route
  moved the player to `(-54.177,-19.666,0.810)` before the clean START exit.
- Completion recorded 1,334 frames, `render_error=0`, teardown complete,
  pause/resume `1/1`, clean lifecycle END, app stopped, all synthetic inputs
  released, and sleep restored. The independent validator PASS is
  `build/device-evidence/a3.5-dev6-pause-20260824-130016/gate-validation.json`;
  its runtime log, final state, and receipt SHA-256 values are respectively
  `a6087cb07ee259e46786ec0a3e78d2ef3ad1ade249e22ad9f2aa977bea0a7416`,
  `303ff04a57670b69974714f07518e8f452c0dc3a457fba99c4cf64fc3839733b`, and
  `3d173c3fd77be1fd9dfe14cb4d8d6d26899617c88e30d3311203e490840487af`.
- This is telemetry-backed original pause stability and post-resume movement,
  not a visual-correctness or environmental-action claim. Dev7 remains the
  next physical collision/action-effects gate and is admitted only by this
  exact PASS receipt.

## 2026-08-24 — A3.5-dev7 input-provider isolation and physical visual report

`[████████░░] 8/10 current evidence gates complete`

- Four bounded full-route runs of the exact dev7 SELF rendered and exited
  cleanly, proved original physics registration, grounding, movement, and the
  Square raw bit, but did not receive the external synthetic R-trigger bit in
  the same sessions. The final retained run is
  `build/device-evidence/a3.5-dev7-effects-20260824-132016/`; its runtime log,
  state, and receipt SHA-256 values are respectively
  `7d32500eb97a0084e28a5fd6ecd74a26d80b4397388800cad6727904f7955569`,
  `ffb0f46ac3c202675cfbb7189290ffb9e6fbb4c4f7fa413c500552d288dc1103`, and
  `88cf796f6408414a747e06f131d7193a7757907de48eb6b40eed2b0aea746abf`.
- A separate exact-dev7 isolated probe retained under
  `build/device-evidence/a3.5-dev7-input-probe-20260824-131124/` delivered raw
  `0x00000200` for R and advanced the original weapon fired count from 0 to 17.
  This proves the VitaSDK mapping, DirectInput button B binding, and original
  weapon path; it does not combine with another session to pass dev7. Further
  repeats of the nondeterministic external route are stopped.
- Physical user observation after the approximately 30-second load: Havoc's
  first-person forearm/hand is absent or misplaced while the wristband and
  pistol remain visible, and NPC bodies are invisible while rigid weapons,
  headgear, belts, and boots remain visible. This is recorded as a physical
  visual defect, not inferred from telemetry. The shared boundary under
  investigation is original skinned-mesh deformation at Vita submission;
  retail repopulation is not indicated by the attachment evidence.
- The next candidate will keep original Input/Combat ownership while adding a
  bounded, versioned raw-controller route recorder/replayer at the existing
  DirectInput platform boundary. It will also restore original deformed skin
  vertices and identity-world submission beneath WW3D. VDB remains the
  preferred external injector when its negotiated server capability permits;
  the native recording is intentionally provider-independent.

## 2026-08-24 — A3.5-dev12 skin and deterministic-route hardware candidate

`[████████░░] 8/10 current evidence gates complete`

- Source comparison found one shared platform-boundary defect matching both
  physical observations: the Vita mesh path submitted undeformed model-space
  vertices and the mesh world transform for `SKIN`, while the original DX8
  skin container obtains HTree-deformed positions/normals and submits them
  under identity world. A3.5-dev12 restores exactly those original semantics;
  rigid meshes and original scene/animation ownership are unchanged.
- Added bounded counters and first-use breadcrumbs for skinned submissions,
  deformed vertices, allocation/deformation failures, and identity-world use.
  This can prove the corrected path executed but cannot prove visual
  correctness without a returned physical capture and user observation.
- Added a version-1 controller route below the original DirectInput API: eight
  bytes per sample, maximum 18,000 samples, FNV-1a payload checksum, exact file
  length/header validation, temporary-file sync/rename commit, invalid-route
  rejection, and live physical START emergency abort during replay. Exact
  one-shot marker files select record or replay; conflicts fall back safely to
  passthrough and are logged. Original Input/Combat owns all bindings/actions.
- Focused route/skin/runner tests pass, complete tool discovery passes 74/74,
  renderer lifecycle remains 11/11, shell/Python syntax passes, affected host
  units compile, and upstream is pristine. VDB capability negotiation remains
  first choice; VitaCompanion is admitted only for hash-guarded writes when VDB
  advertises no write capability.
- Canonical build `20260824-083354` completed all 465 ARM actions and passed
  ELF/SELF/VPK identity, exact VPK inventory, retail exclusion, archive test,
  SHA-256 manifest, and diagnostics bundle validation. ELF/SELF/VPK SHA-256 are
  `cbf956dbd001ef13dd94da465ef756d69f882bcfb8b25d621045065f905dd1d0`,
  `805b853e737c884acc9f590a3c5793f9ba6f32f5ff80542454919bf1d2750b99`,
  and `86f08c02dab2829e9ef7e25c12983313c1eb3664d2d9a3aeebaf962ff037e284`.
  The VPK contains only `eboot.bin` and SFO. No device was accessed by the
  build.
- The one-shot physical runner is bound to the exact dev7 predecessor and
  dev12 candidate hashes. It backs up before replacement, verifies the retail
  M00 hash before/after, waits for original first-render and tutorial-control
  handoff, records the user's requested 30-second walk/interact route, returns
  log/route/capture, and then replays only the checksum-verified route. Physical
  record/replay and visual acceptance are pending; the evidence bar remains
  8/10.
- The first record attempt failed closed before launch because the current VDB
  debugger is read-only and VitaCompanion supports upload but the CLI's native
  `touch` requires VDB write capability. No marker or route was created. Retail
  M00 readback SHA-256 was
  `84f14f6267dd8a88563b3d31540bf857df0b8e111144944cb582edd246f2d438`.
  Receipts prove dev12 was staged and then exact dev7 SELF SHA-256
  `7367b04a3fd19121e5360a0bfc8dd088d377c1063f060811a282056bbefeefd5`
  was restored before exit. The runner now uploads a zero-byte marker through
  the negotiated, hash-verifying VitaCompanion file-write path; generic exact
  file removal remains available for failed-start cleanup.

## 2026-08-24 — A3.5-dev12 physical skin pass and indexed-sky diagnosis

`[████████░░] 8/10 current evidence gates complete`

- Physical dev12 observation confirms ordinary NPC body skins now render. The
  retained runtime reached frame 4,800 with 67,209 original skinned-mesh
  submissions, 13,343,536 HTree-deformed vertices, zero deformation failures,
  and zero renderer backend errors. This physically accepts the shared NPC
  deformation correction, but not the whole candidate.
- The same physical session reports Havoc's arm/pistol absent and the sky
  entirely black. Matching logs show dev12 has no selected weapon from frame 0
  onward, while dev7 had `Weapon_Pistol_Player` and exactly four additional
  meshes (250 vertices / 279 triangles). Original `MTU_Commando::Created`
  deliberately deselects the weapon and original Mission00 selects the pistol
  only after Logan's poke instruction. This is authentic tutorial state, not a
  skin regression; no platform-owned weapon grant is admitted.
- Source tracing found the independent sky defect at the existing DX8 boundary:
  original Haze, Starfield, CloudLayer, sun and moon use dynamic indexed draws,
  but the Vita draw bridge submitted their geometry without consuming the
  deferred original `ShaderClass` and stage-0 `TextureClass`. The narrow repair
  applies those original owners immediately before indexed submission and
  records indexed state-application telemetry. No custom sky or asset format is
  introduced.
- The route runner now recognizes the observed original `star/control=1/1`
  handoff instead of waiting for objective 1 to be pending. The six objectives
  are correctly hidden (`OBJECTIVE_STATUS_HIDDEN == 3`) at the opening state.
  Exact dev7 was restored after the failed visual candidate; no route or marker
  remains on the device.

## 2026-08-24 — A3.5-dev13 pre-build lifecycle closure

`[████████░░] 8/10 current evidence gates complete`

- The indexed sky-state correction passes its focused contract and the native
  renderer lifecycle remains 11/11. Physical sky correctness is still pending;
  host evidence cannot accept the visual gate.
- Clean staging of the original Scripts pool exposed and corrected the original
  mismatched `new[]`/`delete` parameter-array lifetime without changing script
  ownership or importing a replacement provider.
- Strict LeakSanitizer then identified a disabled-teardown lifecycle gap:
  original object destruction detached scripts into `PendingDestroyList`, but
  the disabled `Post_Think` path never drained that queue. `Destroy_All` now
  completes the original pending-script lifecycle after object deletion.
- Headless validation no longer allocates presentation-only powerup icons when
  the original HUD render resources were never initialized. This guard does not
  affect the Vita HUD path, where both original powerup renderers exist.
- The focused strict-ASan run completes two authentic M00 load, 120-frame
  render, and teardown cycles with zero AddressSanitizer/LeakSanitizer findings.
  Fresh canonical host ASan/LeakSanitizer, targeted UBSan, M00/M01/City routes,
  deterministic staging, and complete tool discovery 81/81 pass.
- Canonical build `20260824-093614` completed all 465 ARM actions and passed
  candidate identity, ELF/SELF/VPK inspection, retail exclusion, archive,
  SHA-256 manifest, and diagnostics validation. ELF/SELF/VPK SHA-256 are
  `d3b7d69e40f1968a9beda0b46312c0609d73522b8ce30799cecb169a352d8b1b`,
  `5c254b8a914a603baca2c9b343bb075df58c7d05ed05448db267f2d599a14555`,
  and `7f7e31b37afff79ea1ab662cd9afc5d0e366f9252be6dd236b2ac8fabdf5d63d`.
  The VPK contains only eboot and SFO; no device was accessed by the build.
- The physical runner is now bound to exact dev7/dev13 executable hashes and
  waits for original `star/control=1/1`. Physical record/replay, sky observation,
  and Havoc viewmodel observation after Mission00 grants the pistol remain the
  two uncompleted evidence gates.

## 2026-08-24 — A3.5-dev14 candidate and TT reuse closure

`[████████░░] 8/10 current evidence gates complete`

- Dev14 passed the canonical 465-action ARM build and exact ELF/SELF/VPK,
  manifest, symbols, diagnostics, VPK-inventory, and retail-exclusion gates.
  It restores original background creation, original material/DCG color and
  opacity, bounded conversation state diagnostics, and safe absent-dazzle
  handling. Physical visual and mission acceptance remain pending.
- The official TT 4.8.4 revision-9000 archive/diff remain out of tree and are
  MD5+SHA-256 pinned. The audit now proves five TT/EA equivalences, adding the
  audio callback contract and complete retail audible-definition schema to
  the prior chunk, line-segment, and timer checks. It machine-records TT's
  unqualified dependent-base calls and missing-return WWAudio header defect;
  no Windows/Miles audio boundary or TT runtime source is imported.
- Focused TT and route-runner validation passes 9/9. The unattended runner now
  restores exact dev7 after any failed deployed session, including failures
  after readiness. Read-only Vita admission verified app stopped, dev7
  installed, the retained route SHA-256 `39d915e02611079b29fb43cb2ea11ede583b063745e9675efe15010c606b7cf8`,
  and unchanged retail M00 SHA-256
  `84f14f6267dd8a88563b3d31540bf857df0b8e111144944cb582edd246f2d438`.
- No candidate was deployed because the current contract forbids automatic
  Vita filesystem mutation. The replay remains prepared; work continues on
  the native audio provider beneath original WWAudio ownership using dev13's
  physical `sound_scene=null` and deferred-sound evidence.
# Dev112 canonical completion

Build and artifact identity passed; see `DEV112_CANONICAL_RETURN.md`.
Now: title-scoped Vita3K install, then queued post-Sydney reload and EVA pause.
Release acceptance remains 0/10; build closure is not mission completion.
# Latest: checkpoint load defect corrected in source

Dev112 canonical passed, but saved-game loading faulted before gameplay.
Confirmed cause and ARM/staging evidence: `DEV112_CHECKPOINT_LOAD_FAILURE.md`.
Dev113 is the next corrected candidate. Pause, full M00 and ending remain open.
# Latest: dev113 stopped at reproduced ASan post-load fault

Original M00 world host checks passed; interactive ASan then found a null
HumanPhys during soldier post-load. Replay reproduced it. ARM packaging and
checkpoint runtime return are pending. Details: `DEV113_ACTIVE_BUILD.md`.
# Latest: causal host regression isolated

A/B and GDB prove that the new compatibility reader exposes an incorrect
buffered rewind, skipping required objects. The previous reader passes the
same ASan fixture. See `DEV113_BUFFERED_REWIND_CAUSE.md` for the proposed fix.
# Latest: reproduced host regression corrected

Buffered rewind fix passed zero-fuzz staging, ARM compilation, and both original
M00 ASan cycles. See `DEV113_BUFFERED_REWIND_FIX.md`. Full canonical retry and
Vita3K checkpoint restoration are next; release acceptance remains unchanged.
# Latest: dev113 tested; session stopped as requested

Canonical PASS. Fresh M00 gameplay and pause/resume observed; EVA controls/text
are missing. Checkpoint restoration ends in controlled player-identity failure.
Vita3K closed, inputs released, no build running. See `DEV113_OVERNIGHT_RETURN.md`.
## Dev114 canonical return and integrated EVA correction

This entry supersedes older current-candidate statements below.

Completed: checkpoint-enabled A3.5-dev114 canonical build and artifact identity
checks passed. After its process exited, the original EVA shell/seven child
resources and captionless-edit parser fix were integrated, with permanent
C++ contract coverage. Integrated host contract passed in
`build/eva-integrated-twmhL1/`. That source correction is not in Dev114.

Now: bounded Dev114 Vita3K post-Sydney checkpoint run, with matching installed
SELF and unchanged archived-save hash.

Next: distinguish inactive-player restoration from missing star/control-owner
identity, apply the original-owner fix if supported, then consolidate with EVA
for the next candidate. Complete M00, ending, HUD fidelity and 60 FPS remain
unproven. Details: `DEV114_CHECKPOINT_CANDIDATE_RETURN.md` and
`DEV114_CHECKPOINT_SESSION_TRACE.md`.
## Dev114 runtime result; Dev115 consolidated fixes

Dev114 proved the saved star/control owner survive loading, while active-player
lookup returns null and active count is zero. The native guard then controlled-
exited. Vita3K subsequently logged a Windows access violation during shutdown;
do not treat its process result as clean or as physical-Vita evidence.

Implemented for Dev115: strict unique inactive-player/star admission followed
by original cGod reactivation, with object-identity checks; original EVA shell
and seven tabs, captionless-edit parsing and permanent resource regression
coverage. Five checkpoint tests and the integrated EVA C++ contract pass.

Next: checkpoint-enabled Dev115 canonical build, original post-Sydney reload,
pause/resume capture, then authentic M00 progression. Neither repaired runtime
behavior nor complete-demo acceptance is yet established.
## Dev115 canonical pass; Dev116 HUD-format correction integrated

Dev115 canonical build and packaged-SELF identity passed. Its unchanged package
is being installed for the original post-Sydney checkpoint/EVA test.

Substantial new finding: the Vita WW3D initialization branch omitted original
`Init_D3D_To_WW3_Conversion`, leaving CPU surface formats UNKNOWN. Restoring
that call made all ten digits in both HUD fonts match source pixels exactly
across two original M00 ASan host cycles. This is CPU evidence, not a screenshot
or a physical visual acceptance claim.

Integrated after Dev115 exited: original format initialization, fixed-width
TGA disk fields (native layout preserved), permanent host pixel comparison,
explicit non-sanitized cross-scene target build, repaired dialog validator,
and visible-disabled EVA Options for the demo. Deterministic restaging is
running; the current source is ahead of the Dev115 package.

Next: Dev115 checkpoint/EVA runtime result, then consolidated Dev116 build
and visual confirmation. M00 ending and complete-demo acceptance remain open.
# Dev115 checkpoint and EVA return; Dev116 building

Original post-Sydney save reload reached gameplay with original player/star
and saved camera preserved. Native unfocused Start opened the original EVA
Objectives screen with readable tabs, rows and description. Native Circle
returned to visible gameplay (`step-20260909T151717741Z.png`).
Evidence: `reports/DEV115_CHECKPOINT_RELOAD_RETURN.md` and the matching
`Dev115-checkpoint-20260909T1513Z` Vita3K capture directory.
These close checkpoint reload and one pause/resume cycle on Vita3K only.

Dev116 canonical build is running in the background with the integrated HUD
format initialization, fixed-width host TGA layout, stronger atlas regression,
and disabled demo Options action. Log: `build/dev116-canonical.log`.
Next: continue original M00 toward Infantry Barracks; assess Dev116 when ready.
Full M00 completion, ending presentation and physical acceptance remain open.
# Dev176 M13 script-link checkpoint (2026-09-23)

User runtime evidence showed M13 still freezing and never reaching required
dialogue/progression near the hidden Nod base. The prior Dev175 direction was
wrongly centered on `Mission01.cpp`; current log/source evidence shows retail
M13 uses `MissionX0.cpp` plus `Test_DLS.cpp` for Area 4, hidden-base discovery,
Obelisk/SAM/gun-emplacement behavior, rocket/GDI soldier conversations, ion
beacon grant, and `MX0_MISSION_SUCCESS`.

Current source changes link `MissionX0.cpp` and `Test_DLS.cpp` into the Vita
runtime, expand the original-script default-argument compatibility bridge, and
remove the Vita `ScoreScreenGameModeClass::Save_Stats` placeholder so the
original `scorescreen.cpp` owner wins. This scratch note is superseded by the
top Dev176 entry: preflight passed, `A3.5-dev176` packaged successfully, and
the candidate was installed into the Vita3K `RNEGA3101` slot. Runtime route
evidence is still pending.

# Dev115 new-save reliability blocker

Latest state, 2026-09-09: user paused work. Dev116 canonical closure passed;
readable HUD digits, fresh original save/reload and reaching Gunner have
Vita3K evidence. Full M00/ending and current-candidate pause/resume remain
open. Resume from the archived Gunner checkpoint, not a new tutorial run.
Current handoff: `reports/HANDOFF_DEV116_20260909.md`. Older updates below
are historical, not active build/install instructions.

Dev116 runtime update: readable health/armor digits observed; fresh original
quicksave passed structure validation and original-engine reload. Two emulator
runs then failed in Windows Qt6Core.dll with matching exception/offset, one
during pause and one during gameplay. A same-build comparison without the
PrintWindow helper is active; no game or emulator workaround has been applied.
See `reports/DEV116_CANDIDATE_RETURN.md` for hashes and run-scoped evidence.

Dev116 canonical retry is now SUCCESS with matching ELF/SELF/VPK identities.
Runtime installation and checkpoint validation are next, not yet passed.
Authoritative candidate hashes: `reports/DEV116_CANDIDATE_RETURN.md`.

Dev116 retry milestone: integrated host digit comparisons passed with zero
pixel mismatches for both font sizes; original M00 host runtime passed two
in-process cycles. ARM compilation reached 321/558. Artifact closure and
visual HUD checks remain pending. See `reports/DEV116_BUILD_RETRY.md`.

Update: isolated original rooted WRITE/chunk overwrite host probe passed
(15 bytes replaced by 11 bytes). Dev116 include-order compile failure was
corrected and canonical retry launched. Existing quicksave slots are preserved
outside the live user tree for a fresh-versus-overwrite native comparison.
The next runtime sequence is recorded in `reports/DEV116_RUNTIME_PLAN.md`.

Original checkpoint reload and pause/resume passed, and the player reached
outdoors. A subsequent original quicksave overwrite failed strict archival:
four bytes remain beyond the declared level-data end. Preserved the rejected
save privately; did not trim it or relax validation. See
`reports/DEV115_SAVE_OVERWRITE_FAILURE.md`.
Next: distinguish save chunk accounting from native write/truncate behavior.
Dev116 build remains separate, running with the existing integrated fixes.
# Dev138 campaign source integration (2026-09-21)

Full-port-only M01 original script unit now builds and registers on ARM using
a M01-scoped callback-default compatibility header. VPK SHA-256:
`31f846ce145ddf2834f8d0153b8e7a48b6975e3a1debd0fcfa93535e744d5520`.
See `reports/DEV138_M01_SCRIPT_INTEGRATION.md`. M01 gameplay and normal M13
completion-to-M01 transition remain unverified; physical gates remain 0/10.
# Dev143 campaign loading-screen correction (2026-09-21)

Full-port M13 loading no longer forces original multiplayer backdrop 94; it
selects the original mission-indexed backdrop 13 and suppresses demo-only
status/progress presentation. Demo profile remains unchanged. Deterministic
staging, 13 focused tests, and ARM/VPK build pass; Vita3K trials 1 and 2
stalled before launch and do not prove visual parity. See
`reports/DEV143_RETAIL_CAMPAIGN_LOADING.md`. Physical acceptance gates remain
open; no new physical acceptance is claimed.
# Dev146 campaign death/effect lookup (2026-09-21)

Full-port original death UI resources and `cGod::Star_Killed` callback are
connected; death Restart/Load remains unverified because the 240-second
Vita3K direct-entry run did not reach the post-intro lethal event. The original
WW3D aggregate lookup now uses retail/MIX instead of a Windows cwd probe:
isolated Vita3K M13 `app0:/\\e_*.w3d` errors fell 96 to 0. Frame pacing and
audio sync still fail; post-fix frame-120 average was 4.840 FPS on Vita3K,
with 110.101 ms simulation and 96.479 ms render-submission CPU per frame.
Public VPK SHA-256 `c51cef550898a980fb76ab6a29f56c6d2bc01b6bf92456aef7f3f5a3306f1b41`.
See `reports/DEV146_M13_DEATH_AND_EFFECT_LOOKUP.md`. Physical gates unchanged.

# Dev147 performance checkpoint (2026-09-21)

Mission-only M13 dependency preparation and original simulation/clock timing
are implemented in the full-port source. Single-run Vita3K comparisons show
better early drift than no preload, but the late multi-second hitch and audio
desync remain. 4x MSAA stays default after the off experiment regressed there.
Canonical host checks, ARM packaging, artifact identity and diagnostics bundle
now pass after the resumed retry. The asset-free prerelease is published at
`A3.5-dev147-campaign`. No physical acceptance. See
`reports/DEV147_PERFORMANCE_CHECKPOINT.md`. Evidence gates remain 4/10.
# Mission completion owner review — 2026-10-03

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Now: retain original success, objective and campaign handoff source findings.
Completed: M13 Test_DLS success consumer traced through original command/Combat
owners, native latch and original intermission to bounded next-session state.
Evidence: source inspection only; no missing success forwarding established.
Next: natural tutorial/M01 ending producers and inventory/objective restoration.
Blocker: runtime proof remains open under the build/launch hold.
See [completion owner review](MISSION_COMPLETION_OWNER_REVIEW.md).
# S3 staged translation-unit denominator — 2026-10-03

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Completed: reproducible staged-unit inventory: 837 rows, all unknown; 604
selected by Dev209 and mentioned in its map, 233 not selected.
Evidence: authored selection/map distinction test passes. No runtime change.
Next: absent upstream units, registrars, section retention and retail factory IDs.
Blocker: none for discovery; physical acceptance remains unverified.
# Renderer dependency and strip boundary batch — 2026-10-03

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Completed: restored DX8 triangle-strip boundary; original-engine replay passes
winding, offsets, invalid bounds and buffer ownership under ASan/LSan/UBSan.
Six focused contracts pass; four excluded original dependency units compile
on host/ARM. Dev214 native compile/link passes six incremental actions.
Evidence: renderer ledger and generated procedural dependency receipt.
Next: resolve original procedural-renderer providers and duplicate ownership.
Blocker: none for source work; native pixels and mission acceptance remain open.
# Original statistics owner and frame lifecycle batch — 2026-10-03

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Completed: original statistics owner replaces two recording stubs; original
DX8 snapshots and native WW3D begin/end statistics calls are restored.
Evidence: ten host renderer cases and three actual frame cycles pass
ASan/LSan/UBSan; thirty focused tests pass. Dev216 passes 651 ARM actions;
Dev217 passes six incremental actions and artifact identities.
S1 now enumerates all RENEGADE guard families: 3,573 rows, 52 stubs, one
boundary, six disabled guards and 3,514 unknown; review identities match.
Next: original procedural renderer ownership, lighting and category activation.
Blocker: none for source work; native pixels and mission acceptance remain open.
# Original category vertex-layout denominator — 2026-10-03

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Completed: original selector contract covers 72 potential FVF layouts, sorting
override, user lighting and the shipped normal decision. Native indexed
admission accepts two; 70 rejected layouts are retained as renderer prerequisites.
Evidence: original method passes host sanitizers and ARM object compilation;
nine policy/consolidation tests pass. Retail occurrence remains unknown.
Next: variable-layout decoding and original lighting/material behavior before
category activation. No production renderer behavior changed in this batch.
Blocker: none for source work; native pixels and mission acceptance remain open.

# Category vertex-layout decoder — 2026-10-03

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Completed: production indexed decoding uses original-compatible offsets;
72 layout comparisons, 22 focused tests and ten host sanitizer cases pass.
Dev218 ARM compile/link passes. Two admitted layouts remain unchanged.
S1: 3,574 rows; S2: 3,116 rows; source review identities reconcile.
Next: original lighting/material and additional UV behavior, then category
ownership activation. Seventy layout admission gaps remain open.
Blocker: none for source work; native pixels and mission acceptance remain open.

# Script save-load bounds cluster — 2026-10-04

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Completed: shared load capacity and cinematic command restore bounds; both
regressions are in the fast-build gate. Stale renderer extraction fixtures
now follow production layout decoding without changing renderer behavior.
Evidence: six capacity/four malformed command cases pass sanitizers; host
runtime rebuild/light smoke and Dev221 ARM compile/link pass; 475 contracts pass.
Next: real save transport and command behavior classification across all maps.
Blocker: none for source work; native save/load and mission acceptance remain open.
# S1 linker-wrapper classification — 2026-10-04

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Completed: all four linker-wrapper rows are exact-identity classified. The two
shader initialization entries are diagnostic boundary replacements, the host
replay clock is a host-only deterministic boundary, and pthread failure/delay
injection is excluded from production by its test-only target.
Evidence: 3,527 S1 rows reconcile to 51 stubs, one patched body, five boundary
replacements, six disabled guards, one exclusion and 3,463 unknowns; thirty
focused parser/reviewer tests pass with zero stale identities. Same-width parser
normalization and eight explicit runtime build-profile combinations remove all
69 original parser uncertainties and one malformed-tree false function row.
Next: classify current guards and reconcile historical patch guards.
Blocker: none for local discovery; physical runtime evidence remains open.
# S1 historical guard reconciliation — 2026-10-04

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Completed: every historical patch guard now records its literal stage working
directory, resolved current target and all exact current directive candidates.
Evidence: 315 selected patches resolve to staged destinations; 522 of 526 guard
edits have current targets, 508 have exact current spellings, and the four rows
without targets belong to three explicitly unselected patches. Twenty-one
focused reviewer tests pass. The three-row Dazzle chain is source-reviewed: its
broad all-port skip is superseded, the selected lifecycle patch restores the
native original body, and only the current headless-host branch remains disabled.
S1 now has 3,460 unknowns, two patched-original rows, seven disabled guards and
two exclusions.
Next: review the 18 no-match edits and classify current guards by selected build
profile, skipped original behavior and caller scope.
Blocker: none for local discovery; physical runtime evidence remains open.
# S1 font guard history — 2026-10-04

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Completed: classified the six-row Font3D/FontChars guard chain. Three early
all-port NULL returns are superseded; selected patches restore original Font3D
construction/cache ownership and replace only the Windows GDI glyph provider
with the Vita FreeType boundary.
Evidence: exact patch hashes and current staged bodies reconcile with no stale
review identity. S1 now has 3,454 unknowns, four patched-original rows, six
boundary replacements, seven disabled guards and five exclusions.
Next: close the six unmatched asset-create timing rows, then classify current
guards by selected profile and skipped original behavior.
Blocker: none for source work; native text pixels remain unverified.
# S1 asset-create diagnostic history — 2026-10-04

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Completed: closed the six unmatched selected asset-create timing rows. Three
obsolete wall-clock blocks are proven superseded; their later removal retains
original prototype lookup, load-on-demand retry and construction paths plus
bounded static-load breadcrumbs.
Evidence: exact patch identities and current staged source reconcile with zero
stale reviews. S1 now has 3,448 unknowns, seven patched-original rows, six
boundary replacements, seven disabled guards and eight exclusions.
Next: classify the four rows from three unselected weapon-view patches, then
review current guards in coherent owner clusters.
Blocker: none for source work; hardware asset correctness and latency remain open.
# S1 unmatched historical guards closed — 2026-10-04

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Completed: classified all 18 historical guard edits with no exact current
spelling. The last four are unselected synthetic weapon-reload experiments with
no stage destination; they remain absent rather than being adopted as substitutes
for original authored animation.
Evidence: S1 has 3,527 reconciled rows, 12 proven exclusions and 3,444 unknowns;
all review identities match. Original reload HAnim/state runtime proof remains
open explicitly.
Next: classify surviving current guards and their matching historical edits in
owner clusters, starting with asset loading and renderer presentation.
Blocker: none for source work; reload visuals require later runtime evidence.
# S1 asset-manager current guards — 2026-10-04

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Completed: classified all 15 surviving `assetmgr.cpp` guards and added exact-row
review groups. Platform includes, bounded diagnostics and the unresolved-prototype
cache retain separate evidence and acceptance requirements.
Evidence: 22 reviewer tests pass with zero stale identities. S1 now has 3,429
unknowns, 20 patched-original rows, eight boundary replacements, seven disabled
guards and 12 exclusions.
Next: review the renderer presentation guards in coherent source-owner clusters.
Blocker: none for source work; all-map asset cases and hardware stalls remain open.

# Campaign save integrity source closure — 2026-10-04

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Completed: coordinated findings from three GPT-5.6 Sol audits into campaign
save-state admission and corrupt-save list filtering. Saves are admitted only
while original `cGod` owns a running single-player state; unreadable `.sav`
metadata is no longer offered by the original load menu. This complements the
same-directory atomic rooted-file replacement already wired locally.
Evidence: source inspection only. No staging, test, build, emulator, device,
commit or push operation ran under the active user test hold.
Next: continue source closure for durable preferences and omitted original
frontend routes, then validate the accumulated candidate when the hold changes.
Blocker: runtime validation remains intentionally paused.

# Parallel completion audits and rejected-load callback order — 2026-10-05

Renegade Vita — v3.5 active
`[█████░░░░░] 5/10 current evidence gates complete`

Completed: three GPT-5.6 Sol read-only audits traced campaign progression,
Practice repetition and remaining save/runtime gaps. Practice retains original
always-looping behavior: one configured map reloads itself, while additional
configured slots rotate and wrap. The native direct startup path now checks the
required-load failure latch and discards callbacks before any behavioral
post-load callback runs, matching the hardened original reload owner.

Evidence: source inspection plus deterministic 424-patch staging verification
and `git diff --check`; no build, test, emulator, device, GitHub or GitHub
Actions runner was used. Campaign and Practice conclusions remain source-only.

Next: close factory/remap load transactions and the remaining mission-script,
spawner, conversation and dynamic-environment admission gaps; separately retain
campaign catalog/archive preflight and repeated-round teardown for later
runtime acceptance.

Blocker: runtime validation remains paused; GitHub Actions runners are
prohibited.

# Purchase-table definition transaction — 2026-10-05

Renegade Vita — v3.5 active
`[██████░░░░] 6/10 current evidence gates complete`

Completed: original purchase and team-purchase definitions now require one
parent and variables envelope, validate decoded team/type slots, and publish to
their indexed static tables only after the individual record succeeds. Rejected
catalog batches restore the previous slot owners in reverse order. Writers and
variable readers propagate stream status, protecting purchase terminals and
Practice from partial retail overrides.

Evidence: deterministic reconstruction passes for 479 ordered patches with
inventory SHA-256
`b0c4210066c243bd0f833f7b8901e9a505f3a27441cd61f5cdf1d153ecdcf46d`;
staging consistency, debris inspection and `git diff --check` pass. Source and
staging evidence only; no build, test suite, emulator, device, GitHub or GitHub
Actions runner was used.

Next: close the lazy human-loiter table rollback and continue campaign and
Practice transition ownership.

Blocker: runtime validation remains paused; GitHub Actions runners are
prohibited.

# Global definition singleton rollback — 2026-10-05

Renegade Vita — v3.5 active
`[██████░░░░] 6/10 current evidence gates complete`

Completed: general gameplay, HUD, character-class and C&C mode definitions now
retain their previous original singleton owner and restore it on catalog-batch
rejection. Destructors restore ownership only when they still own the active
slot, and the manager invokes rejection in reverse construction order. A
rejected retail override can no longer leave these global lookup paths pointing
at quarantined definitions.

Evidence: deterministic reconstruction passes for 478 ordered patches with
inventory SHA-256
`151aec2dac053098619fcc7f74a8fe02184395440f55c49c20a37fdb9a9c0942`;
staging consistency, debris inspection and `git diff --check` pass. Source and
staging evidence only; no build, test suite, emulator, device, GitHub or GitHub
Actions runner was used.

Next: cover indexed purchase/team-purchase and loiter singleton tables, then
continue campaign and Practice transition ownership.

Blocker: runtime validation remains paused; GitHub Actions runners are
prohibited.

# EVA singleton rollback and post-load effects — 2026-10-05

Renegade Vita — v3.5 active
`[██████░░░░] 6/10 current evidence gates complete`

Completed: definition transactions now expose a rejection hook. EVA settings
use it to restore the previous original singleton owner when their enclosing
catalog batch fails. Objective-viewer reload and message-window reset moved
from parsing to the original post-load callback phase, so a later definition
failure cannot clear live HUD/message state. Parent/variables envelopes are
required once and writer status propagates. The lowercase and mixed-case
definition headers are synchronized after late patches.

Evidence: deterministic reconstruction passes for 477 ordered patches with
inventory SHA-256
`3914efa20cfefc290480f19496b3a259764d8b672e501923b145b36da699d494`;
staging consistency, definition/factory alias identity, debris inspection and
`git diff --check` pass. Source and staging evidence only; no build, test suite,
emulator, device, GitHub or GitHub Actions runner was used.

Next: apply rejection rollback to the remaining original global settings owners,
then continue campaign and Practice transition ownership.

Blocker: runtime validation remains paused; GitHub Actions runners are
prohibited.

# Transactional definition-catalog publication — 2026-10-05

Renegade Vita — v3.5 active
`[██████░░░░] 6/10 current evidence gates complete`

Completed: `DefinitionMgrClass` now stages factory-loaded definitions outside
the searchable catalog, rejects zero and duplicate IDs across incoming and live
definitions, and publishes only after the complete batch succeeds. Rejected
objects remain alive through pointer remapping and the failed-load return so
partial world owners can unwind, then retire at the next load boundary. This
closes the path where a factory-reported failure still entered the live preset
catalog while preserving original pointer-token semantics.

Evidence: deterministic reconstruction passes for 475 ordered patches with
inventory SHA-256
`581a8099c872aedc0b1216bb4af91ef6686870373a66f2b5dd967f35a2fe7da5`;
staging consistency, mixed-case factory identity, debris inspection and
`git diff --check` pass. Source and staging evidence only; no build, test suite,
emulator, device, GitHub or GitHub Actions runner was used.

Next: continue remaining global-definition side-effect admission and original
campaign/Practice transition ownership.

Blocker: runtime validation remains paused; GitHub Actions runners are
prohibited.

# Shared defense-definition admission — 2026-10-05

Renegade Vita — v3.5 active
`[██████░░░░] 6/10 current evidence gates complete`

Completed: the original shared defense-definition loader now requires one
variables envelope and each of its eight writer-owned fields exactly once,
checks fixed 32-bit widths and armor-save-ID resolution, and publishes health,
shield, armor and score values only after the whole record succeeds. Its writer
also propagates stream failure. Original damage and armor systems remain the
owners.

Evidence: deterministic reconstruction passes for 474 ordered patches with
inventory SHA-256
`6fd304491ce385501ae8dc4f11ec9770d2070c601be9047ada372c5a17fe9df6`;
staging consistency, debris inspection and `git diff --check` pass. Source and
staging evidence only; no build, test suite, emulator, device, GitHub or GitHub
Actions runner was used.

Next: implement safe deferred publication for rejected definition-catalog
entries, preserving pointer-remap teardown ownership.

Blocker: runtime validation remains paused; GitHub Actions runners are
prohibited.

# Original audio definition and scene admission — 2026-10-05

Renegade Vita — v3.5 active
`[██████░░░░] 6/10 current evidence gates complete`

Completed: original audible-sound definitions now require their base and
variables envelopes and propagate stream status. Static/dynamic audio subsystem
writers and readers propagate `SoundScene` failures, reject duplicate scene
records, and defer logical-listener scale and background-music changes until a
complete dynamic audio record succeeds.

Evidence: deterministic reconstruction passes for 473 ordered patches with
inventory SHA-256
`61bd767d6eac6eab86249486c3c6141ff1ad2518b5fd6e0271285f3c4ac3860f`;
staging consistency, debris inspection and `git diff --check` pass. Source and
staging evidence only; no build, test suite, emulator, device, GitHub or GitHub
Actions runner was used.

Next: close rejected-definition catalog publication and remaining campaign and
Practice transition ownership.

Blocker: runtime validation remains paused; GitHub Actions runners are
prohibited.

# Translated-string database load admission — 2026-10-05

Renegade Vita — v3.5 active
`[██████░░░░] 6/10 current evidence gates complete`

Completed: the original `strings.tdb` loader now requires its variables,
objects and categories envelopes exactly once, propagates factory and stream
failures through translation objects, string twiddlers and categories, checks
required fixed-width fields and UTF-16 byte alignment, and removes partially
published tables after rejection. Original lookup, language selection and
retail database ownership remain unchanged.

Evidence: deterministic reconstruction passes for 472 ordered patches with
inventory SHA-256
`589cf12640d81bce136813dcdc4e2c15caf7796e75ee69697163ede864a1aa7c`;
staging consistency, mixed-case translated-header identity, debris inspection
and `git diff --check` pass. Source and staging evidence only; no build, test
suite, emulator, device, GitHub or GitHub Actions runner was used.

Next: continue the remaining original resource database and campaign/Practice
transition admission boundaries.

Blocker: runtime validation remains paused; GitHub Actions runners are
prohibited.

# Definition hierarchy and deterministic staging closure — 2026-10-05

Renegade Vita — v3.5 active
`[██████░░░░] 6/10 current evidence gates complete`

Completed: definition catalog admission now extends through 47 Combat
definition loaders, the complete WWPhys definition hierarchy, dialogue and
dialogue-option children, transition records and building-aggregate state
animation data. Failed child records are not published as valid definition
members. The staged mixed-case `PersistFactory.h` alias is refreshed from the
hardened lowercase template after all factory patches.

The full deterministic patch chain was reconstructed from pristine EA source.
During that reconstruction, stale zero-fuzz contexts in the chunk, save,
runtime-load and definition-load layers were regenerated against their exact
ordered predecessors; no patch was skipped and fuzz remains disabled in the
authoritative staging script.

Evidence: local reconstruction and inventory validation pass for 471 ordered
patches with registry SHA-256
`c6a42325bffba0941cd29d6b2e05608c772cf7c4934ab12836f8c1c1492efe19`;
`persistfactory.h` and `PersistFactory.h` are byte-identical, the staged tree
contains no `.orig` or `.rej` files, and `git diff --check` passes. This is
source and staging evidence only. No compiler, test suite, emulator, physical
device, GitHub operation or GitHub Actions runner was used.

Next: continue the remaining retail resource loaders, beginning with
TranslateDB, WW3D asset leaf loaders and WWAudio definition/dynamic-state
admission, then return to campaign and repeated-Practice lifecycle closure.

Blocker: runtime validation remains paused; GitHub Actions runners are
prohibited.

# Definition catalog admission handoff — 2026-10-05

Renegade Vita — v3.5 active
`[██████░░░░] 6/10 current evidence gates complete`

Completed: definition loading now returns the save/load transaction result.
The required base `objects.ddb` failure stops the Combat load thread before
animated-sound or level loading consumes a rejected catalog. Missing optional
level `.ddb` files remain optional, while malformed present overrides record a
required-load failure and skip that static-level load envelope.

Evidence: deterministic reconstruction passes for 468 ordered patches with
inventory SHA-256
`85a495e081ae7a2c44eef52de5ed1fac37d407f4cc2b9921c60b2a6f22e7bda6`;
staging consistency and `git diff --check` pass. Source and staging evidence
only; no build, test suite, emulator, device, GitHub or GitHub Actions runner
was used.

Next: continue the remaining definition classes outside WWPhys and ensure their
nested failures reach this catalog admission boundary.

Blocker: runtime validation remains paused; GitHub Actions runners are
prohibited.

# Derived WWPhys load-status closure — 2026-10-05

Renegade Vita — v3.5 active
`[██████░░░░] 6/10 current evidence gates complete`

Completed: runtime load failures now propagate through generic, motor, wheeled,
tracked and VTOL vehicles; Phys3 and human movement; projectiles; decoration,
render-object, timed and dynamic animated physics; accessible objects; lights;
and shakeable static objects. Parent physics and animation-manager failures now
reach the enclosing Combat load transaction instead of being replaced with an
unconditional success. No serialized fields, class ownership or post-load
ordering changed.

Evidence: deterministic reconstruction passes for 466 ordered patches with
inventory SHA-256
`97251596c2111b626f0bf57e22fb8af4e660ed5d068ebfaacef44b98b9e9373e`.
Source and staging evidence only; no build, test suite, emulator, device,
GitHub or GitHub Actions runner was used.

Next: continue the remaining definition/resource load-status audit and the
campaign/Practice completion failure paths.

Blocker: runtime validation remains paused; GitHub Actions runners are
prohibited.

# Foundational WWPhys load-status propagation — 2026-10-05

Renegade Vita — v3.5 active
`[██████░░░░] 6/10 current evidence gates complete`

Completed: base physical, dynamic, static, animated-static, moveable and
rigid-body restoration now propagates nested failures. Physical model records
reject a missing inner chunk, missing persistence factory or null render
product before model installation.

Evidence: deterministic reconstruction passes for 465 ordered patches with
inventory SHA-256
`39918eac42bf33a2bf27115a28f559e9158c421771468a43180b368464d2262f`;
staging consistency and `git diff --check` pass. This is source and staging
evidence only; no build, test, emulator, physical device, GitHub operation or
GitHub Actions runner was used.

Next: carry load status through vehicle, Phys3/human, projectile, decoration
and accessible-physics derived classes, then resume campaign and Practice
transition ownership.

Blocker: runtime validation remains paused; GitHub Actions runners are
prohibited.

# Boss load-status propagation — 2026-10-05

Renegade Vita — v3.5 active
`[██████░░░░] 6/10 current evidence gates complete`

Completed: Mendoza, Sakura and Raveshaw restoration now propagates parent,
state-machine, defense, reference, spline/path, pilot, stealth and effect
failures. Sakura releases its constructor-created path before restoring the
saved path, and Raveshaw checks its required Tiberium effect before use.

Evidence: deterministic reconstruction passes for 464 ordered patches with
inventory SHA-256
`322421111fec8d723ad1660369c824231d0f55e7d2b01dd66b1761a430b9bfa4`;
staging consistency and `git diff --check` pass. This is source and staging
evidence only; no build, test, emulator, physical device, GitHub operation or
GitHub Actions runner was used.

Next: propagate load status through WWPhys and audio-scene restoration, then
resume campaign and repeated-Practice transition ownership.

Blocker: runtime validation remains paused; GitHub Actions runners are
prohibited.

# Building and special-object load-status propagation — 2026-10-05

Renegade Vita — v3.5 active
`[██████░░░░] 6/10 current evidence gates complete`

Completed: building, power plant, communications center, refinery,
vehicle/soldier factory, airstrip, war factory and repair-bay restoration now
propagates parent failure. Powerup, C4, beacon, cinematic/special-effect, SAM,
damage/script-zone and transition objects now retain child and object-reference
load failures as well.

Evidence: deterministic reconstruction passes for 463 ordered patches with
inventory SHA-256
`d168eaea1cba4b4287bc79f32b6857c600333be4978750a5bf46be4e7edb39ec`;
staging consistency and `git diff --check` pass. This is source and staging
evidence only; no build, test, emulator, physical device, GitHub operation or
GitHub Actions runner was used.

Next: close boss restoration and WWPhys load inheritance, then resume campaign
and repeated-Practice transition ownership.

Blocker: runtime validation remains paused; GitHub Actions runners are
prohibited.

# Game-object load-status propagation — 2026-10-05

Renegade Vita — v3.5 active
`[██████░░░░] 6/10 current evidence gates complete`

Completed: damageable, physical, armed, smart, soldier and vehicle restoration
now propagates nested parent, defense, animation, weapon, control, action,
human-state, transition and reference failures. Required physical objects,
observers, animation/stealth controls, render factories and render products are
validated before use.

Evidence: deterministic reconstruction passes for 461 ordered patches with
inventory SHA-256
`46139b9f3af259374b5c7fc038fcd3a02ffe77dc450044d33c53d3c3d2990db5`;
staging consistency and `git diff --check` pass. This is source and staging
evidence only; no build, test, emulator, physical device, GitHub operation or
GitHub Actions runner was used.

Next: propagate load status through special game objects, buildings, bosses
and the WWPhys restoration hierarchy, then resume campaign and Practice
transition ownership.

Blocker: runtime validation remains paused; GitHub Actions runners are
prohibited.

# Action and weapon load-status admission — 2026-10-05

Renegade Vita — v3.5 active
`[██████░░░░] 6/10 current evidence gates complete`

Completed: AI action restoration now rejects failed move/attack/look
references, missing factories, null action-code products and missing or failed
parameters. Weapon bags reject malformed structure, failed weapon children and
invalid selected indices; weapon records reject unresolved weapon/ammo
definitions and failed owner/target references.

Evidence: deterministic reconstruction passes for 460 ordered patches with
inventory SHA-256
`8f5a4a916c30866388ded592a8661b89dc9131c79736b9a6cfe63e00c832ac60`;
staging consistency and `git diff --check` pass. This is source and staging
evidence only; no build, test, emulator, physical device, GitHub operation or
GitHub Actions runner was used.

Next: propagate child-load status through the game-object and physical-object
inheritance chains, then resume campaign and repeated-Practice transitions.

Blocker: runtime validation remains paused; GitHub Actions runners are
prohibited.

# World-state save-status closure — 2026-10-05

Renegade Vita — v3.5 active
`[██████░░░░] 6/10 current evidence gates complete`

Completed: combat camera/star state, cinematic fade interpolators, radar
markers, static pathfinding, action/waypath portals and sectors,
shakeable/light physics, and terrain material layers now propagate nested
writer failures. Required terrain material pointers and pass-list entries are
validated before use.

Evidence: deterministic reconstruction passes for 458 ordered patches with
inventory SHA-256
`941dc0bb52ab86735b1c552f352b99c4ed2793590358249e107274fe3edafd19`;
staging consistency and `git diff --check` pass. This is source and staging
evidence only; no build, test, emulator, physical device, GitHub operation or
GitHub Actions runner was used.

Next: classify the remaining unconditional-success writers, close genuine
compound-state gaps, then resume campaign and repeated-Practice transitions.

Blocker: runtime validation remains paused; GitHub Actions runners are
prohibited.

# Mission-manager and animation save-status closure — 2026-10-05

Renegade Vita — v3.5 active
`[██████░░░░] 6/10 current evidence gates complete`

Completed: animation channels, conversation/orator state, active conversation
participants, game-object lists, objectives, cover positions, persistent
observers and spawners now propagate nested writer failures. Pointer lists
reject null entries, and objective-target and last-spawn references are checked
before the save can be published.

Evidence: deterministic reconstruction passes for 457 ordered patches with
inventory SHA-256
`ba2ed537ca3c1b854e2503e3a12bf51de0f3528b2bae394535ff824a7760af35`;
staging consistency and `git diff --check` pass. This is source and staging
evidence only; no build, test, emulator, physical device, GitHub operation or
GitHub Actions runner was used.

Next: inspect remaining terrain/material, pathfinding, screen-effect and
manager writers, then resume campaign and repeated-Practice transitions.

Blocker: runtime validation remains paused; GitHub Actions runners are
prohibited.

# Audio-scene save-status closure — 2026-10-05

Renegade Vita — v3.5 active
`[██████░░░░] 6/10 current evidence gates complete`

Completed: base sound-scene objects, audible sounds, positional 3D sounds,
logical sounds and logical listeners now propagate their parent and writer
failures. This protects both restored audio state and logical AI-hearing
stimuli without changing the original records or playback ownership.

Evidence: deterministic reconstruction passes for 456 ordered patches with
inventory SHA-256
`5d4c4aec3984c0355ff645dc4fc0879d43e70adf93ea2e75d3a1cc88ec5d54e5`;
staging consistency and `git diff --check` pass. This is source and staging
evidence only; no build, test, emulator, physical device, GitHub operation or
GitHub Actions runner was used.

Next: inspect remaining compound writers and return to campaign and
repeated-Practice transition ownership.

Blocker: runtime validation remains paused; GitHub Actions runners are
prohibited.

# Moving-physics save-status closure — 2026-10-05

Renegade Vita — v3.5 active
`[██████░░░░] 6/10 current evidence gates complete`

Completed: nested save failure now propagates through moveable physics, rigid
bodies, generic/motor/wheeled/tracked/VTOL vehicles, motorcycles, Phys3 and
human movement, projectiles, decorations, render-object physics, timed
decorations and dynamic animated physics. Dynamic animation also checks its
animation-manager writer. Original chunk layout and simulation ownership are
unchanged.

Evidence: deterministic reconstruction passes for 455 ordered patches with
inventory SHA-256
`54340c2d311f1c58b9daf575d9a402e212e7bf56cafba016eb249f3cfa3925fb`;
staging consistency and `git diff --check` pass. This is source and staging
evidence only; no build, test, emulator, physical device, GitHub operation or
GitHub Actions runner was used.

Next: audit audio-scene compound writers and remaining specialized physics,
then resume campaign and repeated-Practice transition ownership.

Blocker: runtime validation remains paused; GitHub Actions runners are
prohibited.

# Base physical-object save-status closure — 2026-10-05

Renegade Vita — v3.5 active
`[██████░░░░] 6/10 current evidence gates complete`

Completed: the base physical, dynamic physical, static physical and animated
static physical save chain now propagates nested failures. A physical object
without its required render model is rejected safely, and the render-model
factory and animation-manager status reaches the atomic campaign-save owner.

Evidence: deterministic reconstruction passes for 454 ordered patches with
inventory SHA-256
`53b95cc7a4821ac49524bc27740318826441b60b32eaadcb17023aa42911576d`;
staging consistency and `git diff --check` pass. This is source and staging
evidence only; no build, test, emulator, physical device, GitHub operation or
GitHub Actions runner was used.

Next: continue specialized moving-physics and audio-scene compound writers,
then return to campaign and repeated-Practice transition ownership.

Blocker: runtime validation remains paused; GitHub Actions runners are
prohibited.

# Player and interactive-world save-status closure — 2026-10-05

Renegade Vita — v3.5 active
`[██████░░░░] 6/10 current evidence gates complete`

Completed: player records, accessible animated physics, doors, elevators,
elevator rider references and damageable static objects now propagate nested
serialization failures into the existing atomic campaign-save transaction.
The released chunk structure and original runtime ownership are unchanged.

Evidence: deterministic reconstruction passes for 453 ordered patches with
inventory SHA-256
`364568a49f614eae10f2ad518db81f03a59b77dfd42a0eef702b019ce392217d`;
staging consistency and `git diff --check` pass. This is source and staging
evidence only; no build, test, emulator, physical device, GitHub operation or
GitHub Actions runner was used.

Next: audit and close the deeper WWPhys compound-writer inheritance chain,
then resume campaign and repeated-Practice transition ownership.

Blocker: runtime validation remains paused; GitHub Actions runners are
prohibited.

# Mission combat and trigger save-status closure — 2026-10-05

Renegade Vita — v3.5 active
`[██████░░░░] 6/10 current evidence gates complete`

Completed: projectile, beacon, special-effects, SAM-site, damage-zone,
script-zone, transition and persistent soldier-observer writers now propagate
their nested save failures. Bullet and script-zone list serialization also
rejects null entries without dereferencing them. Existing save fields and
original gameplay ownership remain unchanged.

Evidence: deterministic reconstruction passes for 452 ordered patches with
inventory SHA-256
`35e0167bfb0fdda8a43fccc01f3254ac1fb275af9734fdb91caeb94db6438689`;
staging consistency and `git diff --check` pass, with no `.orig` or `.rej`
debris. This is source and staging evidence only; no build, test, emulator,
device, GitHub or GitHub Actions runner was used.

Next: continue the remaining campaign and repeated-Practice compound-state and
lifecycle audit, then validate the accumulated candidate when the testing hold
is lifted.

Blocker: runtime validation remains paused; GitHub Actions runners are
prohibited.

# Building and production save status — 2026-10-05

Renegade Vita — v3.5 active
`[█████░░░░░] 5/10 current evidence gates complete`

Completed: wired save failure propagation through the original building graph:
generic buildings, power and communications structures, refinery docking,
soldier and vehicle production, airstrip/war-factory delivery, repair bays and
animated building aggregates. Original chunk schemas and gameplay ownership
remain unchanged.

Evidence: deterministic reconstruction passes for 451 ordered patches with
inventory SHA-256
`273c20aae336637e543b2434ac51af6d2f3b054a07f80f2a53e782e088857638`;
staging consistency and `git diff --check` pass. Source and staging evidence
only; no build, test, emulator, device, GitHub or GitHub Actions runner was
used.

Next: inspect projectile/explosion and specialized mission-object persistence,
then return to multiplayer frontend capability closure.

Blocker: runtime validation remains paused; GitHub Actions runners are
prohibited.

# Specialized gameplay-object save status — 2026-10-05

Renegade Vita — v3.5 active
`[█████░░░░░] 5/10 current evidence gates complete`

Completed: closed the remaining common persistent branches beneath the game
object factory. Simple objects, powerups and optional weapon bags, C4 owner and
attachment references, and cinematic actors now propagate nested write failure
without changing their released chunk layout or runtime ownership.

Evidence: deterministic reconstruction passes for 450 ordered patches with
inventory SHA-256
`5018721f97b1b2a7193f3afc26e0fd2785c0ca9d77593a52b5924db2d94eec13`;
staging consistency and `git diff --check` pass. Source and staging evidence
only; no build, test, emulator, device, GitHub or GitHub Actions runner was
used.

Next: inspect specialized building/projectile records and continue multiplayer
frontend capability closure.

Blocker: runtime validation remains paused; GitHub Actions runners are
prohibited.

# Persistent gameplay-object save status — 2026-10-05

Renegade Vita — v3.5 active
`[█████░░░░░] 5/10 current evidence gates complete`

Completed: extended the shared save transaction through the original
game-object inheritance chain. Base, damageable, physical, armed, smart,
soldier and vehicle records now carry nested animation, reference, defense,
weapon, control, AI action, stealth, human-state and transition failures to the
persist factory. The original serialized format and vehicle transition rebuild
ordering are unchanged.

Evidence: deterministic reconstruction passes for 449 ordered patches with
inventory SHA-256
`faff68450150c5d769a557cc1174d18d02f879b8d381c4851bbaf1d45f29dd1f`;
staging consistency and `git diff --check` pass. Source and staging evidence
only; no build, test, emulator, device, GitHub or GitHub Actions runner was
used.

Next: close the simple/powerup/C4/cinematic branches and inspect the remaining
specialized campaign and multiplayer gameplay records.

Blocker: runtime validation remains paused; GitHub Actions runners are
prohibited.

# Gameplay save graph status propagation — 2026-10-05

Renegade Vita — v3.5 active
`[█████░░░░░] 5/10 current evidence gates complete`

Completed: inspected multiplayer exit/recovery ownership and found its current
original-owner teardown ordering coherent. Closed a demonstrated save-graph
gap instead: mission script timers, object references, AI action targets and
parameters, weapons, and weapon bags now propagate nested or structural write
failure into the shared chunk transaction. Null timer and weapon entries reject
the save rather than crashing or disappearing from a published checkpoint.

Evidence: deterministic reconstruction passes for 448 ordered patches with
inventory SHA-256
`cb0320ed2a57b7e10fbbd3b2e25a9198d8d3d3f5dd0da610a01d5d4ca82707e7`;
staging consistency passes. Source and staging evidence only; no build, test,
emulator, device, GitHub or GitHub Actions runner was used.

Next: continue the gameplay-object save hierarchy and multiplayer frontend
capability closure without changing original engine ownership.

Blocker: runtime validation remains paused; GitHub Actions runners are
prohibited.

# Campaign intermission state-write status — 2026-10-05

Renegade Vita — v3.5 active
`[█████░░░░░] 5/10 current evidence gates complete`

Completed: traced mission success through the original score, movie, next-level
and final-menu owners. `CampaignManager::Save` now reports the sticky chunk
writer result, allowing the existing native intermission recovery to reject a
partial RAM handoff instead of treating any nonempty buffer as valid campaign
state. Campaign order and lifecycle remain owned by the original manager.

Evidence: source inspection plus deterministic reconstruction of 447 ordered
patches with inventory SHA-256
`948dd304a5c9c7908fdfd6a997b2e8e3d3d4ca7b2fee37ce1cda11b50a617ba7`;
staging consistency and `git diff --check` pass. No build, test, emulator,
device, GitHub or GitHub Actions runner was used.

Next: continue multiplayer exit/recovery ownership and remaining compound save
writers.

Blocker: runtime validation remains paused; GitHub Actions runners are
prohibited.

# Unresolved remaps and script-timer records — 2026-10-05

Renegade Vita — v3.5 active
`[█████░░░░░] 5/10 current evidence gates complete`

Completed: the shared remapper now rejects unresolved non-null serialized
tokens before post-load behavior, while preserving serialized null and explicit
old-token-to-null mappings. Ref-counted remaps do not dereference intentional
null replacements. Observer and custom script timers now require their released
variables root and all three exact fields, reject duplicate or unknown state,
and permit at most one optional custom sender reference.

Evidence: deterministic reconstruction passes for 429 ordered patches with
inventory SHA-256
`85a703ffe175f625a2e1e39a5d2dba97dd77ea8c320f3e675c1b8cced9c5be25`;
`git diff --check` passes and no staging reject/backup debris exists. Source and
staging evidence only; no build, test, emulator, device, GitHub or GitHub
Actions runner was used.

Next: add explicit generic persist-factory transaction ownership, then make
`ScriptableGameObj` propagate timer/reference failures and publish remap and
post-load registrations only after complete admission.

Blocker: runtime validation remains paused; GitHub Actions runners are
prohibited.

# Exact objective field admission — 2026-10-05

Renegade Vita — v3.5 active
`[█████░░░░░] 5/10 current evidence gates complete`

Completed: the original objective loader now admits an objective only when all
13 fields emitted by its writer occur exactly once with their original widths.
Sound and HUD POG names must be bounded, NUL-terminated microchunks. The two
released age IDs remain separate required fields, and optional object-reference
ownership still stays alive until outer rejected-load callback teardown.

Evidence: deterministic reconstruction passes for 424 ordered patches with
inventory SHA-256
`138809d07072d1e6580870e94dd0d1044866b1720d9927c11313d7c56e1bc773`;
`git diff --check` passes and no staging reject/backup debris exists. Source and
staging evidence only; no build, test, emulator, device, GitHub or GitHub
Actions runner was used.

Next: integrate the parallel campaign, Practice cycle and remaining save/runtime
audits, then close the next coherent original-engine boundary.

Blocker: runtime validation remains paused; GitHub Actions runners are
prohibited.

# Conversation object admission and current deterministic state — 2026-10-05

Renegade Vita — v3.5 active
`[█████░░░░░] 5/10 current evidence gates complete`

Completed: conversation-category loading now checks each original object's
load result, requires the restored category to match its enclosing category and
rejects out-of-range category indices before indexing the live manager array.
Failed active conversations are released rather than published. Structural
chunk-reader errors propagate through the manager's existing rejected-load and
post-load quarantine path.

The current source also restores released Practice map-cycle semantics: a
single configured map repeats indefinitely, while configured later entries
rotate and wrap through original `cGameData`. Same-iteration transition checks
prevent stale gameplay work after original intermission teardown requests.

Evidence: deterministic reconstruction and patch inventory verification pass
for 423 ordered patches; inventory SHA-256 is
`78c21c516f1db9a5d6e978c63c5ea7b01f0d4ee2a9687f68676dde277bfc3731`.
No compile, test, emulator, physical device, GitHub operation or GitHub Actions
runner was used.

Additional closure: the required dynamic-physics owner now propagates checked
results from PhysicsConstants and PathMgr. Constants require all seven
exact-width fields once before global publication. Every PathSolve requires its
complete writer envelope and registers post-load work only after admission.
Rejected paths are released before publication; previously admitted paths stay
alive for outer callback discard and teardown. Original post-load initialization
and path solving remain unchanged.

ScriptManager now admits only complete entry headers with bounded terminated
strings, exact 32-bit disk tokens and observer IDs, and at most one correctly
positioned data child. Pointer publication and owner remapping occur only after
the entry passes. The released missing-script null remap remains nonfatal;
malformed created instances are detached from the active list and destroyed.

Writer-side closure: all fixed and variadic save subsystems contribute to one
transaction result. A false serializer result reaches the native file's narrow
write-abort method before close, so the `.pending` sibling is deleted rather
than replacing the previous valid file. Quicksave/manual-save status now
requires logical serialization and physical close/rename success.

Save preflight now shares the real Vita loader's level-info parser, including
bounded terminated strings, exact mission-ID width and `.LSD` validation. The
load menu and development resolver require exactly one ordered `LEVEL_INFO`
and one `LEVEL_DATA`, so incomplete or reordered envelopes are not presented as
usable saves.

Radar, objective and spawner managers now require manager state and propagate
child failure. Radar marker fields are exact-width/exact-once. Pointer-bearing
objective and spawner instances stay alive for outer callback discard and
teardown rather than being deleted under queued remaps. Spawners also require
parent/variables, a resolved retail definition and balanced script lists.

GameObjObserver state requires its exact NextID value. WeaponView requires its
variables and enabled state and reads the optional hands object as a 32-bit
disk token. Bullets require all eight exact fields, a valid ammo definition and
projectile token; only admitted bullets register post-load work, and their
constructor placeholder projectile is released before token installation.

Persistent GameObjObserver loading now requires its one released root, rejects
unknown factories, propagates null factory results and rejects trailing roots.
Original manager ownership is retained for rejected-load teardown.

HUD now requires and conditionally publishes its exact enabled value. All five
screen-fade children are required once and each requires value, target and rate.
Dynamic background and weather require one released dynamic root and propagate
structural reader failure.

Cover entries now require one variables root, exact transform/crouch/in-use and
32-bit remap-token fields, and exact repeated attack-position widths. Only an
admitted entry registers its pointer mapping or enters the live collection.

CombatManager now requires star/variables state, rejects duplicate camera or
state children, validates bounded terminated script names and enforces the
writer's conditional first-load versus running-game field masks. Globals and
cheat-history side effects publish only after complete admission.

Next: tighten the remaining objective/spawner and background/weather inner
field masks, then continue non-Combat player-save subsystem audit.

Blocker: runtime validation remains intentionally paused; GitHub Actions
runners are prohibited for this work.

# Structural chunk admission — 2026-10-05

Renegade Vita — v3.5 active
`[█████░░░░░] 5/10 current evidence gates complete`

Completed: the shared original chunk reader now records structural errors for
truncated headers/payloads, child boundaries outside their parent or file,
invalid nesting and failed reads/seeks while still treating exact exhaustion as
normal loop termination. SaveLoad and the player-save envelope propagate this
sticky error into the existing cleanup path. Typed vector and quaternion reads
now use serialized object sizes instead of pointer sizes. Map state additionally
requires all six exact-width variables before registering post-load work.

Evidence: deterministic reconstruction of 401 ordered patches passed with
inventory SHA-256
`790a0bb5192e330026a1e81bc13d713f6a0b4a51e5cdd616037b9248a20ed84d`.
This remains source/staging evidence. No build, compile, test, emulator,
physical device, GitHub operation or GitHub Actions runner was used.

Next: propagate checked results through pointer-bearing physics, game-object
and script inner loaders, then continue remaining full-game ownership closure.

Blocker: runtime validation remains intentionally paused; GitHub Actions
runners are prohibited for this work.

# Campaign save envelope and Practice transition ownership — 2026-10-05

Renegade Vita — v3.5 active
`[█████░░░░░] 5/10 current evidence gates complete`

Completed: player-save metadata is now validated in temporary storage before
definition/static-world loading, with one ordered info/data envelope. Campaign
and God fields require exact widths and occurrence counts; Vita rejects terminal
God snapshots that cannot reconstruct their original death-versus-failure UI.
Campaign handoff failure can no longer report PASS and recovers to the original
main menu only after strong session cleanup. Practice again preserves the
released configured map cycle rather than clearing entries above slot zero.
Exit/restart requests raised by the pause menu or simulation now return directly
to the existing loop-head transition owner before stale-world inspection or
rendering.

Evidence: three independent read-only 5.6 Sol audits plus coordinator source
inspection; deterministic reconstruction of 398 ordered patches passed with
inventory SHA-256
`1fcf46ec07f56729403d2602740e21b67de3eec7152635959a73ab2ed91043c7`.
`git diff --check` and staging debris inspection pass. No build, compile, test,
emulator, physical device, GitHub operation or GitHub Actions runner was used.

Next: harden the structural chunk reader and the deepest pointer-bearing game
object/script/physics loaders, then continue campaign and repeated-round source
closure.

Blocker: runtime validation remains intentionally paused; GitHub Actions
runners are prohibited for this work.

# Rejected-load post-load quarantine — 2026-10-05

Renegade Vita — v3.5 active
`[█████░░░░░] 5/10 current evidence gates complete`

Completed: a rejected save or level load can no longer run `On_Post_Load` over
partial state. The generic loader still resolves pointer tokens before cleanup,
then discards callback registrations without invoking them. Original Combat
level loading now checks the retained required-load failure before its global
post-load pass and discards callbacks for failures detected outside the generic
subsystem call.

Evidence: deterministic reconstruction of 396 ordered patches passed with
inventory SHA-256
`5c754c9324965fbf60f5a57cec9057ac3f637c1cb56ec307e1a68fc1bfb63e49`.
This is source and staging evidence only. No build, compile, test, emulator,
physical device, GitHub operation or GitHub Actions runner was used.

Next: integrate the independent campaign, Practice and save-chain source audits
and close the next demonstrated original-owner gap.

Blocker: runtime validation remains intentionally paused; GitHub Actions
runners are prohibited for this work.

# Required manager child state — 2026-10-05

Renegade Vita — v3.5 active
`[█████░░░░░] 5/10 current evidence gates complete`

Completed: closed the remaining demonstrated internal gaps beneath the required
dynamic-save owners. Conversation state now requires manager variables and one
current category or its released legacy representation. Encyclopedia state
requires every fixed type vector and rejects excess vectors before array access.
Map state requires its variables and correctly sized shroud. Dynamic audio
preserves its conditional empty-writer format while requiring the variables and
scene children to appear as a pair and rejecting duplicates.

Evidence: source inspection and deterministic reconstruction of 394 ordered
patches passed; inventory SHA-256 is
`37bdf1d2304c20239b0c1b9ed2e1cefe74f8e79301d800b0407a960295919683`.
No build, compile, test, emulator, physical device, GitHub operation or GitHub
Actions runner was used.

Next: continue source-only campaign and Practice completion closure at the next
original ownership boundary.

Blocker: runtime validation remains intentionally paused; GitHub Actions
runners are prohibited for this work.

# Required Combat and physics child state — 2026-10-05

Renegade Vita — v3.5 active
`[█████░░░░░] 5/10 current evidence gates complete`

Completed: dynamic player-save admission now validates the complete fixed
Combat child set written by the original owner. All 15 children must occur
exactly once and every boolean child-loader failure propagates. Dynamic physics
requires exactly one scene, constants and PathMgr child. Both post-load
callbacks are registered only after successful admission, so a partial world
cannot proceed into their post-load work.

Evidence: source inspection, 392-patch deterministic staging, patch-inventory
SHA-256
`3fbd0377410e0a67cc5c28a2dac4fee8c3cb9320beac2e4ef108343bc772ea82`,
reject/original-debris inspection and `git diff --check` only. No build,
compile, test, emulator, physical device, GitHub operation or GitHub Actions
runner was used.

Next: inspect the required conversation, encyclopedia, dynamic-audio and map
owners for writer/load symmetry and close only demonstrated partial-load gaps.

Blocker: runtime validation remains intentionally paused; GitHub Actions
runners are prohibited for this work.

# Complete fixed dynamic-save subsystem admission — 2026-10-05

Renegade Vita — v3.5 active
`[█████░░░░░] 5/10 current evidence gates complete`

Completed: aligned required player-save admission with the exact fixed
subsystem sequence emitted by original `SaveGameManager::Save_Game`. Combat,
level conversations, dynamic physics, encyclopedia, dynamic audio, map state
and Commando state must each occur exactly once. The rule is active only for
dynamic player saves; static level/resource loads preserve their permissive
format behavior. Static audio was inspected and remains outside this required
set.

Evidence: deterministic zero-fuzz staging passed for 390 ordered patches;
inventory SHA-256 is
`ad6306026aaaf0020b042858ed994583817e0280039d52fbda68d7555742c794`.
Patch inventory verification, staging debris inspection and `git diff --check`
passed. No compile, test, emulator, physical device, GitHub operation or GitHub
Actions runner was used.

Next: validate the required internal chunks of Combat and dynamic physics so a
present but empty subsystem cannot pass the new outer admission gate.

Blocker: runtime validation remains intentionally paused.

# Required per-player save record — 2026-10-05

Renegade Vita — v3.5 active
`[█████░░░░░] 5/10 current evidence gates complete`

Completed: closed required-save admission at the individual original `cPlayer`
record. Each present player requires one PlayerData parent, one variables
container, and one each of the released ID, name, kills, deaths, team and
pointer-remap fields. PlayerData requires its variables container while keeping
weapon-stat chunks optional and repeatable. Invalid players are deleted from
the constructor-registered manager list, and their old pointers are never
published to the global remapper.

Evidence: deterministic zero-fuzz staging passed for 387 ordered patches;
inventory SHA-256 is
`ed000babdd594f362fb39b3b07d632813b23105d51a5f0baa381f28aac9694a3`.
Patch inventory verification, staging debris inspection and `git diff --check`
passed. No compile, test, emulator, physical device, GitHub operation or GitHub
Actions runner was used.

Next: continue save-owner inspection below world/object persistence, then
return to LAN session continuation and renderer/resource lifecycle gaps.

Blocker: runtime validation remains intentionally paused.

# Required nested Network/player save state — 2026-10-05

Renegade Vita — v3.5 active
`[█████░░░░░] 5/10 current evidence gates complete`

Completed: extended strict player-save admission through the original Commando
Network child. `cNetwork::Load` now requires exactly one PlayerManager child and
propagates its load result. `cPlayerManager::Load` requires exactly one
PlayerList container and rejects duplicate containers without constructing the
duplicate contents. Empty released player lists remain valid; no synthetic
player or disk-format change was introduced.

Evidence: deterministic zero-fuzz staging passed for 385 ordered patches;
inventory SHA-256 is
`3df70b6de9dfe3de69b445c771eb118021152b493c58eb768526c8291bcf786f`.
Patch inventory verification, staging debris inspection and `git diff --check`
passed. No compile, test, emulator, physical device, GitHub operation or GitHub
Actions runner was used.

Next: inspect the remaining per-player required state and preserve compatibility
with released empty multiplayer player lists while rejecting partial mission
player records before they can publish pointer remaps.

Blocker: runtime validation remains intentionally paused.

# Deferred Tutorial and Practice continuation — 2026-10-05

Renegade Vita — v3.5 active
`[█████░░░░░] 5/10 current evidence gates complete`

Completed: an unmarked Tutorial or Practice selection made from campaign
intermission is now retained as bounded process-local source/classification
data. After the completed world tears down, the outer lifecycle enters a fresh
frontend generation, restores the original SP or Skirmish initializer and
latches the selected source automatically. World, player and gameplay objects
are never retained. LAN and remote-client selections still return to their
original menu because they require live network/session ownership beyond a map
token.

Evidence: source inspection and `git diff --check` only. The existing 384-patch
deterministic staging receipt remains valid with SHA-256
`324290a8d84262418d830a10dae93d9bf8a3646e773fa063ecdbb03b538b68d1`;
this unit changes only platform lifecycle sources. No compile, test, emulator,
physical device, GitHub operation or GitHub Actions runner was used.

Next: audit the original LAN session continuation and campaign end-menu
teardown for state that must remain owned within one session instead of being
represented as a deferred source.

Blocker: runtime validation remains intentionally paused.

# Campaign level-start provenance — 2026-10-05

Renegade Vita — v3.5 active
`[█████░░░░░] 5/10 current evidence gates complete`

Completed: the original `CampaignManager::Continue` Level directive now marks
its immediately following `GameInitMgrClass::Start_Game` request as
campaign-owned. The one-shot process-local provenance reaches the shared
frontend latch and is required before the intermission owner serializes
campaign state. Load/replay requests retain their existing route. Tutorial,
Practice, LAN and other unmarked starts now request clean return to the
appropriate original menu instead of being misclassified as campaign
advancement or a campaign handoff failure.

Evidence: deterministic zero-fuzz staging passed for 384 ordered patches;
inventory SHA-256 is
`324290a8d84262418d830a10dae93d9bf8a3646e773fa063ecdbb03b538b68d1`.
Patch inventory verification, staging debris inspection and `git diff --check`
passed. No compile, test, emulator, physical device, GitHub operation or GitHub
Actions runner was used.

Next: retain the complete non-campaign frontend selection across clean session
teardown so Tutorial and Practice launch without requiring a second selection;
LAN remains owned by its original list/session initialization boundary.

Blocker: runtime validation remains intentionally paused.

# Required player-save state admission — 2026-10-05

Renegade Vita — v3.5 active
`[█████░░░░░] 5/10 current evidence gates complete`

Completed: added an opt-in required-subsystem contract to the original generic
save/load framework and enabled it only for dynamic player-save loading.
Commando state is required exactly once, and its Network, God and Campaign
children must each occur exactly once. God state loads into temporary storage,
requires one state value in the released enum range and publishes only after
validation. Partial or duplicate owner state now reaches the existing dynamic
load-failure unwind instead of silently continuing with default or stale
campaign state. Static level/resource loads retain permissive compatibility.

Evidence: deterministic zero-fuzz staging passed for 383 ordered patches;
inventory SHA-256 is
`dba77fc75046c77e39739cdc23a969de4cb10ac4031f9505175c3bf69e48a77f`.
Patch inventory verification, staging debris inspection and `git diff --check`
passed. No compile, test, emulator, physical device, GitHub operation or GitHub
Actions runner was used.

Next: distinguish campaign-authored frontend starts from Tutorial, Practice and
LAN starts so only genuine campaign level transitions serialize campaign
handoff state.

Blocker: runtime validation remains intentionally paused.

# Deterministic patch integrity and replacement-world evidence — 2026-10-05

Renegade Vita — v3.5 active
`[█████░░░░░] 5/10 current evidence gates complete`

Completed: added unified-diff hunk-size validation to the authoritative patch
inventory and repaired malformed historical declarations. This exposed and
fixed a silently truncated closing brace in `CampaignManager::Is_Catalog_Ready`.
All 380 ordered patches now pass strict inventory validation and zero-fuzz
staging, with no reject or backup debris. Practice/LAN replacement-world
admission now compares renderer-counter deltas from a post-load snapshot, so
old geometry cannot admit a blank new world and old rejection telemetry cannot
invalidate a clean new generation.

Evidence: deterministic staging passed; inventory SHA-256 is
`bb28865454add2ece10cd6ba770c3fb5c1a066f1a03088f1b096911e7c696442`.
The later per-generation delta edit has source inspection and `git diff` scope
only. No build, test, emulator, physical device, GitHub operation or GitHub
Actions runner was used.

Next: close required campaign/God save-chunk admission, then restage the new
patch and continue campaign end-menu origin classification.

Blocker: runtime validation remains intentionally paused.

# Practice one-map cycle ownership — 2026-10-05

Renegade Vita — v3.5 active
`[█████░░░░░] 5/10 current evidence gates complete`

Superseded correction: a deeper caller audit established that the released
Practice path overwrites only map-cycle slot zero and retains configured higher
slots. The native route now matches it. A one-entry configuration repeats the
same map indefinitely; a longer configured cycle rotates and wraps under the
original `Rotate_Map` and `DoMapsLoop` owners. The earlier claim that both
paths clear higher entries was inaccurate.

Evidence: deterministic zero-fuzz staging passed with 380 ordered patches;
inventory SHA-256 is
`f4bc0b0ff56c935b0caabbd124c0ec15a07d996df265763363af6e263f85aaa3`.
No build, test, emulator, physical device, GitHub operation or GitHub Actions
runner was used.

Next: consume the parallel campaign/save/Practice source audits and close the
next highest-impact original-owner boundary.

Blocker: runtime validation remains intentionally paused.

# Multiplayer information input closure — 2026-10-05

Renegade Vita — v3.5 active
`[█████░░░░░] 5/10 current evidence gates complete`

Completed: connected the original held team, battle and server information
functions to non-conflicting Vita multiplayer chords through unused logical
F7–F9 keys. Multiplayer chat, radio and information chords now suppress their
ordinary gameplay button effects while active. Campaign quicksave and camera
toggle ownership remain unchanged.

Evidence: source inspection and `git diff --check` only. No build, test,
emulator, physical device, GitHub operation or GitHub Actions runner was used.

Next: inspect the next source-level single-player and repeated Practice-round
completion boundary.

Blocker: runtime validation remains intentionally paused.

# Original multiplayer information presenters — 2026-10-05

Renegade Vita — v3.5 active
`[█████░░░░░] 5/10 current evidence gates complete`

Completed: selected the original team, battle and server information dialogs,
added canonical WWUI resources 240/242/249 with strict direct and array-indexed
control validation, and restored their released input actions through a shared
native `CombatGameModeClass` owner. Removed only unused WOL includes around the
already-disabled clan-label branch and supplied the missing standard C++ type on
the two battle-dialog constants.

Evidence: all 379 ordered patches stage successfully; patch inventory SHA-256
is `32e9bf5103d537643a04afc3989ab56743946521eb20dc566816f687171cef55`.
`git diff --check` and staging identity verification pass. This is source and
deterministic-staging evidence only; no build, test suite, emulator, physical
device, GitHub operation or GitHub Actions runner was used.

Next: continue original multiplayer help/action bindings and repeated-session
ownership, then campaign progression closure.

Blocker: runtime validation remains intentionally paused.

# Original C&C reference dialog closure — 2026-10-05

Renegade Vita — v3.5 active
`[█████░░░░░] 5/10 current evidence gates complete`

Completed: selected `CnCReferenceMenuClass` and `cSuicideEvent`, added canonical
dialog 245 to generated multiplayer WWUI resources, and made resource generation
require every control the dialog initializer dereferences. The dialog's Main
Menu action now queues original `GameInitMgr` exit for the native between-frame
teardown envelope; it no longer destroys the live world inside a WWUI callback.

Evidence: all 377 ordered patches stage successfully; patch inventory SHA-256
is `7fc4431ea17ca94e6914afd2525b9b44d671954026202564a057a7b7e2724581`.
`git diff --check` and staging identity verification pass. This is source and
deterministic-staging evidence only; no build, test suite, emulator, physical
device, GitHub operation or GitHub Actions runner was used.

Next: close the remaining original multiplayer information/help presenter graph
and continue repeated-round and campaign progression ownership.

Blocker: runtime validation remains intentionally paused.

# Native render-target clear ownership — 2026-10-05

Renegade Vita — v3.5 active
`[█████░░░░░] 5/10 current evidence gates complete`

Completed: carried the original WW3D color/depth clear requests through the
native renderer rather than clearing both attachments unconditionally. This
applies equally to the default framebuffer and the newly restored projector
render-target route, while original scene and projector code retains pass
ownership. Repaired the affected zero-fuzz hunk metadata and refreshed each
anchored `ww3d.cpp` source identity in the deterministic staging pipeline.

Evidence: all 376 ordered patches staged successfully; patch inventory SHA-256
is `9e686c975709f84be5049a4d7aae4879d739d675a50fcbd683635c7937c760c9`.
`git diff --check` and the staging identity check passed. This is source and
deterministic-staging evidence only; no build, test suite, emulator, physical
device, GitHub operation or GitHub Actions runner was used.

Next: continue source-level campaign and skirmish completion closure, including
repeated round ownership and abnormal render-target teardown.

Blocker: runtime validation remains intentionally paused.

# Native render-target shutdown ownership — 2026-10-05

Renegade Vita — v3.5 active
`[█████░░░░░] 5/10 current evidence gates complete`

Completed: moved the active DX8-shaped render-target references out of
function-local storage and added an explicit renderer-shutdown release route.
Logical WW3D teardown now restores the default framebuffer, releases the
retained surface and texture, and clears render-to-texture state. Cleanup still
releases ownership if the native default-target bind itself reports failure,
preventing a later frontend/gameplay session from inheriting the interrupted
projector pass.

Evidence: source inspection and `git diff --check` only. The previously staged
376-patch inventory remains unchanged because this boundary is maintained in
direct platform source. No build, test suite, emulator, physical device,
GitHub operation or GitHub Actions runner was used.

Next: continue original Practice/campaign repeated-session ownership and close
the next source-provable lifecycle gap.

Blocker: runtime validation remains intentionally paused.

# Original multiplayer pause-menu ownership — 2026-10-05

Renegade Vita — v3.5 active
`[█████░░░░░] 5/10 current evidence gates complete`

Completed: removed the native Direct-IP Start-to-disconnect shortcut and the
single-player EVA routing that affected Practice/LAN. The shared original menu
pump now follows released `Combat_To_Menu` semantics: missions suspend Combat
for EVA, while multiplayer leaves Combat active, continues `cNetwork::Update`,
and opens `LOC_CNC_REFERENCE` over the live match.

Evidence: source inspection and `git diff --check` only. No build, test suite,
emulator, physical device, GitHub operation or GitHub Actions runner was used.

Next: continue multiplayer/Practice dialog actions and repeated-round/session
ownership, then campaign progression boundaries.

Blocker: runtime validation remains intentionally paused.

# Native projector render-target source route — 2026-10-05

Renegade Vita — v3.5 active
`[█████░░░░░] 5/10 current evidence gates complete`

Completed: implemented the audited render-target source boundary. A native
render-target texture now owns its VitaGL framebuffer and depth renderbuffer;
partial allocation and final release unwind in reverse order. Original
power-of-two target creation returns a `TextureClass`, level-zero surface binds
are owner-validated, null binding restores the default framebuffer and logical
viewport, and resolution queries distinguish offscreen from display targets.
Texture/render state caches are invalidated across direct framebuffer changes.
The active binder now retains the raw owning texture as well as its surface,
preventing FBO deletion while bound. Render-target locks and `CopyRects` read
the GPU image back into the declared DX8 surface layout with the required row
flip, preserving the original static-shadow capability test instead of forcing
it to pass.

Evidence: source inspection, local diff-format checks and deterministic patch
inventory only. No compilation, test, emulator, physical device, GitHub
operation or GitHub Actions runner ran. Generated projector pixels and cleanup
remain unaccepted.

Next: inspect clear/orientation and repeated target reuse semantics, then obtain
ARM and physical evidence when validation is permitted.

Blocker: runtime validation remains intentionally paused.

# Native render-target ownership audit — 2026-10-05

Renegade Vita — v3.5 active
`[█████░░░░░] 5/10 current evidence gates complete`

Completed: traced original projector target allocation/binding/restoration to
the three current Vita gaps: null creation, rejecting bind stubs and absent
framebuffer/depth ownership in the DX8-shaped texture. The adjacent
`d3dvita-demo` also defers non-default render targets, so it supplies no proven
implementation. Recorded the required allocation, reverse-order cleanup,
surface-owner validation, viewport/cache restoration and evidence gates in
`NATIVE_RENDER_TARGET_BOUNDARY.md`.

Evidence: local source, installed vitaGL header and adjacent-tree inspection
only. No build, test, emulator, physical device, GitHub operation or GitHub
Actions runner ran.

Next: implement the texture-owned FBO/depth lifetime as one coherent boundary
when compile validation is permitted; continue other source-owned game closure
without claiming generated shadows meanwhile.

Blocker: runtime validation remains intentionally paused.

# Original projector enablement ownership — 2026-10-05

Renegade Vita — v3.5 active
`[█████░░░░░] 5/10 current evidence gates complete`

Completed: removed the full-port gameplay boundary's unconditional suppression
of original static and dynamic projector lists and forced no-shadow mode.
Original scene/system settings again own projector enablement, so authored
projectors with existing textures can enter the retained material-pass path.
Render-target allocation remains explicitly unsupported and generated shadows
are not claimed.

Evidence: source inspection and local diff validation only. No build, test,
emulator, physical device, GitHub operation or GitHub Actions runner ran.

Next: close renderer state restoration around retained projector/material-pass
draws, then design the missing native render-target owner.

Blocker: runtime validation remains intentionally paused.

# Audio stream file-I/O lock split — 2026-10-05

Renegade Vita — v3.5 active
`[█████░░░░░] 5/10 current evidence gates complete`

Completed: `AIL_open_stream_by_sample` now snapshots the original Miles file
callbacks and detaches the pooled sample under the provider mutex, then opens,
sizes, allocates, reads and decodes the stream image without holding the mixer
deadline lock. A detached prepared source owns MPEG decoder construction or
decoded PCM until the provider lock is reacquired. Error/byte accounting,
shared-cache selection and mutation, and the final sample publication remain
serialized. This removes filesystem and whole-track preparation latency from
the interval that makes the native output thread submit zero-filled starvation
buffers. Streams remain whole-image bounded rather than incrementally decoded;
native deadline and memory behavior remain unverified.

Evidence: local source inspection and diff-format validation only. No build,
test, emulator, physical device, GitHub operation or GitHub Actions runner ran.

Next: retain preparation-generation safety if stream opens become concurrent,
then continue missing native material-pass ownership.

Blocker: runtime validation remains intentionally paused.

# Campaign/Practice handoff closure — 2026-10-05

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Completed: restored the original post-load Bio-event path for campaign,
Practice, LAN-host and LAN-client player creation; strengthened reciprocal
player/star/control-owner admission; and reason-coded missing identities back
through clean main/LAN menu recovery. Campaign next-level handoff failures now
return to the original menu after owned teardown instead of silently ending the
title. Overlong consumed Start_Game requests publish a rejection edge rather
than hanging the frontend pump. Vita audio grace windows retain their released
elapsed durations while yielding between service calls.
Evidence: source inspection, deterministic patch integration and `git diff
--check` only. No staging, build, test, emulator, device, GitHub Actions,
commit or push operation ran.
Next: close forced score-dialog teardown advancement, campaign autosave
abandonment and per-movie skip-edge lifetime; continue the remote round-cycle
and arbitrary LAN map compatibility audit.
Blocker: runtime validation remains intentionally paused.

# Campaign cinematic camera teardown — 2026-10-05

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Completed: released any level-owned cinematic camera host at the start of
`CombatManager::Unload_Level`, before original game-object destruction and W3D
asset release. The persistent main camera previously could retain a finale
render object and cinematic-freeze state when an independent mission-success
timer beat the authored `Control_Camera, -1` command. Mission 01 contains that
reachable ordering. The fix uses the original camera setter and preserves all
scripted timing and mission ownership. A deterministic source-staging patch is
wired after the selected Vita control-profile patch.
Evidence: source inspection and local deterministic edits only. No staging,
compile, test, emulator, device, GitHub Actions, commit or push operation ran.
Next: complete the remaining campaign intermission and Practice round-transition
source audits, then validate only when the hold is lifted.
Blocker: runtime validation remains intentionally paused.

# Campaign intermission input edge — 2026-10-05

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Completed: the native mission-success handoff now samples current input and
primes the established WWUI edge tracker before original
`CampaignManager::Continue` creates the score/movie presentation. Held gameplay
input can no longer be introduced to that presentation as a fresh menu edge.
Original campaign, score and movie owners remain unchanged.
Evidence: source inspection and local edit only. No build, runtime test, device,
GitHub Actions, commit or push operation ran.
Next: continue campaign score/movie/next-level and Practice repeat-cycle source
closure, retaining separate runtime and physical acceptance gates.
Blocker: runtime validation remains intentionally paused.

# Pooled stream storage release — 2026-10-05

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Completed: closed a repeat-playback memory lifetime defect in the Vita Miles
provider. Original WWAudio pools the 2D sample used by a stream, but the provider
left the complete MPEG image and decoder owned by that sample after stream
close. A later movie or music open therefore retained the previous source while
reading and copying the next one. Borrowed samples now release stream payload at
close and are reset before another open; provider-owned samples still follow
their existing release path.
Evidence: local source inspection and bounded provider edit only. No staging,
compilation, test, emulator, device, GitHub or GitHub Actions work ran.
Next: separate long stream preparation from mixer-state locking, while keeping
WWAudio as the game-facing owner and using generation-checked publication.
Blocker: runtime validation remains intentionally paused.

# Practice/LAN round arbitration — 2026-10-05

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Completed: preserved original continuous Practice map-cycle ownership while
closing same-frame exit/restart ambiguity. Invalid next-map exits retain failure
classification, stale process-global restart requests are cleared at exit and
session teardown, LAN clients receive a bounded replication window for both
player and star after initial load and round reload, and LAN load failures route
back to the LAN list. Practice player creation again uses the released automatic
team selection instead of forcing GDI.
Evidence: local source inspection and lifecycle edits only. No compilation,
test, emulator, device, GitHub or GitHub Actions work ran.
Next: harden campaign-state load bounds, then address always-on instrumentation
and the audio stream-preparation lock without changing original gameplay owners.
Blocker: runtime validation remains intentionally paused.

# Campaign chunk bounds and failure propagation — 2026-10-05

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Completed: campaign save loading now validates both required 32-bit chunks
before publishing process globals, rejects progression and backdrop indices
outside the parsed retail catalog, guards backdrop accessors, and propagates
child-loader failures through `CommandoSaveLoadClass`. This preserves original
chunk widths and sentinels without clamping, packing changes or invented
campaign order.
Evidence: local source inspection and deterministic staging patch only. No
compilation, test, emulator, device, GitHub or GitHub Actions work ran.
Next: remove known production profiling contamination, then separate audio file
preparation from the mixer deadline lock.
Blocker: runtime validation remains intentionally paused.

# Repeated-world physics resource release — 2026-10-05

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Completed: `PhysResourceMgrClass::Shutdown` now releases the lazily acquired
`grid_effect.tga` texture alongside its shadow, highlight and stealth resources.
This closes a definite reference leak across repeated world/engine lifecycles
without changing resource lookup or effect ownership.
Evidence: local source inspection and deterministic staging patch only. No
compilation, test, emulator, device, GitHub or GitHub Actions work ran.
Next: continue resource/cache lifetime closure and production instrumentation
gating before implementing missing additional material passes.
Blocker: runtime validation remains intentionally paused.

# User-lighting GPU cache invalidation — 2026-10-05

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Completed: moved static-mesh invalidation ahead of the first user-lighting array
allocation. The renderer cache key used by the preceding draw contains the old
lighting pointer, including null on first installation; invalidating after
allocation targeted only the new key and left stale GPU geometry resident.
Original user-lighting generation and mesh ownership remain unchanged.
Evidence: local source and deterministic patch inspection only. No compilation,
test, emulator, device, GitHub or GitHub Actions work ran.
Next: gate known intrusive production timing probes and continue missing
additional-material-pass restoration.
Blocker: runtime validation remains intentionally paused.

# Audio deadline silence and profiling opt-in — 2026-10-05

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Completed: the Vita audio output thread now submits a freshly zeroed hardware
buffer when the legacy Miles mutex is contended instead of sleeping and leaving
the preceding buffer to repeat. A monotonic starvation counter is exposed in
runtime statistics. Expensive sampled per-object PostThink, per-vehicle
transition and per-mesh/draw kernel timing is now compiled only when
`RENEGADE_VITA_DETAILED_TIMING` is explicitly enabled; normal counters and
coarse lifecycle telemetry remain present.
Evidence: local source inspection and deterministic staging edits only. No
compilation, test, emulator, device, GitHub or GitHub Actions work ran.
Next: split stream preparation from provider mixer-state publication, then
restore native additional material passes needed by stealth and other effects.
Blocker: runtime validation remains intentionally paused.

# Native decal depth bias — 2026-10-05

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Completed: mapped released DX8 `D3DRS_ZBIAS` state to bounded VitaGL polygon
offset for filled geometry. Positive DX8 bias uses the opposite OpenGL units
sign to pull coplanar decals forward, while the released zero state resets and
disables polygon offset after the decal list. Existing render-state caching and
decal traversal remain the owners.
Evidence: local source inspection only. Visual correctness and sign/magnitude
remain unaccepted until physical Vita/PSTV comparison; no build, emulator,
device, GitHub or GitHub Actions work ran.
Next: design the additional-material-pass adapter required for stealth,
transition and projector effects without bypassing original pass ownership.
Blocker: runtime validation remains intentionally paused.

# Pathfinding frame-budget underflow — 2026-10-05

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Completed: corrected a signed-to-unsigned underflow in the original
`PathMgrClass::Resolve_Paths` time-slice boundary. Priority-path selection can
consume the remaining frame budget; the released calculation then converted a
negative tick remainder to a near-`UINT32_MAX` millisecond slice and allowed a
path solve to run to completion. The Vita staging patch now samples the clock
once and defers the active path when the original budget is exhausted. Path
selection, path state, the 5 ms caller budget and original solver ownership are
unchanged.
Evidence: local source inspection and deterministic patch wiring only. No
staging, compilation, test, emulator, device, GitHub or GitHub Actions work ran.
Next: reconcile Practice/LAN restart arbitration and remove always-on intrusive
timing probes from production candidates before addressing Miles stream-open
lock duration.
Blocker: runtime validation remains intentionally paused.

# Dazzle source-state reconciliation — 2026-10-05

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Completed: rechecked the current staged Dazzle implementation before proposing
new renderer code. The later `ww3d-a35-original-dazzle-lifecycle.patch` already
supersedes the historical all-Vita no-op: physical Vita retains the released
visibility, blink, intensity/history, layer, dynamic XYZNDUV2 buffer, additive
shader, texture and indexed-draw path. WW3D loads `DAZZLE.INI` and performs
type cleanup; only headless host presentation remains skipped. No duplicate or
replacement Dazzle renderer was added.

Evidence: current source and deterministic patch inspection. Native Dazzle
pixels, archive precedence and resource lifetime remain unvalidated.

Next: keep Dazzle in the eventual physical renderer matrix and continue actual
source omissions rather than reimplementing an already restored owner.

Blocker: runtime validation remains intentionally paused.

# Original LAN menu return across teardown — 2026-10-05

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Completed: retained `GameInitMgr`'s LAN-list return destination across the
native application session boundary. LAN pending exit, broken connection, EVA
exit and failed round cleanup still release the original world, network and UI
owners completely; the next clean frontend session opens `LOC_LAN_MAIN`
instead of incorrectly collapsing every exit into the ordinary main menu.
Updated the runtime interface, application handoff, artifact-symbol gates and
source contracts for the explicit destination.

Evidence: source inspection and deterministic local edits only. No staging,
compile, test, emulator, physical device, commit or push operation ran.

Next: continue shared complete-game lifecycle and audio/resource closure.

Blocker: runtime validation remains intentionally paused.

# Shared save, animated-audio and movie-teardown closure — 2026-10-05

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Completed: made original save metadata peeks reject missing or unopened files
before constructing a chunk reader, allowing the original Load menu to omit an
unreadable `.sav` safely. Restored the released W3D embedded-animation sound
discovery and trigger calls for single, blended and combination animations;
the previously selected Vita patches had deliberately suppressed all of them.
Unified `MovieGameModeClass` stop ownership so completion, skip, deactivation
and shutdown restore temporarily disabled WWAudio categories exactly once
before stopping Bink.

Evidence: three independent GPT-5.6 Sol read-only source audits followed by
coordinator inspection and deterministic source/patch edits. No staging,
compile, test, emulator, physical device, commit or push operation ran under
the active test hold. These changes are implementation candidates only.

Next: reconcile the remaining save/campaign, audio-streaming and broader
gameplay findings into the source closure plan, then continue the earliest
shared complete-game dependency.

Blocker: runtime validation remains intentionally paused.

# Original LAN launch and round ownership — 2026-10-05

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Completed: classified multiplayer frontend launches as LAN host, LAN client or
the existing direct client from original `GameInitMgr` requirements. The native
session path now preserves original LAN `cGameData` and `cNetwork` ownership,
waits for the original replicated LAN-client player, creates the local LAN-host
player, and routes Practice/LAN map changes through the shared original
`CombatGameModeClass` core-restart owner. Archive replacement occurs only after
the old world has completed `Core_Shutdown`. Direct-client behavior remains on
its separate `A31ClientConnect` lifecycle.

The released `cGameData` default is `DoMapsLoop=true`; its `Rotate_Map` returns
to map-cycle entry zero and sets `g_b_core_restart` after intermission. A
one-map Practice cycle therefore reloads that map indefinitely unless the user
or settings explicitly disable looping. The Vita path must preserve this
behavior and must not treat an ordinary Practice round end as return-to-menu.

Evidence: source inspection and local deterministic patch/source edits only.
No staging, compile, test, emulator, physical device, commit or push operation
ran under the active test hold. Runtime correctness remains unproved.

Next: close LAN disconnect/failure presentation and reconcile the delegated
frontend, audiovisual and broader-gameplay audits before the next coherent
candidate.

Blocker: runtime validation remains intentionally paused.

# Original Controls and profile ownership — 2026-10-04

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Completed: restored the original Controls factory, tab set and profile page;
wired Vita button-edge capture into original DirectInput remapping; added Vita
labels for physical bindings; and restored InputConfigMgr startup/shutdown over
rooted user-only CONFIG.DAT/custom CFG files. Choosing Defaults reapplies the
Vita default mapping before the original UI saves a custom profile.
Evidence: source inspection only. The accumulated patch chain has not been
staged, compiled or run under the active test hold.
Next: close remaining Controls source dependencies by inspection, then restore
Direct-IP/LAN dialog ownership over the existing provider seam.
Blocker: runtime validation remains intentionally paused.

# Original Movies frontend and unlock persistence — 2026-10-04

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Completed: selected the original Movies dialog, generated its original WWUI
resource, routed playback into the established rooted Bink provider, and added
atomic persistence for the original campaign-populated Movies registry key.
The provider stores only logical filenames and translation identifiers under
the user config root; no retail media is copied or repackaged.
Evidence: source inspection only. No staging, build, runtime, commit or push.
Next: restore original Vita control-profile ownership and mapping capture, then
continue into Direct-IP/LAN frontend ownership.
Blocker: runtime validation remains intentionally paused.

# Original Credits frontend route — 2026-10-04

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Completed: admitted the original Credits dialog into the full Vita frontend,
including its source unit, factory recreation, Options button, generated WWUI
template and required-control manifest. The released dialog remains owner and
loads `credits.txt` through the original file-factory chain.
Evidence: source inspection only; no staging/build/runtime validation ran.
Next: adapt the original Movies menu to the existing Bink provider and durable
movie-unlock preferences without reviving desktop CD-drive assumptions.
Blocker: runtime validation remains intentionally paused.

# Original LAN channel-data boundary — 2026-10-04

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Completed: admitted the original `cGameChannel` and `cGameChannelList` units
without importing their WWOnline-only metadata into the Vita build. Under the
narrow `RENEGADE_VITA_LAN_FRONTEND` boundary, LAN advertisements retain their
original `cGameData` ownership and update player/map fields exactly as released;
desktop/WOL builds retain the released `RefPtr<WWOnline::ChannelData>` path.
The deterministic staging patch and source selection are present. This does
not activate the LAN menu, socket owner, hosting, joining or Direct-IP route.
Evidence: source inspection and local edits only. No staging, compilation,
runtime, device, commit or push operation ran under the active test hold.
Next: port the original `LanGameModeClass`/`cLanChat` dependency boundary and
register that mode before exposing the original LAN dialogs.
Blocker: runtime validation remains intentionally paused.

# Original LAN service and UI ABI preparation — 2026-10-04

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Completed: prepared the released `cLanChat`, connection and refusal dialogs for
a LAN-only Vita build by excluding GameSpy/WOL-only branches while retaining
original UDP/Tier-1 discovery, nickname persistence and `GameInitMgr` handoff.
Added the three canonical dialog resources needed for connect, nickname
collision and refusal. LAN list row pointers now cross WWUI's 32-bit payload
through the existing ILP32/LP64 token boundary, and host mod-package rows store
stable manager indices rather than truncated pointers. These service/UI units
are prepared but deliberately not selected or exposed until their full host,
password and lifecycle dependency set is closed.
Evidence: source inspection and local deterministic patch edits only. No
staging, compile, test, emulator, device, commit or push operation ran.
Next: close the original LAN list/host/password source graph, then register
`LanGameModeClass` and expose `LOC_LAN_MAIN` without admitting WOL/GameSpy.
Blocker: runtime validation remains intentionally paused.

# Original LAN host dependency preparation — 2026-10-04

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Completed: expanded the canonical WWUI resource set to the released LAN game
list, host tabs, C&C settings and password prompt; selected the independent
original password dialog and LAN NIC enumerator; removed the NIC enumerator's
unused GameSpy header in the Vita profile. All direct host-options WOL-mode
queries now tolerate the intentionally absent WOL mode instead of dereferencing
a null `GameModeManager::Find("WOL")` result. Original LAN/C&C settings and
map-cycle data remain owned by `cGameData`.
Evidence: source inspection and local deterministic patch edits only. No
staging, compile, test, emulator, device, commit or push operation ran.
Next: isolate the remaining WOL/GameSpy, slave-farm and desktop server-save
branches in host options, then select and register the complete LAN graph.
Blocker: runtime validation remains intentionally paused.

# M13 finale delivery trace — 2026-10-05

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Completed: added bounded Vita breadcrumbs at each open boundary of the
original M13 finale: ion-strike timer delivery, finale timer delivery,
`X0Z_Finale.txt` custom-event target resolution, and the Area 4 controller's
mission-success receipt. The instrumentation preserves the retail-authored
25-second delay and final custom event; it does not invent or force mission
completion. A failed invisible-controller allocation is retained as
`cinematic_owner=0` and no longer passes null to `Set_Facing` or
`Attach_Script`. The beacon actor has the same bounded owner breadcrumb and
null guard; either allocation failure leaves the mission incomplete through
its original route. The hard-coded beacon-position object 1500087 is also
reported independently and no longer dereferenced if level loading failed to
preserve that authored ID.
Evidence: source and deterministic patch inspection only. No staging, build,
test, emulator, device, GitHub Actions, commit or push operation ran.
Next: continue source-level campaign and skirmish completion wiring, then use
these breadcrumbs when runtime validation is explicitly resumed.
Blocker: runtime validation remains intentionally paused.

# Beacon save/load audio continuity — 2026-10-05

Renegade Vita — v3.5 active
`[░░░░░░░░░░] 0/10 native mission/runtime evidence gates closed`

Completed: restored an armed beacon's continuous sound through the original
post-load callback without replaying its state transition. The shared
idempotent sound helper recreates exactly the missing audio object while saved
detonation timers, weather, scripts and mission ownership remain intact.
Evidence: source inspection, deterministic staging patch integration and
`git diff --check` only. No build, test, emulator, device, GitHub Actions,
commit or push operation ran.
Next: continue remaining Practice/Direct-IP round ownership and renderer
material-pass work after source lifecycle closure.
Blocker: runtime validation remains intentionally paused.

# Deterministic full staging and campaign intermission input route — 2026-10-05

Renegade Vita — v3.5 active
`[█████░░░░░] 5/10 current evidence gates complete`

Completed: repaired the accumulated zero-fuzz patch definitions through the
original Movies, Controls, loading, overlays and LAN frontend chain. All 376
ordered patches now materialize without rejects or backup debris. Campaign
intermission now disables the gameplay input route before its first menu input
sample, preventing a recorded gameplay frame from entering the original score
or movie UI while preserving original CampaignManager ownership.

Evidence: local deterministic staging and patch-inventory verification passed;
inventory SHA-256 is
`bbcb885a6dca85788b414615cffb06ec01c7fc28941df1fb35979f59300c6091`.
`git diff --check` passed before the final scoped route/report edit. No build,
runtime test, emulator, physical device, GitHub operation or GitHub Actions
runner was used.

Additional source closure: the native procedural material emitter now includes
its `SimpleDynVecClass` dependency explicitly and rejects the complete rigid
submission when generated APT data contains an out-of-range polygon ID. The
failure increments renderer error evidence and emits one bounded Vita
breadcrumb instead of silently producing a partial effect. This is
source-inspection evidence only.

The native DX8 boundary now restores the released sorting-buffer conversion for
retained transparent draws. It copies the declared sorting vertex window and
rebased indices into original dynamic DX8-shaped buffers, validates every index,
and submits through the established indexed renderer. Original
`SortingRendererClass` insertion, global depth order and flush timing remain the
owners. This is uncompiled source evidence; transparent output and performance
remain physically unaccepted.

Next: continue original renderer/resource lifetime closure, including generic
projector render-target ownership, then return to complete campaign and repeated
round lifecycle gaps.

Blocker: runtime validation remains intentionally paused.

# Spawner, objective and active-conversation admission — 2026-10-05

Renegade Vita — v3.5 active
`[█████░░░░░] 5/10 current evidence gates complete`

Completed: spawners now require all seven writer-owned singleton fields at
their original widths, exact repeated spawn-point transforms, a resolved retail
definition, and bounded NUL-terminated alternating script name/parameter pairs.
Objectives additionally require their two released age fields to agree, valid
type/status values, positive IDs and manager-wide unique IDs. Active
conversations reject duplicate/missing variable roots, reference-load failure,
unknown children and more than ten monitor chunks before touching the fixed
array. Rejected pointer-bearing conversations remain alive for outer callback
discard and teardown.

Evidence: deterministic reconstruction passes for 427 ordered patches with
inventory SHA-256
`5ee00227927cdb026ff38437327069d8265e1e6f43d2bf8e1a1abea103d9521e`;
`git diff --check` passes and no staging reject/backup debris exists. Source and
staging evidence only; no build, test, emulator, device, GitHub or GitHub
Actions runner was used.

Next: implement factory/remap load transactions before tightening inner
scriptable-object and conversation graphs that currently register callbacks or
pointer mappings during parsing.

Blocker: runtime validation remains paused; GitHub Actions runners are
prohibited.

# Persist factory and scriptable-object transactions — 2026-10-05

Renegade Vita — v3.5 active
`[█████░░░░░] 5/10 current evidence gates complete`

Completed: `GameObjReference` and referenceable identity records now require
one exact variables root and 32-bit token before registering remap/callback
work. The simple persist factory requires its ordered pointer/data envelope,
nonzero identity and successful concrete loader, and reports failure through a
sticky outer transaction flag while retaining manager ownership for teardown.
`ScriptableGameObj` now propagates parent, referenceable, variables and timer
failures, validates observer tokens, and registers its behavioral callback only
after complete admission.

Evidence: deterministic reconstruction passes for 432 ordered patches with
inventory SHA-256
`e206f772745fdfd90fc4a0119aef524a68c7b7c7eb3c7ba69096fba734f4c4b6`;
`git diff --check` passes and no staging reject/backup debris exists. Source and
staging evidence only; no build, test, emulator, device, GitHub or GitHub
Actions runner was used.

Next: close exact inner conversation/orator state and background/weather field
transactions, then audit remaining player/statistics records and writer-side
semantic failure propagation.

Blocker: runtime validation remains paused; GitHub Actions runners are
prohibited.

# Complete player/statistics record admission — 2026-10-05

Renegade Vita — v3.5 active
`[█████░░░░░] 5/10 current evidence gates complete`

Completed: `PlayerDataClass` now requires all 24 writer-owned scalar fields
exactly once and validates every repeated weapon statistic as a complete,
unique ID/count pair. Score and money publish only after whole-record success.
The enclosing `cPlayer` requires exact identity, kill/death/team and 32-bit
remap fields plus a bounded, even-width, NUL-terminated UTF-16 name before
publishing state or pointer identity.

Evidence: deterministic reconstruction passes for 434 ordered patches with
inventory SHA-256
`8e110226f929c8ee5a15c2d11f7b21d37a01fffd5dc888cead63081092cbd90c`;
`git diff --check` passes and no staging reject/backup debris exists. Source and
staging evidence only; no build, test, emulator, device, GitHub or GitHub
Actions runner was used.

Next: close conversation/orator state and the 81-field background plus 51-field
weather dynamic transactions, then propagate writer-side semantic failures.

Blocker: runtime validation remains paused; GitHub Actions runners are
prohibited.

# Nested semantic save failure propagation — 2026-10-05

Renegade Vita — v3.5 active
`[█████░░░░░] 5/10 current evidence gates complete`

Completed: corrected the structural chunk patch so the reader owns and
initializes its error state. `ChunkSaveClass` now has a sticky semantic error;
the generic simple persist factory sets it when a concrete object's `Save`
fails, and `SaveLoadSystemClass::Save` returns failure for child rejection,
chunk-open/close failure, or sticky stream failure. The existing atomic save
owner can now refuse publication without changing the released void persist
factory ABI.

Evidence: deterministic reconstruction passes for 436 ordered patches with
inventory SHA-256
`4a023619299d3f52ddeec7c020eb080e9b19978b25fc8ca6f650c1ced85294f8`;
staging consistency and `git diff --check` pass, with no staging reject/backup
debris. Source and staging evidence only; no build, test, emulator, device,
GitHub or GitHub Actions runner was used.

Next: inspect custom persist factories and remaining subsystem writers for
failure paths that do not yet report through this stream status.

Blocker: runtime validation remains paused; GitHub Actions runners are
prohibited.

# Case-complete persist writer status — 2026-10-05

Renegade Vita — v3.5 active
`[█████░░░░░] 5/10 current evidence gates complete`

Completed: the case-distinct `PersistFactory.h` used by `CNCModeSettings.cpp`
now propagates concrete-object save rejection like the lowercase engine header.
The custom RenderObj and Dazzle factories reject null objects through the same
sticky stream status. Chunk header, micro-chunk header and payload short writes
now remain visible even when their historical boolean returns are ignored.

Evidence: deterministic reconstruction passes for 437 ordered patches with
inventory SHA-256
`796cf78b21e5173929c0350c5f40e02a262f59cae38d61768efa546c5055067c`;
staging consistency and `git diff --check` pass. Source and staging evidence
only; no build, test, emulator, device, GitHub or GitHub Actions runner was used.

Next: audit the 61 subsystem writers and compound object writers for ignored
child-save failures that occur outside persistence factories.

Blocker: runtime validation remains paused; GitHub Actions runners are
prohibited.

# Required child-save result chain — 2026-10-05

Renegade Vita — v3.5 active
`[█████░░░░░] 5/10 current evidence gates complete`

Completed: the original Combat save subsystem now combines results from all 15
required manager records. Commando combines network, cGod and campaign results;
the dynamic physics subsystem retains structural errors across its scene,
constants and path-manager records. Network/player and conversation list owners now report failed child
records through the sticky stream status. These changes preserve chunk order
and the original synchronous serializer while preventing incomplete nested
state from being published as a successful atomic save.

Evidence: deterministic reconstruction passes for 440 ordered patches with
inventory SHA-256
`39df12486971d2f6c534caba03e13cbf776f0e884980c0cf54fbed7c643bd468`;
staging consistency and `git diff --check` pass. Source and staging evidence
only; no build, test, emulator, device, GitHub or GitHub Actions runner was used.

Next: continue the remaining compound-writer audit, prioritizing script state
and mission/boss records whose child failures can affect campaign completion.

Blocker: runtime validation remains paused; GitHub Actions runners are
prohibited.

# Mission-script and boss writer status — 2026-10-05

Renegade Vita — v3.5 active
`[█████░░░░░] 5/10 current evidence gates complete`

Completed: ScriptManager rejects null active entries and returns its sticky
stream status. Script-command save data rejects null buffers, negative sizes
and payloads beyond the released 250-byte micro-chunk limit before any write.
Mendoza, Sakura and Raveshaw definition/object writers propagate their
bool-returning parent, defense, reference, stealth and effect saves; Raveshaw
also rejects a missing Tiberium effect safely.

Evidence: deterministic reconstruction passes for 442 ordered patches with
inventory SHA-256
`e66ca9a28f5685cf2108f2dba5d8e4f0c1686e36a62aacd84fe9a809ee2af6d6`;
staging consistency and `git diff --check` pass. Source and staging evidence
only; no build, test, emulator, device, GitHub or GitHub Actions runner was used.

Next: inspect remaining gameplay compound writers and restored terminal-state
behavior, then continue campaign and repeated-Practice lifecycle closure.

Blocker: runtime validation remains paused; GitHub Actions runners are
prohibited.

# Terminal-save and script-data transaction closure — 2026-10-05

Renegade Vita — v3.5 active
`[█████░░░░░] 5/10 current evidence gates complete`

Completed: `cGod::Save` now enforces its running-state admission directly and
returns the chunk stream status, preventing any caller from serializing the
ambiguous shared death/failure terminal state. `ChunkLoadClass` exposes a
narrow sticky failure report, and script-data loading uses it for null
destinations, negative capacities and saved fields larger than their declared
destination. The outer script/save transaction rejects the load before
behavioral callbacks.

Evidence: deterministic reconstruction passes for 445 ordered patches with
inventory SHA-256
`f1c4b9613aaf8d0ccffde00fd317a0ff272b8dcd5716e800a2e77268d5d083d6`;
staging consistency and `git diff --check` pass. Source and staging evidence
only; no build, test, emulator, device, GitHub or GitHub Actions runner was used.

Next: continue remaining gameplay compound writers and campaign/Practice
transition failure paths.

Blocker: runtime validation remains paused; GitHub Actions runners are
prohibited.

# Idempotent core restart failure cleanup — 2026-10-05

Renegade Vita — v3.5 active
`[█████░░░░░] 5/10 current evidence gates complete`

Completed: `Load_Level` now establishes explicit ownership of partial or
complete core resources, and `Core_Shutdown` consumes that ownership before
releasing level, radar, HUD, music and sound-page state. If the fallible
post-shutdown archive/provider callback fails, later Combat deactivation skips
a duplicate core teardown. Successful reloads establish a fresh generation's
ownership without changing original Practice map rotation.

Evidence: deterministic reconstruction passes for 446 ordered patches with
inventory SHA-256
`d54f18d1d5671c8b66cc350b1bd8add904184ad90278e6a7066c810b41a5bd6d`;
staging consistency and `git diff --check` pass. Source and staging evidence
only; no build, test, emulator, device, GitHub or GitHub Actions runner was used.

Next: close the Direct-IP current/pending provider transaction, then continue
remaining campaign and Practice lifecycle failure paths.

Blocker: runtime validation remains paused; GitHub Actions runners are
prohibited.

# Checked Direct-IP round-provider handoff — 2026-10-05

Renegade Vita — v3.5 active
`[█████░░░░░] 5/10 current evidence gates complete`

Completed: reconciled the live Direct-IP client against the stale gap report.
The source already prepares a second TT resource factory while the current
world retains the published provider, then promotes or removes providers only
after `Core_Shutdown`. The final round-load transition now returns an explicit
result, and the Vita runtime classifies a missing `LoadingRound` handoff as a
resource-provider failure before attempting player rebinding.

Evidence: source inspection plus deterministic 446-patch staging consistency;
`git diff --check` passes. This is source-only evidence. No build, test,
emulator, device, GitHub or GitHub Actions runner was used.

Next: audit campaign intermission reload/final-movie cleanup and remaining
multiplayer exit/recovery ownership.

Blocker: runtime validation remains paused; GitHub Actions runners are
prohibited.

# WWPhys definition load-status closure — 2026-10-05

Renegade Vita — v3.5 active
`[██████░░░░] 6/10 current evidence gates complete`

Completed: 20 WWPhys definition classes now propagate nested definition,
projector-manager and animation-manager load failures through the complete
physical preset hierarchy. This covers vehicle, motorcycle, human, projectile,
decoration, timed, accessible and shakeable definitions while leaving original
retail definition ownership and chunk layouts unchanged.

Evidence: deterministic reconstruction passes for 467 ordered patches with
inventory SHA-256
`fa1c0cda16f5225fec97f9d667a233480f5e53e4ea25e0044fc0ba6ed176802d`;
staging consistency and `git diff --check` pass. Source and staging evidence
only; no build, test suite, emulator, device, GitHub or GitHub Actions runner
was used.

Next: audit the definition-manager publication boundary and remaining resource
loaders so a rejected preset cannot enter the live retail definition catalog.

Blocker: runtime validation remains paused; GitHub Actions runners are
prohibited.
# Full-profile UI and lifecycle owner restoration — 2026-10-05

Renegade Vita — v3.5 active
`[██████░░░░] 6/10 current evidence gates complete`

Completed: the compatibility selectors for `GameInitMgrClass` and `DlgMsgBox`
now select their linked original implementations in the complete Vita frontend
profile. Full-profile lifecycle users cannot silently compile against a
different no-op `GameInitMgrClass`, and admission, disconnect, MOTD and
administrator messages can remain visible. Demo/headless profiles retain the
narrow no-op compatibility shells. The packaged LAN graph already selects the
real dialog manager and connection/refusal types at its source include sites;
their combined host-only fallback remains unchanged because those classes have
incompatible object layouts and the focused host target does not link their
implementations.
The WOL-dependent team-selection implementation remains excluded pending a
separate LAN-only adaptation; its stub was not mistaken for an interchangeable
original implementation.

Evidence: current source/CMake reachability inspection, deterministic staging
inventory PASS for 493 ordered patches with SHA-256
`42c8ca2afacc6f7f42adbab6c7bb42aa71cf209ce9f815c8536fef140bf81361`,
and `git diff --check`. Source evidence only; no compiler, test suite, emulator,
physical device, GitHub, or GitHub Actions runner was used.

Next: audit and adapt the original LAN team-selection owner without importing
retired WOL dependencies, then continue the remaining campaign/Practice and
multiplayer presentation closure.

Blocker: runtime validation remains paused; GitHub Actions runners are
prohibited.

# FPS round 4 integrated candidate — 2026-10-07

Renegade Vita — v3.5 active
`[██████░░░░] 6/10 current evidence gates complete`

Completed: 20 FPS work items (render submission, state shadows, caches,
prewarm, shader cache, audio, math/animation, LOD defaults, profiler,
diagnostics) integrated as A3.5-dev240; two pre-existing main defects fixed
(anonymous-namespace extern link failure since 17d6d5f, stale runtime symbol
check in both build scripts).

Evidence: 546-patch staging inventory PASS; 24 new/updated host modules pass
on the combined tree; full ARM link, ELF/SELF/VPK identity PASS; VPK
`4ded7a62…eb4180`; Vita3K installed and SELF hash verified, not launched.
See [round-4 integration](FPS_ROUND4_INTEGRATION.md).

Next: physical Vita run of A3.5-dev240 on the fixed M13/M01 route with the
listed A/B switches.

Blocker: physical FPS and visual parity require the user's Vita run.
## Dev302 · 2026-12-18

- Host-only `CAMPAIGN_HANDOFF` now exercises original Score, Movie, Level,
  End Game, bounded campaign-state transfer, next-archive construction and
  natural carried-inventory restore across M01 through M11.
- Ten of ten adjacent transitions pass under AddressSanitizer. M08 correctly
  follows authored captivity behavior by clearing weapons and shield after
  transferred health is restored.
- Sixty-eight focused regressions pass with the documented traced-wrapper LSAN
  exception. Canonical validation passed 555 primary and 31 supplemental
  checks, all 697 ARM steps and Vita3K install/hash verification without launch.
- No physical Vita access or deployment occurred. Dev285 remains the latest
  physical baseline.

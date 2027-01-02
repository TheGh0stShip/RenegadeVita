# Renegade Vita port status

## January 2, 2027 UTC · Dev560

[Dev560](DEV560_MATCH_LOADING.md) adds 23 TT event handlers and per-map model preparation. The Vita and PS TV completed two LAN sessions with eight bots. The second run isolated a 2.64-second stall in the client network update. Dev541 remains the public download.

## January 2, 2027 UTC · Dev559

The internal [dev559 build](DEV559_CAMPAIGN_LOADING.md) raised the PS TV M09 lift from 18.21 FPS to a median 30.12 over the first 480 frames with the frame profiler off. M11 on Vita reached 31.31 FPS. Both still miss the beta p95 target. The PS TV left a Vita-hosted LAN match on Walls and rejoined on Field with eight bots.

## January 2, 2027 UTC · Dev558

[Dev558](DEV558_LAN_AND_ACTIVITY.md) is an internal alpha. The Vita left Walls and rejoined the PS TV on Field with eight bots still playing. The host comparison found fewer long stops near harvesters. A campaign trace identified repeated multiplayer service calls during single-player texture preparation. Test that fix against the same M09 and M11 saves. Dev541 is still the public download.

## January 2, 2027 UTC · Dev557

[Dev557](DEV557_BOT_DRIVERS.md) recorded both teams firing from vehicles in Practice and in a PS TV hosted Field to Walls LAN match. The Vita could leave but the host refused its next join after rotation. Both consoles quit cleanly and the original files were verified. The paired run and the 2,541-test host pass leave rejoining, traffic, frame times and [beta qualification](campaign/BETA_READINESS.md) open. Dev541 remains the public alpha.

## January 2, 2027 UTC · Dev556

[Dev556](DEV556_MATCHES_AND_PATHS.md) passed the ARM link checks, Vita3K file comparison and 252 two-round host cases. Both consoles entered Practice with 24, zero and eight added players. The live run exposed a guard stuck at the refinery, traffic jams and inactive vehicle fire. The host now recognizes 94 of 2,090 upstream TT names. Performance, gameplay, script parity and physical acceptance remain open. Dev541 is still the public VPK.

## January 2, 2027 UTC

[Dev555](DEV555_SHARED_BOTS.md) brings the same team decisions, repairs, shopping, driving and team calls to Multiplayer Practice and LAN. **Host Game** now has **Bot Count** on the page. Both consoles launched Practice with 24 extras and showed a playable camera. A Vita host and PS TV client also played Field and loaded Walls. The 24-bot Practice stress case averaged 22–23 FPS in play. The public download is still dev541.

## January 1, 2027

Dev553 adds a 0–24 extra bot selector to LAN hosting and Practice. A PS TV host and Vita client played Field with four bots and rotated to Walls. In a second game both displayed a 26-player GDI victory, 195–122, and exited cleanly. The host missed the frame budget at the 24-bot limit. See [LAN bots](DEV553_LAN_BOTS.md) and the [campaign co-op review](DEV553_COOP_REVIEW.md).

[Dev552](DEV552_LAN_GAMEPLAY.md) restored door updates to multiplayer clients. The handheld captured the opening on Field. A PS TV crossed on Field as a client and on Walls as a host. Both displayed the complete Nod banner. Test spoken warnings and the remaining PC pairings. The public alpha remains dev541.

[Dev550](DEV550_LAN_JOIN.md) brought the PS TV host and handheld client through six LAN map changes. A TT 4.8 PC joined Walls. The handheld still showed a closed door during passage, the winner banner was cropped and the unmodified retail PC test remains open.

[Dev549](DEV549_LAN_DISCOVERY.md) restores LAN discovery on the handheld, suggests distinct editable names and fixes leaving a hosted game on PSTV. The handheld displayed the PSTV match on Field. A two-player session remains open.

[Dev546](DEV546_PATHS_AND_PROFILING.md) repaired path queue and pickup bookkeeping. [Dev547](DEV547_GRID_AND_SOUND.md) corrected grid searches and prepared more sounds during level loading. [Dev548](DEV548_MESH_BOUNDS.md) tested mesh grouping. It stays disabled after mixed timing results. PSTV reached LAN host options. The handheld failed the adapter check despite working Wi-Fi. Dev541 remains the public alpha.

## December 31, 2026

[Dev545](DEV545_CAMPAIGN_PERFORMANCE.md) moves 35 asset requests and more pre-lit mesh preparation into loading. It corrects stick rotation on slow frames, script zone timing and settings retries. Nine PSTV and three handheld checkpoint comparisons cover M03–M11. A second M09 PSTV pair with the recorder off measured 16.91 and 18.14 FPS. The handheld M03 result fell from 37.10 to 36.69 FPS. These are stationary samples. [Beta criteria](campaign/BETA_READINESS.md) remain open and dev541 is still the public build.

[Dev544](DEV544_MESH_RAYS.md) reduced the ARM stack frame for early mesh rejection from 264 to 16 bytes. On PSTV, the M09 lift averaged 15.01 FPS versus 14.89 before both ray changes. M08 held near 60 FPS. Neither sample establishes a campaign speedup. Dev541 stays public.

[Dev543](DEV543_STATIC_RAYS.md) reduced the time spent on static ray traversal by a paired median of 1.99% on the host. The PSTV reproduced the M09 slowdown at the laboratory lift without the waypoint driver. The change did not establish an FPS improvement. Both tests exited cleanly and restored all tracked files.

[Dev541](DEV541_PLAYER.md) is the [current campaign alpha](../docs/releases/A3.5-dev541.md). The player VPK includes 1,386 compiled programs and expects loose retail fonts. All seven Vita3K installation hashes matched. Both consoles loaded an M05 save and returned through EVA. [Handheld run 05](USB_STREAMING_20261231.md) required a stop at the final Quit dialog. Run 06 quit cleanly on the first confirmation. Campaign acceptance remains open.

[Dev540](DEV540_TEXTURES_AUDIO_AND_WEATHER.md) reduced level-start texture memory by 11.67 MB on M04 and 10.79 MB on M09 on the handheld. Both openings used every prefetched sound. Time to first frame changed by less than 0.13 seconds in each sample. The M04 opening showed no clear frame-rate change. The game, mixer and readers reported separate CPU cores. Neither partial run cleared a new mission.

[Dev539](DEV539_RENDERING_AND_ESCORTS.md) passed 84 sanitizer probes and 20 package identity checks. The Vita ran M09 through both containment keys. Five optional pickup attempts delayed the door approach. The laboratory recording is a partial run. At the evacuation zone, a host replay found that walking away can leave Möbius headed for the marker.

[Dev538](DEV538_MENU_AND_CLIFF.md) handles mission Exit and Load before the first counted frame in 92 simulated host sessions. The M08 handheld run cleared the cliff in 7.5 seconds on the third attempt and entered the research facility. Havoc died approaching waypoint 23 of 38. The early menu cases still need physical tests.

[Dev536](DEV536_USB_CAMPAIGN.md) cut the M06 entrance-to-war-room trip from 173.16 to 22.26 seconds on the handheld. The pilot then left the room for supplies and circled the stairs. The dev534 take remains the only completed M06 recording in this comparison. M07 failed at the same waypoint three times.

[Dev535](DEV535_WEATHER_PARTICLES.md) finished M04 with four stars, but the handheld spent 82.2 seconds below 20 FPS versus 17.0 on dev534. The default engine stays on dev534. Its M02 retake finished with three stars and no reloads. The shader audit found no new keys in 16 logs from 12 builds.

[Dev534](DEV534_GAMEPLAY_PERFORMANCE.md) found the lowest sustained FPS on M04’s upper deck and at the M02 power plant. The handheld finished M04 on its second attempt with four stars. Thirteen verified logs showed no shader compiles. One early menu log lacked the final unpack.

[Dev533](DEV533_ARCHIVE_AND_VALLEY.md) handles a failed archive open and shortens the M03 valley crossing. The host regression and ARM package checks passed. The revised M03 route still needs a handheld recording.

[Dev532](DEV532_M03_OPEN_ROAD.md) finished M03 and M04 on the first handheld attempt in each mission. Both scores showed four stars. The ship recording passed review and the game advanced to Deadly Reunion. [Dev531](DEV531_BLOCKED_PICKUPS.md) confirmed recovery from two blocked pickups on PS Vita.

[Dev528](DEV528_M02_DEPOT.md) completed M02 on PS Vita on its first attempt and showed the M03 briefing. The visible FPS value changed every 250 ms at the median in a 16-second sample. The M02 recording includes a long pause at the return lift.

[Dev527](DEV527_M01_CLIFF.md) reached the M01 score screen on a physical PS Vita and advanced to M02. The M13 and M01 recordings passed picture and stereo checks. A 33 ms host rehearsal won M01 through M04 in order before failing in M05.

[Dev526](DEV526_GAMEPLAY_CAPTURE.md) updates the FPS counter four times a second during gameplay. A handheld M13 run reached the original score screen and produced a verified local MP4. A separate host run won M13 and M01 on Easy. The rest of the handheld campaign is still being checked.

[Dev525](DEV525_USB_CAMPAIGN.md) is an internal route and capture candidate. The handheld recorded M13 through its score screen and continued to M01 on dev524. The first take failed visual review. The revised pilot passed three host M13 runs. Full campaign recording remains open.

[Dev522](DEV522_RETAIL_FONTS.md) is an internal alpha. The private VPK contains both original PC fonts. All 15 WWUI styles appeared on PS Vita and PSTV. I checked the menu, M05 loading screen, HUD and EVA from a prepared save. M03 radio and M05 escort changes passed host tests and still need ordinary play on hardware.

[Dev520](DEV520_DIALOGUE_AND_VISIBILITY.md) is an internal alpha. It restores repeat replies and fixes a leak when a level overrides a global conversation. PSTV checks covered M05 and M08 replies, both M06 panels, Invert Look and both M10 gate orders. In motion, M03 averaged 36.56 FPS and M11 averaged 25.98. Unassisted campaign completion remains open. Public downloads are still dev419 and the dev433 prerelease.

## December 30, 2026

[Dev519](DEV519_LOOK_AND_OBJECTIVES.md) fixes a repeated M06 objective response and validates shader reuse after a renderer restart. On PSTV an M06 save loaded and the game exited cleanly after 277 frames. [Dev518](DEV518_CAMPAIGN_AND_SHADERS.md) loaded M11 on PSTV and recorded 51 moving intervals at 31.24 FPS. The public downloads are dev419 and the dev433 prerelease.

## December 29, 2026

[Dev516](DEV516_DENSE_GRID.md) reduces collision query work in crowded areas. Across 12 paired host trials per map, median simulation CPU time fell 19.38% on M11, 3.92% on M03 and 2.02% on M10. The 12-mission assisted run and 27 unsuccessful unassisted attempts matched dev515. In matched PSTV tests, M11 movement slowed from 32.70 to 31.07 FPS and M03 late opening intervals rose from 13 to 37 of 119. Unassisted handheld completion remains open. The [M10 menu check](DEV515_PETRA_AND_SOUND.md#m10-resume) confirmed gameplay resumed on dev515 with default and diagnostic logging.

[Dev515](DEV515_PETRA_AND_SOUND.md) restores the three M08 Petra Canyon sequences and preserves ambiguous empty inventory slots in new saves. The new reader passed all 11 strict checks. The previous reader missed six on the same files. Six older saves still differed. The host cleared all 12 missions with protection, grants and 45,341 restored points. M03–M11 passed all nine baseline reloads. All 27 separate M03–M11 attempts without assistance ended short of victory, matching the earlier source. PSTV loaded the M08 mid-flight save through the normal menu. Four of five PSTV launches exited cleanly. A longer profiled M11 walk ended in a fall and a guarded stop. M03 and M11 recorded 37 late opening intervals out of 238 again. The short M11 walk slowed to 28.41 FPS. Unassisted hardware completion remains open.

[Dev514](DEV514_PETRA_AND_AIRSTRIP.md) restores M08 helicopter movement and both M10 airstrip briefings, corrects objective 1010 and airstrip power, and trims material lighting work. The assisted host run won all 12 missions in one attempt with 11 handoffs and 48,508 points restored. Protection, equipment and key grants were active. The host skipped movie playback. All nine baseline reloads passed. Five extra assisted snapshots failed strict inventory checks. On PSTV the helicopter changed patrols from a prepared M08 save and the game exited cleanly. In M10 the original EVA menu selected 1003 and 1010 from a controlled save. That trial stopped after the audio resumed, before gameplay Resume was confirmed. Both sessions were restored. Unassisted hardware completion remains open.

[Dev513](DEV513_EVA_AUDIO_AND_RENDERING.md) keeps mission sounds paused when quitting through EVA and shortens vertex layout comparisons. The original host mixer resumed the same voice during ordinary play and left no active sample after teardown. All nine M03–M11 reload checks passed. M07 reached pending 703 on PSTV from an assisted checkpoint. All 140 M07 and 133 M11 primary sounds stayed paused on Quit. M11 recorded a silent block before Quit and 21 late intervals out of 119. The first M08 trial stopped before pause and was restored.

[Dev512](DEV512_ANIMATION_AND_EVACUATION.md) restored Gunner’s facial animation on the M05 Town Square route and removed nine false boarding events from M07 replays. The assisted 33 ms host run completed M03–M11 with 32,264 restored points and two teleports. The 16 and 50 ms attempts both failed in M07. Four dev512 PSTV sessions exited cleanly. M07 reached pending objective 703 and logged two silent blocks by exit. Across three matched openings, late intervals fell from 34 to 25 of 357. M03 improved from 25 to 11, M11 rose from 9 to 13 and M08 from zero to one. Unassisted hardware progression remains open.

[Dev511](DEV511_WEATHER_AND_RENDERING.md) recorded 34 late intervals out of 595 across five matched PSTV openings, down from 46 on dev510 and 35 on dev508. M11 improved from 26 to 9, M03 worsened from 20 to 25 and both M04 runs initialized rain behind the loading picture. M08 recorded one silent block on exit. The player build completed 3,680 frames across 10 PSTV sessions with verified restoration. The port remains in alpha. Public downloads are unchanged.

[Dev510](DEV510_LOADING.md) reduced median preparation time on PSTV from 951 to 600 ms at startup and from 934 to 600 ms on return. There were no silent mixer blocks. Late opening intervals rose from 36 to 46 of 595. Two intro frames dropped before M03. The player build completed 1,336 frames across five PSTV sessions with verified restoration. The port remains in alpha. Public downloads are unchanged.

[Dev509](DEV509_FRAME_PACING.md) shortened the frame 16–17 interval on all five PSTV saves. M03 and M11 had more late intervals overall. The player build completed 1,345 frames across 5 PSTV sessions with verified restoration. The port remains in alpha. Public downloads are unchanged.

[Dev508](DEV508_PLAYER.md) fixes stereo direction and restores 3D sound levels when the listener returns. The player build completed 6 PSTV sessions and 1,502 frames. The mixer substituted silence for 2 blocks. Nine unassisted automated host runs ended at zero health. The port remains in alpha and public downloads are unchanged.

[Dev507 console and campaign results](DEV507_HARDWARE.md) cover 1,863 PSTV frames across six sessions. Both M04 repeats improved after the weather rollback. All 12 mixer startup snapshots recorded zero retries and zero silent buffers. An assisted 33 ms host run completed M03–M11 with eight inventory handoffs. The initial run stopped in M07. Normal progression and physical acceptance remain open. Public downloads are unchanged.

[Dev506 hardware results](DEV506_HARDWARE.md) cover 2,082 complete gameplay frames across six missions on Vita and PSTV. PSTV verified the M11 score, rank 4, finale unlock and return to the main menu from a late checkpoint. Repeated M04 checks show a slower first frame. The M11 opening averaged 28.98 FPS. This internal alpha leaves public downloads unchanged.

[Dev505 hardware results](DEV505_HARDWARE.md) cover 3,914 complete frames across M03–M11 on Vita and PSTV. Separate PSTV captures confirmed the M04, M07 and M11 markers. Eight timing sessions exited normally. M07 stopped under a foreground guard. M04 still hit 86.88 ms on its first frame and M11 averaged 28.19 FPS. This is an internal alpha. Public downloads are unchanged.

[Dev504 hardware results](DEV504_HARDWARE.md) cover nine clean timing sessions and 3,280 complete frames on Vita and PSTV. The M09 opening stall did not recur in either repeat. M04 still had an 86 ms first frame and M11 averaged 29.2 FPS on default settings. This remains an internal alpha. Public downloads are unchanged.

[Dev503 hardware results](DEV503_HARDWARE.md) cover eight clean checkpoint exits and 2,703 complete frames. The handheld ran M03. PSTV ran M04, M06, M09, M10 and M11. M09 still paused on frame five in both runs and M11 averaged below 30 FPS. The public downloads are unchanged.

[Dev502 on PSTV](DEV502_CAMPAIGN_TIMING.md) · All nine M03–M11 checkpoint sessions reached EVA and quit cleanly. The recorder counted 3,199 complete renders. M11 showed sustained slow frames. M04 and M11 each recorded one silent mixer buffer during the mission session. These results leave continuous play and the escort outcomes open.

[Dev502](DEV502_SCENE_LOADING.md) was an earlier internal diagnostic alpha. It restores two particle definitions, the campaign transport clip and the M11 skeleton lookups. Assisted routes stopped in M06 and M11. Public releases are unchanged.

[Dev502 on hardware](DEV502_HARDWARE.md) · Both consoles ran M03 and quit through EVA. On PSTV, M10 restored the conversation and objective 1003, then completed a short movement test. M11 movement reached EVA with objective 8, but the opening scene ran below 30 FPS. These are checkpoint tests. Normal progression remains unverified.

[Dev501 hardware tests](DEV501_HARDWARE.md) confirmed movement and an EVA exit on the M03 beach on both devices. PSTV also resumed M10 conversation M10CON064 and showed objective 1003 in EVA. The stationary M08 test reached 10,800 frames with 12.14 MB of video memory free. These are checkpoint tests. Beta readiness remains open.

[Dev501](DEV501_CAMPAIGN_AUDIO_AND_RENDERING.md) combines
late campaign fixes, deferred EVA previews, bounded IMA audio and texture
upload recovery. The 33 ms assisted run finished M03–M11. The 16 ms run
lost Sydney in M06. Public downloads are unchanged.

[Campaign and renderer work](BETA_TEXTURES_AND_PLAYBACK.md) credits the M09
evacuation before victory, corrects M06 and M08 bonus totals, adds DXT3
support and improves movie timing and audio drain. Dev500 was the latest
internal package when those changes were first checked.

[Work after dev500](BETA_CAMPAIGN_AND_ENGINE.md) protects priority dialogue, credits the final M08 objective, restores missing campaign notices and reduces temporary texture memory. The ARM link and host checks passed. Assisted runs still differ at escort objectives. The port remains in alpha and downloads are unchanged.

## Engine and campaign · December 28, 2026

[Dev500](DEV500_ENGINE_AND_CAMPAIGN.md) pages mesh and settings data on demand, shares audio buffers, speeds up grid and weather queries, and fixes EVA map bounds and shared M07 radar markers. The 33 ms assisted host route from M03 cleared eight missions before Sydney died in M11. A run from M07 cleared the finale. This is an internal alpha. Physical performance and unassisted progression remain open.

## Campaign escorts · December 28, 2026

[Dev498](DEV498_CAMPAIGN_ESCORT.md) fixes a stalled prisoner in M04, keycard guidance in M03 and misdirected objective markers in M05. It also restores the engine’s movement status for escort scripts. One assisted host run cleared M03 through M11 at a 33 ms step. At 16 ms Sydney died in M06. Normal play and device performance remain unverified.

## Campaign objectives · December 28, 2026

[Dev497](DEV497_CAMPAIGN_OBJECTIVES.md) fixes the M06 courtyard marker and completion status, six M10 secondary objectives and the M11 rescue marker. Separate assisted host checks covered M03–M11. All nine checks passed at a 16 ms simulation step. At 33 ms the player died in M05 twice before the first contact. M03 covered travel only. The ARM package passed local checks. Physical testing remains paused.

## Renderer · December 28, 2026

[Dev495](PERFORMANCE_HYPOTHESIS_LEDGER.md#dev495-renderer) removes redundant texture state changes and checks one box corner per camera plane when deciding whether to draw a mesh. Host comparisons matched the original decisions across 209,260 cases. The ARM build passed packaging. Hardware testing is paused.

## M02 dam walk · December 28, 2026

[Dev494](DEV494_DAM_WALK.md) is the most recent player build tested on hardware. On PSTV, the M02 dam walk averaged 26.57 FPS, up from 25.52 on dev491. Only three of 21 full seconds reached 30 FPS. In three separate launches from a later checkpoint, the game finished M02 and autosaved on the M03 beach. The player died twice after movement input ended. The third run exited cleanly after walking.

## M02 snowfall · December 28, 2026

[Dev493](DEV493_WEATHER_PARTICLES.md) reduced the time spent updating and drawing snow from 7.27 to 6.01 ms per frame at the M02 dam. With a fixed camera on PSTV, the game averaged 23.68 FPS before and 24.30 FPS after the change across two runs per build. All 1,920 timed frames exceeded the 33.33 ms budget for 30 FPS.

## Analog movement · December 28, 2026

[Dev491](DEV491_ANALOG_CONTROLS.md) corrected analog movement. On PSTV, gentle left and right input now moves the player in M02. Equal forward and right input produced a 45.25° diagonal, up from 12.36°. After 16 light camera nudges, the next walk changed direction by 1.27°. Handheld and vehicle checks remain open.

## Campaign audio · December 28, 2026

[Dev490](DEV490_SOUND_LOADING.md) prepares sounds in order of first use after startup sounds. The PSTV reached M03 from an M02 checkpoint and saved on the beach. Through M03 frame 600, the loader recorded 18 late requests, down from 26. The short walk averaged 30.9 fps versus 32.8 on dev489. Timing varied between runs. Public downloads are unchanged.

## Player build on PlayStation TV · December 28, 2026

[Dev489](DEV489_PLAYER_BUILD.md) used timed controller input on PSTV to take the player from an M02 checkpoint through the score screen and full briefing into M03. The game saved on the beach, accepted movement and quit cleanly. The first test stopped on a delayed log entry. [Dev488](DEV488_MOVIE_FRAMING.md) added a **Square** toggle between full screen and the original 4:3 movie picture. The setting lasts until exit. Dev419 and dev433 remain the public choices.

## Combat camera · December 28, 2026

[Dev487](DEV487_COMBAT_CAMERA.md) corrects horizontal stretch in the original combat camera. PSTV captures in M02 and M03 show more scenery at the sides with the same vertical framing. Check handheld framing, close walls, camera motion and visibility at the new edges.

## Level changes and HUD text · December 28, 2026

[Dev486](DEV486_LEVEL_HELP.md) clears the previous mission’s help text when the next level loads. The M03 beach on PSTV was clear of M02’s completion message. A separate [PSTV run](DEV487_COMBAT_CAMERA.md) verified a clean exit from M03 on dev486. Repeat the HUD check on handheld.

## Campaign movie playback · December 28, 2026

[Dev485](DEV485_MOVIE_PLAYBACK.md) continued from M02 through the score screen and full briefing into M03 on PSTV. The previous mission’s completion text remained visible on the beach.

## M02 objective markers · December 28, 2026

[Dev484](DEV484_OBJECTIVE_HUD.md) keeps the M02 objective icons inside the screen. On PSTV, 11 taps of Select cycled through the markers and back to the first. The PSTV showed the wall for 0.98 seconds before the rooftop appeared. The four host runs reached M03 from checkpoints. Two runs from M13 exhausted their retries.

## Native PSTV gameplay · December 28, 2026

[Dev483](DEV483_PSTV_VIDEO.md) recorded the menus and M02 on PlayStation TV with stereo game audio. The [published clip](https://thegh0stship.github.io/RenegadeVita/#pstv) preserves 522 consecutive gameplay frames at an average of 25.3 fps. Loading and the start of the checkpoint are trimmed. The console returned to dev478 after recording.

## Cinematic loading · December 28, 2026

[Dev481](DEV481_CINEMATIC_LOADING.md) resolved all four short animation names on the PSTV in M02, raising the count from 73 to 77 of 91.

## Adversarial review · December 28, 2026

[Review through dev480](DEV480_ADVERSARIAL_REVIEW.md) · The port owns
the late-write ordering and interrupted replacement logic. Host checks
found inconsistent handling of alternate backup spellings and stale
notifications after a simulated timeout. Neither has a matching hardware
reproduction. The [M02 follow-up](DEV484_OBJECTIVE_HUD.md) covers the
scientist scene and the return of player control.

## Reflections · December 28, 2026

[Dev480](DEV480_CAMERA_NORMALS.md) verified the same normal and reflection results on the host. At the M02 dam, PSTV fallback drawing fell from 3.498 to 3.341 ms per frame. Mean time inside the game loop rose from 41.90 to 42.22 ms.

## Mesh colour comparison · December 28, 2026

[Dev479](DEV479_BATCH_COLORS.md) · At the M02 dam on PSTV, timed work averaged 41.90 ms with the default colour cache and 42.21 ms when mixed batches bypassed it. Fallback drawing took about 3.5 ms per frame.

## Profile deletion · December 28, 2026

[Dev478](DEV478_PROFILE_DELETION.md) was the previous internal player build. On the host, a failed list update left the old bindings and selection intact. The PSTV loaded a profile saved after deletion on the host. Its secondary-only forward binding worked in M02. Deletion on hardware and handheld startup remain open.

## Missing controls · December 28, 2026

[Dev477](DEV477_CONTROL_RECOVERY.md) restored controls. With a missing selected profile, the player moved in M02 and stopped on release. The PSTV retained the list after Quit. Failed saves and secondary-only bindings passed on the host. Handheld verification remains open.

## Indexed drawing · December 28, 2026

[Dev476](DEV476_INDEXED_RENDER.md) is a checkpoint build. At the M02 dam on PSTV, timed work averaged 41.11 ms with the original draw and 40.68 ms with sequential batches.
Keep the change opt-in. All 960 frames missed 30 FPS.

## Control profiles · December 28, 2026

[Dev475](DEV475_CONTROL_PROFILES.md) covered the original deletion path.
The host kept the active profile after deletion and restart. PSTV
loaded M02, returned to the menu and quit with the same settings and
zero dictionary writes. Custom profile deletion and handheld checks
remain open on hardware.

## Snowfall at the dam · December 28, 2026

[Dev474](DEV474_WEATHER_RENDER.md) compared the original and optional weather draws on PSTV.
At the dam on PSTV, timed work averaged 41.27 ms with the original draw and 41.25 ms with camera reuse.
The scalar colour check averaged 42.42 ms of timed work. Keep the original defaults.
Dev473 was the player build for that comparison.
[Dev476](DEV476_INDEXED_RENDER.md) separated direct array costs. Check moving views and handheld frame pacing.

## Quicksave order · December 28, 2026

[Dev473](DEV473_SAVE_ORDER.md) keeps a delayed quicksave from reversing
the slot chosen by a newer manual save. The host reproduced both
loss cases and verified the fix through the real pause timeout.
PSTV preserved B through a quicksave to A. A fresh launch loaded a copy of B.

## Load Game · December 28, 2026

[Dev472](DEV472_LOAD_GAME.md) checks the mission before leaving the current game.
PSTV refused an unsupported map and a missing archive in Load Game.
Both warnings returned to the same slot. M02 resumed with one world
and 419 gameplay frames. No saves changed.

## M02 character rendering · December 28, 2026

[Dev470](DEV470_SKIN_COLORS.md) compared two character colour paths at
the dam on PSTV. Rendering averaged 26.17 and 26.19 ms per frame.
The original path stays enabled. Both runs missed 30 FPS on all
480 measured frames.

## Save recovery and M02 rendering · December 28, 2026

[Dev469](DEV469_SAVE_RECOVERY_AND_M02.md) protects save backups in both menus.
The PSTV loaded a protected M02 save and blocked both overwrite
and deletion in Save Game. Each warning returned to the same row.
The first 120 frames at the dam averaged 25.84 FPS with profiling
off. All 120 exceeded 33.33 ms.

## Save Game and quicksave rotation · December 28, 2026

[Dev468](DEV468_MANUAL_QUICKSAVE.md) preserved a manual overwrite
of quicksave A when the next quicksave wrote B on PSTV. Both files
held the expected 18 M02 objectives. In the same starting position,
120 frames averaged 25.6 FPS with a 42.9 ms p95. Repeat on handheld
and check a cold load of the overwritten save.

## Campaign objectives · December 28, 2026

[Dev467](DEV467_EVA_OBJECTIVES.md) opened M02 on the HUD objective
203 on PSTV. Down selected 202 and Up returned to 203, each with
the matching description. Map markers now use the same position
lookup as the HUD. Check scrolling and marker placement on screen
and repeat on handheld.

## Quicksave feedback · December 28, 2026

[Dev466](DEV466_QUICKSAVE_FEEDBACK.md) routes quicksave results to
the original campaign window. One request during the M03 death
animation on PSTV produced one refusal and one message before
dialog 196. Gameplay continued rendering. Check the display, repeat
on handheld and compare with active mission hints during normal play.

## Native display and Restart · December 28, 2026

[Dev465](DEV465_NATIVE_DISPLAY.md) fixes a desktop console field read
in the original text display and MultiHUD. On PSTV the text display
initialized and rendered. After player death, Restart loaded M03
again and EVA listed two objectives. The host verified that a deferred
autosave stays with the old world. Check legibility and Practice on
both devices and repeat Restart with a slow card.

## Native saves · December 28, 2026

[Dev464](DEV464_AUTOSAVE_WARNING.md) passed the failed-write check on
PSTV. The campaign message window accepted one warning after loading
and the first gameplay frame finished rendering. The previous
autosave survived. On dev462 the same failure produced no message.
Physical readability remains open.

[Dev463](DEV463_SAVE_RECOVERY.md) recovered an intact backup from
beside a damaged primary in slot 93. On PSTV the original menu
loaded the recovered manual slot 01 with control on the first frame.

[Dev462](DEV462_NATIVE_AUTOSAVE.md) handed the M03 autosave to the
background writer. A cold launch restored the player at the same
position. The matched first frame behind the loading screen took
446 ms against 465 ms in dev461. Visible performance, warning
readability and handheld testing remain open.

## Dev461 follow-up · December 28, 2026

The [campaign pilot](DEV461_CAMPAIGN_CONTINUITY.md) verified 13 pairs of host saves.
Ten linked stages across two host builds carried four ranks into M04.
Four fresh runs stopped earlier. At the rally the game counted the
player and two prisoners. Verify the third prisoner's entry before
claiming a rescue. PSTV cold-loaded an M03 manual save with both
pending objectives. The player build and public downloads are unchanged.

## Dev461 internal player build · December 28, 2026

[Rank recovery and campaign checks](DEV461_RANK_RECOVERY_AND_M02.md) verified a retry after a
temporarily inaccessible profile became readable on the host.
On PSTV, choosing No after two failed writes preserved the original rank through a cold launch. Both unassisted host runs targeting M03 from New Game ended in M02 after ten retries, at goals 17 and 15. The M03 inventory comparison still fails for
three files from the same saved moment. Public downloads are unchanged.

## Dev460 internal player build · December 28, 2026

[Score and campaign tests](DEV460_ZONE_AND_RANK_RETRY.md) cover a new rank retry and the original
M02 zone-entry callbacks. PSTV retried a failed rank write and kept M02 rank 2 and M13 rank 3 after a cold launch. The host verified both M02 entries in eight saved-start runs. All four fresh host profiles stopped earlier
in M02. Public downloads and the alpha designation are unchanged.

## Dev459 internal player build · December 28, 2026

[Profile recovery](DEV459_PROFILE_RECOVERY.md) now blocks writes after
a failed restore and protects a backup beside a damaged primary.
PSTV retained M02 rank 2 and M13 rank 3 after removing the temporary starting save and restarting the game. The assisted host campaign saved 12 ranks. The four new
unassisted profiles reached M02. Three timed out on goal 24. One
ended in player death. Public downloads are unchanged.

## Dev458 internal player build · December 28, 2026

[Dev458](DEV458_SAVE_IDENTITY.md) uses the loaded world for the mission rank
when starting from a save. Three host runs earned M02 rank 3 even
when the starting slot was removed or replaced. PSTV loaded M07 from slot 03 after the player died in M03 from slot 02.
A fresh unassisted campaign and handheld testing remain open.
The [eight-hour review](DEVELOPMENT_2026-12-28_0708.md) records the
release decision. Public downloads are unchanged.

## Dev457 internal player build · December 28, 2026

[PSTV tests](DEV457_RESTART.md) verified Restart after player death in M03
on dev457 and mission failure in M07 on dev456. The native loader retains
the verified level name even if an earlier metadata read fails. The
test pilot now requests a walking path when it leaves a vehicle.
All four fresh profiles reached M02. Two reached 405117. None finished
M02. Public alpha and prerelease downloads are unchanged.

## Dev456 internal player build · December 28, 2026

The [host comparison](DEV456_LOAD_REQUEST.md) counted two calls to validate
and start one save on dev455 and one of each on dev456. PSTV suppressed
duplicate callbacks on both the first M07 load and a reload after mission
failure. Three fresh host profiles reached M02 goal 11 and reloaded the
same driver seat. The uneven timing run stopped in M01. The public alpha
and prerelease downloads are unchanged.

## Dev455 internal player build · December 28, 2026

[PSTV recovery](DEV455_LOAD_RECOVERY.md) took one Quit after M03 death,
compared with two on dev454. M07 failed at frame 7,075 without player
death. Dialog 197 led to Load Game, cancellation and a clean exit with one
Quit. Both original saves and three configuration files were preserved. The
host passed two separate campaign handoffs and caught a repeatable
inventory mismatch on a standalone M03 cold load. A later PSTV check
reloaded the original M07 slot from dialog 197. Restart and handheld
recovery remain open.

## Dev454 internal player build · December 28, 2026

On PSTV the game [rejected a quicksave during death](DEV454_DEATH_RECOVERY.md)
in M03 before opening dialog 196. Both saves stayed intact and Quit
ended cleanly. A separate host run from an older checkpoint won M02
and entered M03 with rank 3. A fresh profile completed 203 but died
before 400192. Handheld recovery, mission failure and the unassisted
campaign remain open. Public downloads are unchanged.

## Dev453 internal player build · December 28, 2026

The shared save check now rejects a dead, destroyed or absent player.
On PSTV, dev453 saved and reloaded M03 at 45 health. All 21
inventory values matched between the two native saves.
The [recovery report](DEV453_RECOVERY.md) also records the
dev452 PSTV Load Game test after death. The host carried two earlier
ranks through an M02 save and three successful continuations through
objective 203. No fresh run passed M02. Public downloads are unchanged.

## Dev452 internal player build · December 28, 2026

PSTV loaded the M03 village checkpoint, saved to the next free
slot and restored control on a fresh load of that save. All three
objectives and four script fields matched. One inventory value
changed from 0 to 12, as on the host.

[All 12 campaign maps](DEV452_SAVE_VALIDATION.md) passed a host
save interruption during pending script events. Deletion rejects
directory-style names before testing the pending slot. The game
remains in alpha. Public release and prerelease downloads are unchanged.

## Dev451 internal player build · December 28, 2026

PSTV created a manual M02 save through Empty Slot and loaded it
in a fresh process. The file kept both keys and all 23 objectives.

[Save Game](DEV451_SAVE_MENU.md) reserves unreadable files and
recovery copies when picking a free name. Both menus guard pending
quicksaves. The host reproduced both prior failures before the fix.

Dev450 PSTV completed the [M02 scientist sequence](campaign/M02_READINESS.md)
from a host checkpoint. Two dev451 host continuations won M02 and
completed [M03 secondary 1002](campaign/M03_READINESS.md) before
the player died at goal 20. One later save retained the original
loader's inventory conversion and failed the exact host comparison.
The port remains in alpha. Public downloads are unchanged.

## Dev450 internal player build · December 28, 2026

PSTV restored a missing M03 save at startup and loaded it through the original menu. The [startup recovery check](DEV450_SAVE_RECOVERY.md)
also restored each of 12 fresh host saves before admission, leaving
the partial files unchanged. The [dev449 PSTV sessions](campaign/M03_READINESS.md)
preserved both opening M03 objectives across a cold restart.

The [campaign pilot](campaign/CLAUDE_INTEGRATION_REVIEW.md) now checks
assistance, mission counts, timing and player state at handoffs. The
33 ms assisted host run saved 12 ranks. Of three unassisted profiles,
two reached M02 and one stopped in M01. The port remains in alpha.
The handheld, presentation, sustained play and lifecycle checks remain
open. No public downloads changed.

## Dev449 internal player build · December 28, 2026

The [save compatibility test](campaign/M02_READINESS.md) restored six
previously rejected host loads and checked 40-byte and 44-byte path
records. All six runs subsequently stopped before 400192. The host
reached M03 from a different, earlier save and stopped at goal 15.
PSTV loaded the older host format, saved A and in a separate process
loaded A and wrote B. Both native saves loaded back on the host.
On [M03](campaign/M03_READINESS.md), the original PSTV autosave
restored at the beach. A native save confirmed primary 1000 and
EVA then selected secondary 1001.

On dev448, PSTV verified both sides of the dam event and a cold
quicksave reload. A separate late save led to an original M02 win,
rank 2, natural movie completion, [M03 control](campaign/M03_READINESS.md)
and autosave. This is an internal alpha. The public downloads are
unchanged. A continuous campaign, visual and audio quality and the
handheld controls still need player testing.

## Dev447 internal player build · December 28, 2026

In a separate [PSTV controls test](campaign/M02_READINESS.md), Triangle
triggered the original vehicle exit. The player resumed from EVA and
moved on foot. The updated host pilot now compares a checkpoint on
either side of that action using the same starting save.

PSTV verified [quicksave rotation](DEV447_QUICKSAVE_ROTATION.md)
across a configuration failure and a fresh launch in M02. The second
process preserved the newest file. Both sessions quit cleanly.

The [host pilot](campaign/CLAUDE_INTEGRATION_REVIEW.md) now checks
the restored driver's seat and rejects an absent waypoint as evidence
of arrival. All three unassisted campaigns restored the first two
ranks and reached [M02](campaign/M02_READINESS.md). All 12 M02
attempts ended in death. The port remains in alpha.

## Dev446 internal player build · December 28, 2026

PSTV reached [M01 primary 106](campaign/M01_READINESS.md) from a beach
autosave. Objectives and Map opened on the requested tabs. Circle
resumed twice and movement continued. Quit completed cleanly. Two
saves and three configurations were unchanged. Handheld verification
of the touch drag fix, visual quality and audio are pending.

PSTV then loaded an unassisted [M02 checkpoint](campaign/M02_READINESS.md)
with the player in a vehicle. The engine registered stick input and
release. The session ended cleanly and the original files matched.
All six cold host reloads retained the saved vehicle ID.

Two unassisted host campaigns completed M13 and M01 with retries and
restored both ranks in M02. Both ended on the road to the dam. The
16 ms run ended in M01. The [beta assessment](campaign/BETA_READINESS.md)
remains open. See [build state](BUILD_STATE.json) for evidence hashes.

## Dev445 internal player build · December 28, 2026

PSTV loaded the exact [M08 file](campaign/M08_READINESS.md) rejected
by dev444. It also returned control on three same-process loads of a
fresh four-byte checksum save. Both repeats had the same free VRAM at
frame 120. A separate [M11 session](campaign/M11_READINESS.md) finished
from an assisted late checkpoint. Rank 4 and the movie unlock survived
Quit. The finale reached EOF after 5,433 frames, with six dropped.
The original saves and configurations matched their backups after cleanup.

The revised [host pilot](campaign/CLAUDE_INTEGRATION_REVIEW.md) earned
both M02 keys. Assisted campaigns at 33 and 50 ms each finished all
12 missions with no teleports or skipped goals. The 50 ms run needed
three M07 retries. A third run at 16 ms finished with four teleports,
one skipped goal and an M11 retry. Three unassisted runs finished the tutorial. Three
unassisted campaign attempts reached M01 and died before the terminal.

All 262 focused tests, 711 ARM steps and 18 manifest checks passed.
The canonical build retained the dev318 integrated host log. Vita3K
verified installation without launch. The handheld was untouched.
[Beta remains open](campaign/BETA_READINESS.md) for unaided play,
content, hardware presentation, recovery and lifecycle. Public builds
remain dev419 and the dev433 prerelease.

## Dev444 internal player build · December 28, 2026

The [integration review](campaign/CLAUDE_INTEGRATION_REVIEW.md) found
that earlier host campaign wins could hide rank write failures. After
the runner created the missing configuration directory, two fresh
assisted campaigns completed all 12 missions, reloaded progress across
11 handoffs and returned to the menu with 12 saved ranks each. Neither
skipped a goal. The 33 ms run used no teleports and the 50 ms run used
one in M02. Both used gameplay assistance and skipped the finale movie.

Dev444 passed 230 focused tests, 711 ARM steps and 18 checksums. The
canonical build reused the dev318 integrated host log. Vita3K verified
the installed executable without launch. PSTV returned control after
two [M08 death restarts](campaign/M08_READINESS.md) near spawn. The
handheld was untouched. Longer movement tests and an unaided physical
campaign through the ending remain open. Development stays in alpha.

## Dev443 player build · December 28, 2026

Dev443 fixes the original ladder coordination bounds and preserves
the cause of a reload after the ordinary log cap. It passed 711 ARM
steps and 18 checksums. Vita3K verified the installed executable without
launch. The build reused the dev318 integrated host log.

The PSTV restored an archived tutorial save through Load Game. Player
control returned and the final objective became pending at frame 2,556.
The checkpoint starts beyond the ladder and leaves the ending untested.

Four fresh host tutorials completed without assistance and recovered
the selected lessons. Four archived saves also reached the end on the
host. The [integration review](campaign/CLAUDE_INTEGRATION_REVIEW.md)
explains which parts of submission 201 were adopted. The separate
[M08 comparison](campaign/M08_READINESS.md) records four PSTV death
restarts and a larger memory drop on moving handheld routes.

## Diagnostic checks after dev442 · December 28, 2026

The development benchmark now coordinates both sides of a mutex handoff.
The device-text exception test checks for its retail archives before
reading them. All 20 focused tests passed with local data and the
retail-free run skipped only the five data-dependent checks. The
[integration review](campaign/CLAUDE_INTEGRATION_REVIEW.md) records the
CI failures, repeat tests and ARM object checks.

## Dev442 work · December 28, 2026

The [Claude integration review](campaign/CLAUDE_INTEGRATION_REVIEW.md)
tracks the imported baseline and decisions on all 31 later submissions.
Dev442 preserves the tutorial's completed final objective across delayed
speech and old saves. Load Game keeps the session open when a selected
slot is still being written. The development pilot now recognizes boarding
while steering into a lift. It is excluded from the dev442 player build.

The host completed three fresh M00 runs and four archived tutorial
reloads without assistance. One run repeated Sydney's lesson. Two
assisted cold M02 handoffs reached M03. Fresh unassisted M02 and M08
attempts ended in player deaths. The handheld restored both M02 saves
on diagnostic dev441 with local input, then returned to dev440.
The dev442 PSTV player build loaded the same cinematic save through
the original menu. [Control returned and the objective count advanced](campaign/M02_READINESS.md).
The [PSTV M08 series](campaign/M08_READINESS.md) separates dev440 EVA
reloads from dev442 death restarts. The moving route remains open.

All 711 ARM steps and 18 manifest checks passed. Vita3K verified the
installation without launch. Packaging retained the dev318 integrated
host log. Current focused tests and mission runs are recorded separately.
Dev419 and dev433 remain the public and prerelease packages respectively.

## Dev440 work · December 27, 2026

The asynchronous log flush now has a five-second default deadline.
It preserves queued bytes on timeout, returns quickly on repeated calls
without progress, and never reports a failed writer as durable. A live
timeout avoids direct fallback I/O. Direct file operations retain their
original blocking APIs.

An opt-in frontend probe times the existing controller and touch reads
without changing sampling. Ten focused tests passed, including sanitizer
checks and eleven input scenarios. The package passed 711 ARM steps,
18 manifest checks and Vita3K installation without launch. PSTV restored
M01, ran 503 frames and quit cleanly with unchanged saves and configuration.
The final log was stable after exit.

Handheld measured a 645.584 ms front-touch read during the 650 ms injected
Start and 266.573 ms during Circle. The controller read was short and the
intro saw no Start. After Circle failed to open Quit, the title was stopped.
The profile flag was restored absent and all saves/configs were unchanged.
This measures the delayed call and supports the broker contention lead;
it does not establish mutex ownership or ordinary physical-input behavior.

On PSTV dev439, a forced quicksave commit failure left the original saves
and preference state intact. A normal retry saved slot A and a fresh
process loaded it. All three sessions quit cleanly.

## Dev439 work · December 27, 2026

Drop notices now wait until a wrapped complete log line has finished.
The new regression fails against the old header. All five logger tests
passed with ASan/UBSan and TSan. Dev439 passed 711 ARM steps, 18 manifest
checks and Vita3K installation without launch. PSTV returned to the same
process after the application round trip, ran at least 2,040 resumed
combat frames and exited through EVA and Quit. Both saves were unchanged.
The hardware run did not induce logger overflow or system standby.
Notice placement does not identify an exact drop offset, and notice
durability and blocked-writer flush deadlines remain separate work.

Dev438 passed a PSTV application round trip while paused in EVA, using
the same process and one application resume. Clean Quit and unchanged
saves followed. Handheld's movie reader saw no Start during a bounded
injected press, with a correlated 40-vblank polling gap. Input transport
remains under investigation.

## Dev438 work · December 27, 2026

Selected saves now require each registered mandatory subsystem exactly
once before the current session ends. Optional and unknown chunks remain
allowed. The check uses local state and does not run subsystem loaders.
The pilot also waits when an escort is missing, dead or being removed,
leaving the original mission script to decide failure.

The corrected autosave probe passed 1,637 factories and 2,353 saved fields.
All 12 campaign saves reloaded in fresh host processes with matching
binary, save and log hashes. The package passed 711 ARM steps, 18 manifest
checks and Vita3K installation without launch. PSTV restored the existing
M01 autosave, ran 366 gameplay frames and exited through EVA and Quit.
Both saves were unchanged. Malformed saves were tested on the host.
PSTV passed dev437 M01 reload, EVA exit and Quit with unchanged saves.

## Dev437 integration review · December 27, 2026

The [archived-work review](campaign/CLAUDE_INTEGRATION_REVIEW.md) maps the
imported baseline and later submissions to the Beta requirements. A new
assisted host run completed 12 missions and 11 original handoffs in one
process, including restarts and player-state restoration.

Dev437 adds a guard when ending a rejected conversation whose definition
is missing. Twenty focused sanitizer checks passed. The ARM package passed
711 steps and 18 manifest checks. Vita3K verified installation without
launch. Physical acceptance remains open.
The separate PSTV check restored M01, ran 358 gameplay frames and
exited through EVA and Quit with both saves unchanged.

## Dev436 work · December 27, 2026

The selected-save check now rejects invalid subsystem lengths in older
saves before the current session ends. Twenty-four focused checks passed
with copies of 16 real saves. All 12 campaign saves reloaded in fresh
host processes. The 711-step ARM package passed 18 manifest checks and
Vita3K installation without launch. PSTV restored its M01 autosave,
ran 302 gameplay frames and exited through EVA and Quit. Both saves
were unchanged. Visual and audio acceptance remains open.
See [Beta readiness](campaign/BETA_READINESS.md)
for the remaining save-content and hardware gates.

## Dev435 work · December 27, 2026

The direct-client purchase diagnostic now requires development checkpoints.
A rejected save after the score screen requests the same notice as a
rejection in the main menu. The M00 host checks now account for the
translucent draw order and shutdown framebuffer restore. Both regular and
sanitized probes passed. See the
[Beta review](campaign/BETA_READINESS.md) for both host runs and the
dev434 handheld M02 and PSTV M13 to M01 save checks.

## Dev434 internal candidate · December 27, 2026

Failed quicksaves now report an error. A second request while the first
write is still pending gets a separate message. An unreadable save can
trigger a notice before level loading. With development checkpoints off,
startup ignores leftover input replay, capture, script coverage and tutorial
benchmark requests. The package passed ARM and Vita3K installation checks.
The direct-client purchase diagnostic remained enabled in this build.
See [Beta readiness](campaign/BETA_READINESS.md) for the outstanding gates.

## December 27, 2026

[Dev419](../docs/INSTALLING.md) remains the main download. The [dev433 prerelease](../docs/releases/A3.5-dev433.md) reports unassisted M13 completion on PSTV. Handheld M08 and M11 worst frames were shorter on different routes, with no consistent average improvement. M08 restart memory loss needs a longer test. Full campaign completion remains open.

## Dev419 · 2026-12-23

The PS Vita reached the main menu after the owner confirmed the paused
startup checks. Both loose TTF paths were absent at the retail root.
The engine read 30,093 bytes of Regatta and the fallback Arial file matched
the PC copy by SHA-256. All 30 glyph probes passed. The startup display
checks individual paths before the engine resolves fonts.

The executable carries 18 version-matched vitaGL programs. This handheld
already had all 18. No cold-cache hardware timing, gameplay speedup or
resolution of issue #15 has been established. This is a development build.

## Dev414 · 2026-12-21

PSTV M01 prepared w_chem in 12 ms. First frames fell from dev411's 447/446 ms and 33 reads each to 421/420 ms and 25 reads each. The next largest first-frame W3D request was w_gren. No sustained FPS gain established. Both matched 480 intro markers and 38 X1C/X1H commands. Trial A matched 80 X1A commands. B logged 78 in order. Two scheduled Apache 02 destruction commands were unverified when the trial ended.

## Dev413 · 2026-12-21

Dev413 improved PSTV M01 first-frame reads from 33 to 29 twice. Three M13 ambush voices served from RAM. A later engineer line still took 844 ms to read. Handheld and full campaign acceptance remain open.

## Dev412 · 2026-12-21

PSTV M01 and M13 showed no repeatable mesh gain from replacing byte-to-float divisions. Rejected the dev412 renderer experiment. Exact nested mesh times now appear in frame_budget_report.py with --workload-frames.

## Dev411 · 2026-12-21

PSTV dev411 prepared eight aircraft sounds in M01. Both fresh trials used all eight, with one late flyover frame each. The debug replay reloaded the assets in the same process. Death-menu restart, campaign completion, pixels and handheld remain unverified.

## Dev410 · 2026-12-20

Dev410 M01 PSTV read all ten observed aircraft scripts from RAM in each trial. Matched 80/88 command texts against the installed archives. Flyover window worst frames 77/59 ms. One output starvation in A. Fresh sessions only. No uninterrupted playthrough or handheld test.

## Dev409 · 2026-12-20

Dev409 served two and three M01 medium explosion requests on PSTV. Both runs retained 480 intro markers and 18 X1C commands. Exact immediate mesh pass timing averaged 3.82 ms per frame over frames 361–4200. Run B froze for 1.85 seconds around nine aircraft script reads. Overall pacing, handheld and full playthrough remain open.

## Dev408 · 2026-12-20

Dev408 prepares seven M01 concrete footstep alternatives using the mission cache. PSTV stpccw3.wav read took 17 µs versus 6667 µs in dev407. No consistent overall frame time improvement. M13 retained five snow requests. Separate launches do not verify natural transitions. No handheld or retail comparison.

## Dev407 · 2026-12-20

Dev407 limits M01 phase sync requests to trace boundaries. Both PSTV runs matched 480 markers and 18 logged X1C commands with 46/47 writes by frame 120 versus 86/88 on dev406. A 455 ms initial hitch remains. No general FPS, handheld or mission completion claim.

## Dev406 · 2026-12-20

PSTV dev406 reached M13 control twice and matched 18 M01 intro commands twice. None of 14 slow reads overlapped campaign recorder activity. Five coincided with runtime log writes. No general frame pacing gain established. Internal user storage unavailable for comparison. No handheld or campaign completion claim.

## Dev405 · 2026-12-20

Dev404 and dev405 were rejected material reuse experiments. The source renderer and idle PSTV are back on dev403. Dev405 reduced M01 mesh time but both experiments missed more combined M13 ambush frame budgets than dev403. The retained profiler supports --workload-frames FIRST LAST. No new release or handheld test.

## Dev403 · 2026-12-20

Dev403 prepared three original first-person camera animations and the two measured intro effects. Both PSTV launches per mission consumed the prepared sound. M01 first 119 intervals took 4.24/4.26 s. M13 had three and eleven frames above 100 ms. No overall smoothness gain established. First-use storage delays remain in both missions. No handheld or mission completion claim.

## Dev402 · 2026-12-20

Dev402 batched development log writes at the existing sync deadline. Two PSTV M13 trials recorded 107 writes each from frame 120 to 5160 versus 270/275. Worst frames fell to 346/344 ms. Ambush and first-use stalls remain. Both M01 trials matched 18 recorded intro commands. One had a 575 ms explosion hitch. No handheld or mission completion claim.

## Dev401 · 2026-12-20

Dev401 served both M13 music requests in each PSTV run. The track read took 1.51/1.57 ms after about 48 ms of preparation. Both runs returned control with the rifle. Separate storage stalls reached 1089 ms. No sustained FPS gain established. Handheld, retail comparison and full campaign completion remain open.

## Dev400 · 2026-12-20

Dev400 PSTV M13 played the four prepared patrol lines. The two previously slowest reads took 15–24 µs. Both runs still had a 951 ms hitch during the scripted rifle and music handoff. No general FPS gain, natural campaign completion or handheld acceptance.

## Dev399 · 2026-12-20

Dev399 PSTV ran M13 and restarted into M01 by debug replay. Both frame profiles start cleanly. The 18 M01 intro commands matched dev397. M01 recorded one starvation by frame 120. This does not verify a campaign win, natural transition or handheld behavior.

## Dev398 · 2026-12-20

Dev398 resolves invariant WW3D shader and texture slots once per pass. Host draw equivalence passed. Two PSTV M13 runs reached control with both engineers and the rifle. No demonstrated FPS gain. The handheld remains untested on this build.

## Dev397 · 2026-12-20

Dev397 PSTV reduced model loading around M13 rifle selection to 63/62 ms from 176/179 ms. Whole-route FPS varied and a 638 ms stall remains. M01 intro command sequence matched dev393. All 12 early desktop save/reload cases passed. Handheld and full campaign validation remain open.

## Dev396 · 2026-12-20

Dev396 PSTV M13 averaged 46.38/46.82 engine FPS through frame 5160 after single-material reuse. Two runs recorded 36/40 frames above 50 ms. No full campaign or handheld acceptance.

## Dev395 · 2026-12-20

PSTV M13 two trials. All eight watched scopes returned in 86 windows. Immediate mesh passes cost 8.12/8.97 ms in frames 2161–2280. No performance acceptance. One audio starvation and one separate 779 ms positional read remain open.

## Dev394 · 2026-12-20

PSTV M13 reached control twice. Reading 4 KiB stream headers positionally reduced measured seeks. Overall frame misses were similar and one trial had nine frames over 100 ms. Both post-HUD camera poses matched dev393. No handheld deployment or campaign completion test.

## Dev393 · 2026-12-20

Dev393 is installed on PSTV. Both M13 trials returned control with both engineers present. M01 returned all 18 intro commands. Four post-HUD captures matched dev392 camera poses. The sustained M13 slowdown and a 966 ms seek-heavy hitch remain open. No handheld or full campaign acceptance.

## Dev392 · 2026-12-20

Four post-HUD PSTV snapshots returned valid world transforms and aim points in M13 and M01. Dev390 and dev391 camera matrices were invalid. One M13 frame spent 831 ms on a soldier idle clip. No handheld or full campaign acceptance.

## Dev391 · 2026-12-20

M13 PSTV loaded all 112 soldier animation variants. First-frame W3D time fell to 32 ms on both runs. Overall late counts varied. The separate camera compile flag defect remained.

## Dev390 · 2026-12-20

PSTV M01 consumed both original Chinook waves. M13 reached control. M01 camera evidence failed because the gameplay boundary lacked the per-source development definition. Images remain valid, pose fields do not.

## Dev389 · 2026-12-20

PSTV M13 vertex table scratch reduced from 48084 to 44700 bytes. 212 and 209 late frames through 5160. Camera and script timing were not identical. No guaranteed FPS gain.

## Dev388 · 2026-12-20

PSTV prepared 37 M13 and 28 M01 prototypes from authored names. Both M13 engineers arrived and control returned. M01 reached the beach. Two frames retrieved per scene. No full mission or handheld acceptance.

## Dev387 · 2026-12-20

Dev387 prepares the campaign track selected by WWAudio. Two PSTV M01 runs consumed the prepared image, shifting about 296 ms to loading. Through 4200 frames, 42 and 44 missed budget versus 132 and 134 on dev385. A 1.226 s helicopter audio stall remains. M13 verified separately.

## Dev386 · 2026-12-20

Dev386 moved M01 intro syncs to the log writer and grouped development writes. On PSTV 20 of the first 120 frames missed the 30 FPS budget on each launch, down from 120 and 119 on dev385. No consistent M13 improvement. No whole-mission acceptance.

## Dev385 · 2026-12-20

Dev385 PSTV M13 measured 180–190 seeks versus 400–411 on dev384 in 5160 frames. Two post-HUD frames retrieved. Combined read and seek time varied and two starved output buffers occurred on the repeat. No general FPS or retail acceptance.

## Dev384 · 2026-12-20

Dev384 moved the beach track read into M13 preparation on both PSTV runs. First frame 448–454 ms, down from 735–738 ms at a cost of 284 ms in preparation. One starved output buffer on the repeat. No claim of better sustained FPS.

## Dev383 · 2026-12-20

PSTV dev383 now distinguishes the worst frame's I/O from the window's peak read. M13 sound preparation reduced measured late resident loading time in two trials, but more frames missed budget. Public adoption deferred.

## Dev382 · 2026-12-20

PSTV M13 dev382 traced WWLib fread and positional reads on the game thread. Of 24 calls above 33.333 ms across two matched launches, 12 had no other tracked activity. The peak read and worst frame can differ within a window.

## Dev381 · 2026-12-20

Dev381 served 17 first-frame sniper reads from RAM on each of two PSTV M13 launches. First frame 733–745 ms versus 865–881 ms on dev380, plus 8 ms preparation. Overall FPS improvement unproven. Severe later stalls persist.

## Dev380 · 2026-12-20

PSTV M13 tracked all 48 unsuccessful outer WW3D requests on both launches. Seventeen direct sniper probes found the file but returned false. The parent probes also failed. Availability does not establish a valid prototype.

## Dev379 · 2026-12-20

PSTV M13 dev379 registered all four measured prototypes and reused the prepared explosion sound on both launches. Late-frame named W3D time fell, but frame misses persisted and one run logged a silent write. Two post-HUD images verified the canyon, rifle and HUD only. No physical handheld or campaign completion claim. See PERFORMANCE_HYPOTHESIS_LEDGER.md.

## Dev378 · 2026-12-20

PSTV M13 and M01 trials confirm independent cached footstep reads. Named WW3D timing now links and reports actual request names. Two requests took 932 ms on M13 frame 3580. Next measure loading explosion prototypes before control. See PERFORMANCE_HYPOTHESIS_LEDGER.md for costs and limitations.

## Dev377 · 2026-12-20

Dev377 isolated the surface sound cache. The original asset manager lacked the development compile definition, so named timing was unavailable in this build.

## Dev376 · 2026-12-20

Dev376 positional reads remain experimental. In two standalone PSTV M13 runs and one M01 run, 207 whole members read without fallback in matched windows. Sound load time declined versus dev375 but total lateness varied. M13 stalled one frame after player control returned both times. No handheld, retail visual or campaign completion claim. See PERFORMANCE_HYPOTHESIS_LEDGER.md.

## Dev375 · 2026-12-20

PSTV M13 recorded 2.715 s in reused archive positioning during slow frames. No silent mixer writes at 5160, but 20 frames over 100 ms. No speedup established. One standalone PSTV M01 run passed aircraft cleanup and produced three post-HUD beach images. Campaign progression, handheld behavior and retail comparison remain open. See PERFORMANCE_HYPOTHESIS_LEDGER.md and campaign/M01_READINESS.md.

## Dev374 · 2026-12-20

Dev374 development campaign archive reuse reduced long stalls on two quiet PSTV M13 runs. Shorter misses were mixed and silent writes rose. No release or handheld acceptance. See PERFORMANCE_HYPOTHESIS_LEDGER.md.

## Dev373 · 2026-12-20

Dev373 PSTV M13 used six prepared troop reads. Matched late-frame excess improved but 50 ms count worsened. Archive stalls and one silent write remain. See campaign/INPUT_AND_AUDIO.md.

## Dev372 · 2026-12-20

PSTV dev372 resolved WWAudio member names and six load phases. File operations dominated late resident loads. See PERFORMANCE_HYPOTHESIS_LEDGER.md.

## Dev371 · 2026-12-20

Dev371 measured 6000 PSTV M13 frames. Resident sound file operations blocked multiple late frames. Archive member identity remains unresolved. See PERFORMANCE_HYPOTHESIS_LEDGER.md.

## Dev370 · 2026-12-20

Dev370 PSTV opening dialogue read time fell from 156589 to 981 µs across six lines. Initial preparation took longer. Full campaign and retail comparison remain open.

## Dev369 · 2026-12-20

PSTV M13 reached control with six low-queue recoveries and no silent writes through frame 5160. Audible quality and campaign progression remain open.

## Dev368 · 2026-12-20

[PSTV M13](campaign/M13_READINESS.md) loaded without automatic image
writes. Diagnostic captures retained the full-screen image. The median
of three gameplay bundle writes fell from 9.848 s to 1.231 s. Remaining
[handoff hitches and audio gaps](campaign/INPUT_AND_AUDIO.md) block
performance acceptance. No handheld or full playthrough evidence.

## Dev367 · 2026-12-20

[M06](campaign/M06_READINESS.md) recovered two pending Mendoza
cleanup callbacks after host reload. [M13 on PSTV](campaign/M13_READINESS.md)
reached player control and returned loading and gameplay images. Six
post-start frames exceeded 500 ms. No handheld or full campaign acceptance.

## Dev366 · 2026-12-20

[M02 area objectives](campaign/M02_READINESS.md) now recheck interrupted
defender reports after reload and ignore reports from dead units. All
40 stationary scenarios and four M03 handoffs passed on the host.
Movement away from the trigger and physical play remain unverified.

## Dev365 · 2026-12-19

[M02 camera recovery](campaign/M02_READINESS.md) now retains return
zoom across process restarts. Nine assisted same-process runs and four
fresh-process handoffs passed, including one older save using default
zoom. All twelve maps passed short host reloads. Visual fidelity and
normal physical progression remain open. No device deployment.

The [campaign Beta review](campaign/BETA_READINESS.md) records 206
unresolved resource pairs after correcting an audit offset. Keep the
campaign in alpha pending content review and natural hardware progression.

## Dev364 · 2026-12-19

[M07 resistance recruitment](campaign/M07_READINESS.md) survives an
immediate host save after Use at 16, 33 and 50 ms. All nine assisted
cases passed. Existing saves that already lost the signal require a
pre-interaction save. Natural objective progression and physical
acceptance remain open. Vita3K verified installation without launch.

## Dev363 · 2026-12-19

[M01 detention](campaign/M01_READINESS.md) now recovers a logical
gate signal interrupted by saving. In 21 assisted sanitizer runs, all
three immediate gate reloads finished and all six prisoner deaths
produced the original mission failure. Previously stranded saves lack
the recovery timer. Physical acceptance and the separate Hand of Nod
escort investigation remain open. Vita3K verified installation without launch.

## Dev362 · 2026-12-19

[M03 vehicle sound preparation](campaign/M03_VEHICLE_AUDIO.md)
moves the first reads of three vehicle sounds into loading on the
tested host route. Each of three assisted M02 handoffs preserved
inventory and vitals. Host median buffer load fell from 2.22 ms to
0.040 ms. The tradeoff is added loading work and temporary memory.
The development package installed in Vita3K without launch.
Campaign beta, visual fidelity and physical performance remain open.

The initial dev362 link left 2,476 bytes for 4,188 bytes of SCE metadata.
VitaSDK aborted at step 693. The Vita target now defines
`__sce_headroom=0x2000` before the linker aligns writable data.
A separate relink of the same objects moved writable data from
`0x818a0000` to `0x818b0000` and converted successfully. Keep the
failed 225104 artifacts distinct from the rebuilt 225733 package.

## Dev361 · 2026-12-19

WWAudio now reuses [verified bare filenames](campaign/REPEATED_SOUND_LOOKUP.md)
on a stable factory. The paired host comparison eliminated 1,536 duplicate
lookups. Cold 3D loading and Vita timing remain open. The [campaign
beta review](campaign/BETA_READINESS.md) keeps the project in alpha.
Dev361 is a development package with checkpoint navigation enabled.
Vita3K installation verified the SELF. No emulator launch or Vita test.

## Dev360 · 2026-12-19

The [shared spawner](campaign/M04_READINESS.md) now returns safely
when actor creation fails. Both M04 mess-hall replays preserved counts
across reload and then produced a soldier. The [campaign review](campaign/BETA_READINESS.md)
records assisted success in M04, M07 and both M09 map versions.
The native package passed Vita3K readback without launch. Physical
play, performance and content acceptance remain open.

## M05 host follow-up · 2026-12-19

The [park and inn replay](campaign/M05_READINESS.md) verified six
reinforcements across two checkpoint timings on the sanitizer host.
The [beta review](campaign/BETA_READINESS.md) separates the displaced
DAT control from the active park script. No device or VPK changes.

## Dev359 · 2026-12-19

The [placed M02 and M10 door](campaign/M02_PLACED_PANELS.md) uses
PWR_GLASS_DOOR. This corrects the dev358 sample identification.
Dev359 orders adjacent mixed panels and draws eligible solid faces
before glass. Host coverage passed. The [campaign beta review](campaign/BETA_READINESS.md)
remains open pending content parity and physical play.

## Dev358 · 2026-12-19

[Dev358](campaign/M02_MIXED_GLASS.md) applies WW3D depth order to
single-pass rigid meshes marked for sorting with per-face shaders.
The rotating power-plant door passed both host overlap fixtures.
All 12 campaign maps passed short host save and reload checks.
The open lift, gantries, physical glass visibility and frame costs
still require investigation.

## Dev357 · 2026-12-19

[Dev357](campaign/HLOD_SIBLING_LOAD.md) avoids reparsing an already
loaded model for missing sibling parts during one HLOD construction.
Host interactive WW3D now loads vehicle light definitions as on Vita.
All 12 campaign maps passed fresh sanitized host save and reload checks.
Vita3K verified the installed SELF. Physical performance and natural
mission completion remain open.

## Dev356 · 2026-12-19

[Dev356](campaign/INPUT_AND_AUDIO.md) preserves completed bytes across
split archive reads, rejects incomplete WWAudio stream headers and keeps
development controls held through unchanged polls. Input profiling now
separates controller, touch, development I/O and WWUI. Vita3K verified
the package. M13's physical hitch and audio starvation remain open.

## Dev355 · 2026-12-19

[Dev355](campaign/M11_READINESS.md) restores the first-floor Obelisk
effects on return and prevents accumulating exterior audio timers.
Assisted M11 checkpoint runs finished at 16 and 33 ms. At 50 ms Sydney
could stop alongside an idle Havoc on the second lift after rally 03b.
Moving Havoc cleared the observed obstruction. Keep this in the
[Vita test plan](campaign/BETA_READINESS.md). No device deployment.

## Dev354 · 2026-12-19

Dev354 corrects the [M03](campaign/M03_READINESS.md) gunboat's radio
branch and prevents duplicate [M04](campaign/M04_READINESS.md) rescue
orders. Both changes passed focused and assisted host checks. The
[campaign beta criteria](campaign/BETA_READINESS.md) still require
continuous play on Vita. No device changes or public joins.

## Dev353 · 2026-12-19

[M02](campaign/M02_READINESS.md) reached M03 from three archived saves
in assisted host runs. The pending rooftop keycard survived a reload.
[M03](campaign/M03_READINESS.md) passed both late gunboat withdrawals
at 16, 33 and 50 ms. These host diagnostics leave normal progression and
hardware behavior open. The ARM package and Vita3K install verified.

## Dev352 · 2026-12-19

[Campaign beta assessment](campaign/BETA_READINESS.md) records the
remaining progression and content risks. Dev352 uses spare PCM cache
space for the first six M13 conversations on fresh starts. The host
verified all six against original streams. Physical playback and timing
are open. ARM packaging and Vita3K installation verified.

## Dev351 · 2026-12-19

The host now reads short ARM animation enums in original saves without
changing Vita serialization. Archived M01 and M13 restored Havoc twice
each. Manual saves reloaded on all twelve campaign maps. Automatic saves
reloaded on M01 through M11. Missing saves fail before loading.
The ARM build and Vita3K installation verified. No hardware run.

## Dev350 · 2026-12-19

Dev350 prepares carried weapons after the campaign creates Havoc if
the early loading pass had no inventory. 23 host map loads confirmed
the timing issue. The ARM build and Vita3K install verified. Existing
M01 and M13 Vita saves expose an animation enum width mismatch in the
64-bit host reader. Physical checkpoint compatibility needs testing.

## Dev349 · 2026-12-19

Dev349 shares the first-person model loader between host and Vita.
The optional C4 preparation experiment remains disabled by default.
The ARM package and Vita3K install verified. Work has returned to the
campaign. No new public joins or physical deployment.

## Dev348 · 2026-12-19

Dev348 adds one-button public chat and fixes a broadcast display
condition. See [Vita controls](VITA_CONTROLS.md). Local two-process
chat and purchases passed. The ARM package and Vita3K install verified.
Live chat, target health, remote bodies and intermission still need
hardware checks. Dev346 remains the last physical session.

## Dev347 · 2026-12-19

Dev347 keeps the original scoreboard active when a TT round ends before
player assignment. The ARM package and Vita3K install verified. Physical
testing remains on dev346. On Iceberg the Vita sustained a ten-minute
session, with empty target bars reported and remote soldiers unconfirmed.

## Dev346 · 2026-12-19

Dev346 fixes the [win-event crash](TT_PATCH_INTEGRATION.md) located
using dev344's matching physical dump and ELF. The early-team sanitizer
regression passed. Marathon on Iceberg accepted two live map refreshes
and maintained two-way traffic beyond three minutes. The tester saw
empty building health bars when aiming. Intermission and full gameplay
acceptance remain open.

## Dev345 · 2026-12-19

Dev345 passed host checks and Vita3K install. Physical deployment was
held after dev344 crashed during an intermission. Dev345 contains the
same win-event code as dev344.

## Dev344 · 2026-12-19

Dev344 retains the verified TTFS map during a matching options refresh.
The original engine processed the updated game timer and kept the same
file provider in the host reproduction. The Vita crashed in a different
path before player binding on Uphill RxD. Refresh acceptance remains open.

## Dev343 · 2026-12-19

Dev343 maintained two-way Marathon traffic on Hourglass Flying through
65.755 seconds before a reported Missing map dialog and menu return.
See [TT integration](TT_PATCH_INTEGRATION.md) for the measurements.

## Dev342 · 2026-12-19

The new [TT package recovery](TT_PATCH_INTEGRATION.md) preserved the
damaged original and rejected an invalid replacement on loopback.
The linked ARM build includes the Tiberian Technologies credit.
Vita3K installed and verified the executable without launch. The physical
Marathon retry verified six packages and assigned player 23, then lost
contact on Hourglass Flying. Sustained control remains unverified.

## Dev341 · 2026-12-18

The client now receives packed datagrams separately from individual
game records. Both [delivery regressions](TT_PATCH_INTEGRATION.md)
passed locally. ARM packaging and Vita3K install verified. On the Vita,
Marathon stopped during file preparation before entering gameplay.

## Dev340 · 2026-12-18

Dev339 reached 402 frames on [Marathon](TT_PATCH_INTEGRATION.md) before
the engine reported a broken connection. Configuration then crashed in
the main menu. Dev340 fixes the missing scene access on open and apply.
The original dialog passed pre-scene and live-scene host checks.
The tester confirmed one successful Configuration visit on dev340.
Marathon stalled at reliable sequence 1450 before contact stopped.
Sustained play and full TT parity remain open.

## Dev339 · 2026-12-18

The [receive queue update](TT_PATCH_INTEGRATION.md) passed local tests.
Physical dev339 is installed. Live TT stability, frame times, full
patch coverage, package visuals and repeat play remain open.

## Dev338 · 2026-12-18

The delayed local client replicated a player and purchased after the
loading service change. The [comparison](TT_PATCH_INTEGRATION.md) includes
a failing suspended control. Physical dev338 reached user-controlled
RenCorner Marathon gameplay on Complex. A 29.55 s frame and subsequent
disconnect block sustained play. TT coverage and package visuals remain open.

## Dev337 · 2026-12-18

Physical Marathon joins load Autumn Valley and time out waiting for
players. The [TT evidence](TT_PATCH_INTEGRATION.md) separates server
acceptance, map loading and gameplay. Full TT compatibility remains open.

## Dev336 · 2026-12-18

Obelisk charges survive repeated power notifications without restarting.
Live Practice terminals retain the gameplay music page. Host checks, ARM
packaging and Vita3K install passed. See [physical dev334 performance and
host AI evidence](MULTIPLAYER_COMPATIBILITY.md). Hardware verification is pending.

## Dev335 · 2026-12-18

Practice now routes to the C&C reference menu. Corrected variadic player
name and first-person animation lookups. Host and package checks passed.
The physical Vita remains on dev334. See [Practice findings](MULTIPLAYER_COMPATIBILITY.md).

## Dev334 · 2026-12-18

Dev333 crashed before the intro on physical hardware. Dev334 defers the
WLAN query to LAN use and checks network initialization first. See
[startup evidence](MULTIPLAYER_COMPATIBILITY.md). The tester confirmed artwork
behind both team selection and purchases. Timer and stealth checks remain open.

## Dev332 · 2026-12-18

The original LAN interface enumeration now reads the Vita's current WLAN
IPv4 address from NetCtl and refreshes it when LAN is selected. The original
cNicEnum still orders addresses and sets the preferred interface. Development
builds log only the main menu control ID after directional input. Dev331
restored the scene clear shared by team selection and purchase menus.
See [physical observations and outstanding checks](MULTIPLAYER_COMPATIBILITY.md).

## Dev330 · 2026-12-18

The [Internet browser](../docs/MULTIPLAYER.md#server-browser-in-dev330)
lists Renegade sessions from W3D Hub and routes confirmed selections through
the native TT client. Practice uses a corrected wide-string countdown and
checks effective stealth when infantry bots acquire or retain an enemy.
See [multiplayer evidence](MULTIPLAYER_COMPATIBILITY.md). Full TT coverage
and end-to-end campaign acceptance remain open.

## Dev329 · 2026-12-18

Dev328 expanded Bink playback across the physical viewport, bound the main
menu footer to the generated package label and added TheGh0stShip and vitaGL
to the original credits control. Dev329 also corrects Direct IP instructions
and moves focus to OK after valid keyboard input. See the
[multiplayer evidence](MULTIPLAYER_COMPATIBILITY.md) for the distinction
between a server address, a real LAN name collision and earlier TT joins.

The [physical campaign cycle](DEV326_PHYSICAL_CYCLE.md) verified entry at
every destination. A release still needs retail coverage review, normal
progression on a fixed physical build through the finale, restart and restore
checks, suspend/resume and long-session audio, pacing and memory evidence.
The [host tests](DEV302_CAMPAIGN_TRANSITIONS.md) used assisted transitions.
The public package must disable development checkpoint entry. Practice and
online play require separate acceptance.

## Dev327 · 2026-12-18

The physical Vita runs dev327 with a 960×544 presentation rectangle for
original menus and loading screens. The same M02 checkpoint on dev326 and
dev327 confirmed removal of the side bars in the loading capture. A fresh
launch reached main menu activation with the full viewport applied. Menu
pixels and physical touch alignment await tester confirmation. The
original 4:3 artwork expands horizontally. PC key hints and overlapping tip
text remain visible. The staged dev327 VPK is separate from the installed
dev326 LiveArea metadata. See the [dev326 hardware cycle](DEV326_PHYSICAL_CYCLE.md)
for mission and save coverage.

## Dev326 · 2026-12-18

Dev326 is installed on Vita and Vita3K with matching SELF hashes. Neither
was launched during deployment. Dev306 remains the last observed gameplay
baseline. The [remote navigator](DEV305_NAVIGATOR.md) is compiled in.
The original LAN client bandwidth event passed local loopback and sanitizer
tests. Live TT interoperability and later campaign gameplay on Vita remain
open. See [live progress](LIVE_PROGRESS.md).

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

[The remote campaign navigator](DEV304_DEBUG_NAVIGATOR.md) now queues a bounded
mission replay or genuine checkpoint and activates it with a VDB-injectable
controller chord after orderly session teardown. Eleven focused tests, the
development-enabled ARM link, package identity and Vita3K install/readback
passed. The canonical host suite was blocked by the reproduced traced-LSan
limitation and missing host curl headers, so dev304 is not canonically or
physically accepted.

## Dev303 · 2026-12-18

[The original M11 finale lifecycle](DEV303_CAMPAIGN_FINALE.md) now passes
Score dialog closure, exact finale movie routing, terminal campaign reset and
return to the main menu on the host. Canonical validation passed 555 primary
and 31 supplemental checks, all 697 ARM steps and title-scoped Vita3K install
verification without launch. No physical Vita deployment occurred.

## Dev302 · 2026-12-18

[Original campaign transitions](DEV302_CAMPAIGN_TRANSITIONS.md) now pass all ten
adjacent transitions from M01 through M11 on the host, including campaign
state, carried inventory and the authored M08 captivity reset. Canonical
validation passed 555 primary and 31 supplemental checks, all 697 ARM steps
and title-scoped Vita3K install verification without launch.

## Dev301 · 2026-12-18

[Campaign save admission](DEV301_CAMPAIGN_SAVE_ADMISSION.md) now starts
each fixture through the retail campaign owner. Twelve manual saves and
eleven mission-start autosaves passed. Invalid carried weapon IDs no longer
crash restoration. ARM packaging and Vita3K installation passed.

## Dev300 · 2026-12-18

[First-use sound preparation](DEV300_RESIDENT_EFFECTS.md) avoided 36 host
archive requests across twelve campaign maps with matching bytes. The ARM
package and installed Vita3K executable verified. No physical timing claim.

## Dev299 · 2026-12-18

[WWAudio and campaign Restart](DEV299_AUDIO_AND_RESTART.md) fixed leaked
cache references. Twenty-four host restarts passed across all campaign maps.
Vita3K verified the ARM installation without launch.

## Dev298 · 2026-12-17

[Level cleanup and Practice rotation](DEV298_ROUND_ROTATION.md) passed six
round restarts and twelve campaign reload pairs on the host. The ARM package
passed validation and the installed Vita3K SELF matched. No hardware run.

## Dev297 · 2026-12-17

[Delayed vehicle owners](DEV297_DELAYED_OWNERS.md) now resolve on TT
creation without renewing purchase locks. Two local original-engine
cycles passed. Canonical validation reused the dev211 integrated log,
passed 555 primary and 31 supplemental tests and completed all 697 ARM
steps. Vita3K verified installation without launch. No physical deployment.

## Dev296 · 2026-12-17

[M09 keycard and campaign state](DEV296_CAMPAIGN_STATE.md) covers 12
successful host reloads and four deaths during extended idle tests.
The canonical build reused the dev211 integrated log, passed 555 primary
and 31 supplemental tests and completed all 697 ARM steps. Vita3K verified
the installed executable without launching it. No physical deployment.

## Dev295 · 2026-12-17

[Path solver ownership](DEV295_PATH_RELOAD.md) fixed the M03 reload leak.
All 12 campaign reloads, 14 offline maps, purchase and offline TT soldier
and vehicle probes passed on host. Canonical validation reused the dev211
integrated log and passed 555 primary and 30 supplemental checks. The ARM
build completed all 697 steps. Vita3K verified installation without launch.
No physical deployment.

## Dev294 · 2026-12-17

[Practice round results](DEV294_PRACTICE.md) cover UTF-16 score formatting
and optional online rank handling. Skirmish00 passed two timed restarts
and a separate 7,200-frame host soak. Vita3K verified installation only.
M03 reload leaks a path solver. City needs map-specific checks.

## Dev293 · 2026-12-17

Restore host-verifiable four-byte campaign save identities across all twelve
retail campaign maps. Each map passed a fresh run, save, teardown, reload and
resumed run; all 697 ARM steps and Vita3K install verification passed. See
[DEV293_HOST_SAVE_RELOAD.md](DEV293_HOST_SAVE_RELOAD.md). Leak-enabled
sanitizer acceptance remains pending under Astra. Dev287 remains the public
release and dev285 remains the latest physical run.

## Dev292 · 2026-12-17

Release Sakura’s weapons and restore Practice dialog input on the host. See [DEV292_SAKURA_AND_PRACTICE.md](DEV292_SAKURA_AND_PRACTICE.md). Dev287 remains the public release. Dev285 remains the latest physical run.

## Dev291 · 2026-12-17

Recover delayed TT vehicle occupants. See [DEV291_TT_VEHICLE_SEATS.md](DEV291_TT_VEHICLE_SEATS.md). Dev287 remains the public release. Dev285 remains the latest physical run.

## Dev290 · 2026-12-17

Campaign, Practice and multiplayer shortcut releases. See [DEV290_SELECT_SHORTCUTS.md](DEV290_SELECT_SHORTCUTS.md). Dev287 remains the public release. Dev285 remains the latest physical run.

## Dev289 · 2026-12-17

Campaign save restoration and alarm targeting. See [DEV289_CAMPAIGN_RESUME.md](DEV289_CAMPAIGN_RESUME.md). Dev287 remains the public release. Dev285 remains the latest physical run.

## Dev288 · 2026-12-17

M07 tank orders, base defense audio and multiplayer spawn readiness. See [DEV288_CAMPAIGN_AND_ROUNDS.md](DEV288_CAMPAIGN_AND_ROUNDS.md). Dev287 remains the public release. Dev285 remains the latest physical run.

The current public download is [A3.5-dev287](../docs/releases/A3.5-dev287.md). The latest physical campaign session used dev285. Historical entries describe the release available at the time.

## A3.5-dev287 — 2026-12-17

Dev287 defers single-pass static source-alpha meshes with depth writes disabled. See DEV287_STATIC_ALPHA.md. Dev285 is the latest physical run on M02. The tester confirmed the logo.

## A3.5-dev286 — 2026-12-17

Dev286 prepares carried weapon views and delays translucent door and lift draws. See DEV286_CAMPAIGN_LOADING.md. Dev285 is the latest physical run on M02. The tester confirmed the logo.

## A3.5-dev285 — 2026-12-17

Dev285 queues the main-menu logo after the opaque background using WW3D static sorting. See DEV285_LOGO_ORDER.md. The tester confirmed the logo on the physical Vita. QuickSave B was selected after activation. No automated input or campaign assessment. Dev269 remains the last analyzed gameplay run.

## A3.5-dev284 — 2026-12-17

Dev284 corrects crossed M06 and M08 boss animation events, stale WW3D bone access and post-damage player checks. See DEV284_BOSS_ANIMATION.md. Physical dev284 startup and Quit verified. Tester confirmed the logo is missing. Dev269 remains the last physical campaign run.

## A3.5-dev283 — 2026-12-17

Dev283 fixes M10 dialogue selection, positional audio after radius changes and invalid lighting inputs. See DEV283_CAMPAIGN.md. Dev282 verified startup and Quit on hardware. Dev269 remains the last physical campaign run.

## A3.5-dev282 — 2026-12-17

Dev282 restores M02 home orders, redirects active escort movement and frees abandoned cover. See DEV282_SQUAD_MOVEMENT.md.
Physical dev282 installed and verified. Both movies completed, the main menu activated and Quit exited cleanly. Saves unchanged. Dev269 remains the last gameplay run. See DEV282_PHYSICAL_STARTUP.md.

## A3.5-dev281 — 2026-12-17

Dev281 fixes innate soldiers retaining dead targets over living opponents. See DEV281_NPC_TARGETING.md. Dev269 remains the latest physical run.

## A3.5-dev280 — 2026-12-17

Dev280 reuses uniform WW3D pass state and clears stale constant material colors on generation wrap and shutdown. Host median submission time fell 28–29% on uniform and about 6% on mixed fixtures. See DEV280_PERFORMANCE.md.
A3.1.4 remains the accepted physical M00 baseline. Dev265 remains the published release.

## A3.5-dev279 — 2026-12-17

Dev279 validates cached mesh lighting directly. The existing presentation window now reports total and peak swap time per 120 presents. See DEV279_PERFORMANCE.md.
A3.1.4 remains the accepted physical M00 baseline. Dev265 remains the published release.

## A3.5-dev278 — 2026-12-17

Dev278 reuses logical MIX member positions. M01 host raw position queries fell from 47,395 to 18,172. The asset audit now accounts for the campaign’s full MIX mount set. See DEV278_PERFORMANCE.md.
A3.1.4 remains the accepted physical M00 baseline. Dev265 remains the published release.

## A3.5-dev277 — 2026-12-17

Dev277 reduces audio peak calculations while holding the mixer lock. The ARM compiler vectorized both reductions. Median host mixer cost improved in 71 of 72 paired runs. See DEV277_PERFORMANCE.md.
A3.1.4 remains the accepted physical M00 baseline. Dev265 remains the published release.

## A3.5-dev276 — 2026-12-17

Dev276 refreshes audio and memory on level entry, defers optional samples during mixer contention and times stream reads and preparation. See DEV276_PERFORMANCE.md.
A3.1.4 remains the accepted physical M00 baseline. Dev265 remains the published release.

## Dev269 physical session closed on host — 2026-12-17

The player reached M02 before the scientists and Möbius and confirmed pause and sleep. The last reload checkpoint covered 31,080 frames. No exit or M02 completion was verified. See [physical session](DEV269_PHYSICAL_CAMPAIGN.md).


## A3.5-dev275 — 2026-12-17

Dev275 reads the four internal vitaGL pools once per snapshot and preserves the mesh reserve check. See DEV275_PERFORMANCE.md.
A3.1.4 remains the accepted physical M00 baseline. Dev265 remains the published release.

## A3.5-dev274 — 2026-12-17

Dev274 releases WWAudio file objects after failed opens. Both original M01 host cycles passed. See DEV274_PERFORMANCE.md.
A3.1.4 remains the accepted physical M00 baseline. Dev265 remains the published release.

## A3.5-dev273 — 2026-12-17

Dev273 retries a mixer lock released during a low queue reading without sleeping. See DEV273_PERFORMANCE.md.
A3.1.4 remains the accepted physical M00 baseline. Dev265 remains the published release.

## A3.5-dev272 — 2026-12-17

Dev272 retains interleaved sound images within the same 320 KiB budget. See DEV272_PERFORMANCE.md.
A3.1.4 remains the accepted physical M00 baseline. Dev265 remains the published release.

## A3.5-dev271 — 2026-12-17

Dev271 reuses complete repeated MIX WAVE reads and preserves idle PCM effects when admission cannot succeed. See DEV271_PERFORMANCE.md.
A3.1.4 remains the accepted physical M00 baseline. Dev265 remains the published release.

## A3.5-dev270 — 2026-12-17

Dev270 enables direct retail reads and archive size reuse. The original menu logo plane uses per-corner submission. See DEV270_PERFORMANCE.md.
A3.1.4 remains the accepted physical M00 baseline. Dev265 remains the published release.

## A3.5-dev269 — 2026-12-17

Dev269 reduces MPEG refill bursts and speeds up small save writes. The player is testing on Vita. See DEV269_PERFORMANCE.md.
A3.1.4 remains the accepted physical M00 baseline. Dev265 remains the published release.

## A3.5-dev268 — 2026-12-17

Dev268 lets idle effect decodes yield the mixer, reuses cached PCM, reserves ADPCM space and defers new static mesh cache work after 2 ms. See DEV268_PERFORMANCE.md.
A3.1.4 remains the accepted physical M00 baseline. Dev265 remains the published build.

## A3.5-dev267 — 2026-12-17

Dev267 lets existing voices play during nested stream reads and decoding. The forced host replay mixed 3,420/3,420 buffers, up from zero. See DEV267_AUDIO.md.
A3.1.4 remains the accepted physical M00 baseline. Dev265 remains the published build.

## A3.5-dev266 — 2026-12-16

On physical Vita, dev265 completed M13 and M01, entered M02 and returned to LiveArea via Quit. Dev266 maps the M01 ladder prompt to Triangle locally. See DEV265_PHYSICAL_CAMPAIGN.md.
A3.1.4 remains the accepted physical M00 baseline. Dev265 remains the published build.

## A3.5-dev265 — 2026-12-16

Dev265 restores the stock medium gun material at middle distance, resolves tank effect filenames and expands frame profiling. See DEV265_TANK_EFFECTS.md.
A3.1.4 remains the accepted physical M00 baseline. The dev259 physical run ended.

## A3.5-dev264 — 2026-12-16

Dev263 moved sound storage reads outside the mixer lock. Dev264 repaired ring and sphere cleanup and aligned host effect loaders with Vita. See DEV264_AUDIO_EFFECTS.md.
A3.1.4 remains the accepted physical M00 baseline. The dev259 physical run ended.

## A3.5-dev262 — 2026-12-16

Dev262 restores the original Quit confirmation and shares the menu
coordinate system during death and failure popup creation. Back and Quit
dispatched correctly across two sanitized host cycles with 1,800 M01
frames each. See [the popup and performance review](DEV262_POPUPS.md).
A3.1.4 remains the accepted physical M00 baseline. The dev259 physical run ended.

## A3.5-dev261 — 2026-12-16

The tester reached M01 on dev259. Session 2 ran 20,309 frames before
the return to the menu. Quit required manual LiveArea closure.
Dev261 adds bounded audio retries, mix telemetry and Vita/PSTV hints.
See [campaign review and timing](DEV261_CAMPAIGN_REVIEW.md).
A3.1.4 remains the accepted physical M00 baseline. The dev259 physical run ended.

## A3.5-dev260 — 2026-12-16

Physical dev259 progressed from New Campaign through M13 and the
tester-observed cinematic into M01 in one process. The Vita created an
863,983-byte autosave. Dev260 changes first-use logging only. It has
not replaced the running dev259 game. See [physical campaign evidence](DEV260_RENDERER_LOG.md).
A3.1.4 remains the accepted physical M00 baseline. The user authorized this physical run.

## A3.5-dev259 — 2026-12-16

Two sanitized Steam host diagnostics reached M02 selection through
M13 and M01 with a single nearby gate interaction. The host supplied
M13 timer events, M01 interactions and movie completion. No M02 load.
See [the campaign handoff report](DEV259_CAMPAIGN_TRANSITIONS.md).
A3.1.4 remains the accepted physical M00 baseline. Play beyond host diagnostics remains held.

## A3.5-dev258 — 2026-12-16

Stock Steam M13 and M01 each ran two host startup and reload cycles.
Retail load widths, post-load callbacks, speech lookup and WWUI sizing
are corrected. See [the diagnostic report](DEV258_CAMPAIGN_STARTUP.md).
A3.1.4 remains the accepted physical M00 baseline. Play beyond host diagnostics remains held.

## A3.5-dev257 — 2026-12-16

[Dev257](DEV257_CAMPAIGN_TEARDOWN.md) restores the original teardown
after split Vita loads. Three aborted host loads left zero radar markers
after each cleanup. Dev256 retained one, two and then three.
A3.1.4 remains the accepted physical M00 baseline. Play remains held.

## A3.5-dev256 — 2026-12-16

[Dev256](DEV256_CONVERSATION_TIMING.md) defers dialogue created by
a completion callback to the next frame. All ten host cases passed.
A3.1.4 remains the accepted physical M00 baseline. Play remains held.

## A3.5-dev255 — 2026-12-16

[Dev255](DEV255_AUDIO_AND_SAVE_RECOVERY.md) restores original first-run
audio levels and protects rollback during Vita file replacement.
Quicksave migration now recovers interrupted replacements before timestamp
comparison. The package verified in Vita3K without launch. A3.1.4 remains
the accepted physical M00 baseline. All 23 script items remain open.

## A3.5-dev254 — 2026-12-16

[Dev254](DEV254_QUICKSAVE_ROTATION.md) restores quicksave slot selection
after relaunch. The staged engine now selects B after A, B, A even on
equal file timestamps. Verified with disposable host files. No physical
save, reload or play test. A3.1.4 remains the accepted M00 baseline.
The M01 review identified distinct church and Hand of Nod events.
All 23 script items remain open.

## A3.5-dev253 — 2026-12-16

[Dev253](DEV253_AUDIO_LOOPS.md) corrects fractional loop timing and failed
3D sound replacements. All 49 looping files at 222 M01 placements passed
the isolated host comparison. The rebuilt native package matched the
installed Vita3K executable. No launch or hardware deployment. A3.1.4
remains the accepted M00 baseline. Integrated play remains held.

## A3.5-dev252 — 2026-12-16

[Dev252](DEV252_MISSION_STARTUP.md) restores first-load script startup for
all 27 stock level records in an isolated host test. It fixes first-person
view saves, vehicle animation loading, tutorial conversation replacement,
mission-mode filtering and held input after a flush. The native package
installed in Vita3K with a matching SELF. No launch or deployment.

A3.1.4 remains the accepted M00 baseline. VDB could not reach the paired
device on the latest check. The next investigated issue is loop timing
in the original audio provider. Play remains held with 23 script items open.

## A3.5-dev251 — 2026-12-16

[Dev251](DEV251_MOVING_SOUND.md) restores the camera's secondary listener
and keeps attached sounds audible as their WW3D objects move. The isolated
M01 asset and 68 sanitized host probes passed. The 697-step ARM build
installed in Vita3K with a matching executable. No launch or hardware change.

Next restore tutorial dialogue after a scripted reset, keep held buttons
from firing again after a flush and restrict mission results to campaign
mode. A3.1.4 remains the accepted physical M00 baseline. Play is held.

## A3.5-dev250 — 2026-12-16

The native mission scripts now save 23 enum fields at the PC width and read
both four-byte and earlier one-byte records. The original host factories and
streams passed their [save tests](DEV250_MISSION_SAVES.md). The ARM build
completed 697 steps and the installed Vita3K executable matches the VPK.
No launch. A3.1.4 remains the accepted physical M00 baseline.

Next restore sound tracking for M01 moving objects and the camera's second
listener. An isolated WWAudio probe reproduced a dropout. The dev197 PSTV
freeze remains unexplained. Content gates remain at 6/10 with play tests held.

## A3.5-dev249 — 2026-12-16

The map UI retains original WWUI owners. The host now builds
and probes the original LAN frontend alongside Direct IP. Dev249 restores
the distinction between those starts and replaces the EVA map's borrowed
objective address with a checked objective ID. Native link checks cover
all 1,636 original registered scripts. See [the evidence and limits](DEV249_NATIVE_AND_HOST.md).

Vita3K install and SELF verification passed without launch. A3.1.4 remains
the accepted physical M00 baseline. Content gates remain at 6/10. Next
verify the observed one-byte ARM mission save fields against PC and earlier
Vita data. Integrated play tests and physical deployment remain held.

## A3.5-dev248 — 2026-12-16

The native ARM build completed 690 steps. The canonical package passed all
17 manifest checks and the installed Vita3K SELF matches the VPK. No launch.
The current host suites passed 571 checks with one skip. Integrated host
validation used the retained dev211 log. The linker still warns about mixed
enum and wchar_t sizes across libraries. Playback and ABI behavior on device
remain unverified. See [caption timing](MOVIE_SUBTITLE_RESTORATION.md).

The paired Vita responded over VDB1.1 with the title stopped. A3.1.4 is
still the accepted physical M00 baseline. Content gates remain at 6/10.
The stock Steam [campaign audit](campaign/SCRIPT_BINDING_CLOSURE.md) leaves
23 items open. Continue M01 retail sequence verification before play tests.

## Original movie subtitle restoration — 2026-11-05 UTC

The native movie boundary now preserves subtitle arguments and routes them to
the three original subtitle owners through a separately compiled engine-ABI
adapter. This restores source selection, rooted subtitle reads, original font
retention, 60-Hz caption scheduling and movie teardown ownership. Hardened
UTF-16 parsing rejects malformed values and terminates on missing EndMovie.
The focused host suite passes 77 tests, including mixed-enum owner and Bink
lifecycle fixtures; these simulate decoder/GPU calls and are not play tests.
All five changed native translation units compile to ARMv7 objects with the
int-enum/short-enum split verified in ELF attributes. See
MOVIE_SUBTITLE_RESTORATION.md for dependency identity and evidence limits.
No new release or campaign-completeness claim is made. The user's gameplay
hold and the remaining-port inventory stay open.

## Current native closure — 2026-11-04

Direct dev246 ARM compile/link passed all 681 steps. ELF32 ARMv7 hard-float/VFP
identity and retained original-owner symbols are recorded in
DEV246_NATIVE_LINK_CLOSURE.md. This is an unpackaged direct-build result;
earlier canonical dev246 host-link failure remains preserved. Full functional
inventory and physical acceptance remain open. All play tests remain held by
the user until remaining port and missing/fix/relink inventory are completed.
Historical source-only descriptions below state their evidence at that time.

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

The original Options screen has complete source routing in the combined Vita
frontend. Controls, Movies and Credits use the released dialog-factory path;
Technical Options uses the released `OptionsMenuClass::On_Command` direct
route into the linked Audio, Video and Performance tabs. Its null factory slot
is therefore intentional rather than a missing implementation. The unrelated
desktop/WOL multiplayer-options surface remains hidden. Source inspection
only; no build, test, emulator, device, GitHub or GitHub Actions runner work.

All five original Controls child tabs now require their complete hotkey and
option control sets during canonical resource generation. This closes the
resource half of the restored Controls/InputConfig path; physical rebinding,
persistence and scope/zoom behavior remain runtime evidence gates.

Packaged-build artifact checks now require both original retail W3D mesh-load
owners, `MeshLoaderClass::Load_W3D` and `MeshModelClass::Load_W3D`, alongside
the existing mesh render and Vita submission symbols. The gates are source
only and unexecuted under the validation hold.

The original technical-options shell and audio, video and performance tabs now
have strict generated-resource contracts for every directly addressed control.
This hardens the already linked options owners against partial templates;
runtime persistence and physical presentation remain unverified. Source only;
no build, test, emulator, device, GitHub or GitHub Actions runner work.

The original multiplayer Help screen now has a strict generated-resource
contract covering all 17 key-label controls it dereferences. The route remains
owned by `CnCReferenceMenuClass` and `HelpScreenDialogClass`; Vita contributes
only translated control labels. Source only; no build, test, emulator, device,
GitHub or GitHub Actions runner work.

The full-profile Practice/LAN/Direct-IP pause request now reaches the original
C&C reference dialog despite the single-player compatibility macro used by the
combined frontend. The LAN connect dialog no longer retains an undeclared WOL
fallback under its LAN-only build, and the chat resource generator requires
all controls dereferenced by the original chat owner. Source only; no build,
test, emulator, device, GitHub or GitHub Actions runner work.

The campaign save/load, INI, static script registrar and mission-completion
source graph is closed at translation-unit level. All 13 campaign mission
units now also have an explicit configure-time subset assertion against the
released `Scripts.dsp` inventory. Natural success, score/movie continuation,
ordinary save restoration and script reconstruction remain runtime evidence
gates. Source only; no build, test, emulator, device, GitHub or GitHub Actions
runner work.

The WW3D omission audit did not add `meshbuild.cpp`, `polyinfo.cpp` or
`stripoptimizer.cpp`. Their apparent consumers resolve to top-level-disabled
obsolete BPT code, unused out-of-line polygon helpers, or the excluded desktop
DX8 renderer. This avoids converting lexical source similarity into a false
runtime dependency. Source only; no build, test, emulator, device, GitHub or
GitHub Actions runner work.

The restored Controls configuration manager and dialog now link the released
`inputconfig.cpp` record owner. Its chunk Save/Load, variable parsing and copy
assignment were required by active `InputConfigMgrClass` paths but had been
omitted from the target. Artifact gates require both serialization symbols.
Source only and unvalidated; no build, test, emulator, device, GitHub or
GitHub Actions runner work.

The original LAN host preset Save/Load action is no longer disabled. Its
released dialog retains original settings validation, descriptions and
numbered preset semantics while custom files use the existing rooted `user/`
server-config boundary and retail defaults remain read-only fallbacks.
Slave-server behavior stays excluded, WWUI list pointers use explicit tokens,
canonical dialog 250 is generated with strict control checks, and artifact
gates require the dialog symbol. Final close/atomic-replace failure is now
returned to the dialog, which remains open with the released storage error;
failed deletion retains its row. Source only and unvalidated; no build, test,
emulator, device, GitHub or GitHub Actions runner work.

The complete Vita frontend's compatibility selectors now route deferred
game-exit requests and message boxes to the original linked
`GameInitMgrClass` and `DlgMsgBox` owners. The packaged LAN sources already
select their linked real dialog manager and connection/refusal classes
directly. Demo and headless profiles retain their compatibility shells.
Original LAN/direct-IP team selection now links through a narrow adaptation of
the released dialog. Original WWUI/player-list/team-signal and authoritative
change-event ownership remain; retired WWOnline inheritance and handlers are
excluded. Canonical dialog 246 is selected with required-control checks. Source
only and unvalidated; no build, test, emulator, device, GitHub or GitHub Actions
runner work.

Full-port gameplay no longer unconditionally disables both original projector
lists or overwrites the scene's shadow mode. Original settings again own those
values. The source now also gives generated targets texture-owned VitaGL
framebuffer/depth lifetime, validated level-zero surface binding, default-target
and viewport restoration, active-target resolution reporting, and bounded GPU
readback for original surface-lock/`CopyRects` capability checks. Projector
pixels and lifecycle remain uncompiled/unvalidated; no build, test, emulator,
device, GitHub or GitHub Actions runner work.

The native gameplay menu pump now preserves original mode ownership: campaign
and tutorial pause suspend Combat and open EVA, while Practice, LAN and
Direct-IP keep Combat/network simulation active behind the original C&C
reference menu. Direct-IP Start no longer means an unconditional disconnect.
This is source-only, local and unvalidated; no build, runtime or hardware claim.
The full-port graph now includes the original C&C reference dialog and suicide
network event, plus canonical WWUI dialog 245 with strict control-presence
checks. Its quit action is handed to the native between-frame original
`GameInitMgr` teardown owner instead of freeing gameplay state in a WWUI callback.
Original team, battle and server information dialogs now join that graph with
canonical resources 240, 242 and 249, strict control checks, and a shared native
CombatGameMode input owner. This is source-only and uncompiled.

The native Miles provider now performs stream file callbacks, encoded-image
allocation/read, MPEG initialization/scanning and WAVE decode outside the mixer
deadline mutex. It stops and clears a pooled sample under the lock first, then
publishes errors, shared-cache state and the prepared decoder/PCM atomically
after reacquiring it. This removes known blocking preparation work from the
audio output deadline but retains whole-image stream memory and synchronous
game-thread preparation. Source only, local/uncommitted/unvalidated; no build,
test, emulator, device, GitHub or GitHub Actions runner work.

Beacon checkpoint source wiring now preserves warning cadence and weapon
definition identity, restores legacy owner/weapon state conservatively, and
recreates armed audio without replaying the armed transition. Its deterministic
patch chain reproduces the active staged files with zero fuzz. Direct-IP clients
now feed broken-connection and original pending-exit requests through the shared
GameInitMgr teardown owner. Direct-IP next-round source wiring retains server
win-event identity, waits for complete TT resource enumeration, prepares a
second unpublished provider generation, and publishes stock, TT and Glacier
providers only after original Combat core shutdown. Restart requests are latched
until that generation is ready, map validity fails closed while pending, and
replicated player/star binding remains generation-counted. Source only,
local/uncommitted/unvalidated; no build, test, emulator, device, GitHub or
GitHub Actions runner work.

The Dev184 one-shot animation escape no longer uses frame-call thresholds. Its
proven end-frame comparison is retained, while the fallback now requires five
logical seconds of a genuinely stalled non-looping animation and resets during
cinematic freeze; paused frames contribute zero game time. This prevents low or
high frame rate from changing action completion. Source only,
local/uncommitted/unvalidated; no staging, build, test, or device work.

Native DDS acceleration now propagates lazy CPU-surface reconstruction failure
instead of returning an all-zero descriptor surface. The unchanged compressed
fast path is admitted only when it covers the complete requested mip chain;
textures with sub-4x4 tail mips retain the decoded full-chain path. Source only,
local/uncommitted/unvalidated; no staging, build, test, or device work.

Static rigid-mesh cache invalidation now covers the released engine's model
mutation entry points: pass/material/texture/shader setters, writable array
acquisition, geometry/UV/colour uniqueness and alternate-material switching.
Reset/destruction and user-lighting replacement were already covered. Retained
writable-array aliases still require review. Source only, local/uncommitted/
unvalidated; no staging, build, test, or device work.

The A3.6 transparent radix sorter now grows its five-buffer workspace
transactionally with non-throwing allocation. Memory pressure retains the old
workspace and falls back to the original sorter rather than aborting in the
target's `-fno-exceptions` build. Source only, local/uncommitted/unvalidated;
no staging, build, test, or device work.

The restored original Movies route now has a balanced destruction path: a
frontend flush or session transition stops an active Bink replay and releases
temporary main-audio suppression even when no Escape/final render callback is
delivered. Source only, local/uncommitted/unvalidated; no staging, build, test,
or device work.

Full native frame now calls shared original CombatGameMode player-name HUD,
player/team list and game-limit/countdown update/render owners. Original network
server update already owns cGod spawning; no extra simulation/spawn pass added.
Source only, local/uncommitted/unvalidated; no staging/tests/build/device work.
Cached layout, list controls, repeated rounds and multiplayer acceptance remain
open. The original player-list format action is now shared with the native frame;
Vita Select release invokes it only outside missions. See
ORIGINAL_GAMEPLAY_OVERLAY_WIRING.md.
Native local-server frames now also feed their measured network/Combat intervals
to the original cSbboManager bandwidth-budget owner. Source only and unvalidated.
Original player/team/game-data text owners now receive their missing Onetime_Init
and Onetime_Shutdown lifecycle under gameplay coordinates; null renderer state
is no longer the intended native path. Source only and unvalidated.
Original MultiHUD player names no longer dereference an absent optional WOL mode;
the online recruit tag still requires an active compatible provider.

Full-port initial loading presentation now disarms/releases before gameplay.
Original Combat reload's own fresh stack screen supplies loading callbacks only
within its lifetime; native local restart scopes loading layout and restores
gameplay presentation. Source only, local/uncommitted/unvalidated; no staging,
tests/build/device work. Save freeze, performance and repeated-round acceptance
remain open. See RELOAD_LOADING_PRESENTATION_WIRING.md.

Local next-round preparation now records unsupported next sources or invalid
changed-map archives as load failures before original restart. Existing cleanup
and menu recovery gates remain required, and these failures are excluded from
session PASS. Original default looping and valid reload route unchanged. Source
only, local/uncommitted/unvalidated; no staging/tests/build/device actions. See
PRACTICE_COMPLETION_WIRING.md.

Manual-save source wiring now checks the writer's final status before closing
the original dialog, uses original WWUI error popups and exits failed new-slot
searches. Existing restored-player binding rejections now request guarded menu
recovery. Terminal-save popup reason remains ambiguous in the original serialized
state; no inferred death/failure policy added. Source only, local/uncommitted/
unvalidated; no staging/tests/build/device work. See MANUAL_SAVE_FAILURE_WIRING.md.

Initial local load-failure recovery now has source wiring for rejected frontend
sources, missing selected archives and reported required-level failures.
Partial-level cleanup begins at pre-load ownership; original load gates unwind
and SP/server-FPS cleanup no longer depends on network establishment. Recovery
still requires full resource release and retains failure evidence. No executed
validation; local/uncommitted/unvalidated. See INITIAL_LOAD_FAILURE_RECOVERY.md.

Local full-port Load Game source wiring restores original unlocked-map
difficulty selection and defers CampaignManager replay until session cleanup.
Difficulty survives pause/death handoff; final-score/menu save/replay choices
remain distinct from campaign advancement. Desktop/demo routes preserved.
No staging/tests/build/device work; local/uncommitted/unvalidated. See
SINGLE_PLAYER_COMPLETION_WIRING.md.

Local death/failure source wiring now restores the original popups and load
menu location, defers cGod restart to the between-frame reload envelope,
retains selected load requests through cleanup, and routes quit/cancel through
original pending exit. New-level callback evidence is retained through reload
and start-script creation. The observer-preservation hunk is now materialized in
tracked staging. No tests/build/device actions; local,
uncommitted and unvalidated. See SINGLE_PLAYER_COMPLETION_WIRING.md.

Local Practice victory-screen source wiring now selects the original
CNCWinScreenMenuClass, restores Begin_Intermission creation and real network
close callbacks, tolerates an absent optional WOL mode, and defers native
cancel teardown through the original pending-exit request. Original looping
map-cycle defaults remain unchanged. No staging/tests/build/device actions;
all new wiring remains local/uncommitted/unvalidated. See
PRACTICE_COMPLETION_WIRING.md.

The full-port canonical dialog-template selection now includes
`IDD_CNC_WINSCREEN` (248). The restored original victory screen previously had
no generated template and could dereference absent title controls on the first
completed Practice match. M00 demo resources remain unchanged; generation and
runtime presentation are unvalidated.

The pending Practice restart wiring now defers a changed-map MIX factory swap
until original Combat Core_Shutdown has released the previous level, then
publishes the prepared next-map provider before original Load_Level. This fixes
an unsafe multi-map-cycle lifetime ordering while leaving the default one-map
Skirmish replay path and original rotation rules unchanged. Source inspection
also connected a post-reload identity gate: Practice must retain an active,
in-game, disembodied local player for next-frame original cGod spawning, while
campaign cGod restart must return a mutually bound star. Invalid identity uses
the existing failed-load cleanup route. Local edits only; staging, compilation
and runtime behavior remain unverified.

Local completion wiring now includes original autosave consumption and local
Practice core restart with native presentation/resource rebinding. These source
changes also service original local pending exit and propagate known required
reload failures before gameplay finalization. Known Practice load failures now
have guarded original-menu recovery source wiring with retained failure evidence;
runtime acceptance and remote transitions remain open. These
changes are uncommitted and unvalidated under the test/device hold; campaign
and Practice completion are not accepted. See SINGLE_PLAYER_COMPLETION_WIRING.md
and PRACTICE_COMPLETION_WIRING.md.

Full-port campaign startup now has a selected source-level catalog-readiness
gate. A missing or empty original `campaign.ini` is rejected before New Campaign
instead of being misread as immediate campaign completion. Retail data retains
complete ordering ownership; no M13/M01 sequence is hard-coded. This is local,
uncommitted and unvalidated.

Writable rooted save/configuration streams now retain the existing destination
while the unchanged ChunkSave bytes are staged and written to a same-directory
`.pending` sibling. Successful close atomically renames the sibling into place;
failure removes it and feeds the existing write-status path. This builds on
`522dabb`'s in-memory back-patching and prevents an interrupted save from
truncating a valid slot. Source only; Vita return time and atomic replacement
remain unverified.

Source follow-up: main now includes the six A3.6 performance commits through
9f05633. Local save-failure and async-log corrections remain unvalidated and
uncommitted under the user's no-tests/no-device instruction. No quicksave or
combat-performance recovery is accepted. See
[source review follow-up](A36_SOURCE_REVIEW_FOLLOWUP.md).

2026-10-04 Development priority is M13 combat performance. Dev236 physical
frame costs remain severe; Dev238 prepares identical normal cofactors once
per original mesh pass. Focused normal/material and batch correctness tests
pass, including sanitized testing. Isolated host median improves13.6% in a
quiet fixture; the successful repeat improves16.1%. This is not a Vita FPS
claim. All502 host and ARM/package gates pass; Vita3K installed hashes match
without launch. Physical
performance, memory high-water and visual acceptance remain open. See
[normal preparation](M13_NORMAL_PREPARATION_PERFORMANCE.md).
Dev238 is installed with independently verified SELF hash and launch confirmed;
the first physical gameplay comparison is pending.

2026-10-04 On dev236 physical Vita the user confirms opening combat overlap
is gone, but original quicksave stalls with an unfinished conversation save
chunk. The partial file is privately preserved and cannot establish reload
success. Dev237 save-phase diagnostics pass 502 host checks, ARM/link and
package checks; Vita3K installed hashes match without launch. No physical
deployment or correction acceptance. Repeating beacon and
absent finale may be affected by stalled simulation; independent failure is
not yet established. See [quicksave evidence](M13_QUICKSAVE_HANG.md).

2026-10-04 Dev234 Select+Start failure has a matching incomplete temporary
dump; intact notes/heuristic stack/disassembly support uncaught encoded audio
stream image allocation. Dev236 checks that allocation and closes the source
on failure, with production failure/retry tests passing. All 502 host checks
and ARM/package checks pass; Vita3K installed hashes match without launch.
Dev236 physical executable is installed and independently hash-verified;
pause/save/reload and performance acceptance remain open.
See [stream allocation evidence](M13_PAUSE_STREAM_ALLOCATION.md).

2026-10-04 User confirms dev234 fresh Recruit mission starts. Intro timing
still fails: port-added cinematic budget exposes partial zero-time setup.
Dev235 restores original due-command batches, with compiled parser tests
passing, all502 host and ARM/package checks pass; Vita3K installed hashes match
without launch. Dev234 then failed after Select+Start; user reports crash dump,
log ends at pause entry, dump retrieval pending. Severe measured costs and
audio allocation failures remain open. No newer candidate deployed;
corrected visuals/audio and save/reload unverified.
See [cinematic ordering](M13_CINEMATIC_DISPATCH.md).

2026-10-04 Dev233 fresh New Game/Recruit crashed before M13 load: original
Combat suspension attempted to hide the uninitialized objectives window.
Matching dump/source/disassembly identifies this lifecycle defect; dev234
guards hidden-viewer access and passes compiled lifecycle/input tests.
All502 host tests and ARM/package validation pass; Vita3K installed hashes
match without launch. Development save/reload and physical
fresh-start recovery remain open. See [current evidence](LIVE_PROGRESS.md).

2026-10-04 Recruit M13 play on dev230 reached the final gate then crashed
before mission completion. User reports largely intact ambush/rope/script/tank
progression with slowdown and unexpected cutscene audio. Matching dump leads
to uncaught WAVE decode allocation failure; dev233 containment passes focused
audio tests, all501 host checks and ARM/package verification; Vita3K installed
hashes match without launch. Physical correction, audio ownership and heap pressure remain open;
no M01 transition acceptance. See [gate crash](M13_GATE_CRASH.md).

2026-10-04 The user completed Tutorial on physical Vita dev230; matching log
shows all six original objectives accomplished. Remaining scope/light defects,
repeat/soak and PSTV acceptance stay open. The intended M13 save was absent;
save restore and M13-to-M01 transition remain untested. Dev232 stays packaged
and undeployed. See [physical completion](LIVE_PROGRESS.md).

2026-10-04 Dev232 restores L for original edge-triggered weapon use/sniper
scope, preserving Triangle Action and D-pad zoom. Compiled original-setter
regression and all 500 host tests pass; ARM/package checks and Vita3K installed
hash verification pass without launch. Dev230 remains running
on Vita, with corrected scope behavior not yet physically tested.

2026-10-04 Dev231 corrects duplicate WW3D clock writes in native gameplay and
pause, preserving original TimeManager ownership. The original animation
method reproduces the old reset defect under irregular frames; two focused
checks pass after correction. The user-reported smoke-stack light restart
remains physically unverified. Dev230 continues its manual tutorial test;
dev231 passes 499 host tests and ARM/package checks; Vita3K installed hashes
match without launch. See
[animation clock evidence](ANIMATION_CLOCK_OWNERSHIP.md).

2026-10-04 Dev230 physical repeat reached Logan's conversation, confirmed by
the user and original `MTU_LOGAN_START` runtime events. The prior first-frame
particle-table crash did not recur before that checkpoint. Manual menu input
was used because acknowledged automated Cross taps had no observed effect.
Dialogue/audio, controls, progression, performance and soak remain open.
This is a checkpoint result, not complete mission acceptance.

2026-10-04 Dev229 failed physical Tutorial testing before Logan's conversation.
The process-matched dump supports missing original PointGroup table
initialization at native startup. Dev230 restores the original lifecycle;
494 full host checks, three lifecycle checks and ARM/package identity pass.
Vita3K title installation is hash verified without launch; physical repeat
is recorded above. Movie/menu observations
do not establish gameplay acceptance. See
[particle lifecycle evidence](POINTGROUP_LIFECYCLE_CRASH.md).

2026-10-04 Dev229 physical Vita frontend validation resumed. The installed
SELF hash matches the packaged candidate; the original executable backup is
verified. Physical launch, startup movie decoding/audio and main-menu
activation have matching logs. The user confirmed smooth visible movies,
no audio issues and a readable menu. Navigation/tutorial, projected shader
execution, mission correctness and soak acceptance remain pending; PSTV is
untested. See [live physical progress](LIVE_PROGRESS.md).

2026-10-04 Dev229 implements opt-in projective UV/divisor storage and fragment
division through the established renderer/vitaGL path. Host production-body
and shader-source checks pass;494 focused tests and six ARM actions pass.
The dependency's30 archive members retain ARMv7/VFP-register attributes.
Native shader compilation, projected pixels, generic projector/APT execution,
physical acceptance and mixed wchar_t ABI remain open. A later source-only
retained queue now routes null-cull-volume transition and stealth passes through
the native emitter, but it has no compile or runtime evidence. See
[projective correction](PROJECTIVE_TEXTURE_COORDINATES.md).

2026-10-04 Dev228 corrects nonuniform-scale/shear normal transforms in direct
lighting and direct/indexed generated coordinates. The pre-fix assertion fails;
1,000 normal cases pass sanitizers,492 contracts and six ARM actions pass.
Projective texture interpolation needs dependency/shader support and remains
open, as do native pixels, performance and mixed wchar_t ABI. See
[renderer normal evidence](NORMAL_TRANSFORM_AND_PROJECTIVE_BOUNDARY.md).

2026-10-04 Dev227 corrects the ambient render-state identifier from26 to139.
Two numeric API regression failures are reproduced before the fix;13 executable
checks,492 focused tests and136 ARM compile/link actions pass. Physical lighting
and existing mixed wchar_t ABI remain open. See [state evidence](DX8_AMBIENT_STATE_ID.md).

2026-10-04 Dev226 surface raster pitch cleanup passes19 production-method
ASan/LSan/UBSan cases,492 focused contracts and651 ARM compile/link actions.
Source and ELF/map hashes are retained. Native surface uploads, pixels,
canonical packaging and mixed wchar_t ABI remain open; no runtime gate closes.
See [surface cleanup](SURFACE_RASTER_PITCH_CLEANUP.md).

2026-10-04 Dev225 closes the selected script compiler review denominator. Two
live M03 `RMV_Engineer_Wander` bindings no longer perform a dead int-pointer-int
round trip before using a fixed animation literal; their saved field and slot
remain unchanged. The sole warning left is an unbound PDS test receiver whose
only attaching controller is also unbound across all 27 maps, classified with
proof rather than changed. All 491 fast contracts and 634 ARM actions pass.
Native M03 behavior and the mixed wchar_t ABI remain open. See
[script cluster](SCRIPT_LAYER_SWEEP.md).

2026-10-04 Dev224 is the current fast compile/link candidate. The duplicated
M08/M10 Apache controllers now reject negative and gap timer/event indices,
preserve the authored `-1` exit sentinel, and reload the reporting Apache's
area after the active area changes. Eight unchanged-original invalid callback
routes fail under UBSan; corrected callbacks and valid/high-timer routes pass.
All 491 fast contracts and 634 ARM actions pass. The optimized 45-unit script
denominator now has three remaining pointer-cast warnings; the two Apache
format warnings are gone. Native mission behavior and the wchar_t ABI remain
open. See [script cluster](SCRIPT_LAYER_SWEEP.md).

2026-10-04 Dev223 supersedes Dev222 as the current fast compile/link candidate.
M09 camera activation now iterates its five stored slots; the original callback
fails at index five under UBSan and the corrected callback passes four cases.
Host617/ARM634 actions and485 fast contracts pass;44 script units recompile
with the camera warning removed.15 M09 bindings are retained across27 maps.
Native camera effects, full mission acceptance and wchar_t ABI remain open.
See [script cluster](SCRIPT_LAYER_SWEEP.md).

2026-10-04 Dev222 is the current fast compile/link candidate. Three verified
Mission03 synchronous pointer exchanges gain host-only scoped tokens; actual
script callbacks pass sanitizers and native preprocessing remains unchanged.
Host runtime link, ARM six actions,485 fast contracts and73 focused checks
pass. Dev210 remains the latest canonical package; full M03 gameplay, native
acceptance and the existing wchar_t ABI warning remain open. See
[script cluster](SCRIPT_LAYER_SWEEP.md).

2026-10-03 Dev210 supersedes Dev209 as the latest canonical package: host gates,
661 ARM actions, artifact/diagnostics validation and Vita3K install-only hash
verification pass. The bounded audio correction recovers 255 WAVs; eleven
decode cases remain open. No launch or physical acceptance. See
[audio compatibility evidence](ALL_ARCHIVE_WAVE_SWEEP.md).

2026-10-03 compile closure supersedes historical uncompiled statements below:
31 host binaries,60 ASan/UBSan invocations,5 TSan probes and793 Python tests
pass. Fast ARM links with652 source/object hash pairs;17 current state fields
are reconciled. Shared trim overlap is repaired and rebuilt; M13 damage smoke
and prewarmed smoke pass two ASan/LSan cycles. Clean CI 37156208052 passes host
and ARM. Canonical A3.5-dev209 passes package validation and Vita3K install-only
SELF verification. Native acceptance remains open; no launch or physical
deployment occurred. See [compile closure](COMPILE_CLOSURE.md).

2026-10-03 shared discovery regression:218 source/Python checks across16 modules
pass after global general/HUD settings and default-loiter roots, factory-scoped
sound references, ordered loiter entries and conservative enum evaluation.
Fresh Tutorial/M13/M01 receipts retain unresolved findings. Global WAV and fixed
HUD texture members were inspected read-only; playback/rendering remains open.
The cinematic primary-ID buffer correction is source-only and uncompiled;
301 registered patches, active staging receipt unchanged. No build or launch;
native/runtime gates0/10. See [complete review](MISSION_RESEARCH_REVIEW.md).

2026-10-03 authored audio audit: Tutorial221/M13566 candidate WAV headers
admitted; M01 has111 admitted and11 oversized RIFF declarations. Original
3D sample loading now forwards actual allocation length through a bounded
provider API in source. Compatibility and runtime proof remain open; no build
or launch. See [audio bounds coverage](MISSION_WAVE_HEADER_COVERAGE.md).

2026-10-03 voice continuation links unresolved global references to 8,111
soldier preset options and separate Tutorial/M13/M01 serialized dialogue.
Most affected options are DIE tables; original death audio has a different
owner. M01 object106050 has an idle-to-search voice lead. 220 focused source/
Python checks pass; no C++ build, launch or native gate. See
[soldier voice coverage](MISSION_VOICE_ROUTE_COVERAGE.md).

2026-10-03 event/callback continuation traces 1,140 source call sites and
3,231 binding contexts across Tutorial/M13/M01. No resolved slot-fill candidate
is found in this scope; five parser contexts and the four previous slot leads
remain open. Definition-database identity is now checked before using authored
parameters. 191 focused Python/source tests pass; no build/launch/native gate.
See [cinematic event routing](CINEMATIC_EVENT_ROUTES.md).

2026-10-03 full-overview review accounts for every supplied section, all
16 system groups and 13 mission sources. Two source-count discrepancies and
uncertified media/runtime claims remain explicit. POSIX completion polling,
terminal publication and texture-worker cancellation are corrected in source,
uncompiled. 170 focused Python/source checks pass. See
[complete mission overview review](MISSION_RESEARCH_REVIEW.md).

2026-10-03 lookup continuation moves the recorder reset before level load and
adds opt-in bounded factory/object/conversation/text-file observations through
original owners. A load-only analyzer preserves strict timing and route gates.
157 focused Python/source checks pass; C++ worker/serialization probes remain
uncompiled under the build/launch hold. See
[script lookup diagnostics](SCRIPT_LOOKUP_DIAGNOSTICS.md).

The complete audit series, reproduction steps, unbuilt-source limitations and
repository protection status are collected in the
[content audit index](CONTENT_AUDIT_INDEX.md).

2026-10-03 cinematic-lifetime continuation traces all 166 reached text
candidates in original float32 order, with separate primary-death tails and
external slot-fill uncertainty. It corrects the custom-event inventory's
argument roles. Four normal no-producer slot leads, the conditional M13 HIT6
damage/voice lifetime and two M01 finale audio-signature leads remain open.
117 focused Python/source checks pass; no build, launch or native acceptance.
See [cinematic slot lifetimes](CINEMATIC_SLOT_LIFETIMES.md).

2026-10-03 text/prompt continuation: eleven missing English M13/M01 control
hints now use the existing Vita adapter, uncompiled. The read-only scanner
resolves direct HUD/objective IDs and original DDS image alternatives, and
retains absent names from variable/array/cinematic parameters. M13 has six
unlocated dialogue candidates, including Area 2 wrong-way cases and an opening
cinematic bark. 93 Python/source checks pass; runtime and voiced PC guidance
remain open. See [text and prompt coverage](MISSION_TEXT_AND_PROMPT_COVERAGE.md).

2026-10-03 conversation continuation: a missing CONV10.CDB startup load is
restored in native and interactive host source through the original managers,
uncompiled. The read-only sweep covers 3,606 global records and 65/570/89 level
conversations for Tutorial/M13/M01. Authored level text/voice links resolve in
both translation candidates; global sound and literal/computed-name leads
remain open. 74 Python/source checks pass; no build, launch or physical
acceptance. See [conversation coverage](MISSION_CONVERSATION_COVERAGE.md).

2026-10-03 authored-binding continuation: Tutorial/M13/M01 parameters, spawner
IDs and cinematic script provenance are now decoded. M13's ledge drop uses an
M08 helper; M01's unresolved ConYard filename has an authored zone binding.
55 Python/source checks pass. All reference gates remain incomplete: unresolved
ID/definition lifetimes and dynamic content need further investigation. No
build, launch or physical acceptance. See [binding audit](AUTHORED_MISSION_BINDINGS.md).

2026-10-03 integration follow-up: the full Scripts manifest exposes duplicate
original `strtrim` definitions. A source-local rename preserves both original
implementations. Target-attachment negative controls and integration inventory
now cover the manifest expansion. Mission ranks gain user-file persistence
beneath original RegistryClass score/replay calls; prepared C++ storage and
original-owner tests remain uncompiled/unrun. 41 static/diagnostic checks pass;
no build, launch or new native acceptance. See
[static linkage and mission ranks](STATIC_SCRIPT_LINK_AND_MISSION_RANKS.md).

2026-10-03 campaign closure review: reconciled the supplied mission inventory
against upstream source. All 13 campaign units are now selected through the
original 45-entry Scripts.dsp manifest in native and host graphs (44 code
units plus the static provider replacing DLLmain). Seven previously omitted
mission files are included. 21 focused static/Python checks pass. These source
changes are uncompiled; retail ID-to-owner classification, level-attached
script parameters, and mission runtime remain unverified. Read-only E: data
inspection confirmed campaign.ini's 36 entries from M13 through M11 and the
source report records per-archive hashes plus ID differences needing
call-site classification. The source parser counts 3,480 Find_Object calls
versus 3,478 in the supplied summary. See
[campaign source map reconciliation](CAMPAIGN_SOURCE_MAP_RECONCILIATION.md).

2026-10-03 diagnostics follow-up: a candidate-bound runtime gap analyzer and
read-only VDB1 PSTV collector are implemented. Dev197 PSTV identity and
installed SELF hash were verified; its four flight sidecars and persistent
runtime log were pulled with matching device/local hashes. The active M01
sidecars show six frames and the original opening conversation. A later M13
completion marker exists in the persistent log, separate from the retained
15-frame M13 save-reload sidecars. No native mission-coverage gate was closed.
See [runtime gap diagnostics](RUNTIME_GAP_DIAGNOSTICS.md).

2026-09-27 follow-up: additional startup particle lifetime/LOD defaults,
mission-rank persistence, radio-input and round-transition gaps are confirmed;
projector render targets remain unsupported. Nested W3D scan finds 14 unresolved
texture names as leads, not confirmed asset defects. 81 Python checks pass,
no build/launch or native acceptance. See [follow-up audit](DEEP_AUDIT_FOLLOWUP.md).

2026-10-02 source-only follow-up: all five required script owners and three
W3D owners from the cross-system audit are now source-selected; Vita startup
registers their four original loaders and restores particle lifetime/LOD
defaults. The original Options template and its supported Tech Options route
are selected; unsupported entries are hidden. Static sweep reports no
unselected script/persistence owners across the 17 maps. Changes are
uncompiled. M01's attached `X01_ConYardDrop.txt` remains absent; death,
failure, save/load and multiplayer gaps remain open. 36 focused Python tests
pass; no build, launch or native acceptance. See
[cross-system deep audit](CROSS_SYSTEM_DEEP_AUDIT.md).

Earlier audit snapshots follow; their counts are historical.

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

M13 level/preset follow-up: three further original owners remain missing from
both targets: Mission03.cpp, Test_RMV_Toolkit.cpp and Toolkit_Sounds.cpp.
Decoded references cover both SAMs, six sound emitters and four building
speakers. Expanded closure: 75 scripts/301 definitions; all 41 reached
persistence-factory owners and Load methods are present. Audit only; no build
or launch. See [additional owners](M13_ADDITIONAL_SOURCE_OWNERS.md).

2026-09-27 video-driven correction: The Scorpion Hunters reference exposes a
whole missing Area 2 owner plus shared cinematic/controller helpers. Existing
Dev207 ARM and inspected host binaries each lack 15 of 62 required M13 factory
methods. Five original files are now source-selected in both targets; they
have not compiled or executed. New source/link gates and 28 Python checks pass;
old binaries correctly fail the link gate. No builds, launches or deployment.
Full sequence coverage and native acceptance remain open. See
[video coverage audit](M13_VIDEO_COVERAGE_AUDIT.md). The video's M01 label maps
to retail M13.mix; engine M01.mix is the following mission.

Current source-only audit: 290 deterministic patches now stage successfully.
Audio flush and enqueue now share the queue lock; destruction occurs outside
it. Concurrent stress coverage is prepared but uncompiled/unexecuted.
The additional 2D/3D scene-removal lifetime and duplicate audio-completion
corrections are integrated but have not compiled or run. New regression entry
points are prepared. No build, package, install or launch under the current user
restriction. Last host executable is unchanged; native freeze/performance and
complete M13/M01 remain unverified. Details: performance ledger.

Tank-track follow-up: repeated TrackedVehicle::Render at one sync timestamp
overwrote the scroll rate with zero. A reproduced production-method fixture
now passes after preserving the first update while retaining every parent
render call. Forward/reverse/stop/reset checks pass with sanitizers; ARM object
compiles. 287 patches stage. Whether this explains the reported native tread
appearance remains unverified; earlier mission replays precede this guard.

The same source also passes two complete 5,000-frame M13 intros with original
audio under ASan/LSan: camera handback, rappel advancement, both engineers alive
and detached, finite physics and all audio handles released. No new native run.

Original-audio M01 replay now passes two 1,800-frame cycles at 200 ms with
ASan/LSan, finite physics, zero decode failures and all audio handles released.
The second-cycle failure exposed logical-sound deletion during scene removal;
the method now retains itself until state is cleared, and collection advances
its iterator before removal instead of reusing the deleted list node. A fast
asset-free three-sound cleanup test also passes. Eleven focused tests pass;
affected audio objects compile for ARMv7 hard-float/wchar16. 286 patches stage.
This does not establish native freeze resolution, A/V sync or mission completion.

The original audio release worker has a reproduced lock-order deadlock.
Detaching expired objects under the list lock and destroying them outside it
makes the same deterministic test complete under ASan/LSan. This is a real
source defect, not yet proof of the reported native M01 freeze. Original-audio
host now links; its M01 replay exposed a further host-only sample-handle
truncation before map loading, now corrected in staged source. 285 patches
stage; that latest pointer correction needs rebuilding. No game deployment.

Original-audio host integration now preserves object pointers through the
Miles-compatible user-data slots, which remain 32-bit on Vita. Provider
pointer round trips and continuous-sound lifecycle checks pass ASan/UBSan;
282 deterministic patches stage, including pointer-safe logical-hearing
callback arguments. Full original-audio mission replay remains
pending. No native audio, freeze or performance acceptance is implied.

2026-09-27 sorted-effect capacity checks reproduced two buffer overwrites and
a dropped/leaked node in the newly restored original sorter. The engine queue
now grows, and oversized pools preserve global triangle order while using
16-bit-safe draw batches. Eight asset-free ASan/LSan checks pass, including
interleaved depths, exact limits, draw counts and ownership. ARM objects compile;
these are not claimed as the cause of earlier native freezes or a performance
gain. Canonical host checks now include this coverage. See the performance ledger.

2026-09-27 sorted-effect integration: the full-port target now selects the
original triangle sorter instead of rejecting its submissions. The two-cycle
M13 host intro now completes 5,000 frames per cycle under ASan/LSan, observing
Havoc's rappel, camera handback, and both engineers alive and detached, with
finite physics throughout. Four affected Vita objects compile. The demo profile
is unchanged. Staging now contains 280 patches. Native effects, frame pacing,
A/V, M01 freeze and full mission completion remain unverified. No new game
package or deployment. Evidence and limitations are in the performance ledger.

2026-09-27 M13/M01 source pass: deterministic staging now has 278
patches. Saved `PathAction` borrowed pointers no longer acquire unbalanced
references during remap, and saved previous animations release the extra
lookup reference after attachment. Vita campaign cinematics yield on the existing 4 ms
work budget without forcing a yield after two cheap commands; M01 reuses the
bounded loading-time referenced-texture preparation already used by M13.
Physical Dev197 M01 frame 1 took 4.17 s, including 2.61 s rendering and 28
texture decodes/uploads, which motivates the loading-time change. No new
linked ARM game or native run of these follow-ups exists. Two-cycle ASan/LSan
host save replays now pass for M13 (600 frames/cycle) and M01 (1,800/cycle).
The last remaining borrowed-path leak was in VehicleDriver's saved pointer
remap, which incorrectly acquired a reference despite Initialize/Reset borrowing
the path. M13's 40,872-byte baseline leak is absent in the new replay.
A host-only 200 ms M01 replay also exposed an explosion-decal release-range
error in both rigid/skinned deletion paths. Correcting offset-plus-count bounds
removes the 314-byte/four-allocation leak in the repeated replay. Driver/decal
objects compile with the existing Vita configuration. Raw animation's x86
half-frame rounding bias has also been replaced by explicit floor in all three
samplers; numeric key-selection and original synthetic sampler output checks pass.
The integer conversion helpers also no longer perform undefined shifts;
one million input bit patterns pass UBSan. Original cinematic camera state
now survives a save/load roundtrip under ASan/UBSan. Four isolated Vita ARM
objects compile, but old active-cutscene saves and native playback remain
unverified. Neither mission is claimed complete. See
[performance ledger](PERFORMANCE_HYPOTHESIS_LEDGER.md).

2026-09-27 Dev207 packaged and Vita3K-installed, not launched: a private M13 save replay reproduced the
engineers' first invalid physics state at host frame 321. The original AI
path had zero distance and infinite look-ahead; a narrow original-PathClass
guard now passes two 600-frame host save replays with both engineers finite.
M01 save and smoke host routes pass two 1,800-frame cycles each. Focused
contracts and ARM link pass, but saved-action/animation leaks remain under
LSan. Package inventory and Vita3K title install/readback pass; no Dev207
runtime or physical result exists.
M01 native freeze, Campaign-first and reporter save/load remain open. See
[Dev207](DEV207_M13_ZERO_PATH.md).

2026-09-27 Dev205 follow-up: Vita3K launched M13 in a user-driven run and
wrote a structurally complete `savegame05.sav` identifying M13. No reload
occurred in the initial observed window; a later user run loaded that slot
and advanced gameplay. A separate
owned frontend test became unresponsive before Campaign selection and was
stopped. Campaign-first, M01 intro freeze and reporter save/load remain open.
See [Dev205](DEV205_CAMPAIGN_FIRST.md).

2026-09-27 Dev205 issue #1 checkpoint: a full-port-only empty-session guard
addresses the original Campaign-first `End_Game` call before M13 exists. Two
host Campaign-first/M01 cycles and canonical host/sanitizer/ARM/package checks
pass; Vita3K installation/readback passes. Launch was blocked by an existing
Vita3K process, so native Campaign-first, M01 intro and reporter save/load
remain unverified. Dev204 remains the latest public release. See
[Dev205](DEV205_CAMPAIGN_FIRST.md).

2026-09-27 Dev204: original project-authored R/V icon and version-stamped
LiveArea background, gate and launch image are packaged. Fast ARM/package,
177 focused tests and Vita3K install/readback passed. A bounded Vita3K capture
shows the icon and readable version on the installed LiveArea. The source tag
and release VPK hash match; no Dev204 gameplay or physical Vita/PSTV acceptance
is claimed. Dev202 remains the latest Practice gameplay evidence. See
[Dev204](DEV204_LIVEAREA_IDENTITY.md).

2026-09-27 Dev202: full-port mode-specific original loading backdrop selection
and original MultiHUD compiled/linked. Fast ARM package, 177 focused tests,
Vita3K install/readback passed. A later bounded Vita3K run selected original
Practice, logged backdrop state 96, displayed its original loading screen,
loaded `Skirmish00.mix`, rendered the world/HUD and accepted brief movement.
The 35-second window-only recording is silent. Full Practice gameplay,
natural exit, online loading and physical Vita remain unverified. The matching
source and VPK are published under the Dev202 prerelease; source CI and Pages
deployment passed. Dev200's live purchase response remains the strongest
verified multiplayer transaction.

2026-09-27 multiplayer Dev201: fixed ARM variadic UTF-16 player/chat formatting
and mounted user-owned retail M02 textures only for remote Glacier U1. Fast ARM
package and Vita3K install passed. Live RenCorner replay joined Skatepark, so
the Glacier texture and player-name visual fixes remain unverified. See
MULTIPLAYER_COMPATIBILITY.md.

2026-09-27 multiplayer Dev200: Vita3K joined RenCorner Glacier as requested
`PS Vita`, rendered the original purchase menu and received an original success
response after a zero-cost Nod Soldier selection. It reached 1,560 frames;
public listing still showed `PSVita`, and the three-minute runner timeout does
not prove a clean exit. Performance, respawn, vehicles, chat, round transitions
and physical Vita multiplayer remain open. See MULTIPLAYER_COMPATIBILITY.md.

2026-09-27 physical PSTV Dev197 return: the user loaded the pre-Ion M13
checkpoint successfully and EVA exit returned to the main menu. Installed
SELF hash matches the package; the matching log shows original load/post-load,
saved player/camera reuse, clean teardown and a new main-menu dialog.
Dependency preparation took 12.4 seconds and the first 15 gameplay frames
were slow, so this is a bounded correctness pass, not performance acceptance.
See [Dev197](DEV197_ISSUE1_SAVE_MENU.md). Issue #1 remains open for its other
reported behavior and longer PSTV progression.

2026-09-26 Dev197 issue #1 checkpoint: Dev196 M13 wrote a pre-Ion-beacon
`savegame03.sav`, but EVA exit tore down the app instead of returning to the
main menu. Dev197 routes confirmed EVA exit through clean session teardown
back to the original frontend. Canonical host/ARM/package checks pass and the
VPK is installed/hash-verified in Vita3K. The user then reloaded the M13
pre-Ion save, confirmed the restored game was correct, and exited to the
main menu. The matching log records original load/post-load, saved player/camera
reuse, clean teardown and frontend reopening. The bounded PSTV result above
supersedes the earlier PSTV-pending state; later progression remains open.
See [Dev197](DEV197_ISSUE1_SAVE_MENU.md).

2026-09-26 public status; runtime evidence from 2026-09-25: Vita3K ran the Dev195
ARM client, downloaded five TTFS packages, loaded City_U1, received the server
player/Soldier and rendered 9,723
frames. Bounded movement and START session teardown/menu return passed. Public
snapshot lists PSVita (no space); exact-name normalization remains unresolved.
Purchase dialog did not appear; multiplayer dialog dispatch/text/round flow and
full gameplay acceptance remain open. No physical performance/acceptance claim.
Exact evidence, limitations and setup: [Dev195](DEV195_RENCORNER_NATIVE_JOIN.md).
This supersedes the unlaunched state below. Dev195 is published as an experimental
[prerelease](https://github.com/TheGh0stShip/RenegadeVita/releases/tag/A3.5-dev195).
The matching source commit passed GitHub Actions; the downloaded release VPK
matches the tested package hash. No new runtime or physical claim follows.

## Historical checkpoints

2026-09-24 Dev195 package checkpoint: six missing original Combat owners now
link; state-machine syntax adaptation passes callback/save-load ASan/LSan test.
Loaded replication probes pass two cycles; all171 fast contracts pass. Dev195
packaged and installed/hash-verified in Vita3K, not launched. Host rejoin on
Uphill verifies60 player frames; public join-message visibility remains open.
Subsequent host soak passes 3,600 frames/normal teardown; no weather root-cause
claim from one sampled stack.
GitHub publication and native/full-multiplayer acceptance remain pending.
Current hashes/evidence: MULTIPLAYER_COMPATIBILITY.md. Dev194 notes are history.

2026-09-24 live-player checkpoint: original host now joins RenCorner as PS Vita,
loads negotiated DethRiver and completes 3,600 verified simulation frames. A
longer test exposed absent SpecialEffectsGameObj linkage; the unchanged original
owner is now linked and the subsequent live run passes. Explicit native tt://
one-shot entry is implemented/ARM-linked, not executed. Tutorial and UDP purchase
sanitizer regressions pass;14 reference/audit/ABI tests pass. Factory inventory
identifies six more unlinked Combat owners; float-VIS1032-byte leak remains.
No native/full-multiplayer acceptance or new VPK; Dev194 installed. Current
evidence: MULTIPLAYER_COMPATIBILITY.md. Earlier no-host-player notes are history.

2026-09-24 catalog/C4 checkpoint: HTTP403 remains fixed; all17 downloader/TLS
tests pass with original-engine cache checks. Purchase catalogs2004/2005 now
pass reference, original UI/availability and two-cycle sanitizer tests. Live
advances to a captured C4 float-layout mismatch; the fix passes four reference
vectors,1197 truncations and two loaded sanitizer cycles. Host/ARM link and
20 focused contracts pass. No post-fix live/player/native acceptance or new
VPK; Dev194 installed. Float-visibility channel inventory explains the1032-byte
Glacier leak, still unfixed. Current evidence: MULTIPLAYER_COMPATIBILITY.md.
The older missing-catalog checkpoint below is superseded.

2026-09-24 current checkpoint: HTTP403 fixed by exact retail TTFS User-Agent;
live host downloads/mounts five Glacier packages and loads the original world.
Vehicle state/occupancy/control, full outgoing client-control vectors, Soldier
occasional inventory and ammo event2003 pass focused original-owner tests.
Final host/ARM links, tutorial and UDP purchase/world sanitizer regressions pass.
Latest live failure is purchase-catalog class2004, not HTTP; class2005 also needs
integration. Raw-animation teardown leak1032 bytes remains unresolved. No public
player/native acceptance or new SELF/VPK; Dev194 remains installed. Current
hashes, limitations and exact next work: MULTIPLAYER_COMPATIBILITY.md. Older
checkpoint statements below describe their historical source state.

2026-09-24 movement checkpoint: modern Soldier frequent state, original physics
corrections and outgoing sniping/relative aim are implemented. Eleven reference
vectors and two loaded-object sanitizer cycles pass, including 1829 truncated
frequent updates per cycle. Original UDP purchase/world regression and ARM link
pass; 257 patches. Vehicle/full client contracts and native/public join remain
open. No new VPK; Dev194 installed. MULTIPLAYER_COMPATIBILITY.md has current
hashes/evidence; shared-state notes below are historical.

2026-09-24 shared-state checkpoint: modern Armed/Smart frequent and Defense/
Soldier occasional imports pass reference and loaded-object checks. Fixed a
host LP64 DataSafe long-conversion overread; Vita remains ARMv7 ILP32. Final
host/ARM links, original purchase/world and two-cycle tutorial sanitizer tests
pass; 255 patches. Full Soldier frequent/vehicle contracts remain incomplete.
HTTP403 is fixed. No new VPK/native/public-player acceptance; Dev194 installed.
Current evidence: MULTIPLAYER_COMPATIBILITY.md. Earlier checkpoints are history.

2026-09-24 soldier checkpoint: TT rare suffix now decodes transactionally and
applies supported fields through original soldier/animation/control/HUD owners.
Three reference profiles, 5904 truncations and two loaded-soldier sanitizer
cycles pass; original purchase/world/tutorial regressions remain passing.
Full ARM ELF links; 251 staged patches. Non-unit model scaling, full vehicle
permissions, occasional/frequent contracts and live player replication remain
open. HTTP403 remains fixed. No new VPK/native execution; Dev194 stays installed.
Current evidence and exact limitations: MULTIPLAYER_COMPATIBILITY.md.
This supersedes the wholly missing soldier-suffix notes below.

2026-09-24 replication continuation: HTTP403 remains resolved. An explicit host
downloaded-world probe now loads negotiated Hourglass through the original
runtime, then fails during modern replication, not asset preparation. The
captured packet confirms a 160-bit creation-layout mismatch. Source fixes cover
bounded reads, weapon type/count validation, modern creation/inventory and
physical rare fields, and the original camera-shake option owner. Host/ARM links,
focused protocol checks, all16 downloader tests, original UDP purchase/world and
two-cycle tutorial sanitizer regressions pass. Soldier suffix and other modern replication
contracts remain incomplete; normal modern gameplay stays disabled. No verified
player join/native execution or new VPK. Dev194 remains installed. Details:
MULTIPLAYER_COMPATIBILITY.md. This supersedes "no world"/unapplied-shake below.

2026-09-24 modern-admission checkpoint: one-shot TT diagnostic greeting now
receives real RenCorner resource offers. Fixed the modern options suffix and
basename/checksum resource selection; original game-data importers retained.
Reference vectors, 1437 truncated options, UDP/download fixtures, legacy
purchase/world and tutorial regressions pass ASan/LSan; full ARM ELF links.
The repository 403 is fixed: controlled comparison isolated its rejection of
our custom User-Agent. Exact retail TT/4.80.9000-20252502 returns200. The original
host now downloads/validates/mounts all four required Hourglass packages; no
world/player/native join. All 16 downloader sanitizer tests pass; ARM ELF links.
The options flag is DisableCameraShake; retained, not yet applied to gameplay.
243 patches, no new VPK; Dev194 remains installed. Full evidence and next
experiments: MULTIPLAYER_COMPATIBILITY.md. This supersedes zero-offer notes below.

2026-09-24 resource-preparation checkpoint supersedes earlier resource gaps:
original reliable offers now drive cancellable complete-cache preparation,
temporary original factory mounting and deferred original Start_Game. Flat
levels, stock-map overrides and nested MIX1/.dat/.pkg archives are supported.
15 cache/download/factory sanitizer tests, eight initial UDP preparation modes
and four archive modes pass. Original purchase/world/disconnect and tutorial
regressions pass ASan/LSan. Full ARM ELF links modern pinned TLS; 240 patches.
No downloaded-world gameplay, native execution or RenCorner player join yet.
Latest live admission has TT metadata but no resource offers: modern client
negotiation remains missing. No VPK; Dev194 remains installed. Full evidence,
hashes, native CA requirement and next actions: MULTIPLAYER_COMPATIBILITY.md.

2026-09-24 purchase-runtime checkpoint: ten further original owners linked in
full-port targets (24 AOW units total), including catalogs, purchase events,
terminal, dialogs and chat. Both factions' original menus, character purchases,
funds/refills, invalid indices and vehicle orders pass two ASan/LSan cycles;
startup harvester production completes through original simulation first.
Original UDP character purchase/replication/disconnect passes ASan/LSan.
The host-only UTF-16 edit/chat overread is fixed using existing helpers.
Full ARM ELF links and verifies ELF32 little-endian ARM EABI5 hard-float;
238 deterministic patches reproduce the source. Six resource/5 staging/3 ABI
checks pass. TT resource type8 and manifest routing are reference-researched,
not implemented/accepted. No public join, new VPK, native execution or physical
acceptance. Dev194 remains installed. See MULTIPLAYER_COMPATIBILITY.md.

2026-09-24 AOW source checkpoint: integrated eight specialized original building
owners, harvester AI, Obelisk/announcement/chat/loading events and original flood
protection (14 units, full-port-only source selection). The missing preset
491590001 was the unlinked WarFactory class, not evidence of custom server data.
This advances live original world import to announcement 1016, also previously
unlinked. Its original importer wrote instead of reading the radio-command word;
the corrected field-consumption test passes ASan/LSan. Local C&C_Walls server/
client replication, 60 frames, disconnect and teardown pass ASan/LSan after
unfinished-cinematic and harvester-observer lifetime fixes. Nineteen ARM objects
compile. Latest live attempt stops at unresolved map lookup, so latest events
are not live-accepted. No native execution, VPK or public player-join claim.
Incremental staging now syncs after all patches: repeated pass changes 0/1946
managed files; seven staging tests pass. 234 patches reproduce current source.

2026-09-24 subsequent world-admission work: the incoming public-options capture
and offline original-import replay resolve C&C_Walls.mix correctly and consume
all 1198 bits. This disproves the suspected legacy options-layout mismatch below;
the earlier empty-map cause was not captured. Connection-owned TT accept metadata
now retains the observed revision/repository without advertising TT capabilities.
415 truncation cases, unaligned reads, original transport/options and separate
host world replication/disconnect pass. Two changed ARM objects compile.
An authorized live host world load then reproduced a null definition dereference
in NetworkGameObjectFactoryClass::Create while importing server objects. This is
not a successful player join. Missing-preset failure propagation and focused
regression coverage are being implemented; server package negotiation remains
open. No new VPK or native execution; Dev194 remains installed.

2026-09-24 compatibility-key continuation: fixed original CRCEngine's host LP64
word width and unaligned loads, four-byte build-stamp access, and TT-compatible
EOF asset checksum reads with explicit error cleanup. Uses reference-verified
retail wire build 838, separately from Vita artifact identity; no TT revision is
advertised or final key copied. Sixteen original-PC key and twelve TT data-CRC
oracle vectors pass; 832 checksum cases pass UBSan (512 failed before).
File-read failure/cache/retry and build-stamp tests pass ASan/UBSan. Native ABI
guards and durable architecture instructions are now in the normal workflow.
Full host runtime and four ARM objects compile; original transport/options,
separate-world replication/disconnect, synthetic TT response and two-cycle M00
regressions pass. One bounded host RenCorner attempt now receives server options
instead of the prior version refusal, but the legacy parser yields an empty map.
TT options layout/metadata/package negotiation remain incomplete: this is NOT a
missing-map diagnosis, verified identity acceptance, native run or player join.
227 deterministic patches reproduce the source. No VPK; Dev194 stays installed.

2026-09-24 identity continuation: original challenge events are now linked,
with a private numeric-retail serial provider and original pre-world response
dispatch. Twelve synthetic comparisons against the user's pinned TT DLL pass;
normal and ASan/LSan captured-greeting replay sends a verified response over
UDP, and missing credentials fail cleanly. Six focused tests, original transport/
options/codec and ASan/LSan world/disconnect checks pass; six ARM objects compile.
One live identity attempt exited cleanly but received no options in ten seconds.
This does NOT establish server identity acceptance or a RenCorner player join.
The next attempt captured "Version mismatch." Public TT source identifies the
executable/data compatibility-key check, not the scripts-revision check, as its
origin. The port's unstamped build placeholder and full key calculation are the
next investigation; no key/version override was added. Message capture and the
seventh changed ARM object pass. Credentials remain private;
no new VPK, native run or physical acceptance. Dev194 remains installed.
See MULTIPLAYER_COMPATIBILITY.md; earlier missing-identity notes are superseded.

2026-09-24 RenCorner live-admission checkpoint: user supplied AOW endpoint
51.222.10.72:5001. One host original-client attempt received a 99-byte TT
reply advertising https://ttfs.rencorner.net.co/marathon, then crashed at an
absent class-1017 (GameSpyScChallengeEvent) factory. Offline replay pinpoints
the null dereference. Full-port now rejects unsupported network classes with
an explicit protocol-failure state and deferred cleanup; identical reply
passes normal and ASan/LSan controlled-failure tests. This is NOT admission
or gameplay success. Native connection-preserving world adoption and libc
socket-descriptor corrections compile for ARM. Host transport/options/codec,
35 contracts and separate-world replication/disconnect regressions pass;
221 deterministic patches match tested sources. No new VPK or native run;
Dev194 remains installed. TT identity/challenge response, package negotiation
and native verification remain open. See MULTIPLAYER_COMPATIBILITY.md.

2026-09-24 remote-world continuation: separate original server/client processes
load retail Skirmish00, retain the accepted UDP connection, replicate the
server-created player/soldier and run 60 client frames. Normal and ASan/LSan
passes exposed and now cover rooted map-cycle lookup, host UTF-16 MOTD read,
network timeout use-after-free, visibility hints leak and a shared conversation
guard leak. Silent-peer timeout and tutorial/skirmish sanitizer regressions
pass. Seven ARM objects and 219-patch reproducible staging pass. Final normal
and sanitizer runs also explicitly pass server-observed disconnection.
This is not native multiplayer or RenCorner acceptance. Vita frontend adoption,
TT admission/TLS/download negotiation and multiplayer UI remain incomplete.
No new VPK; Dev194 remains installed. See MULTIPLAYER_COMPATIBILITY.md.

2026-09-24 server-options continuation: original UDP options import now reaches
a deferred, validated original GameInitMgr start request. Fixed Data/ archive
existence lookup and missing-map acceptance when no popup exists. Ten options
and 18 transport cases pass normally and under ASan/LSan; 14 frontend contracts
and six ARM objects pass. Remote world adoption remains deliberately disabled
in Vita so it cannot reset an accepted client session into single-player.
No remote gameplay, TT acceptance, new VPK or physical acceptance is claimed.
See MULTIPLAYER_COMPATIBILITY.md; Dev194 remains installed.
Final checks: tutorial/skirmish two-cycle regressions, 11 TTFS tests, packet
codec/config tests and matching 215-patch restage pass. No native runtime proof.

2026-09-24 original client transport: fixed reproduced missing LAN/WOL mode
dereferences and disconnect-before-server-FPS-replication crash. Eighteen
original UDP acceptance/refusal/cleanup sessions pass on host and ASan/LSan;
four changed ARM objects compile. Tutorial/skirmish each pass two cycles,
codec/config regressions pass, 214-patch restage matches tested sources.
This does not yet connect remote map loading, TT negotiation or RenCorner.
No new VPK; Dev194 remains installed. Details in MULTIPLAYER_COMPATIBILITY.md.

2026-09-24 TTFS continuation: official PackageEditor generates two asset-free
fixtures reproducibly. Native C++ manifest/download/cache code and original
read-only file-factory adapter now pass 11 host tests, including download to
original-engine read/seek, malformed inputs, rollback, certificate rejection
and explicit trusted-CA success under ASan/UBSan/LSan. ARM objects and a
standalone transport link probe pass; M00/Skirmish00 pass two host cycles each.
Native downloader is compile-only until the SDK's old OpenSSL backend and
trust bundle are replaced/validated. Automatic TT repository negotiation,
client-only join and RenCorner acceptance remain incomplete. No new VPK or
installation; Dev194 remains installed. See MULTIPLAYER_COMPATIBILITY.md.

2026-09-24 new user scope: skirmish and native TT/W3DHub interoperability,
targeting RenCorner as `PS Vita` with server package downloads. Original
Skirmish00 now passes two host session/load/run/cleanup cycles. The original
WWNet packet codec passes 18 UDP loopback cases and independent retail
CRC/header checks after an OpenW3D-cross-checked width correction. This is
source-only progress, not modern TT or live multiplayer support. Config,
changed ARM objects, 577 malformed packet cases and ASan/LeakSanitizer skirmish
cycles now pass. All four TT archives supplied by the user are checksum-verified
and inventoried outside the repository. See `MULTIPLAYER_COMPATIBILITY.md` for exact scope,
upstream pins, gaps and commands. Dev194 remains installed. The earlier
campaign pause and unresolved M13/M01 checkpoint below remain historical facts.

2026-09-24 wrap-up: development paused at user request. Expanded host testing
exposed a coverage gap: MissionX0, Mission01 and cinematic object factories
were present in Vita but absent from the host target. They now link, and a
host-only cinematic file-handle truncation is fixed. The original M13 intro
now starts in the host test, then hits its explicit unsupported sorted-mesh
render boundary. The new 80-second scripted actor probe has not completed.
Earlier 152-object/28-observer inventory counts lack mission-start behavior
and are superseded pending regeneration. Normal host build and nine focused
tests pass; ASan build was interrupted for wrap-up. No new package, install,
push, runtime acceptance, or native performance claim. Resume details are
local; the next technical step is the host SortingRenderer boundary.

Current source-only M13 candidate now prepares 13 original intro render models
and 24 animations, including Havoc rope descent and engineer paths, during
loading, prepares seven
distinct world vehicle/turret killed-explosion definitions, and restores the
DX8 COUNT2 UV translation used by tracked-vehicle treads. Original M13 host
smoke resolves the authored animations/bones and moves the Havoc trajectory
bone down 13.48 Z units across frames 0-200; both SAMs still die normally in
two prewarmed cycles. Two M00 host cycles and the 13-check renderer lifecycle
test pass; edited Vita ARM objects compile. Havoc's rendered body pose,
engineer persistence, rocket-soldier movement, tank tread visuals, medium-tank
barrel material, full-scene FPS/A-V sync, and campaign progression remain
unverified. The source is ahead of Dev194; no newer VPK was packaged,
installed, or pushed. The separate mission-wide inventory in
`M13_MISSION_INVENTORY.md` combines all 137 MIX entries, 315 original level
dependency records, a two-cycle 152-object/28-observer census, 27 resolved
cinematic presets, and a 259-W3D dependency closure; it does not claim late
mission behavior or visual correctness.

Latest M13 source-only work: original retail `Air Explosions Twiddler` selects
between two explosion definitions. Previous loading-time preparation warmed
only one random choice, leaving an intermittent first-SAM spike. Full-port
preparation now warms and releases both original choices without spawning or
retaining an effect. Together with two WW3D redundant-load fixes, a two-cycle
non-sanitized host replay measured 0.27-0.64 ms at both SAM damage boundaries;
ASan/LeakSanitizer passes at 1.09-1.49 ms. Both SAMs still die normally, and
changed Vita ARM objects compile. This does not prove full M13 progression,
original visuals, Vita3K/native FPS, or the reported freeze resolved. No new
VPK was packaged, installed, or pushed.

Latest M13 source-only finding: both retail SAM death scripts create original
explosions, and the WW3D asset manager repeatedly reparsed successfully loaded
W3D files for unresolved child prototype names. A bounded full-port cache
reduced the measured non-sanitized second-SAM host pause from 1.78-2.26 s to
0.71-0.77 s across two cycles. Two ASan/LeakSanitizer cycles pass; the edited
asset-manager object compiles for ARM. This does not resolve the residual
subsecond stall, prove original visuals or A10 progression, establish Vita3K
FPS, or accept a physical-Vita build. No new VPK is packaged or installed.
See the performance ledger and live progress for evidence and next gate.

Follow-on source-only result: original aggregate fallback redundantly loaded
missing W3D children after the on-demand manager already tried them. The
full-port fix skips that duplicate attempt only while on-demand is enabled.
In a two-cycle non-sanitized host replay, second-SAM `Apply_Damage` is now
0.3-0.6 ms; first-SAM damage still takes 0.14-0.46 s. The prewarmed SAM route
passes two ASan/LeakSanitizer cycles, and the aggregate object compiles for
ARM. This is neither a full M13 gameplay pass nor a native/Vita3K FPS result;
decal/collision first-use and other campaign issues remain.

Latest source-only M13 work: Dev194 mesh-boundary samples and the pinned
vitaGL FFP source identify CPU mesh submission, not draw-end or measured GPU
time, as the larger steady render cost. Untransformed pass-through texture
coordinates now use an equivalent direct UV path; the edited renderer object
compiles for ARM. The original script-linked M13 SAM smoke continues to pass
two ASan/LeakSanitizer cycles. No runtime FPS improvement, last-SAM freeze
resolution, A10 transition, or physical acceptance is claimed; no new VPK is
packaged or installed. See the performance ledger for source identifiers and
the required fixed-route comparison.

Current source is ahead of the latest packaged Dev194 and the internal
Dev195 compile-only ELF. The host M13 harness now links original `Test_DLS.cpp`
and verifies the retail Area 4 controller; two M13 and two M00 120-frame
cycles pass ASan/LeakSanitizer after a zero-fuzz fixed-width WWMath float/double
validity patch. A host-only SAM smoke also kills both retail M13 SAM objects
twice under ASan without a crash. This closes a host ABI overflow, not the reported Vita3K
last-SAM freeze or the 60 FPS target. No newer VPK was packaged or installed.
See `LIVE_PROGRESS.md` and the current performance ledger entry.

Current candidate: A3.5-dev194 passed canonical host/sanitizer, 174 existing
tests, original M00/M01 host-runtime cycles, ARM, SELF/VPK identity, and
diagnostics packaging; installed to Vita3K but not launched. The four animated
render models consumed at the end of the candidate-matched Dev192 M01 trace are
now warm-only, preserving fresh per-cinematic instance state. They are
`vxag_nod_heli`, `VxAG_X1Borca`, `X1c_AG_xplosion`, and `X1C_AG_Missile`; other
M01 preparation remains unchanged. The Dev193 sampled PostThink profiler
restoration is included. VPK SHA-256
`8b7ba2c0bcb8a57eaee978041ca47765807492b09d14329e6c0652e4da61c15c`; install
receipt `build/vita3k-backups/A3.5-dev194-setup-20260924T024409349999Z/`.
The Dev192 trace recorded M13 completion and M01 transition, then M01's first
visible frame (5.93 s) and frame-2 entry into `X1H_Hover_Troop.txt`; it ends
after those four cache consumes. The freeze call is not identified. M01 freeze
resolution, rope animation, finale double-Havoc, and performance are not yet
verified. Two focused source contracts passed post-build and are wired into the
next canonical test run. See `BUILD_STATE.json`, `LIVE_PROGRESS.md`, and the
Dev194 performance-ledger entry.

Current candidate: A3.5-dev193 passes canonical host/sanitizer, 174-test,
original M00/M01 host-runtime, ARM, SELF/VPK identity, and diagnostics
packaging gates; installed to Vita3K but not launched over the active Dev192
session. Canonical staging now verifies the preserved `gameobjmanager.cpp`
baseline and reapplies the exact guarded PostThink sampler transform after the
Dev190 preservation patch, restoring 1-in-16 per-object timing and sampled-only
object identity lookup. Exact eligible-object counts remain. VPK SHA-256
`d373428f36dbbeb533e074464f6a72a0eea910cd522a851565b91284b4c0a8c9`; install
receipt `build/vita3k-backups/A3.5-dev193-setup-20260924T021712937253Z/`.
Dev192's 5.93 s first M01 frame included 5.03 s simulation, but 1.89 s of its
PostThink profiler was intrusive, per-object timing; this does not establish
that instrumentation caused the freeze or all of the stall. M01 aircraft
freeze, Havoc rope animation, finale double-Havoc, and performance remain
unverified. See `BUILD_STATE.json`, `LIVE_PROGRESS.md`, and the Dev193 ledger.

Current candidate: A3.5-dev192 passes canonical host/sanitizer, 174-test,
original M00/M01 host-runtime, ARM, SELF/VPK identity, and diagnostics packaging
gates; it is installed in Vita3K but not launched. Campaign runtime-log appends
now synchronize at reset/startup, 120-frame flight checkpoints, fatal capture,
and final flush rather than after each record; campaign record capacity is
2048 bytes. M00 demo per-line sync and 768-byte capacity are unchanged. VPK
SHA-256 `776f7fd028b666a489323be375524f2c87abd9595d4147cb603c7a2ee12e30a2`;
ELF SHA-256 `694ac2da9d62bd029336b227ec1338e53f3fe97fa242cf8f11e8fe6684d72472`.
This targets a plausible instrumentation cost and the truncated Dev190 record,
not a proven freeze cause or measured performance gain. A fresh Dev190 log ends
at frame 7308 with M13 `MX0_A04_CON012` still TALKING, speech stopped, and its
next-remark timer at 0.301 s; this localizes the symptom to the following
conversation completion/update but does not identify the failing call. Its
flight sidecars are mixed Dev185/Dev190 and rejected. The user-owned Vita3K
instance remains active; do not launch or commandeer it. NPC reload
behavior, visible treads, M13 freeze, campaign lag, and runtime acceptance remain
unverified.

Current candidate: A3.5-dev191 passed canonical host/sanitizer, 173-test,
original M00/M01 host-runtime, ARM, SELF/VPK identity, and diagnostics packaging
gates; it is installed in Vita3K but not launched. It converts tracked-vehicle
world displacement to the per-second rate expected by the original UV mapper,
and canonical staging now retains accepted Dev190 runtime changes. VPK
SHA-256 `4d1c39b3fa9da16fb9a352cb1fab28445e46c4e10944c3abbb10dff0b11ed4eb`;
ELF SHA-256 `ffa4243ef097660cb0e4b1d732fab77627455ceb9e1dcb92771f338b49292f68`.
The user-reported M13 freeze after the GPS-lock dialogue, NPC reload cadence,
campaign lag, and visible tread animation remain runtime-unverified. In Dev190
telemetry, the 1.596 s maximum is startup frame 1. Later, frame 6467 takes 1.322
s (1.309 s simulation); frames 6760-6762 take about 0.52 s each. CON012 starts
while CON011 remains active near completion, and the log stops mid-record after
frame 7200. The mixed flight bundle is invalid, so the freeze cause is unknown.
No overall performance or functional campaign improvement is claimed until a
matching runtime test. Vita3K receipt:
`build/vita3k-backups/A3.5-dev191-setup-20260924T004113967576Z/setup-receipt.json`.
See `BUILD_STATE.json`, `LIVE_PROGRESS.md`, and the Dev191 performance-ledger
entry.

Previous candidate: A3.5-dev189 passed the canonical host/sanitizer and ARM
package path. The registered zero-fuzz patch now carries Dev183's original
timed explosion recycler into every reproducible stage/build; source-level
contracts verify preparation, spawn routing, and shutdown. The Vita renderer
samples mesh and draw-end process-time calls at 1/16 while retaining exact
submission counts, and the DX8 texture-transform cache is invalidated after a
native texture-matrix reset. Campaign-flight validation rejects corrupt or
mixed evidence instead of profiling it. VPK SHA-256
`7ab645f0c33a748b98747fa4c1c187bb8a596fd1bd3de661c0a84fa4a5fbae53`; ELF
SHA-256 `241a61ba5e4d50fffca8fcaf38220712761d7a2c43c9ef11d120c93fcdd45f3e`.
Dev189 is installed in Vita3K `RNEGA3101` with receipt
`build/vita3k-backups/A3.5-dev189-setup-20260923T230006509772Z/setup-receipt.json`,
but has not been launched. Canonical and packaged fast builds now install and
verify the title-scoped Vita3K candidate after their package hashes pass;
compile-only mode does not install. Therefore these are implementation and build
improvements, not measured FPS or gameplay wins. NPC behavior, M13
performance/A-V synchronization, M01 beach freeze, and physical acceptance
remain unverified. See `BUILD_STATE.json`, `LIVE_PROGRESS.md`, and the Dev189
performance-ledger entry.

Current candidate: A3.5-dev188 passed canonical host/sanitizer, full 171-test,
ARM, SELF/VPK, identity, and diagnostics packaging gates. It restores Dev183's
timed explosion recycler through a missing zero-fuzz upstream patch, reduces
per-mesh/draw-end profiler timer calls to 1/16 with exact counts preserved, and
adds flight-bundle validation. VPK SHA-256
`7dd9b959529e050f3d8b1b62930447867e874dcfa3252ce2f2caad64efc1978a`; ELF
SHA-256 `dc8a26aa6c933c20d44f38bd8ec386b2106e35a537bb4c20d9755bd8d4663e5b`.
Dev188 is not installed or run. NPC behavior, FPS, A/V sync, mission play, and
physical acceptance remain unverified. See `BUILD_STATE.json`,
`LIVE_PROGRESS.md`, and the Dev188 performance-ledger entry. Dev187 remains
installed in Vita3K but was not launched during this work.

Current: Dev134 canonical milestone PASS: 179 checks, original host/sanitizer
cycles, ARM/package identity and matching Vita3K visuals, pause/resume and clean
native exit. Frozen build: build/dev134-closed-canonical/receipt.json; runtime:
build/dev134-refinery-return/return-receipt.json (42 files). Physical testing now
authorized after this milestone; title-scoped deployment/readback PASS. Existing
dev79 bubble runs134; manual launch required because remote control1338 refuses.
See DEV134_PHYSICAL_MILESTONE.md. Native60 FPS and full-demo acceptance remain
open. All entries below are historical.

Current: Dev134 skips character RGB calculations that the existing textured-skin
renderer discards, preserving diffuse alpha and first diagnostics. Production
material/draw equivalence, ASan/UBSan and 24 focused checks pass. Canonical closure
is running; initial A2 host include failure is corrected. Dev133 native Load
controller traversal also passes; its two runtime returns are retained. No new
physical FPS claim. See DEV134_SKIN_RGB_WORK.md and DEV134_NEXT_RENDER_ROUTES.md.
Physical testing held; earlier current entries below are historical.

Current: Dev133 fixes repeated Load and binds SELECT to original Cycle Objectives.
The host regression fails before the factory fix and passes after it. Native
Vita3K checks pass four full reloads, Load reopening, named IME saves, Load Delete
No/Yes and clean Exit; all 14 existing saves are unchanged. Matching incremental
artifacts and 275-file runtime return are retained. Next: verify controller focus
from the Load list, naturally populated Vehicle/Building pages, and further native
FPS routes. See DEV133_REPEATED_LOAD_AND_OBJECTIVES.md. Physical testing held;
0/10 acceptance gates. No new hardware FPS improvement claimed.
Earlier current entries below are historical.

Current: Dev131 fixes controller button navigation found by the full Dev130
pause audit. Two Dev130 emulator runs show working Save/Load, persisted settings,
Map zoom, statistics, Help, populated Weapons/Mobius pages and native clean exit.
Right failed to select No; bounded original focus traversal now passes the host
case that failed on baseline, retained UBSan, incremental ARM closure and native
Vita3K Yes/No, Save/Delete and clean Exit checks. All original saves unchanged.
See DEV130_PAUSE_MENU_VALIDATION.md. Physical testing held; 60 FPS unproven.
Earlier current-work statements below are historical.

Current: Dev130 repairs failures found by independently exercising every pause
item in Dev129. Map/Data/Help/Options render and Save creates valid original
data. Load and confirmations omitted resources; resume hangs after frame 600.
The failed runtime and matching Dev129 artifacts are frozen. All 22 resources
now pass LLVM RC comparison; new user-settings persistence passes ASan/UBSan.
Original Options host behavior is under test before native compilation and
another bounded emulator run with guest debugging. Physical testing is held.
See DEV129_PAUSE_MENU_AUDIT.md. Earlier current-work statements are historical.

Current: Dev129 continues the independent all-pause-item audit. Dev128's matching
emulator return visibly fixes Map and statistics; all four viewer lists are
empty at the retained checkpoint. Help/Save/Load/Options are disabled. A native
640x480 touch-mapping error and missing save enumeration roots were found.
Help/Save/Load/Options, touch and save-path corrections pass host compilation;
two M00 cycles pass actual settings-dialog checks and 22 save-path cases pass.
UBSan and ARM builds are active. Fresh discovery and all-button runtime checks
follow. See DEV129_PAUSE_MENU_AUDIT.md. Physical testing remains held.
Older current-work statements below are historical.

Current work: Dev128 corrects confirmed pause-map texture readiness and missing
RC visibility/alignment styles. LLVM RC comparison passes all 116 generated
controls; M00 host and native DDS integration validation are underway. Dev127
canonical closed and its initial emulator run reached gameplay; its EVA Map
was visibly black. All-tab checks and 60 FPS remain open. See
DEV128_EVA_AND_DDS.md. Physical testing remains held; older progress below is
historical.

## Dev127 local fixes and FPS audit; physical testing held

Dev126 returned a matching Mobius/START crash and unplayable gameplay (~13.1 FPS
cumulative average); movie silence/low FPS, keyboard ladder caption and missing
EVA datalinks are confirmed user reports. Crash trap is mapped; heuristic stack
candidates identify whole-MPEG PCM allocation in Decode_Mpeg. Dev127 replaces
native track expansion with bounded playback, restores original encyclopedia
initialization, updates conversation caption control strings and corrects movie
buffer lifetime/conversion work. Renderer reuse passes production equivalence
checks. Expanded canonical build and identity/provenance verification pass;
SELF 74440d9e81d515443510e0d1045df05b453b9f840ea96d6fb4a88ef327b76029.
User authorizes Vita3K initial testing; first run is underway. Physical testing
remains held. Six upstream ports are compared in DEV127_UPSTREAM_60FPS_COMPARISON.md;
compressed textures remain a local prototype, not part of this executable.
See DEV127_FIX_AND_OPTIMIZATION_PLAN.md for scope, evidence and remaining audit.

## Physical Dev124 Logan stall confirmed; Dev126 deployed

Dev126 user return: intro under 5 FPS with absent audio. Movie playback remains
failed; native timing/audio logs pending FTP return. Logan repeat result pending.

Physical log returns show controls disabled while simulation advances after the
obstacle course; Logan's authored route/callback requires internal diagnostics.
Dev126 preserves mission ownership and adds bounded action/path telemetry.
135 focused checks, ARM/package closure and physical deployment readback pass.
User gate repeat pending; same dev79 bubble launches updated executable.
Dev124 movie log confirms upload starvation; Dev126 includes tested Dev125 guard.
No physical acceptance. See DEV126_LOGAN_PHYSICAL_STALL.md.

## Dev124 physical startup progresses; Dev125 movie correction

User reports Dev124 reaches intros with plugins disabled, but video is below
1 FPS. Physical timing return is pending. Dev125 addresses independently
reproduced indefinite frame-drop starvation and adds omitted FFmpeg send/draw
timing. Nineteen focused checks pass; incremental build underway. See
DEV125_PHYSICAL_MOVIE_PROGRESS.md. No whole-demo or movie-performance acceptance.

## Dev123 physical launch failed

Recovery: FTP returned with user-reported plugins disabled. No new Dev123 log
or recent eboot dump found in checked ux0:/data and ur0:/data inventories.
Failed SELF retained; exact pre-deployment executable restored and readback
verified. Nothing relaunched. Cause remains unknown; inspect native early boot.
Receipt: build/device-evidence/dev123-full-demo-20260914T201320Z/recovery-20260914T201913Z/receipt.json.

User reports black screen immediately on launch and unresponsive Vita. Both
FTP 1337 and command 1338 refuse connections. Physical runtime evidence is
not yet retrievable; no root cause or successful startup is established.
Await manual power recovery and VitaShell FTP, then collect evidence and
restore the backed-up predecessor. Do not relaunch Dev123.

## Dev123 physical full-demo test ready

User lifted PS Vita/full-playthrough hold. Dev123 native executable deployed to
10.0.0.202 with installed backup and matching readback; VPK and original user
Arial MT font uploaded and verified. Retail M00 matches baseline hash. No
checkpoint/input flags active. Awaiting manual LiveArea launch: FTP is online
but command port 1338 is unavailable. Physical acceptance remains pending.
Evidence: build/device-evidence/dev123-full-demo-20260914T201320Z/deployment.json.

## Current Dev123 — recovered capture regression

Dev122 emulator run failed before loading-capture return and Dev121 rollback
was already complete. Same-save Dev121 control reaches visible gameplay.
Dev123 restores the prior CPU readback path; 134 focused checks and incremental
artifact closure pass. Matching Hotwire gameplay and a nonblack Vulkan F12
screenshot are visually observed; run ended at its 90-second watchdog with
owned process terminated and F12 released. No clean-exit acceptance.
See DEV123_CAPTURE_REGRESSION_RECOVERY.md.
Native readback synchronization, other visual defects, and release gates remain
open. Older running/candidate statements below are historical.

## Current Dev122 — capture and visual correctness

Dev122 fast package passes 134 focused checks and ARM/artifact closure.
Installed to Vita3K with Dev121 backup; Hotwire GPU-transfer capture validation
is running under bounded runner 41459. Revalidate runtime receipt before use.
Dev120 original loading bar visibly fills and menu MP3 decode/output is proven;
isolated audible music proof remains open. Dev119 original ending returns to
main menu in retained emulator evidence. Wall/sky/elevator, credits cutoff,
repeat lifecycle, full final playthrough and physical release gates remain
open. Vulkan emulator screenshots now work; native readback correction is
pending Dev122 evidence. See DEV121_CAPTURE_SOURCE.md and ALPHA_STATE.md.
All older current-candidate wording below is historical.

## Active resume — 2026-09-14, Dev117 batch

This entry supersedes older current-candidate statements. Dev116 canonical
closure and artifact identity passed. Its Vita3K evidence proves readable HUD
digits, fresh original save/reload and progression to Gunner. A new Dev116
Gunner reload and EVA pause/resume were visually observed. Dev117 batches the
rifle animation ABI, EVA clear color, diagnostic overhead, Targa header and
lifecycle reporting corrections. Focused validation and incremental package
closure pass; matching Vita3K replay clean teardown and rifle/reload/EVA visuals
are observed. User requires batched incremental iteration, with canonical
builds reserved for milestone/release gates. Full M00, ending and 60 FPS remain
open. See DEV117_WEAPON_EVA_CORRECTIONS.md for matching evidence and next checks.
Physical PS Vita/PSTV access remains held. See ALPHA_STATE.md and
HANDOFF_DEV116_20260909.md; historical evidence below is retained unchanged.

## Current: Dev112 consolidated demo candidate work

This supersedes current-candidate statements below. Eight changed native/EVA
units compile and 23 focused contracts pass. Fresh original M00 host validation
and semantic fingerprints passed; canonical closure stopped at an additional
obsolete StyleMgr lifecycle assertion in the wider suite. That assertion is
corrected; retry will retain the completed matching host log.

Dev112 contains original EVA pause/resume ownership, culling inversion/cache
corrections, and an opt-in checkpoint startup hook. No dev112 package or runtime
acceptance yet. Dev111's runner ended at its timeout, not a demonstrated crash.
Four original saves are archived; post-Sydney is queued in a new emulator slot.
Full M00, pause stability, save reload, HUD digits, elevator visuals, loading
presentation, and sustained 60 FPS remain open. Physical access remains held.
See DEV112_NATIVE_PREFLIGHT.md and DEV112_RETAIL_FONT_RETURN.md.

## 2026-09-08: Dev105 current; Dev104 first-frame controlled failure

This entry supersedes historical current-candidate wording below. Dev104 fast
passed; matching emulator readback and 60 prewarm frames succeeded, then an
expected NULL shadow-target allocation incorrectly tripped the rejected-draw
gate. Dev105 separates that fallback from actual draw rejection and preserves
original saved players/camera instead of invoking rejoin deletion. Build and
runtime proof pending. Exact reticle DDS exists in installed always.dat; full
retail comparison is pending against the current E: Steam install, not the
stale C: retail-pc link. See DEV105_FIRST_FRAME_AND_SAVE_REUSE.md. No hardware
access, complete tutorial, save round trip, or 60 FPS+ acceptance is claimed.

## 2026-09-08: Dev102 current; Dev101 emulator presentation failed

This entry supersedes older current-candidate/build-state language below.
Dev100 and Dev101 canonical builds passed. Dev101's matching fast Vita3K run
still showed a black first intro, blue rather than orange second intro, and
empty menu labels. Font probes and translations now pass; this is not proof
that the complete retail dataset is absent. Individual data gaps remain open.

Dev102 implements native sentence-renderer readiness and moves the movie
presentation/audio epoch after the first draw, with explicit RGBA8888 uploads.
The initial fast build reused stale staging and failed on the new readiness
declaration; a restaged retry is the next action. No new visual acceptance,
full-M00 completion, or 60 FPS+ result exists. Both physical devices remain held.
See `DEV102_PRESENTATION_AND_DEMO_PLAN.md` for the current plan and estimate.

2026-10-04 original Credits route source wiring: the Vita full-frontend source
closure now selects the released `CreditsMenuClass`, its original
`IDD_OPTIONS_CREDITS` WWUI template, and the Credits factory/re-entry slot.
The Options page leaves that button visible and the dialog continues to read
`credits.txt` through `_TheFileFactory`, preserving the established rooted
retail/MIX ownership. No substitute credits text is embedded. This is local,
uncommitted source wiring only; staging, compilation and runtime presentation
remain unverified under the active test hold.

2026-10-04 original Movies route source wiring: the full frontend now admits
the released `MovieOptionsMenuClass`, its original list/play WWUI template and
factory re-entry slot. List-row pointers use the ILP32/host-safe WWUI token
boundary. On Vita the menu hands the original logical BIK filename directly to
the existing rooted FFmpeg/Bink provider; Windows drive probing and movie-CD UI
remain outside the platform boundary. Campaign.cpp still owns unlock creation.
A bounded, versioned, atomic user-config provider now persists that original
Movies registry key without storing media or changing campaign data. The route
has source inspection only and remains unbuilt/unrun under the test hold.

2026-10-04 original Controls route source wiring: the full frontend now admits
the released Controls dialog, five original tabs and original profile
save/load page. The native input provider publishes fresh Vita button edges as
the corresponding original DirectInput IDs, and key-name presentation labels
those IDs as Vita controls. `InputConfigMgrClass` again owns profile selection,
creation, deletion and shutdown persistence; CONFIG.DAT and custom CFG files
resolve only under the writable user config namespace, while
DEFAULT_INPUT.CFG still falls back to unchanged retail data. The Vita mapping
is applied only for the original default profile, so a saved custom profile is
not overwritten at startup. Source is local and unvalidated under the test
hold.

## 2026-09-08: Dev100 M00-only demo work in progress

Durable destination: the complete native Renegade Vita port. M00 is an interim
community showcase of this project's work, not the final game or a replacement
for the full campaign/networking roadmap. Demo-only behavior must remain a
selectable profile. User delegated routine decisions; the remaining M01 cache
reference is now removed, fast build closure passed, and canonical compilation
is running. Earlier compile-blocker wording below records the superseded attempt.

This historical entry superseded the current-candidate wording in older entries
below when it was written. At that point, Dev100 was the active source
candidate and Dev99 remained the last closed canonical package until Dev100
closure was recorded. A3.1.4 remained the accepted physical baseline, and
Dev87's physical frontend/HUD failure evidence was unchanged.

The user's scope is the entirety of authentic M00, followed on original
mission success by a slow fade, the exact thank-you message, text credits,
and existing orderly teardown. Later-map launches are consumed at the Vita
boundary, and M01-only startup indexing is removed. Retail is never packaged.
The target is 60 FPS or better, not acceptance at a reduced 50/30 FPS target.

Dev100 also repairs shared-texture sampler cache invalidation, final indexed
glyph-state ordering, bounded BINK audio read-ahead, and loading milestone /
per-instance progress handling. See `DEV100_PRIOR_WORK_AUDIT.md` for evidence
and limitations. The pinned no-splash, persistent-shader-cache VitaGL library
has built locally. All 123 fast-build contracts and the demo policy executable
pass, but ARM compilation is blocked by a remaining `kM01CacheIndex` reference
after M01 removal. Application/canonical closure is pending; no build is
running. Both real intro movies decoded successfully on host, not on Vita.

Vita3K setup is authorized using `D:\Vita3K\Vita3K.exe` and existing emulator
retail data. Emulator results are not physical evidence. No PS Vita or PSTV
access has occurred; final acceptance requires both devices after the hold.

Updated: 2026-08-31. Engineering changes use source-driven review, bounded
ownership, deterministic staging, and independent validation.

## 2026-08-31 Dev87 physical failure; Dev99 local candidate

Dev99 was the local-only source/build candidate produced under the user's
no-physical-test window. It preserves Dev88 through Dev98's
indexed-glyph texture-stage, real BINK audio-reserve, frontend-scope, font
fallback, bootstrap, expanded pre-cache, Render2D state, synchronous loading,
Start-route, target-box rollback, BINK reductions, vehicle/HMVV diagnostics,
text-atlas, gameplay HUD/TextDisplay native-presentation work, startup
framebuffer retention, loading callbacks, deferred indexed Render2D state,
HUD `Think()`/`Init()` presentation scope, BINK audio-pressure frame dropping,
host main-menu translation validation, update-time MessageWindow presentation
scope, UTF-16-safe short-wchar libc wrappers, bounded UTF-16 formatted output,
candidate-scoped startup-precache receipts, BINK presentation-clock arming,
and bounded WWUI dialog-template translation copies.

The new Dev99 fix is narrow: a native startup-status repaint worker redraws the
current verbose debug/status screen every 250 ms during original root and MIX
file factory construction, then stops before the existing visible startup
pre-cache phase. This targets the long opaque black interval before
diagnostics while preserving the original loading/movie/menu/HUD/world owners.

Focused validation passed the combined frontend/loading/runtime/indexed-state
contract set 39/39. Fast candidate and canonical `bash ./tools/build.sh` both
passed. Final repo validation passed full `python3 -m unittest discover tools`
222/222, JSON syntax, `git diff --check`, public-document guardrails,
repository hygiene, and no `.rej`/`.orig` debris. Canonical closure passed retained host/current validation,
deterministic 145-patch staging, 549 ARM/package actions, ELF/SELF/VPK
identity, compressed VPK validation, diagnostics, SHA manifest, and retail
exclusion in `logs/a35-dev99-20260831-091109-build.log`. VPK SHA-256 is
`be9939594d7c25f4039f4aefbf77af631ccd6cb1200ed1a50b175cb6534b6c86`;
packaged SELF SHA-256 is
`020f210a129beaaf4d0953c6c56efc82267a52949d6883c5db313e87b0790d6d`; ELF
SHA-256 is
`fdce12071b368326c4b863547a87b58a9fb69fe7290d9425e9895371e4e9888e`;
diagnostics ZIP SHA-256 is
`f13a8f28309821a3c4d408000fccc681e955ba467d267bccab72c21b71302c68`.

No Dev99 file has been copied to, installed on, or launched on the Vita. It is
not a visual/audio/lifecycle acceptance claim. No Dev94, Dev95, Dev96, Dev97,
Dev98, or Dev99 screenshot or video exists. The next physical test must prove
the user-required frontend gate first: fast visible bootstrap, visible original
intro/menu text, usable intro A/V/skip behavior, readable gameplay
dialogue/HUD/pickup/loading text, correct target-box placement, stable M00
progression including the HMVV approach, acceptable frame time, and safe
Start/pause/exit without PSP2 crash.

The future screenshot route is VDB logical framebuffer capture through live
`capture.screen.v1`, not VitaCompanion `screen.v1`, FTP screenshots, camera,
HDMI, or MP4 recorder output. The host-built Dev99 exact-title provider bundle
is `<VitaDevBridge>/build/exact-title-provider-rnega3101-020f210a-dev99-r26`
and targets `RNEGA3101` plus packaged eboot SHA-256
`020f210a129beaaf4d0953c6c56efc82267a52949d6883c5db313e87b0790d6d`.
Provider hashes: agent
`f358ccccfb6ed748106d45ef0b9764a63f524e5063fcafe92bce3cb77b16ea5b`,
gateway
`71c156dcbe11c3d569fb2288a60a8b4a516c54aee369b4104ea6cd243655be6b`,
KVDB
`79e1b00983735afec9cf7052c5ba36af4db290e118091af96c7a3479ae4f82dc`,
probe gateway
`dc0e6532b95272411cfa11dca8c5795fea4a51b2ec3bdbd7b5d183482def02eb`,
manifest
`87c2cc16d559bc4b2e53a3c97986fbf3561ad5ad54398f6a10b97cefcc7af002`,
and package
`75900f43dc1a6138d48afe5d833ece3ba5d12559349c9d32b0a078d11d8403f5`.
It is not installed and has not produced Vita PNG/raw/metadata evidence.

## 2026-08-31 Dev87 physical failure; Dev93 superseded local candidate

Dev93 is a superseded local-only source/build candidate produced under the
user's no-physical-test window. It preserves Dev88 through Dev92's indexed-glyph
texture-stage, real BINK audio-reserve, frontend-scope, font fallback,
bootstrap, expanded pre-cache, Render2D state, synchronous loading, Start-route,
target-box rollback, BINK reductions, and vehicle/HMVV diagnostics work. It
then adds bounded source fixes and diagnostics for the latest physical symptoms
without replacing original engine owners:

- native bootstrap/status output is held and repainted before filesystem and
  pre-cache work, targeting the reported black period before diagnostics;
- original Render2DSentence text atlas allocation now uses actual width by
  height, clears new glyph buffers, and scales U/V coordinates independently;
- bounded text-atlas diagnostics record Vita surface dimensions, alpha
  coverage, populated rows/columns, chunk count, and renderer count;
- original WWUI dialog-template diagnostics log main-menu title/control
  translations and rectangles without substituting a custom menu; and
- gameplay HUD/TextDisplay Render2D presentation scopes to native 960×544,
  targeting HUD placement and target-box coordinate evidence.

Focused validation passed 48/48 original-frontend, loading-screen, runtime,
texture-surface, and conversation-diagnostics contracts. Full tool discovery
validation passed 219/219 before canonical build. Fast candidate and canonical
`bash ./tools/build.sh` both passed. Canonical closure passed retained
host/current validation, deterministic 143-patch staging, 549 ARM/package
actions, ELF/SELF/VPK identity, compressed VPK validation, diagnostics, SHA
manifest, and retail exclusion in `logs/a35-dev93-20260831-050614-build.log`.
VPK SHA-256 is
`a2af15eb6432922b4982387ccdee8261b3535e109d84714f8f47c3fadae373ac`;
packaged SELF SHA-256 is
`5244370a462065296b26fc784cbb3b5d2ce83395df7dfbab850ffd10652f2c78`; ELF
SHA-256 is
`5dc42428484c7342db229e21cea99761ecc39708b554937b289a49df25beaf61`;
diagnostics ZIP SHA-256 is
`beddfbbf4f11b63e37ed7fa8b73916a7aa99c1c456c9629efd0938d03d6c000c`.

No Dev93 file has been copied to, installed on, or launched on the Vita. It is
not a visual/audio/lifecycle acceptance claim. No Dev93 screenshot or video
exists. The next physical test must prove the user-required frontend gate
first: fast visible bootstrap, visible original intro/menu text, usable intro
A/V/skip behavior, readable gameplay dialogue/HUD/pickup/loading text, correct
target-box placement, stable M00 progression including the HMVV approach,
acceptable frame time, and safe Start/pause/exit without PSP2 crash.

## 2026-08-31 Dev87 physical failure; Dev92 local candidate

Dev92 is a superseded local-only source/build candidate produced under the
user's no-physical-test window. It preserves Dev88 through Dev91's indexed-glyph
texture-stage, real BINK audio-reserve, frontend-scope, font fallback,
bootstrap, expanded pre-cache, Render2D state, synchronous loading, Start-route,
target-box rollback, and vehicle/HMVV diagnostics work. It then adds bounded
source fixes and diagnostics for the latest physical symptoms without
replacing original engine owners:

- FreeType glyph measurement now includes advance, bitmap width, and bitmap
  left/right bearings before rasterization, targeting the reported menu/HUD/
  pickup glyphs that appeared as smushed text or vertical lines;
- `StyleMgr` readiness probes now require visible glyph columns from real menu/
  HUD probes instead of accepting any nonzero pixel;
- unchanged retail BINK frame uploads are capped at 320×240, the movie update
  budget and iteration count are bounded more tightly, and the audio resampler
  uses the decoder channel layout with a default fallback;
- bounded target-box diagnostics now record projected normalized coordinates,
  the active `Render2D` logical resolution, WW3D device resolution, and camera
  aspect before another coordinate correction is attempted.

Focused validation passed 60/60 runtime, loading-screen, original-frontend,
conversation, input, historical-gallery, and texture-surface contracts.
Canonical `bash ./tools/build.sh` passed retained host/current validation,
deterministic 140-patch staging, 549 ARM/package actions, ELF/SELF/VPK
identity, compressed VPK validation, diagnostics, SHA manifest, and retail
exclusion in `logs/a35-dev92-20260831-042733-build.log`. VPK SHA-256 is
`16aa490ecbe733f6053212d8d0f9aa0dc2e3ea5e9d7a701d545c2c20b779adf3`;
packaged SELF SHA-256 is
`08e89f0788652746a7c7d7590ee1bdbfaafccfd0e8c58a33266b0f37a305dae1`; ELF
SHA-256 is
`fe945697e1bdf6165ef2afc8e23014f7a2b5cda6be3a8c4811acfd147ad3f411`;
diagnostics ZIP SHA-256 is
`5b24fbc953037ecfab48ab87a38e489ad5702c8d8d52ead15f0903ece1f324be`.

No Dev92 file has been copied to, installed on, or launched on the Vita. It is
not a visual/audio/lifecycle acceptance claim. No Dev92 screenshot or video
exists. The next physical test of the current candidate must prove the user-required frontend gate
first: visible original intro/menu text, usable intro A/V/skip behavior,
readable gameplay dialogue/HUD/pickup/loading text, correct target-box
placement, stable M00 progression including the HMVV approach, acceptable frame
time, and safe Start/pause/exit without PSP2 crash.

## 2026-08-31 Dev87 physical failure; Dev91 local candidate

Dev91 is a superseded local-only source/build candidate produced under the
user's no-physical-test window. It preserves Dev88 through Dev90's indexed-glyph
texture-stage, real BINK audio-reserve, frontend-scope, font fallback,
bootstrap, expanded pre-cache, Render2D state, synchronous loading, Start-route,
and target-box rollback work. It then adds bounded source fixes and diagnostics
for the latest physical symptoms without replacing original engine owners:

- startup pre-cache artificial holds are reduced to a one-second visible delay,
  and status text is flushed instead of sleeping through handoff phases;
- unchanged 800×600 retail BINK frames are uploaded at a 480×360 maximum using
  a faster scaling path, a six-buffer audio startup reserve, and earlier
  post-visible late-frame dropping;
- synchronous Vita M00 level loading still emits deterministic milestones back
  to the active original loading presenter, now with bounded catch-up frames
  when phase progress changes;
- FreeType empty bitmaps remain valid spacing glyphs, while `StyleMgr`
  readiness now requires visible pixels from real menu/HUD glyph probes;
- gameplay Start remains outside original `DIK_ESCAPE`, with diagnostic text
  making the runtime-exit-poll ownership explicit; and
- bounded original `VehicleGameObj` creation/init/update/proximity diagnostics
  are added for the reported M00 war-factory/HMVV freeze.

Focused validation passed 40/40 runtime, loading-screen, original-frontend,
conversation, and input contracts. Canonical `bash ./tools/build.sh` passed
retained host/current validation, deterministic 139-patch staging, 549 ARM/package
actions, ELF/SELF/VPK identity, compressed VPK validation, diagnostics, SHA
manifest, and retail exclusion in
`logs/a35-dev91-20260831-035521-build.log`. VPK SHA-256 is
`20f561ebcdf534ea71da6e421ab47811c99a9bdce14dac84dd7f99481f4c8768`; packaged
SELF SHA-256 is
`42e85952ce85975e05e1385414f9d43ed35e4330a2a91325737c0f412de6c219`; ELF
SHA-256 is
`47cdcc15c57b1efc8bc2da8995e902b4d0e580143091e70b6818198c1a51169e`;
diagnostics ZIP SHA-256 is
`2ac5fc16970e4b1689a91a92e90dd2e6260cd70313136a7e952b4979d6efe767`.

No Dev91 file has been copied to, installed on, or launched on the Vita. It is
not a visual/audio/lifecycle acceptance claim. The next physical test must
prove the user-required frontend gate first: visible original intro/menu text,
usable intro A/V/skip behavior, readable gameplay dialogue/HUD/pickup/loading
text, correct target-box placement, stable M00 progression including the HMVV
approach, acceptable frame time, and safe Start/pause/exit without PSP2 crash.

## 2026-08-31 Dev87 physical failure; Dev90 local candidate

Dev90 is a superseded local-only source/build candidate produced under the
user's no-physical-test window. It preserved the Dev88 indexed-glyph
texture-stage and real BINK audio-reserve corrections plus Dev89's frontend
scope, font fallback, bootstrap, expanded pre-cache, and Render2D state work.
It then kept startup diagnostics visible through original engine setup,
clamped unchanged retail BINK uploads to 640×480, routed synchronous M00 load
milestones into the loading presenter, hardened font reads and glyph
rasterization, kept gameplay Start out of original `DIK_ESCAPE`, and removed
Dev89's target-box native-coordinate override. Focused validation passed 23/23
and canonical package closure passed in
`logs/a35-dev90-20260831-032019-build.log`; VPK SHA-256
`76766b787869693887428272914f646f92cae50d5009eaab1bb72f8071cc3568`. It was
not copied to, installed on, launched on, or visually accepted on a Vita.

## 2026-08-31 Dev87 physical failure; Dev89 local candidate

Dev89 is a superseded local-only source/build candidate produced under the
user's no-physical-test window. It preserves the Dev88 indexed-glyph
texture-stage and real BINK audio-reserve corrections, then adds bounded
source fixes for the latest physical symptoms without replacing original
engine owners:

- the original frontend runs inside its original 800×600 logical render scope
  and validates real `StyleMgr` font glyphs before menu input is admitted;
- the Vita font provider tries the known retail Regatta/Arial filename
  variants and fails closed on empty or invalid font data;
- the native bootstrap/debug screen is flushed after startup progress prints
  before filesystem/cache work, targeting the opaque black period before the
  visible diagnostic loader;
- source-owned pre-cache touches were expanded through the original
  file-factory/MIX route for frontend/menu fonts, HUD icons/text windows,
  pickup/medal assets, shadows, objective/POG images, and M00 level files;
- Render2D clears texture stage 1 before 2D text/icon draws so world
  multistage state cannot leak into menu, subtitle, ammo, health, or pickup
  glyphs;
- original BINK playback may drop late video frames after the first visible
  frame to protect audio wall-time, while logging uploaded/dropped counts; and
- camera-projected target boxes are emitted in native WW3D device coordinates
  while static HUD elements keep their authored 640×480 coordinate owner.

Focused validation passed 19/19 runtime, loading-screen, and original-frontend
contracts plus `git diff --check`. Canonical `bash ./tools/build.sh` passed
retained host/current validation, deterministic 138-patch staging, 549
ARM/package actions, ELF/SELF/VPK identity, compressed VPK validation,
diagnostics, SHA manifest, and retail exclusion in
`logs/a35-dev89-20260831-024834-build.log`. VPK SHA-256 is
`e2754588124910eeea526c056d004986f48f60491ab1a529f6a513248f0757a2`; ELF
SHA-256 is
`acd2a60edb65b7cf415000ee1a114a8cbfd96c999ddbed99685900437ca165f9`;
diagnostics ZIP SHA-256 is
`7bc5d18d1f1607cf10e0aee371f51ac4d73f1fe58f69cef60ab9ac86796b9038`.

No Dev89 file has been copied to, installed on, or launched on the Vita. It is
not a visual/audio/lifecycle acceptance claim. The next physical test must
prove the user-required frontend gate first: visible original intro/menu text,
usable intro A/V/skip behavior, readable gameplay dialogue/HUD/pickup/loading
text, correct target-box placement, stable M00 progression including the HMVV
approach, acceptable frame time, and safe Start/pause/exit without PSP2 crash.

## 2026-08-31 Dev87 physical failure; Dev88 local candidate

Dev87 is retained physical frontend usability failure evidence. Despite a
hash-matched installed executable, the user reports absent original menu text,
very laggy/buzzy intro movies, and an empty original grey gameplay
dialogue/subtitle box. The matching partial log,
`build/device-evidence/a35-dev87-user-return-20260831T022728Z/a35-dev87-runtime.log`
(SHA-256 `a01c0b54159fefa2fa4c4ebefdaf181f11330f23e0287f2b426e7cbb1eac911c`),
ends at original main-menu activation; it does not prove gameplay subtitle
data availability or visible glyph correctness. No separate title-owned Dev87
screenshot was recovered at that point.

The later user follow-up retains the frontend failure and expands its observed
scope: original menu text is still absent; ammo and health text are mangled;
the NPC targeting/bounding-box indicator is now further right of the NPC; and
an opaque black screen still precedes the pre-warm/pre-cache routine. These
are physical-Vita observations, not a diagnosis. They join the already
reported slow/buzzy intro A/V and empty dialogue box; no code, build, Vita
filesystem, or runtime action followed this report.

Read-only device discovery later established the actual capture boundary. The
checked-in VDB client can collect repeated, exact-title logical-framebuffer
screens through `capture.screen.v1` (up to 16 labelled captures per evidence
bundle), but this Vita currently runs VitaCompanion and advertises only
`screen.v1`; its `screen on|off` route controls panel power, not capture. The
separate VDB target-local agent and authenticated gateway are not installed.
The top-left red `R` is instead the installed title-scoped MP4 recorder: it
autostarts with `RNEGA3101` but finalizes only on L+Start or clean module stop,
so a crash need not leave a recoverable file. After the user's explicit video
retrieval request, forced VDB1 search `ux0:/video` for `*.mp4` returned zero
matches; receipt:
`build/device-evidence/a35-dev87-user-return-20260831T022728Z/video-find-after-user-request.json`.
No game rebuild, retimed capture, Vita filesystem change, or capture-provider
installation occurred during this discovery. After the user finalized the
recorder with L+Start and opened VitaShell FTP, a later read-only listing found
`ux0:/video/eg/2026-08-31_004224.mp4` (44,746,182 bytes). The 200.917-second
H.264/AAC recording was pulled into
`build/device-evidence/a35-dev87-video-return-20260831T060240Z/`; its local
SHA-256 is `e6f10ac1add71090bfa83246f4829b668d2d7629f25e5c0f3dfd1eb09ea44aaf`.
It contains sustained M00 exterior, war-factory, and interior play. Six
settled stills are accurately labelled as recorder-derived Dev87 gallery
evidence; a reviewed black/HUD-only transitional frame is excluded. The raw
recording remains locally retained. The user authorized a public player, so a
dedicated private `gh-pages` branch was prepared with only the exact MP4,
player, and poster; GitHub rejected Pages creation with HTTP 422 because the
private repository's current plan does not support Pages. The repository was
not made public and no public player is live. The user has authorized an
unlisted YouTube upload of this exact MP4 as the functional player path; no
upload has occurred because an upload-capable account is not connected in this
workspace. This new visual evidence does not overturn the returned Dev87
frontend-usability failure.

The derived PNGs, gallery/timeline, inventory, and public status update are
published at `origin/main` commit
`efb9adeeb9d326dae04c76893680968aee0c1fb0` (`Publish Dev87 recorder gameplay
evidence`). The raw recording, runtime logs, transfer scratch data, dumps,
retail data, and saves remain outside Git.

The original `MessageWindow` dialogue `TextWindowClass` and original menu
`Render2DSentence` both use dynamic indexed glyph draws. Dev88 applies the
original `ShaderClass` texture-stage combiner state immediately before those
draws, preventing the A4R4G4B4 atlas from inheriting an incompatible alpha
rule from a previous mesh. It changes no game owner, text database, or retail
asset. Dev88 also raises the BINK audio start reserve to three real output
buffers (about 64 ms) to tolerate a frame upload/decode stall without instant
audio starvation; no BIK is repackaged or modified.

Focused tests (54) and `git diff --check` pass. Canonical Dev88 passed 115
current contracts, deterministic staging, 549 ARM/package actions, identity,
archive, diagnostics, and retail-exclusion checks in
`logs/a35-dev88-20260830-214253-build.log`. VPK SHA-256 is
`be78097b98a3c0a0e9e9cd1fbdb0d5cdb9d7d630145bec8736d7ebad0cf07138`; packaged
SELF SHA-256 is `cd5726251dbdd33c2d19a97aa83ccc95d992ad6800c945497ec473fe40228fce`.
It is local only: no Dev88 file has been copied to, installed on, or launched
on the Vita.

Dev88 source, focused contracts, canonical identity, and the explicit Dev87
failure record are published at `origin/main`
`0807c1733ea45993ac8fca9f49858a0daafc83f1` (`Fix Dev88 frontend text and BINK
audio reserve`). No Dev87 image is present in the title-owned `screenshots` or
Dev87-window `captures` entries, but the subsequently returned physical
recorder MP4 yields accurately labelled M00 stills for the gallery. The raw
video remains outside Git.

## 2026-08-31 dev87 frontend repair candidate — historical pre-return record

Dev86 is now retained physical failure evidence, not a pending observation. Its
matching runtime log proves the original BINK, menu, loading-screen, and M00
owners executed, but the user reports that the main-menu labels are still
missing and the intro is still extremely slow with buzzy/laggy audio. The one
returned capture is explicitly labelled an `original-loading-screen`/
`level-ready` diagnostic; it is not a menu or gameplay acceptance frame.

The concrete text lead is source-owned. Original `Render2DSentence` constructs
a procedural A4R4G4B4 glyph texture and writes glyph data through its surface.
The Vita-only branch had deliberately left that texture unallocated. Dev87
restores the existing Vita DX8 texture allocation path for that original
procedural texture, while retaining the unsupported desktop tracker solely in
the non-Vita branch. This is a candidate fix for blank WWUI, HUD, loading, and
dialogue glyphs, not a visual success claim.

The matching dev86 BINK statistics identify video upload rather than retail
asset conversion as the leading measured movie cost: EA_WW.BIK took
13,476,510 us across 202 uploads (68,901 us worst) versus 1,561,800 us video
decode and 671,221 us audio decode. Dev87 keeps the original movie owner and
unchanged retail BIK files, but uses an in-memory RGB565 upload surface for the
same 800x600 decoded frame, reducing the padded 1024x1024 upload from 4 MiB to
2 MiB. Its visual/color and physical A/V result remain unmeasured.

`tools/build_fast_candidate.sh` passed 89 focused contracts, deterministic
staging, ARM link/SELF/VPK identity, compressed-archive integrity, and SHA
validation in `logs/a35-dev87-fast-20260830-204232-build.log`. FastBuild is an
iteration gate only; canonical `bash ./tools/build.sh` has now independently
passed retained host/current contracts, deterministic 136-patch staging, 549
ARM/package actions, original-runtime symbols, ELF/SELF/VPK identity,
compressed VPK validation, diagnostics, and retail exclusion in
`logs/a35-dev87-20260830-204706-build.log`. Canonical VPK/ELF/SELF SHA-256 are
`bbb48f91c879c99e2944497b97a56cbf1e015c7af4a20ed75871bf02bb86e521`,
`cd50c8a7c1c406bf324996d09fe74755e757230619ac003099bf103d9b829194`, and
`d7bdadbff7296dad0d5460d0febfe70116502c9a80695bfa3577f6c629f9c596`.
Source, tests, reports, and the explicitly diagnostic gallery item are now
published to `origin/main` at `015c83bde9653fc9bfc58f1a731eb2492e351558`
(`Fix dev87 frontend glyphs and BINK upload`). VPK/ELF/SELF, logs, raw capture,
video, diagnostics ZIP, dumps, retail data, saves, and credentials are excluded.

After explicit READY, dev86 was stopped and backed up locally under
`build/device-backups/a35-dev87-install-launch-20260831T022343Z/`; its hash
matched `3b20079eca192cdf2d5869fbc3bfb485ec0528cfa2969f006a60f9567b44b4a8`.
The exact dev87 VPK and staged SELF were hash-verified in the title-scoped user
area, and only `ux0:/app/RNEGA3101/eboot.bin` was replaced. The provider reports
`atomic=false` and no remote backup, while the verified local backup is retained.
Installed readback is the canonical dev87 SELF
`d7bdadbff7296dad0d5460d0febfe70116502c9a80695bfa3577f6c629f9c596`; the
zero-input launch was accepted and `RNEGA3101` remained running. This is a
handoff fact only, not physical frontend acceptance. Runtime logs, captures,
recordings, and dumps have not been pulled. The user has reported screenshots
were taken; after the manual run ends, every returned dev87 image must be
inventoried, accurately labelled, added to the gallery/timeline, and published
with the matching evidence receipt.

## 2026-08-30 dev86 frontend evidence candidate — canonical package, physical usability failure

Dev85's exact physical return is retained as a failure: the EA movie was
visible but extremely slow with buzzy/laggy audio, and Start reached a
main-menu dialog whose items were missing. Its matching log proves that the
original BINK and main-menu owners executed, and specifically records the
Vita-only `MainMenuTransition` bypass.

Dev86 makes three bounded corrections without replacing the original owners:

- It removes only those Vita-only early returns so original
  `MainMenuTransitionClass` can run its control-placement update again.
- It prints native bootstrap progress immediately after debug-screen setup and
  before user-tree/filesystem/retail pre-cache work, replacing the otherwise
  opaque initial black period with progress information.
- Its FFmpeg BINK boundary never submits a zero-filled startup/starvation
  audio buffer. It waits for real decoded samples and emits bounded end-of-movie
  timing/output statistics to measure the slow video/audio path.

Focused contracts (18 tests) pass. Canonical `bash ./tools/build.sh` passed
retained host validation (112 tests), deterministic 136-patch staging, 549
ARM/package actions, original-runtime symbols, ELF/SELF/VPK identity,
compressed VPK validation, diagnostics, and retail exclusion in
`logs/a35-dev86-20260830-195426-build.log`. VPK/ELF/SELF SHA-256 values are
`9a9f36c15f699b72e736f2b2a4b29d4e57537e59c3cfeb5b41f206884b85aa10`,
`954be81d22f9c0ec527549b84b39ce9e87e5ed61eddcd130b74ac53021ec540d`, and
`3b20079eca192cdf2d5869fbc3bfb485ec0528cfa2969f006a60f9567b44b4a8`.
The VPK contains only `eboot.bin` and `sce_sys/param.sfo`.

After explicit READY, doctor/capability preflight passed. The VPK and staged
SELF are VDB1 hash-verified in the allowed Renegade user tree; the prior dev85
SELF is retained locally by hash. Only `ux0:/app/RNEGA3101/eboot.bin` was
replaced, and installed readback matches dev86 SELF
`3b20079eca192cdf2d5869fbc3bfb485ec0528cfa2969f006a60f9567b44b4a8`.
The launch request was accepted and title status was running after 15 seconds,
with no synthetic input. The provider did not retain a remote replacement
backup, but the local dev85 backup is verified; this is a launch receipt, not
a visual or A/V acceptance result.

The returned physical gate fails: the user reports a long initial black period,
original EA intro that remains very slow with buzzy/laggy audio, and a main
menu whose labels are missing. The matching returned runtime log is
`a35-dev86-runtime-user-report.log`, SHA-256
`2294297c434034fee78c0d92285346cb913265b501fb7793217b640c739cb9c4`; it shows
both original movies, Start skip, original loading/progress ownership, and M00
prewarm. The only returned capture was published to the historical gallery as
an explicitly diagnostic original loading-screen frame. No finalized video was
returned, so none is claimed or published. Detailed evidence and the dev87
performance decision are in `reports/A35_DEV86_DEV87_FRONTEND_EVIDENCE.md`.

## 2026-08-30 dev85 mandatory frontend correction gate — canonical package, not physical proof

The user prohibited another Vita candidate push unless the original intro
movies and original menu black-screen fault are addressed. Dev85 therefore
keeps the original `GameModeManager`, `MovieGameModeClass`, `MenuGameModeClass2`
and BINK owner paths, while correcting two Vita-only boundary conditions:

- `ConsoleModeClass` is non-exclusive on Vita and the runtime explicitly clears
  `ConsoleBox` before the original frontend loop. The original
  `GameModeManager::Render()` otherwise deliberately suppresses WWUI and BINK
  rendering while a desktop console is exclusive; this explains menu audio with
  a black panel without substituting a menu renderer.
- The Vita FFmpeg BINK provider no longer contains dev82's deliberate
  playback-disable branch. Provider failure now releases only the failed movie,
  rather than disabling every later startup movie after one texture upload
  failure.

`git diff --check`, Python syntax checks, and 27 focused frontend/loading,
candidate, and recorder workflow tests pass. Canonical `bash ./tools/build.sh`
also passed retained host validation (112 tests), deterministic staging, 549
ARM actions, original-runtime symbol checks, ELF/SELF/VPK identity, compressed
VPK validation, diagnostics, and retail exclusion in
`logs/a35-dev85-20260830-191010-build.log`. The retained VPK and packaged SELF
SHA-256 values are respectively
`299c5f79bd7657a4b9598f300688d4620abc9ece483d23542172ede34d033b58` and
`d26321f2702b467eb8cd2ecfe8379af081715558a3d0b6b90659616db78f62f1`.

Before the current physical test this was local build evidence only. It has now
been deployed as the hash-matched dev85 candidate, but there remains no
acceptance claim for intro frames or menu visibility: the returned physical
result must satisfy both mandatory gates with matching media and logs.

That physical test is now returned and fails the mandatory usability gate. The
exact VPK and SELF were VDB1 hash-verified before launch. The user observed
the EA intro but reports it is extremely slow with buzzy/laggy audio; Start
skips to a main menu with missing items. The matching dev85 runtime log records
EA_WW.BIK completion, R_INTRO.BIK decode/upload, the physical Start skip, and
original menu construction/activation. It also records that the Vita-only
`MainMenuTransition` bypass was taken. Therefore video playback and menu
visibility are not accepted: the next source work restores original transition
control placement and measures the BINK audio/video pacing fault.

The corresponding source, tests, and durable reports are published at
`origin/main` commit `4f9dacacdc157636058bb8626e02b4310b7f2ba9` (`Fix dev85
original frontend presentation`). Build artifacts, PSP2 dumps, captures, video,
and retail data are intentionally excluded from Git.

## 2026-08-30 dev84 capture-policy route: stale recorder crash, not M00 evidence

The user reported a prolonged black screen, eventual diagnostic pre-cache, and
crash. The title is stopped and all synthetic input was released. The installed
SELF still hash-matches the capture-policy rebuild
`555f0c1f83b46992b0e349b8c1d2c4500daaeb2d945311926d33f3d824590bbe`.
The returned 14,139-byte runtime log completed the original-owner pre-cache in
5,023/5,027 ms but has no subsequent frontend, M00, or capture-policy
breadcrumb.

Two newly returned PSP2 cores are retained locally only. Their verified title
thread PCs are `0x8146d5fa` and `0x814255fa`; source-derived module/load-bias
correlation places both at the same `+0x15fa` recorder display-hook offset as
the earlier recorder fault. Their private register records are unavailable, so
no framebuffer or full engine frame is claimed. Device readback proves the
configured title-scoped recorder user module is still stale
`8a856e76...`, whereas the guarded rebuild is `111d2f4f...`. This blocks
interpretation of the crash as a Renegade or capture-policy failure. There is
no finalized MP4 to upload. The detailed sanitized record is
`reports/DEV84_CAPTURE_POLICY_RECORDER_CRASH.md`.

Next is deliberately narrow: back up the stale title-scoped user recorder,
replace only it with the hash-verified guarded module, then perform a no-input,
finite startup check. The VPK/SELF and tai config are unchanged; no visual or
mission outcome is claimed.

The follow-up completed that narrow helper replacement. The stale helper is
backed up locally by hash; device readback now verifies guarded user helper
`111d2f4f...`, while the installed Renegade SELF remains `555f...0bbe`.
The first cross-mount atomic request was rejected before replacement; the
same-mount replacement succeeded but reports `atomic=false`, so the retained
local backup is the rollback receipt. The guarded run surpassed the former
crash point and reached original frontend, M00 finalization, original player
control, Logan conversation/audio, and frame-480 checkpoints. Physical stick
and touch samples appeared later in the log, but their actor is not inferred;
the agent injected no gameplay input and released controls. Automatic capture
remained disabled and no Select edge occurred, so this is not a screenshot or
visual-correctness result. The process remains live for the user’s observation.

## 2026-08-30 dev84 capture-policy rebuild; user READY received

The returned dev82 records prove that the former automatic
`first-interactive-player-frame` screenshot fired at engine frame 1. That is
an engine-ownership signal, not proof that the physical panel had settled: the
retained results include a duplicate loading image and a black/HUD-only image.
The capture-policy rebuild removes that automatic branch rather than guessing a
later frame delay. A capture now requires the original tutorial control handoff,
player control, scene/star/camera, all render phases, nonzero mesh/vertex/
triangle submissions, and no rejected or unsupported submissions; it is then
requested by a Select rising edge and labelled `manual-select-visible-gameplay`.
A recorded route may use that same Select edge at a fixed checkpoint.

Canonical validation passed in `logs/a35-dev84-20260830-182029-build.log`:
retained host validation, 111 tests, deterministic 136-patch staging, 549 ARM
actions, required-symbol checks, ARM ELF/SELF/VPK identity, compressed VPK,
SHA manifest, diagnostics, and retail exclusion. VPK/ELF/SELF SHA-256 are
`99aa5d5c295da232c535489c5e50c0d6fcc55ef9fe7e1704d63ba3ef1fa3e392`,
`15d2ecdd6fdb304f558a2f15d9ba37ef992813b5bf4fda3400284c4dff90430f`, and
`555f0c1f83b46992b0e349b8c1d2c4500daaeb2d945311926d33f3d824590bbe`.
The VPK inventory is exactly `eboot.bin` and `sce_sys/param.sfo`. It is a new
hash-distinguished `A3.5-dev84` rebuild, not the prior deployed dev84 binary.

The user supplied `READY` after the candidate completed. Before launch, the
bounded physical route will read back device identity/capabilities, back up the
currently installed title executable by hash, replace only `RNEGA3101` with
this matching build, verify its device-side hash, and release all synthetic
input after the fixed route. The visual/HUD/dialogue/texture/camera defects are
not claimed fixed by this capture-policy-only rebuild.

## 2026-08-30 dev84 recorder-confounded crash; device launch paused

The user-returned dev84 PSP2 core is retained at
`build/device-evidence/a35-dev84-start-crash-20260830T215650Z/` with SHA-256
`c42665a0a5a10f8e235b4096d4a1d4dbc2962ca68dcd5bafa8050d7f6cb683d8`.
Source-derived core records place the data-abort PC in the temporary,
title-scoped `VitaMP4Recorder` display-hook RX segment, not in the Renegade
RX segment. The core lacks usable thread-register evidence, so this is not an
engine-root-cause claim and does not validate the dev84 Start-exit correction.

The recorder patch now guards null/empty/malformed display notifications and
does not consume plain Start; its zero-fuzz patch application, 5/5 focused
workflow suite, and ARM user-plugin rebuild pass. No MP4 was finalized under
the title-scoped `ux0:/video` folders. Raw cores, runtime logs, and video
captures remain out of Git; the sanitized analysis is
`reports/DEV84_RECORDER_CRASH.md`. No new Vita launch or interaction may occur
until the user explicitly supplies `READY`. That release was supplied for the
current capture-policy candidate; this prior recorder evidence remains
historical and does not validate the engine Start-exit repair.

## 2026-08-30 dev84 Start-exit lifecycle correction

The physical dev82 Start crash produced one new PSP2 dump, retained under
`build/device-evidence/a35-dev82-start-crash-20260830T211316Z/` (SHA-256
`981a48faa0b949df02b2126149c45fe379e2a208ea84ac48793ea10ab1f69651`). VDB
reports a data abort at `0x811d4ab2`. The matching source location is
source-derived, not VDB verified: original `cPlayer::On_Destroy()` queried
Combat mode after runtime teardown had removed it. Dev84 now delays that mode
removal until after original player/session teardown; it introduces no
replacement game loop or teardown owner.

The fast dev84 package passed 35 focused source tests and 86 fast ARM/VPK
contracts in `logs/a35-dev84-fast-20260830-162553-build.log`: VPK
`86dea853d112c5eba9b088e0a107fd21b68a02bbfa9a029ee5b63aee1cf43bfd`, SELF
`6c61b6b656a3d2d74425a73885b6c8d78b11cbaa238e5079d800cdb1ef2ab332`, and
ELF `c96fa9169b61c6f31b42cdc9b8ef6c5cac394f22b2cf11354481ece203d0dc4f`.
Canonical validation passed in `logs/a35-dev84-20260830-163409-build.log`:
retained host validation, 111 tests, deterministic 136-patch staging, 549 ARM
actions, ELF/SELF/VPK identity, compressed VPK/SHA, diagnostics, and retail
exclusion. Its VPK/ELF/SELF SHA-256 values are
`6352b0e23a51e6943f2992843c97b8a07b9311877bffb69eeed06518e33e8051`,
`492501614f02c2477ecdfe253a54e853fdcc06a871c2b0ebf5985b72143a75f7`, and
`3c6304cc5fe13dbaf36ea27c6f32fc5fdac9a05c852e0416e519e42eb135d896`.
Hash-matched physical evidence is still pending.

The current exact dev84 VPK is hash-verified at
`ux0:/data/renegade/user/RenegadeVita-A3.5-dev84.vpk`, and its packaged SELF
is hash-verified at `ux0:/app/RNEGA3101/eboot.bin`. The previous dev82 SELF is
backed up in `build/device-backups/a35-dev84-recorder-20260830T215406Z/`.
Title-scoped recorder modules were added only to the `*KERNEL` and
`*RNEGA3101` tai entries with a backed-up config; both module and config hashes
were rechecked after upload. The returned recorder-enabled run stopped on a
recorder-hook data abort. It must not be counted as a Renegade Start-exit test.

The initial Dev82 gallery publication was insufficient: it left two copied
frames in an inventory row without a visible Dev82 gallery section. The
corrected README and historical timeline now display all four raw returned
capture records, their source paths, and their hashes. Direct review confirms
that `t54494725` and first-interactive `t64590857` are byte-identical inverted
loading images, `t67280479` is the letterboxed inverted variant, and
first-interactive `t88041059` is black with a partial HUD. These remain failed
diagnostic evidence, not gameplay acceptance. There is no finalized
title-scoped MP4 on the Vita to upload.

## 2026-08-30 dev83 visual-correction candidate

Dev82 physical return evidence is preserved, not overwritten. It shows that
the original tutorial reaches interactive M00 with controls, objective start,
corrected NPC skins, and upright doors, but loading is inverted and initial
interactive capture is black with HUD-only content. The current log also
proves retail dialogue data resolves and Bink playback is deliberately skipped
by the existing slow-software safety gate; neither problem is a missing retail
asset.

Dev83 removes only the confirmed extra loading V flip and confines the 4:3
presentation rect to original HUD/text ownership. In dev82, that rect enclosed
the entire `CombatManager::Render()` call, unintentionally changing the
world/camera viewport; dev83 keeps the world at 960x544 and applies 640x480
only around original HUD, fade, message, objective, and text drawing. The
fast ARM/VPK candidate passed 86 focused tests, zero-fuzz 136-patch staging,
identity/archive/SHA checks, and retail exclusion. Its canonical build then
passed 111 tests in `logs/a35-dev83-20260830-161033-build.log`; it is retained
but superseded for deployment by the dev84 Start-exit correction. Do not claim
the user-visible defects fixed yet.

## 2026-08-30 dev82 package admission correction

The prior dev82 canonical VPK (`2d05da8f...`) is retained with a VDB
`VPK_SFO_INVALID` receipt: its generated SFO had an empty `CONTENT_ID`, and
the Vita installer rejected it before it replaced `eboot.bin`. The narrow
package-only correction supplies developer content ID
`EP9000-RNEGA3101_00-RENGADEVITADEV82`. Canonical
`logs/a35-dev82-20260830-153141-build.log` passed host fingerprints, 111
tests, deterministic staging, ARM link/package, identity/archive/SHA checks,
diagnostics, and retail exclusion. The new physical candidate VPK is
`d9a0cc027be2278eb26d4d056dfeec974aff52e4f11f95c5b66fe87e982d3fad`; its
packaged SELF is
`36235779e4fd94886e913a23b4ea203e728612cd90114dc5b2d8fad73145120a`.
It is host-validated only and remains physically unaccepted. The stopped
device's prior SELF (`3e9d4ad5...`) is candidate-scoped backed up before the
authorized install/launch handoff. Runtime artifact pulls remain deferred
until the user reports findings.

The device package command cannot run against the current VitaCompanion command
surface because it lacks `app.query.v1`; its rejected call did not replace the
title executable. The VPK was uploaded to the Renegade user tree and VDB1
hash-verified. Under the title-scoped fallback authorization, the matching
packaged SELF was staged, hash-verified, and used to replace only
`ux0:/app/RNEGA3101/eboot.bin`; VDB1 confirms installed SHA-256
`36235779e4fd94886e913a23b4ea203e728612cd90114dc5b2d8fad73145120a`.
`RNEGA3101` launched and remained running at the 15-second app-status poll.
No input or runtime artifact pull occurred. This proves neither visual nor
mission correctness; user observations and matching returned diagnostics remain
the next physical gate.

Current candidate: **A3.5-dev82 M00 tutorial plus retail frontend/Bink
physical-test build**. It keeps the dev48-dev81
audio/dialogue/texture/material/render-state chain and targets the latest
physical defects by moving direct M00 load completion back through original
`CombatGameModeClass` finalization, rendering loading-screen text/progress,
using one progress stream for loading and prewarm, running a visible startup
pre-cache/pre-warm/pre-compute phase before intro/menu/M00 input with a
five-second minimum display, separate movie-file availability reporting, and
persistent M00/M01 MIX filename cache-index writes,
setting a persistent Vita shader-cache path, presenting the original 640x480
loading layout as an aspect-preserved native `117,0 725x544` rect instead of
stretching it, synchronizing HUD/loading viewports, preserving top-down
retail DDS rows for gameplay textures, tightening HUD/subtitle/sniper
presentation, adding visible reload motion, and applying the requested
controls: Triangle action/use, Square reload, D-pad Left/Right weapon-only
switching, D-pad Up/Down sniper zoom, no shoulder remap, and Render2D viewport
restoration after fullscreen 2D passes. Current source/build also scopes
original HUD/TextDisplay/radar/sniper/bounding-box owners to the authored
640x480 Render2D coordinate space while Vita presents at 960x544, and
invalidates the renderer texture-bind cache after direct DX8/Bink GL texture
uploads to prevent stale texture reuse on character meshes. It also integrates
the external `feature/a35-dev82-retail-frontend` worker and wires a Vita FFmpeg
Bink provider below the original movie owner. Realtime movie playback is
disabled in this physical-test candidate after black-screen/audio-underrun
evidence; the provider resolves/logs the retail movie paths and fails closed
into the original menu instead of stalling before M00. It
has a full canonical build; acceptance still
depends on returned Vita evidence.

Dev82 canonical evidence: `bash ./tools/build.sh` passed on 2026-08-29 in
`logs/a35-dev82-20260829-050854-build.log` with 111 host unittest checks,
deterministic staging, source integration checks, DDS/TGA alias 11/11,
lightweight render-state 13/13, ARM link/package, identity, compressed VPK
validation, diagnostics bundle, SHA manifest, retail exclusion, and retained
Bink symbols/source contracts. The source report records 506 original Westwood
translation units plus one staged original-owner extraction, 26 Vita
platform/renderer/validation/developer files, 6 A4 frontend/Bink boundary
files, 52 compatibility headers, and 135 active deterministic staging patches.
The VPK SHA-256 is
`2d05da8f4868cbaa6a6818c8eecf18026ac655f52ca1ca5b788953dd67d5089b`. The
earlier user-authorized FTP upload predates this visible-startup-precache/
loading-aspect/HUD/texture-cache artifact and must not be treated as the
current VPK. The 2026-08-29 upload probes verified the current hash but found
no reachable VitaShell FTP endpoint. A newer read-only readiness check at
`build/device-evidence/a35-dev82-readiness-20260830-201630/` finds the paired
Vita reachable and idle at `10.0.0.202`; its installed `eboot.bin` is
`3e9d4ad5a7b90a2f4f4e1fed5177e096aa81851b1967fc86eb4517749e831a04`, not the
current dev82 packaged SELF `08a27d1c8b374171afeb1bc1f1bf1f7a1e0c914a56738a84f3ec3c2e784bf11b`.
The pulled dev82 runtime log is stale and the current startup-precache receipt
is absent, so no current-candidate physical acceptance is implied.

Recent evidence chain through dev78: **post-dev77 original user-lighting color source and material
lighting/color-source evaluation in direct Vita mesh submissions, original
Scene/WW3D fog, fill-mode, and
ambient state restoration,
original DX8 render-state/fog bridge,
original ADDSMOOTH detail combiner,
supported texture-stage telemetry,
original ShaderClass alpha-test reference semantics,
indexed dynamic texture-coordinate replay,
generated texture-coordinate evaluation, original material mapper
texture-coordinate state, null texture-stage disable semantics,
Vita stream-output submission telemetry, stream restart handling, per-buffer
stream-mix telemetry, active streamed-audio telemetry, Vita DX8 bound-texture
lifetime,
WWAudio stream loop-count return, streamed-dialogue fact runtime telemetry, WAVE fact-duration metadata,
streamed-dialogue duration metadata, dialogue/audio
diagnostics, texture provenance, DX8
texture surface ownership, DX8
surface-copy compatibility, DDS retained surface levels, direct mesh base-pass
replay, native stage-1 multitexture boundary, and DX8 bound-texture lifetime
for the restage-proven shared
original `LoadingScreenClass` loading path, the dev35 stack fix, dev36 camera-Y
boundary correction, dev37 DataSafe guard, dev38 loading capture metadata,
dev39/dev40 TGA loading fixes, original WWAudio/background/material/conversation
corrections, dev43 no-pullout route gate, dev45 replay-complete clean-exit
bridge, dev46 original message-window render plus dialogue/audio diagnostics,
and dev47 original TranslateDB object-factory closure. Dev48 adds a narrow
WWAudio category-volume fix by initializing dialog/cinematic volume defaults in
the Vita constructor path and logging those volumes in runtime audio
breadcrumbs. Dev49 preserves that fix, adds stream/read/decode/start/mix/output
counters for the Logan dialogue path, and changes the Vita DX8 texture boundary
to try original `DDSFileClass` lookup before loose Targa decode so `.tga`
material names can resolve retail `.dds` assets through the FileFactory/MIX
chain; that original DDS alias path is now covered by an executable host
contract. Dev50 fixes DDS descriptor metadata so original `TextureClass::Init()`
receives DX8 `D3DFORMAT` values instead of raw `WW3DFormat` values, avoiding
the DXT1/RGB888 enum collision; it also pins the documented
`/usr/local/vitasdk` default through `RENEGADE_VITASDK`, tightens vitaGL enum
detection, and extends the audio mixer/source contracts. Dev51 keeps those
source fixes and adds stream-only mix isolation counters inside the Vita Miles
provider: opened streams are tracked separately from ordinary samples, mixed
into a diagnostic accumulator, and reported as streamed buffers, frames, nonzero
buffers, peak sample, and currently active streams. Dev52 keeps those counters
and adds read-only original speech-object diagnostics from the active
conversation path: source owner, speaker presence, sound object presence, scene
membership, cull state, playing state, class/type/state, duration, dropoff
radius, and listener distance. Dev53 keeps those dialogue diagnostics and adds
texture provenance telemetry: successful DDS/TGA load counters, first-load
breadcrumbs with dimensions/format/checksum/native texture id, checkerboard
fallback bind counts, runtime `loaded_dds/tga` breadcrumbs, and capture-bundle
comparison coverage for those fields. Dev54 keeps those diagnostics and
restores the Vita DX8 texture surface boundary: texture-owned refcounted surface
levels, original `GetSurfaceLevel`, texture `LockRect`/`UnlockRect` with
writable mip uploads, priority storage, and width/height `_Create_DX8_Texture`.
Dev55 keeps that ownership and replaces the remaining
`IDirect3DDevice8::CopyRects` invalid-call stub with bounded CPU-backed surface
copies plus texture-owner uploads, and exposes fail-closed
`D3DXLoadSurfaceFromSurface` / `D3DXFilterTexture` compatibility for original
surface/mip call sites. This restores original `Render2DSentence` pending
surface-to-texture copy semantics needed by message, loading, and dialogue text
textures. Dev56 preserves dev55 and gives DDS-loaded retail textures decoded
CPU-backed `D3DFMT_A8R8G8B8` surface levels for every mip while keeping the DX8
source-format descriptor metadata from `DDSFileClass`, so original
`GetSurfaceLevel`/D3DX/`SurfaceClass` callers receive actual decoded retail
pixels instead of blank descriptor surfaces after DDS loads. Dev57 preserves
dev56 and makes the direct Vita `MeshClass` submitter replay every original
base material pass, reading pass-specific stage-0 texture, shader, UV, DCG, and
vertex material data instead of drawing only pass 0. This restores the original
multi-pass fallback shape for lightmap/detail/emissive/shiny-mask material data
that survived W3D load under the current direct mesh boundary. Dev58 preserves
dev57 and removes the stage-1 unsupported renderer gap by translating original
DX8 sampler and texture-stage combiner state for both WW3D texture stages,
binding Vita texture units 0/1, and emitting stage-1 UVs for original
post-detail materials. Dev59 preserves dev58 and fixes streamed dialogue timing
metadata by carrying decoded WAVE sample-frame counts through
`AILSOUNDINFO.samples` and computing original `SoundBufferClass` duration from
frames/rate before falling back to byte-length estimates. Dev60 preserves
dev59 and reads exact WAVE `fact` sample-frame metadata, preferring it over
estimated frame counts and trimming decoded ADPCM output to the exact frame
count before playback. Dev61 preserves dev60 and makes the WAVE
fact/estimate/untrimmed/trimmed frame decision visible in runtime audio stats
and the A3.5 audio log beside the post-trim streamed frame count. Dev62
preserves dev61 and fixes staged original `SoundStreamHandleClass` so
`Get_Sample_Loop_Count()` returns the Miles-compatible provider
`AIL_stream_loop_count` value instead of discarding it and always reporting
zero. Dev63 preserves dev62 and fixes the Vita DX8 bound texture-stage cache
so `IDirect3DDevice8::SetTexture` retains bound textures with `AddRef`/
`Release` semantics instead of storing raw potentially stale backend pointers
during retail material and checkerboard-fallback churn. Dev64 preserves dev63
and adds active-stream cursor/length/loop/volume/pan telemetry while forcing
exhausted finite streams to report zero remaining loops before stop, so Logan
dialogue logs can distinguish active but inaudible streams from stalled or
completed streams. Dev65 preserves dev64 and adds per-buffer stream-mix
telemetry (`last_stream_mix=active/frames/nonzero/peak`) so Logan dialogue
logs can prove whether the most recent active stream buffer is contributing
nonzero samples or silence. Dev66 preserves dev65 and records streamed-audio
buffers that are actually submitted successfully to `sceAudioOutOutput`
(`output_stream=buffers/frames/nonzero/peak` and
`last_output_stream=active/frames/nonzero/peak`), while rewinding exhausted
sample/stream cursors before restart so a restarted Logan dialogue stream cannot
report started and then mix silence at end-of-buffer. A full canonical
no-deploy dev66 build now passes retained host-validation reuse, deterministic
restaging, 72 host unittest checks, source integration reporting, ARM
link/package, identity verification, compressed VPK validation, diagnostics
generation, and SHA verification. The canonical VPK SHA-256 is
`99ad437fc05c9a8bde760df346816a33103875f620a605ba0fa7c9ca7a316543`.
Dev67 preserves dev66 and changes `IDirect3DDevice8::SetTexture(NULL)` to use
the Vita renderer stage-disable path for all stages. That keeps `invalid_bind`
from counting intentional stage-0 fixed-function texture disables, so the next
material/texture hardware log better separates real non-null invalid/unuploaded
texture submissions from normal D3D stage-disable traffic. A full canonical
no-deploy dev67 build now passes retained host-validation reuse, deterministic
restaging, 72 host unittest checks, source integration reporting, ARM
link/package, identity verification, compressed VPK validation, diagnostics
generation, and SHA verification. The canonical VPK SHA-256 is
`3c6279ed13db704e2416b41ff073dace7d772da20d7424541a1846017efb9403`.
Dev68 preserves dev67 and replays original `VertexMaterialClass`
texture-coordinate mapper/default UV-source state in the direct Vita
`MeshClass` path. Base-pass submissions now split when the original vertex
material changes, call the original `TextureMapperClass::Apply()` path when a
mapper exists, restore original default `D3DTSS_TEXCOORDINDEX` /
`D3DTSS_TEXTURETRANSFORMFLAGS` state otherwise, carry texture-stage transforms
through the Vita DX8 boundary texture matrix path, and emit UV arrays selected
by the original material UV source rather than assuming texture stage equals UV
array index. A full canonical no-deploy dev68 build now passes retained
host-validation reuse, deterministic restaging, 73 host unittest checks, source
integration reporting, ARM link/package, identity verification, compressed VPK
validation, diagnostics generation, and SHA verification. The canonical VPK SHA-256 is
`bccfb2e4ef99b5246331b3bb4d6c09e46364c314eedfc19b98c9fe0e236b80d8`.
Dev69 preserves dev68 and evaluates original generated texture-coordinate
states on the CPU for the direct Vita `MeshClass` path. After replaying the
original material mapper state, the renderer reads back
`D3DTSS_TEXCOORDINDEX`, `D3DTSS_TEXTURETRANSFORMFLAGS`, and
`D3DTS_TEXTURE0+n`, generates camera-space normal/position/reflection-vector
coordinates when the original mapper requested them, applies DX8 texture
transforms including projected divide, and resets Vita GL texture matrices for
direct submissions so mapper transforms are not double-applied. A full
canonical no-deploy dev69 build now passes retained host-validation reuse,
deterministic restaging, 74 host unittest checks, source integration reporting,
ARM link/package, identity verification, compressed VPK validation, diagnostics
generation, and SHA verification. The canonical VPK SHA-256 is
`bddc2433707a23682cefecca2c9b63c19b9276e0b612bab65da9a5babc08ed2e`.
Dev70 preserves dev69 and extends that original mapper/generated-coordinate fix
to the indexed/dynamic Vita submit boundary. `Submit_Bound_Triangles` now
replays original `VertexMaterialClass` mapper/default texture-coordinate state
before `Submit_Indexed_Triangles`; the indexed renderer captures original DX8
texture-coordinate state, preserves UV0/UV1 from the legacy dynamic TEX2
layout, selects the original material UV source, and evaluates camera-space
normal/position/reflection-vector generated coordinates plus texture transforms
with the submitted row-vector world/view matrices. A full canonical no-deploy
dev70 build now passes retained host-validation reuse, deterministic restaging,
75 host unittest checks, source integration reporting, ARM link/package,
identity verification, compressed VPK validation, diagnostics generation, and
SHA verification. The canonical VPK SHA-256 is
`3693687d9608734ace67d703e5e9347e37273d09e767a91fb9fc869263b708ec`.
Dev71 preserves dev70 and restores the original `ShaderClass::Apply()`
alpha-test reference semantics at the Vita render-state boundary. The
translated state now carries normal cutouts as `0x60` plus `PASS_GEQUAL` and
inverse-source-alpha cutouts as `0xff - 0x60` plus `PASS_LEQUAL`, replacing
the previous zero-threshold `glAlphaFunc(GL_GREATER, 0.0f)` approximation
without moving shader ownership out of WW3D. A full canonical no-deploy dev71
build now passes retained host-validation reuse, current lightweight
render-state contract 5/5, DDS/TGA alias contract 11/11, deterministic
restaging, 76 host unittest checks, source integration reporting, ARM
link/package, identity verification, compressed VPK validation, diagnostics
generation, and SHA verification. The canonical VPK SHA-256 is
`79db5808b4a5e03f1ab5ac0977970ca992ca5fdbc313167072005b7890c89c14`.
Dev72 preserves dev71 and tightens Vita texture-stage unsupported telemetry so
supported retail stage-1 material traffic no longer increments
`unsupported_stages`; only stages outside the original two-stage material
contract or beyond the emulated device limit are recorded. A full canonical
no-deploy dev72 build now passes retained host-validation reuse, current
lightweight render-state contract 5/5, DDS/TGA alias contract 11/11,
deterministic restaging, 77 host unittest checks, source integration reporting,
ARM link/package, identity verification, compressed VPK validation, diagnostics
generation, and SHA verification. The canonical VPK SHA-256 is
`aec6c8ee0f16743133dff2f4f762470cf66f3c1c0b6deae087e270d76c7315c8`.
Dev73 preserves dev72 and translates original `D3DTOP_ADDSMOOTH` inverse-scale
detail color/alpha through a Vita fixed-function GL interpolate combiner with a
white texture-env constant instead of plain `GL_ADD`, matching the original
`local + (1-local)*other` material behavior without moving shader ownership out
of WW3D. A full canonical no-deploy dev73 build now passes retained
host-validation reuse, current lightweight render-state contract 5/5, DDS/TGA
alias contract 11/11, deterministic restaging, 78 host unittest checks, source
integration reporting, ARM link/package, identity verification, compressed VPK
validation, diagnostics generation, and SHA verification. The canonical VPK
SHA-256 is
`251d9335c97056f15f69398a2bfd7c4ef9a9ec9242dab55719896d39acf67c32`.
Dev74 preserves dev73 and replaces the remaining Vita
`IDirect3DDevice8::SetRenderState()` no-op boundary with a source-backed
renderer bridge. Original `DX8Wrapper::Set_DX8_Render_State()`,
`DX8Wrapper::Set_Fog()`, and `ShaderClass::Apply()` now drive Vita fog
enable/color/start/end, alpha test/reference/compare, alpha blend
source/destination, depth compare/write, cull mode, and fill mode. The Vita
caps now allow original fog only after the backend applies it. A full canonical
no-deploy dev74 build now passes retained host-validation reuse, current
lightweight render-state contract 11/11, DDS/TGA alias contract 11/11,
deterministic restaging, 79 host unittest checks, source integration reporting,
ARM link/package, identity verification, compressed VPK validation,
diagnostics generation, and SHA verification. The canonical VPK SHA-256 is
`c65767ce6b35c693e7d3abbb0b5bf4764ab89dd2bc8e313b1b143c591f4d07ee`.
Dev75 preserves dev74 and removes the remaining Vita early-return from the
original `WW3D::Render(SceneClass*)` path. Vita now follows the original
camera apply, polygon fill-mode state, scene ambient state, scene render, and
flush sequence while excluding only desktop-only clear and mesh-renderer camera
calls. Staged `SceneClass::Render` again calls original
`DX8Wrapper::Set_Fog(FogEnabled, FogColor, FogStart, FogEnd)` on Vita, and
`D3DRS_AMBIENT` now reaches the Vita backend through
`glLightModelfv(GL_LIGHT_MODEL_AMBIENT, ...)` with a first-state breadcrumb.
A full canonical no-deploy dev75 build now passes retained host-validation
reuse, current lightweight render-state contract 13/13, DDS/TGA alias contract
11/11, deterministic restaging, 80 host unittest checks, source integration
reporting, ARM link/package, identity verification, compressed VPK validation,
diagnostics generation, and SHA verification. The canonical VPK SHA-256 is
`3d324ae1887860b57c190abe6528bcb5335ca3aa0efec55b79fc719c73b70e45`.
Dev76 preserves dev75 and replaces the direct Vita mesh path's simplified
material color shortcut with original `VertexMaterialClass` diffuse, ambient,
emissive, opacity, lighting, color-source, and `LightEnvironmentClass`
evaluation. Pass-specific DCG data is now used as the original color1/color2
source fallback, and the runtime logs the first evaluated material-lighting
breadcrumb for M00 hardware review. A full canonical no-deploy dev76 build now
passes retained host-validation reuse, current lightweight render-state
contract 13/13, DDS/TGA alias contract 11/11, deterministic restaging, 81 host
unittest checks, source integration reporting, ARM link/package, identity
verification, compressed VPK validation, diagnostics generation, and SHA
verification. The canonical VPK SHA-256 is
`371ed075af325d8909a96b492411f9cbef93d5f6698e627f1aa8b1a2d14c9c38`.
Dev77 preserves dev76 and restores the original rigid direct-mesh color1
precedence from `DX8FVFCategoryContainer` / `Vertex_Split_Table`: non-skinned
`MeshClass` submissions now prefer `MeshClass::Get_User_Lighting_Array(false)`
before model color array 0 and pass-specific DCG fallback, while skinned meshes
remain on the model color-array path. The runtime logs
`first original user lighting color source` for physical M00 material review.
A full canonical no-deploy dev77 build now passes retained host-validation
reuse, current lightweight render-state contract 13/13, DDS/TGA alias contract
11/11, deterministic restaging, 82 host unittest checks, source integration
reporting, ARM link/package, identity verification, compressed VPK validation,
diagnostics generation, and SHA verification. The canonical VPK SHA-256 is
`0528357e6b4d47d7c1d8e49fef22faaf6e0bd9980c75403dd43c331cd5bf1252`.
Dev78 preserves dev77 and removes the remaining non-original near-black
textured static material fallback from the direct Vita mesh backend. Textured
rigid meshes now submit the original evaluated material/user-lighting color
directly instead of replacing black results with ambient, emissive, or white,
matching the original WW3D `Set_Material`/`Set_Shader`/vertex-color authority
and leaving bad lighting/material state visible in breadcrumbs for hardware
review. A full canonical no-deploy dev78 build now passes retained
host-validation reuse, current lightweight render-state contract 13/13,
DDS/TGA alias contract 11/11, deterministic restaging, 82 host unittest checks,
source integration reporting, ARM link/package, identity verification,
compressed VPK validation, diagnostics generation, and SHA verification. The
canonical VPK SHA-256 is
`c0779b68172d13f6ff057c010697d9b65af210719a2e827de4acbfde61ebbb27`.
Dev46 physical replay used
the retained dev43 route, returned PASS and LiveArea cleanly, and proved SFX
audio works, but all active M00 tutorial dialogue lookups returned missing
strings and sound ids (`str=0`, `sound=-1`). Dev47 fixed those lookups
(`str=1`, valid sound ids) by linking `wwtranslatedb/translateobj.cpp` and
`wwtranslatedb/stringtwiddler.cpp`, but its physical replay failed: no audible
dialogue was heard and the old route diverged/stuck because dialogue timing/
control changed. Dev78 is built but not deployed; dev46 remains restored on
device. Text-dialogue/audio acceptance, texture/material acceptance,
fog/material-state acceptance, and a valid post-dialogue route remain pending
physical evidence**.
Exact-dev6 pause passed on physical Vita.
Exact-dev7 physically proved grounding, movement, Square delivery, and an
isolated original weapon-fire path, while exposing a nondeterministic external
input-provider sequence and invisible skinned bodies. The v3.6 host
resource/memory work remains subordinate to the current visual-correctness
gate. A3.2-dev1 remains frozen failed evidence, A3.5-dev4 is invalid identity
evidence, and neither is the active candidate. Dev13 completed one matching
physical record but failed sky/material/audio/Logan-progression acceptance;
its route is retained and exact dev7 is restored. Dev15 proved provider/link
closure but left the Vita runtime in lite, uninitialized, unserviced audio mode.
Dev16 corrected that lifecycle. Dev19 physically proved Logan-to-pistol
progression but crashed after six pistol shots. Dev43 supersedes that
progression point for route/runtime only: 5,958 recorded samples, clean
lifecycle, no new PSP2DMP, `Weapon_Pistol_Player`, `fired_total=36`, unchanged
retail M00, and route SHA-256
`5ef2ee8f2ed5d4f301ec20ef95c73fe7aea9956a32e9cc41aecf84999191e895` under
`build/device-evidence/a3.5-dev43-route-record-20260825-022835/`. Dev45
replays that route to automatic clean exit under
`build/device-evidence/a3.5-dev45-route-replay-20260825-025927/`. Dev20 through dev24 are failed
or superseded loading/replay attempts; dev24 physically proved the direct
VitaGL loading shortcut still looked wrong despite tile residency. Dev25
removed that shortcut and restored original `MenuBackDropClass` model-animation
ownership. Dev26 completed the original loading text, string, style, and status
lifecycle: `STRINGS.TDB`, `StyleMgrClass`, `Render2DSentence`,
`SaveLoadStatus`, and Campaign backdrop description parsing. Dev27 restored
original `CombatManager::Set_Load_Progress(0)` /
`CombatManager::Get_Load_Progress()` ownership and removed manual terminal
progress fractions. Dev28 supersedes it by restoring original
`loading_screen.Render(true)` behavior: loading presentation passes
`cNetwork::Update` through `WW3D::Begin_Render` instead of rendering as a
network-idle frame. Dev29 supersedes dev28 by scoping `Render2DClass` to the
original 640x480 loading logical resolution for `MenuBackDropClass` and
`Render2DSentenceClass` layout, then restoring Vita 960x544 before gameplay.
Dev30 supersedes dev29 by scoping WW3D/DX8Wrapper/Render2D together during
loading, so original `Render2DClass::Render()` and `CameraClass::Apply()` use
the same 640x480 logical viewport, while the Vita renderer scales that viewport
to the full 960x544 framebuffer. Dev31 supersedes dev30 by removing the
Vita-side loading-presenter clone and linking a shared original
`LoadingScreenClass` owner in `staging/commando/loadingscreen.cpp`; direct Vita
now constructs/renders/destroys that original owner through a narrow bridge,
so the same implementation can be reused for other original loading states.
Dev32 supersedes dev31 by making that extraction deterministic under
`tools/stage_sources.sh` through `commando-a35-shared-loadingscreen-owner.patch`
and proving it with a forced-restage fast package. Dev33 supersedes dev32 by
leaving gameplay/world UV semantics unchanged while flipping V only for original
loading-screen texture basenames beginning with `loadscreen_`, covering the
original loading W3D/DDS orientation mismatch. Dev34 superseded dev33 by
retaining that path and writing a returned loading-screen BMP/state capture at
original `level_ready`; the route runner required that capture before accepting
the user's fresh movement recording. Dev34 was deployed once for an approved
route-record attempt and crashed before the first original-runtime log; VDB
PSP2 analyzer maps the dump to `A31_Vita_Run_Interactive_Runtime()` line 605,
the function prologue, and objdump showed a roughly 276 KB stack subtraction
from stack-local `A31FrameHistory` diagnostics. Dev35 supersedes dev34 by
moving that history storage off the Vita stack, reusing one heap history for
loading/gameplay capture, and reducing the prologue stack subtraction to about
17 KB. Dev36 supersedes dev35 by changing only the Vita right-stick Y
mouse-delta default after the latest physical camera-inversion feedback, while
leaving original Input and CCamera ownership unchanged. Dev37 supersedes dev36
by fail-closing invalid `GenericDataSafeClass` list indexes in release builds:
VDB symbolicated the retained dev19 pistol-shot PSP2 dump to
`GenericDataSafeClass::Get_Entry` at `datasafe.cpp:350`, where compiled-out
`ds_assert` checks allowed `Safe[list]` to be dereferenced. Dev38 supersedes
dev37 by making the returned loading capture auditable with schema-v4 visual
gate metadata. Dev39 supersedes dev38 by proving the original retail loading
W3D uses `.tga` tiles (`loadscreen_beam.tga`, `loadscreen_cnc_1..4.tga`) and
routing those requests through the existing TGA decoder at the Vita DX8
boundary. Dev40 supersedes dev39 by matching original TextureLoader TGA
Y-origin handling and removing the loadscreen-only UV workaround from mesh and
indexed submissions. Dev46 restores the original message-window render pass
and adds audio/dialogue diagnostics; its physical replay is the current
no-dialogue diagnostic evidence. Dev47 links the missing original TranslateDB
object factories and physically proves string/sound-id lookup, but fails
audible dialogue and route fidelity. The next hardware gate requires a new
source fix and either dialogue-aware replay synchronization or a fresh route;
do not claim audible dialogue until physical output and provider counters
support it.

Recent host diagnostics cover post-run evidence, resource-manifest deltas,
cache consistency, warning trends, and PSP2 parser fixtures. Their focused
tests and repeatability checks pass; they remain host tooling and do not read,
convert, package, or publish retail payloads. The PSP2 parser does not infer
private Sony register fields.

A3.1.4 is frozen as the first physically accepted visible original interactive
M00 baseline: geometry, original player/session/camera path, 1,226 stable
frames, and clean START exit physically passed. It remains untextured and its
right-stick input was delivered at approximately 32 times the original logical
range. See `A3.1.4-HARDWARE-CANDIDATE.md` and `../../baselines/A3.1.4/`.

`RenegadeVita-A3.2-dev1.vpk` is frozen as a failed physical-hardware checkpoint
(SHA-256 `d5b1df3a06139bc4522a4b5faba3893bd29cd4a985e98919e210d2bf507e4627`).
The returned dump and exact matching symbols establish a release-blocking
`HumanStateClass::Update_Animation` fault; physical observation also reported
stuck fire/crouch, reversed axes, perspective warp, muzzle transparency error,
and non-clean exit. Its evidence remains immutable and must not be overwritten.

### A3.5-dev5 — visible physical M00 and movement pass; acceptance incomplete

The fresh canonical build passed the complete host gate, deterministic
restaging, focused observer contract (46/46), input normalization (22/22),
capture/evidence contract (24/24), renderer state (4/4), renderer lifecycle
(11/11), ASan, LeakSanitizer, and targeted UBSan routes. The final ARM closure
contains 424 original and 21 port translation units and completed 456 Ninja
build actions. A mandatory post-link verifier passed all 15 identity and
lineage checks against the exact final ELF, SELF, and VPK: the intended dev5
display/capture/log identities are present, all prohibited dev1/A3.1 strings
are absent, and packaged `eboot.bin` is byte-identical to the verified SELF.
The current recursive-trace build is `20260824-004956`: ELF SHA-256
`b8f0c6c6be2b9aba79000050ea2301e3700eafd7afc4e5cb174976c516e6d4c3`,
SELF SHA-256
`ec08e891087243a6a44da8db29ef80bf9c485d31a6ef1b0f27423ea9626b59b1`,
and VPK SHA-256
`0316009326b5c043edbb80f87f70792f02e9f597382f2cf0370fcc7bc675a5e6`.
Its Vita-only trace is paired with the byte-identical retained completed host
validation log; it does not claim a fresh host execution for the trace-only
change.

Physical Vita now proves that all 495 static objects load, the original loader
returns, the original player/session/camera reaches visible textured M00, and
movement/look input changes the player position. An untouched late capture at
frame 355 is visually coherent; a separate interaction run reached frame 1,321
with zero rejected submissions and zero renderer backend errors. This is not an
A3.5 milestone acceptance claim: jump/action effects, collision/grounding, and
pause remain unaccepted. Clean exit and restart/repeat now pass. Door/NPC
interaction, HUD, audio, device-memory work, and repeated-session soak remain
later milestone gates.

### A3.5-dev6 — original Combat pause physical pass

Triangle now enters the existing `INPUT_FUNCTION_MENU_TOGGLE` path and toggles
original `GameModeClass::Suspend/Resume`; START remains the proven clean-exit
control. While suspended, the direct M00 boundary continues time, input, and
local-network service, skips original Combat simulation, and preserves the last
original frame because the desktop pause-menu presenter is not linked.

Focused normal and ASan compilation passed for the changed sources, as did the
6/6 static pause contract. Canonical build `20260824-013626` completed all 456
ARM actions and passed 15/15 identity checks. ELF, SELF, and VPK SHA-256 are
`2b820d533815a135db020804b287affe6521ecc68ff8dc0602e9c7e74c4473a2`,
`293768e9d79769b9872e1ad9d472c66305310032c74727d6e08a1a444ad52360`,
and `929bdbcfbf10292f250c799faf74b254384482ddc1e8cb43d6d2b21e7f573bae`.
The VPK contains only eboot and SFO. The build reused the exact completed dev5
host log because no local retail tree was available; retail was not copied.
Matching physical evidence proves one original Combat suspend/resume pair,
stable player position across 316 paused input frames, resumed movement, zero
renderer errors, clean teardown, and stopped app state. This raises the
physical evidence gate count to 8/10 without claiming visual correctness.

### A3.5-dev7 — physical effects observation and provider isolation

The separate observation-only candidate samples the original player identity,
state, transform, velocity, health, physical-object registration and
`HumanPhysClass::Is_In_Contact`, plus original `WeaponClass` rounds/fire state
and `ActionClass` activity. It does not mutate player, physics, weapon, action,
mission, renderer, or asset state. The existing schema-3 capture comparator now
reports these gameplay fields independently.

Focused comparator, runtime-contract, hygiene, normal capture, ASan capture,
and ARM syntax checks pass. Canonical build `20260824-020540` completed all 456
ARM actions and passed 15/15 identity checks. ELF, SELF, and VPK SHA-256 are
`6063c5eb2c5136ee4376fe6dc0b3944c54ce728ff7b59af76b90ffdaf6e62e21`,
`7367b04a3fd19121e5360a0bfc8dd088d377c1063f060811a282056bbefeefd5`,
and `234139c2411fed7be8f2003a15ba015bc2270608ef8e3ec5406308e5c3c1443e`.
The VPK contains only eboot and SFO. Four matching physical sessions proved
original physics registration, ground contact, movement, Square delivery,
clean teardown, and stopped app state, but the external combined route did not
deliver R in those same sessions. A separate exact-dev7 probe delivered raw R
and fired 17 original weapon rounds, isolating the remaining failure to the
external injection sequence rather than the VitaSDK/DirectInput/WeaponClass
path. User observation also found missing Havoc forearm/hand geometry and NPC
bodies while rigid attachments remained visible. Those visual defects are not
a retail-data absence signal; they share the Vita skinned-mesh submission seam.

### A3.5-dev12 — deformed skins physically pass; sky fails

The Vita backend now follows the original DX8 skin container semantics:
`MeshClass::Get_Deformed_Vertices` obtains HTree-owned animated positions and
normals, and skinned vertices submit with identity world transform. Rigid mesh
submission remains unchanged. Bounded runtime counters distinguish skin
submissions, deformed vertices, and allocation/deformation failures.

The existing DirectInput platform boundary can record or replay one version-1
raw-controller route selected by exact one-shot marker files. The route is
capped at 18,000 eight-byte samples, FNV-1a checksummed, committed through a
temporary file and rename, and replay retains live physical START as an
emergency abort. Original Input/Combat bindings and update ownership remain
unchanged. VDB input control remains available for lifecycle/input release;
recorded replay removes dependence on nondeterministic external sequencing.

Canonical build `20260824-083354` completed all 465 ARM actions and passed
identity, ELF/SELF/VPK, retail-exclusion, archive, and diagnostics-manifest
checks. ELF/SELF/VPK SHA-256 are
`cbf956dbd001ef13dd94da465ef756d69f882bcfb8b25d621045065f905dd1d0`,
`805b853e737c884acc9f590a3c5793f9ba6f32f5ff80542454919bf1d2750b99`,
and `86f08c02dab2829e9ef7e25c12983313c1eb3664d2d9a3aeebaf962ff037e284`.
The VPK contains only eboot and SFO. Post-build tool discovery passes 74/74;
the ARM symbols contain both `MeshClass::Get_Deformed_Vertices` and the Vita
skin submission/scratch path. Physical observation confirms ordinary NPC body
skins now render with zero deformation failures. The same run begins in the
authentic unarmed tutorial state and reports a black sky, so dev12 is not a
fully accepted candidate and exact dev7 was restored afterward.

### A3.5-dev13 — physical route recorded; visual/progression failure

Original Haze, Starfield, CloudLayer, sun, and moon retain their existing
dynamic indexed geometry ownership. The Vita DX8 boundary now consumes the
deferred original `ShaderClass` and stage-0 `TextureClass` immediately before
indexed submission and records bounded indexed-state applications. It does not
add a custom sky, scene graph, shader, or asset format.

Clean staging also closes the official Scripts parameter-array `new[]`/`delete`
lifetime, drains scripts queued by original object detach when teardown's
`Post_Think` is disabled, and prevents headless validation from allocating HUD
presentation icons without HUD resources. Fresh strict LeakSanitizer and
targeted UBSan complete two authentic M00 cycles, plus retained M01 and City
smokes. Canonical build `20260824-093614` completed all 465 ARM actions and all
identity, ELF/SELF/VPK, retail-exclusion, archive, and diagnostics checks.
ELF/SELF/VPK SHA-256 are
`d3b7d69e40f1968a9beda0b46312c0609d73522b8ce30799cecb169a352d8b1b`,
`5c254b8a914a603baca2c9b343bb075df58c7d05ed05448db267f2d599a14555`,
and `7f7e31b37afff79ea1ab662cd9afc5d0e366f9252be6dd236b2ac8fabdf5d63d`.
Post-build tool discovery passes 81/81. The VPK contains only eboot and SFO.
Physical record evidence under
`build/device-evidence/a3.5-dev13-route-record-20260824-144843` contains a
committed 4,537-sample route (SHA-256
`39d915e02611079b29fb43cb2ea11ede583b063745e9675efe15010c606b7cf8`),
4,507 frames, clean START exit, 37,606 skin submissions, 7,207,630 deformed
vertices, and zero skin/backend errors. The user observed wrong NPC materials,
no audio, a black sky, and a Logan cutscene after the ladder that remained
active with control disabled and did not reach the pistol grant. Indexed
submissions and state applications were exactly zero. Capture frame 4,209
corroborates the black sky and wrong material appearance. Retail M00 remained
unchanged; exact dev7 was restored and verified.

### A3.5-dev14 — original background/material correction; hardware candidate

Source tracing found two concrete platform-boundary defects. The Vita runtime
passed `false` to original `CombatManager::Pre_Load_Level`, so
`BackgroundMgrClass::Init` never constructed its original Sky/Dazzle objects;
the indexed bridge therefore could not execute. The runtime now declares world
rendering available while retaining the separate HUD-resource gate. The absent
Vita DazzleLayer is a bounded no-op, not a rejected world draw.

The Vita mesh bridge also invented RGB from vertex normals. It now consumes the
original pass-0 DCG color, or the original `VertexMaterialClass` diffuse and
opacity when DCG is absent. Original TextureClass, HTree, mesh, shader, scene,
and animation owners remain intact. Bounded first-skin telemetry records mesh,
texture, UV/DCG, and pass presence without asset payloads.

Read-only diagnostics expose the first active original conversation's name,
ID, state, action, current/total remark, and remaining remark duration. They do
not call `Stop_Conversation`, grant a weapon, or advance Mission00. The route
runner now prints the user play instruction before launch; the later status is
explicitly telemetry-ready because the former human prompt arrived after the
game was already interactive.

Deterministic 111-patch staging, focused contracts, complete 87-test discovery,
and the affected 504-action host link pass. The fresh Vita build completed all
465 ARM actions and passed ELF/SELF/VPK identity, compressed-package, manifest,
symbol, and retail-exclusion gates. Exact ELF/SELF/VPK SHA-256 values are
`0cc4b9f68967cfaef29d3927ebfd1c6791924b5c442e03f0a7c7fd5c738de8e0`,
`eda78f4f3dd57a064cb915af9cab677e3e64fc340c16ad09f0c74e6839ca6860`,
and `6528991ca58877cb159a5c57b396c84e0a29c55ffa74487e5bb22f9af3e7e0e4`.
The VPK contains only `eboot.bin` and `sce_sys/param.sfo`; no Vita filesystem
was accessed. Because the local retail link was unavailable, the package
explicitly reused dev13's matching complete sanitizer/runtime log while
freshly rebuilding the affected host and ARM targets; it does not claim a
fresh retail sanitizer execution.

The TT 4.8.4 revision-9000 reference audit is integrated; portable TT
correctness semantics were already/equivalently present in EA source, while
campaign/audio/controller/lighting engine changes remain study-only because
their public implementations are absent or platform-specific. The historical
dev14 route runner admitted the exact dev14 SELF and exact installed dev7
fallback. Dev14 was not physically replayed and is superseded below.

### A3.5-dev15 — original WWAudio/Vita-native provider linkage; superseded

The source/link closure expanded without moving game ownership into platform
code. Fifteen additional original WWAudio TUs retain definitions,
buffers, sound/scene/listener objects, callbacks, playlists, priorities,
looping, transforms, and timing. Together with the previously selected logical
audio units and AudioSaveLoad, the source report records all 20 WWAudio TUs.

The local Miles-compatible boundary provides bounded RIFF PCM8/16, Microsoft
IMA ADPCM, and Microsoft ADPCM decode; 48 kHz stereo rate conversion/mixing;
pan, volume, loop, playback rate, encoded-byte 3D seek/timing, and linear
distance attenuation; original file callbacks; and blocking Vita
`sceAudioOutOutput`. This is independently implemented platform code, not a
TT or Windows Miles import. Whole-track stream decode is capped at 64 MiB and
remains subject to v3.6 incremental-streaming and physical memory measurement.

Fresh focused tests cover PCM8/16, mono/stereo IMA, mono/stereo Microsoft
ADPCM, bounded/truncated inspection, encoded-byte timing, manual mixing, pan,
and distance. ASan/UBSan and standalone Vita ARM `-Werror` checks pass. Full
post-restage discovery passes 89/89.

The canonical run completed deterministic 113-patch staging and all 482
ARM/packaging actions. Identity 15/15, required original-WWAudio/provider
symbols, ELF/SELF/VPK, compressed-package, manifest, diagnostics, and retail-
exclusion gates pass. Source integration records 447 unique original and 26
native boundary TUs. Exact ELF/SELF/VPK SHA-256 values are
`db96d327219e77d4df99d0a2942a635eda1872b311aa0c6dceb2b2a42d2eb0c9`,
`c4d5aaa1c04d93329617a086a7f57a423ff50ad40ee510f92a37ae9f8f9bfc1f`,
and `e2036901c8edceaaee73a0bfb6d94f620476c794ab8dc94207feeb00b8ca17d3`.
The VPK contains only eboot and SFO; no Vita filesystem was accessed.

Because the local retail link is unavailable, the unchanged full M00 sanitizer
route explicitly reuses the matching retained log SHA-256
`97fc49202c76a04710964cf3939dd128329df88acc6b3005241632b69df5ec1e`.
That is not a fresh retail sanitizer claim. The changed provider has the fresh
focused/sanitizer/ARM evidence above. Source review after packaging found that
the Vita entry point still constructed `WWAudioClass(true)`, did not call
`Initialize()`, and never called `On_Frame_Update`; dev15 was never deployed and
cannot support an audible-runtime claim. Its former route admission is retired.

### A3.5-dev16 — original WWAudio lifecycle activation; hardware candidate

Dev16 makes the smallest original-lifecycle correction at the Vita boundary.
After the direct runtime installs the rooted retail/MIX chain, it creates the
original basename-stripping audio adapter, constructs `WWAudioClass(false)`,
calls `Initialize()` before engine/world setup, and refuses entry unless the
original sound scene and Vita-backed 2D/3D drivers exist. The frame loop services
`WWAudioClass::On_Frame_Update(0)` after each active render, matching original
Commando ordering, and during the intentionally suspended Combat branch. Audio
is destroyed after Combat/session/input teardown and before asset, WW3D, WWPhys,
and factory teardown. This does not move conversation timing or mission
progression into platform code.

The pinned TT 4.8.4 r9000 audit passes 5/5 portable-pattern checks, but its
607-file public scripts archive and nine-file update delta contain no WWAudio
constructor, frame-update, main-loop, or conversation implementation. No TT
implementation is interpolated; the correction restores semantics from the
authoritative EA sources. `ActiveConversationClass` still owns remark timing,
so the missing audio lifecycle is not represented as the proven cause of the
Logan hang.

The final canonical build used the retail tree at
`/mnt/d/SteamLibrary/steamapps/common/Command & Conquer Renegade` and freshly
passed M00/M01/City two-cycle host routes, ASan, LeakSanitizer, targeted UBSan,
the canonical 42-test selection, deterministic 113-patch staging, all 482
ARM/package actions, and identity 15/15. Post-build full discovery passes
90/90. The host log SHA-256 is
`d5503bf47ea37f184b268e18a3ec89101177fbbf8705538240ba033cabeda3fd`.
Source integration records 447 unique original TUs, all 20 WWAudio TUs, and 26
native boundary TUs. Exact ELF/SELF/VPK SHA-256 values are
`684f15da87bb8e2d3fcdc45d7646132cb8f0ac65ec2612c0010d0365d10b8dea`,
`4dd1f7fd4a10ee26605986c58c1aad9e63986fbbf5c91e48326c9d4a0c81169f`,
and `fa7903ba94442c7f18b554dd986d868bd90fe4dedfbcbcfc732b9f506e741a63`.
The VPK contains only `eboot.bin` and `sce_sys/param.sfo`; no Vita filesystem
was accessed.

The route runner now admits only exact dev16 SELF or exact installed dev7
fallback and retains the 4,537-sample route plus live START abort. Physical
audio, sky/material appearance, Havoc first-person meshes, original Logan
progression, clean lifecycle, and matching visual evidence remain required.

### A3.5-dev8 — native Mission00 script provider; physical pending

The original Combat `ScriptManager` now uses a native static provider composed
of the official `ScriptCommands`, `ScriptFactory`, `ScriptRegistrar`,
`ScriptImp`, and `Mission00` sources. This preserves original script
registration and attachment ownership without a Windows DLL loader or a
replacement mission system. The selected closure is 430 unique original plus
22 port translation units; only the script ABI translation units receive the
scoped compatibility compilation mode. Provenance remains the existing
pristine EA repository at revision
`3e00c3a1b97381bb28be89a35b856375e0629a08`, licensed under GPL v3 with the
repository's additional terms; no external source tree or retail asset was
imported.

The provider contract passes 4/4, the current core-tool suite passes 52/52,
diagnostics pass 29/29, deterministic zero-fuzz staging is clean, and upstream
is pristine. Canonical build `20260824-031918` completed all 463 ARM actions
and passed 15/15 identity checks. ELF, SELF, and VPK SHA-256 are
`3d4b1f56e82782d1958c9a82dd5f9f773ebd3f8046652caae4c8ecd01d9b4b21`,
`7d944a8f0fe0425007cbb22b3ea039f8c173b64c4f8f6c4dce71a5670ee02c20`,
and `86b00a0d4a07a2fde9bd1734934e9bb31bdae848a2d84da551545281ad8219ac`.
Required original create/registrar/M00 controller symbols are present. The VPK
contains only eboot and SFO; no retail data or device write occurred.

This is host/ARM/package evidence only. On hardware, dev8 must report its
provider active, a nonzero registered-script count, a nonzero attached-script
count, and `scripts_active=true`, then complete the bounded walk/look/jump/
fire/Square-action and clean-exit route. It may run only after exact dev6 and
dev7 PASS receipts. The approximately 30-second normal load is covered by a
45-second readiness timeout.

### v3.6 — bounded host foundation in progress

The new deterministic read-only asset manifest validates the local user-owned
Data tree (51 files, required archives present, no case conflicts), and cache
key v1 deterministically binds content identity, tool/schema version, and
conversion options without converting or packaging retail data. The original
`M01.mix` path is preflighted by `MixFileFactoryClass` and then exercised by
two 120-frame original `CombatManager::Load_Level_Threaded` load/render/
teardown cycles on host. Capture schema v2 adds bounded periodic free-memory
low-water telemetry; host self-test 17/17, comparison tests 2/2, and ARM link
pass. The host-only v1 archive-index precursor also uses the original factory:
M01's 231 names are byte-identical across two writes and City has 83 names.
These are host/ARM facts only; device scene, cache, memory, storage, and
performance acceptance remain open. The complete canonical revalidation log
is `../../logs/a30-20260816-114055-host-runtime.log`: retained M00
normal/ASan/LeakSanitizer/targeted-UBSan cycles, M01 two-cycle original Combat
load/render/teardown, and City two-cycle original Combat smoke all passed. The
runner explicitly calls the cache scripts through `python3`; real M01 cache
metadata verifies valid against its manifest/options key. This adds no native
cache consumer or physical claim.

The runtime now has a bounded optional cache-index health check in the existing
`cache/` namespace. It verifies the generated M01 index schema, archive,
count, ordering, and absence of trailing data, while missing/corrupt/unsafe
indexes remain diagnostic-only and always fall back to the unchanged original
MIX factory route. The 9/9 host contract and an ARM EABI5 link passed; the
complete follow-up host gate is
`../../logs/a30-20260816-115428-host-runtime.log`. This is neither device
cache consumption nor a hardware result.

Post-freeze revalidation (2026-08-16): the complete 17-file A3.2-dev1
SHA-256 manifest and VPK archive test remain exact. The current 495-source
host closure again completed its two retail M00 cycles under AddressSanitizer,
LeakSanitizer, and targeted UBSan: each retained original campaign catalog,
Main Menu lifecycle, `GameInitMgrClass::Initialize_SP`, session/player/camera
ownership, 205/12,426/8,661 first-frame mesh/vertex/triangle telemetry, zero
rejected/unsupported submissions, and clean teardown. This is regression
evidence only; the frozen A3.2-dev1 package, its hash, and its physical gate
are unchanged.

After freezing A3.2-dev1, the direct original M00 route was brought into the
same level/session teardown order used by `CombatGameModeClass` and
`GameInitMgrClass`: `cGod::Exit`, `CombatManager::Unload_Level`, session
flush, client/server cleanup, player/team removal, and pending-network-object
drain. A missing `Return_File` in original `cNetwork::Get_Data_Files_CRC` is
now an explicit staged patch, and the no-output WWAudio boundary implements
the original cache-clear state transition required by level unload. The
HUD-enabled normal, ASan/LeakSanitizer, and UBSan two-cycle M00 runs all pass;
LeakSanitizer now reports no leaks. The un-packaged ARM A4 closure now links
after 495 build actions with SHA-256
`19925dc85bde73f645100ca61883e84442bf1f86094f18c84b143b928cd6ed9a`.
`tools/run_a30_host.sh` now repeats this path with LeakSanitizer enabled as a
canonical regression gate; its freshly rebuilt 495-action ASan target passed
the two-cycle M00 run without a sanitizer report.
The candidate's complete 17-file SHA-256 manifest and VPK integrity were
rechecked afterward and remain exact. The known VitaSDK 2-byte/4-byte
`wchar_t` linker warning remains identical to accepted A3.2-dev1; no new ABI
claim is made from this host/ARM closure.

The final canonical host gate is recorded in
`<managed-log-root>/a30-20260816-073250-host-runtime.log`.
It passes the retained A2.2 checks (19/19 bitpack, 10/10 filesystem/MIX, and
14/14 W3D), A3.0 45/45 world runtime, capture 15/15, Vita input 20/20, and
texture upload 4/4 contracts, followed by normal, ASan, LeakSanitizer, and
targeted UBSan two-cycle M00 runs. Fresh staging had exposed stale host target
link closures for original AssetManager/WW3D Font3D/Render2D symbols; those
targets now explicitly link the existing original Font3D/Render2D/Targa owners
and existing Vita surface/FreeType boundary. This changes host validation only,
not the frozen candidate.

A4 host closure restored the original Font3D/Targa/Surface/Texture path,
CombatGameMode-owned RadarManager ordering, renderer preset initialization,
and the 44-byte original Render2D dynamic vertex layout. A HUD-enabled ASan
two-cycle M00 run passed 120 frames per cycle with zero rejected/unsupported
submissions. GDB then isolated an LP64 host-only retail observer-token read:
`ScriptableGameObj::Load` read eight bytes from a four-byte serialized pointer.
The host reader now uses the existing token-width helper while the Vita ILP32
branch retains the original four-byte read. Optimized and ASan host two-cycle
runs pass. The font-provider boundary now reads the original `54251___.TTF`
(Regatta) and `ARI_____.TTF` (Arial) through the original file factory, caches
FreeType faces, and returns original `FontCharsClass` alpha-4444 glyph data.
Two optimized and two ASan memory-safety cycles rasterized both families;
Regatta produced 7x19/67-covered-pixel and Arial 12x18/60-covered-pixel
glyphs. The original `StyleMgrClass::Initialize_From_INI` now
passes twice against retail `stylemgr.ini`: the original menu and in-game font
slots are populated through the provider, not Win32 font registration. Its
UTF-16 wrapped-text byte calculation is pointer-safe on LP64 hosts. The staged
ARM closure compiled and linked 448/448 units; its un-packaged ARM executable
is SHA-256 `08204a96a72e5ecbf71147c851738ae6bbc5560f390424cf7af5d8a879a93455`.
The original 90-file WWUI pool is deterministic staging input. The original
`DialogParserClass` now compiles with DialogMgr, controller input, controls,
MenuDialog/MenuBackDrop, mouse, tooltip, and transitions. A deterministic
build-time resource boundary compiles five canonical `chat.rc` records
(main/start-SP/difficulty/splash1/splash2) into native `RT_DIALOG` bytes; its
contract passed main menu 128 (nine controls) and splash 255. The generator
sets the original `DS_SETFONT` bit before appending font data, and an
ASan-validated parser-equivalent walk verifies font skipping, DWORD alignment,
all serialized main-menu controls, and the exact canonical `FONT 8, "MS Sans
Serif"` declaration. The generator aligns the first `DLGITEMTEMPLATE` after
each variable-length font field; all five selected canonical frontend records
now pass normal and ASan parser-equivalent walks. The normal
440-unit interactive M00 host build and its two 120-frame cycles still pass.
This is not a hardware HUD or menu claim, and the frozen A3.2 VPK is unchanged.

The next original bridge, `RenegadeDialogMgrClass`, now compiles with that WWUI
frontier on host and under the Vita ARM compiler. Its Vita single-player
selection retains the original Main Menu, Start SP, options, difficulty, load,
and quit factories; unsupported WOL/LAN factories remain null rather than
being replaced. The manager's `Goto_Location` and command routes retain only
the providers available to this initial single-player path. Canonical dialog
resources are present; the separate original string-table resource boundary
and full DialogBase/control link closure remain next. This is compilation
evidence only, not a menu-runtime or hardware claim.
The isolated canonical dialog-resource contract also passed AddressSanitizer
with leak detection enabled.
`bash tools/validate_a4_dialog_resources.sh` now deterministically regenerates
those templates, runs the host contract, and ARM-compiles the provider as a
32-bit Vita EABI object without repackaging the frozen candidate.

The next authentic frontend translation unit, `MainMenuDialogClass`, now joins
that same bounded host/ARM probe. Its real single-player handlers still
enumerate practice maps and transition through original Start SP/difficulty
logic; only unavailable WOL/LAN routes are conditional. The Vita filesystem
boundary now supplies that original `FindFirstFile`/`FindNextFile` contract
from the read-only retail root with case-insensitive DOS `*`/`?` matching and
traversal rejection. Its 10-check normal and ASan contracts passed, and the
Dialog Manager, MainMenu, and enumeration source passed Vita ARM syntax
validation. This remains compile/logic evidence only: no menu code is linked
into the frozen A3.2-dev1 VPK.

The original Start-SP implementation was also traced, not recreated: its
tutorial command calls `cGod::Reset_Inventory`, `CampaignManager`, then
`GameInitMgrClass::Initialize_SP` and `Start_Game("M00_Tutorial.mix")`.
Its shared `dialogtests.cpp` now has an explicit Vita single-player
compilation boundary: the released Start-SP, Difficulty, and Quit bodies are
selected while unrelated WOL/LAN/GameSpy implementations (whose first missing
declaration is `gamechannel` → `WWOnline\RefPtr.h`) remain excluded. The
resulting 13-unit DialogMgr/MainMenu/Start-SP/Difficulty/Quit probe compiles
normally, under ASan/UBSan flags, and under the Vita ARM compiler; the
retail-root enumeration contract remains 10/10 normal + ASan. This is still
compile-path evidence, not a linked/menu-runtime or hardware claim. The A3.2
candidate hashes still match every entry in its 17-file manifest.

The original `LoadSPGameMenuClass` now joins the same bounded frontend probe.
It retains its released saved-game and map-list construction, ranking, delete,
and genuine `Start_Game` routes. The Vita file-enumeration boundary records
directory attributes and last-write `FILETIME` values while resolving only
within the approved retail/user roots. A small pointer-token bridge keeps the
original 32-bit list-control payload contract safe on LP64 host validation
without changing Vita's ILP32 representation. The expanded 16-object probe
compiled normally, under ASan/UBSan flags, and under the Vita ARM compiler;
file enumeration passed 11/11 and pointer tokens 5/5 in both normal and
sanitizer runs. This remains a compile/logic boundary: Load-SP is not linked
into, nor does it modify, the frozen A3.2-dev1 VPK.

The original `ListCtrlClass` and its embedded `ScrollBarCtrlClass`, required by
that released Load-SP dialog, now also join the probe. Its verified
compatibility surface is deliberately narrow:
the original `LVS_NOCOLUMNHEADER` style bit, page/home/end key values, and
UTF-16 `CompareStringW` three-way sort result. Three VC6 loop-scope uses are
an explicit staged portability patch, not a behavior rewrite. The 19-source
frontend probe compiles normally, under ASan/UBSan, and under the Vita ARM
compiler; its focused sort contract passes 5/5 alongside enumeration 11/11
and pointer-token 5/5. The frozen candidate VPK/ELF hashes remain exactly
`d5b1df3a…e4627` / `69a75b50…5a00` after this host-only work.

The frontier now reaches actual menu construction rather than only parsing:
the original `DialogBaseClass`, `DialogTextClass`, `ButtonCtrlClass`, and
flat-menu `MenuEntryCtrlClass` compile with the canonical Main Menu and
Load-SP dialog records. Their serialized style semantics remain original
(`WS_*`, `BS_*`, `SS_*`, and `ES_*` values); six DialogBase and one ButtonCtrl
VC6 loop-scope uses are staged mechanical portability fixes. The 23-source
probe passes normal, ASan/UBSan, and Vita ARM compilation. Its focused
contracts now total 23 checks: UTF-16 sort/integer conversion 7/7, file
enumeration 11/11, and pointer tokens 5/5. This establishes the next genuine
boundary precisely: full original control/link closure and device lifecycle,
not a replacement menu. The A3.2-dev1 VPK remains unchanged.

Preflight provenance (2026-08-15): upstream is pristine at
`3e00c3a1b97381bb28be89a35b856375e0629a08`; deterministic source inventory is
423 original translation units and 97 applied patches. The historical un-applied
WOL NAT experiment is retained but excluded from that inventory. The baseline
host harness passed A2.1 10/10, A2.2 14/14, A3.0 45/45, A3.1 two-cycle ASan,
targeted UBSan, capture 14/14, and the new controller-axis 9/9 check. Persistent
native-ext4 ccache is present (1.5 GiB; 4,361 / 5,648 cacheable-call hits at the
time of this record).

The durable program objective is **A4.0 — First Playable Campaign Slice**. It
remains active after the A3.2 hardware gate; no A4.0 gameplay implementation
will merge onto an unvalidated A3.2 foundation.

The control frontier now compiles 52/52 selected original/frontend and
single-player lifecycle units in normal host, ASan/UBSan, and Vita ARM builds. It covers the original edit,
combo/dropdown, slider, tab, tree, map, viewer, input, shortcut, merchandise,
progress, health-bar, child, menu-entry, tooltip, and transition controls in
addition to DialogMgr, MainMenu, and Load-SP. Four focused contracts pass:
ListCtrl 10/10, retail-root enumeration 11/11, pointer tokens 5/5, and canonical
dialog resources. A deliberate Vita unresolved-symbol audit found 418 unique
frontend references, with 302 absent from the frozen A3.2 ELF. Adding the
original Render2D, StyleMgr, campaign, GameMode, GameInitMgr, savegame, and
offline Bink boundary owners reduces the remaining frozen-ELF link gap to 91.
The next closure is real renderer/audio/network/resource ownership, not a
substitute menu.
This precisely defines the next authentic link boundary; it is not a
menu-runtime claim. The frozen A3.2-dev1 VPK remains unchanged. A small staged
WWMath patch also removes the VitaSDK `__fastcall` macro-redefinition warning
while retaining the original non-MSVC default-calling-convention intent.

The unchanged 440-unit original interactive runtime was rebuilt after these
boundaries and passed two in-process retail M00 cycles: each completed 120
frames, retained original session/player/camera ownership, submitted its first
frame with 205 meshes / 12,426 vertices / 8,661 triangles and zero
rejected/unsupported submissions, then tore down cleanly. This proves the
frontend boundary did not regress the existing M00 runtime; it does not enable
or claim a device menu yet.

The subsequent A4 source/link closure now selects 495 original and boundary
translation units into one host runtime. Normal, AddressSanitizer, and
UndefinedBehaviorSanitizer builds each linked, then completed two retail M00
cycles of 120 frames with the same 205 meshes / 12,426 vertices / 8,661
triangles first-frame checkpoint and zero rejected/unsupported submissions.
The same 495-unit selection now compiles and links to a Vita ARMv7 ELF against
the production VitaGL, vitaShaRK, FreeType, and platform-stub library closure
(`19925dc85bde73f645100ca61883e84442bf1f86094f18c84b143b928cd6ed9a`).
`CombatGameModeClass`, original `GameMode`, campaign, dialog, and lifecycle
owners are therefore source- and ARM-link-closed. The host still registers a
deliberately narrow M00 harness rather than executing the full
`CombatGameModeClass` virtual/menu graph: its remaining multiplayer
presentation and desktop service owners are not yet portable. This is source
closure and regression evidence only, not a campaign/menu or hardware claim.
It does not modify the frozen A3.2-dev1 candidate.

The direct route now uses original `GameInitMgrClass::Initialize_SP` to create
the single-player data/session owner and `GameInitMgrClass::Shutdown` for its
matching cleanup, rather than manually duplicating that ownership. It does not
call original `Start_Game`/`End_Game`: those functions require the complete
registered Menu/Combat mode graph, which this direct harness intentionally
does not fabricate. Normal, ASan/LeakSanitizer, and UBSan runs each reached
both `original_gameinit_sp_initialized=true` checkpoints and completed two
120-frame M00 cycles; the new ARM ELF above contains the same source boundary.

The bounded lifecycle now executes the authentic `RenegadeDialogMgrClass` and
`MainMenuDialogClass` before the existing direct M00 route: original
`MainMenuTransitionClass` ran three update/render frames with nine original
controls, then shut down cleanly. GDB exposed that the first six transition
controls had been serialized as ID 0 because `chat.rc` aliases from
`dialogresource.h` were not resolved. The deterministic generator now resolves
those source-header expressions; its contract checks the exact IDs
`11000, 11029, 11030, 1563, 11003, 11018`. Normal, ASan, and UBSan two-cycle
M00 validation and the 495-action VitaSDK closure pass. The original
`MenuGameModeClass2` now registers before the original
`Goto_Location(LOC_MAIN_MENU)` call, which itself activates the mode; the
original `GameModeManager` then dispatches three `Think` frames before safe
deactivation and removal around that real dialog lifecycle. Its
single-player staging patch excludes only the unused WOL include, retains
original `gamemenu.cpp` ownership of `g_is_loading`, and uses the existing
silent WWAudio boundary only where original menu code already accepts a null
sound effect. This is original menu lifecycle evidence only; it neither
enables nor replaces the frozen A3.2 device route.

The original campaign catalog is now exercised through the same retail
FileFactory/MIX chain before frontend construction. `CampaignManager::Init`
loads 36 `campaign.ini` flow entries in each of two in-process M00 cycles, and
its matching `Shutdown` clears the flow table before the next cycle. The
catalog contract passed normal and ASan/LeakSanitizer runs, and the current
unpackaged 495-action ARM closure is ELF32 ARM hard-float with SHA-256
`bb58ea315062b70593ade55425fe8fdc00fe72b52d11c2aa7e251ca16582d5e6`.
This proves original campaign content discovery and lifecycle only;
`CampaignManager::Start_Campaign` remains correctly withheld until the real
Combat mode graph can own its `GameInitMgr::Start_Game` transition.

The direct original M00 lifecycle now also retains `PathMgrClass` in the exact
original application position: initialize after `WWMath`, release after
`WW3DAssetManager`. A new canonical host run found that this ownership was
previously omitted, leaving one `PathSolveClass` (80,256 bytes including its
heap) after a two-cycle run. The focused M00 ASan/LeakSanitizer rerun is now
clean and ends PASS; the matching ARM runtime links the same calls. This is a
lifecycle correction, not physical-Vita evidence. Full canonical revalidation
passes at `logs/a30-20260816-122251-host-runtime.log` before the next hardware
package.
# Latest dev113 return

Build/identity PASS; bounded Vita3K testing completed and emulator closed at
user request. Fresh M00 starts and pause/resume returns to gameplay, but EVA UI
is blank and checkpoint player-identity restoration fails cleanly. HUD/render
defects remain. See `DEV113_OVERNIGHT_RETURN.md`; demo is not release-ready.

# Campaign beta readiness · 2027-01-02

[Dev560](../DEV560_MATCH_LOADING.md) adds 23 native TT event handlers and isolates two LAN stalls. Neither the 84 host match rounds nor two LAN hardware sessions extend campaign coverage. Keep the dev559 campaign figures and their remaining performance and content checks.

[Dev559](../DEV559_CAMPAIGN_LOADING.md) reached 30.12 FPS on the PS TV lift and 31.31 FPS on Vita M11, taking the median of three starts with the frame profiler off. Frame pacing still fails on both. The PS TV rejoined a Vita host with eight bots after a map rotation. The two console host directions passed on separate builds.

[Dev558](../DEV558_LAN_AND_ACTIVITY.md) passed one host direction for the LAN rejoin. The M09 lift on PS TV measured 74.71 ms at p95 and 81.47 ms at p99. The M11 control room on Vita measured 41.50 and 44.31 ms respectively. The campaign frame-time gate remains open. These are single checkpoint runs with the frame profiler on.

[Dev557](../DEV557_BOT_DRIVERS.md) confirmed bot vehicle fire on both teams in Practice and LAN. Field rotated to Walls on PS TV and Vita, but rejoining after the next map change failed. At eight extras, the median of the 15 measured p95 windows was 36.28 ms on the Vita and 43.35 ms on PS TV. Both exceed the 33.33 ms target. Rejoining, traffic, pacing and the remaining campaign requirements are still open.

[Dev556](../DEV556_MATCHES_AND_PATHS.md) passed the host two-round matrix on 14 maps from both sides. **Keep the multiplayer gate open.** A live Practice match exposed the Nod guard and vehicle traffic problems. Replays showed zero shots from 60 bot driver and vehicle pairs. Add positive checks for individual loadout changes and firing on both sides, safe passage around a working harvester and a guard reaching the perimeter. Both devices still missed the frame-time target at 24 extras. Of 2,090 unique TT script names, 1,996 lack a native factory. Campaign progression, rendering, audio, long play and the cross-platform LAN grid still need their own evidence.

[Dev555](../DEV555_SHARED_BOTS.md) verified 24 extra players on both consoles in Multiplayer Practice and a two-device LAN match on Field that rotated to Walls. Practice passed all 12 host rounds but averaged 22–23 FPS on hardware in play. Three of 168 host simulation rounds on the full map set missed a repair deadline. The multiplayer gate remains open.

[Dev553](../DEV553_LAN_BOTS.md) ran Field on a PS TV host and Vita client with four extra bots and then 24. Both displayed the full GDI victory screen. The 26-player match ended cleanly on both consoles. The host missed the frame budget with timed captures enabled. Practice needs physical verification. [Campaign co-op](../DEV553_COOP_REVIEW.md) is still under review.

[Dev552](../DEV552_LAN_GAMEPLAY.md) confirmed the Field door opening on the handheld, a PS TV crossing on Field and Walls, and an uncropped Nod result screen on both. Both consoles hosted and the PS TV rejoined. Verify a handheld walkthrough and physical attack audio. [Dev550](../DEV550_LAN_JOIN.md) had one TT 4.8 PC join. No full pairing has passed.

[Dev548](../DEV548_MESH_BOUNDS.md) still misses the frame budget in the
M09 lift on PSTV and in M11 on the handheld. Keep grouping disabled.
In LAN mode, require both host directions between the consoles and
both directions between each console and an unmodified retail PC.
On each pairing, check discovery, unique editable names, joining a
running game, replicated movement and scoring, round change, return to
the browser and rejoining. Record any community-patched PC results
separately.

## Proposed admission criteria

**Still alpha.** A candidate needs a pass on every campaign row below
on the same release configuration. Keep the receipts for Vita and
PSTV separate. For a whole-game beta, Practice and multiplayer also
need to pass. The [dev545 comparison](../DEV545_CAMPAIGN_PERFORMANCE.md)
uses developer checkpoints and cannot certify progression.

| Requirement | Evidence needed for a pass | Current gap |
| --- | --- | --- |
| Retail content | Every required objective, branch, failure, event, conversation, cinematic, effect and asset maps to retail behavior. Resolve discrepancies with matching evidence. | [Script](SCRIPT_BINDING_CLOSURE.md), [asset](ASSET_CLOSURE.md) and [dialogue](TEXT_AND_CONVERSATION_CLOSURE.md) questions remain. |
| Play through | Start at the normal menus, complete the tutorial and play M13 through M11 on each device with no grants, jumps or forced wins. Record objectives, difficulty, transitions, ending and credits. Retest alternate difficulties and branches. | No complete unassisted run on one candidate. |
| Save and recovery | Exercise manual, quick and automatic saves, reload after death and transition, upgrade from the public build and recover from failed writes. Zero lost progress, reproducible crashes, corruption or forced restarts. | Older player saves, late evacuations and repeated transitions need device tests. |
| Frame pacing | Aim for 60 FPS. Require p95 at most 33.33 ms and p99 at most 50 ms on each fixed gameplay route in three repeated passes. Explain every interval over 100 ms and fix repeatable stalls. Count actual game frames, report loads and movies separately. | M09 and M11 exceed the frame budget. Stationary samples cannot certify combat. |
| Presentation and controls | Inspect matching captures and listen on-device. Check original detail, lighting, captions, music, speech and sound under load. Check prompts, both stick directions, inversion, menus, touch, physical controller, text entry and supported language assets. | The controls and audio still need ordinary human play on both models. |
| Lifecycle and memory | Complete a two-hour session on each device with at least ten load or restart cycles, suspend and resume in play and menus, then Quit to LiveArea. No progressive loss of available memory, lost input, persistent audio breakup or unhandled allocation failure. | Short level tests do not establish stability over repeated visits. |
| Delivery | Green build and repository checks, a matching symbol archive, clean install and upgrade, missing-data guidance, working shaders on a fresh setup and only redistributable files in the player VPK. | Dev545 enables developer checkpoints. Dev541 remains the public alpha. |
| Practice and multiplayer | Verify bots, teams, purchases, chat, replication, joins, content loading, round changes and reconnects on controlled peers. Document optional provider support separately. | Practice and both LAN host directions passed short tests across builds. Repeat on one candidate, test both unmodified PC pairings and verify sustained play. |

Use the same route, camera, difficulty and content for frame comparisons.
Before reducing detail, compare a cold start with the second visit,
the first 120 frames and a later combat window. Keep a longer load if
it eliminates work during play without starving later scenes of memory.
Review each route independently. An easy corridor cannot offset missed
frames elsewhere.

## Prior player builds and campaign evidence

[Dev541](../DEV541_PLAYER.md) is the [public campaign alpha](../../docs/releases/A3.5-dev541.md). The handheld menu test and the PSTV M05 load and exit used the player executable. These checks add no mission completions. A full unassisted campaign on hardware, longer restart tests and late-mission performance remain open.

[Dev540](../DEV540_TEXTURES_AUDIO_AND_WEATHER.md) reached the ship lift in M04 and the first key in M09 on the handheld. These partial tests measured performance. Four of twelve mission recordings have passed review. The three short [gameplay clips](https://thegh0stship.github.io/RenegadeVita/#footage) come from earlier runs.

**Alpha.** [Dev520](../DEV520_DIALOGUE_AND_VISIBILITY.md) confirmed second dialogue choices in M05 and M08, the shared M06 objective and camera inversion in controlled PSTV sessions. Check the spoken lines and visible prompts during ordinary play. The M11 movement sample still averaged 25.98 FPS. A complete unassisted campaign on hardware remains open.

With assistance, five of twelve host runs starting in M03, M05, M07 or M09 reached the end of M11. Without assistance, 24 of 27 automated attempts ended in player death and three ended in mission failure. The sanitizer repeat matched every stopping point. These automated routes cannot establish how far a player can get.

[Dev519](../DEV519_LOOK_AND_OBJECTIVES.md) passed nine M03–M11 host reloads and all six paired M06 interaction tests. On PSTV an M06 save loaded and the game exited cleanly after 277 frames. The panel checks followed on dev520.

[Dev518](../DEV518_CAMPAIGN_AND_SHADERS.md) passed all nine M03–M11 fresh-process host reloads. The 27 unassisted automated attempts ended in 23 player deaths, three mission failures and one timeout. On PSTV the M11 checkpoint exited cleanly after 240 frames. Dev517 reached an M03 checkpoint on PSTV. M08 prisoner survival, M10 gate speech and a continuous unassisted playthrough still need player evidence. [Report an issue on a public build](https://github.com/TheGh0stShip/RenegadeVita/issues/new?template=physical-test-report.yml).

[Dev516](../DEV516_DENSE_GRID.md) reduces collision query work in crowded areas. Across 12 paired host trials per map, median simulation CPU time fell 19.38% on M11, 3.92% on M03 and 2.02% on M10. The 12-mission assisted run and 27 unsuccessful unassisted attempts matched dev515. In matched PSTV tests, M11 movement slowed from 32.70 to 31.07 FPS and M03 late opening intervals rose from 13 to 37 of 119. Unassisted handheld completion remains open. The [M10 menu check](../DEV515_PETRA_AND_SOUND.md#m10-resume) confirmed gameplay resumed on dev515 with default and diagnostic logging.

[Dev515](../DEV515_PETRA_AND_SOUND.md) restores the three M08 Petra Canyon sequences and preserves ambiguous empty inventory slots in new saves. The new reader passed all 11 strict checks. The previous reader missed six on the same files. Six older saves still differed. The host cleared all 12 missions with protection, grants and 45,341 restored points. M03–M11 passed all nine baseline reloads. All 27 separate M03–M11 attempts without assistance ended short of victory, matching the earlier source. PSTV loaded the M08 mid-flight save through the normal menu. Four of five PSTV launches exited cleanly. A longer profiled M11 walk ended in a fall and a guarded stop. M03 and M11 recorded 37 late opening intervals out of 238 again. The short M11 walk slowed to 28.41 FPS. Unassisted hardware completion remains open.

[Dev514](../DEV514_PETRA_AND_AIRSTRIP.md) restores M08 helicopter movement and both M10 airstrip briefings, corrects objective 1010 and airstrip power, and trims material lighting work. The assisted host run won all 12 missions in one attempt with 11 handoffs and 48,508 points restored. Protection, equipment and key grants were active. The host skipped movie playback. All nine baseline reloads passed. Five extra assisted snapshots failed strict inventory checks. On PSTV the helicopter changed patrols from a prepared M08 save and the game exited cleanly. In M10 the original EVA menu selected 1003 and 1010 from a controlled save. That trial stopped after the audio resumed, before gameplay Resume was confirmed. Both sessions were restored. Unassisted hardware completion remains open.

[Dev513](../DEV513_EVA_AUDIO_AND_RENDERING.md) keeps mission sounds paused when quitting through EVA and shortens vertex layout comparisons. The original host mixer resumed the same voice during ordinary play and left no active sample after teardown. All nine M03–M11 reload checks passed. M07 reached pending 703 on PSTV from an assisted checkpoint. All 140 M07 and 133 M11 primary sounds stayed paused on Quit. M11 recorded a silent block before Quit and 21 late intervals out of 119. The first M08 trial stopped before pause and was restored.

[Dev512](../DEV512_ANIMATION_AND_EVACUATION.md) restored Gunner’s facial animation on the M05 Town Square route and removed nine false boarding events from M07 replays. The assisted 33 ms host run completed M03–M11 with 32,264 restored points and two teleports. The 16 and 50 ms attempts both failed in M07. Four dev512 PSTV sessions exited cleanly. M07 reached pending objective 703 and logged two silent blocks by exit. Across three matched openings, late intervals fell from 34 to 25 of 357. M03 improved from 25 to 11, M11 rose from 9 to 13 and M08 from zero to one. Unassisted hardware progression remains open.

[Dev511](../DEV511_WEATHER_AND_RENDERING.md) recorded 34 late intervals out of 595 across five matched PSTV openings, down from 46 on dev510 and 35 on dev508. M11 improved from 26 to 9, M03 worsened from 20 to 25 and both M04 runs initialized rain behind the loading picture. M08 recorded one silent block on exit. The player build completed 3,680 frames across 10 PSTV sessions with verified restoration. The port remains in alpha. Public downloads are unchanged.

[Dev510](../DEV510_LOADING.md) reduced median preparation time on PSTV from 951 to 600 ms at startup and from 934 to 600 ms on return. There were no silent mixer blocks. Late opening intervals rose from 36 to 46 of 595. Two intro frames dropped before M03. The player build completed 1,336 frames across five PSTV sessions with verified restoration. The port remains in alpha. Public downloads are unchanged.

[Dev509](../DEV509_FRAME_PACING.md) shortened the frame 16–17 interval on all five PSTV saves. M03 and M11 had more late intervals overall. The player build completed 1,345 frames across 5 PSTV sessions with verified restoration. The port remains in alpha. Public downloads are unchanged.

[Dev508](../DEV508_PLAYER.md) fixes stereo direction and restores 3D sound levels when the listener returns. The player build completed 6 PSTV sessions and 1,502 frames. The mixer substituted silence for 2 blocks. Nine unassisted automated host runs ended at zero health. The port remains in alpha and public downloads are unchanged.

[Dev507 console and campaign results](../DEV507_HARDWARE.md) cover 1,863 PSTV frames across six sessions. Both M04 repeats improved after the weather rollback. All 12 mixer startup snapshots recorded zero retries and zero silent buffers. An assisted 33 ms host run completed M03–M11 with eight inventory handoffs. The initial run stopped in M07. Normal progression and physical acceptance remain open. Public downloads are unchanged.

[Dev506 hardware results](../DEV506_HARDWARE.md) cover 2,082 complete gameplay frames across six missions on Vita and PSTV. PSTV verified the M11 score, rank 4, finale unlock and return to the main menu from a late checkpoint. Repeated M04 checks show a slower first frame. The M11 opening averaged 28.98 FPS. This internal alpha leaves public downloads unchanged.

[Dev505 hardware results](../DEV505_HARDWARE.md) cover 3,914 complete frames across M03–M11 on Vita and PSTV. Separate PSTV captures confirmed the M04, M07 and M11 markers. Eight timing sessions exited normally. M07 stopped under a foreground guard. M04 still hit 86.88 ms on its first frame and M11 averaged 28.19 FPS. This is an internal alpha. Public downloads are unchanged.

[Dev504 hardware results](../DEV504_HARDWARE.md) cover nine clean timing sessions and 3,280 complete frames on Vita and PSTV. The M09 opening stall did not recur in either repeat. M04 still had an 86 ms first frame and M11 averaged 29.2 FPS on default settings. This remains an internal alpha. Public downloads are unchanged.

[Dev503 hardware results](../DEV503_HARDWARE.md) cover eight clean checkpoint exits and 2,703 complete frames. The handheld ran M03. PSTV ran M04, M06, M09, M10 and M11. M09 still paused on frame five in both runs and M11 averaged below 30 FPS. The public downloads are unchanged.

[Dev502 on PSTV](../DEV502_CAMPAIGN_TIMING.md) · All nine M03–M11 checkpoint sessions reached EVA and quit cleanly. The recorder counted 3,199 complete renders. M11 showed sustained slow frames. M04 and M11 each recorded one silent mixer buffer during the mission session. These results leave continuous play and the escort outcomes open.

[Dev502](../DEV502_SCENE_LOADING.md) loaded M03 through M11 twice each on host. The 16 ms assisted replay failed in M06 and the 33 ms replay reached M11 before failing. M06 still fails the stricter animation check. Beta remains open.

[Dev502 on hardware](../DEV502_HARDWARE.md) · Both consoles ran M03 and quit through EVA. On PSTV, M10 restored the conversation and objective 1003, then completed a short movement test. M11 movement reached EVA with objective 8, but the opening scene ran below 30 FPS. These are checkpoint tests. Normal progression remains unverified.

[Dev501 hardware tests](../DEV501_HARDWARE.md) confirmed movement and an EVA exit on the M03 beach on both devices. PSTV also resumed M10 conversation M10CON064 and showed objective 1003 in EVA. The stationary M08 test reached 10,800 frames with 12.14 MB of video memory free. These are checkpoint tests. Beta readiness remains open.

[Dev501](../DEV501_CAMPAIGN_AUDIO_AND_RENDERING.md) completed all nine M03–M11 missions with assistance at a 33 ms step. At 16 ms Sydney died in M06. The assisted run cannot establish normal progression. The latest internal package enables diagnostics and is unsuitable for a public release.

## Earlier host checks

[The current host and ARM checks](../BETA_TEXTURES_AND_PLAYBACK.md) passed
M09 evacuation and reload, M06 and M08 bonus accounting, texture layout
comparisons and simulated movie playback. The 33 ms assisted M08 start
finished M11. The longer route still lost Sydney in M06 at 16 ms and in
M11 at 33 ms. Repeating the 33 ms M03 start completed all nine missions
with assistance and no skipped goals or teleports. None of the 18 independent unassisted starts across M03–M11
finished. Keep the campaign in alpha.

[Work after dev500](../BETA_CAMPAIGN_AND_ENGINE.md) protects priority dialogue, credits the final M08 objective, restores missing campaign notices and reduces temporary texture memory. The ARM link and host checks passed. Assisted runs still differ at escort objectives. The port remains in alpha and downloads are unchanged. Physical acceptance, normal play, performance and [retail-content coverage](../RETAIL_CONTENT_PARITY_CONTRACT.md) remain open.

[Dev500](../DEV500_ENGINE_AND_CAMPAIGN.md) passed the native build and focused engine checks. The 33 ms assisted route from M03 cleared M03–M10 and lost Sydney at M11 step 56. A separate 33 ms start in M07 completed all five remaining missions. At 16 ms the M03 start failed in M06 and the M07 start failed at step 17. All 18 unassisted starts ended before victory. Keep campaign readiness open.

[Dev498](../DEV498_CAMPAIGN_ESCORT.md) cleared M03–M11 in sequence with assistance at a 33 ms step. Both previously stalled M04 runs now reach the submarine and load M05. At 16 ms the sequence failed in M06 during Sydney’s escort. None of 18 separate unassisted attempts finished its mission. The host driver restored health and supplied equipment and keys in the successful run.

[Dev497 covered M03–M11 on the host](../DEV497_CAMPAIGN_OBJECTIVES.md).
At 16 ms the M03 travel test, seven separate handoffs and M11 finale
passed. At 33 ms the player died twice in M05 before the first contact.
These runs use assistance and separate starting states. Full traversal
and visual confirmation of the new markers remain open.

**Decision — remain in alpha.** A campaign beta should let a player install
the game, start a new profile, finish the campaign through normal play,
recover from failure and return to the menu with progress intact. Reserve
the whole-game beta label for a build that also supports the advertised
Practice and multiplayer experience. This is a proposed milestone within
the [program roadmap](../MILESTONE_ROADMAP.md). It leaves the
[retail parity contract](../RETAIL_CONTENT_PARITY_CONTRACT.md) in force.

The [adversarial review through dev480](../DEV480_ADVERSARIAL_REVIEW.md)
separates host-only save cases from normal hardware play. All 4,800
timed samples across ten M02 dam runs exceeded 33.33 ms.
[Dev484](../DEV484_OBJECTIVE_HUD.md) follows the scientist scene from
outside its trigger. Four host runs reached M03 from checkpoints. Two
longer runs from M13 exhausted their retries in M01 and M02. Neither
provides a complete playthrough. The [dev485 PSTV run](../DEV485_MOVIE_PLAYBACK.md)
continued from the M02 approach checkpoint into M03 with the full
briefing. [Dev486](../DEV486_LEVEL_HELP.md) repeated that route to check the HUD.

## What would change the decision

| December 28 evidence | What remains open |
| --- | --- |
| [Dev494](../DEV494_DAM_WALK.md) · On PSTV the M02 dam walk rose from 25.52 to 26.57 FPS. Only three of 21 seconds reached 30 FPS. From a later checkpoint, the game finished M02 and saved on the M03 beach. | Repeat the slowest leg, cover the M02 lift and front door, continue past the M03 beach and check the handheld. |
| [Dev493](../DEV493_WEATHER_PARTICLES.md) · Weather work fell 17.4% in one fixed PSTV view of the M02 dam. The game went from 23.68 to 24.30 FPS. | Repeat the fixed view and walk on handheld. |
| [Dev491](../DEV491_ANALOG_CONTROLS.md) · In M02 on PSTV, gentle strafing worked both ways. The diagonal changed from 12.36° to 45.25°. | Check stick drift and driving on both devices. |
| [Dev490](../DEV490_SOUND_LOADING.md) · The PSTV entered M03 with 99 files ready and marked 18 requests late through frame 600. The comparable dev489 counts were 79 and 26. | Verify the end of the fifth spoken line in a longer stereo recording. |
| [Dev489](../DEV489_PLAYER_BUILD.md) · PSTV passed the M02 to M03 transition, movement and Quit with development checkpoints off. The repeat began late in M02. | Check the lift route and play through M03 in one session. Repeat on handheld. |
| [Dev487](../DEV487_COMBAT_CAMERA.md) · PSTV captures in M02 and M03 show more scenery at the sides with the same vertical framing. | Check handheld framing, close walls, camera motion and visibility at the new edges. |
| [Dev486](../DEV486_LEVEL_HELP.md) · The M03 beach on PSTV was clear of M02’s completion message. | A separate PSTV run verified Quit on dev486. Repeat on handheld. |
| [Dev485](../DEV485_MOVIE_PLAYBACK.md) · PSTV finished M02, played the briefing and accepted movement in M03. | Check the lift route and repeat the transition on handheld. |
| [Dev484](../DEV484_OBJECTIVE_HUD.md) · On PSTV, all 11 M02 markers fit on screen and Select cycled back to the first. Four host checkpoint runs continued into M03. | Compare the wall view with retail and check the handheld HUD. |
| [Dev481](../DEV481_CINEMATIC_LOADING.md) · M02 on PSTV resolved 77 of 91 cinematic animation requests. Camera control returned before the rooftop move. | Check the two drops in play on both devices. |
| [Dev480](../DEV480_CAMERA_NORMALS.md) · At the M02 dam, PSTV fallback drawing fell from 3.498 to 3.341 ms per frame. Mean time inside the game loop rose from 41.90 to 42.22 ms. | Recover the remaining frame budget on both devices. |
| [Dev479](../DEV479_BATCH_COLORS.md) · At the M02 dam on PSTV, timed work averaged 41.90 ms with the default colour cache and 42.21 ms when mixed batches bypassed it. | Check the 3.5 ms fallback path, moving views and handheld frame pacing. |
| [Dev478](../DEV478_PROFILE_DELETION.md) · A refused delete preserved the row and bindings on the host. PSTV loaded the survivor and moved using its secondary binding. | Check Delete and its warning on both devices. Repeat the startup test on handheld. |
| [Dev477](../DEV477_CONTROL_RECOVERY.md) · PSTV fell back to the default controls, moved in M02 and stopped on release with the selected file missing. | Check the manual warning and failed writes on hardware. Repeat missing-profile startup on handheld. |
| [Dev476](../DEV476_INDEXED_RENDER.md) · At the M02 dam on PSTV, timed work averaged 41.11 ms with the original draw and 40.68 ms with sequential batches. | Measure mesh setup and batches that still copy individual vertices. Repeat with a moving camera and on handheld. |
| [Dev475](../DEV475_CONTROL_PROFILES.md) · The host preserved control selection through deletion and restart. PSTV kept the existing default settings through M02 and exit. | Check custom profile deletion and interrupted writes on both devices. |
| [Dev474](../DEV474_WEATHER_RENDER.md) · At the dam on PSTV, timed work averaged 41.27 ms with the original draw and 41.25 ms with camera reuse. | [Dev476](../DEV476_INDEXED_RENDER.md) separated direct array costs. Check moving views and handheld frame pacing. |
| [Dev473](../DEV473_SAVE_ORDER.md) · A delayed quicksave no longer undoes the manual slot choice in the host tests. | Confirm the slow-write case on both devices. Test an interrupted preference write. |
| [Dev472](../DEV472_LOAD_GAME.md) · Two refused loads preserved M02 on PSTV. From the death screen in M03, both refusals were followed by a successful M02 load. | Check visible warnings, the mission-failure dialog and handheld recovery. Later level damage remains possible. |
| [Dev470](../DEV470_SKIN_COLORS.md) · Both PSTV runs at the dam missed the frame budget in all 480 frames. The renderer change stays opt-in. | Reduce actual rendering time, check moving characters and verify on handheld. |
| [Dev469](../DEV469_SAVE_RECOVERY_AND_M02.md) · PSTV loaded a protected M02 slot, then blocked overwrite and deletion in Save Game. | Repeat on handheld and test recovery on a full card. M02 still needs a full playthrough. |
| [Dev468](../DEV468_MANUAL_QUICKSAVE.md) · PSTV kept a manual save in A when the next quicksave wrote B. The first 120 frames at the M02 dam averaged 25.6 FPS. | Cold-load both results, repeat on handheld and investigate the 42.9 ms p95 before beta. |
| [Dev467](../DEV467_EVA_OBJECTIVES.md) · M02 opened on 203 on PSTV. Down and Up selected 202 and 203 with matching descriptions. | Inspect long lists and attached map markers on both displays. Complete M02 from New Game. |
| [Dev466](../DEV466_QUICKSAVE_FEEDBACK.md) · The PSTV campaign window accepted a quicksave refusal before the M03 death popup. Host tests preserved existing mission help. | Check legibility, line expiry, normal saving alongside hints and handheld behavior. |
| [Dev465](../DEV465_NATIVE_DISPLAY.md) · M03 restarted on PSTV. The native text display ran and EVA listed two objectives. The host discarded an unsent autosave across Restart. | Inspect actual text, test card delays across Restart and repeat on handheld. |
| [Dev464](../DEV464_AUTOSAVE_WARNING.md) · PSTV retained the previous autosave on a refused write. The campaign window accepted the warning once after loading. | Check readability and repeated saves in active play on both devices. |
| [Dev463](../DEV463_SAVE_RECOVERY.md) · PSTV recovered the older M03 file into a new manual slot and loaded it with the original position and control. | Check both devices through suspend, interruption, recovery and another successful save. |
| [Dev462](../DEV462_NATIVE_AUTOSAVE.md) · PSTV wrote the M03 autosave in the background, then loaded it in a new process with frame-zero control. | Check visible presentation, active-play frame times and the same handoff on the handheld. |
| [Dev461 follow-up](../DEV461_CAMPAIGN_CONTINUITY.md) · Selected host checkpoints carried four ranks into M04. PSTV cold-loaded M03 with both pending objectives. The assisted host run saved all 12 ranks with two retries and no teleports. | All four fresh unassisted attempts stopped before M03. Verify the third prisoner at 101194, a genuine M05 handoff and a full campaign on one player build. |
| [Dev461](../DEV461_RANK_RECOVERY_AND_M02.md) · Two new 33 ms host histories completed objective 203 and repeated it at three reload intervals each. On PSTV, choosing No after two failed writes preserved the original rank through a cold launch. | Prove normal play through M03, resolve the M03 comparison and check the handheld. |
| [Dev460](../DEV460_ZONE_AND_RANK_RETRY.md) · PSTV retried a failed rank write and kept M02 rank 2 and M13 rank 3 after a cold launch. Eight saved-start runs confirmed both M02 zones. | Establish the objective 203 event on fresh profiles, compare the M03 reload with retail and verify handheld recovery. |
| [Dev459](../DEV459_PROFILE_RECOVERY.md) · PSTV retained M02 rank 2 and M13 rank 3 after removing the temporary starting save and restarting the game. The assisted host campaign saved all 12 ranks. | None of four fresh unassisted profiles completed M02. Check objective 203, handheld saves and physical storage failures. |
| [Dev458](../DEV458_SAVE_IDENTITY.md) · PSTV loaded M07 from slot 03 after the player died in M03 from slot 02. All three private host profiles earned the correct M02 rank. | Repeat on handheld and verify the M03 inventory against retail. |
| [Dev457](../DEV457_RESTART.md) · PSTV restarted M03 after death and showed primary 1000 pending in EVA. Four fresh profiles reached M02. The host verified a saved progression through objective 203 with both prior ranks. | Two reached 405117. None finished M02. Complete the campaign and verify handheld recovery. |
| [Dev456](../DEV456_LOAD_REQUEST.md) · The host verified one request per Cross. PSTV restarted M07 from the original map and separately reloaded a save after failure. | Three M03 saves failed at all three cold reload intervals. Compare with retail. |
| [Dev455](../DEV455_LOAD_RECOVERY.md) · PSTV cancelled Load Game after M03 death and M07 failure. A follow-up reloaded the same M07 save in the original process. | The handoffs from M01 to M02 and M02 to M03 used separate starting saves. |
| [Dev454](../DEV454_DEATH_RECOVERY.md) rejected an M03 quicksave during death on PSTV before dialog 196 opened. No save changed. A host run won M02 from an older dam checkpoint and entered M03 with rank 3. | No fresh profile finished M02 in this series. |
| [Dev453](../DEV453_RECOVERY.md) rejected saves during death on the host. PSTV reloaded a quicksave at 45 health on dev453 and recovered from death on dev452. Three host continuations completed 203 with prior ranks intact. | All nine runs from the later saves ended before 400192. |
| [Dev452](../DEV452_SAVE_VALIDATION.md) passed combined save interruption and script event checks on all 12 host maps. PSTV saved M03 to slot 02, preserved slot 01 and reloaded slot 02. | One inventory value differed. Retail and handheld comparisons remain open. |
| [Dev451 save menu](../DEV451_SAVE_MENU.md) passed delayed-writer and read-error tests on the host. PSTV created and cold-loaded a manual M02 save with both keys and all 23 objectives. | Handheld saves and physical storage failures remain open. |
| [M02 on dev450](M02_READINESS.md) restored control after the scientist sequence on PSTV. Both 16 and 33 ms host continuations reached [M03 goal 20](M03_READINESS.md). | Both attempts ended with player death. Repeat the full campaign from a fresh profile. |
| [Dev450 recovery](../DEV450_SAVE_RECOVERY.md) restored all 12 early campaign saves in fresh host processes and preserved each original hash and partial file. PSTV restored and loaded a missing M03 slot. | Verify interrupted writes on handheld, including storage exhaustion and the visible outcome. |
| [Dev450 assisted host campaign](CLAUDE_INTEGRATION_REVIEW.md) completed 12 missions, 11 handoffs and 12 saved ranks with no retries. | The pilot restored 49,035 points and skipped the finale movie. Two [fresh unassisted profiles](M01_READINESS.md) stopped in M02 and an uneven one stopped in M01. |
| [Dev449 PSTV](M03_READINESS.md) restored pending 1000 and 1001 together on a cold launch and preserved them in the next quicksave. | Verify later script callbacks, presentation and the rest of M03 in ordinary play. |
| [Dev449 M03](M03_READINESS.md) restored the beach autosave on PSTV. A native save confirmed primary 1000 and EVA then selected secondary 1001. The host separately verified primary 1000 at all three steps. | Observe dialogue and labels and finish M03 under ordinary controls. |
| [Dev449 fresh profiles](M01_READINESS.md) cleared M13 three times. Two passed M01, and one reached goal 36 in M02. | The 33 ms profile stopped at the first M01 goal. No fresh profile cleared M02. |
| [Dev448 PSTV](M02_READINESS.md) won from a late M02 save, wrote rank 2, finished the movie and restored control in M03. The host independently reached the M03 beach from a dam save. | Finish M02 from its start on hardware. Check the movie, subtitles, audio and [M03 progress](M03_READINESS.md) beyond the host stop at goal 15. |
| [Dev449 host](M02_READINESS.md) restored six previously rejected PSTV save cases. Three short replays retained every field of both active path actions. | Verify sustained campaign recovery on both devices, including the slow save observed on PSTV. |
| [Dev447 PSTV](M02_READINESS.md) matched Triangle to the original vehicle exit, resumed from EVA and recorded movement on foot. Six host reloads distinguished the two sides of the exit. | Verify sustained movement and the rest of the road under ordinary controls. Handheld operation and camera presentation remain open. |
| [Dev447 PSTV](../DEV447_QUICKSAVE_ROTATION.md) loaded a native M02 save, wrote B during a configuration failure, and preserved B when the next process wrote A. | Verify the notice and recovery on handheld. Media removal and a full card remain untested. |
| [Dev446 M02](M02_READINESS.md) retained vehicle occupancy on six host reloads. PSTV loaded one of those files and recorded control, movement input and a clean exit. | Check the approach to zone 400990. All eight unassisted campaign attempts lost the vehicle before reaching it. |
| [Dev446 PSTV](M01_READINESS.md) activated primary 106 from an existing beach save. Both EVA shortcuts selected the requested tabs, Circle resumed twice and movement continued. | Check the actual picture, speech, controller and handheld touch panel. The new drag correction has simulated input coverage only. |
| The [dev447 host repeat](M01_READINESS.md) won M13 and M01 with ordinary restarts at 16, 33 and 50 ms. Both ranks reloaded before M02 movement. | Outcomes diverge after restarts. All three M02 runs exhausted retries on the [road to the dam](M02_READINESS.md). |
| The [assisted host campaigns](CLAUDE_INTEGRATION_REVIEW.md#continuous-host-campaigns) at 16, 33 and 50 ms each recorded 12 wins, 11 handoffs and 12 saved ranks. Only 16 ms needed teleports or a skipped goal. | Complete the campaign unaided on one physical player build. The pilot restarted M11 once at 16 ms and M07 three times at 50 ms. All runs restored health and armour and skipped the finale movie. |
| [Dev445 PSTV](M11_READINESS.md) finished from a late assisted save, persisted rank 4 and the finale unlock, reached the end of the movie and returned to the menu. | Play the entire finale unaided. Check six dropped frames, subtitle availability, picture and audible output against retail. |
| [Claude integration](CLAUDE_INTEGRATION_REVIEW.md) recovered four archived tutorial checkpoints on the host. Four fresh host runs completed 112 goals without assistance. PSTV dev443 resumed the fourth save and activated the final objective. | Verify ladder movement, player controls, spoken lessons and the full ending on hardware. |
| [M02](M02_READINESS.md) earned both keys in three assisted host runs and reboarded the rooftop lift after a same-floor exit. A mid-cinematic save continued into M03 at two speeds. | Verify the dam, scientist sequence, lift, camera, audio and transition under ordinary player control. |
| [M07](M07_READINESS.md) completed three matched evacuation checkpoints after a route order change. | Other campaign attempts still lost the escort or both sites. Check normal play through the entire evacuation. |
| [M08](M08_READINESS.md) returned control on dev445 PSTV using the exact save rejected on dev444. A separate late dev444 sample measured one 524,300-byte depth attachment. | Reach the yard from spawn and complete M08 unaided. Check memory across longer moving restarts on the handheld. |
| The pending quicksave guard passed real writer tests including a held write, timeout, release and alternative slot. | Visually verify the notice and recovery on slow media. |

No single build has passed the campaign from a fresh profile through
the final movie and return to the menu under ordinary controls. Earlier
zero-retry pilots died before the M01 terminal at all three speeds.
With ordinary restarts, two dev446 profiles and all three dev447
profiles reached M02. None of those fresh runs cleared it. Standalone unassisted M08
also ended in death.
These results identify where to repeat tests without assuming a game defect.

The dev439 PSTV storage test created only an empty directory at the absent
slot A temporary path. Serialization reached write-complete, then the
background worker reported success=0. Gameplay continued and Quit succeeded.
No slot or rotation preference appeared. Both original saves and three
configuration files were unchanged.

In a separate process, one normal quicksave wrote slot A successfully and
advanced the preference to B. A third process selected that file through
Load Game and restored player, camera and control. All sessions quit
cleanly. The two generated files were backed up, hash-checked and removed,
returning the title data to its original state. This covers asynchronous
commit failure and retry. It does not establish full-volume or removed-media
behavior, and HUD feedback was not visually checked.

Dev440 bounds the background log flush wait to five seconds by default.
Timeouts retain the queue and do not trigger direct I/O while the writer
is live. Terminal failure is never reported as async success. Direct
fallback file operations still use the original blocking APIs. The opt-in
frontend probe is intended to measure the handheld polling gap.

The dev440 probe measured controller/front/rear reads of 17/645584/76
microseconds during a 650 ms injected Start, with successful sample counts
and no Start bit before touch. Normal front baselines were 21–28 microseconds.
Circle later produced 266573 microseconds at front touch during a 275 ms
press, and opened no Quit dialog. This locates elapsed time inside the
front-touch call and supports the historical shared-lock explanation.
It does not independently identify mutex ownership.

The handheld title was stopped after save-inactivity checks. The temporary
profile flag was removed and all three saves and nine configurations were
unchanged. PSTV dev440 separately restored M01, ran 503 frames and quit
cleanly. Its final log was stable after exit. These runs do not prove
ordinary handheld physical-input behavior or blocked-log media recovery.

Dev438 completed an application round trip on PSTV while EVA was paused.
The same process returned, application resumes increased from zero to one
and frames advanced. System resumes remained zero. EVA exit and Quit
completed cleanly with both saves unchanged. This covers paused application
lifecycle. That run did not test system standby, resumed combat or
visible shell behavior.
Dev439 extended this application check through at least 2,040 resumed
combat frames with the same player. Control was reported available after
resume, and a second EVA request and Quit succeeded. Both saves were
unchanged. System standby, active movement, visual and audio checks remain.

A handheld dev434 movie probe saw no raw Start edge during a 650 ms
injected press. The movie completed normally. A correlated frame gap
was 40 vblanks, compared with two in four earlier starts. This narrows the
remote-input investigation without establishing a controller mapping defect.

Historical broker ABI 1.6 source holds its shared lock across a button tap,
and its touch-read hook also takes that lock. The startup loop calls
Input::Update, including touch reads, before movie advancement. This
provides a plausible contention mechanism. The subsequent dev440 probe
above measures elapsed time inside touch reads without proving mutex
ownership. VitaCompanion was unavailable in two read-only checks.
Broker remediation requires a separately verified handheld-compatible
package and recovery path before any global installation is proposed.

Dev438 extends the dev436 structural check using the original subsystem
registry. It refuses missing or duplicate required owners before ending
the current session. It permits optional and unknown chunks. The
selection check does not invoke Load, remap pointers or alter shared
load flags. Focused tests cover the real registry and copies of 16 saves.
An individual required member may be empty, as the original audio owner
permits. A regression fixture verifies that case alongside a populated
required member. A completely empty payload remains invalid.

PSTV restored the existing M01 autosave on dev438 through Load Game.
Player control and the saved camera returned. After 366 gameplay frames,
EVA exit and Quit completed teardown. The executable and both saves matched.
This run verified valid-save compatibility. Malformed-save cases were
exercised on the host, with hardware storage-fault checks still open.

The assisted pilot no longer advances an escort goal when its actor is
missing, dead or pending removal. The original mission failure remains
authoritative. The known M11 casualty from the assisted chain should
therefore remain on the escort goal until the game handles it.

The [archived development review](CLAUDE_INTEGRATION_REVIEW.md) inventories
the imported work and later submissions. A new assisted host chain completed
all 12 missions in one process with 11 original handoffs, 15 attempts and
three mission restarts. It strengthens progression evidence while leaving
the normal-play, hardware and presentation gates below open.

| Priority | Evidence still needed | Acceptance decision |
| --- | --- | --- |
| 1. Content | Reconcile data versions. Trace 19 unmatched bindings and 178 unresolved resource pairs to in-game behavior. Compare playback of the resources that do resolve. | Close the content hold only when every discrepancy has an explanation or a verified fix. |
| 2. Progress | Check M02 scientists through M03 control, then complete a continuous fresh-profile run on the same release configuration. Repeat from saves across process restarts. | Reject forced progression, corrupted saves, lost objectives, broken transitions or repeatable crashes. |
| 3. Playability | Replay fixed combat routes on Vita, including M13 input, M02 surfaces and M03 first-use audio. Match results to the tested binary. | Apply the frame and audio targets below. Check visual fidelity and player control directly. |
| 4. Distribution | Test clean install and upgrade, preserve saves, check long sessions, sleep, resume and exit. | Require a reproducible package without retail data, development shortcuts disabled and documented support scope. |

### December 27 · player configuration

Dev436 adds a check before selecting a player save ends the current
session. Older saves without a usable checksum now have their immediate
subsystem lengths checked against the level-data boundary. Empty data
and partial child headers are refused. Deeper payloads remain with their
original subsystem readers. The 24 focused checks passed under host
sanitizers, including copies of 16 real saves. Missing or duplicate required
subsystems in an unsealed save remain a separate preflight gap.
Dev438 addresses that gap through the original registry.

PSTV verified the dev436 executable, restored its existing M01 autosave,
ran 302 gameplay frames and returned through EVA and Quit. Both saves
matched their backups. The runtime reported zero render errors, zero
recovered load failures and completed teardown. This run does not establish
visual or audio quality.

The rebuilt host also saved and reloaded all 12 campaign maps in separate
processes. The binary SHA-256 was
`6b4fdebdde348cbc14f05f2672f30c56ead04945ab9b4229ea1cb0d903670c3f`.
All save and log hashes matched the retained private manifest.

With development checkpoints off, dev434 played both startup films,
reached the main menu and exited through Quit on both devices. Both
executables matched the [build record](../BUILD_STATE.json). The first
Quit preserved all three handheld saves and the one PSTV save. The
handheld restored an M02 quicksave through Load Game and reached gameplay.
The handheld reached its first M02 frame in 26,042 ms. EVA pause and
resume worked, but the remote button sequence did not confirm exit and
the bridge rejected a touch request. The test stopped only the title.
All three saves and nine configuration files were unchanged. The frame
3000 audio sample reported one starvation event and zero output failures.
The separate main-menu Quit passed. Visual and audio quality remain open.

A second M02 reload took 26,008 ms. The bridge acknowledged three Start
taps, but the game log showed no corresponding EVA entry. The retry ended
with a title-only stop and unchanged saves and settings. This leaves both
input delivery and the in-game exit sequence to verify on handheld.

A later trial could not reach Load Game reliably. Two sequences opened
Difficulty instead, despite beginning in the Single Player menu. No Start
was sent and no level loaded. The title was stopped with all saves,
settings and the executable unchanged. This broadens the input-delivery
investigation to menu navigation as well as gameplay.

PSTV restored an existing late M13 save through the same menu. The game
reported success at frame 748. After the score screen and a skipped movie,
the original campaign manager carried 20 bytes of state into M01. Gameplay
ran for 244 frames before EVA exit and Quit. The original save was unchanged.
A fresh PSTV process then loaded the new M01 autosave through Load Game.
It restored the player and camera, ran 404 frames and returned through
EVA to the main menu and Quit. Both saves and the executable matched their
pre-launch hashes. This short route does not establish sustained performance
or full mission completion.

The rebuilt desktop probe repeated the frame-600 test below for all 12
missions. All save and log hashes matched the new manifest. The host
binary SHA-256 was
`3a29dbbc33316251acff2bb26b032cee76f21a5a117511a1e7368d16f6b86a7b`.

The same host binary repeated the [M02 scientist checkpoint](M02_READINESS.md)
in a separate process and retained the camera return zoom of 0.375.
M02 completed and M03 ran 600 frames with health, shield and all four
inventory entries restored. The route assists zone entry, terminal
damage and movie completion. Ordinary handheld traversal is still open.

### M00 host submission order

The dev318 log reused for packaging contains a historical draw order.
Four isolated builds of the same static M00 camera traced each mesh name
and its vertex and submitted triangle counts. Every sorted trace matched
byte for byte, including duplicate names. All four submitted 652 meshes,
30,603 vertices and 16,939 triangles. The checksums below preserve order.

| Draw translucent movers late | Draw static alpha surfaces late | Geometry | Mesh names |
| --- | --- | --- | --- |
| No | No | `34FFAD42` | `74CFFA6B` |
| Yes | No | `562FA982` | `7B143C33` |
| No | Yes | `79C80F0E` | `1BAE2A87` |
| Yes | Yes | `2E5183CE` | `E4403A07` |

Deferring water, glass and elevator parts explains the change. The
[mover](../DEV286_CAMPAIGN_LOADING.md) and [static alpha](../DEV287_STATIC_ALPHA.md)
fixes remain enabled. The host now checks both fingerprints on every
cycle. Stack traces located one default-target restore in projector
processing and another during WW3D shutdown in each gameplay-seed cycle.
The static harness has only the projector restore.

The static and two-cycle probes each passed 46 checks in regular and
ASan/UBSan builds with leak detection disabled. The build accepts the
old pair only for retained logs and rejects missing or mixed results.
These checks cover CPU submissions and lifecycle. Visual acceptance
still requires hardware captures.

### December 27 · save recovery and restart evidence

On source `0d9e072b`, the desktop campaign probe saved at frame 600,
exited and launched a separate process for each load. M13 and M01–M11
all passed admission, vitals, inventory, mission, observer, player outcome
and teardown checks. All 12 save and log hashes matched the private manifest.
The binary SHA-256 was
`e97a869654719a628f973d63443920b281f4a5ed81314fe2174982bffb970ec3`.
Reproduce with `python3 tools/run_campaign_resume.py build/fresh-check --fresh-process`
using a new output directory. The separate M08 host run exercised six
death-dialog restarts over 780 frames in one session. All six rebound the
player. These tests predate the dev434 edits and cover early mission state.

Archived handheld dev433 logs matched the distributed executable and
their recorded log hashes. The M08 death test recorded eight complete
restart preparations. Free VRAM fell from 11,763,648 to 11,348,800 bytes
after the first restart and stayed there. Five more memory samples lacked
matching preparation markers. Another M08 run recorded 11,763,648,
9,762,176 and 9,199,600 free VRAM bytes. Only two preparations had complete
markers there. The routes cannot establish a common leak rate. Retest
the latter route with [paired markers](../../docs/DEVELOPMENT.md#comparing-memory-across-campaign-restarts).
Save restoration across the remaining missions, regular progression and
sustained performance on the player configuration remain open.

### Dev397 desktop save and reload

With the interactive host binary built and retail-pc/Data mounted, run
`python3 -B tools/run_campaign_resume.py build/dev397-ci/final-resume`
using a fresh output directory each time. The runner creates private
save, cache and mod directories per mission and strips inherited host
scenario overrides. Its manifest records binary, log and save hashes.

M13 and M01–M11 passed both 600-frame cycles. The engine admitted and
reloaded each new save. Vitals, inventory, mission and observer counts
matched, and both player outcomes passed the engine checks. The first
manual attempt failed to write because the host lacked user/save.
The runner creates it as the device does. This covers early in-process
restoration only. Cross-process saves, full event history, mission endings
and device restoration still require independent tests.

### Dev392 evidence update

The dev392 Steam scan found 19 unresolved attachments among 7,663
authored bindings in 15 scopes. All 12 campaign movies were located.
The resource scan still lists 206 distinct unresolved name/category
pairs. Neither lookup model resolved those pairs. Presence in an archive
does not establish playback. These scans used the local Steam installation
after TT installation, so keep original retail behavior comparisons separate.
The later review reduced the resource count to 178. Gameplay impact remains open.

The soldier and power-up factories share local chunk numbers. Scoping the
audit to their actual factories restored the references to male idle clips
in M13 and both male and female collections in M01. All 12 missions and the
tutorial reach the 19-entry male collection. This identifies candidates for
loading tests. It does not establish which entries a particular NPC played.
The corrected private receipts are in `build/dev392-ci/owner-corrected`.

Both PSTV sequences reached player control. Dev392 retrieved two post-HUD
frames per mission in M13 and M01. Camera transforms were checked against
position and orthogonality. Earlier interactive captures through dev391
cannot establish orientation from the zero-filled matrix field. No normal
mission completion or uninterrupted playthrough was tested in this series.

### Resource review after dev364

The corrected Steam scan supersedes the earlier 469 count. The native
reader in ww3d2/agg_def.cpp reads a 32-byte model and a four-byte count
before the first child. The Python audit read the count and each child
four bytes late. Correcting the audit removed 270 entries and exposed
seven names. It changes no game code or graphics.

Reading morph animation headers removed another 28 entries. The original
loader registers chunk 0x2C0 along with the two other animation kinds, so
the facial and hand animations in M02 to M06, M08, M09 and M11
were never missing. The audit had ignored that chunk.

Across twelve maps, 597 mission-level misses reduce to **178 distinct
name/category pairs**. Neither lookup model found a provider or a
look-alike in the scanned archives. Check whether the relevant scene
actually requests the resource and how the retail game handles the miss.

| Area | Pairs | Expected result from source and archive analysis |
| --- | ---: | --- |
| Preload dependencies | 71 | The preload record is skipped. |
| Cinematic animations | 21 | Get_HAnim returns NULL. Names without a hierarchy prefix, such as h_a_troopdrop, are rejected before any file is opened. |
| Cinematic models and audio | 13 + 4 | The object stays without a model, or the line is silent. |
| Model children | 52 | The model is built without that child. This covers p_19_nsphere1, p_exsphere1, w_rocktl, e_d-devil, e-dust, e_smolder3 and ag_lavaball. |
| Textures | 14 | The missing-texture placeholder is used. |
| Preset sounds | 3 | The scanned archives lack the three requested sound files. |

Do not substitute assets for these names. See the
[full list](ASSET_CLOSURE.md).

The host engine then loaded every W3D file of the tutorial and all missions with the
shared archives, and asked for every name those files declare. Ten sound
objects were refused by the port alone, because the definition inside them
has ID 0: the A10, C-130, Chinook and Orca loops and the aircraft of the
M01 and M03 intros. They load again. Seven of them have a sound file. No
archive holds aircraft_prop_c130_loop_1.wav, orcaloop2.wav or
EXPLODELARGE11.wav. Compare the affected sequences against a retail
recording before classifying the missing sounds.

The [complete dev502 comparison](DEV502_ASSET_CORPUS.md) checked 293,760 registry entries per build across 13 maps. The two emitters and the transport animation now register in every map. Missing lookups fell from 195 to 156, representing 14 distinct names. Six are animation names. The other eight occur only in lower-priority files that Always2.dat replaces. Preserve the original archive order and check actual scene use before considering changes. The missing M06 script requests fall outside the W3D declaration count.

### Script registrations and unresolved bindings

The [binding audit](SCRIPT_BINDING_CLOSURE.md) now compares the port
with the registrations compiled into the original Scripts DLL. The
receipt is [RETAIL_SCRIPT_REGISTRY.json](RETAIL_SCRIPT_REGISTRY.json).
Both original builds, linked 2002-12-10 and 2025-02-18, register the
same 1,636 names and parameter descriptors. The ARM link includes
those registrations plus the port's `MTU_Lesson_Hints`, for 1,637 total.

- The DLL creates a script only through this list, by a case-insensitive
  comparison of the whole name. No name is assembled at run time.
- None of the 19 unresolved authored bindings is in the list. Neither are
  M04_ForeDeck_Reinforcement_03_JDG and M09_Nod_Damage_Mod_1, which
  the DLL holds only as Attach_Script arguments.
- The original engine skips an unknown script and continues. Presets,
  spawners, cinematics, Attach_Script and save loading behave the same
  in the port.

The 19 bindings use 16 distinct names. The table separates these from
the two additional source calls in M04 and M09. Other scripts, engine
owners and alternative sequences can still provide behavior.

| Authored source | Unmatched bindings | Evidence to collect |
| --- | ---: | --- |
| M01 cinematic | 3 | Verify the aircraft, rope and route in the optional evacuation. |
| M11 level | 3 | Trace activation and later state of 100581, 100582 and 100586. Both [latest host surveys](../BETA_CAMPAIGN_AND_ENGINE.md) found all three disabled at entry. |
| Shared preset definitions | 7 | Establish placement, dynamic creation and interaction for each preset, including the M08 alarm switch. |
| Shared cinematic files | 6 | Compare M05 cache and inn arrivals and the M07 window sequence against the active control files. Four attachments reuse the same M05 inn name. |

For each row, compare the visible scene with independent retail evidence
before deciding whether a repair is needed. The registration list alone
cannot establish that the scene plays correctly.

## Dev367 M06 interrupted encounter

[Mendoza arrival](M06_READINESS.md) now survives a host save before
listener delivery. Three assisted checkpoint routes and two assisted M07
handoffs passed. The real-time encounter and retail comparison remain open.

## Dev366 M02 area objectives

[Five area checks](M02_READINESS.md) now repeat an interrupted defender
query on reload. All 40 stationary host cases passed. Check the warning,
reinforcements and objective state while moving away and returning in
normal play. A long-distance teleport changed the result in nine cases.

## Dev365 M02 cinematic recovery

[M02 fresh-process reloads](M02_READINESS.md) reproduced a lost camera
zoom that same-process tests missed. Three new saves restored the original
zoom and one old save used the default. All four reached M03 with inventory
and vitals preserved. The assisted route still needs a continuous physical
playthrough with the correct scope, dialogue and control handoff.

## Dev364 M07 resistance rescue

The old script lost one or both recruits after all three immediate
host reloads. The [fixed rescue](M07_READINESS.md) passed nine assisted
cases, including delayed saves and no interaction. Validate the full
objective and the subsequent encounter on hardware.

## Dev363 M01 save recovery

[Detention gate testing](M01_READINESS.md) reproduced a mission stall
when a save interrupted delivery of a logical sound to the prisoners.
The corrected controller passed 21 assisted host cases. Keep a physical
save immediately after gate activation on the campaign checklist.
The unrelated Hand of Nod escort control file remains unresolved.

## Dev362 first-use vehicle sounds

Three [M02 to M03 transitions](M03_VEHICLE_AUDIO.md) preserved inventory
and vitals on the host. The M03 sound adapter moved three vehicle reads
into loading on each route. Verify load time, free memory and the first
controllable frame on hardware. Natural campaign progression remains open.

## Dev361 audio and campaign reloads

The [repeated sound test](REPEATED_SOUND_LOOKUP.md) eliminated 1,536
duplicate file requests on the host. All 12 short save and reload routes
passed. Keep the M02 to M03 handoff and first-use combat audio on the
hardware checklist. These runs do not establish sustained frame rate.

## Dev360 spawner and progression evidence

The [M04 mess hall](M04_READINESS.md) activates its spawner through
guard deaths. Missing actor definitions now return before placement.
The reinforcement's orders are unregistered in retail as well.
The [M07 window troop](M07_READINESS.md) and [M09 entrance](M09_READINESS.md)
investigations found no direct trigger on the installed maps. Preserve
the outstanding findings until indirect use and retail behavior are known.

The sanitized host executable with SHA-256
`ac53a7c9e9e2a00db60faeabf21b07fb31bbfb65273059c40cfee7af65481d76`
passed all 12 short campaign reloads (dev360-campaign-221647),
both M05 reinforcement timings (dev360-m05-222050) and assisted M04,
M07 and M09 checkpoint routes to victory (dev360-extended-221824).
The preserved M09 archive also passed. No natural campaign or hardware
acceptance follows from these results.

## Shared archive correction after dev359

The [M05 host replay](M05_READINESS.md) identified two displaced
references to M05_Park_Unit. The shared DAT audit now selects the
Always2.dat control first and retains all four displaced attachments
in the evidence. The current Steam scan counts **19 unresolved bindings
out of 7,663**, including tutorial and shared scopes. These represent
16 distinct names. The two additional source calls in M04 and M09
remain open. This revision reconciles the denominator. It adds no
replacement scripts or changes to the shipping game.

## Dev359 evidence update

All twelve campaign maps completed 600 host frames, a manual save and
another 600 frames after reload under sanitizers. This checks early
state restoration. The route through the M02 scientists and the later
mission transitions still require normal play.

The [model loader](HLOD_SIBLING_LOAD.md) eliminated repeated parses in
the M03 sniper case. The [placed power plant panels](M02_PLACED_PANELS.md)
supersede the standalone door sample for M02 and M10. Both changes
need physical frame timings and visual checks. Include both sides of
the rotating door, the open lift while moving and the Obelisk walkway
in the M02 route. Record the exact build, save and camera position.

## Dev356 review against TT-patched Steam data

The next campaign milestone is an ordinary M02 exit into M03 with the
scientists rescued, control restored, progress saved and the next mission
playable after a cold reload. Resolve the content hold before scheduling
hardware play. Keep archived saves for reproduction and a separate fresh
profile for the eventual full run.

The host audits used the current Steam Data directory and dev356 staging.
Keep the earlier reports intact until the hardware data set is reconciled.

| Evidence | Finding | Action before beta |
| --- | --- | --- |
| [Script audit](SCRIPT_BINDING_CLOSURE.md) repeated on Steam | The selected source and decoded retail registries both lack the names used by 19 bindings. | Review reachability and alternate owners for each group above. |
| [Asset audit](ASSET_CLOSURE.md) repeated on Steam | Neither lookup model found providers for 178 distinct name/category pairs across 12 missions. All 12 movies were located. | Trace duplicate providers and actual playback. Inspect geometry and material state even when a texture resolves. |
| [Frame analysis](INPUT_AND_AUDIO.md) | 14 of 15 dev326 frames lasting at least half a second were first frames. | Measure time to first controllable frame separately from live combat. Compare the M13 input stall with and without diagnostic activity. |

These static counts cannot predict how many visible failures a player
will encounter. The original-engine checks must cover each affected
sequence in the [parity contract](../RETAIL_CONTENT_PARITY_CONTRACT.md)
through both build paths. Keep the release blocked while coverage is unknown.

Local outputs under `build/dev356-ci/beta/` from
`python3 -m tools.audit_campaign_script_closure` and
`python3 tools/audit_campaign_asset_closure.py` with the Steam Data path
and default mission lists have these SHA-256 digests.

- `script.json` — `1b23c43e62c5537c7853404069508e9808bf49dbd3cd79bbadb307bafae821af`
- `assets.json` — `ef0283be101cf2174d80b397eb56346c29ef73d76fab2301af9875f29d07c6b6`

## What we can substantiate

- [Dev269 on Vita](../DEV269_PHYSICAL_CAMPAIGN.md) finished M01 from a
  quicksave, entered M02 and reloaded there. The tester stopped before the
  scientists. [Dev326 on Vita](../DEV326_PHYSICAL_CYCLE.md) reached player
  control at 13 replay entries and three saves. Its median load was 27.564 s.
  Those jumps skip the prior mission's completion conditions.
- Dev351 on the host reloaded 12 fresh manual saves, 11 autosaves and two
  older checkpoints. Ten assisted handoffs and the M11 finale retained
  all eleven mission ranks. Movie completion at a provider boundary cannot
  verify a movie on the display. Dev352 passed host death and restart
  checks on all twelve maps. Vita3K installation verifies packaging.
- Dev354 corrected the [gunboat radio branch](M03_READINESS.md) and
  [prisoner rally](M04_READINESS.md). Both shore SAM variants passed
  after host reload. The scripted M04 run reached M05 with assisted
  combat. Enemy fire killed the player in three of four checkpoint runs
  without return fire. Track survival separately from save restoration.
- The decisive missing evidence is a complete natural campaign on one
  identified candidate. A percentage based on map loads would overstate
  readiness. Keep results for each executed sequence and build separately.

## First engineering priorities

1. Protect the first incomplete route. Three archived M02 saves now
   transition to M03 in assisted host runs with matching inventories.
   Verify unassisted travel, combat, the scientist sequence and control
   after cutscenes on hardware. Verify the M03
   gunboat's early-destruction branch against authored movement before
   changing its destination. Resolve M11 spawner reachability in parallel
   with the source audit.
2. Remove reproducible stalls and lost audio. Dev326 window 33 measured
   1,310,513 µs in input on a 1,329,062 µs frame during M13. Repeat with
   ordinary controls and no bridge input or live file transfers, then
   compare with diagnostics enabled. The development input path checks
   for command changes every 100 ms and its marker once per second when
   enabled. Ordinary runs skip both. [Dev356](INPUT_AND_AUDIO.md) splits
   controller, touch, development storage and key transition timings.
   The specific blocking call remains unknown. Separate input polling, storage,
   game logic, GPU work and audio creation. M03 recorded 90,644 µs in
   sound creation on a 148,523 µs frame. Check M03, M02, M11 and M13 for
   starvation after startup. Profile the same locations before and after.
3. Audit every unresolved retail binding and missing resource behind a
   visible sequence. Reconcile Steam with TT installed against the actual
   Vita MIX hashes first. Use the original script, asset, render and audio
   owners. Preserve working collision while investigating invisible surfaces.

## Mission evidence to collect

Use a continuous profile. At each handoff verify that the correct movie,
objectives, difficulty, inventory rules, rank and next mission survive a
cold restart. Use copies for alternate paths. The named checks below
supplement the full retail sequence audit for each map.

| Route | Critical player-visible checks |
| --- | --- |
| Tutorial | Vita and PSTV prompts, targets, ladders, terminal and exit |
| [M13](M13_READINESS.md) | Opening speech, ambush, rappel, scripted tank combat, vehicle destruction and transition to M01 |
| [M01](M01_READINESS.md) | Waterfall from both sides, ladder prompt, tank barrel shading, EVA, score and M02 load |
| [M02](M02_READINESS.md) | Glass from both directions, lift floor, Obelisk walkways, dam, keycard, scientists, Möbius and exit to M03 |
| [M03](M03_READINESS.md) | Compare early and late cannon destruction, withdrawal and objective completion on foot |
| [M04](M04_READINESS.md) | Prisoners, medlab conversation, rescue, loss, retry and exit |
| [M05](M05_READINESS.md) | Town encounters, cathedral defenders, squad survival and extraction |
| [M06](M06_READINESS.md) | Sydney's full escort under fire, movement triggers, failure and recovery |
| [M07](M07_READINESS.md) | Resistance recruitment across reload, Hotwire, SAMs, rope attachment and evacuation |
| [M08](M08_READINESS.md) | Capture, pistol and inventory reset, boss phases and victory |
| [M09](M09_READINESS.md) | Save with Möbius following, revisit keycard gate, reach surface and evacuate |
| [M10](M10_READINESS.md) | Obtain key from carrier, use consoles, destroy targets, acquire ion cannon and enter M11 |
| [M11](M11_READINESS.md) | Petrova, Sydney's rally variants, four lifts, missiles, final score, actual finale playback and profile reset |

[Dev355](M11_READINESS.md) found no explicit calls to spawners 100581,
100582 or 100586 in Mission11.cpp. They remained inactive at sampled
points in both assisted rally branches. Verify alternative routes and
retail behavior before closing the [bindings](SCRIPT_BINDING_CLOSURE.md).
Test floor re-entry and the second silo lift on Vita. At a 50 ms host
simulation step Sydney stopped next to stationary Havoc after rally 03b.
Record whether making room lets her walk off without restarting.

## How to record a pass

- Record the build and save hashes, retail edition, device, locale,
  controls, difficulty, route and start and end events. Keep private
  data, saves and raw traces local. Check alternate failures and retry
  each affected branch after a fix. Check dialogue choices and verify
  that every objective can complete or fail as authored.
- Record median, p95, p99, worst, frames over budget, scene work, peak
  memory, minimum remaining memory, audio counters and recovery after
  each transition. Investigate drift and underruns. For example, the
  dev269 M02 transition had p95 of 55.59 ms. Remeasure that route on
  the candidate before drawing conclusions about current performance.
- Test cold start, low storage, save failures and transfers from the
  last public build. Check version, icon, documented known issues and
  return to LiveArea. Disable development navigation and capture aids
  in the player package.
- Record Practice, direct connections and TT separately. Compare player
  and health state on each peer after joining, round changes and
  reconnects. Keep public join testing paused during campaign work.

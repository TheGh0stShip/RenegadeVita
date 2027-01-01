# Current status

Updated December 31, 2026 · [Install A3.5-dev541](INSTALLING.md) · [Controls](CONTROLS.md) · [Known problems](TROUBLESHOOTING.md) · [Report a gameplay issue](https://github.com/TheGh0stShip/RenegadeVita/issues/new?template=physical-test-report.yml)

**[A3.5-dev541](releases/A3.5-dev541.md)** is the main download for PS Vita and PSTV. It includes [1,386 precompiled programs](SHADERS.md) and uses your two original retail fonts beside Data. Back up the entire user folder off the console before upgrading. [Dev433](releases/A3.5-dev433.md) and [dev419](releases/A3.5-dev419.md) remain available for comparison.

[Watch dev483 on PlayStation TV](https://thegh0stship.github.io/RenegadeVita/#pstv) with stereo game audio. The clip follows Single Player → Load Game into Armored Assault. [Jump to gameplay at 0:16](https://thegh0stship.github.io/RenegadeVita/dev483-pstv-m02.mp4#t=15.691). The 20.6-second excerpt retains all 522 frames at their original timing. It averaged 25.3 fps against 25.0 fps for the full checkpoint recording. The same route averaged 25.04 fps during movement with recording on and 25.15 fps with it off. [Capture method and limitations](../reports/DEV483_PSTV_VIDEO.md).

## Campaign status

The campaign remains in alpha. Start with the [dev541 test results and known issues](releases/A3.5-dev541.md), then see [hardware gameplay](https://thegh0stship.github.io/RenegadeVita/#footage). A full unassisted playthrough on hardware remains unverified.

[Dev541 on hardware](../reports/DEV541_PLAYER.md) loaded an M05 save and returned through EVA on both consoles. The [handheld screenshots](HISTORICAL_SCREENSHOT_TIMELINE.md) follow Load Game through the first objective. The Vita stayed at Quit once after M05 and quit cleanly on a repeat. The [USB recordings](../reports/USB_STREAMING_20261231.md#m05-briefing-on-usb) went dark intermittently during loading. A check on the handheld screen itself is still open.

The latest fixes cover [M09–M11](../reports/DEV539_RENDERING_AND_ESCORTS.md), [texture memory and sound loading](../reports/DEV540_TEXTURES_AUDIO_AND_WEATHER.md). In the earlier dev540 comparison, Low reduced level-start texture memory by about 40% on M04 and 20% on M09. The M04 opening showed no clear FPS gain.

### Results from earlier builds

Each entry describes the build that was tested. Performance and completion results apply to the named test only.

**[Dev522](../reports/DEV522_RETAIL_FONTS.md) is an internal alpha.** The [handheld](../reports/DEV522_RETAIL_FONTS.md#handheld-captures) and [PSTV captures](../reports/DEV522_RETAIL_FONTS.md#pstv-captures) show all 15 text styles and the M05 pause menu. Host checks also cover long messages, control edits, the M03 beach radio and M05 escorts.

**[Dev520](../reports/DEV520_DIALOGUE_AND_VISIBILITY.md) is an internal alpha.** On PSTV, pressing Triangle twice produced a different second reply from an M05 civilian and an M08 prisoner. Using either M06 panel completed objective 609 and cleared both prompts in the save. [Invert Look](CONTROLS.md#invert-vertical-look) reversed vertical camera movement. These checks used prepared saves.

Across [16 PSTV timing runs](../reports/DEV520_DIALOGUE_AND_VISIBILITY.md#pstv-performance), dev520 averaged 36.56 FPS during movement in M03 and 25.98 in M11. M11 still drops below 30 FPS frequently.

**[Dev519](../reports/DEV519_LOOK_AND_OBJECTIVES.md) is an internal alpha.** It clears both M06 prompts when their shared objective is complete and rechecks shader compatibility on renderer restart. All nine M03–M11 saves loaded on the host. On PSTV an M06 save loaded and the game exited cleanly after 277 frames. See [Invert vertical look](CONTROLS.md#invert-vertical-look) for the labels on each build.

**[Dev518](../reports/DEV518_CAMPAIGN_AND_SHADERS.md) is an internal alpha.** It fixes M05 and M07 civilian replies, M10 gate dialogue, texture readback and Configuration saves. All nine M03–M11 saves loaded on the host. The VPK was verified in Vita3K without launching it. On PSTV an M11 checkpoint recorded 240 frames and exited cleanly.

[Dev517](../reports/DEV518_CAMPAIGN_AND_SHADERS.md#dev517) contains the M08 prisoner route correction. A separate M03 checkpoint on PSTV exited cleanly after 296 frames. A complete, unassisted playthrough on hardware remains unverified.

[12-hour engineering report · December 29, 1:13 p.m. CST](../reports/ENGINEERING_STATUS.md) covers 15 internal builds and 111 physical launches across M03–M11. Of those, 101 exited cleanly and 10 ended under guard. The M11 walk in that window averaged 31.07 FPS on PSTV, down from 32.70 in a matched dev515 trial.

[Dev516](../reports/DEV516_DENSE_GRID.md) reduces collision query work in crowded areas. Across 12 paired host trials per map, median simulation CPU time fell 19.38% on M11, 3.92% on M03 and 2.02% on M10. The 12-mission assisted run and 27 unsuccessful unassisted attempts matched dev515. In matched PSTV tests, M11 movement slowed from 32.70 to 31.07 FPS and M03 late opening intervals rose from 13 to 37 of 119. Unassisted handheld completion remains open. The [M10 menu check](../reports/DEV515_PETRA_AND_SOUND.md#m10-resume) confirmed gameplay resumed on dev515 with default and diagnostic logging.

[Dev515](../reports/DEV515_PETRA_AND_SOUND.md) restores the three M08 Petra Canyon sequences and preserves ambiguous empty inventory slots in new saves. The new reader passed all 11 strict checks. The previous reader missed six on the same files. Six older saves still differed. The host cleared all 12 missions with protection, grants and 45,341 restored points. M03–M11 passed all nine baseline reloads. All 27 separate M03–M11 attempts without assistance ended short of victory, matching the earlier source. PSTV loaded the M08 mid-flight save through the normal menu. Four of five PSTV launches exited cleanly. A longer profiled M11 walk ended in a fall and a guarded stop. M03 and M11 recorded 37 late opening intervals out of 238 again. The short M11 walk slowed to 28.41 FPS. Unassisted hardware completion remains open.

[Dev514](../reports/DEV514_PETRA_AND_AIRSTRIP.md) restores M08 helicopter movement and both M10 airstrip briefings, corrects objective 1010 and airstrip power, and trims material lighting work. The assisted host run won all 12 missions in one attempt with 11 handoffs and 48,508 points restored. Protection, equipment and key grants were active. The host skipped movie playback. All nine baseline reloads passed. Five extra assisted snapshots failed strict inventory checks. On PSTV the helicopter changed patrols from a prepared M08 save and the game exited cleanly. In M10 the original EVA menu selected 1003 and 1010 from a controlled save. That trial stopped after the audio resumed, before gameplay Resume was confirmed. Both sessions were restored. Unassisted hardware completion remains open.

[Dev513](../reports/DEV513_EVA_AUDIO_AND_RENDERING.md) keeps mission sounds paused when quitting through EVA and shortens vertex layout comparisons. The original host mixer resumed the same voice during ordinary play and left no active sample after teardown. All nine M03–M11 reload checks passed. M07 reached pending 703 on PSTV from an assisted checkpoint. All 140 M07 and 133 M11 primary sounds stayed paused on Quit. M11 recorded a silent block before Quit and 21 late intervals out of 119. The first M08 trial stopped before pause and was restored.

[Dev512](../reports/DEV512_ANIMATION_AND_EVACUATION.md) restored Gunner’s facial animation on the M05 Town Square route and removed nine false boarding events from M07 replays. The assisted 33 ms host run completed M03–M11 with 32,264 restored points and two teleports. The 16 and 50 ms attempts both failed in M07. Four dev512 PSTV sessions exited cleanly. M07 reached pending objective 703 and logged two silent blocks by exit. Across three matched openings, late intervals fell from 34 to 25 of 357. M03 improved from 25 to 11, M11 rose from 9 to 13 and M08 from zero to one. Unassisted hardware progression remains open.

[Dev511](../reports/DEV511_WEATHER_AND_RENDERING.md) recorded 34 late intervals out of 595 across five matched PSTV openings, down from 46 on dev510 and 35 on dev508. M11 improved from 26 to 9, M03 worsened from 20 to 25 and both M04 runs initialized rain behind the loading picture. M08 recorded one silent block on exit. The player build completed 3,680 frames across 10 PSTV sessions with verified restoration. The port remains in alpha. [12-hour engineering review](../reports/2026-12-29_OVERNIGHT_REVIEW.md)

[Dev510](../reports/DEV510_LOADING.md) reduced median preparation time on PSTV from 951 to 600 ms at startup and from 934 to 600 ms on return. There were no silent mixer blocks. Late opening intervals rose from 36 to 46 of 595. Two intro frames dropped before M03. The player build completed 1,336 frames across five PSTV sessions with verified restoration. The port remains in alpha.

[Dev509](../reports/DEV509_FRAME_PACING.md) shortened the frame 16–17 interval on all five PSTV saves. M03 and M11 had more late intervals overall. The player build completed 1,345 frames across 5 PSTV sessions with verified restoration. The port remains in alpha.

[Dev508](../reports/DEV508_PLAYER.md) fixes stereo direction and restores 3D sound levels when the listener returns. The player build completed 6 PSTV sessions and 1,502 frames. The mixer substituted silence for 2 blocks. Nine unassisted automated host runs ended at zero health.

[Dev507 console and campaign results](../reports/DEV507_HARDWARE.md) cover 1,863 PSTV frames across six sessions. Both M04 repeats improved after the weather rollback. All 12 mixer startup snapshots recorded zero retries and zero silent buffers. An assisted 33 ms host run completed M03–M11 with eight inventory handoffs. The initial run stopped in M07. Normal progression and physical acceptance remain open.

[Dev506 hardware results](../reports/DEV506_HARDWARE.md) cover 2,082 complete gameplay frames across six missions on Vita and PSTV. PSTV verified the M11 score, rank 4, finale unlock and return to the main menu from a late checkpoint. Repeated M04 checks show a slower first frame. The M11 opening averaged 28.98 FPS.

[Dev505 hardware results](../reports/DEV505_HARDWARE.md) cover 3,914 complete frames across M03–M11 on Vita and PSTV. Separate PSTV captures confirmed the M04, M07 and M11 markers. Eight timing sessions exited normally. M07 stopped under a foreground guard. M04 still hit 86.88 ms on its first frame and M11 averaged 28.19 FPS. This is an internal alpha.

[Dev504 hardware results](../reports/DEV504_HARDWARE.md) cover nine clean timing sessions and 3,280 complete frames on Vita and PSTV. The M09 opening stall did not recur in either repeat. M04 still had an 86 ms first frame and M11 averaged 29.2 FPS on default settings. This remains an internal alpha.

[Dev503 hardware results](../reports/DEV503_HARDWARE.md) cover eight clean checkpoint exits and 2,703 complete frames. The handheld ran M03. PSTV ran M04, M06, M09, M10 and M11. M09 still paused on frame five in both runs and M11 averaged below 30 FPS.

[Dev502 on PSTV](../reports/DEV502_CAMPAIGN_TIMING.md) · All nine M03–M11 checkpoint sessions reached EVA and quit cleanly. The recorder counted 3,199 complete renders. M11 showed sustained slow frames. M04 and M11 each recorded one silent mixer buffer during the mission session. These results leave continuous play and the escort outcomes open.

[Dev502](../reports/DEV502_SCENE_LOADING.md) is an internal diagnostic alpha. M03–M11 each loaded twice on host. Assisted replays lost Sydney in M06 and M11.

[Dev502 on hardware](../reports/DEV502_HARDWARE.md) · Both consoles ran M03 and quit through EVA. On PSTV, M10 restored the conversation and objective 1003, then completed a short movement test. M11 movement reached EVA with objective 8, but the opening scene ran below 30 FPS. These are checkpoint tests. Normal progression remains unverified.

[Dev501 hardware tests](../reports/DEV501_HARDWARE.md) confirmed movement and an EVA exit on the M03 beach on both devices. PSTV also resumed M10 conversation M10CON064 and showed objective 1003 in EVA. The stationary M08 test reached 10,800 frames with 12.14 MB of video memory free. These are checkpoint tests. Beta readiness remains open.

[Dev501](../reports/DEV501_CAMPAIGN_AUDIO_AND_RENDERING.md) is an internal diagnostic alpha. It fixes M06 and M11 animation references, defers hidden encyclopedia models and reduces memory for long sounds. Host tests matched all 26 large IMA files. The 33 ms assisted route finished M03–M11. The 16 ms route lost Sydney in M06.

### Previous source checks

[The previous source checks](../reports/BETA_TEXTURES_AND_PLAYBACK.md)
cover M06 and M08 bonus totals, M09 evacuation, DXT3 HUD textures and
movie audio. The ARM link and host checks passed. The port remains in
alpha. One assisted run completed M03–M11. Another on the same binary lost
Sydney in M11.

[Work after dev500](../reports/BETA_CAMPAIGN_AND_ENGINE.md) protects priority dialogue, credits the final M08 objective, restores missing campaign notices and reduces temporary texture memory. The ARM link and host checks passed. Assisted runs still differ at escort objectives.

[Dev500](../reports/DEV500_ENGINE_AND_CAMPAIGN.md) pages mesh and settings data on demand, shares audio buffers, speeds up grid and weather queries, and fixes EVA map bounds and shared M07 radar markers. The 33 ms assisted host route from M03 cleared eight missions before Sydney died in M11. A run from M07 cleared the finale. This is an internal alpha. Physical performance and unassisted progression remain open.

[Dev498](../reports/DEV498_CAMPAIGN_ESCORT.md) fixes a stalled prisoner in M04, keycard guidance in M03 and misdirected objective markers in M05. It also restores the engine’s movement status for escort scripts. One assisted host run cleared M03 through M11 at a 33 ms step. At 16 ms Sydney died in M06. Normal play and device performance remain unverified.

**[A3.5-dev433](releases/A3.5-dev433.md) was the earlier prerelease.** A PSTV completed M13 unassisted. Some missions load more slowly. Back up saves before testing.

**[Dev419](releases/A3.5-dev419.md) was the previous main download.** The handheld reached the menu with its existing shader cache. Full campaign completion, first-launch performance and a PSTV run on this build remain unverified.

**Development remains in alpha.** Assisted host runs finished all 12 missions and saved all 12 ranks. The host skipped the finale movie. A full campaign under ordinary player control on hardware remains unverified.

[Dev497](../reports/DEV497_CAMPAIGN_OBJECTIVES.md) fixes the M06 courtyard marker and completion status, six M10 secondary objectives and the M11 rescue marker. Separate assisted host checks covered M03–M11. All nine checks passed at a 16 ms simulation step. At 33 ms the player died in M05 twice before the first contact. M03 covered travel only. The ARM package passed local checks. Physical testing remains paused.

[Dev495](../reports/PERFORMANCE_HYPOTHESIS_LEDGER.md#dev495-renderer) removes redundant texture state changes and checks one box corner per camera plane when deciding whether to draw a mesh. Host comparisons matched the original decisions across 209,260 cases. The ARM build passed packaging. Hardware testing is paused.

[Dev494](../reports/DEV494_DAM_WALK.md) ran on a physical PSTV. On PSTV, the M02 dam walk averaged 26.57 FPS, up from 25.52 on dev491. Only three of 21 full seconds reached 30 FPS. In three separate launches from a later checkpoint, the game finished M02 and autosaved on the M03 beach. The player died twice after movement input ended. The third run exited cleanly after walking.

[Dev493](../reports/DEV493_WEATHER_PARTICLES.md) reduced the time spent updating and drawing snow from 7.27 to 6.01 ms per frame at the M02 dam. With a fixed camera on PSTV, the game averaged 23.68 FPS before and 24.30 FPS after the change across two runs per build. All 1,920 timed frames exceeded the 33.33 ms budget for 30 FPS.

[Dev491](../reports/DEV491_ANALOG_CONTROLS.md) corrected analog movement. On PSTV, gentle left and right input now moves the player in M02. Equal forward and right input produced a 45.25° diagonal, up from 12.36°. After 16 light camera nudges, the next walk changed direction by 1.27°. Handheld and vehicle checks remain open.

[Dev490](../reports/DEV490_SOUND_LOADING.md) prepares sounds in order of first use after startup sounds. The PSTV reached M03 from an M02 checkpoint and saved on the beach. Through M03 frame 600, the loader recorded 18 late requests, down from 26. The short walk averaged 30.9 fps versus 32.8 on dev489. Timing varied between runs.

[Dev489](../reports/DEV489_PLAYER_BUILD.md) used timed controller input on PSTV to take the player from an M02 checkpoint through the score screen and full briefing into M03. The game saved on the beach, accepted movement and quit cleanly.

[Dev488](../reports/DEV488_MOVIE_FRAMING.md) added a **Square** toggle between full screen and the original 4:3 movie picture. The setting lasts until exit.

[Dev487](../reports/DEV487_COMBAT_CAMERA.md) corrects the shape of the 3D view on the 960 × 544 display. PSTV captures in M02 and M03 show more scenery at the sides with the same vertical framing. The video above shows the earlier dev483 build.

[Dev486](../reports/DEV486_LEVEL_HELP.md) clears the previous mission’s help text when the next level loads. The M03 beach on PSTV was clear of M02’s completion message.

[Dev485](../reports/DEV485_MOVIE_PLAYBACK.md) continued from M02 through the score screen and full briefing into M03 on PSTV. The previous mission’s completion text remained visible on the beach.

[Dev484](../reports/DEV484_OBJECTIVE_HUD.md) moves large groups of objective markers left to keep them on screen. On PSTV, 11 taps of Select cycled through the markers and back to the first. The PSTV showed the wall for 0.98 seconds before the rooftop appeared. Four host runs continued from M02 checkpoints to M03.

[Dev481](../reports/DEV481_CINEMATIC_LOADING.md) resolved four more cinematic animation requests in M02 on PSTV. Both supply drops still need a visual check.

[Dev480](../reports/DEV480_CAMERA_NORMALS.md) reuses two transforms when drawing reflections. At the M02 dam, PSTV fallback drawing fell from 3.498 to 3.341 ms per frame. Mean time inside the game loop rose from 41.90 to 42.22 ms. This checkpoint has no release recommendation.

[Dev479](../reports/DEV479_BATCH_COLORS.md) compared mesh colours. At the M02 dam on PSTV, timed work averaged 41.90 ms with the default colour cache and 42.21 ms when mixed batches bypassed it. Both missed 30 FPS in every measured frame.

[Dev478](../reports/DEV478_PROFILE_DELETION.md) was the previous internal alpha. A failed deletion preserved the profile in the original host dialog. PSTV loaded the surviving profile and moved in M02 with only a secondary forward binding. The Delete dialog itself still needs hardware checks.

[Dev477](../reports/DEV477_CONTROL_RECOVERY.md) restored default controls on PSTV when the selected profile was missing. The player moved and stopped in M02 and Quit preserved the profile list. The [Controls guide](CONTROLS.md#saved-controls) explains how to recover the bindings.

[Dev476](../reports/DEV476_INDEXED_RENDER.md) compared two ways to draw triangles on PSTV. At the M02 dam on PSTV, timed work averaged 41.11 ms with the original draw and 40.68 ms with sequential batches.

[Dev473](../reports/DEV473_SAVE_ORDER.md) protects a manual overwrite when a slow quicksave finishes while Save Game is open.

[Dev474](../reports/DEV474_WEATHER_RENDER.md) is a separate renderer comparison. At the dam on PSTV, timed work averaged 41.27 ms with the original draw and 41.25 ms with camera reuse.

[Dev472](../reports/DEV472_LOAD_GAME.md) also checks the saved mission before leaving the current game. On PSTV, after a death in M03, Load Game rejected two unusable saves and then loaded M02 with all 18 objectives.

[Dev470](../reports/DEV470_SKIN_COLORS.md) measured about 26 ms of rendering per frame on PSTV at the M02 dam. The experimental character colour path stays off by default.

[Dev469](../reports/DEV469_SAVE_RECOVERY_AND_M02.md) protects interrupted saves. If a recovery copy remains, choose **Empty Slot** to save elsewhere. The menu protects the original pair from deletion and overwrite. A diagnostic scan that cost 6–8 ms every 120 frames at the M02 dam now runs only during profiling.

[Dev468](../reports/DEV468_MANUAL_QUICKSAVE.md) changed quicksave rotation. Saving over quicksave A or B in Save Game now sends the next quicksave to the other slot. Choose **Empty Slot** for a save you want to keep out of rotation.

[Dev467](../reports/DEV467_EVA_OBJECTIVES.md) changed Select + Down to open the objective tracked on the HUD. Use Up or Down to read another description. The map now checks a moving target’s position when it opens.

[Dev466](../reports/DEV466_QUICKSAVE_FEEDBACK.md) moved quicksave results to the campaign message window, leaving mission hints intact. A quicksave during the death animation now requests “Cannot save after death.”

[Dev465](../reports/DEV465_NATIVE_DISPLAY.md) restored the original text display on PSTV. M03 returned control after Restart, and EVA listed two objectives. A host test verified that Restart drops a deferred autosave without cancelling a write in progress. Screen readability and handheld operation remain open.

[Dev464](../reports/DEV464_AUTOSAVE_WARNING.md) introduced the warning fix. On PSTV a failed autosave left the old file intact. The campaign window accepted one warning after loading and the first frame rendered. Dev462 had missed this warning. Text placement and handheld behavior remain unverified.

[Dev463](../reports/DEV463_SAVE_RECOVERY.md) introduced backup recovery. If both a save and its older backup exist at startup, a readable backup can appear in a separate manual slot. See [save recovery](TROUBLESHOOTING.md#a-save-disappears-after-an-interrupted-write).

[Dev462](../reports/DEV462_NATIVE_AUTOSAVE.md) moved the storage portion of autosaving off the game thread when the writer is available. PSTV cold-loaded the resulting M03 autosave. The matched first simulation step took 212 ms against 402 ms. The whole frame behind the loading picture took 446 ms against 465 ms. Visible performance and warning readability still need review.

On PSTV with [dev461](../reports/DEV461_RANK_RECOVERY_AND_M02.md), declining the rank retry preserved the original rank through a cold launch.
In a [follow-up](../reports/DEV461_CAMPAIGN_CONTINUITY.md), PSTV restored a manual M03 save with both pending objectives after a cold launch. On the host, selected checkpoints preserved four ranks into M04. All four fresh unassisted attempts stopped in M01 or M02. The [campaign checklist](../reports/campaign/BETA_READINESS.md)
covers the remaining release tests.

[Dev460](../reports/DEV460_ZONE_AND_RANK_RETRY.md) introduced the rank retry question. PSTV retried a failed rank write and kept M02 rank 2 and M13 rank 3 after a cold launch. Four fresh unassisted host campaigns cleared M13 and M01. Three stalled at M02 goal 24 with objective 203 pending. One ended in player death at goal 12.

The [eight-hour review](../reports/DEVELOPMENT_2026-12-28_0708.md) covers 21 commits through dev460 and the local dev461 tests. [Dev459](../reports/DEV459_PROFILE_RECOVERY.md) protects profiles during interrupted writes. Three of four new unassisted runs stalled at M02 goal 24. The fourth ended in player death at goal 15.

[PSTV tests](../reports/DEV457_RESTART.md) verified Restart after player death in M03 on dev457 and mission failure in M07 on dev456. Four fresh host profiles reached M02. Two reached 405117. None finished M02. The standalone M03 mismatch followed the same three saves at every reload speed. See the [integration review](../reports/campaign/CLAUDE_INTEGRATION_REVIEW.md) and [beta checklist](../reports/campaign/BETA_READINESS.md).

| Build | Physical Vita and PSTV evidence | Limits |
| --- | --- | --- |
| [Dev459 · internal](../reports/DEV459_PROFILE_RECOVERY.md) | PSTV retained M02 rank 2 and M13 rank 3 after removing the temporary starting save and restarting the game. | The interrupted profile tests ran on the host. A full campaign and handheld checks remain open. |
| [Dev458 · internal](../reports/DEV458_SAVE_IDENTITY.md) | PSTV loaded M07 from slot 03 after the player died in M03 from slot 02. | The changed-slot rank test ran on the host. Handheld verification remains open. |
| [Dev457 · internal](../reports/DEV457_RESTART.md) | PSTV restarted M03 after death and showed primary 1000 pending in EVA. | The missed metadata read was simulated on the host. Handheld recovery remains open. |
| [Dev456 · internal](../reports/DEV456_LOAD_REQUEST.md) | PSTV restarted M07 from the original mission files after failure. Load Game restored the selected save in a separate test. | No visual or audio assessment. |
| [Dev455 · internal](../reports/DEV455_LOAD_RECOVERY.md) | PSTV needed one Quit after cancelling Load Game following M03 death or M07 failure. A later run reloaded the exact M07 slot and returned control in the same process. | One checkpoint per map. |
| [Dev454 · internal](../reports/DEV454_DEATH_RECOVERY.md) | PSTV recorded one rejected quicksave before death dialog 196. Circle returned to the menu and Quit finished cleanly. | This test covered one M03 save and the quicksave input. |
| [Dev453 · internal](../reports/DEV453_RECOVERY.md) | PSTV reloaded an M03 quicksave at 45 health with three objectives. On dev452, Load Game restored an earlier manual save after death. | The timed input missed the death animation. The handheld and mission failure dialog still need tests. |
| [Dev452 · internal](../reports/DEV452_SAVE_VALIDATION.md) | PSTV saved M03 to slot 02, preserved slot 01 and reloaded slot 02. | One inventory value differed. Retail and handheld comparisons remain open. |
| [Dev451 · internal](../reports/DEV451_SAVE_MENU.md) | PSTV created and cold-loaded a manual M02 save with both keys and all 23 objectives. | Handheld saves and physical storage failures remain open. |
| [Dev450 · M02](../reports/campaign/M02_READINESS.md) | PSTV restored control after the scientist sequence and saved both keys, 201 complete and 205 pending. | Started from a host checkpoint. No visual or audible verification. |
| [Dev450 · internal](../reports/DEV450_SAVE_RECOVERY.md) | PSTV restored a missing M03 save at startup and loaded it through the original menu. | Simulated file state. Power loss, full storage and handheld recovery remain open. |
| [Dev449 · M03](../reports/campaign/M03_READINESS.md) | PSTV restored both opening objectives on a cold launch and saved them again in B without changing A. | No full M03 run or visual verification. |
| [Dev449 · M02](../reports/campaign/M02_READINESS.md) | PSTV loaded an older host save, wrote A and loaded it on a fresh launch. Both A and B loaded back on the host. | First save took 1.232 seconds. Check visible delay and handheld recovery. |
| [Dev448 · M02 to M03](../reports/campaign/M02_READINESS.md) | PSTV preserved the dam objective and key across reloads. A separate late save reached the score screen, M03 briefing, player control and autosave. | One dropped movie frame. Subtitles unavailable. Full M02, presentation and handheld testing remain open. |
| [Dev447 · controls](../reports/campaign/M02_READINESS.md) | PSTV recorded Triangle triggering the original vehicle exit. The player resumed from EVA and moved on foot. | One M02 save and remote input. No full approach to the dam, visual or handheld result. |
| [Dev447 · M02](../reports/DEV447_QUICKSAVE_ROTATION.md) | PSTV saved B while the preference write failed. A new process loaded B and wrote A. The B file stayed identical. | Controlled failure with an empty test directory. No full-card, removal, visual or handheld result. |
| [Dev446 · M02](../reports/campaign/M02_READINESS.md) | PSTV loaded a save from the road to the dam, retained in-vehicle state, registered stick movement and release, and quit after 415 gameplay frames. | Host-created checkpoint without assistance. No full drive, visual check or handheld run. |
| [Dev446 · M01](../reports/campaign/M01_READINESS.md) | On PSTV, objective 106 appeared after the beach conversation. Both EVA shortcuts selected the intended tab. Movement resumed and Quit completed. | Remote input from a beach autosave. No visual, audio or handheld confirmation. The new touch fix has host coverage only. |
| [Dev445 · M11](../reports/campaign/M11_READINESS.md) | PSTV reached the score screen, wrote rank 4, played the finale through its last decoded frame and returned to the menu. The unlock survived Quit. | Assisted late save. Six video frames dropped and the subtitle provider reported no subtitles. Picture and audible output remain unverified. |
| [Dev445 · M08](../reports/campaign/M08_READINESS.md) | PSTV loaded a previously rejected checkpoint. Control returned and the player moved before a clean exit. | The checkpoint was prepared with assistance after the prison yard. The handheld has no dev445 result. |
| [Dev444 · internal](../reports/campaign/M08_READINESS.md) | PSTV recorded short lateral walks and two M08 restarts. Control returned each time. | The player stayed near the starting area. Longer routes and physical completion remain open. |
| [Dev443 · M08](../reports/campaign/M08_READINESS.md) | Two PSTV sessions completed three restarts each. Free video memory stabilized after the first restart in both. | A wall limited forward travel to about 1.3 world units. |
| [Dev443 · internal](../reports/campaign/CLAUDE_INTEGRATION_REVIEW.md) | PSTV loaded an archived tutorial checkpoint. The scene resumed and the final objective became active when control returned. | The checkpoint was past the ladder. The final objective still needs to be completed on hardware. |
| [Dev442 · internal](../reports/campaign/M02_READINESS.md) | PSTV loaded a mid-cinematic M02 save through Load Game. Player control returned and the objective count advanced. | The save came from an assisted host setup. Normal M02 completion and the transition into M03 still need a player run. |
| [Dev442 · M08](../reports/campaign/M08_READINESS.md) | PSTV returned control after four death restarts. Free video memory was stable for the last three. | The player stayed at spawn. Repeated travel through the level needs a separate test. |
| [Dev440 · internal](../reports/campaign/M08_READINESS.md) | PSTV loaded one M08 save five times in a single launch. Free video memory held steady across the four EVA reloads. | These used the pause menu. |
| [Dev433](releases/A3.5-dev433.md) | On handheld, free video memory stabilized across eight stationary M08 restarts. Three moving runs lost at least 2 MB at the first restart. | A later sample reached 9.20 MB after two deaths, with incomplete restart logging. Repeat the same route to establish what remains allocated. |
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

[Report a problem from one playthrough](https://github.com/TheGh0stShip/RenegadeVita/issues/new?template=physical-test-report.yml). Tell me what you were playing on, where you were and what happened. If you remember the build or whether you loaded a save, add that too. Please keep saves, private logs and retail files local.

[Multiplayer limits](MULTIPLAYER.md) · [Evidence policy](EVIDENCE.md) · [Historical campaign captures](HISTORICAL_CAPTURE_CAMPAIGN.md) · [Build history](../CHANGELOG.md)

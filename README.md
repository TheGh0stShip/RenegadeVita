<img align="right" src="docs/media/brand/renegade-vita-icon.png" width="82" alt="Renegade Vita insignia">

# Renegade Vita

Play **Command & Conquer: Renegade** on PS Vita and PSTV using a native ARM port of the original EA/Westwood engine. This is an experimental campaign build, not a finished game release.

**[Download A3.5-dev541 · VPK · 6.48 MiB](https://github.com/TheGh0stShip/RenegadeVita/releases/download/A3.5-dev541/RenegadeVita-A3.5-dev541.vpk)**  ·  [Install guide](docs/INSTALLING.md)  ·  [Project site and file checker](https://thegh0stship.github.io/RenegadeVita/)  ·  [Release notes](docs/releases/A3.5-dev541.md)

**[Report a gameplay bug](https://github.com/TheGh0stShip/RenegadeVita/issues/new?template=physical-test-report.yml)** · [PS Vita and PSTV controls](docs/CONTROLS.md) · [Previous downloads](https://github.com/TheGh0stShip/RenegadeVita/releases)

I can only replay the campaign so many ways. If a door stays shut, a line of dialogue cuts out or a save puts you somewhere strange, tell me where you were and what you did just before it happened. Once is enough. Reports from later missions are especially useful.

Dev541 includes all 1,386 [precompiled fixed-function shader programs](docs/SHADERS.md). Install the VPK, keep the compiler module installed and bring your PC game files. The [cache ZIP](https://github.com/TheGh0stShip/RenegadeVita/releases/download/A3.5-dev541/RenegadeVita-ffp-6e7fe40-m28-w0-p1ebc26ded322.zip) is optional for developers.

> **Bring your own PC game files.** Back up your saves before updating. The [tutorial demo](https://github.com/TheGh0stShip/Renegade-Vita-Demo) is a separate project with a smaller data set.

## PS Vita gameplay

**M08 · Canyon approach** · [Dev538](reports/DEV538_MENU_AND_CLIFF.md)

https://github.com/user-attachments/assets/604ab962-120a-4981-a145-b2c1459c709e

These 20-second clips come from a physical Vita running the native port. The test route uses waypoint input. You can hear the stereo game audio and see the game’s own FPS counter in yellow. The USB capture runs at 59.94 frames per second. The game’s frame rate varies.

<details>
<summary><strong>Watch M09 in the laboratory and M04 on the ship</strong></summary>

**M09 · After the suit scene** · [Dev539](reports/DEV539_RENDERING_AND_ESCORTS.md)

https://github.com/user-attachments/assets/796c519b-b210-4295-8de3-2f70b8fc15e5

**M04 · From the stairs to the deck** · Dev532

https://github.com/user-attachments/assets/d04f971b-c547-456e-b8d3-1c702998f248

</details>

[Watch all three on the project site](https://thegh0stship.github.io/RenegadeVita/#footage) · [Open work across the port](reports/FULL_PORT_ISSUE_REVIEW.md)

These clips show internal builds. The current download is dev541.

## [Watch native PlayStation TV gameplay with sound](https://thegh0stship.github.io/RenegadeVita/#pstv)

[![Play the video of Armored Assault on a physical PlayStation TV](https://thegh0stship.github.io/RenegadeVita/dev483-pstv.jpg)](https://thegh0stship.github.io/RenegadeVita/#pstv)

Follow **Single Player → Load Game** into **Armored Assault (M02)** on a physical PSTV. Gameplay starts at **0:16**. Dev483 averaged **25.3 fps** in this shot. The video preserves all 522 gameplay frames and the game’s stereo sound effects and dialogue. Loading and the start of the checkpoint are trimmed.

[We repeated the same route with recording off](reports/DEV483_PSTV_VIDEO.md#how-the-same-route-ran-without-recording). During movement, the PSTV averaged **25.04 fps with recording and 25.15 fps without it**. Only the original movies use a 15 fps clock.

[Jump to gameplay at 0:16](https://thegh0stship.github.io/RenegadeVita/dev483-pstv-m02.mp4#t=15.691) · [Watch from the menu](https://thegh0stship.github.io/RenegadeVita/dev483-pstv-m02.mp4) · [Video on GitHub](https://github.com/TheGh0stShip/RenegadeVita/blob/gh-pages/dev483-pstv-m02.mp4) · [Recording details and frame timing](reports/DEV483_PSTV_VIDEO.md)

## Get playing

1. Check the [VPK checksum](https://github.com/TheGh0stShip/RenegadeVita/releases/download/A3.5-dev541/RenegadeVita-A3.5-dev541.vpk.sha256) and confirm the shader compiler is present at `ur0:/data/libshacccg.suprx`.
2. Copy your complete PC `Data` folder to `ux0:data/renegade/retail/Data/`. Put both [loose fonts](docs/INSTALLING.md#filesystem-boundary) **one folder above Data**. Stock Steam files work without TT or W3DHub.
3. Install the VPK in VitaShell. Launch Renegade Vita and choose Single Player. Use **Triangle** to interact, including when a ladder prompt says E.

[Controls](docs/CONTROLS.md) · [Troubleshooting](docs/TROUBLESHOOTING.md) · [Report a problem](https://github.com/TheGh0stShip/RenegadeVita/issues/new/choose)

## How far can I play?

The [engineering review](reports/DEV480_ADVERSARIAL_REVIEW.md) covers save protection and performance. The [M02 follow-up](reports/DEV484_OBJECTIVE_HUD.md) shows what happens when control returns after the scientist sequence.

**Dev541 is a campaign alpha.** It includes the [retail font and menu fixes](reports/DEV522_RETAIL_FONTS.md), updated campaign scripts and the [texture and audio changes](reports/DEV540_TEXTURES_AUDIO_AND_WEATHER.md). Copy [both original fonts beside Data](docs/INSTALLING.md#filesystem-boundary). The same VPK detects the console and chooses Vita or PSTV prompts in English.

The port remains in **alpha**. See the [campaign beta checklist](reports/campaign/BETA_READINESS.md) for the latest hardware tests and the [integration review](reports/campaign/CLAUDE_INTEGRATION_REVIEW.md) for assisted and unassisted pilot results.

On a physical Vita, campaign recordings now cover M13 through [Armored Assault (M02)](reports/DEV528_M02_DEPOT.md), [M03 and Stowaway (M04)](reports/DEV532_M03_OPEN_ROAD.md). The latest campaign sequence reached M05. Separate tests sampled M08 and M11. A full campaign run remains unverified. Expect slow sections on the ship and in the power plant, hitches around speech and combat, audio gaps during vehicle destruction and visual issues including the M01 waterfall.

| Build | What we verified |
| --- | --- |
| [Dev560 · Internal testing](reports/DEV560_MATCH_LOADING.md) | Two consoles completed Field → Walls → Field with eight bots. The native provider adds 23 TT script handlers. Long pauses during LAN play are still under investigation. |
| [Dev559 · Campaign loading](reports/DEV559_CAMPAIGN_LOADING.md) | The M09 lift on PS TV improved from 18.21 to 30.12 FPS over the first 480 frames. A PS TV rejoined a Vita host after two map changes with eight bots. |
| [Dev558 · PS TV host](reports/DEV558_LAN_AND_ACTIVITY.md) | A Vita rejoined a PS TV host with eight bots after Field → Walls → Field. Campaign testing traced a slowdown on the M09 lift to repeated loading updates. |
| [Dev557 · Bot drivers](reports/DEV557_BOT_DRIVERS.md) | Bots on both teams fired from vehicles in Practice on Vita and PSTV. With eight extra players, the profiled averages were 31.5 and 27.3 FPS respectively. Traffic and slow frames still need work. |
| [Dev556 · Paths and team play](reports/DEV556_MATCHES_AND_PATHS.md) | Both consoles entered Practice with 0, 8 and 24 added players. The [TT inventory](reports/TT_PATCH_INTEGRATION.md) covers 2,090 names. |
| [Dev541 · Current VPK](reports/DEV541_PLAYER.md) | Both consoles loaded an M05 save and returned to the menu through EVA. The handheld stayed at Quit once and exited cleanly on a repeat. [See the Vita screenshots](docs/HISTORICAL_SCREENSHOT_TIMELINE.md). |
| [Dev540 · Texture detail, audio and CPU cores](reports/DEV540_TEXTURES_AUDIO_AND_WEATHER.md) | The handheld used 40% less texture memory at the start of M04 and 20% less in M09. The shared M04 opening showed no clear FPS change. |
| [Dev539 · Textures and M09–M11](reports/DEV539_RENDERING_AND_ESCORTS.md) | Fixes incorrect texture layers, reduces peak DDS loading memory and addresses three mission events. The Vita reached both M09 keys. Evacuation, the M10 marker and the M11 ending still need hardware tests. |
| [Dev538 · Menus and the M08 cliff](reports/DEV538_MENU_AND_CLIFF.md) | Host tests cover Exit and Load before the first gameplay frame. On the Vita, Havoc cleared the bend in 7.5 seconds and reached the research facility. The run ended beyond the great lift. |
| [Dev536 · Campaign recordings](reports/DEV536_USB_CAMPAIGN.md) | The handheld finished M06 on dev534. The dev536 retest reached the war room sooner, then stalled at the stairs. PC recordings now check both audio channels. |
| [Dev535 · Weather test](reports/DEV535_WEATHER_PARTICLES.md) | Stowaway reached four stars on the first attempt, but ran below 20 FPS longer. The default build keeps dev534’s static lookup and weather storage. |
| [Dev534 · Gameplay performance](reports/DEV534_GAMEPLAY_PERFORMANCE.md) | Eight PS Vita recordings placed the slowest sustained sections on the M04 upper deck and in the M02 power plant. Static object lookups now reuse recent results. The [shader audit](docs/SHADERS.md#check-a-gameplay-run) checks each run for new programs. |
| [Dev522 · Fonts and controls](reports/DEV522_RETAIL_FONTS.md) | [PS Vita](reports/DEV522_RETAIL_FONTS.md#handheld-captures) and [PSTV](reports/DEV522_RETAIL_FONTS.md#pstv-captures) displayed all 15 styles, the HUD and EVA. The M03 radio and M05 guide fixes passed host tests. |
| [Dev520 · Dialogue and performance](reports/DEV520_DIALOGUE_AND_VISIBILITY.md) | Controlled PSTV runs recorded different second replies in M05 and M08. M03 averaged 36.56 FPS in motion and M11 averaged 25.98 FPS. |
| [Dev519 · M06 and shaders](reports/DEV519_LOOK_AND_OBJECTIVES.md) | The M06 checkpoint ran for 277 frames on PSTV and exited cleanly. Dev520 later confirmed that either panel clears both prompts in a quicksave. |
| [Dev518 · Dialogue and settings](reports/DEV518_CAMPAIGN_AND_SHADERS.md) | All nine M03–M11 saves loaded in fresh host processes. A short M11 walk on PSTV averaged 31.24 FPS over 51 moving intervals. |
| [Dev517 · Prisoner routes](reports/DEV518_CAMPAIGN_AND_SHADERS.md#dev517) | M08 now uses the authored exit paths. A separate M03 checkpoint ran for 296 frames on PSTV and exited cleanly. |
| [Dev516 · Collision queries](reports/DEV516_DENSE_GRID.md) | Preserved collision order in 674,744 host comparisons. The assisted campaign finished. The matched M11 walk slowed from 32.70 to 31.07 FPS on PSTV. [12-hour engineering report](reports/ENGINEERING_STATUS.md) |
| [Dev515 · Petra Canyon and speech preparation](reports/DEV515_PETRA_AND_SOUND.md) | Restored three M08 sequences, preserved inventory in new saves and reduced audio queue work. All 12 missions completed with assistance on the host. |
| [Dev514 · Petra Canyon and the airstrip](reports/DEV514_PETRA_AND_AIRSTRIP.md) | Restored the M08 helicopter handoff and M10 briefings. An assisted host run completed all 12 missions with no retries. |
| [Dev513 · EVA audio](reports/DEV513_EVA_AUDIO_AND_RENDERING.md) | Keeps mission audio paused during Quit and checks vertex layouts in place. All nine M03–M11 host reloads passed. |
| [Dev512 · campaign animation](reports/DEV512_ANIMATION_AND_EVACUATION.md) | Restored Gunner’s facial animation on the M05 host route, corrected M07 boarding and completed an assisted M03–M11 run. |
| [Dev511 · weather and rendering](reports/DEV511_WEATHER_AND_RENDERING.md) | Reduced late intervals on M11 from 26 to 9 and increased them on M03 from 20 to 25. |
| [Dev510 · loading and collision](reports/DEV510_LOADING.md) | Reduced median PSTV preparation to 600 ms at startup and on return. All five sessions exited cleanly. Late opening intervals rose from 36 to 46 of 595. |
| [Dev509 · frame pacing](reports/DEV509_FRAME_PACING.md) | Cut the frame 16–17 interval from 60.4 to 17.6 ms on M04 and 90.7 to 34.3 ms on M11. |
| [Dev508 · player build](reports/DEV508_PLAYER.md) | Fixes directional sound and restores volume after walking back into range. 6 PSTV tests covered the menu and five missions. Audio gaps and frame pacing remain open. |
| [Dev507 · console and campaign](reports/DEV507_HARDWARE.md) | Both PSTV rain checks improved. An assisted host repeat completed M03–M11 with no teleports or skipped goals. |
| [Dev507 · engine](reports/DEV507_ENGINE.md) | Restores the earlier rain queries, coordinates audio setup, reuses unchanged poses for attachment bounds and corrects the M11 loss display. |
| [Dev506 · hardware](reports/DEV506_HARDWARE.md) | The PSTV completed the M11 ending from a late checkpoint. Two M04 checks confirmed slower weather queries. |
| [Dev506 · engine](reports/DEV506_ENGINE.md) | The mixer waits for driver setup. M04 weather queries use less CPU time on host. M11 now guards escort warnings and late mission results. |
| [Dev505 · hardware](reports/DEV505_HARDWARE.md) | Both consoles contributed to nine mission checks. The new M04, M07 and M11 markers appeared on PSTV. M11 still averaged 28.19 FPS. |
| [Dev505 · engine and campaign](reports/DEV505_ENGINE.md) | The internal build aligns M04 extraction directions, restores M07 and M11 radar markers and reduces work when choosing scene detail. |
| [Dev504 · hardware](reports/DEV504_HARDWARE.md) | Nine timing sessions on both devices ended cleanly. The M09 stall did not recur. M04 weather and M11 pacing remain open. |
| [Dev504 · engine](reports/DEV504_ENGINE.md) | The loader prepares a missing effect texture earlier. The engine reduces weather calculations and fixes a sound restoration issue. |
| [Dev503 · console checks](reports/DEV503_HARDWARE.md) | Eight checkpoint sessions on Vita and PSTV exited cleanly. M09 still paused briefly at the start and M11 ran below 30 FPS. |
| [Dev503 · engine](reports/DEV503_ENGINE.md) | The internal build reduces work in the renderer, collision tests and audio provider. M11 still runs below 30 FPS in the opening test. |
| [Dev502 · nine PSTV checkpoints](reports/DEV502_CAMPAIGN_TIMING.md) | M03 through M11 loaded, opened EVA and quit cleanly. The M11 opening ran below 30 FPS. Full mission progression remains unverified. |
| [Dev502 · hardware](reports/DEV502_HARDWARE.md) | Both devices ran M03. PSTV resumed M10 and showed objective 1003. The M11 test compared two rendering settings. |
| [Dev502 · diagnostic](reports/DEV502_SCENE_LOADING.md) | Restored two particle effects and the M03, M09 and M10 transport animation in host asset tests. Both assisted campaign replays ended in escort failures. |
| [Dev501 · hardware](reports/DEV501_HARDWARE.md) | Both devices loaded M03, moved and quit through EVA. PSTV resumed an M10 conversation and displayed the expected objective. The stationary M08 test reached 10,800 frames with 12.14 MB of video memory free. |
| [Dev501 · diagnostic](reports/DEV501_CAMPAIGN_AUDIO_AND_RENDERING.md) | Fixed M06 and M11 animation requests and delayed hidden EVA previews. Long audio streams use less memory. All 26 large archive files matched the full decoder on the host. |
| [Campaign, movies and graphics](reports/BETA_TEXTURES_AND_PLAYBACK.md) | M09 now credits the evacuation before victory. Host tests covered M06 and M08 bonus totals, DXT3 textures and movie audio. The ARM build linked. Escort reliability remains open. |
| [Earlier engine work](reports/BETA_CAMPAIGN_AND_ENGINE.md) | The host credits M08’s final objective. Priority dialogue, campaign notices, texture decoding and sound caching changed. |
| [Dev500 · internal](reports/DEV500_ENGINE_AND_CAMPAIGN.md) | Reworked mesh, settings and audio memory. Improved weather and spatial queries. Fixed EVA map scrolling and shared radar markers. The full campaign still needs testing. |
| [Dev498 · internal](reports/DEV498_CAMPAIGN_ESCORT.md) | Fixed the M04 prisoner rally and M03/M05 objective guidance. An assisted host run finished M03–M11 at 33 ms per step. The 16 ms run ended in M06. |
| [Dev497 · internal](reports/DEV497_CAMPAIGN_OBJECTIVES.md) | Fixed objectives in M06, M10 and M11. Separate assisted host checks covered M03 travel, seven mission transitions and the finale at 16 ms. At 33 ms the player died before the first contact in M05. |
| [Dev496 · internal](reports/PERFORMANCE_HYPOTHESIS_LEDGER.md#dev496-mapped-textures) | The renderer batches reflections and transformed textures. Host comparisons matched the original coordinates. In-game timing remains open. |
| [Dev495 · internal](reports/PERFORMANCE_HYPOTHESIS_LEDGER.md#dev495-renderer) | The renderer skips redundant GL calls and visibility calculations. All 209,260 host visibility checks matched. Console performance remains unmeasured for this build. |
| [Dev494 · internal](reports/DEV494_DAM_WALK.md) | On PSTV the M02 dam walk rose from 25.52 to 26.57 FPS. Only three of 21 seconds reached 30 FPS. From a later checkpoint, the game finished M02 and saved on the M03 beach. |
| [Dev493 · diagnostic](reports/DEV493_WEATHER_PARTICLES.md) | Weather work fell 17.4% in one fixed PSTV view of the M02 dam. The game went from 23.68 to 24.30 FPS. |
| [Dev491 · internal](reports/DEV491_ANALOG_CONTROLS.md) | Gentle strafing and small camera turns worked on PSTV. Equal forward and right input moved the player at 45.25° from forward, up from 12.36°. |
| [Dev490 · internal](reports/DEV490_SOUND_LOADING.md) | PSTV reached M03 with 99 sound files ready, up from 79 on dev489. The beach walk averaged 30.9 fps, down from 32.8 in the earlier run. |
| [Dev489 · internal](reports/DEV489_PLAYER_BUILD.md) | From an M02 checkpoint, PSTV reached the score screen, played the full briefing, saved in M03 and accepted movement on the beach. |
| [Dev488 · diagnostic](reports/DEV488_MOVIE_FRAMING.md) | Square switched movies between full screen and the original 4:3 picture. The menu and game kept their full width. |
| [Dev487 · diagnostic](reports/DEV487_COMBAT_CAMERA.md) | PSTV captures in M02 and M03 show more scenery at the sides with the same vertical framing. |
| [Dev486 · diagnostic](reports/DEV486_LEVEL_HELP.md) | The M03 beach on PSTV was clear of M02’s completion message. |
| [Dev485 · diagnostic](reports/DEV485_MOVIE_PLAYBACK.md) | PSTV finished M02, played the briefing and accepted movement in M03. The test started from a checkpoint. |
| [Dev484 · diagnostic](reports/DEV484_OBJECTIVE_HUD.md) | On PSTV, all 11 M02 markers fit on screen and Select cycled back to the first. |
| [Dev481 · diagnostic](reports/DEV481_CINEMATIC_LOADING.md) | On PSTV, the M02 loading screen resolved 77 of 91 animation requests, up from 73. The camera briefly faced a wall before the rooftop objective. |
| [Dev480 · comparison](reports/DEV480_CAMERA_NORMALS.md) | Reusing camera transforms reduced time spent on fallback draws. The full frame was slightly slower. |
| [Dev479 · comparison](reports/DEV479_BATCH_COLORS.md) | At the M02 dam on PSTV, timed work averaged 41.90 ms with the default colour cache and 42.21 ms when mixed batches bypassed it. Keep the player default. |
| [Dev478 · internal](reports/DEV478_PROFILE_DELETION.md) | The host preserved both profiles when Delete failed. PSTV loaded the surviving profile and moved in M02 using a secondary binding. |
| [Dev477 · internal](reports/DEV477_CONTROL_RECOVERY.md) | With a missing custom profile, the player could still move and stop in M02 on PSTV. Quit preserved the profile list. |
| [Dev476 · comparison](reports/DEV476_INDEXED_RENDER.md) | At the M02 dam on PSTV, timed work averaged 41.11 ms with the original draw and 40.68 ms with sequential batches. |
| [Dev475 · internal](reports/DEV475_CONTROL_PROFILES.md) | Deleting an earlier control profile keeps the current one selected. Unchanged settings stayed intact through M02 and Quit on PSTV. |
| [Dev474 · comparison](reports/DEV474_WEATHER_RENDER.md) | At the dam on PSTV, timed work averaged 41.27 ms with the original draw and 41.25 ms with camera reuse. The player default stays unchanged. |
| [Dev473 · internal](reports/DEV473_SAVE_ORDER.md) | A delayed quicksave can no longer direct the next quicksave back onto a newer manual overwrite. |
| [Dev472 · internal](reports/DEV472_LOAD_GAME.md) | Load Game checks the saved mission and its level file before leaving the current game. If the check fails, choose another save or return to play. |
| [Dev470 · test](reports/DEV470_SKIN_COLORS.md) | The M02 dam still ran below 30 FPS on PSTV. The experimental character renderer stays off by default. |
| [Dev469 · internal](reports/DEV469_SAVE_RECOVERY_AND_M02.md) | Save Game and Load Game protect unresolved backups. If you see **Save recovery**, choose another slot. The extra visibility scan now runs only during profiling. |
| [Dev468](reports/DEV468_MANUAL_QUICKSAVE.md) | If you overwrite quicksave A or B in Save Game, the next quicksave uses the other slot. Choose Empty Slot to keep a save outside rotation. |
| [Dev467](reports/DEV467_EVA_OBJECTIVES.md) | Select + Down opens the current HUD objective. Use Up and Down to read other objectives. Map checks the current position of attached targets. |
| [Dev466](reports/DEV466_QUICKSAVE_FEEDBACK.md) | A quicksave after death on PSTV reached the campaign message window before the Restart dialog. Save results leave mission hints available. Screen readability remains open. |
| [Dev465 · internal](reports/DEV465_NATIVE_DISPLAY.md) | The original text display ran on PSTV. Restart returned control in M03 and EVA listed two objectives. A host test confirmed a deferred save cannot overwrite the checkpoint after Restart. |
| [Dev464 · internal](reports/DEV464_AUTOSAVE_WARNING.md) | After a failed M03 autosave on PSTV, the campaign window accepted one warning and the old save stayed intact. Screen readability still needs review. |
| [Dev463 · internal](reports/DEV463_SAVE_RECOVERY.md) | Startup can put a readable backup in a free manual slot when both versions survive an interrupted overwrite. The newer file stays in place. |
| [Dev462 · internal](reports/DEV462_NATIVE_AUTOSAVE.md) | Campaign autosaves can finish in the background. On PSTV, a fresh launch loaded the new M03 autosave with control on the first frame. |
| [Dev461 · follow-up](reports/DEV461_CAMPAIGN_CONTINUITY.md) | PSTV restored an M03 save after a cold launch. The host reached M04 by reloading selected saves. A continuous unassisted run remains open. |
| [Dev461 · internal](reports/DEV461_RANK_RECOVERY_AND_M02.md) | The score screen can reopen a temporarily inaccessible rank file on retry. On PSTV, choosing No after two failed writes preserved the original rank through a cold launch. |
| [Dev460 · internal](reports/DEV460_ZONE_AND_RANK_RETRY.md) | If a mission rank fails to save, the score screen offers a retry. PSTV retried a failed rank write and kept M02 rank 2 and M13 rank 3 after a cold launch. |
| [Dev459 · internal](reports/DEV459_PROFILE_RECOVERY.md) | Protects progress when a profile backup cannot be restored. All four new unassisted host campaigns reached M02. None finished it. |
| [Dev458 · internal](reports/DEV458_SAVE_IDENTITY.md) | Three host runs earned the correct rank with the starting save kept, removed or replaced. See the [eight-hour review and beta plan](reports/DEVELOPMENT_2026-12-28_0708.md). |
| [Dev457 · internal](reports/DEV457_RESTART.md) | PSTV restarted M03 after player death and showed the first objective in EVA. The test pilot now drops vehicle paths when returning to walking. |
| [Dev456 · internal](reports/DEV456_LOAD_REQUEST.md) | Cross now submits one request for a save. PSTV suppressed duplicate callbacks on both the first M07 load and a reload after mission failure. |
| [Dev455 · internal](reports/DEV455_LOAD_RECOVERY.md) | PSTV needed one Quit after cancelling Load Game in both the M03 death dialog and the M07 mission failure dialog. The host verified checkpoint reloads across two campaign transitions. |
| [Dev454 · internal](reports/DEV454_DEATH_RECOVERY.md) | PSTV rejected an M03 quicksave during death before the popup appeared. No save changed. An older host checkpoint led to an M02 win and entry into M03. |
| [Dev453 · internal](reports/DEV453_RECOVERY.md) | PSTV saved and reloaded M03 at 45 health. The host rejected saves during death. |
| [Dev452 · internal](reports/DEV452_SAVE_VALIDATION.md) | PSTV saved M03 to slot 02, preserved slot 01 and reloaded slot 02. All 12 host maps recovered interrupted saves with script events pending. |
| [Dev451 · internal](reports/DEV451_SAVE_MENU.md) | PSTV created and cold-loaded a manual M02 save with both keys and all 23 objectives. The host also verified protection against deleting a pending quicksave. |
| [Dev450 · M02](reports/campaign/M02_READINESS.md) | PSTV returned control after the scientist sequence. The native save confirmed 201 completed and 205 pending. |
| [Dev450 · internal](reports/DEV450_SAVE_RECOVERY.md) | PSTV restored a missing M03 save at startup and loaded it through the original menu. All 12 campaign maps passed an interrupted-save test on the host. |
| [Dev449 · M03](reports/campaign/M03_READINESS.md) | A cold PSTV launch restored both opening objectives. Both quicksave slots preserved them. |
| [Dev449 · internal](reports/campaign/M02_READINESS.md) | PSTV loaded an older host save and saved twice across two launches. Both native saves loaded back on the host. |
| [Dev448 · M02 to M03](reports/campaign/M02_READINESS.md) | From a late save on PSTV, one forward input finished M02. The game saved rank 2, played the briefing and returned control in M03. |
| [Dev447 · M02](reports/campaign/M02_READINESS.md) | On PSTV, Triangle triggered the original vehicle exit after loading a save. Play resumed from EVA and the player moved on foot. |
| [Dev447 · internal](reports/DEV447_QUICKSAVE_ROTATION.md) | On PSTV, a failed preference update left the newest M02 quicksave intact. After a fresh launch the next save went to the other slot. |
| [Dev446 · M02](reports/campaign/M02_READINESS.md) | PSTV loaded a host checkpoint with the player still in the vehicle, registered movement input and exited cleanly. The route to the dam remains open. |
| [Dev446 · M01](reports/campaign/M01_READINESS.md) | PSTV registered the first beach objective, opened Objectives and Map, resumed twice and quit cleanly. Separate unassisted host runs reached M02 after retries. |
| [Dev445 · M11 ending](reports/campaign/M11_READINESS.md) | From an assisted late save, PSTV finished M11, saved the rank and movie unlock, played the finale to its end and returned to the menu. Six frames dropped. |
| [Dev445 · internal](reports/campaign/M08_READINESS.md) | PSTV loaded the same M08 save that dev444 rejected. Player control returned and the game exited cleanly. |
| [Dev444 · internal](reports/campaign/M08_READINESS.md) | PSTV returned control after two M08 death restarts with short lateral walks. Longer travel and normal mission completion remain open. |
| [Dev443 · internal](reports/campaign/CLAUDE_INTEGRATION_REVIEW.md) | PSTV resumed a late tutorial save through Load Game. Control returned as the final objective became active. |
| [Dev442 · internal](reports/campaign/M08_READINESS.md) | PSTV recovered an M02 cinematic save and completed four stationary M08 death restarts. |
| [Dev433 · prerelease](docs/releases/A3.5-dev433.md) | PSTV completed M13 unassisted. On handheld, M08 free video memory stabilized after a stationary restart but fell further on moving routes. |
| [Dev419 · previous download](docs/releases/A3.5-dev419.md) | On a physical Vita, Triangle paused startup checks and X continued to the main menu. The saves and existing shader cache were unchanged. |
| [Dev285 · physical Vita](reports/DEV287_STATIC_ALPHA.md) | The menu logo appeared and M02 resumed from a quicksave. Glass, lift floors and gantries disappeared in some views. |
| [Dev265 · physical Vita](reports/DEV265_PHYSICAL_CAMPAIGN.md) | Reached M02, made a quicksave and returned to LiveArea through Quit. |
| [Dev269 · campaign test](reports/DEV269_PHYSICAL_CAMPAIGN.md) | Loaded M02 from a quicksave. Frame spikes and intermittent silence persisted. |
| [Dev282 · startup](reports/DEV282_PHYSICAL_STARTUP.md) | Both opening movies, menu activation and clean Quit on Vita. |

A3.1.4 remains the accepted M00 baseline. [Current status](docs/CURRENT_STATUS.md) separates release features, development changes and hardware results. [Multiplayer](docs/MULTIPLAYER.md) is experimental.

## Visual evidence, honestly presented

The [historical screenshot timeline](docs/HISTORICAL_SCREENSHOT_TIMELINE.md) covers **147 numbered builds plus A3.1**. Follow the dev541 handheld test from Load Game to EVA, [find a mission by console](docs/HISTORICAL_SCREENSHOT_TIMELINE.md#current-capture-completeness) or browse the [gameplay gallery](docs/HISTORICAL_SCREENSHOT_TIMELINE.md#quick-gameplay-view).

| PS Vita · dev541 | PSTV · dev505 | PS Vita · dev539 |
| --- | --- | --- |
| [![M05 Civilian Resistance encounter on PS Vita](docs/history/campaign-captures/dev541-m05.png)](docs/HISTORICAL_SCREENSHOT_TIMELINE.md) | [![M10 entrance](docs/history/campaign-captures/dev505-m10-entrance.png)](reports/DEV505_HARDWARE.md) | [![M09 laboratory](docs/history/campaign-captures/dev539-m09.png)](https://thegh0stship.github.io/RenegadeVita/#footage) |

[Physical Vita footage and emulator clips](https://thegh0stship.github.io/RenegadeVita/#footage) · [Capture methods](docs/EVIDENCE.md)

<details>
<summary>Earlier Vita captures and diagnostics</summary>

The dev87 recorder stills are historical evidence, not acceptance proof.

[![Historical dev202 Practice gameplay in Vita3K](docs/media/vita3k/dev202-practice-gameplay.png)](https://thegh0stship.github.io/RenegadeVita/#footage)

<table>
<tr>
<td width="25%"><img src="docs/history/screenshots/a31-vita-log-select-capture-f2278.png" width="210" alt="A3.1 early visible M00 world"><br>A3.1 — early visible M00 world</td>
<td width="25%"><img src="docs/history/screenshots/a35-dev5-walk-manual.png" width="210" alt="A3.5-dev5 manual M00 movement"><br>Dev5 — manual M00 movement</td>
<td width="25%"><img src="docs/history/screenshots/a35-dev13-selected-frame.png" width="210" alt="A3.5-dev13 material-defect route frame"><br>Dev13 — material-defect route frame</td>
<td width="25%"><img src="docs/history/screenshots/a35-dev86-vita-original-loading-screen-level-ready-t119137636-annotated.png" width="210" alt="A3.5-dev86 diagnostic loading frame with absent UI labels"><br>Dev86 — diagnostic loading frame, not gameplay</td>
</tr>
</table>

<table>
<tr>
<td width="33%"><img src="docs/history/screenshots/a35-dev87-vita-recorder-m00-exterior-npc-t0040s.png" width="260" alt="A3.5-dev87 recorder-derived exterior NPC encounter"><br>Dev87 — recorder-derived exterior M00 evidence</td>
<td width="33%"><img src="docs/history/screenshots/a35-dev87-vita-recorder-m00-warfactory-door-t0080s.png" width="260" alt="A3.5-dev87 recorder-derived war-factory door approach"><br>Dev87 — recorder-derived war-factory approach</td>
<td width="33%"><img src="docs/history/screenshots/a35-dev87-vita-recorder-m00-interior-console-t0120s.png" width="260" alt="A3.5-dev87 recorder-derived M00 interior console"><br>Dev87 — recorder-derived interior M00 evidence</td>
</tr>
</table>

</details>

## Work on the port

Start with the [developer quickstart](docs/QUICKSTART.md), then read the [engine architecture](docs/ARCHITECTURE.md), [build guide](docs/BUILDING.md) and [contribution guide](CONTRIBUTING.md). Keep the upstream source pristine. The original engine owns gameplay, AI, physics, rendering decisions and networking.

[Changelog](CHANGELOG.md) · [Roadmap](reports/MILESTONE_ROADMAP.md) · [Open issues](https://github.com/TheGh0stShip/RenegadeVita/issues) · [Versioning](VERSIONING.md)

## License and retail data

Continuing the PS Vita or PlayStation TV port? [Fork Renegade Vita](https://github.com/TheGh0stShip/RenegadeVita/fork)
and follow the [credit guidelines for contributors and AI agents](port/AGENTS.md).

The released Renegade source carries [GPLv3](LICENSE) plus
[EA's additional terms](EA-SOURCE-LICENSE.md). Project-authored port source
and modifications to that covered work follow those terms; the
[license scope](LICENSE-NOTICE.md) distinguishes retail data, third-party
libraries and captured media. You must supply your own retail data at
`ux0:data/renegade/retail/Data/`. User state lives under
`ux0:data/renegade/user/`; downloaded TTFS packages are separate at
`ux0:data/renegade/cache/ttfs/`.

See [NOTICE.md](NOTICE.md), [CONTRIBUTING.md](CONTRIBUTING.md), and
[SECURITY.md](SECURITY.md) before contributing or sharing diagnostics.

[![Repository visitors](https://hits.sh/github.com/TheGh0stShip/RenegadeVita.svg?label=repo%20visitors&color=d4473c&labelColor=38474a)](https://hits.sh/github.com/TheGh0stShip/RenegadeVita/)

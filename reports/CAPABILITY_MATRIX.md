# Capability matrix

## January 2, 2027 UTC · Dev560

[Dev560](DEV560_MATCH_LOADING.md) passed 84 host match rounds and two physical LAN sessions on Field and Walls. The native script provider links 1,741 factories. Of 2,090 TT core names, 117 match and 113 also match the parameter declaration. Console profiling still shows long frames during play.

## January 2, 2027 UTC · Dev559

[Dev559](DEV559_CAMPAIGN_LOADING.md) separates campaign texture preparation from multiplayer updates. Three M09 starts on PS TV and three M11 starts on Vita exceeded 30 FPS. Both remain below the frame pacing target. A PS TV client rejoined a Vita host after rotation. This covers both console host directions across two builds.

## January 2, 2027 UTC · Dev558

| [Dev558](DEV558_LAN_AND_ACTIVITY.md) evidence | Remaining check |
| --- | --- |
| A Vita rejoined a PS TV after leaving Walls and waiting for Field. Both consoles counted two people and eight bots. | Reverse the host and client roles. Check with a stock PC. |
| In 168 paired host rounds, stops within ten units of a harvester fell from 27 to 13. | Review Volcano close approaches and the three one-sided Hourglass rounds. |
| PS TV M09 and Vita M11 averaged 16.66 and 29.74 FPS over the first 480 profiled frames. | Prevent extra campaign updates during loading and measure both checkpoints again. |

## January 2, 2027 UTC · Dev557

| [Dev557](DEV557_BOT_DRIVERS.md) evidence | Remaining check |
| --- | --- |
| Vita and PS TV recorded vehicle fire by bots on both teams in Practice with eight and 24 added players. | Retest congested roads on Field and Mesa. Both consoles missed the frame time target with eight bots. |
| The PS TV hosted Field and rotated to Walls with a Vita and eight bots. | Correct the failed rejoin after a settings reload and try both hosting directions. Verify the stock PC pairing separately. |

## December 31, 2026

| Evidence on [dev522](DEV522_RETAIL_FONTS.md) | Remaining check |
| --- | --- |
| Both packaged retail fonts loaded on both PS Vita and PSTV. All 15 styles appeared in the sample frame and the menu, loading screen, HUD and EVA displayed text. | Verify translations, extended characters and long dialogue in ordinary play on both systems. |
| On the host, all 400 text layouts matched the reference. Rebinding kept pending options and both mission interaction probes passed. | Test reassignments, the M03 radio and M05 hold orders on hardware. |

| Evidence on [dev520](DEV520_DIALOGUE_AND_VISIBILITY.md) | Remaining check |
| --- | --- |
| PSTV saved second replies from an M05 civilian and M08 prisoner. Both M06 panels completed 609 and disabled both prompts. M10 credited both gate orders. | Hear the dialogue and check the HUD on an ordinary approach. Verify M07 and M08 survival. |
| Up and down reversed in six PSTV runs with the two dev433 profiles. Right kept the same turn direction. | Check the dev419 touch path on both systems. |
| The host preserved 272,040 visibility results. M03 and M11 improved in the opening sample on PSTV. | Inspect visibility in motion. M11 averaged 25.98 FPS while moving. |

## December 30, 2026

[Dev519](DEV519_LOOK_AND_OBJECTIVES.md) · Host tests confirmed both M06 interactions and 60 camera direction cases. On PSTV an M06 save loaded and the game exited cleanly after 277 frames. [Dev518](DEV518_CAMPAIGN_AND_SHADERS.md) logged 240 M11 frames on PSTV. Both published VPKs contain precompiled shaders.

## December 29, 2026

| Evidence | Remaining check |
| --- | --- |
| [Dev516](DEV516_DENSE_GRID.md) matched 674,744 ordered queries, nine host reloads and the previous campaign outcomes. [Dev515](DEV515_PETRA_AND_SOUND.md#m10-resume) confirmed M10 Resume with both log settings. | M11 movement slowed to 31.07 FPS on PSTV. Repeat on level ground and verify normal mission entry and a complete handheld campaign. |
| [Dev515](DEV515_PETRA_AND_SOUND.md) passed the assisted host campaign, three M08 mid-flight continuations and 11 strict new-save comparisons. PSTV loaded the M08 in-flight save and exited cleanly. | Verify the M08 canyon sequences and prison drop triggers during ordinary play. Recheck M10 Resume, unassisted campaign progression, M03 and M11 performance in motion and compatibility with older saves. |
| [Dev514](DEV514_PETRA_AND_AIRSTRIP.md) passed the full assisted host campaign and all nine baseline reloads. M08 reached its second patrol. M10 registered one pending secondary objective in both zone orders. | Check the M08 helicopter and M10 briefings during ordinary traversal, resolve five strict inventory mismatches, and measure M03 and M11 during movement. Verify M07 evacuation and the two M08 troop drop triggers. The full host campaign required assistance. |
| [Dev513](DEV513_EVA_AUDIO_AND_RENDERING.md) verified the original audio mixer on host and matched every input byte in the shader cache tests. | Compare ordinary EVA Resume and Quit on PSTV, measure M03 and M11 during movement and check M07 recruitment and loss. The M08 escort receiver and troop drop triggers remain unresolved. The 143 registry misses include 104 names counted across superseded models and 39 animation lookups with absent hierarchies. |
| [Dev512](DEV512_ANIMATION_AND_EVACUATION.md) restored M05 facial motion and prevented duplicate M07 arrivals. The assisted host route cleared all nine missions at 33 ms. | Check M05 facial motion against speech and M07 evacuation through ordinary interaction on hardware. Two M08 drop scripts animate when invoked, but their campaign trigger is unconfirmed. The remaining 143 failed registry checks span 13 names. Physical frame pacing, audio and campaign acceptance remain open. |
| [Dev511](DEV511_WEATHER_AND_RENDERING.md) reduced late intervals on M11 from 26 to 9 and increased them on M03 from 20 to 25. | M03 missed 25 of 119 intervals, up from 20. The M11 checkpoint still exceeded 33.333 ms. M04 needs a short warm-up run. A simulated M08 pause advanced facial animation ahead of the dialogue clock. M08 also recorded a silent block on exit and the intro before M05 dropped one frame. |
| [Dev510](DEV510_LOADING.md) reduced median PSTV preparation to 600 ms at startup and on return. All five sessions exited cleanly. Late opening intervals rose from 36 to 46 of 595. | M03 and M11 had 20 and 26 late opening intervals. The first recorded frame on M04 took 87.179 ms. Two intro frames dropped before M03. Host memory after repeated restarts still rose. |
| [Dev509](DEV509_FRAME_PACING.md) cut the frame 16–17 interval from 60.4 to 17.6 ms on M04 and 90.7 to 34.3 ms on M11. | M03 had 19 late opening intervals and M11 had 17. M11’s mixer sent one silent block while loading. |
| [Dev508](DEV508_PLAYER.md) passed 22 spatial mixer checks, nine host reloads and 6 PSTV menu and restoration checks. | Investigate the frame 16 delay and 2 silent audio blocks. Normal campaign completion remains open. |
| [Dev507 console and campaign results](DEV507_HARDWARE.md) include six PSTV sessions and a complete assisted M03–M11 host sequence. | Verify unassisted progress, player audio, long sessions and visible motion. |
| [Dev507](DEV507_ENGINE.md) passed nine host reloads, the M11 loss display check and three late victories. | Check attachment motion and ordinary escort play. |
| [Dev506 hardware](DEV506_HARDWARE.md) recorded 2,082 frames across six missions and a separate M11 finale from a late checkpoint. | Restore the previous M04 weather traversal. Check player audio startup and normal escort progress. |
| [Dev506](DEV506_ENGINE.md) passed M03–M11 host reloads and M11 finale replays at three simulation rates. The audio worker now waits for driver setup. | Check audible playback and visible lighting in normal play. |
| [Dev505 hardware](DEV505_HARDWARE.md) recorded 3,914 timing frames in nine missions. The M04, M07 and M11 markers appeared at the predicted locations on PSTV. | Confirm the full routes, audio and sustained performance. Repeat M07’s interrupted menu exit. |
| [Dev505](DEV505_ENGINE.md) fixed M04, M07 and M11 guidance and matched all 18 host detail traces. | Older saves can retain their previous markers. |
| [Dev504 hardware](DEV504_HARDWARE.md) recorded nine clean timing sessions on six missions across both consoles. | Continue M04 weather, M11 rendering and audio checks under sustained load. |
| [Dev504](DEV504_ENGINE.md) prepared all 28 pictures in 18 M03–M11 loads. Five sound restoration cases played and ended correctly on host. | Confirm restored sounds by listening during play. |
| [Dev503 hardware](DEV503_HARDWARE.md) recorded eight clean exits across six missions on handheld and PSTV. | Investigate the repeated M09 delay and M11 frame cost. Check pictures and sound in play. |
| [Dev503](DEV503_ENGINE.md) matches the original triangle results on 88,321 inputs. Each of 18 host loads across M03–M11 prepared all 27 surface decal pictures. | Check visual results with representative effects. |
| [M03–M11 on dev502](DEV502_CAMPAIGN_TIMING.md) reached EVA in all nine checkpoint sessions. The M06 host check verified single activation for zones 2, 3 and 8. | Check sustained M11 performance, weather startup, audio contention, normal escort play and collapse visuals. |
| [Physical dev502](DEV502_HARDWARE.md) completed M03 movement on both consoles and confirmed M10 dialogue and objective state on PSTV. The [full scan](campaign/DEV502_ASSET_CORPUS.md) recovered three entries per map. | Investigate slow M11 mesh submission, outstanding animation names and actual campaign progression. |
| [Dev502](DEV502_SCENE_LOADING.md) reduced missing registry lookups from 16 to 3 across 24 requests and passed both M10 and M11 checkpoint comparisons. | Check the fire animations, escort outcomes, moving frame times and on-screen presentation. |
| [Physical dev501](DEV501_HARDWARE.md) restored M03 on both devices and displayed the M10 conversation and objective state on PSTV. | Check normal mission progression and a moving late-game scene. |
| [Dev501](DEV501_CAMPAIGN_AUDIO_AND_RENDERING.md) passed native packaging, EVA callback tests and comparison of 17,083,611 audio frames. | Confirm the new M06 and M11 effects and check sustained audio and GPU behavior. |
| [M09 host checks](BETA_TEXTURES_AND_PLAYBACK.md) passed evacuation and escort reload with all four primary objectives complete. M06 and M08 score totals survived a partial reload. | Check HUD, score screen and unassisted escort outcomes. |
| Native DXT layout matched 1,200 reference cases. Mocked playback covered final drain, skip and resume. | Confirm native alpha, texture memory use, audio sync and final frame. |
| [M08 host checks](BETA_CAMPAIGN_AND_ENGINE.md) passed a handoff and two reloads with objective 805 pending before victory and credited afterward. | Confirm HUD direction, range and EVA history visually. Recheck natural campaign progression. |
| Host tests covered speaker handoffs, localized warnings and the texture and audio memory paths. | Measure native audio timing, texture uploads and heap pressure. |

## December 28, 2026

| Evidence | Remaining check |
| --- | --- |
| [Dev500](DEV500_ENGINE_AND_CAMPAIGN.md) · Sparse caches, streaming, spatial queries and map bounds passed host checks. Assisted 33 ms runs cleared M03–M10 and M07–M11 separately. | Establish reliable continuous and unassisted play. Check native heap peaks, graphics pools, frame pacing and HUD output. |
| [Dev498](DEV498_CAMPAIGN_ESCORT.md) · M04 rescue succeeded after M03 at 16, 33 and 50 ms. A continuous assisted run cleared M03–M11 at 33 ms. | Verify M06 and M07 escorts at 16 ms and establish unassisted play. |
| [Dev494](DEV494_DAM_WALK.md) · On PSTV the M02 dam walk rose from 25.52 to 26.57 FPS. Only three of 21 seconds reached 30 FPS. From a later checkpoint, the game finished M02 and saved on the M03 beach. | Repeat the slowest leg, cover the M02 lift and front door, continue past the M03 beach and check the handheld. |
| [Dev493](DEV493_WEATHER_PARTICLES.md) · Weather work fell 17.4% in one fixed PSTV view of the M02 dam. The game went from 23.68 to 24.30 FPS. | Repeat the fixed view and walk on handheld. |
| [Dev491](DEV491_ANALOG_CONTROLS.md) · In M02 on PSTV, gentle strafing worked both ways. The diagonal changed from 12.36° to 45.25°. | Check stick drift and driving on both devices. |
| [Dev490](DEV490_SOUND_LOADING.md) · The PSTV entered M03 with 99 files ready and marked 18 requests late through frame 600. The comparable dev489 counts were 79 and 26. | Verify the end of the fifth spoken line in a longer stereo recording. |
| [Dev489](DEV489_PLAYER_BUILD.md) · PSTV completed M02 from a checkpoint and opened M03 with recording and development checkpoints off. | Check the lift route and play through M03 in one session. Repeat on handheld. |
| [Dev488](DEV488_MOVIE_FRAMING.md) · Six 4:3 movie stills on PSTV had 117 black pixels on each side. Full width returned on demand. | Check handheld controls, captions with matching data and gallery playback. |
| [Dev487](DEV487_COMBAT_CAMERA.md) · PSTV captures in M02 and M03 show more scenery at the sides with the same vertical framing. | Check handheld framing, close walls, camera motion and visibility at the new edges. |
| [Dev486](DEV486_LEVEL_HELP.md) · The M03 beach on PSTV was clear of M02’s completion message. | A separate PSTV run verified Quit on dev486. Repeat on handheld. |
| [Dev485](DEV485_MOVIE_PLAYBACK.md) · PSTV finished M02, played the briefing and accepted movement in M03. | Check the lift route and repeat the transition on handheld. |
| [Dev484](DEV484_OBJECTIVE_HUD.md) · On PSTV, all 11 M02 markers fit on screen and Select cycled back to the first. Four host checkpoint runs continued into M03. | Compare the wall view with retail and check the handheld HUD. |
| [Dev481](DEV481_CINEMATIC_LOADING.md) · M02 on PSTV resolved 77 of 91 cinematic animation requests. Camera control returned before the rooftop move. | Check the two drops in play on both devices. |
| [Dev480](DEV480_CAMERA_NORMALS.md) · At the M02 dam, PSTV fallback drawing fell from 3.498 to 3.341 ms per frame. Mean time inside the game loop rose from 41.90 to 42.22 ms. | Check frame pacing on moving views and handheld. |
| [Dev479](DEV479_BATCH_COLORS.md) · The normal cache stays on. Mixed vertex gathering took 0.570 ms per frame and fallback drawing took 3.498 ms. | Test camera normal and reflection transforms. Check moving views and handheld frame times. |
| [Dev478](DEV478_PROFILE_DELETION.md) · A refused delete preserved the row and bindings on the host. PSTV loaded the survivor and moved using its secondary binding. | Check Delete and its warning on both devices. Repeat the startup test on handheld. |
| [Dev477](DEV477_CONTROL_RECOVERY.md) · PSTV fell back to the default controls, moved in M02 and stopped on release with the selected file missing. | Check the manual warning and failed writes on hardware. Repeat missing-profile startup on handheld. |
| [Dev476](DEV476_INDEXED_RENDER.md) · At the M02 dam on PSTV, timed work averaged 41.11 ms with the original draw and 40.68 ms with sequential batches. | Measure mesh setup and batches that still copy individual vertices. Repeat with a moving camera and on handheld. |
| [Dev475](DEV475_CONTROL_PROFILES.md) · Host deletion kept the selected profile. PSTV skipped two unchanged list writes. | Check custom profile deletion and interrupted writes on both devices. |
| [Dev474](DEV474_WEATHER_RENDER.md) · At the dam on PSTV, timed work averaged 41.27 ms with the original draw and 41.25 ms with camera reuse. | [Dev476](DEV476_INDEXED_RENDER.md) separated direct array costs. Check moving views and handheld frame pacing. |
| [Dev473](DEV473_SAVE_ORDER.md) · The host preserved both manual overwrites after an earlier quicksave exceeded the five-second wait. | Check slow storage and visible feedback on both devices. |
| [Dev472](DEV472_LOAD_GAME.md) · Two warnings returned to their rows on PSTV. After death in M03, a valid selection loaded M02. | Check warning text and repeat on handheld. |
| [Dev469](DEV469_SAVE_RECOVERY_AND_M02.md) · Both menu paths preserved a damaged M03 save and its intact backup in host tests. PSTV blocked both Save Game changes. | Verify readable dialogs, low space and the full mission on both devices. |
| [Dev468](DEV468_MANUAL_QUICKSAVE.md) · PSTV preserved manual A across quicksave B. The host verified A and B across fresh launches and after cancellation. | Repeat in reverse on hardware and check cold reloads and storage failures. |
| [Dev467](DEV467_EVA_OBJECTIVES.md) · The PSTV Objectives shortcut focused 203 and followed Down to 202 and Up to 203. Host checks covered fixed and moving map markers. | Check scrolling, focus and map placement on both displays. |
| [Dev466](DEV466_QUICKSAVE_FEEDBACK.md) · A refused quicksave during death reached the campaign window on PSTV. The game rendered before dialog 196. | Check the text on both displays during death and while mission help is active. |
| [Dev465](DEV465_NATIVE_DISPLAY.md) · The ARM display checks use the Vita console byte. PSTV initialized the handler and rendered the first frame. M03 Restart restored control. | Inspect glyphs and scrolling on both devices. Verify offline Practice and an in-flight save during Restart. |
| [Dev464](DEV464_AUTOSAVE_WARNING.md) · A refused save on PSTV left the previous file intact. The campaign window accepted the warning once and the frame rendered. | Inspect text placement during active gameplay and alongside mission messages. |
| [Dev463](DEV463_SAVE_RECOVERY.md) · PSTV recovered a three-byte primary's intact backup into slot 01. Load Game restored M03 with frame-zero control. | Check interrupted writes during play and recovery after suspend on each device. |
| [Dev462](DEV462_NATIVE_AUTOSAVE.md) · A normal PSTV handoff wrote an M03 autosave in the background and loaded it in a new process. | Verify warning readability and repeated saves during visible gameplay. |
| [Dev461 follow-up](DEV461_CAMPAIGN_CONTINUITY.md) · The host verified 13 pairs of saves. PSTV cold-loaded a second M03 save with objectives 1000 and 1001 pending. | Test autosave selection directly, trace prisoner 3 at the M04 rally and repeat from New Game. |
| [Dev461](DEV461_RANK_RECOVERY_AND_M02.md) · The host saved during M02, continued live and checked the same save in a separate process. On PSTV, choosing No after two failed writes preserved the original rank through a cold launch. | Verify the startup read failure on an isolated device profile, and finish M02 from New Game. |
| [Dev460](DEV460_ZONE_AND_RANK_RETRY.md) · PSTV retried a failed rank write and kept M02 rank 2 and M13 rank 3 after a cold launch. Seven checkpoint runs and one separate continuation proved both M02 entry events. | Check prompt legibility on both devices, handheld persistence and recovery when the initial profile load fails. |
| [Dev459](DEV459_PROFILE_RECOVERY.md) · PSTV retained M02 rank 2 and M13 rank 3 after removing the temporary starting save and restarting the game. The host protected all three profile stores during failed recovery. | Verify hardware storage failures, the player warning and handheld persistence. |
| [Dev458](DEV458_SAVE_IDENTITY.md) · PSTV loaded M07 from slot 03 after the player died in M03 from slot 02. Three host repeats kept the earned M02 rank. | Verify the changed-slot rank after a cold restart on both devices. |
| [Dev457](DEV457_RESTART.md) · PSTV restarted M03 after death and showed primary 1000 pending in EVA. The pilot discarded stale vehicle paths on all nine host repeats. | Verify recovery on handheld and compare M03 inventory with retail. |
| [Dev456](DEV456_LOAD_REQUEST.md) · One request per Cross on the host. M07 on PSTV restarted from mission data and separately reloaded the original slot after failure. | Check loading another slot and visual results. |
| [Dev455](DEV455_LOAD_RECOVERY.md) · PSTV cancelled Load Game after M03 death and M07 failure, then verified a separate M07 reload after failure. | Resolve the M03 inventory mismatch and finish a fresh campaign. |
| [Dev454](DEV454_DEATH_RECOVERY.md) rejected one M03 quicksave during death on PSTV. A separate host attempt won M02 from the dam and entered M03. | Verify manual save behavior during death. |
| [Dev453](DEV453_RECOVERY.md) rejected saves during death on the host. PSTV saved and reloaded a living player at 45 health. The earlier dev452 session loaded M03 after death. | Repeat the living and dying cases together on the same build. |
| [Dev452](DEV452_SAVE_VALIDATION.md) preserved pending script events across interrupted saves on 12 host maps. PSTV saved M03 to slot 02, preserved slot 01 and reloaded slot 02. | One inventory value differed. Retail and handheld comparisons remain open. |
| [Dev451 save menu](DEV451_SAVE_MENU.md) guards slow writes and reserves unreadable names. PSTV created and cold-loaded a manual M02 save with both keys and all 23 objectives. | Handheld saves and physical storage failures remain open. |
| [Dev450 M02](campaign/M02_READINESS.md) completed the scientist sequence on PSTV from a checkpoint. Two host continuations reached [M03 goal 20](campaign/M03_READINESS.md). | Run the full approach from spawn and verify progression beyond goal 20. |
| [Dev450 recovery](DEV450_SAVE_RECOVERY.md) passed across all 12 maps on the host. PSTV restored a missing M03 save at startup and loaded it through the original menu. | Check real storage failures, slow media and handheld recovery. |
| [Dev450 host](campaign/CLAUDE_INTEGRATION_REVIEW.md) recorded 12 assisted wins and 11 inventory handoffs. All three archived complete runs passed the stronger checks as assisted. | Complete an unassisted campaign on hardware. Fresh profiles stopped in M01 or M02. |
| [Dev449 M03 reload](campaign/M03_READINESS.md) carried 1000 and 1001 through a new PSTV process and into the other quicksave. | Compare later counters and timers with continued play. |
| [Dev449 M03](campaign/M03_READINESS.md) restored the dev448 PSTV autosave. A native save confirmed primary 1000 and EVA then selected secondary 1001. All six host checkpoint reloads passed 600 frames. | Verify presentation, play past the beach and check the goal 15 stop. |
| [Dev449](campaign/M02_READINESS.md) reads the 40-byte and 44-byte movement records. Six native-save replays which previously failed to load now reach gameplay on the host. | Check further recovery through a complete level and verify behavior on handheld. |
| [Dev448 PSTV](campaign/M02_READINESS.md) confirmed the dam objective, key 6, a fresh quicksave load and M02 completion from a separate late save. The original movie finished and M03 returned control. | Finish the entire mission, check subtitles and observe the movie. Investigate [M03 goal 15](campaign/M03_READINESS.md) on the host. |
| [Dev447 M02](campaign/M02_READINESS.md) matched Triangle to the original vehicle exit on PSTV. Host tests kept both sides of the action distinct at three simulation steps. | Observe camera and movement on handheld and continue through the approach to the dam. |
| [Dev447 PSTV](DEV447_QUICKSAVE_ROTATION.md) loaded B after a settings failure and wrote A without changing B. | Verify feedback on handheld, storage exhaustion and interrupted writes. |
| Three dev447 host profiles cleared M13 and M01 with ordinary restarts and reloaded both ranks. | All 12 M02 attempts failed. Verify [progression to the dam](campaign/M02_READINESS.md) under ordinary controls. |
| [Dev446 M02](campaign/M02_READINESS.md) restored vehicle occupancy across six host reloads. PSTV reported in-vehicle control and registered input and release on one file. | Check the rest of the road from zone 400991 to 400990, player visibility and audio. |
| [Dev446 PSTV](campaign/M01_READINESS.md) activated 106, selected the original Objectives and Map tabs, resumed twice and quit cleanly. Fourteen simulated input cases passed. | Observe text, audio and map rendering. Verify touch interruption and multi-finger drags on the handheld. |
| [Dev445 PSTV M11](campaign/M11_READINESS.md) recorded 5,433 decoded frames, natural movie completion, menu activation, rank 4 and the unlock after Quit | Six dropped video frames and no subtitles reported. Verify presentation, sound and a full unaided playthrough |
| [Dev445 PSTV](campaign/M08_READINESS.md) loaded the same M08 save rejected on dev444. One 850 ms movement input changed position by 2.764 units. | Finish the prison and later mission under ordinary controls, including on handheld |
| [M02 host](campaign/M02_READINESS.md) verified both original keys and the lift at three speeds. [M07](campaign/M07_READINESS.md) passed three paired evacuation replays after an earlier move. | Check player-controlled progression, escort survival and camera behavior in continuous play |
| Three [assisted host campaigns](campaign/CLAUDE_INTEGRATION_REVIEW.md#continuous-host-campaigns) each recorded 12 wins, 11 handoffs and 12 saved ranks | Verify normal play, rank persistence and finale playback together on a physical player build |
| Dev444 PSTV returned control after two M08 deaths. Three starts and three follow-ups recorded zero attached offscreen depth buffers. | Repeat with travel beyond the starting area and samples during play |
| The host pilot completed M08 and M09 at 16, 33 and 50 ms with assistance, a verified rank reload and no teleports or skipped goals | Finish both without assistance on the player build |
| Dev443 PSTV completed three stationary and three short forward M08 restarts with stable free VRAM after the first restart | Compare with the longer moving handheld route |
| Dev443 PSTV restored tutorial checkpoint 4 through Load Game and returned control at frame 2,556 | Finish the final objective and observe the end sequence |
| Dev443 host completed four unassisted M00 runs with one health lesson, six lift movements and all 112 goals. Four archived saves resumed. | Verify physical ladder movement, tutorial presentation and completion |
| Dev442 host rejected an in-flight slot while leaving the other selectable | Observe the retry notice under real storage delay |
| Dev442 PSTV restored M02 through Load Game and returned control. Dev441 handheld restored two M02 saves using diagnostic input. | Verify player controls, camera and normal progression |
| Dev442 PSTV completed four stationary M08 death restarts. Dev433 handheld had eight confirmed stationary restarts. Dev440 PSTV separately loaded one save five times. | Check the larger memory drop during repeated travel on the moving route |

## December 27, 2026

| Dev433 evidence | Remaining check |
| --- | --- |
| PSTV completed M13 without assistance | Continuous campaign progression |
| Handheld sampled M08 and M11 | Matched routes, longer M08 restart series and speech timing |

See the [prerelease observations](../docs/releases/A3.5-dev433.md). Older entries below describe their own checkpoints.

2026-10-03 compile evidence now covers the restored graph: host and fast ARM
compile/link pass, including original Dazzle. Behavior, pixels and complete
mission acceptance remain unverified. See [compile closure](COMPILE_CLOSURE.md).

2026-10-03 authored WAV bounds: metadata checks and an actual-length 3D audio
provider boundary are implemented. 245 source/Python checks pass; C++ and
eleven M01 file compatibility questions remain unverified. Native gates0/10.
See [audio bounds coverage](MISSION_WAVE_HEADER_COVERAGE.md).

2026-10-03 voice audit adds original soldier preset/serialized dialogue,
weighted option provenance, event callers and distinct speech/duration sentinel
semantics. Partial binding scope and zero IDs do not prove live playback.
220 Python/source checks pass; native gates remain 0/10. See
[soldier voice coverage](MISSION_VOICE_ROUTE_COVERAGE.md).

2026-10-03 event audit retains source callers, actual header constants, authored
parameter contexts and unbound mission scripts without claiming runtime flow.
Objects.ddb/map/control hashes are checked. 1,140 call sites, five unresolved
type contexts and four open slot leads; 191 Python/source checks pass. No native
gate closed. See [event/callback provenance](CINEMATIC_EVENT_ROUTES.md).

2026-10-03 complete-overview review records all supplied sections and located
source owners without certifying every asset or behavior. Original loader/
texture-worker completion and cancellation boundaries gain source corrections,
uncompiled. 170 Python/source checks pass; native gates remain 0/10. See
[mission overview review](MISSION_RESEARCH_REVIEW.md).

2026-10-03 lookup diagnostics: bounded worker-safe collection and original
factory/object/conversation/text-file source hooks are implemented, uncompiled.
Recorder reset now precedes loading; load-only analysis cannot close timing or
route gates. 157 focused Python/source checks pass; native evidence remains
0/10. See [script lookup diagnostics](SCRIPT_LOOKUP_DIAGNOSTICS.md).

2026-10-03 cinematic tracer covers 166 reached candidates, original float32
ordering, typed slot roles and separate unknown primary-death snapshots. The
event-type inventory is corrected. Four normal producer, conditional M13 bark
and two M01 audio-signature leads need runtime evidence. 117 Python/source checks
pass; no native gate closed. See [slot lifetimes](CINEMATIC_SLOT_LIFETIMES.md).

2026-10-03 text/prompt continuation adds eleven English control hints in the
existing M13/M01 adapter, uncompiled. Direct HUD/objective IDs and image lookup
candidates resolve; computed dialogue discovery retains additional absent
M13 names and cinematic parameter provenance. 93 Python/source checks pass;
rendered guidance, spoken controls and native progression remain unverified.
See [text and prompt coverage](MISSION_TEXT_AND_PROMPT_COVERAGE.md).

2026-10-03 conversation continuation restores the original global CONV10.CDB
startup load in both bootstraps, uncompiled. Metadata links for authored
Tutorial/M13/M01 conversations resolve, while global voice and source-name
leads remain open. 74 Python/source checks pass; playback, native startup,
save/reload and physical acceptance remain unverified. See
[conversation coverage](MISSION_CONVERSATION_COVERAGE.md).

2026-10-03 authored-binding audit adds parameter pairing, spawner IDs and
cinematic script provenance for Tutorial/M13/M01. 55 Python/source checks pass.
Reference gates and all new native mission/runtime gates remain incomplete;
no build or launch. See [binding audit](AUTHORED_MISSION_BINDINGS.md).

2026-10-03 integration follow-up: all original campaign DSP code units are
source-selected; Scripts trim-symbol isolation and original-owner mission-rank
storage are implemented but uncompiled. 41 static/diagnostic checks pass.
Restart persistence, runtime registration, complete mission routes and physical
acceptance remain open. See [integration report](STATIC_SCRIPT_LINK_AND_MISSION_RANKS.md).

2026-09-27 follow-up: additional startup particle lifetime/LOD defaults,
mission-rank persistence, radio-input and round-transition gaps are confirmed;
projector render targets remain unsupported. Nested W3D scan finds 14 unresolved
texture names as leads, not confirmed asset defects. 81 Python checks pass,
no build/launch or native acceptance. See [follow-up audit](DEEP_AUDIT_FOLLOWUP.md).

2026-10-02 source-only follow-up: five required script owners and three W3D
owners are source-selected; Vita startup restores their original loader
registrations and particle defaults. The original Options template and
supported Tech Options route are selected. Static sweep reports no unselected
script/persistence owners across 17 maps. Changes are uncompiled; missing M01
cinematic data, death/failure, save/load and multiplayer routes remain open.
36 focused Python tests pass; no build or native acceptance. See
[cross-system deep audit](CROSS_SYSTEM_DEEP_AUDIT.md).

Earlier audit snapshots follow; their counts are historical.

2026-09-27 video audit supersedes implied M13 whole-mission coverage:
Test_RAD/Toolkit/Toolkit_Objects/Test_DAY/mission08 were omitted; existing
Dev207 ARM and inspected host lack 15 required factories. Both source lists
are corrected but uncompiled. All seven reference mission segments require
fresh native verification. See [coverage audit](M13_VIDEO_COVERAGE_AUDIT.md).

2026-09-27 Dev204: original icon, LiveArea background/gate, and launch image
are version-stamped and packaged. Fast build, Vita3K install/readback and
bounded LiveArea capture pass. This is emulator title-presentation evidence,
not physical acceptance or a new gameplay pass; Dev202 below remains the
latest Practice run.

2026-09-27 Dev202: Practice retains original frontend map/session ownership;
original MultiHUD is linked for full port, and Practice/C&C select original
loading backdrops 96/94. Build/install passed; a bounded Vita3K run entered
Practice, showed backdrop 96, rendered `Skirmish00.mix` with HUD and accepted
brief movement. Original C&C loading visuals, full Practice gameplay,
natural exit and physical Vita remain unverified.

2026-09-27 Dev201: multiplayer UTF-16 name/chat formatting and scoped Glacier
retail-texture factory are implemented, fast ARM-packaged and Vita3K-installed.
Live RenCorner joined Skatepark (ID 12), not Glacier; both visual fixes and
physical Vita remain unverified. See MULTIPLAYER_COMPATIBILITY.md.

2026-09-27 Dev200: live RenCorner Glacier purchase UI rendered and the original
server purchase-response success message followed two released native touch
steps. Player ID 30, at least 1,560 gameplay frames, Vita3K only. Full
multiplayer, exact public display name, performance and physical acceptance
remain open. See MULTIPLAYER_COMPATIBILITY.md.

2026-09-24 native Dev195: original ARM client in Vita3K downloads five packages,
loads City_U1, receives server player/Soldier, renders world/HUD and responds to
bounded movement.9723 frames, START clean session teardown/menu return. Public
listing confirms PSVita without a space. Purchase UI did not appear; full
multiplayer/round transitions and physical acceptance remain open. Details:
DEV195_RENCORNER_NATIVE_JOIN.md. Earlier unlaunched notes below are history.

2026-09-24 Dev195: six audited Combat factory gaps closed in full-port links;
original state-machine callbacks and save/load pass focused sanitizer checks.
Loaded replication probes and 171 fast contracts pass. Package and Vita3K
install/hash verification pass; native execution and full multiplayer remain
unverified. Live host Uphill player test passes 60 frames; public join-message
confirmation pending. See MULTIPLAYER_COMPATIBILITY.md for exact evidence.

2026-09-24 live-player checkpoint: original host negotiates/downloads DethRiver,
receives server-created PS Vita player and controlled Soldier, completes 3,600
simulation frames and disconnects normally. Original special-effects owner is
now linked. Native explicit tt:// direct-IP entry compiles, but native execution,
rendering/input/audio, purchases/respawn/round transitions remain unverified.
Six Combat factory gaps and float-VIS leak remain. No new VPK; Dev194 installed.
Details: MULTIPLAYER_COMPATIBILITY.md; supersedes no-host-player statements below.

2026-09-24 catalog/C4 checkpoint: original catalog network factories, lifetime,
availability and item UI states pass reference and loaded-owner tests. Modern
C4 float layout now passes reference/truncation and loaded attachment/ownership
checks after a live captured decode failure. Host/ARM link;20 focused tests and
17 downloader/TLS tests pass. Static-animated C4 attachment runtime, full TT
events/transitions, float-visibility ownership and live/native player acceptance
remain open. No new VPK; Dev194 installed. MULTIPLAYER_COMPATIBILITY.md is current.

2026-09-24 current checkpoint: live TTFS downloads/mounts and Glacier world load
pass on host; HTTP403 fixed. Modern vehicle state/occupants/control, outgoing
client-control conformance, Soldier occasional inventory and ammo event2003 have
reference/loaded-object evidence. Final ARM link, tutorial and UDP purchase/world
sanitizer tests pass. Purchase catalogs2004/2005, full events/transitions and
native/public-player acceptance remain open. No new VPK; Dev194 installed.
MULTIPLAYER_COMPATIBILITY.md supersedes older missing-vehicle/input statements.

2026-09-24 movement checkpoint: modern Soldier frequent and outgoing aim/state
now pass retail-vector and original loaded-object checks, including ladder,
airborne, locked animation and physics corrections. ARM links; original UDP
purchase/world sanitizer regression passes. Vehicle/full client and native/
public-player acceptance remain open. No VPK; Dev194 installed. Current details
and limitations: MULTIPLAYER_COMPATIBILITY.md.

2026-09-24 shared-state checkpoint: Armed/Smart aim/control/stealth, Defense
health/armor and Soldier occasional sniping/fly imports pass reference and
loaded-object sanitizer checks. Host/ARM link; original tutorial and UDP
purchase/world regressions pass. Full Soldier frequent/vehicle contracts and
native/public-player acceptance remain open. HTTP403 fixed; no new VPK.
Current details: MULTIPLAYER_COMPATIBILITY.md; prior entries are history.

2026-09-24 soldier checkpoint: reference-matching rare decoder and supported
original-owner state integration pass 5904 malformed updates and two loaded
soldier sanitizer cycles; host/ARM link. Full vehicle permissions, non-unit
model scale, frequent/occasional contracts and modern gameplay remain open.
No native/public-player acceptance or new VPK; Dev194 remains installed.
MULTIPLAYER_COMPATIBILITY.md supersedes wholly missing soldier-suffix notes.

2026-09-24 replication continuation: downloaded Hourglass world loading is now
observed on the host, followed by replication failure. Modern creation/inventory,
physical rare fields, bounded decoders and camera-shake policy pass focused host
checks and ARM linkage; legacy purchase/world/tutorial sanitizer checks pass.
Soldier/vehicle and other TT contracts remain incomplete;
no playable public player or native acceptance. No new VPK. Current details in
MULTIPLAYER_COMPATIBILITY.md supersede no-world/unapplied-shake statements below.

2026-09-24 modern admission: real resource offers now arrive, modern options
decode through original owners, and required-package preparation starts.
Exact retail TTFS User-Agent fixes the repository403; original host downloads,
validates and mounts all four required Hourglass packages. All16 downloader
sanitizer tests pass; native HTTPS still unverified. Modern synthetic
download/mount and malformed-options rejection pass; original legacy purchase/
world and tutorial sanitizer regressions pass. ARM ELF links, not native runtime.
No public player join or new VPK. DisableCameraShake semantics remain to apply;
normal modern gameplay is not enabled. See MULTIPLAYER_COMPATIBILITY.md.

2026-09-24 resource preparation: implemented original reliable offer -> bounded
HTTP(S)/cache -> original temporary factory -> deferred start. Flat level pairs,
stock-map overlays and nested MIX1 archives pass host sanitizer fixtures. Native
TLS links in the full ARM executable, but has not executed on Vita. Downloaded
world gameplay, modern TT greeting/replication, normal round transitions and a
RenCorner player join remain unverified. No new VPK; Dev194 stays installed.
See MULTIPLAYER_COMPATIBILITY.md for authoritative current evidence.

2026-09-24 purchase continuation: 24 original AOW units now link, including
catalogs, purchase events, terminal and dialogs/chat. Both factions' original
menus, character/funds/refill and vehicle orders pass two ASan/LSan cycles.
Separate UDP character purchase replicates and disconnects cleanly under ASan.
Full ARM executable links and verifies ELF32 ARM hard-float; this is not native
execution. Full vehicle delivery, TT resource negotiation/TLS and live RenCorner
join remain unverified. No VPK; Dev194 remains installed.

2026-09-24 AOW continuation supersedes the options-layout suspicion below.
Original captured options replay resolves C&C_Walls.mix. Eight specialized
building factories, original harvesting, announcement/chat/loading and Obelisk
event owners now link in full-port targets (14 added original units). Separate
C&C_Walls server/client replication, disconnect and cleanup pass ASan/LSan.
Missing preset 491590001 exposed absent original WarFactory linkage; after that
fix the live host reached missing announcement class 1016, now linked with a
tested original decoder correction. The subsequent live attempt stopped at an
unresolved map, before verifying this latest event integration. Nineteen ARM
objects compile; no new VPK, native execution or RenCorner player join.

2026-09-24 key continuation: original checksum matches PC/TT reference vectors;
host LP64 semantics now preserve Vita/Windows x86 32-bit words. Host runtime,
four ARM objects, original network regressions and two-cycle M00 pass. A live
host RenCorner attempt receives options but decodes an empty map: TT options,
downloads and a playable/native join remain unverified. No new package.

2026-09-15 current candidate: Dev134 canonical/package/matching Vita3K visual
milestone PASS, physical deployment/readback verified. No current physical FPS
or full-demo acceptance. See DEV134_PHYSICAL_MILESTONE.md for current evidence
and remaining gates; older candidate numbers below are historical capabilities.

| Capability | Status | Evidence / boundary |
|---|---|---|
| Native bootstrap, retail root, clean exit | physically validated | A2.0 |
| Original MIX/file-factory chain | physically validated | A2.1 |
| Original WW3D visible asset pipeline | physically validated | A2.2 |
| Original M00 static world | physically validated | A3.0 |
| Original interactive M00 session/player/camera/lifecycle | physically validated | A3.1.4 |
| Original M00 mission-script provider | physically active; progression incomplete | Dev13 physically observed original conversation/control/objective transitions through the post-ladder Logan interaction. Dev82 adds original CombatGameMode finalization plus transition/action diagnostics and restores Triangle as the action/use input for the next physical gate, but it is not accepted until Logan/gate/pistol progression is observed. |
| Vita DirectInput logical +/-1000 axis contract | physically observed + host-tested | A3.5 contract 22/22; physical frame checkpoints record bounded forward/strafe/look values and player displacement. Dev82 keeps the current camera-Y correction, maps D-pad Left/Right to weapon-only switching, maps D-pad Up/Down to sniper zoom, and leaves shoulder buttons unchanged. |
| Original DDS lookup/decode/native upload/bind | physically validated for current M00 subset | A3.5-dev5 late spawn capture visibly shows textured world and weapon; physical telemetry records source requests, decode/upload/bind, with bounded checker fallbacks still reported |
| Original skinned-mesh deformation on Vita | geometry physically validated; material correctness under test | Dev13 physically records 37,606 skinned submissions / 7,207,630 HTree-deformed vertices with zero failures and visible NPC bodies, but material/color correctness failed later physical checks. Dev82 preserves original texture ownership and changes gameplay DDS upload orientation to top-down retail rows; physical validation is pending. |
| Original background/sky path | dev13 physically failed; dev14 host/ARM/package corrected | Dev13 recorded zero indexed draws because Vita passed `render_available=false` to original BackgroundMgr initialization. Dev14 constructs the original sky path, retains original indexed ShaderClass/TextureClass state, and treats the unavailable lens-flare layer as a bounded no-op. Exact physical replay/visual acceptance is pending. |
| Original loading-screen presentation | Dev134 source/build/Vita3K checkpoint; physical runtime pending | Dev40 restored the shared original `LoadingScreenClass` route. Dev99 established the startup/loading repaint path; Dev120 corrected the original animated loading model; later Dev127-Dev134 work preserved the original loading presenter through pause/save/load/refinery checks. Physical validation must still prove coverage, placement, text, audio pacing, and progressing bar behavior on hardware. |
| Startup pre-cache/pre-warm/pre-compute | Dev134 canonical checkpoint; physical runtime pending | Dev99 preserved visible startup pre-cache, persistent MIX filename indexes, source-owned frontend/menu/HUD/subtitle/pickup/shadow/objective/M00 touches, debug/status screen through original engine setup, and startup-status repainting during root/MIX factory construction. Dev134 preserves that line and adds matching package/Vita3K milestone evidence plus verified physical deployment/readback. Physical runtime evidence is pending manual launch. |
| Original HUD/TextDisplay path | Dev134 source/build/Vita3K checkpoint; physical visual acceptance pending | Original message/text surfaces are selected and ARM-linked. Dev99 preserved Render2D text/HUD state, UTF-16 boundary work, dialog-template copying, and HUD presentation scoping; Dev116-Dev134 added numeric HUD, EVA, pause, save/load, Help, and refinery visual checks in Vita3K. Physical validation must still prove Logan/Sydney/Gunner text, health/ammo/pickup legibility, target-box alignment, and pause/HUD stability on hardware. |
| Bounded native input record/replay | physical record passed; dev40 replay pending explicit approval | Dev13 committed 4,537 raw-controller samples with SHA-256 `39d915e02611079b29fb43cb2ea11ede583b063745e9675efe15010c606b7cf8`; replay retains live START abort. The route runner is hash-guarded to exact dev40 SELF plus known prior dev39..dev7 hashes and requires validated loading-screen capture metadata/BMP plus unchanged retail before accepting a route recording. Do not deploy or run another Vita iteration without explicit approval and a first-gate loading-screen visual check. |
| Original texture/material alpha/multistage coverage | mapped | pending coverage matrix and validation |
| Automatic evidence ZIP/capture return | host/ARM validated + physical capture returned | dev5 schema 3 BMP/state/CSV/summary groups are candidate- and phase-matched; physical spawn and post-interaction bundles plus clean-exit logs are retained under the candidate-scoped device-evidence directory |
| HUD Font3D / original Render2D | host-validated | original factory-backed Regatta/Arial FontChars FreeType provider plus Targa/Surface/Texture/RadarManager; optimized + ASan memory-safety two-cycle M00 runs; pending Vita |
| Original WWUI StyleMgr font/layout initialization | host-validated + ARM-linked | retail `stylemgr.ini` initializes menu and in-game original FontChars slots twice; DialogMgr and controls remain unselected |
| Original WWUI parser/resource/manager/MainMenu/Start-SP/Load-SP control frontier | host + ASan/UBSan + canonical ARM package + Vita3K checkpoints; physical frontend proof pending | 52 units now compile: the full selected control stack plus original Render2D/StyleMgr, `RenegadeDialogMgr`, MainMenu, GameMode, Campaign, SaveGame, and GameInitMgr. Focused contracts cover enumeration, pointer tokens, ListCtrl UTF-16/tag/modifier semantics, dialog resources, menu input, font glyph readiness, text-atlas diagnostics, and loading/runtime log breadcrumbs. Dev87 physically failed readable original menu text. Dev88-Dev99 repaired indexed glyph state, frontend scope, font/glyph handling, BINK sizing, text atlas/UVs, deferred Render2D state, short-wchar/UTF-16 formatted text, dialog-template copying, and startup repainting. Dev102 restored visible menu labels in Vita3K; Dev129-Dev133 validated pause pages, Save/Load/Delete/Options/Help, controller focus, native save text entry, repeated Load lifecycle, and Cycle Objectives in native emulator runs. Dev134 retains matching refinery visual evidence. WOL/GameSpy/server-control endpoints are inactive beneath the original single-player branch. Physical Vita must still prove paced intro A/V and a visibly labelled, navigable original menu. |
| A4 original lifecycle/frontend source closure | host + Vita ARM linked; ASan/LSan/UBSan runtime | The 495-action target selects original GameMode, `MenuGameModeClass2`, CombatGameMode, campaign, dialog, WWUI, GameInitMgr and supporting owners; normal, ASan/LeakSanitizer, and UBSan host builds complete two 120-frame M00 cycles. The direct route uses original `Initialize_SP` and matching `Shutdown`, executes the authentic level/session unload order, and is leak-free in the current LSan run. The same selection links as an ARMv7 Vita ELF against the production renderer/platform library closure. `RenegadeDialogMgr` instantiates, updates/renders three frames, and tears down real `MainMenuDialog` (nine controls); when Menu is registered first, the original `Goto_Location(LOC_MAIN_MENU)` route activates `MenuGameModeClass2`, after which `GameModeManager` dispatches three Think frames and safely deactivates/removes it. Generated `chat.rc` aliases are contract-checked against the six IDs used by `MainMenuTransitionClass`. The full menu/CombatGameMode virtual graph is intentionally not activated yet. |
| Original WWUI frontend source pool | staged | 90 source/header files staged deterministically; StyleMgr and the single-player parser/manager/control-construction frontier are selected separately |
| Essential audio | provider/sanitizer + Vita lifecycle contract + ARM linked; physical pending | All 20 selected original WWAudio TUs retain sound/scene/callback ownership over a local Miles-compatible provider. PCM8/16, IMA ADPCM, Microsoft ADPCM, encoded-byte timing, pan, distance, loop/rate mixing, and `SceAudio` linkage pass focused checks. Dev16 statically enforces retail/MIX-chain installation before the original basename-stripping adapter, non-lite construction and initialization before engine/world setup, 2D/3D driver admission, active/suspended frame updates, and audio destruction before renderer/factory teardown; fresh retail host routes pass but intentionally do not claim audible execution. No physical-audio or retail-format claim yet. |
| TT patch/reference integration | toolkit validated; declarations/provenance corroborated | Official TT 4.8.4 revision 9000 archive/diff are checksum-pinned and audited outside the tree. Five portable semantics are already/equivalently present. TT declares the relevant WWAudio interface but publishes no constructor, frame-update, main-loop, or conversation implementation; dev16 restores authoritative EA semantics and imports no TT source or binary. |
| Campaign catalog / launch path | catalog host-validated + ARM-linked; launch source-traced | original `CampaignManager::Init` loads 36 retail `campaign.ini` flow records and matching Shutdown clears them across two normal and ASan/LeakSanitizer M00 cycles. `CampaignManager::Start_Campaign` calls `GameInitMgrClass::Start_Game`, whose original branch calls `CombatGameModeClass::Load_Level`; device activation awaits the A3.2 gate and full ownership closure |
| Multiplayer | native adoption and identity implemented; live admission refused | Original Skirmish00 and separate-process UDP world/player replication pass host/ASan/LSan. Native client ownership/socket fixes compile for ARM. Original challenge response matches 12 TT-reference vectors and transmits over original UDP in normal/ASan replay. RenCorner explicitly refuses the executable/data version key; original unstamped build identity is under investigation. No RenCorner player join, native runtime or automatic TTFS negotiation verified; multiplayer HUD/round flow remain incomplete. See MULTIPLAYER_COMPATIBILITY.md |
| Save/options persistence (2026-10-05+) | source-only; not ARM-built, not hardware-verified | Atomic save writes log duration/size/result/path through a defined Vita report hook (`65da314`, `652a872`); options file replaced via the Vita-safe rename path (`e0da8fa`); host test covers write-only overwrite of a stale crash `.pending` slot (`0214d5d`); CONFIG.DAT input-profile records are bounded (`8a0c6cc`). No ARM build or physical save/reload evidence for these changes. |
| Suspend/resume and power events (2026-10-05+) | source-only; not ARM-built, not hardware-verified | System resume routes to the original EVA pause owner (`0ebc7b4`), auto-pause is skipped during cinematics matching original focus-loss behavior (`5769ae9`), and power-suspend reasons are counted with a low-battery warning consumed on the game thread (`4bf05e4`). Physical suspend/resume remains unproven. |
| PSTV DualShock L3/R3 mapping | source-only; not ARM-built, not hardware-verified | R3 maps to FirstPersonToggle and L3 to crouch via Ext2 reads gated on the VITATV model (`d140ab0`); frontend contract updated (`b76175a`, `eceb63c`). Handheld mapping unchanged. No PSTV hardware evidence. |
| In-game chat Vita IME | source-only; not ARM-built, not hardware-verified | Vita IME opens when the original in-game chat popup starts (`21b4f12`); patch inventory refreshed (`7f3e5b0`). No ARM or physical text-entry evidence. |
| Memory budget/telemetry | source-only; not ARM-built, not hardware-verified | Cinematic preset warming stops below a 24 MiB vitaGL free floor (`96dffb1`); one-shot vitaGL pool and newlib mallinfo logging (`01f5ac7`, `8f5d092`, `e83fe91`); Miles provider tracks decoded PCM bytes/high-water and WAV stream footprint (`4f0d077`, `8b475f4`); runtime log capped at 4 MiB per session (`c639b6a`). Thresholds unmeasured on hardware. |
| Vita render frame profiler | source-only; not ARM-built, not hardware-verified | Frame-profile scopes added at per-draw entry points (`eb5d22c`), stubbed in host test (`4ff3966`); fog GL state caching (`fa95cc4`). No measured hardware timings. |
| Audio fixes (2026-10-05+) | source-only; not ARM-built, not hardware-verified | Spatial Miles samples ignore sample pan (`0fda496`); WWAudio 3D dropoff/inverse-distance rolloff documented (`62af696`); registry/WAVE inspection allocation failures non-fatal (`dfd9da1`); listener-vs-camera cinematic logging (`e02cbaa`). No audible physical evidence. |

# Changelog

This changelog records public-facing source, process, and evidence changes. It does not turn a build into a physical acceptance claim.

## [Dev553 L02 · Multiplayer LAN](reports/DEV553_LAN_BOTS.md#maximum-setting-on-field) · January 1, 2027 · Unreleased

- Hosts can add 0–24 bots and keep human slots open. Press Cross on **Start Game** to open **LAN bots**, then change the count with Left or Right.
- A PSTV host and a PS Vita client finished Field with 12 bots per team. Both showed all 26 players and the same 195–122 GDI win.
- Both consoles returned to the LAN browser and quit cleanly. The PSTV host still stuttered at 24 bots.

## [A3.5-dev541](docs/releases/A3.5-dev541.md) · December 31, 2026 · Campaign alpha

- The same [dev541 VPK](https://github.com/TheGh0stShip/RenegadeVita/releases/download/A3.5-dev541/RenegadeVita-A3.5-dev541.vpk) runs on PS Vita and PSTV. It includes 1,386 precompiled programs, uses your two original retail fonts and starts with frame profiling off. [Installation and checksum](docs/INSTALLING.md)
- [Campaign fixes](reports/DEV539_RENDERING_AND_ESCORTS.md) cover the M09 evacuation, M10 radar marker and M11 ending. The engine handles early menu exits and keeps pending Look settings when you change a button.
- [Texture Detail](reports/DEV540_TEXTURES_AUDIO_AND_WEATHER.md) now saves memory on eligible opaque DDS textures. The game starts reading some audio files earlier in the level load.
- [Hardware checks](reports/DEV541_PLAYER.md) covered menu navigation on Vita and a saved M05 session on PSTV. A complete unassisted campaign still needs testing.

## Unreleased · December 30, 2026

- [Dev518](reports/DEV518_CAMPAIGN_AND_SHADERS.md) restores M05 and M07 civilian responses and M10 gate lines. It corrects DDS color readback, reduces redundant file operations and saves changes from both Configuration tabs together.
- [Dev517](reports/DEV518_CAMPAIGN_AND_SHADERS.md#dev517) routes M08 prisoners to their exit paths, reuses mesh transforms and corrects DDS block and mip handling.
- The [shader guide](docs/SHADERS.md) documents both published VPKs and the optional dev433 cache export. The [gameplay form](https://github.com/TheGh0stShip/RenegadeVita/issues/new?template=physical-test-report.yml) accepts single sightings without logs.

## Unreleased · December 29, 2026

- [Dev516](reports/DEV516_DENSE_GRID.md) keeps compact bounding boxes for crowded cells and falls back to the original linked walk when storage is unavailable. The [M10 follow-up](reports/DEV515_PETRA_AND_SOUND.md#m10-resume) confirmed gameplay Resume on dev515.
- [Dev515](reports/DEV515_PETRA_AND_SOUND.md) restores the M08 Petra Canyon sequences, prevents repeated starts and timers, preserves ambiguous empty slots in new saves and reduces repeated speech lookups and queue moves. Six older files still differ.
- [Dev514](reports/DEV514_PETRA_AND_AIRSTRIP.md) reconnects the M08 helicopter escort, restores the M10 airstrip briefings, secondary objective and power shutdown, and skips redundant lighting calculations on eligible materials.
- [Dev513](reports/DEV513_EVA_AUDIO_AND_RENDERING.md) leaves paused mission sounds for normal cleanup after EVA Quit, preserves Resume behavior and checks vertex layouts in place without adding cache storage.
- [Dev512](reports/DEV512_ANIMATION_AND_EVACUATION.md) restores Gunner’s facial animation and the transport animation in two directly tested sequences, counts M07 evacuation arrivals once, reduces repeated bounds searches, frees detached audio decoders outside the mixer lock and fixes the host loading-screen link.
- [Dev511](reports/DEV511_WEATHER_AND_RENDERING.md) corrects decal grouping, limits redundant weather and renderer work and reuses name buffers across restarts. The player build reduced late intervals on M11 from 26 to 9 and increased them on M03 from 20 to 25.
- [Dev510](reports/DEV510_LOADING.md) checks archive names without retaining unused lists, defers triangle normals until initial overlap and lets the mixer run during stream header inspection. It reduced median PSTV preparation to 600 ms at startup and on return. All five sessions exited cleanly. Late opening intervals rose from 36 to 46 of 595.
- [Dev509](reports/DEV509_FRAME_PACING.md) reuses the dialogue list built during loading and avoids extra scans of the decoded audio cache. It cut the frame 16–17 interval from 60.4 to 17.6 ms on M04 and 90.7 to 34.3 ms on M11.
- [Dev508](reports/DEV508_PLAYER.md) corrects 3D pan and distance fades. The Vita checks all 4,096 inputs to a wider lighting shortcut at startup. Six PSTV runs used the normal menu and player audio settings.
- [Dev507 results](reports/DEV507_HARDWARE.md) cover six PSTV sessions, two faster M04 openings and nine consecutive mission wins in one assisted M03–M11 host repeat.
- [Dev507](reports/DEV507_ENGINE.md) restores the previous weather traversal, keeps the mixer waiting until WWAudio setup finishes and fixes two cases where Protect could appear during M11 defeat. Repeated hierarchy bounds checks can reuse an unchanged pose.
- [Dev506 hardware results](reports/DEV506_HARDWARE.md) cover six missions, the M11 ending and menu return, and a confirmed M04 weather slowdown.
- [Dev506](reports/DEV506_ENGINE.md) fixes audio startup contention, reuses weather bounds, skips redundant normal scaling work and guards Sydney’s warnings and the first mission result.
- [Dev505 hardware checks](reports/DEV505_HARDWARE.md) covered M03 through M11 and confirmed three radar destinations on PSTV. The M09 storage stall stayed absent. M04 weather and M11 rendering still need work.
- [Dev505](reports/DEV505_ENGINE.md) aligns the M04 extraction targets, fixes missing M07 and M11 radar markers, and avoids repeated particle and detail calculations.
- [Dev504 timing checks](reports/DEV504_HARDWARE.md) covered six missions on both consoles. Both M09 runs avoided the previous storage hitch. M11 still averaged 29.2 FPS on default settings.
- [Dev504](reports/DEV504_ENGINE.md) prepares a shared decal during loading, reduces repeated weather calculations and fixes silent playback when a saved 3D emitter shares a name with a cached stream. The optional renderer trial is disabled by default.

- [Dev503 console checks](reports/DEV503_HARDWARE.md) recorded eight clean exits on the two consoles. M09 and M11 still need work.
- [Dev503](reports/DEV503_ENGINE.md) cuts redundant work in shader lookup, collision tests and audio sample selection. The loader prepares surface decals before play. The public builds are unchanged.

- [PSTV campaign timing](reports/DEV502_CAMPAIGN_TIMING.md) now covers M03 through M11 on one native executable. The host M06 collapse check exercises the original zone callbacks and confirms which emitters start.

- [Dev502 hardware evidence](reports/DEV502_HARDWARE.md) covers movement on both consoles, the M10 conversation and a slow M11 opening. The [complete asset comparison](reports/campaign/DEV502_ASSET_CORPUS.md) found 39 fewer missing lookups and no new misses across 13 levels.

- [Dev502](reports/DEV502_SCENE_LOADING.md) restores two particle definitions, loads the original transport clip, and avoids repeated texture and audio queue work. Campaign progression remains under test.

- [Physical checks](reports/DEV501_HARDWARE.md) cover M03 on handheld and PSTV, the M10 conversation and objective display, and an M08 memory test. The stationary M08 test reached 10,800 frames with 12.14 MB of video memory free.

- [Dev501](reports/DEV501_CAMPAIGN_AUDIO_AND_RENDERING.md) combines campaign, EVA, audio and texture work in one internal diagnostic package. It restores five animation references and an M11 voice cue. No download changed.

- [Campaign, graphics and movie changes](reports/BETA_TEXTURES_AND_PLAYBACK.md) correct the M06 and M08 score totals, finish M09’s escort objectives before victory, add native DXT3 uploads and speed up texture conversion. Movies wait for the final audio block and distinguish a skip from a completed film. This is source work with no new download.

- [Campaign and engine changes](reports/BETA_CAMPAIGN_AND_ENGINE.md) keep rejected dialogue from silencing a speaker. The port records early M03 keycards in EVA, follows and credits M08’s final target, supplies the original M10 radar warning and retries interrupted M11 warnings. Targa images can decode into the destination surface. Low heap space pauses speculative sound reads and releases unused images.

- [Dev500](reports/DEV500_ENGINE_AND_CAMPAIGN.md) allocates mesh and registry records on demand, shares read-only sound data, recovers unused shared-file memory, reduces weather and grid work, keeps the M07 radar target active while needed and corrects EVA map scrolling. M05 and M07 now ignore system notifications in objective callbacks.

- [Dev498](reports/DEV498_CAMPAIGN_ESCORT.md) lets the M04 prisoner retry a stalled path, points M03’s marker at the dropped keycard, keeps M05 objectives from hiding Gunner’s marker and restores the engine’s busy response to movement scripts.

- [Dev497](reports/DEV497_CAMPAIGN_OBJECTIVES.md) restores the M06 courtyard marker, completes objective 604 at mission success, protects six secondary objectives in M10 during interrupted dialogue and preserves an early M11 rescue ping.
- [Dev496](reports/PERFORMANCE_HYPOTHESIS_LEDGER.md#dev496-mapped-textures) batches transformed textures and reflections. Perspective projection retains its original rendering path.

- [Dev495](reports/PERFORMANCE_HYPOTHESIS_LEDGER.md#dev495-renderer) removes redundant texture state changes and checks one box corner per camera plane when deciding whether to draw a mesh. Host comparisons matched the original decisions across 209,260 cases. The ARM build passed packaging. Hardware testing is paused.

- [Dev494](reports/DEV494_DAM_WALK.md) averaged 26.57 FPS on the PSTV dam walk, up from 25.52 on dev491. All three runs from the later checkpoint reached M03. Two ended at the death screen and one exited through the menu. The public builds are unchanged.

- [Dev493](reports/DEV493_WEATHER_PARTICLES.md) reduces snow update and draw time at the M02 dam. In four PSTV runs, the fixed view improved from 23.68 to 24.30 FPS. The public builds are unchanged.

- [Dev491](reports/DEV491_ANALOG_CONTROLS.md) removes a second dead zone that swallowed small sideways movements. Short right-stick nudges now turn the player. The PSTV comparison used the same M02 checkpoint and six identical input sequences.

- [Dev490](reports/DEV490_SOUND_LOADING.md) keeps startup sounds first and prepares other sounds in the order players encountered them. During the M03 opening on PSTV, 99 files were ready at entry, up from 79. Verify the end of the fifth spoken line in a longer stereo recording.

- [Dev489](reports/DEV489_PLAYER_BUILD.md) passed the M02 to M03 transition on PSTV with development checkpoints and media recording off. Public downloads are unchanged.

- [Dev488](reports/DEV488_MOVIE_FRAMING.md) lets players press Square during a movie to switch between full screen and its original proportions.

- [Dev487](reports/DEV487_COMBAT_CAMERA.md) corrects horizontal stretch in the 3D view. The original vertical framing stays intact and more scenery appears on both sides.

- [Dev486](reports/DEV486_LEVEL_HELP.md) clears the previous mission’s help text when the next level loads. The M03 beach on PSTV was clear of M02’s completion message.

- [Dev485](reports/DEV485_MOVIE_PLAYBACK.md) lets the final movie picture reach the renderer before normal completion. On PSTV, the M02 score screen led through the full M03 briefing into play.

- [Dev484](reports/DEV484_OBJECTIVE_HUD.md) keeps the M02 objective icons inside the screen when several are active. On PSTV, 11 taps of Select cycled through the markers and back to the first.

- [Dev483](reports/DEV483_PSTV_VIDEO.md) adds optional stereo game audio to the diagnostic recorder. [Watch the menu and M02 on a physical PlayStation TV](https://thegh0stship.github.io/RenegadeVita/#pstv). The gameplay excerpt preserves every frame at its original timing.

- [Dev481](reports/DEV481_CINEMATIC_LOADING.md) uses the original character controller to resolve four short animation names during loading. The M02 checkpoint on PSTV loaded 77 of 91 requests, up from 73.

- [Dev480](reports/DEV480_CAMERA_NORMALS.md) reuses normal transforms for reflections within a mesh pass. At the M02 dam, PSTV fallback drawing fell from 3.498 to 3.341 ms per frame. Mean time inside the game loop rose from 41.90 to 42.22 ms.
- [Dev479](reports/DEV479_BATCH_COLORS.md) separated mesh setup, vertex gathering and fallback drawing. At the M02 dam on PSTV, timed work averaged 41.90 ms with the default colour cache and 42.21 ms when mixed batches bypassed it.
- [Dev478](reports/DEV478_PROFILE_DELETION.md) keeps a profile if the game cannot update the list during deletion. The name field follows the next row or clears at Empty Slot.
- [Dev477](reports/DEV477_CONTROL_RECOVERY.md) restores default Vita controls when a selected custom profile cannot load. Secondary bindings survive an empty primary slot. Failed manual loads keep the current controls.

- [Dev476](reports/DEV476_INDEXED_RENDER.md) added an optional path for triangles that use each vertex once in order. On PSTV at the M02 dam, indexed drawing took 23% less time. Mean timed work fell from 41.11 to 40.68 ms, and the slowest frame took longer. The player default is unchanged.
- [Dev475](reports/DEV475_CONTROL_PROFILES.md) keeps the selected control profile when you delete an earlier one. Returning to the menu and quitting now skip unchanged profile lists.
- [Dev474](reports/DEV474_WEATHER_RENDER.md) compared two ways to draw snow. Camera reuse made little difference to frame time at the dam and remains optional.
- [Dev473](reports/DEV473_SAVE_ORDER.md) prevents an older quicksave from overwriting newer manual progress when storage is slow.
- [Dev472](reports/DEV472_LOAD_GAME.md) checks the saved mission before leaving the current game. PSTV rejected two unusable saves after death and then loaded M02.
- [Dev470](reports/DEV470_SKIN_COLORS.md) tested an alternative calculation for textured character colours. The M02 comparison did not justify changing the default.

- [Dev469](reports/DEV469_SAVE_RECOVERY_AND_M02.md) blocks deletion and overwrite of a save that may still have a recovery copy. The normal player build skips a second visibility scan that cost 6–8 ms every 120 frames on PSTV.
- [Dev468](reports/DEV468_MANUAL_QUICKSAVE.md) protects a manual overwrite of quicksave A or B from the next quicksave. Cancelling or failing to save leaves the rotation unchanged.
- [Dev467](reports/DEV467_EVA_OBJECTIVES.md) fixes EVA opening on the wrong objective in long missions. Select + Down focuses the list, and Map reads the current position of attached targets.
- [Dev466](reports/DEV466_QUICKSAVE_FEEDBACK.md) reports a refused quicksave during the death animation. Save messages use the campaign window so that mission hints stay in place.
- [Dev465](reports/DEV465_NATIVE_DISPLAY.md) corrects the Vita console state used by the original text display and MultiHUD. Restart drops a deferred level-entry autosave while any existing write finishes.
- [Dev464](reports/DEV464_AUTOSAVE_WARNING.md) routes failed autosaves to the campaign message window. A forced failure on PSTV exposed a missing warning in dev462.
- [Dev463](reports/DEV463_SAVE_RECOVERY.md) protects the earlier copy of an interrupted save. If both versions exist, the original Load Game menu can list the recovered backup in a separate manual slot.
- [Dev462](reports/DEV462_NATIVE_AUTOSAVE.md) lets a campaign autosave finish in the background. On PSTV a refused write preserved the previous save but gave the player no warning. The text renderer clears old lines after restart.

- The [development pilot](reports/DEV461_CAMPAIGN_CONTINUITY.md) now checks both sides of a save, verifies key possession and records failed optional objectives in M03. PSTV restored two pending objectives after a cold launch.
- [Dev461](reports/DEV461_RANK_RECOVERY_AND_M02.md) can recover a valid profile on an explicit retry after a startup read failure. A new host test saves mid-run and compares the next M02 objective in the same session and after reloading.
- [Dev460](reports/DEV460_ZONE_AND_RANK_RETRY.md) adds a retry prompt for an unsaved mission rank. The host campaign pilot now records when the player actually enters a one-shot M02 zone.
- [Dev459](reports/DEV459_PROFILE_RECOVERY.md) protects mission ranks, movie unlocks and settings when recovery fails. The replay list accepts only one to five stars.
- Claude’s development pilot now notices completed objectives during a recovery path. The [assisted campaign](reports/campaign/CLAUDE_INTEGRATION_REVIEW.md) passed with 12 saved ranks. Three fresh unassisted runs stalled at the same M02 objective.
- [Dev458](reports/DEV458_SAVE_IDENTITY.md) scores the loaded mission even when its starting slot changes. Load Game checks that the selected name fits the frontend before ending play.
- The [development report](reports/DEVELOPMENT_2026-12-28_0708.md) separates assisted campaign runs, hardware checks and the work remaining for beta.
- [Dev457](reports/DEV457_RESTART.md) checks the retained Restart level against the decoded save. PSTV verified Restart after M03 death on dev457 and M07 failure on dev456.
- The campaign pilot now requests a new path when changing vehicles or returning to walking. The original mission routes are unchanged.

- Prevented [duplicate save validation and launch requests](reports/DEV456_LOAD_REQUEST.md) when Cross activates a focused row. Verified a successful M07 reload after mission failure on PSTV.
- Corrected the host navigation test so each direction starts with the same save selected. It now checks populated and empty Load Game menus separately.

- Fixed [Load Game cancellation after death](reports/DEV455_LOAD_RECOVERY.md). On PSTV, one Quit now closes the game. A save named `M02.sav` stays a save after earning an M02 rank.
- Extended [Claude’s pilot](tools/campaign_pilot/README.md#save-after-a-campaign-handoff) to check the player and key ring across a saved start, a mission change and a cold load. Timeouts and failed missions now fail the run even when a process exits normally.

- Verified [quicksave refusal during death](reports/DEV454_DEATH_RECOVERY.md) on PSTV. The log now identifies the original save decision and distinguishes death from mission failure.
- Checked Claude’s campaign pilot against fresh profiles and older saves. One host run finished M02 from the dam and entered M03 with rank 3. A fresh campaign still stops earlier.

- Protected saves during the death animation. On PSTV, verified [Load Game after death and a separate quicksave reload](reports/DEV453_RECOVERY.md).
- Added [campaign checkpoint tests](tools/campaign_pilot/README.md#save-after-a-campaign-handoff) that retain earlier ranks. Following a symlink to a route no longer changes which later maps the pilot uses.

- Rejected directory-style save names before deletion and tested directory-close errors. All 12 host maps preserved pending script events across an interrupted save replacement.
- Added an [M03 checkpoint comparison](docs/DEVELOPMENT.md#comparing-m03-village-checkpoints) that checks the saved objective controller as well as the objective list.
- Protected a pending quicksave from deletion in both menus and from overwrite in Save Game. Empty Slot checks the directory before choosing a free name.
- Verified the [M02 scientist sequence](reports/campaign/M02_READINESS.md) on PSTV from a checkpoint. Two host continuations completed the village objective in M03. A [later save](reports/campaign/M03_READINESS.md) exposed an original inventory conversion during reload.
- Restored a missing save from its previous copy at startup so Load Game can list the slot after an interrupted replacement. Partial writes stay separate.
- Tightened [campaign pilot verification](tools/campaign_pilot/README.md). It checks assistance, mission counts, retries, timing and handoffs. Uneven runs now respect their simulated time limit.
- Verified that [both M03 beach objectives](reports/campaign/M03_READINESS.md) survived a cold PSTV reload and a second native quicksave.
- Fixed host reloads of saves containing Vita path actions. Both layouts now load, and new saves use the existing Vita layout.
- Verified [M02 to M03 on PSTV](reports/campaign/M02_READINESS.md) from a late save. Added checks for the dam objective, key ring and unassisted host handoff from a pending save.
- Prevented a held rear contact from toggling the camera twice after a missed sample or menu change. A deliberate right-stick reversal or stronger push can now register as soon as the menu opens or closes.

- Added [paired host checkpoint tests](tools/campaign_pilot/README.md#compare-two-points-from-the-same-save) from one starting save. Fixed the pilot starting the next action before the requested checkpoint was written.
- Protected [quicksave rotation](reports/DEV447_QUICKSAVE_ROTATION.md) when a save commits but the normal preference write fails.
- Checked that an [M02 checkpoint](reports/campaign/M02_READINESS.md) restores the player's seat and driver role. The development runner now rejects missing waypoints as checkpoint evidence and no longer repeats held key presses after a flush.
- Fixed a touch drag that could jump to a second finger and prevented duplicate clicks after an interrupted touch. Controller camera toggles no longer produce a rear-touch message.
- Verified [M01 on PSTV](reports/campaign/M01_READINESS.md) through the first objective, both EVA shortcuts and a return to play. Added a host check for unassisted M13 and M01 wins through entry into M02.
- Added an optional vehicle occupancy check to the campaign pilot. PSTV loaded an [M02 road checkpoint](reports/campaign/M02_READINESS.md) and retained in-vehicle control.
- Fixed a save field whose size differed between Linux and Vita. [PSTV loaded the original failing M08 file](reports/campaign/M08_READINESS.md) after the fix.
- Added cold checkpoint tests to the [campaign pilot](tools/campaign_pilot/README.md). It now checks both M02 keys, retries a lift that returns to the starting floor and moves earlier during the M07 evacuation.
- Verified the [M11 ending on PSTV](reports/campaign/M11_READINESS.md) from an assisted late save. Added a checker for movie completion, menu return and saved progress.
- Fixed tutorial objective timing and ladder bounds, and guarded the quicksave slot while its write is pending.
- Improved the development pilot's M08 keycard and lift checks. The host runner now verifies saved ranks across campaign handoffs.
- Added offscreen depth measurements and stricter checks for [M08 death restarts](reports/campaign/M08_READINESS.md). The [integration review](reports/campaign/CLAUDE_INTEGRATION_REVIEW.md) separates assisted host results from physical tests.

## A3.5-dev433 · December 25, 2026 · Prerelease

[Development build and checksums](docs/releases/A3.5-dev433.md)

- Changed campaign asset loading, shadows, audio and save handling.
- Several handheld missions showed shorter worst frames. Load times and memory use across restarts still need testing.

## A3.5-dev419 · December 23, 2026

[Release notes and checksum](docs/releases/A3.5-dev419.md) · [Install](docs/INSTALLING.md)

- Press Triangle to pause startup checks and X to continue or close. The report includes paths, file sizes and error codes.
- Added 18 compiled vitaGL programs for matching shader versions. Existing cache entries take priority.
- The matching executable reached the main menu on a physical PS Vita. The test used an existing cache and covered startup only.

## A3.5-dev287 · December 17, 2026

[Release notes and hashes](docs/releases/A3.5-dev287.md) · [Install](docs/INSTALLING.md)

- [Dev269](reports/DEV269_PHYSICAL_CAMPAIGN.md) resumed an M02 quicksave on Vita and captured campaign frame spikes and intermittent silence.
- Dev270–280 changed audio buffering, archive reads, lighting checks and [mesh submission](reports/DEV280_PERFORMANCE.md). Device gameplay comparisons remain open.
- [Dev281](reports/DEV281_NPC_TARGETING.md) corrects stale targets. [Dev282](reports/DEV282_SQUAD_MOVEMENT.md) updates escort and recall orders and releases abandoned cover.
- [Dev282 physical startup](reports/DEV282_PHYSICAL_STARTUP.md) reached the menu and exited cleanly. No campaign was loaded.
- Dev283–284 corrected M10 dialogue selection and M06 and M08 boss animation events.
- Dev285 restored the main menu logo, confirmed on Vita during the M02 test session.
- Dev286–287 prepare carried weapon models during loading and defer selected translucent surfaces. [Physical comparison is pending](reports/DEV287_STATIC_ALPHA.md).

## A3.5-dev265 • December 16, 2026

[Release notes and hashes](docs/releases/A3.5-dev265.md) · [Install](docs/INSTALLING.md)

- Fixed incorrect logo and basket bindings on the middle-distance GDI medium tank gun.
- Resolved timed explosion filenames for the original effect recycler and repaired ring and sphere cleanup.
- Reduced audio mixer contention during storage reads and expanded frame profiling across mission transitions.
- Restored the Quit confirmation, adjusted death and failure dialogs and added English Vita/PSTV hints.
- Restored the original movie subtitle manager and parser.
- A [physical Vita run](reports/DEV265_PHYSICAL_CAMPAIGN.md) completed M13 and M01, reached M02 and recorded a quicksave. Frame spikes, audio gaps and visual issues remain open.
- Dev259 reached M01 on Vita. Its audio, performance, visibility and shutdown problems are recorded in the [campaign review](reports/DEV261_CAMPAIGN_REVIEW.md).

### Earlier performance work included in this line

- Rigid meshes replay GPU-resident vertex/index buffers recorded once per
  model and user-lighting array, following the original DX8 renderer's
  registration lifetime; skins and animated-UV materials keep the per-frame
  path.
- DXT textures upload their original blocks without a CPU decode, keep
  compressed chains for non-square textures, and every non-tutorial level
  prepares its textures during loading.
- Runtime logs and flight-recorder sidecars are written by background
  threads; per-frame diagnostic checksums, census and memory walks are gone.
- Retail asset lookups reuse cached directory listings instead of rescanning
  the memory card on every open.
- Transparent geometry sorts in O(n) and draws consecutive identical-state
  runs as one batch; saves are written to the card in one piece instead of
  thousands of small writes; repeated retail archive probes are answered
  from memory.
- The audio mixer runs specialised, bit-identical per-voice loops and skips
  silent voices; decoded sound effects are shared and cached instead of being
  decoded on every play; game, audio and background threads run on separate
  cores.
- Hot code builds at `-O3`; MSAA defaults to 2x with a runtime override.
- See the [earlier performance report](reports/A36_VITA_PERFORMANCE_OVERHAUL.md) for the original experiments.

### Campaign changes since dev207

- Corrected zero-distance AI path handling, saved-reference ownership,
  animation frame selection and repeated-render tank-track state updates.
- Restored original sorted effects for the full port, with sanitizer coverage
  for queue capacity, triangle ordering and reference ownership.
- Extended loading-time texture preparation to M01 and removed an unnecessary
  two-command cinematic scheduling limit.
- Reproduced audio worker deadlock and logical sound lifetime faults under sanitizers.
- Dev265 staged 654 ordered patches. Full campaign progression and stable frame pacing remain open.

## Archived Dev205-Dev207 packages - 2026-09-27

- Published retained campaign diagnostic packages with experimental labels,
  with verified VPK hashes, package contents and explicit runtime limitations.
- These historical packages do not contain the newer source-checkpoint fixes.
  Release tags identify publication, not exact original build snapshots.
- Dev207 previously replaced Dev142 as Latest. Dev205 and Dev206 remain prereleases.

## A3.5-dev204 - 2026-09-27

- Added an original R/V identity and version-stamped Vita LiveArea artwork.
  Dev204 refines the first Dev203 composition so the gate and background remain
  readable around Vita3K's Start control.
- Passed 177 focused tests, fast ARM package, and Vita3K installation/hash
  checks. A bounded Vita3K capture shows the title's LiveArea; physical Vita
  appearance, canonical build acceptance, and gameplay remain unverified.
- See the [Dev204 evidence record](reports/DEV204_LIVEAREA_IDENTITY.md) and
  [artwork source/provenance](docs/BRANDING.md).

## A3.5-dev202 - 2026-09-27

- Routed original loading-backdrop selection by full-port mode: Practice uses
  96, remote C&C multiplayer uses 94, and campaign keeps its mission backdrop.
- Linked the original MultiHUD owner for the full port. The separate tutorial
  demo profile remains unchanged.
- Passed 177 focused tests, fast ARM package identity and Vita3K install/readback.
  A later bounded run selected original Practice, showed loading backdrop 96,
  rendered `Skirmish00.mix` and accepted brief movement. A silent 35-second
  Vita3K clip and build-labelled screenshots are published; full Practice
  gameplay, natural exit and physical Vita acceptance are not claimed.
- Published the matching
  [Dev202 prerelease](https://github.com/TheGh0stShip/RenegadeVita/releases/tag/A3.5-dev202)
  and updated source, setup and status documentation. The VPK SHA-256 is
  `d0b0eb1b803ec07d8ee17e1f361a5a10684ecee8b66a86126abdf229c7025f28`.

## Dev200-Dev201 multiplayer evidence - 2026-09-27

- Dev200 joined RenCorner Glacier in Vita3K, rendered the original purchase
  dialog and received a successful server purchase response. The public list
  still displayed `PSVita`; complete multiplayer behavior is not accepted.
- Dev201 corrected ARM UTF-16 player/chat varargs calls and added a scoped
  fallback to unchanged user-owned retail `M02.mix` for a Glacier ice texture.
  It joined Skatepark after map rotation, so Glacier terrain and player-name
  appearance remain unverified. These changes are carried into Dev202.

## A3.5-dev195 - 2026-09-26

- Published the native ARM RenCorner join checkpoint: TT admission, validated
  HTTPS package downloads, original archive mounting and network replication.
- Vita3K evidence covers City_U1 rendering, bounded movement, and clean session
  teardown. The public list showed `PSVita`, not the requested spaced name.
- Integrated six missing original Combat factory owners and verified state
  machine callbacks/save-load and loaded replication with sanitizers.
- Kept the demo/full-port split. Campaign fixes remain under validation;
  multiplayer purchase UI, text, complete gameplay, and physical acceptance
  are still open. See the [Dev195 report](reports/DEV195_RENCORNER_NATIVE_JOIN.md).
- Refreshed public setup/status/build documentation and CI publication checks.
  Private handoff notes, credentials, retail/server assets, and raw logs stay local.

## Historical documentation and Dev85-Dev88 work

### Documentation and repository

- Rebuilt the public README and documentation navigation around the accepted A3.1.4 baseline, Dev87 physical frontend failure, and Dev88 local-only candidate.
- Added an explicit evidence/capture policy, security policy, contributor conduct policy, GitHub issue forms, and repository-hygiene documentation checks.
- Clarified that the historical gallery contains reviewed evidence rather than a synchronized same-camera benchmark. Six Dev87 recorder-derived stills were subsequently recovered; Dev88 has no physical capture.
- Clarified the difference between VitaCompanion panel power control, the optional MP4 recorder, and the not-yet-installed VDB framebuffer provider.

### A3.5-dev85 through dev88

- Dev85 restored the original frontend path after a Vita-only console-exclusivity suppression; its physical return still failed with very slow/buzzy intro A/V and missing menu items.
- Dev86 restored original menu-transition placement and added bounded startup/BINK diagnostics; its physical return still failed the same frontend usability gate.
- Dev87 restored the Vita allocation path for original procedural glyph textures and reduced BINK upload bandwidth through unchanged retail movie data; its physical return still had missing menu/dialogue text and slow/buzzy intro A/V.
- Dev88 applies original texture-stage state to dynamic menu/dialogue glyph draws and reserves three real BINK audio buffers before output. Canonical source/ARM/package validation passed; no Dev88 physical test has occurred.

## Accepted physical baselines

- **A2.0** — native bootstrap; see [milestone record](reports/milestones/A2.0-HARDWARE-VALIDATION.md).
- **A2.1** — original filesystem/MIX path; see [milestone record](reports/milestones/A2.1-HARDWARE-VALIDATION.md).
- **A2.2** — original visual pipeline; see [milestone record](reports/milestones/A2.2-HARDWARE-VISUAL-VALIDATION.md).
- **A3.0** — original M00 world runtime; see [milestone record](reports/milestones/A3.0-HARDWARE-M00-WORLD-VALIDATION.md).
- **A3.1.3** — interactive lifecycle evidence; see [milestone record](reports/milestones/A3.1.3-HARDWARE-INTERACTIVE-LIFECYCLE-VALIDATION.md).
- **A3.1.4** — current accepted physical interactive baseline; see [program charter](reports/PROGRAM_CHARTER.md).

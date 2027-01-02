# Capability roadmap

## January 2, 2027 UTC · Dev560

[Dev560](DEV560_MATCH_LOADING.md) isolated a network update that paused play for seconds. Time the original file check under the loading screen, test the detail loader on ARM, then compare decoded sound preparation and map transitions. Keep the M11 rendering and full campaign checks open.

## January 2, 2027 UTC · Dev559

[Campaign loading and LAN rejoin](DEV559_CAMPAIGN_LOADING.md) passed the fixed hardware checks. Next, isolate M11 drawing costs and the roughly 200 ms in-play stalls on Field. Verify the improvements on moving routes and repeat the LAN matrix with retail PC clients.

## January 2, 2027 UTC · Dev558

The [PS TV rejoin test](DEV558_LAN_AND_ACTIVITY.md) passed after a complete two-map cycle with eight extra bots. Repeat it with the handheld hosting. For campaign performance, keep local loading pictures from running multiplayer updates and compare the M09 lift and M11 control room against dev558. Preserve texture processing, LAN discovery, replication and the original 30-second timer.

## January 2, 2027 UTC · Dev557

The next multiplayer gate is a successful rejoin after the server reloads its options on a map change. Match the saved human limit to the network slots, preserve the added bot count and verify both hosting directions. Use the [Practice samples](DEV557_BOT_DRIVERS.md) for CPU comparisons. Keep the [campaign requirements](campaign/BETA_READINESS.md) in scope.

## December 31, 2026

[Retail text and interaction checks](DEV522_RETAIL_FONTS.md) now cover font packaging, page growth and interrupted conversations. Follow up on hardware by walking away from the M03 radio mid-message and asking the M05 guide to wait, then move again. Check pending Look edits after a reassignment before and after relaunch.

[Campaign checks on dev520](DEV520_DIALOGUE_AND_VISIBILITY.md) cover repeat dialogue, both M06 panels and the M10 consoles from prepared saves. Next, verify these interactions during normal traversal, check the M07 bridge and follow the M08 prisoners to safety. Check M11 frame pacing on a longer route. An unassisted campaign on hardware remains a beta requirement.

## December 30, 2026

[Campaign checks](DEV519_LOOK_AND_OBJECTIVES.md) · On hardware try both M06 panels in separate runs and confirm the second prompt clears. Check M08 prison exits and M10 gate conversations during normal play, then repeat after reloading. Continuous, unassisted campaign completion on hardware remains open.

## December 29, 2026

[Dev516](DEV516_DENSE_GRID.md) passed ordered grid comparisons, the host campaign regression and native packaging. Repeat longer PSTV comparisons after slower M11 movement and 37 late M03 opening intervals. M10 Resume is confirmed on a prepared [dev515 save](DEV515_PETRA_AND_SOUND.md#m10-resume). Verify ordinary zone entry, return and progression on one handheld build.

[Dev515](DEV515_PETRA_AND_SOUND.md) passed 11 new inventory checks, three M08 mid-flight continuations and a full assisted host campaign. Verify the M08 canyon sequences and prison drop triggers during ordinary play. Recheck M10 Resume, unassisted campaign progression, M03 and M11 performance in motion and compatibility with older saves.

[Dev514](DEV514_PETRA_AND_AIRSTRIP.md) completed all 12 missions on the host with assists. Check the M08 helicopter and M10 briefings during ordinary traversal, resolve five strict inventory mismatches, and measure M03 and M11 during movement. Verify M07 evacuation and the two M08 troop drop triggers. The full host campaign required assistance.

[Dev513](DEV513_EVA_AUDIO_AND_RENDERING.md) passed the linked mixer and M03–M11 host checks. Compare both EVA exit paths on PSTV and repeat the M03, M08 and M11 opening benchmarks.

[Dev512](DEV512_ANIMATION_AND_EVACUATION.md) passed all nine later host reloads and an assisted M03–M11 route. Compare the M03 and M11 openings against dev511 and check the M05 and M07 sequences with ordinary controls.

[Dev511](DEV511_WEATHER_AND_RENDERING.md) reduced late intervals on M11 from 26 to 9 and increased them on M03 from 20 to 25. Repeat M03 and M11 with matched movement, check M04 after one hidden step and compare M08 facial timing across a real pause.

[Dev510](DEV510_LOADING.md) reduced median PSTV preparation to 600 ms at startup and on return. All five sessions exited cleanly. Late opening intervals rose from 36 to 46 of 595. Measure sustained rendering on M03 and M11, check the first visible frame on M04 and trace the larger retained string buffers.

[Dev509](DEV509_FRAME_PACING.md) cut the frame 16–17 interval from 60.4 to 17.6 ms on M04 and 90.7 to 34.3 ms on M11. Measure the M03 render cost and occasional slow simulation frames, sustained M11 frame pacing and mixer contention during level loading. Continue ordinary campaign routes.

[Dev508](DEV508_PLAYER.md) verified spatial gain, nine host reloads and the player menu path on PSTV. Next, measure the work after frame 16 in M03, M04, M09 and M11. Check low-queue mixer contention during movement and test longer ordinary campaign routes.

[Dev507](DEV507_HARDWARE.md) passed eight consecutive inventory handoffs and the M11 terminal reset in an assisted host repeat. Next, cover ordinary mission routes and the release audio configuration. M03 still hitches on frame 12. Keep separate physical checks for M04 entry, the longer M11 route, lifecycle and sustained pacing.

[Dev506 checks](DEV506_HARDWARE.md) include the M11 score and ending on PSTV. Restore dev505 weather traversal, fix the M11 delayed defeat display and verify driver initialization at player retry limits. Full campaign routes and sustained performance remain open.

[Dev505 hardware checks](DEV505_HARDWARE.md) cover M03–M11. Next, follow the M06 and M11 escorts through normal play, isolate the M04 rain and M11 mesh costs and check both early and mid-session audio contention. Repeat the M07 menu exit when the foreground is stable.

[Dev504 timing checks](DEV504_HARDWARE.md) are complete. The next priorities are M04 first-frame weather, M11 pacing and campaign navigation. Keep listening, visual parity, mission completion and stability checks open.

[Dev503 console checks](DEV503_HARDWARE.md) are complete. Next, target the M09 first-use read, M04 weather setup and M11 render cost. Keep visual, listening, mission completion and stability checks open.

[Dev502 on PSTV](DEV502_CAMPAIGN_TIMING.md) adds M04–M09. Next, address weather ray setup on first display, identify the M09 mid-frame read and compare sustained M11 mesh cost while preserving script timing. Confirm actual escort progression separately.

[Dev502](DEV502_SCENE_LOADING.md) restores three asset lookups in the original loader. Check the transport and particle effects in play, investigate the unresolved M06 animation requests and measure moving scenes on both consoles.

Use the [M11 hardware measurements](DEV502_HARDWARE.md) to compare CPU mesh submission and the surrounding scene under movement. Keep unassisted M06 and M11 escort outcomes, scene fidelity and sustained audio and memory under load as separate gates.

[Dev501 hardware tests](DEV501_HARDWARE.md) cover the M03 beach and an early M10 conversation. The stationary M08 test reached 10,800 frames with 12.14 MB of video memory free. Next, compare the M10 dynamic entries by identity and validate moving late-game scenes, unassisted escorts and the remaining retail content.

[Dev501](DEV501_CAMPAIGN_AUDIO_AND_RENDERING.md) combines the post-dev500 work in a full diagnostic build. Compare fresh and saved M03 audio, confirm late-campaign presentation and test multi-scene memory. Keep the public alpha designation until the campaign gates pass.

### Earlier source checks

[Current campaign and renderer evidence](BETA_TEXTURES_AND_PLAYBACK.md)
keeps the alpha designation. Establish reliable unassisted escorts, check
M08 and M09 GPU use against the [revised model](campaign/MISSION_MEMORY_ESTIMATES.md)
and verify playback, audio and HUD output on the target when testing resumes.

[The latest ARM link](BETA_CAMPAIGN_AND_ENGINE.md) includes the dialogue, objective, Targa and sound changes. Prioritize an independent review of the remaining authored bindings, repeatable M07 and M11 escort outcomes, and native memory and sound timing evidence when hardware testing resumes. Keep [beta readiness](campaign/BETA_READINESS.md) open.

## December 28, 2026

Keep the [campaign beta gates](campaign/BETA_READINESS.md) open.

[Dev500](DEV500_ENGINE_AND_CAMPAIGN.md) groups the engine, memory, weather, map and campaign improvements. Investigate the M06, M07 and M11 escort outcomes across starting states, check M10 memory use and keep the retail-content audit open. Physical checks below remain deferred while device work is paused.

[Dev494](DEV494_DAM_WALK.md) averaged 26.57 FPS on the PSTV dam walk, up from 25.52 on dev491. All three runs from the later checkpoint reached M03. Two ended at the death screen and one exited through the menu. The public builds are unchanged. Repeat the slowest leg, cover the M02 lift and front door, continue past the M03 beach and check the handheld.
Repeat the fixed view and walk on handheld. See the [dev493 comparison](DEV493_WEATHER_PARTICLES.md).
Check stick drift and driving on both devices. See the [dev491 comparison](DEV491_ANALOG_CONTROLS.md).
Verify the end of the fifth spoken line in a longer stereo recording. See the [dev490 measurements](DEV490_SOUND_LOADING.md).
Repeat the [player build transition](DEV489_PLAYER_BUILD.md) on handheld. Check [movie framing](DEV488_MOVIE_FRAMING.md) in the gallery and with matching subtitle data.
Check the [wider camera](DEV487_COMBAT_CAMERA.md) at close walls, during zoom and in moving scenes on both devices.
Compare the [M02 wall view](DEV484_OBJECTIVE_HUD.md) with retail.
The [PSTV handoff](DEV485_MOVIE_PLAYBACK.md) used the drop from the
roof. Check the lift and front door, complete M03 on the same run,
and repeat on handheld with a check of the HUD on the smaller display.
The [adversarial review](DEV480_ADVERSARIAL_REVIEW.md) distinguishes
confirmed player behaviour from synthetic save cases.
The device checks below remain outstanding.
Check [missing profile recovery](DEV477_CONTROL_RECOVERY.md) and
[secondary-only movement](DEV478_PROFILE_DELETION.md) on handheld.
On both devices verify the selected row and edit field before and after
deleting a disposable profile. Check failed writes and a home-screen
close with known backups.
Verify [quicksave ordering](DEV473_SAVE_ORDER.md) on slow hardware.
Repeat [Load Game recovery](DEV472_LOAD_GAME.md) from the death screen
on a handheld. Check visible prompts and keep the current slot
selected. The [matched dam captures](DEV470_SKIN_COLORS.md) showed
no rendering gain from the experimental character colour path.
[Dev474](DEV474_WEATHER_RENDER.md) measured the two weather draw paths with the same dam save.
[Dev476](DEV476_INDEXED_RENDER.md) separated direct array costs. Check moving views and handheld frame pacing.
[Dev479](DEV479_BATCH_COLORS.md) isolated 3.498 ms per frame in fallback drawing.
[Dev480](DEV480_CAMERA_NORMALS.md) reduced it to 3.341 ms. Use a matching dev480 baseline for any texture selector comparison.
Check total CPU time and frame percentiles with moving views and on handheld.
Test interrupted saves with a full card and readable backups.
Check [manual overwrites](DEV468_MANUAL_QUICKSAVE.md) in both slots
after a cold launch, including cancellation and a full card.
Check [EVA objectives](DEV467_EVA_OBJECTIVES.md) against the HUD
after cycling a target, reloading and advancing the mission. Compare
the map and HUD for a moving target and a fixed location on both devices.
Compare [quicksave messages](DEV466_QUICKSAVE_FEEDBACK.md) alongside
active mission instructions. Check timing before the death dialog
opens and verify the refusal still leaves the slot unchanged.
Check [native text](DEV465_NATIVE_DISPLAY.md) on both displays during
gameplay and offline Practice. Confirm that script messages remain
legible alongside mission help. Hold a card write across a level
change and Restart, then compare the original save bytes.
Continue [native save recovery](DEV463_SAVE_RECOVERY.md) and check
the [failure warning](DEV464_AUTOSAVE_WARNING.md) against the physical
display. Test during active play, across a suspend and immediately
before restart. Repeat both on handheld. The selected host route
reached M05. Repeat from New Game with the player build and check
missing content.
For M02, isolate why the watched value stayed at 100 in one history.
Check the single M03 value that changes on reload against a matching
stock PC run. One specialist covers both devices
and keeps their permissions and results separate. The campaign save
specialist handles persistence. The primary lead owns integration and
the coordinator checks results. Require a full campaign, cold recovery,
presentation and long sessions on each device.

Two of four fresh dev457 host campaigns reached 405117. None finished M02.
Repeat the full [M02 approach](campaign/M02_READINESS.md) from a
fresh campaign. Five of eight dev450 attempts ended at zero health
before 400269. A separate host trace confirmed 400270 at all three
cadences. PSTV finished the scientist sequence from a checkpoint.
Two continuations on the host completed secondary 1002 and stopped
at [M03 goal 20](campaign/M03_READINESS.md). Check the post-1002
inventory against retail using the [dev452 evidence](DEV452_SAVE_VALIDATION.md).
Verify which callback reported the objective. Repeat the complete
scene and mission transition with normal controls on one player build.
Extend [save recovery](DEV450_SAVE_RECOVERY.md) to the handheld.
Check [quicksave feedback](DEV447_QUICKSAVE_ROTATION.md), multi-finger
input and focus changes on handheld. The controlled PSTV failure
leaves full-card and media removal behavior open.

The [M08 save correction](campaign/M08_READINESS.md) restored control
past the prison on PSTV. Next traverse the yard from spawn and compare
moving restarts with matched camera positions and depth samples.
Verify the M02 scientists through M03 on the
player configuration, and observe the tutorial ladder and final objective
on hardware. The [M11 ending](campaign/M11_READINESS.md) now has
PSTV evidence from a late save. Repeat from the start, verify the
movie presentation and check subtitle availability. Continuous play, recovery and
standby still need physical evidence on the same candidate.

## December 27, 2026

Next, measure [dev433](../docs/releases/A3.5-dev433.md) across repeated M08 restarts using the same save source and route. Compare loading time and memory alongside frame pacing. Keep speech timing, save delays and normal campaign progression open. Earlier checkpoint plans follow.

2026-09-27 follow-up: additional startup particle lifetime/LOD defaults,
mission-rank persistence, radio-input and round-transition gaps are confirmed;
projector render targets remain unsupported. Nested W3D scan finds 14 unresolved
texture names as leads, not confirmed asset defects. 81 Python checks pass,
no build/launch or native acceptance. See [follow-up audit](DEEP_AUDIT_FOLLOWUP.md).

2026-09-27 priority correction: restore and verify the omitted original M13
Area 2 and shared script dependencies before accepting campaign coverage or
representative performance. Five original units are source-selected, not
compiled; seven video-mapped segments remain natively unverified. See
[coverage audit](M13_VIDEO_COVERAGE_AUDIT.md). Build/launch hold remains active.

2026-09-27 checkpoint: Dev204 is the current published fast ARM/Vita3K title-
presentation candidate. Its original icon and version-stamped LiveArea are
visually verified in Vita3K, not on physical Vita. Dev202 remains the latest
bounded Practice gameplay evidence: original Practice/C&C loading-backdrop
selection and MultiHUD link, loading and spawn. Full Practice gameplay remains
unverified. Dev200's RenCorner
purchase response and Dev195's join/movement evidence are earlier Vita3K
results. Campaign completion, full multiplayer and physical performance remain
open. Current evidence: [multiplayer](MULTIPLAYER_COMPATIBILITY.md). These
checkpoints do not close a physical release gate or establish sustained 60 FPS.

## Durable destination and interim demo

The end-goal is the complete native Renegade Vita port. The M00-only community
demo is an interim showcase that identifies the Renegade Vita project's porting
work; it is not a replacement for the game or the completion criterion for
this roadmap. Likewise, v4.0's representative campaign release is an
intermediate capability milestone, not full-game completion.

After the representative campaign milestones, expand evidence to every
campaign mission and its original dependencies, complete remaining original
presentation/gameplay/lifecycle systems, and validate original networking
through the supported provider boundaries. Do not invent a public release
number or claim these gates have passed. Preserve original owners and retail
formats throughout. Both PS Vita and PSTV final validation remain required.

Dev100 established the preserved demo/full-port split. Dev134 is a historical
physical deployment checkpoint, not current runtime acceptance. Earlier
campaign runs completed M13 and entered M01 with unresolved stalls, cinematic
pacing and actor defects. Dev195 multiplayer evidence does not resolve them.

| Milestone | Capability contract | Status |
|---|---|---|
| A3.1.4 | Visible original interactive M00 lifecycle | physically validated; frozen |
| A3.2 | Frozen failed physical evidence: input, animation, projection, material, and exit defects | `A3.2-dev1` immutable; never promote from it |
| v3.5 | Correctness and flight recorder: repair A3.2 defects; matching diagnostic candidate | Dev204 is the current published development candidate; its new evidence covers Vita3K LiveArea only. Historical physical failures remain immutable; new physical correctness and performance gates remain open. |
| v3.6 | Resource, memory, deterministic cache/index, tutorial plus second scene and map smoke | pending v3.5 physical gate |
| v3.7 | Perspective-correct efficient renderer and measured Balanced frame pacing | pending v3.6 infrastructure |
| v3.8 | Original frontend, HUD, essential audio, intro path/fallback | host/ARM closure exists; physical integration pending |
| v3.9 | Representative campaign RC and controlled Direct-IP/LAN foundation | Direct TT join and package mounting now observed in Vita3K; purchase UI, full gameplay, campaign stability and physical validation remain open. |
| v4.0 | First genuinely playable representative campaign release | Not accepted. Full campaign and multiplayer remain separate completion gates. |

Public milestone identity is reserved for earned capability contracts. Builds and
host-only iterations use internal identities such as `A3.2-devN` and
`A3.2-RC1`.

# Known gaps

## January 2, 2027 UTC · Dev560

[Dev560](DEV560_MATCH_LOADING.md) still shows two distinct LAN stalls. Repeated reads totaling 827,152 bytes coincide with a 191–192 ms frame. Another 67-file burst coincides with a 2.94-second frame including 2.64 seconds of client networking. The host model trace alone overstates coverage on hardware. Of the TT core names, 1,973 remain missing.

## January 2, 2027 UTC · Dev559

[Dev559](DEV559_CAMPAIGN_LOADING.md) improved M09 on PS TV, but the three p95 samples still ranged from 34.54 to 35.59 ms. M11 on Vita measured 37.85–38.29 ms. Both exceed the 33.33 ms goal. Field had isolated 193–200 ms stalls during play. The GDI terminal appeared close on Walls. The earlier dark view at a different Nod terminal and unmodified PC rejoin remain open.

## January 2, 2027 UTC · Dev558

[Dev558](DEV558_LAN_AND_ACTIVITY.md) resolved the false full-server response for a PS TV host and Vita client. Check the other direction. The host still observed three one-sided Hourglass rounds and a 9.60-second close stop on Volcano. The M09 lift falls well outside the frame budget. The profile implicates campaign texture processing that calls the session update repeatedly before player control. On the second Walls load a stationary Vita client showed a dark view for at least 38 seconds. The HUD and match timer continued. Reproduce that spawn before diagnosing a rendering failure.

## January 2, 2027 UTC · Dev557

[Dev557](DEV557_BOT_DRIVERS.md) reproduced a false “game is full” on a LAN rejoin after rotation. A two-process retest found eight active bots and four network slots both before and after round end. The game reduced its total player limit from 12 to four when it reloaded the saved options. Preserve the human limit and reapply the additional slots on reload. Retest both host directions. Other gaps include harvester queues, a transient Volcano HUD comparison failure, frame pacing and TT coverage.

## January 2, 2027 UTC · Dev556

[Dev556](DEV556_MATCHES_AND_PATHS.md) reproduced the refinery approach loop, harvester queues and zero shots from 60 sampled bot driver and vehicle pairs. The match checks need to measure individual upgrades, recovery and firing. Both consoles missed the p95 target in every sampled window at 24 extras. Verify the current build in a two-console match and on the retail PC pairings. The script audit leaves 1,996 TT names and three M11 map references unresolved.

## January 2, 2027 UTC

[Dev555](DEV555_SHARED_BOTS.md) missed the 33.33 ms p95 target in all sampled in-play Practice windows with 24 extras. Team selection initially focuses a list. The Under, Canyon and Volcano repair cases each missed a deadline in round two. Verify a complete match on each map, hot joins and reconnects, bot driving and team messages with stock and TT peers, and release performance before expanding multiplayer claims.

## January 1, 2027

[Dev553](DEV553_LAN_BOTS.md) ran LAN with four and 24 bots on Field. The second pair exited cleanly and both screens showed 26 ranks. Address the PS TV host frame cost, synthetic handheld confirmation and physical Practice testing. [Campaign co-op](DEV553_COOP_REVIEW.md) remains unavailable pending a controlled prototype and mission-state validation.

[Dev552](DEV552_LAN_GAMEPLAY.md) confirmed door animation on both consoles, a PS TV walkthrough and the Nod results layout. Check a full handheld walkthrough, additional terminals and both spoken attack warnings. Each console has hosted LAN. Test more rejoin, refusal and duplicate name cases. A TT 4.8 PC joined dev550. Stock PC startup and both PC host directions are unresolved.

The M09 lift and M11 still miss the frame budget. Verify moving scenes at comparable graphics settings. Check M11 screen images and the M03 lighting difference against retail. Check button prompts and controller mapping on both consoles.

## December 31, 2026

[Dev545](DEV545_CAMPAIGN_PERFORMANCE.md) still missed the 30 FPS budget in every measured M09 lift interval on both devices. M11 also exceeds the budget. Verify the M03 flare, the handheld slowdown and the M06 animation lookup. The [beta checklist](campaign/BETA_READINESS.md) also requires moving routes, transitions, save compatibility, long sessions and retail content checks.

[Dev544](DEV544_MESH_RAYS.md) still spent 17.7 ms per frame on AI sight alone at the M09 lift. The main game thread occupied 98.7% of elapsed time. Check repeatable reductions in that work without skipping pose updates or changing collision results. The M08 sample ended before death and provides no evidence about sustained combat.

The [M09 lift comparison](DEV543_STATIC_RAYS.md) reproduced roughly 15 FPS on PSTV with no waypoint input. Moving-object checks in AI sight still cost about 12 ms per frame in the slow stretch. Object contact work also varied between runs. Recheck changes in multiple scenes before claiming a frame rate improvement.

[Dev541](DEV541_PLAYER.md) loaded M05 and unpacked all 30 shader blocks on both existing installs. The [handheld follow-up](USB_STREAMING_20261231.md) showed dark intervals during loading on USB. Quit stayed open after two remote taps on run 05 and worked on the first press on run 06. Check both on the device display with physical input. The optional dev542 loading change remains untested on hardware. Fresh retail setups, repeated restarts, M09 evacuation through reload and an unassisted campaign remain open.

[Dev540](DEV540_TEXTURES_AUDIO_AND_WEATHER.md) still needs a matched M04 upper-deck replay and M09 evacuation and reload checks. The handheld route reversed at SHP_LIFT2 on M04 and repeated the same corner before the second key on M09. The M09 lift near the laboratory is a repeatable CPU slowdown. Separate the cost of waypoint input from normal player input before estimating a player benefit.

[Dev539](DEV539_RENDERING_AND_ESCORTS.md) has a host reproduction of Möbius continuing toward evacuation after the player leaves. Test departure, reload and re-entry together. The M09 Vita run reached step 11 before repeated optional detours. Verify the M10 dropped-card cue and the M11 ending on hardware. The new renderer needs matched scene and memory comparisons.

[Dev538](DEV538_MENU_AND_CLIFF.md) needs a timed physical test of early EVA exit, reload, deferred death-menu Quit and an immediate restart. The M08 handheld and 16 ms host runs both ended on the approach to 109583 after the great lift. Neither completed M08. Keep the first-lift shortcut experimental until it preserves the rest of the route.

[Dev536](DEV536_USB_CAMPAIGN.md) still needs a complete M05 take. On M06 the handheld left the war room for optional pickups before using the computer. Recheck the key and escort once that detour is resolved. On M07 three new host routes failed to improve evacuation completion across frame timings.

[Dev535](DEV535_WEATHER_PARTICLES.md) is held out of the default build. M04’s upper deck and M02’s power plant still fall below 20 FPS. Camera and combat varied between takes. A fixed-camera comparison and peak Vita memory measurements remain open.

[Dev534](DEV534_GAMEPLAY_PERFORMANCE.md) still dropped below 20 FPS on the M04 upper deck. The ship attempts differed in route timing and combat. The [M02 retest](DEV535_WEATHER_PARTICLES.md) confirmed a sustained dip at the plant. The improved lookup still needs a fixed-view comparison. No compiled shader was missing in the observed runs.

[Dev533](DEV533_ARCHIVE_AND_VALLEY.md) needs handheld verification. The jump before the village still touched Tiberium in host tests. On dev532, M05 reached Hotwire, cleared the square and restarted on the western road. Four optional pickups delayed entry to the house by 28 seconds on that attempt.

[Dev532](DEV532_M03_OPEN_ROAD.md) cleared the [dev531 cave detour](DEV531_BLOCKED_PICKUPS.md). Two other pickups caused backtracking near the village and in the final tunnel. M05 through M11 need completed recordings. The linked host run reached M05, then ran out of retries. A separate M08 start also failed.

[Dev528](DEV528_M02_DEPOT.md) confirmed the M02 depot route. The uphill camera and first FPS value after a live restart still need handheld checks. The complete M02 take includes a long search at the return lift.

[Dev527](DEV527_M01_CLIFF.md) cleared the M01 farm, cliff and mission completion checks. The first FPS sample after a restart can include loading time. The first M02 take ended on the road to the dam. M02 through M11 still need reviewed handheld recordings.

[Dev526](DEV526_GAMEPLAY_CAPTURE.md) closes the dev525 M13 route check. M01 through M11 still need individually reviewed handheld recordings with visible FPS and stereo sound. The original M02 pilot route failed on the dam in a host run.

[Dev525](DEV525_USB_CAMPAIGN.md) still needs a handheld check of the revised M13 route. A host campaign rehearsal stopped in M01. A complete recording requires each original mission result, visible gameplay FPS, full stereo decode and visual review of the route.

[Dev522](DEV522_RETAIL_FONTS.md) needs ordinary-play checks for the M03 beach radio and M05 hold and resume orders. Also check long translated messages, glow alignment, the native keyboard, dropdown confirmation and pending Look edits on both systems. The font sample covers Latin letters and digits. Other scripts and full subtitle tracks need separate evidence.

[Dev520](DEV520_DIALOGUE_AND_VISIBILITY.md) used prepared saves on PSTV. Ordinary dialogue playback, the M06 prompt visuals, the M07 bridge, M08 prisoner survival and the walk between M10 gates remain unverified. M11 still averaged below 30 FPS in motion. Check visibility in crowded scenes, texture colors, Configuration persistence, the dev419 touch controls and an unassisted campaign on hardware.

## December 30, 2026

[Dev519](DEV519_LOOK_AND_OBJECTIVES.md) needs a player check of both M06 panels and the Look checkbox on hardware. Check civilian replies in M05/M07, prisoner survival in M08, the second and third M10 gate lines, texture colors and Configuration persistence. Unassisted campaign completion and consistent frame pacing remain open.

## December 29, 2026

[Dev516](DEV516_DENSE_GRID.md) recorded slower M11 movement and more M03 opening hitches on PSTV. Repeat longer comparisons and verify unassisted handheld progression. M10 Resume is confirmed from a controlled save on [dev515](DEV515_PETRA_AND_SOUND.md#m10-resume). Normal entry and full campaign play remain unverified. The M08 prison script treats two authored waypaths as object IDs, sending four prisoners to invalid destinations. The correction is under test separately.

[Dev515](DEV515_PETRA_AND_SOUND.md) leaves six older inventory mismatches unresolved. Verify the M08 canyon sequences and prison drop triggers during ordinary play. Recheck M10 Resume, unassisted campaign progression, M03 and M11 performance in motion and compatibility with older saves.

[Dev514](DEV514_PETRA_AND_AIRSTRIP.md) Check the M08 helicopter and M10 briefings during ordinary traversal, resolve five strict inventory mismatches, and measure M03 and M11 during movement. Verify M07 evacuation and the two M08 troop drop triggers. The full host campaign required assistance.

[Dev513](DEV513_EVA_AUDIO_AND_RENDERING.md) Compare ordinary EVA Resume and Quit on PSTV, measure M03 and M11 during movement and check M07 recruitment and loss. The M08 escort receiver and troop drop triggers remain unresolved. The 143 registry misses include 104 names counted across superseded models and 39 animation lookups with absent hierarchies.

[Dev512](DEV512_ANIMATION_AND_EVACUATION.md) Check M05 facial motion against speech and M07 evacuation through ordinary interaction on hardware. Two M08 drop scripts animate when invoked, but their campaign trigger is unconfirmed. The remaining 143 failed registry checks span 13 names. M03 and M11 still miss the opening frame budget. Two silent blocks in the M07 final reading require follow-up. Physical campaign acceptance remains open.

[Dev511](DEV511_WEATHER_AND_RENDERING.md) M03 missed 25 of 119 intervals, up from 20. The M11 checkpoint still exceeded 33.333 ms. M04 needs a short warm-up run. A simulated M08 pause advanced facial animation ahead of the dialogue clock. M08 also recorded a silent block on exit and the intro before M05 dropped one frame. Ordinary campaign completion, physical listening and visual checks, stable frame pacing, suspend and long sessions remain open.

[Dev510](DEV510_LOADING.md) M03 and M11 had 20 and 26 late opening intervals. The first recorded frame on M04 took 87.179 ms. Two intro frames dropped before M03. Host memory after repeated restarts still rose. Ordinary campaign completion, physical listening and visual checks, stable frame pacing, suspend and long sessions remain open.

[Dev509](DEV509_FRAME_PACING.md) M03 had 19 late opening intervals and M11 had 17. M11’s mixer sent one silent block while loading. Ordinary campaign completion, physical listening and visual checks, stable frame pacing, suspend and long sessions remain open.

[Dev508](DEV508_PLAYER.md) still recorded 2 silent blocks on PSTV. M06 had one before EVA opened. A recurring delay after frame 16 falls outside the game timer. All nine unassisted host routes ended at zero health. Audio listening, visible parity, longer campaigns, suspend and soak remain open.

[Dev507](DEV507_HARDWARE.md) reached M11 from M03 on two assisted host repeats. One completed the campaign. Earlier attempts stopped at M07. Initial M05 discovery timing varied even on the same executable. PSTV still has an M03 hitch and an M04 opening over 87 ms. Player audio and unassisted progress remain open.

[Dev506 console checks](DEV506_HARDWARE.md) confirmed slower M04 rain queries on both attempts. The M11 opening averaged 28.98 FPS. Every frame-zero audio snapshot needed the longer diagnostic retry. A separate host replay exposed a stale Protect objective during M11 defeat. Ordinary escort progress in M06, M09 and M11 remains open.

[Dev505 console checks](DEV505_HARDWARE.md) confirmed M04, M07 and M11 markers on fresh saves. Retain older saves as a separate compatibility question. M10 objectives 1013 and 1014 have no confirmed persistent pending interval. M04 weather, M11 rendering, occasional silent audio buffers and M07’s guarded stop remain open.

[Dev504 console results](DEV504_HARDWARE.md) leave M04 weather and M11 frame pacing open. The two M09 repeats stayed below 33.33 ms in their first 120 frames. M04 extraction directions disagree and pending M07 and M11 destinations lack radar markers. Check newly issued objectives and active saves.

[Dev503](DEV503_HARDWARE.md) repeated the M09 file delay and M11 rendering limit. One audio starvation was present during startup on the second M11 run. No further starvation was counted during play.

[Nine PSTV checkpoints](DEV502_CAMPAIGN_TIMING.md) still leave M04 and M06 weather startup, M09 file waits, M11 mesh costs and brief audio contention unresolved. The M06 host test observed live particles in both triggered fixed-position effects. Zone 6 stayed inactive in the original relocation sequence. Compare the collapse in normal play.

[Dev502](DEV502_SCENE_LOADING.md) still lacks the M06 fall-fire animation tracks numbered 02, 03 and 05. Evaluate their scene behavior against retail. One shared file still returns a loader failure. Assisted runs lost Sydney in M06 and M11. The 28 unresolved audio names are loading-plan findings, with audible impact still unknown.

[Dev502 hardware](DEV502_HARDWARE.md) exposed 410 frames over 33.33 ms in the first 480 saved rows of the stationary M11 test. The player died at 17.327 seconds. The PSTV M03 recording missed 34 gameplay frames and the opening movies dropped more frames than on dev501. The [asset comparison](campaign/DEV502_ASSET_CORPUS.md) still has 14 unresolved declarations. No beta acceptance.

The [physical runs](DEV501_HARDWARE.md) leave several questions open. PSTV M03 retained 198 of 266 gameplay pictures. Both devices recorded slow frames. M03 had 13 failed read-ahead entries. M10 reported 434 initial dynamic entries against 437 on host. The evidence does not identify the differing objects. Check these paths and normal late campaign progression before beta.

[Dev501](DEV501_CAMPAIGN_AUDIO_AND_RENDERING.md) still needs in-game visual confirmation of the M06 floor effect and M11 pivot, the voice fallback’s attenuation, and normal progression beyond the M06 escort. The 16 ms host run lost Sydney again at step 12 of 25.

[M06 and M08](BETA_TEXTURES_AND_PLAYBACK.md) recover bonus totals from
registered objectives if the saved count is zero. Older saves carrying a
wrong nonzero total remain uncorrected. Confirm M09 EVA order, DXT3 HUD
alpha, text atlas output, audio sync after resume and the M11 final frame
on hardware. The assisted routes still depend on escort survival.

[Campaign checks](BETA_CAMPAIGN_AND_ENGINE.md) still show variable M07 and M11 outcomes. Verify live HUD positions, speech timing and the M10 radar notice during normal play. Compare native M10 heap and graphics peaks separately. Check whether reclaiming speculative audio under pressure causes late sounds. The [19 unmatched script bindings](campaign/SCRIPT_BINDING_CLOSURE.md) still need an impact review.

## Dev500 · December 28, 2026

[The assisted M03 run](DEV500_ENGINE_AND_CAMPAIGN.md) failed during M06 at 16 ms and at the last M11 platform at 33 ms. An M07 start cleared M11 at 33 ms. Compare escort arrival, objective state and ordinary play before changing any failure conditions. Check map edges, overlapping radar targets and legacy saves visually. Verify the new heap split, M10 high-water, moving weather tails, mesh admission and evicted audio lifetime on a future authorized device run.

## M03–M11 escort checks · December 28, 2026

[Dev498](DEV498_CAMPAIGN_ESCORT.md) resolved both reproduced M04 stalls. The M05 opening passed with movement at 16 and 33 ms. At 16 ms the M03 start lost Sydney in M06 and a separate M06 start failed in M07. Check the escort scripts against the events before each failure. Confirm M03’s dropped-card guidance and M05’s markers visually. Unassisted traversal remains open.

## M03–M11 · December 28, 2026

[Dev497](DEV497_CAMPAIGN_OBJECTIVES.md) verified two M03 travel legs. The rest of M03 and its handoff to M04 still need an uninterrupted run. In M05 the player died before the first contact twice at a 33 ms simulation step. Test movement through the town opening. Check the M06 and M11 markers in play and the six M10 secondary objectives during overlapping dialogue. No new physical checks are scheduled.

## M02 dam walk · December 28, 2026

[Dev494](DEV494_DAM_WALK.md) · On PSTV the M02 dam walk rose from 25.52 to 26.57 FPS. Only three of 21 seconds reached 30 FPS. From a later checkpoint, the game finished M02 and saved on the M03 beach. Repeat the slowest leg, cover the M02 lift and front door, continue past the M03 beach and check the handheld.

## M02 snowfall · December 28, 2026

[Dev493](DEV493_WEATHER_PARTICLES.md) · Weather work fell 17.4% in one fixed PSTV view of the M02 dam. The game went from 23.68 to 24.30 FPS. Repeat the fixed view and walk on handheld.

## Analog movement · December 28, 2026

[Dev491](DEV491_ANALOG_CONTROLS.md) · In M02 on PSTV, gentle strafing worked both ways. The diagonal changed from 12.36° to 45.25°. Check stick drift and driving on both devices.

## Sound loading · December 28, 2026

[Dev490](DEV490_SOUND_LOADING.md) The PSTV entered M03 with 99 files ready and marked 18 requests late through frame 600. The comparable dev489 counts were 79 and 26. Verify the end of the fifth spoken line in a longer stereo recording.

## Player build and movie display · December 28, 2026

[Dev489](DEV489_PLAYER_BUILD.md) used a late M02 checkpoint and a rooftop drop. Check the lift route and play through M03 in one session. Repeat on handheld. [Dev488](DEV488_MOVIE_FRAMING.md) verified movie proportions on PSTV. Check the gallery and captions with matching data. The timing difference between the two builds does not establish the cause of late frames.

## Combat camera · December 28, 2026

[Dev487](DEV487_COMBAT_CAMERA.md) widens the view. Check handheld framing, close walls, camera motion and visibility at the new edges.

## Mission text on the beach · December 28, 2026

[Dev486](DEV486_LEVEL_HELP.md) clears the previous mission’s help text when the next level loads. The M03 beach on PSTV was clear of M02’s completion message. A separate [PSTV run](DEV487_COMBAT_CAMERA.md) verified a clean exit from M03 on dev486. Repeat the HUD check on handheld.

## M02 cinematic handoff · December 28, 2026

[Dev484](DEV484_OBJECTIVE_HUD.md) began outside the scientist trigger.
The PSTV showed the wall for 0.98 seconds before the rooftop appeared.
Check the retail sequence before changing the original timing.
Verify the medium tank and power-up drops in play. Both have unresolved
animation references. A preload miss alone cannot establish a visible
defect. The [dev485 PSTV run](DEV485_MOVIE_PLAYBACK.md) used the drop
from the roof. The lift route, full M03 play and handheld transition
remain open. The intro dropped four earlier pictures. Check playback
without capture overhead and verify picture and sound together.

## M02 frame time · December 28, 2026

[Dev480](DEV480_CAMERA_NORMALS.md) reduced the fallback cost in all four windows. The average frame still took about 42 ms. Check CPU costs outside the fallback, moving-camera frame times and the handheld.

## Control profiles · December 28, 2026

[Dev478](DEV478_PROFILE_DELETION.md) tested deletion in the original host dialog. PSTV verified the resulting files and secondary-only movement. Confirm successful and refused deletion in the hardware menu, including the next name and Empty Slot. Verify recovery, secondary-only startup and failed writes on handheld. A close after a list update may leave an unlisted file.

## M02 weather · December 28, 2026

[Dev474](DEV474_WEATHER_RENDER.md) covered a fixed view on PSTV. At the dam on PSTV, timed work averaged 41.27 ms with the original draw and 41.25 ms with camera reuse.
[Dev476](DEV476_INDEXED_RENDER.md) separated direct array costs. Check moving views and handheld frame pacing.

## Quicksave order and loading · December 28, 2026

[Dev473](DEV473_SAVE_ORDER.md) covered the slow-writer race on the host.
The save and slot preference are still separate writes. Check slow
storage on hardware and interruption between writes.

[Dev472](DEV472_LOAD_GAME.md) rejected two invalid loads after death
on PSTV and then loaded M02. Check both warnings on each display and
repeat on handheld. Later corruption and card removal remain risks.

## Interrupted saves and M02 frame time · December 28, 2026

[Dev469](DEV469_SAVE_RECOVERY_AND_M02.md) protects recovery pairs in the menus.
On a case-sensitive host, mixed-case backup names can bypass the writer's
protection. A simulated timeout also exposed stale messages after restart.
See the [adversarial review](DEV480_ADVERSARIAL_REVIEW.md) for the controls
and limits of both reproductions. Check
the warning on both displays, retry on a full card and verify a
normal save to another slot. The M02 dam still needs a sustained
frame-time improvement after the [matched comparison](DEV470_SKIN_COLORS.md).

## Campaign objectives · December 28, 2026

[Dev467](DEV467_EVA_OBJECTIVES.md) changes list order, focus and map
positions. Inspect selected text, scrolling and map placement on both
displays. Confirm an attached marker follows its target on reopening.
M02 still needs ordinary campaign play through the dam and into M03.

## Native presentation and Restart · December 28, 2026

[Dev465](DEV465_NATIVE_DISPLAY.md) corrects the console field used by
TextDisplay and MultiHUD. Inspect actual text, font size and scroll
position on both displays. Test offline Practice separately. Reproduce
the deferred autosave at Restart on hardware with a slow card.

[Dev466](DEV466_QUICKSAVE_FEEDBACK.md) routes quicksave results to the
campaign window. Verify that the message is readable before the death
dialog and alongside active mission hints. Test a busy card and a
refused write on both displays. The [manual overwrite check](DEV468_MANUAL_QUICKSAVE.md)
covers A and B on the host. Check interruption between the save and
preference writes. A storage failure can still leave a stale choice
on the next launch.

For the [M01 waterfall](DEV265_PHYSICAL_CAMPAIGN.md#waterfall-investigation),
the old comparison used one texture. The current default selects the
[second-texture lightmap](../port/platform/renegade_light_map_mode.h).
Compare matched views of the doorway and mist against retail before
changing visibility, geometry or blending.

## Native save follow-up · December 28, 2026

[Dev462](DEV462_NATIVE_AUTOSAVE.md) preserved the old autosave on
a refused write. Its warning failed on PSTV. Check the
[dev464 warning](DEV464_AUTOSAVE_WARNING.md) against the display during
active play and with mission messages already present. Verify manual
recovery and immediate restart after a failure. One pair of timings
behind a loading picture cannot establish a sustained improvement.

[Dev463](DEV463_SAVE_RECOVERY.md) restored a deliberately prepared
backup on PSTV. Repeat across a real interrupted update, after suspend
and on the handheld. Complete the campaign from New Game and resolve
the independent M03 comparison before declaring beta.

## Dev461 campaign follow-up · December 28, 2026

The [M04 rally saves](DEV461_CAMPAIGN_CONTINUITY.md) counted the player and only two
prisoners at zone 101194. Trace the third prisoner's route and the
controller event. Reconcile missing markers 100429, 100425 and 101137.
Four fresh host runs stopped before M03. The later M04 checkpoint
depended on selected saves and two host builds. Test M03 directly
through the autosave menu, repeat the slow write on PSTV and verify
the handheld separately.

## Dev461 · December 28, 2026

The [rank retry](DEV461_RANK_RECOVERY_AND_M02.md) reopened a temporarily unavailable file in the
host test. Verify the warning visually and check full storage, cold
profile recovery and dismissal on handheld. Preserve the original
profile when the file remains invalid. Repeat the M03 autosave timing
on PSTV. One write took 1.33 seconds, including 1.21 seconds to flush
and close. Dev460 recorded 0.25 seconds for the same byte count.

Two fresh 33 ms runs completed objective 203. One 50 ms run
stalled both live and after reload. Secondary 211 differed
between the saves. Earlier tests reached 203 with 211 already complete,
so the difference alone does not explain the outcome. All six longer
continuations from the two 33 ms checkpoints ended in player death
after zone 405117. One inventory value changed on reload
in each of three M03 files from the same moment. A stock PC comparison remains open.

## Dev460 · December 28, 2026

The [rank prompt](DEV460_ZONE_AND_RANK_RETRY.md) can retry a failed write after a successful
profile load. If startup could not open the profile, retrying the score
cannot make that store writable. Reopen and validate the profile before
permitting another write. Keep the existing backup safe. Check dismissal
during shutdown, localized text and real storage pressure on hardware.

Three fresh host campaigns stopped at M02 goal 24, before the two zones
verified from separate saves. A separate goal 23 save completed objective 203 only at 50 ms. The continuation ended after both zone entries with secondary 211 pending. Compare the retained M03 state with
retail. The three failing saves share one expected comparison record.

## Dev459 · December 28, 2026

The [profile tests](DEV459_PROFILE_RECOVERY.md) preserved a good backup
beside a corrupt primary. Recovery required the damaged file to be moved
aside. Rank-write failures still lack a visible warning. Physical storage
faults and handheld rank retention remain open. Three fresh profiles
timed out with objective 203 pending. Compare the events before
completion with a saved start that advances. Check M03 inventory against
retail before changing the comparison.

## Dev458 · December 28, 2026

[Host scoring](DEV458_SAVE_IDENTITY.md) passed with the starting save replaced
or removed. Verify the same rank after a cold launch on both devices.
The M03 inventory discrepancy remains open. Continue the unassisted M02
test from a fresh profile. Verify controls, presentation, long sessions and
upgrades on the player build. See the [beta plan](DEVELOPMENT_2026-12-28_0708.md).

## Dev457 · December 28, 2026

The [PSTV checks](DEV457_RESTART.md) cover Restart after M03 death on dev457 and M07 failure on dev456.
Check loading another slot, handheld recovery and the result on screen.
All nine cold reloads from three standalone 33 ms M03 files still
differed on one inventory value. A fresh campaign must complete M02
and the remaining missions with assistance off. The host pilot
correction alone cannot establish normal player progression.

## Dev456 · December 28, 2026

[Host counters](DEV456_LOAD_REQUEST.md) verified the duplicate request
and the fix. PSTV reloaded the original M07 checkpoint through dialog
197 on dev455 and dev456.

## Dev455 · December 28, 2026

The first standalone M03 checkpoint failed the inventory comparison
three times at 33 ms. M11 ended in death before its first checkpoint
at 16, 33 and 50 ms. The host handoff checks started from saves.

## Dev454 · December 28, 2026

[PSTV verified one M03 quicksave refusal](DEV454_DEATH_RECOVERY.md)
during death. Test manual save behavior, mission failure dialog 197,
and handheld controls and recovery separately. One successful return
to the menu does not cover all failure and restart paths.

The host won M02 from an older checkpoint and reached M03 goal 15.
The fresh profile stopped before 400192. All 18 logged objective rows
and the reported position matched at 405117. Compare intervening
player and world events. Optional pickup suppression did not improve
arrival. Unassisted campaign completion and retail parity remain open.

## Dev453 · December 28, 2026

The [M03 death tests](DEV453_RECOVERY.md) leave mission failure
dialog 197, handheld controls and longer survival open. The player
survived the timed input on dev453. Rejection during death still
needs a hardware test.

In M02, nine unassisted continuations from saves after key 6 ended
before 400192. Compare against the earlier successful approach.
A missing target for 400270 cannot establish arrival. Keep full
campaign completion and player-visible parity open.

## Dev452 · December 28, 2026

The [M03 comparison](campaign/M03_READINESS.md) still differs on one
inventory value. Check that conversion on retail and handheld.
Confirm which callback completed 1002 and check the entire level
without assistance. Physical storage failure, handheld control and
player-visible feedback remain open.

## Dev451 · December 28, 2026

The [menu tests](DEV451_SAVE_MENU.md) cover simulated directory errors
and a delayed writer on the host. Verify the save notice,
slow media, physical storage failure and recovery on handheld.

The [M03 comparison](campaign/M03_READINESS.md) after 1002 still
fails on one inventory field. The original loader has the same
conversion. Dev452 reproduced the difference on PSTV. Check retail.
Both runs from the scientist save ended at goal 20. The complete
fresh campaign, visuals, audio and lifecycle remain open.

## Dev450 · December 28, 2026

The [recovery test](DEV450_SAVE_RECOVERY.md) starts with the file
layout left by an interrupted replacement. Actual power loss, full
storage, removal, a failing directory scan and visible feedback on
both devices remain untested. A partial file alone cannot restore
the last completed save. The host link tests do not establish how
the Vita filesystem treats links.

All eight fresh [M02 attempts](campaign/M02_READINESS.md) ended in
death. The uneven profile ran out of retries in M01. Check the
approach with ordinary player controls. The M03 route stopped after
secondary 1002 appeared, before its completion check. Compare later
script state across reloads. The pilot results do not settle visible
content, audio, suspension or handheld input.

## Dev449 · December 28, 2026

The [M02 win on PSTV](campaign/M02_READINESS.md) started just outside
the final trigger. The fresh campaign still stops in M02. The host win
from the dam did not reproduce at the two shorter simulation steps.
Observe the original zone entry before treating 400270 as traversed.
The [M03 beach test](campaign/M03_READINESS.md) recorded the initial
empty list filling after the opening conversation. Check the rest
of the mission and investigate the host stop at goal 15. One
briefing frame dropped. Subtitles were unavailable and picture and
sound were not observed.

On PSTV the first dam save took 1.437 seconds on dev448 and 1.232
seconds on dev449. Saving on the M03 beach took 1.487 seconds.
Measure player-visible delay and compare the path timings
at matched simulation points across the two platforms.
Test rear-touch release, first-frame right-stick input, save recovery
and lifecycle on handheld. The path record fix addresses one layout
incompatibility. It cannot establish cross-platform parity for every
saved object.

## Dev447 · December 28, 2026

The [Triangle test](campaign/M02_READINESS.md) confirmed the player
action and exit on PSTV. It does not explain the earlier transition
without a button press. Continuous camera and handheld checks remain.

The [quicksave fallback](DEV447_QUICKSAVE_ROTATION.md) cannot protect
rotation if both preference writes fail or the process stops between
the save and the first successful preference write. Check on-screen
feedback and handheld storage behavior. No full-card test was run.

All three fresh host profiles reached M02. Ordinary retries still ran
out during the [approach to the dam](campaign/M02_READINESS.md).
Six of 12 attempts reached 400990 on foot. A host replay from a
native PSTV save reached 400501 once. Confirm progression under
normal controls, including M02 to M03, on the physical player build.

## Dev446 · December 28, 2026

Remote PSTV input and WWUI state confirm [M01 objective selection](campaign/M01_READINESS.md).
Map content, text legibility, audio and physical controls remain unverified.
Test multi-touch drags, interrupted contact and focus changes on handheld.
The remote tap delay is a separate observation.

The 16 ms unassisted pilot exhausted its M01 retries. Both later host
runs died before the [M02 dam terminal](campaign/M02_READINESS.md).
Vehicle occupancy survived the cold load at zone 400991. All eight
moving attempts lost the vehicle before zone 400990.
No continuous physical campaign, long moving handheld restart test
or [beta acceptance](campaign/BETA_READINESS.md) is recorded.

## Dev445 · December 28, 2026

The [M08 checksum correction](campaign/M08_READINESS.md) recovered the
failed checkpoint. An independent inventory comparison still detects
the original empty-clip refill rule in some assisted saves. Preserve
the strict comparison and check ordinary inventory separately.
Long moving restarts on handheld, M02 scientist progression and
[M07 evacuation](campaign/M07_READINESS.md) reliability remain open.
An assisted start and a log of the ending cannot establish player-visible
parity, intelligible audio or an unaided campaign. [The PSTV finale](campaign/M11_READINESS.md)
reached EOF with six dropped video frames. Check the provider's missing
subtitle report against the matching retail edition. The handheld input
timing issue remains open. No dev445 handheld test was performed.

## Dev444 · December 28, 2026

The [M08 tests](campaign/M08_READINESS.md) covered short forward and
lateral walks. No sampled attachment explains the larger VRAM change
on the archived handheld route. Repeat past the prison gate with
in-play samples. Unassisted host runs still died before finishing M08.
The host can verify score handoffs and saved ranks while movie playback
is skipped. Verify the full sequence and saved progression on hardware.

## Dev443 · December 28, 2026

The pilot now completes the selected lessons without the 50 ms detour.
The full tutorial still needs physical checks of ladder movement, audio,
controls and the ending. Stationary M08 restarts stabilize, but the three
moving handheld runs lose more free video memory. Repeat travel and
restart on the same build before diagnosing a leak.

## Dev442 · December 28, 2026

The 50 ms host pilot repeated Sydney's lesson before completing M00.
Unassisted M02 and M08 attempts ended in player deaths. The M02 host
handoff used a scripted setup. Handheld diagnostic input does not verify
normal button response. Check the new busy-slot notice on device and
keep M08 death restarts separate from ordinary same-save reloads.
See [campaign beta readiness](campaign/BETA_READINESS.md).

## Dev433 · December 27, 2026

On handheld, M08 free graphics memory dropped from 11.76 MB to 9.20 MB after two restarts. The [prerelease results](../docs/releases/A3.5-dev433.md) leave longer restart behavior, increased load times, save delays and late or missing speech open. The dev419 startup exit report also remains unresolved.

## Dev312 · 2026-12-18

Early cannon destruction induced from the beach left the gunboat 408–414
units short of the withdrawal goal. Check reachability in normal play
before altering authored routes. Both assisted late routes reached the
goal. Full M03 progression and physical verification remain open.

## Dev310 · 2026-12-18

The M03 gunboat reached both destinations in an assisted host run.
Normal progression, cannon destruction, withdrawal and physical behavior
remain unverified. No hardware deployment occurred.

## Dev309 · 2026-12-18

Dev306 verified both navigator jumps on hardware using Start. Dev309
verified M03 inlet kill dispatch on host only. Later gunboat route timing,
physical behavior and the M11 spawner gaps below remain open.

## Dev304 · 2026-12-18

The navigator's request grammar, orderly handoff, ARM package and Vita3K
identity are verified, but no physical chord or resulting mission/save load has
run. It is development-only and mission replay does not prove normal campaign
progression. The canonical suite remains incomplete under the traced LSan
runner and without host curl headers. Three retail-authored M11 fodder bindings
at spawners 100581, 100582 and 100586 still lack recovered implementation;
their player-visible AI behavior remains an open parity gap.

## Dev303 · 2026-12-18

The M11 Score-to-finale-to-main-menu catalog path now passes on the host. The
host intentionally used the no-decoder skip branch, so physical finale Bink
video, subtitle and audio playback remain unverified. Complete mission
gameplay, visual parity, frame pacing and physical save durability remain
open. Dev285 remains the latest physical campaign session.

## Dev302 · 2026-12-18

Adjacent campaign handoffs now pass from M01 through M11 on the host. This
does not prove full mission scripting, delayed events, visual parity, frame
pacing or physical save durability. M11-to-finale presentation and complete
mission playthroughs remain open. Dev285 remains the physical baseline.

## Dev301 · 2026-12-18

Normal New Game-to-ending progression and physical save durability remain
open. M11 can kill an idle player after a valid reload through authored
combat. Physical timing and visuals remain unverified.

## Dev300 · 2026-12-18

Physical first-play timing and memory remain open. Earlier host save
fixtures did not check campaign catalog state against the archive at
admission. Recheck those saves with the same rule as Vita.

## Dev299 · 2026-12-18

The host death-menu check uses scripted player deletion. Natural deaths,
restarts from saved positions and complete mission sequences need further
evidence. The physical impact of audio cache growth remains unmeasured.

## Dev298 · 2026-12-17

Practice rotation passed on the host. Physical rotation and live TT delivery
remain unverified. Campaign death and restart still need an integrated check.

## Dev297 · 2026-12-17

Late vehicle owners now resolve in offline TT fixtures. Live TT arrival
order, cross-round replication and physical testing remain open.

## Dev296 · 2026-12-17

Player vitals, inventory, objectives and script bindings matched at all
12 host checkpoints. Extended idle runs can end in player death. Normal
progression through the M09 door still needs gameplay evidence. Offline
TT vehicle owner arrival order and purchase lock timing are under review.

## Dev295 · 2026-12-17

All twelve isolated host reloads and fourteen offline map restart tests
passed with leak detection. Inventory, script bindings and objective state
still need comparison across the save boundary. Natural campaign completion,
different-map rotation, live TT sessions and physical testing remain open.

## Dev292 · 2026-12-17

New host saves in the experimental dev293 M02 and M03 reload probe still fail during restoration. Full campaign progression, extended Practice matches, physical performance and live TT play remain open.

## Dev291 · 2026-12-17

TT seat order is covered by isolated tests. Cross-round ownership and late arrivals in a live TT session remain unverified. Dev290 host runs exposed M03 weapon leaks and missing host WWUI setup in Practice and purchase tests.

## Dev290 · 2026-12-17

Physical controller timing, PSTV, live TT chat and radio delivery remain unverified. Later missions and full Practice matches still require integrated testing.

## Dev289 · 2026-12-17

Full save reloads, audio callbacks, AI behavior in later missions, Practice and live TT compatibility remain unverified. Old saves cannot reconstruct dynamic state they never recorded.

## Dev288 · 2026-12-17

Verify M07 tank targeting, Skirmish defenses, LAN hosting and TT round changes on hardware. The script audit still has 21 unresolved bindings. Save and reload coverage is incomplete.

## Dev287 — 2026-12-17

Hardware comparison remains open for M02 gantries, lift, door and weapon loading. Profile sound reads, C4, impacts and save latency.

## Dev286 — 2026-12-17

Verify M02 weapon switching, glass and lift floor. Investigate the Obelisk catwalk and first-frame audio spike.

## Dev285 — 2026-12-17

The logo defect is closed for dev285 main menu startup. Verify M06 and M08 bosses, M10 dialogue, gameplay timing and the complete campaign separately.

## Dev284 — 2026-12-17

The tester confirmed the main menu logo remains missing despite the texture load and mesh submission. Investigate projection, visibility and draw order.

Verify M06 and M08 boss attacks, contact, explosions and mission handoff on hardware. M10 dialogue and gameplay performance still require physical comparison.

## Dev283 — 2026-12-17

Check M10 troop dialogue, left/right balance and material rendering on hardware. No frame-rate improvement or full campaign completion is established.

## Dev282 — 2026-12-17

After hardware approval compare M01 escorts, fresh M02 recalls and M08 patrols. Older saves may contain invalid home positions. The M04 mess hall reinforcement handler is unresolved.

## Dev281 — 2026-12-17

Verify replacement attack timing, cover use and dialogue on M01 and M02 after device approval. Retail equivalence and the scripted AI gaps remain open.

## Dev280 — 2026-12-17

One host uniform worst case rose. Hardware FPS, audio continuity, visual parity and the unresolved campaign script bindings still need evidence.

## Dev279 — 2026-12-17

Hardware comparison remains pending. The M02 rendering bottleneck cannot be attributed to GPU work from vblank counts alone. A blanket vertex color cache bypass regressed repeated vertices.

## Dev278 — 2026-12-17

Sustained M02 render cost, 21 unresolved authored script bindings, two source attachments and visual parity remain open. No physical dev278 result.

## Dev277 — 2026-12-17

Host worst-case mixer timings varied. Dev269 recorded 238 silent blocks across the three routes. Hardware frame pacing, audible continuity and the menu logo remain unverified on dev277.

## Dev276 — 2026-12-17

Dev269 reused stale audio observations on M02 entry. The physical effect of dev275 and dev276 on recurring gaps, first audio updates and silent blocks remains unmeasured. The logo still needs visual confirmation.

## Dev275 — 2026-12-17

Dev269 recorded recurring 30-frame gaps and silent blocks. The player reported a missing menu logo. The M02 reload recording reached frame 31,080. The tester intentionally paused and slept the device before reaching the scientists and Möbius.

## Dev274 — 2026-12-17

The dev269 flight trace shows periodic gaps outside frame work, additional audio contention and long first audio updates. Logo hardware comparison remains pending.

## Dev273 — 2026-12-17

M02 quicksave B resumed on dev269. Silent blocks, first-frame costs and missing logo still require direct hardware comparison.

## Dev272 — 2026-12-17

Dev269 reached M02. Mixer lock starvation and simulation spikes persist. Check the logo and new file reuse on hardware.

## Dev271 — 2026-12-17

M01 reached M02 on dev269. Audio and animation stalls, save latency and the player-reported missing logo still require hardware comparison.

## Dev270 — 2026-12-17

The logo path and retail read changes need physical comparison. Dev269 M01 has repeat sound-loading hitches and intermittent silence.

## Dev269 — 2026-12-17

The main menu logo is missing despite successful model and texture loading. Frame pacing, audio balance, save latency and M02 require physical review.

## Dev268 — 2026-12-17

Vita audio continuity, onset hitches, save stalls, frame pacing, visual parity and M02 reload remain open. MP3 host median rose in the pooled comparison.

## Dev267 — 2026-12-17

Hardware audio starvation, game-thread storage hitches and simulation tails remain open. The M01 waterfall, dev266 ladder prompt and M02 reload need device checks.

## Dev266 — 2026-12-16

M02 reload, completion and later missions remain open. The M01 waterfall gap, audio dropouts and simulation spikes persist. The dev266 ladder prompt needs a device check.

## Dev265 — 2026-12-16

Verify gun shading, natural destruction, audio, waterfall, controls, frame spikes, Quit and M01 progression on Vita. M02 remains open.

## Dev264 — 2026-12-16

Tank effects resolve directly but fail at recycler lookup (explosions no longer use that recycler; on the host every explosion type shows its emitters on repeated firing, hardware confirmation is open). Waterfall visibility differs by camera sector. Audio stutter and medium tank barrel shading need hardware comparison.

## Dev262 — 2026-12-16

Dev262 needs physical confirmation of exit, popup layout, audio and hints.
Waterfall and tank effects remain unresolved. M02 is unverified. The
late dev259 profile lost timing samples. Content remains at 6/10 with
23 open script items.

## Dev261 — 2026-12-16

M01 death popup alignment, blank Quit dialog, waterfall, tank effects and
music balance remain open. Audio retry and English captions await hardware.
No M02 evidence. Content remains at 6/10 with 23 open script items.

## Dev260 — 2026-12-16

Dev259 reached M01 gameplay beyond the former frame-six stall. This
single run does not establish repeatability. Save reload, completion
of M01, the M02 handoff, all 23 script gaps and the full campaign remain
open. Dev260 has no physical evidence.

## Dev259 — 2026-12-16

A remote gate poke without nearby listener callbacks stalled M01.
The nearby route passed. Missing responders, normal play, autosave
persistence, the dev197 freeze and dev236 save hang remain unverified.
All 23 script items remain open. Only M13 and M01 host diagnostics
are authorized.

## Dev258 — 2026-12-16

A separate host handoff exposed reentrant score dialog destruction.
The isolated correction reached M01 and stopped on logical sound ID
400004. Neither correction is in dev258. No natural mission win, save
round trip, physical freeze resolution or additional script closure.
Only M13 and M01 host diagnostics are authorized.

## Dev257 — 2026-12-16

No whole-world transition or physical retry has been verified. The M01
freeze, save hang and 23 unresolved script items remain open.

## Dev256 — 2026-12-16

The split Vita loader does not clear CoreShutdownComplete. The isolated
control-flow reproduction skipped all 24 teardowns. M01 freeze causality
is unknown. All 23 script items remain open.

## Dev255 — 2026-12-16

Verify actual mix, save serialization, interrupted writes and reload on
hardware when play resumes. A failed preference write may still leave a
stale next slot. The dev236 hang and dev197 PSTV freeze remain unresolved.
Dialogue started from a completion callback can advance one frame early.
The isolated correction has host evidence only. All 23 script items remain
open. M01 evacuation remains under investigation.

## Dev254 — 2026-12-16

The isolated quicksave regression covers slot selection only. Verify
actual serialization, the dev236 hang, reload and physical persistence
separately. Refusal of the preference write can leave a stale slot across
restarts. First-run audio still initializes all categories at full volume
in dev254. The M01 Hand of Nod evacuation has no confirmed trigger.
The dev197 PSTV freeze remains unresolved. No new physical acceptance.

## Dev253 — 2026-12-16

Host timing and buffer ownership are verified. Physical mix, spatial
motion and voice reuse still require a listening test. The paired VDB
status check failed. No new physical evidence or explanation for the
dev197 PSTV freeze. The 21 authored and two literal script items remain
open.

## Dev252 — 2026-12-16

The isolated tests establish first-load and view-state behavior only.
They cannot prove a whole mission or PC save round trip. The historical
dev197 freeze remains unexplained. VDB returned no route on the latest
status check. No new physical evidence. Keep the 23 script items open.

## Dev251 — 2026-12-16

The reproduced M01 moving-attachment dropout is fixed in isolated host
tests. Real listener motion, pan, lifetime and audible mix need hardware
evidence. The archived dev197 PSTV stall has no proven cause. The last
logged cinematic command alone cannot identify it. A3.1.4 remains the
accepted M00 build. 23 script items remain open.

## Dev250 — 2026-12-16

The ARM save-width mismatch is corrected for the 23 identified fields.
The host walk agrees on size for all 2,232 effective stock PC registrations.
Review the 82 extra fields, duplicate IDs and semantics before claiming
cross-platform save compatibility. The separate 23 unresolved attachments
and 26 additional callback overrides remain open.

The M01 attachment probe loses a moving sound even with a listener 0.05 units
away. The camera still disables its second listener under the Vita guard.
Both are open for dev251. No causal link to the dev197 PSTV freeze is known.

## Dev249 — 2026-12-16

All registered script slots resolve in the ARM ELF. Runtime registration,
the 26 added overrides across 18 scripts and the 23 unresolved attachments
still need independent review. Dev249 ARM object debug records show 23
one-byte enum autosave fields including M11's signed location. Verify PC
field widths and preserve earlier Vita data before changing persistence.
The dev197 PSTV M01 intro freeze remains open. The dev249 Vita3K install
provides no execution or hardware evidence.

## Desktop Steam baseline — 2026-12-16

The active Steam installation has M09. The older missing-file observation
applies to the non-Steam recovery copy. The current campaign audit leaves
21 authored bindings and two source attachments open for content review.
These include three M11 spawners and literal M04/M09 attachments. Search
results from Scripts.dll do not establish retail equivalence. See
[the Steam audit](campaign/SCRIPT_BINDING_CLOSURE.md).

## Current closure qualification — 2026-11-04

General all-top-level-MIX mounting is implemented with original owners and
focused non-play lookup/sanitizer evidence. Duplicate-provider precedence,
redundant supplemental indices and always3.dat version/provider reconciliation
remain OPEN; see RETAIL_ARCHIVE_ROUTE_AUDIT.md. Historical unreachable-key
counts are not gameplay omission counts. Final runtime ARM object compiles;
full-link/package/runtime evidence is still absent for this change. always3.dat
has 12 unique and 26 byte-different overlapping entries; its exact provider
version/precedence is OPEN. Research: 39/100; older totals below
are historical.

Retail-first discovery is now retained in RETAIL_CONTENT_BASELINE.md. A local
Steam-linked data root lacks required M09.mix; a reference has it and all 30
common archives match. This is a dataset gap, not proof of an engine omission;
no retail files were changed. General manifest/repair preflight now rejects it
using campaign-derived requirements. Fifty manual feature seeds and every
mission's sequence/semantic review remain OPEN. A minimum asset pass is not a
gameplay/content pass. Root/provider version equivalence also remains OPEN.

The full direct dev246 ARM graph now compiles/links, but source completeness
and functional coverage remain unproven. Track current missing/fix/relink work
in REMAINING_PORT_INVENTORY.md, including original subtitles, audio effects,
excluded owners and the scoped FFmpeg enum seam. See
DEV246_NATIVE_LINK_CLOSURE.md for matching hashes and ABI qualifications.
Research: 36/100 rounds. No play tests until remaining port/inventory closure;
older runtime-test next steps below are superseded during this hold.

## 2026-10-05/06 consolidated (all source-only unless stated)

- **Campaign cross-mission texture gap (source-mitigated, cosmetic).** `lv8_hbag.tga` (prop `DSP_H-BAG`,
  preloaded by the M01 and M04 `.dep`) exists only in `M08.mix`. The PC mounts every `data\*.mix`; the Vita
  mounts M00 plus the selected mission MIX. `a31_vita_runtime.cpp` now mounts `Data\M08.mix` as the
  lowest-priority fallback for M01/M04 only and logs `A4 campaign: retail M08 texture fallback mounted`.
  ARM syntax-checked only; needs a build and an M01/M04 run. See [asset closure](campaign/ASSET_CLOSURE.md).

Evidence class: nothing below has a physical Vita result yet. Host tests and
reviews are noted where they exist.

- **Application memory budget (open).** newlib heap raised from the 128 MiB
  default to 192 MiB with `ATTRIBUTE2=12` (extended user memory). Follow-ups
  add a weak heap-size reference, newlib mallinfo logging after
  `vglInitExtended` (8f5d092, e83fe91), one-shot vitaGL pool free-byte logs
  (01f5ac7), a 24 MiB vitaGL floor for cinematic preset warming (96dffb1) and
  M00 texture prewarm (f35bcdf); see the vitaGL pool gating analysis
  (e6217f1). Whether Vita and PSTV grant the extended budget, the resulting
  pool size and M13 heap high-water remain unverified until a candidate runs.
- **Atomic save writer (open, physical).** Saves are staged to
  `<slot>.pending` and moved over the slot with a `.previous` fallback
  (Vita `sceIoRename` cannot replace); a crash between renames leaves
  `<slot>.previous`, restored on next slot access. A host test covers a stale
  `.pending` left by a crash (0214d5d); each write now logs
  duration/size/result/path (65da314, 652a872); rank, movie-unlock and TTFS
  manifest stores use the same replace helper (ca83444, 48a2a7f). Physical
  repeat quicksave/reload remains unverified.
- **Staging-patch guard policy (mostly resolved by review).** 164 of 231
  recently touched patches change load/save/lifecycle behavior without a
  `RENEGADE_VITA_PORT`/`__vita__` guard. `UNGUARDED_PATCH_REVIEW.md`
  (92be9b9), `WOL_BOUNDARY_PATCH_REVIEW.md` (ae1347f) and
  `PORT_GUARD_SWEEP.md` reviewed every originally named patch: none needs a
  guard. `RENEGADE_VITA_PORT` is also set by host test trees, so it means
  "port build", not "Vita only"; use `RENEGADE_HOST_ABI_TEST` or a new define
  to tell them apart. Still open: a written policy statement, and checking
  retail `campaign.ini` for duplicate backdrop entries, because
  `commando-a36-campaign-backdrop-selection` changes last-match to
  first-match.
- **Retail M11 fodder-guy scripts absent (OPEN content parity; recorded cf7904c).**
  Spawners 100581, 100582 and 100586 name
  `M11_ObeliskWall_FodderGuy01_JDG`, `M11_ObeliskWall_FodderGuy02_JDG` and
  `M11_TempleRoof_FodderGuy02_JDG`, which are not in the released Scripts
  source (`reports/generated/sweeps/live_script_bindings.json`).
  `ScriptRegistrar::CreateScript` returns NULL, the provider records a lookup
  miss, `ScriptManager::Create_Script` (`staging/combat/scripts.cpp`) logs
  "native provider missing script", `SpawnerClass`
  (`staging/combat/spawn.cpp`) attaches only non-NULL scripts, and save/load
  skips unknown names. If triggered, these soldiers would lack their per-unit
  script. [Dev355](campaign/M11_READINESS.md) observed no spawns from these
  three IDs in either assisted rally branch. Retail reachability remains open.
  Verify matching retail script-library/reference evidence and determine the
  omitted gameplay before classifying the discrepancy. Null-safe handling is
  not a content-parity pass. Not physically checked in M11.
- **Original Technical Options (open).** Reachable through
  `OptionsMenuClass::On_Command`, independent of its null dialog-factory slot
  (do not populate that slot unless the direct owner is removed). Technical
  options and the Audio, Video and Performance tabs are linked and require
  their complete directly addressed control sets at resource generation.
  Opening, applying, audio/performance persistence, fixed Vita video
  presentation, layout and repeated entry remain executable and physical
  gates.

## Earlier open gaps (pre-2026-10-05)

- Every child tab selected by the original Controls menu now has a strict
  canonical-resource contract. Physical rebinding, saved-profile restoration,
  sniper scope/zoom input and repeated dialog lifetime remain unverified.


- The multiplayer Help template now requires every original key-label control.
  Vita label text, navigation, repeated entry and rendered layout remain
  executable and physical evidence gates.

- Practice/LAN/Direct-IP pause routing, LAN refusal cleanup and in-game chat
  resource presence now have source closure. Opening, operating and repeatedly
  leaving the C&C reference and chat dialogs, plus failed LAN connection
  recovery, remain executable and physical evidence gates.

- Campaign save/load, INI, registrar and script translation-unit closure is
  complete by source inspection, with all 13 campaign units asserted as a
  subset of the released `Scripts.dsp` inventory. Natural mission success to
  score/movie/next-level, failure/death, ordinary save restore and script-state
  reconstruction still require executable and physical evidence after the
  validation hold.

- `ww3d2/meshbuild.cpp`, `polyinfo.cpp` and `stripoptimizer.cpp` remain
  deliberately unselected after caller-level reconciliation. The apparent
  `MeshBuilderClass` consumer in `wwphys/bpt.cpp` is wholly disabled by the
  released file's top-level `#if 0`, `dynamesh.cpp` does not call the
  `PolygonInfoClass` out-of-line methods, and the strip optimizer's live caller
  is the excluded desktop `dx8renderer.cpp`. Revisit only if a non-obsolete
  original caller enters the Vita graph; filename presence alone is not a
  source-closure defect.

- The missing `inputconfig.cpp` record implementation is now selected beside
  the existing manager and Controls Save/Load dialog. ARM linkage, profile
  creation, rename/overwrite/delete, restart persistence, corrupt-profile
  handling and physical controller behavior remain unverified.

- The original LAN host preset Save/Load dialog is now reachable from host
  options and retains original game-data validation and preset semantics.
  Custom configs are rooted in `user/`; the retail default is fallback-only,
  slave-server behavior remains excluded, and WWUI list pointers use the
  existing ILP32/host-token boundary. Compilation, dialog presentation,
  save/load/delete persistence, invalid-settings messages and repeated entry
  remain unverified under the validation hold. Final server-config
  close/atomic-replace failure now keeps the dialog open and reports the
  released storage error; failed deletion keeps its row in place. Opening the
  dialog performs up to 498 user-file availability probes, so physical latency
  remains unknown.

- The complete Vita frontend now selects the linked original `GameInitMgrClass`
  and `DlgMsgBox` through their compatibility headers; their earlier
  full-profile no-op declarations were a source-wiring and ODR gap. Packaged
  LAN sources already select the linked real dialog manager and
  connection/refusal dialogs directly.
  Compile/runtime behavior and physical dialog presentation remain unverified
  under the active validation hold. The original `DlgMPTeamSelect` is now
  selected through a LAN/direct-IP adaptation: released WWUI controls, live
  player lists, side choice, `MPChooseTeamSignal` and authoritative
  `cChangeTeamEvent` remain intact, while only WWOnline session/channel/profile
  inheritance and handlers are excluded. Canonical dialog 246 and its required
  controls join the generated templates. Compilation, rendered controls,
  selection submission, server acceptance and repeated-dialog lifetime remain
  open evidence gates.

- The full-port gameplay boundary no longer unconditionally disables both
  original projector lists or forces `SHADOW_MODE_NONE`. Original scene and
  settings ownership can now route authored projectors with existing textures
  through the retained material-pass adapter. Generated render-target shadows
  now have a source-only texture/FBO/depth/bind/restore route, but projector
  pixels, frame cost, cleanup and physical behavior are unverified. The source
  ownership and acceptance prerequisites are enumerated in
  `NATIVE_RENDER_TARGET_BOUNDARY.md`; the adjacent D3D Vita project had no
  completed boundary to import.

- Direct-IP repeated rounds now have source wiring for separate current/pending
  stock and TT providers, guarded win-event identity, post-Core_Shutdown
  publication, Glacier supplemental rotation and next-generation replicated
  player admission. The path is uncompiled and unvalidated under the active
  hold. Repeated stock, TT-owned, override-only, same-map and changed-map rounds
  each still need distinct ARM and runtime evidence. Because the admitted TT
  resource protocol has no explicit end-of-offer packet, the resolver freezes
  the session resource groups present at the reliable win event and fails the
  transaction if that generation mutates before publication. This deliberately
  treats `cWinEvent` as the offer boundary; local source proves earlier reliable
  packets are serviced first, but does not prove a server cannot send a relevant
  group afterward. Reference protocol evidence or an explicit offer-completion
  signal remains required before runtime acceptance.
- Beacon save/load has source wiring for warning time, weapon-definition
  identity, conservative legacy recovery and armed-audio reconstruction.
  Physical save return, reload during arming/armed states, detonation/finale
  continuation and repeated checkpoint stability remain unverified.
- New manual, quick and cGod serialization paths reject the ambiguous original
  `SINGLE_DEAD` terminal state, whose saved integer cannot distinguish player
  death from mission failure. Autosave waits for `SINGLE_RUNNING`. This closes
  new terminal-save creation in source without changing the original format;
  legacy terminal saves and physical UI behavior remain unverified.
- Practice, LAN and Direct-IP pause input now follows the released multiplayer
  menu rule: Combat remains active, network updates continue and the original
  C&C reference location opens. Missions retain suspended EVA ownership.
  Multiplayer menu pixels, live-match behavior, exit actions and repeated
  open/close stability are source-only and unvalidated.
  The concrete C&C reference dialog, canonical resource 245 and suicide event
  are selected; Main Menu now defers teardown through `GameInitMgr`. Compilation,
  control rendering, help/suicide/team-change/back actions and server behavior
  remain unverified.
  Original team, battle and server information presenters and resources are now
  selected and receive their released input actions from the native frame.
  Compilation, Vita bindings, hold/release lifetime, live data and rendering
  remain unverified.

- The full-port Vita graph selects the original `MultiHUDClass` implementation;
  the compatibility header includes `multihud.h` on Vita when the demo profile
  is off, and CMake links `commando/multihud.cpp`. The older claim that a no-op
  multiplayer HUD stub still replaced this path was stale. Original overlay
  pixels, player/team data, scaling and repeated-round renderer lifetime remain
  unverified and cannot be inferred from source selection.

2026-10-04 Dev229 replaces the per-vertex projected-UV division with opt-in
divisor storage and fragment division.494 contracts and ARM link pass, with
production storage/interpolation and48 shader-source interface checks retained.
Native GPU shader compilation and projected pixels remain unverified. Original
additional procedural passes, projector targets and actual mapper/effect routes
remain independent open boundaries. Mixed wchar_t ABI remains open. The older
float2-only discovery below describes Dev228, not current patched dependency
source. See [projective evidence](PROJECTIVE_TEXTURE_COORDINATES.md).

2026-10-04 Dev228 corrects the direct/generated-coordinate normal transform
under nonuniform scale/shear.1,000 host cases,492 contracts and ARM link pass;
native lighting and performance remain unverified. Projected texture coordinates
still divide before interpolation: pinned vitaGL immediate storage/API and fixed
function shader varyings carry only two components, so application-only changes
cannot preserve the divisor. Full projective support and mixed wchar_t ABI remain
open. See [normal/projective boundaries](NORMAL_TRANSFORM_AND_PROJECTIVE_BOUNDARY.md).

2026-10-04 the retained ambient26/139 numeric mismatch is corrected. Dev227
passes the literal-state regression,492 focused tests and136 ARM compile/link
actions. This establishes API identity, not physical lighting correctness;
material/UV/specular behavior and mixed wchar_t ABI remain open.
See [ambient state evidence](DX8_AMBIENT_STATE_ID.md).

2026-10-04 invalid-pitch raster lock leaks are corrected at the SurfaceClass
boundary.19 production-method sanitizer cases,492 focused contracts and651
Dev226 ARM compile/link actions pass. Actual native provider allocation,
texture upload and text/effect pixels remain unverified. Existing mixed wchar_t
ABI warnings are unchanged. See [surface cleanup](SURFACE_RASTER_PITCH_CLEANUP.md).

2026-10-04 the optimized selected-script review denominator is classified.
The two live M03 RMV pointer warnings are removed without changing payload,
animation or save-slot behavior. The remaining PDS pointer receiver and its
sole attaching controller have zero bindings across27 maps and no selected
sender, so the row is `excluded_with_proof`. Dev225 passes491 contracts and634
ARM actions. Native M03 engineer behavior remains open; this warning closure is
not mission acceptance. See [script cluster evidence](SCRIPT_LAYER_SWEEP.md).

2026-10-04 M08/M10 Apache controller bounds are corrected. Eight unchanged
original invalid callback routes reproduce under UBSan; corrected routes,
valid slots and high reload IDs pass. Dev224 passes491 fast contracts and634
ARM actions. The all-map metadata surface retains one M10 controller binding
but no M08 controller/child binding, so native callback reachability and mission
behavior remain open. Three PDS/RMV pointer-cast warnings and the mixed wchar_t
ABI warning remained at that checkpoint. See [script cluster evidence](SCRIPT_LAYER_SWEEP.md).

2026-10-04 M09 camera overrun is corrected:the original callback fails at index
five under UBSan;the bounded five-slot callback passes four cases and host/ARM
links.15 authored M09 instances are found across27 maps. Actual zone entry,
camera effects and native mission acceptance remain open. Three pointer casts
remain review leads.44 selected script units
compile;all45 behavioral rows remain unknown. See
[compiler diagnostic sweep](SCRIPT_COMPILER_DIAGNOSTICS.md).

2026-10-04 Mission03 host-width correction:three verified pointer-through-int
exchanges now use scoped process-local host tokens. Actual sender/receiver
sanitizers, host runtime link, Dev222 ARM link and485 contracts pass. Native
preprocessing remains unchanged; full M03 gameplay, other pointer assumptions,
observer lifetime and physical acceptance remain open. See
[script cluster evidence](SCRIPT_LAYER_SWEEP.md).

2026-10-03 compile closure removes17 stale current compilation labels. Runtime
gaps remain open; original textureloader.cpp compiles separately but remains
outside the runtime graph. Canonical ASan trim overlap is repaired; the rebuilt
M13 player-damage and prewarmed fixtures pass. Verified WSL data avoids the host
storage timeouts without an engine change. Canonical packaging, Vita3K install-only
hash verification and clean ARM CI pass; runtime and full sweeps remain open.
See [compile closure](COMPILE_CLOSURE.md).

2026-10-05 follow-up rejected direct reuse of the desktop FVF queues: the Vita
link graph selects `ww3d_dx8_boundary.cpp`, while the FVF registration and
category implementation in `dx8renderer.cpp` is excluded. The replacement
native adapter now retains Mesh/MaterialPass references, separates rigid,
skinned and delayed-rigid FIFO work, restores transition Push/Pop ownership and
submits uniform-pass material/shader/texture state through the existing native
mesh emitter. It is source-only and unvalidated. The queue preserves broad
original ordering but not desktop FVF-category interleaving. A subsequent
source-only change ports rigid per-polygon APT selection and keeps the original
whole-mesh skinned branch. Generic projector pixels, mapper behavior, repeat
lifecycle and projector render targets remain unvalidated or unsupported. See
[procedural material owners](PROCEDURAL_MATERIAL_OWNER_REVIEW.md).

2026-10-03 effect sweep confirms native decal omissions. A source correction
restores original traversal/distance queueing, native flush and rigid/skinned
draw bodies through the original DX8MeshRenderer list owner. Four source-only
restoration checks pass; uncompiled. Native `D3DRS_ZBIAS` now maps to bounded
filled-polygon offset with the DX8/OpenGL sign conversion and explicit zero-state
disable, but its physical sign and magnitude remain unaccepted. Original
explosions generate decals through `PhysicsScene::Create_Decal`. Original queue
order, parent transforms/deformation, material runs and indexed geometry must
remain preserved. Source finding only; no per-mission decal count or physical
effect claim.

2026-10-03 cinematic HLOD review connects15 M01 helicopter light child records
to the native DazzleRenderObjClass::Render early return. A source correction
restores the unchanged original body on Vita, original DAZZLE.INI initialization
and teardown, and interactive full-mode initialization. Headless host validation
retains its explicit rendering skip. Eleven source-only checks pass; the patch
is uncompiled and native type loading, visibility and pixels remain unverified.
This is unfinished full-port presentation, not asset closure.
Original particle point/line groups reach indexed draw submission separately;
neither native effect fidelity nor physical pixels are accepted. See
[effect owner review](AI_ACTION_OWNER_REVIEW.md). No build or launch.

2026-10-03 Combat startup-script discovery now includes Tutorial's authored
MTU_Commando_Startup and attached MTU_Commando; previous placed-binding closure
omitted both. Original cGod lifecycle selects this script, and native source
calls that owner.37 Python checks pass; runtime attachment, instructor control
restoration and vehicles remain unverified. See [AI/action owner review](AI_ACTION_OWNER_REVIEW.md).

2026-10-03 required level-load outcomes now propagate in native source for
dynamic/static open/subsystem failure and absent required dynamic chunks.
Optional definition calls remain nonfatal. A first-error latch stops world
finalization after original reference relinking. Source/Python checks pass;
partial-world cleanup, valid loading and malformed-but-present content remain
unverified. No build or launch. See [mission research review](MISSION_RESEARCH_REVIEW.md).

2026-10-03 script-zone review: original owners selected; position-point overlap,
inclusive boundaries, callbacks-before-membership-change and saved inside-list
semantics traced. Removed references do not guarantee Exited, and loaded inside
members do not unconditionally re-enter. Existing diagnostics do not establish
zone delivery. Native overlap/remap/trigger progression remain unverified.
See [script-zone owner review](SCRIPT_ZONE_OWNER_REVIEW.md).

2026-10-03 action callback review: absent numeric observers in original
ActionClass completion now have an opt-in source queue hook, uncompiled; prior
native logs cover Logan only. Typed offline parsing now retains action misses
separately; native collection and request-outcome coverage remain unverified.
LOW_PRIORITY can mean displaced or rejected action.
Hibernation changes logical listener/path ownership; runtime delivery and
mission continuation remain open. No behavior change or build/launch.
See [AI/action owner review](AI_ACTION_OWNER_REVIEW.md).

2026-10-03 campaign EVA handoff: repeated native encyclopedia Initialize
overwrote the discoveries saved by original End_Game/cGod inventory storage.
Validated campaign continuation now restores the original copy in source;
fresh/checkpoint initialization remains unchanged. Correction is uncompiled.
Native discovery persistence and inventory merge/reset behavior remain open.
See [completion owner review](MISSION_COMPLETION_OWNER_REVIEW.md).

2026-10-03 ending-producer review: tutorial completion requires the mock
invasion's two officer death notifications and a three-second timer after the
MCT demonstration. M01's natural finale checks prisoner/SAM state, launches
X1Z_Finale and separately schedules success after20 seconds. Its control file
also sends direct type0/parameter0 success at authored frame618 (~20.6 seconds),
verified by matching archive/member/source hashes. Delivery order and an
unproven conversation entrance remain open. Complete
delivery, visual/media finish and next-session restoration remain open.
See [completion owner review](MISSION_COMPLETION_OWNER_REVIEW.md).

2026-10-03 timer dispatch review: original simulation time is paused/scaled
and clamped to200 ms per ordinary frame. Hibernation, cinematic freeze and
Post_Think eligibility gate timers. Missing observer expiry has an opt-in
source diagnostic hook, uncompiled; native collection remains unverified.
schedule/delivery/save restoration are unverified. Preserve original semantics.
See [timer dispatch coverage](SCRIPT_TIMER_DISPATCH_COVERAGE.md).

2026-10-03 conversation save-boundary review: new diagnostic identity is
excluded from unchanged Save/Load/Load_Variables bodies. Generic host save
macro still writes pointer-sized remap tokens, eight bytes on Linux LP64;
host reading32-bit tokens does not establish compatible host writes. This
is a host-test limitation, not a demonstrated native Vita defect. See
[conversation diagnostics](CONVERSATION_TRANSITION_DIAGNOSTICS.md).

2026-10-03 audio timing follow-up: a created speech object with zero statistics
duration overrides the normal dynamic-dialogue pause and can advance the
next-remark timer on the next update. Whole-conversation duration has a
separate fallback. Conditional source risk only; runtime/preset/actor evidence
is still required. See [audio bounds coverage](MISSION_WAVE_HEADER_COVERAGE.md).

2026-10-03 eleven authored M01 WAV candidates have oversized RIFF declarations
and raw trailers. Actual buffer length forwarding is corrected in source,
uncompiled; strict decoder compatibility and audible playback remain open.
See [audio bounds coverage](MISSION_WAVE_HEADER_COVERAGE.md).

2026-10-03 soldier voice audit finds 244 global conversations with voice
findings referenced by 1,231 options in 92 presets. Tutorial/M13 serialized
findings are confined to DIE tables with no direct Combat caller; original
death audio uses a separate preset. M01 also has one idle-to-search record
at object106050. Preset/instance overrides, zero IDs, conditional AI state,
voice playback and wider global findings remain open. 220 source/Python
checks pass; no native gate. See [voice routes](MISSION_VOICE_ROUTE_COVERAGE.md).

2026-10-03 event/callback continuation finds no resolved slot-fill candidate
among inspected Tutorial/M13/M01 source/data contexts, but does not establish
absence of all external writers. Five parser contexts, four normal slot leads,
M13 damage/voice lifetime and M01 audio-signature leads remain open. Definition
hash checks prevent stale parameters being accepted. 191 focused source/Python
tests pass; native gates remain 0/10. See [event audit](CINEMATIC_EVENT_ROUTES.md).

2026-10-03 review closes section-accounting gaps, not complete-content gates.
Find_Object and Send_Custom_Event totals differ from the supplied overview;
six aggregate media/assembly counts remain uncertified. A POSIX completion
acquire/terminal-write/startup-stop defect is corrected in source, with atomic
texture cancellation. The original-owner C++ probe is prepared but unrun;
loader success/failure and physical behavior remain unverified. 170 focused
Python/source checks pass. See [full review](MISSION_RESEARCH_REVIEW.md).

2026-10-03 diagnostic blind spot corrected in source: flight reset previously
discarded all level-load script failures. Reset now precedes original loading,
and bounded opt-in hooks retain lookup attempts/misses. C++ and loader/runtime
integration remain uncompiled/unverified; absent values can be expected retail
queries and returned values do not prove behavior. No semantic route markers
or native gates were inferred. 157 Python/source checks pass. See
[script lookup diagnostics](SCRIPT_LOOKUP_DIAGNOSTICS.md).

2026-10-03 cinematic continuation retains four normal slot uses without a
local producer, external-fill/lifetime uncertainty and 170 unknown death-tail
references. The M13 HIT6 bark follows an original damage-script attachment;
its execution remains conditional. Two M01 finale Play_Audio signatures request
an unlocated preset name under original source rules. No invented aliases or
retail/source behavior changes. 117 Python/source tests pass; no native acceptance.
See [slot lifetimes](CINEMATIC_SLOT_LIFETIMES.md).

2026-10-03 text/prompt continuation: eleven English M13/M01 hint omissions are
corrected in source, uncompiled; the expanded compiled hint test is not run.
Direct HUD/objective IDs and DDS image alternatives resolve. M13 retains six
absent conversation candidates, including three Area 2 wrong-way names, a
default name, the prior engineer line and an intro cinematic bark. MSK primer
and M01 unbound leads remain conditional. Global sound and voiced PC guidance
gaps remain open. 93 Python/source checks pass; no native acceptance. See
[text and prompt coverage](MISSION_TEXT_AND_PROMPT_COVERAGE.md).

2026-10-03 conversation sweep confirms an omitted original CONV10.CDB startup
operation, now restored in source but uncompiled. Authored level conversation
text/voice links resolve for Tutorial/M13/M01. The global pool has 499 unresolved
text-to-sound references involving 439 distinct sound-definition IDs, plus four
voice files not located. Three literal source names and computed/helper routes
remain review leads, including M13's conditional STAY_HERE conversation. No
substitute content was introduced; no runtime gate closed. 74 Python/source
checks pass. See [conversation coverage](MISSION_CONVERSATION_COVERAGE.md).

2026-10-03 authored-binding audit: parameter lists decode without mismatches,
and all discovered script names have shipped source owners. Typed definition
references and literal object-ID lifetimes remain incomplete; M13 has a
cross-mission M08 callback targeting unlocated ID100389. M01 ConDrop zone119825
references the still-unlocated X01_ConYardDrop.txt. These are retained review
leads, not proof of native mission failure. 55 Python/source checks pass; no
build or launch. See [binding audit](AUTHORED_MISSION_BINDINGS.md).

2026-10-03 integration follow-up: mission-rank user-file storage and isolation
of the original static-link `strtrim` collision are implemented in source,
uncompiled and untested in C++. Actual-target manifest and diagnostic checks
pass (41 checks), but linked registrations, restart persistence and native
mission progression remain open. Other registry persistence is outside this
rank-specific fix. See [integration report](STATIC_SCRIPT_LINK_AND_MISSION_RANKS.md).

2026-10-03 campaign source-map review: all 13 mission files and the original
44 statically linked Scripts.dsp code units are selected in both CMake graphs;
seven missing mission units were added. This is uncompiled source closure, not
runtime coverage. Retail campaign.ini and archive presence were inspected,
but LDD ID differences need owner classification; level-side script parameters
and archive asset references remain unaudited.
Source scan counts 3,480 Find_Object expressions while the supplied overview
reports 3,478. See [campaign source map reconciliation](CAMPAIGN_SOURCE_MAP_RECONCILIATION.md).

2026-09-27 follow-up: additional startup particle lifetime/LOD defaults,
mission-rank persistence, radio-input and round-transition gaps are confirmed;
projector render targets remain unsupported. Nested W3D scan finds 14 unresolved
texture names as leads, not confirmed asset defects. 81 Python checks pass,
no build/launch or native acceptance. See [follow-up audit](DEEP_AUDIT_FOLLOWUP.md).

2026-10-02 source-only follow-up: five required script owners and three W3D
owners are source-selected; all four original loaders and particle startup
defaults are restored in Vita initialization. The original Options template
and supported Tech Options route are selected; unsupported entries are hidden.
No unselected script/persistence owners remain in the static 17-map sweep.
These changes are uncompiled. Missing M01 cinematic data, death/failure,
save/load and multiplayer routes remain open. 36 focused Python tests pass;
no build, launch or new native acceptance. See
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

M13 binary/preset audit confirms three more missing script units:
Mission03.cpp (SAM logic/destruction), Test_RMV_Toolkit.cpp (six environmental
sound emitters), Toolkit_Sounds.cpp (four building-state speakers and their
controller). These remain unintegrated. The earlier 62-script gate is not
complete coverage; expanded closure requires 75. See
[additional owners](M13_ADDITIONAL_SOURCE_OWNERS.md).

2026-09-27 video audit: existing Dev207 ARM and inspected host binaries omit
Test_RAD's entire M13 Area 2 script set plus required toolkit/cinematic
helpers: 15 missing factory methods. Five original units are now source-
selected but uncompiled. Rescue waves, engineer repair, tank handoff, later
cinematics/dialogue and normal completion require fresh verification. Seven
reference segments remain natively unverified. See
[audit](M13_VIDEO_COVERAGE_AUDIT.md).

2026-09-27: the omitted original sorting renderer is now selected by the full
port; native visual/effect-capacity validation remains pending. Two full M13
host intro cycles pass ASan/LSan and original rappel/camera/engineer checks,
but retain an unsupported host mesh warning and deferred audio. These checks
do not establish native cinematic sync, performance, or mission completion.
M01 native freeze and Ion audio overlap remain open.

2026-09-27 Dev207: the M13 engineers' NaN state has a reproduced host cause
and a host-tested zero-distance path fix. Dev207 is installed in Vita3K but
has not been launched; there is no new runtime or physical result.
The copied M13 save's first invalid engineer was frame 321 before the patch;
both engineers remain finite through two 600-frame host replays after it.
The M01 saved-state host replay passes 1,800 frames twice but does not cover
the reported native freeze. Save-load teardown still leaks 40,872 bytes over
two M13 host cycles under LSan. See DEV207_M13_ZERO_PATH.md.

2026-09-27 unbuilt source follow-up: borrowed path-action remaps, a missing
saved previous-animation reference release, and the
Dev186 two-command cinematic throttle have focused corrections staged.
M01 now uses the existing bounded referenced-texture preparation during
loading to target a measured 28-upload, 2.61-second first render frame.
The saved-path and animation ownership corrections now pass two-cycle M13/M01
host save replays with ASan/LSan after also correcting VehicleDriver's borrowed
path remap. No new Vita3K or physical result exists; the M01 aircraft freeze and
full mission completion stay open. Host audio and rendering are not native.
The later raw-animation rounding correction passes numeric key selection
and source checks; full animation output and native behavior remain unverified.
Portable integer conversion and cinematic camera-state serialization now pass
focused sanitizer tests and isolated ARM compilation. Old saves made during
active camera cinematics omit that flag and still require compatibility testing.
M13 Ion audio overlap and M01 native freeze are not resolved by these tests.

2026-09-27 issue #1 PSTV update: the reporter says Dev204 Tutorial is stable,
Campaign-first crashes, Campaign after Tutorial freezes during the M01 intro,
and save/load does not work on their CD/1.037 installation. Dev205's
empty-session startup guard passes host/canonical build and Vita3K install,
but has no native run yet. The M01 freeze and reporter-specific save/load
failure remain open; Dev197's bounded PSTV M13 reload is not a general pass.

2026-09-27 Dev204: the R/V icon and version-stamped LiveArea passed a bounded
Vita3K visual check. Physical Vita/PSTV appearance, canonical package
acceptance, and Dev204 gameplay remain unverified. The title artwork does not
resolve the Dev202 Practice or campaign gaps below.

2026-09-27 Dev202: a later bounded Vita3K run entered Practice and captured
original backdrop 96, `Skirmish00.mix` world/HUD, brief movement and a silent
35-second clip. This does not establish bots, objectives, purchases,
death/respawn, natural exit, online C&C loading or physical acceptance. The
run was intentionally force-stopped after capture; that exit is not a crash
diagnosis or a clean-exit pass.

2026-09-27 Dev201: Glacier checkerboard root is evidenced as missing
`l02_ice.tga` with `l02_ice.dds` present in unchanged retail M02.mix; scoped
factory fallback is implemented but Glacier visual validation is pending server
rotation. UTF-16 player-name varargs fix is built; readable player names still
need a fresh capture. Dev201 live Skatepark run timed out without clean exit.

2026-09-27 Dev200: original live RenCorner purchase dialog and successful
server purchase response passed in Vita3K on Glacier, with 1,560 gameplay
frames. Public listing remains `PSVita` despite requested `PS Vita`; controller
navigation, respawn, vehicle use, chat and round transition remain unverified.
The final rolling 120-frame median was 149.8 ms, far from the 60 FPS target.
No physical Vita multiplayer acceptance. See MULTIPLAYER_COMPATIBILITY.md.

2026-09-27 Dev199: opt-in diagnostic opened original purchase dialog template
236 for a server-replicated RenCorner player in Vita3K. Rendering, controller
selection, purchase request/response and sustained connection are unverified;
the first run lost connection at frame 236. A second run failed to receive a
player and Vita3K crashed during close. No physical Vita evidence. See
MULTIPLAYER_COMPATIBILITY.md.

2026-09-27 Dev197 PSTV M13 checkpoint reload and EVA menu return passed with
matching installed SELF and runtime evidence. The user reports a long load;
mission dependency preparation measured 12.4 s and first-frame cost is high.
This does not resolve steady FPS, later Ion progression, M01 stability,
Practice, or the full scope of issue #1. See DEV197_ISSUE1_SAVE_MENU.md.

2026-09-26 Dev197: M13 pre-Ion save reload and EVA exit-to-menu passed a
user-driven Vita3K run with matching load/teardown/frontend log evidence.
Later Ion-beacon progression, broader save-state coverage, PSTV confirmation,
Practice mode, and issue #1's reported frame drops remain unverified.
See DEV197_ISSUE1_SAVE_MENU.md.

2026-09-24 native Dev195 now joins/renders in Vita3K; public listing PSVita is
verified. Remaining: purchase dialog activation/update/render, malformed early
multiplayer text, complete pause/chat/round transitions, full combat/vehicles/
respawn acceptance, exact requested-space name, float-VIS ownership and physical
testing. No full multiplayer or lag-free claim. See DEV195_RENCORNER_NATIVE_JOIN.md.
Dev195 publication is complete; the source CI passed and the released VPK hash
was independently verified after download.

## Historical gap snapshots

The entries below retain the state of earlier work units; later evidence above
supersedes their unlaunched or unpublished status, not their unresolved gameplay gaps.

2026-09-24 Dev195 supersedes the six Combat linkage gaps below. Package and
Vita3K installation pass, but native TT entry has not launched. Full modern
round transitions, native gameplay, float-VIS ownership and GitHub publication
remain open. Uphill host60-frame player test passes. One interrupted long run
sampled weather spawning; subsequent normal weather values and short-run pass
do not establish either a deadlock or a performance fix. Public join-message
visibility is still unverified. Current evidence: MULTIPLAYER_COMPATIBILITY.md.

2026-09-24 live-player checkpoint: host player join now verified for 3,600 frames,
after linking original SpecialEffectsGameObj requested as preset82110001. Native
TT launch profile is implemented/compiled, not executed. Remaining registered-
owner audit gaps: SAMSite, DamageZone, Sakura/Mendoza/RaveshawBoss and Character
ClassSettings; editor records and host-only audio absence are separate categories.
Float-VIS1032-byte leak, native assets/TLS/rendering/input/audio and full modern
events/purchase/respawn/round-transition acceptance remain open. No VPK/installed
change; Dev194 installed. Current details: MULTIPLAYER_COMPATIBILITY.md.

2026-09-24 catalog/C4 checkpoint supersedes missing catalogs below. Both original
catalog owners and availability/UI behavior now pass reference and loaded tests.
Latest live failure was captured C4 full-float versus legacy-compressed decoding;
fix passes reference and loaded sanitizer tests, not a live retest. Full events,
round transitions, static-animated C4 attachment runtime and native/player
acceptance remain open. Glacier1032-byte leak matches18 unowned type15 float-VIS
channels; correct ownership/visibility semantics remain to implement. No new
VPK; Dev194 installed. HTTP403 fixed. Details: MULTIPLAYER_COMPATIBILITY.md.

2026-09-24 current checkpoint supersedes missing vehicle/input/occasional-bag
and unsorted-MIX support below. Those now pass reference and loaded tests; final
ARM link passes. Ammo event2003 is implemented/tested. Latest live original host
loads downloaded Glacier, then stops at class2004 PurchaseSettings; related
TeamPurchaseSettings2005 remains missing. No server-created player is verified.
Raw-animation channel teardown leaks1032 bytes/36 allocations on this map;
cause remains unproven. Other modern events, scaling/team visibility/animation,
round transitions and native HTTPS/gameplay remain open. HTTP403 is resolved.
No new SELF/VPK or installed update; Dev194 remains installed. Exact evidence
and next combined catalog integration: MULTIPLAYER_COMPATIBILITY.md.

2026-09-24 movement checkpoint supersedes missing Soldier frequent/outgoing aim
and Smart Re_Init active-stealth reset. Those now have reference/loaded-object
and ARM-link evidence. Full client-control/event contracts, vehicle state and
occupant aiming/stealing, team visibility, scaling, animation and round/session
transitions remain open. Vehicle fast-path packet tests do not prove occupancy
or driving. No live retest/native/public-player acceptance/VPK; Dev194 installed.
See MULTIPLAYER_COMPATIBILITY.md for exact scope and hashes.

2026-09-24 shared-state checkpoint supersedes wholly missing nested imports:
Armed/Smart frequent and Defense/Soldier occasional have reference, host-loaded
and ARM-link evidence. Full Soldier frequent/outgoing and vehicle formats,
vehicle occupant aiming, Smart Re_Init active-stealth reset, non-unit scaling,
team visibility, full stealing and animation behavior still need work. No new
public join/native acceptance/VPK; Dev194 installed. HTTP403 remains fixed.
Exact evidence and DoTilt (not UpdatedTarget) correction: MULTIPLAYER_COMPATIBILITY.

2026-09-24 soldier checkpoint supersedes wholly missing rare-suffix notes.
Supported soldier fields are implemented with reference/parser/loaded-object
tests and ARM linkage. Non-unit model scale rejects explicitly; complete
stealing permission depends on vehicle TT state. Modern frequent/occasional
and nested replication, team visibility, modern animation-controller behavior,
player/round transitions and native acceptance remain open. Visual effects of
bot names/animation options are not established by headless tests. No new VPK;
Dev194 remains installed. HTTP403 remains fixed. See MULTIPLAYER_COMPATIBILITY.

2026-09-24 replication continuation: the repository is no longer blocking, and
the original host loads downloaded Hourglass. Modern object decoding then
fails. Creation/inventory/physical rare and bounded-reader corrections pass
focused host checks and ARM linkage, not a live world retest. Soldier rare suffix, other modern replication
contracts, non-default team visibility and modern animation semantics still need
implementation. Camera-shake policy is now applied; no player/native acceptance,
new VPK or claim of full TT compatibility. See MULTIPLAYER_COMPATIBILITY.md.

2026-09-24 modern admission supersedes the missing-greeting/zero-offer gap:
diagnostic greeting, modern options and actual resource-map resolution work.
Repository403 resolved by exact retail TTFS User-Agent: same-edge A/B confirms
custom/suffixed headers403 versus exact retail200. Original host downloads,
validates and mounts all four Hourglass packages. TLS verification stays enabled.
DisableCameraShake is decoded/retained but not applied; normal modern gameplay,
downloaded-world/player replication, round transitions and native acceptance
remain open. No new VPK; Dev194 stays installed. Evidence: MULTIPLAYER_COMPATIBILITY.

2026-09-24 current resource checkpoint supersedes earlier missing-implementation
notes: type8 receipt, complete package preparation/activation, original nested
MIX factories and modern native TLS linkage now exist and pass focused host/
ARM checks. Live RenCorner still sends no resource groups to our legacy greeting.
Modern TT version-dependent contracts must be implemented, not merely advertised.
Downloaded-world/player replication, round transitions, full vehicle delivery,
native HTTPS with trusted CA provisioned, and physical play remain open.
Archive preflight currently rejects unsorted indices and caps total entries at
65,536. No new VPK/native execution/public join; Dev194 remains installed.

2026-09-24 purchase continuation: original terminal/catalogs and purchase events
are linked and host-tested, superseding earlier missing-purchase-owner notes.
Both factions' menu/character/refill/vehicle-order tests pass ASan/LSan; original
UDP purchase/replication/disconnect passes. Vehicle delivery and round transitions
still need runtime tests. TT resource type8/group parsing is reference-researched,
not integrated. Native TLS/download, package activation and public join remain
open. ARM ELF links; no new VPK or native execution. Dev194 stays installed.

2026-09-24 AOW continuation: legacy server options are supported for captured
C&C_Walls.mix; the earlier layout hypothesis is superseded. Live world loading
exposed omitted original WarFactory and announcement owners, now linked with
the specialized building cluster and related events. Local Walls replication/
disconnect/cleanup passes ASan/LSan, but no playable RenCorner join is proven.
Latest live run stopped at an unresolved map lookup; do not infer its precise
cause without captured CRC/package metadata. TT resource-manager negotiation,
native downloader/TLS, purchases, remaining client events, round transitions,
full multiplayer UI and physical testing remain open. Linkage audit identifies
13 omitted original macro-registered event owners; it is not runtime proof.
No new VPK; Dev194 remains installed.

2026-09-24 compatibility-key continuation supersedes the earlier version-refusal
blocker below. One host attempt now receives server options after the verified
32-bit checksum/retail-wire-stamp corrections, but the legacy options decoder
produces an empty map. TT options/accept metadata and package negotiation remain
incomplete. Do not call this a missing asset, verified identity acceptance or
player join. Native execution and download/TLS acceptance remain pending.

2026-09-24 networking source checkpoint: original serial challenge response
passes isolated TT-reference and original UDP/sanitizer checks. RenCorner now
explicitly refuses the host port with "Version mismatch." Public TT source
maps that to the executable/data compatibility key. Verify Compute_Exe_Key's
unstamped original build marker, translation version, CRC inputs and TT changes
before altering its advertised identity. No RenCorner player join, native TT
runtime, server package negotiation, new VPK or physical acceptance. Dev194
remains installed. See MULTIPLAYER_COMPATIBILITY.md; credentials stay private.

Current: Dev134 canonical and matching visual milestone PASS; physical
deployment/readback PASS under the user's post-milestone authorization. Manual
LiveArea launch required because remote command1338 refuses. Native FPS, full demo,
populated Vehicle/Building pages and physical save dates remain unaccepted.
Two prewarm log sites incorrectly format uint64_t counters with %u in Dev134;
source follow-up fixes them and passes ARM format checking and eight loading
contracts. Correctly typed gameplay counters and final render_error are zero
in the matching emulator run. Earlier current entries below are historical.

Current: Dev133 native Load list-to-Delete traversal passes SELECT/SELECT/Cross;
controller No preserves all saves. Populated Vehicle/Building pages, visible
objective cycling, physical save dates, prior intermittent resume hang and native
60 FPS remain open. Dev134 character RGB work reduction passes production host
checks; canonical closure is active. Native YUV/persistent geometry routes remain
under investigation. See DEV134_SKIN_RGB_WORK.md. Physical testing held; older
current entries below are historical.

Current: Dev133 corrects repeat Load; four full native reloads now pass in Vita3K.
Native save-description entry and Save/Load/overwrite/Delete are exercised with
existing saves preserved. SELECT feeds original Cycle Objectives and Help labels
it; visible cycling is unproven because the tested checkpoint has no displayed
active objective. Load list-to-Delete controller focus, populated Vehicle/Building
pages, physical save dates, intermittent resume hang cause and native 60 FPS
remain open. See DEV133_REPEATED_LOAD_AND_OBJECTIVES.md. Physical testing held.
Earlier current entries below are historical.

Current: Dev131 controller confirmation navigation correction passes host,
UBSan, ARM and Vita3K No/Yes Save/Delete/Exit checks. Dev130 settings reload,
map zoom, statistics and naturally populated Weapons/Characters have retained
Vita3K functional evidence. Vehicle/building populated models and native save
description entry remain open. Vita3K lacks sceRtcSetWin32FileTime, so it cannot
validate native save dates. Prior resume hang did not reproduce in the long
Mobius run; cause unresolved. Physical testing held; full demo and 60 FPS open.
See DEV130_PAUSE_MENU_VALIDATION.md. Older current entries below are historical.

Current: Dev129 all-pause audit, physical testing held pending correctness and
further native optimization. Map/statistics have matching Dev128 emulator
visuals. Old checkpoint discovery chunks are empty; fresh discovery/model/text
checks remain. Help/Save/Load/Options source is ahead of the ARM candidate.
Controller renaming and settings persistence across process restart are open.
No complete pause-menu, full-demo, native 60 FPS or physical acceptance.
See DEV129_PAUSE_MENU_AUDIT.md; older authorization/status entries are history.

## Physical full-demo test — 2026-09-14

User has authorized the complete demo test on physical Vita 10.0.0.202:1337,
superseding the full-playthrough and PS Vita holds below. Dev123 remains an
unaccepted hardware candidate. Font prerequisite is being copied from the
user's verified original Arial MT file to user/fonts; retail archives unchanged.
FTP is available, command port 1338 is not. Manual LiveArea launch is required.
All actual visual/audio/gameplay/lifecycle/performance gates require returned
physical evidence. PSTV remains outside this test.

## Current Dev122 gaps

Final user playthrough remains held for known wall/sky/elevator artifacts,
credits layout cutoff and repeat lifecycle checks. Native framebuffer capture
was black even after Dev121 front-buffer selection; Dev122 uses synchronized
GPU transfer into temporary mapped RAM and awaits runtime evidence. Actual
Vulkan F12 screenshots now work. Nearby intact walls do not clear the user's
different camera view. Original loading-bar animation is visibly fixed; menu
MP3 decode and native output pass, isolated audible proof remains open.
Old Gunner save has WF hidden: Logan's PREPARE_INFANTRY remark completed and
does not itself activate WF; original Gunner ending owns that transition.
Full tutorial/startup/menu acceptance, sustained 60 FPS and PS Vita/PSTV gates
remain open. Physical tests remain held. Earlier current gaps are historical.

## Current Dev112 gaps

Canonical closure and matching emulator proof remain pending. Original EVA
pause/resume and safe exit are implemented and compile, not runtime accepted.
Four original tutorial saves exist; post-Sydney reload is queued but unproven.
HUD bitmap digits, NPC target boundaries, elevator black intrusions, loading
progress animation and fully hidden scene readiness still need matching visual
evidence. Culling inversion was corrected in source, not proven as the elevator
root cause. Full original M00 completion, thank-you/credits, and sustained 60 FPS
remain unproven. Data archive coverage does not include loose root-level fonts;
the original Arial MT user-font fallback has been staged with hash evidence.
Dev111's emulator run ended at timeout. Older running/current claims below are
historical. Physical Vita/PSTV access remains held.

## Latest Dev105 retail return

Current Steam source coverage and archive structural checks are now closed
locally, with successful original-engine config/reticle reads in Vita3K.
See DEV105_RETAIL_DATA_RETURN.md. Missing standalone files are not by themselves
proof of missing archived assets. Conversely, inventory/reads do not prove
visual output or all gameplay dependencies. One malformed W3D-name request
remains unexplained; no fabricated retail replacement was added. Full M00,
saved-game round trip, HUD alignment, 60 FPS+, and physical acceptance remain
open. User-updated Vita3K is running the same Dev105 package for comparison.

## 2026-09-08: Dev102 current gaps

Older candidate/build-running descriptions below are historical. Dev101
canonical closure passed, but its emulator movies/menu remain visually failed.
Dev102 native sentence readiness and first-draw/RGBA movie fixes require a
restaged build and new emulator evidence. Font availability alone did not fix
text. Full retail completeness is not established, but shared MIX resources,
translations, and both movies are demonstrably available.

Entire M00, HMVV progression, HUD/target boxes, loading progress, final fade/
credits/teardown, and sustained 60 FPS+ remain acceptance gaps. PS Vita and
PSTV tests remain held. The unsupported days estimate is withdrawn; user wants
a usable alpha this working session, not 48 hours. Optional polish is deferred.

## 2026-09-08: Dev100 unresolved demo release gates

The demo is interim. Full-port completion still requires all campaign missions
and remaining original gameplay, presentation, lifecycle, resource, and
networking capabilities with matching evidence. Completing M00 or a demo build
must never close the full-port objective. A separate demo build profile is the
next source unit after the current canonical snapshot finishes compiling.

Current source work is Dev100, not the historical Dev99 entries below.
New sampler, indexed-text state, BINK scheduler and loading-progress fixes
address demonstrated code defects, not proven resolution of every visual
symptom. No new NPC offset is adopted without matching target/camera captures.

The entire authentic M00 route, HMVV freeze risk, intro A/V pacing, menu and
HUD glyphs, loading animation, targeting boxes, mission-success ending, and
safe lifecycle still need matching runtime evidence. Long synchronous load
operations without callbacks can still pause the progress animation.

The new no-splash VitaGL dependency builds with persistent shader caching;
actual disk-cache reuse and sustained FPS improvement are unmeasured. The
600-frame sampler replay halves redundant native binds but is not an FPS
benchmark. TextureLoader::Update does not perform asynchronous decoding in
this boundary; file touches must not be described as compiled-resource warmup.

Vita3K and existing emulator retail files are available. Application/package
closure and a candidate-owned bounded emulator launch are pending. Both PS
Vita and PSTV final acceptance remain blocked by the physical-test hold.

## Current dev99 mandatory frontend and readiness gate (2026-08-31)

The dev84 physical return reported menu audio with a black panel and no intro
movies. Dev85 corrected the proven platform boundary: the original
`GameModeManager` suppresses all rendering when `ConsoleBox` is exclusive, but
Vita has no desktop console to own the framebuffer. It also re-enables the
existing FFmpeg BINK provider and makes one movie upload failure local to that
movie. These corrections have passed focused source validation and canonical
ARM/package validation, not physical acceptance.

The matching dev85 VPK is deployed and its first physical return is a failure,
not acceptance: EA_WW.BIK is visibly present but extremely slow with
buzzy/laggy audio, and Start reaches an original main-menu dialog with missing
items. The returned log proves the BINK path and main-menu owner execute; it
also proves the Vita-only `MainMenuTransition` bypass.

Dev86 restored that original transition/control-placement path, presented a
bootstrap status before retail filesystem/pre-cache work, and prevented BINK
from submitting an empty startup/starvation audio buffer. Its returned physical
result remains a usability failure: intro A/V is slow/buzzy and the menu labels
are absent. The returned log isolates two bounded dev87 leads: Vita procedural
font textures had no native allocation, and EA video uploads consumed
13.48 seconds across 202 frames (68.90 ms worst).

Dev87 restored the existing Vita texture allocation for the original glyph
atlas and changed only the BINK boundary's in-memory upload representation to
RGB565 (the unchanged retail BIK files and original movie owner remain intact),
but its returned physical gate still failed: original menu text was absent,
intro A/V was slow/buzzy, and the original dialogue box was empty. Dev88 then
applied the original indexed glyph texture-stage combiner immediately before
those shared menu/dialogue draws and increased the real decoded BINK audio
startup reserve from one to three output buffers. Dev89 then scoped the
original frontend to its 800×600 logical layout, validated `StyleMgr` font
glyph availability before menu input, tried multiple retail font filename
variants, flushed the native bootstrap screen before filesystem/cache work,
expanded source-owned UI/HUD/M00 pre-cache touches, cleared leaked Render2D
texture-stage state, dropped late BINK video frames after the first visible
frame, and scoped camera-projected target boxes to native WW3D coordinates.

Dev90 kept the debug/status screen alive through original engine setup,
clamped 800×600 retail BINK uploads to an aspect-preserved 640×480 maximum,
fed synchronous M00 level-load milestones into the loading presenter, hardened
font-file reads and FreeType glyph clipping/atlas clearing, prevented gameplay
Start from entering the observed ESC/pause crash path, and returned target
boxes to their original HUD logical-space owner after Dev89's native coordinate
override overcorrected physically. Dev91 then reduced startup artificial holds,
downscaled unchanged retail BINK uploads to 480×360 with a larger audio startup
reserve and earlier late-frame dropping, added loading-progress catch-up
renders, treated empty FreeType bitmaps as valid spacing glyphs while requiring
visible StyleMgr probe pixels, and added bounded vehicle/HMVV proximity
diagnostics. Dev92 is a superseded local-only successor: it measures FreeType
glyph cells from advance plus bitmap bearings before rasterization, requires
visible glyph columns in readiness probes, lowers unchanged retail BINK upload
work to a 320×240 cap with a smaller per-update budget and bounded update
iterations, uses explicit decoder audio-layout fallback for movie resampling,
and adds bounded target-box projection diagnostics before another coordinate
rewrite. Dev93 then held/repainted early
native bootstrap status before filesystem/pre-cache work, fixes Render2D text
atlas height allocation and independent UV scaling, clears new glyph buffers,
adds bounded text-atlas/dialog-template diagnostics, and scopes gameplay
HUD/TextDisplay presentation to native 960×544. Dev94 then kept the bootstrap
framebuffer alive until WW3D initialization,
routes original saveload status/count changes into the active loading
presenter, applies deferred DX8 shader/texture/transform state before indexed
Render2D text/HUD draws, scopes HUD `Think()` geometry through native gameplay
presentation, drops late BINK video frames when queued audio is under pressure,
and host-validates six original main-menu translations from `STRINGS.TDB`.
Dev95 is superseded local-only history: it preserves Dev94 and forces
`MessageWindowClass::On_Frame_Update()` and `Update_Window_Rectangle()` through
the gameplay-HUD presentation scope so update-time dialogue/message layout does
not cache geometry outside the render presentation. Its focused/fast/canonical
closure passes, but it is local only. Dev96 is superseded local-only history:
it preserves Dev95 and adds UTF-16-safe wrappers for `wcsncmp`, `wcsncpy`,
`wcschr`, and `wcsstr` at the Vita short-`wchar_t` boundary, with host probes
and contracts for original frontend/dialogue/HUD call sites. This targets text
paths that can use Windows 16-bit `WCHAR` data against libc wide routines with
a different native ABI. Dev97 is superseded local-only history: it preserves
Dev96, adds a bounded UTF-16 formatter for original formatted menu/dialogue/
HUD/pickup/ammo/health text, and records candidate-scoped startup-precache
status before original retail root/MIX file factory construction. Dev98 is the
current local-only successor: it preserves Dev97, starts BINK presentation
timing only at audio/video presentation, bounds Vita WWUI dialog-template
translation copies into the remaining original text buffer, and scopes
`HUDClass::Init()` through native Vita HUD presentation so persistent Render2D
HUD elements are initialized in the same coordinate range used for per-frame
rebuilds. Dev99 was the next local-only successor: it preserves Dev98 and
adds a native startup-status repaint worker that redraws verbose debug status
every 250 ms during original root/MIX file factory construction before the
visible startup pre-cache phase. This targets only the long opaque pre-cache
black interval; it does not claim a new fix for menu text, subtitles, HUD
glyphs, target boxes, intro A/V, HMVV freeze, Start crash, shadows, wall
loss, or FPS. Its focused/fast/canonical closure passes, but it is also local
only. The
user-required release gate remains: a visible original intro with usable A/V
and a visibly labelled original menu before any further Vita candidate push.
No visual, pacing, or audio acceptance claim is valid until a matching physical
return. HUD/text, shadow, START-exit, HMVV freeze, loading-flash/progress,
front-end readiness, and gameplay performance remain open.

The later user-finalized Dev87 recorder MP4 supplies six settled M00 gameplay
stills in the historical gallery. It proves that this physical run reached
exterior, war-factory, and interior gameplay, but it neither covers a readable
original menu/subtitle state nor reverses the reported frontend, HUD,
performance, freeze, or START-crash failures.

The current Dev87 follow-up adds that the original menu text remains absent,
ammo and health glyphs are mangled, the NPC targeting/bounding-box indicator
has moved further right, and the pre-warm/pre-cache routine still begins after
an opaque black period. Treat these as retained panel observations pending
matching runtime evidence and source diagnosis; do not infer a single common
cause from them.

Current pre-cache is intentionally bounded: it indexes original archives and
warms small readable slices before frontend, including Dev90's inherited
frontend/menu/HUD/subtitle/pickup/shadow/objective/M00 touch list, then
performs one loading-screen frame and 60 M00 scene frames after loading. It does
not construct and retain whole BINK upload resources. A future readiness phase
must measure and retain only real reusable resources; reading/decoding whole
movies at startup would worsen the black period and is not adopted.

## Current dev82 physical-test gaps (2026-08-28)

A3.5-dev82 is built for manual physical testing, but not accepted. It
specifically targets the latest reported M00 tutorial defects: incomplete
loading-screen coverage/text/progress, mangled HUD, missing subtitles/dialogue
text, inverted or drifting camera controls, missing action/use mapping, missing
reload animation, wrong or upside-down NPC/Havoc/door/powerup/objective
textures, wrong sniper scope/icon/zoom behavior, D-pad weapon switching also
turning the camera, bounding boxes floating off target meshes, random rectangle
ground shadows, FPS regression, unopened gate, top-screen white icon during
Logan dialogue, and the freeze after trying the gate after pistol/fire
interaction.

The latest dev82 candidate includes source/build fixes for the highest-risk
visual/input/reload regressions: frontend/menu input is gated from gameplay,
TextDisplay initializes after final StyleMgr reinitialization, Render2D dynamic
FVF normal/UV1 fields are initialized for HUD/loading/subtitle/scope/bounding
box draws, Render2D restores the previous DX8 viewport after fullscreen 2D
passes, passthrough texture V is corrected after original DX8 texture
transforms, DX8 render-state ownership is centralized in the renderer boundary,
and the first-person weapon view has a bounded visible reload fallback while
the original weapon state is reload. The current source also writes persistent
M00/M01 MIX filename cache indexes during the visible startup
pre-cache/pre-warm/pre-compute phase; Vita3K evidence proves those cache indexes
are generated before frontend, movies, or gameplay, but physical Vita
confirmation is still required before removing the defect from this list.

The next engineering decisions must come from the dev82 runtime log and
physical observation. If the gate still fails, inspect transition/action
diagnostics and original `CombatGameModeClass` finalization before changing
mission logic. If dialogue text remains absent, inspect TextDisplay/HUD
initialization and conversation breadcrumbs before adding UI shortcuts. If
skins, doors, objectives, or powerups remain wrong, inspect texture provenance
and DDS row-orientation breadcrumbs before changing material ownership. If the
freeze repeats, collect and symbolicate only against the matching dev82
ELF/map/symbol set.

Bink movie ownership is implemented in the dev82 frontend integration through a
pinned, Bink-only Vita FFmpeg build. The historical dev82 candidate disabled
realtime playback after black-screen/audio-underrun evidence; dev85/dev86
re-enable the provider below the unchanged original `MovieGameModeClass`.
The Vita boundary resolves unchanged retail `.BIK` files and logs their path;
dev86 fails only a failed movie and retains bounded pacing evidence rather than
claiming realtime performance. Physical Vita
validation of movie-file presence, skip behavior, decode speed, orientation,
A/V synchronization, and a later re-enabled playback candidate is still
required before intro playback can be accepted.

## Reconciled program status (2026-08-24)

The frozen A3.2-dev1 package is a failed physical checkpoint, not a candidate
awaiting acceptance. A3.5-dev6 now physically passes original Combat pause;
A3.5-dev7 proves ground contact, movement, Square delivery, and isolated
original fire while its combined external injection sequence remains
nondeterministic. A3.5-dev12 physically restores ordinary NPC body geometry
through the original deformed-skin/identity-world submission and adds a bounded
native route recorder/replayer. Dev13 then physically recorded 4,537 samples
and reached the post-ladder Logan interaction, but failed: NPC materials were
wrong, audio was absent, the sky was black, and the original conversation
remained active with control disabled and no pistol grant. Zero indexed draws
proved the sky bridge was unreachable because Vita initialized original
BackgroundMgr with rendering unavailable. Exact dev7 is restored; the dev13
route is retained.

Dev14 restores original background construction, original mesh
DCG/VertexMaterial color ownership, and observation-only conversation state.
A3.5-dev15 retained those fixes and linked the essential audio device boundary
beneath all 20 selected original WWAudio translation units, but later source
review found its Vita entry point still used lite audio without initialization
or per-frame service. It was never deployed and is superseded.

A3.5-dev16 installs the rooted retail/MIX chain, creates Renegade's
basename-stripping audio adapter, constructs and initializes non-lite original
WWAudio before engine/world setup, requires the original sound scene and
Vita-backed 2D/3D drivers, calls `On_Frame_Update` during active and suspended
frames, and destroys audio before renderer/factory teardown. Fresh D:-retail
M00/M01/City two-cycle routes, ASan, LeakSanitizer, targeted UBSan, 42 tests,
deterministic 113-patch staging, all 482 ARM/package actions, identity,
manifest, linked-symbol, and retail-exclusion gates pass. The provider has
fresh focused/sanitizer/ARM evidence, while the full host harness intentionally
does not claim audible execution. Exact physical route replay remains pending.
Audio is therefore not physically accepted. The restored update is required
for playback completion and sound-ended events, but original conversation
remark timing is separately TimeManager-owned; diagnostics must isolate the
Logan failure before any causality or behavioral claim. Whole-track stream
decode is bounded but not yet resource-measured or incremental, and retail M00
codec coverage is hardware-dependent. The official Mission00 provider's full
completion remains unaccepted. Repeated-session soak remains a v3.9 gate.
The retained dev19 pistol-shot crash is now source-addressed only: VDB
symbolicated its data abort to `GenericDataSafeClass::Get_Entry`, and dev37
adds release-build invalid-handle guards. Dev38 retains that guard and adds
returned schema-v4 loading visual-gate metadata. This does not physically prove
pistol-shot stability or loading-screen correctness; dev38 has no Vita run yet,
and the latest user-reported dump was not retrieved because device FTP refused
`ux0:/data`.

v3.6–v4.0 contracts,
including resource/memory, renderer performance,
authentic frontend/HUD/audio, campaign, and Direct-IP/LAN provider work, are
tracked in `PROGRAM_CHARTER.md` and must not be inferred as complete from this
partial v3.5 return.

- The direct host/Vita Combat route restores the original `PathMgrClass`
  application lifecycle after a canonical LSan run found one retained
  `PathSolveClass` (80,256 bytes). Its focused two-cycle M00 sanitizer rerun
  is clean. A3.5-dev5 now physically completes two successive original
  load/START-exit/teardown sessions; device memory behavior and the later v3.9
  bounded soak remain unvalidated.

- A3.2-dev1 restored the original texture route and diagnostic fallback. The
  matching A3.5-dev5 late spawn capture physically shows the textured M00 subset
  and first-person weapon, while complete texture/material/alpha/multistage
  coverage remains unvalidated; A3.1.4 remains the frozen accepted baseline.
- The official TT 4.8.4 revision-9000 source/diff audit is integrated as an
  out-of-tree, checksum-pinned toolkit step. Its micro-chunk, LineSeg, and
  relative-timer semantics are already/equivalently present in EA source. TT's
  Communications Center crash, controller, WWAudio, lighting, and renderer
  fixes cannot be imported from changelog prose: the public scripts.dll delta
  lacks those engine implementations or they are PC-platform-specific. See
  `TT_PATCH_INTEGRATION.md`.
- A3.1.4 right-stick look was unusable because the platform emitted ±32767 to
  an original consumer expecting ±1000. The central conversion is host-tested
  and A3.5-dev5 physical checkpoints now record bounded logical look values and
  camera input. Longer usability and pause behavior remain open.
- Font3D/HUD now passes the original Targa/Surface/Texture, RadarManager, and
  Render2D path in optimized and ASan two-cycle M00 runs. Native HUD promotion
  remains pending A3.2 hardware evidence and a separate candidate; the audio
  provider is focused-host/sanitizer validated and dev16's original-WWAudio
  lifecycle is contract-checked and ARM-linked, but physical output remains
  unaccepted.
- The authentic `FontCharsClass` provider now obtains Regatta and Arial from
  retail archives through the original file factory and passes ASan memory-safety
  cycles. The current HUD-enabled two-cycle M00 route is leak-free under
  LeakSanitizer after restoring original Combat/GameInit shutdown ordering and
  the `cNetwork` factory-file return. This is host evidence only; repeated
  load/exit behavior still needs physical Vita confirmation before resource
  ownership is considered closed.
- The authentic frontend requires the original WWUI StyleMgr/DialogMgr/MenuDialog
  stack plus controller-facing WWUI input. Its 90-source staging pool and retail
  menu models (`IF_BACK01`, `IF_RENLOGO`, `IF_EVAGIZMO`) are available; no
  substitute menu is used. `StyleMgrClass` now compiles, ARM-links, and performs
  two host `stylemgr.ini` font lifecycles through the provider. The expanded
  52-unit frontend/campaign probe compiles the selected full control set,
  Render2D/StyleMgr, Campaign, GameMode, SaveGame, and GameInitMgr under host,
  ASan/UBSan, and Vita ARM. The earlier frozen-ELF audit found 91 references
  beyond the A3.2 package. A separate 495-unit target now link-closes the
  selected owners normally, under ASan, under UBSan, and as a Vita ARMv7 ELF
  against the production renderer/platform libraries. This still does not
  establish a device runtime menu. The later original `MenuGameModeClass2`
  lifecycle now registers before the original `Goto_Location(LOC_MAIN_MENU)`
  route activates it, then receives three manager-driven Think frames before
  safe removal around the real dialog lifecycle under normal,
  ASan/LeakSanitizer, targeted UBSan, and ARM closure; it still requires the
  physical A3.2 gate before any device-menu or campaign-launch claim.
- The bounded frontend probe now compiles original DialogParser, DialogMgr,
  WWUIInput, DialogControl, MenuDialog/MenuBackDrop, mouse, tooltip, transition,
  `RenegadeDialogMgr`, and real `MainMenuDialogClass`. The real map-enumeration
  boundary resolves only beneath the retail root and passes a normal + ASan
  ten-check case-fold/wildcard/traversal contract. Its Vita selection retains
  only original Main Menu/Start SP/options/difficulty/load/quit factories;
  WOL/LAN factories are explicitly unavailable until their original providers
  are ported. The installed `game2.exe` resource table was rejected: its
  purported dialog leaves resolve to executable bytes, not valid templates.
  The replacement boundary deterministically compiles canonical released
  `chat.rc` records, not handcrafted layouts or retail assets. `DialogBase`,
  dialog text, Button/MenuEntry, ListCtrl/ScrollBar/ListIconMgr now compile,
  but the genuine link/runtime closure and Vita observation remain. Original
  `EditCtrl` requires the full
  IME composition/candidate service. Do not replace it with a synthetic edit
  control; complete a real Vita text-composition boundary before enabling IME
  use at runtime.
- The actual `StartSPGameDialogClass` and `DifficultyMenuClass` bodies are now
  selected from original shared `dialogtests.cpp` under a Vita single-player
  compilation boundary. The tutorial button retains the genuine
  `cGod::Reset_Inventory` → `CampaignManager` → `GameInitMgrClass`
  `Initialize_SP`/`Start_Game("M00_Tutorial.mix")` route, while difficulty
  retains original `Start_Campaign`/replay routing. Its unrelated WOL/LAN and
  GameSpy implementations remain conditionally excluded because their first
  declaration dependency is `gamechannel`/`WWOnline`; full menu linking,
  ownership, and runtime activation remain unproven.
- `GameInitMgrClass` now compiles with its original SP initialization, start,
  load, exit, and return-to-dialog ordering intact. Only retired WOL NAT,
  GameSpy QnR, PC server-control, and auto-restart service endpoints are
  isolated below that branch; they are inactive rather than emulated. The
  original `CombatGameModeClass::Load_Level` owner is now selected into the
  495-unit host link, but the direct M00 harness deliberately does not execute
  its full virtual/menu graph. Its remaining multiplayer presentation and
  desktop-service owners must be closed before this becomes a campaign-launch
  claim.
- The authentic `LoadSPGameMenuClass` now compiles at the same host, sanitizer,
  and Vita ARM boundary. Its original saved-game/map enumeration and launch
  routes use Vita `FindFirstFile`/`FindNextFile` and a bounded pointer-token
  compatibility bridge. It has not been linked into a device runtime: actual
  list ownership, save deletion, map launch, and repeated menu transitions
  require the A3.2 physical gate and a subsequent candidate.
- The original `ListCtrlClass`, embedded scrollbar, and list-icon manager now
  compile with Load-SP and their narrow compatibility contracts are tested,
  but rendering, focus, and repeated ownership behavior are not linked or run
  on Vita yet.
- The frozen A3.2-dev1 diagnostics ZIP and collector are validated. The
  collector now resolves output paths before temporary staging and content-
  prefixes returned evidence to avoid basename collisions. Phase-specific
  screenshots and runtime captures now have matching dev5 physical returns,
  including a clear manual post-readiness M00 capture; the stale automatic
  post-swap capture timing remains a diagnostic-readback defect and is not used
  as visual acceptance evidence.
- The configured Vita3K data root contains only the historical A3.1
  `RNEGA3101` installation; no A3.5 VPK is installed and no executable/log
  location is configured. `VITA3K_EVIDENCE.md` records the observed title
  identity and the controlled user-mediated replacement/collection loop. This
  is an emulator-automation gap, not a reason to delay physical Vita testing.
- Official M00 script registration/creation code is now linked in dev8, but no
  physical script attachment, mission progression, playable campaign slice,
  AI encounter, readable HUD, or essential-feedback claim is made from that
  host/ARM result. Representative campaign acceptance remains an A4.0 gate.
- The returned A3.5-dev4 static-world screenshot observed invisible NPC/player
  bodies, an incorrect first-person weapon, upside-down doors, and an inverted
  static overhead-camera vertical axis. Because its executable identity and
  runtime evidence were contaminated, these are retained as visual/input
  investigation leads, not physical validation of a corrected candidate. Do
  not change original Combat player, NPC, weapon, or door behavior based on
  that capture alone; collect a phase-labelled interactive capture first.

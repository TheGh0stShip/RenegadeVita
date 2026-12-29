# M02 readiness

## Dev494 · Movement and campaign transition

[Dev494](../DEV494_DAM_WALK.md) is the most recent player build tested on hardware. On PSTV, the M02 dam walk averaged 26.57 FPS, up from 25.52 on dev491. Only three of 21 full seconds reached 30 FPS. In three separate launches from a later checkpoint, the game finished M02 and autosaved on the M03 beach. The player died twice after movement input ended. The third run exited cleanly after walking.

## Dev493 · Snow at the dam

[Dev493](../DEV493_WEATHER_PARTICLES.md) reduced the time spent updating and drawing snow from 7.27 to 6.01 ms per frame at the M02 dam. With a fixed camera on PSTV, the game averaged 23.68 FPS before and 24.30 FPS after the change across two runs per build. All 1,920 timed frames exceeded the 33.33 ms budget for 30 FPS. Repeat the fixed view and walk on handheld.

## Dev491 · Analog controls on PSTV

[Dev491](../DEV491_ANALOG_CONTROLS.md) moved 5.11 units right and 5.01 units left on the dam. Dev490 stayed still during both holds. This checkpoint test ended through EVA and Quit. The earlier dam route and the later checkpoint are still separate tests.

## Dev490 · Campaign audio on PSTV

[Dev490](../DEV490_SOUND_LOADING.md) passed the scientist scene and reached rank 2. Both player builds had 438 files ready and 18 read-ahead failures on entering M02. Dev490 logged a 181.930 ms sound wait by frame 600. The lift and front door still need a playthrough.

## Dev489 · Player build on PSTV

[Dev489](../DEV489_PLAYER_BUILD.md) resumed before the scientist scene and reached the score screen with two stars. Continue played all of the briefing and opened M03. The first attempt ended when the host stopped the game on a delayed log entry. The repeat used timed controller input. The route down from the roof leaves the lift and front door unverified.

## Dev487 · View before and after the scientist scene

[Dev487](../DEV487_COMBAT_CAMERA.md) · The same correction was visible indoors and on the roof. One delayed rooftop descent ended in death. The repeat finished with two stars, played the full briefing and reached M03. The lift and front door remain unverified on hardware.

## Dev486 · Clearing the HUD between missions

[Dev486](../DEV486_LEVEL_HELP.md) clears the previous mission’s help text when the next level loads. The M03 beach on PSTV was clear of M02’s completion message.

## Dev485 · M02 win to M03 on PSTV

[Dev485](../DEV485_MOVIE_PLAYBACK.md) continued from M02 through the score screen and full briefing into M03 on PSTV. The previous mission’s completion text remained visible on the beach. The route used a drop from the roof and cost most of the player's health. The original lift route remains open on hardware.

## Dev484 · Objective markers and rooftop handoff

[Dev484](../DEV484_OBJECTIVE_HUD.md) keeps the M02 objective icons inside the screen. On PSTV, 11 taps of Select cycled through the markers and back to the first. The PSTV showed the wall for 0.98 seconds before the rooftop appeared. Three host runs from the approach and one from the dam reached M03. A longer run from M13 died before reaching the scene. Compare the brief wall view with retail.

## Dev481 · Animation names and return to the roof

[Dev481](../DEV481_CINEMATIC_LOADING.md) prepared 77 of 91 requested animations on PSTV. The four newly resolved names belong to drops. The scientist scene uses different clips. After control returned, two dev480 captures showed an interior wall before the rooftop and the new objective appeared. The dev481 comparison left the controls idle through the move.

## Dev480 · Reflections

[Camera normals](../DEV480_CAMERA_NORMALS.md) now reuse the two transforms within each mesh pass. At the M02 dam, PSTV fallback drawing fell from 3.498 to 3.341 ms per frame. Mean time inside the game loop rose from 41.90 to 42.22 ms. All 960 frames missed the 30 FPS budget.

## Dev479 · Mesh colour work

[Both timed runs](../DEV479_BATCH_COLORS.md) used the same dam save and camera. At the M02 dam on PSTV, timed work averaged 41.90 ms with the default colour cache and 42.21 ms when mixed batches bypassed it.
The normal cache stays on. Mixed vertex gathering took 0.570 ms per frame and fallback drawing took 3.498 ms. The camera turned after the timing interval, with the player still.

## Dev478 · Secondary-only movement

[Dev478](../DEV478_PROFILE_DELETION.md) loaded the same M02 dam save as dev477 after the original host manager removed the first of two custom profiles. The surviving profile mapped forward only to the secondary slot. On PSTV one 700 ms input moved the player 2.099 game units. The player stopped and EVA selected objective 203. Hardware deletion and a full playthrough remain open.

## Dev477 · Player movement with a missing control profile

[Dev477](../DEV477_CONTROL_RECOVERY.md) used the same save as dev476 in slot 02. PSTV started with default controls after a custom file failed to load. One 700 ms forward input moved the grounded player 2.06 game units. The player stopped, EVA opened on objective 203 and Quit preserved the list. Mission completion remains open.

## Dev476 · Triangle submission at the dam

[Dev476](../DEV476_INDEXED_RENDER.md) compared 480 stationary frames per setting on PSTV.
At the M02 dam on PSTV, timed work averaged 41.11 ms with the original draw and 40.68 ms with sequential batches. Keep the change opt-in. All 960 frames missed 30 FPS.
The same save and camera isolated the draw comparison. Moving views,
handheld timing and a normal playthrough remain open.

## Dev475 · Control settings on return to the menu

[Dev475](../DEV475_CONTROL_PROFILES.md) loaded the same manual save as
dev473 through slot 02. The player regained control with 18 objectives.
PSTV ran 168 gameplay frames, returned through EVA and quit. Both
sessions ended without a control-list write. This short load did not
test the evacuation or mission completion.

The M02 preload warning remains open. The [asset inventory](ASSET_CLOSURE.md)
lists nine unresolved model names among 543 preload references in
both lookup models. The loader can also report a read failure through
the same warning. A filename in the progress display alone cannot
identify a failed load.

A [mesh inventory](../PERFORMANCE_HYPOTHESIS_LEDGER.md#direct-mesh-draw-ranges--december-28-2026)
found that every one of the 2,686 meshes in M02.mix references its
last vertex. Shortening the end of the draw range would save no
vertices on those models.

## Dev474 · Snow at the dam

[Dev474](../DEV474_WEATHER_RENDER.md) compared four 120-frame windows for each draw path.
At the dam on PSTV, timed work averaged 41.27 ms with the original draw and 41.25 ms with camera reuse.
The scalar colour comparison cost another 1.31 ms per frame in
the immediate mesh path. Retain the current vector calculation.
[Dev476](../DEV476_INDEXED_RENDER.md) separated direct array costs. Check moving views and handheld frame pacing.

## Save Game after a quicksave · December 28, 2026

[Dev473](../DEV473_SAVE_ORDER.md) verified the reverse of the dev468
test on PSTV. After Save Game replaced B, the next quicksave wrote
A and preserved B byte for byte. The first 120 frames at the dam
averaged 25.60 FPS with a 43.39 ms p95. The five-second timeout
was reproduced on the host.
A cold launch loaded a numbered copy of B with all 18 objectives.

## M02 character rendering · December 28, 2026

[Dev470](../DEV470_SKIN_COLORS.md) compared two character colour paths at
the dam on PSTV. Rendering averaged 26.17 and 26.19 ms per frame.
The original path stays enabled. Both runs missed 30 FPS on all
480 measured frames.

## Dev469 · Save recovery and visibility work

[Dev469](../DEV469_SAVE_RECOVERY_AND_M02.md) moved the redundant visibility scan behind the frame profiler.

The PSTV loaded a protected M02 save and blocked both overwrite
and deletion in Save Game. Each warning returned to the same row.
The first 120 frames at the dam averaged 25.84 FPS with profiling
off. All 120 exceeded 33.33 ms. The 95th percentile fell from 42.88 to 42.28 ms in this
sample. A longer 600-frame window averaged 26.15 FPS. Check the
immediate mesh path with matching captures.

## Dev468 · Save Game and frame time at the dam

The [PSTV save check](../DEV468_MANUAL_QUICKSAVE.md) preserved the
manual copy in quicksave A when the next quicksave wrote B. Both
files retained all 18 objective records, including pending 203.

The first 120 frames before EVA took a median 38.47 ms and p95
42.88 ms. All 120 exceeded 33.33 ms. The render stage averaged
25.08 ms, with a much smaller buffer swap time. Separate original
scene preparation, draw calls and HUD work in the same view.

## Dev467 · The active objective in EVA

On the same starting save, PSTV opened the 16-row list on 201
in dev448 and on 203 in [dev467](../DEV467_EVA_OBJECTIVES.md).
Down and Up selected 202 and 203 with the corresponding descriptions.
This fixes orientation at the dam. The original mission still owns
the event that completes objective 203.

## Dev461 follow-up · Three histories at the dam

The [original callback](../DEV461_CAMPAIGN_CONTINUITY.md) sent one 203 notification on
each of six replays from two 33 ms checkpoints. Across three replays
of the 50 ms save the monitored value stayed at 100 in all 269
callbacks. There was no qualifying event. Two separate pairs of
saves verified 203 completion and key 6. A later selected continuation
recorded 405116, 405117 and 400192. Nine of 18 starts from six later
checkpoints reached M03 with the profile intact. All four new attempts
from New Game stopped earlier.

## Dev461 · One checkpoint and two ways to continue

The [paired runs](../DEV461_RANK_RECOVERY_AND_M02.md) saved after goal 23 and kept the live pilot.
Two 33 ms histories reached goal 25. One 50 ms history stopped at 24.
Replaying each checkpoint at 16, 33 and 50 ms produced the same result
as that file’s live attempt. The runs reached those checkpoints
with different histories, so step size alone cannot explain the results.

All six longer continuations from the two successful checkpoints
recorded 405116 and 405117. They ended in player death at goal 5 of
the 23-goal suffix. Both unassisted host runs targeting M03 from New Game ended in M02 after ten retries, at goals 17 and 15.

## Dev460 · Player entry and the earlier stall

In the [saved-start comparison](../DEV460_ZONE_AND_RANK_RETRY.md), the original 405116 entry
occurred before the pilot marked the goal complete. The original
405117 entry came one simulation tick after the geometric arrival.
Seven paired checkpoints passed with the same player and the same 18 objective rows.
A separate stop at 405116 and all seven paired stops reloaded for 120
frames. Moving the first entry after the second arrival now fails.

Three fresh profiles stopped at goal 24 with objective 203 pending.
The fourth ended at goal 12. A separate goal 23 save completed objective 203 only at 50 ms. The continuation ended after both zone entries with secondary 211 pending.

## Dev459 · Objective 203

Three [fresh runs](../DEV459_PROFILE_RECOVERY.md) logged five timeouts
each with objective 203 pending. The fourth ended earlier. On an older
dam save the original callbacks ran at 16 and 50 ms. The 33 ms run
never reached them. Two checkpoints preserved the change to 203 and
the key grant across a 120-frame cold reload. The pilot now recognises
the event promptly when it occurs. The fresh stalls remain open.

In nine replays from three [goal 23 saves](../DEV457_RESTART.md) the
original callback ran in all nine. One completed 203. That attempt
encountered a missing waypoint at 405116. The verifier rejected arrival.
A repeat stopped at the earlier key grant and passed a 120-frame cold
reload with both prior ranks.

PSTV retained M02 rank 2 and M13 rank 3 after removing the temporary starting save and restarting the game.

## Dev458 saved starts · December 28, 2026

All three [live slot checks](../DEV458_SAVE_IDENTITY.md) at 50 ms
completed M02 with rank 3 and saved at M03 goal 1. At 16 ms the
same M02 start ended at goal 9 of 27. At 33 ms the pilot stopped
at goal 5. The successful repeats used a dam save without earlier
campaign ranks.

The fresh 16 and 50 ms runs both stalled at goal 24 of 46 after
reaching almost the same position. The 33 ms and uneven runs ended
in player death at goals 17 and 12. Compare the two stalls separately.

The dev457 checkpoint at 405117 contained the player in the zone
occupant list and marked the zone for deletion. Zone 400192 was
still empty. Check retirement after reload and distinguish a repeat
event from an ordinary failure to reach the next zone.

## Dev457 vehicle exits and progress · December 28, 2026

After the [pilot correction](../DEV457_RESTART.md), all 45 sampled walking steps
used a walking path. The same four of nine combinations reached
400187 on both the sampled and rebuilt hosts. In four separate fresh campaigns, two reached
405117 and none finished M02.

In a separate series, the dev456 profile with ranks 4 and 3 reached
400187 with secondary 211 pending and then 401982 with 211 complete.
Dev457 reloaded all 18 objectives at goal 23. Two runs from that
save reached goals 25 and 27 with 203 complete and key 6 present.
Ten continuations stopped before 400192. These used checkpoints
and two builds. A single uninterrupted campaign remains open.

## Dev456 M02 driver checks · December 28, 2026

Three fresh host profiles reached M02 goal 11 and reloaded the same driver
seat. The uneven timing run stopped in M01.
[From the 33 ms checkpoint](../DEV456_LOAD_REQUEST.md), three continuations
used the remaining 35 route goals with no retries. The 16 and 50 ms runs
ended in death on the first goal. The 33 ms run reached 400990 and 400187
before dying on its third goal. All nine continuations across the three
saves ended by that point. A separate 33 ms run without a reload reached
goal 16 and died during 17 on its last attempt. No M02 win in these trials.

## Dev455 key and driver checks · December 28, 2026

The [host runner](../DEV455_LOAD_RECOVERY.md) now checks the live
player and key ring against each save. Three independent dam runs
changed objective 203 and key 6, then passed 120 frames at 16, 33
and 50 ms. Three M01 wins reached M02 goal 11 and preserved the
driver seat and control on reload. Starting from the older dam
checkpoint separately reached M03. The fresh run died 4.89 seconds
after 405117, before the older run's delay near 400192.

## Dev454 comparison after key 6 · December 28, 2026

One [fresh campaign](../DEV454_DEATH_RECOVERY.md) reached goal 28
of 46. On its fourth M02 attempt, the game completed 203 and the
pilot recorded key 6. The player reached 405117 and died before
400192. The log reported 400270 absent, leaving that trigger open.

On the earlier host, suppressing optional pickups left all nine
post-key continuations short of 400192. All 12 uneven dev454
continuations from the same three files also died before arrival.
The default pilot route is unchanged.

A different save from before the key led to an M02 victory at
50 ms on dev454. From that older checkpoint the pilot reached
400192 in 191.06 s, reached 400193 in 494.10 s and won at 600.78 s.
Rank 3, inventory and control carried into M03 in the same process.
The [23-log comparison](../DEV454_DEATH_RECOVERY.md#comparing-arrivals-at-405117)
found identical reported positions and all 18 objective rows at
405117 for the successful run and the failed fresh attempt. The
21 post-key trials differed only in the last reported status of
209. Compare events between 405117 and 400192. The win is specific
to the older checkpoint.

## Dev453 dam and key 6 · December 28, 2026

A [fresh 50 ms run from M13](../DEV453_RECOVERY.md) reached M02
goal 19 with ranks 4 and 2. A new process loaded the save and all
18 objectives. From those bytes, three unassisted continuations
completed 203. The [save comparison](../../tools/check_m02_dam.py)
confirmed key 6, the same player and no other objective changes.
All three later files passed 120 frames in new processes.

Each file was tried at 16, 33 and 50 ms. All nine runs ended in
death before 400192. Two of nine repeats reached an extra walking
point from an earlier successful approach. None reached 400192.
No default route changed. The separate fresh dev452 run at 16 ms
could not confirm 400270 and stalled at goal 24 with 203 pending.

## Scientist sequence and return to play · December 28, 2026

The dev450 host started at the dev448 PSTV quicksave with 203 pending.
At 50 ms the unassisted continuation reached 400193 after 494.1
simulated seconds. A new process loaded the checkpoint for 1,100 frames.
Health, shield, inventory and 22 objectives matched. The earlier
scripted six-objective fixture was not used.

PSTV loaded the same bytes through Load Game on dev450. At frame zero
control was disabled. It returned at frame 1,693. The objective count
rose to 23 at frame 1,730. EVA listed 21 visible rows, with pending
secondary 207 selected. An ordinary quicksave wrote 807,854 bytes
in 231.255 ms. [The paired save check](../../docs/DEVELOPMENT.md#comparing-m02-saves-across-the-dam-event)
confirmed 201 accomplished, 205 newly pending and 203 still accomplished.
Every other objective and the player ID matched. The player retained
key 6 and acquired key 1. The original script schedules the grant 25
seconds after entry. The saved key ring alone cannot distinguish that
grant from the rooftop pickup. No skip or movement input was sent.
PSTV exited normally after 2,665 gameplay frames. The original two
saves, three configs and executable matched after cleanup.

| Private evidence | SHA-256 |
| --- | --- |
| Host checkpoint verified on PSTV | `28a95a0214f491ff6e840edabcf0aaa2752cdd52106fe84a1a0a47e4e01fc7b8` |
| Native quicksave after control returned | `238560e6601a17f153c61eaa7a12dda2a78f20dd5c781ae6d7e8e15752c0aef2` |
| PSTV session log | `7167b04cde2c550bdedc586dc865bf02fb98cb4e7e64377df69e78474159834f` |

The dev451 host loaded the native result with the final nine goals
of the original route. At 16 and 33 ms it won M02 without assistance
or retries. At 50 ms the player died at goal 8. Both successful
cadences also reached M03 in [two-mission tests](M03_READINESS.md).
This is a sequence of checkpoints. The full approach from spawn,
picture, sound, subtitles and handheld controls remain open.

### Which entrance fired

Three separate dev450 host replays from the pending dam save stopped
after marker 401054. Debugger breakpoints watched both first event
calls in `M02_Objective_Zone::Entered` at lines 1037 and 1065 of the
staged `Mission02.cpp`. Each replay hit the 400270 branch exactly once,
before the pilot logged the missing target. None hit 400271. The
16, 33 and 50 ms checkpoints each passed a 120-frame cold reload.

The earlier five fresh-profile stops on goal 17 all ended at zero
health before 400269. None timed out. One 16 ms attempt activated
215 and 216 and completed 215. The four 50 ms attempts reached 214,
two completed it and none reached 215. This distinguishes several
stops grouped under a single goal. No trigger change follows from it.

## Dev450 fresh campaign attempts · December 28, 2026

Two [unassisted profiles](M01_READINESS.md) reached M02 without a
starting save. At 16 ms the four attempts ended at route goals 14,
3, 12 and 17. At 50 ms all four ended at 17, on the approach to
400269. All eight ended in player death. These stops establish a
repeated limit in this test. They do not identify a broken trigger.

A separate [assisted campaign](CLAUDE_INTEGRATION_REVIEW.md) at
33 ms completed M02 on its first attempt, saved rank 3 and restored
the player inventory in M03. The [interrupted-save test](../DEV450_SAVE_RECOVERY.md)
also passed on M02. Full ordinary play from the start remains open.

## Dev449 path actions on PSTV · December 28, 2026

The player build loaded the older completed host save with two 44-byte
records, then wrote slot A. In a new process, Load Game selected A
after removal of the host file and wrote B without changing A. Both
native files carried two 40-byte records with zeroed padding. The action
IDs, spline flags, mechanism IDs 154213 and 154210 and both vectors
matched the older host file. Both timing fields differed after gameplay
on PSTV. They matched exactly between A and B. The short host tests
below compare the timing fields separately. The live run alone does not
establish identical path timing on both platforms.

| Session | Frames | Bytes written | Save time | Flush and close |
| --- | ---: | ---: | ---: | ---: |
| Older host save to A | 300 | 958,669 | 1,231.586 ms | 1,033.148 ms |
| Native A to B | 306 | 960,135 | 281.141 ms | 175.353 ms |

The two sessions restored player control, showed 16 rows in EVA
telemetry with 202 selected, and exited cleanly. Both native saves and
the two host copies made from them matched the original player, key
ring and all 18 objective records. Both new host checkpoints passed
120 frames in fresh processes. The PSTV saves and configurations
matched their original hashes after cleanup.

## Dev449 path action compatibility · December 28, 2026

The [dam checks](#dev448-dam-saves-on-pstv--december-28-2026) passed
on PSTV, but the dev448 Linux host rejected the completed A and B saves
at all three steps before gameplay. The original reader failed inside
the saved movement action. Both files contained two 40-byte path nodes
with action 4. The pending save had no path actions. The host expected
44 bytes because its action enum occupies four bytes instead of one.

The [compatibility header](../../port/platform/renegade_path_action_io.h)
reads both layouts and writes the existing 40-byte Vita representation
with zeroed padding. The [staging patch](../../port/patches/wwphys-a39-path-action-save.patch)
applies only to PathClass. It keeps the original chunk IDs and rejects
invalid lengths, truncated reads, invalid flags and unknown action IDs.
The global chunk bounds checks remain enabled.

Dev449 restored all six previously rejected cases. They passed 405116
and 405117 and died before 400192. Three separate checkpoints at 405116
from the two native files and the older host file passed 120-frame cold
loads. A second test saved after 0.3 seconds so the paths were still
active. All three files retained the two actions, timing, spline flag,
mechanism IDs and both vectors. Their new copies used 40-byte records.
The late exit fixture retained one of two actions after simulation
advanced. All four short replays retained player ID, key ring and
objective types and statuses and passed 120-frame cold loads. The
original exit fixture still reached the win at all three host steps.

## Dev448 PSTV handoff to M03 · December 28, 2026

Load Game opened a late M02 host checkpoint just outside zone 400194.
The [host runs below](#from-the-native-dam-save-into-m03-on-the-host)
explain how that file was made. PSTV restored 23 objectives and the
player at (1178.537, 533.183, 18.679) with health 90. One 1.6-second
forward input and release led to the original win and score screen.
The game recorded rank 2 for M02 and kept rank 3 for M13.

Cross advanced to the M03 briefing. The movie finished naturally in
108.728 seconds. Of 1,631 decoded frames, 1,630 were uploaded and one
was dropped. The subtitle provider reported no subtitles. The original
CampaignManager handed 20 bytes of state to M03. The level loaded from
M03.mix with player control and a new 765,634-byte autosave. EVA showed
zero rows in telemetry. The session covered 199 M02 and 255 M03 gameplay
frames and ended with a clean Quit.

The M02 rank, new movie unlock and M03 autosave were read back after
exit. The three changed files were restored and the temporary input
removed. Both original saves and all three configuration files matched
their backups. This test covers the ending and transition from a late
save. It does not establish the full level on PSTV, image quality,
audible output or handheld operation.

## Dev448 dam saves on PSTV · December 28, 2026

The internal player build loaded two private host checkpoints from the
same M02 road save. Each checkpoint came from its own unassisted replay.
A third launch loaded the second PSTV quicksave after the corresponding
host file had been removed. Each session used Load Game and one released
Select + Square press. The original player had control at frame zero.

| PSTV process | File written | Bytes | Save time | Flush and close | Gameplay frames |
| --- | --- | ---: | ---: | ---: | ---: |
| Primary 203 pending | A | 1,038,643 | 1,436.980 ms | 1,297.069 ms | 220 |
| Primary 203 accomplished | A | 958,501 | 272.080 ms | 170.086 ms | 323 |
| Fresh load of completed A | B | 953,692 | 273.442 ms | 167.106 ms | 314 |

The first A and its preference were removed after verification, before
the second test. The third process left the second A byte-identical.
The [save comparison](../../docs/DEVELOPMENT.md#comparing-m02-saves-across-the-dam-event)
matched the player, all 18 objective records by ID, type and status,
and the key ring in each native copy. EVA logged 16 visible rows. The
first selected objective was 201 in the pending session and 202 in both
completed sessions. This verifies saved state, not on-screen text.

All three sessions exited cleanly. Both original saves and all three
configurations matched their backups after cleanup. The first save
spent most of its time in flush and close. The measured worker durations
do not establish a gameplay stall or a typical storage latency.

## From the native dam save into M03 on the host

The dev448 host repeated the 33 ms run from dev447 B. Primary 203 and
the key check occurred at the same times. The rebuilt host also ran
the last 21 goals from the completed host save at 16, 33 and 50 ms.
All three runs passed 405116 and 405117, then died before 400192.

Starting instead from the pending dev448 PSTV quicksave, the pilot
attempted the last 27 goals without assistance. At 16 ms it completed
203 and died before 400192. At 33 ms it stopped at the terminal. At
50 ms the original engine completed 203 at 114.95 seconds. The player
passed 400192 and reached the scientist sequence. The game posted
205 pending and 201 accomplished at 534.09 seconds. The pilot checked
the rooftop key, descended the lift and won at 600.78 seconds.

A second 50 ms run repeated the win and exercised the original score
screen. [The transition check](../../tools/campaign_pilot/README.md#checking-m02-from-a-dam-save)
verified rank 3 and the first [M03 beach marker](M03_READINESS.md).
The full run stopped at M03 goal 15 of 45. These are continuations of
one saved state. They leave a fresh unassisted campaign open.

A separate 50 ms replay stopped after the lift. The save contained
23 objectives and keys 1 and 6. It passed 120 frames on cold load.
Continuing from there reached the ending at 16 and 33 ms and failed
at 50 ms. For the hardware trial, a separate one-point route stopped
just outside the end zone. The 16 and 33 ms saves passed cold load.
The 50 ms attempt died. The 16 ms file reached the original win after
1.14, 1.19 and 1.25 seconds at the three host steps. No player scripts,
original campaign routes or save contents were edited.

## Unassisted host runs from native saves · December 28, 2026

The [quicksave rotation test](../DEV447_QUICKSAVE_ROTATION.md) left
three private M02 saves from successive points in the same simulation.
The host pilot used copies of all three files with the last 35 goals
of the original [M02 route](../../tools/campaign_pilot/M02.route),
starting at 400990. The inputs came from an earlier unassisted host
checkpoint at 400991, followed by native saves on PSTV. No run in
this comparison used restarts or assistance.

| Native source | 16 ms | 33 ms | 50 ms |
| --- | --- | --- | --- |
| Dev446 A | Died before 400990 | Died before 400990 | Reached 400501 |
| Dev447 B | Reached 400501 | Reached 400501 | Reached 400501 |
| Dev447 A after B | Died before 400990 | Reached 400501 | Died before 400992 |

All five saves at 400501 passed 120 frames in separate processes
without the pilot. Six longer runs from the dev447 pair attempted
the dam. Five ended in death. At 33 ms from B, the player reached
400269 at 427.18 seconds. The engine posted objectives 202, 203 and
217 as pending at 427.21 seconds. The original script sends all three
together at this zone. The next checkpoint after 401982 reloaded with
18 objectives and primary 203 pending.

In the longer 33 ms run the pilot reported 400270 absent. Its paired
zone 400271 can remove it. The log cannot determine which entrance the
player used. The first terminal attempt exceeded the pilot's time limit.
After the ordinary retry within that goal, the original game reported
203 accomplished at 537.32 seconds. The pilot checked key 6 at 546.27
seconds. A separate checkpoint at this point passed a 120-frame cold
load. Continuing without the checkpoint stop, the pilot reached 405116
and 405117, then died before 400192 at 599.27 seconds.

The [dam comparison](../../tools/check_m02_dam.py) follows the original
saved player reference through the soldier objects. Player 1500000297
had no keys before the event and held key 6 afterward. The other 17
objective types and statuses matched. These are two snapshots from
separate replays of the same starting file. They do not establish a
complete M02 run or identify a preferred frame rate.

## Dev447 vehicle exit on PSTV · December 28, 2026

Load Game restored a copy of the native dev446 quicksave described below.
The original player had control, 11 objectives and a first-person camera.
At frame 120 the player was still in the vehicle. A 900 ms forward input
and release preceded a single 220 ms Triangle press and release.

The engine logged Triangle as `DIK_E`. The original
`TransitionManager::Check` matched `9/VEHICLE_EXIT`. The same one-seat
vehicle changed from occupied to empty and enabled its entry transition.
At frame 240 the player was upright, grounded and at health 100. This
establishes an Action exit during this test. The earlier idle transition
on dev446 remains unexplained.

Circle resumed play from EVA. After an 850 ms lateral input and release,
the player's horizontal position changed by 3.784 units between frames
480 and 600. State changed to `WOUNDED` by frame 720 with health still
100. The 120-frame input samples missed the short stick motions. Durations
come from the input receipts. These observations do not establish speed
or continuous camera behavior.

The second EVA visit led to Exit Game and a clean Quit after 759 frames.
The test copy was verified and removed. Two original saves and three
configuration files matched their backups. The title is idle on dev447.
The physical handheld, image and audio remain unverified.

## Host checkpoint comparison · December 28, 2026

The [two-goal route](../../tools/campaign_pilot/checkpoints/M02-exit.route)
waits for 0.3 seconds and then requests an exit. Both tests used the same
native PSTV starting save. Initially the pilot could finish the wait and
start the exit in the same frame. At all three steps a checkpoint requested
after the wait was already on foot. The occupied-vehicle check caught it.

The host now stops at the requested goal. All six new files passed
120 frames in a separate process with no pilot. The first group retained
vehicle 1500000484, seat 0 and the driver role. The second group started
occupied and saved and reloaded without an occupied vehicle.

| Step | Goal 1 completed | Goal 2 completed | Original route goal 11 | Death on continuation |
| --- | ---: | ---: | ---: | ---: |
| 16 ms | 0.30 s | 0.32 s | 357.69 s | 41.06 s |
| 33 ms | 0.33 s | 0.36 s | 347.18 s | 33.56 s |
| 50 ms | 0.30 s | 0.35 s | 369.93 s | 34.50 s |

The last two columns describe a separate repeat from mission start.
The original road checkpoint stopped at 400991 before beginning 400990.
All three files kept the driver through 600 frames. The new saves had
different hashes from earlier probes, but the timed pilot events matched
through goal 11. Replaying the remaining route reproduced every timed
pilot event in the corresponding host baseline, including the deaths
short of 400990. The pilot still does not clear M02 unaided.

## Dev447 campaign approaches · December 28, 2026

All three [unassisted profiles](M01_READINESS.md) completed M01 with
ordinary restarts. Each M02 profile then exhausted all four attempts.
All 12 recorded the loss of the vehicle before reaching 400990. Six
continued through 400990 on foot. One 33 ms attempt recorded 211
pending 0.76 seconds before the pilot found 400187 absent. A missing
target alone no longer qualifies as proof of arrival for a requested
waypoint checkpoint.

## Original quicksave and cold reload on PSTV · December 28, 2026

Internal dev446 loaded the first 33 ms checkpoint described below
through Load Game. With the player still in the vehicle, Select +
Square requested one quicksave. The writer committed 1,110,142 bytes
to slot A in 255,228 µs and recorded B as the next slot. The session
quit cleanly at 1,324 frames.

The host copy was removed before the second process started. The game
selected the native slot A, preserved the first-person camera and
returned control to player 1500000297 with health 100. The engine
reported `IN_VEHICLE` at frames 0 and 120. Eleven objectives were
tracked. EVA again listed nine visible rows and selected secondary 213.
The second session quit cleanly at 174 frames. The two saves and three
configuration files present before testing matched their backups after
the temporary files were removed.

The first session also recorded a transition from `IN_VEHICLE` at
frame 1,200 to `UPRIGHT` at 1,320 with no exit command. The player
was still alive. The trace does not explain that transition.

## Seat and route checks on the host · December 28, 2026

With the updated [runner](../../tools/campaign_pilot/README.md), the
three fresh saves at 400991 each restored the same vehicle, seat 0,
driver role, human control and enabled input. Every 120-frame sample
through frame 600 still matched the driver's seat. Swapping seats
with the same vehicle ID now fails the optional check.

In a separate experiment, three new processes loaded **the same 33 ms
host save** with no input for about 60 simulation seconds. The saved
vehicle lost health and later disappeared at every step. The intervals
below are consecutive samples. They do not identify the exact time of
the change or establish the cause on PSTV.

| Step | Last present frame | Remaining vehicle health | First absent frame | Player alive at end |
| --- | ---: | ---: | ---: | --- |
| 16 ms | 1,440 | 97.25 | 1,560 | No |
| 33 ms | 720 | 102 | 840 | Yes |
| 50 ms | 480 | 69.56 | 600 | No |

Six more unassisted attempts used the remaining 35 goals of the original
route, beginning with 400990. Each used a separate copy and zero
restarts. All six ended in player death.

| Step | Matching host checkpoint | Same native PSTV slot A |
| --- | --- | --- |
| 16 ms | 41.06 s, short of 400990 | 37.50 s, short of 400990 |
| 33 ms | 33.56 s, short of 400990 | 46.76 s, short of 400990 |
| 50 ms | 34.50 s, short of 400990 | 349.34 s on the way to 400269 |

The 50 ms native-save replay reached 400990, 400187, 400992, 400201
and 400501 without an absent-target event. Objectives 211 and 214
each went from pending to accomplished. The run did not reach the
dam terminal. These are host observations after loading a PSTV save.
They establish no advantage for either save source.

## Unassisted arrivals from M01 · December 28, 2026

Two [fresh host campaigns](M01_READINESS.md) reached M02 through the
original score screens. The first attempt at both 33 and 50 ms restored
the handoff state, acquired player control and reached zone 405119.
Each then exhausted three retries. At 33 ms the four deaths occurred
at route goals 12, 12, 17 and 17. At 50 ms they occurred at 12, 12,
17 and 14. The 16 ms profile never cleared M01.

Across all eight attempts, the pilot boarded at goal 8 and reached
400991 at goal 11. Within 11.61–20.62 simulation seconds it logged
`vehicle_left health=0` on the approach to 400990. There were no
`leave_vehicle` commands. The value comes from the last occupied
sample in `Pilot::Read_World`. Four attempts ended before reaching
400990. The others continued on foot. This isolates a common event
to replay without assuming a mission scripting fault.

## Cold loads at zone 400991 · December 28, 2026

Three separate unassisted host runs began in M02 and saved at route
goal 11. The original route and mission rules were unchanged. The
runner started each reload in a new process with no pilot input. All
three matched the occupied vehicle ID, 11 objectives, player vitals,
inventory, observers, objects, 204 statics and active conversations.
Each survived 600 idle frames with the original save unchanged.

| Step | Time to save | Vehicle ID before and after | Observers | Objects | Conversations |
| --- | ---: | ---: | ---: | ---: | ---: |
| 16 ms | 357.69 s | 1500000451 | 737 | 417 | 1 |
| 33 ms | 347.18 s | 1500000484 | 731 | 408 | 0 |
| 50 ms | 369.93 s | 1500000478 | 728 | 415 | 0 |

```bash
python3 tools/run_campaign_pilot.py M02 \
  --binary build/host-a30-definitions/a31_m00_interactive_runtime \
  --step 16 --step 33 --step 50 --restarts 0 --checkpoint-goal 11 --load-frames 600 --require-vehicle
```

The [build record](../BUILD_STATE.json) holds the private run and save
hashes. The host probe records a vehicle ID only when the vehicle
lists the player as an occupant. The object comparison also checks
the engine flag and occupant count. The interval establishes a stable
load at goal 11. It does not establish survival through goal 12 or
prove the later scientist sequence.

Repeating all three runs with `--require-vehicle` reproduced the
measurements above with fresh saves. The new option rejected a valid
on-foot M01 checkpoint even though its reload survived 600 frames.
Without the option, on-foot checkpoints remain valid.

## Dev446 PSTV in-vehicle load · December 28, 2026

PSTV loaded the first 33 ms save through the original Load Game menu.
The 1,118,640-byte file matched SHA-256
`b4b7de0c9a37f6b7a0e24e5ec9a71bdcb4e40eb76ebcf8d3ecdb802ada042781`
before and after transfer. The player build ran without the pilot.
Control was enabled at frame 0. The saved player ID matched and the
engine reported `IN_VEHICLE` with health 100 at frames 0, 120, 240 and
360. The PSTV trace does not expose the numeric vehicle ID.

An 850 ms remote stick input registered as neutral, −485 and neutral
on the logical vertical axis. The player moved 2.468 horizontal units
from frame 120 to 360. There was some motion before input, so this is
not a speed measurement.

The mission manager counted 11 objectives. The original EVA list
showed nine rows, consistent with the saved hidden objectives 222 and
223. See `staging/commando/dlgevaobjectivestab.cpp` for the filter and
`staging/combat/objectives.h` for status 3. The selected row was
secondary 213 pending, with label, status and description populated.
This does not confirm the contents of every row or visual readability.

Exit Game and Quit completed after 415 gameplay frames with no reported
render error or recovered load failure. The test file was rechecked and
removed. The executable, two saves and three configurations matched
their backups. The title is idle. The route beyond the checkpoint,
handheld behavior, presentation and audio remain open.

## Dam terminal, rooftop pickup and lift · December 28, 2026

The updated pilot withholds both keys 1 and 6. In three fresh assisted
host runs it descended to the dam terminal, observed 203 pending and
then accomplished, and verified key 6 on the same frame as completion.
It repeated that sequence from a copy of a lower dam checkpoint at all
three speeds. All six runs finished M02 without teleports or skipped
goals. Health, armour, ammunition and other items were still assisted.

| Step | Objective 203 completed at (seconds from start) | Time on terminal (seconds) | Fresh M02 win (seconds) | Health and armour points restored |
| --- | ---: | ---: | ---: | ---: |
| 16 ms | 605.63 | 7.1 | 869.26 | 6,509 |
| 33 ms | 604.81 | 1.5 | 870.56 | 5,069 |
| 50 ms | 646.62 | 7.7 | 910.55 | 5,237 |

The script in `Mission02.cpp` keeps terminal 1111116 present at 0.1
health. Waiting for its disappearance produced a false blockage even
though the game completed objective 203 after 1.62 seconds. The pilot's
`disable` goal now uses the original objective result. A separate
`take-key` check reads the player's actual key state. Neither operation
calls the script or grants the key.

The earlier audit missed a second source for key 1. Object 300399 is a
`Level_01_Keycard` at (1198.8, 564.4, 32.4). In three assisted host runs
at 16, 33 and 50 ms, the pilot withheld key 1 throughout the mission.
After the cinematic, it checked that objective 201 was complete and 205
was pending. It acquired the key in 1.7, 1.8 and 1.7 seconds respectively
near the pickup, well before the 25-second grant. It entered the east
side of HND_ELEV01 and rode down to elevation 23.1. All three runs won
without a teleport or skipped goal.

Two more assisted runs started from a copy of the same mid-cinematic
save at 33 and 50 ms. Each restored M02 once, completed the rooftop
route, saved the rank and played M03 from its own start. Neither needed
a teleport or skipped goal. These two runs began after the dam.

One longer 33 ms run arrived as HND_ELEV01 opened on the starting
floor. The pilot stepped back out at 32.4, waited through two timeouts
and skipped its ride goal. The next movement boarded the same lift and
reached 23.1. The pilot now approaches the boarding point again only
when a preceding jump named it, the player is still on that floor and
the point is less than six units away. The destination height check
still gates completion. This change leaves scripted escorts alone.
The 33 ms replay from M13 reproduced the same first exit at 1,483.25
seconds. The retry then boarded at 1,485.23, reached the correct floor
and completed M02 at 1,503.32 without skipping the ride. The earlier
run finished at 1,623.16 after the two timeouts.

All three assisted M13 through M02 repeats completed in three attempts
each with no teleports or skipped goals. The unassisted standalone M02
runs at 16, 33 and 50 ms ended in death at route goals 12, 14 and 17
respectively. They did not exercise the dam or rooftop corrections.

## Dev442 PSTV player build · December 28, 2026

The original Load Game menu accepted the same 33 ms cinematic save
tested on the handheld. The transferred file matched the source
byte for byte. The player build had development checkpoints and the
pilot disabled. The first frame took 30,869 ms.

| Frame | Engine observation |
| ---: | --- |
| 0 | Player present, control disabled, six objectives |
| 1,546 | Control returned to the player |
| 1,579 | The objective count increased to seven |
| 1,608 | The original M02_PRIMARY_03_FINISH conversation started |

After 2,304 frames the session exited through EVA and Quit with zero
recovered load failures. Audio recorded one starvation and zero output
failures. The temporary slot was removed, the two original saves and
three configuration files matched their backups, and dev442 remained
installed on the idle PSTV. The session log SHA-256 was
`3545d29d71bfd928c8360c791e96c0865e8618caec9aa785f20e21f2b57ca439`.

This confirms recovery from the saved cinematic in a player package.
The source save came from a scripted host setup. Normal traversal,
zoom, rendered camera behavior and a player-driven M03 transition
remain open.

## December 28 · save and cinematic recovery

The dev442 host ran the assisted rooftop setup twice, at 33 and 50 ms.
At each step a fresh process read its own mid-scene save, restored
zoom 0.375, cleared sniper and freeze state, completed M02 and ran 600
M03 frames with four matching inventory entries. The setup controls
position and scripted damage. Normal traversal remains open. Both
fresh unassisted pilot attempts ended in player death.

The handheld used the private dev441 checkpoint configuration with
bounded local input and no pilot. The existing M02 quicksave reached
the first frame in 28,971 ms. A second launch restored a temporary copy
of a separate 33 ms host save made during the cinematic, SHA-256
`68f078b1f0f774b6357fc10a9c57fdfd2d80c36cba37bbed06fc5034e0904342`.
That first frame took 29,981 ms. Control was off at frame zero, returned
at frame 1,461, and the objective count increased from six to seven at
frame 1,493. The original finish conversation began at frame 1,521.
The sampled listener position stayed fixed. Camera motion, orientation,
zoom, appearance and physical button delivery remain unverified.

Both launches exited through EVA and Quit. The title stopped, the
temporary files were removed, and dev440 was restored with the original
three saves and nine configuration files verified. Session log SHA-256
values were `e2a34774868628dfcfebd5a368f39aa4961d4bbf65822631dc8b08acbb43c4e5`
and `160895c6c5cbd2217bbed1f2d6c8067e5211f0d6312d1c0bdfa2f0a9e1cfabe5`.

## December 27 · fresh-process recheck

The current host repeated the sniper checkpoint and cold handoff below.
Both processes used the same save, SHA-256
`88756adea48b196391c2be586de868a6692e16c0b44425a020f59d54b2ff5348`.
The saved zoom was 0.391. Camera release restored 0.375 and cleared
sniper and freeze state. The rooftop marker fired at frame 2225.
The original end-game path selected M03 and carried 20 bytes of campaign
state. The second map ran 600 frames with full health, full shield and
four matching inventory entries. See [Beta readiness](BETA_READINESS.md)
for the binary identity and the separate handheld test.

## Dev366 · 2026-12-20 · Area clearance across reloads

In the 16 ms baseline, saving immediately on entering the clearance
zone completed 207, 209, 210 and 211 despite defenders being present.
Waiting 1.6 seconds before saving left all five pending, including 208.
The script saved the timer and the presumed clearance flag. Outstanding
logical sound 1000 deliveries to defenders did not survive the reload.
An independent trace of 211 also recorded replies from Nod minigunners
with zero health.

M02_Objective_Zone now repeats its original 70-unit call and one-second
wait when a restored clearance timer expires without a surviving reply.
This can add one second after a reload. An uninterrupted timer keeps its
original deadline. Only live senders count. Completed objectives in
existing saves are unchanged.

| Step | Defended, pending zone retained | Cleared, zone removed |
| --- | ---: | ---: |
| 16 ms, immediate and delayed | 10/10 | 10/10 |
| 33 ms, immediate | 5/5 | 5/5 |
| 50 ms, immediate | 5/5 | 5/5 |

The host placed Havoc at the authored start and check zones. Cleared
cases used engine damage against nearby scripted defenders. Seven
defended cases used one player shield refill each. A stationary test
without that assistance lost Havoc in 211. A separate experiment
teleporting him back to the approach produced nine unexpected results
in forty cases. Sleeping units unregister sound listeners. Confirm
actual movement and enemy activation against retail before attributing
those results to hibernation or changing the engine.

Reproduce with M02.mix CAMPAIGN_RESUME, A31_HOST_REPLAY_FRAME_MS and
A31_HOST_M02_SECURE set to an objective number from 207 through 211
followed by -early, -late, -cleared or -cleared-late. Evidence directories
are dev365-secure-234742, dev366-response-235338, dev366-capture-235800
and dev366-stationary-235927. The final sanitized host runtime SHA-256 is
`e13a8cd7c74f76f1bd7628f11ebc8eed3e0f887498d67004fa83776040b66d5f`.
Four separate fresh processes reached M03 from the dev365 camera saves
and the older save with inventory and vitals intact (dev366-cold-000030).
Normal travel, combat, retreat and physical acceptance remain open.

## Dev365 · 2026-12-19 · Scientist cinematic across process restarts

The previous rooftop checkpoint covered the period after X2K released
the camera. A new comparison saved during sniper control. In-process
reload restored the pre-scene zoom of 0.375. Starting a new process with
the identical save restored zero on camera release. The diagnostic stopped
at this discrepancy. It did not demonstrate a progression failure.

CCameraClass now owns the previous profile name and zoom for the duration
of camera control. Two additional optional fields store them only for a
hosted camera. Older saves use the default profile and zero for missing
return state. The active cinematic zoom remains a separate field.

| Fixed step | Saved cinematic zoom | Zoom after release | Roof frame after fresh load | Exit frame |
| --- | ---: | ---: | ---: | ---: |
| 16 ms | 0.391 | 0.375 | 2225 | 3725 |
| 33 ms | 0.408 | 0.375 | 1078 | 1805 |
| 50 ms | 0.425 | 0.375 | 712 | 1193 |

The three new saves and the pre-fix 16 ms save completed the original
M02 win and reached M03 in separate processes. Each retained inventory,
health and shield. The pre-fix save returned to zero as expected. All
nine same-process reloads also passed with leak detection enabled.

Use A31_HOST_M02_ROOFTOP with CAMPAIGN_RESUME and M02.mix. The lock and
sniper routes seed zoom through camera interpolation before zone entry.
They save during camera control before and after sniper activation,
respectively. The existing checkpoint route saves after release. Use
CAMPAIGN_HANDOFF with cold and a copy of the sniper save at
user/save/m02route.sav in a new isolated directory. The legacy route
expects the older sniper save without the optional fields. All routes
assist proximity and terminal damage. The handoff supplies movie completion.
No inputs or camera commands are injected during the cinematic.

Local baseline runs dev365-roof-234127 and dev365-cold-234144 both used
save SHA-256 `a04999a88dea306d6410d51c60f3246c45f8ff75becbd3ca77223fb4a0267bca`.
Corrected runs dev365-roof-234311 and dev365-cold-234344 used runtime
`3c28080a9a06679c0671a45683b79f1323b4ec635e268fd37c9c6f665636ccae`.
The host checks zoom, control and freeze state. Verify profile appearance,
scope rendering, the complete scientist sequence and ordinary traversal
on hardware. This forced save does not establish that the retail UI
allows manual saves during a cinematic.

## Dev353 · 2026-12-19 · Assisted rooftop and M03 transition

The original M02 controller completed objectives 201 and 205. On a
fresh start the diagnostic placed Havoc in dam zone 400269 and
applied damage to terminal 1111116. The game retained the terminal
at 0.10 health, completed 203 and issued key 6. The host then placed
Havoc in zone 400193. The original cinematic took control, the script
moved Havoc to the roof and returned control. The diagnostic waited
for key 1 before placing Havoc in 400194. The original win callback,
Score and campaign transition selected M03. The host supplied movie
completion. No victory, objectives, key grants or inventory were injected.

| Fixed simulation step | Roof frame | Exit frame | Exit frame after rooftop reload |
| --- | ---: | ---: | ---: |
| 16 ms | 2620 | 4120 | 1499 |
| 33 ms | 1333 | 2060 | 726 |
| 50 ms | 922 | 1403 | 480 |

The new checkpoint was written one simulation update after the roof
observation, with key 6 present, key 1 absent and objective 205 pending.
The delayed event survived the reload. Each timing had a separate fresh
handoff and a save/reload run ending at the M02 win.

Copies of the dev326 physical QuickSave B, QuickSave A and Autosave
carried 9, 8 and 7 weapons respectively into M03 with matching ownership
and ammunition. Both quicksaves already had key 6. The autosave exercised
the terminal. M03 advanced 600 frames. The three archived runs and two
fresh 16 ms routes passed under AddressSanitizer with leak detection.
The original backup hashes were unchanged.

Use A31_HOST_M02_ROOFTOP=1 with M02.mix CAMPAIGN_HANDOFF for a fresh
route. Use checkpoint with CAMPAIGN_RESUME to save before the delayed
keycard grant. Use archive with CAMPAIGN_HANDOFF and a disposable copy
at user/save/m02route.sav for a pre-rooftop M02 save. Keep all save
directories isolated.

The earlier static review below predates these host runs. Natural travel,
the optional Mendoza evacuation, physical presentation, combat survival
and unassisted M02 completion still require verification.

## Earlier source review

2026-10-07. This is based on host source inspection and a read-only scan of
retail `M02.mix` (the Vita3K ux0 copy; its hash is in
`CAMPAIGN_SOURCE_MAP_RECONCILIATION.md`). Nothing was built, Vita3K was not
launched and there is no physical evidence. This report does not prove that
M02 completes on hardware, and the physical gates remain open.

## Objective chain to `Mission_Complete(true)`

All line numbers refer to `staging/scripts/Mission02.cpp` unless another file
is named.

1. `M02_Objective_Controller::Created` (59-97) runs on object 1111112
   (`M02_OBJCONTROLLER`, `mission2.h:48`). It starts the music, turns off
   hibernation, sets primary 201 to pending and tertiary 222/223 to hidden,
   and starts timer 201, which plays `M02_PRIMARY_01_START`.
2. Zones and units activate area objectives 202-221 with
   `Send_Custom_Event(.., id, 0)`. `Add_An_Objective` (343) indexes
   `Objective_Radar_Locations[id-202]`, which has 20 entries
   (`mission2.h:53`). Every activated id is in 202..221, so the index stays in
   bounds. Completions arrive as `(id, 1)`: Obelisk 202 (3935/4007), Dam MCT
   203 (4072) and helipad 206 (4090).
3. Keycard gate: zone 301601 (552) checks `Has_Key(STAR, 6)`.
4. Midtro: zone 400193 (838-852) does the following:
   - creates `Invisible_Object`;
   - disables star control;
   - starts zone timer 9 (1 s);
   - sends controller custom 1000/1002 with a 25 s delay, which gives
     `Level_01_Keycard` (195);
   - attaches `Test_Cinematic` with `X2K_Midtro.txt`.
5. Zone timer 9 (1821-1875) does the following:
   - teleports the star to the rooftop and re-enables control;
   - spawns `Nod_Jet` with `M02_Nod_Jet_Waypath`;
   - completes 201 and activates final primary 205 (timer 205 plays
     `M02_PRIMARY_04_START`, with a 120 s reminder);
   - wakes A21;
   - creates Mendoza (`Nod_FlameThrower_3Boss` + `M02_Mendoza`) and sends his
     ID to end zone 400194 as custom 999.
6. Mendoza (5059+): when his armor runs out he runs to (1260,535,18) and
   starts `XG_ROPE_EVAC_F.txt`. At frame -194 that cinematic runs
   `Send_Custom, 400194, 999, 999`, which makes zone 400194 destroy the
   scripted Mendoza (1965-1987).
7. **Completion**: entering zone 400194 (854-866) sends 205 accomplished and
   calls `Commands->Mission_Complete(true)`. The `was_entered` flag makes this
   happen only once. Entering the zone is enough: Mendoza's evac is not a
   prerequisite. After that, `CombatManager::Mission_Complete` calls the
   native handler, which calls `Run_Original_Campaign_Intermission`
   (`MISSION_COMPLETION_OWNER_REVIEW.md`).

The critical path has these single points of failure:
- `Invisible_Object` must be created at 400193. If creation returns NULL,
  control is never disabled, timer 9 never starts and 205 never activates.
- Level objects 400193, 400194 and 1111112 must exist with their
  `M02_Objective_Zone` and controller scripts.

## Retail M02.mix evidence

- **Cinematic commands:** `M02.mix` contains 54 cinematic `.txt` files
  (175,829 bytes). They use 15 commands:

  | Command | Count |
  |---|---:|
  | play_animation | 986 |
  | destroy_object | 432 |
  | create_object | 353 |
  | attach_to_bone | 272 |
  | play_audio | 191 |
  | create_real_object | 147 |
  | attach_script | 114 |
  | move_slot | 71 |
  | set_primary | 30 |
  | sniper_control | 22 |
  | set_screen_fade_opacity | 4 |
  | control_camera | 3 |
  | enable_letterbox | 2 |
  | set_screen_fade_color | 2 |
  | send_custom | 1 |

  All 15 are handled by the original `Test_Cinematic::Parse_Command` dispatch,
  with no Vita stubs. `Cinematic_Sniper_Control`, letterbox and fades go to
  the original `CCameraClass` and `ScreenFadeManager`.
- **Parser bounds:**
  - The longest line is 116 characters, below the 199-byte `line_data`
    buffer.
  - The highest slot is 17, below `NUM_SLOTS` (40).
  - The largest file is `x2k_midtro.txt` with 101 commands.
  - The 30 `destroy_object` lines timed at `1000000` seconds are the original
    `LAST_VALID_TIMESTAMP` tail that runs only when the primary is killed.
    Controllers destroy themselves when only those lines remain, so drop
    controllers do not pile up.
- **Cinematic scripts:**
  - `M02_*`, `M00_Disable_Loiter_DAY` (Test_DAY.cpp),
    `M07_Disable_Hibernation` and `MDD_Nod_Soldier` (MissionDemo.cpp) are all
    in Scripts.dsp sources linked by the static registry.
  - `DLS_Where_Am_I` (`x2k_midtro.txt` slot 1) is declared in the original
    `Code/Scripts/Test_DLS.cpp` at line 1531. The [staged script](../../staging/scripts/Test_DLS.cpp)
    reports a position at creation and every three seconds. The
    [host registry](../generated/sweeps/host_script_registry.json) found
    its factory. The dev480 ARM symbols include the registrant, factory,
    creation and timer callbacks. This proves availability only.
- **Level data (`m02.ldd`):** it references 29 script names. All are declared
  in Scripts.dsp owners (Mission02, Mission00/M00_*, M01_Barn_Truck_JDG,
  M03_SAM_Site_Logic), and none falls outside the static registry. The other
  `M02_*` strings are conversation names.
- **Presets:** `Warm_Level_Cinematic_Preset_Models` warms 21
  `Create_Real_Object` presets plus 8 script literals
  (`kM02ScriptSpawnPresets`, `a31_vita_runtime.cpp:3341`), and stops if free
  memory would drop below 24 MiB.

## Blockers found / fixed

- No source-level completion blocker was found.
- Fixed a diagnostic gap in the Vita trace for slow cinematic commands:
  - **Problem:** the filter in
    `port/patches/scripts-a35-cinematic-command-timing.patch` matched only
    M13/M01 file names (`X00_`, `MX0_`, `X0`, `X1`, `XG_M01`). A slow command
    in an M02 cinematic (`X2*`) or a shared `XG_*` cinematic (rope evac,
    reinforcement drops) was therefore never logged.
  - **Change:** the filter now also matches `X2` and `XG_`. `XG_` covers the
    old `XG_M01` entry, and the existing `X0` entry already covers `X00_`.
  - **Unchanged:** the line count, the 100 ms threshold and the cap of 48
    reports.
  - **Validation:** the staged file and the `staging/PATCH_INVENTORY.json`
    receipt were updated, and `renegade_patch_inventory.py --check-staging`
    passes (506 patches).
  - **Not run:** the full `stage_sources.sh`, because worktree isolation
    refused the script. The hunk has no context lines, the line count is
    unchanged, and no other patch references these lines.

## Risks (unverified on hardware)

- **Performance:** M02 is the heaviest cinematic mission. Reinforcement drops
  (`X2I_Drop0*/Para03_Area*`, `X2I_GDI_Drop*`) create 147 real objects in
  total during combat. Loading a model outside the warmed set for the first
  time may cause a hitch. The `A4 slow campaign cinematic command` log lines
  will now show where these happen.
- **Sniper zoom:** `X2K_Midtro.txt` (~39 s) runs 21 `sniper_control` zoom
  steps through the original sniper HUD and zoom. Whether the sniper overlay
  draws correctly on the physical Vita is still an open item in KNOWN_GAPS.
  Source trace, input-leak audit and the hand-off fix are in
  `M02_SNIPER_CONTROL.md`.
- **Input during the midtro:** timer 9 requests one second of zone time.
  The host observed control locked during the cinematic freeze. Confirm
  that player input does not leak through on hardware.
- **Textures:** the M02 texture fallback (`l02_ice`) and the DDS format rows
  are still open gap items.
- **Stale tests:** the pinned-hash tests in
  `tools/test_cinematic_filename_diagnostics.py` were already failing before
  this change (stale hashes, and they need upstream).

## Physical test route

1. Start M02 from the campaign. Check that the controller conversation
   `M02_PRIMARY_01_START` plays and objective 201 appears on the HUD.
2. Clear the areas toward the Obelisk and the dam. Watch the drop cinematics,
   and grep the log for `A4 slow campaign cinematic command: file=X2`.
3. Reach zone 400193 (the dam rooftop approach). The midtro should play with
   letterbox, fades and sniper zoom. Afterwards the star should be on the
   rooftop, 201 done, 205 shown, and the keycard granted about 24 s
   after reaching the roof in the host comparison.
4. Fight Mendoza until he runs and is evacuated by the rope cinematic.
5. Enter end zone 400194. Expect Mission_Complete, then score/intermission,
   then the M03 handoff. Pull the runtime log and any `psp2core-*.psp2dmp`.

## Full audit (2026-10-07)

Host-only static audit of the M02 completion path. Nothing was built, linked,
packaged or run in Vita3K or on hardware. Retail input was the read-only copy
`local-builder/retail-host/Data/M02.mix` (sha256 `f098e919…64b3a1`) plus
`always.dat`, `Always2.dat`, `always3.dat` and `always.dbs` (`objects.ddb`
sha256 `98253406…ec94cb`). Detailed receipts stay in the ignored
`build/m02audit/`.

Tools reused: `audit_mission_content_bindings --map M02.mix`,
`audit_mission_conversations --map M02.mix`,
`renegade_cinematic_dependency_scan --mission-inventory` and the
`audit_archive_literal_references` matcher. The checks that pair names with
archive members, timers with receivers, and script commands with null guards
were small one-off scans of the same data.

### 1. Script bindings and parameters

- `m02.ldd` has 685 bindings (684 persisted, plus `M02_Commando_Start`), and
  `objects.ddb` adds 55 definition bindings. They use 30 script names, and
  every name is declared in a Scripts.dsp source, so `unknown_shipped_scripts`
  is empty.
- Parameter counts match the descriptors. Scripts with no parameters carry the
  usual single empty value. `M02_Nod_Soldier` 3/3, `M00_BuildingStateSoundSpeaker`
  14/14, `M00_Play_Sound` 6/6, `M02_GDI_Soldier` 2/2, and every `Area_ID` or
  `Objective_ID` script is 1/1.
- All 30 `Get_*_Parameter("…")` reads in `Mission02.cpp` name a field of the
  script that makes the read.
- The 17 runtime `Attach_Script` calls pass the expected field counts.
- Cinematic `attach_script` lines use 8 script names. `x2i_gdi_drop03_minigunner.txt`
  passes `M02_GDI_Soldier "9"`, which is one of two fields. The missing value
  falls back to `""`, which `atoi` turns into 0, matching the descriptor
  default (`ScriptImpClass::Get_Parameter` bounds-checks the index).
- `DLS_Where_Am_I` is a registered position diagnostic. Its callbacks
  do not grant control, relocate the player or advance an objective.

### 2. Custom events, timers and Find_Object IDs

- **Objective activations.** Every `(id, 0)` sent to the controller is in
  202..221, which keeps `Objective_Radar_Locations[id-202]` (20 entries) in
  bounds. `M02_Destroy_Objective` values in the level are 204, 212, 214–216,
  218–220, 222 and 223, and that script only ever sends `(id, 1)`.
- **Timers.** Every `Start_Timer` id has a matching `Timer_Expired` case, with
  one exception: controller timer 11 (started in case 411) and the completion
  timers with no conversation fall through. They still run the original
  `Stop_All_Conversations`. This is the same as retail.
- **Respawn-controller customs.** Customs 101–116 all have handlers. The
  literal area parameters are all in 0..25.
- **Area 99 defect (fixed below).** The level binds `M02_Nod_Soldier "99,0,2"`
  to 401002 and 401003. These two soldiers send custom 103 when their timer
  fires and custom 101 when they self-destruct, both with area 99.
  `M02_Stationary_Vehicle 99` (400985) sends no area custom.
- **Find_Object IDs.** 256 of the 281 literal `Find_Object` IDs are serialized
  level objects. The 25 misses (400288, 400348, 400412, 400414, 400452,
  400500, 400504, 400507–400509, 401025, 401048, 401055, 401059, 401061,
  401128 and 401146) are all wake-up `Send_Custom_Event(obj, Find_Object(id), 0, 0)`
  calls. `Send_Custom_Event` returns early on a NULL target
  (`SCRIPT_PTR_CHECK(to)`), so these lookups are no-ops, the same as on retail
  PC.
- **Critical-path objects** are all present:
  - 1111112 (both controllers), zones 301601, 400193 and 400194, and SAM
    sites 1100085/94/120/130 (`M03_SAM_Site_Logic` and
    `M02_Destroy_Objective`) each own their scripts;
  - 1111116, 474463, 400510, 401028 and 401036 are serialized level objects.

### 3. Content resolution

These names resolve against the mounted archives:

- all 21 `create_real_object` presets;
- the 15 Mission02 source presets (`Invisible_Object`, `Nod_Jet`,
  `Nod_FlameThrower_3Boss`, `GDI_Transport_Helicopter`, the vehicles and the
  `POW_*` powerups);
- all 43 cinematic `.txt` names in the source, with `X2I_GDI_Drop_HummVee.txt`
  coming from `always.dat`;
- the `POG_*.tga` objective icons, as `.dds`;
- `H_A_J27C` and the other source animations;
- the 15 `play_audio` names.

Conversations: 64 source leads. `M02_HIDDEN_02_FINISH` (`Mission02.cpp:3244`,
silo-pair bonus) is missing from the retail conversation DB. In that case
`Create_Conversation` returns -1, and Join and Start look it up and find
nothing, so nothing plays. Retail PC behaves the same way.

These cinematic dependencies are missing from every mounted archive, and all
of the misses are identical to retail PC:

- `XG_HD_Transport.w3d` (animation `v_GDI_trnspt.XG_HD_Transport`) is used by
  `x2i_gdi_drop_mediumtank.txt`, which `Mission02.cpp` reaches. The literal
  appears only in `.txt` files, so the transport plays no animation for that
  command.
- The `x2c_mammothdlv.txt` set (`X2C_*` models and animations, plus the
  `v_gdi_mammoth` preset/model), `xg_democam.txt` and
  `x2i_gdi_drop_mammoth.txt` are not referenced by M02 scripts or level
  bindings. Those cinematics are dead content.

### 4. Crash-prone code on the M02 path

- `Mission02.cpp` contains no raw `->` dereference, division, `sprintf` or
  fixed character buffer. Every created object is null-checked before
  `Attach_Script`.
- Every `Commands->` function that `Mission02.cpp` calls guards its object
  pointer with `SCRIPT_PTR_CHECK` or an explicit test, except
  `Has_Key(STAR, 6)` (zone 301601, `:556`). `STAR` is NULL only when there is
  no human soldier. Script zones default to `CheckStarsOnly`, so the enterer
  is the star itself. This is a lead only and was not patched.
- A missing `WaypathID` (Sakura 400397, the apaches and the jet 403389) is
  safe because `PathClass::Initialize` handles a NULL waypath.
- **Defect, fixed.** `M02_Respawn_Controller::Custom` (`Mission02.cpp:3136`)
  indexed its 26-entry arrays with area 99. `area_unit_count[99]` lands in the
  high byte of `area_officer[11]` inside the same script object, so this was
  an out-of-bounds write that stayed inside the object. It does not crash. It
  changes area 11's officer ID for a short time, which can skip area 11
  respawn checks. Fix: `scripts-a36-m02-respawn-area-bounds.patch` ignores
  area-indexed customs (101–109, 114) whose area is outside
  `[0, M02_AREACOUNT)`.
- **Original behaviour, kept.**
  - `M02_Mendoza::Timer_Expired` creates one extra `MX2DSGN_DSGN0019` active
    conversation every 7 s that is never started, so a small number of them
    pile up until the boss leaves.
  - Zone 400193 has no `was_entered` latch. Timer 9 destroys the zone 1 s
    after entry, and star control is already disabled by then.

### 5. Objective chain

The chain is the same as in the section above. Zone 400193 starts the midtro
and timer 9. Timer 9 completes 201, activates 205 and creates Mendoza. Zone
400194 sends `205` accomplished and calls `Mission_Complete(true)` once.
Neither new patch is on this path: the area guard returns only for
out-of-range area customs, and the chain's 104/105 customs use area 21.

### 6. Port patches touching M02

- `scripts-a36-m02-objective-controller-speech-save.patch`: save id 4 is
  unique within the controller. Correct.
- `combat-a47-ccamera-cinematic-sniper-handoff.patch`: the early return for a
  host-owned camera comes after the cinematic sniper-zoom step and the sniper
  block. Dropping the host clears `CinematicSnipingEnabled` and restores the
  saved zoom. This is correct when read against the staged
  `CCameraClass::Handle_Input`.
- `scripts-a35-cinematic-command-timing.patch`: the X2/XG filter is present,
  as recorded above.
- `kM02ScriptSpawnPresets` (`a31_vita_runtime.cpp:3388`): all 8 names are
  retail definitions.

### Validation and deferred items

**Validation:**
- `bash tools/stage_sources.sh` exits 0 with the new patch (526 ordered
  patches, zero fuzz). Only `staging/scripts/Mission02.cpp` and
  `PATCH_INVENTORY.json` changed.
- `renegade_patch_inventory.py --check-staging` passes.
- `arm-vita-eabi-g++ -fsyntax-only` on the staged `Mission02.cpp` (compdb flags
  plus the frame-profile, LAN and MSAA defines) passes with no Mission02
  diagnostics.

**Deferred:**
- Live waypath-ID presence. It is not a crash risk.
- Whether zone 301601 has `CheckStarsOnly` set.
- All physical gates in the test route above.

## Soft-lock hunt (2026-10-07)

Host-only source and retail-data review of `staging/scripts/Mission02.cpp` and
the M02 cinematics. Nothing was built, staged, packaged or run. Retail input
was the read-only Vita3K copy (`M02.mix` sha256 `f098e919…`, `always.dbs`
sha256 `4ba605de…`). The parsers were small one-off scratch scans built on
`tools/audit_m13_level_owners.py` and `tools/audit_deep_saved_content.py`.

**Verdict:** no reachable completion blocker that needs mission-specific code.
No patch was added and staging is unchanged. M02's only `Mission_Complete(true)`
is the end zone 400194 (`:856-871`), and `CombatManager::Mission_Complete`
(combat.cpp:1094) does not check objective states. Pending or stuck
secondaries, and even a pending primary 203, cannot stop the mission ending.

### Critical path as it appears in level data

| Step | Evidence | Fallback / robustness |
|---|---|---|
| Key 6 (bay door) | Only `M02_Dam_MCT::Damaged` (`:4084`) on 1111116 (`Nod MasterControlTerminal`) grants it. The only lock-6 door is `NORADOOR` at (1119.3, 906.6, 33.2) in `m02.lsd`. | `DamageableGameObj::Apply_Damage` (damageablegameobj.cpp:322-334) calls `Damaged` before the death check, so `Set_Health(0.1)` keeps the MCT alive. Any damager counts, there is no `killer==STAR` filter, and the `destroyed` latch and `KeyRing` (soldier.cpp:649) are both saved. |
| Bay-door warning 301601 | (1116.6, 906.9, 36.0), def 519 `Script_Zone_Star`, `CheckStarsOnly=1` | Player-only, so the deferred question in the Full audit is now answered. It only plays `M02_BAY_DOOR_WARNING` and removes itself when the key is missing. The door's lock code is the real gate. `Has_Key` is null-safe (scriptcommands.cpp:2449). |
| Midtro 400193 | (1198.5, 563.4, 32.4), stars-only | Timer 9 is saved on the zone. The delayed custom 1000/1002 is held on the receiver as a `GameObjCustomTimerClass` with a `GameObjReference` sender (scriptablegameobj.cpp:229-262, 694). Both are saved, and both survive the zone's self-destruction at timer 9. |
| Key 1 (HoN doors) | Lock-1 doors include two `DR_1` at (1192.6, 555.9, 23.1) and (1192.7, 569.5, 23.1), plus `HND_FRNT_DOOR2` at (1214.1, 562.5, 25.6). The player can collect rooftop pickup 300399 or receive `Give_PowerUp(STAR, "Level_01_Keycard")` (`:195-198`) 25 s after entering 400193. | The `Nod_Soldier` grant (`:3434`) is AI-only. The timer is saved, as described in the previous row. `Level_01_Keycard` has `AlwaysAllowGrant=1`. |
| End 400194 | (1162.5, 514.6, 19.7), stars-only, cargo plane | The `was_entered` flag is saved. Mendoza and his rope evac are not prerequisites. |

### Pattern results

- **(a) Conversation-end completion.** Not applicable. `Mission02.cpp` has no
  `Monitor_Conversation`, and no conversation-driven `Action_Complete`
  completes an objective. The only `Action_Complete` handlers are Mendoza's
  goto (`:5124`), the jet and helicopter despawns, and the GDI soldier
  "cover" line (`:4409`). `m02.ldd` defines 39 key conversations (all
  priority 30, interruptable). Those include `M02_PRIMARY_01/04_START`, most
  `SECONDARY_*_START/FINISH`, `M02_BAY_DOOR_WARNING`, `M02_EVAG_SECURE_WARNING`
  and `MX2DSGN_DSGN0001/0004/0009/0010/0011`. Pre-emption by these key
  conversations only cuts speech short.
- **(b) Completion before activation.** This is reachable and identical to
  retail, but it does not block completion. The controller's `(id, 1)` case
  (`:118-123`) and the convoy count (`:130-142`) call `Set_Objective_Status`
  on an id that may not have been added yet. That call does nothing, and a
  later `(id, 0)` adds the objective as pending, where it stays.
  - Primary 203 (Dam MCT), secondaries 202 and 217, and convoy secondary 213
    are added only by zone 400269 at (775.6, 908.9) or zone 400188 at
    (597.7, 484.1).
  - If the player destroys the target before crossing that zone, the
    objective stays pending on the HUD and on the end screen.
  - Key 6 is still granted, so the run does not soft-lock.
  - Not patched: a fix would only change HUD and score presentation, not
    completion.
- **(c) N-of-M counters.** None of them is on the completion path. Each count
  is listed below with the event that sends it. None of them filters on the
  killer.

  | Counter | Sent from |
  |---|---|
  | Convoy, 3 trucks (400202-400204), custom 900/3 | `Killed` (`:4187`) |
  | Bridge SAMs 215/216, custom 115 | Vehicle drop only (`:3231`) |
  | Hidden silos 222, custom 116 | `Killed` |
  | Rocket and minigunner reinforcement `count_dead*` | Spawns only |
  | Area unit counts 101/103 | Spawns only. The area-99 fix is already in `scripts-a36-m02-respawn-area-bounds.patch`. |

  A truck removed without `Killed` would leave 213 pending. No script
  destroys 400202-400204.
- **(d) One-shot triggers.**
  - 301601 is player-only and advisory, as covered in the table above.
  - 400193 has no latch. Re-entry within the 1 s before timer 9 would need
    the star to leave and re-enter the 1.5 × 2.3 × 1.3 m box while control is
    disabled. That would start a second midtro and grant a second keycard,
    which is harmless. The second timer 9 dies with the zone, and the first
    timer re-enables control. This is retail-identical and not patched.
  - 400194 latches once and is saved.
- **(e) Required actors.** None on the path.
  - Mendoza is invulnerable (`Set_Health(start_health)`) and optional.
  - The engineers 400199 and 400200 only repair the Power Plant and Obelisk.
  - The delayed grant can provide key 1 if the player misses the placed
    rooftop pickup. No escort or vehicle is required for that grant.
- **(f) Save/load and death.**
  - Every critical-path latch is a registered variable: `was_entered`,
    `mendoza_id`, `destroyed`, `convoy_trucks` and `count_dead*`.
  - Zone timers, the receiver-held delayed custom, the zone `InsideList` and
    the star's `KeyRing` are all saved by the engine.
  - M02 has no `Mission_Failed`. Death uses the normal reload or restart, and
    either one restores a consistent state.
  - The dev365 comparison above covers camera persistence during the
    midtro. `Control_Camera -1` arrives at frame 1170. See also
    [Sniper control](M02_SNIPER_CONTROL.md).

### Deferred

- **Pending objectives at mission end (b).** This is cosmetic and identical to
  retail PC. If it is wanted, a presentation-only fix would latch early
  completions in the controller and re-apply them when the objective is
  activated.
- **Map route reachability.** It is not known whether 400193 or 400194 can be
  reached without `NORADOOR` or the lock-1 doors. That needs geometry and
  navigation, and only a physical route can show it.
- **Physical gates.** All physical gates in the test route above are still
  open.

## Follow-up fixes (2026-10-07)

Evidence class: static source review, retail metadata (Vita3K retail copy,
read-only: `m02.ldd` conversation records), deterministic staging
(`bash tools/stage_sources.sh` rc 0, zero fuzz, 572 ordered patches, inventory
`bb6441b9…21d5`), `tools/audit_script_save_state_gaps.py` and
`arm-vita-eabi-g++ -fsyntax-only` of the patched `Mission02.cpp` (rc 0, no
Mission02 diagnostics). No build, no Vita3K, no hardware. Line numbers refer to
`staging/scripts/Mission02.cpp` after this change (SHA-256 `27eb945f…6293`).

Patch: `port/patches/scripts-a38-m02-followup-midtro-mendoza-repair-latch.patch`.
It is registered after `scripts-a36-m02-respawn-area-bounds.patch`, which was
the last M02 patch.

### Fixed

1. **Midtro zone 400193 had no latch (:841-852).** Entering the zone again
   during the 1 s before timer 9 destroys it started a second
   `X2K_Midtro.txt` controller. It also queued a second delayed 1000/1002
   keycard custom and a second timer 9, which died with the zone. The case
   now returns early when `was_entered` is set. The flag is set only after
   the `Invisible_Object` is created. If creation fails, a re-entry retries,
   as before. `was_entered` is already saved (ID 3), and the 400193 instance
   used it for nothing else.
2. **Mendoza's extra conversations (:5181).** `M02_Mendoza::Timer_Expired`
   began every 7 s tick with
   `int id = Create_Conversation("MX2DSGN_DSGN0019", …)`. The `switch` then
   overwrote `id`, so that conversation was never joined or started.
   - `Create_New_Conversation` adds every conversation to
     `ActiveConversationList` (`staging/combat/conversationmgr.cpp:1289`).
   - A conversation that never starts stays in `STATE_INITIALIZING` until
     `InitializingTimeLeft` runs out. That timer starts at 60000 s
     (`activeconversation.cpp:104`, `:462`).
   - So the extras did not go away when Mendoza left, as earlier sections
     said. They stayed in the active list and in saves until the level ended.
   - The growth was about 514 per hour for as long as he fought (he is
     invulnerable and optional).
   - No conversation slots leaked: the list is a dynamic vector.
   - The only consumer of the active count is the innate-chatter check
     (`soldierobserver.cpp:949`), and it is compiled out because
     `ENABLE_INNATE_CONVERSATIONS` is undefined.
   - `MX2DSGN_DSGN0019` is non-key (1 remark), so the extras never cut off
     other speech.

   Fix: `id` starts at -1. Every `counter` value assigns `id`, and the
   removed conversation was never audible, so the taunts that play are
   unchanged.
3. **Unsaved repair-announcement latches.** `M02_Obelisk` and `M02_Power_Plant`
   had no `REGISTER_VARIABLES`, so `info_given` was indeterminate after a
   load. The one-time EVA repair line, together with its
   `Stop_All_Conversations`, could then replay or never play. Both now save
   `info_given` as ID 1 (:3911, :3994). `audit_script_save_state_gaps` now
   reports `gap_vars=0` for Mission02; it was 2.

### Completion before activation (203/202/217/213): not patched here

This is left to the ObjectiveManager early-status memory that is being added
in `objectives.cpp`. Mission02 changes would only duplicate it. The M02 path
that fix needs to cover:
- The controller's `(id, 1)` case (:118-123) calls `Set_Objective_Status`
  before the objective exists.
- The convoy count (:130-142) calls `Set_Objective_Status(213, ACCOMPLISHED)`
  directly.
- Zone 400269/400188 later send `(id, 0)`, which reaches `Add_An_Objective`.
  That function calls `Add_Objective(PENDING)`, then
  `Set_Objective_Radar_Blip` and `Set_Objective_HUD_Info_Position`.

Applying a remembered status inside `Add_Objective` is enough for M02, because
the radar (`radar.cpp:614`) and the HUD POG list (`objectives.cpp:723-730`)
show only pending objectives. One caveat for that fix:
`Get_Num_HUD_Objectives` assumes the pending objectives come first, and
`Add_Objective` does not call `Sort_Objectives`. The fix should therefore sort
after it applies a remembered status. The `(id, 1)` FINISH conversation timer
(id+200) still plays, unchanged.

### Deferred

- Saves made before this change keep the old behaviour: no latch is set for
  a pre-existing 400193 entry, and the extra Mendoza conversations already in
  the save remain until the level ends.
- Physical check:
  - Enter 400193 and step back out and in during the first second. Exactly
    one midtro should play, and the keycard should be granted once.
  - Fight Mendoza for several minutes, quicksave, and confirm the save loads.
  - Damage the Obelisk and the Power Plant after a load. The repair line
    should play at most once.

# First-mission alpha state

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

## December 28, 2026

[Dev500](DEV500_ENGINE_AND_CAMPAIGN.md) pages mesh and settings data on demand, shares audio buffers, speeds up grid and weather queries, and fixes EVA map bounds and shared M07 radar markers. The 33 ms assisted host route from M03 cleared eight missions before Sydney died in M11. A run from M07 cleared the finale. This is an internal alpha. Physical performance and unassisted progression remain open.

[Dev498](DEV498_CAMPAIGN_ESCORT.md) fixes a stalled prisoner in M04, keycard guidance in M03 and misdirected objective markers in M05. It also restores the engine’s movement status for escort scripts. One assisted host run cleared M03 through M11 at a 33 ms step. At 16 ms Sydney died in M06. Normal play and device performance remain unverified.

[Dev497](DEV497_CAMPAIGN_OBJECTIVES.md) fixes the M06 courtyard marker and completion status, six M10 secondary objectives and the M11 rescue marker. Separate assisted host checks covered M03–M11. All nine checks passed at a 16 ms simulation step. At 33 ms the player died in M05 twice before the first contact. M03 covered travel only. The ARM package passed local checks. Physical testing remains paused.

[Dev495](PERFORMANCE_HYPOTHESIS_LEDGER.md#dev495-renderer) removes redundant texture state changes and checks one box corner per camera plane when deciding whether to draw a mesh. Host comparisons matched the original decisions across 209,260 cases. The ARM build passed packaging. Hardware testing is paused.

[Dev494](DEV494_DAM_WALK.md) is the most recent player build tested on hardware. On PSTV, the M02 dam walk averaged 26.57 FPS, up from 25.52 on dev491. Only three of 21 full seconds reached 30 FPS. In three separate launches from a later checkpoint, the game finished M02 and autosaved on the M03 beach. The player died twice after movement input ended. The third run exited cleanly after walking.

[Dev493](DEV493_WEATHER_PARTICLES.md) reduced the time spent updating and drawing snow from 7.27 to 6.01 ms per frame at the M02 dam. With a fixed camera on PSTV, the game averaged 23.68 FPS before and 24.30 FPS after the change across two runs per build. All 1,920 timed frames exceeded the 33.33 ms budget for 30 FPS.

[Dev491](DEV491_ANALOG_CONTROLS.md) corrected analog movement. On PSTV, gentle left and right input now moves the player in M02. Equal forward and right input produced a 45.25° diagonal, up from 12.36°. After 16 light camera nudges, the next walk changed direction by 1.27°. Handheld and vehicle checks remain open.

[Dev490](DEV490_SOUND_LOADING.md) prepares sounds in order of first use after startup sounds. The PSTV reached M03 from an M02 checkpoint and saved on the beach. Through M03 frame 600, the loader recorded 18 late requests, down from 26. The short walk averaged 30.9 fps versus 32.8 on dev489. Timing varied between runs. Public downloads are unchanged.

[Dev489](DEV489_PLAYER_BUILD.md) used timed controller input on PSTV to take the player from an M02 checkpoint through the score screen and full briefing into M03. The game saved on the beach, accepted movement and quit cleanly. [Dev488](DEV488_MOVIE_FRAMING.md) added a **Square** toggle between full screen and the original 4:3 movie picture. The setting lasts until exit.

[Dev487](DEV487_COMBAT_CAMERA.md) · PSTV captures in M02 and M03 show more scenery at the sides with the same vertical framing. Check handheld framing, close walls, camera motion and visibility at the new edges.

[Dev486](DEV486_LEVEL_HELP.md) clears the previous mission’s help text when the next level loads. The M03 beach on PSTV was clear of M02’s completion message.

[Dev485](DEV485_MOVIE_PLAYBACK.md) continued from M02 through the score screen and full briefing into M03 on PSTV. The previous mission’s completion text remained visible on the beach. The handheld check remains open.

[Dev484](DEV484_OBJECTIVE_HUD.md) keeps the M02 objective icons inside the screen. On PSTV, 11 taps of Select cycled through the markers and back to the first. The PSTV showed the wall for 0.98 seconds before the rooftop appeared.

[Dev481](DEV481_CINEMATIC_LOADING.md) is a diagnostic build. The PSTV resolved 77 of 91 M02 animation requests. The restored scientist scene showed a wall before the rooftop objective appeared.

[Dev480](DEV480_CAMERA_NORMALS.md) is a checkpoint build. At the M02 dam, PSTV fallback drawing fell from 3.498 to 3.341 ms per frame. Mean time inside the game loop rose from 41.90 to 42.22 ms. The 30 FPS target remains open.

[Dev479](DEV479_BATCH_COLORS.md) is a diagnostic build. At the M02 dam on PSTV, timed work averaged 41.90 ms with the default colour cache and 42.21 ms when mixed batches bypassed it. Keep the player default.

[Dev478](DEV478_PROFILE_DELETION.md) was the previous internal player build. PSTV loaded the surviving custom profile and moved in M02 with a secondary-only forward binding.
[Dev477](DEV477_CONTROL_RECOVERY.md) recovered from a missing custom profile and retained the list after Quit.
[Dev475](DEV475_CONTROL_PROFILES.md) kept selection after deleting an earlier profile on the host.
[Dev476](DEV476_INDEXED_RENDER.md) compared rendering on PSTV. The default stays at 07.

[Dev473](DEV473_SAVE_ORDER.md) protects progress saved over a quicksave
slot while an older quicksave finishes.

[Dev472](DEV472_LOAD_GAME.md) checked the mission before leaving a
session. PSTV verified a successful retry after death in M03.

[Dev469](DEV469_SAVE_RECOVERY_AND_M02.md) protects
interrupted saves and removes a periodic diagnostic scan from play.

[Dev468](DEV468_MANUAL_QUICKSAVE.md) sends the next quicksave to the other
slot after a successful manual overwrite of quicksave A or B.

[Dev467](DEV467_EVA_OBJECTIVES.md) fixed the Objectives shortcut.
It follows the HUD marker and focuses the list. Map markers resolve
the current target position when opened.

[Dev466](DEV466_QUICKSAVE_FEEDBACK.md) sends quicksave results to the
campaign window and leaves the current mission hint in place.

[Dev465](DEV465_NATIVE_DISPLAY.md) fixed the native console layout.
The original text display ran on PSTV. Restart reloaded M03 and EVA
listed two objectives after the introduction. A pending level-entry
save can no longer follow the player into the restarted mission.

[Dev464](DEV464_AUTOSAVE_WARNING.md) uses the original campaign message window for autosave failures.
[Dev463](DEV463_SAVE_RECOVERY.md) protects
a prior save that survived alongside a damaged or incomplete replacement.
[Dev462](DEV462_NATIVE_AUTOSAVE.md) lets the card finish an autosave
while play continues. PSTV loaded its M03 autosave in a new process.

A selected host checkpoint reached M05. Three fresh attempts ended
in M02. Handheld acceptance, the M03 comparison with a stock PC,
ordinary campaign play and retail content coverage remain open.

[Dev460](DEV460_ZONE_AND_RANK_RETRY.md) introduced the retry question.
PSTV retried a failed rank write and kept M02 rank 2 and M13 rank 3 after a cold launch. Four new host profiles reached M02 without assistance. All stopped there.

[Dev460 results](DEV460_ZONE_AND_RANK_RETRY.md) separate the saved starts from the fresh campaigns.

### Previous results

[Dev459](DEV459_PROFILE_RECOVERY.md) protected interrupted profiles.
PSTV retained M02 rank 2 and M13 rank 3 after removing the temporary starting save and restarting the game. Four new unassisted host runs reached M02. None finished it.

[Dev458](DEV458_SAVE_IDENTITY.md) loaded M07 from slot 03 after the player died in M03 from slot 02 on PSTV.
The host verified M02 rank 3 after the starting save changed during play.

[Dev457](DEV457_RESTART.md) covered Restart after M03 death. The [dev456 tests](DEV456_LOAD_REQUEST.md)
confirmed the separate Load Game path after M07 failure. Four fresh
host campaigns reached M02. Two reached 405117. None finished M02. Three standalone M03 saves
still failed the inventory comparison at all three reload speeds.
Handheld recovery and a continuous campaign remain open.

[Dev454](DEV454_DEATH_RECOVERY.md) verified quicksave refusal during
death on PSTV. [Dev453](DEV453_RECOVERY.md) saved and reloaded
a living player at 45 health.

On dev452, [all 12 host maps](DEV452_SAVE_VALIDATION.md)
recovered interrupted saves with pending script events.
PSTV saved M03 to slot 02, preserved slot 01 and reloaded slot 02.

Dev451 protects occupied
[save slots](DEV451_SAVE_MENU.md). PSTV created and cold-loaded a manual M02 save with both keys and all 23 objectives.
The [M03 tests](campaign/M03_READINESS.md) reached goal 20 twice
from a late M02 save. A continuous campaign remains open.

Dev450 restores missing slots
before Load Game lists them. [All 12 host maps](DEV450_SAVE_RECOVERY.md)
passed the interrupted replacement test. Fresh unassisted profiles
stopped in [M01 or M02](campaign/M01_READINESS.md).

Dev449 fixed host reloads of saved Vita paths. On dev448, a late [M02 checkpoint](campaign/M02_READINESS.md)
on PSTV led to rank 2, natural M03 briefing completion, player control
and an autosave. The host separately reached M03 from a dam quicksave.
Fresh campaign completion and handheld confirmation remain open.

On dev447, PSTV preserved the new
[M02 quicksave](DEV447_QUICKSAVE_ROTATION.md) across a failed settings
update and restart. Three unassisted host campaigns completed M13
and M01, then exhausted retries in M02. A separate [PSTV test](campaign/M02_READINESS.md)
confirmed the original Triangle exit and subsequent movement on foot.

On dev446, PSTV opened both EVA tabs
after [M01 objective 106](campaign/M01_READINESS.md) appeared and
returned to play twice. The first finger now owns a touch drag through
release. That fix awaits handheld confirmation. Vita3K verified the
installed executable without launch. Two unassisted host profiles
cleared M13 and M01 with retries but stopped in M02.

On dev445, Vita3K verified the installation
without launch. PSTV loaded an [M08 checkpoint](campaign/M08_READINESS.md)
that dev444 rejected. The pilot now checks both M02 keys and retries
boarding a lift after a same-floor exit. PSTV also completed the
[M11 ending](campaign/M11_READINESS.md) from an assisted late save and
retained the rank and movie unlock after Quit. Long moving restarts on the
handheld and a continuous unaided campaign remain open.
Dev443 fixed ladder coordination bounds and retained reload evidence
after the ordinary log cap. Four fresh host pilot runs and four archived
M00 checkpoints completed unassisted. The 50 ms repeat was a pilot detour.
PSTV recovered checkpoint 4 and activated the last objective. Physical
ladder movement, presentation and full completion remain open. See the
[integration review](campaign/CLAUDE_INTEGRATION_REVIEW.md) and
[campaign criteria](campaign/BETA_READINESS.md). Public builds are unchanged.

## December 27, 2026

Dev419 remains the main download and [dev433](../docs/releases/A3.5-dev433.md)
the prerelease. Internal dev434 restored an M02 save on handheld and a
late M13 save on PSTV. PSTV continued into M01 and restored its new
autosave on a fresh launch. Both devices passed a separate menu Quit check.
Dev435 remains installed in Vita3K without launch. The M00 host submission
order discrepancy is resolved. Next verify the M02 scientists through
the M03 handoff on a player build.
See [Beta readiness](campaign/BETA_READINESS.md) for the scope of those
checks and the remaining M08 restart and campaign work.

## Dev332 multiplayer work · 2026-12-18

Dev330 reached Practice on a physical Vita. The browser populated 26
Renegade rows. An online game join has not been verified on hardware.
See [multiplayer evidence](MULTIPLAYER_COMPATIBILITY.md) for the separate
host and device results. The [normal full campaign run](PORT_STATUS.md)
remains outstanding.

## Dev319 host diagnostics · 2026-12-18

Renegade Vita v3.5 [████████░░] 8/10 current evidence gates complete

M08 passed uninterrupted, midtro-reload and live-boss-reload routes under
sanitizers, including its authored M09 handoff. This is host evidence only.
Dev318 remains the latest ARM/Vita3K package, dev306 the physical baseline,
and M08 physical rendering, timing and controls remain unverified.

## Dev318 · 2026-12-18

Renegade Vita v3.5 [████████░░] 8/10 current evidence gates complete

M07 now has fresh sanitizer evidence for uninterrupted completion and two
save/reload windows, including the authored M08 handoff. A host-only UTF-16
libc-width over-read found during countdown reload is fixed with explicit
two-byte boundary helpers. Dev318 passed all 697 ARM steps and Vita3K
install/hash verification without launch. Dev306 remains the last physical
baseline. Physical M07 visuals, timing and controls remain unverified.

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

## Dev308 host comparison

Three [M03 moving reloads](campaign/M03_READINESS.md) reached both briefing
objectives alive at 16 ms. Static runs recorded minigunner kills. Two offline
Practice rotations in each direction between Skirmish00 and City displayed
valid results controls in the host harness and closed the dialog at restart.
The existing Practice changes remain local. Logs in build/dev308-ci.
Next trace the M03 gunboat and beachhead events. Dev306 remains installed.

## Dev307 host investigation

[M03 briefing](campaign/M03_READINESS.md) resumed from all three dialogue
positions on host. The unattended 16 ms comparison lost the player at the
last transition. Next compare a surviving 16 ms route. Dev306 remains the
installed physical build. No new native build or device action.

## Dev306 · 2026-12-18

Renegade Vita v3.5 [███████░░░] 7/10 content evidence gates complete

[Physical navigator test](DEV305_NAVIGATOR.md) passed M02 QuickSave B to
M03 replay and back via title-local Start. All three save hashes matched.
Dev306 remains installed and stopped. Canonical build and Vita3K readback
passed. Next verify normal M03 objective progression separately from replay.
The remote input flag must be enabled before a new diagnostic launch.

## Dev304 remote navigation checkpoint, 2026-12-18

Development-only live mission/save navigation is implemented through orderly
teardown and original replay/load owners. Focused, ARM, package, identity and
Vita3K install/readback gates pass; physical input/load behavior is unverified.
Canonical host completion is blocked by the reproduced traced LeakSanitizer
runner and missing host curl headers. Exact next action after authorization:
deploy the hash-matched dev304 diagnostic candidate, queue a later mission and
an existing save with `tools/vita_debug_navigator.py --execute`, then retain
the runtime log and verify all saves remain unchanged.

## Desktop checkpoint, 2026-12-16

Dev248 links the original subtitle owners. Authenticated PS Vita VDB
preflight passed. A3.1.4 remains the accepted physical M00 baseline.
Content review blocks play testing. The M01 exit-zone factories and
conditional controller forwarding are present. The three named escort
handlers lack a named HON exit branch. Check independent retail evidence. The
three unresolved attachments remain open in campaign/M01_READINESS.md.

## Current diagnostics work — 2026-10-03

The deeper voice audit traces global findings into 8,111 preset options and
separate serialized dialogue records. Tutorial/M13 findings are DIE tables;
M01 has an idle-to-search record106050 with an original observer caller.
Weights, zero IDs, partial dependency scope and sentinels remain metadata,
not proof of gameplay or playback. 220 source/Python checks pass; build/launch
hold and 0/10 native gates remain. See [voice routes](MISSION_VOICE_ROUTE_COVERAGE.md).

The event/callback sweep adds source caller and parameter provenance for
1,140 custom-event sites across Tutorial/M13/M01, including unbound mission
scripts and actual header links. Five parser contexts and four prior slot
leads remain open; original synchronous callbacks and corpse/voice rules are
retained. Definition/map/control hashes checked; 191 focused tests pass.
No build or launch. See [event routes](CINEMATIC_EVENT_ROUTES.md).

The full-overview review records every supplied section and source-owner group,
retaining count discrepancies and unverified runtime/media recommendations.
POSIX acquire polling, final completion publication and selected texture-worker
cancellation are corrected in source, uncompiled. 170 focused checks pass;
native gates remain 0/10. See [review](MISSION_RESEARCH_REVIEW.md).

The cinematic continuation traces 166 candidates in original stored time
order, corrects custom-event inventory roles and retains slot/lifetime leads
without runtime claims. The M13 bark follows immediate Created damage; two
M01 finale audio layouts need source/data comparison. 117 Python/source checks
pass. Build/launch hold remains. See [slot lifetimes](CINEMATIC_SLOT_LIFETIMES.md).

The direct-text continuation restores eleven missing English M13/M01 hints
in the existing adapter, uncompiled. Text IDs and original DDS image candidates
resolve; variable/array/cinematic parameter discovery now retains six absent
M13 dialogue candidates. 93 Python/source checks pass, while the expanded
compiled hint test is unrun. No native gate closed. See
[text and prompt coverage](MISSION_TEXT_AND_PROMPT_COVERAGE.md).

The conversation continuation found a missing process-level CONV10.CDB load,
now restored through original owners in native and interactive host source,
uncompiled. The metadata tool covers 3,606 global conversations and 65/570/89
level records; authored level text/voice links resolve in both strings.tdb
candidates. Global sound references, three literal-name leads and computed/
helper routes remain open. 74 Python/source checks pass; no build, launch or
new mission gate. See [conversation coverage](MISSION_CONVERSATION_COVERAGE.md).

The read-only Tutorial/M13/M01 binding audit now retains actual script
parameters and spawner IDs, follows cinematic script attachments and preserves
unlocated ID leads even outside discovered bindings. M13 uses an M08 helper;
M01's missing ConYard text reference is tied to an authored zone. Unlocated
definition fields are conditional shell/muzzle effects and sound-twiddler
alternatives. 55 Python/source checks pass; all reference and native mission
gates remain incomplete. See [binding audit](AUTHORED_MISSION_BINDINGS.md).

The supplied campaign map was reconciled with upstream mission sources and
both native/host CMake graphs. This exposed seven omitted mission translation
units, now included through the original Scripts.dsp-derived static source
list (44 code units; DLLmain replaced by the static provider). Static audit
and focused tests pass, but the changed source set has not been compiled or
linked. See [campaign reconciliation](CAMPAIGN_SOURCE_MAP_RECONCILIATION.md).

The current source branch has a candidate-bound runtime gap analyzer and a
read-only PSTV VDB1 collector for the Renegade runtime log and four flight
sidecars. The connected model was PSTV; installed Dev197 SELF hash matches the
expected package identity. All pulled files match the remote hashes. The live
M01 sidecar session contains six frames and the original opening conversation.
The persistent log contains an M13 completion marker at frame 249, but it is a
multi-session file and is intentionally not merged into the separate 15-frame
M13 save-reload sidecar bundle. No mission-completion, renderer, or performance
acceptance is claimed from these findings.

Next source action: classify original callback lifetimes and conditional
presentation effects, then prepare semantic milestones at the actual M13/M01
trigger and objective owners with candidate/archive/session identity. The
existing build/launch hold remains active; bounded runtime collection belongs
to a later authorized test, not the current automatic action. Focused tests:
`tools.test_analyze_runtime_gaps`, `tools.test_collect_pstv_runtime_log`, and
`tools.test_validate_campaign_flight_bundle`.

Current release-support issue (2026-09-21): the published Dev134 demo setup
omitted loose `Data/stylemgr.ini` and `Data/WWAudio.ini`, both required by the
startup retail probes, and truncated the verified Steam `always.dat` SHA-256 by
one final `a`. The corrected public guide and ten-file manifest were published
together as `TheGh0stShip/Renegade-Vita-Demo` commit `72238b9` and read back.
The Reddit user's fast exit remains a probable missing-file failure, pending
their `a35-dev134-runtime.log` and
`a35-dev134-startup-precache.txt`. No new physical acceptance or source change.
The corrected manifest passes `sha256sum -c` for all ten local Steam files.
Next automatic action: collect the user's Dev134 startup log for diagnosis.

Current: Dev134 canonical/package/matching Vita3K visual milestone PASS.
Resume and native clean exit observed; all 14 saves intact, inputs released.
Physical Vita identity/backup and title-scoped deployment/readback PASS at
10.0.0.202:1337. User asked to launch existing dev79 bubble; command1338 refuses.
Next automatic action: bounded physical Dev134 log collection and assessment.
Native performance/full demo remain unaccepted. No emulator or build running.
See DEV134_PHYSICAL_MILESTONE.md; earlier current entries below are historical.

Current: Dev134 production character-RGB shortcut passes output/transparency
comparisons and sanitizers; canonical host/ARM/package closure is active. Dev133
controller Load Delete traversal is now visibly verified with all saves intact.
Vehicle/Building pages are empty in the unchanged refinery checkpoint; populated
checks, native performance and full demo remain open. See DEV134_SKIN_RGB_WORK.md.
Physical testing held. Earlier current entries are historical.

Current: Dev133 incremental ARM/package closure passes 152 checks. Matching
Vita3K evidence passes four full original reloads, reopened Load, native named
save, Load Delete No/Yes, SELECT input and its Help label, and clean Exit. All
14 existing saves remain unchanged. Original host baseline fails factory
re-entry; normal and UBSan correction pass. Follow-up host focus regression is
active; naturally populated Vehicle/Building and visible objective cycling still
need evidence. No emulator running. Physical testing held; native FPS remains
unproven. Read DEV133_REPEATED_LOAD_AND_OBJECTIVES.md. Earlier entries are history.

Current: Dev131 corrects D-pad confirmation/button focus after Dev130's two
independent all-item runs. Native clean exits and original save/load/settings/
map/weapon/character functionality are retained as emulator evidence only.
Host reproducer fails on baseline and passes the correction; retained UBSan,
incremental ARM closure and Vita3K controller No/Yes Save/Delete/Exit pass.
See DEV130_PAUSE_MENU_VALIDATION.md. No physical acceptance or FPS claim.
Earlier current entries below are historical.

Current: Dev129 independently audits every pause item. Dev128 is archived with
matching binaries/dependencies and shows visible Map/statistics in Vita3K.
Help/Save/deferred Load pass host compilation and two original M00 cycles;
restored Tech Options links and 247 RC controls match LLVM. Settings behavior,
controller save defaults and user-save deletion are under focused validation.
Next: finish those checks, ARM closure and bounded all-item emulator audit.
See DEV129_PAUSE_MENU_AUDIT.md. Physical testing remains held; 60 FPS and full
demo acceptance remain open. Older current-work entries below are historical.

## Current: Dev128 EVA correction and optimization continuation

Latest user reports black pause Map, missing statistics text and other items.
Dev127 canonical closed; bounded Vita3K returns are retained in
build/dev127-initial-return/ and build/dev127-early-pause-return/. The latter
confirms black Map visually but did not load the requested checkpoint because
the public build profile disables it. No Mobius replay or physical acceptance.
Continue tracing original EVA owners, then consolidate with the tested native
DDS chain work in a checkpoint-enabled Dev128 emulator candidate. Physical
testing is held pending further optimization. See current LIVE_PROGRESS.md.

Earlier active statements below are historical.

## Active resume — 2026-09-14

Dev125 package closure now passes 135 focused checks and ARM/artifact identity.
User asked to close Renegade and reopen FTP after the current menu check so
Dev124 logs can be retained before installing Dev125. No current-session
interruption or deployment attempted while FTP is unavailable. Read-only
monitor 24358 remains bounded to 15 minutes from 20:23 UTC.

Dev125 builds a reproduced movie starvation correction plus honest send/draw
timing. Actual drop function can discard 120 consecutive frames under sustained
50ms decoding of 33ms media. New guard presents a due frame after two source
intervals without upload; 19 focused checks pass with scheduler ASan/UBSan.
See DEV125_PHYSICAL_MOVIE_PROGRESS.md. No physical performance gain claimed.
Dev124 user session stays untouched; awaiting FTP/log return under monitor
24358. Next: physical baseline log, Dev125 closure, then hardware comparison.

New physical return: Dev124 reaches intros, but user reports less than 1 FPS.
Startup progress is established by user observation; Dev123 hang cause remains
unproven. User advised to skip intros and check menu, then reopen FTP for logs.
Read-only monitor 24358 continues. Source audit finds movie decode timers omit
avcodec_send_packet cost; inspect physical counters and correct timing coverage
before choosing a measured performance change. No emulator evidence is required.

Dev124 deployed/readback verified at 20:22 UTC. SELF
1f3408f7472a2fbd1e31d811ca99a508779c968025a35fece922c1d305a5f485;
checkpoint feature disabled. User instructed to launch existing bubble with
plugins still disabled. FTP became unavailable afterward; launch outcome is
not yet known. Bounded read-only monitor runs under session 24358 for 900s,
collecting boot/runtime logs when FTP returns. No remote launch/control exists.
Next: read physical trace immediately, isolate boundary, continue correction.

User directs continuous fixing without stopping. Dev124 native boot trace is
building; checkpoint feature disabled. Original display/filesystem work occurred
before runtime logging, so no Dev123 log does not prove pre-main failure.
Raw SceIo early-constructor/main/display/filesystem markers pass host ASan/UBSan
and ARM startup compilation. See DEV124_NATIVE_BOOT_DIAGNOSIS.md. Next: finish
incremental closure, deploy/readback, user manual LiveArea launch while command
port remains unavailable, then collect exact physical trace and fix its cause.

Recovery complete: user reports plugins disabled and VitaShell running. FTP
works. No a35-dev123-runtime.log in original logs directory, and no recent
eboot dump found in ux0:/data or ur0:/data. Preserved directory inventories and
readback of failed Dev123 executable. Exact pre-deployment SELF restored and
readback verified: d7bdadbff7296dad0d5460d0febfe70116502c9a80695bfa3577f6c629f9c596.
Nothing launched. Receipt: build/device-evidence/dev123-full-demo-20260914T201320Z/
recovery-20260914T201913Z/receipt.json. Plugin state at original failed launch
is not established. Next: native pre-main/bootstrap investigation against the
retained matching binaries, before requesting another physical launch.

PHYSICAL FAILURE: user reports Dev123 never launches, black screen and Vita
unresponsive. Both 10.0.0.202 ports 1337/1338 refuse connections after report.
No physical runtime log/dump retrieved; failure phase and cause unknown.
Dev123 is rejected for further playthrough attempts. User advised power-button
recovery and reopening VitaShell FTP. Next: pull candidate logs/crash evidence
before restoring exact backed-up predecessor; do not relaunch Dev123 or infer
a Vita root cause from emulator evidence. Backup and deployment receipt remain
at build/device-evidence/dev123-full-demo-20260914T201320Z/.

Physical deployment complete: Dev123 SELF readback matches
5b033c8ae067910a03df1345574e2e89d97e8bd14d5b54afc71040c59cb634df.
Installed predecessor backed up, matching VPK uploaded, original Arial MT
copied to user/fonts and verified. Retail M00 hash matches accepted baseline.
Receipt: build/device-evidence/dev123-full-demo-20260914T201320Z/deployment.json.
Awaiting user LiveArea launch because only FTP is available. User plays normal
startup/menu/full Tutorial/thanks/credits/menu return; no synthetic input.
Next: assess user observations and pull a35-dev123-runtime.log after FTP returns.

User scope change: physical Vita 10.0.0.202:1337 is available and user requests
the entire demo. Physical hold is lifted for this PS Vita test; PSTV unchanged.
No further port adaptation to emulator behavior is authorized. Dev123 is an
unaccepted native hardware candidate, not a proven physical capture fix.
FTP admission passes; remote command port 1338 refuses connections. Prepare
verified Dev123 executable replacement with installed backup and matching VPK
under user/, normal startup (no checkpoint/input flags). User launches through
LiveArea and owns all gameplay. Next: deploy/readback, hand over full demo,
then collect matching physical runtime evidence when FTP is available.

Latest result 20:10 UTC: Dev123 same-save recovery reaches visible Hotwire
gameplay and nonblack Vulkan F12 capture. Hashed evidence retained at
build/dev123-recovery-return/receipt.json. Run ended at its 90-second watchdog;
owned process terminated and F12 release confirmed. No clean-exit or native
readback acceptance. Dev123 is installed, no build/runtime remains active.
Next automatic action: diagnose credits cutoff using original sentence/atlas
ownership, then match wall/sky/elevator camera evidence and repeat lifecycle.
Final user playthrough and physical device testing remain held.

Dev123 incremental package passes 134 checks and artifact closure; installed
with Dev121 backup. Runtime Dev123-hotwire-recovery-20260914-r1 now tests the
same Hotwire save with Vulkan and a 90-second bound, no synthetic navigation.
Correction removes Dev122 GPU-transfer capture regression; native CPU readback
remains visually unproven. Details: DEV123_CAPTURE_REGRESSION_RECOVERY.md.
Next: retain this runtime result and resume remaining visual checks.

Connection recovery at 20:05 UTC: Dev122 r1 is PROCESS_FAILED, not running.
Its emulator log reports a Windows access violation after level-ready, before
the loading capture return. Frozen copy and hashes: build/dev122-resume-failure-return/.
Dev121 rollback had already completed; installed SELF reverified as
7f79e0016d2d09bd65242370c6ac99fa51f505ba27b557bd7b270b9a7a43e0b4.
No emulator was running and native input opt-in was absent. Current comparison:
Dev121-hotwire-resume-20260914-r1, same unchanged Hotwire save, Vulkan,
90-second watchdog, no synthetic input. Next: assess this control before
attributing failure to Dev122 readback. Final playthrough and physical hold
remain in force. This supersedes all older running/install statements below.

Latest: Dev121 front-buffer selection still returns black native BMP; Vulkan
F12 works. Evidence build/dev121-capture-return/. r1 is terminal at its
19:59:25 UTC watchdog. Native Select released and marker removed. Dev122 GPU
transfer readback (mapped RAM + finish + transfer + copy/free) passes initial
134 checks and package closure. Final pre-runtime hardening zero-initializes
the temporary pool allocation; final incremental build runner 36985,
build/dev122-fast-final.log. Earlier pre-runtime package retained under
build/dev122-pre-runtime-package/. Dev122 not installed yet. No source edits
during the active build. Final user playthrough/physical tests remain held.

Current Dev121: 134 focused checks and ARM/package closure pass; installed with
Dev120 backup. Starting Dev121-gunner-capture-20260914-r1, 180-second bound,
Vulkan and native Select input. This verifies explicit front-buffer selection
after presentation. Dev120 r5 proved Vulkan F12 captures work; game-owned BMP
was black. Retained build/dev120-vulkan-return/; r5 is stopped (forced after
close deadline), native inputs released. User's Logan line was original
PREPARE_INFANTRY and completed; WF handoff has not occurred in the old Gunner
save. See DEV121_CAPTURE_SOURCE.md. Older live/build states below superseded.

Current continuation: r4 is terminal TIMEOUT_UNASSESSED, owned process stopped
at 19:45:29 UTC. r5 starts unchanged Dev120/Gunner save with native input enabled
and uppercase Vulkan config to bypass pinned emulator default-value merge.
Runner 46883, 180-second bound; verify actual backend and capture result.
Source identity unchanged; only test tooling changed. Final user run held.
Previous live process statements below are superseded.

Latest user return: broken walls; screenshot and framebuffer inspection requested.
Retained build/dev120-wall-return/ shows a broad brown terrain-like polygon
intruding through the left wall. Root cause unconfirmed. Emulator native PNG
is all black; two posted Select attempts and one bounded focused scan-code
Select produced no new native capture bundle. All keys released, no navigation
since user resumed. Current engineering r4 PID 31076, runner 39896, 300-second
bound from 19:40:29 UTC; verify process before action. Despite YAML and explicit
CLI Vulkan requests, title/log still say OpenGL: not Vulkan evidence. Original
render cache mode F restored with matching backup hash. Physical access held.
Temporary host credits-atlas probe compiled/linked against existing host
objects but segfaulted; backtrace under build/dev120-credits-probe-backtrace.log
(session 83189). Investigate harness compatibility before treating as game bug.
Final user playthrough remains held; loading bar visually fixed, music native
decode/output evidenced; wall/sky/elevator, credits cutoff, capture/repeat
lifecycle remain open. See DEV120_RENDER_COMPARISON.md.

Dev120 fast package passes 133 checks and ARM/ELF/SELF/VPK closure. Installed
with Dev119 backup; fresh startup/menu engineering run active, PID 30032,
runner 4301, 900-second bound. Evidence Dev120-menu-loading-engineering-
20260914-r1 under D:/Vita3K/RenegadeEvidence. Native input remains disabled.
Original loading-bar and menu music visual/audible validation pending.
See DEV120_ORIGINAL_LOADING_AND_MENU_AUDIO.md and BUILD_STATE.json hashes.

User correction: remove Dev119's duplicate loading overlay and repair the
original animated loading model. Dev119 logs show a corrupted animation name
and null binding; LoadingScreenClass passes StringClass through `%s` varargs.
Correct the argument ABI, retain original progress/frame ownership, and prove
visible fill before acceptance. Main menu music is also missing; trace original
MenuGameMode/WWAudio/Miles decode. Credits atlas cutoff, sky/elevator artifacts,
and repeat lifecycle remain open. Final user playthrough stays held.

Dev119 engineering package is installed and launching Power Plant recovery in
Dev119-powerplant-engineering-20260914-r1 (runner 50246, max 1800s, F12 native
screenshots and bounded native-input channel enabled). 131 focused checks and
artifact closure pass; runtime/visual/repeated-lifecycle validation pending.
Final user run held until all known fixes. DEV119_ENDING_AND_FINAL_RUN.md has
hashes and current plan; earlier stopped/Dev118-install statements superseded.

Current: Dev118 original finale succeeds in Vita3K; thanks/credits captured and
clean teardown retained at build/dev118-finale-return/. User requests original
main-menu return after credits, polished credits imagery/layout, and animated
loading fill bar. Dev119 source work started; no new build. Then prepare a full
user-controlled startup/menu/tutorial run with capture, profiling and native
framebuffer inspection where supported. See DEV119_ENDING_AND_FINAL_RUN.md.
Emulator PID 3148 has stopped. User owns navigation during the final run;
proceed with engineering/setup autonomously without awaiting replies.

User now explicitly requests autonomous action without waiting for replies.
Stopped the identity-matched locked Dev117 session; installed verified Dev118
with title backup and restored the immutable Power Plant save into fresh slot
dev118-powerplant-20260914.sav. Launching Dev118-powerplant-20260914-r1,
runner session 31699, bounded 1800 seconds. Native input enabled for bounded
original gameplay validation; release every command. No physical device work.
Setup receipt: D:/Vita3K/RenegadeEvidence/
A3.5-dev118-setup-20260914T190038342035Z/setup-receipt.json.
This supersedes the request to await permission to replace the user session.

Current blocker: user reports Logan never follows his scripted routes and the
finale locks player controls without lieutenant approach. Runtime continues
through frame 33120. Restored omitted original PathMgr::Resolve_Paths service
at the frame boundary; 18 focused checks and affected ARM compilation pass.
Dev118 consolidated fast package now passes 130 focused contracts and artifact
identity/closure; matching files in dist/. Next: validate NPC traversal/finale
from the preserved Power Plant checkpoint. Runtime acceptance pending; user session
has not been interrupted. See DEV118_NPC_PATH_SERVICE.md.

Newest checkpoint: Power Plant, original save archived unchanged at
build/tutorial-checkpoints/m00-powerplant-dev117, SHA-256
f2bfd52e17f9127daf22268974a6d6521614e343a5a9eae6c472adcbc5e51ddd.
Strict save structure passes; reload unassessed. Latest mission breadcrumb
frame 19986: statuses 1/1/1/1/1/3, no active conversation, player
(-44.966,19.480,-7.981). Previous Refinery quicksave backed up before fresh
save; all immutable masters retained. Save shortcut released; PID 17392
continues under user navigation. Evidence: build/dev117-powerplant-checkpoint/.

Latest checkpoint: user reports Logan's Refinery objective complete. Original
quicksave archived unchanged at build/tutorial-checkpoints/m00-refinery-dev117,
SHA-256 d46e268940d3c149bc90c7fcc7df6db4c370408cf7ef32e5539a685f5e702c23.
Strict save structure passes; reload unassessed. At capture, native objective
statuses were 1/1/1/1/3/3 and MTU_MOBIUS_REFINERY conversation was active.
Prior quicksave backed up under build/dev117-refinery-checkpoint/previous-slots;
Hotwire/Mobius masters untouched. Save chord released, no navigation input.
Same recovery-r2 user session continues, PID 17392.

Current: Dev117 froze after the WF/tank segment and Refinery handoff. Evidence
retained before forced stop; original objective 4 became pending and movement
continued to frame 38400 before logs stalled. Cause remains unconfirmed.
User requested Hotwire/Gunner reload for visual inspection. Same Dev117 now
launching original Hotwire checkpoint in Dev117-hotwire-recovery-20260914-r2.
Debugger-enabled r1 stalled at module loading and ended without starting the
game; ordinary debugger-disabled settings restored for r2. Hotwire original
reload now passes with restored player/camera and advancing frames; PID 17392,
runner 72933. User retains navigation; next is user-positioned defect capture.
See DEV117_REFINERY_HANG.md; this supersedes prior live PID.

Latest steering: sky rectangles, moving black elevator artifacts, and objective
message squares after Gunner. Original Hotwire/WF checkpoint now archived with
released save shortcut; user retains gameplay control. Dev118 corrects both
ObjectiveManager WideStringClass varargs descriptions, with executable original
formatting and ARM-object tests passed. Sky/elevator root causes remain open;
await a user-positioned defect capture before choosing a renderer correction.
Details and exact checkpoint hash: DEV118_VISUAL_DEFECTS.md.

Crash recovery: preserved the running Dev117 user session and verified the
Mobius master hash. Recovered the newer Dev118 tutorial-hint source changes;
retained 19 passing focused tests and deterministic staging, then compiled
scriptcommands/weaponview ARM objects successfully in the existing fast tree.
No new package or runtime claim. Details: DEV118_PENDING_BATCH.md.
Next automatic engineering action: consolidate demonstrated corrections while
user controls M00 progression; package only a coherent batch. Mission ending,
moving/firing performance and hint visibility are still unproven.

Latest user steering: user owns gameplay input/navigation. Stop automated
movement and repeated screenshot-navigation loops. Agent owns original-engine
checkpoint creation/backup and engineering/diagnostics. Dev117 progression run
is handed to user control; inspect the owned Windows receipt before any process
action. Native development input disabled. Do not launch another run or kill
this one merely to collect more navigation evidence. No per-fix package builds.
Mobius checkpoint now archived from original quicksave, structurally valid;
reload unassessed. Pending batch and live session details: DEV118_PENDING_BATCH.md.

This entry supersedes historical current/paused statements below. Workspace is
the active bash tree, main at f28578a with retained uncommitted Dev100–116 work.
User resumed demo completion followed by the complete native port. Dev116 canonical closure passed; installed
SELF was rechecked against 5c9102d72098fcad8fade3f7cb1385814422fd58f50f9fa20850bcdac369f3c7.
See HANDOFF_DEV116_20260909.md for matching artifacts and immutable saves.

Plan: restore the Gunner master into a fresh offline slot; prove its original
reload and Dev116 EVA pause/resume; complete original M00 range/vehicle/final
tasks and observe success/ending/exit. Then close platform prompts, remaining
presentation and measured performance gaps before the full-port milestones.
Physical PS Vita/PSTV access remains held. A3.1.4 remains the accepted physical
baseline; no demo-release gate is newly accepted. Full M00 and ending remain
the earliest unproven mission dependency. No external source was imported.

Dev116 Gunner reload and one visible EVA pause/resume cycle now passed on
Vita3K. User redirected priority to rifle hand pose, grey EVA margins and
measured 60 FPS polish. Runtime shows corrupted first-person animation names
and pistol-idle fallback; original StringClass objects crossed a varargs ABI.
Source corrections use explicit string-pointer conversion and black menu clear
color while Combat is suspended. The consolidated Dev117 fast package passed
identity/closure and matching Vita3K replay, rifle/reload/EVA visual checks,
using the existing tree after focused tests and the ASan Targa fix.
The checkpoint option is now scoped to its one source consumer, avoiding future
engine-wide recompilation when that setting changes. No canonical retry.
User's latest workflow correction: use focused executable tests and incremental
object compilation in existing build directories; accumulate coherent fixes
before a fast runtime package. Full canonical validation belongs at milestone/
release gates, not each small batch. Do not restart Dev117 canonical now.
Its host pass stopped at an ASan Targa constructor/caller layout mismatch;
inspect header/cache provenance and fix through the focused existing target.
Next: retain this tested package, batch bounded reload diagnostics with fixed
moving/firing profiling and original M00 progression. No build for that isolated
diagnostic. See DEV117_WEAPON_EVA_CORRECTIONS.md for final hashes and evidence.

## Current: Dev112 consolidated source; canonical closure pending

Original EVA pause/resume and safe exit, culling inversion/cache correction,
and opt-in original checkpoint startup are implemented. Eight changed native
units compile and 23 focused contracts pass. Fresh original M00 host validation
and semantic fingerprints passed; one additional obsolete lifecycle assertion
in the wider suite has been corrected for canonical retry.

The retained dev111 emulator session ended at timeout after progression through
Sydney and a later Petrova encounter. Four original saves were archived; their
reload is not proven. Post-Sydney is restored to a new dev112 slot and queued.
No dev112 package/runtime acceptance yet. HUD digits, elevator artifacts,
loading presentation, complete M00/ending, and 60 FPS remain open.
See DEV111_M00_RUNTIME_RETURN.md and DEV112_RETAIL_FONT_RETURN.md.

## Historical dev111 work, superseded above

Dev111 r7 passed canonical closure after correcting the optional EVA desktop
include and obsolete decoder symbol check. ARM/SELF/VPK identity and package
hash checks passed. The same-directory retry achieved 521/521 cacheable direct
hits. Build/test work is authorized; Vita3K installation is running.

Fresh retail comparison matches all 51 source files and validates 31 archives.
Dev111 is running in Vita3K 4093 in the retained 20260909T030903Z session.
Original M00 progressed through the ladder/jump area, EVA and poke briefings,
GDI soldier interaction, opened gate and course-exit "Follow Me" trigger.
Two original quicksaves were created and archived unchanged: initial spawn and
post-obstacle. Reload remains unproven. First intro, orange/red second intro,
menu labels, objective image and pistol are visible in retained captures;
bitmap HUD digits and sky remain visibly defective. Next: follow Logan to the
guard tower, retain further original progression and close save-load/UI gaps.
See DEV111_M00_OBSTACLE_RETURN.md. Full M00 and presentation acceptance remain
unproven.
Pause requires retained DialogMgr ownership and original resume/exit routing.
Developer checkpoint parser/request tooling passes four host tests but is
not connected to runtime; its isolated hook draft failed dry-run validation.
Older hold/current-candidate descriptions below are historical.

## Current: loading presentation and original pause restoration

Source-only loading/menu batches are implemented; no new build or runtime
evidence. Hidden warmup, loading-clock/progress and bounded texture preparation
are described in M00_LOADING_MENU_READINESS_BATCH.md. Main-menu and SP-submenu
demo restrictions preserve labels and reject unsupported interaction.
Next: original EVA pause owner and tab dependency selection, persistent UI
lifetime and authentic resume/abandon routing. An optional-network null guard
is staged as a registered patch but has not been executed. See
M00_PAUSE_OWNER_DEPENDENCIES.md. Build/test and physical holds remain.


## Current: substantial performance batch, no further small-step builds

Dev110 existing fast package installed successfully, not launched. Source-only
work adds opt-in native sampler-object and per-pass material-color reuse with
bounded storage and baseline/individual/combined A/B modes. These changes are
not in the installed binary and have not been compiled or measured. See
RENDER_WORK_REUSE_BATCH.md. No new build, tests or physical access in this unit.
Next: consolidate the substantial performance/save-resume batch, establish a
fixed original M00 benchmark/checkpoint and retain honest before/after evidence.
Full tutorial, original save/load, HUD/loading correctness and ending remain open.


## Latest return: Dev105 retail repair and updated Vita3K retry

Dev105 fast closure passed. Retail repair and original-owner runtime reads
are evidenced in DEV105_RETAIL_DATA_RETURN.md: 51 source files match, 31
archive indexes valid, loose Data routing restored, reticle DDS read from MIX.
Next: assess same-SELF run under updated Vita3K at
D:/Vita3K/RenegadeEvidence/Dev105-updated-20260908T223341Z/; continue M00.
No full-M00, checkpoint, 60 FPS+ or physical acceptance. One malformed W3D
request remains a native diagnostic lead, not a demonstrated copy gap.

## 2026-09-08: Dev105 active first-frame correction

Current source: Dev105. Dev104 fast passed; exact emulator runtime passed
loading capture and 60 prewarm frames but controlled-exited on the first-frame
gate. Original projector NULL fallback was misclassified as a rejected draw.
Dev105 corrects that classification and saved-player startup reuse without
changing original serialization or fresh-spawn ownership. No emulator fork.
Next automatic action: fast build, matching M00 route past the first frame,
then original save/load proof. User authorized routine fixes; physical hold
unchanged. Complete M00, checkpoints, HUD fidelity and 60 FPS+ remain unproven.
Retail audit: exact reticle DDS is in installed always.dat; whole Data identity
comparison uses E: Steam, because the old C: retail-pc link is stale.
Details: DEV105_FIRST_FRAME_AND_SAVE_REUSE.md. Older entries are history.

## 2026-09-08: Dev102 current continuation

This entry supersedes historical active-candidate wording below. Dev101 fast
and canonical builds passed; its emulator presentation failed according to
the user and matching logs. Dev102 targets original sentence readiness,
first-draw movie timing, and explicit RGBA colors. First fast compile failed
because staging was reused; restaged retry is next, not a claim of closure.
See `DEV102_PRESENTATION_AND_DEMO_PLAN.md` for evidence and the route plan.
No physical access, full tutorial completion, or 60 FPS+ claim. The complete
native game remains the durable destination; M00 demo is an interim profile.

## 2026-09-08: Dev100 active M00-only demo source candidate

The complete native Renegade Vita port remains the durable destination. M00
is an interim community showcase, not a reduction of the full campaign and
original-system scope. Charter and roadmap now state this explicitly. Fast
Dev100 closure passed after removing the leftover M01 cache check; canonical
compilation is running. A hash-bound fast-package Vita3K intro/menu observation
is in progress, with title backups and unchanged retail. No hardware access.

- Current scope: all authentic M00, original-success fade / exact thank-you /
  credits / safe teardown; no later mission launch or retail redistribution.
- Current source changes and retained evidence: `DEV100_PRIOR_WORK_AUDIT.md`.
  No complete Dev100 tutorial run or visual acceptance is claimed.
- Last canonical package remains Dev99 until Dev100 build closure is recorded.
- Vita3K preliminary testing is authorized with the user's existing Windows
  installation and emulator retail files; setup tooling is title-scoped.
- Both PS Vita and PSTV are required for final acceptance. Physical testing
  remains on hold; accepted A3.1.4 and frozen failure evidence are unchanged.
- Performance target is 60 FPS+; lower bands are diagnostics, not new goals.

## 2026-08-31 — Dev99 local candidate; physical frontend gate still failed

- Workspace: active bash tree on `main`; upstream remains separate and pristine.
- Last completed implementation: Dev99 preserves Dev88 through Dev98's shared glyph-state, BINK-audio reserve, frontend-scope, bootstrap, Render2D, synchronous loading, Start-route, target-box rollback, BINK reductions, text-atlas, native gameplay HUD presentation, vehicle/HMVV diagnostics, startup framebuffer retention, synchronous loading callbacks, deferred indexed Render2D state, HUD `Think()`/`Init()` scoping, BINK audio-pressure frame dropping, host main-menu translation validation, MessageWindow presentation scoping, short-wchar libc wrappers, bounded UTF-16 formatted output, candidate-scoped startup-precache receipts, delayed BINK presentation-clock arming, and bounded Vita WWUI dialog-template translation copying. It adds a startup-status repaint worker that redraws the current native debug status during original root/MIX factory construction before visible pre-cache. It preserves original UI/movie/HUD/world owners and unchanged retail data.
- Latest canonical candidate: `dist/RenegadeVita-A3.5-dev99.vpk`, VPK SHA-256 `be9939594d7c25f4039f4aefbf77af631ccd6cb1200ed1a50b175cb6534b6c86`; matching ELF SHA-256 `fdce12071b368326c4b863547a87b58a9fb69fe7290d9425e9895371e4e9888e`; packaged SELF SHA-256 `020f210a129beaaf4d0953c6c56efc82267a52949d6883c5db313e87b0790d6d`; diagnostics ZIP SHA-256 `f13a8f28309821a3c4d408000fccc681e955ba467d267bccab72c21b71302c68`. Deterministic 145-patch staging, focused contracts, fast closure, and canonical 549-action closure passed. Dev99 is local only.
- Latest physical checkpoint: Dev87 is a retained frontend usability failure. The matching partial runtime log ends at main-menu activation; the user reports missing menu text, slow/buzzy intro A/V, empty gameplay dialogue text, mangled HUD text, target-box drift, black pre-cache delay, HMVV freeze, and Start crash. It cannot establish Dev99 correctness.
- Media/capture: the later user-finalized Dev87 recorder MP4 was pulled read-only and yielded six labelled M00 stills. VDB `capture.screen.v1` is now the required future screenshot route; a Dev99-matching exact-title provider bundle was built host-side under `<VitaDevBridge>/build/exact-title-provider-rnega3101-020f210a-dev99-r26`, but it is not installed and has captured no PNG/raw/metadata evidence.
- Current blocker: physical verification of readable original frontend/dialogue text, paced intro A/V, readable HUD/loading feedback, stable M00 progression, safe Start/pause/exit, and fixed-route frame pacing.
- Exact next automatic action: continue source-only performance/fidelity preparation: keep FPS targets at 60 FPS top-end, 50 FPS preferred floor, 30 FPS degraded floor, and 20 FPS critical floor; retain renderer cache-skip and slow-frame-band telemetry for the next build; then build/test only when authorized. Do not deploy Dev99, install the VDB provider, launch the title, or modify the Vita without explicit direction.
# Latest state: stopped after dev113 test

Canonical dev113 passed. Fresh M00 starts; pause/resume control works with blank
EVA presentation. Saved-player identity restoration remains a controlled failure.
Vita3K is closed and all active sessions are terminal. User requested session
end; resume details are in `DEV113_OVERNIGHT_RETURN.md`. No completion claim.

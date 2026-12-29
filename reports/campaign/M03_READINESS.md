# M03 readiness: source and retail-data trace

## Dev507 · December 29, 2026

[Campaign evidence](../DEV507_HARDWARE.md) · The PSTV run covered 25.162 game units and reached a clean Quit after 370 frames. The worst frame still took 51.537 ms. The dev506 comparison came from a different console. No handheld speedup is claimed.

## Dev506 on Vita · December 29, 2026

[Console and host checks](../DEV506_HARDWARE.md) · The first handheld attempt stopped under the input guard. The retry reached 379 frames, 6.616 units of travel and a clean Quit. Frame 12 was slowest in both attempts. A replay traced repeated hierarchy bounds evaluations to that point.

## Dev505 on Vita · December 29, 2026

[The checkpoint run](../DEV505_HARDWARE.md) recorded 361 complete frames. The first 120 frames averaged 26.439 ms. Frame 12 took 50.553 ms, including roughly 16 ms in post-update work. The handheld moved 6.60 game units and exited normally. Rotor motion and full mission progression still need observation.

## Transport animation · December 29, 2026

[Dev502](../DEV502_SCENE_LOADING.md) now resolves the raw transport animation through the hierarchy of the model named by the original cinematic. Verify rotor motion in the drop sequence.

[Dev502 on hardware](../DEV502_HARDWARE.md) completed 236 renders on PSTV and 372 on handheld. Both first-use lists resolved all three entries. The review footage shows the menu, beach and HUD. The transport sequence still needs visual comparison.

## Physical movement · December 29, 2026

[Hardware record](../DEV501_HARDWARE.md) covers the same beach checkpoint on both devices. All 657 measured renders closed. The movement totals were 25.24 game units on PSTV and 6.67 on handheld. Both entered EVA and quit. The PSTV footage missed 68 frames. This does not cover village progression or the keycard route.

## Keycard history · December 29, 2026

An early pickup can bypass the briefing entirely. A confirmed grant now creates a hidden 1007 entry when needed, then credits it once. A late briefing leaves the completed entry alone. Both host steps recorded completed 1007. Check EVA and guidance visually. See the [engine and campaign evidence](../BETA_CAMPAIGN_AND_ENGINE.md).

## Dev498 · December 28, 2026

The radar and HUD now follow the dropped card while objective 1007 is pending. The room marker is the fallback. Only a power-up grant counts as collection. The controller tests cover a drop before or after the briefing, early pickup, missing objects and late timers. Both assisted routes took the real card but did not show the pending marker. Visual confirmation remains open. [Host checks and limits](../DEV498_CAMPAIGN_ESCORT.md).

## Dev494 · From the M02 checkpoint

[Dev494](../DEV494_DAM_WALK.md) entered M03 from the M02 score screen three times on PSTV. The game autosaved on the beach each time. The briefing dropped one picture on the third run and none on the first two. After movement input ended, the player died at frames 1,138 and 959. The host stopped both runs at the death screen. In the third run the player walked 25.19 units at 31.78 FPS, opened EVA straight away and exited cleanly. Play beyond the beach and check the full fifth line in stereo.

## Dev490 · Campaign audio on PSTV

[Dev490](../DEV490_SOUND_LOADING.md) entered with 99 sound files ready, saved on the beach and walked 25.25 units. EVA showed the first objective. A separate dev488 stereo capture contained five matching speech onsets. The final line was still playing near pause. Verify its end and continue past the beach.

## Dev489 · Player build on PSTV

[Dev489](../DEV489_PLAYER_BUILD.md) reached the beach through the M02 score screen. The autosave identified M03. The player moved 22.21 game units from the initial position. The game registered objectives on frames 844 and 1,173. EVA selected objective 1001 from two rows before the return to the menu. Quit ended the session cleanly. The rest of M03 remains open.

## Dev487 · View on the beach

[Dev487](../DEV487_COMBAT_CAMERA.md) · On PSTV, the beach showed more scenery on both sides. M02’s completion text was absent. Movement, EVA, return to the menu and Quit all worked. A separate dev486 reload also verified Quit. The remainder of M03 needs a continuous run.

## Dev486 · Clearing the HUD between missions

[Dev486](../DEV486_LEVEL_HELP.md) clears the previous mission’s help text when the next level loads. The M03 beach on PSTV was clear of M02’s completion message.

## Dev485 · Arrival from M02 on PSTV

[Dev485](../DEV485_MOVIE_PLAYBACK.md) continued from M02 through the score screen and full briefing into M03 on PSTV. The previous mission’s completion text remained visible on the beach. Further progress through M03 still needs a continuous run.

## Dev484 · M02 to M03 on the host

[Four host runs](../DEV484_OBJECTIVE_HUD.md) won M02 from checkpoints, entered M03 and reached the beach with control and inventory checks passing. Each M03 checkpoint then ran 600 frames in a new process. The host skips movie playback.

## Dev466 · Quicksave during death

The [PSTV check](../DEV466_QUICKSAVE_FEEDBACK.md) used the same M03
save as dev465. The player died at frame 558. One **Select + Square**
request reached the refusal branch. The campaign window accepted
one message. Rendering continued before the original dialog opened
at frame 765. Readability remains unverified.

## Dev465 · Physical Restart on PSTV

The [native display test](../DEV465_NATIVE_DISPLAY.md) loaded the same
save as dev457. The original death dialog restarted M03 at frame 628.
The new player had control and zero objectives. One objective appeared
at frame 1,481 and a second at 1,773. EVA opened with two rows and
selected 1001, a pending secondary objective. The label, status and
description were populated. Dev457 opened earlier and recorded primary
1000. Dev465 did not record the other row's ID.

## Dev464 · M03 autosave failure

The [refused-write test](../DEV464_AUTOSAVE_WARNING.md) repeated the M02
handoff on PSTV. The previous autosave survived. The campaign message
window accepted a single warning after three hidden frames and the
first normal frame rendered with control. Check readability on screen.

## Dev463 · Rescued M03 save on PSTV

Startup kept a three-byte primary in slot 93 and moved its intact
backup to slot 01. The [original Load Game menu](../DEV463_SAVE_RECOVERY.md)
loaded the backup at the same M03 position with control and full
health. The later objective-state comparison remains open.

## Dev462 · PSTV campaign autosave

The [native write test](../DEV462_NATIVE_AUTOSAVE.md) used the same
late M02 starting save on dev461 and dev462. Both produced M03
autosaves and restored control at the same position on cold load.
Neither snapshot had objectives yet. This leaves the separate
comparison of later M03 saves open.

## Dev461 follow-up · Optional failure and recovery

The [pilot](../DEV461_CAMPAIGN_CONTINUITY.md) now accepts a final result for secondaries
1001, 1002 and 1004. It recorded 1004 as failed in both saves and
continued. Objective 1008 still requires success. One of 12 late
attempts entered M04 with four ranks. The five-file inventory check
still fails in the same three files. On PSTV a copy of the slow
autosave loaded through a manual slot. A second manual save restored
1000 and 1001 pending at frame zero after a cold launch.

## Dev461 · Comparison before simulation

For the [five-file recheck](../DEV461_RANK_RECOVERY_AND_M02.md), the host inspected the complete
comparison rows after capture, before the first simulated frame.
Each of three strict failures contained a single changed value in one
inventory row. The other measured groups matched. Primary 1000 and
secondary 1001 were pending for 38.1 and 29.9 seconds at save time.
The two passing saves recorded earlier moments. The files therefore
cannot establish a rate-dependent defect. Keep the strict comparison
and obtain a stock PC reference with the same saved moment.

## Dev460 · Scope of the reload failure

The [three earlier saves](../DEV457_RESTART.md) have distinct file
hashes. All nine failing loads across 16, 33 and 50 ms share the same
expected comparison record. The other two saves passed all six loads.
Keep the strict comparison. It stops at the first difference, so the
extent of the discrepancy remains unknown. The [save review](../DEV460_ZONE_AND_RANK_RETRY.md)
leaves the retail comparison open.

## Dev459 · Cold reload

The [host profile test](../DEV459_PROFILE_RECOVERY.md) combined an older
M02 checkpoint and a two-rank profile. After scoring M02, M03 reloaded
for 120 frames with all three ranks. The three earlier M03 inventory
differences still require comparison with retail. PSTV retained M02 rank 2 and M13 rank 3 after removing the temporary starting save and restarting the game.

## Dev458 recovery · December 28, 2026

[Dev458](../DEV458_SAVE_IDENTITY.md) verified the M03 rank key after removing or replacing the starting slot in a host probe. A separate 50 ms run won M02 and reloaded the M03 checkpoint for 120 frames. The three earlier inventory mismatches remain open.

## Dev457 review · December 28, 2026

PSTV restarted M03 after death and showed primary 1000 pending in EVA. The [host comparison](../DEV457_RESTART.md) reloaded five dev455
saves on dev456. All three 33 ms saves failed before simulation at
16, 33 and 50 ms. Both other saves passed at all three rates.
The strict inventory check remains active. Retail behavior is open.

## Dev455 cancellation and cold reload · December 28, 2026

[Cancelling Load Game](../DEV455_LOAD_RECOVERY.md) after death
on PSTV now needed a single Quit. The host also saved at the first
marker after an M02 win and verified 120 frames from M03 in a new
process. A standalone M03 start at 33 ms failed the full inventory
comparison three times, despite matching player, key ring, vitals
and objectives. The 16 and 50 ms reloads passed. Keep the failed
case separate from the successful campaign handoff.

## Dev454 death and recovery · December 28, 2026

The [first PSTV session](../DEV454_DEATH_RECOVERY.md) observed
death at frame 537 and dialog 196 at frame 712. The quicksave
input was skipped. A second launch caught the same player dying at frame 156.
The original game rejected one quicksave before dialog 196 opened
at frame 314. The saves and rotation preference stayed unchanged.
Circle returned to the menu. Mission failure 197 remains open.

On the host an older dam checkpoint led to an M02 win and the
original M03 handoff. The pilot stopped alive after five timeouts
at goal 15 of 45 with secondary 1002 pending.

## Death and recovery on PSTV · December 28, 2026

On dev452 the original death popup opened at frame 719. Load Game
queued the [village save](../DEV453_RECOVERY.md) and waited for
session teardown. The next session restored the same player at full
health, control and all three objectives. EVA selected primary 1000.
The session ended cleanly after 78 frames.

On PSTV, dev453 saved a living M03 player and retained all 21
inventory values from the native save. A fresh launch restored the
quicksave at 45 health with player control and three objectives.
EVA selected pending primary 1000. The dev453 player was alive
when the save succeeded.

The host loaded the new quicksave at health 45 and reached
1100001 at all three steps. New checkpoints there each passed
a 360-frame reload. Three separate runs without a checkpoint
stop died on the next goal.

## Dev452 village save comparison · December 28, 2026

PSTV loaded the M03 village checkpoint, saved to the next free
slot and restored control on a fresh load of that save. All three
objectives and four script fields matched. One inventory value
changed from 0 to 12, as on the host.

The PSTV output contains primary 1000 pending and secondaries 1001
and 1002 accomplished. Controller fields 1, 2, 7 and 12 read 2, 0,
1 and 3. The same player instance and selected index are present in
both files. The original host state matches slot 01 on all 21
inventory values. Slot 02 differs on row 1, field 18, from 0 to 12.
That matches the value observed in memory in three earlier host
reloads. The save pair does not show when the PSTV value changed.

### Host replays from the PSTV file

The pilot started six times with the exact same slot 02 bytes.
Each moving run started with 1002 already accomplished, reached
1100001 and passed a 360-frame cold reload of the new checkpoint.
The idle runs saved immediately after reading 1002. All 505
observer entries, vitals, inventory and objective rows matched on
reload. All three 600-frame survival tests failed.

| Step | Moving run reached 1100001 | Observers matched there | Idle player first reported dead |
| --- | ---: | ---: | ---: |
| 16 ms | 27.33 s | 451 | Frame 480 |
| 33 ms | 30.92 s | 455 | Frame 352 |
| 50 ms | 34.35 s | 452 | Frame 206 |

The 50 ms run from the earlier **host** file still ended before
that marker. The native save came from a later point in play.
The difference in outcome does not establish a timing fix.

The [read-only checker](../../tools/check_m03_village.py) requires
the exact objective table and four fields in the original script
controller. [Reproduction](../../docs/DEVELOPMENT.md#comparing-m03-village-checkpoints)
uses a pending and completed pair plus optional completed copies.
The saved flags do not identify which callback completed 1002.

## Dev451 village checkpoints · December 28, 2026

The two unassisted continuations from the [PSTV scientist save](M02_READINESS.md)
both recorded M02 rank 2, restored inventory and vitals and reached
the M03 beach. Both completed secondaries 1001 and 1002 and ended
with player death at route goal 20 of 45. The 16 ms run completed
1002 at 1,586.99 seconds on the combined clock. The 33 ms run did so
at 658.27. Goal 15 is therefore reachable from this starting state.

In a separate test, the host loaded the dev449 native beach quicksave
B. At 16 and 33 ms it reached village marker 1100006. Both checkpoint
files held pending primary 1000, accomplished secondary 1001 and
pending secondary 1002. Both reloaded for 360 frames. The 50 ms
attempt ended on goal 11. After restarting at the village, the 16 ms
run ended on its first remaining goal. At 33 ms the pilot observed
1002 complete at 356.88 seconds. The earlier and later saves contain
the following original `M03_Objective_Controller` variables.

| Saved field | Village entry | After 1002 |
| --- | ---: | ---: |
| First counter, ID 1 | 0 | 2 |
| Second counter, ID 2 | 0 | 0 |
| Second boat flag, ID 7 | 0 | 1 |
| Village flags, ID 12 | 1 | 3 |

**The exact comparison failed after 1002.** The checkpoint at 363.80
seconds passed the write step. The original reload and three further
loads of identical bytes at 16, 33 and 50 ms all differed in the first
inventory record. One field changed from 0 to 12 before the first
control frame. Vitals, three objectives, 500 observers, 222 objects
and 280 statics matched in the original comparison. No validation
rule was relaxed.

A passive debugger read the seven saved and loaded inventory rows at
the comparison. The saved values matched the independent state file.
Only one of 21 integers differed at each simulation step. The original
EA loader at revision `3e00c3a1` already applies this legacy conversion.
The current port adds a missing-definition guard to the same operation.
The evidence supports an original compatibility rule. It does not
establish a Vita-specific corruption bug.

Using the same file through the ordinary campaign load path restored
1002 as accomplished on all three runs. At 16 and 33 ms the unassisted
pilot reached 1100001 after 30.34 and 36.93 seconds respectively.
Each new save then passed a strict 360-frame cold reload. At 50 ms
the player died before reaching the marker. Keep the earlier exact
comparison failure with these results.

Repeating from the same village save to the next marker, 1100001,
produced a different checkpoint at 402.90 seconds. It restored all
three objectives, the inventory and 455 observers for 360 frames.
Check the same saves on hardware and compare with retail before
changing either the original loader or the acceptance check.

| Private 33 ms save | SHA-256 |
| --- | --- |
| Village | `97b91db89154b53d33ea7f0857c9c81933d811396cf5c4f4c5717e394be44322` |
| Failing checkpoint | `dde1dd5aefcdbd3022d1a503fe53561cb3b61fc01d7e40bbf16c1e04c1d65951` |
| Next marker | `1ecfffbb2b426d0d661b2348d3af8af51e360c29760ff3091b8df4bfef5bd0e0` |

## Cold restarts on PSTV and host · December 28, 2026

On dev449 PSTV a new process loaded the native file containing only
primary 1000. Control was available at frame zero. The count changed
from one to two at frame 93. Slot A contained exactly pending primary
1000 and pending secondary 1001. A second process loaded that same
file, reported control and two objectives on the first frame, then
wrote B. Both saves held the same objective IDs, types and statuses.
EVA selected 1001 in both sessions. The next-slot setting moved to B
then A. The first save stayed byte-identical when the second was written.

| PSTV process | Gameplay frames | Worker total | Flush and close |
| --- | ---: | ---: | ---: |
| Single objective to A | 298 | 268.894 ms | 181.721 ms |
| Cold A to B | 380 | 1,384.784 ms | 1,207.964 ms |

Both sessions exited cleanly. The two original saves, three configs
and executable matched after cleanup. A long worker time can overlap
gameplay. It does not measure the length of a visible pause.

The dev450 host separately loaded the primary-only file with the
repeating steps 16, 33, 50, 33, 66, 25, 41 and 33 ms. The pilot
reported 1001 at 2.64 seconds and stopped after 2,673 simulated
milliseconds. The resulting file passed a separate 600-frame
pilot-free reload at 33 ms.

### Where the unassisted handoff stopped

In the dev449 handoff log, the village marker 1100006 preceded the
addition of pending secondary 1002. Goal 15 is a separate route target.
The explicit check for 1002 comes later, at goal 18. The original
`M03_Mission_Complete_Zone` at 2000817 does not require secondary 1002.
This stop cannot establish that the mission is unwinnable. Check the
objective controller's saved counters and queued callbacks before and
after another restart later in M03.

## Dev449 PSTV beach objective check · December 28, 2026

The dev449 player loaded a private copy of the previous PSTV autosave
through Load Game. The player stayed at the starting position without
movement input. Frame 843 still had zero objectives. At frame 844 the
count became one as conversation M03CON012 started, then rose to two
at frame 1,153. EVA reported two rows and selected pending secondary
1001. The game quit cleanly after 1,278 gameplay frames. The count
change alone does not identify the first row.

In a second process the count reached one at frame 855. A quicksave
before frame 1,128 contained exactly one pending primary, ID 1000.
The count then rose to two and EVA again selected pending secondary
1001. The write took 1,487.058 ms, including 1,334.298 ms for flush
and close. These are worker times. The session exited cleanly after
1,139 frames. In both tests the two original saves and three
configurations matched their backups after cleanup.

The dev449 host loaded the new PSTV quicksave at 33 ms with 1000
pending. The engine added pending 1001 after 2.61 seconds. A new
checkpoint contained both objectives and passed a 600-frame cold
reload. These checks establish the opening sequence. The on-screen
labels, sound and remaining M03 progression still need observation.

## Dev449 host recovery from the PSTV autosave · December 28, 2026

The first M03 objective depends on the opening conversation. In
`Mission03.cpp`, `M03_Intro_Substitute` sends event 300 with parameter
3 when action 100001 completes. The objective controller adds 700 to
the event number and posts primary 1000 as pending.

The dev449 host loaded the dev448 PSTV autosave at three simulation
steps. Each step ran twice from the same untouched file, first to the
beach marker and then to the [first objective](../../tools/campaign_pilot/checkpoints/M03-beach.route)
in a separate run. The development pilot used no assistance or restarts.
Each of the six checkpoints passed 600 frames of cold reload with
matching player state, inventory and objective count.

| Step | Beach marker | Objectives saved there | Primary 1000 pending in the separate run |
| --- | ---: | ---: | ---: |
| 16 ms | 14.50 s | 0 | 22.37 s |
| 33 ms | 30.29 s | 1 | 22.44 s |
| 50 ms | 19.20 s | 0 | 22.55 s |

The beach position alone cannot verify the objective. The three
objective checkpoints each contained exactly one pending primary, 1000.
The host also repeated the 50 ms M02 handoff with rank 3 and again
stopped at M03 goal 15. No claim of M03 completion.

## Dev448 PSTV arrival · December 28, 2026

After the [M02 score screen](M02_READINESS.md), the original briefing
finished naturally and M03 loaded from the campaign. The game wrote
an autosave and restored control at the beach with health 100. Frame
zero and the initial EVA list both recorded zero objectives. The test
ended after 255 gameplay frames. Verify the first objective and the
rest of the mission separately. The subtitle provider reported no
subtitles. The movie and audio still need observation.

## Dev448 host arrival from M02 · December 28, 2026

The [M02 handoff](M02_READINESS.md) started with a copy of a PSTV
quicksave from the dam. The host pilot finished that segment at 50 ms
without assistance. The score screen saved rank 3. M03 loaded one rank
and restored the campaign state. The engine reported matching inventory
and a successful vitals check. The pilot had control on the beach and
reached the first marker at 623.72 seconds of the combined run.
The run ended blocked at M03 goal 15 of 45. This does not establish a
fresh campaign win, an M03 completion or a player-facing defect.

## Dev362 · M03 first-use vehicle audio

The [vehicle sound comparison](M03_VEHICLE_AUDIO.md) covers the
gunboat start, idle and truck start across fresh play, reload and M02
handoffs. The ship's radio branches passed host regression checks.
Timing on the physical Vita still needs verification.

## Dev354 · 2026-12-19

The gunboat damage callback checked SAM 300058 twice. It now checks
300058 and 300059 independently. A missing cannon cannot match a null
damage source or killer. The original hit counter and withdrawal logic
remain intact. Retail M03CON029 and M03CON030 distinguish remaining SAM
sites from the other warning. The callback test reproduced the wrong
selection before the patch.

In two sanitized host runs, A31_HOST_M03_RADIO selected one shore SAM
to destroy before firing the cannon. Each run recorded 700 → 699 health
without the warning, then 699 → 698 with action 100029 after reload.
Six separate assisted runs passed the late withdrawal with direct and
Orca damage at 16, 33 and 50 ms. They used trigger 1100014, health
refills and supplied damage. Natural early destruction and actual radio
playback on Vita remain unverified.

## Dev353 host follow-up · 2026-12-19

M03 route triggers and the initial checkpoint now use elapsed simulation
time. The earlier fixed 240 and 600 frame schedule took 12 and 30 seconds
at 50 ms. The unattended player died on frames 422 and 479, before any
checkpoint, in the direct and Orca runs. Those failures cannot establish a
gunboat defect. The corrected driver retains the reference 16 ms schedule,
entering at 3.84 seconds and saving at 9.6 seconds rounded up to a frame.

With the dev312 route settings plus A31_HOST_M03_ALT_CANNON=1, both
arrivals and the final idle state passed via 1100000 and 1100014.

| Step | Direct exit distance | Orca exit distance |
| --- | ---: | ---: |
| 16 ms | 4.119 | 4.119 |
| 33 ms | 4.054 | 4.055 |
| 50 ms | 3.990 | 3.994 |

All distances are within the authored five-unit radius. Direct destruction
credited 1006. The Orca route left it absent. These runs supply player
positions, direct target damage and health refills after reload. The
driver never moved the boat. Earlier destruction, unassisted survival,
objective parity and physical navigation remain open.

## Dev313 host sightlines

Before inducing early damage, cast the same projectile ray used by
SmartGameObj::Is_Obj_Visible from the loaded beach player's look position
to each target's bullseye. All three rays started valid and hit something
else. The 231.717-unit cannon ray stopped at fraction 0.224505. Shore SAM
rays of 219.940 and 216.701 units stopped at fractions 0.219102 and
0.235137. Logs in build/dev313-ci/direct-16-XmLHhO and orca-16-iexGoy.
The dev312 early trigger bypassed these obstructions. Other positions,
other aim points and indirect attacks remain untested. Keep the authored
withdrawal destination until normal play demonstrates a reachable failure.

## Dev312 withdrawal after both route legs

At 16 ms with CAMPAIGN_RESUME, enable A31_HOST_M03_ROUTES,
A31_HOST_M03_ARRIVALS and A31_HOST_M03_ROUTE_REFILL. Set A31_HOST_M03_CANNON
to direct or orca. The host moves the player into authored trigger zones
and waits for both final boat positions before applying damage. It never
moves the boat. Direct destruction hit the five-unit exit radius on frame
9848 and the Orca route on frame 11017. Both boats were idle 4.12 units
from the goal at frame 13124. Direct destruction credited 1006. The Orca
run did not display 1006. Logs in build/dev312-ci/late-direct-16-6Swelq
and late-orca-16-hRlgsp recorded 3684 and 291 player health refills
respectively after reload. These assisted tests establish scripted travel,
not survival or ordinary mission completion.

Without the route and refill options, direct, orca and orca-save reproduced
withdrawal starts at frames 60, 1226 and 1104. The latter saves halfway
through the strike timer. Early withdrawal still stopped short from the
beach in all three runs. See build/dev312-ci/fixed-*/host.log. Both
canonical builds reused the dev211 validation log. All five dev312 runs
used a freshly linked sanitized host with isolated saves. ARM logs are
local-builder/logs/a35-dev311-20261218-093358-build.log and
local-builder/logs/a35-dev312-20261218-094010-build.log.

## Dev311 cannon and withdrawal investigation

Steam M03 supplies two distinct cinematics. In the direct kill path,
RMV_Test_Big_Gun_Turning attaches X3C_Bigguns2. Test_Cinematic runs its
frame-zero 2450 event synchronously, ordering withdrawal at priority 100
before the cannon sends CANNON_KILLED. The gunboat then reset priority
100, canceling its own withdrawal. In build/dev311-ci/direct-16-NH1YEn
objective 1006 was accomplished, but action 40 was already inactive on
frame 60 and the distance grew from 475.628 to 507.819 units. Dev311
limits the reset to the priority 90 combat order.

The Orca branch uses the two shore SAMs, 300058 and 300059. Both have
retail kill triggers targeting 1100002 with 2000,2000. With the player
at the beach the cannon was hibernating from frame 60 through 2249 in
orca-16-GJJYy2. Its observer timer could not advance. Waking only the
cannon at frame 61 in wake-16-d6M5cu made X3C_Bigguns issue withdrawal
at frame 1228. Both diagnostic runs used player health refills. The host
wake override was removed. Dev311 prevents cannon hibernation only when
the original two-second strike timer is armed. The cinematic destroys
the cannon at script frame 500. The Orca path sends 306,1 without the
direct kill's 306,3, so the test does not require a visible bonus objective.

Fresh host CAMPAIGN_RESUME runs at 16 ms with A31_HOST_M03_CANNON set
to direct, orca or orca-save all observed the cannon disappear and the
gunboat move under action 40 without refills or a host wake override.
Direct destruction credited 1006 and retained withdrawal from frame 60.
The stationary player died later at frame 1948. Killing both SAMs on
post-load frame 60 triggered withdrawal on frame 1226. Killing them 62
frames before saving triggered it at post-load frame 1104. Logs under
build/dev311-ci in fixed-direct-16-acwfeX, fixed-orca-16-wb6BQw and
fixed-orca-save-16-NIy9E3. All three runs induce damage from the beach.
The boat stopped closing distance about 408–414 units short while its
withdrawal order was active. These tests verify dispatch and initial
movement only. They do not establish an unobstructed route from the beach.

In extended assisted runs the host entered the retail village and cannon
zones, waited for both arrivals, then inflicted damage. Both boats reached
the authored exit radius of five units. Direct destruction left the boat
idle 4.12 units from the goal in late-16-w8EnoG. In lateorca-16-GZ1OGU
the boat completed action 40 at frame 11207 but its combat timer then
reissued action 0. By frame 13124 the boat had sailed back 117.602 units
from the goal. The first arrival-only assertion missed the regression.
The Orca cinematic uses Destroy_Object without calling the cannon's Killed
callback. Dev312 sets the existing saved cannon_killed flag on withdrawal
and requires the boat to remain idle within the exit radius at the end.

## Dev310 offshore navigation

At a fixed 16 ms step, entering Steam zone 1100000 on dev309 issued a
village order at frame 240. At frame 241 the boat was inactive with
pathfinding enabled and about 252 units remaining. It was still inactive
at frame 299. No callback reason was captured. Created and Timer_Expired
already use direct steering. Custom and Action_Complete now use it for
the same offshore routes, including withdrawal. Speeds, priorities, timer
cadence and destinations are unchanged. The staged callback fixture
failed before this change and passed afterward.

Host CAMPAIGN_RESUME with M03.mix, A31_HOST_REPLAY_FRAME_MS=16,
A31_HOST_M03_ROUTES=1 and A31_HOST_M03_GUNBOAT=1 places the player inside
the village zone and lets ScriptZone dispatch Entered. After the reload
the village order is still active. The player then enters cannon zone
1100001 or, with A31_HOST_M03_ALT_CANNON=1, zone 1100014. Both runs kept
the new order active through the next frame and a target death, and the
boat closed distance by frame 599. Neither run refilled health. Logs in
build/dev310-ci under route-16-arHXD9 (before), route-16-9a39qE and
alternate-16-nooqmd (after).

For longer travel use A31_HOST_M03_ROUTES=1 and A31_HOST_M03_ARRIVALS=1
at 32 ms without the induced target kills. The boat reached the village
at post-load frame 1800. The stationary player died at frame 87, so
the next trigger could not fire in arrival-32-wdCERM.

With A31_HOST_M03_ROUTE_REFILL=1 the host replenishes a living player's
health only after reload. At 32 ms in refill-32-7MOiVY the player died
before saving. At 16 ms in refill-16-wTu5VJ health and shield restored
at 100 and 70. The engine steered the boat within three units of the
village destination on frame 4067. The probe then placed the player in
zone 1100001. The boat reached the cannon destination on frame 7047.
All 9375 post-load frames ran under host sanitizers with 451 refills.
This verifies navigation only. No forced movement of the boat or direct
script calls were used. The ARM package contains no host probes.
Canonical log in local-builder/logs/a35-dev310-20261218-092303-build.log.
The build reused the dev211 validation log. Route tests used fresh links.

## Dev309 gunboat event dispatch

Steam M03 has four RMV_Trigger_Killed bindings to 1100003 with 7000,7000.
The staged controller used to issue an unconfigured movement order after
counting a death or resetting on cannon destruction. The callback regression
failed before the patch. Only the configured village and cannon orders now
enter transit. The UBSan fixture also covers the four-kill firing cutoff,
withdrawal and destruction.

Run the dev308 moving CAMPAIGN_RESUME diagnostic with A31_HOST_M03_GUNBOAT=1.
The host applies lethal damage to one bound target on frame 300 of each
cycle. A temporary observer counts synchronous messages before detaching.
Units 300056 and 1144679 each delivered one message. The boat retained
(-81.55, -267.27) and speed both times. Player state matched on reload
and objective mask reached 3 at post-load frame 1309. Sanitizers passed.
This tests induced kills during the briefing. Later route completion and
physical results remain unverified.

Local evidence in build/dev309-ci/boat-16-eZClHP/host.log and
local-builder/logs/a35-dev309-20261218-091417-build.log. The canonical
build reused the dev211 host validation log. The M03 run used a fresh link.

## Dev308 host survival comparison

The 16 ms stationary rerun logged fatal damage from Nod_Minigunner_0 at
post-load frame 1133 as the final conversation ended. A two-second left
strafe moved 5.74 units but still ended in a minigunner kill at frame 1177.
With the dev307 settings plus `A31_HOST_RESUME_DAMAGE=1` and
`A31_HOST_M03_STRAFE=1`, the host drives the original joystick sliders
right and left every two seconds for 24 seconds after reload, then releases.
No damage, player position, AI or objective overrides are used.

All three 16 ms runs moved 12 units by two seconds, resumed M03CON039,
entered M03CON001 at frame 242 and M03CON012 at 798, then reached both
objectives alive at 1309. Two players died later at 1609 and 1863.
This resolves the survival comparison for the opening callbacks. The rest
of the mission remains open. Logs under `build/dev308-ci/{final,strafe,evade}-*`.

## Dev306 physical entry and dev307 host briefing evidence

Dev306 replay reached M03CON039 on Vita before the tester route returned to
M02. Zero objectives at that point agrees with the original script.
The rest of M03 and natural campaign progression remain unverified on Vita.

Set `A31_HOST_M03_BRIEFING=1` and `A31_HOST_REPLAY_FRAME_MS` on the ASan
interactive host executable with isolated user, cache and mods roots and
`M03.mix CAMPAIGN_RESUME`. The probe samples action IDs 100039, 100001,
100012 and objective IDs 1000 and 1001. It saves at 600 frames, checks the
restored phase and observes another 32 simulated seconds. It rejects an
out-of-order phase or death before both objectives appear. It does not check
audio fidelity or the precise playback position within a conversation.

| Step in ms | Conversation at save | Both objectives visible after reload | Result |
| --- | --- | --- | --- |
| 20 | M03CON039 | frame 928 | Passed |
| 33 | M03CON001 | frame 328 | Passed, player died later at 633 |
| 50 | M03CON012 | frame 15 | Passed, player died later at 100 |
| 16 | M03CON039 | frame 1041 | Failed, player died at the transition |

Unattended runs under ASan and LeakSanitizer are in `build/dev307-ci/final-*`.
Host executable SHA-256 `6a2b371d737b558d89d6cf0ce052489154e764fb115939492a66e3dd9d6c4808`.
The 16 ms route needs a controlled survival comparison. No native script changes.

## Earlier static trace

Evidence class: host Python readers over unchanged Vita3K retail data
(`M03.mix`, `always.dat`, `always.dbs`) plus staged source
(`staging/scripts/Mission03.cpp`, line numbers include the selected patches).

## Completion owner

`Mission_Complete(true)` has exactly one live owner in retail M03:

- `M03_Mission_Complete_Zone` (Mission03.cpp:5920-5947). It calls
  `Commands->Mission_Complete(true)` at :5944 the first time anything enters the
  zone. In `m03.ldd`, the zone is level object **2000817**. Nothing in the
  script requires any objective to be finished.
- `M03_Outro_Cinematic` (:1273-1317) is defined, along with its "Finale
  Controller" → `x3_finale.txt` path, but it is **not bound** in `m03.ldd`,
  `m03.lsd` or `objects.ddb`, and nothing attaches it at runtime. This is dead
  in the retail game, so objective 1010 never receives `310,1` there. That
  matches original behavior; it is not a port defect.
- The failure owner is `M03_CommCenter_Arrow` (:6075-6145, object 2009818). If
  the Comm Center (1150002) or the power plant dies before the MCT is poked, a
  4 s `MISSION_FAIL` timer calls `Mission_Complete(false)` (:6095).

`Mission_Complete` goes to the original `CombatManager::Mission_Complete`
(staging/combat/scriptcommands.cpp:1970-1973). Shared campaign continuation is
described in `reports/SINGLE_PLAYER_COMPLETION_WIRING.md`.

## Objective chain (controller 1100004)

The level binds four scripts to 1100004: `M00_Put_Script_On_Commando`,
`M03_Initial_Powerups`, `M03_Objective_Controller` and `M03_Objective_Tracker`.
Custom events of type 300..312 map to objective IDs 1000..1012, and the
parameter selects the action: 1 complete, 2 fail, 3 add, 4 unhide (:185-197).

| Step | Sender (evidence) | Effect |
|---|---|---|
| Intro | `M03_Intro_Substitute` starts M03CON039 after 8.5 seconds. M03CON001 and M03CON012 completion send 300,3 and 301,3 | Adds 1000 "Locate Comm Center" and 1001 beachhead |
| Beach | gunboat 1100003 `M03_Gunboat_Controller_RMV` (:820), `x3b_hoverxplode.txt` → 1212283/1212284 | Completing 1001 drops a power-up and sends gunboat `2000,1` (:634-651) |
| Village and shore objectives | `M00_Trigger_When_Killed_RMV` observers 6004095 and 6004244 send `302,1`. Observers 6004089 and 6004083 send `304,1`. The separate `M03_SAM_Site_Logic` callback creates the replacement visual. | The objective controller receives the 1002 and 1004 counter events. The cinematic scripts send `306,1` separately. |
| Base entry | type `300,1` → `Complete_Mission_Objective(1000)` sends `BASE_ENTERED` to 1150002 (:524-528) | Comm Center stops self-healing (:6188-6201) |
| Con yard | zone 1144636 `RMV_Trigger_Zone 1100004,308,3` | Adds 1008 "Access mainframe" (:431) |
| Terminal | 1100009 `RMV_M03_Comm_Center_Terminal::Poked` sends `308,1` (:1339) and starts M03CON008; `M03_Mct_Poke` sends `MCT_ACCESSED` to 2009818 (:6166) | When the conversation ends: `SAKURA_DOGFIGHT`, `Grant_Key(5)`, creates "Boss" (:1349-1367) |
| Sakura | "Boss" preset (objects.ddb) carries `Sakura_Killed` (:1235) | When killed: creates "Sakura Crash Controller" (`x3d_sakuracrash.txt`, always.dat) |
| Volcano | `x3d_sakuracrash.txt` frame 356 `Send_Custom 1001001,500,500` | `RMV_Volcano_And_Lava_Ball_Creator` (object 1001001) starts M03CON010, "Volcano Controller" and the lava timer (:1395-1432) |
| Escape | M03CON010 ends → `310,3` (:1439) | Adds 1010 "Escape" (:449-458) |
| Comm Center destroyed | `M03_Comm_Killed` (1150002) → `COMM_KILLED` → 2009818 | With the MCT accessed: `312,1`; otherwise fail (:6113-6143) |
| **Exit** | player enters zone 2000817 | **`Mission_Complete(true)`** (:5944) |

### Lava balls

Timer 1001 picks one of the presets `LavaBall01`..`LavaBall20` and re-arms
itself every 5-7 s (:1442-1563). The index is clamped to 19, and `++x %= 20` is
well defined in C++11. All 20 presets exist exactly once as named records in
`always.dbs:objects.ddb`.

## Retail name resolution audit

A host reader extracted every non-comment string literal in Mission03.cpp
(184 references) and checked each against the unchanged retail archives:

- **Preset names, 63 `Create_Object` + 1 `At_Bone` + 8 explosions:** all
  present in `objects.ddb`. This covers LavaBall01-20, Finale/Sakura
  Crash/Volcano Controller, Boss and Invisible_Object.
- **37 runtime `Attach_Script` names:** all present in the retained live host
  registry (`reports/generated/sweeps/host_script_registry.json`).
- **Level-authored bindings:** 549/549 registered, 0 unregistered
  (`live_script_bindings.json`). The one shape lead is `M03_Killed_Sound`,
  which has one value against two descriptors. Its second parameter falls back
  to the original empty-string → 0 behavior, which is not progression-relevant.
- **Cinematic text files:** all 12 referenced ones are present. X3C_Bigguns,
  X3C_Bigguns2, X3I_GDI_Drop_PowerUp, X3I_TroopDrop1, A-10_1..6 and Orca_1..6
  live in M03.mix or always.dat.
- **38 `Create_Conversation` names:** all present in `conv10.cdb` or the level
  data.
- **Two sound names miss an exact match. Both are cosmetic and behave the same
  as on retail PC:**
  - `earthquake_large_01` (:5540) resolves to `Earthquake_Large_01` because the
    original `Find_Named_Definition` compares with `stricmp`
    (staging/wwsaveload/definitionmgr.cpp:196).
  - `Explosion_Large_07` (:4159): the retail definition name carries a trailing
    space (`"Explosion_Large_07 "`). The lookup misses on PC too, so no sound
    plays. No change was made.

## Pointer-in-int exchanges

Three exchanges pass the address of a stack `int` through the 32-bit custom
event parameter (`port/patches/scripts-a35-host-m03-pointer-exchange.patch`).

- The Vita preprocessing keeps the original `(int)&x` / `(int *)param`. ILP32
  makes this lossless.
- The host-only token wrapper `renegade_script_pointer_exchange.h` exists only
  under `RENEGADE_HOST_ABI_TEST`. No CMake or build script defines that for the
  ARM target, so no host-width assumption leaks into the Vita build.

Why the exchanges are safe on Vita:

1. **Delivery is synchronous.** `Send_Custom_Event` with `delay <= 0` walks the
   observers and calls `Custom` directly (scriptcommands.cpp:650-673). The
   stack object outlives the receiver. None of the three exchanges uses a delay.
2. **The receivers only test for NULL or write through the pointer.** No
   receiver range-checks the parameter. Vita user stack addresses can have bit
   31 set, which makes them negative as an `int`, and that is harmless here.
3. **Collisions were audited.**
   - 5000/6300 are sent only obj→obj at :5881-5892. The sender is
     `M03_Area_Troop_Counter`, which shares object 1144444 with the receiver
     `M03_Reinforce_Area`; the level binds both there. The other 5000 receivers
     (`M03_Tailgun_Fodder_Zone` :4105, objective controller :200) only compare
     values.
   - The constants `UPDATE`, `BASE`, `INLET`, `BEACH` and `ENTERED` are all in
     the 40000 range and cannot alias 3000/5000/6300.
4. **The 3000 escort exchange (:3586-3593 → `M03_Commando_Script` :3094) is
   unreachable in the retail game.** Correction (2026-10-07 full audit):
   `M03_Commando_Script` *is* live. `M03_Initial_Powerups` on 1100004
   attaches it to the star (:3049). The sender, `M03_Chinook_Spawned_Soldier_GDI`,
   is the dead side. Only `M03_Chinook_Drop_Soldiers_GDI` attaches it, on a
   type >4000 custom. That script is not bound anywhere, and
   `X3I_TroopDrop1.txt` sends its `4001` events to 1140011, which does not
   exist in M03. No other M03 sender targets the star with type 3000. The
   other 3000 senders (:1015-1021 → 1000001..3, absent; :3559; the
   `RMV_Trigger_Zone`/`RMV_Trigger_Poked` level bindings → 1122334/1141141)
   reach receivers that only compare or range-check values (:3406, :4012).

## Defects found and fixed

None. The trace found no Vita-path defect blocking the
start → `Mission_Complete(true)` chain, so no source or patch change was made.
Earlier selected fixes that touch M03-adjacent code remain in place:

- the host pointer exchange
- the RMV engineer dead-pointer round trip
- cinematic dispatch, timing and lifetime patches
- script-timer save admission

## Risks (open)

- **No runtime evidence.** This is unbuilt metadata analysis. Native
  cinematics, lava-ball physics, Sakura's VTOL AI, the conversation callbacks
  and zone `Entered` delivery have not run on Vita3K or hardware.
- **Ordering-dependent failure.** Destroying the Comm Center or power plant
  before poking terminal 1100009 fails the mission by design. Testers must poke
  the MCT first.
- **Performance and memory.** The volcano phase runs the lava timer, ash
  weather, camera shake and "Volcano Controller" together. This phase has not
  been measured.
- **Possible soft locks.** The Sakura chain depends on the "Boss" VTOL dying
  and on frame 356 of the crash cinematic. If the cinematic stalls, the volcano
  chain and the Escape objective never start. Zone 2000817 still completes the
  mission, but its placement relative to objective target 1213908 was not
  derived.
- **Save/load.** Correctness after a mid-mission save (custom timers, lava timer
  re-arm, the `already_entered` flag) has not been tested.

## Physical test route

1. New campaign → M03, or a direct M03 entry if the profile allows it. Confirm
   the intro cinematic finishes and objectives 1000 and 1001 appear.
2. Clear the beach and destroy the village and shore SAMs. Power-up drops
   should appear, and the gunboat should come in.
3. Enter the Nod base. The con-yard zone should add objective 1008.
4. **Poke the Comm Center terminal (MCT) first.** Watch for the M03CON008 audio
   and the Sakura dogfight music.
5. Kill Sakura's VTOL. The crash cinematic should play, followed by the volcano
   (ash, rumble, lava balls every ~5-7 s), M03CON010, and the Escape objective.
6. Destroy the Comm Center (1150002). Expect no mission-fail message.
7. Follow the Escape marker and enter the exit zone (2000817). Expect the
   mission-complete screen and continuation to M04.
8. Return the runtime logs, the flight recorder, any `psp2core` dump, and a
   frame-time sample from the volcano phase.

## Full audit (2026-10-07)

Scope: M03 scripts in `staging/scripts/Mission03.cpp`, excluding `M10_*`, plus
the shared helpers and commands they reach. Inputs were the unchanged Vita3K
retail data, a fresh `tools/audit_mission_content_bindings.py --map M03.mix`
receipt (private `build/`), the retained `live_script_bindings.json`,
`live_script_parameters.json` and `script_parameter_reads.json`, and an ARM
`-fsyntax-only` pass of the patched file. Nothing was built, launched or run.
Line numbers refer to staged lines after all patches.

### Results by area

1. **Bindings and parameters.** 549/549 bindings are registered:
   81 definition, 438 persisted, 30 spawner, 0 unknown. 313 have an equal
   parameter count. 235 are one empty value against a `""` descriptor, which
   is benign. The single short binding is the known `M03_Killed_Sound` (`"0,0"`
   against 2 descriptors on most bindings). `Get_Parameter` returns `""` for
   index -1 or an out-of-range index (scripts.cpp:444-450), so the absent-name
   reads are safe: `Killable_ByNotStar` in `M00_Damage_Modifier_DME` and
   `Offset` in `M00_Play_Sound_Object_Bone_DAY`. Both behave as on retail PC.
2. **Events, timers and IDs.** Of 134 literal `Find_Object` IDs, 114 are
   serialized in `m03.ldd`/`m03.lsd`. The misses are all NULL-safe no-ops and
   match retail:
   - 600042/600056-600065 and 600067-600071 are `Destroy_Object` targets in
     the announce controllers.
   - 1141168 is the `M03_Commando_Script` tailgun hack.
   - 2016365 is a `Join_Conversation` participant.
   - 1000001-1000003 are gunboat 3000 sends.
   - 1140011 is the `X3I_TroopDrop1.txt` `Send_Custom` target.

   The 100018 (M06) and 2000010 (M09) hits are comments or guarded code.
   Spawners 2018880 and 2018881 are present. Every progression custom has a
   bound receiver:
   - intro `300,3`/`301,3`
   - big guns `306,1`
   - hovercraft `600` → 1212283/1212284
   - crash `500,500` → 1001001
   - `310,3`
   - the `COMM_KILLED`/`MCT_ACCESSED` and 2009818 pair

   Timer IDs are self-scoped and checked.
3. **Retail names.** No new progression miss. New retail-identical misses:
   `M03_Initial_Powerups` gives "Shotgun/Sniper/Remote Mine Weapon 1 Clip PU",
   and none of the three exists in `objects.ddb` or the M03 overlays. The
   original `Give_PowerUp` logs and skips them (scriptcommands.cpp:1985-1990).
   The paradrop models and animations (X5D_Chinookfly, X5D_Parachute,
   X5D_Box01-03, H_A_X5D_ParaT_*) are present in always.dat, and `cave_lift`
   is present in M03.mix. Global weapon eject and muzzle-flash definition IDs
   2163-3413 are not located. They are shared by every map and not M03-owned.
4. **Crash review.** Mission03 dereferences no raw pointers outside the three
   pointer exchanges. Every other access goes through `Commands->`. All but
   five commands null-check their `GameObject*` arguments. The five unchecked
   ones are `Create_3D_Sound_At_Bone`, `Create_3D_WAV_Sound_At_Bone`,
   `Monitor_Sound`, `Create_Sound` (the creator is optional) and
   `Innate_Disable`/`Enable` (these delegate to a checked function). The M03
   calls to the unchecked ones pass the callback owner, or the result of
   creating a present preset.

   Bounds checked:
   - SAM ignore list (<10)
   - lava-ball switch (clamped to 19)
   - `exploc[Get_Int_Random(0,15)]` (the helper clamps to the maximum)
   - flyovers[17]
   - announce controllers: every branch that sends `play_klaxon` sets
     `klaxon`, and `sound` indices are within 19/28/15
   - `M03_Beach_Radio` conv[3]
   - Reinforce_Area 8000 params (0..2 from the level)

   The `% target_count` divisor is ≥3 or set to 1000, never 0. The 5000/6300
   receivers in `M03_Reinforce_Area` write through the parameter without a
   NULL check. Only same-object synchronous sends reach them. The only other
   5000 senders target 1100004, which compares values, and 1141168, which is
   absent.
5. **Objective chain.** The chain is unchanged and intact. Exit zone 2000817
   runs `M03_Mission_Complete_Zone` → `Mission_Complete(true)`. 1100004
   carries the controller, tracker and initial power-ups. The terminal
   1100009 carries `M03_Mct_Poke`, `RMV_M03_Comm_Center_Terminal` and
   `RMV_Trigger_Poked`. 1150002 carries `M03_Comm_Killed`. Volcano 1001001,
   Sakura `Boss` → crash controller, `DLS_Volcano_Active` 1300001.
6. **Port patches on Mission03.** Three patches touch the file:
   - `scripts-a35-host-m03-pointer-exchange.patch` is host-only under
     `RENEGADE_HOST_ABI_TEST`. The ARM build keeps the original `(int)&`.
   - `scripts-a36-m03-save-variable-ids.patch` (count2 ID 2→3) is correct.
   - `scripts-a36-m03-paradrop-param-buffer.patch` is new.

### Defect fixed

- **Mission03.cpp:4712-4713 (`M03_Chinook_ParaDrop::Created`)**, high
  severity (stack overflow on the beach/inlet path).
  `char params[10]; sprintf(params,"%d",Get_ID(obj))`. The owner is always a
  runtime-created `Invisible_Object` from `M03_Beach_Reinforce` (2018061) or
  `M03_Inlet_Nod_Reinforcements` (1141180), so its ID is a dynamic ID
  (≥1500000000, networkobjectmgr.h:58). Formatting it writes 11 bytes into a
  10-byte buffer. Fix: `port/patches/scripts-a36-m03-paradrop-param-buffer.patch`
  (16 bytes, `snprintf`), registered after the M03 save-ID patch. It applies
  at zero fuzz, staging exited 0 with 526 patches, and ARM `-fsyntax-only`
  exits 0. Output text is unchanged.

### Deferred or open (no change)

- **Announce controllers.** The three announce controllers on
  1100009/1150003/1144606 dispatch on `param` only, not on `type`. `sound` and
  `klaxon` are uninitialized until the first `pick_sound`. Any external custom
  event with param 23 or 24 that arrives before then would index with garbage.
  No such sender was found in M03. This is original behavior and is left
  as-is.
- **Re-attached commando script.** `M03_Commando_Script::Destroyed` →
  `12176` re-arms `M03_Initial_Powerups`, which re-attaches the script and
  re-grants keys. This is original behavior. Save/load and respawn interaction
  is unmeasured.
- **Runtime evidence.** The paradrop, the `Create_3D_Sound_At_Bone` lifetime
  and the conversation callbacks still need Vita3K and physical runs. Nothing
  here proves runtime or visual correctness.

## Soft-lock hunt (2026-10-07)

Scope: `M03_*` scripts, `Sakura_Killed`, `RMV_M03_Comm_Center_Terminal`,
`RMV_Volcano_And_Lava_Ball_Creator`, `DLS_Volcano_Active` and the M03
cinematics. The `M10_*` scripts in Mission03.cpp were left alone. Evidence
class: staged source plus read-only host parsing of the unchanged Vita3K
retail `M03.mix`/`always.dbs`/`always.dat`. Checks run: ARM `-fsyntax-only`
of the patched file (exit 0, 139 warnings, the same count as the unpatched
file) and host `tools.test_m03_pointer_exchange` plus
`tools.test_custom_event_delivery` (OK). Nothing was built, launched or run on
a device. Line numbers are staged lines after all patches.

### Completion path and conversation key flags

- `Mission_Complete(true)` has one owner: star-only zone 2000817 (definition
  519, `check_stars_only`) at (-298.3, 78.2, 6.3), :6033. No objective gates
  it. The only locked door between the base and that area is the key-6 door
  (definition 328960015) at (-159.8, 61.7, 8.8). Key 6 comes only from
  `Sakura_Killed::Killed` (:1358). Sakura's "Boss" is created only when
  M03CON008 ends (`RMV_M03_Comm_Center_Terminal`, :1430-1456). M03CON008 is
  started by the first star poke of terminal 1100009. Basement doors use
  keys 1/2 (key-1 door at (-102.8, 33.7, -2.0), under the Comm Center at
  (-104.2, 38.3)). Key 1 comes only from officer 1144682's `Level_01_Keycard`
  drop (:4732).
- Key flags from `m03.ldd` (`ConversationClass` `VARID_ISKEY` = 13). **Key:**
  M03CON001-008, 010, 012 and 026. **Not key:** 009, 011, 013-025, 027-054
  and 061-068. M03CON008 and M03CON010 are key, so `Start_Conversation`
  never pre-empts them, and their handlers ignore the reason. A later key
  conversation stops them through `ConversationMgrClass::Think` with ENDED,
  which still notifies the monitor. The hard chain has **no reachable
  conversation drop**.
- Sakura can be finished only by star damage (`Damaged` heals below 5 HP for
  other damagers). M03 places no drivable vehicle and creates none at runtime
  (only the AI gunboat, harvester and turrets), so a vehicle damager cannot
  occur.
- `Level_01_Keycard` never expires. `PowerUpGameObj::Expire` is reached only
  through the script command, and M03 never calls it.

### Fixed (one patch per issue, registered after the M03 paradrop patch)

Each fix stores state in a new saved controller variable on 1100004 (ids
9-12). Saves without those ids load with the flag clear, which is the
original behaviour. On the normal ordering the new branch is never taken.
Staging: 548 ordered patches, zero fuzz, exit 0.

| Patch | Issue | Site | Reachability | Severity |
|---|---|---|---|---|
| `scripts-a38-m03-keycard-objective-late-add` | Keycard pickup (307,1) arrives while key conversation M03CON004 still plays, before its end callback adds 1007 (307,3). The completion is dropped and primary 1007 stays pending. | add :458-470, complete :637-640 | Plausible: officer already dead near the basement-door zone (2013086/2013087). Killing the officer *during* M03CON004 is safe, because M03CON005 (key) stops M03CON004 with ENDED first. | Medium (primary objective) |
| `scripts-a38-m03-mainframe-objective-late-add` | Terminal poke (308,1) before any 308,3. Zones 1144502 and 1100005 delete themselves through their own `RMV_Trigger_Zone` on the same entry, so the M03CON003 → M03CON002 → 308,3 callback chain and the 2 s M03CON002 timer never run. After a west-elevator entry, 308,3 comes only from con-yard zone 1144636 (x = -131.7, between the elevator and the key-6 door). | add :484-496, complete :642-645 | Plausible: elevator to Comm Center, poke, then cross 1144636 heading west. Placement relative to the elevator exit is not derived. | Medium (primary objective) |
| `scripts-a38-m03-shore-sam-objective-late-add` | Both shore SAMs (300058/300059, 304,1) die before key conversation M03CON026 (zone 1100007/1100015) ends and adds 1004. | add :127-140, count :683-686 | Reachable: SAMs killed from range or by the gunboat (`cannon_targets`) before the zone, or during the conversation. | Low (secondary objective) |
| `scripts-a38-m03-village-sam-objective-late-add` | Both village SAMs (300056/1100020, 302,1) die and M03CON020 finishes before zone 1100006 → `M03_Chinook_Fodder_Creator` sends 302,3 (add). | add :421-433, report :161 | Reachable: SAMs killed by the gunboat at the village or from range before the zone. | Low (secondary objective) |
| `scripts-a38-m03-village-sam-report-fallback` | Completion of 1002 is only the end callback (100020) of **non-key** M03CON020 (:661). A key conversation that is playing (M03CON026 or M03CON005) pre-empts it before `Monitor_Conversation`. | timer :666-669, :325-328, `Report_Village_Sams` :734-743 | Narrow: the second village SAM dies while a key line plays. 30 s fallback; the two-remark conversation reports first on the normal path. | Low (secondary objective) |

### Unreachable, retail-identical or deferred (no change)

- **Intro chain (`M03_Intro_Substitute`, :3837).** Objectives 1000 and 1001
  are added only through the end callback of non-key M03CON039, started by
  an 8.5 s timer. The chain is M03CON039 → M03CON001 → 300,3 → M03CON012 →
  301,3. No level, preset or cinematic data in `M03.mix`, `always.dbs` or
  `always.dat` references `x3_intro.txt`, so this chain is the only adder.
  That corrects the "Intro" row of the objective-chain table above.
  Pre-emption needs a key conversation within the first 8.5 s, and
  none can start that early (all key lines are base, cannon or terminal
  lines). Unreachable.
- **1000 / BASE_ENTERED on the west route.** The zone self-deletion above
  also drops conv-3's 300,1. After an elevator entry, 1000 completes and the
  Comm Center becomes damageable only when con-yard zone 1144636
  (`M03_ConYardSeen`) is crossed. The designers suppress that zone through
  900 from the east zone 1100005. Retail-identical. It is left alone because
  a fix would move 1000's completion earlier on the west route. Needs a
  route check on Vita3K.
- **Gunboat killed by anything except the shore cannon.** No
  `GUNBOAT_KILLED` is sent, so 1001, 1002 and 1004 are neither failed nor
  completable: 302/304 are dropped while 1100003 is gone (:203), and
  `M03_Beach_Scenario_Controller` needs the gunboat. This is a design rule
  (protect the gunboat), and the gunboat carries `M00_Damage_Modifier_DME`.
  Deferred.
- **Escape 1010.** Its only completer (310,1) is the unbound
  `M03_Outro_Cinematic`. This is retail-identical, and the exit zone
  completes the mission anyway.
- **Keycard placement.** `Level_01_Keycard` is created at the officer's
  death position + 0.5 m and has no alternative source, so a drop in an
  unreachable spot cannot be recovered. Retail-identical. Officer placement
  was not derived.
- **Key 5 revoke.** `Grant_Key(STAR,5,false)` (:1451) locks the east key-5
  door (-47.4, 44.4) after M03CON008. The exit route runs west through the
  key-6 door. Retail design.
- **Commando re-arm.** `M03_Commando_Script::Destroyed` → 12176 →
  `M03_Initial_Powerups` re-grants key 5 only to a live star. The star is
  destroyed only on death or teardown, so no live star is re-armed.
  Unreachable.
- **Counters.** The beach counter has exactly four senders (1144677, 1144448,
  1144731, 1144732; `RMV_Trigger_Killed`). The SAM counters have two senders
  each. None filters on the killer (`M00_Trigger_When_Killed_RMV` fires on
  any `Killed`). No undercount except the gunboat rule above.
- **Save/load.** Keys persist in `SoldierGameObj::KeyRing`. The runtime "Boss"
  and the active M03CON008 monitor are saved and relinked. Loading while
  M03CON008 plays delivers INTERRUPTED to the old world's terminal script
  during `Release_Level`, which creates a Boss that `Destroy_All` removes.
  This is retail-identical.

Physical signature for the fixes: an objective that is added already
accomplished prints a new-objective line followed by a status-changed line in
the same frame. If 1002 is reported by the fallback timer, the
`M03CON020` transition-end record has no kind-3 observer call, and 1002
becomes accomplished 30 s after the second village SAM dies.

## Follow-up fixes (2026-10-07)

Scope: four follow-ups from the soft-lock hunt, limited to the `M03_*` scripts
(the `M10_*` scripts in Mission03.cpp were not changed). Evidence class: staged
source plus read-only host parsing of the unchanged Vita3K retail `M03.mix`
and `always.dbs`. Nothing was built, launched or run on a device.

Checks:

- Staging exits 0 with 573 ordered patches. The three new patches apply
  with zero fuzz and no offset.
- ARM `-fsyntax-only` of the patched file exits 0 with 139 warnings, the
  same count as before.
- Host tests `tools.test_m03_pointer_exchange`,
  `tools.test_custom_event_delivery`,
  `tools.test_audit_conversation_gated_objectives` and
  `tools.test_objective_state_lifecycle` pass (27 tests, OK).

Line numbers are staged lines after all patches. These fixes supersede the
"Gunboat killed by anything except the shore cannon", "1000 / BASE_ENTERED on
the west route" and "Escape 1010" bullets in the soft-lock hunt above.

| Patch | Issue | Fix (staged lines) | Normal path |
|---|---|---|---|
| `scripts-a38-m03-gunboat-any-killer-outcome` | Only a shore-cannon kill sent `GUNBOAT_KILLED`. Other killers are reachable: `M03_Beach_Turret` attacks 1100003 continuously, and `M00_Damage_Modifier_DME` (`0.30,1,0,0,1`) only protects it from the star. After such a kill, 1001, 1002 and 1004 can neither finish nor fail. The beach controller needs the gunboat for 301,1, and 302/304 are dropped once it is gone. At HUD priority 99/98/97, the stuck secondaries outrank every primary (96..93), so the default HUD pointer (index 0, `hud.cpp:2054-2088`) stays on the beach or SAMs. | The non-cannon `Killed` branch also sends `GUNBOAT_KILLED` to 1100004 (:1273-1276). The controller (:188-203) then fails the unfinished objectives, which is the cannon outcome. The designers' commented-out `302,2` in that branch shows the same intent. M03CON018 is unchanged. | Unchanged: the gunboat survives, or the cannon kills it |
| `scripts-a38-m03-comm-center-located-at-terminal` | Zone 1144502 starts M03CON003 and deletes itself (`RMV_Trigger_Zone`). The `GameObjReference` monitor goes NULL, so its 300,1 is lost. It also marks 1100005 entered. Crossing 1100005 before con-yard zone 1144636 sends 900 to 1144636 and silences the last 300,1 sender. Primary 1000 then stays pending for the mission at priority 96, above Escape at 93. The Comm Center keeps healing, so tertiary 1012 is unearnable. The exit is not blocked: it needs key 6 from Sakura. | When the mainframe is poked (308,1 → `Complete_Mission_Objective(1008)`), complete 1000 once if it is not already done (:664-668). Terminal 1100009 is the object 1000 points at. The same poke sends `MCT_ACCESSED` (`M03_Mct_Poke`), so the Comm Center becoming damageable cannot start the fail timer. A later 300,1 is skipped after the fallback (:219-222). The flag is a new saved controller variable, id 13 (:69, :85, :102, :600). | Unchanged: on the east route 300,1 arrives before the poke, so the branch is never taken, and repeated 300,1 events behave as before |
| `scripts-a38-m03-escape-objective-at-exit` | 1010 has no live completer, because `M03_Outro_Cinematic` is unbound. The mission ended with Escape pending. | Inside the saved `already_entered` guard, `M03_Mission_Complete_Zone` sends 310,1 to 1100004 synchronously (no delay), immediately before `Mission_Complete(true)` (:6062-6067). If 1010 was never added, this reaches the original "objective not found" no-op. | Mission completion is unchanged. The only addition is one "Escape accomplished" status line |

Supporting facts:

- **Key 20 is cosmetic.** Key 20 is the one granted only while the gunboat
  lives (`M03_Beach_Scenario_Controller`). No door in `objects.ddb`,
  `m03.ldd` or `m03.lsd` uses lock code 20; the lock codes present are 1, 2,
  3, 5, 6, 9 and 10. So a dead gunboat locks nothing.
- **No other conversation zone is affected.** The conversation zones
  2013086/2013087 (conv 4 → 307,3), 2013899-2013901 (conv 7) and 2014713
  (conv 9) carry no self-deleting script. Only 1100001, 1100005, 1100013 and
  1144502 do.

**Conversation gates (item 4).** The audit was re-run for M03 into a private
scratch file against the patched staging. The shared report was not
regenerated. Classes are unchanged: LOW 1, SAFE (key) 8, SAFE (alt path) 3,
NO EFFECT 27, AT RISK 0.

- **The LOW item.** The only LOW item is M03CON020 → 1002 (non-key). It stays
  covered by the 30 s `VILLAGE_SAM_REPORT_TIMER` fallback (:693, :336). It
  does not interact with the gunboat fix. If the gunboat dies after the second
  village SAM, `gunboat2` is already set, so 1002 is not failed. If it dies
  before, 302,1 is dropped and no report is pending.
- **A loss the audit does not model.** The tool marks M03CON003 and M03CON002
  as SAFE (key), but on the 1144502/1100005 entries both callbacks die with
  their zone through monitor or timer-owner deletion. That loss is covered by
  the 1008 late-add and the new 1000 fallback.
- **The alt-path items.** M03CON043 (timer 9998 never started) and both
  M03CON061 gates are dead or have an alternative path.

**Deferred.**

- 1004 can return to pending if M03CON026 ends after a gunboat death, because
  `Action_Complete(2)` calls `Add_Objective` again. The cannon path has the
  same behavior, and M03CON026 starts only while the gunboat lives.
- An Escape objective added after the exit fires cannot happen in practice:
  `PendingCampaignContinue` ends the level.
- Zone positions on the west route (1144502, 1100005, 1144636) were not
  derived.
- All of this still needs a Vita3K and a physical run.

Physical signatures:

- **Gunboat lost to turrets:** M03CON018, then failed status lines for the
  unfinished ones among 1001, 1002 and 1004.
- **West-route poke:** "1000 accomplished" immediately before "1008
  accomplished" in the same frame.
- **Exit:** an "Escape accomplished" line just before the mission-complete
  transition.

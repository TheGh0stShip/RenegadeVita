# Claude integration review · December 28, 2026

## Dev461 follow-up · Two saves from one attempt

The [updated pilot](../DEV461_CAMPAIGN_CONTINUITY.md) checks both saves in fresh processes.
A review found the action text omitted the required key number.
The runner now checks the route's key against the saved player. The
M03 pilot records the actual outcome of three optional objectives.

All 891 archive paths remain present. Of these, 811 match byte for
byte, including 586 of 648 implementation and build files and seven
of 13 routes. Only M03 and M04 routes changed since the dev461 build.
The final assisted 33 ms run recorded 12 wins, 11 handoffs, 12 ranks,
two M07 retries, no teleports and no skipped goals. It restored 54,798
health and armour points and skipped the ending movie. The unassisted
check rejected that run. Four new unassisted attempts stopped before M03.

## Dev461 · Matching the live and reloaded attempts

The [checkpoint comparison](../DEV461_RANK_RECOVERY_AND_M02.md) keeps the running pilot between
the save and the next goal. It verifies the same player and saved
ranks in a second process. A checkpoint can pass its reload check
when the live pilot fails. The runner reports both results and fails
the overall attempt in that case.

All 891 archive paths remain present. The comparison with the original
archive found 813 matching files, including 588 of 648 implementation
and build files and nine of 13 routes. No route changed since dev460.
The assisted run scored 12 missions, handed off 11 times, retried
M07 three times, teleported once, restored 46,828 points, skipped no
route goals and skipped the finale movie. The unassisted verifier
rejected the run.

## Dev460 · What the pilot actually crossed

All 891 archived paths remain present. The [new comparison](../DEV460_ZONE_AND_RANK_RETRY.md)
found 813 exact matches, including 588 of 648 implementation and build
files and nine of 13 routes. The only additional difference from the
dev459 comparison was the test for host-only source guards. All routes
are unchanged from `e396631e`.

The interactive host now records the live player's original zone-entry
event before a script can remove that zone. Eight saved-start attempts
verified both M02 entries. The four fresh runs stopped earlier.
The assisted run saved all 12 ranks, retried M07 once, teleported once,
restored 40,180 points and skipped the ending movie. It failed the
unassisted classification check as expected.

## Dev459 · Isolating pilot recovery from mission progress

The [comparison](../DEV459_PROFILE_RECOVERY.md) retained all 891
archived paths. Of these, 814 matched byte for byte, including 589 of
648 implementation and build files and nine of 13 routes. Three
previously identical profile readers changed since `d7b07ade`.
No route or mission script changed in this candidate.

At 16 and 50 ms on the same saved M02 approach the pilot used to
notice objective 203 completing 8.68 and 6.35 simulated seconds late.
It now checks the live objective during a detour. Three fresh runs
recorded only the pending state. No event was available to act on.

The 33 ms assisted campaign finished 12 missions, 11 handoffs and 12
rank writes without retries, teleports or skipped goals. It restored
47,997 health and armour points and skipped the finale movie. The
runner rejected that log as an unassisted result. The [fresh runs](M01_READINESS.md)
each finished M13 and M01 without assistance. None finished M02.

## Dev458 review of Claude’s saved campaign starts

The [pilot](../../tools/host_a30_definitions/a31_interactive_main.cpp)
passed a level archive to the game even when the loader read a save.
Vita retains the save path. The host now gives both owners the same
source. This exposed a case where the score depended on reopening a
file the player could already have replaced.

From the same M02 checkpoint, the [three comparisons](../DEV458_SAVE_IDENTITY.md)
all earned M02 rank 3 and reached M03. A separate run also passed the
120-frame cold reload. The [eight-hour report](../DEVELOPMENT_2026-12-28_0708.md)
sets out what the assisted and fresh runs establish.

All 891 archived paths remain present. As at `f91ff695`, 817 match
byte for byte, including 592 of 648 implementation files and nine of
13 routes. The host runner had already diverged from the import.
No route changed for this candidate.

## Dev457 review of Claude’s campaign pilot

After a vehicle exit, the [pilot](../../port/developer/campaign_pilot.cpp)
kept the route planned for the old body. In nine private comparisons
the first five walking samples all used the vehicle shape. Returning
both pending requests and releasing that path eliminated all 45
mismatches. Four of nine corrected runs reached 400187 and passed
a cold reload. Three had previously passed. Two of those three
stopped earlier on the corrected version.

The [restart review](../DEV457_RESTART.md) also traced a possible stale filename
through the loader. Three deliberate missed reads reproduced the
fallback on the host. PSTV restarted M03 after death and showed primary 1000 pending in EVA. Four fresh profiles reached M02.
Two reached 405117. None finished M02.

The 891 archived paths remain present. The totals match `6c806da3`
with 817 byte matches, 592 of 648 implementation files and nine of
13 routes. The pilot source already differed from the import.
None of the 13 routes changed here.

## Dev456 review of Claude’s menu diagnostics

Claude’s control survey explored arrows from a changing list selection.
A populated menu exposed three false reports that Delete was unreachable.
Moving from a save to a replay had correctly disabled that control.
The [test](../../tools/host_a30_definitions/host_dialog_controls.cpp)
now restores the row through the original input handling before trying
the next direction. It passed with four controls on the populated list
and three on an empty list. No device deletion was needed.

The [same comparison](../DEV456_LOAD_REQUEST.md) identified a separate
runtime issue. One Cross on the list caused two save checks and two
launch requests. The staged list callback now defers to an existing
request. Back and the replay difficulty dialog passed independently.

All 891 inventoried paths are present. The host survey change accounts for
the difference from `f8aef91e`. Dev456 retains 817 exact files, including
592 of the 648 code, build and tool files and nine of 13 routes. No route
changed in dev456. Three fresh host profiles reached M02 goal 11 and
reloaded the same driver seat. The uneven timing run stopped in M01.

## Dev455 review of saved starts and recovery

The [submission decisions](#submission-review) cover the 213 numbered
submissions in 226 archived patches. The archive also contains 1,504
board records. Rechecking all 891 inventoried paths at `59d07dec`
and in the dev455 snapshot found the same 818 byte matches, including
593 of 648 code, tool and build files and nine of 13 routes. The original
import matched 890 files including all 648 in that group. No route
changed in this update. Hashes measure source continuity. They cannot
show whether a mission is playable.

The [pilot](../../tools/campaign_pilot/README.md#save-after-a-campaign-handoff)
now accepts a saved start and a checkpoint on a later map. Each earlier
map must complete its original handoff. The live player ID and key mask
must match the corresponding native save before simulation. A cold
process can exit normally after mission failure, so the runner checks
the terminal callback as well as player survival. A timeout stays a
failure even if the process exits during cleanup.

The [new trials](../DEV455_LOAD_RECOVERY.md) restored the occupied M02
vehicle after three of six M01 continuations and reloaded M03 from a
separate M02 win. The other three M01 attempts ended in death. Three fresh
profiles each earned M13 rank 4 but exhausted all four retries in M01. The
strict inventory check failed on three standalone M03 starts at 33 ms. PSTV
needed one Quit after cancelling Load Game in both the M03 death dialog and
the M07 mission failure dialog. These results leave a continuous campaign
open. The [remaining beta work](#remaining-beta-work) also requires
handheld input, presentation and sustained play.

## Dev454 review of Claude’s pilot and recovery tools

The archive contains 226 patch files covering all 213 numbered
submissions and 1,504 board records. Rechecking the 891 archived
files against the original import confirmed all 648 code, build
and tool files. At `73e8aedb` all 891 paths remained, with 818
byte matches including 593 code, build and tool files and nine
of 13 routes. Dev454 has the same totals. Moving the refusal record
to the original save function restored the archived bytes of
`a31_gameplay_boundary.cpp`. The campaign log reader now differs.
All 13 routes are unchanged from that parent.

The [new comparison](../DEV454_DEATH_RECOVERY.md) used the imported
pilot with assistance off. One fresh profile retained both ranks,
completed M02 objective 203 and reached the approach to 400192.
It died before arrival. An older checkpoint won M02 with rank 3 and
entered M03 in one process. That run stops at M03 goal 15. These
results leave a continuous unassisted campaign open. The earlier
assisted 12-map run remains useful for finding handoff problems.

The [arrival checker](../../tools/check_m02_approach.py) separates
pilot retries and rejects missing approach markers. Across 23 logs,
the same reported position and all 18 objective rows occurred in
both a successful and an unsuccessful approach. Claude’s pilot
suppresses repeated objective states. These rows alone cannot
explain the different outcomes.

Keep the original player save decision and the newer fixes on main.
The updated reader separates a request from an actual refusal and
identifies the active death or failure popup. An early player state
alone cannot prove what happened to a save. The host pilot stays
out of the player build. The [submission review](#submission-review)
explains why the broader collision and draw-order proposals remain
deferred.

## Dev453 checkpoint and save review

At `a6ceca60`, all 891 archived paths remained present. The comparison
found 819 byte matches, including 594 of 648 code, build and tool
files and nine of 13 routes. The original import matched all 648.
Keep the current routes. The player build excludes the pilot.

After integration at `bed964b0`, 818 files still matched the archive,
including 593 code, build and tool files. All 891 paths remained.
The newly changed file was the gameplay boundary, which now logs
an ineligible quicksave request. All 13 current routes stayed intact.

The [runner](../../tools/campaign_pilot/README.md#save-after-a-campaign-handoff)
now records a checkpoint on the final requested map, re-arms after
retries and checks prior scores, vitals, inventory and ranks. A
symlink to the first route had selected a 27-goal M02 continuation
in place of the full 46-goal map. After correcting that lookup,
two M01 continuations entered the full M02 route. Both ended in
death. Only the corrected runs count.

The verifier now rejects a log with three missing retry admissions
even when the last attempt succeeded. All seven checkpoint logs
passed the stricter check. The archived dev450 run through all 12
missions passed only when identified as assisted.

A fresh profile reached the dam. Three unassisted continuations
from that point completed 203 and retained both ranks. Nine later
attempts stopped before 400192. These [checkpoint results](../DEV453_RECOVERY.md)
are separate from the assisted 12-map run and a full uninterrupted
playthrough. The review also found a gap between player death and
the original popup. Dev453 closes it in the shared save decision.

## Decision

Keep the imported development baseline and the newer main changes.
Use the campaign pilot for both unassisted runs and clearly labelled
assisted checks. The integration carries forward the tutorial objective
fix from 183, the benchmark fix from 184, save compatibility from 189,
a Load Game guard from 195 and the ladder bounds correction from 201.
Dev444 adapts the offscreen depth measurements from 209 and adds checks
for the M08 keycard, prison exit, lift and campaign ranks. Dev445 uses
the pilot to create and replay checkpoints, including a file that
exposed a host-to-Vita save incompatibility. The player configuration
still excludes the pilot.
Beta acceptance remains open for a continuous campaign, player controls,
visuals, audio, recovery and lifecycle on an identified player build.

## Source inventory

The archived working checkout is based on `29d2058d`. Its later work
was imported in `7b057636`. The import changed 892 files, adding 83,664
lines and removing 3,975. A December 28 recheck corrects the earlier
count of 645 retained source, build and tool files to **648**.

For each file in the archived working inventory, the recheck compared
the SHA-256 of the corresponding Git blob contents with the recorded
archive digest. At import, 890 of 891 matched. The sole difference was
the generated source integration report. All 352 files under `port/`,
290 under `tools/`, five under `cmake/` and the root `CMakeLists.txt`
matched. The Git diff for those paths consists of 394 additions, 254
modifications and two deletions. Deleted files have no archived working
copy to compare.

Before the dev448 and dev449 work, `4c962938` still contained all 891
paths. Of these, 827 matched the archive and 64 had changed, including
48 of the 648 build, port and tool files. The later changes include
the pilot, runner, M00, M02, M07 and M08 routes, save handling, input
and targeted tests. Keep those changes. The original import already
contains Claude's work and later fixes have their own evidence below.

A separate SHA-256 inventory checked 891 archived changed or untracked
working files against `5c97a86b`. Of those, 867 matched exactly and
24 differed. None was absent. This inventory excludes generated build
trees and covers file identity, not semantic acceptance.

The differing files cover current save failure notices and preflight,
player-build diagnostic guards, bounded logging, host test closure,
staging receipts, build guidance and newer evidence reports. Preserve
those main changes when considering older submitted patches.

At that checkpoint the campaign pilot implementation, interface, route
template, all 13 route files, runner and survey code matched the archive.
The alternate M04 route also matched the active M04 route. A second
comparison at `7898f077` found 855 of the 891 paths still byte-identical.
The newer changes include escort accounting in `be189613`. This review
further changes lift boarding and the M00 route. The pilot lives in
`tools/run_campaign_pilot.py`, `tools/campaign_pilot/` and
`port/developer/campaign_pilot.cpp`.

The next check at `630de92a` found all 891 paths, 824 unchanged.
Of the 648 source, build and tool paths, 598 still matched. Nine of
the 13 archived routes matched byte for byte. This review leaves
all 13 current routes and the in-game pilot logic unchanged.

## Hardware evidence audit

The archive contains 153 handheld receipts. Of those, 151 have runtime logs
that match their SHA-256 values. Two runtime logs were missing. Forty
verified logs use the dev433 executable. Preserve the private originals.

In those handheld logs, 23 pilot wins span M13, M01, M02, M03, M06, M07
and M11. They all used assistance. Eleven unassisted starts across five
logs have no recorded pilot win. A route can use zero teleports and still
restore thousands of health and armour points.

The archived coordination notes separately describe unassisted M13
progress on PSTV in dev429–431. Those reports have no matching raw logs
in this inventory. The [dev433 prerelease evidence](../../docs/releases/A3.5-dev433.md)
stands separately from those earlier reports.

Two separate dev432 startups cover assisted M03–M07 and M07–M11 score
confirmations. They provide progression evidence in segments. They do not
establish one continuous campaign from a fresh profile.

The dev433 M08 unassisted pilot stalled at goal 7 of 35 near
`PRISON.PRI_01`. Its log recorded 444.8 seconds held up and 97 stops.
This is a reproducible automation lead. It does not by itself establish a
level collision defect or a human player's inability to proceed.

The [M08 restart audit](M08_READINESS.md) also recovered a stationary
comparison. Free VRAM stabilized across eight attributed death restarts.
Three separate moving runs lost between 2,001,472 and 2,629,648 bytes
at their first restart. Keep the moving route open for repeat testing.

Four dev433 M02 runs contain 16 successful alternating A/B quicksave writes.
Durations ranged from 187.124 to 221.160 ms, median 215.655 ms.
Those rows do not show reloads. No inspected archive log contains a complete
natural playback result for the finale movie. That inventory predates
the new [dev445 ending check](M11_READINESS.md).

## Dev452 save and objective verification

The inventory at `2cee244f` retained all 891 paths. Of these, 819
matched the archive, including 594 of 648 code, build and tool files
and nine of 13 default routes. Dev452 changes no default route.

The [M03 checker](../../tools/check_m03_village.py) verifies the
objective table and saved script variables independently of the
pilot's last sampled objective. It rejected mismatched counters,
duplicate controllers and data that merely contained the controller
name. Five later host saves matched. At 16 and 33 ms, normal host
loads of the post-1002 checkpoint reached 1100001 and passed a
360-frame reload. At 50 ms the player died before the marker.

The [PSTV resave](M03_READINESS.md) agreed on all three objectives and
four script fields. The saved inventory differed from its source on
one of 21 values. The host debugger had shown the same change after
load. The optional inventory comparison reports the difference and
returns a failure. No expected value was changed to make it pass.

From the native file, the pilot reached the next marker at all three
steps. Each new checkpoint passed a 360-frame cold reload. The three
idle runs also restored their state, then lost the player before 600
frames. Neither test proves a full mission from spawn.

The [combined recovery test](../DEV452_SAVE_VALIDATION.md) interrupted
replacement while script events and a monitored sound were pending.
All 12 host maps passed. This extends recovery coverage and leaves
the full campaign, hardware performance and presentation gates open.

## Dev451 review of assisted and unassisted progress

The second import check reproduced all 648 code, tool and build matches.
At `6db41646`, all 891 archived paths were present. Of these, 822 were
byte-identical, including 596 of the 648 and nine of 13 default routes.
This work keeps the current pilot and routes. The older Load Game
guard covered selection. The [new menu checks](../DEV451_SAVE_MENU.md)
also cover overwrite, deletion and choosing an empty slot.

The pilot reported a missing M02 target after leaving a lift. Passive
breakpoints on the original callbacks confirmed [entrance 400270](M02_READINESS.md)
in three host runs. The original script had already run by the time the
pilot checked. A missing target on its own still cannot establish entry.

The dev450 player on PSTV completed the scientist sequence from an
unassisted host checkpoint. Two dev451 host runs then continued from
the resulting native save and reached [M03 goal 20](M03_READINESS.md).
Both ended there. A separate M03 checkpoint after objective 1002
exposed an original legacy inventory conversion on three independent
loads. The exact comparison still fails. Ordinary loads continued to
the next marker at two cadences. Keep these results separate from the
assisted 12-mission runs below.

## Dev450 review of the pilot and recovery tests

### How the runner could overstate progress

The old verifier accepted a request for 13 missions against a successful
12-mission log. Its expected list stopped silently at M11. The checker
also lacked an assistance argument. It could accept an assisted run as
evidence for an ordinary run if the ranks and score transitions matched.
The retained logs still identified their actual assistance class.

The [runner](../../tools/run_campaign_pilot.py) now checks the campaign
length, every attempt and restart, the requested assistance, the frame
steps, and the original handoff markers. The score checks require the
previous session to end and save state, followed by the next map
restoring state, vitals and inventory. A checkpoint reload must run
at the nominal fixed step without pilot output.

All three [recorded 12-mission campaigns](#continuous-host-campaigns)
matched their log and rank hashes. The revised verifier accepted all
three as assisted and rejected each as unaided or as a 13-mission run.

### Timing and repeatability

The old runner accepted `--steps 50garbage` and could label identical
variable-step runs as different fixed rates. On M03, specifying
`--step 16 --steps 50 --seconds 10` produced 625 frames and a final
pilot timestamp of 31.20 seconds. The limit had used the nominal 16 ms
instead of the 50 ms actually simulated. The same input now stops at
10,000 simulated milliseconds. Both runs intentionally timed out.
The new limit counts mission frames through retries and excludes time
in the restart menu. This changes only the host harness.

The [uneven M03 test](M03_READINESS.md) restored one native objective
and saved both. Separate [fresh profiles](M01_READINESS.md) still
failed in M01 or M02. No route, trigger or player difficulty was
changed to improve those outcomes.

### Continuous assisted repeat

At 33 ms, the dev450 host recorded 12 wins in 12 attempts, 11 original
handoffs with restored inventories, 12 saved ranks and a return to the
menu. No goal skips or teleports were recorded. The assistance totals
still report **49,035 health and armour points restored**. The host
skipped the finale movie. This run tests campaign progression and
cannot establish normal playability on either device.

| Private result | SHA-256 |
| --- | --- |
| Runtime log | `51ec42755ca20431af32fdc89fa078900ce89488794fd3d760166445a76280ea` |
| Saved ranks | `3fba3563c4addd6f30c4b44bf7bb6a6497474848d794b124fbfc535ca1be15ab` |
| [Interrupted-save probe](../DEV450_SAVE_RECOVERY.md) across all 12 maps | `c724e6e6a10a1386e3b18826726167e6153b6e9ba325365703859899961c645d` |

## Dev449 save compatibility

The PSTV test loaded two legacy 44-byte path records. The native saves
used 40 bytes with deterministic padding. The second session restored
the first save and preserved it while writing the other slot. The host
then loaded both, wrote new checkpoints and verified both in separate
processes. The timing fields changed during the initial PSTV session
and matched between the two native saves.

The pilot exposed a second cross-platform save defect. PSTV loaded its
completed dam save, while the host rejected it before the first frame.
The original path action contains an enum with a different width on
the two platforms. The [targeted change](M02_READINESS.md) reads both
record sizes, writes the established Vita layout and leaves the engine
in charge of saved paths. The rebuilt host restored all six failed
cases. None of those replays made it past 400192.

On the same host, [two of three new profiles](M01_READINESS.md)
reached M02. The furthest passed the dam and 400192, then stopped
before 401102. The separate 50 ms continuation from the pending dam
save repeated the M02 win, rank 3, M03 arrival and goal 15 stop.
Retain both outcomes. A saved route segment can pass when the longer
run still fails.

## Dev448 integration checks

The [PSTV player build](M02_READINESS.md) finished M02 from a separate
late checkpoint. One forward input reached the original score screen.
The briefing completed and control returned on the M03 beach. The
test restored the original profile and saves after checking the new
rank, movie unlock and autosave. No pilot ran on this player build.

Claude's pilot now provides a reproducible [dam to M03 check](../../tools/campaign_pilot/README.md#checking-m02-from-a-dam-save).
The starting point matters. Three host runs from the completed dam
checkpoint died before 400192. With the pending save rewritten by
PSTV, one of three host steps finished the rest of M02 unassisted.
Repeating that step through the score screen wrote rank 3 and reached
M03. The pilot then stopped at goal 15 of 45. The new check reports
the transition independently. The two-mission run remains a failure.

The original [M02 route](../../tools/campaign_pilot/M02.route) and game
scripts are unchanged. The pilot remains a developer tool. The player
build fixes duplicate camera toggles and lost right-stick input across
menu changes. Four of five new simulated cases failed before the fixes.
All 19 cases now pass. The PSTV save tests cannot verify handheld touch.

## Dev447 integration checks

The [PSTV action test](M02_READINESS.md) confirmed a vehicle exit with
Triangle, an EVA resume and movement on foot. The host pilot can now
load a copy of a starting save and record a second checkpoint in the
same mission. Its former command line and engine both disallowed
combining these operations. The [paired test](../../tools/campaign_pilot/README.md#compare-two-points-from-the-same-save)
exposed a same-frame input error. The pilot started the exit while
preparing the preceding checkpoint. It now finishes the selected
goal's frame without starting the next goal. Six cold reloads
distinguished seated and on-foot states at 16, 33 and 50 ms. Neither
the retail save format nor the player executable changed in this step.

The host pad now uses the same buffered keyboard release rule as
Vita after an input flush. Before the change a held Triangle could
deliver a second Action hit after a level load. The original pad
harness now exercises all eight mapped keys through two flushes,
release and a fresh press. Joystick buttons retain their normal
polling rule.

The [pilot runner](../../tools/campaign_pilot/README.md) checks both
the occupied seat and driver role across a cold load. It now rejects
an absent `goto` destination as checkpoint evidence. A one-line
route to nonexistent 499999 previously yielded a verified save after
1.02 seconds. The same input now fails verification. A disappeared
zone can still be legitimate during normal play, so the underlying
route logic and authored script behavior are unchanged.

All three [fresh starts](M01_READINESS.md) made it through M13 and
M01 without assistance this time, then failed in M02. A separate
[PSTV quicksave](M02_READINESS.md) loaded on both PSTV and the host.
The 50 ms host replay reached 400501 and completed 211 and 214.
The [rotation fix](../DEV447_QUICKSAVE_ROTATION.md) addresses the
case where a save succeeds but its preference update fails.

## Dev446 integration checks

Claude's host pilot now has a separate [M01 beach checkpoint and
handoff check](M01_READINESS.md). All three simulation steps passed
the first objective and cold reload. With ordinary restarts, two
fresh unassisted profiles completed M13 and M01, persisted both ranks
and reached M02 under player control. The checker rejected the third
profile and preserves later M02 failures. Temporary navigation trials
were discarded. The default campaign routes are unchanged.

The player build separately recorded the first primary and original
EVA tab selection on PSTV. The input harness reproduced and verified
a correction for multi-touch drags and duplicate clicks on interrupted
contact. Hardware confirmation of handheld touch is still open.

The pilot now supports an [occupied vehicle check](M02_READINESS.md)
on cold reload. Three M02 checkpoints and three fresh repeats matched
their respective vehicle IDs. The strict option rejected an on-foot
M01 save. PSTV loaded the first 33 ms checkpoint, recorded the
original in-vehicle state and returned to the menu. All eight earlier
campaign attempts had lost the vehicle before goal 12. The short
PSTV run did not test that part of the road.

## Dev445 integration checks

### What a checkpoint proves

The [host runner](../../tools/campaign_pilot/README.md#checking-a-checkpoint-in-a-fresh-process)
can now stop at an actual completed goal, call the game's save manager
and validate the result in another process. An assisted skip cannot
complete the requested goal. Only the writer runs the pilot. Death
watchers added by the diagnostic previously inflated the count from
539 saved game observers to 718. The writer now excludes that diagnostic
instrumentation. The cold reader still requires matching game state,
a surviving player throughout the interval and an unchanged save.

With `--load-save`, the runner copies the input, verifies its map and
requires exactly one successful restore. Starting M07 with an M08 file
failed before pilot input. Earlier diagnostic code could reuse the M02
file when starting M03. Two [M02 to M03 tests](M02_READINESS.md) now
verify a single restore followed by a normal campaign handoff.

The [M08 comparison](M08_READINESS.md) reproduced a rejection on
dev444 PSTV and loaded the identical file on dev445. The issue was
the width of a model checksum persisted by Linux. Original Win32 and
Vita files retain their four-byte representation. The reader accepts
the older zero-extended Linux representation locally. A malformed
or truncated field still fails. The original game data is unchanged.

The new inventory diagnostic also found a distinct difference. At
M08 goal 16 and in several assisted M02 saves, a zero count and
unlimited reserve restored as 100 or 1 respectively. The original
`combat/weapons.cpp` legacy load rule fills an empty clip when reserve
is negative. These strict comparisons still fail. Test ordinary
inventories separately before attributing this to player saves.

### Pilot behavior and evidence limits

The revised [M02 route](M02_READINESS.md) checks the real dam grant,
rooftop pickup and lift. The [M07 comparison](M07_READINESS.md)
changes the order of two goals while leaving the original evacuation
rules intact. The [M11 setup](M11_READINESS.md) separates assisted
preparation from the final seconds and movie. All three are tests
of the existing game. No script calls, forced mission results or
modified retail data were needed.

The first campaign pair used the rooftop route before adding the
dam check. At 50 ms it recorded 12 wins, 11 handoffs and 12 saved
ranks with no teleport or skipped goal and 38,986 restored points.
At 33 ms it stopped in M07 with seven ranks. A trial with earlier
movement in M07 reached M11 at 33 ms but lost Sydney, and lost
Hotwire early in M07 at 50 ms. The two no-restart trials show why
a single host win cannot establish reliability.

Three fresh unassisted host tutorial runs at 16, 33 and 50 ms each
completed all 112 goals after the boarding retry change. The player
build excluded that pilot code. Both ARM compile modes were checked
again after the diagnostic changes. The player object matched the
packaged build byte for byte after removing debug information.

### Continuous host campaigns

Run from M13 with `--missions 12 --assist --restarts 3` in a fresh
profile per timing. All three runs used the boarding retry and
finished 12 missions, reloaded ranks across 11 handoffs, reached the
menu and wrote all 12 ranks. The points include all attempts.
The host skipped movie presentation.

The 16 ms pilot teleported once at the [M05 zone](M05_READINESS.md),
once at the [M10 gate](M10_READINESS.md) and once per attempt at
[M11 goal 11](M11_READINESS.md). It skipped that goal on the first
attempt and restarted at goal 51 after losing Sydney. The 50 ms run
used the original failure popup to restart M07 twice at goal 18 and
once at goal 4. Only the 33 ms run finished without a restart.

| Step | Attempts | Teleports | Skipped goals | Health and armour points restored |
| --- | ---: | ---: | ---: | ---: |
| 16 ms | 13 | 4 | 1 | 64,309 |
| 33 ms | 12 | 0 | 0 | 44,131 |
| 50 ms | 15 | 0 | 0 | 57,929 |

| Step | Runtime log SHA-256 | Rank file SHA-256 |
| --- | --- | --- |
| 16 ms | `cad261dd72c89ecaad1825e520da90c7ebf443a1d7e92f6c7832093c54b06e14` | `c4971864b5b005f5c1984a3d61541b0f3f8691a9357176b8228d30076fd12ba1` |
| 33 ms | `1a328940beead3288209e05569d9d2838bb0b97ec9a1b37b0b5655430e1c520b` | `3fba3563c4addd6f30c4b44bf7bb6a6497474848d794b124fbfc535ca1be15ab` |
| 50 ms | `3403f84d1144d4bd216fb837e468272cb0007282ef3610e1275a302f83f15e4e` | `c4971864b5b005f5c1984a3d61541b0f3f8691a9357176b8228d30076fd12ba1` |

The earlier dam-check host also finished at 16, 33 and 50 ms, in
14, 16 and 17 attempts. It used two teleports at 16 ms, one skipped
lift goal at 33 ms and two teleports at 50 ms. The three point totals
were 68,616, 67,789 and 92,462. Arrival timing and retries matter.

Separate unassisted runs cleared M13 and reloaded the rank in M01
at all three steps. Each ended in [M01](M01_READINESS.md) before
the terminal. Standalone M02 attempts also ended in death. No
assisted completion counts toward an unaided campaign.

### Validation and package identity

The focused run passed 262 checks with 29 private save samples.
The canonical run retained the dev318 integrated host log and ran
its separate 583-test group without skips. Staging verified 827
patches. All 711 ARM steps and 18 manifest checks passed. Vita3K
verified installation without launch. PSTV used the same SELF.

The pure Python run caught a stale test count of 11 vitaGL patches.
The depth statistics patch was already applied and included in the
cache key. The test now compares all 12 declarations with application
order, local build identity, shared key and provenance. All 189
modules passed on the final rerun, covering 1,423 cases. The
[ending checker](../../tools/check_m11_finale.py) also passed the
actual PSTV session and post-exit profile. Test groups overlap.

The [dev444 CI run](https://github.com/TheGh0stShip/RenegadeVita/actions/runs/52244055126)
also exposed a frame-capture test failure in both Python and ARM
preflight. The fixture copied the new depth query along with the
readback function. The test now stops at the closing brace of the
function under test. All 26 local frame-capture and dependency tests
passed together. The local rerun of all 86 ARM preflight modules
passed 570 tests without skips. Neither correction changes the
player executable.

| Dev445 artifact | SHA-256 |
| --- | --- |
| First host, checkpoint and M11 setup | `30ecfb72d1dd60a1c6e43429393410b1801d1c2cd6ba1e59d3e7b6a027d48664` |
| Host with dam check | `2eb834de197ff26bf998574b275d43502c3c8c9e65052acc43be2467ea5efdd1` |
| Host with boarding retry | `2ae57db26038566c094db709d5cbd3787c71391048183a003c3847656ff993fd` |
| ARM ELF | `4039c99daabc87bcf065e25b65443a70781078d0168eb5a78a135bb3e55bf1b5` |
| Player VPK | `3531ca65c95750a0a83e63409bc9442528b8bf9bc40408e784698bb987f8d8a0` |
| Installed SELF | `ee38c1b015ea85f2456221ffa0f3c9846d8645c6e71b8fbda66a6fbdde6bedda` |

## Dev444 integration checks

### What the pilot now proves

The older M08 route lost the player at goals 7, 6 and 4 at 16, 33 and
50 ms respectively. Two logs show detours toward pickups 106078 and
106093. The original game script can update objectives 802 and 801
after the player dies. The new route cancels queued optional pickups
through the gate and requires possession of key 2, live passage through
100349, a pending 802 and a completed 801. In assisted mode walking
away from a card can no longer grant a key excluded by the route.

All three unassisted repeats took the key and reached 100007. At 16 ms
the player crossed 100349 and passed both objective checks at 116.73 s,
then died on the way to 109604. The other two players died on the way
to 100349. These outcomes leave ordinary M08 completion open.

In a separate assisted run the pilot walked into the side of the great
lift at 33 ms. A single waypoint at the west entrance still required
a teleport. Adding a boarding point and waiting for the lower floor
produced a recorded `BIG_ELEV` movement and a normal exit through
109602 at all three timings. The original lift, collision and mission
scripts are unchanged.

The [M08 report](M08_READINESS.md) separates the host results from the
PSTV restarts. The player build adds a bounded sample of attached
offscreen depth memory. Submission 209 also proposed sharing the
display depth buffer across render targets. That change remains
deferred pending evidence of ownership, lifetime and image correctness.

### Score persistence

Rechecking the dev436 full campaign exposed 12 failed mission-rank
writes despite 12 mission passes. The host runner created a save folder
but omitted the configuration directory. With a missing parent, the
original score screen could not open the temporary rank file. The
failure also reproduced in fresh M08 to M09 runs before the fix.
This defect was in host test setup. It establishes no device failure.

The runner now creates both directories. A successful campaign process
must also pass the ordered score and handoff checks, reload the
expected rank count at each new session and leave a complete
`RVRANK1` file for all scored missions. The checker rejects the old
dev436 result as persistence evidence. A single non-final mission
does not exercise the score screen.

### Two complete assisted host campaigns

Fresh profiles started at M13 and completed M01 through M11 in order.
Each run recorded 12 wins in 12 attempts, all 11 original score
handoffs, the finale score, terminal state reset and return to the
menu. Both files contained all 12 ranks. Each new session reloaded
the preceding count. Both final logs passed the new progress checker.
The host movie provider skipped the finale in each run.

| Fixed step | Teleports | Skipped goals | Health and armour points restored | Saved ranks |
| --- | ---: | ---: | ---: | ---: |
| 33 ms | 0 | 0 | 41,310 | 12 |
| 50 ms | 1 in M02 at goal 32 | 0 | 57,210 | 12 |

The totals sum the rounded per-attempt values. `Pilot::Assist`
accumulates missing health and armour on the player and occupied
vehicle. Ammunition, granted items and death prevention operate
separately. Both campaigns used those assists. Rank files and raw logs
stay private.

| Step | Runtime log SHA-256 | Rank file SHA-256 |
| --- | --- | --- |
| 33 ms | `2a09b24806c1a009c282de64af373debb78b9a53ca05c55687f372ddac4b51f4` | `c4971864b5b005f5c1984a3d61541b0f3f8691a9357176b8228d30076fd12ba1` |
| 50 ms | `ef413f972dff6e0e03567a3d036dab62c61aec036ffcbcf5914faca9c1c8c258` | `3fba3563c4addd6f30c4b44bf7bb6a6497474848d794b124fbfc535ca1be15ab` |

The host executable SHA-256 was
`93f5f55c718ae425bf3867e81af6c5d1f5c83bb80df84ca9f59fdcceafc5da34`.
The M08 route SHA-256 was
`a0ecaf9f27e0cf0f162d22d99109dd2f213b9c3b74f6c4b45b9a656bec87820f`.

### Build and test coverage

Dev444 passed 230 focused tests with 16 private save samples and the
original file factory enabled. The canonical build reused the dev318
integrated host log. Its separate 583-test group skipped the optional
factory probe, which passed in the focused run. All 711 ARM steps and
18 manifest checks passed. Vita3K verified installation without launch.

Three fresh unassisted host tutorials passed the 112-goal lesson check.
Two assisted M03 to M04 runs reached both mission wins without skips
or teleports. Those two runs predate the rank-directory fix.

GitHub run 52238438474 passed ARM and thread sanitizer checks. One
host test expected a clock running at 60 times wall speed to exhaust a
20-second budget. A fast runner could finish in time. The fixture now
advances its clock by the budget after the clock group. It checks for
a real result followed by all ten expected timeout skips. The device
benchmark and its timing policy are unchanged.

## Dev443 integration checks

Submission 201 found that the original ladder coordination box had a
center but no initial extent. Expanding it could let a soldier beside a
ladder enter the zone where soldiers can pass through each other.
The original implementation failed when the test seeded an extent of
nine. The fix starts at the exit point and expands to the original
trigger. The sanitized test exercises the original bounds and membership
methods with wide, narrow and rotated triggers, including positions just
outside each face. Removing the initialization reproduces the failure.
The elevator code and upstream files are unchanged.

The same submission's stress driver can ignore a blocked pilot, advance
after a failed session and choose an older save by timestamp. Its
file-size limit affects the whole process, including output logs.
Keep the original mission-win check and isolated save failure fixtures.
Any future mixed-action test should check the requested write and the
actual file hash before advancing.

In dev442 at 50 ms the pilot tried to collect health 39.6 metres away
while jumping out of the upper lift. It returned downstairs and triggered
Sydney again. Deferring optional pickups during directed jumps removed
the detour. On the three fixed steps, the pilot now records six lift
movements and one health lesson each. The original lesson reset logic
is unchanged. A player who returns downstairs can still trigger it.

One 33 ms win still lacked Logan's refinery introduction. Mission00
removes the one-shot zone after entry. It asks Logan to speak only if
he is within four metres, otherwise it directs him to move. Approaching
beside Logan brought the introduction back. The new
[host log check](../../tools/check_tutorial_pilot.py) rejected the
extra lift trip and the missing introduction. It now passes all 112
ordered goals and selected English lesson messages on four full runs.
It deliberately excludes assisted runs and checkpoint fragments.
Neither the route nor this checker changes the player executable.

Four fresh host runs completed unassisted at 16, 33 and 50 ms and a
repeating 16/33/50/33/66/25/41/33 ms sequence with 11 extra random
draws. All four archived tutorial checkpoints from 189 completed
unassisted at 33 ms in separate processes. The two additional assisted
runs at 33 and 50 ms restored 265 and 175 health and armour points respectively
with no teleport or skip. All ten logs showed the last objective hidden,
pending and then complete. The assisted M02 cold-load check reached 600 M03 frames at
both 33 and 50 ms.

The new log test reproduced lost EVA selection and death dialog records
after the ordinary log cap. The bounded priority reserve now retains
these records with the existing preparation and memory samples. Both
ASan/UBSan and TSan passed. The full focused set passed 174 tests with
16 private save samples and no skips. The host executable SHA-256 was
`4aeddb5daafc713a2d79318243d36b527522f6e10dbf83c1654aaa2c5a15e0ea`.

Dev443 applied 826 ordered patches. The player package passed all 711
ARM steps and 18 checksums. Vita3K verified the installed executable
without launch. The build reused the retained dev318 integrated host log.
The route checks and recovery runs above were fresh. The build's
583-test group skipped one optional engine probe. All 16 tests in
that module passed separately with the original file factory enabled.

### PSTV recovery from Claude's fourth tutorial checkpoint

The ordinary Load Game menu accepted a byte-verified copy of the fourth
save from 189. Dev443 reused the original player and saved camera. The
first frame took 14,331 ms. At frame zero, objectives 1 through 5 were
complete, objective 6 was hidden and Logan's dialogue owned control.
At frame 1,624 control was still disabled during the next conversation.
At frame 2,556 control returned and objective 6 became pending. Control
remained active at 4,087. The test provided menu input only. The save
starts beyond the ladder, and the final objective was still open at exit.

The gameplay session ended after 4,154 frames. EVA exit and Quit
completed with zero recovered load failures. The audio counters recorded
one starvation and zero output failures. No listening or visual check
was possible. The temporary slot was removed and both original saves
and all three configurations matched their backups. The private log
SHA-256 was `eaac8b69eedcdc8b088973ec339190a039df14d1cd824e9773e83f8e8d234467`.

## Dev442 integration checks

An original callback could mark objective 6 pending after it had already
completed. The old script failed a test in which both officers were
counted before the final reply. The new script announces the objective
before activation. The original controller still counts the two events
and owns completion. It ignores repeat delivery and clears the periodic
hint before the three-second end timer.

The private dev441 prototype used controller field 24. Two archived
checkpoints exposed why that was wrong. Submission 189 used controller
fields 24–26 for earlier lessons, so the prototype could suppress the
pending objective. Dev442 uses instructor field 21 as in 183 and 189,
leaves their event number free, and falls back to the saved count for
older conversations. Eighteen sanitizer scenarios cover three callback
outcomes, zero through two early events, and both save layouts.

The pilot now records a reached boarding point while lift steering owns
movement. It only credits a matching position and floor immediately before
a ride. The route collects the card, approaches the lift through its door,
exits north and crosses the refinery threshold directly. No map geometry,
player movement or collision code changed.

| Host case | Result |
| --- | --- |
| Fresh M00 at 16, 33 and 50 ms | Three unassisted wins with zero restarts and no blocked goals |
| Four copied tutorial saves from 189 at 33 ms | Four unassisted wins from the corresponding route segments, source and copied save hashes unchanged |
| Fresh M02 at 33 and 50 ms | Player died at goals 14/33 and 17/33 |
| Fresh M08 at 33 and 50 ms | Player died at goals 6/35 and 4/35, before the archived yard-gate stall |

All seven tutorial logs showed objective 6 hidden, pending and completed
in order. The 50 ms run repeated Sydney's lesson after an extra round
trip, with eight lift movements versus six on the other two fresh runs.
The fresh runs reported missing targets 400015 and 400037. Mission00
removes both one-shot zones on successful entry. A mission win alone cannot establish
that every lesson was shown. The host executable SHA-256 was
`6d76f971ac9635dd86064113b6a6e44e5209c959ecba6501d5ed8ba57e3d1484`.

The save writer fixture held a write halfway through the temporary file.
The previous Load Game code accepted the older file at that slot. The
new dialog checks the writer before file inspection, gives a retry notice
and stays open. It accepts the other slot. The check does not wait, take
the writer's result or change ordinary file reads. The suite covers
name case, both path separators, timeout, completion and failure. The
busy message still needs a visual check on a device.

The final host run passed 162 tests with no skips, including sanitizer
and thread checks, 16 copied save files and the archived dev208 tutorial
discovery receipt. The script registry self-test counted 1,637 factories
and 2,354 fields. The dev442 player package passed 711 ARM steps and 18
manifest checks. Vita3K verified the installed executable without launch.
The build reused the dev318 integrated host log. These fresh focused tests
and mission runs have separate evidence.

The [M02 hardware comparison](M02_READINESS.md) used one byte-identical
cinematic save. Control returned on diagnostic dev441 handheld and on
dev442 PSTV using the original Load Game menu. Both devices quit cleanly.
The [dev440 PSTV M08 series](M08_READINESS.md) measured ordinary reloads
independently of the unresolved handheld death-restart memory drop.

## Diagnostic follow-up after dev442

[An earlier GitHub run](https://github.com/TheGh0stShip/RenegadeVita/actions/runs/52231558158)
exposed a benchmark timeout and a retail archive dependency in a device
text test. The timing failure made submission 184 relevant to CI. With a
delayed wake-up, the previous benchmark lost both mutex samples. The
owner could take the mutex back before the waiter ran. The adapted
handshake explicitly signals ownership, waiter readiness and completion.
Both time limits stay unchanged. The test that reads campaign text now
checks for both retail archives first.

All 20 benchmark and device-text tests passed with local data. Ten
repeats each of the delayed wake-up and accelerated-clock checks passed.
Without retail data, four device-text checks ran and five skipped. A
database-only fixture also skipped the missing campaign archive cleanly.
The benchmark unit compiled for ARM with checkpoints both on and off.
This follow-up is diagnostic only. It is excluded from the dev442 player
configuration and has no physical benchmark result.

## Earlier integration checks

Dev436 retains the imported engine and pilot, with selected-save bounds
checks added on main. Twenty-four focused sanitizer checks passed with
copies of 16 real saves. All 12 campaign saves reloaded in fresh desktop
processes with matching binary, log and save hashes.

The package passed 711 ARM steps, 18 manifest checks and Vita3K installation
without launch. Packaging reused the dev318 integrated host log. The newer
M00 static and two-cycle probes passed separately after the draw-order and
framebuffer-restore expectations were investigated.

PSTV restored its existing M01 autosave on dev436, ran 302 gameplay frames
and exited through EVA and Quit. Both saves were unchanged. The handheld
was then on dev434. That attempt exposed inconsistent menu input
delivery and ended without loading a level.

A new assisted host run completed M02 and M03 on the dev436 host binary.
M02 used one teleport at the last route goal after path failures.
The pilot restored 4,768 health and armour points. M03 used no teleports
or skipped goals and restored 1,096 points. The log SHA-256 is
`6233fc7aa787c7f4442812fa4ac1227171f7ab9ccffde2af0edef92ccd3cb249`.

A second run completed M13 through M11 in one host process with all 12
mission PASS records and 11 original campaign handoffs. It made 15 attempts,
including three M07 attempts and two M11 attempts. All used assistance.
The winning M11 attempt used one teleport. A failed M07 attempt skipped
two goals. Every attempt restored player state.

In M11's first attempt an enemy killed Sydney during escort goal 51.
The pilot treated the absent target as a completed goal and began goal 52.
The original script then failed the mission after its five-second delay.
The next attempt used the lift successfully and completed M11. Dev438 corrects
the pilot's missing-escort reporting. The evidence does not justify a
mission script or lift change.

The retained executable matches host binary
`6b4fdebdde348cbc14f05f2672f30c56ead04945ab9b4229ea1cb0d903670c3f`.
The complete log SHA-256 is
`9f59aed2760581df6cdb34a8d91f9d034656802e4abb48ed688dbd79b3d41421`.
The runner exited zero. This verifies assisted CPU progression. The host
supplies movie completion at the provider boundary and has no Vita display.

## Submission review

The submission directory contains 226 diff files covering IDs 001–213
without gaps, with 13 additional variants or companion files. The archived board contains
1,504 messages. Its decisions are historical review data.

| Primary area | Numbered submissions |
| --- | ---: |
| Frontend, tutorial and text | 28 |
| Audio | 13 |
| Scripts, campaign and physics | 29 |
| Pilot, routes and controllers | 24 |
| Saves, recovery and memory | 12 |
| Recorder and benchmarks | 24 |
| Loading and first use | 13 |
| Renderer and graphics memory | 40 |
| CPU and threading | 25 |
| Build and distribution | 5 |

For IDs 001–182, the initial review found 25 with exact matching material
postimages, 121 partial matches and 36 with no exact postimage. This comparison
excludes generated staging and manifests. Later edits and superseding
changes prevent a missing exact match from proving that work was omitted.
For example, submission 137 matched dev433 before later edits.

The remaining 31 IDs have these archived dispositions.

| Archived disposition | IDs |
| --- | --- |
| Accepted, with 195 partly open | 183, 184, 185, 186, 187, 189, 194, 195, 199, 203, 205 |
| Superseded | 188 by 194, 190 by 196, 192 by 202, 196 by 204, 198 by 203 |
| Awaiting review | 191, 193, 197, 200, 201, 202, 207, 209, 210, 212, 213 |
| Returned for revision | 204 |
| Deferred | 206, 208, 211 |

These later submissions had no exact material match at the initial
review. The table below records subsequent decisions. In particular, the default
render-sort change in 207 changes depth-tie ordering and requires a fixed
scene comparison before adoption. The memory, renderer and sound
submissions require measured results and matching artifacts.

Submitted diff 203 proposes grounding a stationary, descending ballistic
character when a sweep begins inside geometry. It applies to current main,
but should be deferred unchanged. The guard also permits a jump apex and
lateral overlaps. The original initializer converts an overlap normal to
up, and this patch then marks the result clean. A wall or ceiling can
therefore become cached floor.

The supplied fixture models vertical falling and walking out. It omits
wall-only, ceiling, steep-slope, idle, apex and moving-object controls.
Require supporting vertical collision evidence and a matching M08 replay
before adopting the change. The submitted diff SHA-256 is
`8fed193e5c0d06ec212a79e1e404db523f9cfbbb170fadadd091c1e90baeb1f3`.

The isolated conversation-cleanup guard from 195 is now integrated.
Rejected conversations can deliberately survive until pointer remapping
has unwound, even if their definitions could not load. Stopping such a
conversation previously dereferenced that missing definition. The guard
preserves sound shutdown, orator release and monitor notification.
Twenty focused sanitizer checks passed, including repeat stop, invalid
remark bounds and a valid following conversation. Dev437 passed 711 ARM
steps and 18 package manifest checks. Vita3K verified installation without
launch. Physical acceptance remains open.

The follow-up dev438 work adds a registry-owned selection check for
missing and duplicate required subsystems. It also corrects missing-escort
goal accounting in the pilot. Focused tests cover the production branch
with absent, dead, removed and living escorts, plus unchanged behavior
for ordinary missing-object and pickup goals.

| Submission | Current decision |
| --- | --- |
| 183 | Adapted the tutorial final-objective ordering fix in dev442. Kept the saved count and covered late dialogue and reloads. Broader HUD changes remain separate. |
| 184 | Integrated after the CI timeout and a reproduced delayed wake-up failure. The handshake is limited to the development benchmark. |
| 185 | Keep as a visual candidate. Validate beam and particle contention plus hardware appearance before adoption. |
| 186 | Defer the combined weather, moving-surface ray and renderer rewrite. Separate correctness changes from measured performance work. |
| 187 | Adapted in dev440 work. The flush uses a monotonic budget, retains queued data and never reports failed writes or syncs as success. Live timeouts avoid direct I/O. Direct fallback remains separate and blocking. Tests cover waits, retries, recovery, terminal failure and reopen sync. |
| 189 | Preserved the experimental save layout and checked all four archived saves. Defer the new tutorial slot and writer state machine because a held-write test blocked shutdown. |
| 191 | Keep route accounting separate from new optional steps, escort waits and automatic movie skips. An M07 attempt stalled beside Hotwire for about 1,100 seconds. Compare repeats before changing waits. A skipped movie cannot prove playback. |
| 193 | Defer HUD batching pending fixed-view checks of element order, blending and clipping. |
| 188, 194 | Review the later archive reuse version against partially read members, suspend and close on device before enabling it. |
| 195 | Integrated conversation cleanup in dev437 and pending-slot selection in dev442. Separate remaining curve loading, delayed writes and flight recorder shutdown tests. The recorder still has its own condition wait, distinct from dev440's log timeout. |
| 197 | Keep map descriptions and pause captures as a UI candidate. Check the original map list, controller selection, translated text and screenshot cost independently. |
| 199 | Defer drop prefetch until recursive additions cannot invalidate its vector iteration and hardware memory/load costs are measured. |
| 200 | Keep first-read name tracing opt-in. Check archive attribution and bounded output before measuring the cost. |
| 201 | Integrated the ladder bounds fix with an independent membership check in dev443. Deferred the stress runner because a failed session could pass. No demonstrated link to the tutorial wall. |
| 192, 202 | Review the later vertex submission separately with indexed draw and fixed-scene comparisons. |
| 198, 203 | Defer the proposed grounding rule for the reasons above. |
| 190, 196, 204 | Keep the existing development packaging. The last proposed release package was returned for revision. Check versioning, notices and audio settings independently before release. |
| 205 | Integrated the wrapped-complete-line guard in dev439 work. The old header fails a gated 44/56-byte split test, while the fix passes ASan/UBSan and TSan. Retained current priority rules and real timed waits. Drop offset, partial inputs and notice durability remain separate limits. |
| 206 | Defer small-read buffering pending measurements and cursor, seek and archive-boundary tests. |
| 207 | Defer changing the default draw ordering until depth ties and fixed hardware views are compared. |
| 208 | Keep shadow-outline reuse disabled pending comparisons with moving and overlapping casters. |
| 209 | Adapted offscreen depth accounting in dev444. Kept separate framebuffer allocations. The broader texture-holder list and display-depth reuse remain deferred. |
| 210 | Check the cached sight obstruction against moving, destroyed and transparent objects before using it to reduce ray queries. |
| 211 | Measure audio and emitter ownership at teardown separately from the graphics changes. Check resumed playback and repeated loads. |
| 212 | Keep as a bounded intermission recording candidate. Capture playback and skip state without treating a movie start as completion. |
| 213 | Keep as a loading diagnostic candidate. Validate output bounds and the cost of timing before enabling it. |

## Remaining Beta work

1. Replay the completed assisted host chain on identified hardware builds,
   retaining each mission, transition and assistance tally. Investigate
   repeatable blockers through original engine owners.
2. Extend the completed save-selection preflight and PSTV commit-failure,
   retry and cold-load checks to additional recovery cases. Full-volume,
   removed-media and visible failure feedback remain unverified.
3. Resolve handheld remote input delivery so hardware checks can establish
   the intended actions and menu state.
4. Replay normal campaign routes on the player configuration, including
   scientist progression, M08 recovery and the finale.
5. Verify visuals, audio, full campaign continuity, clean installation,
   upgrade, suspend/resume and sustained performance.

The [Beta review](BETA_READINESS.md) defines the acceptance scope. Host
automation and historical segmented runs do not close its hardware gates.

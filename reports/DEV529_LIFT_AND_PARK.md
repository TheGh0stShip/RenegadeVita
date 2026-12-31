# Dev529 · Lift boarding and the route through the park

December 31, 2026 · Internal development build

The [first M02 win on dev528](DEV528_M02_DEPOT.md) left Havoc standing
at the return lift for 33.89 seconds. The camera kept drawing and the
game clock continued to advance. The pilot visited 3,412 locations
on the upper floor before trying to board. The destination was about
36 metres below him.

## Why it took longer on the handheld

The walking grid ends at the lift. After a failed path request the
pilot explored the current floor. Its regular host setting tries 500
locations per update. The Vita tries three to limit frame cost. The
same mistake was easy to overlook in the faster host test.

The pilot now asks the existing lift code whether the current position
and the destination match opposite landings of one car. This runs only
after a failed path, on a directed walk, outside the timeout following
an unsuccessful ride, with less than five metres of horizontal separation
and more than three metres of vertical separation. Without a match the
previous search still runs. Vehicle control, collision, lift scripts and
player input are unchanged.

## Replaying the lift

Save on completion of objective 202, before the walk to zone 400274.
Resume with the part of [M02](../tools/campaign_pilot/M02.route) that
starts at that zone. For this comparison both host executables used
the Vita search budget of three locations per update and 6,000 per
search. They ran from the same save. Times below are differences
between reaching the upper call point and reaching the lower landing.
They include the ride.

| Step | Previous | Revised | Time previously waiting for a path |
| ---: | ---: | ---: | ---: |
| 16 ms | 26.43 s | 6.98 s | 19.14 s |
| 33 ms | 45.60 s | 7.59 s | 38.45 s |
| 50 ms | 64.35 s | 6.85 s | 57.45 s |

All six runs completed M02. No revised run waited for the floor
search at this lift. A separate pair of full 33 ms starts reached the
same call point at 783.15 seconds. The original took 46.13 seconds
to descend, the revised pilot 7.57 seconds. Both finished the mission.
These checks measure time spent playing the route on the host. The
handheld result is below.

## Leaving the dam

With the new lift timing, one 16 ms replay left the path to the tunnel
to collect items and kept returning to a ledge. It took 391.94 seconds
between entrance and exit. The pilot now follows this stretch directly.
It went from zone 401080 to 401102 in 43.6 to 43.7 seconds at 16, 33
and 50 ms. Each run reached the original end of the mission. Full Easy
runs with the Vita search budget also passed at 33 ms and at variable
17–35 ms. The latter needed two restarts before the depot.

## M05

The bridge is blocked by the original level geometry. The new route
visits the overlook and bridge, returns along the western road, passes
through the park and visits both groups of captives. It enters the inn
and goes upstairs for supplies before contacting Deadeye. No level
data or mission script changed.

The 33 ms Easy run completed M05 in 1,058.61 seconds with the regular
host search budget and no restarts. The 33 ms run from a bridge save
also finished. The variable-step run and the run carrying over from M04
both failed. At the Vita search budget the 33 and 50 ms trials still
ended in deaths. These results leave M05 open for further work.

## Build checks

All 120 focused tests passed. They include the sampling guard for
reduced diagnostics. The cache still ages every presented frame.
The ARM build resumed after an interruption with verified inputs.
The 1,954 staged files matched their fingerprint. The build reused
the dev318 host validation log. The main suite ran 609 tests with
one skip. The 5, 32, 1 and 1 test groups passed.

All 20 candidate checks passed. The archive passed its integrity
test and its executable matched the SELF. All nine title files
installed in Vita3K matched their package hashes. The emulator
was not launched. This checkpoint build stays private.

| Artifact | SHA-256 |
| --- | --- |
| ARM ELF | `de6f281d58973658af71c8f6b4257480860dd1b638b0faa3bdd003ea2021ace1` |
| SELF | `cb23046e23135dee3774d2de0fb16132fd9e80a1ae69dd43fe8c9688bcc6f722` |
| VPK | `4ddc9ca323a7946442fc0988083a5f4359df8eef24e6b8bf88fd6d875c1cd4cf` |

## Handheld lift check

On December 31 the paired PS Vita ran the verified dev529 executable
from a fresh M02 Easy start. The recording used the unassisted pilot
and the in-game FPS display. Across 25 seconds of USB footage the
digits visibly changed 98 times, with a median interval of 250 ms.

| Game time | Dev528 | Dev529 |
| --- | ---: | ---: |
| At upper call point | 812.05 s | 783.86 s |
| Lift starts moving | 847.80 s | 785.50 s |
| Out on the lower floor | 853.09 s | 790.80 s |
| Total from call point to exit | 41.04 s | 6.94 s |

Both runs use the same route markers, goals 43
and 44. In each case the first path request at the landing failed.
Dev528 exhausted its search of 3,412 locations. Dev529 matched the
lift on the next update, after 0.01 seconds. The USB footage shows
Havoc boarding, descending and leaving on the lower floor.

The 34.10 seconds saved here measure movement through this section.
The two runs had different conditions elsewhere in the mission.

## Completed recording

The first attempt reached the depot vehicle in 4.0 seconds and took
8.8 seconds to reach zone 405118 after leaving it. The original game
completed objectives 203 and 202, then the pilot followed the tram
tunnel from 401080 to 401102 in 43.65 seconds. The game reported
success at frame 39,455. The three-star score screen was visible for
ten seconds before the M03 briefing.

The private M02 MP4 combines the original briefing recorded on dev527
with this one continuous playthrough and score screen. It runs 20:14.
All 72,768 video frames and both 48 kHz audio channels decoded. The
last presentation timestamps differ by 1.5 ms. The game’s FPS display
is visible during gameplay. The earlier dev528 take stays in review.

MP4 SHA-256 `bbdece2907ba7d332adc83da76ca79275c2da739cf4563a643681be8f7a56c32`

## M03 · The Plot Erupts

M03 started through the original campaign transition with 1,631
briefing frames drawn. On Easy, the first attempt ended on the climb
above the village. The second attempt reached the dock at 2,140.31
seconds on the session’s game clock. Combat reported success at
frame 36,687. The four-star score was visible for ten seconds. The
M04 briefing drew all 858 frames and the game loaded Stowaway.

The recording stays in review. After entering the base, the pilot
left waypoint 32 for optional armor. The path request failed at
1,741.66 seconds. The pickup was at height 12.9 and Havoc was still
at 9.2 against the wall at 1,756.94 seconds. The pilot abandoned the
pickup at 1,758.81 seconds. USB video shows the wall filling the view
around 7:32 in the private export. That pause remains in the file.

The 14:16 review MP4 includes the original briefing, the uninterrupted
second attempt and the score screen. All 51,291 video frames decoded
with stereo audio. The last timestamps differ by 2.167 ms.

MP4 SHA-256 `66d27a2c1c6f9f9ac8a54db512c82b35457889bb950bfd23810beb098495cca5`

## M04 · Stowaway

The pilot rode the cargo lift to the cell deck. At 2,285.75 seconds,
it diverted to optional pickup 102465 and returned to the same lift.
Four more trips started before the test ended. The [dev530 ship
route](DEV530_SHIP_AND_TOWN.md) keeps the pilot on the cell deck
through the conversation and first key.

The test stopped under operator control. The capture process exited
successfully. The original executable and 29 tracked files matched
their backups, temporary fonts were removed and the device was idle.
The session log records no clean LiveArea exit.

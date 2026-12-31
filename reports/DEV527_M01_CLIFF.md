# M01 cliff and farm, M02 dam and M03 approach

December 31, 2026 · Internal development build

## What went wrong on the handheld

The dev526 M01 take failed visual review. At the farm, the pilot tried
three pickups by the same truck. It abandoned them one by one at 641.82,
655.46 and 669.94 seconds on the game clock. On the descent to the base,
Havoc repeatedly faced the cliff. His positions ten seconds apart were
less than a metre apart. The video shows the view following enemies above
the path and swinging back into the rock. He later died at the foot of
the upper road. The game restarted the level and recording was stopped.
The original executable and all 29 tracked files matched their backups.
This was a controlled stop and supplies no clean-exit result.

The [M01 waypoints](../tools/campaign_pilot/M01.route) now bracket the
farm road, the bends down to the base and the ramp beyond it. Each short
`direct` section keeps the pilot from leaving its route for optional
pickups or sidestepping in combat. None of these markers changes the
player's position, the original mission objectives or player controls.

The dev526 footage also showed that the objective icon could be covered
after an EVA message expired. The FPS readout now leaves the top 112
logical pixels clear in the playable view. In an in-engine cinematic it
can use the top margin. The quarter-second refresh is unchanged.

## Host checks

| M01 simulation step | Farm road | Cliff bend | Lower slope | Ramp | Outcome |
| --- | ---: | ---: | ---: | ---: | --- |
| 16 ms | 9.0 s | 5.1 s | 5.6 s | 9.9 s | Won |
| 33 ms | 9.0 s | 5.1 s | 5.6 s | 14.0 s | Won |
| 50 ms | 9.0 s | 5.2 s | 5.6 s | 11.5 s | Won |
| Variable, 17–35 ms | 9.0 s | 5.1 s | 5.6 s | 10.4 s | Won |

All four used the original Easy setting, without pilot assistance or a
restart. These are in-game durations for the individual waypoints.
They do not measure Vita frame rate.

The [M02 route](../tools/campaign_pilot/M02.route) follows the lower dam
passage after the terminal and the key grant. It enters the original
power plant zones and waits for objective 202 before returning to the
east lift. The approach and the destination in the carriage are separate
waypoints. This avoids waiting directly below the upstairs exit. The new
route completed at a 33 ms step and at variable steps. The variable run
needed one restart earlier in the mission.

The [upper road check](../tools/campaign_pilot/checkpoints/M02-dam.route)
preserves the two original warning zones for checkpoint comparisons. A
33 ms run reached both after the save at goal 25 and passed the cold
reload checks. The [M03 route](../tools/campaign_pilot/M03.route) keeps
the pilot on the path round the rim and down to the junction. One host
run continued through M01, M02, M03 and M04 into M05. This leaves the
later missions open for further testing.

## Build checks

The 210 focused checks included address and undefined behavior sanitizer
probes. The canonical build used the retained dev318 host validation and
ran 609 current tests with one skip. After an interrupted compile the
canonical retry repeated validation on the same source hashes. All 20
identity checks passed. Vita3K verified nine installed files without
launching. The [build state](BUILD_STATE.json) records the hashes of
the private package and executables.

## Handheld retest

The PS Vita ran the verified dev527 executable with the original Easy
setting and the unassisted pilot. The farm road took 9.0 seconds. At
the cliff, the pilot reached the first turn in 2.9 seconds, followed
the bend in 5.2 seconds and descended the lower slope in 5.6 seconds.
The video shows the road, tree and base coming into view without the
repeated turns back towards the cliff. A separate private 26.7-second
excerpt decoded with 1,599 pictures and both stereo channels.

In the first ten-second gameplay sample the digits changed 39 times.
The median gap was 250 ms. The FPS readout remained below the objective
icon after the message cleared. M01 restarted after a vehicle encounter
at the ramp on the first attempt. That take was excluded from the
finished recordings.

## Successful M01 recording

On the second attempt the farm road took 9.0 seconds, the bend 5.1,
the lower slope 5.6 and the climb 10.0. The original game reported
mission success at session frame 28,972. The video shows the detention
pen opening, the final scene and the Rescue and Retribution score
screen. The campaign advanced to Armored Assault.

The private M01 MP4 starts with the briefing previously captured on
the same handheld at the end of the dev526 M13 run. The rest is one
continuous dev527 take from the beach through the score screen. The
failed attempt and the loading gap between the briefing and play are
excluded. The first FPS reading on the beach briefly showed 0.2 after
the restart because the previous sample included loading time.

The export decoded through 573.96 seconds, with 34,404 video frames
and audible signal in both 48 kHz audio channels. The last audio and
video timestamps differed by 0.83 ms. The USB stream averaged 59.94
pictures per second. Only the game counter measures gameplay FPS.

M02 played all 2,082 frames of the next briefing. Havoc lost the
Mammoth at the bridge and died on the road to the dam on the first
attempt. The second attempt ended at the bridge. On the third, the
pilot passed the vehicle depot on foot and died at the building on the
dam road. All three takes are excluded. The original game reported
deaths at frames 15,521, 26,947 and 44,362. The operator stopped the
session as the next attempt loaded. The executable and all 29 tracked
files matched their backups. The session log was recovered and checked.
A controlled stop does not demonstrate a clean exit.

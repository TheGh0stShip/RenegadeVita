# Dev532 · The road around the M03 Tiberium cave

December 31, 2026 · Internal development build

In the [dev531 handheld run](DEV531_BLOCKED_PICKUPS.md), the pilot
turned into the marked cave after the shore cannon. Its destination
was zone 1144625. It stalled at 315.52 and 317.92 seconds and then
tried to reach 1100014, which was already gone. Reaching base entrance
1144628 took 51.35 seconds from the end of the cannon objective.
The recording shows the warning signs, crystals and damage indicator.
Combat was also active, so the shield loss cannot all be attributed
to Tiberium.

The [M03 route](../tools/campaign_pilot/M03.route) now sends Havoc from
the final state of secondary objective 1004 to 1144628. The original
pathfinder chooses the road. The route still visits 1100005 and the
construction yard. The change removes two pilot stops and leaves
collision, damage, objectives and player controls alone.

## Matched host runs

The unassisted Easy pilot searched three locations per update. A
host-only observer sampled the existing `On_Tiberium()` check on
each update between the two goals. The variable step sequence was
17, 21, 24, 26, 25, 33, 30, 20, 17 and 35 ms.

| Step | Route | Updates on Tiberium / observed | Exposure | Shield before → after | Elapsed between samples |
| --- | --- | ---: | ---: | ---: | ---: |
| Variable | Cave | 103 / 1,546 | 2.54 s | 200 → 143.1 | 38.16 s |
| Variable | Road | 0 / 1,378 | 0 s | 200 → 200 | 34.01 s |
| 50 ms | Cave | 57 / 766 | 2.85 s | 105 → 70.2 | 38.24 s |
| 50 ms | Road | 0 / 795 | 0 s | 105 → 105 | 39.69 s |

All four runs won on their first attempt and completed objectives
1001, 1002, 1004, 1000, 1007 and 1008. The road was slightly slower
at 50 ms. The reason to use it is the clean crossing.

Additional winning runs at 33 and 16 ms had zero hazardous updates
out of 1,031 and 2,563 respectively. Both needed retries on the
approach. The 16 ms run had already failed secondary objective 1004
before leaving the rim. The pilot still accepts either final state
of this optional objective.

## Build checks

All 118 focused tests passed, including the route regression. The
canonical ARM build verified 1,954 staged files and reused dev318
host validation. The 609-test group had one skip. The 22 tracked build
inputs matched after packaging. All 20 identity checks passed. Vita3K
verified the nine installed files without launching. The VPK includes
the owner’s private fonts and stays local.

| Artifact | SHA-256 |
| --- | --- |
| ELF | `40ebcf110adeb997ea6121b12e318febe4c901580cf2786e6bf38c5a99044964` |
| eboot.bin | `9fb7b53b7b8d030e8a66ab4c4d912adcb936dce6b33319f48831c8c2086b5b81` |
| VPK | `b9fa1faad65324183e957a30a9dca92d0b32dab0b43960f8be108c0a64993744` |

## Handheld crossing

The Vita ran the verified dev532 executable with the unassisted Easy
pilot and reduced diagnostics. The USB recorder reopened both streams
during loading because its first connection delivered no audio. The
second connection captured the start of play. In a 16-second sample
the median interval between visible changes of the in-game FPS counter
was 250 ms. The USB capture rate measures a separate clock.

The pilot finished the cannon objective at 251.56 seconds and reached
base entrance 1144628 at 285.63 seconds. The 34.07-second crossing was
17.28 seconds shorter than the dev531 observation. These are two
different playthroughs. The video shows the road around the hillside
and the approach to the base. The pilot never requested 1144625 or
1100014. It reported no stalls between those two times, passed 1100005
at 288.67 and completed the keycard and mainframe objectives.

The local clip `M03-Open-Road.mp4` includes the departure and arrival.
All 2,801 video frames and the 48 kHz stereo audio decoded. The last
timestamps differed by 4.17 ms. Its SHA-256 is
`44438d305d1f8944e447fdc8e0596b62673f63dc8a3a132e730a2ba3e8955171`.

The same take exposed a separate problem before the village. A pickup
selected at 86.16 seconds drew Havoc back from the bend at 88.39 to
the green pool at 92.20. The recording shows him turning around in
the water. That section still needs a retake.

## Linked host runs

A variable-step run continued from M03 through M04 on the first
attempt in each mission, then exhausted its retries in M05 at goal 32.
A separate M08 start exhausted its retries at goal 11. Both runs used
the same limited search and allowed six restarts. These runs leave
full campaign completion open.

## Mission result

Combat reported success on the first attempt at frame 25,469 and
664.89 seconds on the pilot clock. The four-star score was visible
on the handheld capture and the log confirmed 600 score frames.
The original M04 briefing followed. In addition to the earlier pool,
a pickup selected at 632.12 seconds caused a return trip inside the
last tunnel. The full recording remains in review.

## Stowaway on the same handheld run

M04 followed the M03 score and briefing without restarting the title.
Havoc reached the cells, returned with the keycard, completed the four
control panels and the engine room, and took the stairs from the
torpedo room to the bridge. On the way down he reached the submarine
bay and found the prisoner. Combat awarded the win at frame 24,291,
while the pilot was on step 63 of 67. The remaining steps were not
needed on this run. This was the first M04 attempt on Easy with
assistance disabled.

The recording shows the four-star score. The runtime confirmed 600
score frames, played all 2,080 frames of the original M05 briefing
and entered Deadly Reunion. These counts refer to different parts
of the run. The USB capture rate does not measure gameplay FPS.

The local MP4 joins the ship briefing to the uninterrupted gameplay
and score, omitting the load screen. All 47,282 video frames decoded.
Both 48 kHz audio channels had sound. The last audio and video
timestamps were 20.17 ms apart. During a 16-second gameplay sample
the yellow FPS counter changed every 250 ms at the median.
The file is 592,816,093 bytes and 13 minutes 9 seconds long.
SHA-256 `93db72604d7f4a947ec543bc767ba3a19f4da2b4b55e5f6c70b7420d90008789`.

## Additional checks

Ten audio tests started before their sanitizer executable was
available. The two affected modules passed all 14 tests after it
was built. The original 2,441-test run recorded 10 errors and 31
skips. The separate 84 sanitizer probes passed.

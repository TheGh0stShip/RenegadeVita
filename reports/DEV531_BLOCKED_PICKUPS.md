# Dev531 · Leaving a blocked pickup

December 31, 2026 · Internal development build

The [M03 handheld recording on dev529](DEV529_LIFT_AND_PARK.md)
shows Havoc facing a wall near the construction yard. The game was
still drawing frames and accepting input. The pilot was trying to reach
optional armor above him. The original timeout for a pickup 14.9
metres away was about 17.45 seconds.

## How the pilot recovers

The [unassisted pilot](../port/developer/campaign_pilot.cpp) now gives
up on an optional pickup after 2.5 seconds without moving 0.6 metres.
It clears the abandoned path and resumes the current goal on the same
update. Movement in any direction counts, including stairs and detours
around a corner. Fighting, riding the lift and losing control during
a scene reset the timer. One long frame counts for at most 0.1 seconds.

A two-second trial gave up on health at Hotwire’s house at 86.16 seconds.
In the matched 33 ms run with the revised limit, the pilot waited for
the entrance to open and collected the item at 107.35 seconds. The
mission finished at 1,005.87 seconds. Normal player controls, the
assisted pilot’s timeout and the original rules for required keys and
objectives are unchanged.

## Host runs

Each row starts on Easy with the unassisted pilot. The limited search
uses three locations per update, as on the handheld. Variable steps
range from 17 to 35 ms. Numbers in the table are the attempt that won.

| Start | 33 ms | Variable | 50 ms |
| --- | --- | --- | --- |
| M03 | 3 | 1 | 1 |
| M04 | Failed twice | 2 | 1 |
| M05 | 1 | 3 | Failed three times |

M03 also finished on the third attempt at 16 ms and on the third attempt
with standard host search at 33 ms. A separate run continued through
M01, M02 and M03 in order with one restart in M02. Two longer runs
starting on M04 reached M05 but failed there. Both runs starting on
M06 reached M07 and failed there.

The [sanitizer regression test](../tools/test_campaign_pilot_routes.py)
checks the wall position with small movements, a single slow frame,
movement around a corner, climbing, path cleanup and assisted behavior.
All 118 focused tests passed.

## Build checks

The canonical build verified 1,954 staged files, reused dev318 host
validation and ran 609 checks with one skip. All 22 recorded build
inputs matched after packaging. The 20 identity checks passed.
Vita3K installed and verified the nine files without launching.
The VPK includes private local fonts and stays off GitHub.

| Artifact | SHA-256 |
| --- | --- |
| ELF | `0a3832ef1a8e9126ba83ad55ecb03835655d8a68482bf2d6214b3679e7721cbd` |
| eboot.bin | `b3466a8acb559cd7768198e92cb7b9f21a350285546a4b65a6ecd0a3e073b7a7` |
| VPK | `53c6394b5976da40f46e7a6b5bb6f52cad7f7aa065b10877cc9b873dcdc043d7` |

## Handheld result

The first unassisted Easy attempt finished M03 in 730.15 seconds on
the pilot clock. Combat reported success at frame 29,261. The USB
recording shows a four-star score, confirmed after 600 score frames.
Havoc cleared the construction yard. He dropped optional pickup 500065
at 480.43 seconds and completed the keycard goal on the same update.
He dropped 500047 after 2.50 seconds without moving.

The recording stays out of the upload folder. An earlier waypoint led
Havoc into the Tiberium cave and the pilot reported two stalls there.
The [dev532 retake](DEV532_M03_OPEN_ROAD.md) addresses that turn.

The operator stopped the title after the score and verified the
original executable and all 29 files. This was a controlled stop.
A clean LiveArea exit remains unverified. The session log SHA-256 is
`15d6edfcf4daf7fcb1a8b77f0e2ca28332e62adc7a01c6c642e73144932628df`.

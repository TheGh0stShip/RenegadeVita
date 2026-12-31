# Faster gameplay FPS on the handheld

December 31, 2026 · Internal development build

## What changed

The [in-game counter](../port/platform/renegade_gameplay_fps.h) updates
on the first completed frame after each quarter-second boundary. After the
first reading, it divides completed frame intervals by the elapsed time of
the two most recent spans, usually about half a second. This keeps a short
drop visible without making the digits jump on every frame. A stall of
half a second or more counts in its own reading. The next reading starts
fresh. The change affects the display cadence only.

The yellow number is on the right to leave the system overlay clear. It
moves below the message area when EVA has something to display. During
seconds 31 to 41 of the untrimmed handheld take, 599 captured pictures
contained 39 changes to the digits. The median time between changes was
250 ms. The 10th and 90th percentiles were 234 and 267 ms. This check
compared the visible digits on the black letterbox bar against capture
timestamps. Equal consecutive readings can look identical. The USB stream
rate alone cannot measure game FPS.

## Recording setup

In a previous handheld test on dev525, the system plugin's green FPS number
appeared during startup but disappeared from captured gameplay. Its absence
from the video does not establish what a player saw on the physical display.
That run reached the original M13 victory at frame 12,084. The canyon turn
took 4.8 seconds. Havoc stayed with the crew for the 81.1-second repair and
passed the turret bases without backing up. The previous executable and
29 tracked files matched their original hashes after restoration.

The [dev526 recording](../docs/DEMO_CAPTURE.md) uses mode 2, with the
game's own readout and reduced diagnostics. The PC records video and
stereo audio directly from USB, with no preview window or speaker playback.
The [development pilot](../tools/campaign_pilot/README.md) can now choose
the original Easy difficulty when starting a fresh, unassisted campaign.
The game still handles objectives, damage, pickups and mission results.
Normal player controls and the default difficulty are unchanged.

## First completed video

On the handheld, original Combat reported M13 success at frame 12,848.
The score screen followed, then the original movie for M01. The canyon
waypoint took 4.8 seconds. Both turret triggers fired with no backing up.
About 22 world units beyond the second trigger, a friendly vehicle blocked
the road for 3.3 seconds. The pilot went around it. The recording retains
that stop and the entire repair sequence.

The private MP4 starts at the opening scene after the loading screen and
ends on Mission Complete. It contains 326.21 seconds of H.264 video at
864 × 488 with 48 kHz stereo AAC. Both channels contained sound. The full
decode returned 19,553 pictures at a mean USB rate of 59.939 per second.
The final video and audio timestamps differed by 9.167 ms. This checks
timestamp alignment only. The gameplay counter varies independently.
The campaign has twelve missions, and the first recording covers M13.

## Checks and limits

The host completed M13 and M01 on Easy at a 33 ms simulation step without
a restart. This is separate from the physical run. There were 193 focused
checks, including address and undefined behavior sanitizer tests of the
HUD clock and option reader. The canonical build reused the retained
dev318 host validation and ran 609 current tests with one skip. All 20
identity checks passed. Vita3K verified nine installed files and stayed
closed. The [build state](BUILD_STATE.json) includes the SHA-256 values.

The footage, saves, game files and private package stay local. The result
does not establish full campaign coverage or physical release acceptance.

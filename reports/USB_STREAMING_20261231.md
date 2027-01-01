# Handheld USB recordings · December 31, 2026

The PC received 864 × 488 video and 48 kHz stereo from VitaStream. FFmpeg
encoded H.264 and AAC in the background. These tests opened no player
window. The [capture guide](../docs/DEMO_CAPTURE.md#live-usb-capture-on-windows)
also covers live playback through VLC.

## What the recording checker caught

The old checker accepted a test copy that lost its last five seconds of
audio. It also accepted a file that had a two-second break in the audio
but matching timestamps at both ends.

Eight deliberately damaged copies of a ten-second M03 sample covered
delayed starts, missing sections and early endings on either
track. All eight passed the old check. The revised checker rejected all
eight and accepted the untouched sample. A separate simulated input
checked what happens when both tracks end early together.

The 200 ms threshold allows for ordinary timing variation. Across 33 earlier
recording reports the largest starting difference was 74 ms and the longest
interval between audio blocks was 50.833 ms. The checker reports the
timestamp before a gap so a reviewer can find it in the video. A continuous
track can still contain missing dialogue, so listening remains necessary.

All four reviewed campaign MP4s matched their original SHA-256 hashes
and passed a full decode with the new checks.

| Mission | Video frames decoded | Difference between final audio and video timestamps |
| --- | ---: | ---: |
| M13 | 19,553 | 9.167 ms |
| M01 | 34,404 | 0.833 ms |
| M02 | 72,768 | 1.500 ms |
| M04 | 47,282 | 20.167 ms |

## M03 · The Plot Erupts

USB24 used the private dev540 build, the original Easy setting and waypoint
input with assistance off. The game displayed its FPS counter with reduced
diagnostics. The crossing introduced in [dev533](DEV533_ARCHIVE_AND_VALLEY.md)
took 1.34 seconds from waypoint 10 to 11, down from 9.93 seconds on dev532.
Havoc still turned back at the wreck to collect a data disc. The whole
stretch from waypoint 8 to 13 took 42.58 seconds, down from 48.00.

The recording stayed in review. Havoc spent much of the opening facing
the beach wall. He later stayed at waypoint 25 for over 100 seconds,
died and began reloading. The operator ended the test. The original
executable and 29 tracked files matched after restoration.

The full 432.7-second recording decoded 25,933 video frames at 59.939
frames per second. The game counter was readable in 2,012 samples taken
at 5 Hz. Its median was 44.5 FPS, including time spent standing still.
The lowest complete ten-second window started 243.6 seconds into the
recording and had a median of 23.65 FPS. The 28-second valley excerpt
contains just the approach and crossing. Its median was 46.95 FPS.

The renderer unpacked all 30 shader blocks without error. The log showed
nine first-use links and no disk or compiler key to add. The stop during
reload left no final level summary. The original footage stays local.

| Evidence | SHA-256 |
| --- | --- |
| USB24 session log | `eea1173aef2bf419eb710878e79d9e8e81359a1ec59eda003f9afefc5b57b978` |
| USB24 raw recording | `bdd6971167cdd17148dcf6de6c83aff117c8f2f849a87da8607ee93fad12642a` |
| M03 valley excerpt | `c2dca14a83614ad12f54482acb21d9c498e509a7691cdec818db64880938373f` |

## M05 · Deadly Reunion

The [dev541 player executable](DEV541_PLAYER.md) loaded a temporary save
through Single Player → Load Game on a physical PS Vita. The test sent
timed button presses and checked menu selections on the PC. Frame profiling
was off. The game’s yellow counter was on. No waypoint route ran.

The [four screenshots](../docs/HISTORICAL_SCREENSHOT_TIMELINE.md) come from
run 05. The player regained control, a civilian turned toward Havoc and
the game issued the objective to locate Hotwire. EVA displayed that
objective as pending. Exit Game returned to the main menu after 2,162
game frames. This checks a saved start and the menu path. It does not
establish mission completion or sustained performance during movement.

The USB picture went dark several times during the briefing. FFmpeg
detected 17 intervals in run 04 and 18 in run 05 between the initial
transition and the final fade. At least 99% of the image was black for
more than 85 ms in each interval. The longest mid-briefing gaps were
1.018 and 1.034 seconds respectively. Compare the physical display with
the USB feed before assigning the cause to the game or the capture path.

The first two load attempts ended in the menus. Run 04 reached gameplay
but a rear-touch request failed and the test stopped the title. Its
recording decoded all 7,487 video frames with both audio channels present.
The original executable and all 29 tracked files matched after restoration.

Run 05 used buttons only. The final Quit dialog stayed on screen after
two remote Cross taps. The test stopped the title and verified the original
executable, 29 tracked files and removal of the temporary save, fonts and
FPS flag. The initial [menu check](DEV541_PLAYER.md) had quit cleanly.
Repeat with a physical button press to distinguish a missed remote input
from a game issue.

The raw recording decoded 16,314 video frames at 59.939 frames per second
with stereo audio. The private menu-to-gameplay excerpt ends as the
civilian leaves the frame. It retains the wait at Load Game and the
intermittent dark frames during the briefing. Its 4,792 video frames and
3,747 audio blocks passed the continuity checks. During nine seconds of
stationary gameplay, the 45 readable samples of the game counter had a
median of 59.9 FPS. USB frame delivery and the game’s frame rate are
independent measurements.

Both runs unpacked all 30 shader blocks. The completed M05 level summary
from run 05 recorded two first-use links, 75 µs in total, with no disk
loads or compiler calls. Neither run produced a new shader key.

| Evidence | SHA-256 |
| --- | --- |
| Run 04 session log | `55d77c81c9c824d54978d7eaf4c98336c3ff99dc45d47a37c6b410ab1e3f445c` |
| Run 04 raw recording | `675952ee308f08e92cf84d4f2e8182a9b002cb82768767b1ac64ae99d4292dd3` |
| Run 05 session log | `c27274f063ed3519f91c93406490fa4f292c813ea2bd344cdbf8ab35542dce08` |
| Run 05 raw recording | `17f844313427b8152841b390c3759270c312dda3d67248d9fee83ecb0f163285` |
| M05 menu and gameplay excerpt | `533b5c89d0385a3e1409066b834d53d25676f21e3baafc6a7cb128205b9073ef` |

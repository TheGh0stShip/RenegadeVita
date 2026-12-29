# Renegade Vita on PlayStation TV · A3.5-dev483

December 28, 2026 · [Watch with sound](https://thegh0stship.github.io/RenegadeVita/#pstv) · [Direct MP4](https://thegh0stship.github.io/RenegadeVita/dev483-pstv-m02.mp4) · [GitHub copy](https://github.com/TheGh0stShip/RenegadeVita/blob/gh-pages/dev483-pstv-m02.mp4)

**Gameplay starts at 0:16.** All 522 consecutive frames in the
20.63-second gameplay excerpt made it into the video. This part
averages **25.3 fps** at the game's original speed. The rate varies
with the scene. This clip cannot establish performance across a mission.

## What the clip shows

The recording starts at the main menu. The highlight moves through
**Single Player → Load Game**, then the selected save resumes **Armored
Assault (M02)** at the dam. Movement and turns come from short, timed
controller inputs sent remotely to the paired PlayStation TV. No mission
pilot ran. This shows a checkpoint in the alpha, with no claim of a
fresh mission start or a completed playthrough.

## Where the picture and sound came from

The console reported PlayStation TV and the active application
`RNEGA3101`. Its executable matched the native ARMv7 build below.
The recorder took pictures from the 960 × 544 front buffer after
presentation. The hardware copied each sampled view at 480 × 272.
The player shows that image at double size under a separate build
label. This is an internal capture, so it shows neither the physical
console nor the HDMI output. Recording can affect performance.

The audio comes from the game's stereo output on the same run. The
recorder logged successful blocks of 1,024 samples per channel at
48 kHz using the video clock. WWAudio music was disabled for this
session. The export uses AAC stereo. There is no microphone input,
movie audio or added soundtrack.

## Frame timing and edits

| Elapsed | Picture | Checks |
| --- | --- | --- |
| 0:00–0:14.441 | Menu and save selection | 463 recorded pictures, averaging 32.1 fps |
| 0:14.441–0:15.691 | Loading shortened | One 1.25-second title card with silence |
| 0:15.691–0:36.323 | M02, moving along the dam | 522 of 522 presentations, game frames 189 through 710 |

The recorder requested a picture on every presentation. The menu
ran faster than the recorder could write. It kept 463 of 805 menu
presentations in the edit. Its longest interval was 460 ms on the
load screen. The final save list remains on screen through the
confirmation sound.

Across the full checkpoint run the recorder kept 706 of 722 gameplay
pictures. Two gaps fell outside the published interval. The edit
omits loading, the first 7.87 seconds of the checkpoint and the end
of the run. Inside the continuous gameplay shot, median frame spacing
was 41.47 ms, the 95th percentile was 47.05 ms and the longest
interval was 55.36 ms. Whole seconds contained 21 to 34 frames.
No frame interpolation or speed change was applied.

### How the excerpt compares with the whole run

The PSTV logged a timestamp for every M02 frame, including the 16
pictures that the recorder missed. The full checkpoint run averaged
**25.0 fps**. The published excerpt averaged **25.3 fps** on the same
clock. The longest interval in the full run was 75.045 ms, so the
excerpt leaves out the slowest frame. Both measurements include the
cost of recording. Neither measures a whole mission.

| PSTV game clock | Frames | Median interval | Longest interval |
| --- | ---: | ---: | ---: |
| Whole M02 recording | 1–722 | 41.564 ms | 75.045 ms |
| Published gameplay | 189–710 | 41.615 ms | 55.383 ms |

These intervals use the game's frame log. The slightly different
numbers above use the capture timestamps. All 522 source pictures
in the excerpt have distinct JPEG payloads. A fresh decode of the
published file matched every gameplay timestamp within 0.5 ms.
The original [prerecorded movies](DEV485_MOVIE_PLAYBACK.md) run at
15 fps. Gameplay in this clip follows the PSTV's own timing.

### How the same route ran without recording

We repeated the route on the paired PSTV with the recorder off. The
executable, checkpoint and three controller input sequences matched
the recorded run byte for byte. The two runs started at the same
position. During movement the game averaged **25.04 fps with recording**
and **25.15 fps without it**. The published shot tracks the speed of
this part of the game closely.

| Window | Game frames | Seconds | FPS | Median | P95 | P99 | Worst |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Recording on, full run | 1–722 | 28.868 | 24.98 | 41.564 | 46.824 | 52.789 | 75.045 |
| Recording off, full run | 1–685 | 27.084 | 25.25 | 41.233 | 47.370 | 53.867 | 65.974 |
| Recording on, movement | 87–619 | 21.248 | 25.04 | 41.626 | 47.501 | 52.789 | 55.383 |
| Recording off, movement | 67–582 | 20.474 | 25.15 | 41.590 | 48.101 | 53.867 | 64.566 |

The last four columns give milliseconds between consecutive frame
timestamps. Each movement window runs from one frame before the first
position change over 0.001 game units to the last such change. It
includes short gaps between input sequences. The published edit
starts partway through the walk and continues after the player stops.

The walks covered 67.25 and 67.88 game units. The endpoints were
0.57 units apart. Comparing positions at each whole unit of travel
from 10 to 60, the largest separation was 0.29 units or less.
The repeat had normal music playback enabled and 351 entries in its
first-use list, compared with 347 during recording. This pair of runs
cannot isolate the cost of the recorder or predict handheld speed.

All 685 renders closed on the repeat. The game returned through EVA
to the main menu and quit cleanly. The test verified input release,
the restored executable, saves, settings, diagnostic files, first-use
lists and the previous capture listing.

### Playback checks

The MP4 uses variable frame timing. All 986 output pictures, including
the title card, decoded in order within 0.5 ms of the edit timestamps.
Short fades at the audio cuts avoid clicks. The decoded stereo tracks
correlated above 0.99 with the original samples for both shots. Local
Chromium tests at desktop and phone widths verified playback, audio
decoding and seeking into gameplay.

A separate check downloaded the live MP4 and matched it byte for
byte to the copy on GitHub. The decoder returned 522 distinct
gameplay pictures. We also followed **Jump to gameplay** in desktop
Chromium at normal speed with audio enabled. The browser's presentation
counter reached 522 and its playback quality counters reported zero
dropped or corrupt frames. The page received 511 frame callbacks.
Callbacks can skip a presentation, so the timestamp comparison above
uses the file itself. Playback on other devices can vary.

## Checks and limits

The first take on dev482 lost 474 audio blocks and kept only 323 of
717 M02 pictures. The longest gap during play was 8.865 seconds. That
take stays private. Dev483 holds up to 80 seconds of audio in memory
until play ends and doubles the image queue from four slots to eight.
Only development builds support this option. See the
[capture instructions](../docs/DEMO_CAPTURE.md).

The dev483 recorder passed 16 focused tests. The pure host suite
passed 1,431 tests across 190 modules. The fast diagnostic build passed
19 package identity checks. The VPK contained seven application files.
Vita3K received the same executable and stayed closed. The last full
canonical build for this change was dev482. No player package changed.

The console reported player control and 18 objectives on M02 entry.
Its 722 frame records show no incomplete renders or missing textures
reported by the counters. The game exited cleanly. All controller
inputs were released. The previous dev478 executable, two saves,
three settings files, four diagnostic files and the prior capture
listing were verified after restoration.

## SHA-256 records

| Item | SHA-256 |
| --- | --- |
| Published MP4, 17,076,840 bytes | `2db6ef6846a0abc890b309f06b64b44f89de845dd234e2e84c278a3ac7378f66` |
| Poster | `9e689af9a991082889478dc5ec64ed300eb50a14e83f7983809573212110f828` |
| Diagnostic ELF | `2dbc714e197fb365dcd2968fbeb30a3c49302dab2e21407b7776bbc5880a5ed9` |
| Diagnostic VPK | `2e33506b4a78b362d08533e4826e58a741bb332f357659b12d5ad2f1b449d08e` |
| PSTV executable | `d657d99a81f51505d77986bf89120e024348093dcc98175b35475f06e45e2dad` |
| Local session log | `32967cae4c2af204a6cb747b1810c05b86a0808025299eff70af9a4cd0ebb069` |
| Local frame records | `e5ec7b4a1e029e812c882074c643a2bb737d9205ce1a92753cb6e11de5e59347` |
| Local evidence receipt | `b1b48b889f52cbd9c6e3261a8515ec55334ab433ad0afe8b3e54d882c663f92e` |
| Repeat without recording, session log | `f9d3a02d9299592d428cd8386d884a732257d502cc0070085e90e8d63891fc08` |
| Repeat without recording, frame records | `8c60b587118da868f72e5226616f4e73f0231feeef8ed1446b396f8f36d31744` |
| Repeat without recording, evidence receipt | `5c080528c375736ec554bee2f4a962b9b7ea58ba20d5bfdaf883b85926e3b2da` |

Only the reviewed MP4 and poster are published as new media. The
raw pictures, audio blocks, console logs and player files stay private.

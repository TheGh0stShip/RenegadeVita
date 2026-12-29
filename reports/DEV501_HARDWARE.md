# Dev501 on handheld and PlayStation TV

**December 29, 2026 · Physical tests of the [internal diagnostic build](DEV501_CAMPAIGN_AUDIO_AND_RENDERING.md)**

Both consoles ran the same native ARM executable from [1341e3e6](https://github.com/TheGh0stShip/RenegadeVita/commit/1341e3e6480b20533a29a23d1daaa3d1537bbfd4).
The installed SELF matched the VPK on each device. The tests used the
original campaign and menu paths with short, timed controller inputs.
No campaign pilot, teleport, health assistance or objective skip was
enabled on either device.

## M03 beach checkpoint

The same 765,634-byte checkpoint came from a previous M02 to M03
transition on a physical PSTV. It occupied an unused numbered slot during
testing. On PSTV, both opening movies reached their final frames, with no
audio samples left queued. The movie player dropped 5 of 230 and 8 of 475
intermediate video frames respectively. The menu route was **Single
Player → Load Game → slot 2**. On handheld, the development launcher
opened that checkpoint directly. Both restored M03, granted control,
moved on the beach, opened EVA, returned to the main menu and quit
cleanly. The checks do not establish a full mission clear.

The table uses the entire M03 flight CSV from each run. The engine rate
uses the reciprocal of mean frame duration. The elapsed rate divides
the number of frame intervals by the time from first to last frame.
The percentiles use every row, unlike the rolling 120-frame log sample. Recording was on for PSTV and off for the
handheld. The movement durations and audio settings differed too. Treat
the rows as two observations, without inferring a device speed ranking.

| Measurement | PSTV | Handheld |
| --- | ---: | ---: |
| Load start to first frame | 21.892 s | 23.386 s |
| Frames with complete render | 266 / 266 | 391 / 391 |
| Mean FPS from frame durations | 36.77 | 37.31 |
| FPS from elapsed frame timestamps | 36.08 | 36.88 |
| Frames over 33.33 ms | 21 | 32 |
| Frame time, median / p95 / p99 / worst (ms) | 26.06 / 37.39 / 45.68 / 53.63 | 25.14 / 35.94 / 43.15 / 49.37 |
| Simulation, median / p95 / p99 / worst (ms) | 7.40 / 15.65 / 27.73 / 33.14 | 6.91 / 16.89 / 25.16 / 31.87 |
| Renderer, median / p95 / p99 / worst (ms) | 18.17 / 21.88 / 26.14 / 31.93 | 17.11 / 23.58 / 25.52 / 28.93 |
| Distance traveled, game units | 25.24 | 6.67 |
| Real / simulated elapsed (ms) | 7,476 / 7,476 | 10,684 / 10,684 |
| Final heap in use (bytes) | 130,399,928 | 113,546,168 |
| Successful output blocks | 5,319 | 3,312 |

Both logs show zero recovered load failures and no failed or starved
audio output writes. Both flight traces recorded zero missing textures,
backend errors, failed stream opens or incomplete renders during this
short route. The EVA logs show all four encyclopedia lists and the
Objectives tab selected. The visibility guard itself is covered by the
[callback test](../tools/test_campaign_presentation.py).

### Long audio streams

The M03 checkpoint did request the opening effect on both devices.
Each reported 466,943 frames at 22,050 Hz for `x3b_hoverxplode.wav`.
At frame 120 the largest tracked PCM image was 583,772 bytes on each
device. An earlier dev488 PSTV M03 slot 2 load recorded 1,871,368 bytes.
The new maximum is consistent with the bounded decoder. Other effects
were active, so this is not a per-file heap measurement. The direct
[host comparison](DEV501_CAMPAIGN_AUDIO_AND_RENDERING.md) checks the
individual image and every decoded sample.

M03 also reported 13 failed sound read-ahead entries and three failed
shared asset loads on PSTV. The prior dev488 checkpoint reported the
same counts and the same 25,164,066 read-ahead bytes. These counters
lack names. They do not establish that 13 audible sounds are missing
or that every required asset played. Keep these entries open for
content review.

### What the recording establishes

The internal PSTV recorder stored 3,356 stereo blocks at 48 kHz with
zero dropped audio blocks. Music was excluded. The first and last
recorded M03 frame numbers are 1 and 266, with 198 actual pictures.
The average across those timestamps was 26.83 recorded fps. The longest
gap was 614 ms. A review of the original pictures shows the menu
selection, load list, shoreline, movement and HUD. This recording
missed 68 gameplay frames and remains a private review aid.
The [public gameplay demonstration](DEV483_PSTV_VIDEO.md) remains the
continuous M02 excerpt.

The 19.238-second review copy uses 389 menu pictures followed by the 198
gameplay pictures, with the loading interval removed. Each encoded timestamp
matched the captured timeline within 0.5 ms after the cut. Comparing decoded
audio to the aligned source gave correlations above 0.998 per stereo
channel in both segments. This checks the exported samples. Sound at the device speakers remains
unverified.

## M10 conversation and objectives on PSTV

The source was a standalone host save made after 600 neutral frames
at a 16 ms step. The physical test used a one-shot launch of an unused
slot, with recording off and no movement. First frame took 25.511 s
from level load. The original game restored control, three objective
records and conversation M10CON064 at state 2, action 100064, remark 0.
Remarks 1 and 2 followed at frames 48 and 220. The conversation ended
at frame 458. All three requested sound arrivals succeeded by frame 600.
The trace cannot confirm replay of the partially elapsed first line.

EVA showed only pending primary 1003. Its label, status and description
were present and the description matched. The two hidden records did
not add visible rows. The initial scene trace had 2,573 static entries,
434 dynamic entries and 1,475 lights. The host trace counted 437 dynamic
entries. The reason for the difference remains unknown.

The input guard paused the test after frame 600 when a second target
appeared. No inputs were sent until it cleared and the same title,
executable, log prefix and live session were rechecked. The game kept
running. It completed 2,818 stationary renders, then exited through
EVA and Quit. Frame timestamps give 59.83 fps. Median, p95, p99 and
worst render-loop durations were 16.50, 17.10, 20.39 and 26.81 ms.
The provider wrote 4,620 audio blocks with zero failures or starves.
No incomplete renders, texture misses or backend errors were recorded.
The movement distance was zero. Late-mission load, objective completion
and play under movement remain open.

## M08 memory check on PSTV

The goal 14 checkpoint came from an assisted host setup. The PSTV
loaded it in 28.301 seconds. Five objective records were present. No
movement or pilot ran during this test. At frame 10,800 health was 100,
the campaign clock reported 180.457 seconds of real and simulated time,
and two measured frames had exceeded 33.33 ms. The audio provider had
written 10,406 blocks without failure or starvation. The separate
read-ahead counter recorded 19 failed entries, as on dev444.

| Counter in bytes | Frame 120 | Frame 10,800 | Change |
| --- | ---: | ---: | ---: |
| Free video memory | 12,669,056 | 12,139,280 | −529,776 |
| Attached depth storage | 0 | 524,300 | +524,300 |
| Textures | 70,440,360 | 70,445,816 | +5,456 |
| Meshes | 131,818 | 131,818 | 0 |
| Heap in use | 109,560,416 | 110,419,224 | +858,808 |

One 256 × 256 depth allocation and the texture increase account for all
but 20 bytes of the free video memory change. Heap use at frame 10,800
was 22,464 bytes below frame 600. The memory check reported 99,115,336
bytes of heap headroom with no stop. These sampled values show no
sustained growth after warm-up in this interval. They cannot exclude
spikes between samples or establish a margin in a moving scene.
[Dev444](campaign/M08_READINESS.md) used the same checkpoint but included
a short lateral movement and had a smaller heap budget. The comparison
does not isolate the effect of a single change.

EVA selected objective 804 from three visible rows with matching text.
The final runtime count was 11,076 measured frames. The separate campaign
clock counted 11,077 ticks in 185.045 seconds, about 59.86 per second.
On shutdown the flight recorder retained only the final 4,096 frame
rows. The runtime log supplies the longer counts and the two memory
samples above. Those retained rows cover frames 6,981–11,076. Their worst
frame took 19.348 ms. The full-session maximum was 36.293 ms at frame
17. The game returned through EVA and quit cleanly.

## Identity and restoration

The paired checks found each title idle before deployment. Local backups
and on-device hashes matched before each replacement. Each run used
a free save slot. After every test the original executable and 23
PSTV files or 29 handheld files were verified on that device. Inputs
were released or their channel confirmed shutdown. The verified logs end in a clean dev501 exit.

| Item | SHA-256 |
| --- | --- |
| Runtime SELF, both devices | `3d0222c0ad94f84725d7a190d513ebb6bcc99b0ca978ab2606effbab9a863175` |
| M03 source checkpoint | `a4559f670b733de3e6e4d24a4f01f4e8932b6b88168b6efcbe122baad44efed0` |
| PSTV M03 log | `714c1a35435bbb209e8cb27962c149375f48e87bd19db7985611c5c70ca125e8` |
| Handheld M03 log | `fc032025ea6dc5957d6d7820f28db86038a48894d8ac7310e330df0cf176e73d` |
| M03 review video | `d8d27a7143eff61c5c5b0f660646334fc37d44aa2ae279cf09c6a21b8c8b2b23` |
| M10 source checkpoint | `8b01d76c9e1757257599329ae6ec1a368063b4b27dd8c520c45e59e8c53b8db7` |
| PSTV M10 log | `66a28168b9de4b0e6442f661cc6f6e7bfec48b4431f901b7ffcf7557dbeb710b` |
| M08 source checkpoint | `fd525f5bd34c880dc1dd9a925683845693b064144fd836f0c4c7c81d6ccad885` |
| PSTV M08 log | `298174ff9ad6f60dfb68f5d4672115ea8e1d94a7781c1041dafe47be7b00b322` |

The source saves, original logs, per-frame traces, recordings, settings and
device backups stay private. These trials do not establish a full campaign
clear, sustained frame rates during combat, suspend and resume, or
[retail-content parity](RETAIL_CONTENT_PARITY_CONTRACT.md).

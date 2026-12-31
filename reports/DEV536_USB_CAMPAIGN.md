# Dev536 · Campaign capture and route checks

December 31, 2026 · Internal test. Public downloads are unchanged.

## What changed

The [PC capture tool](../docs/DEMO_CAPTURE.md) now accepts recordings and live previews up to one hour. It checks each audio channel separately. A loud left channel previously hid a missing right channel. The new check reports peak and RMS levels per side and fails when either side is missing or peaks at or below −65 dBFS. A recording can still have brief gaps or incorrect dialogue timing.

The [M05 and M06 routes](../tools/campaign_pilot/README.md) change the automated player's movement. The original game still awards objectives, controls companions and handles inventory. No change to player controls, enemy behavior, health, mission scripts or the renderer.

## M06 · The Grip of the Black Hand

### Handheld baseline on dev534

The second attempt on Easy reached the original victory event and a three-star score. The recording continued into M07. The engine presented all 1,362 frames of the M07 briefing. The earlier attempt ended before the château entrance.

The 13:17 MP4 starts on the successful attempt's loading screen and ends on the score screen. It stays in review. Havoc spent 93.25 seconds between the entrance and library, 79.91 seconds getting upstairs and 258.36 seconds between objective 603 and the lab. The video shows several returns to the same doors. Those delays make this a poor demonstration of normal play.

| Location in the MP4 | Start | Lowest ten-second median |
| --- | ---: | ---: |
| Leaving the lab with Sydney | 10:50.2 | 23.7 FPS |
| War room | 4:31.8 | 31.6 FPS |
| Approach to the library | 1:28.4 | 35.9 FPS |

The [offline reader](../tools/analyze_gameplay_fps.py) accepted 3,317 readings of the game counter at five samples per second. The median was 43.6 FPS. None of the readable samples fell below 20. Each ten-second window requires 50 consecutive readings. Hidden and unreadable intervals are excluded.

The file contains 47,801 video frames at 59.939 frames per second with stereo sound. The last audio and video timestamps differ by 4 ms. Only the loading and score screens had five-second blocks below −65 dBFS on both channels. The capture rate measures the USB stream. A single rendered frame can appear in several video frames.

### Handheld retest on dev536

The revised player reached the war room on the first attempt. Between the château entrance and the library the route took 4.17 seconds, down from 93.25. From the library to the war room it took 18.09 seconds, down from 79.91. Both measurements use the simulation clock at the same original zones 101149, 101362 and 101373. These are two different runs, with different combat and inventory.

**The retest did not finish M06.** After collecting the health and armor in the room, Havoc went back downstairs for more pickups. He spent over a minute returning to the lower stairwell instead of operating the computer. The operator stopped the take. The key check, the descent to the lab and the escort still need a handheld retest.

A 42.54-second excerpt shows the approach. It contains 2,551 video frames with stereo audio. The last timestamps differ by 7.5 ms. The game counter was readable for all 213 samples, with a median of 51.0 FPS and a lowest ten-second median of 34.3. The excerpt ends before the detour and cannot establish a whole-mission improvement.

### Route comparison on the host

Dev536 keeps Havoc in the library on the way to the stairs. It checks for the level 3 key after the war room conversation because receiving objective 603 alone did not guarantee pickup. It also guides him down to the lab floor before allowing supply detours and keeps him with Sydney through the first two side rooms.

The table gives the simulation clock in seconds on the first attempt. All runs started on Easy at 10 seconds. The variable steps repeated 17, 21, 24, 26, 25, 33, 30, 20, 17 and 35 ms. Each pair used the same host executable, map and starting conditions.

| Step | War room, old → new | Lab, old → new | First attempt, old → new |
| --- | ---: | ---: | --- |
| 16 ms | 148.16 → 87.60 | 231.28 → 437.15 | Loss → win |
| 33 ms | 113.45 → 79.43 | 223.82 → 240.22 | Win → win |
| 50 ms | 145.55 → 79.20 | 268.61 → 144.75 | Loss → win |
| Variable | 147.14 → 83.66 | 604.65 → 163.08 | Loss → win |

The four revised runs had no goal timeouts. The lab was still slower twice, particularly at 16 ms. A fresh host executable from the canonical build repeated the variable run's war room, lab and victory times at 83.66, 163.08 and 379.19 seconds. Route time measures progress through a mission. It does not measure renderer speed.

### Follow-up after the handheld detour

Two more host trials kept Havoc on course through the computer and key pickup. One went directly to the console. The other visited the supplies by the stairs first. Both reached the computer in under 20 seconds from the war room in all four timing tests, but the direct route finished three out of four missions and the supply stop finished two. The packaged route finished four. Neither trial replaced it. Recheck the optional pickup behavior across floors before another recording.

## M05 · Hotwire's house

The route now ignores optional pickup detours through the doorway and while waiting for objective 503. In matched sets of 33 ms, 50 ms and variable-step trials, the median time from completing route step 5 to completing step 15 went from 83.66 seconds to 34.56 seconds. Seven of eight attempts that reached step 5 completed this stretch before the change. Eleven of twelve did after it. These medians exclude unfinished stretches and many attempts ended before step 5. No run in these sets finished M05.

## M07 · Evacuation

Three handheld attempts on dev534 ended 2.20, 0.22 and 2.10 seconds after reaching waypoint 124572. The game had already announced minimum safe distance earlier on each approach. The corresponding slowest ten-second medians were 36.1, 35.3 and 35.1 FPS. These attempts identify a repeatable route problem. They do not establish a defect in the original mission or frame pacing. A fourth attempt began during log collection and was stopped.

On the host the current route completed objective 710 on the first attempt at 16 and 33 ms. It failed at 50 ms and on the variable sequence. Stopping earlier on the approach and walking straight to a previously successful position each worked in one of four cases. Adding another waypoint after the existing one tied the current route. None of these alternatives went into dev536.

## Capture and package checks

The background recorder used the handheld's USB video and stereo audio. It opened no desktop player. Windows and Linux decoded the same 1,936 frames in an early M06 sample. The check rejected a copy with the right channel muted and passed a full M02 clip with 65,490 frames. Tests cover the one-hour command limit. A full hour of live recording with that command remains unverified.

All 129 focused tests and 84 ASan/UBSan probes passed. The canonical build used the retained dev318 host validation log alongside these fresh checks. All 20 identity checks passed. All nine files installed in Vita3K matched the private VPK. The emulator was not launched.

| Dev536 artifact | SHA-256 |
| --- | --- |
| ARM ELF | `9cfa435211240137da2bef22578686e913674b08af1778b453e380947fde5109` |
| SELF | `f34dac0de2cfed086f261de0ed64ad1997d721cf091e58934cabb2474f9489dd` |
| Private VPK | `0f1dc65117211fb1f4ce923cfa36e0ebb0ef8ebf871ecc6523c2043b828bc4ab` |

The private package and recordings stay local. The build retains the 84,344-byte shader pack with 1,386 programs. Its SHA-256 is `1d20b9cfa160b77377b5e8c516c57cbdd7f90e6df9bfce8952be982780450903`. The first 18 USB sessions matched that pack. Seventeen had complete startup evidence. The earliest menu session ended before unpacking finished. No session logged a fixed-function compile or disk first use. The idle-device checks after USB17 and USB18 found no additional compiled program to package. Runtime links still occur.

USB17 and USB18 ended with controlled title stops. After each one, the original executable and all 29 tracked files matched their preflight hashes. The handheld was idle. This does not verify a normal application exit or establish physical acceptance of dev536.

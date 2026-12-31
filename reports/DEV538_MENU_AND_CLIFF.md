# Dev538 · Campaign menus and the M08 cliff road

December 31, 2026 · Internal alpha · Native ARM build

## Leaving a mission while the loading picture is still up

The game can open EVA or a terminal dialog before the first visible gameplay
frame. The application used to treat Exit or Load at that point as a failed
session and close. The issue reproduced in the application loop on the host.

The [application](../port/platform/vita/a30_main.cpp) now follows the chosen
destination when the campaign has a bound player, an observed pause, exactly
one menu or load destination, and clean game and audio teardown. The log
records `PAUSE_BEFORE_RENDER`. That path gives no credit for a gameplay frame.
A missing player, a failed render or a teardown error still fails the check.

An independent review found two gaps in the first implementation on dev537.
The original death dialog can request a deferred exit through GameInitMgr.
A restart can also replace a world before it presents a frame. The
[runtime](../port/platform/vita/a31_vita_runtime.cpp) now tracks the deferred
request and counts those replaced campaign worlds separately. Successful
gameplay still requires geometry from a presented frame. The counts live in
the session result and do not change the save format.

The [host regression](../tools/test_demo_menu_return.py) runs the actual
application loop with simulated sessions. It covers eight ordinary and deferred
cases plus 84 combinations of first load, restart, exit, reload and errors.
The new deferred-exit test failed on dev537. The full set passed on dev538.
The original popup, standby timing and first-frame exits still need a physical
test. Ordinary campaign play does not exercise those timing cases on demand.

## Why the pilot kept returning to the cliff

The dev536 handheld recording showed Havoc peeking around the cliff and
walking back. After passing zone 109604, the pilot chose three optional
health pickups in succession. Its short movement counted as progress, so
the check for standing still never fired. The first two pickup attempts ran
out of time. The pilot selected another pickup before reaching zone 109610.

The [M08 route](../tools/campaign_pilot/M08.route) now keeps the pilot
on the original five legs through the research gate. The normal objective
803 check follows the gate. This changes automated controller input only.
The player character, enemies, collision, damage, difficulty and scripts
are unchanged.

### Matched host replays

All 12 pairs used the same host executable, normal player state on Easy,
no assistance and no restarts. Seven pairs died before the cliff.
The five remaining pairs reached the same entry zone at the same time in
both versions.

| Check | Original route | Revised route |
| --- | ---: | ---: |
| Reached 109604 | 5 | 5 |
| Cleared the bend at 109610 | 1 | 4 |
| Entered the research gate at 100008 | 0 | 3 |
| Completed M08 | 0 | 0 |

The four successful crossings took 7.4 to 7.6 simulated seconds each. The
route selected no optional pickups on those five legs. A longer 16 ms replay
cleared both lifts and reached 109592 before the player died approaching
109583. One early elevator still took three trips. A separate waypoint
experiment reduced that to one trip at 16 ms but left the player with less
health and armour. That experiment is outside dev538.

### Physical Vita retest

The first two unassisted attempts on Easy ended before the bend. On the
third, Havoc crossed from 109604 to 109610 in 7.5 seconds. He continued
through 100361, 109613 and 109616 and reached the research facility at
100008 without selecting a pickup on those five legs. Objective 803
appeared as pending. He rode the great lift, reached 109592 and died
approaching 109583, route step 23 of 38. The run did not finish M08.

The local review clip shows the road through the gate with the in-game
counter visible. The 90-second source interval had 450 readable samples
at five per second. The median was 41.0 FPS. The lowest ten-second median
was 24.3 FPS, with 3.0 seconds below 20 FPS across the interval. The MP4
contains 59.94 video frames per second and two verified audio channels.
The last video and audio timestamps differed by 5.5 ms.

The test stopped the title after the third death. It provides no evidence
of a normal application exit. The controller released its inputs. The
original executable and all 29 tracked files matched after restoration.

## What counts as integration

The [earlier review](campaign/CLAUDE_INTEGRATION_REVIEW.md) tracks 213
numbered submissions and their variants. The December 31 review separately
covered 666 assignments through four native rotations and two earlier
batches. There were 662 individual reports and 457 distinct change files.
Assignments include rechecks, rejected experiments and negative findings.

| Area | Current decision |
| --- | --- |
| Text, controls and mission interactions | [Dev522](DEV522_RETAIL_FONTS.md) adapted sentence growth, relabelled menus, HUD coordinates, input and interrupted M03 and M05 interactions. |
| Archive opening | [Dev533](DEV533_ARCHIVE_AND_VALLEY.md) reproduces the failed open and checks a successful retry on the same object. |
| Frame cost | Keep [dev534’s lookup](DEV534_GAMEPLAY_PERFORMANCE.md). The [weather experiment](DEV535_WEATHER_PARTICLES.md) stayed off after the handheld comparison. |
| Menus | Several reviews pointed to the same exit path. Dev538 uses one narrow change and keeps the original render checks. |
| Next checks | Verify discoveries after Load and Restart, mission-end callbacks, delayed audio and first-use texture binding. Measure changes independently in the M04 upper deck and M02 power plant. |

## Build and evidence

The 156 focused tests passed. All 84 ASan/UBSan probes passed with verified
log hashes. The canonical build reused the retained dev318 host validation
log and ran the current suite of 609 tests with one skip. The 20 package
identity checks passed. All nine files installed into Vita3K matched their
VPK entries. The emulator was not launched.

The embedded shader pack still contains 1,386 programs in 84,344 bytes.
The audit through dev538 checked 20 USB logs from 14 builds, including
19 complete startup sequences. It found no new fixed-function shader
compiler or disk keys. Runtime linking continues. The first incomplete
startup cannot establish full coverage.

| Artifact | SHA-256 |
| --- | --- |
| ELF | `f6b99adc33db91f03ff826f1cbc7f2e5f8f8c74cb3d0fd781f1536c49e81f694` |
| Packaged executable | `13ba1bff7a47dcf3209d134347f2f137de6d5b8ef255f8147cce6854872d650c` |
| Private VPK | `39084741229d95f64b8c6ef1c45c22a78569f3db43de5cfc5a681421d6da3fdb` |
| Shader pack | `1d20b9cfa160b77377b5e8c516c57cbdd7f90e6df9bfce8952be982780450903` |

The private VPK, original game data, recordings and work logs stay local.
Public downloads remain [dev419 and the dev433 prerelease](../README.md).

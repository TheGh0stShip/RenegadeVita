# Sound loading during the campaign · A3.5-dev490

December 28, 2026 · Internal alpha

M03 can start with much less memory for audio after a mission change
than after launching the game. In [dev489](DEV489_PLAYER_BUILD.md),
the PSTV allowed 4,998,112 bytes of sound read-ahead on the beach after
M02. Loading the beach from the main menu on dev488 allowed 25,165,824.
By frame 600 in M03, six sound requests across the dev489 session
had taken more than 50 ms. At least one came from before the
transition. The game logs the time from a request to the arrival of
its data. That number cannot identify a specific line or measure
how long a player heard silence.

## What was wrong

The [file recorder](../port/platform/a35_first_use_recorder.h) keeps
each sound that still needed a file lookup, in order of first use.
The [sound plan](../port/platform/a35_level_sound_plan.h) assigned these
names one priority and then retained the order in which it scanned
the definitions. That put some late encounters ahead of early requests.
It could also demote a sound scheduled to play in the first frame.

For example, three M03 voice files from the opening conversations
occupied positions 201, 184 and 192 in the host plan with the PSTV's
history. They now occupy positions 74, 81 and 98. A size-only replay
of batch admission at the dev489 allowance placed seven of the first
20 recorded names in memory before this change and all 20 afterward.
This model omits the console's prior resident buffers and I/O deadlines.

Dev490 keeps startup sounds first. Other recorded names follow in the
order the game requested them, including those absent from the original
plan. Known sounds retain their positional setting. The shared sound
budget, archive order within each admitted batch, effects mixer, voice
playback, conversation timing and mission scripts are unchanged.

## Original engine checks

The [regression](../tools/test_audio_sound_ends.py) adds a mixed-case
history to M02 with an ambient loop, two footsteps, a vehicle sound
and a file absent from the plan. Before the change the loop lost its
startup priority. The updated engine keeps the loop first, retains
the spatial flags and orders the other four entries without duplicates.

In a separate comparison, both host executables loaded each mission
twice in one process, with a 5 MiB allowance. Each started with an
independent copy of the same console history. The second cycle could
use additional names learned on the first. The counts below come from
the game thread's file factory after the preparatory caches.

| Mission | Prior sound names | Ready at first load, before → after | First cycle requests | Second cycle requests |
| --- | ---: | ---: | ---: | ---: |
| M01 | 339 | 81 → 127 | 11 → 5 | 9 → 3 |
| M02 | 272 | 68 → 104 | 12 → 5 | 11 → 5 |
| M03 | 420 | 94 → 105 | 14 → 10 | 13 → 11 |

That totals 70 requests before and 39 after. These count WAV requests
that reached the file factory after cache checks. Multiple requests can
refer to the same file, and some involve no storage read. Each first plan
kept the same files, groups, positional settings and file sizes.
With no history, all three first plans matched in order too. Those
six cycles made 70 requests before and 72 after. Request counts vary
between runs, especially for ambient effects. These counts cannot establish
a frame rate gain.

## M02 to M03 on PlayStation TV

We used the same M02 checkpoint and five movement plans as the
[dev489 repeat](DEV489_PLAYER_BUILD.md). Both runs loaded first-use
lists with 351 names in M02 and 517 in M03.
The physical PSTV reported title `RNEGA3101` running the executable
in the player VPK. Development checkpoints, the campaign pilot and
media capture were off. Menu and movement input came from the host.

The player resumed before the scientist scene, regained control,
crossed the roof, reached the score screen and continued with rank 2.
The studio logo, introduction and briefing finished with no dropped
pictures or logged audio waits. The game uploaded all 1,631 pictures
of the briefing in 108.716 seconds. **The original movies run at
15 fps.** The game clock below measures gameplay separately.

### What the loader changed

| M03 measurement | Dev489 | Dev490 |
| --- | ---: | ---: |
| Planned files | 1,221 | 1,221 |
| Read-ahead allowance in bytes | 4,998,112 | 5,030,904 |
| Files ready on entry | 79 | 99 |
| Planning time in ms | 267.705 | 263.036 |
| Read-ahead hits through frame 600 | 32 | 52 |
| Requests marked late through frame 600 | 26 | 18 |
| Evictions through frame 600 | 59 | 42 |
| Peak read-ahead bytes through frame 600 | 4,997,970 | 5,030,400 |

The [read-ahead counters](../port/platform/a35_sound_readahead.h) reset
per level. Both builds prepared 24 decoded files and reported two
missing entries. The count alone cannot establish their names.
Both builds also reported the same 18 failed M02 read-ahead entries
at load. Missing entries remain open.

The [audio provider](../port/audio/vita/renegade_miles_provider.cpp)
keeps separate counters across the process. By M03 frame 600, waits
longer than 50 ms fell from six to three across the two sessions.
Total request-to-data time fell from 1,205.058 to 880.787 ms, while
the number of waits rose from 53 to 65. The single worst wait also
rose from 149.381 to 181.930 ms. Dev490 had already logged that peak
by M02 frame 600. Neither build reported a failed or outstanding
arrival at the M03 sample. These totals can include overlapping waits.
The M02 samples ended at different frames, so subtracting the final
M02 counters would still include different amounts of M02 gameplay.

### Gameplay timing

The controller plans were byte-identical. Movement started at frame
376 on dev489 and 304 on dev490. Both walks covered about 25.25
game units in 4.24 seconds and finished within 0.01 units of each
other. Each window starts one frame before the first position
change above 0.001 and ends at the last such change. Times in the
table are milliseconds between consecutive console frame timestamps.

| M03 walk | Intervals | FPS | Median | P95 | P99 | Worst | Mean simulation | Mean rendering |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Dev489 | 139 | 32.77 | 29.677 | 35.067 | 42.422 | 48.560 | 6.641 | 23.551 |
| Dev490 | 131 | 30.88 | 32.005 | 37.030 | 43.244 | 46.863 | 7.576 | 24.501 |

The lowest positive samples of free user memory and VitaGL memory
were the same on both runs, 15,728,640 and 151,288,384 bytes
respectively. Dev490 logged 1,045 frames over 28.497 seconds, averaging
36.64 fps including time standing still. All 1,045 renders closed
with zero reported missing textures, backend errors, stream open
failures or audio write failures. The two runs ended at different
times. EVA listed one objective on dev490. Dev489 added its second
at frame 1,173, beyond the end of this run.

**Decision** — keep the ordering fix in the internal alpha. It
preserves startup priority and improves coverage of the first
requests within a fixed allowance on the host. The PSTV walk was
slower on this run. Different movement start times, memory allowances
and simulation costs limit the comparison. Repeat the walk with
the same start cue and longer observation before drawing a conclusion
about speed. Check that later sounds still arrive in time.

The game saved on the beach and quit cleanly through EVA and the
main menu. The paired test restored the previous executable, two
saves, three settings files, four diagnostic files and first-use
histories. The original 134 capture entries remained in place.

## Was there speech on the beach?

A separate test on the earlier diagnostic build, dev488, used the
M03 autosave from dev489. We compared the game's stereo output with
the five speech files identified by the original conversation and
sound definitions. The first attempt stayed in place until the
player died at frame 1,238. The input sequence timed out and the
title was stopped. The unflushed audio file was empty.

On the repeat, the player moved around the rock, opened EVA and
quit normally. The recorder finished 2,615 stereo blocks at 48 kHz
with no reported drops. Music was off. Pauses in the submitted audio
during the frontend and loading make a single continuous sample
clock unsuitable. The comparison used the time on each block and
matched the M03 pictures to the game's frame log.

| Conversation | Text ID | First active frame | Frame time (s) | Speech onset (s) | Correlation |
| --- | ---: | ---: | ---: | ---: | ---: |
| M03CON039 | 4315 | 306 | 8.416 | 8.450 | 0.394 |
| M03CON039 | 7703 | 411 | 12.003 | 12.034 | 0.243 |
| M03CON001 | 4246 | 457 | 13.429 | 13.463 | 0.370 |
| M03CON001 | 3178 | 743 | 21.554 | 21.591 | 0.495 |
| M03CON012 | 4266 | 775 | 22.347 | 22.380 | 0.568 |

Times are relative to the first M03 frame. We resampled the 22,050 Hz
speech to 48 kHz and located the first two seconds of each line, or
the entire line if shorter, in the downmixed game output using
normalized cross-correlation. Independent portions of each line
also aligned. All five matches landed 31–37 ms after the first
logged frame for that line. These are estimates at the mixer.
They do not measure speaker latency or prove that every word is clear.

The test opened EVA before the last line could finish. It would end at
about 30.54 seconds and the final gameplay frame was at 29.09.
Only the opening six seconds of that line have a sustained match.
Repeat without pausing to check the ending. Dev488 loaded M03
directly with more memory available. This sample cannot verify
the sound heard on dev490 after finishing M02.

## Build checks and limits

The engine test failed on the old code and passed after the change.
All 14 focused tests passed, including address, undefined behaviour
and thread sanitizer checks. The pure suite passed 1,431 cases in
190 modules. The canonical build ran 596 tests with one skip and
four more groups of 5, 32, 1 and 1 tests. It reused the existing
dev318 integrated host validation log.

All 852 staging patches applied. The ARM link check found 1,637
script factories, 38 owner initializers, 40,925 slots and 5,148
overrides. All 19 package checks and 18 artifact checksums passed.
The VPK had seven application files. Vita3K received the matching
executable and stayed closed. The linker still reported different
enum sizes between FFmpeg and the game, and a missing GNU stack
note in `crtn.o`.

The [published video](DEV483_PSTV_VIDEO.md) shows a different
checkpoint on dev483. This dev490 run collected timings without
recording media. It cannot establish visual or audio quality.
The lift route, the rest of M03, handheld testing and the other
[campaign beta checks](campaign/BETA_READINESS.md) remain open.
Public dev419 and prerelease dev433 are unchanged.

## SHA-256 records

| Item | SHA-256 |
| --- | --- |
| ARM ELF | `2fb59b429b3548afb3716c8ea288bfae639e6cd08788732ff7a60d210d0093ef` |
| VPK | `76196aef4710db0290976f386df888c75894b9b044c625562655bcb719d2efe5` |
| PSTV executable | `f4ed4047d49a3140519d717f85ba25b6ae5916ef85940a3d29b5c6eca2db6dc7` |
| Session log | `25dc9522422d31d7964af103259268ef405838a5d5c9c30afdd687a3a9a1f446` |
| M03 frame records | `42f15cbd794e6f399c86e5ed370913ef131ef503aa553ed5144d996c6c2023ad` |
| Hardware receipt | `9ac354db2da420a13d50fdf76aef6db284166c7b7df61efa98ebc2ed8dc03093` |
| Dev488 interrupted audio test receipt | `fe555fd2284a543988a771dc766247e806f01a8dbca36d601fe0e53c8a264c58` |
| Dev488 repeat audio test receipt | `b8a7bd78d26fde219ef9d61436cc1623a7447fd465551bd79081cd6af92e5a44` |

Only the report and code changes are public. Player files, game data,
recordings and diagnostic logs stay private.

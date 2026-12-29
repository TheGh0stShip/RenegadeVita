# Campaign input and audio

## Gentle stick input

[Dev491](../DEV491_ANALOG_CONTROLS.md) applies the left stick’s radial dead zone once. The original camera sliders receive fractional motion on each frame. The PSTV turned by an estimated 1.27° after 16 short nudges. Check stick drift, driving and the M02 to M03 route with the revised controls. Repeat on handheld.

## First use of a sound

[Dev490](../DEV490_SOUND_LOADING.md) keeps sounds that start immediately
first, then prepares earlier misses in the order the player encountered
them. The same report compares five opening lines in M03 with the actual
stereo mix on dev488. The end of the fifth line remains unverified.

WWAudio reads a sound when it is first played, on the game thread. The
handheld owner session (dev420) holds 555 such reads during play, 6.4 s in
all, with 6.2 s of it in frames that were already late; one read took 309 ms.
The loading screen had read 26 to 31 weapon and explosion sounds per level,
but kept only those up to 20,000 bytes, so the rest was read again in play.

`A35LevelSoundPlan` lists the sounds of a level from its objects, spawners,
weapons, vehicles, pickups, cinematic scripts, conversations and surface
effects. `A35SoundReadahead` reads them on a background thread, one file at a
time, and hands the image over at the first use. `A35SoundForesight` reads
the shared sounds on the loading screen, at most 1.5 s, and the rest during
play. The next lines of a running conversation, and those of soldiers within
50 m, go first. The current Vita runtime allows up to 24 MiB for sound files
awaiting playback. The shared memory budget can reduce that allowance.
The original sound definitions and conversation scripts still govern playback.

When the memory is full, the sounds many objects share (weapons, vehicles,
scripts) stay, unless a line of a conversation finds no other room. A
soldier's remark may take the place of a planned single sound and is left out
if there is none. The next line of a conversation may take that of a remark
too. A line that has been spoken goes first. Without a budget no file is
opened, and one frame opens one file at most, also when files are missing.

`tools/list_script_sounds.py` writes the table of sounds that only the code of
the mission scripts names, 113 in all. The largest is the 2D mix of the Orca
crash in M13. The limit for one file is 512 KB, because the sliding tank of
M02 (`x2d_mtank_slip.wav`) has 425,020 bytes.

Scripts on placed objects (`M00_Play_Sound` and others with "Sound" in their
name) get the sound as a parameter. The plan did not know them, and most play
in the first frame. On the handheld (dev429) M02 read 13 files in that frame,
7 to 17 ms each, 169 ms together. The figure of 945 ms for `Create_Sound` in
the same line of the profile is a projection from a few timed calls. The plan
now reads the parameters of the active scripts (`Add_Script_Parameters`). What
these scripts play at once (in M02 25 files, 1.8 MB) is read before everything
else, because the loading screen has time for about 50 files only. This frame
lies before the first picture, so it shortens the loading screen. Spoken ones
that do not loop, such as the announcements of destroyed buildings, come with
the lines of the mission. In the host engine M02 then reads 30 instead of 44
files on the game thread after loading, and 7 as before after a reload.

Files requested on the game thread by the host engine, with the read-ahead
off and on (requests for files that do not exist are included):

- M13 intro, several runs: 90 to 103 off, 14 to 23 on.
- M01 intro: 58 to 62 off, 28 on.
- M02 resume: 51 and 52 off, 44 on in the first cycle; 11 and 7 in the second.
- M11 restart: 93 and 102 off, 77 and 84 on.

The rest of the log output is the same on all four levels. The number of sample starts varies from
run to run in both settings and the ranges overlap. Host storage is fast, so
these runs show the count, not the time saved.

Of the sound names in the handheld log the plan contains 60 of 63 for M13,
45 of 58 for M01 and 34 of 60 for M02. Missing are mainly random ambient
sounds, thunder, flyover aircraft of M01 (the console runtime adds the ones it
knows), and on M02 twelve EVA lines, building announcements and the buggy.

Later additions: rain, wind and thunder on levels that begin with them or
whose scripts start them, and the sounds inside the flying models of the M01
and M03 scenes, which no definition names. On the host, rain started in M09 by
the check asked for its two files on the game thread; with the plan it does not.

Hardware has not run this. On the same route, compare the `sound-load v2`
calls and total time, late frames, loading time and free heap with the
preparation of sounds off and on, and read the `sound read-ahead v1` lines.

## Decoding

A sound is decoded as a whole when its voice starts. The loops appended one
sample at a time. They now write whole blocks into output of the right size.
All 10,241 retail WAVE files (538 million samples) decode to the same samples;
on the host the time fell from 31.6 to 11.7 ns per sample. The console time is
not measured.

The cache of decoded sounds held 4 MB for the whole session. It was full after
the first level, and since the loading screen evicts nothing, the preparation
of the next level stopped after a few sounds. Now each level starts without
the idle sounds of the previous one. The current decoded cache gets 4 to
8 MiB, depending on the allowance above the 24 MiB read-ahead cap. The
buffer for WAVE files that start again and again grew from 320 to 512 KB, so
that both surf loops of M01 (494,808 bytes) stay in it.

## Missions and the end of a sound

Mission scripts continue on three kinds of events. What happens to each when
the sound cannot be heard:

- **End of a conversation.** Each line has a time, and the conversation goes on
  when it is up. It never waits for the sound. A line without text, preset or
  sound takes 2 s.
- **Logical sounds** (`Create_Logical_Sound`, heard by scripts). They need no
  file, no voice and no driver, and stay until every listener has been asked.
- **End of a sound** (`Monitor_Sound`, `CUSTOM_EVENT_SOUND_ENDED`). The scene
  counts the play time itself, so distance, culling, a stolen voice, a starved
  mixer, switched-off effects and the pause menu do not matter. Saves keep it.

One case did not end: a sound whose data could not be read or decoded. The
voice reports the length 0, this replaced the known length, and a sound of
length 0 is never counted. Such a sound now keeps the length of its data, or
gets 2 s when that is unknown, as a line without sound does. Missing files are
unchanged: the original game creates no 2D sound for them at all, and lets a
3D sound wait silently. 64 retail presets name files that were never shipped,
and about 150 ambient sounds use them.

| Mission | Steps that wait for the end of a sound |
| --- | --- |
| M01 | The five EVA lines at the detention terminal open the pen. The bombing ambience and the Comm Center engineer also use it |
| M04 | The torpedo sabotage repeats its warning; the objective is counted directly. The submarine set piece (gun, impact, explosion) |
| M05, M11 | Artillery ambience |
| M13 | Battle ambience |
| All others, tutorial | None apart from placed ambient sounds |

Only the pen in M01 is progress. Without its event the controller opens it
after 30 s. Host runs with the voice files of that chain refused:

| `A31_HOST_SOUND_REFUSE` | Pen opens, before | now |
| --- | --- | --- |
| `00-n:short`, files cannot be read | after 30 s | after the five lines, 2 s each |
| `00-n:cut`, the end is missing | after the lines | after the lines |
| `00-n:absent`, files are missing | after 30 s | after 30 s |

The mission is won in every case (`A31_HOST_M01_PEN=terminal`).

With every sound of the game unreadable (`A31_HOST_SOUND_REFUSE=:short`) the
host probes gave these results:

| Mission | Probe | Result without sound |
| --- | --- | --- |
| M01 | `A31_HOST_M01_PEN=terminal` | won |
| M02 | `A31_HOST_M02_SECURE=207` to `211`, each `-cleared-late` | all five pass |
| M03 to M08, M10, M11 | the mission probes of `a31_interactive_main.cpp` | pass |
| M09 | `A31_HOST_M09_MOBIUS=1` | differs between equal runs, see below |
| M13 | `M13_INTRO_SMOKE` | the scripted scene completes; the probe itself demands audible sound and says so |
| Tutorial | loading and reload | pass |

In M09, one of four runs without sound won (33 ms steps, victory at frame
6367). In two Mobius stopped on his walk until the probe gave up, at two
different places. The fourth was ended by a time limit at frame 7800, when he
had hardly moved for 1,600 frames. Runs with normal sound won in 16 and 33 ms steps, a run with all
files missing too. The mission can therefore be won without sound and no
script of that part waits for one. Why Mobius stops is not known; the probe
moves the player by position, which may be the cause.

## The first audio update of a level

The first update after loading M02 took 325 ms and after restarting M01 330 ms
on the handheld (dev420). Of the 325 ms, 292 ms were the music file, which now
loads in the background. The rest is decoding the ambient sounds around the
player, 15 to 31 ms, and releasing the sounds of the previous level.

Both now happen on the loading screen: `A35_Release_Previous_Level_Sounds` and
`A35_Prepare_Start_Sounds`. Sounds decoded in the first update, host engine:

| Level | Before, load / reload | Now |
| --- | --- | --- |
| M02 | 3 / 3 | 0 / 0 |
| M11 | 2 / 2 | 0 / 1 |
| M01, M13 | 1 / 1 | 1 / 1 |

In M01 and M13 a script creates that sound in the first frame, so there is
nothing to prepare while loading; only the releases move. This remains open:
in dev424 the first update of M01 took 62,562 us on the handheld. On hardware
read `A4 <level> start sounds v1` and `Vita_WWAudio_Frame_Update` in window 0
of the frame profile.

## Sounds released on the wrong thread

WWAudio waits two seconds before it releases a sound that left the scene.
Until now a separate thread did the release. With the sound it also dropped
the last references to the attached model, the emitting game object and the
callback, all of which the game thread uses without a lock.

A thread-sanitizer build of the host engine, running the retail M01 intro,
reported four data races, each between that thread and the game thread:

- `ReferencerClass::operator=`: the thread unlinked a soldier's finished
  footstep sound from his reference list while `SoldierGameObj::Handle_Legs`
  was linking the next one.
- `RefCountClass::Add_Ref` on a vehicle model against `Release_Ref`.
- Two on a particle buffer that the thread retired, by destroying a whole
  model, while the renderer walked it.

`WWAudioClass::On_Frame_Update` now releases what has waited long enough.
The delay is unchanged. The same build then reports no race on the M01 or
the M13 intro. `tools/test_audio_release_owner.py` fails with the previous
thread and passes now.

A handheld crash in `AudibleSoundClass::Play` (dev420, M01) read a user
object pointer that was not an object. Damage of this kind can produce that,
but the dump holds no stack or heap, so the cause of that crash is inferred.
Hardware has not run this change yet.

## Music opens in the background

Every music start, and every return from the pause or EVA menu, opens an MP3
of 1.5 to 4.5 MB: `Set_Active_Sound_Page` releases the paused track's handle
and `Resume` opens the file again. The provider read the whole file and ran
`mpg123_scan` over it on the game thread. The only console figures are for the
414,744-byte `level0_pt1_music.mp3`, 59 to 675 ms, so a level track up to ten
times that size stops the game for longer. Miles read streams in the
background from a small buffer.

`AIL_open_stream_by_sample` now reads the first 64 KB and the last 128 bytes
of an MP3 of at least 128 KB, starts playback from that, and hands the open
file to one loader thread. The thread reads the rest in 64 KB pieces and then
scans it. It takes neither provider mutex. The game thread opens and closes the
file, because the file factory lends archive handles to that thread only. A
voice whose next bytes are not in memory is silent and keeps its place. A
track resumed in its middle starts when the scan has built the seek index. A
failed read is retried for one second.

| Host check | Result |
| --- | --- |
| Generated CBR, VBR and MPEG-2 mono tracks, sanitizers | Output bit-identical to whole-file playback, from the start, from the middle and through the loop point |
| 44 of the 47 retail MP3s (three are under the test's 256 KB) | Same |
| Open time, `onyourfeet.mp3`, 3.7 MB, cached disk | 0.3 to 0.9 ms, was 7.6 to 38.5 ms |
| M11 `CAMPAIGN_RESUME`, original WWAudio | Two cycles pass, no decode failure |

Until the scan is done, the length of a file without a Xing tag is an estimate
from its rate, at most 0.23% above the scan on the retail tracks. The memory
held per track is unchanged, apart from a second decoder until the first seek.
On the handheld the opening of the M13 track fell from 23,579 to 872 us of
preparation, and the whole first audio update from 39,972 to 16,123 us.

The host engine decodes MP3 when the machine has libmpg123, so its runs cover
the music too.

## Sound of the movies

In all 14 movies the sound track is 0 to 40 ms longer than the picture, and
both start at 0. The handheld (dev424) played EA_WW and R_Intro in 15,354 and
31,641 ms with 15,360 and 31,659 ms of sound, without waiting for sound once
and with one of 705 frames left out. The clock of the picture starts with the
first drawn frame, and the sound with it. Nothing was changed. The mission
movies have not been logged on hardware: `audio_waits` in the `playback stats`
line must stay 0, because sound that once arrived late stays behind.

## Dev373 · PSTV dialogue after the opening

Fresh M13 prepares six measured troop remarks via the original
conversation, translation and sound definitions. It uses at most 96 KiB
of spare level wave budget with the original deadline and memory floor.
Preserve WWAudio stream selection. Clear on reload and shutdown. Both host
orders passed two original M13 cycles including blocked and short budgets.
The intro probe reached two prepared requests per enabled cycle.

The quiet PSTV run prepared 88424 bytes in 55763 µs and served six
requests by frame 5160. The mission log contains all six conversation
names. It cannot establish audible quality or exact dialogue timing.

| First 5160 standalone M13 frames | dev372 | dev373 |
| --- | ---: | ---: |
| Control frame | 3374 | 3401 |
| Over 33.333 / 50 / 100 ms | 254 / 76 / 23 | 242 / 81 / 22 |
| Time beyond budget, seconds | 10.904 | 8.396 |
| Resident sound time on late frames, seconds | 4.052 | 3.691 |
| Final 120 median / p95 / p99, ms | 22.786 / 26.811 / 29.648 | 22.900 / 29.560 / 34.038 |
| Worst frame, ms | 1358.910 | 916.539 |
| Sampled heap maximum, bytes | 48047936 | 48656264 |
| PCM peak bytes | 4680866 | 4748984 |
| Silent writes | 1 | 1 |

Keep as a bounded trial. Timing and AI varied. The increased 50 ms count
and p99 preclude claiming general FPS improvement. Across 6000 dev373
frames, open/read/close took 1483056/1841480/380550 µs on late resident
loads versus 14753 µs in lock acquisition. At frame 4214 an 8764-byte
engineer line took 704788 µs. Investigate shared immutable archive access
before growing the list further. Test independent cursors, file handle
pressure and suspend/resume. Original simulation and event owners remain.

PSTV stopped, save matched. Runtime and report under
`build/dev373-ci/pstv/quiet/` have SHA-256 values
`64b5a9b7d1b12736698a59f3f9967d602b9280d2e5acc50d5215937c39e87b8c`
and `3c392b7767821c2c9e89c54dd1f4b4ab29e9d680f3a92476977b8af36092be43`.

## Dev370 · M13 opening dialogue

Fresh M13 reuses the six localized WAVE images already read for decoded
PCM preparation. The audio factory hands out detached RAM files. Keep the
384 KiB total and 192 KiB per-file caps and ordinary archive fallback.
Clear at control, level change and shutdown. Two host orders passed two
cycles each with identical sound IDs and frame counts, 30 requests and
independent cursors. Eight simultaneous readers outlived clear under
ASan/UBSan with leak detection in a separate probe.

| Quiet PSTV M13, same six lines | dev369 | dev370 |
| --- | ---: | ---: |
| Total stream read time, µs | 156589 | 981 |
| Median / peak read, µs | 25315 / 34883 | 110.5 / 458 |
| Preparation during loading, µs | 148398 | 1003864 |
| Sampled heap peak through 840, bytes | 42318624 | 42642752 |
| Frames over 50 ms through 840 | 10 | 3 |
| Worst frames in windows 3–6, ms | 77.6 / 62.9 / 69.4 / 59.4 | 48.3 / 27.6 / 22.3 / 34.2 |

The 323414 bytes served 12 requests by control at 3395. Keep the stream
reuse for the observed playback reduction. Loading was slower in this run.
At 5160 the last 120 frames measured 22.704/26.665/29.332 ms median/p95/p99.
Worst cumulative frame was 1089.112 ms. Counts above 33/50 ms were 241/84.
PCM peaked at 4754618 bytes with six recoveries and no silent or failed
writes. One run does not prove overall speedup, audible quality or retail
parity. The PSTV title stopped and the save matched. Quiet runtime SHA-256
`edac26f90c9aaec032a52da0ac91e126362a9584542950337ba98ce4bcd23dad`.

## Dev369 low queue recovery on PSTV

Dev368 recorded four silent writes after mixer lock misses with an empty
queue. The next API exit was observed 1–9 µs later. This does not identify
the lock holder. Below 768 queued frames, retry without sleeping for up
to 16 µs or 32 attempts. Retain the silence fallback and cap attempts even
if the clock stops. The tradeoff is bounded CPU use on the output thread.

In one quiet 165-second standalone M13 run, control arrived at frame 3378.
At 5160, six recoveries and 6558 writes had zero failures and zero silent
writes. PCM peaked at 4710676 bytes. Median/p95/p99 over the last 120
frames were 22.716/29.132/33.501 ms. Cumulative worst was 1207.073 ms,
with 253 frames over 33 ms and 79 over 50 ms. Keep the audio change for
retesting. Tail latency varied and the Level0 read alone changed from
675469 to 59319 µs. No FPS or listening verdict follows from this pair.

Local log `build/dev369-ci/pstv/quiet/runtime.log` SHA-256
`40b3f1e809e3863fbed36e4525d16ebbb9a23b756b7d67806b2f1cc31c9ae52d`.
The title stopped and the save matched the backup.

## Dev368 physical PSTV M13 comparison

With the same 165-second standing start as the quiet dev367 run, the
ordinary path reached player control at 3367 without an automatic image
bundle. The first 5160 frames included 244 above 33 ms and 84 above
50 ms. The last 120 of those measured 22.817/29.671/31.196 ms for
median/p95/p99. The 1717 ms maximum was worse than dev367's 913 ms.
One pair of runs cannot establish an FPS improvement.

| Frame | Time in ms | Evidence |
| --- | ---: | --- |
| 1 | 916 | Initial simulation and rendering |
| 2230 | 787 | Add_Static_Sound and sound creation in window 18 |
| 3367 | 530 | Original player control returned |
| 3368 | 1717 | PostThink, object creation and sound in window 28 |
| 3370 | 1434 | Timer 117 on object 1200001 logged 1114 ms nearby |
| 3502 | 549 | WW3D asset load within PostThink in window 29 |

MissionX0.h identifies timer 117 as EQUIP. MissionX0.cpp starts
Level0_pt1_music.mp3, grants POW_AutoRifle_Player twice, selects the
weapon and attaches Havoc_Script. The next stream sample at 3391 reports
675469 µs on the 414744-byte music read, versus 78960 µs on dev367's
quiet run. Time those calls separately. Preserve the grant count and
original event order. Timer 134 is the separate SNIPER_EXCHANGE event.

At frame 5760 output had zero failed submissions and four lock misses
that produced silent buffers. All four observations reported an empty
queue. The next API exit was observed 1–9 µs later. This does not
identify the lock owner. The low-queue path currently makes one immediate
retry after querying the device. Measure bounded retries against hardware
deadlines before adopting any scheduling change.

The final quiet log is build/dev368-ci/pstv/quiet/runtime.log with SHA-256
`655b402be5932922cc4beed3de981afd0cc35a7607fcedef03e1fe0e11785b40`.

## Dev367 physical PSTV M13 comparison

The [first run](M13_READINESS.md) included live log pulls and a manual
frame. The second ran for 165 seconds without transfers or controller
input. Both used the standalone mission with the automatic loading
capture. Neither run moved Havoc. Compare only the first 5160 frames.

| Reading | Live | Quiet |
| --- | ---: | ---: |
| Original control enabled at frame | 3338 | 3351 |
| First frame, ms | 1797 | 913 |
| Frames above 33 ms | 275 | 261 |
| Frames above 50 ms | 100 | 87 |
| Subsequent logged frames at least 500 ms | 6 | 2 |
| Last 120 median / p95 / p99, ms | 22.931 / 29.039 / 30.673 | 22.391 / 28.755 / 29.933 |

The second run still stalled for 635 ms at frame 494 and 655 ms at 846.
Both windows include StreamSoundBufferClass::Load_From_File. This path
opens the archive member, reads up to 4096 bytes and publishes statistics
under the Miles lock. The PCM prewarm does not eliminate these steps.
Measure file open, header read and lock wait separately before changing
the cache. An Add_Static_Sound observation near a conversation does not
establish that the current spoken line caused the hitch. Do not attribute
the difference between runs to a single setting or to the dev326 input
stall. Loading, storage state, mission timing and capture activity vary.

The second session is appended to build/dev367-ci/pstv/quiet/runtime.log,
SHA-256 `27dd702e4aa122025e8ac5d85a61de003dec2b5cb146a0b7af02d02e1d9a816b`.
Use the last lifecycle start. The original save hash matched again.

See [dev361 repeated sound measurements](REPEATED_SOUND_LOOKUP.md) for
the host cache change. The physical trace below predates that work.

## What the physical trace establishes

The executable and final log hashes match the [dev326 physical
cycle](../DEV326_PHYSICAL_CYCLE.md). Fourteen of fifteen logged frames
at or above 500 ms were first frames. Keep cold starts separate from
continuous gameplay. The remaining event was M13 frame 486, lasting
1,329,062 µs with 1,310,513 µs inside the once-per-frame input scope.
Controller, touch, development input and WWUI shared that scope.

Across 78 window maxima the profiler reported sound-buffer file loading
above 33 ms in three resident and one streaming case. M03 window 1
reported 89,038 µs for the resident loader. These are inclusive estimates.
The profiler times the first two calls per scope and samples later calls.
For example, window 55 estimated 1,610,926 µs for render-object creation
in an 89,612 µs frame. Do not sum nested scopes or interpret a sampled
cost as the duration of a single call.

## Corrections and host evidence

- Unchanged command metadata used to drop a held development input for
  one frame at each 100 ms poll. With the corrected poll path a two-second
  hold persisted for 120 samples at 60 Hz with 20 metadata queries and one
  command read. The simulated clock also covered an 80 ms storage delay
  across expiration, failed reads, marker removal and the physical Start
  abort. Ordinary play skips the development channel by default.
- On a partial stdio read the archive reader wrote the next bytes over
  the beginning of the destination. A three-byte read limit reproduced
  the error on an eight-byte payload. The corrected reader advances the
  destination, respects member bounds and returns the completed prefix on
  an I/O error. This applies to the Vita and Unix host paths.
- WWAudio accepted an incomplete file read as a successful stream load.
  The loader now requires the smaller of 4096 bytes and the file length,
  clears stale metadata on failure and preserves caller-owned file handles.
  Fixture checks exercised both loaders while another thread attempted
  to acquire the mixer lock. These failures were reproduced with injected
  I/O conditions. Their occurrence during the original Vita hitch is unknown.
- Six sanitized host runs covered twelve engine cycles with nonzero audio
  output and zero reported decode failures. Six M13 voices matched frame
  counts across cold and prepared opens in both orders. M03 restored
  both gunboat radio variants. Both eligible resident samples matched
  their source bytes and consumed 18,368 bytes combined. The existing
  preload avoided two file lookups per prepared cycle.
- A separate host diagnostic traced M01, M03 and M11 preload misses to
  Visceroid attack (163849267) and idle (163849266). The three mission MIX
  indexes and always.dat, Always2.dat and always3.dat contained neither
  `visc_attack.wav` nor `visc_idle3.wav`. This agrees with the
  [asset audit](ASSET_CLOSURE.md). The older hardware log records counts
  only. No asset substitutions or changes to retail files.

Local evidence is under `build/dev356-ci` and managed log directories
`dev356-voices-210434`, `dev356-radio-210640`, `dev356-wave-210705`
and `dev356-missing-210631`.

## Next physical comparison

Repeat the same M13 intro and M03 opening with no live transfers, first
with ordinary controls and then with diagnostic input. Compare the frame
profile's controller, PSTV Ext2 where relevant, front and rear touch,
WWUI keys, development input and file read, write and stat scopes.
Use the same route, camera and detail settings. Separate first frames
and record median, p95, p99, worst, free-memory low water, audio
starvation deltas, dialogue timing and visible results. No physical
speedup, audio acceptance or cause of the M13 hitch is established yet.

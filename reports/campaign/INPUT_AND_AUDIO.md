# Campaign input and audio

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

# A3.5-dev276 | Audio sampling at mission boundaries

## Physical evidence from dev269

M01 quicksave A ran for 25,896 frames and the following M02 segment
ran for 27,244. The 30-frame sample counter crossed both load boundaries.
The first M02 campaign row still had M01's 175,046 ms track and cursor
6,045,207. The first M02 quicksave B row retained the 145,978 ms track.
The first 24 and 20 frames respectively could report the preceding load.
These rows cannot establish what the player heard.

The median extra interval on the sampling phase was 10.690 ms in M01,
9.318 ms on transition to M02 and 6.687 ms on M02 reload. See
[dev275](DEV275_PERFORMANCE.md) for distributions and exclusions. Memory
and audio shared that phase. Their individual contributions remain unknown.

## Change and risk

Refresh audio and memory on frame one of each load. Later optional sound
samples try both locks and defer if either is busy or positional updates
are pending. Keep the previous complete observation and retry on the next
frame. Sustained contention can age the observation. Window counters expose
deferrals. Mandatory checkpoints and frame one still wait for fresh data.
This leaves original WWAudio playback, positional updates and file callbacks
in control.

The M01 and M02 reloads spent 771.124 and 850.554 ms respectively in the
first audio update. The recorder now separates the latest stream image
read from decoder preparation including reacquiring the mixer lock.
A sample can include a load-time open, and multiple opens between samples
leave only the latest timings. Do not assign the cost to the reporting frame.

## Host comparison

The manual mixer fixture held the mixer mutex for 1,500 microseconds.
Two runs per path in ABBA order discarded ten warmups each and retained
200 contended calls per path. Times below are microseconds.

| Query | Median | p95 | p99 | Worst |
| --- | ---: | ---: | ---: | ---: |
| Blocking | 1610.317 | 1633.419 | 1650.228 | 1652.197 |
| Optional | 0.210 | 0.280 | 0.310 | 0.340 |

All 200 optional calls deferred. All subsequent uncontended reads succeeded.
The three-load sanitizer test forced contention on frames 31 and 32,
recovery on frame 33 and fresh first samples. Fifty focused checks passed.
Local evidence is in `build/dev276-ci/{sample_bench.log,sampling.log,io-tests.log,mix/run.log}`.

GitHub run 50083330812 failed the test inventory contract on b2c8277e.
The updated manifest registers the dev275 pool and dev276 flight fixtures.
All five checks in the manifest and two fixture modules passed locally
including a repeat of the flight test. See `build/dev276-ci/manifest-tests.log`.

Two original-engine M01 intro cycles at a fixed 33 ms host step matched
dev274 on name, byte count and success for all 114 opens. The replay used
the retained dev258 sanitizer harness with rebuilt audio components.
It recorded 93 WAVE reuse hits covering 6,847,456 logical bytes and 94 PCM
stream hits. Reading the 2,801,156-byte mission MP3 took 28.945 and
14.309 ms. Preparation took 1.060 and 0.851 ms. These host observations
do not justify duplicating the track in Vita memory.

## Hardware comparison pending

Compare the same saves, camera and route against dev269. Measure frame
and post-frame median, p95, p99 and worst, audio updates, silent blocks,
deferrals, stream reads and free-memory minima. Check audible continuity
and menu artwork on the device. No new Vita FPS, memory high-water or
visual result is available. No changes were made to the installed dev269 executable.

The canonical build completed all 697 ARM steps and 583 checks. It retained
the dev211 integrated host log. All 18 manifest and 16 diagnostic entries
verified. Vita3K installed the matching package without launch.

- VPK SHA-256 `c9e7cf496cf56013fe2ea843dbcc3ad92c47e8f16ec41743d50900b1d70895e5`
- SELF SHA-256 `af4534a43965311ee4f6f25d3ba3036963f39edeb484d0d0605fb4b555b573c6`

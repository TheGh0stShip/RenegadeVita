# Dev267 audio during stream preparation

## What changed

Physical dev265 produced 1,315 silent mixer blocks by M01 frame 38,760.
The [device report](DEV265_PHYSICAL_CAMPAIGN.md) records player-observed
interruptions around speech, vehicle destruction and combat. A stream open
could still hold the recursive Miles lock through a storage read even
after the provider released its own acquisition.

The provider now serializes API callers with a recursive mutex. The
outermost acquisition also locks the mixer. After detaching the old pooled
source, a scoped guard releases the mixer while private data is read and
decoded. It retains the API mutex so another client cannot release or
reassign the handle. A callback or cache lookup takes the mixer normally
and restores the window on return. The guard reacquires the mixer and
restores the original depth before publication or error handling. The
output thread only tries the mixer lock. No new output thread, PCM queue,
gain change or gameplay clock adjustment.

The scope depends on balanced API calls and synchronous WWAudio file
callbacks. Those callbacks open, read, seek and close files. They do not
release the opening voice. Other API clients can still wait for file I/O.
Existing voice state can advance during preparation, which is the desired
output behavior. The separate position update path still synchronizes on
the mixer and pending-position queue.

## Host contention replay

The regression in tools/vita_audio_deferred_position_test.cpp opens a
76,860-byte WAV while a different voice plays. A worker tries the production
mixer mutex in the read callback and mixes 256 stereo frames. Success
requires nonzero samples, a detached opening voice, and exclusion of
other API clients. Checks cover successful and short reads, zero through
two outer locks, callback re-entry and lock restoration at each level.
The initial default-mode reproduction mixed 2/6 buffers on 7a84145.
Dev267 mixed 6/6 in mode 0 and 6/6 in mode 15. The optimized and sanitized
tests passed.

A separate stress fixture forced a mixer attempt inside each of 1,140
reads per run with one or two outer locks in the observed 12:102 ratio.
Across three runs at default settings, the original produced 0/3,420
nonzero buffers at those points and dev267 produced 3,420/3,420.
Peak host process RSS was 4,100 KiB for both. This deliberately forces
overlap. It cannot predict the frequency of hardware underruns.

## Host M01 comparison

For each variant, two M01 intro cycles used the same Steam data, 33 ms
simulation step and 1,800 frames per cycle. All ended with 277 objects.
The instrumented host variants read the same sequence of 114 names and
sizes totaling 19,736,068 bytes. The replay had 108 successful WAV opens
and six unsuccessful MPEG opens on each variant. The host mission binary
lacks the Vita MPEG path. Separate mixer equivalence tests exercise mpg123.
The previous probe counted successful reads before publication.

| Successful WAV open time, ms | Median | p95 | p99 | Worst | Decodes |
| --- | ---: | ---: | ---: | ---: | ---: |
| Original | 12.126 | 19.378 | 83.700 | 95.324 | 108 |
| Dev267 | 11.943 | 13.404 | 15.002 | 15.175 | 108 |
| Dev267 with optional cache probe | 6.753 | 10.832 | 16.043 | 16.828 | 14 |

Timing starts inside the provider after acquiring its lock and ends after
publication. The host ran sanitizer instrumentation and concurrent builds.
File cache warmth and system load varied between runs. The host replay
did not reproduce hardware starvation. Its timings cannot establish a
Vita FPS change. Most opens were interface sounds. The optional cache
avoided 94 redundant decodes, but did not improve the tail over dev267
in this sample. Leave the default unchanged pending a matched device run.

Separate uninstrumented provider runs passed two M13 intro cycles of
5,000 frames and two M01 intro cycles of 1,800 frames under sanitizers.
These cover startup, advancement and teardown only.

## Hardware comparison still needed

Compare the same speech, ambush, tank entry and vehicle destruction
intervals against dev265. Check silent buffers per write, recovered
retries, frame work and simulation tails, stream errors, memory high-water,
and audible continuity. No GPU, visual, audio balance or device acceptance
claim. The game thread still waits for storage. The lock change targets
one source of silence and cannot eliminate every frame hitch.

Private host evidence is under build/dev267-ci, including bench.log,
lock-ticks.log, audio-tests.log, M01/run.log, M13/run.log and the
ab-old, ab-fixed and ab-cache run logs.

## Candidate verification

The 74 ASan/UBSan probes with leak detection passed. Of 1,693 Python
contracts, 1,674 passed initially. Reruns with the pinned sweep parser,
local cinematic data and original engine factory passed the remaining 19.
The canonical build used the retained dev211 integrated log, passed
583 checks and completed 697 ARM steps. Its little-endian ARMv7 ELF uses
the hard-float calling convention. All 685 configured inputs were mapped,
including 635 original units. All 18 manifest entries and 16 diagnostic
files verified. The Vita3K installation matches the packaged executable.
No emulator launch or physical deployment.

- VPK SHA-256 `8aa62104ba1ce1ecbcd163f548e3e25c530d628a2eb8683c3ab4c3691f4dd397`
- SELF SHA-256 `2a9107fc20d4f62422316a397cfdeb3f8a7e0e6719a56b8b6ea1d6562500a5a0`

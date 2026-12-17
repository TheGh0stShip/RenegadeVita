# A3.5-dev272 | Interleaved WAVE reads

## Evidence and change

The dev269 M01 recording has repeated thunder03.wav opens interspersed
with other sounds. The original-engine host replay also interleaves
interface movement, rollover, zoom and dialogue. Dev271 replaced its
only retained MIX image even when there was room for both. Dev272 keeps
the most recently reused member at one end of the same 320 KiB slab and
a new candidate at the other. No image moves on promotion. If the pair
does not fit, the new member wins. A second key adds one path and two
integers. The lock protects both keys and bytes. The original open,
selection, EOF, seek, reset and RVIO1 override rules still apply.

## Host evidence

The 41 focused checks include a pair that fills the slab exactly, promotion
at both ends and one byte of overlap forcing invalidation. The native
two-cycle 33 ms M01 replay passed. Each build opened the same 114 streams
by name, size and order. File-factory hit counts are across both cycles.

| Build | WAVE hits | Logical read bytes avoided |
| --- | ---: | ---: |
| dev271 | 90 | 6,745,672 |
| dev272 | 93 | 6,847,456 |

The replay gain is modest. A separate alternating fixture isolates the
replacement policy. It uses read sizes 266,278 and 33,928, modeled on
observed members. The synthetic pattern does not estimate device frequency.
Each ABBA leg discarded the first two reads. The previous code was built
from ebf4cca with the same compiler flags and fixture. Timings in
microseconds cover Read on an already opened and positioned member.

| Version | Reads | Median | p95 | p99 | Worst |
| --- | ---: | ---: | ---: | ---: | ---: |
| dev271 | 1,600 | 12.33 | 14.37 | 19.93 | 49.719 |
| dev272 | 1,600 | 5.23 | 6.54 | 7.57 | 12.16 |

Each new leg reused 800 reads totaling 120,082,400 logical bytes. The
previous version reused zero. Local evidence is in
`build/dev272-ci/{alternate.log,io-tests.log,mix/run.log}`.

## Hardware comparison still needed

On dev269, 66 of 214 consecutive 120-frame M01 audio checkpoint intervals
contained mixer lock starvation. Median worst frame was 111.30 ms in
these intervals versus 81.79 ms in the others. Median PCM decodes were
5 and 3 respectively. This is correlation. The 87 final silent blocks
include startup and time outside those intervals. Zero output failures
do not rule out underruns. A separate M02 gap of 48.846 seconds at frame
7,215 coincided with an EVA pause. The raw row is retained and its
window is excluded from the local gameplay FPS comparison.

Retain for a controlled M01 quicksave A and M02 route comparison. Measure
frame tails, hardware memory headroom, WAVE hits, silent blocks and
output failures. Check sound fidelity and menu logo on the device.
No changes were made to the running dev269 executable.

The canonical build completed all 697 ARM steps and 583 checks. It retained
the dev211 integrated host log. All 18 manifest and 16 diagnostic entries
verified. Vita3K installed the matching package without launch.

- VPK SHA-256 `0f0594a9ef470e57d50a82ce1ea9ca5a324b1baabe2f6a81e1df69d1a81ccf45`
- SELF SHA-256 `d4320e3a53fd040b22d2303a70fe6071967e0a86348f2734d780ae41cfb3ed91`

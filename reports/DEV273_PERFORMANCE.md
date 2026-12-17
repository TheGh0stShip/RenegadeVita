# A3.5-dev273 | Mixer contention

## Paired dev269 results

The physical executable matched dev269. M01 success transitioned into
M02. The first M02 run ended in a load of quicksave B. All three local
save backups matched hashes from the device after this transition.
The player reported a missing main menu logo. The dev270 drawing change
still needs a visual comparison.

The first M02 segment has 27,244 consecutive frames. The final counters
match the rows across all five thresholds. Frame work in ms was 35.1
median, 55.6 p95, 78.7 p99 and 2312.3 worst. Across those frames:

| Above | Frames |
| --- | ---: |
| 33.333 ms | 16,053 |
| 50 ms | 2,526 |
| 100 ms | 172 |
| 250 ms | 9 |
| 500 ms | 2 |

Simulation exceeded rendering on 167 of 172 frames over 100 ms. Of
82 corresponding worst-frame profiles matched by ordinal and duration,
63 included audio, 17 physics and 14 geometry. Sampled categories overlap.
The slowest disjoint 120-interval gameplay window was 15.54 FPS starting
at frame 961. The window containing the EVA pause at frame 7,215 is
excluded. The recorder reported no output write failures, stream open
failures, backend errors or missing textures in the frame rows. These
counters cannot establish visual or audio fidelity. Quicksave B took
207.930 ms for 871,069 bytes. Session teardown reported heap usage
9,757,864 bytes and VitaGL free memory 84,744,560 bytes.

The regular log hit its cap around M02 frame 18,205. The rolling flight
log overlapped from frame 15,840 and retained 85 silent blocks with zero
recoveries at frame 27,240. The first M01 segment had 87 silent blocks.
These are mixer lock fallbacks. We cannot infer hardware underrun or
overrun counts. Local evidence is under
`build/device-evidence/dev269-20261217-075717`.

## Reproduction and fix

After an initial busy mutex, the audio thread asks the Vita how much
audio is queued. A release during this query was missed when fewer than
768 frames remained. The old path emitted a full 1,024-frame silent block
even if the mutex had become available. The new path makes one nonblocking
attempt on a valid low reading. There is no extra sleep. A failed query
or still-busy mutex retains the fallback. The higher-queue path still
allows at most three 300 microsecond waits. The compact line records
low-queue recoveries and PCM counts within the 320-byte flight log limit.

A host thread held a real mutex through the initial attempt. For half the
trials it released during the simulated queue query. The other half kept
it busy. Across 2,000 measured trials of each case after warmup, recoveries
went from 0 to 2,000 in the release case. Both versions returned failure
in all busy cases with zero delays. Median/p95/p99/worst nanoseconds from
query return to decision were 20/20/20/10810 before and 20/30/50/90 after
for releases, 20/20/20/20 and 20/20/30/40 for busy. Scheduler noise and
host clock granularity limit timing interpretation. The fixture measures
the decision only, excluding actual mixing and device output. No new
audio buffers are allocated. See `build/dev273-ci/thread-{old,new}.log`.

42 focused checks passed, including low, negative, changing and healthy
queue levels, delayed and failed recovery, and output buffer lifetime.
Keep for hardware comparison. Mixing close to a deadline could still
finish late. Compare recovered_low, silent blocks, audible gaps and frame
tails on a matched route. No measured Vita gain is claimed.
No changes were made to the running dev269 executable.

The canonical build completed all 697 ARM steps and 583 checks. It retained
the dev211 integrated host log. All 18 manifest and 16 diagnostic entries
verified. Vita3K installed the matching package without launch.

- VPK SHA-256 `c331376e9d79b7318bf7476a55629c0543b7640e3118f0f69c760223b8f0c4e6`
- SELF SHA-256 `cc851cee0d1d664dad8d9bc7ddb5f0133b234792c2e4f38a966ef3e3ffab13e8`

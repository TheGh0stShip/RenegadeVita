# M03 vehicle sound loading · dev362

## Why this route

All three assisted M02 checkpoint transitions made the first M03
gunboat start request 16 simulation milliseconds after the level-load
timestamp. The idle request followed 3,344 ms later. This also happens
on fresh M03 starts. These sounds exceed the 20,000-byte resident 2D
limit, so placing them in the shared sound buffer cache at load time
could change streaming if a 2D request arrived first.

## Implementation

On campaign M03 only, follow the placed vehicles' original start and
running sound definition IDs. After the ordinary sound preparation,
read spare MIX images through the mounted file factory. The audio
adapter hands each image to WWAudio once as an original RAMFileClass.
WWAudio still selects the buffer type, and VehicleGameObj still decides
when to start, loop, pitch and stop the sound. No new voices are played.

Keep at most four images, eight attempts, and only the remaining share
of the existing 256 KiB level wave budget. Check the original 96-attempt,
1.5-second and 24 MiB free-memory limits before starting another read.
An individual read can exceed the time limit. Unprepared files follow
the normal path. Unused images are discarded on restart or teardown.

## Host comparison

M03.mix CAMPAIGN_RESUME, fixed 16 ms step, 600 frames fresh and 600
after reload, ordinary → prepared → prepared → ordinary. An instrumented
WWAudio build timed Load_From_File, then reread each original MIX entry
outside the timer and compared size and every byte. All 24 comparisons
passed for gunboat start, gunboat idle and truck start. Each prepared
cycle kept four files totaling 177,394 bytes. Three were requested.
The unused truck idle cost 45,410 bytes until cleanup.

| Sanitized host, µs | Samples | Median | p95 | p99 | Worst | Peak RSS, KiB |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Ordinary | 12 | 2,221.361 | 3,320.858 | 3,320.858 | 3,320.858 | 540,092 |
| Prepared | 12 | 39.970 | 187.187 | 187.187 | 187.187 | 541,148 |

Nearest-rank p95 and p99 both select the maximum at this sample size.
These are per-buffer costs, excluding the initial reads, factory lookup
and downstream mixing. The earlier prototype spent a mean 13.975 ms
per cycle preparing the four images. Process RSS includes sanitizer
overhead. Other diagnostics ran concurrently. Total audio starts varied
between runs. Every cycle had 600 nonzero mixes and zero decode errors.
This supports shifting these reads into loading on the development
candidate. It does not prove a reduction in total work or Vita frame time.

## Regression evidence and limits

The uninstrumented sanitizer executable has SHA-256
`7873138dbaa828dd76393343e6743a88984cc53c02d52eb0cf2a9f64f85c215b`.
Use A31_HOST_VEHICLE_WAVES=1 on M03 or the assisted M02 handoff
to exercise the same preparation helper with a full host budget.
The host also checks refusal below minimum size and on a denied read,
plus cleanup. It does not simulate the Vita memory floor or time limit.

The three archived M02 routes restored 9, 8 and 7 weapons with
matching ammunition, ownership, health and shield values. Each retained
three vehicle hits during the opening 600 M03 frames. Both radio cases
300058 and 300059 produced the expected warning only after reload.

Six assisted late cannon withdrawals reached the five-unit exit radius
and settled with action 40 inactive. The driver placed the player at
the authored trigger zones, supplied health refills and applied damage.
It did not exercise the natural early cannon branch.

| Simulation step | Direct damage exit distance | Orca exit distance |
| --- | ---: | ---: |
| 16 ms | 4.119 | 4.119 |
| 33 ms | 4.054 | 4.055 |
| 50 ms | 3.990 | 3.994 |

In an isolated 2D-first test, the 37,516-byte gunboat start WAVE
remained streamed with a duration of 3,324 ms. The following 3D request
shared that buffer. Fresh and reload cycles agreed with prefetch off
and on. Each prepared image was available only once.

Private logs under the builder logs directory include dev362-transition-224406
for the baseline, dev362-vehicles-224548 for definition discovery,
dev362-pair-224706 for the prototype, dev362-measure-225004 for byte
comparison, dev362-sanitized-224933 for the handoffs and dev362-radio-225149
for the warning branches. The assisted departures are in dev362-boat-225220
and the separate 2D-first comparison is in dev362-boundary-225356.
All eight host executable and log manifests verified.

## Other campaign maps

Comparing dev362-vehicles-224548 against the separate dev361-profile-223247
trace explains why this selection policy stays on M03. M02 offered ten
distinct start and running names on entry. The only matching cold sound
in the first short run was the Humvee loop, outside the first four.
M11 had no placed vehicle sounds on fresh entry, then four after reload
totaling 297,096 bytes. The M13 medium tank idle alone used 104,840
bytes. It was among the first four on entry but outside them on reload.
Profile actual player-controlled routes before selecting sounds there.

## Hardware follow-up

On Vita compare the same M02 transition and M03 opening, prepared bytes,
hits, load time, free memory, audible starts, first controllable frame and
combat frame distribution. Verify pitch and loop changes by ear and
check the visible withdrawal. The dev326 M03 sound spike remains open.

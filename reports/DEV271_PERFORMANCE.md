# A3.5-dev271 | Repeat sound loads and PCM admission

## Physical evidence from dev269

The player reported a missing main menu logo. The dev270 drawing change
still needs a visual check. M01 quicksave A reached campaign success and
transitioned to M02. The recorder counted 25,896 M01 frames. We recovered
contiguous rows 1–25,800. Frame work median/p95/p99/worst in ms was
28.2/53.9/95.4/1143.8. Of 234 frames over 100 ms, 209 spent more time
in simulation than rendering. Of 106 matching worst-frame profiles
(global ordinal and duration), 92 included sound and 40 weather or
background. Categories overlap. Sampled inclusive scopes cannot be summed.
The slowest sampled 120-interval window began at frame 12,961 (14.75 FPS).
Minimum reported VitaGL free space was 55,994,272 bytes. M01 had 87 silent
blocks and no output write failures. A different play path precludes a
controlled comparison with earlier releases.

Successive M01 checkpoints ending at frames 17,400, 17,520 and 17,640
reported thunder03.wav, 82/83/84 stream reads and matching byte deltas
of 266,278. Background sound addition appeared at 77.509 and 80.037 ms.
This suggests repeated work. It does not isolate media latency.

M02 entry took 2312.287 ms on frame one, including sound buffer and
animation loading. Autosave and quicksave A took 294.005 and 291.794 ms.
Flush and close alone took 115.669 and 118.105 ms. Save durability and
replacement order are unchanged. The first 3,120 M02 frames had 66 over
100 ms. Simulation dominated 64. Raw receipts remain local under
`build/device-evidence/dev269-20261217-075717`.

## Candidate and tests

- Retain one complete 32–320 KiB WAVE from immutable biased MIX data,
  keyed by physical path, offset and size. Each open must still succeed.
  A hit advances the cursor. Reset invalidates the entry. Budget is
  320 KiB plus path and metadata in static storage. RVIO1 mask 1 disables
  reuse while retaining direct reads. Partial, loose and writable data
  bypass this path. Monitor copy overhead and cache churn on device.
- Protect idle PCM effects when playing voices pin too much of the
  4 MiB cache for a new entry. The prior implementation evicted idle
  entries even when admission could never succeed. The four-voice
  regression failed before the fix and passed afterward.
- 41 focused checks passed, including archive boundaries, cursor handling,
  override/reset and mixer equivalence. The instrumented 33 ms M01 host
  run passed two original-engine cycles, with 90 hits avoiding 6,745,672
  logical read bytes. Host playback does not measure Vita scheduling.
- Host ABBA read-only fixture, 266,278 bytes, already open, 800 timed
  samples per mode after warmup. Median/p95/p99/worst microseconds
  7.240/8.950/15.230/34.849 direct versus 5.190/6.830/12.740/26.620
  with reuse. Each 401-read treatment avoided 106,511,200 logical bytes.
  See `build/dev271-ci/{wavebench.log,mix/run.log,io-tests.log}`.

Retained for hardware comparison. Replay the same save and camera route,
compare frame tails, silence, cache turnover, memory and sound fidelity.
No physical speedup, visual result or content acceptance claimed.
No changes were made to the running dev269 executable.

The canonical build completed all 697 ARM steps and 583 checks. It retained
the dev211 integrated host log. All 18 manifest and 16 diagnostic entries
verified. Vita3K installed the matching package without launch.

- VPK SHA-256 `9aafd1d2b4b530c923045805c975a488ffcd67475c66ee17c1fc997fa007f542`
- SELF SHA-256 `157b5b1de91503010833d838f6eeb4480e0330659c989653bde878295e6364a8`

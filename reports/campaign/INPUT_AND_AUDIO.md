# Campaign input and audio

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

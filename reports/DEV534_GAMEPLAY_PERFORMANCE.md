# Dev534 · Gameplay performance and shader reuse

December 31, 2026 · Internal native ARM build for PS Vita. The public downloads have not changed.

## Where play slowed down

The captain’s deck in **M04, Stowaway**, had the lowest sustained reading. The ship accounted for 64.2 of the 111.6 visible seconds below 20 FPS. The **M02 power plant** also slowed down on two separate runs. These are the first places to retest after an engine change.

| Mission and slowest area | Seconds with a readable counter | Median FPS | Seconds below 20 | Lowest 10 s median FPS | Raw take and start in seconds |
| --- | ---: | ---: | ---: | ---: | --- |
| M04 · upper deck, third keycard | 810.0 | 34.1 | 64.2 | 15.70 | USB12 at 1420.6 |
| M02 · power plant | 3,406.8 | 35.4 | 22.8 | 18.85 | USB09 at 773.8 |
| M13 · late canyon drive | 607.4 | 43.2 | 13.0 | 20.40 | USB04 at 284.8 |
| M03 · wall on the older route | 2,733.0 | 38.7 | 10.0 | 20.80 | USB10 at 1803.6 |
| M01 · base approach | 1,075.0 | 43.2 | 1.4 | 26.45 | USB08 at 276.4 |
| M05 · early town, partial attempts | 1,239.4 | 49.9 | 0.2 | 32.90 | USB12 at 2503.0 |

The first mate’s second keycard in M04 reached 16.95 FPS at 1019.2 seconds in USB12. The same M02 plant reached 20.25 in USB10 at 753.6 seconds. The later M03 recording reached 21.80 near the river village. The times refer to the original sessions before editing.

The baseline covers 49,358 readable samples across eight handheld recordings, including retries. USB04, USB05 and USB07 through USB12 showed the game’s presented FPS. USB06 used a different display. The earliest logs lack comparable video. The data cannot rank the unseen parts of M05 or any of M06 through M11.

The [offline reader](../tools/analyze_gameplay_fps.py) samples the game counter five times per second. The display uses overlapping intervals, so these values describe what a player saw. The USB video rate cannot supply game frame times. Only 50 consecutive readable samples from one mission in one take qualify for a ten-second window. Unreadable frames break a window. The duration below 20 is an estimate from accepted samples. It excludes periods when the counter was hidden.

## Handheld comparison

The Vita ran dev534 over USB with the game counter enabled and reduced diagnostics. The first attempt ended at the lower lift before reaching the captain. The retry finished with **four stars and both secondary objectives**. The recording shows the loading screen, both keycard areas, the return trip and the original score. The ship totals below use only the completed attempt for each build.

| Section | Median FPS, dev532 → dev534 | Slowest 10 s median FPS | Share of readable time below 20 FPS |
| --- | ---: | ---: | ---: |
| First mate, goals 10–12 | 23.5 → 23.5 | 16.95 → 21.10 | 24.7% → 10.4% |
| Upper deck, goals 48–53 | 18.95 → 23.4 | 15.70 → 19.90 | 59.1% → 22.2% |
| Captain and card, goals 50–52 | 17.85 → 20.3 | 15.70 → 20.20 | 58.9% → 40.5% |
| Return, goal 53 to victory | 22.8 → 27.9 | 17.90 → 23.60 | 28.5% → 4.9% |
| Ship, spawn to victory | 33.0 → 34.2 | 15.70 → 19.90 | 9.2% → 2.4% |

The captain section is inside the upper deck window. The first, interrupted dev534 attempt also reached the first mate, with a median of 23.6 FPS and a ten-second low of 20.9. It never reached the captain. The completed dev534 attempt had 17.0 seconds under 20 FPS out of 707.4 readable seconds, against 63.8 out of 695.8 on dev532. The full dev532 recording includes two more samples below 20 FPS after the victory event, which brings the survey total to 64.2 seconds. The upper deck still dipped into the teens.

These comparisons align route events to the first gameplay frame of each attempt. Dev532 entered from M03. Dev534 started at M04 and reloaded once. Positions, time spent in each view, active characters and combat vary. The two takes show how those runs played, without isolating how much the cache changed FPS. The [follow-up test](DEV535_WEATHER_PARTICLES.md) covers M02 on the handheld. A fixed-camera comparison remains open. The separate rain storage experiment was absent from this executable.

The only M04 lifecycle heap readings were at level start. Used bytes were 80,343,688 on dev532 and 90,023,080 then 97,394,528 across the two dev534 starts. The starting conditions differed, and these snapshots cannot show peak use or attribute the differences to the 516-byte cache.

The title was stopped after the score. There was no clean shutdown record or final frame-time distribution. The original executable, all 29 tracked files, absence of the temporary fonts and the idle handheld state were verified. This confirms one mission completion. Broader hardware acceptance remains open.

## Shader reuse

All 13 verified handheld session logs from USB01 through USB13 matched the tested executables from 11 builds. Each contained the same 84,344-byte fixed-function shader table as the [dev433 prerelease](../docs/SHADERS.md), SHA-256 `1d20b9cfa160b77377b5e8c516c57cbdd7f90e6df9bfce8952be982780450903`. Its 6 vertex and 1,380 fragment programs travel inside the executable. The developer ZIP reproduced the published SHA-256. Dev419 has a smaller pack and a different tag.

Twelve sessions recorded a complete startup. USB01 stopped at the menu before the final unpack and remains flagged. No log recorded a fixed-function compile or storage first use, including on unfinished mission attempts. The 108 individual first-use records were links. The 24 overlapping closed level summaries recorded 35 links and a longest link of 54 µs. These costs do not explain seconds of low FPS. Dev534 prepared 39 programs and 83 links at startup, then opened all 30 blocks in 19.1 ms during loading.

The matching vertex and fragment cache folders on the handheld were empty both before and after USB13. There was no delta to publish. The [post-run audit](../docs/SHADERS.md#check-a-gameplay-run) can retain a new compiled program for review after the game stops, outside the recording and rendering path. The executable remains the source for the reusable archive. No personal cache directories are distributed. New levels or renderer changes still need checks.

## Engine change

In a host replay, 15 of 340 CPU samples on the upper deck landed in `PhysicsSceneClass::Find_Static_Object`. The original function walked the scene’s static object list for every request. The ship made 87,685 requests for just 49 IDs at a 50 ms simulation step.

The [WWPhys patch](../port/patches/wwphys-static-lookup.patch) remembers up to 128 successful lookups. A hit must still have the requested ID and belong to the same scene list. A miss uses the original walk, including its first match for duplicate IDs. Changes to list membership, IDs, loaded variables, object lifetime or the scene invalidate the entries. The scene keeps ownership. The ARM symbols occupy 516 bytes of static storage with no heap allocation. Reduced diagnostics did not measure a process memory high-water mark.

### Paired host checks

The same simulated request ran through both versions, alternating which ran first. A different pointer would fail the comparison. Each timing cell gives median / p95 / p99 / maximum in **nanoseconds per lookup**. These are host CPU measurements of this function only.

| Replay section | Comparisons | Original walk | Cached lookup |
| --- | ---: | --- | --- |
| M04, 50 ms, whole run | 87,685 | 2310 / 3970 / 17760 / 238387 | 30 / 130 / 370 / 72379 |
| M04, first mate, goals 10–12 | 8,702 | 2360 / 4540 / 21350 / 113068 | 30 / 140 / 390 / 3720 |
| M04, upper deck, goals 48–53 | 20,707 | 2360 / 3900 / 20800 / 238387 | 30 / 140 / 450 / 21909 |
| M04, same deck, 33 ms | 20,796 | 2080 / 2600 / 9660 / 164928 | 30 / 90 / 230 / 2430 |
| M02, power plant, 50 ms | 713 | 5650 / 32050 / 40890 / 68990 | 50 / 280 / 560 / 39510 |

All paired lookups agreed. At 50 ms, all 63 M04 and 67 M02 progression events matched. At 33 ms the separate original and candidate runs matched through 124 M04 events including a retry. The instrumented comparison diverged at the retry, so only its first 61 common events were used. The upper deck’s 50 ms lookup total fell from 60.92 to 1.11 ms across the entire section.

Whole simulation timings varied with host load. On the 50 ms upper deck replay, median / p95 / p99 / maximum went from 1218 / 2918 / 3938 / 4856 to 1089 / 2624 / 3628 / 5406 µs. At 33 ms the median fell from 1314 to 1146 µs while p95 rose from 3198 to 3582 µs. The first mate’s 50 ms replay also had a slower median, 897 to 1858 µs. The evidence supports keeping the lookup change for its direct cost. It does not establish a general frame rate increase.

**Rejected weather experiment.** Rebuilding the dynamic collision group for routine precipitation batches produced matching ray results but increased cumulative CPU time. M04 took 1,895 ms versus 1,437 ms across 212,335 rays. M02 took 2,397 ms versus 2,195 ms across 623,201 rays. Dev534 keeps the existing weather, visibility, animation and simulation settings.

## Repeating the measurements

With FFmpeg and NumPy on the host, extract the game counter from the original 864 × 488 VitaStream capture. Label clear samples of all ten digits in a private JSON array of pairs. For example, `[100, 345]` means strip frame 100 showed 34.5 FPS. The baseline uses 38 labelled frames. The reference and input strips must have the same pixel scale.

```bash
ffmpeg -n -i "$TAKE" -vf 'fps=fps=5:start_time=0,crop=116:32:738:96:exact=1,format=gray' \
  -pix_fmt gray -f rawvideo "$STRIP"
OPENBLAS_NUM_THREADS=1 python3 -B tools/analyze_gameplay_fps.py \
  "$REFERENCE" "$LABELS" "$STRIP" --start "$START" --end "$END" --csv "$SAMPLES"
python3 -B -m unittest tools.test_analyze_gameplay_fps tools.test_static_phys_lookup \
  tools.test_audit_ffp_runs tools.test_vita_ffp_program_cache tools.test_vita_ffp_program_set
```

For the older upper-left counter, crop at x=0 and y=3 and add `--shift 8`. For USB07, extract a second strip at x=738 and y=3 and pass it with `--alternate`. Match the play intervals to mission boundaries before comparing. The recordings, labelled frames, device logs and cache downloads remain private.

## Build checks

The ARM build applied 945 ordered patches. The 150 focused tests passed. The main build suite ran 609 tests with one skip. All 84 host ASan/UBSan probes and 32 focused checks covering the lookup, FPS and shader tools passed. The candidate passed all 20 identity checks. All nine installed Vita3K files matched the package by SHA-256. The emulator was not launched.

| Dev534 artifact | SHA-256 |
| --- | --- |
| ELF | `cfba18765c1542dcfaa48e764c94896f27ad9b8a5aea0a67b6116728f124a393` |
| SELF | `288f07083dc4ddd90dc1e37a54884f11aa7de36153c2467e642bc2db879943f6` |
| Private VPK | `666fab073eac9e99562a9d1846c678f11fd7e7c0c028c68aae8a713598266716` |

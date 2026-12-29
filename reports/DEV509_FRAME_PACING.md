# Campaign frame pacing and the audio cache

**December 29, 2026 · A3.5-dev509 · Internal player build**

The interval between frames 16 and 17 fell from 60.431 to 17.568 ms on M04 and from 90.681 to 34.336 ms on M11. Across five paired PSTV openings the count of intervals over 33.333 ms was 36 of 595, up from 35. M03 and M11 still need sustained frame pacing work. This build also reduces repeated scans of decoded audio and timestamps silent mixer blocks.

## Where the time went

In [dev508](DEV508_PLAYER.md), M04’s game timer showed that all 120 opening frames took less than 19 ms. Yet frame 17 finished 60.431 ms after frame 16. The difference matters because the [main loop](../port/platform/vita/a31_vita_runtime.cpp) stops the timer before it plans upcoming sounds and records telemetry. That work still delays the next frame.

Every 16 frames, the [sound planner](../port/platform/a35_sound_foresight.h) checks which characters are now close enough to speak. The first time it sees a character type, it used to traverse every dialogue option and search the [original conversation lists](../staging/combat/conversationmgr.cpp) again. On the first M11 run, the time outside the timer was 56.966 ms. On the second it was 58.276 ms.

The [loader](../port/platform/a35_level_sound_plan.h) already makes that traversal. It now records the ordered text IDs for each character type during the same pass. The [level index](../port/platform/a35_remark_index.h) stays alive after the Vita releases the rest of the discovery plan. It keeps repeats, empty lists and IDs that have no current translation. The game still asks the live translation database for each sound. This preserves the order and number of calls even for a record that can make a fresh selection. Conversations, playback and mission scripts keep their original owners.

The index holds at most 4,096 text IDs and 128 ranges, up to 17 KiB of entries plus allocator and vector overhead. It stores no engine pointers. A sequence that would overflow is discarded in full. The original search handles those cases and unplanned character types. Loading another level or reloading the same save clears the index.

## Paired PSTV results

Each run used the same save as its first dev508 counterpart. The normal player build ran both opening movies, opened Single Player → Load Game and loaded the temporary slot from the menu. The M03 save came from a PSTV transition and the others were early host checkpoints. The player and camera positions matched across builds and held steady during the first 120 frames. The frame profiler and development checkpoints were off.

The comparison reads **dev508 → dev509**. Outside time equals the interval from completion of frame 16 to completion of frame 17 minus frame 17’s own timer. The interval includes everything else between frames, including any input polling. A late interval exceeds 33,333 µs. Each opening has 119 intervals. Hidden ticks are simulation steps behind the loading picture.

| PSTV | Outside timer, ms | 16 → 17 interval, ms | Worst interval, ms | Late intervals | Hidden ticks |
| --- | ---: | ---: | ---: | ---: | ---: |
| M03 | 12.472 → 1.885 | 54.62 → 41.912 | 54.62 → 50.887 | 13 → 19 | 3 → 3 |
| M04 | 46.163 → 5.125 | 60.431 → 17.568 | 60.431 → 18.491 | 1 → 0 | 3 → 3 |
| M06 | 0.277 → 0.143 | 17.312 → 15.917 | 23.058 → 22.975 | 0 → 0 | 2 → 2 |
| M09 | 16.669 → 2.236 | 35.757 → 21.5 | 35.757 → 21.717 | 5 → 0 | 2 → 2 |
| M11 | 56.966 → 6.774 | 90.681 → 34.336 | 90.681 → 38.065 | 16 → 17 | 2 → 2 |

Keep the bounded index. The M04 and M11 opening pauses fell on the same saves. M06, where the host found no nearby dialogue to index, spent less than 0.3 ms outside the timer in both builds. The matched openings used the same number of hidden ticks. Initial draw counts matched except on M09, which had 81 draws instead of 83. Other work runs in this interval, so the comparison cannot attribute the entire change to dialogue planning.

M11’s opening mean render time stayed close to 21.14 ms. Mean simulation time rose from 9.432 to 9.552 ms. Its worst interval fell from 90.681 to 38.065 ms, yet 17 of 119 intervals were still late, up from 16. Sustained frame pacing remains open.

M03’s late interval count increased from 13 to 19. Its mean render time rose from 17.768 to 18.901 ms and p99 simulation time rose from 26.218 to 30.214 ms. Its draw count over the opening changed from 19,816 to 19,417. One pair per save cannot establish whether the build caused the increase. Over these five sessions no dev509 gap outside the timer exceeded 8 ms. Dev508 also crossed that threshold later on the M03 and M11 walks.

### Dev509 opening times

The first table uses the original frame timer for 120 frames. Render and simulation are mean milliseconds. Load measures time to the first gameplay frame. The second table uses consecutive completion timestamps. These timings measure the game’s work and pacing. Neither measures display scanout.

| PSTV | Mean / median / p95 / p99 / worst, ms | Late | Render | Sim | Draws | Load, s | Hidden ticks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| M03 | 26.721 / 25.896 / 39.907 / 47.504 / 50.655 | 19 | 18.901 | 7.817 | 19,417 | 23.947 | 3 |
| M04 | 16.493 / 16.657 / 17.362 / 18.331 / 18.469 | 0 | 10.702 | 5.789 | 7,200 | 24.241 | 3 |
| M06 | 16.638 / 16.576 / 19.335 / 20.009 / 22.948 | 0 | 12.34 | 4.295 | 10,216 | 20.209 | 2 |
| M09 | 16.773 / 16.660 / 19.266 / 19.507 / 21.688 | 0 | 11.421 | 5.35 | 10,893 | 21.997 | 2 |
| M11 | 30.698 / 30.456 / 34.741 / 36.818 / 38.028 | 12 | 21.143 | 9.552 | 27,282 | 20.935 | 2 |

| PSTV | Median / p95 / p99 / worst interval, ms | Late | 16 → 17, ms | Outside timer, ms |
| --- | ---: | ---: | ---: | ---: |
| M03 | 26.103 / 39.651 / 47.749 / 50.887 | 19 | 41.912 | 1.885 |
| M04 | 16.684 / 17.514 / 18.375 / 18.491 | 0 | 17.568 | 5.125 |
| M06 | 16.671 / 19.529 / 20.049 / 22.975 | 0 | 15.917 | 0.143 |
| M09 | 16.703 / 19.407 / 21.182 / 21.717 | 0 | 21.5 | 2.236 |
| M11 | 30.648 / 34.788 / 36.868 / 38.065 | 17 | 34.336 | 6.774 |

### Whole sessions and restoration

FPS uses the time between the first and last recorded completions. Travel is the sum of distances between sampled player positions in game units. Heap shows the largest checkpoint or final reading. Free graphics shows the lowest sampled value, held between samples. These short sessions cannot establish peak memory use.

| PSTV | Frames | FPS | Travel | Heap, MiB | Free graphics, MiB | Recoveries | Written / failed / starved |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| M03 | 370 | 37.53 | 25.192 | 111.16 | 146.53 | 1 | 5508/0/0 |
| M04 | 227 | 60.08 | 0 | 92.82 | 144.53 | 0 | 5168/0/0 |
| M06 | 301 | 59.87 | 3.456 | 91.43 | 151.68 | 1 | 4992/0/0 |
| M09 | 221 | 59.59 | 0 | 92.01 | 121.05 | 0 | 5073/0/0 |
| M11 | 226 | 31.34 | 3.851 | 98.90 | 149.08 | 0 | 5253/0/1 |

All 1,345 frames completed with a player, camera and scene. The recorder reported no missing textures, renderer errors or failed audio writes. Each startup matched all 4,096 normal scales and recorded no skin or lighting differences. Both opening movies uploaded all 230 and 475 frames respectively in every dev509 run. The single dropped frame in the dev508 M09 intro did not recur. After frame 120 the tests repeated the 4,265 ms M03 walk and the 830 ms input sequences in M06 and M11. M04 and M09 remained stationary.

All ten startup and menu-return snapshots recorded zero retries and zero silent blocks. Across 25,994 audio writes the mixer recovered once on M03 and once on M06. It substituted silence for one 1,024-frame block on M11, lasting 21.33 ms at 48 kHz. The decision timestamp was 86,743,689 µs. The first measured gameplay frame began at 97,929,714 µs, placing the decision 11.186 seconds earlier, within the 20.935-second loading interval. The output queue reported zero frames, the measured retry path took 24 µs and the next observed API unlock followed 261 µs later. The retry measurement includes the queue query. A single sample does not establish that the cache change prevents dropouts or identify what a listener heard.

All 5 sessions exited through EVA and Quit. After each exit the run released input, restored and verified the prior executable and 23 backed-up files and left the console idle. No handheld was used for this comparison.

| PSTV | Session log SHA-256 |
| --- | --- |
| M03 | `4638af4c02180b5a1898e64c4f9f89e896408950d9c302bc339f1f7b48d8bdab` |
| M04 | `a4b585738d3edc8837e1c96d23383115f87546352612f6ec5cae2be69542df80` |
| M06 | `a1158c9d6a3e657a1e2c9fdfe91c639f0196f4575cb102ec634e6e8c893810c2` |
| M09 | `219a753d116d56b0ebf2cf77e21560b86c3a7883212b141399a5d45d69ecd73c` |
| M11 | `6771a0518e8da6e5790a5a3e7836e45ebd338a128a951056cc173c101e4ceaa9` |

## Host comparisons

### Dialogue order and lookup time

A private comparison used two 600-frame processes per mission from M03 through M11. It dropped the discovery plan before play as the Vita does. All 68 lookups reproduced all 4,041 text IDs in order, including duplicate entries. The 64 lookups at frame 16 accounted for 3,623 IDs. M06 and M10 had no nearby character types to process. The ten M07 lookups had no text IDs.

Each visit compared the two sequences directly and then timed 51 alternating pairs after five warmups. Both paths consumed the IDs in an integer checksum. The timing excludes translation, selecting sounds, reading files and mixing. Across 3,468 pairs the old median / p95 / p99 / worst was 133.913 / 149.671 / 169.813 / 239.487 µs. With the index it was 0.090 / 0.150 / 0.230 / 1.140 µs. The smallest readings approach the host clock’s resolution. The [retained tests](../tools/sound_readahead_test.cpp) cover order, empty lists, both limits, rollback and reuse of an ID on a fresh level.

### Decoded audio under the mixer lock

The [provider](../port/audio/vita/renegade_miles_provider.cpp) now counts occupied PCM slots at insertion and removal. Statistics no longer walk all 384 entries to count them. When both memory and a slot are available, insertion finds the first hole without looking for an eviction victim and rescanning. Under pressure the provider still checks pinned bytes before it evicts anything. The [mixer tests](../tools/vita_audio_mixer_equivalence_test.cpp) check first-hole order, tied eviction ages, full and pinned states, prewarming, shrinking the budget, clearing and resetting statistics.

In a separate comparison with the previous code, the two cache implementations matched across 20,428 snapshots including slot order, references, occupancy, byte counts and eviction decisions. Host timings below are nanoseconds per operation, given as median / p95 / p99 / worst batch means. The comparison used 21 warmups and 201 alternating pairs of 512 operations on one CPU, without competing threads. The 53- and 62-entry shapes came from the first dev508 M11 session. They exercise the cache in isolation and exclude decoding.

| Work | Dev508 | Changed cache |
| --- | --- | --- |
| Statistics at 53 entries | 214 / 236 / 258 / 282 | 60 / 62 / 82 / 110 |
| Statistics at 62 entries | 213 / 233 / 260 / 278 | 61 / 81 / 104 / 107 |
| Miss, insert and remove at 62 | 317 / 346 / 365 / 381 | 129 / 149 / 172 / 178 |
| Reject with all 384 pinned | 190 / 210 / 235 / 238 | 195 / 213 / 217 / 244 |
| Miss and reject with all pinned | 376 / 416 / 438 / 442 | 372 / 397 / 418 / 507 |

The all-pinned case had a slightly slower median rejection and a longer worst lookup plus rejection. These measurements support lower CPU work in the usual case. They do not establish the cause of an audio miss.

### Reading mixer misses

The normal player build still retries for at most 16 µs or 32 attempts when fewer than 768 frames remain queued. Development retries remain off. The provider now records queue depth, elapsed retry time and the low 32 bits of the decision time after a miss. The next observed lock boundary lets the game report a delay. It does not establish which caller held the lock. Consecutive misses can share one pending record. The separate silent-block count remains authoritative. Successful uncontended lock releases check one atomic flag and do not query the clock. A failed first attempt adds a clock read before retry, which can affect borderline cases. A session’s last miss can occur too late for the final snapshot. The reporting count resets on driver startup. A check with two consecutive one-miss sessions produced both records after the fix. The previous code printed one.

## Verification

The focused suite ran 272 cases across 45 modules with one skip. The general host suite ran 1,425 cases across 189 modules with 17 skips. Both passed. The groups overlap. Separate address, undefined behavior and thread sanitizer checks passed the read-ahead tests. The host campaign used a 24 MiB read-ahead budget with the storage plan and signal checks enabled. Each of M03–M11 ran 600 frames before saving and 600 more after reopening in a new process. Across 94 registrations there were no lost signals or excess repeats. Each of the nine replacement sound IDs was new and all nine end callbacks arrived on frame 84.

The canonical build reused the retained dev318 host validation log. The fresh runs above are separate. Its 606-test group passed with one skip and groups of 5, 32, 1 and 1 passed. It verified 904 ordered patches, 1,637 script factories, 18 checksums and 19 identity checks. The package was 288 bytes smaller than dev508. All seven VPK entries matched the installed Vita3K files. No emulator launch was requested.

| Artifact | SHA-256 |
| --- | --- |
| VPK · 6,775,126 bytes | `775a660e1112cbc944a475c6f9cca849e8e25537f604ff31a36855d356294215` |
| SELF | `ad65782caee69baecdf7f0f757bad739aff4c87a60435829805015ded5e0c446` |
| ARM ELF | `de0e4b6216def855bd58002b8a9caa955dc034459e6ffd413cb8c53e3a370eaa` |
| Diagnostic bundle | `d43756cc2d478a4a1aabc180c5aa4fbedf5232cedaf54167fab6fb9c89308794` |
| Integrated campaign host | `352f80e09d5efc62380a324d5213a9b95dbbbb9a4878896e295d1b5daf884a33` |
| Instrumented comparison host | `d86bfb8b47e6fbbaa4a3e156b36e232fe0d1389903657448cf74bfbb7638c814` |

The source and results are public. Game files, saves, logs and executables stay private. Public downloads are unchanged. This is still an alpha. Full ordinary routes, visual and listening checks, performance over longer sessions, suspend and resume, and player-visible retail parity remain open.

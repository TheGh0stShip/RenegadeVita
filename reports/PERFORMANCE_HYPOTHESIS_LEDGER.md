# Performance hypothesis ledger

## December 31, 2026

[Dynamic visibility](DEV520_DIALOGUE_AND_VISIBILITY.md#visibility) reuses existing grid boxes while preserving lazy visibility updates. All 272,040 host results matched and the median paired query cost fell 35.0% with no new grid allocation. [Sixteen matched PSTV runs](DEV520_DIALOGUE_AND_VISIBILITY.md#pstv-performance) found fewer late opening intervals on both maps. Across the full movement, M11 rose from 25.72 to 25.98 FPS and M03 fell from 36.77 to 36.56 FPS. Keep the ordered traversal for the measured query savings. Consistent end-to-end improvement and visual equivalence remain open.

## Dev516 · December 29, 2026

[Grid queries](DEV516_DENSE_GRID.md) examined 8,846,925 objects for 85,419 axis-aligned hits in a 500-frame M11 replay. Compact copies reduced median complete simulation CPU time by 19.38% in 12 paired host trials. On M10 the separate query timer rose from 3.02 to 3.54 µs including maintenance instrumentation. Complete simulation cost fell by 2.02%. The largest estimated additional ARM payload was 51,808 bytes. All 674,744 ordered comparisons matched. Tested on PSTV. Matched M11 openings both missed 12 of 119 intervals. Movement fell from 32.70 to 31.07 FPS. M03 missed 37 of 119, up from 13. Defer the release decision pending longer controlled comparisons, memory checks and visual review.

## Dev515 · December 29, 2026

[Speech planning](DEV515_PETRA_AND_SOUND.md#speech-planning-measurements) · Repeated temporary strings and vector front erasure made work scale with dialogue density. Reuse the lookup string and advance a cursor. All 909 host comparisons matched state and queue order. M11 median fell from 83.769 to 66.569 µs and M08 from 74.568 to 59.389 µs. Worst M03 and M05 samples increased. The 345-entry drain fell from 6.27 to 1.50 µs at median and rose from 6.70 to 13.099 µs at worst. Adopted for reduced CPU work with 12 extra ARM bytes per queue manager. [PSTV timings](DEV515_PETRA_AND_SOUND.md#matched-stationary-openings) showed 37 late intervals out of 238 again. M11 walking slowed from 29.53 to 28.41 FPS. The moving sample included more draws and 1.068 ms higher mean simulation cost. [Longer M11 trials](DEV515_PETRA_AND_SOUND.md#longer-m11-walks) recorded a death during profiling and 32.70 FPS over a different 11.189-metre path with profiling disabled. Repeat on a matched safe route. Peak memory and listening checks remain open.

## Dev514 · December 29, 2026

[Material lighting](DEV514_PETRA_AND_AIRSTRIP.md#renderer-measurements) · On changing M11 transforms, avoiding zero light contributions cut modeled median lighting time from 43.377 to 39.885 µs per frame. Bit comparisons passed for 5,850 dispatcher cases and 40,000 adversarial packets. The ARM renderer grew by 300 bytes of code with unchanged BSS. Keep the change in the candidate for physical comparison. Review sustained frame times, memory headroom and visible lighting before accepting it.

## Dev513 · December 29, 2026

[Vertex layout comparisons](DEV513_EVA_AUDIO_AND_RENDERING.md#vertex-layout-comparisons) · A 25,855-hit host batch took 180.762 µs at the median for 12 clustered layouts, down from 240.457 µs. The candidate won 101 pairs on each of four input sets. No new cache storage. The native frame-time effect is unknown. Rejected the partial hash, library call and two slower M03 ray traversals.

## Dev512 · December 29, 2026

[Campaign and engine measurements](DEV512_ANIMATION_AND_EVACUATION.md#engine-measurements) · The M03 two-frame bounds median fell from 164.439 to 141.088 µs. The worst sample rose from 218.127 to 285.305 µs. Over 192 M08 host pauses the median longest mixer hold fell from 1.220 to 0.610 µs. The warm-only worst rose. Retain both targeted changes for device comparison. Keep the original ray traversal and lighting path.

[Matched PSTV results](DEV512_ANIMATION_AND_EVACUATION.md#matched-pstv-openings) · Four dev512 PSTV sessions exited cleanly. M07 reached pending objective 703 and logged two silent blocks by exit. Across three matched openings, late intervals fell from 34 to 25 of 357. M03 improved from 25 to 11, M11 rose from 9 to 13 and M08 from zero to one. The matched saves had different draw counts. The measurements cannot isolate either host optimization. Keep the comparisons open for sustained movement and audible playback.

## Dev511 · December 29, 2026

[Paired player runs](DEV511_WEATHER_AND_RENDERING.md) · Late intervals fell from 46 to 34 across five matched openings. M03 and preparation time regressed. M11 still used the depth check fallback. Keep the guarded changes under review pending repeated comparisons. The initial M04 ray batch improved at all three host steps. The M11 string buffers held at 457,907 bytes across five samples.

## Dev510 · December 29, 2026

[Paired player runs](DEV510_LOADING.md) · Keep the archive changes. Median preparation fell from 951 to 600 ms at boot and from 934 to 600 ms on return. There is no verified gameplay speedup. Late intervals rose from 36 to 46 of 595 and the M03 intro dropped two frames. Treat the mixer result as provisional after five sessions with no silent blocks. The host scan of Always.dat fell from 13.829 to 8.338 ms at median. The tree needed 1,496 normals in 169,278 tests. All 214 stream probes kept the mixer lock available.

## Dev509 · December 29, 2026

[Paired player runs](DEV509_FRAME_PACING.md) · Keep the bounded dialogue index. On M04 the time outside the timer after frame 16 fell from 46.163 to 5.125 ms. On M11 it fell from 56.966 to 6.774 ms. M06 stayed under 0.3 ms. Sustained M11 pacing remains open. Cache snapshots matched all 20,428 states. With 62 entries the median host statistics read fell from 213 to 61 ns. A pinned full-cache rejection cost 195 ns, up from 190 ns.

## Dev508 · December 29, 2026

[Player measurements](DEV508_PLAYER.md) show 46.163 ms outside the game timer after frame 16 in M04 and 56.966 ms in the first M11 run. Inspect the repeated conversation search on the same saves. Retain the gain and direction fixes. The wider lighting shortcut matched all 4,096 inputs on PSTV. Native speed remains unproven because dev507 enabled profiling and used a different retry budget.

## Dev507 · December 29, 2026

[Physical decision](DEV507_HARDWARE.md) · Keep dev505 weather traversal. Average M04 opening weather time fell from 76.969 to 72.725 ms between the paired dev506 and dev507 PSTV runs. All 12 mixer startup snapshots recorded zero retries and zero silent buffers. The M03 opening still peaked at 51.537 ms. The private direction-based pan comparison needs physical listening and timing evidence.

## Dev506 · December 29, 2026

[Physical decision](DEV506_HARDWARE.md) · Withdraw the prepared weather box test. With the same camera coordinates, draw counts and vertex counts, M04 weather took 77.290 and 76.648 ms on PSTV against 71.141 ms in dev505. M06 also showed no improvement. M11 drew 281 fewer batches during its opening, so its lower mean cannot be attributed to lighting alone.

## Dev505 · December 29, 2026

[Host results](DEV505_ENGINE.md) show 3,498 of 3,995 nonempty WW3D budget passes could skip both heaps. The engine also shares a read-only 1,280-byte table across particle buffers. All 18 detail traces matched. The M07 heap comparison had a worse p99. [Dev505 console data](DEV505_HARDWARE.md) shows no clear improvement in M11 frame cost. The first 120 M11 frames averaged 33.535 ms versus 33.278 ms. Keep the host-only experiments separate until validated on the console.

## Dev504 · December 29, 2026

[Host results](DEV504_ENGINE.md) show a ready texture on six checkpoint replays. Weather costs fell at the median but M06 had a worse p99. M11 mapped stream reuse remains experimental. A separate trial removed discarded texture-state reads in 1,920 equivalent combinations. Across 101 host samples the median fell from 3.29 to 2.12 µs per M11-sized workload. That saving is too small to justify a change on its own. [Console timing](DEV504_HARDWARE.md) supports keeping the effect preload. Weather remains costly on the first frame and the optional stream gave no clear gain.

## Dev503 · December 29, 2026

[Host comparisons and decisions](DEV503_ENGINE.md) cover triangle tests, vertex layouts, guarded sample scans and preloading surface pictures. M06 had a worse p99 for the isolated triangle test. A second normal cache was slower and was discarded. [Eight console checks](DEV503_HARDWARE.md) show the load cost and continued M09 storage and M11 frame-time issues. No general speedup is established.

## Campaign frame and transform costs · December 29, 2026

[Dev502 on PSTV](DEV502_CAMPAIGN_TIMING.md) separates the M04 and M06 weather startup cost from M09 storage work and M11 per-frame mesh work. Preserve the current startup behavior until the timing of script and input delivery can be matched.

### Repeating the last mesh transform

**Defer.** A one-entry host trial compared all 48 bytes each of the source world and view matrices, the 64-byte D3D projection and the render target orientation before reusing a successful conversion. The cache stores one input and two output matrices, about 292 bytes before padding. A bitwise mismatch performs the original transposes, multiplication and clip conversion. No changes were made to the running game.

The [mesh callback](../port/renderer/vita/ww3d_vita_renderer.h) recorded 94,370 submissions during the first 120 neutral host frames of nine separate early checkpoints at 16 ms. Of these, 50,843 repeated all three inputs. None used an offscreen target. Replaying each list with and without reuse produced byte-identical results. Each row shows nanoseconds per conversion at the median / p95 / p99 / worst over 101 alternating host samples. These are CPU microbenchmarks, with no graphics driver or presentation costs.

| Scene | Submissions | Exact repeats | Original | With last result |
| --- | ---: | ---: | --- | --- |
| M03 | 16,732 | 7,657 | 31.883 / 35.551 / 37.819 / 38.488 | 28.901 / 31.151 / 31.669 / 32.084 |
| M04 | 4,195 | 3,720 | 32.326 / 37.997 / 41.673 / 43.265 | 14.293 / 15.113 / 16.708 / 17.821 |
| M05 | 10,511 | 4,934 | 31.677 / 34.940 / 38.869 / 39.336 | 29.436 / 30.987 / 33.380 / 33.455 |
| M06 | 6,608 | 4,486 | 31.590 / 34.388 / 36.962 / 40.977 | 21.339 / 23.598 / 26.348 / 26.413 |
| M07 | 11,867 | 8,515 | 31.692 / 32.908 / 33.514 / 35.913 | 19.785 / 21.105 / 21.543 / 22.132 |
| M08 | 1,200 | 1,199 | 30.966 / 32.550 / 42.958 / 44.024 | 9.833 / 9.892 / 14.983 / 18.067 |
| M09 | 6,004 | 3,212 | 32.943 / 34.675 / 36.873 / 39.635 | 27.000 / 29.018 / 30.286 / 32.160 |
| M10 | 9,505 | 3,718 | 32.014 / 34.257 / 36.697 / 38.022 | 31.317 / 34.443 / 35.161 / 35.312 |
| M11 | 27,748 | 13,402 | 31.932 / 34.347 / 35.840 / 36.214 | 27.549 / 29.177 / 29.381 / 30.300 |

The M11 median difference amounts to about 1 µs per host frame. A synthetic sequence of unique inputs cost 42.116 ns versus 33.331 ns without the cache. That comparison also exercised signed zero, orientation changes and rejected zero projections. No native speed or quality improvement is established. The callback includes meshes that may take a different path on Vita. Do not enable a cache on this evidence.

## Dev502 on hardware · December 29, 2026

[Frame and subsystem timings](DEV502_HARDWARE.md) show a drop from 198,880 to 7,094 sampler writes in the first 600 stationary M10 frames. Elapsed FPS barely moved, from 59.41 to 59.45. Preserve the sampler change for the work avoided. In a slow M11 interval mesh submission averaged 14.588 ms within 41.717 ms per frame. The optional GXM cache halved state calls but had no clear frame-time benefit. Leave it disabled.

## Framebuffer switches and full sound queues · December 29, 2026

[Dev502](DEV502_SCENE_LOADING.md) checks two sources of repeated work. A stable six-texture draw sequence went from 9,600 parameter writes to 24 at the same 2,400 binds, with an identical effective state trace. A blocked 1,128-entry plan went from 85.959 to 1.190 µs per 120 updates at the median. Retain both for device testing. Reused names, in-place uploads and dialogue promotion are the principal correctness risks. Native frame times, heap and scene quality need separate checks.

## Physical dev501 measurements · December 29, 2026

The [hardware record](DEV501_HARDWARE.md) separates elapsed times from the engine’s measured frame durations and capture timestamps. The M03 frame-time p95 was 37.39 ms on PSTV and 35.94 ms on handheld. Each reported a 583,772-byte largest live PCM allocation at frame 120, compared with 1,871,368 bytes in an older PSTV slot 2 load. Effects, input and recording differed. Keep the memory change and avoid attributing a frame-rate change to it.

## Bounded audio and packed textures · December 29, 2026

The [dev501 test table](DEV501_CAMPAIGN_AUDIO_AND_RENDERING.md) records median and tail timings, memory, tradeoffs and validation. The M03 host stream occupied 475,380 bytes versus 1,871,392 bytes. Median stereo preparation fell from 1,084.96 to 76.63 µs and mixing rose from 3.02 to 7.60 µs per buffer. Adopted for eligible owned streams. The packed texture path saves 128 KiB per 256 × 256 upload and cost about 7% more host time. It remains optional pending native visual and performance checks.

## Compressed block layout and text atlases · December 29, 2026

[Campaign and movie checks](BETA_TEXTURES_AND_PLAYBACK.md) · [Campaign memory model](campaign/MISSION_MEMORY_ESTIMATES.md)

The previous VitaGL upload loop rebuilt Morton indices one bit at a time
for every block. The new loop walks square tiles and increments interleaved
row and column bits. It leaves the compressed bytes and mip order unchanged.
The A4R4G4B4 conversion now expands each nibble directly and folds the same
RGBA values into the existing checksum.

Both measurements ran on the host. Each line covers a batch, in microseconds.
The timings exclude archive reads, GL allocation, GPU time and rendering.

| Workload | Median | p95 | p99 | Worst |
| --- | ---: | ---: | ---: | ---: |
| M10 block layout before | 4,175.65 | 4,237.98 | 4,267.28 | 4,287.07 |
| M10 block layout after | 341.32 | 429.49 | 467.81 | 508.94 |
| 64 text atlases before | 815.86 | 998.71 | 1,052.19 | 1,074.55 |
| 64 text atlases after | 541.24 | 657.50 | 682.99 | 683.52 |

- **DDS** — 100 paired host samples after six warmups, alternating order
  under GCC `-O3`. The 118 DDS headers in M10 supplied 820 level shapes
  after the engine's mip reduction. Each pass moved 638,254 blocks or
  5,116,952 bytes from the same unaligned synthetic buffer. Every pair
  compared equal. The production comparison against the pinned VitaGL
  swizzler covered 1,200 layouts and 14,643,282 blocks, with distinct
  block identifiers so a misplaced row cannot hide behind a repeating pattern.
- **Text** — The [atlas test](../tools/host_atlas_upload_test.cpp) uses
  52 surfaces at 64×64, eleven at 128×128 and one at 256×256. All 65,536
  possible A4R4G4B4 values matched the scalar conversion, including the
  checksum. Six allocation failures exercised cleanup. A separate test
  checks direct and copied text atlases with missing handles or surfaces.
- **Memory** — These layout loops need no index tables. The decoded DDS
  path eliminates a separate four-byte-per-texel image when the caller
  needs only the original BGRA surfaces. A real RGBA upload still allocates
  its conversion image and handles failure. Archive TGA and native DDS
  readback remain lazy. The campaign estimates now account for this.
- **Decision** — Keep both changes in source. The per-batch median fell
  91.8% for block layout and 33.7% for text conversion in these samples.
  The fixed M10 host route showed no material heap improvement. Native
  frame times, GPU pool peaks, text appearance and transparency still need
  an identical camera and content comparison. The estimates exclude dynamic
  actors, HUD and transient working memory.

## Texture decoding and audio pressure after dev500

[Campaign and build evidence](BETA_CAMPAIGN_AND_ENGINE.md) · December 29, 2026

### Targa surfaces

The old path allocated a complete extra image and copied every row.
For a 256 × 256, 16-bit image the redundant allocation was 131,072 bytes.
The decoder can write directly to a tightly packed surface. It detaches
the borrowed pointer before unlocking the surface. Padded surfaces still
take the original copy path. An exact 32-entry table implements the
original five-bit channel expansion with the same integer rounding.

`tools/test_targa_surface.py` measured the original and updated code in
alternating order. Each of 41 samples averages 16 images after two warmup
pairs. The table uses microseconds per image on the host with in-memory
files and simulated surfaces. The 99th percentile and worst sample
coincide at this sample count.

| Operation | Median before → after | p95 | p99 | Worst |
| --- | ---: | ---: | ---: | ---: |
| Tight decode | 161.96 → 125.39 | 234.97 → 181.32 | 266.81 → 217.90 | 266.81 → 217.90 |
| Color expansion | 307.72 → 144.09 | 446.89 → 219.76 | 500.42 → 236.51 | 500.42 → 236.51 |
| Padded decode | 156.74 → 125.81 | 208.11 → 210.59 | 339.17 → 228.94 | 339.17 → 228.94 |

Keep the direct path and exact expansion. All 128 comparisons and all
65,536 packed pixel values matched, including the running checksum.
The tight image temporary fell to zero. Padded p95 rose in this run, and
an earlier tight run had a worse tail (175.27 → 183.52 µs). The fixture
does not time storage, GPU uploads or a rendered frame. Check those costs,
palette and extension cases, alpha and orientation on the target.

### Sound read-ahead

A historical M08 session held 25,154,834 bytes at both frames 600 and
10,800 with only 19 opens by the latter sample. At 512 KiB per member
those opens could account for at most 9,961,472 bytes. Retaining unused
speculative audio while the heap is low can take space needed during play.

Every 600 frames the native path checks both total and contiguous heap
headroom against the existing 32 MiB play reserve. When both are low it
pauses background filling and works back through the plan. Each frame
examines at most 64 entries and frees at most one unused, non-shared,
ordinary image. Elevated requests still run. A later sample can restore
background reads. The existing log reports cumulative reclaimed bytes.

Keep this bounded pressure response. In the fixed host case, 48 images
occupied 24 MiB. A 12 MiB deficit released exactly 24 images over 24
steps and left 12 MiB resident. Shared effects, an open stream and two
promoted requests survived byte-for-byte. Reversing PCM warming and plan
registration exposed a shared-flag bug. The negative control failed
before preserving that flag and passed afterward. Address, undefined
behavior and thread sanitizer runs passed.

This is a capacity check. There are no timing percentiles for actual
pressure events yet. The sample can miss short spikes and a transfer to
WWAudio can reduce cache accounting before heap use falls. Compare first
voice latency, late reads, missed reads, heap lows and frame tails on a
matching native route before drawing a playback or performance conclusion.
The host routes had sound read-ahead off and retained CPU texture data.
M10 peaked at 228,681,488 bytes (16 ms) and 224,942,496 bytes (33 ms)
after M08. Neither reading establishes a native memory limit or saving.

## Dev500 memory, caches and scene queries

The [build report](DEV500_ENGINE_AND_CAMPAIGN.md) has the ARM memory
accounting, campaign outcomes and remaining checks. All timings below
are host measurements. Each cell gives the median, p95, p99 and maximum
of sample means unless specified. These tests isolate the named work.
They do not predict console frame time. The comparison build is
[dev498](https://github.com/TheGh0stShip/RenegadeVita/commit/109c2f0f9afa5edf3e190c7edec797c8e60951f7).

### Scene queries and weather

Grid bounds immediately clamp coordinates to valid cells. Removing
redundant floor operations on this path leaves insertion and negative
cell placement unchanged. The [grid test](../tools/grid_volume_test.cpp)
checks edge neighbors, negative coordinates, oversized bounds and the
reference results across 789,774 comparisons. The fixed set of 65,536
queries produced checksum 37,646,576. Timings use 41 paired samples
after two warmups. Adopt for clamped queries only.

The [weather test](../tools/host_weather_rays_test.cpp) compares both
implementations with the same camera, scene replies and random stream.
It covers 960 frames, 1,094,680 ray states, 3,193,474 particle states,
38,607 segment pairs and 249,795 random numbers. Four deliberately
broken variants were detected. The emitter may skip a clean scan only
when its size and position match and there is no wind or projected
displacement. Relocation, growth and out-of-bounds replacement points
invalidate the shortcut. Original rotating refresh and spawning continue.
An ARM ray shrank from 56 to 52 bytes, saving 1,024 bytes per 256 rays.
At six blocks that saves 6,144 bytes before emitter bookkeeping.
The timing loop uses a fixed snow workload with 41 alternating samples
of 256 updates and deterministic scene replies.

| Work in ns | Before | Dev500 |
| --- | --- | --- |
| Grid bounds per query | 9.814 / 10.437 / 10.446 / 10.446 | 6.995 / 7.365 / 7.597 / 7.597 |
| Weather rays per stationary update | 2,970 / 3,562 / 3,578 / 3,578 | 336 / 453 / 507 / 507 |
| Weather rays per moving update | 3,023 / 3,526 / 4,617 / 4,617 | 2,557 / 3,159 / 11,175 / 11,175 |

The moving case had a slower worst sample. Three further comparisons
gave candidate maxima of 3,979, 3,650 and 3,672 ns against 6,566, 4,561
and 3,878 ns. Adopt the layout and conditional scan. Check moving
tail latency with real scene collisions before claiming a frame-time gain.

### Static mesh metadata

Fixed storage for every hash slot was costly even when almost empty.
Keep the 16,384 slots and 12,288 live limit. Allocate pages of 128
stable records and reuse removed records. A failed page request defers
draw-time retries until the next frame. GPU buffers have a separate
budget. The high-water page count persists until the table is cleared.
The [cache tests](../tools/vita_static_mesh_cache_test.cpp) cover failed
allocations, retry, reuse, compaction, saturation and buffer lifetime.

Dev494's retained dam-walk log showed 546 entries at frame 720.
Insert synthetic model keys at 16-byte intervals, shuffle lookups with
MT19937 seed 500, check at least 100,000 hits and their frame sum per
sample, then clear. Use 101 alternating pairs after four warmups.
Host table bytes include allocated pages, excluding allocator overhead
and GPU streams. Dev498 used 4,587,552 bytes at all three occupancies.
Dev500 used 212,784, 1,180,464 and 3,474,224 bytes respectively.

| Entries and operation | Before | Dev500 |
| --- | --- | --- |
| 546 lookup, ns | 2.084 / 2.300 / 2.587 / 2.751 | 2.372 / 2.627 / 2.715 / 2.828 |
| 546 populate, µs | 8.55 / 12.40 / 16.67 / 17.16 | 23.40 / 30.33 / 32.56 / 36.60 |
| 546 clear, µs | 65.50 / 88.78 / 123.49 / 129.21 | 15.47 / 18.64 / 28.94 / 42.17 |
| 4,096 lookup, ns | 2.741 / 3.046 / 3.143 / 3.144 | 3.872 / 4.136 / 4.230 / 4.442 |
| 4,096 populate, µs | 81.35 / 84.24 / 109.59 / 113.04 | 421.51 / 451.62 / 467.08 / 477.36 |
| 4,096 clear, µs | 98.02 / 118.54 / 129.92 / 136.37 | 89.90 / 103.53 / 113.51 / 118.31 |
| 12,288 lookup, ns | 8.906 / 9.658 / 10.393 / 10.568 | 13.124 / 14.334 / 15.415 / 15.520 |
| 12,288 populate, µs | 314.67 / 485.03 / 540.72 / 616.60 | 1,437.90 / 1,539.48 / 1,601.35 / 1,638.96 |
| 12,288 clear, µs | 138.46 / 165.13 / 191.53 / 206.07 | 232.79 / 264.76 / 310.25 / 313.36 |

Adopt for memory pressure. At 546 entries this uses 95.4% less host
metadata. Lookups and initial population cost more. At saturation all
three operations cost more. Check admissions during fast camera turns,
level transitions and a long session before increasing any cache limits.

### Repeated sound opens

For each bank, hold 16 cursors on one synthetic 192 KiB RIFF member.
Then open, read and verify the first 4 KiB, close and destroy the cursor
2,048 times per batch. Each sample is the median of nine batches.
Use 41 alternating process pairs after two warmups while other checks
run. Each side performed 18,432 opens per sample. Count allocations of
the full payload only. Cursor objects still allocate.

| Time per open in ns | Before | Dev500 |
| --- | --- | --- |
| Opening bank | 3,980 / 4,279 / 4,414 / 4,414 | 63 / 79 / 85 / 85 |
| Readahead bank | 5,230 / 5,720 / 5,917 / 5,917 | 73 / 100 / 107 / 107 |

Both banks went from 18,432 payload copies per sample to zero.
Peak live payload bytes including the bank fell from 3,342,336 to
196,608. Adopt sharing for read-only cursors. Each cursor keeps its own
position and may retain an evicted payload past the bank's byte count.
[Sound tests](../tools/sound_readahead_test.cpp) cover eviction, clear,
reader concurrency and the queued 30,000-byte item that blocked a
5,000-byte item under a 24,000-byte budget. The original resident handoff
remains separate. Check total heap high-water and audible playback on
a future authorized device run.

## Dev496 mapped textures

The [renderer](../port/renderer/vita/ww3d_vita_renderer.cpp) now uses
client arrays for two-component texture transforms, camera normals
and environment reflections. It computes the original DX8 coordinates
once per referenced vertex slot. A uniform mapped material still needs
those coordinates. It cannot use the model's raw UV stream. Perspective
projections keep their interpolated divisor on the original path.
Missing inputs, incompatible stage state or pending first-use diagnostics
also keep the immediate path. Dev497 covers the first camera-position
diagnostic on mixed draws. The existing `RVVA1 0` override disables arrays.

### Cost and evidence

The [earlier profile](DEV494_DAM_WALK.md) measured 2.99 ms per frame
in the entire fallback path during one late window. The share due to
reflections is unknown. A local CPU replay used the owner's unmodified
`L02B.OBL^LOWER` geometry with its pass-zero reflection mode, constant
colour and twelve test views. Both paths emitted the same 219 vertices
and 306 indices, including the same final attributes. Alternating 101
samples of 512 draws with the final view fixed gave the following times
in microseconds per draw. The host used stand-ins for GL, including the
stream copies. An ARM build was running concurrently.

| Host path | Median | p95 | p99 | Worst |
| --- | ---: | ---: | ---: | ---: |
| Indexed immediate | 16.66 | 20.85 | 21.07 | 21.36 |
| Mapped arrays | 13.68 | 16.56 | 16.67 | 18.20 |

Both paths already share vertices on this mesh. The array path reuses
11,124 bytes of existing renderer scratch and adds 9,636 bytes of
transient client attributes to the circular pool per two-texture draw.
Each path copies 612 index bytes. The immediate pool remains reserved.
Prior [pool measurements](DEV494_DAM_WALK.md) cannot establish the new
high-water mark. Retain this as an internal candidate pending frame
timing, pool use and visual checks. No hardware work is scheduled.

The [math test](../tools/vita_material_cache_test.cpp) compared 771,003
coordinate pairs byte for byte. The [draw test](../tools/vita_vertex_array_submission_test.cpp)
covered 84 fixed draws and 40 mixed runs. A deliberate index collision
across the old split point took two indexed draws and one array draw
for the same 12,294 corners. The 25 altered implementations in the
[negative controls](../tools/test_vita_vertex_array_submission.py)
were all detected. The collision case is synthetic.

## Dev495 renderer

Two changes remove repeated work in the native port. Hardware testing
is paused. The [dev494 timings](DEV494_DAM_WALK.md) remain the latest
measurements of the game. Keep these changes in the internal build
pending visual, memory and full-frame comparisons.

### Texture matrices

The [renderer](../port/renderer/vita/ww3d_vita_renderer.cpp) selected
the target unit and matrix mode even when the texture matrix already
held the identity. A hit now issues two GL calls instead of four.
The reset still restores modelview and unit zero and invalidates the
DX8 transform record. A miss or a disabled cache still uses five calls.

The archived dev494 dam walk counted 265,101 hits over frames 241–720.
At that same workload the change would avoid 530,202 selector calls,
about 1,105 per frame. This is an estimate from the original counters.

The [host comparison](../tools/vita_render_state_shadow_test.cpp)
ran 3,000 sequences of 600 operations. The previous implementation
made 10,804,886 GL calls. Dev495 made 9,086,256. Both had 859,315
texture hits. The test compares state after each operation and now
checks resets starting in the wrong unit and matrix mode. With DX8
invalidation deliberately removed, all 200 negative controls detected
a mismatch.

### Visibility

[MeshClass::Render](../staging/ww3d2/mesh.cpp) only needs to decide if a
box is outside the camera frustum. The [new predicate](../port/renderer/vita/ww3d_vita_frustum.h)
tests the same first corner against the same six planes in order.
The second corner only distinguishes intersecting from fully inside.
Both still draw. Skinned meshes keep their bypass. The engine still
owns plane masks, tree traversal and collision classification.

The [comparison](../tools/vita_mesh_frustum_test.cpp) checked 209,260
boxes against the original WWMath overload, including signed zero,
values on either side of the coincidence tolerance, zero thickness,
and 12 camera views of 4,096 fixed boxes. All decisions matched. Three
separate mutations used the wrong corner, skipped a plane or rejected
a touching box. Each caused a mismatch.

A local optimized host benchmark alternated the two paths for 41
pairs after two warm-ups. Each sample timed six sweeps of the 12
views. Both paths kept the same 26,581 of 49,152 submissions per
sweep. The measurements below are nanoseconds per box averaged
within each sample.

| Host path | Median | p95 | p99 | Worst |
| --- | ---: | ---: | ---: | ---: |
| Full classifier | 25.113 | 28.193 | 31.222 | 31.222 |
| Outside only | 14.503 | 16.689 | 18.204 | 18.204 |

The ARM compiler inlined six plane tests. The mesh render function
grew from 572 to 1,224 bytes in the object file. Check instruction
cache effects along with total timing before attributing a gameplay
speedup to this change.

## M02 dam walk · December 28, 2026

[Dev494](DEV494_DAM_WALK.md) · On PSTV the M02 dam walk rose from 25.52 to 26.57 FPS. Only three of 21 seconds reached 30 FPS. From a later checkpoint, the game finished M02 and saved on the M03 beach. All three legs met the alignment limits on both pairs. Removing the gaps between commands gave 25.72 and 26.71 FPS on the player builds. The number of intervals above 50 ms fell from eight to four on the full walk. Keep the snow change. Each build ran once. Repeat the slowest leg before changing the mesh renderer.

## M02 particle traversal · December 28, 2026

The [unrecorded dev483 run](DEV483_PSTV_VIDEO.md) spent 4.52 ms
updating weather and 3.77 ms drawing it per frame across five
120-frame windows. Updates include 2.35 ms for the particle list.
The ARM draw reads a link and a position 48 bytes apart, then
computes three possible outcomes of each point test. Only outside
points are rejected. The [camera reuse trial](DEV474_WEATHER_RENDER.md)
did not remove those classifications.

Test whether grouping frequently used fields and asking only for
outside points reduces CPU time. Compare the first 480 frames at
the same M02 dam save with unchanged input, camera and kernel mask.
Check the original update order, plane boundaries and ordered vertex
stream before timing. Changes to pooled allocation, list lifetime,
rounding at the view edge or submitted flake order would invalidate
the comparison. Record captures after the timing interval.

[Dev493](DEV493_WEATHER_PARTICLES.md) · reduced the time spent updating and drawing snow from 7.27 to 6.01 ms per frame at the M02 dam. With a fixed camera on PSTV, the game averaged 23.68 FPS before and 24.30 FPS after the change across two runs per build. All 1,920 timed frames exceeded the 33.33 ms budget for 30 FPS. Keep the particle layout and early exit for points outside the view in development. The evidence covers one stationary scene. Measure a moving route across the dam and the M02 to M03 transition, then repeat on handheld.

## Sound loading · December 28, 2026

[Dev490](DEV490_SOUND_LOADING.md) keeps startup sounds first and admits prior requests in first-use order. With history and a 5 MiB cap, six host cycles made 39 file requests after cache checks, down from 70. M03 reached frame 600 with 18 late read-ahead requests, down from 26. Walking P95 rose from 35.067 to 37.030 ms. Retain the ordering fix in alpha and repeat the timing test before making any speed claim.

## Camera-space normal preparation · December 28, 2026

[Dev480](DEV480_CAMERA_NORMALS.md) reuses two inverse transposes within a mesh pass. Both settings drew 17,280 fallback batches. At the M02 dam, PSTV fallback drawing fell from 3.498 to 3.341 ms per frame. Mean time inside the game loop rose from 41.90 to 42.22 ms.
Retain the pass-local calculation in development. Defer promotion to a player build.

## Mixed mesh colours · December 28, 2026

[Dev479](DEV479_BATCH_COLORS.md) · At the M02 dam on PSTV, timed work averaged 41.90 ms with the default colour cache and 42.21 ms when mixed batches bypassed it.
The normal cache stays on. Mixed vertex gathering took 0.570 ms per frame and fallback drawing took 3.498 ms.
Check repeated world and view normal preparation in the fallback path.

## Sequential indexed triangles · December 28, 2026

[Dev476](DEV476_INDEXED_RENDER.md) compared the original general indexing path with
a single-batch path for unlit, sequential draws. Indexed drawing fell from 2.285 to 1.759 ms per frame across four matched windows. The 95th percentile for total frame time rose. Direct colour, range and draw work accounted for 1.782 of 7.405 ms in the original immediate pass.
Keep the change opt-in. All 960 frames missed 30 FPS.

Measure mesh setup and batches that still copy individual vertices. Repeat with a moving camera and on handheld.

## Direct mesh draw ranges · December 28, 2026

**Keep the current range.** The [direct mesh pass](../port/renderer/vita/ww3d_vita_renderer.cpp)
checks the highest triangle index before lighting vertices and submitting
the model arrays. Stopping at that index could avoid lighting and copying
any unused vertices at the end. Changing this path would also need to
preserve the last corner, both texture stages and the fallback for
out-of-range indices.

Two read-only scans agreed on every count below. Each row counts the
stored W3D entries in that archive, including alternative models and
levels of detail. These counts have no visibility or draw-frequency
weighting. They cannot predict the frame time.

| Archive | W3D files | Meshes | Vertices | Meshes with an unused suffix | Vertices in those suffixes | Skinned meshes |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Always2.dat | 21 | 1,803 | 67,932 | 0 | 0 | 57 |
| always.dat | 3,069 | 13,446 | 676,842 | 59 | 406 | 937 |
| M02.mix | 70 | 2,686 | 110,299 | 0 | 0 | 11 |
| Total | 3,160 | 17,935 | 855,073 | 59 | 406 | 1,005 |

Only 0.0475% of the stored vertices fell beyond the last referenced
index. No skinned mesh had such a suffix. The largest suffix was 12
vertices. Always.dbs held no W3D entries. A separate lookup in
[Vita mount order](../tools/audit_campaign_asset_closure.py) resolved
1,430 shared preload names and 534 additional M02 names. The resolved
meshes had 256 trailing vertices out of 367,509. The nine unresolved
M02 names are still tracked in [M02 readiness](campaign/M02_READINESS.md).

To reproduce the count, read every top-level mesh with the
[archive and chunk readers](../tools/census_ffp_programs.py). Check
header 0x1f counts against the 12-byte positions in chunk 0x02 and the
32-byte triangles in chunk 0x20. Read the first three little-endian
32-bit indices of every triangle. Subtract one plus their maximum
from the vertex count. Count a skin when the header geometry type is
0x00020000 or a vertex influence chunk 0x0e exists. The independent
check used the asset audit's sibling iterator and record unpacking.
Neither scan encountered an index outside its mesh.

The dev474 ARM object already uses `vld1.16` and `vmax.u16` in the
range check. A second implementation of the same vector scan has
no demonstrated benefit. Measure colour preparation and the direct
draw separately at the [dam](DEV474_WEATHER_RENDER.md) before
changing either path.

## Unchanged control lists · December 28, 2026

[Dev475](DEV475_CONTROL_PROFILES.md) checks whether the player changed
the list or selection before saving on shutdown. The risk is losing
an edit or creating defaults over a damaged file. Original menu tests
covered both, including the first launch and a truncated file.

On the same M02 load, menu return and Quit, dev473 issued two
114-byte replacements taking 324.531 and 264.819 ms. Dev475 issued
zero. Both final session counters recorded zero staged files. Keep
the no-edit guard. This comparison counts removed storage operations.
It provides no end-to-end exit timing or evidence of faster rendering.

## M02 camera reuse · December 28, 2026

[Dev474](DEV474_WEATHER_RENDER.md) tested the snowfall hypothesis below on PSTV.
At the dam on PSTV, timed work averaged 41.27 ms with the original draw and 41.25 ms with camera reuse.
Keep the original draw as the default. Reusing the camera reduced
weather draw time by 0.082 ms per frame in this pair. All 960 timed
frames still missed 30 FPS. The comparison stays opt-in.
A third run with scalar vertex colours took 8.72 ms per frame for
the immediate mesh passes versus 7.41 ms with the vector path.
Retain vector colours.
Time vertex preparation and draw calls separately. Check moving views and handheld frame pacing.

## M02 snowfall · December 28, 2026

The two [dev470 sessions](DEV470_SKIN_COLORS.md) averaged 3.158
and 3.121 ms drawing weather per frame across the first 480 frames.
The update cost another 3.670 and 3.629 ms respectively. The ARM
particle loop still calls the camera frustum update for each
particle. An unchanged camera takes the early return.

A host experiment reused the frustum reference and the three
camera-facing offsets for one draw. It preserved the original
per-particle visibility test, surface and velocity alignment,
texture page and fade. A test camera supplied a fixed transform
per draw. With the original vector math and frustum tests, 360
cases covered 664,524 particles and compared 947,823 submitted
vertices in 385 ordered batches. Position, diffuse colour and
first UV values matched byte for byte. Frustum queries dropped
from 664,524 to 324. Empty draws needed none.

**Decision** — defer. This was an isolated host experiment.
No player build includes it. A stale transform could change flake
placement. Require a matched PSTV comparison with movement,
surface impacts, and timing and memory samples before adoption.

## M02 character rendering · December 28, 2026

[Dev470](DEV470_SKIN_COLORS.md) compared two character colour paths at
the dam on PSTV. Rendering averaged 26.17 and 26.19 ms per frame.
The original path stays enabled. Both runs missed 30 FPS on all
480 measured frames.

The hypothesis was that bypassing unused lighting work would
reduce submission cost. The main risk was incorrect opacity.
Only constant opacity appeared in this pair. Submission averaged
12.707 and 12.710 ms. The linked report includes frame percentiles,
memory samples and the visual comparison. Defer adoption.

## M02 dam · visibility diagnostics · December 28, 2026

[Dev469](DEV469_SAVE_RECOVERY_AND_M02.md) removes a 6–8 ms diagnostic traversal every 120 frames
from normal play. We expected it to cause a periodic hitch.
The main risk was changing visibility state. The original query
and draw sequence are intact. The second query now runs only
while profiling.

Both PSTV sessions used the same M02 save, including the same 18
objective records. The player was stationary at the same recorded
position in first person at frame 120. Neither run opened EVA until
after this sample. The original engine continued to simulate the
scene. Camera orientation and pixel equivalence remain unverified.

Frame and stage times are in milliseconds. The render stage includes
presentation. The swap measurement spans the adjacent 120 intervals
ending on frame 121. Heap usage is the frame 120 sample. A continuous
memory high-water measurement was unavailable for this comparison.

| Build | FPS | Median | p95 | p99 | Worst | Mean simulation | Mean render | Mean swap | Heap at 120, MiB |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| dev468 | 25.585 | 38.467 | 42.878 | 44.600 | 47.369 | 14.003 | 25.077 | 0.227 | 121.97 |
| dev469 | 25.838 | 38.082 | 42.283 | 43.250 | 44.421 | 13.993 | 24.704 | 0.226 | 121.96 |

The extra scan was absent in dev469. The first gameplay presentation
window reported 271 scenes, including off-screen passes, instead of
the wrapped 4,294,965,887. Both windows logged zero backend errors.
Mesh submissions differed slightly, 16,666 and 16,658 respectively.

The slowest frame in the sample fell by 2.95 ms. The 0.25 FPS
difference between runs is too small to establish a sustained
improvement. Every frame in both samples exceeded 33.33 ms.
Over the first 600 frames dev469 averaged 26.15 FPS and its worst
frame reached 52.24 ms. The change leaves other hitches unresolved.

Keep the extra scan behind profiling. Measure the immediate mesh
path with matching captures before changing the renderer's texture
or material handling.

## Poses for boxes nobody reads, frames that were never shown, and honest counters (host tested, unmeasured on hardware)

1. After every simulation step each awake object asked its model for an exact
   bounding box, for a shadow that no build has drawn yet. For a soldier that is
   a whole pose. Handheld logs of M01 show 2.8 to 3.2 ms a frame for this step
   (Post_Timestep). A model with blended animations now keeps its pose until its
   animation, a controlled bone, its transform or its skeleton changes. The
   shadow code itself skips the box in a change of its own. What it must not
   skip: posing plays the sounds embedded in an animation, so
   HLodClass::Play_Bounding_Box_Sounds still poses a blend that has any.
   Host engine, old and new path alternating frame by frame, both changes
   together, cycles of the whole step per frame:

   | Run | frames | before | after |
   | --- | ---: | ---: | ---: |
   | M01, driven through the level | 17400 | 599864 | 63288 |
   | M13, intro and battle | 9600 | 50532 | 6355 |

   Of the reused poses 61127 were computed again and compared bit by bit: none
   differed and none played a sound twice. No sound was lost for 1.3 million
   skipped boxes. In these runs none of the 72 embedded sounds came from the box.
   The share of the kept poses alone was not timed: in a build without the change
   of the shadow code the gain is smaller than the table.
2. The renderer counted every off-screen scene as a frame. Cache ages, the 120
   frame log windows and the resolution control now follow the frames that are
   shown (Statistics::presented_frames). That matters once shadows are rendered
   into textures.
3. missed_vblanks summed what each swap took beyond one vblank. With buffers
   queued ahead, a swap can return early and the next one late although the
   display missed nothing; such a run reported 60 misses in 120 frames. The line
   (version=2) now gives the vblanks of the window minus its frames. Figures of
   older logs are too high and must not be compared with new ones.
4. The profiler starts only in development checkpoint builds. RVFP1 0 or 1 still
   switches it in every build. Its clock cost was 0.45 to 0.8 ms a frame. Scopes
   with at most eight calls a frame are timed completely (calls of 20, 9 and
   0.1 ms used to be able to report 43.5), and the clock read is the cheaper one.
5. New lines whatever the rank: "A4 fixed" (physics update, Timestep, Post
   Timestep, Pre_Render_Processing, weather update and drawing, dazzle, sound
   environment) and "A4 rays" (calls, time in the static world and time in the
   moving objects for each place in the code that casts rays). tools/ray_callers.py
   names the places with the ELF file of the build.
6. Correction to the shortened rays below: a triangle accepts points a little
   outside its edges, and its box does not hold them. A ray within micrometres
   beside a box could lose a hit that the original finds. Such a box now stays as
   long as the original keeps it, unless the ray up to the hit misses it by more
   than 2 cm. An independent check cast 22.2 million rays of ten kinds at the
   meshes of six levels: 2857 differed from the original before this repair and
   98 do after it, 15 along an edge and 83 nearly in the plane of a polygon. All
   other kinds, and 360000 casts through whole scenes, give none.
   Cost on the host engine, both variants on every ray: M01 5552 cycles a ray
   before and 5673 after (2.2 % more, 320000 rays), M13 11678 and 11974 (2.5 %
   more, 100000 rays), no result different in either run. The entry below
   measured 14 to 29 % less per cast on the host; this takes back the share given
   here.

Next: M01 on a real walk and M13 without capture and without the input channel.
Post_Timestep in "A4 fixed" (2.8 to 3.2 ms before in M01), Scene_Cast_Ray per
call (104 us before), missed_vblanks against the average frame time, and soldiers
waking, firing and dying off screen with sound.

## Heap walks in the frame, loading-time geometry and objective markers (host tested, unmeasured on hardware)

Four causes of single slow frames, found in the handheld logs of the day:

1. Each static mesh upload asked vitaGL for the free graphics memory. That walks
   every block of the pool through uncached headers. In 144 windows with one
   build, upload time followed the time of a pool query (r = 0.993, mean 2.8 ms)
   and not the size. The worst frames were 26.7 ms in M13 and 36.6 ms in M02 for
   10 to 100 KB. Now the last measurement answers, less the own uploads, as long
   as 8 MiB remain above the 16 MiB reserve and it is under 600 frames old. Freed
   memory is not counted, so the figure is only ever too low, except for other
   users such as textures, for which the 8 MiB are kept.
2. The loading screen prepared no static geometry: the result of the first
   successful upload was read as a failure (0 is success), and the walk stopped
   there. All logged loads say built=0 budget_full=1. Mostly unlit meshes
   qualify, at most about 230 in M13 and 175 in M01.
3. With cheap uploads the 2 ms budget per frame would no longer limit anything,
   so the time to build a mesh counts now, too. The parts of an object that
   comes to rest were all rebuilt in the same frame without regard to the budget
   (11 parts in the 36.6 ms frame). They are now spread over frames and drawn the
   immediate way until then, as before.
4. The flight recorder made the same pool walk every 30 frames, 0.7 to 4.9 ms.
   It now does so at the level start and every 1800 frames.
5. A new objective loaded its marker texture in the frame that showed it: 45 and
   36 ms of HUD_Think in two M01 frames, 35 to 37 ms of them reads of 5.6 KB
   files. The 101 markers that scripts name are loaded with their mission, 3 to
   17 files and under 100 KB each time.

The profiler took the third WW3D::Render of a frame, a small overlay, for the mean
of the two scenes before it. The scope read about 44 ms where 30 ms were spent.
A frame without a sample now uses recent samples of the later calls. Do not
compare this scope, or others with 3 to 40 calls a frame, with older logs.

Host evidence: simulated pools with uploads, releases and unreported textures
never admit an upload without room; 3000 frames of uploads take 5 walks instead
of 3000. The tests for 2 to 5 and for the profiler fail on the previous code.

Measure: M13, M01 and M02, parent and this build. static-mesh-cache max_upload_us
(26.7 and 36.6 ms before) and pool_walks, "static geometry preparation" built,
flight memory_us, HUD_Think in the frame after an objective, loading time.
Loading grows by at most 3 s. The geometry preparation runs to its end for the
first time, so compare pictures of the start areas for wrong materials.
RVPL1 3 in preload-v1.flag (without the geometry bit) switches it off.

## Recorded first loads and files that never load (host tested, unmeasured on hardware)

The definitions of a level do not name script effects, scripted animations and
similar parts, so the first-use preparation cannot find them. Every run that
passes there shows them. The frame profiler now logs each file that play loads
("A4 play-load v1", with frame, kind, time and name; before, only the longest
two of a window). tools/merge_play_loads.py merges the logs of any number of
runs into port/platform/recorded_first_use.txt and writes the table that the
loading screen goes through after the first-use preparation, for 2 s at most and
down to the 24 MiB graphics memory floor. It leaves out soldier animations
that are always prepared, and first-person and ion cannon files after a test run
was handed all weapons. The host engine prints the same lines with
A31_HOST_PLAY_LOADS=1, for maps no console has visited. It does not prepare
cinematics as the console does, so its lists need a look before they are merged.

First table, from six handheld logs: M01 31 names, M02 11, M13 19. Their
recorded loads add up to 0.52 s, 0.16 s and 0.23 s, which is the upper bound for
the added loading time, apart from textures. Sounds are listed, but not loaded.

Extended with the model and animation names of eight unassisted PSTV logs of
dev422 and dev424: M13 23 more names with 0.56 s of recorded loads, M01 16 with
0.64 s, the tutorial 9 with 0.09 s. Logs of assisted runs are left out, because
the weapons they hand out bring their own effects.

The logs also showed files that are read again at every request, because the
load fails and nothing remembers it: e_19_aflame1 7 times for 40.9 ms in one
session and 5 times for 49.1 ms in another, sfx_gdi_orca 4 times for 27.7 ms,
sfx_nod_heli twice for 22.0 ms, c130_loop 4 times for 5.5 ms. Two causes:

- The aircraft and explosion sound objects in W3D files have definition ID 0,
  which our definition reader refused. That is corrected separately; until then
  the names stay in the table and fail there.
- e_19_aflame1 announces a rotation key that the file does not hold, so the
  original reader refuses it, too. A request that failed twice is now answered
  without the archive until the assets are freed.

Host evidence: the new tests fail on the previous sources. In M01, M02 and M13
all recorded names but e_19_aflame1 load in the engine.

Measure: M01 and M13 with this build. Compare the A4 w3d-load v1 in_slow_us
total after frame 30, "recorded first-use preparation" elapsed_us and loading
time. e_19_aflame1 must not appear as :DF: in w3d-probe lines after frame 30.
Listen for the Orca and the helicopter in M01.

## The console's own list of late loads (host tested, unmeasured on hardware)

The table above holds what a few recorded runs met. Each console now keeps its
own list for the rest: while a mission is played, every model, animation and
sound that has to be read from an archive is noted by member name, with the
time of the model or animation load (a35_first_use_list.h, 2048 names, no
allocation). The list goes to user/cache/<mission>.first-use when the game is
paused, when the player dies, when the console resumes, and at the end or
restart of a mission, never while a frame of play runs. The next loading screen
of that mission reads the models and animations after the recorded table, the
longest load first, for 1.5 s at most and within the first-use memory budget,
and puts the sounds first in the read-ahead. A name that the archives no longer
hold leaves the list; a damaged file is ignored and written anew. After test
help handed out all weapons, first-person and ion cannon files are not noted.
Suspending does not write: the callback runs beside the game, so what a closed
title had not saved yet is lost.

The file holds names and times only. tools/merge_play_loads.py reads it like a
log, so lists from consoles can extend the table that is shipped.

What is there to gain at most: in the longer PSTV logs of dev424, loads in frames
over 33 ms add up to 0.10 to 3.4 s for models and animations and 1.9 to 4.9 s
for sounds per attempt at M01 or M13. dev429 has the read-ahead for sounds. In
its assisted M13 run 223 sounds came from memory in 0.05 s, and the 73 that were
still read from the card took 1.04 s; 166 models and animations took 1.39 s, none
of them twice. Those are what the second run of a mission should no longer show.
The frame profiler names a sound read from the card after its archive
(Always.dat); the list holds the name that the game asked for.

Measure: the same route of M13 and M02 twice with this build, first after
deleting user/cache/*.first-use. "first-use list: read=1 names=", "noted
first-use preparation: ... loaded= stopped= elapsed_us=", "first-use list
written: reason=", then in_slow_us of w3d-load and sound-load in both runs, and
the loading time of both.

## Ray casts stop at the nearest hit (host tested, unmeasured on hardware)

Scene_Cast_Ray takes 12.1 of 70.9 ms in a handheld M13 fight, 126 casts of
about 96 us. Profiling M13 on the host, the casts come from suspension springs
(45 %), the sight checks of soldiers (34 %) and targeting (14 %). Per cast, 15
meshes are transformed into and 77 collision tree nodes are tested. Two thirds
of the meshes are nowhere near the ray, and the rest is tested along the whole
ray even when a nearer wall was already hit.

Change: a mesh whose bounding sphere misses the ray is skipped before the
inverse transform. The collision trees of meshes ignore the part of the ray
behind the nearest hit so far, plus 2 cm and a thousandth of the ray. Order is
unchanged, and a triangle only ever counted when it was nearer, so the result
is the same (not for every ray beside an edge; see point 6 of the newest entry).
The scene's own trees still use the whole ray, because an animated
object can reach outside its box.

Host evidence: old and new casts were run on the same calls in the engine. In
431544 casts of M13 and three practice maps, 360393 with a hit, the
returned object, mesh, fraction, normal, contact point and surface were equal
every time. All 41709 different retail meshes were read; every one with a
collision type lies in its stored sphere. Time stamp counter cycles per cast,
second of the two in warm caches: M13 10389 to 8078, Field 8944 to 6386, Under
8274 to 6325, Hourglass 6822 to 5843. That is 14 to 29 %. Tree nodes per cast
fall by 25 to 48 %.

Measure: M13 fight, parent and this build, two launches each. Compare the
Scene_Cast_Ray time per call. Expect 96 us to fall to about 75 us, 2 to 3 ms a
frame. Reject if it does not fall by 10 us. Left: each soldier in the area of
a sight ray still has all its parts visited and its pose updated. The pose
update also triggers the sounds of an animation, so it has to stay.

## First use of weapons and soldier animations (host tested, unmeasured on hardware)

The model and animation load counters of six device logs
hold 134 windows of 120 frames in which something loaded after frame 30. The loads took 3.07 s
together, 2.80 s of it in slow frames. The longest load of a window names its
file. 77 of 134 are soldier animations that HumanStateClass picks from its own
tables, but that the loading screen did not prepare: the chest torso that every
crouching soldier takes, walking and crouched legs, sideways jumps, landings,
ladders, the eight deaths and burning. The largest single stall is M01 frame
1088, 180.7 ms: the mission hands over remote mines, and 170 ms of the window's
loads are their first-person model, clip and animations.

The PC game read always.dep before play, 1524 files. At about 7 ms a file that
is over ten seconds here, so only what the level can use is prepared:

- all leg styles for the hold styles in the level plus chest and empty hands,
  and the fixed landing, ladder, fire, chemical and death names. About 170
  more animations, 1.8 MB, about 1.2 s of loading. The limits are 384 names
  and 4 s; before, they were 160 and 2.5 s.
- from the definitions of placed objects and spawners: first-person sets of
  pick-ups, then weapon, flash, shell and projectile models, then explosions.
  2 to 11 views, 21 to 65 models and 5 to 20 explosions per mission. The
  estimate is 0.5 to 1.6 s of loading. It stops after 3 s or at the 24 MiB
  graphics memory floor.

Twiddlers are expanded, never drawn, so the game's random numbers do not move.
In twelve missions every named model exists on the host and the object count
does not change. Emitters of explosions that scripts create by name still
load at first use, as do scripted idle animations.

Measure: M01 to frame 4200 and M02 for five minutes, parent and this build.
Compare the A4 w3d-load v1 in_slow_us total after frame 30 and the frame time at
the remote mine hand-over (180.7 ms before), and the loading time of both.
RVPL1 6 in preload-v1.flag turns the animations and weapons off in the same
build. Reject if in_slow_us does not fall by half or loading grows by over 4 s.

## Array batches drawn from the model's own arrays (host tested, unmeasured on hardware)

In a handheld M13 fight one 70.9 ms frame spends 14.1 ms in 95 immediate mesh
passes: 86 vertex-array batches, 9119 corners, 5120 vertices and 4699 lighting
evaluations. Fitted over 646 logged windows of M13, M01 and M02, evaluations
cost about 1.85 us each and explain about two thirds of the pass.

Two causes. Every vertex repeated the light, material and colour source setup
that is the same for the whole pass. And every corner went through a lookup that
copied position and coordinates into a batch, although a pass with one
material, shader and texture set already has them in that form.

Change: the setup is made once per material and pass. Such a pass now fills
only colours and draws from the model's positions, coordinates and indices.
The draw gives vitaGL the vertex range, so it no longer scans the indices.
Reordered triangles, procedural passes, mixed state and meshes with an index
out of range use the previous path. Vertices that no triangle uses are lit
too; they are not drawn.

Host evidence: expanded corners, state calls and current attributes are
byte-identical to immediate submission, and colours are bitwise equal in
192000 comparisons. Instructions for a batch of 60 vertices and 105 corners,
x86 -O2, without the colour evaluation and the GL calls: 7436 before, 2465
after. The evaluation of one lit vertex: 324 before, 260 after. Together that
is about a third less per lit vertex.

Measure: the same fight or the same save in M13, parent and this build, two
launches each. Compare A4 mesh-exact immediate_us per frame at an equal
render-work-cache material_evaluations count, plus one capture of soldiers in
view. Expect 14 ms to fall to about 10 ms. Reject if the picture differs or
the fall is under 2 ms.

## Roadblock hull batches in M13 (host tested, unmeasured on hardware)

After control returns on stationary M13, dev414 spends 8.9 to 9.1 ms per frame
in 12 immediate mesh passes, about 745 us each, against 1 to 4 ms around the rifle
handoff. The vertex-array counters show 263 batches per frame there with an
average of 26 corners. M01 needs 8 batches for 4653 corners.

One mesh explains it. ag_l0_blockage1.w3d V_NODTNK_HULL, the wrecked tank that
blocks the tutorial road, has 542 solid faces in two textures and six blended
faces. It takes the depth-ordered path for mixed movers, but the grouping that
separates solid from blended faces gave up above 256 faces and never grouped by
texture. In eight view directions its depth order changes state 249 to 290
times. Each change repeats the full texture, shader and draw submission.

Change: no face limit, and solid faces are drawn one state run at a time.
Blended faces keep their depth order after the solids. The hull needs three
batches. Depth testing settles the order of solid faces, except for coplanar
overlapping faces in different states. None of the 83 retail meshes on this
path has such a pair. Tank hatches and the powerplant lift gain a few batches.

Measure: M13 stationary through 5160 frames, two launches each of the parent
and this build. Compare A4 mesh-exact immediate_us from window 30 on, the
vertex-array batches per frame (expect 263 to fall below 25), the final
120-frame median, and a capture of the wreck. Reject if the picture differs or
immediate_us per frame does not fall by at least 3 ms.

## Quiet storage during play (host tested, unmeasured on hardware)

Hypothesis: routine diagnostics make archive reads on the game thread
slower. The log writer appends and syncs about once a second and the flight
recorder reopens four sidecar files every 120 frames, on every conversation
step and after every slow frame. They share the device with the archives.

Replay of the dev393-414 PSTV logs, 1208 distinct windows and 7798 game-thread
reads: 276 reads over 33.33 ms used 53.3 of 115.1 s. The remaining reads
averaged 8.2 ms. Window peak reads, compared with the
overlap that their length alone predicts at the observed write cadence:

| Builds | Peak read ms | Reads | Overlapped log I/O | Expected from length |
| --- | --- | ---: | ---: | ---: |
| 393-401 | 33-100 | 34 | 16 | 6.3 |
| 393-401 | 100-300 | 46 | 39 | 20.7 |
| 393-401 | over 300 | 21 | 20 | 20.4 |
| 402-414 | 33-100 | 36 | 5 | 2.2 |
| 402-414 | 100-300 | 29 | 9 | 4.9 |
| 402-414 | over 300 | 21 | 12 | 10.8 |

Reads of 33 to 300 ms overlap log I/O about twice as often as chance. For
the longest reads the overlap says nothing either way. The writer's own peak
append or sync reached 279 to 876 ms in several runs, so the device itself
pauses. The profiler cannot see a pause caused by an earlier write.

Opt-in trial: with quiet-storage-v1.flag set to RVQS1 1, ordinary log lines
stay in the 256 KiB ring for up to 30 s or 128 KiB while gameplay frames tick,
and recorder writes requested by play are at least 30 s apart. FATAL and
lifecycle lines, explicit flushes and exit still write at once, and the log
resumes its cadence 2 to 3 s after the game thread stops. Saves are unchanged.
An abrupt kill can lose up to 30 s of lines, so the default stays off. Before
it could become the default, a title closed while suspended must keep its tail.

Measure: M13 stationary, launches alternating RVQS1 0 and 1, at least three
each through frame 5160, then M01 through 4200. Compare A4 io v2 slow and
slow_us totals, worst frame, and A4 writer v1 writes and syncs (expect about
137 and 135 to fall below 15 each through 5160). Reject if slow_us does not fall.

## Dev414 · M01 weapon and M13 engineer alternatives

PSTV M01 prepared w_chem in 12 ms. First frames fell from dev411's
447/446 ms and 33 reads each to 421/420 ms and 25 reads each.
The next largest first-frame W3D request was w_gren. No sustained FPS
gain established. Both matched 480 intro markers and 38 X1C/X1H commands.
Trial A matched 80 X1A commands. B logged 78 in order. Two scheduled
Apache 02 destruction commands were unverified when the trial ended.

PSTV m01 and m01b through frame 4200. M13 repeat through 5160.
Median, p95 and p99 cover the last 120 frames. Worst is cumulative.

| Trial | Preparation s | FPS | Late / above 100 ms | Median / p95 / p99 / worst ms | Late sim / render s | Sampled heap / pool bytes | Starvation |
| --- | ---: | ---: | ---: | --- | --- | --- | ---: |
| m01 | 13.659 | 54.978 | 42 / 3 | 16.3 / 19.57 / 20.55 / 421.46 | 1.74 / 0.8 | 83138888 / 4345552 | 1 |
| m01b | 13.63 | 54.698 | 41 / 2 | 16.44 / 19.58 / 19.99 / 420.37 | 1.71 / 0.8 | 82894256 / 4345552 | 0 |
| repeat | 8.73 | 46.340 | 214 / 5 | 22.66 / 27.54 / 29.44 / 337.33 | 3.71 / 5.85 | 52522520 / 4512748 | 0 |

M13 served seven requests from eight prepared remarks. All four
engineer variants appeared. Control at 3446, captures at 5474 and 6040.
Worst frame 337 ms in this one run. Save hash unchanged.

Local comparison in build/dev414-ci/compare-pstv.sh. Development checkpoint only.
No clean retail PC comparison, handheld acceptance or campaign completion.

## Dev413 · M01 opening geometry and M13 ambush speech

Development checkpoint only. On PSTV the RPRG model was the largest
W3D request on the worst opening frame of 18 of 20 M01 trials across
dev403–412. The dev412 outlier was a gold tracer. Both tracers and
the weapon exist in the local always.dat and are absent from M01.dep.
Use the existing bounded WW3D prototype preparation path. Original
object creation, script order and renderer arithmetic stay intact.

| Trial | Preparation s | First frame ms | First frame reads | W3D loads / ms on first frame | FPS / missed through 4200 |
| --- | ---: | ---: | ---: | ---: | ---: |
| 411 A | 13.581 | 447.12 | 33 | 14 / 68.78 | 54.674 / 42 |
| 411 B | 13.579 | 446.04 | 33 | 14 / 68.58 | 54.749 / 39 |
| 413 A | 13.603 | 431.30 | 29 | 13 / 54.43 | 54.974 / 38 |
| 413 B | 13.639 | 435.56 | 29 | 13 / 57.05 | 55.063 / 37 |

| Trial | Intro total ms | Median / p95 / p99 / worst ms | Late sim / render ms | Heap / pool bytes |
| --- | ---: | --- | --- | --- |
| 413 A | 4087 | 25.05 / 73.12 / 130.40 / 433.07 | 1184 / 457 | 82950608 / 4345576 |
| 413 B | 4132 | 25.58 / 74.85 / 119.04 / 437.29 | 1203 / 484 | 82971552 / 4345552 |

Keep the measured first-frame reduction. The extra prototypes cost
about 27 ms to prepare. Both runs still had three frames above 100 ms.
First-frame W3D peak is now w_chem.w3d. Flyover windows had 2/1
late frames and no reads on either worst frame. Both trials matched
480 intro markers, 38 X1C/X1H and 80 X1A commands per run by owner.
No output starvation through 4200. No general FPS claim.

M13 prepared four localized remarks (76176 bytes) using M01's idle wave
bank. Three reads served by frame 2160. Control at frame 3424, zero
starvation through 5160. FPS 45.86, missed 228 including five over 100 ms.
Final 120 median/p95/p99 22.64/29.00/29.71 ms. Late sim/render 4.78/6.44 s.
Sampled heap/pool 52318280/4515940 bytes. Frame 4907 took 870.54 ms.
The 9276-byte mx0_engineer2_025.wav read took 843.52 ms during writer
sync. Overlap does not establish cause. Prepare all four authored
MX0CON003 alternatives without invoking random selection. Frames 6469
and 7071 captured on PSTV, matched dev411 camera transforms and block
SSIM 0.936/0.929 at different animation times. Desert, HUD and rifle visible.

Local reproduction with `bash build/dev413-ci/compare-pstv.sh`.
The retail inputs are the owner's installed data, including previously
reported TT changes. No clean retail PC comparison or handheld test.

## Dev412 · exact byte color lookup rejected

The Cortex-A9 Thumb hard-float ELF reduced VDIV.F32 sites in
Evaluate_Original_Material_Vertex_Color from 25 to 12 and VCVT.F32.S32
from 13 to zero. Six VSQRT.F32 sites remained. These static counts
cannot establish dynamic frequency. The indexed vertex table reproduced
all byte values bitwise on host plus 192000 material and 15360 alpha
comparisons under sanitizers. No fast math or approximate normalization.

PSTV M01 frames 361–4200. Every submission and immediate pass is timed.
Immediate is nested in submit. Do not sum them. Run
`python3 -B tools/frame_budget_report.py LOG --launch 1 --session 1 --first-windows 35 --workload-frames 361 4200`
and inspect workload_interval.inclusive_mesh_exact. For trial B use launch
2 and dev411's before-jump.log or dev412's runtime.log.

| Trial | Submit µs/call | Immediate µs/pass | Immediate µs/frame | FPS through 4200 | Missed | Starvation |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 411 A | 241.078 | 235.401 | 3702.24 | 54.674 | 42 | 1 |
| 411 B | 242.020 | 235.714 | 3734.71 | 54.749 | 39 | 0 |
| 412 A | 242.372 | 237.142 | 3737.88 | 55.100 | 39 | 0 |
| 412 B | 241.649 | 236.466 | 3733.09 | 54.525 | 39 | 1 |

| Trial | Intro total ms | Median / p95 / p99 / worst ms | Late sim / render ms | Heap / pool bytes |
| --- | ---: | --- | --- | --- |
| 412 A | 4103 | 25.75 / 76.56 / 131.05 / 445.71 | 1174 / 495 | 82938504 / 4345552 |
| 412 B | 4781 | 25.33 / 73.77 / 448.56 / 739.20 | 1864 / 498 | 83108832 / 4345552 |

Both retained 480 markers and matched 38 X1C/X1H plus 80 X1A commands.
No repeatable improvement even where mesh counts match. Restore dev411
arithmetic for dev413. Keep the color regression and the timing report.
Dev412 B frame 16 used 693319 µs of 739004 µs in reads. A single 776-byte
request took 629530 µs during tracer_gold.w3d loading. M01's flyover still
had one late frame per trial without reads in that window.

M13 stationary ambush frames 2041–2400 were also inconclusive. Submit
153.339 → 153.465 µs/call and immediate 166.303 → 167.280 µs/pass.
Through 5160 frames dev411/dev412 FPS 46.007/46.255, missed 228/216,
late sim 5.62/4.43 s and render 6.22/5.89 s. Final 120-frame median,
p95 and p99 22.48/28.67/29.71 vs 22.61/30.00/31.15 ms. Run worst
624.69/504.90 ms. Sampled heap/pool peaks 52377112/4510738 and
52179128/4496638 bytes. Direct PSTV captures showed the scene, rifle
and HUD. Matched camera transforms, block SSIM 0.932 and 0.981.
Animation and capture times differ. No retail comparison.

Private evidence in build/dev412-ci includes experiment.patch,
instructions-dev412.json, equal-count.json, paired-mesh.json and pstv/.

## Dev411 · M01 aircraft starts and loops

The development checkpoint prepares eight original sounds (536720 bytes)
and shares flight preparation across level entries. Both fresh PSTV runs
used all eight sounds and ten cached script requests. The flyover window
dropped from four reads and two late frames per trial to 0/1 reads and
one late frame each. Worst 55.183/53.539 ms with no reads on either
worst frame. Keep the reduction. No general FPS gain established.

| Trial | Intro total ms | Median / p95 / p99 / worst ms | Late sim / render ms | Heap / pool bytes |
| --- | ---: | --- | --- | --- |
| 411 A | 4206 | 25.88 / 75.24 / 132.11 / 448.86 | 1272 / 509 | 83018272 / 4345552 |
| 411 B | 4208 | 25.80 / 76.74 / 129.61 / 447.82 | 1276 / 544 | 82800200 / 4345552 |

Through 4200 frames, FPS 54.674/54.749, missed budgets 42/39,
starvation 1/0. Both matched the 480 intro markers, 38 X1C/X1H
commands and 80 X1A commands by owner. M01 debug re-entry reached
6120 frames and used eight sounds again. It exercises session teardown,
leaving death-menu restart untested. No pixel comparison. See
build/dev411-ci/pstv including m01b/before-jump.log for B.

## Dev410 · M01 flyover scripts

All 128 authored X1A text members prepared through mounted factories,
237665 bytes in 784/781 ms. Both PSTV launches served one initial and
nine later requests. Match the first solo fighter or transport creation
to its 120-frame window. Across 16 prior launches median reads 12,
worst frame 66.34 ms and 3 missed budgets. Dev410 reads 4/4, worst
76.87/59.00 ms and 2/2 misses. Keep the read reduction. Neither run
reproduced the 1.85 s stall. A still had 54.8 ms reads on an aircraft
sound frame. Through 4200 frames FPS 54.43/54.67, output starvation 1/0.

| Trial | Intro total ms | Median / p95 / p99 / worst ms | Late sim / render ms | Heap / pool bytes |
| --- | ---: | --- | --- | --- |
| 410 A | 4193 | 26.05 / 71.05 / 130.61 / 451.56 | 1230 / 490 | 83106552 / 4345552 |
| 410 B | 4180 | 25.83 / 67.30 / 129.60 / 447.28 | 1223 / 506 | 82967936 / 4345552 |

Same intervals as dev409. Matched all 80/88 observed X1A commands
by owner against the local Steam Always.dat in authored time order,
plus 38 X1C/X1H commands across runs. No pixel or retail PC play comparison.
Restarts clear but do not reprepare. Some exit paths keep bytes until
the next startup index reset. See build/dev410-ci/pstv/{flyover-windows,
flyover-trial,script-order,m01-repeat-4200}.json.

## Dev409 · M01 medium explosions and nested mesh timings

Keep original Twiddler selection and archive fallback. Four waves cost
699548 bytes and 88.57/88.46 ms during loading. Two/three RAM requests
through 4200. No such sound was a window peak versus 24 in 14 earlier
runs (median 20.52 ms read, all associated frames above 33.33 ms).
This does not measure individual cached durations. Keep for read avoidance.

PSTV M01 intro start intervals as below, heap/pool sampled through 4200.

| Trial | Total | Median / p95 / p99 / worst | Writes / syncs | Late sim / render ms | Heap / pool bytes |
| --- | ---: | --- | --- | --- | --- |
| 409 A | 4153 | 25.75 / 76.03 / 130.15 / 459.02 | 48 / 45 | 1197 / 500 | 82606480 / 4345582 |
| 409 B | 4183 | 25.14 / 75.19 / 140.54 / 460.39 | 48 / 45 | 1252 / 468 | 82825456 / 4345552 |

All calls timed for two mesh scopes. Across frames 361–4200 submission
averaged 4.879/4.864 ms including immediate passes 3.824/3.816 ms.
Every measured window respected nesting. Both clocks per call cost about
52 µs per frame combined at measured rates, excluding other instrumentation.
Through frame 4200 runs averaged 54.14/53.63 FPS. No general speed claim.
No new pixel comparison. B frame 3266 took 1849911 µs, 1814590 µs in nine
reads. Two slow timer callbacks at 990051/787312 µs. The 1855-byte peak
matches Apache script sizes. Writer overlap does not prove causation.
See build/dev409-ci/pstv/{mesh-and-effects,explosion-trial,m01-repeat-4200}.json.

## Dev408 · M01 concrete footsteps

Reuse the mission bank for seven original Walk on Concrete alternatives.
Keep WWAudio selection, triggers and ordinary fallback. Development build
only. Two PSTV runs prepared 110220 bytes in 66.73/59.61 ms during load.
Through frame 4200 the bank served 5/7 requests. Same 13834-byte stpccw3.wav
read took 17 µs versus 6667 µs on dev407 B. Keep for first-use latency.
No consistent improvement in whole-frame timing. M13 launch 3 prepared all
nine snow choices and served five requests by frame 5160, as in dev406.

Same M01 intervals and units as dev407 below. Late time covers frames 1–120.

| Trial | Total | Median / p95 / p99 / worst | Writes / syncs | Late sim / render ms | Heap / pool bytes |
| --- | ---: | --- | --- | --- | --- |
| 408 A | 4233 | 25.45 / 74.13 / 141.50 / 454.07 | 47 / 44 | 1302 / 473 | 82126224 / 4345576 |
| 408 B | 4123 | 25.31 / 71.88 / 129.78 / 453.38 | 47 / 44 | 1202 / 479 | 82005440 / 4345552 |

No recorded audio starvation through 4200. Same 480 phase markers and
38 X1C/X1H commands. Aircraft choices varied. No new visual acceptance.
A frame 3560 spent 415 ms reading explodemedium3lightdebris.wav. Frame
3561 lasted 543 ms with a sampled sorted draw estimate of 482 ms. Three
DDS uploads occurred in that window only in A among dev407/408 trials.
Do not infer exact frame or cause from window counters. See private
build/dev408-ci/pstv/{concrete-trial,m01-repeat-4200}.json and m01/settled.log.

## Dev407 · M01 phase logging

Keep all 480 phase records. Request accelerated writer sync at the first
simulation marker and final audio marker only. Intermediate records use
the regular one-second writer deadline. A process crash can lose more
recent markers. A game-thread hang still lets the writer drain, as tested
by the host mid-frame stall case. Orderly exit and fatal flush unchanged.

PSTV stationary M01, first 119 simulation start intervals in ms. Writes and
syncs cumulative through frame 120 include loading. Late simulation/render
time covers the first 120 frames. Heap and pool peaks sampled through 4200.

| Trial | Total | Median / p95 / p99 / worst | Writes / syncs | Late sim / render ms | Heap / pool bytes |
| --- | ---: | --- | --- | --- | --- |
| 406 A | 5734 | 26.05 / 138.01 / 482.67 / 662.10 | 86 / 68 | 2394 / 982 | 81873584 / 4345576 |
| 406 B | 4170 | 24.89 / 72.59 / 134.08 / 454.98 | 88 / 71 | 1267 / 457 | 81801600 / 4345552 |
| 407 A | 4078 | 25.38 / 71.20 / 129.71 / 456.28 | 46 / 43 | 1189 / 475 | 81789944 / 4345552 |
| 407 B | 4123 | 24.62 / 73.43 / 130.96 / 457.51 | 47 / 44 | 1261 / 453 | 81982488 / 4345552 |

Adopt for reduced writer traffic. Both runs matched the 18 recorded X1C
commands and no slow opening read overlapped the runtime writer. Two trials
cannot prove a sustained FPS gain. First frame A spent 183 ms in 34 reads
and 306 ms in simulation. Timings overlap. No pixel comparison this cycle.
Private results in build/dev407-ci/pstv/{sync-trial,m01-repeat-4200}.json.

## Dev406 · PSTV recorder activity during asset reads

Test whether recorder flushes coincide with game-thread reads over 33.33 ms.
Buffer one serialized file at a time (32 KiB), skip empty appends and measure
the full flush including formatting. Retain diagnostics, defer any speed claim.
M13 stationary through 5160 frames. Percentiles cover the last 120 frames.
Compare dev403 A/B below. Late simulation/render totals include storage waits.

| Trial | FPS | Late / over 100 ms | Median / p95 / p99 ms | Worst ms | Late sim / render s | Sampled heap / circular pool bytes |
| --- | ---: | ---: | --- | ---: | --- | --- |
| 406 A | 46.79 | 204 / 4 | 22.36 / 28.61 / 30.99 | 346.81 | 3.68 / 5.61 | 50308080 / 4519858 |
| 406 B | 46.90 | 205 / 6 | 21.99 / 28.64 / 30.79 | 341.65 | 3.67 / 5.77 | 52454408 / 4503124 |

M13 retained both engineers and rifle. Desert scene and HUD visible on
PSTV frames 6532 and 7071. M01 matched 480 markers and 18 X1C commands
both times. First 119 intervals 5.734/4.170 s versus 4.245/4.257 s on dev403.
No recorder overlap for 5/2 slow M13 reads or 6/1 slow M01 reads through
frame 4200 of M01. Five M01 A reads overlapped runtime writes, including
an 11064-byte request taking 336353 µs. Correlation alone cannot assign cause.

Private evidence under build/dev406-ci/pstv includes route-4.json,
m01-repeat-4200.json, paired-images.json, mounts.json and flight/.
Use validate_campaign_flight_bundle.py with --candidate A3.5-dev406
and --checkpoint-end 5040 verified from launch 4. The CSV holds 105–5040,
the ring holds 945–5040. No edits to the raw evidence.
Only ux0 reported capacity. imc0 unavailable. Internal flash comparison
still unmeasured. For the same 414744-byte music request dev400 read in
130/453 ms and dev406 served prepared data in 1.49/1.61 ms after about
48 ms preparation. Different builds and read paths preclude a media benchmark.

## Dev404 and dev405 · rejected material reuse experiments

Dev404 cached four material getters per immediate pass. Dev405 read
the cached fields directly and reused color source selections. Both
reset on pass and material changes. Host comparisons passed 192000
colors and 15360 alpha cases each. In 360 ambush frames the versions
avoided roughly 2.0 and 3.7 million getter calls respectively, but the
extra cache checks, storage and counters had no proven net benefit.

PSTV stationary M13 through 5160 frames, same nine shader keys.
Median, p95 and p99 cover the final 120 frames only.

| Trial | FPS | Late / over 100 ms | Median / p95 / p99 ms | Worst ms | Late sim / render s | Sampled heap / circular pool bytes |
| --- | ---: | ---: | --- | ---: | --- | --- |
| 403 A | 46.83 | 200 / 3 | 21.95 / 28.42 / 30.05 | 343.76 | 3.73 / 5.42 | 50118992 / 4507402 |
| 403 B | 46.22 | 200 / 11 | 22.10 / 28.18 / 29.96 | 526.74 | 5.66 / 5.63 | 52267808 / 4507456 |
| 404 A | 46.67 | 213 / 4 | 22.83 / 28.31 / 30.22 | 337.40 | 3.75 / 5.89 | 50305456 / 4501456 |
| 404 B | 45.81 | 203 / 12 | 22.14 / 28.22 / 29.54 | 1103.68 | 6.30 / 5.38 | 52141000 / 4515082 |
| 405 A | 46.84 | 196 / 7 | 21.92 / 29.10 / 30.30 | 339.97 | 4.19 / 5.49 | 50398272 / 4515790 |
| 405 B | 46.53 | 216 / 8 | 22.31 / 29.78 / 30.48 | 718.42 | 4.90 / 5.94 | 52526064 / 4521472 |

Use `python3 -B tools/frame_budget_report.py LOG --launch 2 --session 1 --first-windows 43 --workload-frames 2041 2400`
for M13 repeat logs. Use launch 1 for quiet, 3/4 and frames 361–4200
with 35 windows for M01. Includes windows with zero misses. Ratios
use summed sampled times divided by summed rounded call counts.
Inclusive scope estimates overlap. Camera matches do not fix actor
counts, script time or I/O.

| Build | Ambush missed frames | M13 immediate µs/pass | M01 immediate ms/frame |
| --- | --- | --- | --- |
| 403 | 127 / 132 | 154.21 / 155.92 | 4.43 / 4.39 |
| 404 | 144 / 132 | 166.49 / 157.47 | 4.33 / 4.32 |
| 405 | 125 / 151 | 169.57 / 166.75 | 4.14 / 4.13 |

Reject both changes. Keep the interval profiler. M13 B on dev404 spent
1079 ms reading two animation assets at frame 4587. Dev405 B spent
688 ms reading at 2052. Dev403 and dev404 M01 B both stalled during
thunder04.wav playback setup. Do not attribute these delays to rendering.
All four new M01 runs matched 480 markers and 18 logged X1C commands.
Post-control M13 captures retained the desert, rifle and HUD. Camera
transforms matched with successive block SSIM 0.992/0.976 and 0.953/0.965.
No retail or handheld comparison. Private patches are under
build/dev404-ci and build/dev405-ci as experiment.patch. See each pstv
directory for route-4.json, materials-4.json and paired-images.json.
Dev405 also contains interval-12.json and the dev403 restoration receipts.

## Dev403 · first-person camera and vehicle effects

Fresh development campaign launches request WeaponView's three camera
trees and clips without advancing animation state. Both M13 and M01
host test orders found all three CAMERA bones and matched the requested
wave to the archive byte for byte. A single extra wave up to 64 KiB
survives until the first 120-frame checkpoint after use or frame 3600.
The M01 explosion prototype registers without creating an instance.
Risks are earlier residency and longer loading. Keep in development.

Stationary PSTV M13 through 5160 frames. Median, p95 and p99 cover the
last 120 frames. Both builds loaded the same nine shader keys.

| Trial | FPS | Late / over 100 ms | Median / p95 / p99 ms | Worst ms | Late sim / render s | Sampled heap / circular pool bytes |
| --- | ---: | ---: | --- | ---: | --- | --- |
| 402 A | 46.57 | 210 / 5 | 22.18 / 28.66 / 30.97 | 345.55 | 4.17 / 5.82 | 50101152 / 4520950 |
| 402 B | 46.43 | 217 / 5 | 22.30 / 28.27 / 29.68 | 344.00 | 4.44 / 5.88 | 52208624 / 4500190 |
| 403 A | 46.83 | 200 / 3 | 21.95 / 28.42 / 30.05 | 343.76 | 3.73 / 5.42 | 50118992 / 4507402 |
| 403 B | 46.22 | 200 / 11 | 22.10 / 28.18 / 29.96 | 526.74 | 5.66 / 5.63 | 52267808 / 4507456 |

Camera preparation took 17/27 ms. Both tank sounds were served by 2280.
Rifle interval 3241–3720 worst frames took 141/160 ms vs 346/152 ms.
Control returned at 3469/3439, both engineers appeared and rifle rounds
were 200/100 at 3600. Captures showed desert, rifle and HUD. Matching
camera transforms, block SSIM 0.936/0.931. Frames 2041–2400 missed
127/132 budgets. Sampled mesh submission averaged 9.10/8.59 ms including
5.24/5.02 ms in immediate passes. Combat averaged 9.12/9.89 ms.
M13 B still stalled reading stpmtlr1.wav, dedman4.wav and engineer 023.
Defer any general FPS claim.

PSTV M01 preparation took 12.70/12.70 s vs 12.65/12.65 s. Both runs
registered ag_explosion_1 in 5 ms, served vehicle_explo_air1.wav by
120 and matched 480 phase markers and 18 logged X1C_Intro commands
and returns. First 119 intervals took 4.245/4.257 s vs 5.201/4.350 s.
First 120 median/p95/p99 were 25.46/69.69/124.33 and 25.76/67.83/122.17
ms. Through 4200 frames both missed 43 budgets. B frame 1845 took
668 ms including 633 ms loading thunder04.wav. Across all four runs
no recorded audio starvation or writer drops through measured prefixes.
No handheld, retail, listening or mission completion acceptance.
Private evidence in build/dev403-ci/pstv includes effects-4.json,
ambush-4.json, route-4.json, paired-images.json and m01-repeat-4200.json.

## Dev402 · group routine diagnostic writes

Retain the one-second sync cadence and 16 KiB pressure threshold. In
development builds hold routine lines until that deadline. Explicit M01
phase requests shorten the pending batch to at most 64 ms. Fatal and
exit flushes still bypass batching. An abrupt kill can lose the queued
tail. Save writes are independent. New cumulative and peak sink wall
times measure the writer thread and cannot be added to frame times.

Stationary PSTV M13 through 5160 frames. Median, p95 and p99 describe
the last 120 frames only. Both builds loaded the same nine shader keys.

| Trial | FPS | Late / over 100 ms | Median / p95 / p99 ms | Worst ms | Late sim / render s | Sampled heap / circular pool bytes |
| --- | ---: | ---: | --- | ---: | --- | --- |
| 401 A | 46.40 | 217 / 7 | 22.21 / 28.75 / 29.03 | 605.62 | 4.86 / 5.87 | 50380016 / 4520362 |
| 401 B | 45.75 | 201 / 9 | 22.27 / 28.68 / 29.60 | 1088.93 | 6.33 / 5.70 | 52073568 / 4507768 |
| 402 A | 46.57 | 210 / 5 | 22.18 / 28.66 / 30.97 | 345.55 | 4.17 / 5.82 | 50101152 / 4520950 |
| 402 B | 46.43 | 217 / 5 | 22.30 / 28.27 / 29.68 | 344.00 | 4.44 / 5.88 | 52208624 / 4500190 |

Adopt development batching. From frame 120 to 5160 writes fell from
270/275 to 107/107, syncs from 107/109 to 107/107. Writer time spent
writing was 1.52/1.87 s and syncing 1.91/2.30 s. Sampled queued bytes
peaked at 11487/12720. No drops or writer failures. Full prefix measured
reads took 1.64/1.80 s vs 2.19/4.10 s. Workload varies. Two runs do
not establish causation or a sustained FPS gain. Ambush frames 2041–2400
still missed 138/145 budgets. Frame 3472 in A spent 312 ms reading
F_CA_IDLE.w3d and frame 2244 in B spent 300 ms reading tank_light_start.wav.
Neither peak overlapped tracked background I/O. One starvation by frame
120 in B. Both engineers appeared, control returned at 3453/3440, rifle
rounds 200/100 at 3600. Post-control captures show the rifle, desert and
HUD. Camera transforms matched dev401, block SSIM 0.962/0.932.

PSTV M01 first 119 frame intervals took 5.201/4.350 s vs dev388
4.376/4.238 s. Both launches retained all 480 phase markers and matched
the 18 logged X1C_Intro commands and returns. Frame 68 in A took 575 ms,
including vehicle_explo_air1.wav at 262 ms and ag_explosion_1.w3d at
116 ms. B did not reproduce that peak. Through 4200 frames 46/39 missed
budget, no audio starvation or writer failures. No retail, listening,
handheld or mission completion acceptance. Private evidence under
build/dev402-ci/pstv includes writer-4.json, route-4.json, handoff-4.json,
paired-images.json and m01-repeat-4200.json.

## Dev401 · M13 rifle and music handoff

Fresh campaign sound preparation reads the mounted Level0_pt1_music.mp3
once, subject to the memory floor and a separate 512 KiB cap. The original
EQUIP timer still starts playback. WWAudio and Miles receive detached
files. Both host orders matched the original header and full stream after
cache retirement. Allocation failure retains ordinary archive access.
Risk includes transient copies and extra loading time. Both PSTV launches
read 414744 bytes during loading in 48 ms and released the cache at frame
3480 after two hits.

Stationary M13 through 5160 frames with nine shader keys loaded. Median,
p95 and p99 cover only the last 120 frames. Heap peaks are sampled.

| Trial | FPS | Late / over 100 ms | Median / p95 / p99 ms | Worst ms | Late sim / render s | Heap / circular pool bytes |
| --- | ---: | ---: | --- | ---: | --- | --- |
| 400 A | 46.24 | 208 / 5 | 22.28 / 28.67 / 30.79 | 950.59 | 4.50 / 5.74 | 50194040 / 4505692 |
| 400 B | 45.39 | 187 / 9 | 22.86 / 29.43 / 30.04 | 951.16 | 6.88 / 5.22 | 51941664 / 4500112 |
| 401 A | 46.40 | 217 / 7 | 22.21 / 28.75 / 29.03 | 605.62 | 4.86 / 5.87 | 50380016 / 4520362 |
| 401 B | 45.75 | 201 / 9 | 22.27 / 28.68 / 29.60 | 1088.93 | 6.33 / 5.70 | 52073568 / 4507768 |

Adopt the targeted change. Miles read time fell from 130/453 ms to
1.51/1.57 ms. No comparable pause at the music cue. Frames 3241–3720
still had 15 late frames in each run vs 10/7. Their worst frames took
236 ms at 3396 (dirt emitter) and 787 ms at 3668 (speech). No general
FPS or stability claim. No writer drops, output failures or starvation.
Control returned at 3433/3454 with both engineers and 200/100 rifle
rounds by 3600. Post-control captures show desert, rifle and HUD.
Camera transforms matched dev400, block SSIM 0.951/0.980. Script times
vary. No retail, listening or handheld comparison.

At frame 2005 in B, dedman8.wav took 802 ms and H_A_632A.w3d took
233 ms. Across 18 PSTV launches on dev393–401, 23 of 54 window peak
reads lasting at least 100 ms overlapped diagnostic sync. Longer calls
have more opportunity for overlap. Test writer scheduling independently
before inferring causation. Ambush frames 2041–2400 still spent 4.14/3.54 s
rendering late frames and 1.85/1.66 s in late simulation. These wall times
include waits. Private evidence in build/dev401-ci/pstv includes route-4.json,
handoff-4.json, music-18.json, asset-peaks-18.json, overlap-18.json and
paired-images.json.

## Dev400 · short M13 patrol remarks

Keep the original 160 KiB opening priority and allow the troop bank up to
216 KiB within the 256 KiB shared wave budget. Four additional localized
conversation remarks resolve through TranslateDB and the original sound
definitions. Both host AB and BA orders matched all four files byte for
byte after the prepared cycle. No early playback. Both PSTV runs prepared
17 waves in 137/135 ms against 13 in 102/101 ms. Including prior resident
waves, usage was 254672 of 262144 bytes.

Stationary M13 through frame 5160, nine shader programs already loaded.
Median, p95 and p99 cover the last 120 frames only. All other frame and
memory statistics cover the prefix. A and B are separate dev400 launches.

| Trial | FPS | Late / over 100 ms | Median / p95 / p99 ms | Worst ms | Late sim / render s | Sampled heap / circular pool bytes |
| --- | ---: | ---: | --- | ---: | --- | --- |
| 398 warm | 46.17 | 214 / 5 | 22.57 / 28.46 / 29.88 | 1015.64 | 5.03 / 5.76 | 50061296 / 4504018 |
| 399 | 46.46 | 201 / 6 | 22.05 / 28.61 / 29.78 | 950.72 | 4.75 / 5.39 | 52381112 / 4509238 |
| A | 46.24 | 208 / 5 | 22.28 / 28.67 / 30.79 | 950.59 | 4.50 / 5.74 | 50194040 / 4505692 |
| B | 45.39 | 187 / 9 | 22.86 / 29.43 / 30.04 | 951.16 | 6.88 / 5.22 | 51941664 / 4500112 |

Adopt the targeted read reduction. The engine recorded each of the four
lines playing in both runs. Troop requests served in frames 3841–5160
rose from four to eight. The two recorded window peaks for troop 4 line
060 and troop 2 line 056 took 17/18 µs on A and 15/24 µs on B. Previous
outliers were 987653 and 923136 µs. These are individual observations.
The other two lines have no isolated read timings. No overall FPS gain.
B spent 884 ms reading mx0_engineer2_026.wav. A had one audio starvation
by frame 120, B had none. No output failures or writer drops.

Control returned at 3457/3453. Both engineers appeared, and the rifle had
200/100 rounds at 3600. HUD, desert and rifle visible in post-control
captures. Camera transforms matched dev398, block SSIM 0.992/0.940.
Script times differ. No retail or handheld comparison.

Both runs spent about 920 ms reading on a single frame at rifle handoff.
The largest reads requested 4096 bytes and took 784/459 ms. Sampled
StreamSoundBufferClass::Load_From_File cost 785/460 ms, while the named
W3D load took 5.9/8.6 ms. MissionX0 EQUIP sets Level0_pt1_music.mp3 and
the next Miles sample reported 130/453 ms reading its 414744 bytes.
The header probe lacks file identity. Check this stream before attributing
all handoff reads to it. See build/dev400-ci/pstv/route-4.json, music-16.json,
paired-images.json and 400-quiet.json / 400-repeat.json.

## Dev399 · campaign replay and shader persistence

On dev398 the M13 replay after 7599 frames retained 39 old frames.
The new mission's first frame was reported at index 39 of window 63.
The host replay fixture failed in both thread modes before the fix.
Clear partial timing, gap and I/O totals at session configuration.
Keep shared background activity counters and scope identities. Report
the first shader sample even when the renderer reused all programs.

PSTV dev399 replayed M01 from M13 through the navigator. For the retained
log use `python3 -B tools/frame_budget_report.py LOG --launch 1 --session 1 --first-windows 43`
and select session 2 with 35 windows for M01. Both started with window 0
and 119 gaps. There were 53 and 65 complete windows respectively. Use only
the prefixes below to exclude capture overhead. Quantiles cover the last
120 frames of each prefix.

| Mission / frames | FPS | Late / over 100 ms | Median / p95 / p99 ms | Worst ms | Late sim / render s | Sampled heap / circular pool bytes |
| --- | ---: | --- | --- | ---: | --- | --- |
| M13 / 5160 | 46.46 | 201 / 6 | 22.05 / 28.61 / 29.78 | 950.72 | 4.75 / 5.39 | 52381112 / 4509238 |
| M01 / 4200 | 55.02 | 45 / 5 | 16.57 / 19.89 / 20.57 | 455.80 | 1.99 / 0.96 | 84445216 / 4347460 |

Adopt the measurement fix. No general speedup inferred. The dev398
controlled replay saved seven more program keys on shutdown. Next boot
loaded 2 vertex and 7 fragment programs in 24.344 ms. Dev399 loaded all
nine in 21.383 ms. The first M13 sample recorded zero disk loads. M01
loaded one fragment program in 2.148 ms. Neither sample had rejects.
M13 frame 4017 spent 923 ms reading during Mx0_GDITROOPER2_056.wav.
M01 had one starvation by frame 120, still one at 4200. No output failures
or dropped writer messages at either prefix. The 18 M01 intro commands
returned in the same order as dev397. Beach, HUD and pistol were visible.
Camera transforms matched with block SSIM 0.935/0.940 at different times.
This covers diagnostic replay, with natural progression and retail comparison open.

Private evidence under build/dev398-ci/pstv includes replay/runtime.log and
warm/comparison.json. See build/dev399-ci/pstv/profile-2.json, paired-images.json
and trooper-peaks.json. The latter tracks sound window peaks across 14
prefixes, not all requests. No retail files changed.

## Dev398 · independent shader and texture slots

MeshMatDescClass returns per-pass state for each missing array. Keep
that slot local to the pass even when other slots vary. Procedural draws
retain original lookups. For each constant slot, two passes in the host
fixture queried twice versus at least 440 times with forced arrays. The
production draw loop matched expanded corners and state across seven
combinations, rigid and skinned geometry, immediate and array submissions.

PSTV M13 through 5160. Quantiles cover the final 120 frames, worst and
late totals the prefix. Compare dev397 below.

| Trial | Late / over 100 ms | Median / p95 / p99 ms | Worst ms | Late sim / render s | Sampled heap / circular pool bytes |
| --- | --- | --- | --- | --- | --- |
| A | 213 / 9 | 22.53 / 29.19 / 31.33 | 447.24 | 4.75 / 6.24 | 50421920 / 4513240 |
| B | 183 / 15 | 23.17 / 29.18 / 33.08 | 542.26 | 7.39 / 5.19 | 52028264 / 4515520 |

Keep the lookup reduction in development. Defer performance acceptance.
Frames 2041–2400 averaged 5.75/5.23 ms in sampled immediate passes vs
5.62/5.80 ms on dev397. Estimated time per pass was 170/167 vs 158/174 µs.
The first 120 frames submitted 1063/1008 meshes vs 1004/1004. Script time
and workloads vary. Engine FPS 46.25/45.09 vs 47.14/46.23 and frames over
50 ms 48/59 vs 35/47. Measured reads took 2.21/5.01 s. B frame 2294 spent
478 ms reading during tank fire. No recorded backend errors, skin failures,
writer drops or output starvation. Control returned at 3461/3410, with
both engineers observed and 200/100 rifle rounds at 3600. The two captures
show desert, HUD and rifle with matching camera transforms against dev397.
Block SSIM 0.938/0.943. No time alignment, retail or handheld comparison.

A frame 61 spent 441 ms rendering with zero instrumented engine reads
or seeks. VitaGL separately reported 448.584 ms of program disk time in
the first sample vs 13.417 ms in B. These are counter deltas and may
include loading work. No exact frame attribution. Both runs started with
one vertex and one fragment key. Forced stops before another level load
or renderer shutdown skip the next key persistence opportunity. Compare
against a clean shutdown before tuning prewarm or drawing conclusions
about normal player sessions.

Private evidence under build/dev398-ci/pstv includes summary-4.json,
mesh-8.json, shader-49.json, render.json, paired-images.json and ambush.json.

## Dev397 follow-up · M13 ambush frame budget

Replayed the timing logs from ten PSTV runs on dev393–397, two per build.
Use `python3 -B tools/frame_budget_report.py LOG --launch N --first-windows 43`
with the last launch number (one-based). In windows_by_missed_frames,
find first_frame 2161. Each row now includes lower bounds assuming zero
time for recorded game-thread reads and seeks with other costs held fixed.
Missing either probe leaves the estimate unavailable. Reserve the worst
frame's own operations before accounting for remaining calls. A call
can rescue at most one late frame. Remaining excess divided by the largest
individual frame excess also bounds how many frames must still be late.

| M13 frames 2161–2280 | Missed | Minimum still late | Late sim / render seconds |
| --- | ---: | ---: | ---: |
| Ten runs | 612 | 388 | 9.52 / 18.09 |
| Dev397 A | 51 | 36 | 0.70 / 1.59 |
| Dev397 B | 61 | 44 | 0.80 / 1.75 |

Rendering accounted for 65.5% of late wall time across the ten windows,
including any nested I/O or waits. This does not measure GPU utilization.
Dev397 immediate mesh passes averaged an estimated 6.70/8.94 ms per
frame and combat averaged 9.28/9.36 ms across the whole window. Prioritize
mesh submission and combat alongside storage. Keep the hypotheses separate.
The frame interval matches across runs, but actor counts and effects vary.
Private evidence in build/dev397-ci/pstv/ambush.json includes log digests.
Ten profiler tests passed. This analysis changes no device code.

## Dev397 · M13 rifle handoff and localized voices

MissionX0 grants the rifle after the inventory scan. Resolve its first-person
definition during loading, leaving inventory, random choices and the EQUIP
timer alone. Both desktop AB and BA runs preserved selection and bag size,
loaded two models and eight animations, and resolved both MX0CON002 voices.
The troop bank used 159580 bytes within 160 KiB and the shared level limit.
The development blast bank also admitted the launcher reload sample.
Preparation on PSTV took 8.856/8.864 s against dev396 8.740/8.735 s.

PSTV, stationary M13 through frame 5160. Quantiles cover the last 120
frames only. Worst and late-frame totals cover the whole prefix.

| Trial | Late / over 100 ms | Median / p95 / p99 ms | Worst ms | Late sim / render s | Sampled heap / circular pool bytes |
| --- | --- | --- | --- | --- | --- |
| A | 198 / 5 | 21.92 / 28.15 / 29.02 | 356.38 | 3.70 / 5.39 | 49968576 / 4500316 |
| B | 216 / 9 | 22.78 / 28.36 / 30.10 | 638.41 | 5.18 / 5.91 | 52032208 / 4495276 |

Keep the targeted preparation. In frames 3361–3600, W3D loads fell
from 15/14 to 5/4 and took 63/62 ms against 176/179 ms. Cumulative
time above the 33.33 ms budget fell from 334/349 to 216/230 ms.
Two frames per run still exceeded 100 ms there. Control returned at
3488/3464. Both engineers appeared. The player had no weapon at 3360
and the automatic rifle with 200/100 rounds at 3600. Both runs served
12 troop requests against six before. No recorded output starvation.
The post-HUD captures show the desert, HUD and rifle at 6568/7115.
Camera transforms matched dev396 with block SSIM 0.939/0.965. Script
time varies. No retail comparison or handheld deployment.

Whole-route results were mixed at 47.139/46.234 engine FPS and 35/47
frames over 50 ms against dev396 46.377/46.817 and 36/40. B frame 4093
spent 606 ms reading 21564 bytes for Mx0_GDITROOPER1_057.wav during a
writer sync. Across ten dev393–397 prefixes, 53 of 1373 measured reads
exceeded 33.33 ms. Of those, 39 overlapped writes, eight overlapped
sync and seven had no recorded overlap. Categories can overlap. Longer
reads have more opportunity for overlap. Test writer scheduling separately
before assigning cause. During B frames 2161–2280, 61 frames missed budget,
with median 33.34 and p95 50.02 ms. Rendering and simulation still matter.

For the earlier day-49 comparison below, median initial preparation rose
from 7.682 to 8.712 s while the gameplay clock decreased by 6.016 s.
These phases exclude other startup work. Private evidence under
build/dev397-ci/pstv includes loading.json, overlap.json, summary-4.json,
scope-2.json and paired-images.json.

M01 control run through frame 4200, dev393 versus dev397. Late counts
47 to 45, over 100 ms 7 to 8, worst 687.69 to 476.38 ms. Final 120
median/p95/p99 went from 16.50/19.82/20.25 to 16.54/19.02/20.16 ms.
Late simulation/render totals were 2.87/1.28 versus 2.66/0.92 s. Sampled
heap rose from 83952248 to 83998936 bytes, circular peak stayed 4345552.
The 18 X1C_Intro commands matched in order and all returned. Beach, pistol
and HUD visible. Matching camera transforms with block SSIM 0.940/0.939
at different script times. One run each cannot establish a gain. See
trial-6.json and paired-beach.json in the same directory.

## Dev396 · reuse single materials in immediate mesh passes

MeshMatDescClass::Peek_Material returns Material[pass] when the pass has
no MaterialArray. Fetch that pointer once per nonprocedural pass, including
nulls. Leave vertex colors, UVs, shader runs, invalid index handling and
array-backed material selection unchanged. The host fixture forced the
original array lookup for the same repeated entries. Lookups fell from
over 440 to two for two passes. Expanded corners, color evaluations and
state calls matched on rigid and skinned fixtures under ASan and UBSan.

PSTV M13 with no movement, through frame 5160. Quantiles cover only the
last 120 frames. Both dev395 and dev396 have the same scope probes.

| Trial | Late / over 100 ms | Final median / p95 / p99 ms | Worst ms | Late sim / render s | Sampled heap / circular pool bytes |
| --- | --- | --- | --- | --- | --- |
| A | 194 / 7 | 22.14 / 28.83 / 31.59 | 500.15 | 4.44 / 5.33 | 49872472 / 4512496 |
| B | 215 / 5 | 22.70 / 29.25 / 31.35 | 354.21 | 4.08 / 5.62 | 51840328 / 4502806 |

Immediate mesh estimates at 2161–2280 were 8.11/7.28 ms against dev395
8.12/8.97 ms. Keep the redundant lookup removal. Workload and script times
vary and two trials do not isolate a fixed FPS gain. Both engineers appeared
and control returned at 3453/3493. No output failures or starvation recorded.
A frame 2019 spent 475 ms reading during M00STOC_002IN_NEMG_SND.WAV.
The post-HUD desert, rifle and HUD remained visible at frames 6524/7117.
Camera transforms matched dev395 with block SSIM 0.941/0.964. No retail
or handheld comparison. Evidence in build/dev396-ci/pstv/summary-4.json,
scope-2.json and paired-images.json.

### Same-day comparison across builds

The private day-49.json indexes 49 PSTV M13 logs by digest. Compare the
earliest four builds dev367–370 (four runs) to the latest four dev393–396
(eight runs). All figures below are medians of the same 5160-frame prefix,
except the stationary post-control interval. Engine FPS is the reported
mean per run. The stationary rate uses the real campaign clock delta.

| Measure | Early | Recent |
| --- | ---: | ---: |
| Engine FPS | 43.97 | 46.37 |
| Frames over 33.33 ms | 248.5 | 214 |
| Frames over 50 ms | 84 | 40 |
| Worst frame per run, ms | 1148 | 374 |
| Campaign clock, s | 117.97 | 111.95 |
| Frames 3841–5160 per real second | 41.01 | 42.25 |

The largest improvement is in long frames. Build changes include preloading
and profiling. This excludes startup loading and does not establish a
sustained 30 FPS minimum, active combat play or campaign-wide performance.

## Dev395 · distinguish mesh, deformation and collision work

PSTV, M13 launch with no movement, same 5160-frame prefix as dev394.
Development instrumentation adds eight watched inclusive estimates per
120 frames. Timing is sampled after two calls per scope per frame. Cache
time includes cached deformation. Cast time includes simulation and any
other game-thread callers. Do not sum nested times or treat them as GPU
measurements. These builds measure cost and do not change the simulation.

| Trial | Late / over 100 ms | Final 120 median / p95 / p99 ms | Worst ms | Late sim / render s | Heap / circular pool peak bytes |
| --- | --- | --- | --- | --- | --- |
| A | 227 / 8 | 22.73 / 29.23 / 30.83 | 354.94 | 5.24 / 6.18 | 50233944 / 4520290 |
| B | 225 / 5 | 22.49 / 28.58 / 29.92 | 799.53 | 4.85 / 6.03 | 51806488 / 4507612 |

In frames 2161–2280, immediate mesh passes averaged 8.12/8.97 ms,
scratch deformation 1.11/1.07 ms, the skin cache path 0.042/0.032 ms,
scene ray casts 2.55/3.41 ms and AABox casts 1.36/1.32 ms. At 5041–5160
mesh passes cost 5.18/3.12 ms and AABox casts 0.16/0.16 ms. Prioritize
the immediate mesh loop. Retain the original collision and animation
owners. Late counts increased versus dev394 and probe overhead is not
isolated. Keep these scopes development-only.

A recorded one starvation between checkpoints 1920 and 2040. B recorded
none. B frame 2257 spent 779 ms in a 90200-byte positional read for
rocket_launcher_reload_1.wav. Writer overlap does not establish causation.
Both engineers appeared, control returned at 3440/3466 and the two HUD
captures at 6408/6956 matched dev394 camera transforms. Desert, rifle and
HUD were visible. Cross-build block SSIM 0.933/0.938 is not time-aligned
or retail validation. Evidence in build/dev395-ci/pstv/summary-4.json,
scope-2.json and paired-images.json. Both runs returned all 43 windows.

## Dev394 · M13 archive headers and sustained combat workload

The streamed sound path requests 4096 bytes to determine format and then
closes the member. On an exclusive, unbuffered immutable archive loan above
the 16 KiB image limit, read that prefix positionally. Keep the logical
cursor and synchronize before buffered reads or native handle exposure.
The optimized and sanitizer fixtures cover continuation, rewind, handle
exposure, truncated input and fallbacks. The dev393 slow seek had no file
label, so the hypothesis concerned the call pattern, not a specific file.

PSTV M13 launch, no movement input, first 5160 frames. Frames above
33333 µs are late. Quantiles cover the last 120 frames. Heap is sampled
in use, pool is the reported vitaGL circular peak. Compare the dev393
table below. Captures followed the measured interval.

| Trial | Late / over 100 ms | Final median / p95 / p99 ms | Worst ms | Late sim / render s | Heap / pool bytes |
| --- | --- | --- | --- | --- | --- |
| A | 210 / 6 | 22.07 / 28.51 / 28.99 | 354.08 | 4.00 / 5.66 | 49844840 / 4514176 |
| B | 214 / 9 | 22.30 / 28.03 / 29.95 | 387.61 | 5.03 / 5.73 | 51906184 / 4512406 |

Dev393 pool peaks were 4505716 and 4513948 bytes. Seek counts fell from
65/61 to 47/51. Seek time fell from 122/1044 to 46/96 ms, while read
time rose from 1423/1368 to 1551/2366 ms. Control returned at 3486/3445.
Compare frames 3361–3600 to include both handoffs. Both trials removed
two of 13 seeks, with zero positional fallbacks. Excess time there was
358/380 ms versus 303/1262 ms. Retain for fewer seeks in development.
Defer any overall speed claim. A single 388 ms frame at 2295 still spent
334 ms reading. F_GA_RIFL_RELOD.w3d appeared in both handoff spikes.

Both trials missed 64 budgets in frames 2161–2280. Window p95 was
56.53/48.88 ms. The combat interval averaged 10.52/11.12 ms with
12.7/12.4 awake soldiers and 28.2/26.1 culled AABox queries per frame.
The renderer deformed 343950/358730 vertices per window. Frames 5041–5160
had four awake soldiers, three such queries and 121920 deformed vertices
in each run. Total triangle counts in A were similar across those windows
(701443 versus 700320). Profile deformation and collision execution time
before tuning. These counts alone do not attribute elapsed time to either.

Both engineers appeared. Post-HUD frames 6447/7010 showed the desert,
weapon and HUD at the same camera transforms as dev393. Block SSIM was
0.988/0.937 without script-time alignment. Retail and handheld comparisons
remain open. Private receipts are in build/dev394-ci/pstv/summary-4.json,
handoff-5.json and paired-images.json. The host frame report now joins
combat counters and renderer deltas to exact 120-frame windows, leaving
gaps and counter resets unmeasured.

## Dev393 · soldier idle animation loads and M13 frame costs

Dev392 spent 831 ms loading h_a_a0a0_l42.w3d during M13 and 396 ms on
h_b_a0a0.w3d in M01. Read the original loiter collections from the
soldiers present at startup. Use their authored animation and skeleton
names without choosing an animation, consuming randomness or changing
an actor's state. All 27 entries matched headers in 26 distinct files.
The extra work competes for the existing preparation budget and memory.

PSTV mission launch, no movement input. Compare M13 through 5160 and
M01 through 4200. Frame quantiles cover the final 120 frames only.
Worst and late counts cover the whole prefix. Late means over 33333 µs.
Heap is the highest observed checkpoint, so transient peaks can be higher.

| Mission and build | Late / over 100 ms | Final median / p95 / p99 ms | Worst ms | Late sim / render s | Heap peak bytes |
| --- | --- | --- | --- | --- | --- |
| M01 dev392 | 39 / 8 | 16.66 / 19.73 / 20.46 | 693.13 | 3.52 / 0.79 | 83567344 |
| M01 dev393 | 47 / 7 | 16.50 / 19.82 / 20.25 | 687.69 | 2.87 / 1.28 | 83952248 |
| M13 dev392 | 227 / 12 | 23.19 / 29.59 / 29.97 | 876.94 | 5.54 / 7.17 | 51854632 |
| M13 dev393 A | 214 / 6 | 21.97 / 27.94 / 30.21 | 360.28 | 4.02 / 6.19 | 50204120 |
| M13 dev393 B | 212 / 5 | 21.93 / 27.66 / 28.70 | 965.50 | 4.87 / 5.69 | 52105200 |

M13 prepared 131 clips in 909/929 ms versus 112 in 741 ms. Keep the
bounded preparation for the targeted first uses. None of the 26 exact
names appeared as logged W3D peaks on dev393, versus four in M13 and
three in M01 on dev392. Peaks cannot establish zero runtime loads.
L32 is outside that set and took 225 ms on frame 3469. The overall
worst frame regressed on M13 B and M01 had more late frames.

On M13 frames 1441–2880, 169/173 frames were late. Late rendering took
4.97/4.90 s and simulation 2.54/2.55 s. On frames 2041–2280 the two
runs averaged 34.53/33.23 ms. Dynamic objects averaged 11.69/10.99 ms,
the immediate mesh pass 7.54/7.10 ms at 43.0/40.8 calls per frame, and
CombatManager Think 9.68/9.86 ms. On frames 3841–5160 the latter two
scopes averaged 5.13/5.08 ms at 11.3/11.2 calls and 4.53/4.63 ms
respectively. These are sampled inclusive CPU scopes in different scenes.
Do not add them or infer GPU duration. Separate mesh state and vertex work
and combat update costs at the same camera before changing either path.

M13 B frame 3477 spent 757 ms in two seeks and 173 ms in reads. Stream
buffer loading occupied 765 ms inclusive. No seek filename is established.
The host frame report now retains seek and scope data beside read costs.
Both engineers appeared, control returned at 3448/3466 and the snapshots
at 5160 counted 16 soldiers and 14 vehicles. Desert, rifle and HUD are
visible. Matched camera pairs scored 0.934 and 0.932 block SSIM. These
are cross-build comparisons with different script times, without a retail
reference. Private evidence is in build/dev393-ci/pstv including
seek-report-7.json, exact-7.json, stages-7.json and profile-15.json.

M01 prepared 138 clips in 1001 ms versus 112 in 768 ms. All 18
X1C_Intro commands returned in the same order. The beach, pistol, radar
and health indicators are visible. The two camera-matched beach pairs
scored 0.955 and 0.961 block SSIM. Frame 80 still took 688 ms, including
657 ms in four reads. EXPLOSION_2.w3d and healer1.wav peaked together.
Read time overlaps the engine stages. The writer was active during the
peak read, which alone cannot establish contention. Frame 3410 still
took 408 ms with orca_loop.wav. Investigate asset handoff before
treating the entire 415 ms render stage on frame 80 as drawing work.

## Dev391 · airborne soldiers in M13

Dev389 repeat frame 3618 spent 747 ms in H_A_D3J0.w3d. HumanStateClass
uses J0 for a vertical airborne state, including initial spawn. Use the
same existing hold-style expansion as the other leg states. Nine more
variants fit the existing 160-attempt and 2.5 s budget in both trials.
Animation selection, transition time and physics remain engine-owned.

| PSTV through frame 5160 | Late / over 100 ms | Last 120 median / p95 / p99 ms | Worst ms | Late sim / render s | Heap peak bytes |
| --- | --- | --- | --- | --- | --- |
| Dev390 | 232 / 12 | 23.70 / 29.45 / 30.92 | 736.73 | 6.45 / 6.25 | 49571672 |
| Dev391 A | 222 / 4 | 23.28 / 29.61 / 30.72 | 355.17 | 4.30 / 5.98 | 49688768 |
| Dev391 B | 247 / 8 | 23.55 / 29.46 / 30.62 | 558.38 | 5.34 / 6.56 | 49885744 |

First-frame W3D work fell from 67.0 to 32.1/32.4 ms. Animation preparation
increased from 712 to 746/742 ms. Keep the shift into loading for the
observed first-use hitch. Overall late counts varied. All three runs
reported zero starvation through 5160. Both dev391 runs reached 16 soldiers
and 14 vehicles after the cinematic. No dev391 visual acceptance. Local
receipts in build/dev391-ci/pstv/compare-4.json. Dev391 B spent 517 ms in
h_a_a0a0_l70.w3d at frame 1254. Do not call Pick_Animation to prewarm
loiter entries because doing so would advance the original random stream.

## Dev389 · vertex remap lifetime on PSTV

During M13 frames 1441–2880, dev388 cleared 3.41 and 3.21 million
vertex entries through a second source array. Dev389 stores a generation
alongside each 16-bit slot, clearing capacity at tag reuse. The desktop
fixture compares submitted corner streams and tests wrap after a smaller
mesh, duplicate sources and maximum slot. The host report ranks windows
by missed frames, alongside exact late stage totals, sampled actor counts,
last observed player control and inclusive estimates. Never sum those
estimates or treat a presentation counter as a game frame number.

| M13 through 5160 | Late / over 100 ms | Last 120 median / p95 / p99 ms | Worst ms | Late sim / render s | Heap peak bytes |
| --- | --- | --- | --- | --- | --- |
| Dev389 A | 212 / 4 | 22.17 / 28.25 / 29.13 | 391.65 | 4.18 / 5.68 | 49630864 |
| Dev389 B | 209 / 6 | 22.35 / 25.68 / 29.84 | 799.88 | 4.84 / 5.74 | 51607144 |

In frames 1441–2880 alone, 170/162 missed budget versus 174/166 on
dev388. Render time in those late frames was 4.81/4.75 s versus
4.99/4.84 s. The workload varied. Retain for the measured reduction
from 48084 to 44700 scratch bytes and removal of the per-vertex clear.
No sustained FPS claim. Both engineers appeared, control returned and
the HUD and canyon remained visible. Post-HUD pairs at equal camera
positions measured 0.934/0.933 block SSIM against dev388. Neither
orientation nor animation time was verified. Both builds ran on PSTV.
Local evidence under build/dev389-ci/pstv, including renderer-4.json,
compare-4.json and paired-images.json. H_A_D3J0.w3d took 747 ms at
frame 3618 of the repeat. The sampled inclusive animation scope
overestimated duration, so the measured W3D load is used here.

## Dev388 · authored model names and aircraft on PSTV

The cinematic scan had passed raw authoring paths to Create_Render_Obj.
Both mission logs showed zero successful preparations. Resolve names
through the same original filename helper as the tutorial and deduplicate
the resulting prototypes. Keep the 24 MiB floor and release each instance.
The M01 scan also passes the actual three flyover presets to the bounded
vehicle wave reader. M03 retains placed vehicles. No script or spawn edits.

| No input, last 120 median/p95/p99 and full prefix worst in ms | Late / over 100 ms | Median / p95 / p99 / worst | Late sim/render s | Sampled heap peak bytes |
| --- | --- | --- | --- | --- |
| M13 dev387 A | 232 / 11 | 22.41 / 28.59 / 29.68 / 424.91 | 5.39 / 6.46 | 49397024 |
| M13 dev387 B | 233 / 9 | 22.94 / 29.25 / 30.18 / 451.12 | 5.25 / 6.32 | 49426992 |
| M13 dev388 A | 213 / 5 | 22.48 / 28.83 / 30.29 / 385.07 | 4.06 / 5.82 | 49475848 |
| M13 dev388 B | 223 / 6 | 23.10 / 29.01 / 30.23 / 634.38 | 4.77 / 6.06 | 51827640 |
| M01 dev387 A | 42 / 5 | 16.48 / 18.94 / 20.10 / 556.23 | 2.17 / 0.83 | 80876096 |
| M01 dev387 B | 44 / 7 | 16.47 / 19.24 / 20.21 / 1226.30 | 4.61 / 0.91 | 81331952 |
| M01 dev388 A | 45 / 8 | 16.22 / 19.68 / 20.09 / 650.58 | 3.38 / 0.88 | 81231248 |
| M01 dev388 B | 40 / 5 | 16.49 / 19.49 / 19.72 / 524.11 | 2.39 / 0.80 | 83348192 |

M13 prepared 37 models in 1.22–1.23 s versus 0.80 s before. Both engineers
were in the nearby list at 3360. No late frames in window 26 on either
launch. Control returned by 3484, with 16 soldiers and 14 vehicles at 5160.
One repeat starvation. Keep the name fix for the spawn stalls. Rendering
still dominates late frame time during the earlier battle. M01 prepared 28
models and two waves totaling 172754 bytes. All 18 observed X1C_Intro
commands matched and returned. The 4200-frame prefix showed no starvation.
An animation load coincided with a 376 ms frame. No overall M01 FPS claim.

PSTV images after the timed prefixes show canyon/rifle and beach/pistol with
HUD. Capture metadata lacked camera orientation. No retail comparison.
Private inputs and receipts under build/dev388-ci/pstv, compare-8.json and
intro-signatures.json. Host M01 and M03 save/reload each ran two isolated
cycles. M03 used three of four wave images each time. Host decal mesh
rendering reported unsupported. The host tests establish no visual parity.

## Dev387 · separating read stalls from model loading

Run `python3 tools/frame_budget_report.py LOG --launch N --first-windows 43`
for M13 or use 35 windows for M01. The new `late_window_worst_frames`
section ranks one late frame per 120-frame window. Subtracting only the
measured game-thread reads from each frame gives a hypothetical residual
with all other work held fixed. Missing timings remain unknown. W3D and
sound scopes can include those reads and must never be added to them.

Across two dev387 PSTV M01 launches, 13 of 21 late window maxima would
fit 33.333 ms under this assumption, including the 1.226 s helicopter
frame. M13 had 17 of 45 with read measurements and four unknowns.
M13 frames 3132 and 3135 took 229.397 and 219.829 ms. Both spent over
200 ms in seven W3D loads with C_GDI_EN_L0.w3d the largest member.
Even eliminating all 16 measured reads in each frame leaves 122.065
and 115.531 ms over budget. Trace model creation and preparation at
this event before tuning storage alone. No causal claim about writer
overlap. The local 12-log comparison with input hashes is in
`build/dev387-ci/pstv/spikes.json`.

## Dev386 and dev387 · M01 opening sequence on PSTV

The dev197 hang locator forced the game thread to wait for the log writer
and sync the file every frame for the first 120 M01 frames. Dev386 queues
the same phase records and requests sync from the independent writer.
Explicit fatal and shutdown flushes still block. Failed writer startup
retains the blocking path. Development builds also group writes for up
to 64 ms, bounded by the sync deadline and 16 KiB pressure threshold.
An abrupt process kill can lose the unsynced tail. A hung simulation
leaves the writer running. The host fixture exercises a blocked sink,
producer silence, ordered delivery, sync completion and fatal flush.

Dev387 reads the initial track name from WWAudio after AudioSaveLoad.
The development preload still applies only to fresh campaign launches with
sound preparation enabled and memory above the floor. Normal stream
requests own playback. M01 consumed 2,801,156 bytes in each launch,
moving 296 ms of reading into loading. Both runs showed
01-command&conquer.mp3 at frame 120. The first frame fell from
846–848 ms to 556–563 ms. Do not count this shift as saved time.

| M01 no input, first 120 frames | 385 | 385 repeat | 386 | 386 repeat | 387 | 387 repeat |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Active time, s | 9.108 | 8.468 | 4.608 | 5.363 | 4.351 | 4.445 |
| Median, ms | 42.854 | 44.271 | 25.009 | 25.464 | 25.780 | 25.322 |
| p95, ms | 131.637 | 124.335 | 75.670 | 87.528 | 72.471 | 72.407 |
| p99, ms | 914.649 | 215.252 | 132.800 | 267.076 | 124.768 | 134.330 |
| Worst, ms | 1008.552 | 1204.538 | 847.504 | 845.826 | 556.232 | 563.380 |
| Over 33.333 / 100 ms | 120 / 11 | 119 / 12 | 20 / 4 | 20 / 4 | 21 / 3 | 23 / 3 |
| Late simulation / render, s | 6.697 / 2.411 | 6.063 / 2.372 | 1.393 / 0.764 | 2.058 / 0.767 | 1.364 / 0.473 | 1.493 / 0.515 |
| Sampled heap high through 2880, bytes | 80551104 | 80331240 | 80465288 | 82281104 | 80199352 | 80599216 |
| Circular peak through 2880, bytes | 4345552 | 4345552 | 4345552 | 4345552 | 4345552 | 4347058 |
| Late frames through 4200 | 132 | 134 | 39 | 40 | 42 | 44 |
| Preparation + active + gaps through 4200, s lower bound | 94.018 | 94.467 | 90.330 | 91.154 | 90.625 | 92.798 |

All six runs retained 480 ordered phase markers and matching signatures
for the 18 logged X1C_Intro commands, each with a return. Frame counts
do not align script time exactly. No dropped lines or writer failures
were reported on the instrumented runs. Dev386 frames 5365 and 6066
were captured after the comparison. The first shows beach, pistol and
HUD. No retail visual or listening comparison. Adopt asynchronous M01
requests. Keep the general batching and opening music trials development-only.

One output starvation was recorded by frame 2280 of dev387 launch one.
The repeat's frame 3261 took 1226 ms including 1204 ms in three reads.
The longest read, heli_chinook_start.wav, overlapped a writer sync.
No causal attribution. Investigate vehicle sound preparation in that
interval. Compare all six runs in build/dev387-ci/pstv/m01-4200.json.
The two paired m01-comparison.json and intro-signatures.json files
are under build/dev386-ci/pstv and build/dev387-ci/pstv. Raw logs and
captures stay local. No mission completion or handheld acceptance.

| M13 control, 5160 frames | 386 | 386 repeat | 387 | 387 repeat |
| --- | ---: | ---: | ---: | ---: |
| Late frames / over 100 ms | 236 / 12 | 220 / 7 | 232 / 11 | 233 / 9 |
| Last 120 median / p95 / p99, ms | 23.105 / 29.364 / 29.716 | 22.696 / 29.209 / 31.681 | 22.412 / 28.588 / 29.675 | 22.939 / 29.249 / 30.183 |
| Worst, ms | 979.153 | 538.459 | 424.906 | 451.121 |
| Late simulation / render, s | 7.145 / 6.244 | 5.108 / 5.947 | 5.388 / 6.459 | 5.246 / 6.319 |
| Sampled heap high, bytes | 49569784 | 49286976 | 49397024 | 49426992 |
| Circular peak, bytes | 4493194 | 4506340 | 4509244 | 4508992 |
| Starved output buffers | 1 | 0 | 0 | 0 |

Dev385 had 219 and 221 late M13 frames. No consistent M13 improvement
from batching. All four runs matched player position, 16 soldiers and
14 vehicles. Dev387 consumed the WWAudio-selected opening stream in both
M13 trials. See build/dev387-ci/pstv/comparison.json and timings.json.

## Dev384 and dev385 · M13 opening music and archive seeks

Dev384 profiles game-thread WWLib raw seek intervals, including ftell.
The archive loan keeps size-query and rewind seeks logical until needed.
For fresh M13 development launches with sound preload, read the measured
11-ambient beach.mp3 member once via Miles callbacks during preparation.
Transfer the 2,860,641 bytes on the matching request only. No playback or
decoder is started early. Release unused bytes after frame one, on callback
change, reload or shutdown. Both dev384 launches consumed the image and
recorded both original stream opens. The handoff took 12–13 us after
284 ms extra preparation. Dev383 frame one was 735–738 ms. This shifts
storage work into loading. It does not eliminate the work.

Dev384 launch one recorded a 710 ms seek at frame 1960. Dev385 replaces
the first partial refill of an exclusive immutable loan of at most 16 KiB
with a full positional read on development builds. Reads on incomplete
images fall back to WWLib. Handle exposure synchronizes the native cursor.
The host fixture covers seek/rewind, EOF, short backing files, independent
readers and native handle access. Additional transient allocation is bounded
per open member. Both physical trials recorded zero positional fallbacks.

| PSTV M13 no input, frames 1–5160 | 384 | 384 repeat | 385 | 385 repeat |
| --- | ---: | ---: | ---: | ---: |
| Preparation including model and music, s | 8.515 | 9.482 | 8.601 | 8.449 |
| Preparation + active + gaps lower bound, s | 122.610 | 123.700 | 122.494 | 124.273 |
| First frame, ms | 448.301 | 453.793 | 454.072 | 462.681 |
| Control frame | 3403 | 3410 | 3434 | 3402 |
| Raw seeks / positional reads | 411 / 65 | 400 / 62 | 180 / 147 | 190 / 142 |
| Seek / read wall time, s | 1.874 / 2.543 | 1.057 / 2.545 | 0.305 / 2.523 | 0.952 / 3.812 |
| Frames over 33.333 / 50 / 100 ms | 233 / 52 / 15 | 226 / 51 / 14 | 219 / 54 / 9 | 221 / 57 / 12 |
| Last 120 median / p95 / p99, ms | 22.688 / 29.047 / 30.289 | 23.091 / 28.714 / 30.454 | 23.300 / 29.112 / 30.283 | 22.723 / 28.927 / 30.376 |
| Worst, ms | 784.778 | 494.072 | 454.072 | 747.655 |
| Excess, s | 5.653 | 4.737 | 4.075 | 6.030 |
| Late simulation / rendering, s | 6.634 / 6.785 | 5.653 / 6.617 | 5.470 / 5.904 | 7.163 / 6.234 |
| Sampled heap peak, bytes | 49488032 | 49472352 | 49480872 | 51412112 |
| vitaGL circular peak, bytes | 4508554 | 4510210 | 4514212 | 4513720 |
| Starved output buffers | 0 | 1 | 0 | 2 |

Keep both trials development-only. Seek counts fell but combined time
and starvation varied. The dev385 repeat's frame 1983 spent 426.7 ms in
reads and 247.4 ms in seeks. The 105,628-byte read overlapped log write
and sync activity. Investigate writer contention using a controlled
comparison that preserves fatal flushes. Correlation alone is insufficient.
All four trials matched position, 16 soldiers and 14 vehicles at 5160.
The sampled intro and Level0 music names match. No listening test.
PSTV post-HUD captures 6646 and 7180 followed the measured prefix.
The first shows the canyon, weapon, reticle, radar and status HUD.
No retail visual comparison. Logs and APNG are private under
build/dev385-ci/pstv/repeat. See comparison.json and timings.json
in the parent directory and baseline logs under build/dev384-ci/pstv.

## Dev382 and dev383 · Game-thread storage waits and M13 sounds

Dev382 times WWLib fread and the rooted positional read path during gameplay.
The four mask bits track other reads through those paths (1), Miles stream
file callbacks (2), runtime log writes (4) and writer sync calls (8).
Overlaps include jobs active at entry and those starting during the sample.
The stream callback may enclose the game thread's own read. Counts can
overlap and do not identify the cause of a wait. Other device traffic,
seeks, opens and scheduling delays are not isolated. At frame 4855 a
9,834-byte ricoflsh3.wav read took 556,284 us with mask zero.

Dev383 adds the read total for the worst frame in each 120-frame window.
In launch one frame 4277 took 742 ms, including 448 ms in six reads.
The window peak read occurred at frame 4280. The older peak alone
cannot establish read time on another frame, including dev382 frame 2038.

The M13 development trial prepares rocket_launcher_fire.wav and reads
the flesh, sand and snow sound choices from original definitions without
calling Twiddle. The existing sound preparation option and memory floor
apply. Both runs prepared 7 impact and 9 snow choices, adding 485,060
bytes of payload. Preparation took 163 and 164 ms including the rocket
and impact work. The two affected banks served 11 and 9 requests in total,
including the existing explosion. Failed preparation falls back to WWAudio.

| PSTV M13 no input, frames 1–5160 | 382 | 382 repeat | 383 | 383 repeat |
| --- | ---: | ---: | ---: | ---: |
| Preparation, s excluding separate opening model | 7.972 | 7.889 | 8.089 | 8.122 |
| Preparation + opening + active + gaps lower bound, s | 124.019 | 121.402 | 123.673 | 122.456 |
| Control frame | 3404 | 3434 | 3405 | 3383 |
| Frames over 33.333 / 50 / 100 ms | 232 / 61 / 16 | 223 / 52 / 8 | 233 / 60 / 19 | 243 / 55 / 8 |
| Last 120 median / p95 / p99, ms | 22.740 / 28.840 / 30.199 | 23.327 / 29.341 / 30.234 | 22.592 / 28.701 / 30.281 | 22.968 / 29.344 / 30.775 |
| Worst, ms | 1129.155 | 746.417 | 742.000 | 737.922 |
| Excess, s | 6.933 | 4.624 | 6.706 | 4.561 |
| Late simulation / rendering, s | 8.055 / 6.611 | 5.966 / 6.091 | 7.914 / 6.558 | 5.660 / 7.001 |
| Late resident sound / named models, s | 2.446 / 2.460 | 0.954 / 1.856 | 1.992 / 2.218 | 0.770 / 1.535 |
| Reads over 33.333 ms / without tracked overlap | 19 / 10 | 5 / 2 | 21 / 10 | 6 / 3 |
| Sampled heap peak, bytes | 48872968 | 49169552 | 49333016 | 49135208 |
| vitaGL circular peak, bytes | 4503172 | 4516852 | 4484458 | 4503214 |

Defer public adoption. No consistent overall gain. Matched player position,
16 soldiers, 14 vehicles and zero recorded output failures or starvation
at frame 5160. No visual or audible acceptance. Instrument seek latency
next and inspect the recurring 2,860,641-byte music read on frame one.
See build/dev383-ci/pstv/{comparison,timings}.json and the quiet and repeat
logs in both candidate directories. Select the final launch in each log
with tools/frame_budget_report.py and --first-windows 43.

## Dev380 and dev381 · M13 first-frame archive reads

Dev380 records up to 64 failed outer WW3D requests per 120 frames, with
omission counts. D and P distinguish direct and parent paths. F means
available but unsuccessful, M means unavailable. The peak sound and model
requests include thread releases, preemptions and raw SDK runClocks deltas.
These counters can exceed the wall microseconds numerically. Do not subtract
them from wall time or interpret them as measured storage latency.

Dev380 found 17 available C_NOD_SNIPER_L1.w3d requests returning false,
each followed by an unavailable parent lookup. NULL and P_HEALTHLG made
the remaining seven pairs. Duplicate prototypes can return false, but
the exact reason is unresolved. Dev381 tests avoiding repeated storage
access while preserving all parsing and lookup results. Fresh M13 with
development geometry preparation retains 48,656 bytes from the mounted
factory for one frame. Each hit allocates a separate cursor and copy.
Allocation failure falls through to the original factory.

| PSTV standalone M13, no input, frames 1–5160 | 380 | 380 repeat | 381 | 381 repeat |
| --- | ---: | ---: | ---: | ---: |
| Extra preparation, ms | 0 | 0 | 8.267 | 8.290 |
| Sniper probes including parent, ms | 161.924 | 162.134 | 30.047 | 30.897 |
| Frame one, ms | 864.789 | 881.170 | 732.904 | 745.253 |
| Player control frame | 3401 | 3399 | 3410 | 3424 |
| Over 33.333 / 50 / 100 ms | 236 / 62 / 11 | 223 / 59 / 11 | 225 / 58 / 12 | 217 / 61 / 13 |
| Last 120 median / p95 / p99, ms | 23.121 / 29.578 / 30.665 | 23.280 / 29.650 / 30.875 | 23.065 / 28.812 / 31.483 | 23.222 / 29.333 / 30.988 |
| Worst frame, ms | 1230.123 | 881.170 | 2226.286 | 942.654 |
| Late simulation / render, s | 6.422 / 7.180 | 6.537 / 6.298 | 9.367 / 6.342 | 5.770 / 7.147 |
| Late named model / resident sound, s | 2.185 / 1.022 | 1.683 / 1.756 | 4.695 / 1.513 | 1.344 / 1.275 |
| Total excess, s | 5.736 | 5.402 | 8.210 | 5.685 |
| Preparation + active + gaps lower bound, s | 123.468 | 123.348 | 125.839 | 123.397 |
| Sampled heap high, bytes | 48871536 | 48846240 | 49046360 | 49047160 |
| vitaGL circular peak, bytes | 4503142 | 4499080 | 4484116 | 4508974 |

Both trials served 17 reads and released the cache after frame one.
All four traces agree on failed request order, player location, 16
soldiers and 14 vehicles at frame 5160. No new visual comparison.
Keep as a development trial only. The specific gain is reproducible,
but the full sample shows no consistent speedup. Dev381 frame 3415
contained 11 outer calls costing 2.125 s. Instrument concurrent file
reads and writer sync intervals before attributing these spikes to media.
Raw logs, comparison.json and timings.json live under build/dev381-ci/pstv
with baseline logs under build/dev380-ci/pstv. Select launches 1 and 2
of each repeat/runtime.log with tools/frame_budget_report.py --first-windows 43.

## Dev379 · M13 explosion and weapon preparation

Fresh M13 development launches with geometry preparation enabled now ask
the original WW3D manager to register four previously late prototypes
if absent. No emitter instance is created. The sound preparation option
also retains the original intro_explode_short.wav through the mounted
factory. Risks include earlier residency and longer loading. Both runs
registered all four prototypes in 57–58 ms and loaded 124,398 sound bytes
in 25–26 ms. Each recorded one hit for that sound by frame 5160.

| PSTV M13 through frame 5160 | dev378 | dev378 repeat | dev379 | dev379 repeat |
| --- | ---: | ---: | ---: | ---: |
| Preparation, s | 8.890 | 7.822 | 8.006 | 8.024 |
| Preparation + active + gaps, s (lower bound) | 123.878 | 123.633 | 123.045 | 123.539 |
| Control frame | 3435 | 3409 | 3409 | 3401 |
| Over 33.333 / 50 / 100 ms | 229 / 58 / 10 | 220 / 53 / 13 | 222 / 55 / 12 | 229 / 62 / 14 |
| Excess, s | 6.342 | 6.927 | 5.607 | 6.443 |
| Last 120 median / p95 / p99, ms | 22.728 / 28.886 / 29.836 | 22.536 / 28.317 / 31.033 | 22.582 / 28.648 / 29.627 | 22.771 / 29.374 / 32.014 |
| Worst, ms | 1004.278 | 893.901 | 863.945 | 858.224 |
| Late simulation / render, s | 7.598 / 6.377 | 8.019 / 6.241 | 6.777 / 6.230 | 7.508 / 6.567 |
| Late named W3D calls, s | 2.359 | 3.766 | 1.715 | 1.499 |
| Late resident sound calls, s | 2.035 | 1.191 | 1.968 | 2.352 |
| Sampled heap peak, bytes | 49080624 | 48797008 | 48738392 | 51108592 |
| vitaGL circular peak, bytes | 4504024 | 4510252 | 4502836 | 4487884 |

Same idle position, 16 soldiers and 14 vehicles. No input or transfers
in the timed prefixes. The repeat had SELECT capture enabled. Event
order and asset selection varied. Keep the trial development-only.
Mean late W3D time fell 47.5%, but the combined count above 33.333 ms
was 449 then 451. The worst dev379 frames were both frame one.
All four runs had 48 failed named requests in the opening window.
Identify the names and fallback outcomes before treating these as missing.

The first dev379 run loaded w_pist_b.w3d for 335.893 ms at control+1.
SoldierGameObj::Update_Back_Gun uses Get_Next_Weapon and Get_Back_Model_Name.
Warm_Campaign_Weapon_Views prepares only the first-person model. Check the
actual owner and inventory at transition before changing it. Wall time for
rifle_reload.wav reached 572.993 ms, and ricosand1.wav reached 770.455 ms
on repeat. The latter run first logged one silent mixer write at 2160.
Separate time waiting for storage from time descheduled before expanding
the cache. No listening check.

Local build/dev379-ci/pstv holds comparison.json, timings.json and the
quiet and repeat logs. repeat/series/manifest.json binds two 960×544
post-HUD frames (6608 and 7134) to source 333ccf8. Both show canyon
terrain, rifle, reticle, radar, health and ammo. The lossless APNG omits
525 intervening frames and audio. It does not verify the earlier blast
or retail equivalence. No changes to handheld storage.

## Dev377–378 · surface sounds and named W3D calls

Development M13 and M01 only. Read up to 20 original RIFF members from
the four measured groups, under 320 KiB and the existing memory floor.
Stop starting new loads after 500 ms. Never call Twiddle during preparation.
Independent WWLib RAMFile readers own their copies. Clear cached originals
on level change. This trades memory and loading time for fewer synchronous
archive accesses. In dev377 the W3D hook was compiled out of assetmgr.cpp,
so only dev378 has named telemetry. Verified the dev378 compile definition,
linked functions and PSTV lines.

| PSTV M13, 5,160 frames | dev376 | dev376 repeat | dev377 | dev378 |
| --- | ---: | ---: | ---: | ---: |
| Preparation, s | 8.489 | 7.739 | 7.889 | 8.890 |
| Preparation + active + gaps, s (lower bound) | 126.881 | 123.755 | 122.767 | 123.878 |
| Over 33.333 / 50 / 100 ms | 239 / 65 / 15 | 239 / 56 / 11 | 243 / 57 / 10 | 229 / 58 / 10 |
| Excess, s | 8.214 | 6.051 | 5.343 | 6.342 |
| Last 120 median / p95 / p99, ms | 22.909 / 29.038 / 30.795 | 23.044 / 29.372 / 30.318 | 22.488 / 29.154 / 30.958 | 22.728 / 28.886 / 29.836 |
| Worst frame, ms | 2000.712 | 847.603 | 865.555 | 1004.278 |
| Late simulation / render, s | 9.317 / 6.863 | 6.278 / 7.739 | 6.701 / 6.742 | 7.598 / 6.377 |
| Late resident sound time, s | 1.907 | 1.213 | 1.343 | 2.035 |
| Sampled heap peak, bytes | 48553904 | 48357720 | 48618728 | 49080624 |

The two new 165-second quiet launches matched position and actor counts.
19 variants (312,834 bytes) took 151 and 152 ms to prepare. Six and seven
requests hit respectively. stpdrtr2.wav took 71 µs on dev377 versus 6,730
on dev376 repeat. The dev377 mixer counted one silent write by frame 120,
none further through 5160. Dev378 had zero. No listening or visual check.
Defer adoption until repeats establish a consistent end-to-end gain.

Dev378 recorded 143 outer named requests, including 48 unsuccessful
calls in window zero. Fallback success for each is unknown. At frame
3453 the largest of 12 calls was f_gm_rifl.w3d. At 3580 two calls
took 932.008 ms of 996.684 ms, including E_FIERY_EX10MTR.w3d at
609.408 ms. At 3606 ag_0_rockexp01.w3d took 304.258 ms and
intro_explode_short.wav took 661.290 ms in a 1004.278 ms frame.
Source data under build/dev378-ci/pstv/comparison.json. The previous
two-second handoff cannot be attributed to a particular member retroactively.

## Dev376 · positional reads on PSTV

Only the development campaign stream reuse path is eligible. On an
exclusive unbuffered loan, defer the initial seek and use VitaSDK
pread for a whole biased member at offset zero. Its libc wrapper maps
the descriptor to sceIoPread. Partial reads, failed or short transfers,
native handle exposure and explicit seeks synchronize the WWLib cursor.
Host checks include byte agreement, unchanged native offset, EOF, relative
seek and short transfer retry. The risk is moving latency into reads.

Three separate 165-second standalone M13 launches, no input, screenshots
or live transfers. Frame 5160 matched position, 16 soldiers and 14 vehicles.
Events and storage delays varied. No fixed RNG or visual comparison.

| First 43 windows | dev375 | dev376 | dev376 repeat |
| --- | ---: | ---: | ---: |
| Control frame | 3405 | 3396 | 3386 |
| Over 33.333 / 50 / 100 ms | 234 / 76 / 20 | 239 / 65 / 15 | 239 / 56 / 11 |
| Excess, s | 7.545 | 8.214 | 6.051 |
| Last 120 median / p95 / p99, ms | 23.109 / 29.333 / 30.616 | 22.909 / 29.038 / 30.795 | 23.044 / 29.372 / 30.318 |
| Worst, ms | 857.739 | 2000.712 | 847.603 |
| Late simulation / render, s | 8.289 / 7.055 | 9.317 / 6.863 | 6.278 / 7.739 |
| Resident loads / failures | 90 / 0 | 82 / 0 | 76 / 0 |
| Late resident sound time, s | 3.806 | 1.907 | 1.213 |
| Late open / read, ms | 2715.863 / 1085.881 | 0.833 / 1897.690 | 0.654 / 1200.780 |
| Sampled heap peak, bytes | 48770480 | 48553904 | 48357720 |
| PCM peak, bytes | 4745188 | 4763112 | 4741022 |

Dev376 performed 76 and 70 positional reads with no retries. Zero silent
mixer writes or observed vitaGL pool overruns. Immediate / circular
peaks were 69,660 / 4,514,248 and 66,852 / 4,520,074 bytes. No audible
assessment. Late resident load cost also varied from 1.103 to 2.086 s on
dev374. Defer production adoption. No consistent end-to-end speedup.

Frames 3397 and 3387 immediately followed control and took 2000.712
and 674.354 ms. Simulation accounted for 1984.393 and 657.374 ms.
Post Think and WW3DAssetManager::Load_3D_Assets ranked highly both times.
These inclusive estimates do not establish a file identity. Measure the
peak in-frame W3D load by member, duration and frame before preloading.

M01 timings are in campaign/M01_READINESS.md. Reproduce the read-only
stock metadata lookup using tools/audit_level_static_sounds.py with
`--data retail-pc/Data --missions M13 M01 --surface-waves stpgrr5.wav stpdrtr5.wav stpsto5.wav`.
The four matching grass, dirt and stone presets refer to 19 distinct
members totaling 312,834 bytes. Preserve TwiddlerClass::Twiddle at play
time. Candidate sources do not establish the active emitter or the exact
PSTV data revision. Local receipts under build/dev376-ci include
surface.json, pstv/comparison.json and pstv/m01/comparison.json.

## Dev375 · archive position and mixer contention

The quiet PSTV M13 procedure below ran for 165 seconds. Control started
at frame 3405. Position and counts matched at 5160. Of 90 resident loads
none failed. The cache recorded 242 hits, two misses and no rejections.
The last 120 frames measured 23.109 / 29.333 / 30.616 ms median / p95 /
p99. Worst across the run was 857.739 ms. 234 / 76 / 20 frames exceeded
33.333 / 50 / 100 ms. Excess reached 7.545 s, worse than both dev374
runs. Late simulation and rendering took 8.289 and 7.055 s respectively.
Sampled heap peaked at 48,770,480 bytes and PCM at 4,745,188 bytes.

Slow frames spent 3.806092 s loading resident sounds. Of 2,715,863 µs
opening files, 67 reused stream fseek/ftell pairs took 2,715,039 µs.
Reads took 1,085,881 µs separately. M00TFEA_008IN_NEMG_SND.WAV spent
576,513 µs repositioning out of 583,753 µs total. The timer includes
waiting and preemption. It cannot separate storage from scheduling.
Test positional reads against the same member bytes and offsets, measuring
total load and frame time in case the same wait moves into read.

The development mixer trial permits at most 128 low-queue attempts
with a 96 µs clock threshold. One of nine recoveries exceeded the old
limit, peak 91 µs. 6,489 writes, zero failed or silent at 5160 versus
four and two silent on dev374. More retries can compete with simulation.
Keep experimental pending repeats and listening checks. No FPS or audible
quality claim. Evidence in build/dev375-ci/pstv/comparison.json and
quiet/runtime.log. No screenshots taken in this benchmark.

## Dev374 · exclusive reuse of idle retail streams

Dev373 showed archive opening and closing blocking the game thread.
Development campaign runs retain at most two idle unbuffered streams
under the existing direct-read and archive-size flags. Only the game
thread can borrow them. Each reader owns its stream until close, checks
the new absolute position and restores the original WWLib member bias.
The key is the resolved immutable path. Writes, forced native probes,
worker reads and exposed handles bypass retention. Drop idle handles and
invalidate previous loans on reload, observed resume and session exit.

Three quiet 165-second standalone PSTV M13 launches used no controller
input, screenshots or live transfers. At frame 5160 the player position
matched, with 16 soldiers and 14 vehicles each time. Timing and event
counts varied. These samples do not establish a deterministic replay.

| First 43 windows | dev373 | dev374 | dev374 repeat |
| --- | ---: | ---: | ---: |
| Control frame | 3401 | 3404 | 3411 |
| Reuse hits / misses / rejected | unavailable | 236 / 2 / 0 | 234 / 2 / 0 |
| Frames over 33.333 / 50 / 100 ms | 242 / 81 / 22 | 245 / 65 / 8 | 239 / 62 / 13 |
| Time beyond budget, s | 8.396 | 4.565 | 5.735 |
| Last 120 median / p95 / p99, ms | 22.900 / 29.560 / 34.038 | 22.625 / 29.160 / 30.875 | 22.710 / 30.199 / 31.280 |
| Worst frame, ms | 916.539 | 847.547 | 872.266 |
| Late simulation / render, s | 9.599 / 6.864 | 5.819 / 6.912 | 7.102 / 6.600 |
| Resident sound loads / failures | 84 / 0 | 84 / 0 | 79 / 0 |
| Late sound open / read / close, ms | 1466 / 1828 / 380.369 | 526 / 569 / 0.464 | 951 / 1126 / 0.473 |
| Sampled heap peak, bytes | 48656264 | 48443544 | 48482056 |
| PCM peak, bytes | 4748984 | 4742520 | 4721502 |
| Silent audio writes | 1 | 4 | 2 |

Keep the development trial. The two runs reduced long stalls, with mixed
33 ms counts and more silent writes. Open includes seeking and size
lookup even on a hit. The repeat's mx0_engineer2_020.wav took 457320 µs
including 230716 opening, 226573 reading and 10 closing. There is no
per-call indication that this particular load reused a stream. Measure
seeks separately. First-frame 3D and audio work remains substantial.
GPU high-water, visuals, listening, hardware suspend/resume and descriptor
pressure on long missions remain unverified. Both stops preserved the save.

Reproduce the repeat with `python3 tools/frame_budget_report.py
build/dev374-ci/pstv/repeat/runtime.log --launch 2 --first-windows 43`.
The appended log SHA-256 is
`6b17e13873adddd3f2fbb0a3d7214665480206586a7ed42deaa4f349d6f3a5b9`.
Local `build/dev374-ci/pstv/comparison.json` contains the three input
hashes and matched data, SHA-256
`d38c907a5512becd571dd7b24bc81149747747f3e422ba31ab3630507a3b5da9`.

## Dev372 · separating archive and requested member

The scoped WWAudio request now carries the original string ID through
the load. Version 2 records both leaf names and every phase total on late
frames. Nested requests restore their parent. The report still accepts v1,
where phase totals are unavailable. Compare only completed windows.

Quiet standalone PSTV M13 reached control at 3374. All 48 windows reconciled.
Of 5760 frames, 257 exceeded 33333 µs, 77 exceeded 50 ms and 23 exceeded
100 ms. Excess was 10.938 s. Late frames spent 12.062 s simulating and
7.443 s rendering. Peak inter-frame gap was 2.717 ms. Median/p95/p99
over the last 120 were 22.449/27.906/29.346 ms. Worst was 1358.910 ms.
There were ten mixer recoveries and one silent write. Save matched.

All 75 resident loads succeeded. Of 4090625 µs in late frames, open
accounted for 1956156, allocation 263, read 1756173, lock 11240,
publication 954 and close 365839. The largest measured loads included
Mx0_GDITROOPER1_063.wav (648511 µs), Mx0_GDITROOPER2_014.wav (574445 µs),
stpdrtr7.wav (420068 µs) and Mx0_GDITROOPER3_064.wav (242218 µs).
Test original localized conversation bytes before touching mixer policy.
Separate asset and animation stalls remain. This is not an FPS improvement.

Local dev372 PSTV quiet runtime and report SHA-256 digests are
`f0bdbbb445e6305c262a01e0ac52487731cfca8497c3077f9d93035a1eecbc7e` and
`b8fa2d35bac76d44b0fdba60b8465c66f964d94909da267e04508b3548f5c901`.

## Dev371 · attributing missed frames on Vita and PSTV

Standalone M13 on the dedicated PSTV reached control at 3375. All 50
windows reconciled (6000 frames). 241 exceeded 33333 µs and 16 exceeded
100 ms, spending 7.792 s over budget. Late frames spent 8.991 s in
simulation and 6.834 s rendering. Outside-frame gaps totaled 739 ms with
a 4.657 ms maximum. Final 120 median/p95/p99 were 22.561/29.755/31.040 ms.
Worst frame was 917.835 ms. Nine mixer recoveries and one silent write
were recorded. Save hash matched after stop.

81 resident loads succeeded. They occupied 3.191 s inside late frames.
Frame 2183 took 601330 µs including one 90200-byte load at 580061 µs
(open 218296, allocation 5, read 361477, lock 5, publish 16, close 262).
Frame 3655 spent 277871 µs in close alone. The loader reports Always.dat
before WWAudio sets the member name. The desktop archive has one 90200-byte
WAVE but 121 at 11324 bytes. Never infer exact identity from byte length.
Measure the caller's string ID before deciding which assets to retain.

Local files in `build/dev371-ci/pstv/quiet/` have SHA-256 digests
`647153b0c56dcbaad9271268787723ec5647e8381de0e0e960264f07b449e34d`
(runtime.log) and
`416b0f261d3f2ec557aa18fc7c3aa1e2695cdc0867b0de30059154b3bbbb4fc7`
(budget.json).

Use `python3 tools/frame_budget_report.py RUN.log > budget.json` on a
single launch with the development frame profiler enabled. Keep the
original log. The tool checks frame and phase totals and rejects duplicate
or unmatched records. Only completed 120-frame windows are available.
Window and index start at zero. Profile frame numbers start at one.

* Each budget line sums elapsed time beyond 33333 µs, counts frames above
  that budget and above 100 ms, and splits the full cost of late frames
  into sync/input, simulation and render. The render interval includes
  host-side submission and waits. It cannot measure GPU execution alone.
* Gap time runs from the previous frame end to the next frame start.
  Capture, logging, pauses and transitions can all count. Compare quiet
  runs separately from instrumented captures.
* The timing section bounds active time using each window's truncated
  mean. At most 119 µs per 120 frames are lost to truncation. A contiguous
  prefix with one initial level preparation also reports preparation plus
  active time plus gaps. This excludes earlier initialization and any
  unmeasured interval between preparation and frame one.
* Dev378 development builds time outermost named WW3D requests on the
  game thread inside frames. Nested requests contribute to their parent.
  Lookup ends after file availability succeeds. Remaining time includes
  opening, parsing, nested work, closing and returning the file. An
  unavailable file counts entirely as lookup. Failed attempts include
  optional probes and can precede successful fallback. The largest single
  request in the window can differ from the largest one on the slowest
  frame. Use worst_calls, worst_load_us and worst_member for that frame.
  A missing line indicates no recorded samples, including older builds.
  Calls through only the FileClass overload are outside the named timer.
  Never sum WW3D or sound intervals into frame stages already containing them.
* The sound line counts game-thread resident loads inside frames, including
  failures. The largest call in each window has six sequential intervals.
  Open includes size lookup. Read includes work inside the file provider.
  Lock includes failed-read cleanup. Publish includes metadata and buffer
  replacement. Close includes lock release. Streamed music and dialogue
  have separate counters. Only the leaf filename is retained.
* Read the largest excess windows first. Match the peak sound only by
  frame number. The inclusive WWPROFILE estimates overlap and can exceed
  elapsed time. Never sum them or add sound time to simulation time.
  The sound total inside slow frames is time spent there, not a prediction
  of time recoverable. Do not attribute between-frame gaps to file reads.
* To look beyond resident audio, inspect `highest_residual_windows`.
  For each 120-frame window, subtract the recorded resident load intervals
  while holding every other cost fixed. Only the window total on late
  frames is known. Excess can drop by at most that total. At least the
  portion exceeding 33,333 µs per late frame must overlap excess, as must
  the part of any single late peak exceeding one frame budget. Use the
  larger of those two lower bounds. With one late frame the result is
  exact. Missing sound lines subtract nothing. These bounds describe
  the recorded work only. They cannot predict changes to scheduling,
  asset order, audio streaming, or the simulation after an optimization.
  Archive counters cover all readers eligible for reuse, not just audio.
  Positional read counts are absent in logs before dev376.
* Existing development control `frame-profile-v1.flag` with `RVFP1 0`
  and a newline disables frame collection on next launch. Seven clock
  reads per profiled resident load and up to two additional log lines per
  window have a cost. Keep comparison inputs and profiler mode fixed.

## 2026-10-07 Tutorial round 1 (unmeasured)

Source evidence and dev230 tutorial logs put render far ahead of simulation
(about 26–35 ms against 3–6 ms per frame; Gunner range p95 113 ms). Script layer
estimate 0.03–0.15 ms; pathfinding 6 µs/frame; port-added physics queries
negligible. Hypotheses, each behind its own switch and none measured:
pass-major opaque replay RVSO1 (0–0.5 ms), frame pacing RVFR1 (judder, not mean
FPS), tutorial first-use prewarm RVTP1 (removes 0.5–0.85 s first-select stalls),
load I/O RVIO1 (sceIoRead 15,293 to 963 in a model of the read path), audio
reserve/caching RVAU1 (0–4 MiB heap high-water), 16-bit TGA residency RVTX1
(0.8 MB M00). Measure with RVTB1 and tools/tutorial_perf_report.py. Detail:
`reports/tutorial/TUT_R1_INTEGRATION.md`.

## 2026-09-27 TT Audio Reference Check

Reverified the local official TT 4.8.4 revision-9000 archive SHA-256:
`8d3c2df2af0b2a7bb49b4e1a0353947b49fc2b228f849024e1a7bf18a0fddfcd`.
Source URL: https://www.tiberiantechnologies.org/files/source-4.8.4.zip.
Read `WWAudioClass.h`, `AudioCallbackListClass.h`, `ThreadClass.cpp` and the
archive's audio-member inventory. The headers retain playlist/completed-sound
interfaces; they do not provide the audio queue or delayed-release method
bodies needed to validate our fixes. Generic ThreadClass::Stop uses Windows
TerminateThread after a timeout. Decision: do not import that forced-termination
path; it is neither a native Vita implementation nor safe ownership cleanup.
No TT source copied into the port.

Existing read-only reference audit passes, output
`build/dev208-tt-audio-reference-audit.json`; its three Python tests pass.
These execute no C++ compiler or game. This verifies archive provenance and
the auditor, not campaign or audio runtime correctness.

Verification boundary: the three newly staged audio corrections and new
probes now need compiled before/after sanitizer checks. Requested clarification
on asset-free test compilation is unanswered. Do not grow this patch set with
speculative lifecycle changes or claim all freeze classes eliminated. Game
builds, packaging, installation and launches remain held. Both missions and
native frame pacing remain incomplete.

## 2026-09-27 Delayed Audio Flush Synchronization

Source interleaving: producer reads `m_IsFlushing == false`, flush acquires
the list mutex, marks flushing and drains the list, producer later acquires
the mutex and appends. The worker can already have exited, stranding that
reference. The plain flag also had an unsynchronized read/write. Added
`wwaudio-a35-flush-enqueue-order.patch`: check and insertion share the list
mutex; flushing detaches the entire list under that mutex and destroys outside
it. Immediate-release destructors also run outside it, preserving the earlier
audio/list lock-order correction. No timer or gameplay behavior is bypassed.

Prepared `--audio-flush-enqueue-selftest`: prestarts the worker, races four
producers against flush, and checks 2,049 destroyed references before End's
additional drain could hide stranded entries. This is a stress regression,
not a deterministic scheduler; ThreadSanitizer remains needed for race evidence.
Not compiled or executed. Full staging passes 290 patches, ordered SHA
`a8603b2be7d65bf63d588ef860705262dc44069caf5bb75af038a31ec930bd98`;
log `build/dev208-audio-flush-staging.log`. No native-causality or FPS claim.
Thread creation failure, recreation after permanent flushing, and ownership
outside this queue remain separate lifecycle questions, not claimed fixed.

Direct observer removal search in Combat/Scripts found teardown, Re_Init,
network creation and refinery cleanup sites, rather than a demonstrated M13/M01
timer callback removal. No speculative dispatch rewrite was made. Requested
clarification whether asset-free sanitizer compilation is allowed while game
builds remain held; no answer yet and no compilation performed.

## 2026-09-27 Source Integration and Shared Loop Review

Both pending audio corrections now pass deterministic zero-fuzz staging.
Only three managed source files changed; 1,944 were unchanged. Inventory:
289 ordered patches, SHA-256
`05984b7ee5c3dc7da162e663d93a16e6ffc337e53eb090963bf09d6fbae53dd7`.
Log: `build/dev208-audio-source-audit-staging.log`. No compilation or launch.
Existing host executable SHA remains
`f9c55beb0daeb9d8a6e4d65571617c1973f84066f8a18cb959e2f223d6c977db`;
it does not contain these two corrections or their new tests.

| Reviewed path | Source evidence | Decision |
| --- | --- | --- |
| Phys3 collision recursion | `Collide_Move` rejects reentry with `InCollision`, clears it on return. | No recursion limiter added. Called collision callbacks still need coverage. |
| Phys3 movement loop | `Apply_Move` sets done after the iteration bound; no later reset to false in the body. | No arbitrary work-skipping guard added. |
| Scene substeps | `PhysicsScene::Update` subtracts positive bounded steps; normal caller uses integer-derived `TimeManager` seconds with an existing frame-tick cap. | No observed invalid-dt cause established; no new simulation clamp. |
| Script timer queues | `Post_Think` walks backwards; `Start_Observer_Timer`/`Start_Custom_Timer` append. | Appending alone does not invalidate earlier timer indices; no queue rewrite. |
| Script deletion | `Request_Destroy_Script` queues unique pointers; `GameObjManager::Post_Think` drains after object callbacks. | Normal deferred destruction retained; direct observer-list mutation remains a separate audit item. |
| Audio shutdown | `WWAudio` destructor joins release worker before Shutdown; inspected caller does not hold MMSLock. | No proven shutdown lock cycle from this call site. Flush destruction under list lock and concurrent producer access remain open. |

These are bounded source conclusions, not an exhaustive proof of freeze freedom.
Next source targets: direct observer-list mutation during event delivery and
release-worker producer/shutdown synchronization. Prepared audio regressions
still need before/after sanitizer execution when compilation is allowed.

## 2026-09-27 Audio Completion Ownership Audit

Source-only finding: `Play(false) -> Stop -> Play(false) -> Stop` before
`Free_Completed_Sounds` leaves one owning playlist reference and two borrowed
completion entries. Cleanup dereferences both entries; the first can delete
the sound, leaving the second dangling. The correction admits each sound to
the completion queue once. End-of-sound callbacks remain outside this guard
and still run for every stop. No saved state, sound timing or loop count changes.

Added `--audio-completed-sounds-selftest`: three stop/restart sequences, final
stopped and final playing cases, final-reference destruction counts, and seven
expected end callbacks. Registered deterministic patch
`wwaudio-a35-completed-sound-uniqueness.patch`. Zero-fuzz dry-run passes.
This test is not compiled or executed under the user's current no-build rule;
there is no sanitizer result or native-causality claim for this finding yet.
The preceding 2D/3D removal correction is also pending compilation/execution.
Both patches are registered but unstaged; the staged inventory remains 287.

Adjacent audit: ordinary `On_Loop_End` retains the playlist reference until
next-frame completed cleanup, so scene removal alone does not establish a
callback use-after-free. Reentrant callbacks still require separate review.
Rigid-body integration already caps collision iterations at ten and contact
search at six attempts; rider traversal explicitly advances. These loops were
not modified or labeled infinite-loop causes. Their called functions and
callback mutation still require review. No frame-time or mission acceptance
claim follows from source inspection.

## 2026-09-27 Repeated Tank Render State

Combined host rebuild including this guard succeeds. SHA
`f9c55beb0daeb9d8a6e4d65571617c1973f84066f8a18cb959e2f223d6c977db`.
Release-lock, logical-removal and continuous-removal audio regressions all pass
again under ASan/LSan (`build/dev208-combined-audio-*.log`). No new native run.

`TrackedVehicle::Render` recomputed zero displacement/elapsed time on a repeated
same-timestamp submission, overwriting the texture mapper's rate. With deferred
mesh submission that rate can be consumed after being erased. An extracted
production Render-method fixture reproduces this: the rate/update-count
assertion fails before the guard, passes afterward. The guard retains every
parent render call and updates track movement only on a new timestamp or
initialization. No changes to movement/UV scale math or serialized fields.

Three tests pass under ASan/UBSan, covering forward movement, reversal, stop,
repeat submissions and reset without an origin jump. The translation-only
fixture does not validate tank meshes, turns or native pixels. Native occurrence
and whether this explains the user's stationary treads remain unverified.
Command: `python3 -m unittest tools.test_trackedvehicle_uv_time_units`.
Logs: `build/dev208-track-repeat-before.log`, `build/dev208-track-repeat-after.log`.
The canonical Vita trackedvehicle object compiles
(`build/dev208-track-repeat-vita-object.log`). 287 zero-fuzz patches stage,
SHA `ffbf6445aa9220518113dda415bd09c7243630ae9194d1a48aac179db28ba5fb`.
No frame-time gain claimed. Earlier full mission host replays precede this guard.

## 2026-09-27 Saved M13 and Explosion Audio Coverage

The audio-enabled host passes two M13 save replays, 600 frames each, finite
physics (145 objects), 54 sound starts per cycle, zero decode failures and
released audio handles. Log: `build/dev208-m13-save-original-audio-asan.log`.
This does not cover the reported later Ion/ending overlap.

The existing `M13_SAM_PREWARM_SMOKE` diagnostic also passes twice with original
audio: referenced world/explosion choices prepare, the two SAM targets reach
zero health via original Apply_Damage, and teardown is ASan/LSan clean.
Log: `build/dev208-m13-explosion-original-audio-asan.log`. This is diagnostic
damage/asset coverage, not ordinary mission completion or proof that every
vehicle death is correct. ASan host damage timings are not Vita frame times.
The process completed normally before an attempted host stack attachment;
no hang was established and no stack was captured.

Executable: `c3fb46e7234c37a814ed03cf04aa310801610be922a8046042361365a5c654ec`.
Commands use the same isolated roots and ASAN_OPTIONS as the earlier replay,
with `M13.mix M13_SAVE_REPLAY` or `M13.mix M13_SAM_PREWARM_SMOKE` and a 180 s
external bound. No source fix, new game package or native run in this pass.

## 2026-09-27 Continuous Sound Removal Boundary

The original Test_Cinematic regression now executes Play_Audio commands across
save/load: an executed cue is not replayed, and a pending cue fires once at its
restored relative time. ASan/UBSan pass; command
`python3 -m unittest tools.test_cinematic_save`, log
`build/dev208-cinematic-audio-save-test.log`. This covers the script's command
queue, not the live Ion cue, observer recreation or all saved timer scheduling.

New asset-free `--audio-continuous-removal-selftest` uses original WWAudio,
Sound3D and sound-scene ownership with a generated PCM fixture. It verifies
audible infinite looping beyond the fixture duration, the exact beacon-style
Remove_From_Scene/Release_Ref sequence followed by silence, then an audible
one-shot ending cue followed by silence. ASan/LSan pass; log
`build/dev208-audio-continuous-probe.log`. This extends the earlier provider-only
test through original engine ownership. No retail assets are included.

It does not reproduce the reported Ion save/ending overlap or prove its cause.
The normal cleanup path works in this fixture; investigate actual saved script
events/cue ownership instead of adding a speculative global sound stop.
Original dynamic sound-scene save/load methods remain empty; the normal dynamic
save does not serialize a complete sound list. Beacon Stop_Armed_Sound already
calls scene removal and release. No native performance/visual claim.

## 2026-09-27 Original-Audio M01 Lifecycle Regression

Follow-up: `build/dev208-m13-original-audio-asan.log` passes two complete
5,000-frame M13 intros with original audio, ASan/LSan, camera handback, rappel
advancement, both engineers alive/detached, finite physics and handles released.
Executable including the asset-free probe:
`3513be76fb31a5541bd0353f8d94dfcb1d016472c250c8f943087acfa9081154`.
Run the same audio-enabled target with the isolated roots above and
`M13.mix M13_INTRO_SMOKE`, default 16 ms replay cadence. Existing host unsupported
mesh warnings remain. This is not native rendering or A/V synchronization proof.

With all host pointer boundaries preserved, two-cycle M01 audio replay
reproduced a heap-use-after-free in `LogicalSound::Remove_From_Scene`: removing
the scene's last references could delete the object before its fields were
cleared. `Collect_Logical_Sounds` also accessed its iterator after the called
removal had already removed the current node. The fix holds a temporary self
reference and advances the iterator before calling removal. No sound events,
AI hearing, or mission behavior are skipped.

Before: `build/dev208-m01-original-audio-pointer-fixed-asan.log`, exit 1,
ASan use-after-free at LogicalSound.cpp:134 in cycle two. After:
`build/dev208-m01-original-audio-lifetime-fixed-asan.log`, exit 0, two 1,800-frame
cycles at 200 ms, finite physics (286 final objects each), 103/108 sound starts,
zero decode failures and all handles released. ASan/LSan clean.
Passing replay executable SHA: `11653250868bd1855fd98abf4f7b84b8c54b3a74f8bb23ef7b2f3d37ee303777`.

The asset-free `--audio-logical-removal-selftest` additionally removes three
one-shot objects through the original sound scene and verifies all three
destructors run under ASan/LSan (`build/dev208-audio-logical-probe.log`).
It tests immediate release as reached after shutdown/recreation. The earlier
release-lock probe still passes. All eleven focused audio/animation/cinematic/
preparation tests pass (`build/dev208-audio-combined-focused-tests.log`).

Affected audio objects compile with the Vita compiler; readelf confirms ARMv7,
VFP-register arguments and 16-bit wchar. Logs: `build/dev208-audio-vita-objects.log`,
`build/dev208-audio-handles-vita-objects.log`, and
`build/dev208-audio-logical-vita-objects.log`. 286 patches stage with inventory
SHA `9d7174f5b69ed1bbcd5d196c046027e2b927ee05f23f0e110121fc651ff4833e`.
No native performance, audio synchronization or full-mission acceptance claim.

## 2026-09-27 Reproduced Audio Release Deadlock

Original `AudibleSound::Stop` holds MMSLock while removing a continuous logical
sound, which queues its wrapper under the release-list mutex. The worker held
that list mutex while destroying objects whose destructor acquires MMSLock.
The deterministic `--audio-release-selftest` holds the audio lock, waits for
worker destruction to enter, then enqueues another object. Before the fix it
reaches the worker marker and times out with exit 124. After detaching expired
objects under the list lock and releasing them outside it, the same test exits
0, both objects destroyed, with ASan/LSan clean. Queue order/delays are retained.

Evidence: `build/dev208-audio-release-before.log`,
`build/dev208-audio-release-after.log`, `build/dev208-audio-release-build.log`.
Passing host SHA: `533dc477331a8cfb188f062c1f404624f0ba6c1befd3238fbeabc54c20bc6281`.
Command: `ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 timeout 8s
build/host-a31-audio-asan/a31_m00_interactive_runtime --audio-release-selftest`.
This proves a source deadlock, not its occurrence in the user's native run.

The real-audio M01 saved replay then failed in frontend sound initialization:
`Set_Miles_Handle(uint32)` truncated a host sample pointer despite the earlier
outer MILES_HANDLE being pointer-sized. All three handle implementations and
the base declaration now preserve uintptr_t. File callback pointers are also
preserved and tested with a pointer-valued stream handle. Provider ASan/UBSan
test passes. 285 patches stage; latest sample-pointer change still needs a
host rebuild. Replay log: `build/dev208-m01-original-audio-asan.log`.
No native launch, performance measurement, or mission-completion claim.

## 2026-09-27 Original audio host boundary

The optional original-WWAudio host target exposed pointer truncation in Miles
object slots and logical-hearing event parameters. These are LP64 host
integration defects, not native ILP32 freeze evidence. Pointer-sized types now
cover those in-process associations, without widening U32/S32 or serialized
state. Provider pointer round trips and continuous stop/resume/end/reuse/
release pass `python3 -m unittest tools.test_vita_audio_provider` with ASan/UBSan.
Long replay steps now use the mixer's bounded 1024-frame blocks.

282 staging patches pass (`build/dev208-audio-pointer-staging.log`). The last
host build compiled slot changes but stopped at callback casts; the callback
correction is staged and requires recompilation. Original-audio mission replay
and native acceptance remain pending. No performance win claimed.

Source shows opposing audio/list-lock order through continuous logical sound
removal and delayed cull-wrapper destruction. A deterministic threaded
reproduction is needed; this is not yet the proven M01 freeze cause.

## 2026-09-27 Sorted-effect capacity and ordering

The restored original sorter failed three asset-free stress checks: 4,097
queued nodes leaked one 688-byte host node and dropped its triangle; a
72,000-vertex pool wrote beyond its truncated dynamic VB; a 66,000-index pool
wrote beyond its truncated dynamic IB. Both buffer constructors accept 16-bit
counts. Evidence: `build/dev208-sorting-{nodes,vertices,indices}-before.log`.
These are acceptance defects in the newly linked sorter, not an explanation
of freezes in older candidates where that sorter was not linked.

The queue now uses the engine's growable vector. Ordinary pools retain the
original combined-buffer path. Oversized pools still run the original global
depth sort, retaining node-local indices and emitting consecutive sorted runs
within 16-bit buffer limits. They do not flush unsorted chunks or drop effects.
Zero-polygon submissions are ignored before queue allocation. A host-only
synchronous submission observer checks actual transformed triangle order;
it is absent from native builds.

Eight asset-free ASan/LSan checks pass: normal queue/draw/shutdown, 4,097 nodes,
72,000 vertices, 66,000 indices, empty submission, exact 65,535 vertex/index
limits, and triangles with interleaved node depths. All requested triangles
are submitted, transforms produce the expected depth range, order is monotonic,
and source-buffer references return to one. Logs:
`build/dev208-sorting-*-after.log`. Current host executable SHA-256:
`eed949320a71d742f6dd6504ee94b03b7756984235aef63ccb2905eae5481409`.
Run `build/host-a31-asan/a31_m00_interactive_runtime --sorting-selftest CASE`
with `ASAN_OPTIONS=detect_leaks=1:halt_on_error=1`; cases are `basic`, `nodes`,
`vertices`, `indices`, `zero`, `index-limit`, `vertex-limit`, `interleaved`.
The normal and ASan canonical host workflows now run these checks automatically.

Deterministic staging passes at 280 patches, patch-set SHA-256
`c7964cfd392bdabe197ef06ecb9722c46eb9ecb5510d3fe6218e7c41fcf428aa`.
Sorter and renderer ARM objects compile with the existing Vita configuration
(`build/dev208-sorting-capacity-vita-objects.log`). No new game package or native
run. This is a correctness fix, not a measured performance gain. Oversized
interleaved pools can require extra vertex copies; native frequency and cost
must be measured before performance acceptance. Original gameplay is untouched.

The same current host executable passes two further 5,000-frame M13 intro
cycles with rappel/camera/engineer contracts and finite physics, and two saved
M01 1,800-frame cycles at 200 ms with finite physics, all under ASan/LSan.
Logs: `build/dev208-m13-sorting-capacity-asan.log` and
`build/dev208-m01-save-sorting-capacity-asan.log`. Saved-state hashes remain
unchanged. Native object symbol inspection confirms the host submission
observer is absent. Neither result establishes native visuals, audio, frame
time or whole-mission completion.

## 2026-09-27 Original sorted-effect submission restored

The fresh M13 intro fixture aborted at the host sorting boundary, reproduced
with the all-object finite-state checks in
`build/dev208-m13-fresh-physics-asan.log`. Source inspection found the native
boundary also rejected these submissions, and original `sortingrenderer.cpp`
was not linked. This is a confirmed rendering integration gap, not proof of
the M01 native freeze or a measured explanation of its frame time.

The full-port target now selects the original sorter. Its D3DX row-matrix
operations use equivalent original WWMath column-matrix operations; deferred
draws restore the wrapper's world/view/light state consumed by the existing
CPU-backed DX8 boundary. WW3D flush/end-frame/shutdown own its lifecycle.
Original typed Draw_Triangles dispatch enters the queue. The M00 demo profile
retains its existing selection. No replacement renderer or gameplay shortcut
was introduced. Incremental staging passes with 280 patches.

An asset-free host probe checks two queued triangles, nonzero source offsets,
draw acceptance, queued reference retention, flush release, and pending-queue
shutdown. The first combined host executable, SHA-256
`b9da33e58ac573d102403b66246c84530de26b391201d5ee8890ff73b64fb7a2`,
passes two complete 5,000-frame original M13 intro cycles with ASan/LSan:
`build/dev208-m13-original-sorting-asan.log`. Both cycles observe the original
camera activate/release, Havoc's rappel advance, and both engineers survive
and detach. All physical objects retain finite transforms/velocities. The
existing unsupported host mesh warning (`L00.AR_01_10`) remains; this is not a
visual acceptance result. Host audio is still a deferred boundary.

Four changed native objects compile under the existing Vita configuration:
`build/dev208-sorting-vita-objects.log`. No game ELF/SELF/VPK was linked or
installed. Native visuals, effect stress/capacity, A/V sync, frame-time
percentiles, and complete mission progression remain pending. This is adopted
source integration for a demonstrated missing path, not a performance win.

The subsequent typed-dispatch host executable, SHA-256
`e8d321c29173acb862ab5aa7f1edd4be0bdbb6e919ba5fc783b18aed522c156e`,
also passes fresh M01 twice at 1,800 frames/cycle and 200 ms/frame under
ASan/LSan. The sorting queue/draw/cleanup probe passes in both sessions;
all physical states remain finite. Log:
`build/dev208-m01-original-sorting-200ms-asan.log`. Ten existing focused
animation/cinematic/preparation tests pass in
`build/dev208-sorting-focused-regressions.log`. The final typed-dispatch native
boundary object compiles in `build/dev208-sorting-dispatch-vita-object.log`.
Private savegame04/savegame05 SHA-256 values remain unchanged.

Before sorting integration, fresh M01 also passed two 1,800-frame cycles at
200 ms with ASan/LSan and all-object finite checks (final object counts 286/283):
`build/dev208-m01-fresh-physics-200ms-asan.log`, executable SHA-256
`bac292d39cde4de8d5da084e7faca892a16f5624c78b8c7a97ab6092001768c3`.
The retained PSTV 15 MiB system-free value is already present immediately after
vitaGL initialization; it is not evidence that M01 exhausted the process heap.

## 2026-09-27 Long-timestep explosion-decal lifetime

The 200 ms M01 saved-state run completes two 1,800-frame cycles without a
simulation hang, but LSan finds 314 bytes/four allocations retained from an
explosion decal. It also reports an unsupported host render object
`LVL_01_EXT011.AR1-ROCKS05`; this is not a rendering acceptance result.
Evidence: `build/dev208-m01-save-200ms-asan.log`, host binary identified below.

Source inspection finds both `RigidDecalMeshClass::Delete_Decal` and
`SkinDecalMeshClass::Delete_Decal` release material/texture indices starting at
the decal offset but stop at its count. Nonzero-offset removals therefore miss
references before deleting the arrays. All four loops now stop at offset plus
count, matching the geometry/array deletion ranges. This does not reduce decal
coverage or change collision/explosion behavior. Deterministic incremental
staging passes 278 patches. The same 200 ms/two 1,800-frame replay now exits
zero with no ASan/LSan errors. Log:
`build/dev208-m01-save-200ms-decal-fixed-asan.log`; host executable SHA-256:
`e68363478c4fc7087f189f0387541c4abf53a3fa06bd8475a87ac3d3d716e54c`.
The host renderer warning remains; no native rendering claim is made.
Both VehicleDriver and decalmesh also compile using the existing Vita Ninja
object targets, with ARMv7/VFP-register arguments/16-bit wchar verified.
All ten focused animation/cinematic/preparation contracts pass; log:
`build/dev208-focused-regressions.log`.
No new game ELF/SELF/VPK was linked or installed. Use
`RENEGADE_INCREMENTAL_STAGE=1 bash ./tools/stage_sources.sh` for subsequent
staging verification to preserve unchanged file timestamps.

Exact replay command (isolated copies; native title unaffected):

```sh
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 A31_HOST_REPLAY_FRAME_MS=200 \
  timeout 180s build/host-a31-asan/a31_m00_interactive_runtime retail-pc \
  build/dev208-save-replay/user build/dev208-save-replay/cache \
  build/dev208-save-replay/mods M01.mix M01_SAVE_REPLAY
```

Omit the cadence variable for the 16 ms baseline. M13 uses `M13.mix
M13_SAVE_REPLAY`. These tests preserve save hashes and do not run menus or
automate the user's emulator.

## 2026-09-27 Saved-path ownership verification

The combined host rebuild reduced M13's retained two-cycle leak from 40,872
bytes/34 allocations to 3,216 bytes/14 allocations. Remaining stacks originated
in saved GotoAction paths; M01 similarly leaked 1,424 bytes/8 allocations.
`VehicleDriverClass::Initialize` borrows `m_CurrentPath`, and Reset merely clears
it, but Load requested a ref-counted remap. Changing that request to the original
plain pointer-remap API removes the remaining leak in both saved-state fixtures.
This matches Pilot's existing ownership convention and preserves GotoAction as
the path owner; no path geometry, actor state or mission event is substituted.

After the change, both M13 600-frame cycles and M01 1,800-frame cycles exit zero
with ASan/LSan enabled. Both M13 engineers remain present and finite. Logs:
`build/dev208-m13-save-driver-fixed-asan.log` and
`build/dev208-m01-save-driver-fixed-asan.log`. Host executable SHA-256:
`5495b7bcde67ddba884fe83230af4dad3df047bbee3ceec438bdd39de47e1c75`.
The follow-up compile rebuilt only VehicleDriver and linked; deterministic
staging passes 277 patches. This verifies host lifecycle cleanup, not native
freeze resolution or a frame-rate gain.

The old replay always forced 16 ms simulation steps. Host-only
`A31_HOST_REPLAY_FRAME_MS=1..200` now permits testing the original 200 ms cap
seen in PSTV M01 evidence. Native timing is unchanged, invalid values reject
before loading, and save copies retain their recorded hashes. Headless audio
remains deferred; these runs cannot verify the Ion sound or audiovisual sync.

## 2026-09-27 Original raw-animation output regression

`python3 -m unittest tools.test_raw_animation` executes the original
`HRawAnimClass` samplers with synthetic four-key translation and quaternion
channels. Thirty-two eighth-frame samples cover translation, transform
translation, quaternion Z/W output and last-to-first wrap. A generated private
copy restoring the old half-frame bias fails the same fixture with an output
mismatch; the staged correction passes. The fixture initializes original trig
tables but excludes unrelated curve-preset registration. It neither loads retail
animation files nor validates rendered actors. Canonical build checks now run
this regression. Nine combined animation/cinematic/preparation unit tests pass.
Retail asset playback, native animation and both mission completion gates remain
unverified; this is output-level host evidence, not a new game build.

## 2026-09-27 Ion audio save-path boundary check

Source evidence, not a playback result: `combat/savegame.cpp:Save_Game` saves
`_DynamicAudioSaveLoadSubsystem`; the normal menu and autosave callers add
only `_CommandoSaveLoad`. Dynamic audio saves background music and listener
scale, while `SoundSceneClass::Save_Dynamic` writes no scene sounds.
Consequently, the normal save writer does not capture the live static sound
list for replay. Do not patch `Save_Static_Sounds` to address the reported Ion
loop without evidence of another caller.

`BeaconGameObj` constructs `ArmedSound` as null, creates it on first arming,
and removes/releases it on detonation, disarm and destruction. Load restores
state/timers but not this sound reference, and has no beacon-specific post-load
sound reconstruction. This exposes a separate armed-save audio restoration
gap; it does not establish the cause of the reported extra sound after a
pre-Ion save. `AudibleSoundClass::Update_Play_Position` uses wall-clock time,
whereas beacon countdown uses simulation frame time. Their divergence during
a hitch remains relevant, but no authored timing or audio lifecycle was changed
on this evidence. Next: identify the reported sound's preset/owner from retained
audio evidence and compare its provider cursor against the cinematic clock.
No new game launch, native performance result, or resolved-Ion claim.

## Unbuilt M13/M01 source pass (2026-09-27)

- A focused UBSan reproduction of `WWMath::Float_To_Int_Chop(0)` fails with
  `shift exponent 158 is too large for 32-bit type 'unsigned int'`.
  The related floor helper uses the same unbounded shifts and aliased reads.
  Both feed the original fast trigonometric lookup paths. Their replacements
  use bounded float-to-int conversion and the fractional correction for floor;
  non-representable inputs return `INT32_MIN`. One million float bit patterns,
  explicit fractions/subnormals, and the existing 24,576 animation key cases
  pass UBSan. The standard host math target now enables UBSan so this failure
  cannot silently return. Before/after logs: `build/wwmath-conversion-before.log`
  and `build/wwmath-conversion-after.log`. This is a proven math defect, not
  proof of the M01 hang's cause or a frame-time improvement.
- Original `Test_Cinematic` saved time, slots and pending commands but omitted
  `IsCameraCinematic`; construction/load left that bool uninitialized. The
  new optional variable microchunk 8 retains it, and construction initializes
  transient fields. The real script passes an ASan/UBSan in-memory chunk
  roundtrip with camera mode both on/off, sync-time rebasing, slot IDs and
  pending command text. The canonical build runs this new regression.
  Legacy saves without the field default to false; resuming an old save
  inside an active camera cinematic remains unverified.
- The math probe and changed cinematic translation unit compile with VitaSDK;
  both objects are ELF32 ARMv7 with VFP arguments and 16-bit `wchar_t`.
  These are isolated compile checks, not a new linked game or package.
- Upstream comparison: TT 4.8.4 source archive SHA-256
  `8d3c2df2af0b2a7bb49b4e1a0353947b49fc2b228f849024e1a7bf18a0fddfcd`,
  `source/scripts/wwmath.h` still has the undefined shift-based helpers;
  `source/scripts/jfwcine.cpp` also omits its camera flag from save/load.
  Neither supplies a reusable correction for these defects. Reference:
  <https://www.tiberiantechnologies.org/Downloads>.
- Read-only mission-local compressed-channel check: M13's eight and M01's
  four time-coded channels have ordered keys starting at zero. That does not
  cover shared archives, but gives no evidence for changing the binary-search
  path in response to the aircraft freeze. No lookup change was made.
- Raw animation sampling contained an x86-specific rounding assumption in
  all three `HRawAnimClass` translation/orientation/transform methods:
  `Float_To_Long(frame - 0.499999f)`. The MSVC/x86 implementation uses `fistp`,
  while the portable implementation truncates. At frame 1.25 the portable
  path selected key 0 and weight 1.25, extrapolating outside the intended
  key interval. The staged correction explicitly floors the frame through
  existing `WWMath::Floor`, preserving interpolation and channel ownership.
  The host numeric check passes 24,576 key/fraction combinations; seven
  source contracts pass, including all three corrected call sites. These
  checks establish key selection, not full animation output or a freeze fix.
  Full animation and mission playback validation remain pending.
- The saved M13 engineer path failure was reproduced at host frame 321 with a
  zero-length route and infinite look-ahead. The staged zero-distance guard
  passes two 600-frame save replays; Dev207 contains that guard and is
  Vita3K-installed but unlaunched.
- LeakSanitizer attributed two leaked saved `PathClass` objects per two-cycle
  replay to `GotoActionCodeClass::Load`. Source inspection found that
  `PathActionClass::Initialize` borrows `Path` and `Mechanism`, and `Reset`
  clears them without releasing references, while `Load_Variables` requested
  ref-counted remaps that call `Add_Ref`. The new staged patch requests plain
  pointer remaps for those borrowed fields. Its effect on the leak count has
  not yet been measured.
- The same LeakSanitizer trace contained one leaked `HRawAnimClass` per replay
  cycle. `AnimCollisionManagerClass::Load` obtains the saved previous animation
  with `Get_HAnim` and then `REF_PTR_SET` adds a second reference; unlike its
  current-animation path, it omitted `REF_PTR_RELEASE` on the temporary.
  The staged patch releases that temporary reference after attachment.
- Dev197's M01 trace shows repeated `X1C_Intro.txt` two-command yields at
  390-1,756 microseconds while the script had overdue commands. The Dev186
  count cap therefore added scheduling delay independently of expensive
  commands. The staged cinematic patch retains the 4 ms callback budget but
  removes the two-command cap. A/V improvement is unmeasured. The physical
  PSTV M01 run still ended after frame 6, with frame 1 at 4.17 s and frame 6
  at 0.59 s; this patch is not a freeze fix claim.
- The same physical first frame spent 2.61 s in rendering with 28 texture
  decodes/uploads. M13 already initializes referenced textures during loading
  under a 32 MiB additional-residency budget; M01 omitted that call. The
  source pass shares the bounded preparation after M01 model loading, before
  the first world frame. It does not change original texture data or claim a
  measured win until the same route is compared.
- A read-only M01 MIX scan found three unregistered names only in
  `xg_m01_honescort_evacanim.txt`. The installed retail `scripts.dll` also
  lacks them (SHA-256
  `65ed3a90adb147d161b229b91915c519d41ad7949ed89bbb9a950f3813461666`),
  and no source launch of that file was found. Treat it as
  possibly unused retail content, not a reason to invent handlers.
- Decision: keep these source corrections for one integrated candidate,
  pending saved-state LSan and candidate-matched M13/M01 runtime comparison.
  Deterministic staging passed with 276 patches, inventory SHA-256
  `367d4c633c45e6e572efdcd371ea837607f63d38ef9cb2075be8008ddc58a374`.
  Seven source contracts, numeric conversion checks and the original cinematic
  save/load fixture pass. No new mission replay, linked ARM game, emulator run,
  physical result, or performance win is claimed.

## Dev200 RenCorner Glacier bounded Vita3K run (2026-09-27)

The live purchase-response run reached 1,560 frames. At that checkpoint the
flight recorder's rolling 120-frame distribution was p50 149.788 ms and p95
284.171 ms, with 1,560/1,560 frames over 33.3 ms. Original gameplay pacing
reported 139.178 s real versus 116.756 s simulation, a 22.422 s drift.
These are emulator measurements; render-stage CPU time is not GPU time. No
optimization was adopted from this run. Native Vita frame pacing remains
unmeasured and the 60 FPS goal is unmet on this heavier emulator route.

## Dev197 M01 short-save freeze boundary (2026-09-26)

- Hypothesis: the freeze a few steps before the M01 ladder is render/presentation-bound in the current Vita3K OpenGL run, not a long simulation command. Do not generalize this to the separate physical PSTV frame-six stop.
- Evidence: debugger-attached replay of the original M13 pre-Ion save completed M13 and passed M01's first aircraft entry. The user saved in M01, moved a few feet, and reported a freeze. Flight recorder last completed frame 387; frame 386 simulation/render 3.3/568.8 ms, frame 387 7.7/552.5 ms. Two host CDB samples found Vita3K's OpenGL presentation thread inside Intel `DrvSwapBuffers` -> `wglSwapBuffers` -> DWM wait. This is a Windows host thread stack, not an ARM guest stack or GPU timing. Installed Vita3K guest GDB did not respond to interrupt.
- Decision: no renderer or gameplay change from these observations alone. Preserve the user-created save for the short replay; compare OpenGL presentation behavior and capture a physical PSTV frame boundary before adopting a fix. No before/after win claimed.

## M13 authored intro and shared effects preparation (2026-09-23)

- Retail `M13.mix` `X00_Intro.txt` requires `X00_Havoc_Traj`,
  `S_A_Human.H_A_X00_Havoc`, and `X00_Rope` at frame 1773; the two engineers
  use their own trajectories and animations later. These were absent from
  loading-time preparation. The full-port candidate now loads and releases
  13 original intro render models and 24 animations during M13 loading. No script command,
  attachment, animation, or actor lifetime is replaced.
- Two original M13 host cycles resolve all 13 selected intro render models
  and 24 animations.
  Havoc trajectory and body animation each have 228 frames; rope has 333.
  The three attachment bones exist, and original W3D animation moves
  `BN_Havoc` 13.75 units over frames 0-200 (Z 11.975 to -1.505).
  This validates source assets and trajectory motion, not Vita visual output.
- Original M13 world object definitions expose seven distinct killed-explosion
  IDs for SAMs, buggy, mobile artillery, light tank, harvester, obelisk,
  and gun emplacements. Loading-time preparation now follows those IDs and
  original Twiddler choices. Two host cycles prepare all seven and still kill
  both retail SAMs through original damage/scripts in 0.22-0.33 ms each.
  Later scripted vehicle spawns and all explosion visuals still need a
  candidate-matched run.
- Original tracked-vehicle texture mapper writes scroll translation to the
  D3D `_31/_32` fields. The Vita DX8 COUNT2 pass-through UV path previously
  supplied a zero third coordinate, cancelling the translation. It now
  supplies the implicit homogeneous one; generated coordinates remain
  unchanged. The 13-check renderer lifecycle test covers both scroll
  directions and passes. A visual run is required for medium, light, and
  mammoth tank treads and the reported medium-tank barrel material.
- Decision: retain this source-only candidate pending M13 fixed-route
  p50/p95/p99/worst frame time, audio drift, full explosion visuals, NPC
  behavior, rope/body pose, memory, and normal transition. No VPK or Vita3K
  install was produced. M00 tutorial host regression passes twice.

## M13 randomized explosion preparation: cover every retail choice (2026-09-23)

- Primary upstream finding: EA revision
  `3e00c3a1b97381bb28be89a35b856375e0629a08`,
  `Code/wwsaveload/definitionmgr.cpp` resolves a named Twiddler by calling
  `Twiddle`; `Code/wwsaveload/twiddler.cpp` chooses one referenced definition
  from a time-seeded random index. The existing M13 loading preparation used
  `Find_Typed_Definition` once, so it warmed only one random explosion variant.
  The script's later lookup could select another and pay its first-use cost.
- Actual retail M13 data through the script-linked host runtime: `Air Explosions
  Twiddler` references exactly `Air Explosion 01` and `Air Explosion 02`.
  The port now inspects the original un-twiddled definition list, walks nested
  selectors to depth four, and prepares each referenced original timed
  decoration model. No effect is spawned, retained, or selected for gameplay;
  the original script lookup and explosion creation remain unchanged. The
  accessor is full-port-only; the demo is unchanged.
- After the two WW3D duplicate-load fixes, warming only one random choice left
  first-SAM host pauses of 0.14-0.35 s in the sampled runs. Warming both real
  choices and `Explosion_SAM_Site` reduced the two-cycle non-sanitized host
  `Apply_Damage` timings to 0.64/0.49 ms and 0.38/0.27 ms for the two SAMs.
  The same two cycles pass ASan/LeakSanitizer at 1.21/1.49 ms and
  1.17/1.09 ms. Each SAM still goes from 100 to 0 health; the M00 tutorial
  regression is being rerun. All changed ARM objects compile, and deterministic
  staging passes 206 zero-fuzz patches.
- Decision: retain as a first-use asset preparation candidate, not a proven
  Vita frame-time win. All explosion variants must render correctly, and the
  normal M13 scripts, damage/decal visuals, A10/Ion sequence, audio sync,
  mission transition, memory, and physical-Vita 60 FPS target require a
  matching runtime replay. No VPK or Vita3K install was produced.

## M13 SAM death: repeated unresolved W3D prototype loads (2026-09-23)

- Reproduction: the original `Test_DLS.cpp` script attached to both retail M13
  SAMs creates `Air Explosions Twiddler` on death. The script-linked host smoke
  measures `Apply_Damage` directly: before the change, two non-sanitized cycles
  took 1.43/1.21 s and 2.26/1.78 s for SAMs 1500015/1500016. These are host
  wall times, not Vita frame times or a complete mission progression test.
- Attribution: Callgrind placed about 78% of the second-SAM sampled instruction
  cost below original `TimedDecorationPhysDefClass::Create`. A GDB loader trace
  saw repeated `Load_3D_Assets` calls for unresolved explosion child names;
  `e_19_Asmk1.w3d`, `e_19_Aflame1.w3d`, and `e_19_ARock1.w3d` were each parsed
  12 times in one SAM death. `strace` confirmed repeated `always.dat` opens and
  directory scans, with no single long blocking syscall. Original
  `WW3DAssetManager::Create_Render_Obj` retries the W3D load every time a
  successfully parsed file did not register the requested child prototype.
- Change: a source-hash-guarded, zero-fuzz full-port patch retains up to 256
  names whose W3D file parsed successfully but whose prototype stayed absent.
  `Find_Prototype` still runs first on every request, failed file loads still
  retry, and `Free_Assets` clears the names. The demo path is unchanged.
  Existing original render-object and explosion creation remain authoritative.
- Host comparison after the change: two non-sanitized cycles measured
  1.02/0.96 s and 0.77/0.71 s for the two SAMs. Two ASan/LeakSanitizer cycles
  passed with both SAMs reduced from 100 to 0 health and no reported memory
  error; the corresponding pauses were 1.06/0.87 s and 0.81/0.92 s.
  Prewarming original timed-decoration models improved the first SAM but left
  the second at roughly 0.7-1.1 s. The edited asset-manager object compiles
  for Vita ARM. This is a measured host reduction, **not** a lag-free or native
  FPS result, and does not establish the A10/mission transition behavior.
- Decision: retain the targeted redundant-load fix pending matching M13
  Vita3K and physical replay with explosion visuals and resource high-water.
  The 0.7-1.1 s host pause described above was subsequently narrowed to a
  second load path in the aggregate definition; see the next entry. Do not
  present either source fix as resolution of the last-SAM freeze, ambush lag,
  or 60 FPS goal without matching runtime evidence.

## M13 SAM death: aggregate fallback repeated the on-demand load (2026-09-23)

- Primary upstream check: EA source revision
  `3e00c3a1b97381bb28be89a35b856375e0629a08`, `Code/ww3d2/assetmgr.cpp`
  `Create_Render_Obj` loads the local and parent W3D when on-demand is enabled.
  `Code/ww3d2/agg_def.cpp` `Create_Render_Object` then calls `Load_Assets`
  again when that lookup returns null. The Vita full-port runtime and host
  route both explicitly enable on-demand loading. After the first targeted
  cache, Callgrind still attributed 38.8% of second-SAM instructions to W3D
  loading, reached through aggregate subobject attachment.
- Change: in full-port mode, skip `AggregateDefClass`'s direct fallback only
  while asset-manager on-demand loading is enabled; preserve it when disabled.
  The asset manager still attempts local/parent W3D and prototype lookup.
  No explosion, decal, damage, or script callback is skipped. The demo is
  unchanged. Source staging passes 205 ordered zero-fuzz patches and the
  edited aggregate object compiles for Vita ARM.
- Identical non-sanitized two-cycle host SAM smoke after both fixes: first
  SAM 0.441/0.461 s, second SAM 0.00055/0.00032 s. With the two original
  explosion definitions warmed and released before damage: first SAM
  0.354/0.143 s, second SAM 0.00052/0.00033 s. ASan/LeakSanitizer prewarmed
  route passed two cycles; first SAM 0.138/0.100 s, second 0.0011/0.0018 s.
  These are host wall times for isolated `Apply_Damage`, not complete frame
  times or a Vita performance claim. Both retail SAMs still fall from 100 to
  0 health in each cycle.
- Residual first-SAM Callgrind sample after warming: roughly 689k instructions,
  with original decal creation and explosion damage/collision prominent; W3D
  model creation is smaller than before. These original effects and damage
  cannot be dropped to satisfy a benchmark. This sample warmed only one
  random Twiddler choice; the full-choice preparation above removed its
  measured first-SAM host pause. Native frame-time acceptance still needs a
  candidate-matched replay.
- Decision: retain as a host-measured algorithmic fix, with acceptance pending
  original explosion/decal visuals, area-4/A10 completion, frame distribution,
  memory, and physical Vita comparison. No package/install was produced.

## M13 steady mesh submission: original WW3D and pinned vitaGL review (2026-09-23)

- Measurement: Dev194 M13 frames 5521-5640 submitted 17,002 meshes and
  47,194 draw ends. The 1-in-16 sampled mesh-boundary estimate is 2,128,032
  us over 120 frames (~17.7 ms/frame); draw ends account for an estimated
  225,728 us (~1.9 ms/frame). These are **CPU submission estimates**, not GPU
  timing. The sampled slowest mesh is `L00.WALL_BUSTED2` (3,569 us).
- Counter caveat from the original texture boundary: `texture_requests` counts
  filename-based `_Create_DX8_Texture`, while `texture_decodes/uploads` also
  count surface-backed texture creation. In Dev192 M13 frames 6000-6120,
  requests rose by only 3 but uploads rose by 131; this does **not** prove 131
  repeated DDS decodes or a retail archive cache failure. The existing
  aggregate counters cannot attribute those dynamic uploads to an owner.
- Source comparison: original EA `MeshMatDescClass::Peek_Texture` and
  `Get_Shader` retain per-polygon material ownership; no geometry or material
  shortcut is justified from these samples. The pinned vitaGL revision
  `6e7fe40292e8f1d10f9a94ff2cd2f4fb1ba452a5`, `source/ffp.c`
  (https://github.com/Rinnegatamante/vitaGL/tree/6e7fe40292e8f1d10f9a94ff2cd2f4fb1ba452a5), still
  performs FFP shader/state resolution and `sceGxmDraw` at `glEnd`; our indexed
  extension copies transient indices, so caller pointers are not retained.
  The dependency already uses `SKIP_ERROR_HANDLING`, shader cache, and compact
  unlit vertices. Upstream's documented optional draw/indices/texture speedhacks
  (https://github.com/Rinnegatamante/vitaGL/blob/6e7fe40292e8f1d10f9a94ff2cd2f4fb1ba452a5/README.md) explicitly
  carry crash, compliance, or visual-risk caveats and are deferred pending a
  fixed route A/B, rather than globally enabled for M13.
- Focused source change: untransformed `D3DTSS_TCI_PASSTHRU` UVs now submit
  the original S/T pair directly, avoiding the 4-component temporary and
  texture-transform path for every emitted vertex. Generated coordinates,
  projected transforms, missing UVs, and first-use diagnostics retain their
  existing paths. This is a candidate CPU-work reduction, not an accepted FPS
  gain. Renderer ARM object compilation passed; script-linked M13 SAM smoke
  still passes two ASan/LeakSanitizer cycles. No matching runtime A/B or visual
  comparison exists, so adoption for performance remains pending.
- Next evidence: same M13 route and camera/content window, before/after
  p50/p95/p99/worst, simulation/render/present split, mesh-boundary and draw-end
  estimates, texture upload spikes, memory high-water, A/V drift, visible
  original effects/NPCs, and SAM-to-A10-to-transition continuity. Physical Vita
  remains the acceptance target.

## M13 script-linked host sanitizer and WWMath layout (2026-09-23)

- Gap found: the prior M13 host harness did not link `Test_DLS.cpp`, so its
  120-frame pass could not validate the Area 4 controller that owns SAM
  destruction, A10 strike, dialogue, and mission completion timers.
- Change: link the original script unit and assert the retail M13 controller
  carries `MX0_Area4_Controller_DLS`. The first ASan run then reproduced an
  8-byte read from a 4-byte float in `WWMath::Is_Valid_Float`, reached from
  original vehicle physics. `Is_Valid_Double` had the same LP64/word-order
  assumption. A hash-guarded staged patch uses `memcpy` into `uint32_t` and
  `uint64_t` and the same exponent tests, without changing physics formulas.
- Verification: source staging passes 203 zero-fuzz patches; finite, signed
  zero, subnormal, infinity, and NaN host value tests pass; ARM syntax check
  passes. With `Test_DLS.cpp` linked, isolated retail M13 and tutorial M00 each
  complete two 120-frame host cycles under ASan/LeakSanitizer. The pre-fix
  M13 sanitizer stack and the fixed pass are retained locally under
  `build/host-m13-diagnostic/` and `build/host-a31-asan/`.
- Host-only SAM isolation: `M13_SAM_DAMAGE_SMOKE` applies the original
  `STEEL` warhead through `DamageableGameObj::Apply_Damage` after M13 load.
  Both retail SAM IDs, 1500015 and 1500016, drop from 100 to 0 health in two
  ASan/LeakSanitizer cycles with clean teardown and are now a canonical host
  regression. This tests object death and
  explosion boundaries, not the later `SAMS_DESTRUCTION`/A10 script state.
  Dev192's matched route had 1.84 s and 0.77 s simulation stalls near the two
  SAM losses but continued to A10 dialogue; its result does not prove a
  permanent SAM-death hang in the later Dev194 report.
- Decision: retain as a shared portability/correctness fix and stronger host
  gate. Do not attribute the Vita3K last-SAM freeze or any FPS improvement to
  it: the host route does not reach either SAM death or the A10 transition,
  and no matching Vita3K/physical frame-time comparison exists.

## Internal Dev195 M13 first-use preparation and recorder gate (2026-09-23)

- Measured lead: matching Dev194 frames 2040/5032 took 621/780 ms in render
  submission while 15/14 textures were decoded/uploaded. Frame 5678 took
  631 ms total, 613 ms simulation; `X0E_Obelisk.txt` created two objects in
  258/304 ms. The frame timer excludes later recorder flush I/O. Dev194's
  captured frames end at 5726 with both SAMs alive, so the reported last-SAM
  freeze is not localized by that trace.
- Change: prepare one fresh `X0E_Obelisk` and `X0E_AG_OrcaPart` instance at M13
  loading, consumed by the original `PhysClass::Set_Model_By_Name` path; prepare
  referenced original texture objects under a 32 MiB soft extra-residency cap.
  This shifts observed categories of first-use work toward loading but does not
  alter original script events, texture content, or effect spawn semantics.
- Diagnostic fix: checkpoint sidecars append deltas, replace on candidate reset
  and ring rollover, and avoid repeated directory creation. Cross-thread
  runtime-log writes are serialized; the owner thread alone writes the flight
  ring. A canonical host self-test now covers append, replacement, rollover,
  and owner-only log capture.
- Guardrail: an attempted SAM explosion recycler preload violated the existing
  fresh-effect source contract, which protects against previously missing
  explosions/trails. It was removed before the successful ARM compilation.
- Verification: recorder host test and ASan/UBSan pass; focused contracts pass;
  internal Dev195 ARM ELF compile/link and identity pass. No package, Vita3K
  installation/launch, same-route before/after, visual check, memory result,
  or physical test. The older isolated host M13 runtime completed two 120-frame
  load/teardown cycles but does not include `Test_DLS` SAM mission scripting.
- Decision: pending. Do not present a candidate as fixing lag or the freeze.
  Compare matching M13 frame-time median/p95/p99/worst, texture upload counts,
  X0E create time, resident memory high-water, complete SAM-to-transition
  behavior, and visible original effects before retaining these preloads.

## Dev194 runtime: synchronous flight-recorder amplification (superseded by internal Dev195 compile)

- Evidence: candidate-matched `A3.5-dev194` M13 telemetry covers frames 1-5726.
  It reports 40.1 average FPS; p50/p95/p99 26.5/96.5/160.6 ms; worst 2.43 s
  at startup. The last recorded frame is 5726 (41 ms; 24.8 ms simulation,
  16.2 ms render); no SAM destruction event or post-freeze callback was captured.
  Matching Vita3K logs show the flight recorder reopening events, frames, log
  tail and summary plus attempting `mkdir` every 2-3 seconds. The runtime calls
  full flush on each mission-progress change, each 120-frame checkpoint, and
  every frame above 250 ms. Full flush rewrote up to 4096 frame samples, 768
  events and 768 log lines synchronously on the campaign thread. This is a
  confirmed diagnostic cost and plausible self-amplifying stall source, not
  proof of the reported SAM freeze or the remaining ~25 ms steady workload.
- Evidence integrity: `campaign-flight-events.jsonl` ends its Dev194 records
  with a partial Dev192 JSON object and stale Dev192/Dev185 records. The
  available frame/runtime tail stops at frame 5726 with both SAMs present;
  it is not evidence for the subsequently reported last-SAM failure and must
  not be used to infer that callback's cause.
- Change: local recorder appends only newly recorded frame/event/log deltas;
  the bounded sidecars are replaced only at ring rollover or when recovering
  from a write failure. Full ring snapshots remain on fatal, clean exit, final
  and shutdown. Capture directory creation is no longer repeated per flush.
- Verification: four focused source contracts, strict host `-fsyntax-only`
  compilation with warnings-as-errors, and `git diff --check` pass. Pytest is
  not installed; the focused Python contract functions were invoked directly.
  No game build, Vita3K install/launch, runtime performance comparison, or
  physical test occurred. This change is not yet an accepted FPS improvement.
- Decision: retain as a diagnostic-overhead correction. Do not present a new
  build or claim 60 FPS/SAM-freeze resolution. Next integrate deeper measured
  render/simulation work and SAM-callback analysis before one candidate is
  prepared; compare matching M13 frame distributions and SAM progression.

## Dev194: prevent retained-instance reuse in the M01 opening sequence

- Evidence: candidate-matched Dev192 log records M13 original completion
  success at frame 8222 and normal selection of `M01.mix`. M01 initializes;
  first visible frame is 5.93 s (5.03 s simulation, 0.90 s rendering), while
  its intrusive per-object PostThink profiler accounts for 1.89 s over 443
  objects. At M01 frame 2, `X1H_Hover_Troop.txt` begins; the final complete
  records show cached instances consumed for `vxag_nod_heli`,
  `X1c_AG_xplosion`, `VxAG_X1Borca`, and `X1C_AG_Missile`. These names and
  event ordering match the first authored M01 beach-aircraft sequence in
  retail `M01.mix`'s `x1c_intro.txt`. The log terminates here; it does not
  identify the blocking function or prove these consumes caused the hang.
- Change: these four mutable animated models are now warm-only during M01
  preparation. Their prototypes are touched during loading, then the temporary
  instances are released; original cinematic commands still create fresh
  instances, attach them, and play authored animations. All other M01 retained
  preparation is unchanged. Dev193's deterministic sampled PostThink fix is
  also included.
- Verification: canonical host/sanitizer, 174 existing Python tests, original
  M00/M01 host runtime cycles, ARM, SELF/VPK identity, diagnostic bundle, and
  Vita3K install passed. Two focused instrumentation/M01 source tests passed
  directly after the build; they are now wired into the canonical suite for the
  next run. Dev194 VPK SHA-256
  `8b7ba2c0bcb8a57eaee978041ca47765807492b09d14329e6c0652e4da61c15c`.
- Runtime: Dev194 is installed but not launched. The user's Vita3K process was
  left untouched. This is a targeted lifetime hypothesis, not a verified M01
  freeze fix or performance improvement. Havoc rope-animation and finale
  double-image behavior were not changed.
- Decision: keep pending a matching Dev194 opening-scene capture, including
  whether `x1c_intro.txt` completes, the first NOD aircraft appears, and
  persistent progress reaches a stable M01 frame.

## Dev193: sampled PostThink object timing restored after preservation patch

- Evidence: Dev192's first M01 frame took 5.93 s (5.03 s simulation,
  0.90 s rendering). The PostThink recorder attributed 1.89 s to its 443-object
  pass, but made two process-time calls and object identity/name lookups for
  every eligible object. This instrumentation materially contaminated its own
  measurements; it is not evidence that the uninstrumented game spends 1.89 s
  there.
- Change: after the deterministic Dev190 preservation patch, verify the exact
  preserved `gameobjmanager.cpp` SHA-256 and reapply the exact guarded 1-in-16
  sample transform. Keep exact object counts; time and resolve identity/name
  only for sampled entries. Added a source regression preventing preservation
  from silently restoring per-object timing.
- Verification: focused test, all 174 Python tests, canonical host/sanitizer,
  original M00/M01 host-runtime checks, ARM/SELF/VPK identity, package hashes,
  diagnostics, and Vita3K installation pass. The installed receipt is
  `build/vita3k-backups/A3.5-dev193-setup-20260924T021712937253Z/`. VPK SHA-256
  `d373428f36dbbeb533e074464f6a72a0eea910cd522a851565b91284b4c0a8c9`.
- Runtime: Dev193 has not been launched because the user's Dev192 Vita3K
  session remains active. It does not directly alter M01 aircraft preparation,
  cinematic actor rendering, rope animation, or mission scripts. No freeze,
  animation, or frame-time fix is accepted yet.
- Decision: retain the sampling correction to produce less intrusive hotspot
  data. Compare same-route M13/M01 timing and inspect first-plane progress in a
  matching Dev193 run before drawing performance or correctness conclusions.

## Dev192: campaign log sync overhead and truncated records (2026-09-23)

- Hypothesis: synchronizing the persistent runtime log after every emitted
  line adds avoidable storage stalls on the campaign thread and may amplify
  frame-time spikes; the Dev190 log also ends inside a 768-byte-truncated
  performance line shortly after frame 7200.
- Change: campaign appends now defer storage synchronization until explicit
  startup/reset, each 120-frame flight checkpoint, fatal capture, and final
  flush. Campaign line capacity is 2048 bytes. The M00 demo retains its
  existing per-line sync and 768-byte capacity.
- Limits: the available log termination and freeze are correlated only by
  proximity in the reported mission; they do not prove storage sync caused the
  freeze. A larger line buffer does not eliminate all I/O cost. User saves and
  game data are untouched.
- Verification: five focused contracts, canonical host/sanitizer, 174 tests,
  repeated original M00/M01 host-runtime cycles, ARM, SELF/VPK identity,
  diagnostics, and Vita3K installation pass. The candidate is installed but not
  launched because the user's Dev190 emulator process was active. VPK SHA-256:
  `776f7fd028b666a489323be375524f2c87abd9595d4147cb603c7a2ee12e30a2`.
- Decision: retain as a candidate pending a matching M13 route. Compare complete
  checkpoint records, log tails, frame percentiles, and GPS-lock progression;
  accept performance only from same-route runtime measurements.

## Dev191 tracked-vehicle UV time-unit correction (2026-09-23)

- Evidence: `LinearOffsetTextureMapperClass::Set_UV_Offset_Delta` converts the
  supplied rate from seconds to a per-millisecond increment, and `Apply`
  integrates it using elapsed milliseconds. `TrackedVehicleClass::Render`
  supplied distance accumulated between render calls as if it were a
  per-second rate, multiplying the result by frame duration a second time.
- Change: convert the measured world displacement to distance per second using
  elapsed engine milliseconds; skip a fabricated first-render displacement and
  reset sample history when a different model is installed. This preserves the
  original mapper and render ownership.
- Verification: 2 source contract tests pass; canonical host/sanitizer, 173
  tests, M00/M01 host runtime, ARM/SELF/VPK identity, diagnostics package, and
  Vita3K install passed. VPK SHA-256
  `4d1c39b3fa9da16fb9a352cb1fab28445e46c4e10944c3abbb10dff0b11ed4eb`.
- Runtime: Dev191 is installed but not launched. Tread animation, frame-time
  improvement, and campaign behavior are unverified; this fix cannot explain or
  claim resolution of the Ion Cannon freeze, NPC reload cadence, or mission lag.
- Freeze lead from the Dev190 log: the 1596 ms maximum belongs to startup frame
  1 (1037 ms simulation, 559 ms render), not CON012. Frame 6467 later took 1322
  ms, dominated by simulation (1309 ms); frames 6760-6762 each took about 520 ms
  across simulation and render. `MX0_A04_CON012` begins at frame 7168 with
  `MX0_A04_CON011` still active near completion; the log ends mid-record shortly
  after frame 7200. This does not establish a conversation-manager fault or
  report the freeze's last executed function. The mixed flight bundle is invalid.
- Decision: retain the unit correction for candidate testing; require matching
  runtime observation of moving tank tracks before accepting the tread issue as
  fixed.

## Dev190 measured regressions and corrective candidate (2026-09-23)

- Runtime identity: the installed Dev189 candidate's own persistent log
  identifies `A3.5-dev189`; its package hash matches the recorded installation.
  The run completed M13, transitioned into M01, and logged M01 through frame 5.
- M13 evidence: at frame 6000 the recorder reported 35.747 average FPS,
  p50/p95/p99/max frame times of 32.4/206.4/384.7/2486.1 ms. A 2.49 s
  simulation stall occurred at frame 5810. One authored cinematic `Create_Object`
  command took 324.6 ms; other logged object-create commands took 177-275 ms.
  This points to command/object creation bursts, not mesh submission alone.
- M01 evidence: frame 1 took 5.66 s (4.82 s simulation, 0.84 s rendering).
  Its `Post_Think` pass logged 1.72 s over 443 objects. The diagnostic called
  the process timer twice for every object, so this measurement was heavily
  intrusive and cannot be accepted as uninstrumented game cost.
- Behavior evidence: the two M13 engineers were registered and alive in actor
  snapshots at frames 2880-3600, and their positions changed after the intro.
  This does not prove they rendered correctly. `GDI_RocketSoldier_0` id
  1500000039 remained at one position with zero velocity and
  `human_state=ANIMATION` across the intro and subsequent frames; its action
  became inactive at frame 2280 while that state persisted. This isolates a
  scripted-animation lifecycle defect but does not yet identify its authored
  stop/movement command.
- Change under test: remove the campaign-only explosion-recycler spawn route
  and prepared volatile projectile/particle-emitter reuse, preserving original
  fresh-create/reset/lifetime semantics. Reduce per-object process-time calls
  to a rotating 1-in-16 sample. Register the previously staging-only direct
  track-name matcher and NaN target-box guard as source-anchored patches.
- Decision gate: canonical host/sanitizer/ARM/VPK and Vita3K installation must
  pass first. Performance, A/V sync, visible explosions/trails, engineer
  presentation, rocket-soldier behavior, treads, and the M01 aircraft freeze
  remain runtime-unverified until a matching Dev190 run. The M13/M01 run facts
  above are user runtime evidence, not a Dev190 before/after result.
- Candidate result: canonical build, 173 host tests, retained M00 runtime,
  package identity/closure, and Vita3K installation all passed. VPK SHA-256 is
  `e7ece5f02d71709a0d681777c6d74e9dfac8f4011267bf66358018e0146a8219`;
  installation receipt is
  `build/vita3k-backups/A3.5-dev190-setup-20260923T234508866640Z/setup-receipt.json`.
  Vita3K was already open; this candidate was not launched. Dev190 route metrics,
  visible effects, engineers, rocket-soldier behavior, tread animation, and the
  M01 plane-arrival stall therefore remain unverified.
- Decision: keep sampled `Post_Think` timing and original fresh effect-spawn
  semantics because they remove per-object timer pressure and avoid custom
  reuse paths implicated by missing visuals. Keep direct track-name matching
  and invalid HUD projection rejection as candidate fixes, not accepted runtime
  fixes. Do not claim an overall frame-time win without a matching fixed-route
  before/after capture.

## Dev189 source/build closure (2026-09-23)

- Hypothesis: two remaining avoidable sources of burst cost are timed
  explosion visuals that were not connected to the reproducible build patch
  registry, and unconditional Vita process-time queries on every mesh and draw
  end. The Dev186 recorder attributed about 13.9 ms/frame to the mesh boundary,
  but its sidecars are corrupt, so the value is a lead rather than an accepted
  baseline.
- Change: register the original `EffectRecyclerClass` preparation/spawn/reset
  integration as a zero-fuzz source patch; sample process-time calls at a
  deterministic 1/16 stride while retaining exact event counts; validate
  candidate identity and monotonic timing before profiling flight bundles.
- Guardrails: no cinematic/AI/objective skips, no gameplay behavior forced,
  and no GPU-time inference from CPU boundary timing. Estimated total sampled
  microseconds scale each observed sample by 16 and are an estimate; sample
  count and raw sampled total are emitted too.
- Verification: patch reconstruction and source contracts, canonical host and
  sanitizer suite, M00/M01 original host harnesses, ARM/SELF/VPK identity,
  and diagnostics packaging pass. Candidate was not installed or launched.
- Decision: retain as a candidate implementation; do not call the recycler an
  in-game win or the timer sampling an FPS gain until a valid same-route runtime
  A/B confirms frame percentiles, effect correctness, and actor behavior.

## Dev188 build closure (2026-09-23)

Canonical host/sanitizer, 171-test, ARM, SELF/VPK, identity, and diagnostics
packaging gates pass. VPK SHA-256 is
`7dd9b959529e050f3d8b1b62930447867e874dcfa3252ce2f2caad64efc1978a`; ELF
SHA-256 is `dc8a26aa6c933c20d44f38bd8ec386b2106e35a537bb4c20d9755bd8d4663e5b`.
The candidate was not installed or run, so the explosion-recycler restoration
and timing-sample reduction have no runtime A/B result yet.

## Dev187 invalid HUD geometry and prefixed tread names (2026-09-23)

- Hypothesis: the new early M13 freeze is being triggered or amplified by NaN
  target-box coordinates submitted after a target enters a destroyed or
  transition state; static treads may use prefixed mesh names outside the
  original dotted-name assumptions.
- Evidence: Dev186 runtime ends at frame 3720 after 64 HUD diagnostics include
  repeated `clip_top=(-nan,-nan)` and `box=(-nan,-nan,-nan,-nan)`. The same
  frames still list `GDI_Engineer_0_B` in the actor registry, so disappearance
  is not object deletion at that point. The existing matcher only recognized
  exact `V_TRACK-*`/`V_TREAD-*` prefixes.
- Change: reject invalid projected target boxes before adding Vita 2D geometry;
  scan full mesh names for prefixed `TRACKL/TRACKR`, `TREADL/TREADR`, and
  separator variants.
- Guardrails: no mission/objective/AI shortcut, no actor deletion, no renderer
  replacement, and valid target geometry remains unchanged.
- Decision: adopt for Dev187; retain only if the next run shows no NaN target
  submissions and a reduction in the reported freeze/tread failures.

## Dev186 track animation and Vita mapper-state cache (2026-09-23)

- Hypothesis: part of the remaining vehicle/effect cost is avoidable repeated
  Vita GL texture-matrix submission, while static treads are a separate naming
  mismatch rather than a missing original animation path. A tighter cinematic
  command budget should prevent authored bursts from monopolizing simulation
  long enough to let audio drift.
- Evidence: Dev185 recorder showed M13 render spikes of 0.53 s and simulation
  spikes up to 1.90 s; M01 frame 1 was 6.336 s (5.356 s simulation). The
  tracked-vehicle code only searched after `.` and therefore rejected direct
  retail names such as `V_TRACK-L`/`V_TREAD-L`. The Vita texture-stage boundary
  performed GL matrix setup for every identical mapper state.
- Change: accept direct track mesh names; cache per-stage transform/flags and
  skip identical Vita GL matrix work; reduce full-port campaign cinematic
  batches from 12 ms/4 commands to 4 ms/2 commands before yielding.
- Guardrails: original mapper, render ownership, track UV updates, cinematic
  command order, AI, collision, objectives, audio callbacks, and progression
  remain intact. Cache is only at the platform boundary and does not reuse
  volatile render objects.
- Evidence retained: focused source contracts, ARM/SELF/VPK identity, and
  Vita3K install PASS. Runtime A/B and visual/audio acceptance remain pending.
- Decision: adopt for Dev186 as a bounded, measurable candidate; keep or revert
  after the same M13 ambush/tiberium/Ion and M01 beach/ladder route is captured.

## Dev185 retained cinematic/effect physics models (2026-09-23)

- Hypothesis: Dev184's remaining M13 ambush/Ion and M01 beach stalls are not
  solved by warm-only create/release because the expensive render-object
  construction still happens when scripted physics models are first attached
  during live cinematics.
- Evidence: Dev184 runtime logs show `PhysClass::Set_Model_By_Name` taking
  about 2.57 s for `X0F_AG_EFFECTS` from `X0F_Harvester.txt` and about 2.85 s
  for `X0D_AG_Explode` from `X0D_A10_Crash.txt`. The flight recorder shows
  M01 frame 1 at 6.16 s, including 5.21 s simulation and 0.94 s render, right
  after warm-only preparation and at the user-reported beach plane/vehicle
  freeze.
- Change: Allow duplicate retained preparation slots, retain only selected
  scripted M13/M01 cinematic/effect aggregate render objects during loading,
  and consume them only in `PhysClass::Set_Model_By_Name` before falling back
  to original `WW3DAssetManager::Create_Render_Obj`.
- Guardrails: The earlier Dev181 broad cache remains rejected. Dev185 does not
  consume prepared render objects in bullets or surface effects, does not skip
  cinematic commands, does not force objectives, and does not alter AI,
  collision, animation semantics, or mission progression.
- Evidence retained: direct M13/M01 preparation assertions PASS, Dev184
  animation action completion contract PASS, development checkpoint PASS,
  campaign profile defaults PASS, 158 focused fast contracts PASS, ARM/SELF/VPK
  identity PASS, Vita3K install PASS.
- Decision: Adopt as the next runtime candidate because it targets measured
  multi-second live creation stalls while preserving Dev182's volatile-object
  safety boundary. Runtime acceptance is pending M13 ambush/tiberium/Ion and
  M01 beach evidence; no physical performance or A/V-sync acceptance is claimed.

## Dev182 volatile render-object warm-only correction (2026-09-23)

- Hypothesis: Dev181's retained live render-object cache moved first-use work
  into loading, but reusing those live objects for original cinematic real
  objects, missiles, explosions, trails, and particle emitters can age
  one-shot animation/particle state and corrupt actor/effect presentation.
- Evidence: The Dev181 user run and flight recorder reached M13 completion and
  M01, but user-observed regressions included disappearing helicopter
  engineers, the ambush rocket soldier walking in place, severe M13 ambush
  audio/video drift, and an M01 ladder freeze. Runtime logs show the live
  prepared cache being consumed during scripted creation, including
  `vxag_nod_heli`, `X1c_AG_xplosion`, `VxAG_X1Borca`,
  `X0Z_Orca01_Traj`, `X0Z_Orca02_Traj`, and `X0Z_Effects`.
- Change: Keep M13/M01 load-time model preparation, but immediately release
  created render objects after warming the WW3D asset/prototype path. Remove
  Vita-only prepared-object consumption from physics model assignment, bullets,
  and surface emitters so runtime objects are fresh original instances.
- Risk: This may reintroduce some runtime first-use cost compared with Dev181
  for objects whose prototypes were not fully warmed by create/release. It
  intentionally rejects reusing live volatile objects as unsafe.
- Evidence retained: focused source contracts PASS, 156 fast contracts PASS,
  ARM/SELF/VPK identity PASS, Vita3K title install PASS. No runtime A/B has
  been performed yet.
- Decision: Adopt as a correctness correction for Dev181's unsafe optimization.
  M13 ambush/Ion performance and M01 ladder/plane behavior remain pending
  runtime verification; no physical performance acceptance is claimed.

## Dev159 persistent runtime-log handles (2026-09-22)

- Hypothesis: Vita3K console/file-open flood from per-record runtime-log
  open/sync/close contributes measurable overhead in the M13 intro run.
- Change: retain file handles for both `A30_Vita_Log` and the legacy
  `Vita_Append_A22_Runtime_Breadcrumb` path while preserving per-record sync.
- Evidence: `campaign-dev159-persistent-all-logs-m13-installedtitle-1`
  compared against the valid Dev158 installed-title evidence.
- Result: runtime-log open records fell from 52 to 2 and total
  `export_sceIoOpen` console records fell from 1061 to 888. Dev159 reached
  frame 720 with 15.266 FPS, but frame 720 p95 remained 178292 us and frame
  703 still spiked 564717 us.
- Decision: keep as a diagnostics-overhead reduction, not a campaign
  performance acceptance. Continue with measured render/scene traversal and
  residual simulation spikes.

## Dev147 campaign preparation and MSAA (2026-09-21)

Source request: `/mnt/e/Renegade_Vita_Performance_Prompt.md`, "Execution prompt".
Dev148 M13 cinematic-stall continuation (2026-09-22): duplicate WW3D sync
and a separate camera-wall-clock experiment did not fix the render stall; the
latter disrupted authored actor sequencing. Both are reverted. The original
`TimeManager` clamps simulation time after a long render frame while audio
continues in real time, so eliminating the render stall is still necessary.
No audio-sync or performance fix is accepted.

An M13 loading-only referenced-texture prewarm prepared 183 textures in a
diagnostic ARM build. Its Vita3K/OpenGL run had zero texture requests through
frame 240 versus 39 in the prior object-timing probe, but by frame 480 it
reached p50/p95/p99/worst 100.5/275.9/389.2/13769.6 ms and 1 new texture
request. The earlier probe at frame 480 had 64.4/107.8/142.7/2482.1 ms.
These are not fixed-input repeats, but the severe stall persisted despite
eliminating early uploads. The prewarm was rejected and reverted. Evidence:
managed AppData `campaign-dev148-textureprep-m13-1` receipt, status
`TIMEOUT_UNASSESSED`; no physical-Vita measurement.

Follow-up source/evidence check: the production mesh boundary still feeds
vitaGL immediate-mode attributes for each original mesh/material batch, then
calls the project-specific indexed end path. At frame 480 the diagnostic
counter had about 29,539 mesh submissions and 2.53 million triangles
cumulatively; texture prewarm did not change this work. The isolated
texture-prewarm emulator stdout contained 13 `getstat`, 5 `open`, and 4
`mkdir` warning records, not a contemporaneous high-volume error flood.
These facts do not yet distinguish CPU attribute submission, shader first-use,
GPU queue backpressure, or Vita3K host-driver stalls. Next experiment must
separate those costs within the same frame without per-object disk logging;
do not apply another clock or texture-cache change as a stall fix.

Dev148 bounded mesh-boundary probe: a full-port-only ARM diagnostic build
measured each original mesh submission and indexed draw completion in memory,
logging one aggregate per 120 frames. In the isolated M13 Vita3K/OpenGL run,
frames 361-480 accumulated 6.46 s across 10,382 mesh submissions, but only
0.19 s across 25,450 indexed draw completions. The slowest individual mesh
was 371 ms; its draw completion was not the long operation. The run's frame
480 p50/p95/p99 was 58.7/93.5/282.5 ms, with 2.19 s worst from startup.
Evidence: managed AppData `campaign-dev148-meshboundary-m13-1`; candidate
SELF SHA-256 `4d55f724ae94e1eb9eb7d8281945b29d05c3bce1e140bf94a3d6907497ede4eb`.

A following full-port-only repeated-color suppression candidate compiled and
ran once against the same direct-entry route. By frame 720 it still had a
6.91 s worst frame (p50/p95/p99 82.5/377.8/471.6 ms); the indexed draw-end
maximum was 0.13 ms in frames 601-720. Differences in scene timing/object
counts prevent claiming an aggregate CPU win. The color change was rejected
and reverted; no audio-sync or 60 FPS improvement is accepted. Evidence:
`campaign-dev148-colorcache-m13-1`; candidate SELF SHA-256
`ab691c1d6f7f64a2b01073aecbaff0f7f28d42116b81f9d60da36d871900269c`.
Both runs timed out unassessed and do not prove physical behavior. The 6.91 s
frame exceeds the maximum individual mesh time by orders of magnitude, so
the next bounded probe must distinguish scene traversal, material/state
setup, and other backend calls rather than assuming indexed draw completion.
After reverting the color experiment, the ARM/package rebuild reproduced the
mesh-timer candidate SELF SHA-256 exactly; five mission-completion contract
tests passed. This is only diagnostic build consistency, not gameplay or
performance acceptance.

Separate isolated Vita3K/OpenGL Dev148 M13 probes measured foreground
`CombatManager::Render` as the slow phase. A timed frame at ambush frame 667
spent 1.290 s in `WW3D::Render(COMBAT_SCENE)`, including 1.287 s in
`scene->Render`; its world-space list took 0.977 s and dynamic list 0.305 s.
Another run observed 1.107 s in `scene->Render` at frame 726. `Flush`,
background, dazzle, and HUD were not the dominant phases. Per-object threshold
logs identify distinct original models (for example `MX0_BASEWALL` at 0.336 s
and `X0E_OBELISK_GD` at 0.307 s), but do not prove shader compilation,
texture upload, geometry cost, or driver synchronization as the cause. No
render policy change is adopted. Evidence: managed AppData isolated
`campaign-dev148-*` receipts; runtime status `TIMEOUT_UNASSESSED`, not hardware
acceptance. Development-only object probes were removed after diagnosis.

These are isolated Vita3K/OpenGL M13 diagnostic direct-entry observations, not
physical-Vita acceptance or a fixed-input three-repeat benchmark. The route
includes the authored intro with no synthetic movement. The same retail data
tree was used; shader/cache warmth and scene timing may differ between runs.

| Experiment | Preparation | Frame 600 FPS; p50/p95/p99/worst (ms) | Frame 600 simulation/render CPU (ms); clock drift (s) | Decision |
| --- | --- | --- | --- | --- |
| No dependency preload, 4x MSAA | none | 14.51; 66.5/142.2/145.9/3649.8 | 21.82/47.09; 5.69 | Comparison baseline only |
| Original global + mission `.dep`, 4x | original loading phase | 7.33; 23.3/282.1/513.9/15804.3 | 69.89/66.61; 28.05 | Rejected: severe late hitch and clock loss |
| Mission `.dep` only, 4x | 9.52 s before threaded map load | 16.96; 79.8/212.9/279.1/2212.7 | 15.12/43.84; 3.60 | Provisional: better early drift, late hitch remains; repeat and physical test required |
| Mission `.dep` only, MSAA off | 8.36 s before threaded map load | 12.09; 87.4/203.0/239.3/7039.2 | 34.32/48.42; 10.62 | Rejected for public default; 4x retained |

The original simulation stage timer places nearly all measured simulation CPU
time inside `CombatManager::Think`, which includes scene/render work; it does
not establish GPU time. Later mission-only runs reach a roughly 6.86-7.04 s
single-frame hitch and 14+ s clock drift. Audio uses real time while the
original simulation clock is capped after long frames, a plausible mechanism
for the observed desync, not yet a proven root cause. Do not solve this by
changing mission-script timers or forcing audio clock changes. Next experiment:
bounded frame-event capture around the late hitch, then fixed-route repeated
M00/M13 A/B on physical Vita before native acceptance. Diagnostic receipts:
managed AppData `campaign-dev147-{profile,preload,missiononly,msaa-off}-m13-1`.


Current continuation: Dev127 implemented measured CPU-work reductions and
Dev128 integrated native DDS chains; their reports supersede older pending
implementation entries below. Physical performance adoption remains open.
Dev134 is in canonical validation, with no physical test requested or performed.

| Current route | Evidence and candidate action | Remaining acceptance |
| --- | --- | --- |
| Discarded textured-character RGB | Production path calculated lighting then submitted white RGB. Dev134 retains diffuse alpha and first diagnostics while skipping the discarded calculation. 192000 full-color, 96000 submitted-skin and 15360 alpha cases pass; production draw ordering/state and sanitizers pass. Fixed host median/p95/p99/worst 164.5/221.1/317.0/317.0 -> 19.6/21.8/29.9/29.9 us; same scratch high-water. | Candidate implementation; ARM/canonical closure active. Matching native visual and physical fixed-route frame-time/memory results pending. See DEV134_SKIN_RGB_WORK.md. |
| Native YUV movie sampling | Actual Bink inputs are 800x600 limited-range YUV420; pinned VitaGL/GXM supports planar CSC textures. At unchanged 320x240, packed payload is 115200 rather than 307200 bytes. | Prototype pending transactional GPU replacement, plane/stride tests, color comparison and native timing. See DEV134_NEXT_RENDER_ROUTES.md. |
| Persistent geometry and render handoff | Original mesh/UV/color/user-lighting arrays expose mutable pointers without generations; direct mesh submissions bypass DX8 buffers. | Requires original mutation/lifetime tracking or a validated immutable snapshot and GPU retirement. Pointer-only caching is not safe; route remains open. |

Earlier ledger entries follow as historical hypotheses, not current implementation
status. Host gains never establish hardware FPS.

This ledger accepts changes only with a fixed content hash, camera/input replay,
settings, build mode, p50/p95/p99/worst frame timing, CPU-stage timing, memory
high-water, and visual/correctness comparison. The frozen A3.2-dev1 data is a
diagnostic baseline, not an A/B result for the corrected source.

| Hypothesis | Evidence | Proposed change | Correctness risk | Benchmark / decision |
| --- | --- | --- | --- | --- |
| The project needs explicit 60/50/30/20 FPS gates before optimizing larger M00/M01 scenes | User target is 60 FPS top-end, less than 50 FPS undesirable, and 30/20 FPS unacceptable for gameplay; prior tooling only exposed 16.7 and 33.3 ms slow-frame counts | Capture comparison now reports pacing tier plus 16.7/20.0/33.3/50.0 ms slow-frame counts and percentages; runtime logs now emit p99 and all four slow-frame bands | None to runtime behavior; reporting-only until built | **Adopted as evidence contract**; no performance gain claimed until matching physical A/B captures exist. |
| Existing renderer state cache cannot be tuned responsibly without knowing skip/applied ratios | Dev84 and A3.2 data show high cumulative state/bind counts, but do not distinguish unavoidable material transitions from redundant platform calls | Add counters for texture bind, sampler, stage-enable, combiner, and render-state skips in renderer logs, state.json, and frames.csv | Low; counters are diagnostic and preserve current state ordering | **Prepared, unbuilt**; use next fixed-route capture to decide whether cache expansion, call removal, or a different renderer path is justified. |
| CPU-side projected normal meshes lose homogeneous W and expand indexed triangles | A3.2-dev1 frame 2400 has render 18.938 ms, 0 indexed submissions; source inspection found CPU perspective division in the normal path | Preserve GPU model/view/projection W (implemented for correctness); evaluate indexed/buffered submission separately | Projection, clipping, UV interpolation, ordering | Correctness repair is ARM-built; performance decision **deferred** until corrected physical capture and visual checkpoints exist. |
| Immediate-mode expanded triangles cause avoidable vertex/submission work | Existing renderer still expands normal mesh indices; no post-fix measured cost split | Prototype a bounded indexed/buffered backend only behind a renderer switch | Mesh offsets, FVF translation, transparency ordering, VitaGL behavior | **Deferred**; require M00/M01/City replay A/B and screenshot fingerprints. |
| Texture/state churn dominates render CPU time | Failed log has 216,621 cumulative binds and 16,800 changes by frame 2400; values are cumulative, not per-material root cause | Add first-use state/resource evidence, then reduce redundant binds only where ordering permits | Alpha/depth/material semantics | **Deferred**; no batching or sort change without material-state capture and A/B. |
| 4x MSAA / fill rate harms pacing | A3.2 startup configuration used native 960x544 triple buffering and 4x MSAA; no controlled device comparison exists | Benchmark MSAA, resolution scale, and frame cap as independent profiles | Visual quality and image correctness | **Deferred**; needs physical fixed-route captures. |
| Deferred no-output audio boundary performs repeated work | Frozen log has 282 repeated messages | A3.5 rate-limits diagnostics and retains a stateful boundary without synthetic sounds | Original audio lifecycle | **Deferred** for performance; no post-fix timing evidence. |
| vitaGL's default 16 MiB system-RAM reserve leaves too little non-pool memory during M00 static-object creation | Physical A3.5-dev5 diagnostic samples at objects 0, 25, 50, 75, 100, and 108-116 were identical: system user free 16,777,216 bytes; CDRAM/phycont free 0; vitaGL RAM/VRAM/slow/all free 54,998,160 / 80,124,896 / 27,262,336 / 162,385,392 bytes | Consider a larger reserve only after direct internal-heap/high-water evidence identifies pressure | Reduces renderer pools; may move rather than fix exhaustion and can regress textures/geometry | **Rejected as the immediate object-116 fix**: no measured pool consumption across the stall window. Internal heap pressure remains unmeasured, so pool tuning is deferred. |
| M00 scene pre-warm repeats full original scene rendering and loading-overlay viewport transitions after assets are already resident | Guarded Dev84 physical log: 60 M00 pre-warm frames took 11,489 ms, with 22 resident textures, 23 binds, 0 uploads, 1,515 cumulative backend errors at its completion; the run then reached original M00 control | First add phase-separated timing for original scene render, original loading overlay, resolution/presentation changes, texture work, and forced delay; only then benchmark a reduced warm-frame budget or convergence-based stop against the same fixed M00 camera/content route | Reducing warm coverage can reintroduce shader/texture compilation hitches or change original loading presentation ownership | **Deferred**: the returned run includes later un-attributed physical input, has no fixed replay/camera identifier or p99, and has no A/B capture comparison. No scope, frame budget, or render behavior has changed. |
| Steady M00 pacing is limited by renderer state/bind churn | Guarded Dev84 physical frame-480 summary: p50/p95 ordinary frame time 33.344/48.957 ms, 431/480 frames over 33.3 ms, 975,308 cumulative state changes, 139,350 texture binds, 75,956 meshes, 3,291,682 triangles, and zero current backend errors | Record state-change categories and redundant-call skips in a fixed M00 camera replay; reduce only proven duplicate platform calls while preserving original material/depth/alpha/fog ordering | DX8 material, alpha, depth, fog, texture-stage, and viewport semantics; sorting or batching would exceed this investigation | **Deferred**: current evidence establishes a cost signal but not a causal category or controlled A/B result. No cache, batching, renderer-profile, or quality setting has been adopted. |
## Dev149 M13 ambush freeze attribution (2026-09-22)

The earlier scene-render hypothesis did not explain the repeated multi-second
ambush frame. In isolated Vita3K/OpenGL M13 direct-entry runs, Dev149 bounded
timers placed a 6.997 s frame in simulation (6.964 s) rather than render
(33.6 ms); Combat Think then attributed a matching 6.285 s frame to its post
phase (6.248 s). The final matching candidate captured frame 633 at 6.778 s,
with 6.740 s simulation and 37.6 ms render. `GameObjManager::Post_Think`
took 6.701 s; a single original object callback, ID `1500000007`, took
6.700 s. Observer deletion and pending script destruction each took about
1 us. This is CPU process-clock timing, not GPU timing. The object definition
and inner operation remain unverified, so no performance fix is adopted.

Evidence: managed AppData `campaign-dev149-postsplit-m13-3` and
`campaign-dev149-postowner-m13-2` Vita3K receipts/logs; final diagnostic
SELF SHA-256 `d4035771f2820779c6e33604fcd83d016287213ec433a43d6fcb8f59644ad482`.
The final run timed out unassessed, not physical acceptance. Next experiment:
record the object's definition and split its original post-think callback
around animation completion/observer dispatch and resource requests; then
apply a load-time or boundary fix only to the confirmed operation. Fixed-route
before/after frame p50/p95/p99/worst, clock drift, visual/script sequence,
and M00 regression are still required before accepting any optimization.
Dev150 narrowed the same M13 event to original `Test_Cinematic` slot 19,
`X00_AG_Explode` in unchanged M13 retail control text. Within the timer's
6.169 s, object allocation was 0.377 ms and `Commands->Set_Model` was
6.166 s. The original latter path creates a WW3D render object by name and
installs it into the physics object/scene. A loading-time creation/release
of this exact model is now a testable preparation hypothesis, not an accepted
fix; it may merely move cost or fail to remove scene-notification cost.
Evidence: managed AppData `campaign-dev150-slot19-m13-1` matching
SELF `1ba9212ececdb4406e4e6dccb59da0740c12444e1392b6deb6296dbf0136493a`.
Dev151 tested the exact loading-time WW3D object pre-create/release hypothesis.
In the isolated M13 Vita3K/OpenGL route, it added 5.885 s to loading and the
live `Set_Model("X00_AG_Explode")` still took 6.005 s (Dev150: 6.166 s).
This is **rejected**: no demonstrated live improvement and greater total
cost. It suggests a per-instance or scene-installation cost rather than only
first prototype load, but that is an inference, not a proved root cause.
Evidence: managed AppData `campaign-dev151-modelprep-m13-1`, matching
SELF `c7c65ef3001f21ace248b68d3963dc7b0e6b61df262f69eabbb1c8721cae025d`.
Dev152 removed the rejected pre-create and split the original physics setter.
In the same M13 route, `WW3DAssetManager::Create_Render_Obj` consumed
6.084 s, while `PhysClass::Set_Model` scene installation consumed 39 us and
reference release 1 us. Thus the repeated per-instance asset-manager create,
not physics scene notification, owns the stall. Whether prototype creation,
nested child requests, or on-demand file I/O dominates is still unmeasured.
Evidence: managed AppData `campaign-dev152-physmodel-m13-1`, matching SELF
`ce01e50e2cf93e273cacfdb91ab3005a9b29f2c94405c47d56964dbabf1307f3`.
Dev153 split the asset manager: `X00_AG_Explode` had an existing prototype
whose resulting object has HLOD class ID 25; lookup 4 us, load phase 1 us, `proto->Create()`
6.123 s. No nested child call exceeded 100 ms in the bounded trace.
Repeated on-demand file loading is not the immediate 6 s cause. The original
prototype's inner work remained to be timed; no optimization is accepted.
Evidence: managed AppData `campaign-dev153-assetdepth-m13-1`, matching
SELF `d73dfcfcd3f25df0c3d889b5472382e49188631dba7f6ac21f363bb96d24e225`.
Dev154 identified the actual prototype as an aggregate, not an HLOD or HModel
prototype. `X00_AG_Explode` has 91 child render objects; in the matching M13
run their creation consumed 6.634 s while attachment consumed 0.207 ms.
The base model took 0.184 ms. Repeated bounds updates during attachment are
therefore not the freeze cause; no performance change is accepted. Next test
is an assembled retained template with fresh clones, compared against this
same route and M00. Evidence: managed AppData `campaign-dev154-children-m13-1`,
matching SELF `e89f3402e43ac431400cea0a6cdfcc6127114f74b0d161316227e07ef830e77d`.
Dev155 retains one fully assembled original `X00_AG_Explode` aggregate
template at M13 loading and returns fresh `Clone()` instances thereafter.
In final-hash M13 Vita3K/OpenGL evidence, preparation cost 8.268 s and the
first live rocket's original script `Set_Model` cost 9.016 ms versus Dev154's
6.638 s. This is an adopted event-local win, not an overall 60 FPS result.
Final-hash M13 frame-480 cumulative p50/p95/p99/worst remained
101.4/328.5/378.4/2559.1 ms; route frame distributions are not directly
comparable because the bounded runs reached different content. Template
memory high-water and physical visual/audio result are unmeasured. Full-port
M00 direct entry reached frame360. Evidence: managed AppData
`campaign-dev155-final-m13-1` and `campaign-dev155-final-m00-1`, SELF
`980640b313ccca8a9dde948497296ee0681b6e3122f226a903aa7d721f8fc96f`.
Dev156 extends retained aggregate templates to measured M13 `ag_rocketl`.
Final-hash live clones took 162 and 81 us versus Dev155's roughly 101-151 ms
per create. Loading preparation added 134 ms. An `ag_fiery_ex06` attempt did
not enter the aggregate path and was removed before the final build. This is
an adopted event-local win only: final frame-480 p50/p95/p99/worst were
90.3/412.9/449.4/2846.0 ms, so overall performance did not improve cleanly.
Evidence: managed AppData `campaign-dev156-final-m13-1`, matching SELF
`f738f786a2dabe07cb701e77b14a436494f1bb32de981c297a722766a2192001`.

Dev157 adds a separate full-port-only retained HLOD template for
`ag_fiery_ex06`, the non-aggregate fiery effect observed after Dev156. In
managed AppData `campaign-dev157-fiery-hlod-m13-1`, loading preparation took
92.263 ms and no later `ag_fiery_ex06` slow-create record appeared. This is
only a narrow event-local improvement. The same route still measured frame-720
average 18.744 FPS with p50/p95/p99/worst 44.3/138.0/148.6/1928.0 ms, and a
later frame 784 cost 642.050 ms. Audio stats still reported
`11-ambient beach.mp3` as the active stream through the intro; that filename is
present in `M13.mix`, so this is not proven cross-map leakage. The remaining
accepted blocker is route-level renderer/scene traversal and audio timing under
frame starvation, not this individual HLOD create. Evidence: matching SELF
`de39b87f8e55c616891835db8f6f35013e93891ff18e3cbf80d4b89f48a4f714`, runtime
SHA-256 `f1ed16493bb4c8a885949091ccdd003272f16eea5ea5f1fad7d7ce5600909986`.
# Dev201 Glacier texture and text replay (2026-09-27)

Dev200 Glacier showed `l02_ice.tga` source fallback and checkerboard binds;
Dev201 scopes user-retail M02.mix to that remote map. No measured performance
claim: the Dev201 live server had rotated to Skatepark, and its 150-second
runner timed out. The UTF-16 player-name formatting change is correctness work,
not an optimization. Re-run fixed Glacier camera/content before comparing
frame-time median/p95/p99/worst or adopting performance conclusions.

## Cinematic preset model warm-up (2026-10-05, source only)

Hypothesis: the dev236 physical 0.20-0.59 s cinematic `Create_Real_Object`
spikes are first on-demand model prototype loads, since repeat instances of
the same preset are not slow. Change: warm each soldier/vehicle preset model
named by the level archive's cinematic scripts on the loading screen. Risk:
longer loading and resident prototype memory. Before: six slow commands and
three slow frames over 0.5 s in dev236 M13. After: unmeasured. Decision:
deferred until a physical M13 run with matching artifacts.
Follow-up: the warm-up also loads each warmed preset's primary weapon model
and back model, through a one-line read-only `Get_Weapon_Def_ID` staging
accessor (`combat-a36-armed-def-weapon-id.patch`). Tracked staging is
refreshed: 499 patches, inventory PASS, including the earlier
`wwdebug-a36-vita-frame-profile.patch`, which had not yet been staged.

## M13 ambush port-added Think overhead audit (2026-10-06, source only)

Hypothesis: port-added logging, telemetry or census walks inside
`CombatManager::Think` explain part of the ~97 ms/frame physical M13 ambush
simulation cost (~20 soldiers, ~15 vehicles). Audit result: rejected as the
primary cause. Every port-added log in GameObjManager PostThink, script
timers, transitions, Logan path, target box, action stall, observer misses
and vehicle diagnostics is budget-capped (8-160 lines) or event-gated; the
M13 actor census runs only every 120 frames; `WWDEBUG_SAY` is compiled out;
flight-recorder stimulus hooks return early for non-detention types; runtime
log writes go through the writer thread. Remaining always-on per-frame cost
is the WWPROFILE frame profiler (two process-time reads per scope, reported
as `scopes_per_frame`) and the PostThink 1/16 sampled object timing, both
microsecond-scale. One defect fixed: `VehicleGameObj::Update_Transitions`
still read process time twice and computed star distance for every vehicle
every frame after its 160-line log budget was spent; it now skips them.
Risk: none to original semantics (diagnostic-only). Before/after: unmeasured;
expected well under 0.1 ms/frame. Decision: adopted as hygiene; look for the
real cost in original Think/pathfind/physics via the A3.6 frame-profile lines
(and optionally disable the profiler with frame-profile-v1.flag `RVFP1 0` to
bound its own overhead).

- Fog state GL call cache (ww3d_vita_renderer.cpp Apply_Current_Fog_State):
  hypothesis that reissuing glFogi/glFogf x2/glFogfv/glEnable|glDisable on
  every fog render-state change costs vitaGL driver time; now skips calls whose
  last applied value is identical (cache invalidated by
  Invalidate_Native_State_Cache on init/reactivation and on GL error). Risk:
  behaviour-preserving only. Before/after: unmeasured. Decision: adopted as
  hygiene pending fixed-benchmark measurement.
- Skin submit per-batch hoist (SKIN_PATH_COST item 6): texture-name lookups,
  skin pass-through predicate and loading-screen diagnostic-name predicates
  moved from emit_vertex (per corner) to batch state change in
  Submit_Mesh_Internal. Hypothesis: <2% of skin submit. Risk: none; emitted
  values and first-occurrence breadcrumbs unchanged. Before/after: unmeasured.
  Decision: adopted as hygiene pending fixed-benchmark measurement.
- Identity normal-transform fast path (SKIN_PATH_COST item 5):
  PreparedNormalTransform flags bitwise-identity input and Apply skips the
  cofactor products and divide while keeping the same addition order, so
  results (incl. signed zero/NaN) are bit-identical. Hypothesis: <5% of lit
  skin colour evaluation. Risk: none by construction. Before/after:
  unmeasured. Decision: adopted as hygiene pending fixed-benchmark measurement.

# Per-level loading-time preparation (2026-10-07, unbuilt)

`Prepare_Original_Level_Loading_Resources` now owns the post-`Load_Level`
warm-up for every level and also runs after in-session campaign restarts and
round reloads (under a fresh original loading screen), which previously
skipped it after clearing the M13/M01 retained templates. Generalized parts:
cinematic `Play_Animation` HAnims parsed from each level's control `.txt`
files, world killed-explosion prototypes for every campaign mission
(M01..M13, formerly M13-only), then referenced textures last so warmed
prototypes' textures fall inside the existing 48 MB soft budget and 24 MB
free-memory floor. The Dev155-157 retained templates stay hand-selected for
M13/M01. Hypothesis: removes first-use HAnim/explosion stalls in M02..M11
and after restart. Risk: longer load and higher prototype residency; the
floor bounds it. Before/after: unmeasured. Decision: deferred pending a fixed
route with load time and first-event frame times measured.
## 2026-10-07 Archive TGA CPU surface drop (memory, unmeasured)

Hypothesis: `Load_Targa_Texture` kept a source-format level-0 CPU copy of
every archive TGA after its RGBA8888 GPU upload. The static estimate in
`reports/campaign/MISSION_MEMORY_ESTIMATES.md` puts that at about 26.7 MiB
of heap for M08 (209 local 256x256 TGA16 lightmaps) and 16.5 MiB for M09,
against 0.02 MiB for M13. The loader now uploads and drops the copy
(`Create_Texture_From_Surface(..., retain_surface_copy=false)`). It records
the archive name in `LazyTargaSource`, and the first
GetSurfaceLevel/LockRect/D3DXFilterTexture re-decodes the same member through
the same `_Create_DX8_Surface(filename)` path. It checks width, height and
format against the uploaded texture. Expected: about 26 MiB less steady heap
in M08 and 16 MiB less in M09. The GPU bytes, uploaded pixels, checksum and
transient decode peak (Targa buffer + surface + RGBA scratch) do not change.
Non-archive `_Create_DX8_Texture(surface)` callers still retain their copy.
Source audit: no compiled caller locks or reads back an archive texture.
TextureClass::Init uses GetLevelDesc only. Metal maps, projector and
render targets and the Render2D atlas are procedural.

Risk: a later lock re-reads the archive. If the member is gone or changed
(MIX unmounted while the texture lives), it returns D3DERR_INVALIDCALL,
which matches the existing lazy DDS contract. Before/after: unmeasured; host
contract test plus ARM `-fsyntax-only` only. Decision: adopted pending a
physical M08 heap high-water comparison.

Rejected: a 16-bit GL upload for TGA16 (A1R5G5B5 is the only 16-bit TGA
format WW3D produces). vitaGL stores 16-bit natively only for
GL_RGB/GL_UNSIGNED_SHORT_5_6_5, GL_RGBA/GL_UNSIGNED_SHORT_5_5_5_1 and
GL_RGBA/GL_UNSIGNED_SHORT_4_4_4_4. GL_UNSIGNED_SHORT_1_5_5_5_REV goes
through a read callback into U8U8U8U8 storage, so it saves nothing. A U5
texel samples as v/31. The current expansion stores floor(v*255/31)/255,
so the sampled value differs for 30 of the 31 nonzero 5-bit levels. Rounded
straight to 8 bits, 15 of 32 levels (3, 4, 7, 8, ...) still change by 1 LSB.
That is not bit-identical, so it was skipped. 4444 (x17 expansion) is
value-exact, but no TGA produces it, and Vita filtering precision for U4
compared with U8 is unproven. A 16-bit path would be closer to PC DX8, which
sampled A1R5G5B5 natively. It is a separate fidelity decision that needs
capture comparison.

## 2026-10-07 Campaign texture prepare budget scales with pool headroom (unbuilt)

Hypothesis: M08's 48 MiB fixed prepare budget leaves about 15 MiB of its
62.88 MiB closure (about 59 archive 256x256 TGA lightmaps) to upload lazily
mid-gameplay. The budget counts `texture_bytes_resident`, which is GPU bytes
(native DXT block bytes; TGA decoded RGBA8888, level 0 only, `w*h*4`), not
compressed or file bytes. The closure estimate is therefore in the budget's
own unit, and the shortfall is real for M08 only (M09 is 40.06 MiB, every
other mapped level at most 20.48 MiB). Change: the budget is now
`clamp(0.75 * (vitaGL RAM free + VRAM free - 24 MiB floor), 48 MiB, 96 MiB)`,
read once when the prepare starts (`Select_Campaign_Texture_Prepare_Budget`).
The 48 MiB value is the minimum, so a failed query, or a pool that reports
free greater than total (Vita3K does), behaves exactly as before. The per
batch 24 MiB `all_free` floor is unchanged and still stops the loop. SLOW and
BUDGET pools are excluded from the budget input. The `A4 ... referenced
textures` log line gains `base_budget_bytes` and `texture_pool_free_bytes`.
Pool evidence: physical dev5 (128 MiB heap) RAM/VRAM/SLOW/ALL free were
52.4/76.4/26.0/154.9 MiB; dev230 RAM pool 86 MiB; physical pool totals with
the 192 MiB heap and ATTRIBUTE2=12 are unmeasured (expected RAM pool about 28
MiB if extended memory is not granted, about 105 MiB if it is). On the dev5
numbers the budget would be 78.6 MiB and M08 would finish with about 66 MiB of
RAM+VRAM free; in the no-extended-memory case it is about 60 MiB. Risk: higher
steady GPU residency in M08 (up to about 63 MiB) and a longer loading screen
(209 more TGA decodes); the heap is unaffected because archive TGAs no longer
retain a CPU copy. Before/after: unmeasured; no M08 has run on physical
hardware. Decision: adopted pending a physical M08 run that shows
`texture_pool_free_bytes`, deferred count and post-prepare pool free.

## FPS round 4 integrated candidate A3.5-dev240 (2026-10-07, ARM + Vita3K install only)

Hypothesis: dev238 physical M13 (render ~41 ms, mesh boundary ~24–29 ms for
~41 meshes / ~5k triangles, sim ~14 ms) is dominated by per-vertex vitaGL
immediate submission, redundant GL/texture state, first-use hitches and
port-side game-thread overhead, which exact (bit-identical or state-identical)
changes can remove. Changes: vertex arrays for per-frame batches, packed DX8
vertex records (vitaGL patch), lit static-cache instances, skin deform reuse,
GL raster/transform and texture-state shadows, HUD text build-once, loading
prewarm (animations, PCM, geometry, FFP programs), audio lock relief, exact
WWMath/animation codegen, original slow-PC LOD defaults, sampled profiler with
engine scopes now live; internal resolution and SIM -O3 are opt-in only. Risk:
vitaGL re-patch cost of array draws, immediate-pool overrun (now logged), LOD
visual change, first-launch shader recompile. Before: dev238 p50 39–58 ms.
After: unmeasured. Decision: adopted behind per-feature switches pending a
physical A/B on the fixed M13/M01 route; see
[round-4 integration](FPS_ROUND4_INTEGRATION.md).

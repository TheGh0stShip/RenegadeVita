# Dev504 engine changes and test results

**December 29, 2026 · Internal diagnostic alpha**

[Dev504 on both consoles](DEV504_HARDWARE.md) includes repeated M04, M09 and M11 measurements. The results below describe the pre-deployment tests.

The [dev503 measurements](DEV503_HARDWARE.md) showed an early storage stall on M09, a long first weather update on M04 and sustained render cost on M11. This build changes how the original engine prepares effect pictures, walks weather geometry and restores positional sounds. A graphics experiment is off by default. Public downloads are unchanged.

## Effect pictures and the M09 stall

The surface table supplied 27 distinct pictures. The original effect definitions can also request a picture directly. The loader now collects both sources, strips directory names the way the original owner does and coalesces case variants. The 96 definitions added one distinct picture. The loader uses the existing WW3D texture manager, upload budget and fallback behaviour.

In two consecutive loads of each mission from M03 through M11, all 28 pictures uploaded without missing files or fallback. Six additional host replays compared the same saved inputs on dev503 and dev504. The first direct lookup of `d_smdirt2.tga` found a cold texture in all six old runs and a ready one in all six new runs. The first effect still occurred on these frames.

| Mission | 16 ms step | 33 ms step |
| --- | ---: | ---: |
| M09 | 8 | 4 |
| M10 | 26 | 119 |
| M11 | 42 | 20 |

The matching DDS member is 5,616 bytes. Both dev503 M09 runs read that number of bytes on frame five. The console log records a size, not a filename. Check both timing and foreground I/O on the next console runs. Loading may get longer or use more graphics memory.

## Weather and collision

The original static tree still owns the search. For nearest-first weather rays the new traversal tests both child boxes against the full ray once, orders only surviving pairs and iterates down single-child branches. If visiting the front first finds a hit, the back can still win a tie at the exact same fraction. Both traversal modes share the original group, ignore, settled-ray and pose checks. Ordinary rays keep their back-first order.

The [ray fixture](../tools/test_nearest_first_ray.py) covers 24,000 rays, 20,085 hits and 8,972 ties. Seven deliberately broken variants failed. A separate replay compared 7,018 casts across two cycles of M04, M06 and M11 with matching hit results and ordered object visits. The visibility audit checks the reviewed ray code separately and compares every byte outside that region to upstream.

These are warm **host nanoseconds per cast**, median / p95 / p99 / worst over 101 alternating pairs. M11 repeats its 26 casts 16 times per sample.

| Scene and casts | Prior traversal | New traversal |
| --- | --- | --- |
| M04 · 666 | 2388.7 / 2574.5 / 2657.7 / 2707.2 | 2247.6 / 2372.6 / 2428.0 / 2445.8 |
| M06 · 457 | 677.9 / 742.3 / 754.5 / 756.2 | 657.6 / 726.4 / 762.6 / 795.5 |
| M11 · 416 | 1382.1 / 1468.8 / 1578.9 / 1666.3 | 1309.8 / 1385.6 / 1426.0 / 1471.1 |

M06 had a worse p99 and worst sample despite a lower median. The engine keeps the original weather work and number of startup ticks. No extra gameplay frame runs behind the loading picture.

## Sound restoration

A sound opened as a 2D stream can later be restored as a true-3D emitter that needs a raw image. The cached stream has timing information but no raw image. A synthetic 38,444-byte WAV reproduced two silent starts in the earlier code. The fix keeps the stream and live handles. On a stable file factory it loads and shares a resident copy only within the existing 3D limit. Failed reads, changed sizes and invalid or conflicting durations leave the first entry available for retry.

All five cases in the [original WWAudio probe](../tools/host_a30_definitions/audio_restore_probe.h) started once, ended once and reported no silent start. The checks include 32 repeated lookups, live cache flush, concurrent handles and stream-capable pseudo-3D sounds above the limit. A same-size file claiming 1 ms instead of 400 ms failed the first fix and passed after the timing guard. The [level survey](campaign/LEVEL_AUDIO_READINESS.md) now checks the saved class separately for each filename. No specific retail playback order or audible omission is inferred from file size alone.

## Optional graphics comparison

The development-only trial reuses the prefix of an opaque white F32 colour stream for eligible textured skin draws in the same frame. It retains complete CPU colours and the original indexed draws. Lighting, differing alpha, incompatible layouts, buffer objects and unsupported pools keep the ordinary upload. Only aligned uploads within the active mapped pool are retained. Swap or logical shutdown discards the reference. Gameplay counter resets drain hidden-frame counts.

The [dispatch test](../tools/vitagl_white_dispatch_test.cpp) connects the renderer to the pinned vitaGL colour and draw code with a simulated GXM device. Nine draws and 18 invalidations preserve final colour, coordinates and client state. The [upload test](../tools/vitagl_white_stream_test.c) checks reuse, overflow, frame changes, a sparse unsorted index set and two incompatible pool modes under ASan and UBSan. The arithmetic fixture matched all 4,180 skin colour cases under each of two kernel masks.

A synthetic allocation test reused 246,228 of 268,668 offered vertices, saving 3,939,648 copied bytes across 120 frames. This fixture controls the batch sizes and opacity. It does not predict console savings. On dev503 the two opening M11 samples spent 23.54 and 23.07 ms rendering, including only 1.73 and 1.68 ms for all direct draws. Most renderer work is outside this experiment.

## Reproduction and identity

Run `bash ./tools/build.sh` with the configured VitaSDK and dependencies. The canonical package reused the historical dev318 host log. Separate current checks passed 125 focused cases across 22 modules and 1,425 pure cases. The build also ran 604 tests with one skip and groups of 5, 32, 1 and 1. The ARM ELF contains the new weather, audio and graphics entry points and links 1,637 campaign script factories. All 897 registered patches, 18 manifest entries and 19 identity checks verified. The VPK contains the SELF and six system files. All seven matched after installation in Vita3K. The emulator was not launched.

```sh
export RENEGADE_HOST_RUNTIME="$PWD/build/host-a30-definitions/a31_m00_interactive_runtime"
python3 -B tools/run_host_tests.py --pure-only
python3 -B tools/run_host_tests.py test_audit_level_static_sounds test_nearest_first_ray \
  test_vita_kernels test_vita_vertex_array_submission test_vita_static_mesh_equivalence \
  test_vitagl_purge_lists test_dependency_cache test_ray_geometry_cull test_weather_rays \
  test_hud_pictures test_vita_audio_deferred_position test_wwaudio_mixer_file_reads \
  test_vita_ffp_program_cache test_vita_ffp_program_set test_vitagl_draw_state \
  test_vita_audio_mixer_equivalence test_vita_audio_provider test_audio_release_owner \
  test_audio_sound_ends test_bounded_3d_audio_contract test_vita_audio_cost_contract \
  test_vita_audio_cost_equivalence
```

| Artifact | SHA-256 |
| --- | --- |
| VPK · 6,921,869 bytes | `25be01d7e567fc28342b7ef5c7a14378e452e1e4c81f7607fbca85d9f9d8f46c` |
| SELF | `25b5666ede1f3d35cab81cfabc796303299f38b0c5dd1596471050a28f1054b9` |
| ARM ELF | `1e861d33c441ee904f7a7b25b457469957dd395bdd2211afa7c522af574341a6` |
| Diagnostics | `95d92256e164398a16352681e7fa29e941a5f661d9d1173524ed2888641ff58d` |
| Current host runtime | `39a214915ae63f5e2f6218b94e87c1168c13c757fea95d73e9fb54e01ffb4872` |
| Ordered patch registry | `bf72b8fa0411834e374aae1f5955a67f36782ec392897b6a236ba8ad6ffc4c7d` |
| vitaGL stream patch | `ff9bf68af57803a47aa22b8bdfb64dfdb8a70d8f719587033255e52947dd1c67` |

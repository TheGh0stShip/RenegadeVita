# Dev503 engine and loading changes

**December 29, 2026 · Internal diagnostic alpha**

[Eight console sessions](DEV503_HARDWARE.md) now cover both devices, including repeated M09 and M11 timings.

The [previous console tests](DEV502_CAMPAIGN_TIMING.md) showed recurring rendering cost on M11, weather work on M04 and M06, file waits during the opening scenes and occasional silent audio buffers. This build changes four paths in the native port. Public downloads stay at dev419 and dev433.

## What runs on the console

- **Rendering.** The vitaGL patch reads the active vertex attribute and stream descriptors in place. The old path cleared and packed a 96-byte scratch layout on a hit. The cache still compares every descriptor byte before returning a program. It only stores layouts on insertion. Vertex and fragment hits no longer read the timer. The link timer now measures successful patcher creation alone, so its microsecond totals have a narrower scope than earlier logs.
- **Weather and collision.** A line test can stop once the intersection cannot beat the nearest hit. WWMath keeps the original first winner on an equal fraction, skips a redundant edge test when the result is already known and returns the same contact point it tested. Mesh casts reuse the validated transform. No rain density, update order or collision tolerance changed.
- **Storage.** During level preparation the original surface database supplies decal filenames without picking a random variation. The loader strips paths, merges case variants and asks WW3D for the full mip chain. It checks the texture memory budget every eight attempts, releases its references and leaves normal demand loading available. The 27 distinct DDS files total 53,328 bytes on disk and 49,008 bytes of compressed levels before allocation overhead. This pass covers the surface table. Effects that create decals directly have a separate owner.
- **Audio.** Four WWAudio sample scans already hold the Miles lock. They use a guarded lookup without re-entering the lock for each sample. They still deliver pending sounds and positions at each observation. Both indexed lookups check bounds under the lock and reject the one-past-end index. Standalone Miles calls retain their locking behavior.

## What the host tests measured

All 18 M03–M11 loads in two cycles per level uploaded 27 decal images each without a missing image or fallback. The tests cover overrides, malformed names, allocation limits and reference release. The graphics tests cover a deliberate descriptor collision, changing each byte, cache rollover, failed links and timer wrap. The audio tests exercise pending positions, nested calls, exclusion of another thread, PCM output, callbacks and shutdown.

The triangle test compares all 44 result bytes for 65,536 generated cases under ASan and UBSan. A separate replay of 22,785 line tests from the original weather path matched the previous result for both contact settings. The weather ordering fixture ran 960 frames, checking 1,094,680 rays, 3,193,474 particles, 38,607 casts and 249,795 draws.

Times below are **median / p95 / p99 / worst** over 101 host samples. The units differ by row. The weather replay includes supplied normals and excludes world transformations. The M06 tail got worse despite a lower median. A separate 256-entry normal cache trial added 12,544 bytes and ran 19–24% slower, so it was discarded.

| Host work | Before | Dev503 |
| --- | --- | --- |
| M04, 9,824 triangle tests, ns/test | 7.340 / 7.512 / 7.593 / 7.662 | 6.491 / 6.735 / 6.815 / 6.995 |
| M06, 10,245 triangle tests, ns/test | 10.375 / 10.763 / 10.814 / 10.943 | 9.522 / 10.380 / 10.971 / 12.511 |
| M11, 2,716 triangle tests, ns/test | 9.715 / 9.921 / 10.022 / 10.075 | 8.261 / 8.457 / 8.481 / 8.482 |
| Mixed shader lookups, µs/batch | 672.24 / 682.43 / 686.75 / 687.77 | 531.72 / 547.91 / 632.62 / 654.75 |
| 16 occupied 2D samples, ns/scan | 186.70 / 191.35 / 193.38 / 195.09 | 69.72 / 72.30 / 74.84 / 79.95 |
| 16 occupied 3D samples, ns/scan | 192.05 / 196.13 / 200.36 / 206.12 | 74.04 / 76.95 / 79.38 / 79.84 |

The shader test alternated versions with 12 synthetic layouts. Each sample averaged three batches of 26,049 vertex and 8,061 fragment hits. The counts follow the first M11 cache window. Ordering is synthetic and mock timer cost is excluded. The audio comparison used 10,000 scans per sample, a single outer guard per scan and no competing mixer. These are isolated CPU measurements. They establish neither a frame rate increase nor audible improvement.

## Build and reproduction

Run `bash ./tools/build.sh` with the VitaSDK and local dependencies configured. The development build retained the historical dev318 host log. Separate current validation passed 74 focused tests and 1,424 pure tests. The canonical checks ran 604 tests with one skip, then groups of 5, 32, 1 and 1. Re-run the focused fixtures with the current host binary in `RENEGADE_HOST_RUNTIME`.

```sh
python3 -B tools/run_host_tests.py --pure-only
python3 -B tools/run_host_tests.py test_ray_geometry_cull test_weather_rays test_hud_pictures \
  test_vita_audio_deferred_position test_wwaudio_mixer_file_reads test_vita_ffp_program_cache \
  test_vita_ffp_program_set test_vitagl_draw_state test_vita_audio_mixer_equivalence \
  test_vita_audio_provider test_audio_release_owner test_audio_sound_ends \
  test_bounded_3d_audio_contract test_vita_audio_cost_contract test_vita_audio_cost_equivalence
```

The native ARM hard-float build applied 895 registered patches and linked 1,637 campaign script factories. All 18 manifest entries and 19 candidate checks passed. The VPK is 6,919,199 bytes. The SELF and six application files matched on readback from Vita3K. The emulator stayed closed. No saves or retail data are in the package.

| Artifact | SHA-256 |
| --- | --- |
| Host | `e23b79ca5f00b01f810666565756ea5436046ca2befd861ff979d57635981af5` |
| ARM ELF | `4bc77ec90826f145feeecc18afae8517a005e1b7ff22532f823a30f31f8fa849` |
| SELF | `fdd6ac96f31c74bf42bc0b8dae2110703931e408399983b0a28e8df9eef65f1e` |
| VPK | `25d4cd7a27464746e03c3b2ab4c120468d7e26e037192ea519d0cf45a856c0b0` |
| Ordered patch registry | `1ccbeee28a6b46d9697bcc70a6f81550a119d1bce7c65aa5fb75300b3a98b98a` |
| vitaGL patch | `d5d5ad1817f030c0bfd65d63888555e4a533948264385ce05c16743dff915cde` |

The console check compares the opening 120 frames under the same checkpoint, camera and device with dev502. Keep full-session measurements separate because input and event timing vary. Mission completion, visual parity, sound fidelity and extended stability remain open.

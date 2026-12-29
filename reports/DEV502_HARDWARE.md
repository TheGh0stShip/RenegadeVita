# Dev502 on PS Vita and PlayStation TV

**December 29, 2026 · Internal diagnostic alpha · [Engine changes](DEV502_SCENE_LOADING.md) · [Dev501 comparison](DEV501_HARDWARE.md)**

The [nine-map comparison](DEV502_CAMPAIGN_TIMING.md) adds M04–M09 and compares startup, rendering, sound and EVA across M03–M11.

Both devices ran the native executable from [952bdbe7](https://github.com/TheGh0stShip/RenegadeVita/commit/952bdbe713fafd6e95f84ffcce6740e671e86d18). The main findings are lower texture state traffic on both devices and slow frames in the opening M11 scene. These are sessions resumed from checkpoints, with short controller inputs and no campaign pilot, health assistance, teleport or goal skips.

## M03 beach

Both systems loaded the same checkpoint from the original M02 to M03 transition on PSTV. On PSTV the menu route was Single Player → Load Game → slot 2, with recording enabled. The handheld opened the checkpoint directly with recording off. Both moved on the beach, opened EVA and quit cleanly.

| Observation | PSTV | Handheld |
| --- | ---: | ---: |
| Load start to first frame | 22.012 s | 23.658 s |
| Complete renders | 236 / 236 | 372 / 372 |
| Engine FPS | 37.12 | 38.79 |
| Elapsed FPS | 36.35 | 38.44 |
| Frames over 33.33 ms | 17 | 23 |
| Distance in game units | 25.27 | 6.62 |
| Real / simulated time (ms) | 6,596 / 6,596 | 9,776 / 9,776 |
| Highest sampled gameplay heap in use (bytes) | 130,092,448 | 113,427,064 |
| Successful audio output blocks | 5,564 | 3,318 |

M03 recorded no missing textures, incomplete renders, backend errors, stream open failures or failed or starved output writes. On both devices the three first-use entries resolved, up from two. The shared list of 1,908 entries had one failed file, down from three. All 13 failed sound preload entries on each device were unavailable in the mounted files. A speculative request does not show that the game needed the sound.

### State changes and timing

The first 120 frames on handheld held the player still in both builds. Each issued 16,112 mesh submissions and drew 1,257,997 vertices. Texture sampler writes fell from 35,296 to 4. The median render time fell from 16.562 to 16.046 ms and the p95 from 18.776 to 18.259 ms. The worst full frame increased from 49.367 to 50.026 ms. On PSTV, 35,724 writes fell to 12, but movement began on frame 52 instead of 91. That first window covered 10.41 game units versus 4.82.

The table covers the entire M03 flight trace on each run. Measurements are milliseconds in median / p95 / p99 / worst order with inclusive interpolation. Engine FPS is the reciprocal of mean frame time. Elapsed FPS counts intervals between the first and last flight timestamps. Input timing, camera and capture work differ. One pair cannot establish a sustained gain.

| Device and build | Frame | Render | Simulation |
| --- | --- | --- | --- |
| PSTV dev501 | 26.06 / 37.39 / 45.68 / 53.63 | 18.17 / 21.88 / 26.14 / 31.93 | 7.40 / 15.65 / 27.73 / 33.14 |
| PSTV dev502 | 25.66 / 38.69 / 46.53 / 53.54 | 17.84 / 20.68 / 23.36 / 32.03 | 7.37 / 17.22 / 28.38 / 33.92 |
| Handheld dev501 | 25.14 / 35.94 / 43.15 / 49.37 | 17.11 / 23.58 / 25.52 / 28.93 | 6.91 / 16.89 / 25.16 / 31.87 |
| Handheld dev502 | 24.21 / 34.29 / 42.69 / 50.03 | 16.69 / 22.78 / 23.64 / 26.57 | 6.58 / 15.96 / 25.73 / 32.02 |

### Private menu and gameplay review

The PSTV opening movies reached their last frames and drained their audio queues. The movie player dropped 15 of 230 frames and 33 of 475. The corresponding dev501 counts were 5 and 8. Investigate this increase separately from the gameplay recording.

The 20.611-second review copy contains 480 menu pictures and 202 of the 236 gameplay pictures. The recording averaged 31.10 pictures per second in gameplay. The longest gap was 123.093 ms. Dev501 captured 198 of 266 at 26.83 per second with a 613.697 ms maximum gap. The new capture still misses 34 gameplay frames. The [public M02 demonstration](DEV483_PSTV_VIDEO.md) remains unchanged.

Review of the pictures confirms the original menu, load list, first-person view, water, beach movement and HUD. The 480 × 272 export removes the loading interval, keeps variable timestamps and inserts no pictures. All 682 timestamps matched the source after the cut within 0.5 ms. The 48 kHz stereo effects and dialogue track excludes music. All 3,400 recorded source blocks were retained by the recorder. The edit uses the corresponding audio for the two segments and silence at gaps of 85.333 and 15.229 ms. Decoded channel correlations against the aligned source exceeded 0.998 in each segment. This checks the recording pipeline. Speaker output and the restored transport animation remain unverified.

## M10 movement and stationary comparison

The PSTV resumed the same M10 checkpoint used by dev501. Load start to first frame took 26.125 seconds. Three objective records and one active conversation returned. M10CON064 advanced to remarks 1 and 2 at frames 47 and 220 and finished at 458. All three requested sound arrivals succeeded by frame 600. The separate speculative audio plan had 16 unavailable entries. EVA showed only pending primary 1003, with its label, status and matching description.

Movement started at frame 737, covering 4.01 game units. All 844 measured frames rendered, none exceeded 33.33 ms and elapsed rate was 59.59 FPS. The player had 100 health at frame 840. The game then quit through EVA with 3,092 output blocks and zero failed or starved writes. The highest sampled gameplay heap in use was 115,109,848 bytes. Most frames were stationary.

The first 600 frames on each build used the same starting view and no movement. The engine counters differ slightly, so these are similar workloads. The first two timing rows give median / p95 / p99 / worst in ms.

| First 600 frames | Dev501 | Dev502 |
| --- | ---: | ---: |
| Full frame | 16.505 / 18.919 / 21.492 / 26.809 | 16.589 / 18.240 / 20.869 / 26.051 |
| Render | 11.919 / 12.497 / 12.927 / 16.991 | 12.149 / 12.586 / 12.817 / 16.241 |
| Elapsed FPS | 59.41 | 59.45 |
| Texture sampler writes | 198,880 | 7,094 |
| Mesh submissions | 40,283 | 40,265 |
| Mean submission time per frame | 4.882 ms | 4.748 ms |
| Draws | 55,697 | 56,009 |
| Vertices | 7,288,446 | 7,287,812 |
| Heap in use at frame 600 | 114,538,424 | 114,535,032 |

Keep the texture change for the measured decrease in state writes. The frame p95 improved, the median render time increased, and the elapsed rate barely changed. There is no evidence here for increasing the frame-rate target.

## What the object counts measure

M03 restored 326 game objects on each system, including 258 physical objects, 86 soldiers and 576 observer references. M10 restored the 362 physical objects and 541 observer references expected by the host checkpoint. The earlier difference between 434 native and 437 host dynamic entries repeated in M10. M03 also showed 418 dynamic entries on PSTV and 332 on handheld in both builds.

The [scene counter](../port/platform/a31_gameplay_boundary.cpp) counts the dynamic physics list, including transient render wrappers. The [native load path](../port/platform/vita/a31_vita_runtime.cpp) renders behind the loading screen and the first displayed frame reuses that earlier count for up to 120 draws. The handheld camera toggle happened after the initial count. The counts do not identify missing saved actors. Compare the identities and types in the list at equivalent points in both launch paths.

## M11 opening and player death

The first PSTV trial used the clean, neutral checkpoint and no controller input. First frame took 20.418 seconds from load start. The original game restored 325 physical objects and 518 observer references. The Kane and Blackhand conversation resumed at remark index 1 of four, advanced to indices 2 and 3 at frames 73 and 292 and finished by frame 308. An additional objective record appeared at frame 299. The trace does not establish playback of the partially elapsed line.

Health remained 100 through frame 240, then fell to 81.04 at frame 360. The engine logged player death at frame 434, 17.327 seconds after the first flight timestamp. Combat delivered the star-killed event at frame 551 and entered the original death dialog. The test stopped there under the device guard. There was no normal Quit or completed 600-frame observation. The retained frame file ends at 480. Its 480 renders closed and 410 exceeded 33.33 ms. The timestamps give 25.35 FPS. The median / p95 / p99 / worst frame times were 39.36 / 46.83 / 50.41 / 52.87 ms. No claim is made for the unsaved tail.

During frames 241–360, all 120 frames exceeded 33.33 ms. Average measured frame time was 41.717 ms. Rendering used 28.561 ms and simulation 13.153 ms per frame. The exact mesh counters measured 27,070 submissions taking 1,750,527 µs total, or 14.588 ms per frame within render time. Immediate mesh work accounted for 7.452 ms per frame within that cost. The 17 sound loads together took 8.720 ms across the **whole** window. These timings overlap. They point to the CPU draw path as the first place to test, without excluding physics or other work.

### Fixed-time comparison

The [original host check](DEV502_SCENE_LOADING.md) covered only 9.6 simulated seconds. A separate run loaded the identical M11 save in a fresh process for each step below and left controls neutral. Each used `CAMPAIGN_RESUME`, `A31_HOST_FRESH_PROCESS=load`, `A31_HOST_RESUME_TERMINAL=1` and `A31_HOST_LOAD_FRAMES` rounded to 24,000 divided by the millisecond step. Both the source and temporary save and comparison records remained unchanged. Read the survival flag separately from successful engine teardown.

| Host outcome after about 24 seconds | Replay steps in milliseconds |
| --- | --- |
| Survived | 16, 17, 25, 30, 33, 34, 39, 41, 42, 60 |
| Died | 20, 24, 35, 36, 37, 38, 40, 45, 48, 50 |

The 16, 33, 38 and 40 ms cases each reproduced on a second run. First death occurred at 16.872 s at 38 ms and 23.960 s at 40 ms. There is no single speed threshold. These fixed steps cannot duplicate the PSTV’s variable frame times. This was player death during idle play, separate from losing Sydney during the assisted route.

### Additional host comparisons

The same neutral test also ran on early M03 through M10 saves at 16, 33 and 40 ms for approximately 24 seconds each. All 24 runs finished the requested number of frames and preserved their inputs. The M03 host checkpoint differs from the M02 transition used on hardware. M03 at 16 ms, M04 at 33 ms and M08 at 33 and 40 ms ended in player death. The other 20 survived. M08 reached the last sample at 16 ms with five health. These tests measure what happens with no input. They do not measure difficulty in ordinary play.

For the six intervening maps an additional 600-frame, 16 ms check in a fresh process compared the original saved records at load time. Each matched its observer, object, conversation, inventory, health and objective checks. All six had a live player at the last sample.

| Map | Physical objects | Observer references | Objectives | Active conversations |
| --- | ---: | ---: | ---: | ---: |
| M04 | 197 | 290 | 1 | 0 |
| M05 | 384 | 345 | 1 | 0 |
| M06 | 254 | 361 | 3 | 1 |
| M07 | 371 | 357 | 1 | 1 |
| M08 | 551 | 524 | 3 | 2 |
| M09 | 377 | 652 | 1 | 1 |

### M11 movement and optional GXM state cache

A second launch stopped before gameplay when the session log could not be read during its creation. The prior capture file was from another build and map. No gameplay data from that attempt entered the measurements. After restoration, two new trials waited for a healthy, grounded player, moved briefly, opened EVA and quit. Each displayed only pending primary 8 with a matching description. The last trial temporarily enabled the [existing GXM cache](../port/renderer/vita/dependency-patches/vitagl-draw-state.patch) to skip repeated program, texture and stream settings.

| Full movement session | Default | Temporary cache |
| --- | ---: | ---: |
| Closed renders | 226 / 226 | 205 / 205 |
| Movement started at frame | 197 | 174 |
| Distance in game units | 4.156 | 4.149 |
| Elapsed FPS | 27.09 | 27.32 |
| Frames over 33.33 ms | 168 | 137 |
| Peak sampled gameplay heap in use (bytes) | 103,104,776 | 103,339,568 |
| Audio blocks written / failed / silent | 2,557 / 0 / 1 | 2,250 / 0 / 0 |

The comparable portion is the first 120 stationary frames of each session. The first two rows show natural variation with the default setting. Timing columns are median / p95 / p99 / worst in ms.

| Trial and cache | GXM sets | Mesh submissions | µs per submission | Over 33.33 ms | Frame | Render |
| --- | ---: | ---: | ---: | ---: | --- | --- |
| Idle, off | 319,702 | 24,824 | 63.89 | 73 | 34.04 / 38.72 / 42.22 / 43.75 | 23.17 / 25.79 / 28.42 / 29.95 |
| Movement trial, off | 319,692 | 24,974 | 63.72 | 66 | 33.74 / 39.43 / 42.34 / 44.65 | 23.10 / 25.59 / 28.66 / 29.46 |
| Movement trial, on | 153,657 | 24,855 | 63.39 | 60 | 33.32 / 38.91 / 42.11 / 54.85 | 23.07 / 25.85 / 28.26 / 29.63 |

The optional cache removed 51.9% of state calls relative to the other movement trial. Mean measured frame time went from 34.266 to 34.192 ms, a smaller change than the 0.120 ms between the two default samples. The worst frame rose to 54.853 ms. Workload counts vary and no matched pictures were recorded. Leave the option off. The flag was removed after the trial.

By frame 120 of the default movement trial, the mixer had one lock miss with zero queued frames and 105 µs of retries. The [audio provider](../port/audio/vita/renegade_miles_provider.cpp) wrote one silent 1,024-frame block, or 21.33 ms at 48 kHz. No output write failed. Neither the idle trial through frame 480 nor the optional cache trial reproduced it. The logs do not locate the miss more precisely or establish its audibility. All five recorded first-use names resolved and all 19 failed speculative sound requests were unavailable on M11.

## Verification and restoration

The executable matched the packaged SELF for every launch. Each test used an unused slot on the paired, idle title with saved originals. After each run the device was idle and the original executable and files matched their pre-test hashes, covering 23 files on PSTV or 29 on handheld. The records below identify local evidence. Saves, recordings, device profiles, backups and raw logs remain private.

| Item | SHA-256 |
| --- | --- |
| Native SELF | `047f81d8e8c2042df7053be75315e64892770de95d89b01501237d470d759715` |
| M03 transition checkpoint | `a4559f670b733de3e6e4d24a4f01f4e8932b6b88168b6efcbe122baad44efed0` |
| M10 checkpoint | `8b01d76c9e1757257599329ae6ec1a368063b4b27dd8c520c45e59e8c53b8db7` |
| M11 checkpoint | `99cc6600351b930a1143c3f0ec1ede52b183aa9a3aeea1e47b9c0970817043d6` |
| M03 private video | `7925644373f596507b940529218633b7d7ffbca406f1799513ccd300ff65c46a` |
| Handheld M03 log | `3a19f920878564c07dd008aca5e4b639922a091165b4f7150a413a6fed238629` |
| PSTV M03 log | `1df6007579442d4ec4aa72856e6cff9826d61d90388b7d6ea9d3186b639e1eba` |
| PSTV M10 log | `8334deacc22d561acf3ee05bd4229362149f3584410ee84ef68c86834a82881c` |
| PSTV M11 idle log | `32870f429bb28f5994af5ac816b3773683589c3a0f2350f1f8cfa3f9d3786119` |
| PSTV M11 startup abort log | `55d96061d71ba85a020a9e40b7d1a248877b46c1157520d4735a8eba10e85583` |
| PSTV M11 movement log | `e150b7867a2b6dab6e305cd921ede702ff55f74d1cbd1d76c4ae04d4c0996126` |
| PSTV M11 cache trial log | `744b7520865f8d9b55001eb272c8646f2852e59662d6d5fedb11ab22ab5a83df` |

These checks do not establish a campaign clear, sustained combat performance, suspend and resume stability or [retail parity](RETAIL_CONTENT_PARITY_CONTRACT.md). Public downloads remain unchanged.

# Dev263 and dev264 campaign audio and effects

## Audio gap during storage reads

Physical dev259 recorded 1,353 silent buffers by the end of M01.
A sampled sound load took about 100 ms. The two original WWAudio
file loaders held the recursive Miles mixer lock across storage calls.
At 48 kHz, a 1024-frame audio buffer spans about 21.3 ms.

Dev263 stages the file data privately and commits the sample or the
4096-byte stream header under the original lock. File ownership, the
existing stream header policy, sample bytes, metadata calculation and
failure clearing remain with WWAudio. The engine creates a fresh buffer
per cache miss. Each rooted MIX request receives its own file object and
member bias. The change does not release an outer caller's lock. Matching
the caller's lifetime remains necessary for externally provided files.

A host fixture compiled the original methods before and after the patch,
using a recursive mutex and a worker trying the lock every 20 ms during
ten 100 ms reads per path. These are lock acquisitions, not audio output.

| Path | Before | After | Elapsed before / after |
| --- | ---: | ---: | ---: |
| Whole sample | 0/50 | 50/50 | 1022 / 1020 ms |
| Streaming header | 0/50 | 50/50 | 1018 / 1019 ms |

The read still occupies the game thread. No FPS, balance or audible
improvement is established. On hardware compare identical routes and
the silent and recovered buffer counters. Private fixture and log are
`build/dev263-ci/compare.py` and `compare.log`.

## Waterfall

Two sanitized M01 host cycles each replayed seven recorded dev259
positions at the end of a fixed 1800-frame intro. Aim was reconstructed
toward (24, 312, 5.5) because the CSV only retains camera positions.
The original visibility table and frustum were queried after rendering.

| Recorded frame | Sector | Object 2490 visible in table | Submitted |
| ---: | ---: | --- | --- |
| 19150 | 381 | yes | yes |
| 19200 | 382 | yes | yes |
| 19250 | 380 | yes | yes |
| 19300 | 340 | yes | yes |
| 19550 | 354 | no | no |
| 19850 | 375 | no | no |
| 19900 | 376 | yes | yes |

All seven views included the mesh bounds in the frustum. When submitted,
the 75-triangle waterfall used L05_creek, UV set 0, mapper 1, opacity
0.85, source alpha blending, depth writes off and culling on. The active
host material used one texture. The retail asset also has an alternate
material with a lightmap. This does not prove which pixels the Vita drew
or whether the two hidden views match retail. Keep original visibility
enabled. Compare the same cameras before changing culling or blending.
Private logs are under `build/dev263-ci/{water,visibility}/run.log`.

## Tank destruction and effect lifetime

The initial interactive host harness omitted the four prototype loaders
that Commando and Vita register after creating the WW3D asset manager.
The original five tank models contained their geometry but lacked the
emitter attachments in that harness. The dev264 host startup uses the
same four registrations, emitter lifetime default and 17 LOD thresholds
as the Vita path. The host MIX probe breakpoint moved with its source line.
These registrations were already present on Vita.

| Authored effect | Animation frames | Prior host children | With original loaders |
| --- | ---: | ---: | ---: |
| GDI medium | 19 | 5 | 15 |
| GDI mammoth | 19 | 16 | 27 |
| Nod light | 20 | 18 | 26 |
| Nod flame | 20 | 27 | 38 |
| Nod stealth | 20 | 16 | 27 |

The isolated M01 fixture examined 26 vehicle presets containing “tank”,
including variants and multiplayer definitions. The generic small debris
effect used by the CnC variants is distinct from campaign tank effects.
The child count changes match the aggregate counts in the five W3D files.
This is resource evidence. It cannot prove particle density, appearance,
duration on screen or correct selection in a specific combat encounter.

With these loaders enabled, the dev263 diagnostic reproduced an array
deallocation mismatch in RingMeshClass::Free. The five arrays allocated
by Generate now use delete[]. A rerun with only that correction exposed
294 leaked bytes over two host cycles. SphereRenderObjClass obtained a
texture reference from Get_Texture but its destructor released only the
material. Dev264 releases both, following the existing RingRenderObjClass
ownership pattern. No retail data or effect timing changed.


The repaired diagnostic resolved 26 tank presets across two clean M01 cycles.
Production host runs passed two M01 cycles of 1800 frames and two M13
cycles of 5000 frames under sanitizers. These are separate intro loads.
A fixed camera follow-up found zero tank debris meshes submitted through
the recycler despite successful direct resource lookup. Check filename
conversion before both preload and spawn.

## Build

Dev263 packaged but failed one host contract for the new test manifest.
Regenerated and retested in dev264.

The 74 ASan/UBSan probes with leak detection, 1,691 Python contracts
and 583 canonical tests passed. All 697 ARM steps completed. The build
mapped 685 inputs including 635 original units with zero unmapped staged
inputs. The 18 manifest entries and 16 diagnostic files verified. The
installed Vita3K SELF matched the VPK. No launch or physical deployment.
The integrated host log is retained from dev211.

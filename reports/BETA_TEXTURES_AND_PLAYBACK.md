# Campaign scoring, texture uploads and movie playback

**December 29, 2026 · Internal alpha**

The [previous engine pass](BETA_CAMPAIGN_AND_ENGINE.md) is followed by
source changes and a verified native ARM link. [Dev500](DEV500_ENGINE_AND_CAMPAIGN.md)
was the latest internal package at this point. No new VPK, emulator install, physical
test or public release was made. The [beta checklist](campaign/BETA_READINESS.md)
remains open.

## Campaign

- **M06 and M08** — The score screen could show 0/0 or 1/1 because hidden
  bonus objectives had no declared total. It now counts registered bonus
  objectives in the absence of a declared total. M06 has three and M08
  has two. The original objective manager clears the previous map's total
  on reset and retains the map's explicit floor where one exists. Tests
  covered hidden tasks, partial credit, reload, full credit, HUD visibility,
  secondary objectives and reset. A legacy save already carrying a stale
  nonzero total remains a possible exception.
- **M09** — Before the fix, a successful evacuation could leave both
  protecting Mobius and reaching the rendezvous pending. The existing
  controller now credits 903 and 900 before victory. The two arrival orders
  share one saved timer state. A repeated zone entry cannot schedule a second
  win, and a missing or dead participant prevents victory. The 902 marker
  uses its M09 archive member and the loading screen no longer preloads
  the unrelated M08 icon for M09. The original lift logic remains unchanged.
- **M11** — The finale checker accepts the older end-of-movie line and the
  current line with its last drawn frame. It rejects a mismatched final
  frame, an interrupt, a missing completion record or an inconsistent unlock.

The [M09 host probe](campaign/M09_READINESS.md) reached victory at frame
12,722 on its way to M10. Reloading the escort at frame 7,200 restored
the same actor, action, four observers, health and position. It reached
victory at 13,059. Both runs required 900–903 to be complete. These are
scripted checks at 16 ms per simulation step.

## Rendering and memory

The supplied data contains 3,463 DDS members. The four DXT3 members in
`always3.dat` are HUD images. Previously their CPU pixel path returned
white and their block path returned immediately. The port now sends
eligible DXT3 blocks to the native UBC2 texture format. The original
DDS reader handles explicit four-bit alpha and four-color interpolation
when a CPU surface is needed.

A separate local comparison used all 21 retained levels of those four
members. Both original DDS access methods matched an independent BC2
decoder on 2,388 blocks and 38,208 texels. The data contained 3,122
distinct RGB colors, all opaque. The synthetic tests cover the other
alpha values. No image bytes are included here.

- Native upload advances the interleaved coordinates of each square tile
  directly. Output matched the pinned VitaGL swizzler across 1,200 cases
  covering DXT1, DXT3 and DXT5, both source alignments, single levels and
  complete chains from 4 to 2048 pixels on each axis.
- A metadata lookup no longer decodes a texture. On first CPU access the
  loader checks the reopened member's payload, format, dimensions and
  available levels. Failed hydration leaves the GPU image available for a
  retry. Decoding allocates a second image only for an actual RGBA upload.
- The text atlas converter expands A4R4G4B4 directly. A failed snapshot
  releases its partial resources. The original sentence renderer hides a
  failed atlas instead of drawing untextured glyph rectangles. Shadow and
  metal-map callers also handle a missing surface.

The [performance ledger](PERFORMANCE_HYPOTHESIS_LEDGER.md) records before
and after distributions for both layout changes. In the fixed M10
33 ms host route, peak live allocations were 222,750,320 bytes before
and 222,749,008 after. This difference is too small to support a claim
about whole-game memory. The [updated campaign estimates](campaign/MISSION_MEMORY_ESTIMATES.md)
use the same mip and residency rules as the tutorial. M08 and M09 have
62.89 MiB and 40.06 MiB of potential GPU texture residency respectively.
These are static estimates with optional 16-bit packing off. Actual peak
memory, image quality and frame pacing remain unmeasured on this source.

## Movies and audio

The Bink player drains samples buffered by the resampler at end of stream.
Each update makes at most two drain calls for up to one output block and
defers when the ring is full. The worker signals completion after the final
output and port drain. Movie statistics distinguish a button skip, an
external stop, a failed stream and natural completion. A late picture with
the final Bink timestamp remains eligible for display.

The clock keeps the last elapsed media time across a system or application
resume. It still counts ordinary long frames. A synthetic ten-second resume,
clock rollback, new movie, audio pressure, partial last block and late
final frame were tested through the production paths with host substitutes.
Actual audio output, lip sync, final draw and subtitle placement require
native verification.

## Host routes

The existing campaign runner used a starting game clock of 1,000 ms,
zero restarts and both simulation steps. The step sizes do not measure
frame rate. The assisted runs restored health and armor. No goals were
skipped. The earlier host binary predates the final atlas and metadata
review changes.

| Binary | Start | Step | Consecutive wins | Outcome | Restored | Teleports |
| --- | --- | ---: | --- | --- | ---: | ---: |
| Earlier | M03 | 16 ms | M03–M05 | M06 failed at 12/25 | 7,429 | 1 |
| Earlier | M03 | 33 ms | M03–M11 | Finished | 35,408 | 0 |
| Final | M03 | 16 ms | M03–M05 | M06 failed at 12/25 | 7,429 | 1 |
| Final | M03 | 33 ms | M03–M10 | M11 failed at 51/60 | 43,988 | 0 |
| Final repeat | M03 | 33 ms | M03–M11 | Finished | 35,203 | 0 |
| Final | M08 | 16 ms | M08–M10 | M11 failed at 39/60 | 32,922 | 0 |
| Final | M08 | 33 ms | M08–M11 | Finished | 18,996 | 0 |

Sydney died in the failed assisted escort runs. The evidence does not
justify changing the original loss conditions. The repeated M03 start
used the same final host hash and clock and completed all eight handoffs
and the M11 finale. By M05 goal 2 at 1,057.65 s,
the recorded positions differed. A fixed step alone does not guarantee
identical simulation.

None of the 18 independent unassisted starts completed a mission. The
runner recorded 16 player deaths and two M07 mission failures with zero
player health. These tests do not establish what a human can complete.

| Start | 16 ms last goal | 33 ms last goal |
| --- | ---: | ---: |
| M03 | 14/45 | 20/45 |
| M04 | 4/64 | 2/64 |
| M05 | 7/43 | 24/43 |
| M06 | 2/25 | 4/25 |
| M07 | 14/34 | 14/34 |
| M08 | 10/38 | 10/38 |
| M09 | 10/68 | 9/68 |
| M10 | 5/25 | 4/25 |
| M11 | 1/60 | 1/60 |

## Verification

- Parent `a8fa1b944cefa45d4862cd011b9b1d42e96b3b52`.
- 886 ordered patches, SHA-256 `05dcf4c4c73acb577627c531b621f27b212e0857dd159e7e942963abb17f1a48`.
- Final host SHA-256 `b5d57489182c5e81dd5859500ba7d35202086860c962abea2b50abfc54a1cea0`.
- 251 focused tests and 1,423 pure host tests passed. The fast build
  also passed 597 tests, 32 DDS alias checks and 13 render-state checks.
  These groups overlap. The texture tests include ASan and UBSan.
- Pinned VitaGL library SHA-256 `be33b25c4e14a262d26d4241a09ab889d2b3b3140cfaa11bd6dea51b98e6d207`.
- The `RenegadeVitaA31` ELF is 32-bit little-endian ARM EABI5 hard-float.
  The link audit found 1,637 script factories and 38 owner initializers.
  All seven compile checksums passed. A second build produced the same ELF.
  The compile fixture uses the existing `A3.5-dev209` label. No version
  or release was created.
- ARM ELF SHA-256 `6323b2f02292226e29dcda72352acf69cb5a099a71eb63b0d62a46080b5a1c75`.

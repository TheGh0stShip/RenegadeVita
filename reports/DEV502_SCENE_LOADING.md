# Dev502 campaign assets, audio and rendering

**December 29, 2026 · Internal diagnostic alpha**

Follow-up evidence covers [movement and performance on both consoles](DEV502_HARDWARE.md) and a [complete per-map W3D registry comparison](campaign/DEV502_ASSET_CORPUS.md).

One native build combines the changes below. The public downloads remain dev419 and dev433. No retail files or saves are included.

## What changed in the game

- The M03 drop sequence asks the GDI transport to play the original Chinook animation. M09 and M10 also request this clip. Its named hierarchy is absent. If that lookup fails, WW3D now checks the exact clip identifier, version, 60 frames, 30 Hz, node count and names at all six animated pivot indices on the transport. Both transport models have the same 1,020 bytes of pivot data. The animation keeps its own seven motion channels and original identity. No other animation takes this path.
- The recorded loading list now distinguishes a standalone hierarchy from a render object. The original tree manager owns the M01 and M11 head and body skeletons. The log merger recognizes the W3D chunk layout when it encounters new files.
- Two of the 406 shared particle definitions with rotation and frame tracks omit both initial records. The loader preserves the one timed rotation and starts the rotation and empty sprite track at the engine's zero defaults. It requires the paired layout and rejects partial records, duplicate tracks, nonfinite values in the compact rotation and times outside the unsigned millisecond range. The other 404 files use separate start records. The first-use check now requires the previously exempted emitter to load.
- The M11 dialogue fallback added to dev501 was missing from the generated sound table. GitHub [reported the mismatch](https://github.com/TheGh0stShip/RenegadeVita/actions/runs/52470505629/job/162320759430). The table now includes the original file reference. The canonical build checks it against the staged scripts before ARM compilation.

## Five-level comparison

The same requests ran through the original asset manager on the dev501 and dev502 host binaries. After loading each file, the test queried the registry with on-demand animation and tree loads disabled. These checks count registered assets, including repeated requests in different levels. They do not show how the effects look on screen.

| Level | Requests | Missing before | Missing after |
| --- | ---: | ---: | ---: |
| M03 | 3 | 3 | 0 |
| M06 | 11 | 5 | 3 |
| M09 | 3 | 3 | 0 |
| M10 | 3 | 3 | 0 |
| M11 | 4 | 2 | 0 |
| **Total** | **24** | **16** | **3** |

M06 has models and hierarchies for `L6_FALLFIRE02`, `03` and `05`. Their animation names remain unresolved. The stricter first-use test still fails for `L6_FALLFIRE02.L6_FALLFIRE02`. No animation from another object has been substituted. The numbered floor effect corrected in dev501 is a separate asset.

All nine levels from M03 through M11 completed two host loading and play cycles. M13 also completed both cycles with the emitter exemption removed. The original shared list still reports one rejected file out of 1,908 entries, down from three. The remaining file contains a duplicate prototype declaration. This is a loader result, and no visible loss has been established.

## Loading and renderer costs

The original render state still resets on framebuffer changes. The port now keeps texture object parameters until an upload, deletion, external state change or lifecycle reset affects them. Uploads invalidate the named texture and the stage bindings. Outstanding requests survive an in-place upload. A statistics reset now preserves the resident material buffer size.

A fixed 600-frame two-stage host test alternated offscreen and default draws. The immediate and cached paths issued 2,400 binds apiece and produced the same state fingerprint, `CE8F1185`. Sampler parameter writes fell from 9,600 to 24 in this six-texture fixture. A 200-seed comparison exercised reused names, batches and target switches. Separate tests covered partial upload failures and colliding texture IDs. The console workload uses many more textures.

The audio queue used to walk the whole plan on every frame while a speculative request waited for space. It now remembers how far a backward scan can find a reusable stream. Opening a stream a second time or reloading one after an eviction updates that bound. Shared effects and dialogue keep their original priorities. The extra tracking costs one index per queue.

A full-cache test used a 1,128-entry plan matching the length of the M08 plan. Times are microseconds per **120 blocked updates** across 101 host samples. Both versions kept the same open and eviction behavior. These small costs alone do not explain slow frames.

| Host queue | Median | p95 | p99 | Worst |
| --- | ---: | ---: | ---: | ---: |
| Before | 85.959 | 95.679 | 109.278 | 112.678 |
| After | 1.190 | 1.200 | 1.210 | 1.270 |

The new `unavailable` counter is a subset of `failed`. Across M03–M11 the plans contained 28 distinct unresolved names, including a null placeholder. In both cycles, every failed read-ahead request was unavailable from the mounted files. Some planned names are never requested. Playback still falls back to the original file factory. These counts cannot determine whether a player missed a sound.

## Checkpoints and progression

The clean M10 and M11 checkpoint tests ran 600 neutral frames at 16 ms in fresh host processes. M10 restored 541 observers and 362 objects. M11 restored 518 observers and 325 objects. Both restored one active conversation and kept full health and shields. The input checkpoint hashes were unchanged.

The final assisted route starting in M03 at a 33 ms simulation step passed eight missions and eight inventory handoffs. Sydney died in M11 during step 40. The failure arrived 4.98 seconds later at step 41 of 60, matching the mission controller's five-second delay. There were 35,849 assists, zero teleports and zero skipped goals. At 16 ms it lost Sydney in M06 at 12 of 25 after three handoffs, 7,429 assists and one teleport. A preliminary 33 ms replay had stopped in M07. These outcomes do not establish a stable clear. The port keeps the authored escort radii, event order and failure conditions.

## Build evidence

Final host validation passed 335 focused tests including the ASan, UBSan and TSan fixtures, plus 1,424 pure tests. The canonical build reused the historical dev318 host log and separately ran its current 604-case suite with one skip, followed by groups of 5, 32, 1 and 1. It applied 892 staged patches and linked 1,637 campaign script factories. The ARM ELF contains the new animation loader, texture upload and particle track paths.

All 18 artifact hashes and 19 identity checks passed. The VPK contains the SELF and six application metadata and presentation files. All seven files read back from Vita3K matched the VPK. The emulator stayed closed.

| Artifact | SHA-256 |
| --- | --- |
| Host | `d93d910d6e394ee8f3c09bda065457e5f271af25baf5b1d1f4217d8401c18020` |
| ARM ELF | `60396a658b1b39670d1eb19b9e5bfa3b962094d14162d743b748dc9edb9e9018` |
| SELF | `047f81d8e8c2042df7053be75315e64892770de95d89b01501237d470d759715` |
| VPK | `2ff93497fbf240970408f5d8e55f367de80dffcb74933ca5e65c978e76aac77c` |
| Ordered patch inventory | `15605011a556bee9395f9dbde0842a382b17f63ce25576cb7d667101069b3d5c` |

The next checks are ordinary mission progression, the M06 collapse and escort, the transport rotor animation in the original scenes, and repeated movement under renderer and audio load. No beta or physical acceptance is claimed.

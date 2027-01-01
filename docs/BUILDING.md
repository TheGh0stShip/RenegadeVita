# Building

`tools/build.sh` is the canonical build path. Use it for every candidate that may be handed to physical hardware.
The main download is [A3.5-dev541](releases/A3.5-dev541.md). Its player configuration uses `RENEGADE_BUNDLE_RETAIL_FONTS=0`, `RENEGADE_DEVELOPMENT_CHECKPOINT=0` and `RENEGADE_M00_DEMO=0`. The profiler defaults to off.
Use the [matching source tag](https://github.com/TheGh0stShip/RenegadeVita/tree/A3.5-dev541) and an unused build label. Record new hashes after rebuilding.

## First checkout

Start with the [developer quickstart](QUICKSTART.md). Use a case-sensitive Linux or WSL2 checkout with VitaSDK, Git, CMake, Ninja, Python 3, GNU patch, zip, unzip, sha256sum, ccache, host C++ and curl development headers, and ImageMagick's `convert`. Set both SDK variables to the same location.

```bash
export VITASDK="${VITASDK:-/usr/local/vitasdk}"
export RENEGADE_VITASDK="$VITASDK"
export PATH="$VITASDK/bin:$PATH"
arm-vita-eabi-g++ --version
```

Use a new numeric development label for local work. The examples below stop if you have not assigned one. Do not reuse a published tag.

## Retail fonts in local builds

Both packaging scripts include the original **Regatta Condensed LET** and **Arial MT** by default. Set `RENEGADE_RETAIL_ROOT` to the PC installation folder containing `54251___.TTF` and `ARI_____.TTF`. The default is `retail-pc/`. Use the parent of `Data/`.

```bash
export RENEGADE_RETAIL_ROOT="/path/to/Command & Conquer Renegade"
```

The build checks both files against the known retail sizes and SHA-256 digests. It accepts lowercase filenames, preserves the original bytes, and stores them as `fonts/54251___.TTF` and `fonts/ARI_____.TTF`. If either file is missing, ambiguous or different, packaging stops. Compile-only checks need neither font.

**Keep these VPKs private.** For a package to share, set `RENEGADE_BUNDLE_RETAIL_FONTS=0` before running either build script. This produces the seven-file package and uses the [external font layout](INSTALLING.md#filesystem-boundary). The diagnostic ZIP records the VPK digest and omits the VPK itself.

## Canonical build

**Maintainer path.** The current retail content hold stops `tools/build.sh` with exit 12 unless `RENEGADE_REUSE_HOST_VALIDATION_LOG` points to a genuine, completed canonical host log. Supplying retail data alone cannot satisfy this requirement. A reused log only records its original run. Without one, use the host checks above and the fast iteration route below.

```bash
: "${RENEGADE_CANDIDATE_LABEL:?Choose an unused A3.5-dev number}"
: "${RENEGADE_REUSE_HOST_VALIDATION_LOG:?Set the path to a completed canonical host log}"
export RENEGADE_CANDIDATE_LABEL RENEGADE_REUSE_HOST_VALIDATION_LOG
RENEGADE_M00_DEMO=0 bash ./tools/build.sh
```

Successful packaging also installs the title into the configured Vita3K environment without launching it. This does not deploy to hardware.

The canonical path checks host prerequisites, the pinned clean upstream source, retained host contracts, deterministic zero-fuzz staging, ARM ELF/SELF/VPK identity, the selected package inventory, SHA-256 manifests and diagnostics.

It produces a candidate-scoped VPK plus matching ELF, map, symbols, build report, compiler/host logs, source integration report, identity report, diagnostics bundle, and SHA-256 manifest. These generated artifacts remain outside Git.

The BINK dependency build is reproducible and limited to the FFmpeg pieces needed for Bink demux/video/audio decode, scaling, and resampling. It neither downloads RAD code nor packages a retail movie.

ImageMagick's `convert` renders the original, project-authored LiveArea PNGs
from [`assets/branding/`](../assets/branding/) during packaging. The candidate
label is burned into the background, gate and launch image on each build.
Every VPK contains `eboot.bin`, `param.sfo` and five LiveArea files.
The two fonts are the only additional files in a private build.
See [Project identity](BRANDING.md).

## Fast iteration

```bash
bash ./tools/build_ttfs_https_vita.sh
: "${RENEGADE_CANDIDATE_LABEL:?Choose an unused A3.5-dev number}"
export RENEGADE_CANDIDATE_LABEL
RENEGADE_FAST_SCOPE=compile RENEGADE_M00_DEMO=0 \
RENEGADE_INCREMENTAL_STAGE=1 bash ./tools/build_fast_candidate.sh
```

Fast builds reduce iteration work but are not canonical evidence. Before a physical handoff, run the canonical build for the exact candidate.

Always set the candidate label explicitly; the legacy script default is not
the public release label. Use a new number for
changed runtime code rather than replacing a published tag.
Do not restage sources while a compiler is running. Incremental staging
preserves unchanged file timestamps while applying the same zero-fuzz patches.

TTFS HTTPS uses project-local pinned curl/Mbed TLS libraries built by
`tools/build_ttfs_https_vita.sh`; it does not overwrite global SDK libraries.
Set `VITASDK` to the same root as `RENEGADE_VITASDK` for dependency scripts.
The fast path needs those dependencies prepared first on a fresh checkout.

Third-party dependency builds (vitaGL, FFmpeg/Bink, curl/Mbed TLS) can reuse
a content-addressed cache. It is off by default. Set
`RENEGADE_DEPENDENCY_CACHE=1` to use `build/dependency-cache` in this tree, or
set `RENEGADE_DEPENDENCY_CACHE_DIR` to share one cache between worktrees. A
dependency is restored only when its in-tree check fails and a cache entry
verifies against the same inputs (pinned source, ordered patches, script,
VitaSDK identity, flags). Any mismatch falls back to the normal build. See
`tools/dependency_cache.py` and `reports/tutorial/TUT_R1_DEPENDENCY_CACHE.md`.

## Fixed-function shader programs

[Published packs and the reusable cache](SHADERS.md) · The [export tool](../tools/export_ffp_cache.py) writes a tagged developer ZIP from the table shared by dev433 and dev541. Players install the VPK directly.

`port/renderer/vita/ffp_program_pack.inc` holds every vitaGL program the
renderer can select: 6 vertex and 1380 fragment programs, stored as compressed
blocks in the executable. `ww3d_vita_ffp_program_select.h` maps a draw
(`ShaderClass` bits, scene fog, bound stages, projection) to its program and
lists the whole set; levels and mods that use the stock shaders stay inside it.
At start the likely programs and their blended variants are created
(`tools/ffp_program_draws/`: the census of the retail models and the draws of
host runs), and the first loading screen unpacks the rest, just under 1 MB, so
that a first use in play costs neither storage nor decompression. The program cache on storage and
the runtime compiler remain as fallback.

The pack carries the vitaGL cache tag, which names the program text. When the
text changes the tag changes, the pack stays closed and programs are compiled
on first use as before, so `tools/test_vita_ffp_program_set.py` fails until the
pack is made again:

1. Install a development checkpoint of the new build. Put the line `RVFB1 1`
   in `ux0:data/renegade/user/config/ffp-batch-v1.txt` and start the game. It
   compiles one program per frame, the whole set once, and leaves new or changed programs
   and `receipt.txt` in `ux0:data/renegade/user/ffp-batch/`. The request is
   used up by one start.
2. Pack the result. `$TAG` is in the receipt; `$PROGRAMS` holds `v/` and `f/`.

```bash
g++ -std=c++17 -w -Iport/renderer/vita -Iport/compatibility/include \
    -Istaging/ww3d2 -Istaging/wwlib -Istaging/wwmath -Istaging/wwdebug \
    tools/vita_ffp_program_list.cpp -o build/ffp_list
build/ffp_list all > build/ffp-all.txt
build/ffp_list likely tools/ffp_program_draws/*.txt > build/ffp-likely.txt
python3 tools/pack_ffp_programs.py "$PROGRAMS" --all build/ffp-all.txt \
    --likely build/ffp-likely.txt --tag "$TAG" \
    --output port/renderer/vita/ffp_program_pack.inc
python3 -m unittest tools.test_vita_ffp_program_set tools.test_vita_ffp_program_cache
```

With an unchanged generator the same request checks the pack: the receipt says
`same` or `different` for each program, with its compile time. `RVFB1 20`
checks every twentieth. Matching programs need no output file. For a full repack,
use a clean directory and check that every expected key is present. The
[exported cache](SHADERS.md) provides the complete set for the matching tag.

A program first used after the loading screen is logged as
`first-use: ... phase=play` with its key and cost. `kind=compile` and
`kind=storage` must not appear there.

## Configuration

| Variable | Purpose |
| --- | --- |
| `RENEGADE_VITASDK` | VitaSDK root; defaults to `/usr/local/vitasdk`. |
| `RENEGADE_BUILDER_ROOT` | Managed output root when writable. |
| `RENEGADE_DIST_ROOT` | Explicit artifact lookup/output override. |
| `RENEGADE_BUILD_JOBS` | Parallel build jobs. |
| `RENEGADE_CANDIDATE_LABEL` | Internal candidate identity such as `A3.5-devNN`. |
| `RENEGADE_RETAIL_ROOT` | Host retail root used only for validation. |
| `RENEGADE_SOURCE_CACHE` | Optional cache for pinned source dependencies. |

The PowerShell wrapper only invokes the same Bash builder through WSL. Prefer the Bash command for reproducible diagnostics.

## Before handoff

```bash
python3 tools/verify_repo_hygiene.py --root .
python3 tools/verify_public_docs.py --root .
python3 -m unittest tools.test_verify_public_docs tools.test_verify_repo_hygiene
```

Retain matching artifacts and read [Current status](CURRENT_STATUS.md). A successful build is not proof of physical gameplay.

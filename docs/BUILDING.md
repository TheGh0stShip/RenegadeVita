# Building

`tools/build.sh` is the canonical build path. Use it for every candidate that may be handed to physical hardware.
The current published candidate is
[A3.5-dev287](https://github.com/TheGh0stShip/RenegadeVita/releases/tag/A3.5-dev287).

## First checkout

Start with the [developer quickstart](QUICKSTART.md). Use a case-sensitive Linux or WSL2 checkout with VitaSDK, Git, CMake, Ninja, Python 3, GNU patch, zip, unzip, sha256sum, ccache, host C++ and curl development headers, and ImageMagick's `convert`. Set both SDK variables to the same location.

```bash
export VITASDK="${VITASDK:-/usr/local/vitasdk}"
export RENEGADE_VITASDK="$VITASDK"
export PATH="$VITASDK/bin:$PATH"
arm-vita-eabi-g++ --version
```

Use a new numeric development label for local work. The examples below stop if you have not assigned one. Do not reuse a published tag.

## Canonical build

**Maintainer path.** The current retail content hold stops `tools/build.sh` with exit 12 unless `RENEGADE_REUSE_HOST_VALIDATION_LOG` points to a genuine, completed canonical host log. Supplying retail data alone cannot satisfy this requirement. A reused log only records its original run. Without one, use the host checks above and the fast iteration route below.

```bash
: "${RENEGADE_CANDIDATE_LABEL:?Choose an unused A3.5-dev number}"
: "${RENEGADE_REUSE_HOST_VALIDATION_LOG:?Set the path to a completed canonical host log}"
export RENEGADE_CANDIDATE_LABEL RENEGADE_REUSE_HOST_VALIDATION_LOG
RENEGADE_M00_DEMO=0 bash ./tools/build.sh
```

Successful packaging also installs the title into the configured Vita3K environment without launching it. This does not deploy to hardware.

The canonical path checks host prerequisites, the pinned clean upstream source, retained host contracts, deterministic zero-fuzz staging, ARM ELF/SELF/VPK identity, VPK contents, SHA-256 manifests, diagnostics, and retail exclusion.

It produces a candidate-scoped VPK plus matching ELF, map, symbols, build report, compiler/host logs, source integration report, identity report, diagnostics bundle, and SHA-256 manifest. These generated artifacts remain outside Git.

The BINK dependency build is reproducible and limited to the FFmpeg pieces needed for Bink demux/video/audio decode, scaling, and resampling. It neither downloads RAD code nor packages a retail movie.

ImageMagick's `convert` renders the original, project-authored LiveArea PNGs
from [`assets/branding/`](../assets/branding/) during packaging. The candidate
label is burned into the background, gate and launch image on each build. The
package contains only `eboot.bin`, `param.sfo` and five title-scoped artwork
files; it does not include retail data. See [Project identity](BRANDING.md).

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
the public current candidate. Use a new number for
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

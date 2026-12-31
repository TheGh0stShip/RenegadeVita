# Developer quickstart

To play on hardware, [install A3.5-dev419](INSTALLING.md). The [A3.5-dev433 prerelease](releases/A3.5-dev433.md) has separate checksums and restart test results. The steps below are for work on the engine.

Both downloads and current source builds include [precompiled shader programs](SHADERS.md). A normal build uses the checked-in pack automatically. No console cache import is needed.

## Clone the source

Use Linux or WSL2 with Git, Python 3, Bash and GNU patch. Keep the checkout on a case-sensitive filesystem.

```bash
git clone --recurse-submodules https://github.com/TheGh0stShip/RenegadeVita.git
cd RenegadeVita
git submodule update --init --recursive
git -C upstream/CnC_Renegade status --short
```

The final command should produce no output. Keep EA's submodule pristine. Edit the platform code under `port/` or add a deterministic staging patch.

## Run a first check

These checks require neither a Vita nor retail files.

```bash
python3 tools/verify_public_docs.py --root .
python3 tools/verify_repo_hygiene.py --root .
python3 tools/run_host_tests.py --check-manifest
```

To exercise recent soldier movement work, install g++ with AddressSanitizer and UndefinedBehaviorSanitizer support. Run from the repository root with the matching staged sources.

```bash
python3 -m unittest -v tools.test_innate_target tools.test_squad_movement
```

The tests exercise the original and changed callbacks with simulated world inputs. They cannot validate full campaign behavior.

## Compile for Vita

Local VPK builds read the two [original PC fonts](BUILDING.md#retail-fonts-in-local-builds) from `RENEGADE_RETAIL_ROOT`. For a shareable VPK, export `RENEGADE_BUNDLE_RETAIL_FONTS=0` before packaging. A compile-only pass needs no retail fonts.

Read [Building](BUILDING.md) for SDK configuration, dependencies, a compile-only pass and the retained validation requirement for packaging. A clean checkout does not contain a completed canonical host log.

[Development workflow](DEVELOPMENT.md) · [Architecture](ARCHITECTURE.md) · [Contribution guide](../CONTRIBUTING.md) · [Current status](CURRENT_STATUS.md)

# Shader cache on PS Vita and PlayStation TV

**Install the VPK as usual.** All three public packages below carry precompiled vitaGL shaders inside `eboot.bin`. Keep `ur0:/data/libshacccg.suprx` installed for other programs and first-use compilation. Leave any existing cache in place. You can use the same VPK on another Vita or PSTV without copying files from your first console.

| Download | What the executable contains | What happens at startup |
| --- | --- | --- |
| [dev541 main download](releases/A3.5-dev541.md) | 6 vertex and 1,380 fragment programs | The embedded pack matches dev433. The developer cache ZIP is optional on both systems. |
| [dev419 previous release](releases/A3.5-dev419.md) | 4 vertex and 14 fragment programs | Existing matching files take priority. Other variants can compile as you play. |
| [dev433 prerelease](releases/A3.5-dev433.md) | 6 vertex and 1,380 fragment programs | The renderer prepares 39 frequently used programs and 83 combinations, then unpacks the rest during loading. Matching disk entries and the compiler provide a fallback. |

The dev541 player executable contains the same 84,344-byte compressed table as dev433. Its SHA-256 is `1d20b9cfa160b77377b5e8c516c57cbdd7f90e6df9bfce8952be982780450903`. [See the hardware cache review](../reports/DEV540_TEXTURES_AUDIO_AND_WEATHER.md#controls-and-shaders).

I checked the published VPKs against their tagged sources. All 18 starter programs are present in dev419. The 84,344-byte compressed table in dev433 matches [the source pack](https://github.com/TheGh0stShip/RenegadeVita/blob/A3.5-dev433/port/renderer/vita/ffp_program_pack.inc) and internal dev518 byte for byte. [Verification details](../reports/DEV518_CAMPAIGN_AND_SHADERS.md#shader-verification) include tests on both types of hardware. These counts describe the fixed-function renderer. They do not guarantee a hitch-free first visit to a mission.

## Optional cache for developers

[Download the tagged cache ZIP](https://github.com/TheGh0stShip/RenegadeVita/releases/download/A3.5-dev541/RenegadeVita-ffp-6e7fe40-m28-w0-p1ebc26ded322.zip) · [SHA-256 file](https://github.com/TheGh0stShip/RenegadeVita/releases/download/A3.5-dev541/RenegadeVita-ffp-6e7fe40-m28-w0-p1ebc26ded322.zip.sha256) · [Export tool](../tools/export_ffp_cache.py)

```text
137b2b99a3334905424ee5db743e3dbf1252953763a71119d6e20f2a1d61f9e7
```

Use this archive to reproduce the dev541 or dev433 pack or test the disk fallback on a matching build. Installing it alongside either of these VPKs duplicates the shaders already inside. **Do not install this ZIP on dev419, in Vita3K's host shader cache or in a global vitaGL folder.** The cache tag must match exactly. Never rename it to force a match.

The archive contains 1,386 keyed `.gxp` files and a 39-entry `program-keys.txt` made from the renderer's startup selection. It also includes the vitaGL notices and licenses. It contains no compiler module, PC game files, device logs, profiles or saves.

The matching title-specific directory is
`ux0:data/renegade/cache/vitagl-shader-cache/ffp-6e7fe40-m28-w0-p1ebc26ded322/`.
For a clean developer test, close the game, verify the ZIP and extract the single tagged folder into its parent only if the folder is absent. Keep the original `v/`, `f/` and `program-keys.txt` layout. Never overwrite another player's cache. The separate mission file lists under `user/cache/` depend on local play and are excluded.

## Check a gameplay run

The [dev534 handheld review](../reports/DEV534_GAMEPLAY_PERFORMANCE.md#shader-reuse) checks what the game actually compiled. A first link can combine programs that are already in the executable. It does not mean the console compiled a shader.

After closing the game and verifying the session log, run the [audit tool](../tools/audit_ffp_runs.py) on the host. Give each audit a new private output directory.

```bash
python3 -B tools/audit_ffp_runs.py "$RUN/verified-session.log" \
  --output "$RUN/shader-run" --vdb-src "$VDB/src" --profile "$PROFILE"
```

For a log-only audit, omit both device arguments. You can give the tool several distinct verified logs. It reports individual first uses separately from overlapping level totals. Check `receipt.json` even if the tool exits with status 1. Incomplete startup evidence, a disk load, a compile or a lost event all need review.

With an idle paired Vita or PSTV, the tool also compares the two program directories for the current tag with the reviewed pack. It downloads only new or changed binaries and checks their size, SHA-256, header and stage. The console stays unchanged. Keep `cache/review-keys.lst` and any matching files private. Reproduce a new key with the [matching generator](BUILDING.md#fixed-function-shader-programs), check the relevant draw and validate a rebuilt VPK before updating the shared pack.

## Reproduce the archive

After the [vitaGL build](BUILDING.md#fixed-function-shader-programs), run these commands from the repository root with a new output filename.

```bash
python3 -B -m unittest tools.test_vita_ffp_program_set tools.test_vita_ffp_program_cache
python3 -B tools/export_ffp_cache.py build/RenegadeVita-ffp-6e7fe40-m28-w0-p1ebc26ded322.zip
```

The exporter checks the reviewed pack and license hashes. It reads only the source table and the two pinned vitaGL license files. To regenerate the table, set `PROGRAMS` to the extracted `ffp-…` directory and follow the [packing instructions](BUILDING.md#fixed-function-shader-programs). A changed generator requires its own matching pack.

If a level pauses, [report where it happened](https://github.com/TheGh0stShip/RenegadeVita/issues/new?template=physical-test-report.yml). Mention the build and whether you had visited the area before. A report from a single playthrough is useful.

# Campaign dialogue, prisoner routes and shader verification

**December 30, 2026 · Internal builds A3.5-dev517 and dev518.** [Dev419](../docs/releases/A3.5-dev419.md) remains the main download. [Dev433](../docs/releases/A3.5-dev433.md) is the public prerelease. [Report a problem from either build](https://github.com/TheGh0stShip/RenegadeVita/issues/new?template=physical-test-report.yml).

## Dev518

- [M05](campaign/M05_READINESS.md#resistance-dialogue-in-m05-and-m07) and [M07](campaign/M07_READINESS.md#bridge-civilian-replies) now use the resistance civilians' authored lines instead of a failure line or a missing entry.
- [M10](campaign/M10_READINESS.md#gate-dialogue-in-dev518) checks completed objectives before choosing the second and third gate lines. Progress can continue when a line cannot start. Buffered reads and forward seeks also avoid redundant work. [Gate and file changes](https://github.com/TheGh0stShip/RenegadeVita/commit/046eec69)
- The [texture and settings changes](https://github.com/TheGh0stShip/RenegadeVita/commit/32e8e27278ed9e3572c73f70c970a448a24e9d4c) restore full RGB565 values on CPU readback and save both sets of Configuration changes together. A failed write leaves the last good file in place and can be retried by closing the dialog again.

The December 29 host run passed 454 modules covering 2,425 cases, including 650 cases in 180 sanitizer modules. The texture audit covered 3,463 DDS images and 22,650 levels. It detected 8,578 pure-white samples across 581 images. Direct device texture output still needs a visual check.

All nine M03–M11 saves loaded in fresh host processes. An earlier assisted 33 ms host run of this work finished all 12 campaign missions with protection and restored points. The final unassisted pilot tried each of M03–M11 at 16, 33 and 50 ms. Of 27 attempts, 23 ended with player death, three with mission failure and one at the time limit. Those results describe automated play. They cannot establish what a player can finish.

The canonical build used 932 patches and registered 1,637 scripts. All 19 identity checks and 18 manifest entries passed. The seven installed Vita3K files matched the VPK. Vita3K was not launched.

### M11 on PlayStation TV

On December 30, the paired PSTV played both opening movies, loaded the M11 save through the menu and recorded 240 frames. The player moved, opened EVA and returned to the main menu. The game then exited cleanly. The original executable and 23 saved files matched their backups after restoration.

| Measured intervals | FPS | Median | p95 | p99 | Worst | Over 33.33 ms | Mean simulation / render |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| First 119, stationary | 33.22 | 29.71 ms | 34.55 ms | 35.27 ms | 35.57 ms | 9 | 9.00 / 20.91 ms |
| 51 with position changes | 31.24 | 31.81 ms | 36.49 ms | 39.91 ms | 40.86 ms | 14 | 11.65 / 20.09 ms |

The [dev516 walk](DEV516_DENSE_GRID.md) averaged 31.07 FPS with the same 14 late intervals. The small difference in one run gives no clear evidence of a speedup. Both runs had at least 156,317,344 bytes free in VitaGL and 14,680,064 bytes free in system user memory. Dev518 reported zero missing textures, backend errors or audio write failures. The shader pack linked all 83 combinations and opened 30 of 30 blocks without failures. A visual check of the affected textures and player confirmation of the dialogue are still pending.

Frame CSV SHA-256 `6c8fed57ee96304dcd876109c3bfd388958c4d21cf2b10252df749e78c0e2091`. Session log SHA-256 `ed395b17982415d6d20069d71593aa7d74a2678d6bbcbdfb4ac8b65403003f06`.

## Dev517

The [M08 prisoner change](https://github.com/TheGh0stShip/RenegadeVita/commit/59b5d7e3) leads prisoners to the first node of their authored exit paths. In the [focused host trials](campaign/M08_READINESS.md#prison-exits-under-test) all 12 reached that node. Six completed the path and six died. The same build reuses mesh transforms and corrects compressed texture block and mip handling.

On December 29 a physical PSTV loaded **M03** from a save, recorded 296 frames and exited cleanly. The first 119 stationary intervals averaged 40.23 FPS, with 12 over 33.33 ms. This short stationary measurement says nothing about M08 prisoner survival or sustained movement. The original executable was restored. Frame CSV SHA-256 `880d2248010be57b4c4a9123f5a01c8e49af4b6f9c95d18c12fb8a31f31de58c`.

## Shader verification

Both VPKs were downloaded from GitHub on December 30. Their package and executable digests matched the published tables. The dev419 executable contains all 18 starter programs from its tag. The dev433 executable and dev518 each contain one copy of the same 84,344-byte compressed table, SHA-256 `1d20b9cfa160b77377b5e8c516c57cbdd7f90e6df9bfce8952be982780450903`.

The [cache export](../docs/SHADERS.md) produced identical ZIPs twice. After extraction, the native key reader accepted the 5 vertex and 34 fragment startup keys and rejected the dev419 tag. Repacking the 6 vertex and 1,380 fragment programs with the renderer's key lists reproduced the original include byte for byte. All 22 shader selection, cache and census tests passed. The copy downloaded from GitHub matched the original ZIP.

In separate M03 sessions on handheld dev506 and PSTV dev517, the engine loaded 39 startup programs, linked all 83 combinations and unpacked all 30 blocks (916,320 bytes) with zero failures. These runs exercised the embedded pack. We have not measured a speedup from installing the optional loose cache.

## Internal package identity

| SHA-256 | Dev517 | Dev518 |
| --- | --- | --- |
| VPK | `8cf3f67b962c82efddb164314b4df99cd05d5f87f0ff06572eaf44cbbaac186f` | `26c08fac0ddf84afc91cc3fb5ad867cf32270f19dcabf1719eb94e420b1b9d1c` |
| ELF | `1e7c8da7048977fe358264cde7e7769cbe244c72468401234a31b2fdc55341e0` | `51381a2f05e677b5592d8e61808ac9e284d5deb8bfea29be6e41360c330c671e` |
| SELF | `077daab549bbf07978502065ae114e9a485b6208b8e6529cf640a76c034996f6` | `fe91b3d951ee26688ed922c68103945eb7d4f86d77aa5facafbdb95714380b8f` |
| Diagnostics | `0d38d5abb34fa99cb77caa133ed4c3cf191522aad367978900937374a10ee3b0` | `41d4ea9ea17ac871bfff652436c03fbb1fb77464c10919b14a64652604179396` |

These checks follow the cutoff of the [December 29 engineering report](ENGINEERING_STATUS.md). Its launch counts remain unchanged.

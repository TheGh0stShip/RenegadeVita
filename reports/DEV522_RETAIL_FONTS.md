# Retail fonts, controls and campaign interactions

**A3.5-dev521 and dev522 · Internal alpha · December 31, 2026**

[Dev521 source](https://github.com/TheGh0stShip/RenegadeVita/commit/eb17fa9dfb2bef45db8ebf5af24068989206b63a) · [Dev522 source](https://github.com/TheGh0stShip/RenegadeVita/commit/038ea7d9a4e42b8cf35c443a96eacd1877378fb1) · [Public downloads](../README.md) · [Install guide](../docs/INSTALLING.md)

## Which files do players need?

Dev419 and dev433 still need both loose fonts beside the retail `Data/` folder. The [local build](../docs/BUILDING.md#retail-fonts-in-local-builds) packages the two original PC fonts by default. A complete VPK install puts them in the application. The PC game data still goes in `ux0:data/renegade/retail/Data/`.

| Face | Application path | Bytes |
| --- | --- | ---: |
| Regatta Condensed LET | `app0:/fonts/54251___.TTF` | 30,093 |
| Arial MT | `app0:/fonts/ARI_____.TTF` | 70,788 |

The packager checks each file's size and SHA-256 against the retail pair. Both files must match. FreeType reads those fonts for the original WW3D text renderer. A missing or unreadable face falls back to the game's file lookup. Dev522 also handles a font that opens but has no usable character map.

Keep the bundled VPK private. Source and documentation contain no TTF files. Use `RENEGADE_BUNDLE_RETAIL_FONTS=0` for a seven-file package that requires the player's own loose fonts. Diagnostic archives record the VPK checksum and exclude the VPK.

## What changed in dev522

- **Long messages.** The sentence renderer kept 16 texture pages inline. Extra pages lost their text and leaked a renderer and texture each. It now grows the list before allocating the next renderer.
- **Menus and HUD.** Renamed buttons and headings now draw the glow for their current label. After loading or closing EVA, a message's background and text use the same HUD coordinates. The startup screen says “Opening the game files.”
- **Controls.** Cross accepts a highlighted dropdown choice after D-pad navigation. Up on the first item keeps the selection. Replacing a long entry with a shorter one shows the beginning of the new text. Confirming a key reassignment keeps pending sensitivity, invert-look and camera edits.
- **M03 beach radio.** Walking out of range or an interruption used to silence the remaining messages. The next interaction retries the unfinished one.
- **M05 guide and supply escorts.** A hold order could look like arrival when it replaced the current walk. Only normal completion now counts as arrival. Interrupted lines release the interaction so the player can ask the civilian to move again.

## What the host tests show

The text test drove the staged sentence renderer and its original vector with synthetic glyphs and a recording surface. It compared normal page packing with a larger-page reference. The test measures text coverage and resource ownership. It cannot predict console frame rate or how often a player reaches the limit.

| Test | Before | Dev522 |
| --- | ---: | ---: |
| Different results across 400 layouts | 10 | 0 |
| Visible texels in a nine-message, 27-page case | 45,822 of 77,238 | 77,238 of 77,238 |
| Leaked renderers after ten rebuilds of that case | 110 | 0 |
| Stale label glows | 9 | 0 |
| Incorrect message backgrounds in seven checks | 5 | 0 |
| Failed keyboard / dropdown / rebind checks | 3 / 11 / 6 | 0 / 0 / 0 |

The retail M03 and M05 archives contain the radio, guide and escort script bindings. Probes compiled the staged scripts with the engine's conversation or action callbacks and simulated surrounding objects. Four radio checks and five guide or escort checks failed before the change and passed afterward. These included hold orders at three and eight seconds and refusal by a higher-priority line. All nine campaign saves tested from M03 through M11 loaded in fresh host processes and ran for 600 frames on each side of the save. The checks cover early reloads only.

## PSTV captures

On a physical PlayStation TV, I launched the dev522 executable and both fonts extracted from the verified VPK. I used the normal Single Player and Load Game menus to open a prepared M05 save, entered EVA, returned to the main menu and quit through the game. The device log recorded a clean exit. The original executable and all 23 tracked files, including saves and settings, matched their backups after the test.

Every one of the five font checks reported the two application paths and visible glyphs for both A and 0 in all 15 styles. The first image shows the original sentence renderer drawing each style in a requested test frame. The second shows EVA during the same run. The [capture procedure](../docs/DEVELOPMENT.md#check-all-15-text-styles-on-pstv) is opt-in.

![All 15 retail text styles drawn at their own sizes on PSTV](../docs/media/pstv/dev522-fonts.png)

![EVA menu during the M05 hardware test](../docs/media/pstv/dev522-eva.png)

I verified all 43 images against their PSTV file hashes and inspected the font sheet, main menu, Single Player, save list, loading screen, gameplay HUD and EVA. Dev521 had also returned all 15 samples and 37 verified images. The screenshots are lossless PNG conversions of native 960 × 544 captures.

The samples establish that the packaged fonts display on this PSTV. Other languages, whole subtitle tracks, the new mission interactions in ordinary play and full campaign acceptance remain open.

| Original dev522 evidence | SHA-256 |
| --- | --- |
| Session log | `8cdc853659fae1461cdf4e1d54297133621bb66e77e470d46e890c084d476cbb` |
| Font sheet BMP | `5b91f63fa73b41c34178945c08917e091ad35d4969f2af20fc3fe16164b343db` |
| EVA BMP | `f6279c664ca763162e4aac2f6b4de75a847cad5475ace8209c5428f398169c28` |

## Handheld captures

**The PS Vita and PSTV produced identical font sheets and M05 loading screens.** I compared the original 960 × 544 BMP files byte for byte. The [font sample above](#pstv-captures) shows the result on both devices.

On the handheld, I used the game's development controls to select Single Player → Load Game and open the same M05 save. The game read both TTFs from the installed application at each of three checks. All 45 style checks showed visible letters and numbers. I verified all 40 stills against the hashes from the device and reviewed the menu, save selection, loading screen, HUD and EVA.

![Deadly Reunion briefing and loading hints on PS Vita](../docs/media/vita/dev522-loading.png)

![M05 in play on PS Vita with the civilian label and HUD](../docs/media/vita/dev522-hud.png)

**Exit testing used a separate run.** The first remote Cross command failed at the main menu. The second run yielded the pictures above. The test driver stopped the game after a button transfer failed in EVA. For the last run, I disabled recording and loaded the same M05 save directly through the development checkpoint option. I opened EVA, confirmed Exit Game, returned to the main menu and quit normally. The log recorded all 15 styles at five points in that run and a clean shutdown. After every test, the original executable and all 29 tracked handheld files matched their previous hashes.

| Original handheld evidence | SHA-256 |
| --- | --- |
| Menu and capture log | `6a83b98dad8ab516c89753e3f3818cf66b187518817cd41cc65af0aa552dbbf0` |
| Font sheet BMP | `5b91f63fa73b41c34178945c08917e091ad35d4969f2af20fc3fe16164b343db` |
| M05 loading BMP | `40bb308135551fe7094bea21df088be52a160bf30a6bcdae5045483f8d9b6e15` |
| HUD BMP | `ca5c3a2b072119519d37bacebb075f2fe6f39ac488bef20047431db4acfbb3af` |
| EVA BMP | `6cd50928d854e70b8598300439f63fb1851fb5e42207805638b7813fd3d17f2d` |
| Separate exit log | `170fe456d103cf5e508bc15e82a109578ec9daee8161f231974b45f4ee994963` |

## Build checks

Dev522 used 943 zero-fuzz patches and linked 1,637 script factories. All 20 identity checks and 18 manifest entries matched. All nine files installed in Vita3K matched the VPK, including both original fonts. The emulator stayed closed. All 16 files in the diagnostic ZIP matched its relative-path manifest.

The independent host run passed all 455 modules. It reported 2,436 cases across the suite, including 658 cases in 181 sanitizer modules. Two cases skipped in the full run, then passed in a 29-case rerun with the current engine and a fresh M00 typed discovery receipt. The build's main contract group ran 609 checks with one skip. Packaging still uses the retained dev318 integrated validation log while full retail content admission is open.

| Dev522 artifact | SHA-256 |
| --- | --- |
| Private VPK | `2c4ad84b29464875008980b753a47678364925fa1f5c44db2c749ee8a2c2d6fd` |
| ARM ELF | `25133d2d2e055af4645b5ac4673d7da814f8258256b1f35237d8f235fbfd9663` |
| SELF | `d1f5894446e46793c9c01dc1d39c477ba0c1d213af1c428e11c1db3b1c060991` |
| Diagnostics | `67f8af1f57aa01126224c5c4338e41b0116875d3fc56e886ed5d2bb20f0838b9` |
| Host runtime | `33765ff452f01b544e5894362f73c2b7b72362056c61116ee7832b7d96ceea48` |

The dev521 and dev522 builds used the development checkpoint option for [one-launch font testing](../docs/DEVELOPMENT.md#check-all-15-text-styles-on-pstv). The recorder affects timing. Neither build is a public release.

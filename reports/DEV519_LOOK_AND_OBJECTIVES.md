# M06 objective prompts and shader cache checks

**A3.5-dev519 · Internal alpha · December 30, 2026**

[Source at build time](https://github.com/TheGh0stShip/RenegadeVita/commit/6def8cea230b13c783ecd1561ff8241b6b661135) · [Public downloads](../README.md) · [Controls](../docs/CONTROLS.md#invert-vertical-look)

## Campaign

M06 has two panels for the same secondary objective. Using either panel now clears both prompts, and the mission queues the response only once. If the briefing starts later, the HUD no longer points at a missing or already used panel. [Six paired engine trials and 96 focused cases](campaign/M06_READINESS.md#shared-objective-609--december-30-2026) cover both choices. The script uses the existing save fields.

All nine M03–M11 host saves reloaded in fresh processes with the original audio provider and a 24 MiB read-ahead budget. These tests cover the opening 600 frames and a further 600 after reloading on each map. They make no claim about reaching the end of a mission.

## M06 on PlayStation TV

The paired PSTV played both opening movies and loaded the same M06 save through the original menu. The session recorded 277 frames. The player had control, moved forward, opened EVA, returned to the menu and quit cleanly. The objective count rose from three to four by frame 232. The run did not reach the two panels. It cannot confirm either the prompt fix or campaign-wide performance.

| Frame intervals | FPS | Median | p95 | p99 | Worst | Mean simulation / render |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| First 119 | 60.03 | 16.68 ms | 18.42 ms | 20.56 ms | 21.28 ms | 4.21 / 12.32 ms |
| 78 with position changes | 59.94 | 16.68 ms | 18.16 ms | 19.58 ms | 21.70 ms | 5.79 / 10.82 ms |

Intervals use differences between consecutive monotonic timestamps. Neither sample exceeded 33.33 ms. Minimum free memory was 159,054,528 bytes in VitaGL and 15,728,640 bytes in system user memory. The log recorded 83 linked shader combinations and all 30 blocks opened with zero failures. No missing textures, backend errors or audio write failures were recorded. The [dev518 M11 walk](DEV518_CAMPAIGN_AND_SHADERS.md#m11-on-playstation-tv) covered a different map and cannot serve as a performance baseline.

The final idle check failed once after restoration. A read-only recheck verified the original executable, all 23 backed-up files, removal of the temporary save and an idle device. The game was launched once.

Frame CSV SHA-256 `f626d5eab78a3d21cacfa190d01b6e0063dda6f66d6a52c98769718195e7cb30`. Session log SHA-256 `506c6f3996bca18fb8cdaa21182382166bb90cdca89579d946405318b1705d03`.

## Right-stick direction

Both public builds have the setting. The [controls guide](../docs/CONTROLS.md#invert-vertical-look) gives the steps for each. Dev419 sends Enter when the player presses Cross. Its original checkbox accepts a click or Space. [Dev433 added Enter support](https://github.com/TheGh0stShip/RenegadeVita/blob/A3.5-dev433/port/patches/wwui-a35-controller-dialog-controls.patch#L1-L12).

**PSTV, December 30.** I tested the executable from the public dev433 VPK on the paired PSTV. After both intros, four Down presses selected Options. Two presses of Cross opened Controls on the first tab. Three Right presses, four Up presses, Cross and Circle saved `MouseInvert=yes`. After a clean quit and relaunch, the same sequence changed it back to `no`. That was the only difference between the two profile files. Sensitivity stayed at 0.5 and vehicle targeting stayed uninverted.

Both sessions exited cleanly and all 36 button presses released. The original executable, 23 tracked files and startup receipt matched after restoration. The temporary profile was removed. The tested SELF has SHA-256 `e1029f3613326e35591b4a9207e3da5a6bb1b88e3edd588e9fdfd8b488d5e385`. These checks cover menu input and persistence. In-game camera motion on hardware, dev419 touch input and the PSTV system touch pointer still need direct checks.

On the host, starting on the first Controls tab, three Right taps and four Up taps reached the checkbox on both layouts. Cross toggled it and Circle saved it. A fresh process loaded each setting. In a separate run with the original checkbox handler, Cross left the setting unchanged and a pointer click toggled it. This isolated the input difference.

On the host, a menu test changed the checkbox, exited Controls and reloaded the saved profile. Look direction, sensitivity and bindings survived. In a separate check of the original camera, the host held the right stick up, down, left, right or centered for six frames on M06 and M11. All 60 combinations of direction, checkbox state, map and 16, 33 or 50 ms timing behaved as expected. The checkbox reversed vertical movement. Horizontal turns matched exactly, and a centered stick did not move the camera.

## Shaders

The [pack reader](../port/renderer/vita/ww3d_vita_ffp_program_pack.cpp) now checks the generator tag on every renderer start. A mismatch disconnects the previous program source. Switching back reuses the same allocations. The optional developer export also rejects short output and counts failed writes as failures. The 22 focused shader tests covered the full 1,386-program table, both build configurations, a changed cache tag, truncation and an unwritable destination. The ARM executable contains a single 84,344-byte table in its loadable segments. Its SHA-256 matches the [dev433 cache](../docs/SHADERS.md) after repacking, `1d20b9cfa160b77377b5e8c516c57cbdd7f90e6df9bfce8952be982780450903`.

## Build verification

The host suite passed 455 modules with 2,428 cases, including 653 in 181 sanitizer modules. The packaging script reused the retained dev318 integrated host log. Its separate 606-case contract run skipped the optional engine factory test, which passed in the full suite. All 933 staging patches applied with zero fuzz. The ARM build registered 1,637 script factories, disabled development checkpoints and passed 19 identity checks. All 18 manifest hashes and all seven installed Vita3K files matched. The emulator was left closed.

| Artifact | SHA-256 |
| --- | --- |
| VPK | `33ba57d7a758923192fe436400c065c096f9dca2f2b13c2ae951649038943909` |
| ELF | `00d16a917d518f4864a039792d3b510ea1c97e1ef546b19bbcc7367ff8c85352` |
| SELF | `7b3e1cc1372ce3e925b1c95f34a9fd273634e009cb5c9ab8993edede802e318c` |
| Diagnostics | `aaf15e439278ce67c064f225833f2d6a42534c39270ea09231d46543aecb6095` |
| Host runtime | `5f079fd97677d0f37ddd13972596013aa60c6aa772a58c255188196d7562890d` |

The main download remains dev419 and the public prerelease remains dev433. [Beta readiness](campaign/BETA_READINESS.md) still requires an unassisted campaign on hardware.

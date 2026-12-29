# Renegade Vita · 12-hour engineering report

**December 28 at 21:32:27 through December 29 at 09:32:27 CST, 2026**

**The port remains in alpha.** Native campaign work reached M03 through M11. Multiple assisted host runs completed that stretch. A PSTV ran the M11 score screen and ending from a late checkpoint. No ordinary full campaign on a release-configured handheld has been demonstrated.

At the cutoff, [dev510](DEV510_LOADING.md) was on GitHub and [dev511](DEV511_WEATHER_AND_RENDERING.md) was built and under test locally. The dev511 report includes the last two console checks that finished restoration after the cutoff. Those checks and publication of this report are excluded from the 12-hour totals. Public downloads stayed at dev419 and dev433.

## What was delivered

| CST | Work and result |
| --- | --- |
| 21:32–23:01 | Dev495–498 and [dev500](DEV500_ENGINE_AND_CAMPAIGN.md) reduced texture changes and mesh rejection work, batched mapped textures, repaired campaign callbacks, paged the registry and mesh caches, shared audio data and fixed EVA map scrolling. No dev499 package was produced. |
| 23:01–01:31 | [Campaign and engine changes](BETA_CAMPAIGN_AND_ENGINE.md), [textures and playback](BETA_TEXTURES_AND_PLAYBACK.md) and [dev501](DEV501_CAMPAIGN_AUDIO_AND_RENDERING.md) addressed dialogue priority, objective credit, native DXT3 uploads, movie audio drain, long audio streams and animation references. Both devices ran M03. |
| 01:31–03:27 | [Dev502](DEV502_SCENE_LOADING.md) restored two particle definitions and a transport animation. [Dev503](DEV503_ENGINE.md) reduced shader lookup, ray and audio sample work. PSTV ran [nine mission checkpoints](DEV502_CAMPAIGN_TIMING.md) on one executable. |
| 03:27–05:10 | [Dev504](DEV504_ENGINE.md) prepared directly requested decals and fixed silent saved positional sounds. [Dev505](DEV505_ENGINE.md) corrected three radar targets and reduced repeated particle and detail work. Separate [PSTV captures](DEV505_HARDWARE.md) confirmed all three positions. |
| 05:10–06:36 | [Dev506](DEV506_ENGINE.md) changed lighting, weather, mixer startup and M11 callbacks. [Hardware checks](DEV506_HARDWARE.md) exposed a slower M04 opening. [Dev507](DEV507_ENGINE.md) reversed the slower weather change, reused unchanged attachment poses, corrected the loss display and tightened audio startup ordering. |
| 06:36–08:29 | [Dev508](DEV508_PLAYER.md) restored stereo direction and distance fades. [Dev509](DEV509_FRAME_PACING.md) reused dialogue lookups and cut decoded audio cache scans. [Dev510](DEV510_LOADING.md) streamed archive name checks, deferred contact normal work and let audio mix during stream header reads. These used ordinary player settings. |
| 08:29–09:32 | [Dev511](DEV511_WEATHER_AND_RENDERING.md) stabilized name buffers on reload, repaired decal material grouping, reduced cached mesh state changes, avoided redundant weather queries when collision rules permit and spread graphics memory sampling across frames. Eight PSTV sessions had completed cleanly with restoration by the cutoff. |

## Campaign work by mission

| Mission | Implemented or observed | Still open |
| --- | --- | --- |
| M03 | Dropped keycard marker and early EVA credit. [Both devices](DEV502_HARDWARE.md) moved on the beach and exited through EVA. | First 30 frames, movement under load and alternate objective order. |
| M04 | [Stalled prisoner path retry](DEV498_CAMPAIGN_ESCORT.md), rally guidance and radar destination. PSTV confirmed the position. | Rescue, loss, retry and exit in ordinary play. Recheck rain when only one simulation step runs behind the loading image. |
| M05 | Protected Gunner’s marker and filtered unrelated system notifications. Across M05 and M07, five spurious status writes fell to zero on a host route. | Town and cathedral encounters, squad survival and extraction. |
| M06 | [Fixed courtyard target and objective 604](DEV497_CAMPAIGN_OBJECTIVES.md), scoring, fifth-floor animation and collapse emitters. Host zone callbacks ran. | Escort survival varied. Check the sequence and recovery on hardware. |
| M07 | Preserved shared targets and restored radar guidance. PSTV showed the separate Protect and secondary destinations. | Repeated assisted failures, recruitment, evacuation and retry. A separate foreground check stopped one timing run. |
| M08 | Corrected final target credit and scoring. A [stationary PSTV test](DEV501_HARDWARE.md) reached 10,800 frames with 12.14 MB of video memory free. | A simulated pause shifted facial timing. Check real dialogue sync, inventory reset, boss transitions and victory. |
| M09 | Credited evacuation before victory. Preloading one additional effect removed the repeated opening read in two [PSTV checks](DEV504_HARDWARE.md). | Escort behavior, keycard gate and evacuation from normal saves. |
| M10 | Protected six secondary objectives against interrupted conversations and restored a radar warning. PSTV resumed M10CON064 through frame 458 and showed objective 1003 in EVA. | Full key and console route into M11. |
| M11 | Corrected rescue guidance, attachment animations, a voice cue, warnings and defeat handling. A [late PSTV save](DEV506_HARDWARE.md) yielded victory, rank 4, finale unlock, playback and a clean return to the menu. | Ordinary escort and alternate paths, sustained pacing and audiovisual checks. The ending dropped 15 of 5,433 frames. |

[Dev498](DEV498_CAMPAIGN_ESCORT.md) and [intermediate host builds](BETA_TEXTURES_AND_PLAYBACK.md) recorded nine-mission clears with assistance, alongside a [16 ms integration run](BETA_CAMPAIGN_AND_ENGINE.md). All six [dev506 route trials](DEV506_HARDWARE.md#host-progression-checks) ended in a loss despite assistance. The [dev501](DEV501_CAMPAIGN_AUDIO_AND_RENDERING.md) and [dev507](DEV507_HARDWARE.md) clears both used 33 ms host steps and health assistance. The latter preserved eight inventory handoffs with no teleports, skipped objectives or restarts, but restored **35,416 health and armor points**. Other attempts lost M07, M09 or M11. On dev508, nine independent unassisted automated starts ended at zero health. Those failures do not establish that a human player cannot finish.

## Hardware evidence

Count a session when the original executable and backed-up files have been verified and the device reports idle. The log checks cover the native build, mission and retained frame records. Some captures were for inspection only. A clean exit does not establish a mission win.

| Device and configuration | Clean exits | Guarded stops | Stopped before launch | Retained frames from clean runs |
| --- | ---: | ---: | ---: | ---: |
| Handheld, diagnostic builds | 6 | 1 | 0 | 2,279 |
| PSTV, diagnostic builds | 54 | 3 | 0 | 24,313 |
| PSTV, ordinary player builds | 24 | 1 | 1 | 7,373 |
| **Total** | **84** | **5** | **1** | **33,965** |

All 90 attempts in the table completed restoration. The five stops were two dev502 M11 trials, dev505 M07, handheld dev506 M03 and dev511 M03. The dev510 M03 preflight stopped before launch. A further M08 run exited at 09:32:03 and completed restoration at 09:32:48. It falls outside this table.

All six clean handheld runs were M03 diagnostics. Ordinary player runs used the PSTV menu and Load Game. The retained rows matched their builds and missions with no reported missing textures, renderer errors or failed audio writes. The recorder retains a limited window. Silent mixer substitutions and dropped video frames are separate counters. No continuous audiovisual review is implied.

The [private dev502 PSTV recording](DEV502_HARDWARE.md#private-menu-and-gameplay-review) showed the menu and M03 movement. It captured 202 of 236 gameplay frames at 31.10 recorded pictures per second. The [public M02 video](DEV483_PSTV_VIDEO.md) stayed unchanged.

## Performance and memory

- **Frame pacing** improved unevenly. The same five PSTV openings had 35, 36, 46 and 34 intervals above 33.333 ms out of 595 on dev508 through dev511 respectively. Dev511 had 12 fewer late intervals than dev510 and only one fewer than dev508. From dev510 to dev511, M11 improved from 26 to 9 late intervals. M03 worsened from 20 to 25. Each comparison uses the stationary opening, with the M04 repeat excluded. These numbers cannot predict sustained combat speed.
- **Stalls** fell in specific scenes. M09 frame five took 67.5 and 79.5 ms before direct decal preparation and 24.3 and 24.2 ms afterwards. With the dialogue index, M04’s frame 16–17 gap fell from 60.4 to 17.6 ms and M11’s from 90.7 to 34.3 ms. Median visible startup preparation fell from 951 to 600 ms on dev510. Individual dev511 passes still exceeded 1.4 seconds.
- **Memory** moved to demand allocation. Dev500 cut ARM static storage by 8.63 MiB and assigned 8 MiB to the heap. Load segments plus configured heap shrank by 658,160 bytes. One long M03 audio stream used 1,396,012 fewer bytes on host. Dev511 held 11,843 name buffers at 457,907 bytes over five M11 samples. Total sampled live heap still grew by 99,584 bytes.
- **Rendering and restarts** passed focused host checks. Dev511 cut texture array state changes from 16,384 to 4,300 in an 8,192-draw fixture. M03 delivered 1,524 rigid decal draws with 9,130 triangles. After correcting two earlier failures caused by a host decal stub, 117 sessions passed 234 restarts and 35,100 frames, including an instrumented run. Nine fresh-process M03–M11 reloads retained 94 signal registrations. These are host results.
- **Audio and video** still need listening and viewing. Dev508 substituted silence twice. Dev510 had zero substitutions in 26,126 writes but dropped two intro frames. A later [dev511 exit](DEV511_WEATHER_AND_RENDERING.md) also recorded a silent block after gameplay ended.

## Delivery and beta decision

The [26 commits in the window](https://github.com/TheGh0stShip/RenegadeVita/compare/00761660...5a970478) changed 326 files on main. GitHub identified TheGh0stShip as author and committer on every one. Of those files, 94 were under port, 60 under staging, 115 under tools, 53 under reports and four elsewhere. Staged sources and patches overlap. File totals do not measure engineering time.

All 16 internal packages, dev495–498 and dev500–511, passed 19 identity checks each. Each VPK passed an archive check on all seven members. The executable and package hashes matched local build records. GitHub recorded 26 successful hygiene runs and 18 successful compile and runtime workflows. Eight earlier workflows failed in Python contract checks. The [dev510 run](https://github.com/TheGh0stShip/RenegadeVita/actions/runs/52541553108) passed ARM, ASan/UBSan and TSan. Dev511 CI is outside this window.

The [13-map asset comparison](campaign/DEV502_ASSET_CORPUS.md) reduced failed lookups from 195 to 156 across 293,760 checks per build, with 14 distinct names still missing in at least one map. The [script audit](campaign/SCRIPT_BINDING_CLOSURE.md) has 19 unresolved bindings out of 7,663. Registry matches alone cannot settle player-visible behavior.

### What remains before beta

1. Reproduce the M03 simulation spikes, M04 rain startup and M11 pacing on matched movement routes. Retain the 60 FPS goal and measure the proposed interim floor of 95% of active frames within 33.3 ms per route.
2. Verify M06, M07, M09 and M11 escort outcomes and alternate branches without assistance. Compare M08 facial timing across an actual pause. Resolve remaining retail content discrepancies.
3. Complete M13 through M11 on a single player-configured handheld build with ordinary controls and progression. Repeat affected branches and verify save recovery, low storage, suspend, resume, long sessions, clean install and upgrade on both systems.
4. Verify sound and picture directly. Tutorial and early mission acceptance, a new public demonstration, and Practice or multiplayer readiness did not advance to acceptance in this window. See the [beta checklist](campaign/BETA_READINESS.md) for the full scope.

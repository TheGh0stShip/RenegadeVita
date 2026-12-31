# Mission 08 readiness

## Prisoner on PSTV · December 31, 2026

On [dev520](../DEV520_DIALOGUE_AND_VISIBILITY.md#repeat-dialogue-on-pstv), prisoner 100193 selected `M08_CON017` after one Triangle press and `M08_CON011` after two. Both selections come from the restored v0 group. The control run made no selection. The check began beside the prisoner and covered the saved response. Speech and survival on the route out still need a player check.

## Prisoner replies

**December 30, 2026 · Source after dev519.** The v0 and v1 prisoners both
used the second group of ten lines. The [prisoner script](../../port/patches/scripts-m08-prisoner-replies.patch)
now selects `M08_CON011–020` for v0, `021–030` for v1 and `031–040` for v2.
These match the three voice groups in the script and retail records.
All 30 text and sound references resolved against both database candidates.
The [host check](M05_READINESS.md#repeat-conversations-in-m05-m07-and-m08)
exercised all six prisoner variants, including interruptions and retries.

The separate prison drop remains unverified. In the loaded M08 level,
object 100246 had the ordinary soldier scripts and no `M08_Prison_Controller`.
The only `M08_GDI_Free_Prison` attachments found in the checked retail data
were inside the two X8D scenes themselves. No new trigger was added.

## Prison exits under test

[Dev517](../DEV518_CAMPAIGN_AND_SHADERS.md#dev517) packaged the exit-path change. The PSTV run was in M03. M08 still needs a console playthrough. The following comparison predates that package.

**Initial comparison after dev516, December 29.** Four prisoners reference two human waypaths, 100750 and 100759, where the released script expects objects. All 12 releases at 16, 33 and 50 ms returned an invalid destination. Assigning the path directly left one prisoner at a wall. The local change walks to the authored first node before following the path. All 12 reached that node. Six finished the route and six died before finishing. The separate X8D prison drop triggers remain open.

- All 24 focused tests and 452 host modules passed, including 177 sanitizer modules. The two changed translation units linked to an isolated ARM ELF. The dev516 build directory’s 22 top-level files remained identical. No new package was built.
- Assisted checkpoints after the first release reloaded for 120 frames at all three simulation steps. An independent unassisted route through both prison zones passed the early and late reload checks at 16 and 33 ms. At 50 ms the first run timed out at 330 seconds. With a longer limit it reached goal eight. The late save restored matching vitals, inventory and objectives, then the player died at frame 109 of 120. This remains a failed survival check.
- The [assisted campaign comparison](../ENGINEERING_STATUS.md#local-work-after-packaging-dev516) ended in M09 after Mobius died. The isolated M09 controls agreed at all three timings. Resolve the through-campaign difference before promotion. The [PSTV escort check](../DEV516_DENSE_GRID.md#m08-after-the-reporting-window) used dev516 without this change.

## Dev515 · December 29, 2026

[Petra C](../DEV515_PETRA_AND_SOUND.md#three-petra-canyon-sequences) · The three X8I sequences registered one participant each after all three mid-flight reloads. Rapid re-entry produced the same starts as the ordinary assisted route at 16, 33 and 50 ms. Older saves inside the active zone may require exiting and entering again. PSTV loaded the mid-flight save with matching object and observer counts and exited normally. The log does not identify the three participants. The X8D prison drops still need ordinary activation evidence.

## Dev514 · December 29, 2026

[Petra Canyon](../DEV514_PETRA_AND_AIRSTRIP.md#m08-escort) · All 12 new checkpoints held the correct escort ID. The new saves reached the second patrol after cold loading at 16, 33 and 50 ms. Earlier checkpoints taken after the helicopter spawned retain the missing registration. [PSTV](../DEV514_PETRA_AND_AIRSTRIP.md#playstation-tv-after-the-cutoff) followed the active helicopter from 100795 to 100800 after loading a prepared save. Normal activation and visual review remain open.

## Dev512 · December 29, 2026

[Campaign checks](../DEV512_ANIMATION_AND_EVACUATION.md) · Both X8D troop drops now animate when triggered directly. Normal activation remains unconfirmed. The input probe blocked menu, map and objectives on all 1,965 camera-controlled updates. Check playback and system resume on hardware.

## Dev507 · December 29, 2026

[Campaign evidence](../DEV507_HARDWARE.md) · The assisted 33 ms run from M03 reached the original M08 victory callback at 2,923.22 seconds and restored inventory into M09. This host observation adds no new physical M08 evidence.

## Dev506 on PSTV · December 29, 2026

[Console and host checks](../DEV506_HARDWARE.md) · The PSTV session reached EVA 801 and a clean Quit after 290 frames. One of the first 120 exceeded 33.333 ms. The lighting shortcut applied to 240 groups in the opening, a small workload. Assisted host runs reached M09 at all three simulation steps.

## Dev505 on PSTV · December 29, 2026

[The checkpoint run](../DEV505_HARDWARE.md) recorded 323 complete frames. Frame 17 again carried the largest opening cost, with 23.428 ms in physics. The player moved 1.34 units before EVA selected 801 and the game exited normally. The short route does not exercise the later boss encounter.

## Dev502 on PSTV · December 29, 2026

[The checkpoint trial](../DEV502_CAMPAIGN_TIMING.md) recorded 339 complete renders, 1.34 game units of travel and the matching description for objective 801. This early checkpoint differs from the assisted dev501 fixture. Frame 17 spent 23.609 ms on vehicle physics.

## Physical checkpoint · December 29, 2026

[Hardware record](../DEV501_HARDWARE.md) covers a stationary test from the assisted goal 14 fixture. Free video memory at frames 120 and 10,800 was 12,669,056 and 12,139,280 bytes. A depth buffer and texture storage account for all but 20 bytes of the difference. The original goal 14 setup used assistance. Movement, progression and a longer soak remain open.

## Bonus objectives · December 29, 2026

The score screen now counts the two hidden tasks 808 and 809
when the mission supplies no total. Remaining tasks stay hidden in EVA.
The [manager test](../../tools/test_objective_early_status.py) covers
partial completion, reload and level reset. A legacy save that already
contains an unrelated nonzero total still needs review.
See [integrated results](../BETA_TEXTURES_AND_PLAYBACK.md).

## Objective 805 · December 29, 2026

The two-second event carries the spawned actor. A saved player sender or a missing sender falls back to the authored spawn position. The native landing callback now credits a pending 805 before victory. The HUD clears 805, 806 and 807 independently. The host passed the M09 handoff and both checkpoint reloads at 16 ms. The old end probe incorrectly required a pending objective at victory. See the [engine and campaign evidence](../BETA_CAMPAIGN_AND_ENGINE.md).

## Cross-platform checkpoint recovery · December 28, 2026

Dev444 on PSTV rejected the 33 ms host checkpoint at goal 12, waypoint
100361. The loader returned code 3 before the first frame. It counted
672 objects, including 574 physical objects, 543 observer references
and 11 cinematics. The original Load Game dialog recovered and Quit
worked. The temporary slot was removed and the two original saves and
three configuration files matched their backups.

The model checksum in the original save record used a C++ `long`.
The Linux host wrote eight bytes where Win32 and Vita expect four.
Six of eight archived M08 samples had this field, with 18 eight-byte
instances in total. The previously successful spawn save contained
none. A retained Vita3K M13 save had four four-byte instances.

Dev445 writes a fixed 32-bit value and accepts an old eight-byte field
only when its upper word is zero. The local reader still rejects
duplicates, missing fields, short reads and invalid sizes. The staged
writer failed the new width test before the correction. Tests include
the high-bit value from this save and the maximum unsigned value.
No global chunk rule or retail file changed.

| Goal 12 file | Bytes | SHA-256 |
| --- | ---: | --- |
| Original failing checkpoint | 957,148 | `c23fc11c251bc1f8cb64232e8c86cd0f7f854640da21cb8cb4ca4cf56ff21043` |
| Fresh dev445 host checkpoint | 957,144 | `69f6d6756afd1b3c6069f3579785793c970de8f35656bd217facc935a9350a3f` |
| Recorded gameplay state, identical for both | — | `da27f11d154244fe06cfa4d5ca331d23cff9982b9bf1e2df712ab148393b1144` |

Both writes recorded checksum `0x82aa56b4`. The new host run reached
the waypoint after 104.71 simulated seconds with 494 points restored.
The [cold verification](../../tools/campaign_pilot/README.md#checking-a-checkpoint-in-a-fresh-process)
matched 574 physical objects, 543 observers, 213 animated statics,
five objectives and 24 inventory entries. The player survived 6,363
idle frames at 33 ms without further assistance. The original save also
passed the corrected host reader. These are assisted starting states.

### Same-file comparison on PSTV

Dev445 loaded the unchanged 957,148-byte file rejected by dev444.
The transfer and readback matched its original SHA-256. The player
build had the pilot and development checkpoints disabled. All four
object, observer and cinematic counts matched the rejected load.
Control was present on the first frame after 29,741 ms. A single
850 ms lateral input moved the player 2.764 horizontal units, from
(88.650, 320.367) to (87.482, 317.862). Health remained 100 through
frame 960. The first post-start sample already had one 524,300-byte
attachment. EVA and Quit worked, the temporary slot was removed,
and both original saves and three configurations matched their backups.

The private runtime log SHA-256 is
`807bf0a1e947d9eb760183dd8ba9d1f7abe933a9deccec1c23c14bbb26293f08`.
The cleanup receipt SHA-256 is
`0591d60e731fc517ae377329a36e038e015751db94ebbf35fe11ffd805c54428`.

### Three loads of the new four-byte save

Dev445 selected the 957,144-byte goal 12 file through Load Game and
then selected it twice through EVA in the same process. The readback
matched the fresh host save above. Each load returned control at
(88.650, 320.367, −13.211). There was no movement. The last sampled
frames were 240, 2,520 and 360 respectively. Compare the matching
frame 0 and 120 samples because time spent in each load differed.

| Load | First frame (ms) | Free VRAM at frame 0 | Attached at frame 0 | Free VRAM at 120 | Attached at 120 | Created since launch at 120 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Load Game | 30,490 | 11,079,760 | 0 | 11,944,720 | 1 | 2 |
| First EVA reload | 30,059 | 10,750,432 | 1 | 12,143,968 | 1 | 3 |
| Second EVA reload | 30,118 | 10,710,848 | 1 | 12,143,968 | 1 | 4 |

Each attached buffer occupied 524,300 bytes. The cumulative count
rose, while the attached count stayed at one at all three frame 120
samples. Texture and mesh bytes at frame 120 fell from 70,572,560
and 196,248 initially to 70,374,896 and 194,962 on both repeats.
Free VRAM at that frame was identical on the repeats. Free VRAM at
frame 0 still fell by 39,584 bytes between them. These samples do
not identify an individual allocation or rule out delayed collection.
The longer moving handheld route remains a separate test.

The strict `restart_memory_report.py --save-reloads` check passed.
Normal Quit ended with zero recovered load failures. The two saves
and three configurations matched their backups and the temporary
slot was removed. Session SHA-256
`4e85c829c7f4dd379650dbdf1f45f2debdb2affa9d8a97c4dbcbacb6421288cc`.
Cleanup receipt SHA-256
`be23469ffd3a651fc39856a73937317bdb8803916c7ef6e07f9cf84480663abc`.

### Later checkpoint control on dev444

The same PSTV build that rejected goal 12 accepted goal 14, which had
no affected records. The first frame took 32,110 ms. An 850 ms lateral
input moved the player 3.81 world units. The player was alive at frame
11,160. Quit returned the title to idle and all original files matched.

| Frame | Free VRAM (bytes) | Attached depth (bytes) | Textures (bytes) | Meshes (bytes) |
| ---: | ---: | ---: | ---: | ---: |
| 120 | 12,558,144 | 0 | 70,569,832 | 110,438 |
| 10,800 | 12,003,872 | 524,300 | 70,575,288 | 134,656 |

One 256 × 256 depth attachment accounts for 524,300 of the 554,272
fewer free bytes. Texture and mesh counters grew by 5,456 and 24,218
bytes. These counters alone do not establish who owns the attachment
or how much remains after another load. The goal 14 start bypassed
the prison. Assess actual travel from spawn separately.

| Private session log | SHA-256 |
| --- | --- |
| Dev444 goal 12 recovered failure | `52a684a7e3be618ef72b4ce65e9d2c52dbee1bb68cfed9e505167f6f134dec48` |
| Dev444 goal 14 control | `7315859e2a8d31fafe4e85269c70a65e07e95ac7d603fa85fa46470f81e58c95` |
| Dev445 goal 12 host writer | `cdb932752f59f6a47f09083ae86150ca28aebc89b2ff7fe354459b6ad0201c1f` |
| Dev445 goal 12 cold host reader | `663c03461cca1386fb7fb2f070cd4fe117127a1a97b3aeafa96741dac7e54f03` |

## Player builds on PSTV · December 28, 2026

Three independent launches used Load Game and the same verified dev433
autosave. In each launch the player died, the original dialog appeared,
Restart reloaded the map and player control returned. The
[strict restart check](../../docs/DEVELOPMENT.md#comparing-memory-across-campaign-restarts)
accepted all eight returns. Each launch ended through EVA and Quit with
zero recovered load failures. The two saves and three configuration files
matched their backups. The temporary slot was removed.

| Build and movement | Control frames after restart | Free VRAM at successive level starts (bytes) | Largest sampled horizontal displacement |
| --- | --- | --- | ---: |
| Dev443 stationary | 8,917 · 10,677 · 12,376 | 11,436,208 → 11,197,200 → 11,197,200 → 11,197,200 | 0 |
| Dev443 forward | 1,689 · 3,222 · 4,696 | 11,436,208 → 11,202,672 → 11,202,672 → 11,202,672 | 1.294 |
| Dev444 lateral | 638 · 1,280 | 11,436,208 → 11,169,904 → 11,164,432 | 8.377 |

On dev443 the plans differed only in gameplay input. The forward stick
was held for 2.7 seconds per life and released. The first life lasted
much longer in the stationary run. Both series stabilized after the
first restart, within 5,472 bytes of one another. Forward travel was
constrained near spawn. Neither series reproduced the longer handheld
route. The lateral trial used a different executable and direction.

### Dev444 depth measurements

The new counter reports allocations since launch and current attachments.
It excludes the display, stencil and detached storage awaiting collection.
All six samples reported zero attached offscreen depth buffers.
The lateral plan was released each time. None of these short lives
reached the three-minute sampling point.

| Start | Preparation (µs) | Depth allocations so far | Follow-up frame | Collector cycles since start | Free VRAM at follow-up (bytes) |
| --- | ---: | ---: | ---: | ---: | ---: |
| Load Game | 18,025,438 | 1 | 120 | 123 | 12,974,704 |
| Restart 1 | 18,988,274 | 2 | 720 | 86 | 12,214,928 |
| Restart 2 | 17,529,058 | 3 | 1,320 | 44 | 12,209,456 |

Between the first and last level starts, free VRAM fell 271,776 bytes
and reported texture storage rose 271,688. Mesh bytes were unchanged.
Within each start, adding free VRAM, reported texture bytes and mesh
bytes yielded a rise of 524,236, 524,164 and 524,164 bytes respectively
by the follow-up. That is consistent with retirement of a temporary
512 KiB depth allocation. The counters do not identify the owner of
detached memory. Texture and mesh payloads can also sit outside VRAM.

The archived moving handheld runs below have a different pattern. After
subtracting texture and mesh growth from their first VRAM drops, the
differences are 2,097,528, 1,573,112 and 2,097,416 bytes in table order.
Those figures are within 376 bytes of three or four 512 KiB blocks.
The original hardware shadow mode permits four 256 × 256 targets.
At 2× multisampling vitaGL allocates 256 × 256 × 2 × 4 bytes of depth
on first use. The original dynamic shadow manager survives scene cleanup.
This makes retained targets plausible. Confirm with a longer repeat
that reaches the yard and records attachments before and after restart.
Do not infer a leak or change display depth sharing from these figures.

| Private runtime log | SHA-256 |
| --- | --- |
| Dev443 stationary | `85907acf08f03c815e37640859d60432f03224e226e3490b324b27c714327a2b` |
| Dev443 forward | `6766dc337aa4d218e7c712875ce7ce977f28424850bd5d9a5104cf8df8fecb16` |
| Dev444 lateral | `82a943c38b84a536ac125e50b4634b0b132a25de3d1d96fbc450598b6ffb7789` |

## Host pilot · December 28, 2026

The [revised M08 route](../../tools/campaign_pilot/M08.route) checks key
possession and waits for the original lift. One unassisted run crossed
the prison exit alive at 16 ms. The 33 and 50 ms runs died before the
exit. None completed M08 unassisted.

With assistance, separate fresh M08 starts at all three timings won M08,
passed the original score handoff, reloaded its saved rank and won M09.
Each recorded one great-lift ride. None needed a teleport or skipped
goal. The pilot still restored health and armour and supplied ammunition.

| Step | M08 points restored | M09 points restored |
| --- | ---: | ---: |
| 16 ms | 3,632 | 1,665 |
| 33 ms | 2,001 | 2,642 |
| 50 ms | 2,636 | 1,160 |

These host results cannot establish physical playability or presentation.
The [integration review](CLAUDE_INTEGRATION_REVIEW.md) explains the
earlier rank-write failures and the lift comparison.

## Dev442 PSTV death restarts · December 28, 2026

Load Game opened the same byte-verified dev433 autosave as the dev440
series below. The player stayed at spawn. Each of four deaths opened the
original dialog. Cross selected Restart, the map reloaded and control
returned in the same process. The default restart report passed on the
whole session. No assist or development checkpoint was enabled.

| Start | Reload frame | Preparation (µs) | Heap claimed (B) | Live heap (B) | Free VRAM (B) |
| --- | ---: | ---: | ---: | ---: | ---: |
| Load Game | — | 19,800,329 | 103,731,200 | 103,602,872 | 11,436,208 |
| Restart 1 | 1,649 | 18,239,237 | 111,833,088 | 103,375,096 | 11,202,672 |
| Restart 2 | 3,209 | 18,026,393 | 114,966,528 | 100,043,040 | 11,197,200 |
| Restart 3 | 4,824 | 17,173,909 | 114,966,528 | 100,342,944 | 11,197,200 |
| Restart 4 | 6,528 | 17,067,754 | 114,966,528 | 100,341,960 | 11,197,200 |

Free VRAM fell 239,008 bytes overall and texture bytes rose 238,920.
Free VRAM and claimed heap were flat over the last three starts.
EVA exit and Quit completed cleanly with zero recovered load failures.
The test slot was removed. Two saves, three configurations and the
executable matched their backups. The private session log SHA-256 was
`1cdd031b3ce3e9902a5d1dc6424c42c47b899e3cb4ec5125357f7e4efe6fafcd`.
The different build, device, starting source and movement prevent a
direct comparison with the moving handheld runs.

## Handheld death restarts · dev433 archive reviewed December 28, 2026

Four runs used the same executable and settings and started directly
from `M08.mix`. All began with 11,763,648 bytes of free VRAM. The
stationary run used the original death dialog. Three moving runs used
the unassisted development pilot. These are separate from loading a save.

| Route | Paired restarts | Free VRAM after first restart (B) | Change (B) | Runtime log SHA-256 prefix |
| --- | ---: | ---: | ---: | --- |
| Stationary, dialog | 8 | 11,348,800 | −414,848 | `c73ea32c55999a0d` |
| Moving, periodic stills | 1 | 9,134,000 | −2,629,648 | `30dea4479b07106d` |
| Moving, two deaths | 1 | 9,762,176 | −2,001,472 | `ab329ec50e08d0ea` |
| Moving, later blocked at goal 7 | 1 | 9,248,800 | −2,514,848 | `3336ad1f750775a5` |

All four private logs matched their receipts. The stationary run pairs
eight dialog entries, resumes and original reload returns with eight
complete preparations. Free VRAM was identical at all eight restarts.
Five more samples after the log cap lack preparation records. The moving
two-death trace has a later sample of 9,199,600 bytes with the same
limitation. Only the portions before lines 19,678 and 17,706 respectively
pass the strict restart check. The other two logs pass intact.

Moving through the level changed the amount of memory still available
at the next start. The traces do not distinguish retained level resources
from a leak. Measure repeated travel through the same area and a stationary
control on a single build before changing resource ownership.

## Dev440 PSTV save reloads · December 28, 2026

One launch loaded a copy of the dev433 handheld autosave and reloaded
the same slot four times through EVA. Each load used the original
`initial-load` path. All five returned control with three objectives.
The series ended with a clean Quit, zero recovered load failures and
the original two saves and three configurations unchanged. The temporary
slot was removed.

| Load | First frame (ms) | Frames | Heap left (B) | Live heap (B) | Free VRAM (B) | Live heap after teardown (B) |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 1 | 29302 | 360 | 97612552 | 103603144 | 11436208 | 9081792 |
| 2 | 28815 | 372 | 88686592 | 104347320 | 11624368 | 9122416 |
| 3 | 29072 | 441 | 85422224 | 99914288 | 11624368 | 9140496 |
| 4 | 29538 | 432 | 83235328 | 96852736 | 11624368 | 9150472 |
| 5 | 27741 | 470 | 82044912 | 94629400 | 11624368 | 9157192 |

First-frame median was 29,072 ms. Free VRAM was the same across the
four reloads. The allocator claimed 15,622,144 more bytes from the first
level start to the fifth, while live heap fell by 8,973,744 bytes.
Live heap after teardown rose by 75,400 bytes. None of these changes
alone establishes a leak. Audio reported zero output failures and
3/1/1/1/1 starvation events. Listening and visual checks remain open.

The [memory report](../../docs/DEVELOPMENT.md#comparing-memory-across-campaign-restarts)
reproduced all five preparations and memory samples in save-reload mode.
Its default restart mode rejects this trace. The dev433 handheld drop
after two death restarts still needs a matched restart series.

The private save and session log SHA-256 values are
`7ff063418062b613571ec00897384b93cc4d533fa60cef8826270bacb0e55523`
and `0e04b27a985274df634232030d8cba8fa8bb2db6a9cf2973dd79d0518e0e610a`.

## Dev319 integrated host evidence · 2026-12-18

Evidence class: original-engine host runtime under ASan/LSan. No emulator or
physical Vita run; M08 visual, timing and control acceptance remains open.

Three assisted routes passed without setting mission state, objectives or boss
state from the diagnostic driver:

- Uninterrupted captivity-to-victory progression verified the authored pistol
  only, key 10 and zero-shield reset; conversation-driven objectives 801, 802
  and 803; the complete midtro control handoff; original Raveshaw creation and
  death; victory at frame 7,244; and the M09 campaign handoff. Evidence:
  `build/dev319-ci/m08-final-16-3xC2ps/host.log`.
- A frame-3,500 save made during the active midtro restored with control still
  disabled and no premature boss, then completed at frame 7,368. Evidence:
  `build/dev319-ci/m08-midtro-16-pUu0kl/host.log`.
- A frame-6,600 live-boss save restored Raveshaw with the same dynamic object
  ID (`1500000314`) and health (`1/1000`), then completed at frame 7,464.
  Evidence: `build/dev319-ci/m08-boss-16-DkHi04/host.log`.

The host driver crosses the three authored trigger zones, returns fire against
units actively attacking Havoc and applies player-owned damage to the original
Raveshaw object. Original mission scripts retain objective/cinematic ownership,
and `RaveshawBossGameObjClass` retains the death and `Mission_Complete(true)`
path. A focused source contract rejects direct mission/objective/boss creation
from the driver. Dev318 remains the latest ARM/Vita3K package and dev306 the
last physical baseline.

## Earlier readiness audit · 2026-10-07

Evidence class: source inspection, read-only retail metadata audit, staging
replay, host and ARM single-file syntax checks, Python source contracts. No
build, no emulator or Vita run. Native M08 completion is **not** accepted yet.

## Source identity and case

- Shipped unit is lower-case `Code/Scripts/mission08.cpp` (Scripts.dsp:
  `SOURCE=.\mission08.cpp`); staging, `CMakeLists.txt:366` (campaign
  inventory, Scripts.dsp-checked) and `:659` (M08 call-defaults include) all
  use the same lower-case name. Its `#include "mission8.h"` resolves through
  the staged lower-case alias of upstream `Mission8.h`. No case defect.
- All 44 Scripts.dsp units link into the executable (not a static library),
  so every `DECLARE_SCRIPT` registrant in `mission08.cpp` is present.
- `RaveshawBossGameObj`, `SakuraBossGameObj` and `MendozaBossGameObj` are
  compiled (`cmake/A35MultiplayerBuildingSources.cmake:16-18`) and
  force-linked (`staging/combat/objlibrary.cpp:137-139`).

## Objective chain to success (staged line numbers)

| Step | Owner | Location |
|---|---|---|
| Controller adds 801/808/809; music | `M08_Objective_Controller` on serialized 100002 | `mission08.cpp:58-69` |
| Havoc start state (pistol, key 10) | `M08_Havoc_DLS` = level combat start script | `mission08.cpp:285-296` |
| 801 done, 802 added after M08_CON001 | `M08_Activate_Objective_802` zone | `mission08.cpp:383-386` |
| 803 added | `M08_Activate_Objective_803` (2 zones) | `mission08.cpp:393, 445` |
| Midtro starts, Havoc moved to 111994 | `M08_Activate_Midtro` on zone 1500225 | `mission08.cpp:6813-6846` |
| Frame 1940 `Send_Custom 100002, 8047` | retail `x8a_midtro.txt:69` (M08.mix) | Test_Cinematic |
| 803 accomplished, relocate Havoc | controller `M08_RELOCATE` | `mission08.cpp:264-272` |
| Havoc to 108819, 805 added, boss music, `Create_Object("Raveshaw")` | `M08_Havoc_DLS::Custom` | `mission08.cpp:300-320` |
| Boss death sequence (circling catwalk, health <= 20) | `RaveshawBossGameObjClass::Apply_Damage_Extended` | `raveshawbossgameobj.cpp:1162-1200` |
| **`CombatManager::Mission_Complete(true)`** 2 s after landing | `STATE_IMPL_THINK(RAVESHAW_STATE_DEATH_LANDING)` | `raveshawbossgameobj.cpp:2801-2810` |
| Latch to original campaign intermission | `A31VitaCombatMiscHandler` | `port/platform/a31_gameplay_boundary.cpp:418-424` |

The controller's own `Mission_Complete(true)` (`mission08.cpp:235-238`, on
805/1) is reachable only from `M08_Raveshaw::Killed`. That script has no
binding in M08 level data or on the `Raveshaw` preset, so retail success comes
from the boss class. The latch keeps the first result, so the boss calling it
every think tick after the timer is safe.

Retail metadata (`tools/audit_mission_content_bindings.py --map M08.mix`):
790 serialized objects, 82 spawners, 714 level bindings, 96 discovered
scripts, 0 binding decode findings, 0 unknown scripts, 0 missing literal
presets, 0 missing texts. Every ID on the chain above is serialized (100002,
108360, 108361, 108818, 108819, 111994, 1500225). The `Raveshaw` preset
82160001 uses the Raveshaw boss persist chunk `0x0004014C`, which a host
compile of `combatchunkid.h` confirmed. `Raveshaw Boss Fodder`, `Arc Effect`,
`Explosion_Raveshaw_Bodyslam`, `Raveshaw Boss Override` and
`Mutant_3Boss_Raveshaw` all exist. The 19 not-located definition IDs are
weapon/twiddler typed-field leads, the same class already recorded for other
maps.

## Sakura

M08 has no Sakura boss encounter. Spawner 100773 activates the friendly
helicopter escort in Petra Canyon. Its saved definition 3831 resolves to
`Nod_Comanche`, and the `M08_Sakura` observer sets the GDI team.
The two `SakuraBoss` definitions are `Boss` (82120001, `Sakura_Killed`)
and `M03_Cinematic_Boss`. M08 reaches neither.

The released script targeted 100356, absent in this level. The [dev514
comparison](../DEV514_PETRA_AND_AIRSTRIP.md#m08-escort) traced the sole
movement receiver to 109604 with parameter 2. The new registration preserves
the original target where available. At all three timing steps the host
followed the second route through 100795 to patrol 100800. Saves made after
the old script spawned the escort retain a zero receiver-side actor ID.
Verify the transition through normal play on hardware. The PC executable’s
behavior and the separate troop drop triggers remain open.

## Defects fixed

1. **`M08_Mobile_Vehicle` out-of-bounds slot read**: 7 retail bindings.
   `Created` seeds `loc = 100` and only the first 1 s `GOTO_LOC` timer selects
   a slot. If `Enemy_Seen` arrives earlier, or the timer finds no location
   under 1000 m, `attack_loc[100]` reads 89 ints past an 11-int member array.
   On Vita that is heap UB. New patch
   `port/patches/scripts-a36-m08-mobile-vehicle-attack-slot.patch`, applied
   after the Apache bounds patch, adds `Current_Attack_Location_ID()`, which
   returns 0 (no such object) for an unselected slot. Behaviour stays the same:
   before the timer, action 10 does not exist yet, so original `Modify_Action`
   (`scriptcommands.cpp:127-140`) already does nothing, and an unresolved ID
   moves the vehicle to `Get_Position(NULL)` exactly as before. Staging replay:
   inventory PASS, 507 ordered patches. Host and `arm-vita-eabi-g++`
   `-fsyntax-only` pass. `tools/test_m08_readiness.py` passes (5 tests).
2. The audit tool now maps `M08.mix` to `mission08.cpp`, so literal lookups
   are classified for every M08 script, not only the discovered closure.

Earlier fixes still apply: Apache controller bounds
(`scripts-a35-apache-controller-bounds.patch`), Raveshaw and Sakura
save/load status propagation (`combat-a36-boss-*-status.patch`) and
cinematic command bounds/timing.

## Remaining risks (no source defect proven)

- Raveshaw needs `DamageableStaticPhys` lightning rods with bone `BBZZZT`
  within 40 m of `TIBERIUM_POS`, the `CAMBONE` and `bluetibeffect.tga`
  assets, and original static-scene `Collect_Objects`. Upstream
  `Prepare_Arc_Effect_Data` dereferenced `Arc Effect` objects without a null
  check; `combat-a36-raveshaw-arc-effect-null-guards.patch` now skips the
  cosmetic lightning effect when the helper objects, their models, or fewer
  than two lightning rods are missing (behaviour unchanged when they exist).
  ARM syntax-checked only; not exercised on the Vita.
- Death needs the boss to reach `MOVE_STATE_CIRCLE_CATWALK` with health <= 20,
  and a 1-in-5 random roll per hit. Untested on Vita physics or pathfinding.
- The midtro is 1945 cinematic frames. Relocation depends on Test_Cinematic
  reaching frame 1940. Under-speed only delays it, but a stalled cinematic
  would block 805.
- `Remove_Pog(805/806)` clear the wrong POG IDs. This is a cosmetic original
  bug and is kept.
- Not checked here: M08 placement in retail `campaign.ini`, and the M08→M09
  handoff (campaign data owns these). 100389 (Petra C controller) is still
  absent, as already recorded for the M13 cross-map lead.
- Saving or loading inside the boss arena is covered only by the boss
  save-status source patches. Restore of a mid-fight save has not been run.

## Physical test route

1. Start M08 from New Campaign or Mission Replay. Expect `08-Sniper.mp3`,
   pistol only, objective 801 shown.
2. Leave the prison with the warden's Level 2 keycard. Enter the 802 zone.
   Expect M08_CON001, 801 accomplished, 802 added.
3. Cross Petra canyon. The Apache waves and the Sakura escort are optional.
   Enter the research facility (803 zone, M08_CON002).
4. Ride the elevator into the midtro zone. Watch X8A_MIDTRO through to fade.
   Expect 803 accomplished, Havoc relocated, 805 added,
   `Raveshaw_Act on Instinct.mp3`.
5. Fight Raveshaw until he collapses from the catwalk circle. About 2 s after
   landing, expect the success flow and the campaign intermission or score
   screen.
6. Pull `ux0:data/renegade/user/logs/` and record cinematic frame progress,
   the mission-completion latch and any PSP2 dump. Quicksave once before step 4
   and once inside the arena, then reload both.

## Full audit — 2026-10-07

Evidence class: read-only retail metadata (`tools/audit_mission_content_bindings.py
--map M08.mix`, `tools/audit_mission_conversations.py --map M08.mix`, MIX
index lookups through `renegade_cinematic_dependency_scan.MixArchive`),
`reports/generated/sweeps/live_script_parameters.json`, manual source review,
zero-fuzz staging replay (527 ordered patches, inventory PASS), ARM
`-fsyntax-only` of `raveshawbossgameobj.cpp`, `tools/test_m08_readiness.py`
(8 tests). No build, emulator or Vita run. Detailed receipts stay under the
ignored `build/m08-audit/`.

### 1. Script bindings and parameter counts

- 766 discovered bindings (714 level, 52 definition), 80 distinct bound
  scripts, 96 scripts in the discovered closure, 0 unknown/unregistered, 0
  binding decode findings. Owners: `mission08.cpp`, Toolkit*, Test_DAK/DAY/RMV,
  `Mission05.cpp` (`M05_APC_Deploy`) and `Test_Cinematic.cpp`; all are
  Scripts.dsp units linked into the executable.
- Positional shape (sweep row `M08.mix`): 344 equal, 421 "excess" and 1
  unrecorded, 0 fewer. Every excess row is one placeholder value on a
  zero-parameter descriptor, the editor pattern seen in all 27 maps, and is
  never read. The unrecorded row is `M08_Havoc_DLS`, the combat start script,
  which has no parameters.
- Index-like parameters are in range: `M08_Elevator_Movement_Zone` (zone
  108588) passes `Anim_num=0` into `elevators[1]`.
  `M08_Mobile_Vehicle` slots are bounded by the earlier patch.

### 2. Custom events, timers and hard-coded IDs

- Completion chain receivers are present: 802/803 zones → controller
  100002 (`801/802/803`, params 1/3 after M08_CON001/M08_CON002 end).
  Retail `x8a_midtro.txt:69` sends `100002, 8047, 0`, which reaches the
  controller's `M08_RELOCATE`. That handler sends `803,1` to itself and
  `M08_RELOCATE` to STAR, and `M08_Havoc_DLS` (the combat start script) handles
  it.
- Retail-identical unreceived events, both harmless: `M08_STAR_IMMORTAL` to
  STAR (`M08_Immortal_Star_DLS` is not bound or attached anywhere), and the
  controller's `HAVOCS_SCRIPT` timer, which has no `Timer_Expired` (the base
  no-op).
- 119 literal `Find_Object` IDs. Not serialized: 100326/100327
  (`M08_Activate_Convoy`), 100262/100289 (`M08_Activate_PetraA21`), 100347,
  100362 and 100436. These are all in scripts outside the bound closure.
  In-closure misses 100389 (Petra C) and 100356 (Sakura) were already
  recorded. Every use goes through `SCRIPT_PTR_CHECK` NULL-tolerant commands,
  so none is a crash risk.

### 3. Content resolution

- Cinematics: all 19 closure `.txt` resolve (10 `M08.mix`, 9 `always.dat`),
  and so do `X8D_CHTroopdrop1/2.txt`. `X8I_TroopDrop1/2/3.txt`
  (`mission08.cpp:1480, 2138, 2149`) are absent from every retail archive.
  Only unbound scripts (`M08_Activate_PetraA21`,
  `M08_Archaelogical_Site_Controller`) reference them. This is a
  retail-PC-identical miss.
- Cinematic dependencies: all 24 models present. 51 of 52 animations are
  present. `s_a_human.H_A_X8A_MLoop` (`x8a_midtro.txt:100`, slot 2
  `Commando_Desert_Midtro`, frames 795–1599) is in no retail archive. This is
  retail-identical. `AnimChannelClass::Set_Animation`
  (`animcontrol.cpp:183-193`) tolerates the NULL `Get_HAnim`, so the midtro
  still runs to frame 1940. It is cosmetic only. The 17 cinematic real-object
  presets (including `Nod_Stealth_Tank` and `Mutant_3Boss_Raveshaw`) and all
  literal script presets resolve (0 missing).
- Media: `08-Sniper.mp3` and `Raveshaw_Act on Instinct.mp3` are in
  `always.dat`. The `POG_M08_*.tga` literals resolve as `.dds` in
  `always.dat` through the original tga→dds lookup. Conversations: 41 level
  conversations, all 40 literal name leads located, 0 invalid orator indices.
  Missing texts: 0.

### 4. Crash-prone code — defects fixed (one patch each)

1. **Raveshaw lightning-strike modulo by zero** (crash, boss arena):
   `STATE_IMPL_THINK(LIGHTNING_ROD_STATE_ACTIVE)` truncates
   `(StarPos - TIBERIUM_POS).Length ()` to `int` and calls
   `FreeRandom.Get_Int (star_dist)`. This is `% max`, guarded only by a
   compiled-out WWASSERT, so it divides by zero when the player is within 1 m
   of `TIBERIUM_POS`. New `combat-a36-raveshaw-star-dist-modulo-guard.patch`
   skips the roll when `star_dist == 0`, at staged
   `raveshawbossgameobj.cpp:3661`. `Get_Int (1)` never returns 1, so the
   original odds are unchanged at every reachable distance.
2. **Unchecked `Raveshaw Boss Fodder` create** (crash if the preset ever fails
   or is not a soldier): `Create_Stealth_Soldier` dereferenced the result
   with only a WWASSERT. New
   `combat-a36-raveshaw-stealth-soldier-create-guard.patch` (staged
   `:3829-3845`) leaves `StealthSoldier` empty instead, after deleting a
   non-soldier object. The caller, `STATE_IMPL_BEGIN(STEALTH_SOLDIER_STATE_DISPLAY)`,
   already handles a NULL `Peek_Stealth_Soldier ()` by roaring and choosing a
   new overall state. The retail preset exists, so normal behaviour is
   unchanged.

Both patches apply after `combat-a36-boss-waypath-release-guard.patch` and
staging replays with zero fuzz.

Reviewed with no defect found: the `Prisoner_Conv_Table` index (bounded to
10–19/20–29 of 30); the flyover index (`Get_Random_Int (0, 7)` into 8); every
`Get_Random_Int` range in `mission08.cpp` is non-empty;
`M08_Nod_Stealth_Tank` (`Action_Attack (NULL)` is the original stop idiom);
`Find_Object_To_Throw` NULL handling; the boss think stops when
`COMBAT_STAR` is NULL or dead; the lightning-rod count >= 2 guard.

### 5. Objective chain

The chain is intact, as in the table above. 801→802 and 802→803 need the
two conversations to end, 803 and 805 come from the midtro relocate, and
`Mission_Complete (true)` comes from `RAVESHAW_STATE_DEATH_LANDING`. None of
the fixes changes the chain.

### 6. Port patches touching M08

The following stage cleanly, in the order recorded in `tools/stage_sources.sh`:

- `scripts-a35-apache-controller-bounds.patch`
- `scripts-a36-m08-mobile-vehicle-attack-slot.patch`
- `combat-a36-boss-save-status.patch`
- `combat-a36-boss-load-status.patch`
- `combat-a36-raveshaw-arc-effect-null-guards.patch`
- `combat-a36-boss-waypath-release-guard.patch`
- the two new guards above

The waypath and arc guards only skip cosmetic work or keep the previous
position when data is missing. They do not alter behaviour when retail data
is present.

### Deferred

- `audit_mission_event_routes.py` needs all-map binding receipts and was not
  run. Custom and timer receivers were traced by hand for the completion
  chain and the boss only, not for all 80 bound scripts.
- Shared Toolkit scripts (M00_*) were not re-audited here for `Get_Random_Int`
  ranges with `min == max`.
- Not checked: a mid-fight save/restore, and the boss landing on Vita
  physics. Both need hardware.

## Soft-lock hunt — 2026-10-07

Evidence class: read-only retail metadata (`m08.ldd` in `M08.mix` and the
global `conv10.cdb` in `always.dbs`, `ConversationClass` micro-chunk 13 =
`VARID_ISKEY`; the same parser reproduces the 23 key conversations recorded
for M10), MIX index lookups, manual staged-source review, zero-fuzz staging
replay (544 ordered patches, inventory PASS, only `raveshawbossgameobj.cpp`
changes), ARM `-fsyntax-only` of the patched file (exit 0, no warnings on the
new lines), `tools/test_m08_readiness.py` (8 tests OK). No build, emulator or
Vita run. Staged line numbers.

### Conversation-drop pattern (M10) — not reachable in M08

- 801→802 (`M08_CON001`, `mission08.cpp:356-363`) and 802→803
  (`M08_CON002`, `:415-422`) call `Start_Conversation` before
  `Monitor_Conversation`, the same order as M10. All 41 `M08_CON*` in
  `m08.ldd` are **not key** (IsKey 0, stored priority 30), and none of the
  3,606 global conversations is key. `ActiveConversationClass::Start_Conversation`
  (activeconversation.cpp:386-401) can therefore never stop them before the
  monitor is registered. Every later stop (AI-state interrupt, audience,
  timeout, key preemption) runs after registration, and both scripts accept
  ENDED and INTERRUPTED. No fix.
- Even a lost callback would not block completion: the midtro zone
  (`M08_Activate_Midtro`, `:6813-6846`) and the boss do not read objective
  state, and `Mission_Complete (true)` comes from the boss class.

### Fixed (one patch)

**Raveshaw jump never lands → boss frozen, death unreachable**
(`combat-a38-raveshaw-jump-grounded-landing.patch`, staged
`raveshawbossgameobj.cpp:3036-3070`). `JUMP_STATE_JUMPING` only ends when a
think sees `velocity.Z < 0` within 2 m of the ground. `PhysicsSceneClass`
splits any frame longer than 1/15 s (`pscene.cpp:138, 353`; frames are clamped
at 1/5 s) into several timesteps. If touchdown is not the last of them, the
following grounded `Normal_Move` leaves `velocity.Z` at exactly 0 while he
stands still (`humanphys.cpp:422-425`), so the window is never seen.
`JumpState` then stays JUMPING for ever. `Jump_To_Point` only starts from
NONE, the action stays paused, `OVERALL_STATE_CHASE_STAR` cannot grab
(`:1352` needs NONE), and `MOVE_STATE_JUMP_TO_CATWALK` never reaches
`MOVE_STATE_CIRCLE_CATWALK`. Health is floored at 1 and death needs that state
(`:1201`), so the mission cannot complete. Reachability: the boss arena on
Vita, during a hitch of more than 67 ms that coincides with a landing. Fast
downward jumps (jump-down from the catwalk, jump-to-star) are the most
exposed. Severity: hard soft-lock (retail PC rarely runs below 15 fps). The
port's `Jump_To_Point` no-flight-solution early return leaves the same
grounded state. Fix: after the unchanged original test, a grounded think
(`Is_In_Contact ()`) with `velocity.Z <= 0` also enters
`JUMP_STATE_LANDING`. Launches with any horizontal component have
`velocity.Z > 0`, and the original test runs first, so normal jumps are
unchanged. It is idempotent: it is evaluated per think and only from
JUMPING. Breadcrumb (at most 4 per run): `A3.8 Raveshaw jump: grounded
landing fallback`.

### Reviewed — no blocker (retail-identical or recoverable)

- (b) Midtro relocate: `x8a_midtro.txt` sends `100002, 8047` at frame 1940
  and `Test_Cinematic` saves and restores Time and slots, so a save during the
  midtro still relocates. 803 is added (CON002 end) long before the 65 s
  midtro reaches 1940. Even reversed, only the 803 objective status would be
  wrong. Completion does not depend on it.
- (c) No counter on the M08 completion path. The Level 2 keycard drops from
  `Killed` (`:937-940`, `:5884-5889`), which is retail behaviour.
- (d) One-shot zones (802, both 803 zones, midtro) latch `already_entered` and
  save it. The elevator zone (`:6902-6930`) re-fires harmlessly (blocker and
  no-fall-damage script per entry).
- (e) Boss loop review. Retail animations `rav_death/jump/heal/grabthrow/
  throw`, `h_a_bodyslam`, `stl_struggle`, `h_a_fly1-4`, `h_a_a0d0` and
  `h_c_a0a0_l07` are all in `always.dat`. `ANIM_MODE_TARGET` snaps to the
  target frame, and a NULL animation reports complete, so the DYING (frame
  43), LANDING, BODYSLAM (174) and DEATH_LANDING (`:2828`) waits terminate.
  The FALL state falls monotonically to hard-coded floor Z. A ROAR during a
  jump re-runs `JUMPING` Begin on resume, which re-launches. Throwing with no
  `(Raveshaw Ammo)` left (`AC Unit`/`Plastic Drum` presets) falls back to
  CHASE_STAR.
- Player out of reach (deferred, retail-identical and player-recoverable):
  `OVERALL_STATE_CHASE_STAR` sets `OverallStateTimer` (`:1333`) but never reads
  it. Its only exit is a grab at ≤1.95 m (3D), and the jump-to-star needs more
  than 8 m. A player standing 2–8 m away but unreachable (for example above
  him) keeps him chasing, and at ≤5 % health he only retreats to the catwalk
  after a grab or throw ends. Moving away more than 8 m or down to him
  resumes the fight. Adding a timeout would change retail pacing.
- (f) Save/load: all nine state machines (with `IsHalted`), timers,
  `StartTimer`, `LastMeleeAnimFrame` and the jump target are saved. Load
  re-collects rods and re-applies the anim override. A save during
  `HAVOC_STATE_GRABBED` restores the state, and `FLYING` re-enables control on
  release. Death/restart reloads the level, and the boss has no static
  gameplay state.

### Deferred

- `ThrownObject` is a raw `SimpleGameObj *` with no liveness check
  (`:1752-1757`, `:3493-3520`). If a player destroys the `(Raveshaw Ammo)`
  object Raveshaw is walking to or holding, that is a use-after-free. The
  `AC Unit`/`Plastic Drum` health and skin were not decoded, so it is not
  known whether this can happen. This is a crash risk, not a soft-lock.
- HAVOC_STATE_FLYING and the thrown-object flight end only on a `Fly_Move`
  hit. The arena is enclosed, so this is retail-identical.
- Physical check: in the boss fight, look for the fallback breadcrumb and
  confirm that the catwalk retreat, the collapse and the success flow follow.

## Follow-up fixes — 2026-10-07

Evidence class: read-only retail metadata (`objects.ddb` in `always.dbs`,
`M08.mix` overlays and `m08.ldd`, `armor.ini` in `always.dat`, all through
`MixArchive`), manual staged-source review, zero-fuzz staging replay (572
ordered patches, inventory PASS, only the files below change), ARM
`-fsyntax-only` of both patched files (exit 0, no warnings on changed lines),
`tools/test_m08_readiness.py` (14 tests) and the conversation-gate,
objective-lifecycle, script-portability, warning-route and sweep-link suites
(59 tests OK). No build, emulator or Vita run. Staged line numbers.

### 1. Raveshaw `ThrownObject` use-after-free — guarded (defensive)

- Destructibility: `AC Unit (Raveshaw Ammo)` (81960250) and `Plastic Drum
  (Raveshaw Ammo)` (81960251) have health 1000, skin Blamo and a 1000 Blamo
  shield. `[Scale_Blamo]` is 0 for every warhead except `BlamoKiller`
  (×10000) and the healing `Repair`/`RegenHealth`. Only
  `Ammo_SAM_Site_Blamo_Killer` and `Ammo_UltimateWeapon` carry BlamoKiller,
  so normal play cannot destroy them. No M08 overlay overrides them.
- Retail M08 does not place them at all: their definition IDs do not occur in
  `m08.ldd` (no 0x4010A instance, no spawner) or any M08 member, and no
  cinematic or script names them. `Find_Object_To_Throw` therefore returns
  NULL and `OVERALL_STATE_THROWING_OBJECT` always falls back to CHASE_STAR.
  The UAF is unreachable on retail data on both counts.
- Fix anyway (cheap, retail-neutral):
  `combat-a38-raveshaw-thrown-object-liveness.patch` (applied after the
  grounded-landing patch; touches `raveshawbossgameobj.h:195, 437` and the
  `.cpp`). A `GameObjReference ThrownObjectRef` is set alongside the pointer
  (`:1315`). The engine clears it on destruction, and `Verify_Thrown_Object`
  (`:1141`) drops the stale pointer at the start of each think (`:1033`) and
  before saving (`:687`), so no dangling pointer is saved or remapped. The
  walk-to think takes the original nothing-to-throw branch, CHASE_STAR
  (`:1807`). FLYING begin/think are NULL-safe (`:3579`, `:3610`). PICKUP and
  the hand link were already NULL-safe. `Find_Object_To_Throw` skips
  delete-pending objects (`:4280`). The save format is unchanged: the pointer
  is still saved and remapped, and `On_Post_Load` rebuilds the reference
  (`:872`). Breadcrumb (at most 4): `A3.8 Raveshaw thrown object: destroyed
  before landing; dropped stale pointer`.

### 2. The five REVIEW gates — receivers resolved

All four zone gates send to 100002, where `M08_Objective_Controller::Custom`
handles them (param 3 → `Add_An_Objective`, param 1 → accomplished). The
co-attached `M08_Flyover_Controller` has no `Custom`.

| Gate | Effect | Class |
|---|---|---|
| `M08_Activate_Objective_802` (zone 100007, `M08_CON001`) | add primary 802, accomplish primary 801 | fixed (defensive) |
| `M08_Activate_Objective_803` (zones 100008/100009, `M08_CON002`) | add primary 803 (also revokes key 10), accomplish 802 | fixed (defensive) |
| `M08_Activate_Objective_804` (zones 100003/100004, `M08_CON003`) | add secondary 804 | fixed (defensive) |
| `M08_Activate_Objective_806` (zone 100018, `M08_CON004`) | add secondaries 806 and 807 | fixed (defensive) |
| `M08_Warden_Announcement1` (zone 100049, `M08_CON006`) | none: the zone's only script has no `Action_Complete`, and the conversation's 300502 completion is delivered only to 100049 | NO EFFECT (the tool's approximate cross-script match is a false positive) |

No gated objective is on the completion path, because
`Mission_Complete (true)` comes from the boss class, and no M08 or global
conversation is key. The key-preemption drop therefore cannot happen on
retail data. The M10 pattern is applied anyway:
`scripts-a38-m08-objective-conversation-monitor-first.patch` (applied after
the mobile-vehicle slot patch) moves `Monitor_Conversation` before
`Start_Conversation` (`mission08.cpp:368, 434, 501, 567`). It also adds an
`objective_sent` flag, saved with id 2 and value-initialised, so older saves
load it as false. With that flag each send happens exactly once
(`:389, 456, 524, 578`). Timing and effects are unchanged when no key
conversation plays. A scratch rerun of `tools.audit_conversation_gated_objectives
--mission M08` reports FIXED 4 / NO EFFECT 2 / REVIEW 1, and the remaining
REVIEW is Warden1. The shared `CONVERSATION_GATED_OBJECTIVES.md` was not
regenerated in this round.

### 3. CHASE_STAR never reads `OverallStateTimer` — assessed, no change

`STATE_IMPL_BEGIN(OVERALL_STATE_CHASE_STAR)` sets a 6–20 s timer (`:1382`)
that nothing reads. The state ends only on a grab within `ARMS_REACH`
(1.95 m 3D, `:1395`). `MOVE_STATE_FOLLOW_STAR` only jumps to a player more
than 8 m away (`:1919`), and the roar from `RAVESHAW_STATE_NOTHING` does not
re-decide. A player 2–8 m away but unreachable, for example standing on
geometry more than about 1.7 m above him, keeps him chasing. During that
time he cannot reach `MOVE_STATE_CIRCLE_CATWALK`, which death needs
(`:1249`), and the ≤5 % retreat (`:4337`) waits for the next decision. The
player can always break the chase, though: step down within reach, or move
more than 8 m away (1-in-5 jump roll every 0.75 s, then the normal decision
cycle). Nothing in the original state machine removes that option, so the
fight cannot become unwinnable. Adding a timeout would change retail pacing,
so no fallback was added. This stays retail-identical and deferred.

### Deferred

- Regenerate `CONVERSATION_GATED_OBJECTIVES.md` (needs a coordinated
  all-mission run).
- Hardware: an M08 run with a mid-fight save/reload. Expect no
  `Raveshaw thrown object` breadcrumb on retail data.

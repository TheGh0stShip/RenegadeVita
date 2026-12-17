# Dev265 physical campaign review

## Test identity

Player-operated PS Vita, standard campaign, December 16, 2026.
VDB authenticated the paired device, verified the prior dev259 executable
and made hash-checked local backups of that file, the autosave and both
quicksaves. Only the staged Renegade executable was replaced. No synthetic
input. The VPK and installed eboot SHA-256 values match
[the release](../docs/releases/A3.5-dev265.md). The previous LiveArea
resources were left in place, so the package label there can be older.

## M13

The original Combat event reported success at frame 10,566. CampaignManager
selected M01.mix, and the tester confirmed the M01 loading screen.
Retained frame data covers 1–10,560. After excluding the first 60 frames,
disabled control, missing player, incomplete render, nonconsecutive frames
and elapsed/work disagreements over 5 ms, 6,887 samples remain. These
describe sampled frame work. They cannot establish a whole-run frame rate.

| Work, ms | Median | p95 | p99 | Worst |
| --- | ---: | ---: | ---: | ---: |
| Frame | 27.33 | 62.91 | 119.19 | 554.67 |
| Simulation | 7.39 | 27.13 | 90.41 | 531.41 |
| Render | 18.95 | 34.36 | 50.20 | 174.60 |

624 retained frames exceeded 50 ms. The minimum sampled vitaGL free pool
was 70.5 MiB. The route, play speed, time spent fighting and sample windows
differ from dev259. No direct FPS improvement claim.

## Tester observations and corresponding signals

- NPC speech hitches. Across 119 changes into a playing conversation with
  control and six surrounding frames on each side, 43 exceeded 50 ms.
  Median onset work was 40.0 ms versus 34.7 ms for the median of local
  comparison medians (offsets three through six either side). Conversation
  selection can change while multiple actors speak. This proxy cannot
  identify every line. At frame 4188 the 555 ms hitch coincided with
  MX0_GDITROOPER2_078. Post_Think occupied 491 ms.
- Ambush stutter. An early cinematic frame (1986) took 272 ms with 198 ms
  in simulation. Profiling implicated physics stepping and render-object
  loading. Inclusive sampled estimates can overlap or exceed wall time.
- Tank entry. Frame 7369 had the first camera separation above three
  units in the inspected entry interval. The 363 ms frame included 348 ms
  of simulation and coincided with MX0_GDITROOPER1_119. The recorded
  Game_Obj_Think scope was 323 ms. The contributions cannot be separated
  from the camera and conversation signals alone.
- Vehicle destruction caused audible stuttering according to the tester.
  Frames 7921–8160 had 29 silent output blocks out of 445. The recorder
  does not directly label the harvester death.
- Nod base approach and attack. Frames 9121–9360 had median frame work
  of 60.5 ms, median simulation 24.1 ms, median render 35.7 ms, 232 median
  draw calls and 45 silent audio blocks out of 756. Frame 9221 took
  502 ms, including 424 ms in Post_Think. Frame 9403 took 319 ms with
  277 ms in Post_Think. The slowdown spans simulation and rendering.

At the same M13 frame number 5880, dev259 recorded 539 starved buffers
in 10120 writes and dev265 recorded 204 in 9021. These are different
runs. The later dev265 counter reached 429 with zero recovered retries
at M13 completion. Music was active by name, with music level 0.88 and
effects 0.37. That does not establish audibility or balance.

## Follow-up

AudibleSoundClass::Play and Initialize_Miles_Handle hold MMSLockClass
while handle acquisition and initialization can reach
SoundStreamHandleClass::Initialize. Its AIL_open_stream_by_sample
internally unlocks before reading, but an outer recursive acquisition
remains in both traced host M01 introductions. A temporary host-only
probe counted recursive lock depth outside the provider's own acquisition
across two 1,800-frame runs. All 114 stream image reads retained
at least one outer acquisition during preparation. The [dev267 replay](DEV267_AUDIO.md)
distinguishes 108 successful WAV opens from six host MP3 preparation failures.
Twelve reads retained one
and 102 retained two. They covered 19,736,068 bytes across nine names,
including 90 opens of the same interface sound. This sample is weighted
toward menu audio. It identifies a mechanism for mixer contention without
attributing specific Vita stalls to it.

Next, time header reads, full reads, decoding and initialization separately.
Test preparing immutable data outside the outer lock and rechecking handle
ownership before publication. Preserve playback order and handle lifetime.

## M01 and the transition to Armored Assault

The tester reported completing M01, seeing Armored Assault load and regaining
gameplay. The last retained M01 lifecycle event was pre_clean_exit at frame
38837. The same launch PID then reported M02.mix level-load-begin, followed
by M02_PRIMARY_01_START at frame 38 with control enabled. Three objectives
were recorded by the next checkpoint. A 1,169,317-byte autosave was backed
up and verified by hash after the transition. No input, kill, manual level
selection or relaunch was issued by the collector. The specific M01 Combat
success log line was not recovered before the rolling recorder changed
levels. The transition itself is corroborated by device and tester evidence.

The recorder yielded 38,671 distinct M01 rows and 36,755 filtered samples.
Some snapshots overlapped a write. Deduplication used archive and frame
number within the continuous first visit. Mission load summaries with null
mission state were preserved as raw JSON. They caused local display errors
until gameplay began and are excluded from gameplay measurements.

| M01 work, ms | Median | p95 | p99 | Worst |
| --- | ---: | ---: | ---: | ---: |
| Frame | 29.28 | 51.84 | 97.67 | 513.23 |
| Simulation | 11.03 | 23.27 | 49.57 | 473.06 |
| Render | 17.61 | 30.10 | 51.43 | 502.19 |

9,573 samples fell above 33.333 ms through 50 ms, 1,743 above 50 through
100 ms, 335 above 100 through 250 ms and 14 above 250 ms. These counts
measure frames, not individual perceptible hitches. The tester reported
frequent smaller sound and frame interruptions. The minimum recorded
vitaGL free pool in this filtered set was 52.2 MiB. The audio counter
reached 1,315 silent blocks and zero recovered retries at frame 38,760.
Counters reset between missions. The profiler did not report overflow
in the retained M13 or M01 windows. Recording traffic can affect timing.

- Frame 4522 took 487 ms. In that same 120-frame window the quicksave
  write succeeded in 341 ms. The 823,891-byte save was backed up locally.
- Frame 19091 took 438 ms with 418 ms in simulation. The worst-frame
  profile included C4 and instant sound creation.
- Frame 35591 took 513 ms with 502 ms in rendering. Static object submission
  and cache upload warrant a separate fixed-camera replay.
- Frame 27646 confirms the English ladder conversation uses ID 8271.
  Both Steam string archives duplicate the tutorial wording at 8373.
  The follow-up source maps both to Triangle and leaves other languages
  unchanged. This was not part of the tested executable.

### Waterfall investigation

The tester saw a missing section up to the doorway and waterline.
Replaying 26 captured positions from the approach and passage twice on the
host, with reconstructed aim at (24,312,5.5), submitted AR3-WTRFALL with
L05_creek at all 52 views. It has 75 triangles, opacity 0.85, blending,
backface culling and no depth writes. A cross-section through the stock
mesh at Y 313 and Z 4 has no triangle covering the central opening along
the X axis. Two nearby e_mist3 instances at (21.2,312.6,1.8) and
(15.9,305.1,1.5) entered the original scene and emitted in an isolated
host diagnostic. The original waterfall zone scripts change outside
ambience. These findings do not establish mist visibility, correct
blending or parity with the retail picture. No substitute geometry,
replacement texture or visibility override was applied.

## M02

The tester reached Armored Assault gameplay. Dev265 recorded 1,511 frames,
including 1,450 filtered samples. Five objectives were registered by the
last checkpoint. These are counts of objective records. The existing
status array only indexes numeric IDs 1–6, so it cannot track many campaign
goals. For example, the M01 church objective uses ID 100.

| M02 work, ms | Median | p95 | p99 | Worst |
| --- | ---: | ---: | ---: | ---: |
| Frame | 27.81 | 64.16 | 141.26 | 596.25 |
| Simulation | 11.87 | 34.64 | 99.17 | 568.57 |
| Render | 15.62 | 31.01 | 50.74 | 455.98 |

160 samples exceeded 50 ms and the minimum sampled vitaGL free pool was
59.3 MiB. The final audio checkpoint recorded 135 starved blocks in 5,817
writes and no successful retry. The M02 autosave and quicksave writes
succeeded in 492 and 481 ms respectively. Both were independently copied
and hash-verified after writing. Reloading them remains untested.

The EVA sequence requested exit to the menu. The flight recorder captured
an orderly session shutdown, and VDB subsequently confirmed that the
Renegade process was absent. The tester confirmed that in-game Quit
returned to LiveArea and then manually closed the LiveArea card. The
dev259 blank-screen behavior did not recur. The poll interval does not
establish the exact time of process termination.

The final device executable hash still matched dev265. The collector
retained 50,742 distinct CSV rows, ending at M13 frame 10,560, M01 frame
38,671 and M02 frame 1,511. The last rows for all three missions showed
zero backend errors, stream-open failures and output write failures.
Silence due to lock contention is counted separately. No physical
acceptance of performance, complete M02 play, later missions, visual
parity or the full campaign follows from this route.

## Dev266 local follow-up

The English M01 ladder prompt now shares the Triangle text with the
training prompt. Tests cover IDs 8271 and 8373 and preserve other languages.

The 74 ASan/UBSan probes with leak detection, 1,693 Python contracts
and 583 canonical tests passed. All 697 ARM steps completed. The build
mapped 685 inputs including 635 original units with zero unmapped staged
inputs. The 18 manifest entries and 16 diagnostic files verified. The
installed Vita3K SELF matched the VPK. No launch or physical deployment.
The integrated host log is retained from dev211.

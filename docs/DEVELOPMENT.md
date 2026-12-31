# Development

Use an evidence-led loop: inspect the original owner, make the smallest coherent Vita-boundary correction, run focused validation, then canonically build before a hardware handoff.

For a handheld demonstration, see [live USB video and stereo audio](DEMO_CAPTURE.md#live-usb-capture-on-windows) and the [gameplay FPS counter](DEMO_CAPTURE.md#on-screen-gameplay-fps). The USB rate and the game's frame rate can differ.

## Check all 15 text styles on PSTV

Build with `RENEGADE_DEVELOPMENT_CHECKPOINT=1` and install the full local VPK. The same procedure works on [a handheld Vita](../reports/DEV522_RETAIL_FONTS.md#handheld-captures). With the game closed, create two files in `ux0:data/renegade/user/config/` for one launch.

- Put `RVEV1 stills=3` followed by a newline in `run-recorder-v1.txt`.
- Create `font-proof-v1.flag` to request a single test frame before the intro.

Look for `font_sheet` in the new run folder under `user/captures/`. Each line uses the game's original sentence renderer, with the style selected by `stylemgr.ini`. Check the title, menus, credits, controls and in-game text at their own sizes. Inspect the normal menu, loading screen, HUD and EVA captures too. The recorder affects frame timing.

The runtime log records the actual font sources and the count of styles with visible glyphs for both A and 0. For a bundled build expect two `app0:/fonts/` paths and `both_glyphs=15/15`. Check the images for cropping, blank rows and unreadable text independently of this count.

## Check texture readback and settings changes

Run `python3 -B -m unittest tools.test_vitagl_dds_chain tools.test_vita_user_settings`.
The DDS test checks every RGB565 endpoint, equal and reversed endpoint
pairs, transparency and unaligned output. It exercises CPU readback.
Check direct compressed texture uploads separately on the device.

The interactive host's `options_combined_close_retry` check closes the
original three-tab Configuration dialog with the temporary file blocked.
It checks both live changes, the previous file, one warning and a retry
without moving either slider. The storage tests count the file syncs for
two changed tabs and for an unchanged close.

## Check cinematic animation requests

Run `python3 -B -m unittest tools.test_shared_files tools.test_vita_m13_cinematic_preparation`.
The short-name test compiles the collection branch with a stand-in for
the controller. It checks filtering and case-insensitive deduplication.
Verify the actual controller separately on the console.

Use the same M02 scene, content and build settings for both loads.
Compare the named, attempted and loaded counts in
`A4 cinematic animation preparation`. Check which names disappeared,
the memory floor and available heap at level start. A script reference
alone cannot establish that an actor played the clip. Check visible
drops and the [scientist handoff](../reports/DEV481_CINEMATIC_LOADING.md)
separately. Keep captures outside any interval used to measure timing.

## Check reflection coordinates

Run `RENEGADE_MATERIAL_SANITIZE=1 python3 -B -m unittest tools.test_vita_material_cache`.
The test compares both generated texture stages with the independent
indexed path. Keep world and view preparation local to a single mesh
pass. Test with the [same dam view](../reports/DEV480_CAMERA_NORMALS.md) and compare
fallback calls, total frame time and camera transforms. Count GPU
samples before comparing window averages. The first report may
include the menus.

For the [M02 comparison](../reports/DEV480_ADVERSARIAL_REVIEW.md), report
the mean of `frame_us` and the mean difference between consecutive
`monotonic_us` samples separately. Both are CPU timings. Counting
displayed frames requires presentation evidence. Keep the same renderer
baseline, build flags and input route when comparing a single change.

## Measure diagnostic overhead

For consecutive flight recorder rows, subtract the previous
`monotonic_us` from the current one, then subtract the current `frame_us`.
This gives the time between timed frames. For a 120-frame checkpoint,
inspect the interval from frame 120 to 121. Discard discontinuous rows
and intervals containing a pause, capture, level change or exit.

The gap includes game work such as audio planning. Some diagnostics run
inside the timed frame. To isolate logging, repeat the same save, camera
and input on the same device with matching clocks and graphics settings.
Compare a reference build with a build that removes optional collection,
formatting and writes. Keep an independent timing source in both runs.
Report frame intervals and the count over 33.33 ms alongside average FPS.
Deferring writes alone leaves the collection and formatting costs in place.

## Compare mesh colour work

For the [M02 dam test](../reports/DEV479_BATCH_COLORS.md), use one
checkpoint executable, save and camera. Confirm effective mask `07`
for the normal cache or `87` for the batch-only trial. Compare the
first four gameplay windows before taking any captures.

In `A4 batches v1`, divide each time by its window's frame count.
State includes texture and material setup. Mixed and uniform gather
include triangle traversal and detection of the next state change.
Remap covers submission of those arrays. Fallback includes drawing.
These scopes and direct range, colour and draw are parts of the
immediate pass. Never add them to the parent time. `mixed-array`
reports cumulative vertices, evaluations and hits since the last
renderer statistics reset. Constant colours can count as hits even
when the vertex cache is bypassed.

## How to compare indexed draws

Use the same checkpoint executable, save, camera and first four
120-frame windows. Mask `07` is the player default. Mask `47` adds
only the sequential triangle path. Confirm the requested and effective
masks in the startup log. Check that `sequential_calls` is zero in
the control and positive in the trial.

In `A4 arrays v1`, divide each total by the number of frames. Compare
`indexed_us` across runs. It includes eligibility checks, rejected
draws and the sequential path. The nested `sequential_us` starts
after the index scan. Range, colours and draw are separate parts of
direct mesh submission. Do not add a child to its parent. Check frame
times, memory and same-view captures before changing the default.
See the [M02 comparison](../reports/DEV476_INDEXED_RENDER.md).

## Test control profile changes

Use the [dev478 checks](../reports/DEV478_PROFILE_DELETION.md) on a
disposable profile list. Confirm **Delete** on the first of two custom
profiles. The highlighted name must match the edit field. Delete the
last custom profile and check that **Empty Slot** has a blank name.
Repeat with a refused list write. Dismissing the warning must leave the
original row, files and active bindings intact through a restart.

Use a disposable user folder for the original dialog test in
`tools/run_a30_host.sh`. Check first use, a restart, deletion on both
sides of the active profile and deletion of the active profile itself.
Choose B from A, B and C, delete A, then reinitialize from the bytes
saved before shutdown. B should stay selected. On a separate run,
change only the selection and check it after normal exit. See the
[dev475 results](../reports/DEV475_CONTROL_PROFILES.md) for the
unchanged-file check and the remaining hardware cases.

For [dev477](../reports/DEV477_CONTROL_RECOVERY.md), save a secondary binding
with its primary blank. Restart, check the secondary, then close the game
and move the selected profile file out of the disposable folder. Leave
`CONFIG.DAT` intact. Start again, verify movement and release, then quit
without editing the controls. Compare the list with its original hash.
Restore the file and verify the profile works again. Test a refused load
in the menu separately. The same row should still be selected after
dismissing the warning, with the previous bindings intact.

## Check slow quicksaves

Run `python3 -B -m unittest tools.test_vita_user_settings tools.test_quick_save_writer tools.test_manual_save` after staging. The [dev473 test](../reports/DEV473_SAVE_ORDER.md) holds the host writer through the actual pause timeout. Check both overwrite directions, the next quicksave and a cold start. Use disposable saves. Keep the card inserted throughout hardware checks.

## Check Load Game while paused

Use a separate test profile with disposable saves. Load a working
mission and pause. In Load Game, try a save with an unsupported
mission, then a save for an absent archive. For each, dismiss the
warning and confirm the same slot is selected. Back out and verify
that the original session continues without a restart or a new load.
See the [dev472 results](../reports/DEV472_LOAD_GAME.md).

## Compare snowfall at the dam

Use a checkpoint build and a disposable M02 save. Keep player input
neutral through four complete 120-frame windows. Compare the default
mask 07 with 27 on separate launches of the same build. Only bit 0x20
changes. Compare Weather_Render separately from Weather.
Use 03 for a separate scalar colour comparison against 07.
Confirm the effective mask on startup. With 03, the engine skips
the vector lighting self-test because that calculation is off.
Check the capture transform, sampled memory and full-frame percentiles
before drawing conclusions. See the [dev474 report](../reports/DEV474_WEATHER_RENDER.md).

## Compare character rendering at the M02 dam

Use the [dev470 checkpoint](../reports/DEV470_SKIN_COLORS.md) with
the frame profiler on. Compare kernel masks 07 and 17 from the same
save. Stay still for four 120-frame intervals before taking a capture.
Check camera transforms, pass counts and material coverage before
interpreting the timing. Restore the original settings afterwards.

## Test an interrupted save and M02 frame pacing

Use disposable copies in a vacant slot. Check that a readable primary
loads beside an unreadable backup. Both delete commands and the
overwrite command should stop before confirmation. Compare both
files after leaving the menu. Then check ordinary deletion without
a backup. See the [dev469 test record](../reports/DEV469_SAVE_RECOVERY_AND_M02.md).

For timing, compare the first 120 gameplay frames before opening EVA
with the same save, viewpoint and profile settings. The visibility
census requires the frame profiler. Exclude menus from the sample.

## Check manual saves in quicksave slots

Use a disposable profile with both quicksaves present. In
[dev468](../reports/DEV468_MANUAL_QUICKSAVE.md), manually overwrite
the next slot from Save Game. Record both file hashes and the next
slot. Quicksave once and verify that only the other slot changes.
Repeat across a cold launch and in the opposite direction. Cancel
the prompt, try a failed write and save to a numbered slot. None of
these actions should advance the quicksave preference.

## Check the campaign objective in EVA

In [dev467](../reports/DEV467_EVA_OBJECTIVES.md), load M02 with
objective 203 pending. Open **Select + Down**, release both buttons
and check 203 on the first row. Down should select 202 and change
the description. Press Up to return to 203. Resume with Circle,
tap Select once, release and reopen Objectives. Check 202 first.
Use Start separately to verify the normal pause controls. On Map,
compare a moving target with the HUD before and after reopening
the screen. Check a fixed marker in the same session.

## Check quicksave messages

With a campaign hint on screen, use **Select + Square**. Check the
existing hint alongside the result in the campaign message window.
The [dev466 checks](../reports/DEV466_QUICKSAVE_FEEDBACK.md) cover a
successful save, a busy card, a failed write and an ineligible player.
For the death case, confirm the input falls after death and before
dialog 196. Check for one refusal and message, no slot or preference
change, another rendered frame and a working Restart dialog.
Inspect the display separately for readability and duration.

## Check native text and Restart

For [dev465](../reports/DEV465_NATIVE_DISPLAY.md), inspect the ARM
dependencies for both `textdisplay.cpp` and `multihud.cpp`. Both must
use the Vita console header. Verify that all three console checks
read the first byte of `ConsoleBox`. Load a campaign save, confirm
the display handler is active, check the first gameplay render and
confirm shutdown before the fonts are released. Check glyphs on the
display separately. The campaign message window has its own lifetime.

Run `python3 -B -m unittest tools.test_quick_save_writer tools.test_fail_and_retry_flow`.
With an earlier write still running, an ordinary handoff should
save once when the writer becomes free. A Restart before that point
must leave the earlier write alone and discard the deferred request.

## Recover an interrupted overwrite

Use a disposable profile. Reserve a low manual slot with an existing
save and another with a pending file. Pair a damaged test save with a
known, intact copy at the same name plus `.previous`. Launch the game
and check that [dev463](../reports/DEV463_SAVE_RECOVERY.md) preserves the primary,
moves the readable backup to the first free manual slot, and lists it
in **Load Game**. Compare the bytes before loading. Repeat startup to
rule out duplicate recovery. Confirm that an unreadable pair survives
a failed overwrite. Keep raw saves and profile files out of Git.

## Check the native autosave

Use the player configuration with development checkpoints disabled.
Finish M02 from the same private save and continue through the movie.
Compare the [native handoff](../reports/DEV462_NATIVE_AUTOSAVE.md) with
the first simulation and render timings behind the loading picture.
Wait for the terminal write result, then cold-load the new autosave.
Check the map, objectives and original player binding.

On a separate run with backed-up saves, test an unavailable temporary
file. Check that the old save survives, the game records one failed
write and a manual save still works. Starting in [dev464](../reports/DEV464_AUTOSAVE_WARNING.md),
look for one message-window acceptance after hidden frames and check
that the original render path completes. Inspect the display separately
for readability. A completion result alone missed a real failure in
dev462.

## Check a failed rank write

In a disposable profile, use the [dev460 test](../reports/DEV460_ZONE_AND_RANK_RETRY.md) to block creation
of the temporary rank file after a successful profile load. Compare the
stored bytes before and after the failure. Exercise a failed retry, No
and a successful retry separately. The score must stay open until a
separate Continue. Check the saved mission and best rank in a new process.
With [Dev461](../reports/DEV461_RANK_RECOVERY_AND_M02.md), test an inaccessible primary at startup in a private
host profile. Keep a prior rank. While the prompt is open, restore
access to the file and choose Yes. Verify the earned stars against
the score controls and check both ranks after reopening. Try a corrupt
primary alongside a good backup and a missing primary with no backup.
Neither retry should initialize a new profile. Test Circle and forced
shutdown while the warning is active.

For M02, keep the mission start and retry number with each log. Compare
the real player entries at 405116 and 405117 in the same attempt with
`tools/check_m02_approach.py`. Do not infer entry from an absent zone.

## Verify profile recovery

[Dev459](../reports/DEV459_PROFILE_RECOVERY.md) distinguishes a new
profile from a failed attempt to restore a previous file. Use private
test copies for a missing file, a failed rename, unreadable metadata
and a truncated primary beside a valid backup. Check both files before
retrying. Confirm that a fresh launch retains earlier ranks and can add
a new one. Include an out-of-range stored rank in the replay test.

```bash
python3 -B -m unittest tools.test_vita_user_settings tools.test_vita_mission_ranks tools.test_campaign_pilot_routes
```

The host checks inject filesystem failures. The PSTV test uses a
separate private save slot and a normal profile. A successful cold
launch does not exercise storage failure on the device.

## Verify the selected save and the earned rank

[Dev458](../reports/DEV458_SAVE_IDENTITY.md) keeps the slot name in
the original game data on both the host and Vita. Score collection
reads the loaded mission before teardown. Run the relevant tests with

```bash
python3 -B -m unittest tools.test_vita_mission_ranks tools.test_manual_save tools.test_sealed_save tools.test_quick_save_writer tools.test_mission_completion_contract
```

In a private runtime log, require a fresh `A4 load row: v=1` record
for the current menu. Check the pause flag, active and ready flags,
row bounds and the expected positive slot. Slot zero does not identify
a manual save. A replay row can appear between two saves. Recheck after
each move. Stop on capture, lost focus, a capped trace or a menu change.
Verify the actual load request, loader and new player state separately.

## Verify a Restart from a loaded game

Run the [regressions](../reports/DEV457_RESTART.md) and check a private log for one
launch. Choose the option for the original popup that appeared.

```bash
python3 -B -m unittest tools.test_fail_and_retry_flow tools.test_restart_memory_report tools.test_campaign_pilot_routes.PilotPathTests
python3 -B tools/restart_memory_report.py --death-restarts "$DEATH_SESSION_LOG"
python3 -B tools/restart_memory_report.py --failure-restarts "$FAILURE_SESSION_LOG"
```

The first option requires dialog 196 and the second requires 197.
The report checks the initial slot and the direct loader’s map and
dynamic file. Logs missing those markers cannot establish a Restart.
The position summary measures displacement from the first live sample
in each world. Inspect the input receipt, objective state and save
hashes separately.

## Check for duplicate Load Game requests

After staging, run the callback regression and log tests.

```bash
python3 -B -m unittest tools.test_vita_mission_ranks tools.test_renegade_async_log
```

The regression replays the command and list notifications from one
Cross press, then checks a separate pointer activation. A paused
world retains its first start flag. Check the reload flag in that
case. For the [host navigation check](../reports/DEV456_LOAD_REQUEST.md#the-populated-load-game-menu),
use separate disposable profiles with and without a private valid
save. Confirm that each arrow trial starts on the original row.
Keep the save hash unchanged and test replay and Back separately.

## Reproduce the Load Game recovery check

Run the staged menu and campaign checkpoint tests after rebuilding the host.

```bash
python3 -B -m unittest tools.test_vita_mission_ranks tools.test_a4_original_frontend_contract \
  tools.test_mission_completion_contract tools.test_campaign_pilot_routes tools.test_m02_dam
```

The menu tests compile the staged last-menu and rank callbacks under
ASan and UBSan. The [PSTV procedure](../reports/campaign/PHYSICAL_CAMPAIGN_TEST_PLAN.md#cancel-load-game-after-a-terminal-popup)
checks the separate runtime path. Compare the first active home menu
with session release. Loading resource 128 can occur earlier.
The [dev455 evidence](../reports/DEV455_LOAD_RECOVERY.md) also distinguishes
a successful save writer from the result of its cold reload.

## Reproduce interrupted save recovery

Use the current interactive host binary and a new private directory
below `build/`. The [pilot guide](../tools/campaign_pilot/README.md)
covers assistance, checkpoints and variable simulation steps separately.

```bash
python3 -B tools/run_campaign_resume.py build/recovery-check \
  --fresh-process --interrupted-replace
```

For each map the probe writes a new save, retains its hash, moves the
file to `.sav.previous` and leaves an incomplete `.sav.pending`. The
next process must report recovery before archive admission. The save
must match its original hash and the partial file must remain untouched.
The normal state, observer, frame-count and teardown checks still apply.
Use `--mission M03` for a single map. This simulates the gap between
two renames. It does not test a power cut during a write.

Add `--signals` to combine that interruption with the original script
event probe and a monitored sound. The runner checks delivery, permitted
repeats, sound completion and allocation of a fresh ID on each map.
Use a different output directory for each run. Wait for staging to
finish before running tests that inspect staged files.

## Rules

- Preserve EA/Westwood ownership above platform boundaries.
- Keep the upstream submodule pristine and stage every upstream change through a deterministic zero-fuzz patch.
- Keep retail data, saves, raw captures/videos, dumps, credentials, and generated build output out of Git.
- Do not claim panel correctness, controls, audio quality, pacing, or lifecycle success from host logs.
- Update the concise public status and durable reports when a change affects evidence, controls, capture, or hardware instructions.

## Campaign checkpoints

Use `--observe-through-goal` to [compare two saves](../reports/DEV461_CAMPAIGN_CONTINUITY.md) from one
live attempt. Retain the exact route, including key numbers. The runner
reloads the earlier and later saves separately. A successful first reload
cannot turn a failed continuation into a pass. Inspect the saved mission
state before counting an arrival or a pickup.

The [campaign pilot guide](../tools/campaign_pilot/README.md#checking-a-checkpoint-in-a-fresh-process)
covers writing at a route goal, checking a cold load without input and
continuing from a private copy. Use the same retail installation for
both processes. Check the mission status, every assistance total and
the saved ranks. Keep the binary identity and route with each result.
Never publish generated saves or the companion state snapshots.

Use the [M01 handoff check](../tools/campaign_pilot/README.md#checking-the-unassisted-m01-handoff)
to separate M02 arrival from a later failure. See the
[beach test](../reports/campaign/M01_READINESS.md) for the first
objective and cold reload. The native `A4 EVA selection` record samples
the original WWUI controls once after opening EVA. Requested tab −1
means Start, 0 means Objectives and 1 means Map. Compare the selected
tab and child visibility separately. A hidden objectives list may still
contain a selected row. The three text flags indicate nonempty strings.
They cannot establish correct translation, rendering or readability.

With local dependencies under `build/host-deps/usr`, include its
`bin` directory in `PATH` and its `lib/x86_64-linux-gnu` directory in
both `LIBRARY_PATH` and `LD_LIBRARY_PATH` when running the Linux host
tests. Set `RENEGADE_HOST_CURL_INCLUDE` to its
`include/x86_64-linux-gnu` directory. The optional prewarm check reads
the original M00 discovery receipt via `RENEGADE_M00_TYPED_RECEIPT`.

## Comparing M02 saves across the dam event

Work from private copies. Pick two saves of the same player with the
same objectives, immediately before and after the original event for
primary 203. Use the optional copy arguments for saves written by a
second process or device. Repeat either argument for further copies.

```bash
python3 tools/check_m02_dam.py before.sav after.sav \
  --pending-copy native-before.sav --completed-copy native-after.sav
```

The checker follows the saved player reference, checks the full key
ring and compares each objective ID, type and status. Only 203 should
change from pending to accomplished and only key 6 should be added.
It ignores elapsed times and other world state. It never edits a save.
For the separate rank and level transition check, see the
[pilot instructions](../tools/campaign_pilot/README.md#checking-m02-from-a-dam-save).

To check the later scientist sequence, supply the two dam files as
above, then add a second pair from the same player and run.

```bash
python3 -B tools/check_m02_dam.py before.sav after.sav \
  --scientist scientist-entry.sav control-returned.sav
```

Use a checkpoint with 201 pending, 203 accomplished, no 205 and only
the keys held at the dam. The later save must have 201 accomplished,
205 pending and key 1 added. Other keys and objective rows must match.
Use the runtime log separately to verify control and continuity.

## Comparing M02 pilot logs at 405117

Use a run that reached 400192 as the reference. Supply the complete
private logs of other unassisted runs that reached 405117.

```bash
python3 -B tools/check_m02_approach.py older/run.log fresh/run.log after-key/run.log
```

The [checker](../tools/check_m02_approach.py) handles the 46-goal
full route, 27-goal dam continuation and 21-goal continuation after
key 6. It requires one observed arrival through 405116 and 405117
with primary 203 complete. A missing target can advance the pilot,
so an absent approach marker invalidates the comparison. It separates
retries, rejects mismatched sets of objective IDs and prints the
position and the IDs whose last logged type or status changed.

Read the next part of the log separately for the outcome. Positions
are rounded and the pilot suppresses previously seen objective states.
Matching rows cannot establish identical world state. See the
[dev454 comparison](../reports/DEV454_DEATH_RECOVERY.md#comparing-arrivals-at-405117).

## Checking the save menu

Run these tests after staging. They use temporary save directories.

```bash
python3 -B -m unittest tools.test_manual_save tools.test_quick_save_writer
```

The writer test holds a real background write halfway through the
temporary file. The menu test makes a real save unreadable and forces
a directory error. See [dev451](../reports/DEV451_SAVE_MENU.md) for
the device checks and limits.

## Comparing M03 village checkpoints

Use private copies from the same run. The first checkpoint is at
marker 1100006 with secondary 1002 pending. The second is immediately
after that objective completes. Additional completed copies are optional.

```bash
python3 -B tools/check_m03_village.py village.sav completed.sav \
  --completed-copy native.sav
```

The checker requires exactly the three expected objective rows and
four matching fields in the original M03 controller. A matching pair
does not establish how the script received the event, an inventory
match or mission completion. Verify the file hashes and runtime
sequence separately. See [M03 readiness](../reports/campaign/M03_READINESS.md).

For a strict inventory comparison, add `--inventory-state hostresume.txt`
and provide exactly one `--completed-copy`. Use the state file written
alongside `completed.sav`. The checker identifies the player instance,
checks the selected index and compares seven rows of three integers.
The objective check can pass while the inventory comparison fails.
For the [dev452 PSTV pair](../reports/DEV452_SAVE_VALIDATION.md),
expect a nonzero exit and a difference in the first row, field 18.
Keep the original state file and the difference for the retail check.

## Protecting the newest quicksave

On internal dev447 the original game still alternates A and B after
a successful write and fills a missing slot first. The normal next-slot
record is `user/config/quicksave-v1.cfg`. If the save commits but
writing that record fails, the port tries the same eight-byte record
at `user/save/quicksave-rotation.pending`. A valid pending record
takes priority on restart, including when the two save timestamps are
equal. The record is refreshed before retrying the normal write and
removed once the normal record is current. Load Game enumerates
`*.sav`, so the pending record is outside the list.

Keep both the save and config directories together when backing up.
The original save format has not changed. If neither location accepts
metadata or power is lost before either record commits, the next
launch may still have an outdated preference. No full-card or power
loss guarantee follows from the recovery test.

## Frontend input timing

Dev440 can time the existing controller and front/rear touch reads during
the original frontend loop. It uses the frame-profile opt-in file at
`ux0:data/renegade/user/config/frame-profile-v1.flag` with exact contents
`RVFP1 1\n`. Preserve any earlier file and restore it after the diagnostic.

Look for `frontend-peek version=1` in the runtime log. It records process
time, poll number, controller/front/rear elapsed microseconds, return counts
and the pre-merge Start bit. It performs no additional device reads.
Timing stops after 3,600 frontend polls per process. There are at most
four periodic rows and four slow-call rows, with a 50,000 microsecond
threshold. The controller interval excludes the PSTV extended read,
and touch intervals exclude sampling initialization.

These are elapsed durations around calls. They can identify where a frame
waited, but cannot independently establish kernel mutex ownership or
physical input quality. See the [handheld evidence](../reports/campaign/BETA_READINESS.md).

## Typical workflow

```bash
git status --short
git -C upstream/CnC_Renegade status --short
RENEGADE_INCREMENTAL_STAGE=1 bash ./tools/stage_sources.sh
python3 -m unittest tools.test_vita_indexed_state_contract
python3 tools/run_host_tests.py --check-manifest
python3 tools/verify_repo_hygiene.py --root .
python3 tools/verify_public_docs.py --root .
python3 -m unittest tools.test_verify_public_docs tools.test_verify_repo_hygiene
```

Choose a focused contract that matches the changed boundary; do not use the example test above as a universal gate.
For ARM compilation and maintainer packaging, follow [Building](BUILDING.md).
Do not restage during compilation. Choose a fresh candidate label and preserve existing runtime evidence. Check the exact staged
snapshot before publication, then verify the corresponding GitHub Actions run.
Private handoff notes remain local, not in source history or release assets.

## Comparing memory across campaign restarts

For the [dev433 M08 observation](releases/A3.5-dev433.md), keep a local log excerpt from one launch, starting before the initial level preparation and ending after the final restart finishes loading. Keep the mission, save source, settings and route fixed. Record the package hash and device alongside the results.

```bash
python3 tools/restart_memory_report.py /path/to/single-mission.log
```

The report pairs each preparation with its frame-zero memory sample. It lists preparation time in microseconds and current free heap, VRAM, total graphics memory and cache sizes in bytes. A negative free-memory change means less space was available at the last start. Compare intermediate samples to see whether the drop levels off. These readings alone cannot establish a leak.

From dev443, the bounded priority reserve also covers the original death
dialog, restart return, EVA load request and selected save. An exhausted
reserve, dropped line or failed write can still leave gaps. Keep the raw
log intact. If the cap interrupts a series, record the cutoff and count
only complete preparations before it. Repeat a shorter run to cover
missing transitions.

For a separate EVA Load Game series, start the excerpt before the first
save selection and keep every pause request. Use the same verified save
throughout the run.

```bash
python3 tools/restart_memory_report.py --save-reloads /path/to/session.log
```

The default mode requires a campaign restart after the initial load.
The second mode requires an EVA request, the same selected slot and another
initial load of the same mission for every repeat. Check the save hash
separately because a slot name alone cannot establish identical contents.
Compare heap bytes claimed by the allocator with live bytes in use.
See the [M08 PSTV series](../reports/campaign/M08_READINESS.md).

For a complete player session that begins with Load Game and continues
through the original death dialog, keep the launch and clean exit markers.

```bash
python3 tools/restart_memory_report.py --death-restarts /path/to/session.log
```

This mode checks the selection, dialog, restart, preparation, return and
player control frame in sequence. It rejects pilot sessions, mixed
launches, recovered load failures and incomplete returns. Sampled
horizontal displacement is relative to the first live player position.
A missing value means the log lacks a sample. A zero does not rule out
movement between samples. The signed difference subtracts reported texture
and mesh growth from the drop in free VRAM. Those resources can occupy
other pools, so the difference alone cannot establish a leak.

Dev444 adds `[LIFECYCLE] DEPTH v1` records. All modes keep the initial
reading, a follow-up at a checkpoint at least eight collector cycles
later, and available in-play samples. `created` counts successful
offscreen depth allocations since launch. The attached counts and usable
bytes exclude the display, stencil and storage waiting for the collector.
The 256 × 256 subset can include several kinds of targets. Its dimensions
alone cannot identify the owner. Free VRAM is read again for the depth
record, separately from the timed memory reading. Compare like points
and check for missing records before drawing conclusions.

After staging the intended files, run `python3 tools/verify_publication_snapshot.py`.
It exports the exact Git index to a temporary checkout and runs the same three
publication gates as GitHub Actions. `--ref COMMIT` checks an existing commit.
This prevents ignored local files from accidentally satisfying public links.

## Upstream changes

1. Decide whether the portability issue belongs in a compatibility header, Vita boundary, or staging patch.
2. Add a minimal patch under `port/patches/` when upstream code must change.
3. Register it in `tools/stage_sources.sh`.
4. Confirm deterministic application with no `.orig` or `.rej` files.
5. Run focused tests and a proportional build.
6. Preserve the candidate identity and update evidence records.

## Physical evidence

A hardware candidate needs matching VPK, ELF, map, symbols, source/patch identity, build logs, SHA manifest, runtime log, and any returned capture or dump. Test only the declared scope and release synthetic controls on completion.

Read [Evidence and capture policy](EVIDENCE.md), [Current status](CURRENT_STATUS.md), and [Contributing](../CONTRIBUTING.md) before changing the active path.

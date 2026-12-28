# Adversarial review of the Vita port through dev480

December 28, 2026 · Source `f9c967ee` · Internal player build dev478 · Alpha

**The repeated save findings do not show a string of defects in retail
Renegade.** The port introduced delayed writes and recovery files. The
tests covered parts of that system separately and missed conflicts
between them. Opening another save task on every unusual input displaced
work on normal campaign play.

## What changes the beta decision

1. **Campaign continuity remains unproved.** The [assisted host run](campaign/CLAUDE_INTEGRATION_REVIEW.md)
   scored twelve missions with 54,798 health and armour points restored
   and the final movie skipped. The same review recorded four fresh
   unassisted attempts that stopped before M03. A failed pilot attempt
   alone cannot identify a game defect. The next player check is the
   [M02 scientist sequence](campaign/M02_READINESS.md), return of control
   after the cutscene and exit to M03 on one ordinary player build.
   Record the first divergence in the original mission, input or render
   path before deciding what to change.
2. **The measured scene still misses the frame budget.** All 4,800
   M02 dam samples across ten PSTV runs exceeded 33.33 ms. The
   comparison below corrects the measurement and leaves moving scenes
   and handheld performance open.
3. **Save protection has a narrower gap than the issue count suggests.**
   Normal spelling passed the writer controls. An externally altered
   spelling bypassed protection on the host. Neither that spelling nor
   a late cross-mission notice was reproduced during normal device play.
   Preserve the existing protection and defer the unvalidated draft.

## Who owns each behaviour

| Path | Evidence and consequence |
| --- | --- |
| Original quicksave | In the local EA source, `Code/Commando/combatgmode.cpp` lines 1506–1544 choose A or B and rotate after the call. `Code/Combat/savegame.cpp` lines 99–145 serialize and close the file before return. There is no late completion to process. |
| Manual overwrite | The original `Code/Commando/dlgsavegame.cpp` lines 301–334 do not rotate the quicksave preference. [Dev468](DEV468_MANUAL_QUICKSAVE.md) adds that protection on Vita. This source comparison cannot establish what every retail binary did. |
| Ordering after a timeout | Dev433 (`7b057636`) introduced background quicksave writes. Dev462 (`55ba6c79`) added autosaves to the writer. After dev468, an old completion could undo a newer manual choice. [Dev473](DEV473_SAVE_ORDER.md) corrected that port-specific race. |
| Interrupted replacement | The [file factory](../port/filesystem/renegade_file_factory.cpp) introduced the backup protocol in `e1cf78bf` and `0bd4be0d`. Startup recovery, [menu protection](../port/filesystem/renegade_find_files.cpp) and final replacement use different checks. They must agree on which files belong to one slot. |

From midnight Central through `f9c967ee`, 20 of 46 commits touched the
staged save manager, combat game mode, Save Game or Load Game dialogs,
or the port's file factory, file finder or quicksave slot code. That
includes controls, ranks and diagnostics. Commit counts cannot establish
hours worked or the number of independent bugs.

## Attempts to disprove the save claims

**Existing tests.** All 13 retained writer, sealed-save, manual-save and
cross-process rotation tests passed against the published source. The
run included address, undefined behaviour and thread sanitizers and
two private save samples. The following additional probes used disposable
host data. No player files were changed.

**Would a menu refusal also protect a scheduled write?** In the
[sealed-save fixture](../tools/test_sealed_save.py), write an intact
primary, flip the last byte of a copy to make the companion invalid,
run startup recovery and query `Renegade_Save_Recovery_Blocked`. Then
arm `Renegade_File_Factory_Write_Next_Beside_Play`, change the fixture's
payload marker from 123 to 456, seal, close, finish and poll. Compare
both files byte for byte. Repeat for quicksave A, quicksave B and autosave.

| Companion on a case-sensitive host | Guard result | Real writer result |
| --- | --- | --- |
| None | Clear in 3/3 | Replaced all three primaries as expected |
| `.previous` | Blocked in 3/3 | Kept all three original primaries |
| `.Previous` | Blocked in 3/3 | Replaced all three primaries |

All six companions remained unchanged. Every resulting primary passed
the integrity check. The guard resolves case variants while final
replacement checks a literal suffix. The port itself writes lowercase.
The probe exercises the file boundary directly. It does not establish
an overwrite through the manual dialog or data loss on a device.

**Could the proposed startup fix guarantee that ambiguous files stay
untouched?** With no primary and two companions, `one.sav.previous`
and `ONE.SAV.Previous`, the published startup code promoted the first.
The draft skipped the pair. A subsequent `Get_File` for the missing
primary still promoted the exact-name companion during path resolution.
That disproves the draft's protection beyond startup.

**Can an old world post to the next one?** In the [game mode fixture](../tools/test_quick_save_writer.py),
hold a write across the pause wait, optionally supersede its slot choice
with a manual save to the other slot, restart, release the simulated
writer and poll twice. Test A and B, success and failure, with and
without supersession. All eight next-slot choices were correct. The
substitute message window accepted six old notices, four failures and
two successes. The draft suppressed all six, including failures a player
may need to know about. These tests exercise the staged game mode with
a simulated writer and window. They cannot prove visible HUD output or
a real timeout on hardware.

**Could the ordinary PSTV test have lost the manual save?** Rechecking
both [dev473](DEV473_SAVE_ORDER.md) receipts confirmed the manual B file
was identical after quicksave A, after Quit and in the slot 02 copy used
for cold load. Both writes took about 294 ms. The five-second timeout
was exercised on the host only. Direct cold selection of B remains open.

## Corrections to the hardware record

[Dev477](DEV477_CONTROL_RECOVERY.md) loaded a two-row controls list
installed by the test before launch. The receipt records zero home-screen
control writes. Fallback and movement are supported. Creation of that
list by the game is unproved.

The [runtime](../port/platform/vita/a31_vita_runtime.cpp) records
`frame_us` from `frame_begin` to `frame_end` and stamps `monotonic_us`
at that end. The earlier FPS label used the reciprocal of mean timed
work. That excludes the gap to the next frame and cannot establish
display cadence. The first 480 rows in each verified trace give these
means in milliseconds.

| PSTV M02 run | Timed work, 480 frames | Between frame ends, 479 intervals | Gap before frames 2–480 |
| --- | ---: | ---: | ---: |
| [Dev470](DEV470_SKIN_COLORS.md) default 07 | 40.990 | 41.427 | 0.442 |
| Dev470 character colour 17 | 40.118 | 40.560 | 0.450 |
| [Dev474](DEV474_WEATHER_RENDER.md) default 07 | 41.273 | 41.714 | 0.444 |
| Dev474 camera reuse 27 | 41.254 | 41.687 | 0.441 |
| Dev474 scalar colour 03 | 42.415 | 42.847 | 0.439 |
| [Dev476](DEV476_INDEXED_RENDER.md) default 07 | 41.105 | 41.546 | 0.445 |
| Dev476 sequential batches 47 | 40.684 | 41.122 | 0.444 |
| [Dev479](DEV479_BATCH_COLORS.md) default 07 | 41.898 | 42.333 | 0.438 |
| Dev479 mixed batches 87 | 42.207 | 42.643 | 0.442 |
| [Dev480](DEV480_CAMERA_NORMALS.md) default 07 | 42.219 | 42.647 | 0.432 |

For each row after the first, subtract the previous timestamp and
then the current row's timed work to recover the gap. Compare each trial
with its own control. Dev479 default is the shared reference for dev479
and dev480. Multiple windows in one run do not provide independent
repeats. The dev479 and dev480 right-stick turns came after timing.

The dev480 fallback mean fell from 3.498 to 3.341 ms, while the total
timed mean rose. Different draw counts leave the cause uncertain.
The [renderer](../port/renderer/vita/ww3d_vita_renderer.cpp) already
uses the new camera transforms in both ARM configurations. Dev478
remains the restored binary. Comparing a later player build against
dev478 would mix this change with any subsequent renderer edits.

## Disposition

Set aside the proposed startup, notice and texture selector changes.
No dev481 package was built. No hardware was changed for this review.
The local canonical build's retained dev318 integration log is historical.
The new focused checks and rechecked receipts cannot substitute for a
fresh full integration run or an ordinary campaign playthrough.

Prioritize the first reproducible player-facing failure on the M02 route.
Reopen save work for a demonstrated threat to progress or a blocker on
that route. If recovery work resumes, check the same slot decision through
startup, read, menu and final commit together. Keep the [beta gates](campaign/BETA_READINESS.md)
open.

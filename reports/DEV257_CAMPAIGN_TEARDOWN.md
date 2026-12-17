# Dev257 campaign teardown

## Why missions could leave state behind

The Vita runtime activates the original combat mode and starts the level
with Vita_Begin_Level_Load. Deactivation calls Shutdown and then
Core_Shutdown. The original Load_Level clears CoreShutdownComplete but
the separate Vita entry point did not. The guard starts true, so the
shutdown method returned before performing any work. The runtime then
cleared its fallback flags on the assumption the mode had handled it.

Dev257 clears the same flag on entry to the split loader. Core_Shutdown
still sets it before releasing resources. Both full and aborted loads
therefore have one teardown even if the mode is deactivated again. The
existing restart path still calls Core_Shutdown before Load_Level.
No second owner or unconditional extra radar release was added.

This matters for every mission. CombatManager::Unload_Level calls
GameObjManager::Shutdown and ObjectiveManager::Reset. The original core
also releases level assets and shuts down radar. No result here proves
a particular cause for the dev197 freeze or a completed campaign.

## Isolated evidence

The host harness compiled the staged entry, abort and shutdown methods
with instrumented subsystem calls. It requested shutdown repeatedly,
including before any load, with 12 aborted and 12 non-aborted cycles.
Dev256 performed the expected sequence in 0/24 cycles. Dev257 performed
it in 24/24. This exercises control flow only.

A second comparison used the original host radar manager and combat
mode. A first attempt without a physics scene stopped in level.cpp.
The repeat counted calls to LevelManager::Release_Level and
CombatManager::Unload_Level in place of running a world. The same
test object called Vita_Begin_Level_Load, added a marker, aborted
and called Core_Shutdown twice on each cycle. Only the combat mode
object changed between the paired runs.

| Aborted load | Dev256 retained markers | Dev257 retained markers | Dev257 cumulative unload calls |
| --- | --- | --- | --- |
| 1 | 1 | 0 | 1 |
| 2 | 2 | 0 | 2 |
| 3 | 3 | 0 | 3 |

The original radar code and marker storage were used in both runs.
No retail level, player save or device was involved. See
`build/dev257-ci/` for ownership.py, real.cpp, before.log, after.log,
radar-before.log, radar-after.log and the command record.

## Native evidence

In the linked dev257 ELF, Vita_Begin_Level_Load writes zero at
0x811d4c94 to CoreShutdownComplete at 0x818424cc. Shutdown reads
that byte at 0x811d3f76. The dev256 split loader had no reference to
the flag. Compare the two ARM objects and linked disassemblies under
`build/dev257-ci/`. Addresses apply only to the recorded binaries.

The 74 ASan/UBSan probes with leak detection, 1,690 Python contracts
and 583 canonical tests passed. All 697 ARM steps completed. The build
mapped 685 inputs including 635 original units with zero unmapped staged
inputs. The 18 manifest entries and 16 diagnostic files verified. The
installed Vita3K SELF matched the VPK. No launch or physical deployment.
The integrated host log is retained from dev211.

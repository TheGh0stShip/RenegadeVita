# Dev302 campaign transition evidence

Dev302 adds a host-only original-engine campaign transition diagnostic. It does
not replace campaign progression or add a Vita gameplay shortcut.

## Result

- All ten adjacent retail campaign handoffs from M01 to M11 passed.
- Each first generation runs 600 frames, then advances through the authored
  `CampaignManager` Score, Movie and Level directives.
- Original `GameInitMgrClass::End_Game` stores the carried inventory and owns
  session/player shutdown.
- Campaign state is serialized through the Vita-sized 64-byte transfer buffer.
  The observed state is 20 bytes for every transition.
- The second generation constructs the next mission archive factory before
  load, restores the campaign state, creates the original player and runs 600
  frames.
- A 137-health, 119-shield and 73-round auto-rifle sentinel proves natural
  `cGod` inventory transfer alongside the original pistol.
- M07 to M08 instead requires the retail `M08_Havoc_DLS` captivity behavior.
  Original script source clears weapons and sets shield to zero after the
  transferred health is restored.
- Both generations finish with zero registered spawners.
- AddressSanitizer reported no fault in the accepted matrix.

Accepted logs and hashes are retained under
`build/dev302-ci/matrix-final/` and
`build/dev302-ci/accepted-evidence.sha256`.

## Focused regression

Sixty-eight campaign, save, completion, frontend, load-failure, control and
flight-bundle tests passed in `build/dev302-ci/focused-tests-no-lsan.log`.
LeakSanitizer's final leak phase is disabled only for this retained focused run
because the traced command wrapper rejects LSAN under ptrace. AddressSanitizer
remains active. The canonical project gate remains separately required.

## Canonical package

- 555 primary tests passed with 31 supplemental checks.
- All 697 ARM build steps passed for Cortex-A9 hard-float Thumb code.
- VPK SHA-256 `3deab68099970433c0b23b524a82f18e861a65f7d31e8308c2ff2cf1cceff5fc`.
- ELF SHA-256 `a7cc27fda9cefc1b8ed60dbb2163830c8f102fbb7be8c85da936fd4217463a5c`.
- Map SHA-256 `319e4aa8fab5346f071e661be18560cc3e12bce723e099f10380ed953ae882cc`.
- Installed Vita3K SELF SHA-256
  `c88f8831dde56143e2e64b3c68a094eb06541c99c74734cf01f245479c342141`.
- Vita3K installed and hash-verified the title-scoped package without launch.

The canonical run used the retained dev211 integrated-host log as required by
the content-play hold. The fresh dev302 handoff matrix is separate evidence.

## Evidence boundary

This is host evidence. It does not claim physical Vita acceptance, visual
parity, performance acceptance or complete campaign playthrough acceptance.
The 600-frame generations do not prove full mission scripting, delayed events
or complete mission play. The host adapter's explicit scene unload is also not
the Vita runtime's full teardown path. Original campaign serialization contains
two fixed-width integer fields in the observed 20-byte chunk, but host LP64
execution is not Vita ILP32 ABI proof.
The latest physical baseline remains dev285 until a separately authorized
device deployment returns matching artifacts and telemetry.

# Dev282 physical Vita startup and Quit | 2026-12-17

The tester approved dev282 deployment and had no time to play.
The paired Vita was idle before installation. Backups of the installed
dev269 executable, autosave and both quicksaves matched device SHA-256
values before replacement. VDB replaced only the title executable using
both expected hashes. The installed SELF matched the verified dev282 VPK
before launch and after exit. The save list and all three hashes were
unchanged after the run.

- VPK SHA-256 `71fd20954ddcaf2981e7baa246af1279b80965453213b99702a5da4c6e18e262`
- SELF SHA-256 `9fd6ed0846b85ed4c8ecfdd3f9de6b6a2d9516471faf51f6e5aa5a044c1c391b`
- Final runtime log SHA-256 `0292030da32dcde15d1de02421aefbce6060c5f18117530fc0137a6a69f04b51`

The early process-status check was negative. The title subsequently
appeared in the live target list and its own runtime log advanced.

| Physical startup metric | Dev269 | Dev282 |
| --- | ---: | ---: |
| EA_WW wall time in ms | 15,339 | 15,353 |
| EA_WW uploaded / dropped | 230 / 0 | 230 / 0 |
| R_INTRO wall time in ms | 31,645 | 31,638 |
| R_INTRO uploaded / dropped | 474 / 1 | 474 / 1 |
| Movie audio waits | 0 | 0 |
| Display refreshes for 480 menu presents | 729 | 722 |

Menu sample uses the first active main menu, renderer frames 1440 to
1920 via display counter subtraction. Dev282 swap time totaled 79,718
microseconds with a 269 microsecond peak. This short sample cannot
establish a speedup. WWAudio reported one silent block at frame zero.
There is no listening assessment. Logo texture and mesh submission
were logged. The bridge did not advertise screen capture. Visibility
is unverified.

A bounded Circle tap at the main menu opened dialog 129. After verifying
its controls, a bounded Cross tap confirmed Quit. The runtime reported
exit code 0, completed teardown and a clean lifecycle end. The live
target list then contained no Renegade process. No campaign was loaded.
Dev269 remains the last gameplay sample. M01 escort behavior, a fresh
M02 recall, M08 patrols, audio continuity and gameplay frame timing
remain unverified on dev282.

Private evidence and backups are under `build/device-evidence/` and
`build/device-backups/` in `dev282-20261217-115542/`. The baseline
comparison uses `dev269-20261217-075717/M02-entry.log`.

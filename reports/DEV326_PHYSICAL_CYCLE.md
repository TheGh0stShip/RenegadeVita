# Dev326 physical campaign navigation · 2026-12-18

On the paired PS Vita, all 16 destinations reached a rendered frame and
original player control in one process. This covers 13 standalone replay
entries and three existing saves. It does not establish uninterrupted
progression, objective completion, visual parity or stable frame pacing.

The installed SFO identified dev326 (03.55). The executable matched
`eb38741261b0855662866025d419288005b29722b05ab5f03fbf26a3d98466e5`.
After an initial menu session left the request pending, a fresh launch loaded
QuickSave B. The next 15 transitions used the original navigation handoff.
M13 required a second Start after control returned at frame 3343. The other
destinations reported control at frame zero.

| Destination in test order | Load to first frame (ms) | Objectives at control |
|---|---:|---:|
| M02 QuickSave B | 34025 | 22 |
| M03 | 27275 | 0 |
| M02 QuickSave A | 35164 | 18 |
| M02 Autosave | 34668 | 3 |
| M04 | 27495 | 0 |
| M05 | 25543 | 0 |
| M06 | 22014 | 3 |
| M07 | 27633 | 1 |
| M08 | 33279 | 3 |
| M09 | 24341 | 1 |
| M10 | 33879 | 2 |
| M11 | 22266 | 0 |
| M13 | 19694 | 0 |
| M01 | 37672 | 0 |
| M02 | 37156 | 3 |
| Tutorial | 19050 | 6 |

Median load time was 27,564 ms. All 15 completed handoffs reported successful
teardown, no render error and no failed audio writes. The test stopped the
tutorial via VDB. All three save hashes matched the pretest backups afterward.
Temporary navigator and local input files were removed after input release.

The audio starvation counter increased after initialization on M03, QuickSave A,
M11, M13 and M02 replay. It rose twice on M13 and once in each other case.
The largest observed frame was 1,329,062 µs in window 33 with 1,310,513 µs
attributed to input. This run used diagnostic input and log transfers.
Reproduce without those before attributing it to ordinary play. Profiler
windows can span session boundaries. A 1,200,885 µs frame at index 110 in
window 0 followed the initial 110-frame session. The next M03 window had
a 148,523 µs worst frame with 90,644 µs attributed to sound creation.

Physical receipts are in `build/device-evidence/dev326-142945/cycle/`.
The final log SHA-256 is
`7fd3622d20879d76314dd5888ca175a5c913613c53f603cb28eea27d1152e4dd`.
Two post-stop reads matched. During the menu session the bridge reported
the title absent while the log advanced. Check log movement independently.

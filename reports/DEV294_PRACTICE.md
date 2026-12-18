# Dev294 Practice round transition

The original end-of-round results writer failed twice on the host. Player
and team rows supplied narrow dashes to a UTF-16 formatter. Once corrected,
player rows dereferenced an absent Westwood Online mode while deciding
whether to show rank. Rows now use the same optional rank rule as the heading.

The first diagnostic also used an invalid downcast and omitted the split
loader and Practice map-cycle slot zero. With an empty rotation, the next
load reached spawn validation with a freed definition. Matching Vita startup
removed this failure for Skirmish00. Missing-map recovery remains unverified.

Run the ASan interactive host from a fresh candidate directory with separate
user, cache and mods subdirectories so results logs stay local. Pass the
Steam root, those three absolute paths, then Skirmish00.mix and the mode.

- PRACTICE_ROUND uses one-second time and intermission limits after team
  selection. Both 600-frame cycles restarted at frame 127, retained one
  player and a soldier, and ended with 14 MSK_Soldier scripts, 70 audio
  starts, 599 nonzero mix buffers and zero decode failures per cycle.
  ASan and LeakSanitizer exited zero outside the traced sandbox.
  Evidence is in build/dev294-ci/leak-native/evidence/host.log.
- PRACTICE_SOAK repeated 7,200 frames with leak detection enabled. All 12
  continuity samples passed in build/dev294-ci/soak-final/evidence/host.log.

The build reused the dev211 integrated log. Of 555 primary checks, 554
passed and one required TTFS_ENGINE_PROBE. All 16 TTFS checks then passed
with the current host binary and sanitizers. The two new scoreboard checks,
26 supplemental tests and individual cinematic save and raw animation tests
passed after staging. All 697 ARM steps succeeded.
Vita3K verified the installed SELF without launch.

All twelve campaign reloads completed gameplay. M03 alone failed leak
detection with 85,216 bytes retained via PathMgrClass::Load. City restarted
but failed the harness's unconditional MSK_Soldier expectation. The retail
City archive lacks Skirmish00's MSK_Controller. Both results remain open.

These accelerated local runs do not establish visual correctness, physical
Vita acceptance, multi-map rotation or interoperability with TT servers.

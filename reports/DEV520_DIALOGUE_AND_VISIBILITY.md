# Repeat conversations and visibility in crowded scenes

**Internal alpha work · December 31, 2026**

## Campaign

In [M05, M07 and M08](campaign/M05_READINESS.md#repeat-conversations-in-m05-m07-and-m08), speakers now receive the end of their own conversation. A civilian or prisoner can answer again after a line finishes or gets interrupted. Second requests started a line in 15 of 15 paired host tests, up from zero. M08 also plays the ten later prisoner replies. The tests use the original conversation manager. Ordinary play on a console remains to be checked.

## Conversation ownership

The [fourth M10 conversation zone](campaign/M10_READINESS.md#m10-conversation-cleanup--december-31-2026) uses a name present in both the global catalog and the level. The game already chose the level line. It also kept the unused global definition alive. The corrected lookup retains only the definition it returns.

At 16, 33 and 50 ms steps, each assisted M10 run formerly leaked 1,214 bytes across five allocations. All three finished cleanly with the fix under AddressSanitizer, LeakSanitizer and UndefinedBehaviorSanitizer. A focused ownership test failed with the old code and passed with the fix.

A separate host comparison exercised the global catalog of 3,606 entries on all 12 maps and 1,141 level entries. It looked up each definition by name and by ID, then tried two missing keys per map. All 88,850 results matched the previous selection, including both lookups by name for `M10CON004`. Every reference count returned to its starting value. The lookup examined 164,643,186 list entries, down from 172,870,106 across this exhaustive check.

## Visibility

The dynamic grid can use the box copies it already keeps in crowded cells. It visits them in the same order as the linked list and skips removed entries. A visibility ID can refresh on access, so the engine still checks the visibility table before testing the camera. At a leaf, the near corner alone can prove a box is outside. Tree nodes still need both corners to decide whether to descend.

I compared the previous and new collectors on the same objects and cameras. Each M03–M11 save ran for 360 frames at a 33 ms step, once standing still and once with forward input on frames 163 through 238. Every fourth frame, the host alternated which collector ran first and measured thread CPU time over 32 calls each. The table shows microseconds per call.

| Camera sample | Before, median / p95 / p99 / worst | After, median / p95 / p99 / worst |
| --- | --- | --- |
| All 1,620 | 2.420 / 8.145 / 9.268 / 11.702 | 1.484 / 4.543 / 5.419 / 8.573 |
| M03 | 4.502 / 5.570 / 9.838 / 10.142 | 2.873 / 3.538 / 7.458 / 7.496 |
| M11 | 8.029 / 9.559 / 11.690 / 11.702 | 4.479 / 5.595 / 7.769 / 8.573 |

The median reduction within a pair was 35.0% for this query. The absolute savings are small. These timings cover one part of one frame on the host.

The collectors returned the same 66,696 objects in the same order. Repeating 1,606 queries with the visibility table removed raised the total to 272,040 matching results. Another 674,744 axis-aligned and oriented box queries matched in order. Those queries had mixed timings. For example, M11 walking costs per frame went from 74.05 to 73.00 µs at the median and from 118.38 to 127.27 µs at p95. The change adds no grid allocation. The largest observed box array footprint was 51,808 bytes in M08.

## Checks

- All 455 host modules (2,430 cases) passed without cached results. The 33 visibility tests included 209,260 frustum cases, 789,774 grid bounds and a recording visibility table that checks lookup order as well as the objects returned.
- The conversation suite passed 61 focused checks. All 84 sanitizer probes passed, including the original audio provider.
- Nine M03–M11 saves reloaded in fresh host processes with the original audio provider and 24 MiB of read-ahead. Each ran for 600 frames before saving and another 600 after loading.
- Staging replayed 937 patches. The isolated ARM link included the two campaign files, conversation manager, mesh, grid and physics grid. The 22 reference artifacts retained their hashes.

The hardware comparison needs the same M03 and M11 saves and input on both builds. Frame timings alone cannot establish whether every object looks correct.

# Dev533 · Archive recovery and the M03 valley

December 31, 2026 · Internal development candidate

## Opening an archive member

A file from a MIX archive can become unavailable between the initial
size check and opening the member. The original POSIX path positioned
the stream before checking that it opened. In a host test the rooted
file factory called `fseek` with a null stream and crashed. The trace
ran through `RawFileClass::Open`, the buffered and rooted seek paths
and `RawFileClass::Raw_Seek`.

The [staging patch](../port/patches/wwlib-a35-biased-open.patch)
positions a member only when the handle is valid. On failure the
existing error path returns false. The original file object remains
available for a retry.

The [regression](../tools/renegade_file_factory_staging_test.cpp)
temporarily moves a synthetic archive after selecting a 19-byte member
at offset 29. It checks that the failed open leaves the member closed,
restores the archive, opens the same object at logical offset zero and
reads exactly the original 19 bytes into a 20-byte buffer. Optimized
and sanitized runs passed. The failure was reproduced on the host.
We have no evidence of a storage interruption on the handheld.

## M03 route

[Dev532](DEV532_M03_OPEN_ROAD.md) avoided the cave but doubled back
for supplies at the valley bend and in the last tunnel. The three
waypoints before the village now keep Havoc on course and take a
running jump across the shallow end of the pool. The final approach
to the submarine pen also stays on course.

A host observer sampled the original Tiberium check between the beach
exit and the village. With the same variable frame steps, contact
fell from 2.40 to 0.95 seconds. At 33 ms it fell from 2.44 to 0.86
seconds on the first crossing. This comparison used the new valley
waypoints before the independent change to the final tunnel. The
jump still touches Tiberium.

All four complete host rehearsals used Easy and the unassisted
pilot with three search locations per update.

| Frame step | Attempt that won | Last tunnel |
| --- | ---: | ---: |
| Variable 17–35 ms | 1 | 20.5 s |
| 16 ms | 2 | 20.4 s |
| 33 ms | 2 | 20.5 s |
| 50 ms | 2 | 20.5 s |

The handheld recordings of M03, M04 and the start of M05 came from
dev532. They do not verify the new route or the archive fix.

## Build checks

All 104 focused tests and 84 ASan/UBSan probes passed. The canonical
build used the retained dev318 host log and ran the current build
checks. The 609-test group had one skip. Staging applied 944 patches,
and all 27 recorded inputs still matched after packaging.

All 20 identity checks passed. The nine files installed in Vita3K
matched the package byte for byte. The emulator was not launched.
The development VPK contains private fonts and stays local.

| Artifact | SHA-256 |
| --- | --- |
| ELF | `28306613a171b08529087622285548e20813111ed6dfcefe742a215a749ec8b2` |
| eboot.bin | `1bd79a0de7be9b659028c6fbeacf078cf886ce4d33236c3e7c13d9ec83d1911f` |
| VPK | `701c65b44348b88a6eee922a83633ea5c245e1ba1d5c3e3cf8a7dd5eff4d8109` |

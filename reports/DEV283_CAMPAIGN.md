# Dev283 | M10 dialogue, spatial audio and lighting

M10 troop drop script m10_x3i_gdi_troopdrop1.txt binds M10_SoldierPoke
on lines 104, 121 and 138. The old pointer test never retried a duplicate.
Use one half-open draw from the remaining M10CON065–070 lines, resetting
after all six. Derive state from save slots 1–6. The previous unsaved count
no longer participates. Adjacent cycles may share an end and start line.

M10_Mammoth_Attack keeps a valid current target and selects a live
alternative in bounded time. With no live targets it checks again on the
existing five-second timer. No retail binding for this controller was found.
Treat this as defensive coverage. Tests exercised 1,664 interactions and
3,072 tank cases with staged callbacks and controlled command responses.

Changing a sound radius now refreshes position-derived stereo balance.
An explicit pan still wins until another position arrives. Test the two
orders under mixer contention and handle reset. A nonfinite squared length
now selects the normal or reflection fallback. NaN color channels clamp to
zero. The original source failed the new dialogue, pan and normal probes.
The corrected material comparison covered 192,000 cases.

The Steam flow check followed 36 entries with no failures. Across M13 and
M01–M11 the archive audit found no additional Vita-only misses, but 469
name/category pairs were unresolved in both lookup models. M08 has a
45.10 MiB mission archive and 209 TGA entries. Archive sizes do not measure
working memory. Logs, estimates and the initial controls guide test failure
are retained under build/dev283-ci. The controls guide now explicitly
identifies the WWUI mouse cursor and rear touch pad.

Physical comparison remains open for lighting, positioning, hitches and gameplay.

## Package validation

71 focused checks and 583 canonical checks passed with the retained dev258 archive probe. All 697 ARM steps passed. Vita3K installed the hash-matched SELF without launch.
The integrated host gameplay log was retained from dev211. The package manifest verified all 18 entries and the diagnostic archive matched 16 candidate files.

- VPK SHA-256 a208f2b275edf87461c0d182dc822eb471925381454410493562c923aa14166b
- SELF SHA-256 ce0aeac09944a789054634f6776d64b7919bbb717b4399681c142d93a49ac173

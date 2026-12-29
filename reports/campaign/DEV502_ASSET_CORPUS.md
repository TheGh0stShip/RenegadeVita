# Dev502 campaign asset registry comparison

**December 29, 2026 · Original host asset manager · [Source and build results](../DEV502_SCENE_LOADING.md)**

The complete rescan covered the tutorial and all twelve campaign maps. The two particle definitions and one transport animation now register in every level. No lookup went from present to missing. Fourteen distinct names still failed in at least one level.

## Scope and method

For each map, enumerate every W3D member in the map MIX and the three shared archives in game order, `Always2.dat`, `always.dbs` and `always.dat`. The shared archives supplied 21, 0 and 3,069 W3D members respectively. The [archive reader](../../tools/audit_campaign_asset_closure.py) parsed all selected W3D files without a reported parse error. Derive the requested names from the data before asking the engine to load anything.

1. Collect the first spelling of each case-insensitive filename and the union of all typed declarations, including those inside shadowed files. Sort each list by its lowercased keys.
2. Write a Latin-1 request list with one LF-terminated line per entry. Start with `F` and each filename, followed by the sorted union of `R` render names, `H` hierarchies and `A` animations. Separate the letter and name with one space.
3. Give this file to [the host probe](../../tools/host_a30_definitions/asset_corpus_probe.h) via `A31_HOST_ASSET_CORPUS` in a fresh process with empty writable directories. Load the original map with the same retail data on both builds. The probe checks the render registry and disables on-demand loading during each hierarchy and animation lookup. Compare the reported request counts and the complete per-map missing sets, including the type.

| Map | Files requested | Registry checks | Dev501 misses | Dev502 misses | Request SHA-256 prefix |
| --- | ---: | ---: | ---: | ---: | --- |
| M13 | 3,145 | 21,641 | 15 | 12 | `7d6c03503604` |
| M00_Tutorial | 3,114 | 21,716 | 15 | 12 | `a4711ef0d3d6` |
| M01 | 3,186 | 22,789 | 16 | 13 | `6eee884f5d4e` |
| M02 | 3,153 | 23,872 | 15 | 12 | `7e5b324be217` |
| M03 | 3,212 | 22,644 | 14 | 11 | `dcf9cffdb518` |
| M04 | 3,151 | 23,346 | 15 | 12 | `f408277f1458` |
| M05 | 3,124 | 22,946 | 15 | 12 | `26f048ac675f` |
| M06 | 3,298 | 22,441 | 15 | 12 | `40aeca80993d` |
| M07 | 3,091 | 22,750 | 15 | 12 | `bfbc3a40178d` |
| M08 | 3,124 | 22,423 | 15 | 12 | `0121090e7001` |
| M09 | 3,114 | 21,875 | 15 | 12 | `95d22d18ee4c` |
| M10 | 3,107 | 22,368 | 15 | 12 | `ef45e449bbbf` |
| M11 | 3,124 | 22,949 | 15 | 12 | `a7e45bab62d1` |
| **Total per build** | **40,943** | **293,760** | **195** | **156** | |

Counts repeat shared requests on each map. A file request alone says nothing about successful parsing by the game. The registry test checks the names available after the whole load. It cannot establish visual fidelity or prove any scene uses a given asset.

## What remains

- Six animation lookups still fail in at least one map. They are `V_COMMANCHE.VA_COM_LOITER`, `V_COMMANCHE.X_A_COM105-310`, `V_GDI_CHINOOK.VF_GDI_CHINOOK`, `V_GDI_CHINOOKE3.X_CH_SUPPLYDROP`, `V_NOD C-130.X3_C130_A` and `V_NOD_TANK.VA_NLT_LOITER`. The two M08 troop-drop texts pair `VF_GDI_CHINOOK` with the GDI transport. The current audit found no active M08 trigger for those texts. Keep it separate from the transport clip restored in dev502.
- Eight declarations occur in four lower-priority `always.dat` files. The replacements in `Always2.dat` omit the `PCT_ZONE` hierarchy, `PCT_ZONE.PCT_ZONE`, `V_GDI_MEDTNK.V_TRACK_L`, `V_NOD_BUGGY.V_SUSP2` and four `V_NOD_HRVSTR.TAILLIGHT` names (base, .010, .012, .013). Loading both versions could change the model or collision shape. Preserve the original archive order.
- The [M06 fall-fire](M06_READINESS.md) motion tracks requested by scripts have no equivalent declarations in the scanned files. They fall outside this count. Script and cinematic references, missing sounds, attachment behavior and the separate shared-list rejection still need their own checks.

| Host executable | SHA-256 |
| --- | --- |
| Dev501 | `400de387710e6f438c95fa23952ae8835180059de9f604ab69f155dcf668e20d` |
| Dev502 | `d93d910d6e394ee8f3c09bda065457e5f271af25baf5b1d1f4217d8401c18020` |

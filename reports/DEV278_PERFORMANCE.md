# Dev278 | Campaign frame drops and archive position queries

## Measured Vita windows

The [dev269 run](DEV269_PHYSICAL_CAMPAIGN.md) recorded 494 frames above
100 ms. The following disjoint 120-interval windows use consecutive frame
end timestamps, excluding the EVA pause. Frame numbers are the destination
rows. The medians describe separate scopes. Rendering includes the ending
audio update. Draw and upload deltas span the first through last row.

| Save or route | Frames | FPS | Median simulation / render ms | Worst interval ms | Draws / texture uploads |
| --- | --- | ---: | ---: | ---: | ---: |
| M01 A | 12962–13081 | 14.75 | 30.10 / 29.24 | 229.60 | 10064 / 21 |
| M01 A | 11762–11881 | 16.17 | 25.98 / 31.77 | 127.88 | 19708 / 13 |
| M02 transition | 962–1081 | 15.54 | 21.59 / 31.51 | 197.16 | 18417 / 19 |
| M02 transition | 5042–5161 | 16.54 | 21.32 / 34.84 | 123.86 | 21976 / 10 |
| M02 reload B | 9722–9841 | 18.96 | 19.63 / 29.49 | 122.82 | 12384 / 5 |

The M02 transition window at 5042 had 117 frames over 50 ms. Rendering
exceeded simulation on 109 of them. This remains a sustained bottleneck.
Separately, the M02 reload window at 5282 included a 454.525 ms interval
with C4 and render object creation in the sampled scopes. File queries
can contribute to initial asset creation. No trace proves how much of
that interval they consumed.

## Implemented change

Read-only rooted MIX members in RVIO1 archive reuse mode can answer Tell
from the last logical position. Advances use actual delivered bytes, even
across a partial refill. Preserve the original Seek path for native reads,
repositioning and bias limits. Discard tracking on native handle exposure,
rebias, name change, close, error or write. No payload cache was added.
Saves, writable namespaces and mode zero retain the original path.

Two 33 ms M01 intro cycles per variant used the instrumented retained
dev258 sanitizer harness with rebuilt original buffered and raw files,
factory, WWAudio, provider, decoder and entry point. Both passed and
matched all 114 stream names, sizes and open outcomes. Raw zero-offset
relative seeks fell from 47,395 to 18,172. Other raw seeks were 2,734
and 2,723. Refill counts were 8,328 and 8,318. Only four backward seeks
per replay fit an active buffer, so retain the existing rewind behavior.

A fixed host archive member held 2,048 chunks of 16 payload bytes. The
original ChunkLoadClass read each payload and checked the ID, data and
final position. Pinned ABBA runs discarded 50 warmups and retained 1,000
traversals per variant. Host milliseconds follow.

| Version | Median | p95 | p99 | Worst |
| --- | ---: | ---: | ---: | ---: |
| Dev277 | 0.8954 | 0.9370 | 0.9734 | 1.7548 |
| Dev278 | 0.0507 | 0.0619 | 0.0742 | 0.1248 |

Twenty-two focused tests passed including 12,000 randomized operations
per fixture execution across both modes. Thirteen asset audit tests passed.
Private evidence in `build/dev278-ci/` includes `fps.log`, `perf/bench.log`,
`before/run.log`, `mix/run.log`, `io-final.log` and `assets-tests.log`.

## Retail comparison

A fresh Steam audit covered 7,677 bindings in 15 scopes. The
[script inventory](campaign/SCRIPT_BINDING_CLOSURE.md) still has 21
unresolved authored bindings and two source attachments. Across the
tutorial and 12 missions, private metadata scans found 5,765 serialized
objects and 642 spawners. They identified 241 structural findings and
218 event contexts whose event type could not be resolved statically.
The event scan extended the three default maps in memory with M02–M11
using each original mission owner including lowercase mission08.cpp.
These counts include repeated contexts. They do not count proven bugs.

- M01 zone 119825 binds M01_ConDropZone_JDG. Its player entry requests
  X01_ConYardDrop.txt. No provider was found in the Steam mount set.
  The separate HON evacuation control exists with three unresolved names.
- M04's mess hall death handler conditionally triggers spawner 100875 and
  attaches M04_ForeDeck_Reinforcement_03_JDG. M09's entrance handler
  requests M09_Nod_Damage_Mod_1 for 2000236. Both exact strings exist
  in Steam Scripts.dll. String presence establishes neither registration
  nor runtime behavior. Substituting similarly named scripts could change
  reinforcement AI or damage.
- Dev269 mounted 27 top-level MIX archives. The older asset audit only
  included tutorial and current mission archives. Correcting the model
  resolved lv8_hbag.dds from M08.mix for M01, M04 and M09. The
  [updated audit](campaign/ASSET_CLOSURE.md) still lists 469 distinct
  name/category pairs unresolved in both models. None of these results
  establishes correct waterfall blending or any other rendered pixels.

Keep the change for matched physical comparison. Repeat the same saves,
camera and input, measure frame tails, memory minima and audible continuity,
and compare NPC actions, animation, vehicles, destruction, effects and
objective transitions against retail. No new Vita FPS, memory high-water
or visual evidence. No changes were made to the installed dev269 executable.

The canonical build completed all 697 ARM steps and 583 checks. It retained
the dev211 integrated host log. All 18 manifest and 16 diagnostic entries
verified. Vita3K installed the matching package without launch.

- VPK SHA-256 `9ae78bfa8a2e54e2fa18ed65896925bc8a3eee2199d5a53058de9fb4056a2ae7`
- SELF SHA-256 `ab762f646f33e7aac084cbcf52c49d0374c529f581b66b83b1ed2bc06c323c18`

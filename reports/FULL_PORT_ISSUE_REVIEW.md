# Full-port issue review

January 2, 2027 UTC · [GitHub issues](https://github.com/TheGh0stShip/RenegadeVita/issues) · [Beta criteria](campaign/BETA_READINESS.md)

We closed the eight project-created tracking issues (#5–#12) to keep the
issue list useful for individual bug reports. GitHub’s “not planned” label
applies to maintaining a second copy of these checklists. The
[gap register](FULL_PORT_GAP_REGISTER.md) still tracks every outstanding
record. Closing the issues changes no test result or beta requirement.

Use the table to find the original report, discussion and gameplay clips.
For each new finding, record the affected map, build and device, the
expected behavior, what happened and the evidence needed to verify a fix.

## Inventory from December 31, 2026

All eight inventories remain incomplete. Their inputs come from different
dates and builds.

| Issue | Primary records | Including supplements | Unknown status |
| --- | ---: | ---: | ---: |
| [#5](https://github.com/TheGh0stShip/RenegadeVita/issues/5) · [Port guards](PORT_GUARD_SWEEP.md) | 3,527 | 3,527 | 3,429 |
| [#6](https://github.com/TheGh0stShip/RenegadeVita/issues/6) · [Renderer](RENDERER_FEATURE_SWEEP.md) | 3,167 | 3,239 | 3,035 |
| [#7](https://github.com/TheGh0stShip/RenegadeVita/issues/7) · [Linking](LINK_REGISTRATION_SWEEP.md) | 4,682 | 6,685 | 6,685 |
| [#8](https://github.com/TheGh0stShip/RenegadeVita/issues/8) · [Retail data](RETAIL_DATA_SWEEP.md) | 1,533 | 25,594 | 25,594 |
| [#9](https://github.com/TheGh0stShip/RenegadeVita/issues/9) · [Mission scripts](SCRIPT_LAYER_SWEEP.md) | 247 | 10,023 | 10,006 |
| [#10](https://github.com/TheGh0stShip/RenegadeVita/issues/10) · [Game systems](RUNTIME_SYSTEMS_SWEEP.md) | 162 | 162 | 162 |
| [#11](https://github.com/TheGh0stShip/RenegadeVita/issues/11) · [Performance](PERFORMANCE_MEMORY_SWEEP.md) | 80 | 80 | 80 |
| [#12](https://github.com/TheGh0stShip/RenegadeVita/issues/12) · [External comparisons](EXTERNAL_REFERENCE_SWEEP.md) | 3,782 | 3,782 | 3,782 |

Several records can describe the same feature. Across 42 inputs, the
register contains 53,092 records, including 52,773 with unknown status.
The [JSON register](generated/sweeps/gaps.json) retains each inventory
path and the work needed for acceptance.

## What still needs checking

[Dev540](DEV540_TEXTURES_AUDIO_AND_WEATHER.md) adds two handheld comparisons for #6 and #11 and a host evacuation check for #9. The tested openings used less texture memory. The M09 handheld route stopped before evacuation. The open inventory counts below are unchanged.

**#5 · Port guards**

The guard inventory still has 51 stub or no-op records and seven disabled paths. Trace their callers against the selected build and the retail data before treating any as unused.

**#6 · Renderer**

Dev539 corrected the two-layer texture binding cases on the host. The register still lists 90 missing renderer entries and 70 more in the layout supplement. Check which ones appear in active content and compare the resulting draws on hardware.

**#7 · Linking**

The dev539 ARM link passed the campaign script check for 1,637 factories. That covers one target. Match the remaining factory IDs to serialized content and separate runtime owners from editor code.

**#8 · Retail data**

The 27 top-level inventory rows do not establish that every referenced asset loads or plays. Resolve the remaining references through the original loaders, then verify the corresponding scenes on each device.

**#9 · Mission scripts**

The refreshed dependency search finds 76 possible call names across 47 of 202 commands. These are name matches. Trace the real dispatches and close the M09 evacuation, M10 guidance and M11 ending checks on hardware.

**#10 · Game systems**

The inventory starts with 112 dialog declarations. [Dev552](DEV552_LAN_GAMEPLAY.md)
checked LAN results on Vita and PS TV. [Dev553](DEV553_LAN_BOTS.md) checked
the host selector on Vita and a 26-player result screen on both devices.
Check the remaining live menu, load, restart and exit paths, including
dynamically selected dialogs.

**#11 · Performance**

The Vita counter showed sustained drops of at least 8.3 FPS in the M02 power
plant and 9.1 FPS near the M04 first mate. [Dev548](DEV548_MESH_BOUNDS.md)
missed 30 FPS on the PS TV lift route with mesh grouping both on and off.
The [24-bot PS TV host](DEV553_LAN_BOTS.md) also missed the frame budget
with captures enabled. Repeat fixed routes with matching settings, resource
peaks and frame times before accepting an optimization.

**#12 · External comparisons**

The pinned tree comparison identifies files to review. Establish a specific behavior difference, check the original owner and verify provenance before applying a change.

See [the menu and cliff checks](DEV538_MENU_AND_CLIFF.md) and
[the texture, mission and frame-rate results](DEV539_RENDERING_AND_ESCORTS.md)
for the experiments behind this review.

## Reproducing the register

The script-command dependency list referred to an older guard inventory.
Rebuilding the join kept all 202 commands and 76 possible call names.
Reconciling the guard and compiler snapshots then changed the register
from 53,166 records to 53,092. That difference does not represent fixes.

From the repository root, run the following commands.

```bash
s=reports/generated/sweeps
python3 tools/audit_script_command_port_dependencies.py --commands "$s/script_command_bodies.json" --guards "$s/port_guards.json" --output "$s/script_command_port_dependencies.json"
python3 -m tools.consolidate_sweep_gaps
python3 -m unittest tools.test_consolidate_sweep_gaps
```

The regression rebuilds the two outputs in memory and compares them with
the checked-in files. It failed on the old parent hash. The refreshed
inventories passed all 101 sweep and dependency tests with the pinned
C++ parser installed.

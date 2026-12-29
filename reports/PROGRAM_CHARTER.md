# Renegade Vita program charter

## Evidence-led objective

Deliver a complete native PlayStation Vita port of Renegade, retaining authentic
EA/Westwood engine and gameplay ownership and using legally user-supplied,
unchanged retail data. The durable end-state is the complete game, not M00,
a demo, or only a representative campaign slice. Full campaign coverage,
original gameplay/presentation systems, lifecycle stability, performance, and
original networking capability through supported provider boundaries remain
tracked toward that end-state. This is not a new game, PSP application, viewer,
or asset-conversion runtime.

The user's 2026-09-08 clarification makes the M00-only community demo an interim
showcase of the Renegade Vita project's work. Its release gates do not replace
the full-port roadmap. Demo-only launch restrictions and completion credits
belong to a separate build profile, not permanent restrictions on the engine.
The existing representative-campaign milestones are intermediate deliveries,
not a declaration that the full port is finished. The target remains 60 FPS+.
Final physical acceptance requires both PS Vita and PSTV. The December 20
owner authorization covers autonomous, title-scoped testing on the dedicated
PSTV with verified backups and restoration. The handheld has separate
authorization limits. Emulator results alone cannot establish physical
correctness or justify changes to the native port.

Evidence precedence is: immutable physical evidence with matching artifacts;
current source/build/test evidence; reconciled state/status reports; then
planning records. Build/host/Vita3K/physical results must remain distinct.

## Fixed architecture contract

PS Vita is little-endian ARMv7-A/Cortex-A9, 32-bit ARM/Thumb, ILP32: int,
long, pointers and size_t are 32-bit. It is not AArch64. Check compiler and
dependency ELF attributes for matching floating-point calling conventions.
WSL/Linux x86-64 host probes are normally LP64; Windows x64 is LLP64. Neither
host ABI may change the original 32-bit disk, packet, checksum or pointer-token
formats. Use explicit widths, endian-safe accesses and layout checks at those
boundaries, without truncating actual host pointers or globally packing structs.
Check these assumptions before implementation and before trusting host evidence.
Label host-only ABI defects accurately; they are not discoveries of Vita's width.
The force-included `renegade_target_abi.h` enforces the native target contract;
`tools/test_vita_target_abi.py` verifies native acceptance and host rejection.

## Active status

As of December 29, 2026, [dev516](DEV516_DENSE_GRID.md) is the
latest internal alpha player build. It reduces work in crowded collision
cells while preserving the order of the original queries. The assisted host
campaign completed all 12 missions. An unassisted campaign on one handheld
build and sustained hardware performance remain open.
The [public VPK and prerelease](../docs/CURRENT_STATUS.md)
remain dev419 and dev433. See [campaign beta readiness](campaign/BETA_READINESS.md)
and [port status](PORT_STATUS.md) for outstanding checks.

### Earlier candidate history

These entries describe the status at the time of each build.

- A3.5-dev204 was a fast ARM title-presentation candidate. An
  original R/V icon and version-stamped LiveArea art are packaged; Vita3K
  install/readback and bounded LiveArea visual capture passed. It carries
  Dev202 runtime changes but was not retested for gameplay. Physical Vita/PSTV
  visual review and canonical acceptance remain pending.
- A3.5-dev202: earlier fast ARM/Vita3K Practice candidate. Original
  Practice/C&C loading-backdrop routing and full-port MultiHUD linkage are
  integrated. A later bounded Vita3K run showed Practice loading backdrop 96,
  `Skirmish00.mix` rendering and brief movement; full gameplay and physical
  behavior are unverified.
  Earlier Dev200 live RenCorner purchase and Dev197 PSTV checkpoint evidence
  remain bounded, not full multiplayer or campaign acceptance.
- A3.1.4: accepted physical interactive M00 baseline.
- A3.2-dev1: frozen failed physical checkpoint: held input, inverted axes,
  perspective warp, muzzle alpha defect, and animation crash/unclean exit.
- A3.5-dev87: retained physical frontend-usability failure evidence. The user
  reports absent original menu text, slow/buzzy intro A/V, and an empty original
  gameplay dialogue box; the matching partial log ends at main-menu activation.
- A3.5-dev88: published local-only follow-up to Dev87. It restored the original
  indexed glyph texture-stage combiner before menu/dialogue draws and raised the
  real BINK audio-start reserve to three decoded output buffers. It was not
  installed, launched, or physically accepted.
- A3.5-dev89: superseded canonical local-only candidate. It added original
  frontend 800×600 presentation scope, font fallback/glyph validation,
  bootstrap display flushing before filesystem/cache work, expanded UI/HUD/M00
  pre-cache touches, Render2D texture-state isolation, late BINK video-frame
  dropping for A/V pacing, and native-coordinate target-box scoping. It is not
  installed, launched, or physically accepted.
- A3.5-dev90: superseded canonical local-only candidate. It kept the
  debug/status display through original engine setup, clamped retail BINK
  uploads to an aspect-preserved 640×480 maximum, fed synchronous M00 load
  milestones into the original loading presenter, hardened FreeType/font/glyph
  atlas paths, prevented gameplay Start from entering the crashing ESC/pause
  path, and rolled back the overcorrected target-box native-coordinate
  override. It was not installed, launched, or physically accepted.
- A3.5-dev91: superseded canonical local-only candidate. It reduces startup
  artificial holds, downscales unchanged retail BINK uploads to 480×360 with a
  larger audio reserve and earlier late-frame dropping, adds bounded
  loading-progress catch-up renders, strengthens visible glyph probes, and adds
  bounded M00 vehicle/HMVV proximity diagnostics. It is not installed, launched,
  or physically accepted.
- A3.5-dev92: superseded canonical local-only candidate. It measures FreeType
  glyph cells from advance plus bitmap bearings to avoid clipped text strips,
  strengthens visible glyph-column probes, lowers BINK upload/update work to a
  320×240 cap with explicit decoder audio-layout fallback, and adds bounded
  target-box projection diagnostics. It is not installed, launched, or
  physically accepted.
- A3.5-dev93: superseded canonical local-only candidate. It holds/repaints early
  native bootstrap status, fixes Render2D text-atlas height allocation and
  independent UV scaling, adds bounded text/dialog diagnostics, and scopes
  gameplay HUD/TextDisplay presentation to native 960×544. It is not
  installed, launched, or physically accepted.
- A3.5-dev94: superseded canonical local-only candidate. It keeps the startup
  framebuffer visible through WW3D initialization, routes synchronous saveload
  status/count changes into the loading presenter, applies deferred DX8 render
  state before indexed Render2D text/HUD draws, scopes HUD `Think()` geometry
  through native gameplay presentation, and drops late BINK video frames when
  audio is under pressure. It is not installed, launched, or physically
  accepted.
- A3.5-dev95: superseded canonical local-only candidate. It preserves Dev94 and
  adds a `MessageWindowClass` presentation-scope guard for update-time
  dialogue/message text layout and cached glyph geometry. It is not installed,
  launched, or physically accepted.
- A3.5-dev96: superseded canonical local-only candidate. It preserves Dev95 and
  adds UTF-16-safe Vita wrappers for `wcsncmp`, `wcsncpy`, `wcschr`, and
  `wcsstr` so original Windows `WCHAR` frontend/dialogue/HUD text does not
  cross into the wrong libc `wchar_t` ABI. It is not installed, launched, or
  physically accepted.
- A3.5-dev97: superseded canonical local-only candidate. It preserves Dev96 and
  adds bounded UTF-16 formatted-output support for original menu/dialogue/HUD
  formatted strings, plus candidate-scoped startup-precache receipt/status
  output before original retail root/MIX file factory construction. It is not
  installed, launched, or physically accepted.
- A3.5-dev98: superseded canonical local-only candidate. It preserves Dev97 and
  adds BINK presentation-clock arming at audio/video presentation, bounded
  Vita WWUI dialog-template translation copying, and HUD initialization
  presentation scoping so persistent Render2D HUD elements are born in native
  Vita HUD space. It is not installed, launched, or physically accepted.
- A3.5-dev99: superseded canonical local-only candidate. It preserved Dev98 and
  added a native startup-status repaint worker for the long original root/MIX
  factory construction phase before visible pre-cache. It was not installed,
  launched, captured, or physically accepted.
- A3.5-dev100 through A3.5-dev123: superseded post-Dev99 source/build/Vita3K
  history covering demo-profile separation, frontend presentation, retail-data
  repair, checkpoint/save/pause/HUD/loading/render/capture work, and a failed
  Dev123 physical launch/recovery. Detailed evidence is retained in the
  matching `reports/DEV*.md` files and `BUILD_STATE.json`.
- A3.5-dev124 through A3.5-dev126: retained physical failure/debug evidence for
  movie starvation, Logan/control stall, Mobius/START crash, low gameplay FPS,
  and missing EVA datalinks. These are not accepted physical milestones.
- A3.5-dev127 through A3.5-dev134: current post-Dev99 line. Dev134 is the
  canonical checkpoint: host/sanitizer/ARM/package closure and matching Vita3K
  refinery visual, pause/resume and clean-exit evidence passed; physical
  deployment/readback is verified. Manual LiveArea launch and returned runtime
  evidence are still required before any physical acceptance or FPS claim.

## Milestone contracts

| Milestone | Earned only when |
| --- | --- |
| v3.5 | A3.2 defects are fixed with host/sanitizer/ARM evidence, bounded crash/flight diagnostics and matching package exist, and physical Vita validates controls, visuals, interaction, pause/exit/restart. |
| v3.6 | Deterministic user-owned resource manifest/index/cache, measured memory/residency, repeat load/unload, tutorial plus a second campaign scene and multiplayer-map render smoke, all physically evidenced. |
| v3.7 | Perspective-correct efficient mesh submission, profiles, correct FOV/aspect, measured reproducible A/B renderer gains, and physical Balanced p95 target at or below 33.33 ms in the declared workload without regression. |
| v3.8 | Original frontend, controller navigation, initial original HUD, essential audio boundary, legal intro path/fallback, and coherent menu-to-gameplay-to-exit flow physically evidenced. |
| v3.9 | Representative campaign launch/play progression, interaction/combat/objectives/checkpoint, repeated sessions/soak, and controlled original-network direct-IP/LAN foundation. |
| v4.0 | Reproducible local asset importer, authentic representative campaign release, controls/render/HUD/audio/lifecycle/profiles/diagnostics, bounded memory, matching symbols, and honest physical evidence. |

## Non-negotiable implementation rules

Retail-content parity is a separate mandatory gate from compile/link closure.
The user must not be the discovery mechanism for absent gameplay. Inventory
every retail mission sequence, interaction, mechanic and presentation path from
an independently established retail baseline, then trace each through authored
data, original owners, ported behavior and evidence. Unknown coverage remains
incomplete. Source absence or a graceful no-op cannot establish retail parity.
See RETAIL_CONTENT_PARITY_CONTRACT.md; its content catalogue and discrepancy
audit must close before proposing a play-test candidate under the current hold.

Campaign coverage must name complete original mission sequences and their
dependencies, including rescue/repair/vehicle handoffs and cinematic effects.
Require original script source selection, defined linked factories, actual
runtime registration/attachments, and matching visual progression evidence.
An intro replay or map load cannot close a later sequence. The Scorpion
Hunters baseline audit is `M13_VIDEO_COVERAGE_AUDIT.md`; its video M01 label
maps to engine M13.mix. New source/link gates prevent the confirmed five-unit
omission from silently passing another canonical or fast candidate build.

Preserve original MIX/filesystem/W3D/WW3D/Combat/Commando/WWNet ownership;
replace boundaries narrowly. No custom runtime worlds, physics, game loop, or
retail redistribution. Do not deploy automatically. Every candidate preserves
VPK/ELF/map/symbol/header hashes, patch/source provenance, logs, VPK inventory,
and a telemetry-only evidence ZIP.

Performance work uses a hypothesis ledger and fixed content/camera/input replay
with correctness fingerprints. No speculative optimization, global fast-math,
or gameplay-semantic shortcut. Diagnostics use bounded local recording and no
arbitrary memory service.

Original networking remains a deliberate workstream: Direct-IP and LAN live
beneath a provider seam; W3DHub/TT is future, licensed, optional compatibility
work only. Campaign correctness has priority.

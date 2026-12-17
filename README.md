# Renegade Vita

![Renegade Vita R/V insignia and LiveArea banner](docs/media/brand/renegade-vita-banner.png)

**[Download A3.5-dev265 for Vita and PSTV](https://github.com/TheGh0stShip/RenegadeVita/releases/download/A3.5-dev265/RenegadeVita-A3.5-dev265.vpk)** · [Release notes and SHA-256](docs/releases/A3.5-dev265.md) · [Installation](docs/INSTALLING.md) · [Controls](docs/CONTROLS.md) · [Project site](https://thegh0stship.github.io/RenegadeVita/)

This experimental native ARM port runs the original EA/Westwood engine.
It is not a finished game release. Back up existing saves and supply your
own complete retail data. The [tutorial demo](https://github.com/TheGh0stShip/Renegade-Vita-Demo)
uses a smaller data set that cannot run the full port.

## Where the port stands

| Build | What was observed |
| --- | --- |
| **Dev265 • latest download** | **Physical Vita reached M02 Armored Assault.** The tester completed M13 and M01, entered M02 and made a quicksave in one run. [Hardware results](reports/DEV265_PHYSICAL_CAMPAIGN.md) |
| **Dev259 • physical Vita** | New Campaign completed M13, played the cinematic and reached M01 gameplay. After the player died and returned to the menu, Quit needed manual LiveArea closure. |
| **A3.1.4 • accepted baseline** | Bounded physical M00 evidence. Full campaign progression and sustained performance remain open. |

Dev265 corrects the medium tank's middle-distance gun material and tank
explosion model lookup. It also changes audio mixing during file reads,
restores Quit confirmation, adjusts death dialogs and adds controller hints.
See the [test results](reports/DEV265_TANK_EFFECTS.md) and
[physical frame times](reports/DEV265_PHYSICAL_CAMPAIGN.md).

**Still under investigation** — frame spikes, audio dropouts and balance,
waterfall visibility, M02 completion and later campaign progression.
Please [report issues](https://github.com/TheGh0stShip/RenegadeVita/issues/new) with the build, mission,
camera view and steps. Leave private data and game files out of reports.

### Earlier Vita3K captures

The [Dev204 LiveArea screenshot](docs/media/vita3k/dev204-livearea.png) is a
real emulator capture. The R/V mark and version stamp are project-authored
artwork, not a retail game logo.

[![Dev204 Renegade Vita LiveArea in Vita3K](docs/media/vita3k/dev204-livearea.png)](docs/media/vita3k/dev204-livearea.png)

These are unaltered window captures, not physical Vita framebuffer evidence.
Dev202 entered `Skirmish00.mix` through the original Practice menu. The
[35-second Vita3K recording](https://github.com/TheGh0stShip/RenegadeVita/releases/download/A3.5-dev202/dev202-practice-vita3k-silent.mp4)
shows a short movement check; it has **no audio track** and does not prove
complete Practice gameplay or performance acceptance. The Dev200 images below
show an earlier live RenCorner purchase, not Dev202 multiplayer gameplay.

| Dev202 main menu | Dev202 Practice loading | Dev202 Practice spawn |
| --- | --- | --- |
| [![Dev202 original main menu](docs/media/vita3k/dev202-main-menu.png)](docs/media/vita3k/dev202-main-menu.png) | [![Dev202 original Practice loading screen](docs/media/vita3k/dev202-practice-loading.png)](docs/media/vita3k/dev202-practice-loading.png) | [![Dev202 Skirmish00 Practice gameplay](docs/media/vita3k/dev202-practice-gameplay.png)](docs/media/vita3k/dev202-practice-gameplay.png) |

| Dev200 RenCorner purchase | Dev200 server response |
| --- | --- |
| [![Dev200 original RenCorner purchase dialog](docs/media/vita3k/dev200-rencorner-purchase-dialog.png)](docs/media/vita3k/dev200-rencorner-purchase-dialog.png) | [![Dev200 purchase request granted in RenCorner](docs/media/vita3k/dev200-rencorner-purchase-response.png)](docs/media/vita3k/dev200-rencorner-purchase-response.png) |

| Evidence area | Current state |
| --- | --- |
| Accepted physical baseline | **A3.1.4**: native startup, original M00 world/session lifecycle, player/camera ownership, and clean exit. |
| Dev197 build | Canonical host/ARM/ELF/SELF/VPK validation passed. Bounded M13 save reload and EVA exit-to-menu passed in Vita3K and physical PSTV, with matching runtime logs and installed SELF hash. |
| Dev202 build | Fast ARM ELF/SELF/VPK, 177 focused tests, package identity and Vita3K install/readback passed. Practice selected `Skirmish00.mix`, showed original loading backdrop 96, rendered gameplay and accepted brief movement input. This is not a canonical or physical acceptance run. |
| Dev204 build | Fast ARM package and Vita3K install/readback passed. The original icon, background, gate and version stamp were visible in Vita3K. Gameplay was not retested; physical LiveArea appearance remains pending. |
| Dev200/201 multiplayer | Dev200 joined Glacier and received an original successful purchase response. Dev201 joined Skatepark after map rotation. The client requested `PS Vita`; public name normalization remains unresolved. |
| Remaining multiplayer work | Full Practice play, bots/objectives and transitions remain unverified; Dev201 player-name formatting and Glacier ice texture also need visual confirmation. Combat, vehicles, death/respawn, chat, round transitions, and sustained performance are not accepted. |
| Campaign | Dev265 reached Armored Assault on Vita. Full campaign progression and sustained performance remain open. |
| Visual evidence | The gallery below is historical. Emulator captures and historical physical stills do not establish current physical acceptance or stable 60 FPS. |

Read the concise [current status](docs/CURRENT_STATUS.md) before treating any candidate as playable. The durable engineering record is in [reports/PORT_STATUS.md](reports/PORT_STATUS.md); it distinguishes host, Vita3K, and physical-Vita evidence.

## Visual evidence, honestly presented

The [historical screenshot timeline](docs/HISTORICAL_SCREENSHOT_TIMELINE.md) now indexes all 108 numbered builds with captures identified in the archive audit, plus A3.1. It includes recovered campaign, multiplayer, menu, and loading images through Dev206, with physical PS Vita, PSTV, and Vita3K evidence labeled separately. Black-buffer diagnostics are linked without presenting them as gameplay. Each recovered image has provenance and a checksum; screenshots do not establish gameplay or performance acceptance. Dev87's recorder-derived stills remain failure-context evidence, not acceptance proof.

<table>
<tr>
<td width="25%"><img src="docs/history/screenshots/a31-vita-log-select-capture-f2278.png" width="210" alt="A3.1 early visible M00 world"><br>A3.1 — early visible M00 world</td>
<td width="25%"><img src="docs/history/screenshots/a35-dev5-walk-manual.png" width="210" alt="A3.5-dev5 manual M00 movement"><br>Dev5 — manual M00 movement</td>
<td width="25%"><img src="docs/history/screenshots/a35-dev13-selected-frame.png" width="210" alt="A3.5-dev13 material-defect route frame"><br>Dev13 — material-defect route frame</td>
<td width="25%"><img src="docs/history/screenshots/a35-dev86-vita-original-loading-screen-level-ready-t119137636-annotated.png" width="210" alt="A3.5-dev86 diagnostic loading frame with absent UI labels"><br>Dev86 — diagnostic loading frame, not gameplay</td>
</tr>
</table>

<table>
<tr>
<td width="33%"><img src="docs/history/screenshots/a35-dev87-vita-recorder-m00-exterior-npc-t0040s.png" width="260" alt="A3.5-dev87 recorder-derived exterior NPC encounter"><br>Dev87 — recorder-derived exterior M00 evidence</td>
<td width="33%"><img src="docs/history/screenshots/a35-dev87-vita-recorder-m00-warfactory-door-t0080s.png" width="260" alt="A3.5-dev87 recorder-derived war-factory door approach"><br>Dev87 — recorder-derived war-factory approach</td>
<td width="33%"><img src="docs/history/screenshots/a35-dev87-vita-recorder-m00-interior-console-t0120s.png" width="260" alt="A3.5-dev87 recorder-derived M00 interior console"><br>Dev87 — recorder-derived interior M00 evidence</td>
</tr>
</table>

Those images are historical, not a same-camera benchmark. A verified post-render VDB capture sequence will replace ad-hoc engine-timed capture for future comparison frames.

## Start here

- [Quickstart](docs/QUICKSTART.md) — clone and produce a local canonical or fast candidate build.
- [Installing on Vita](docs/INSTALLING.md) — retail-data boundaries and manual installation safeguards.
- [Current status](docs/CURRENT_STATUS.md) — Dev265 tests, the physical campaign route and open defects.
- [Multiplayer](docs/MULTIPLAYER.md) — experimental direct entry, private identity, trusted TLS, and downloaded-asset boundaries.
- [Evidence and capture policy](docs/EVIDENCE.md) — what images, logs, videos, and builds can and cannot prove.
- [Historical screenshot timeline](docs/HISTORICAL_SCREENSHOT_TIMELINE.md) — reviewed visual history and complete image manifest.
- [Historical capture campaign](docs/HISTORICAL_CAPTURE_CAMPAIGN.md) — the no-rebuild plan for comparable in-game frames, held until a physical session is explicitly authorized.
- [Project identity](docs/BRANDING.md) — original R/V artwork, LiveArea packaging, and version-stamp rules.
- [Controls](docs/CONTROLS.md) — current mapping and known lifecycle caveat.
- [Building](docs/BUILDING.md), [development](docs/DEVELOPMENT.md), and [troubleshooting](docs/TROUBLESHOOTING.md) — contributor workflow.

## Build locally

WSL2 Ubuntu or Linux with VitaSDK is the supported host environment.

```bash
git clone --recurse-submodules https://github.com/TheGh0stShip/RenegadeVita.git
cd RenegadeVita
git submodule update --init --recursive
RENEGADE_CANDIDATE_LABEL=A3.5-devNN RENEGADE_M00_DEMO=0 bash ./tools/build.sh
```

`tools/build.sh` is the canonical candidate path. It preserves validation, deterministic staging, ARM package identity, diagnostics, and retail-exclusion checks. A fast build is useful for iteration only; it never substitutes for a canonical candidate or physical proof.
Replace `devNN` with a new unused candidate number; do not rebuild under the
published Dev265 identity.

## Project boundaries

- `upstream/CnC_Renegade/` is the pinned official released source and stays pristine.
- `port/` holds Vita boundaries, compatibility work, renderer/audio providers, validation, and deterministic staging patches.
- `staging/` is generated; do not edit it as the source of record.
- `reports/` holds durable evidence and status. Generated build outputs, logs, raw captures/videos, dumps, retail data, saves, and credentials are excluded from Git.

## License and retail data

The released Renegade source carries [GPLv3](LICENSE) plus
[EA's additional terms](EA-SOURCE-LICENSE.md). Project-authored port source
and modifications to that covered work follow those terms; the
[license scope](LICENSE-NOTICE.md) distinguishes retail data, third-party
libraries and captured media. You must supply your own retail data at
`ux0:data/renegade/retail/Data/`. User state lives under
`ux0:data/renegade/user/`; downloaded TTFS packages are separate at
`ux0:data/renegade/cache/ttfs/`.

See [NOTICE.md](NOTICE.md), [CONTRIBUTING.md](CONTRIBUTING.md), and
[SECURITY.md](SECURITY.md) before contributing or sharing diagnostics.

[![Repository visitors](https://hits.sh/github.com/TheGh0stShip/RenegadeVita.svg?label=repo%20visitors&color=d4473c&labelColor=38474a)](https://hits.sh/github.com/TheGh0stShip/RenegadeVita/)

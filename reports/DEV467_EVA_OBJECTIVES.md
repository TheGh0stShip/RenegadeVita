# EVA objectives on Vita and PlayStation TV

Internal alpha build A3.5-dev467 · December 28, 2026

In a campaign, press **Select + Down** and release both buttons.
Use Up and Down to read another objective. Press Circle to return
to play. Tapping Select in play changes the active HUD marker.
Start still opens the ordinary pause menu.

## What went wrong in M02

With 203 pending at the dam, the original PSTV run opened EVA on
201. Later in M02 it opened on 207 with 204 at the front of the
saved objective list. WWUI moves rows while sorting. The old EVA
comparison read the current row numbers, so moving the middle row
to the top could change which objective came first.

The [EVA change](../port/patches/commando-a51-eva-objective-order.patch)
uses the objective manager index already stored in each row. The
rotation includes the hidden indices that the list skips. Completed
objectives stay at the end. An empty list gets no selection.
The shortcut sets focus once on the visible list after activation.
WWUI handles all further navigation and updates the description.

The Map tab now asks the objective for its position, just as the HUD
does. When the map opens, a live target supplies the marker position.
If the reference has gone away, the objective supplies its stored
position. Fixed markers keep their authored coordinates. No save
format, priority, completion event or mission condition changed.

## Checks against saved states

We replayed the original WWUI row swaps on the host using the saved
objective order and status. For every selectable HUD marker, the
reference walked the manager list from that index, omitting hidden
rows and putting accomplished rows last. Each wrong row counts once
per selection. Some saves cover the same point in a mission.

| Private save | HUD selections | Wrong rows before | Wrong rows after |
| --- | ---: | ---: | ---: |
| M02 dam, host input loaded on PSTV | 8 | 32 | 0 |
| M02 dam, PSTV quicksave before 203 | 8 | 32 | 0 |
| M02 dam, PSTV quicksave after 203 | 7 | 34 | 0 |
| M02 late manual save | 11 | 64 | 0 |
| M02 late starting save | 11 | 64 | 0 |
| M02 earlier starting save | 6 | 6 | 0 |
| M03 restart test input | 1 | 0 | 0 |
| **Total** | **52** | **232** | **0** |

The [asset-free regression tests](../tools/test_eva_map_markers.py)
compile the staged list sort and map callbacks under ASan and UBSan.
They check long and short lists, hidden entries, a moving target
across map visits, a lost reference and a fixed objective. The
[controller test](../tools/test_vita_campaign_control_coverage.py)
checks focus, modal dialogs, invalid rows and mismatched descriptions.

## M02 on the dedicated PSTV

The starting save was created on the host. The device read back
the same bytes used in the dev448 comparison. The two adjacent
quicksaves in the table above came from the PSTV. The game entered
M02 through Load Game with 18 objectives and 16 visible rows.

| Session line | Input and result |
| ---: | --- |
| 1,734 | The original game reported control at frame zero. |
| 1,862 | Select + Down focused row zero, pending objective 203. |
| 1,876 | Down selected row one, pending objective 202. |
| 1,901 | Up returned to 203. |
| 1,915 | Circle returned control to the game. |
| 2,008 | Releasing Select triggered the original HUD marker cycle. |
| 2,043 | After one Select tap in play, Select + Down focused 202 on row zero. |

Circle resumed play again at line 2,071. Start then opened the
ordinary pause controls with focus on Back at line 2,122. The game
exited cleanly. The temporary slot was removed and the two original
saves and three configuration files matched their backups.

For each focused row the label, status and description were populated.
The description control matched the localized long description for
the selected ID. This check compares text in memory. The screen still
needs review for clipping, scrolling, focus visibility and map placement.
The hardware check used remote button presses on PSTV. It leaves
handheld input and an ordinary campaign through the dam open.

## Build and verification

The host passed 331 focused tests and 1,431 additional tests in
190 modules. The canonical build ran 592 main checks and reused the
dev318 integrated host log. All 841 patches staged at zero fuzz.
The ARM map object references `Objective::Get_Position()`. The runtime
object calls the original WWUI focus manager. Demo mode and development
checkpoints were disabled. The seven-file VPK excludes game data and
saves. All 19 identity checks and 18 artifact checksums passed.
Vita3K installed the matching SELF and stayed closed.

| Artifact | SHA-256 |
| --- | --- |
| VPK | `df1a5c69bed24b4a0762bc4abc52c71a352c0a8ecc7d70c189084250a6670004` |
| SELF | `d05d7497b404130e3313106c61fcc57177db746abeca9d17e5250daab0623c73` |
| ARM ELF | `af78154a7ffb281f883b28b69950629fae219408d988943dd00e736d6c7e4285` |
| PSTV receipt | `5eccb17cb7fc0e34c24e3ebde06669caf4b6837f99f99676a4c3be5462edb964` |
| PSTV session | `a6261d11fe564c9027eb8e70ee04bd224c8226ac2f480ce1f259f184e1f3e230` |

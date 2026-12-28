# Dev458 · Mission ranks and Load Game

December 28, 2026 · Internal alpha · [Eight-hour development review](DEVELOPMENT_2026-12-28_0708.md) · [Campaign beta checklist](campaign/BETA_READINESS.md)

## Which mission gets the rank

A player can start from a save, overwrite it during the mission or
remove it before finishing. The [score screen](../staging/commando/scorescreen.cpp)
looked up the level in the starting slot a second time. The game
already knew which world it was running. It now collects that identity
before the original campaign manager ends the session. Direct map
starts keep their existing behavior.

In a private host check, M03 was live while the score collector ran.
A missing slot produced no rank. A replacement M07 save credited M07.
Keeping M03 credited M03. The corrected collector credited M03 in all
three cases. That test supplied a rank value to the writer.

The [host runner](../tools/host_a30_definitions/a31_interactive_main.cpp)
now uses the same save path for the original game data and loader,
as Vita does. This permits a second check through real completion.

| Starting slot after M02 loaded | Earned rank on disk | Next session |
| --- | --- | --- |
| Original save retained | M02 3 | M03 goal 1 |
| Private copy removed | M02 3 | M03 goal 1 |
| Private copy replaced with M07 | M02 3 | M03 goal 1 |

Each log established a live M02 player before the change and a win
afterward. All three runs started from the same older dam save at
50 ms without assistance. Each profile contained exactly one rank.
A separate unchanged run saved in M03 and reloaded in a new process
for 120 frames. The same starting checkpoint ended in death at goal
9 of 27 at 16 ms and stalled at goal 5 at 33 ms. No run in this
table began at M13.

## Choosing a save

The [original dialog](../staging/commando/dlgloadspgame.cpp) validates
the prefixed path against the frontend buffer before it can request a
load or clear inventory. A 90-byte basename including the extension fits.
A 91-byte name, an empty stem, a colon or two consecutive dots trigger
a notice. An intact file check still follows, and replay maps retain the
difficulty selection path.

The new [runtime trace](../port/platform/vita/a31_vita_runtime.cpp)
records list position and manual slot number, without the filename.
It requires a valid selection, focus on the visible enabled list and no
other control holding input capture. Slot zero is inconclusive. At the
32nd change the log invalidates the last selection and stops sampling.

A private two-cycle test ran the original WWUI controller path.
The four rows represented 02, two replay entries and 03. A single
Down did not reach 03. With the selection checked after each step,
both cycles loaded 02 from home and requested 03 from pause. Each
activation performed one integrity check and one start request. Back
did neither. The test left both copies byte-identical.

## Fresh campaign profiles

The four fresh host profiles reached M02. None completed it.

These runs started on the earlier host build in this work unit
(`d13f93111cd015b546319d81244efc861290dbd3cc859df5dd906998ff34937b`), before the empty-basename and
input-capture edits. Each began with an empty rank file or no rank
file, allowed up to ten retries per mission and used no pilot assistance.
All four earned M13 rank 4. The final column gives the last recorded
attempt on the 46-goal M02 route.

| Frame step in ms | M01 retries | M01 rank | M02 retries | Final M02 attempt |
| --- | ---: | ---: | ---: | --- |
| 16 | 9 | 2 | 8 | Blocked at 24 |
| 33 | 5 | 2 | 10 | Player died at 17 |
| 50 | 2 | 2 | 4 | Blocked at 24 |
| 35, 33, 37, 36 | 1 | 3 | 10 | Player died at 12 |

The two goal 24 stalls began within 0.1 metres of one another at
the logged precision. The first and last samples on that goal were
189 simulated seconds apart at 16 ms and 175 seconds apart at 50 ms.
Compare the objective and navigation state during that interval.
A blocked pilot and a player death need separate investigation.
The current results do not establish a broken mission script.

## PSTV after an M03 death

The dev457 preflight established that the two slots were empty. Its
list-focus log could not identify the selected row. Testing stopped
before deployment. Dev458 added the missing selection evidence.

On the paired PSTV, both original saves, three configuration files and
the prior executable were backed up. Copies of M07 and M03 were verified
in temporary slots 03 and 02 respectively. The six-row Load Game menu
reported slot 02 on row 0. The player died in M03 at frame 365. The
original death dialog opened at frame 524. Right moved from Restart to
Load Game. The list opened on 02, and one released 100 ms Down press
selected 03 on row 1. The agent checked both copies again before Cross.

One request for 03 released the M03 world. The original direct loader
opened the same slot for M07. The process stayed alive and control
returned with three objectives. EVA reported primary 709 pending.
This was a load of an existing save. It did not earn an M03 win
or advance the campaign from M03 to M07.

The game made no save writes. After normal Quit the agent removed only
the two verified copies. The title was idle, both saves and all three
configuration files matched the original backups and the executable
matched dev458.

## Build and evidence

The lead stopped the first ARM compile before packaging to cover an
empty save basename and a held scrollbar. The final build reused that
candidate’s directory. All 305 remaining build steps passed. The
[canonical script](../tools/build.sh) reused the dev318 integrated host
log. Current checks passed in groups of 590, 5, 32, 1 and 1. Separately,
350 focused tests passed, including sanitizer probes for scores, paths
and the selected row. All 1,428 tests in 190 Python modules passed.
These suites overlap.

The 834 registered patches passed the zero-fuzz check. The 32-bit ARM
executable passed identity checks. All 18 checksums matched. The VPK
held seven files, comprising the executable, title metadata and artwork.
Vita3K installed the matching executable and stayed closed. Both the
tutorial demo and development checkpoint switches were off.

| Artifact | SHA-256 |
| --- | --- |
| Final host runtime | `c529f5ac876a90f64e14b12728c3a44d5fa6fa326571390e0c1500bf908c0b9d` |
| ELF | `88aacd9610ecffdcde880d1b0942c5157a625780ea9ebb10995b57cd12b0a2e1` |
| SELF | `28af8dd98a37a211775da22f37a2c251a0eba8ce7f629ef0366c0a4065dacb12` |
| VPK | `0f28326df2dfe51d534281ee0222ad5d5719dac92992493849716def4562b0da` |

[Build state](BUILD_STATE.json) records the private log digests.
Retail data, private saves and device logs stay off GitHub. The handheld
was not tested on this candidate. The picture, speech, controller feel,
long sessions and the full campaign remain unverified. Public downloads
are unchanged.

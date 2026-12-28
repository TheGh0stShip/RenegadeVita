# Dev456 · One load request per Cross

December 28, 2026 · Internal alpha · [Beta checklist](campaign/BETA_READINESS.md)

One press of Cross on a selected save used to validate that file twice
and submit two start requests. They shared one pending request, so the
game still loaded a single world. The [new callback guard](../port/patches/commando-a45-single-load-request.patch)
prevents the second submission. It leaves the original WWUI list in
charge of pointer activation.

## Which calls were repeated

The [original dialog](../staging/wwui/dialogbase.cpp) sends `IDOK`
before passing Return to the focused control. If a replay opens a
difficulty dialog, the changed dialog count already stops the second
dispatch. An ordinary save keeps the count constant while the frontend
holds the start request. The [list](../staging/wwui/listctrl.cpp)
interprets Return as a double click and calls the load owner again.

In the main menu the guard checks for a pending start. During a pause
the current world can still have its original start recorded. Only a
pending reload blocks the list callback there. Starting the next menu
or pause clears the corresponding flag. Failed selections, pointer
input and the replay difficulty dialog retain their existing behavior.

## Host checks

An isolated host test used the original menu, a private copy of the
native M03 save and one press and release through the WWUI input
boundary. Test-only counters wrapped the original `Is_Intact` and
`Start_Game` functions and forwarded each call. The host experiment
counted the calls in the table. The [committed regression](../tools/test_vita_mission_ranks.py)
compiles the staged command and double-click callbacks against a counted
frontend under ASan and UBSan. It also tests a suspended mission with
a previous start still recorded and a separate pointer activation.

| Input | Earlier host, checks / requests | Dev456 host, checks / requests |
| --- | --- | --- |
| Cross on a save at home | 2 / 2 | 1 / 1 |
| Cross on a save during a terminal pause | 2 / 2 | 1 / 1 |
| Cross on Back | 0 / 0 | 0 / 0 |

The regression failed before the change. The rebuilt host repeated
the corrected counts in two consecutive cycles. The player build
records when it suppresses the duplicate notification. A suppression
record alone cannot count every call to the validator.

In another private profile, M01 had rank 3 and a valid save was
named `M01.sav`. Cross on that row issued a single save request and
opened no difficulty dialog in either cycle. This exercises the
[dev455 rank fix](DEV455_LOAD_RECOVERY.md) through the original menu.
The copy retained its hash.

### The populated Load Game menu

Claude’s [navigation test](../tools/host_a30_definitions/host_dialog_controls.cpp)
found three unreachable paths to Delete after a manual save was added.
The test had first enumerated the enabled controls on a save. One of
its arrow checks moved onto a replay, which correctly disabled Delete.
Later checks started with changed controls. Restoring the row with
`Set_Curr_Sel` still failed because that setter suppresses notification.

The host now sends the reverse arrow when a trial changes the selected
row. It requires the original row, dialog and focus to return. The
unchanged game controls passed with four focusable items on a populated
list and three on an empty list. Both lists passed two cycles. Replay
opened one difficulty dialog, Back opened none and the test save
retained its digest. No hardware Delete action was performed.

## Loading after M07 fails

[Dev455](DEV455_LOAD_RECOVERY.md) already verified cancelling Load
Game after the mission failed. The next PSTV run chose the original
save instead. This was the same unassisted goal 1 checkpoint, with
no gameplay input before the failure. The slot was inferred before
Cross from the initial selection and an unchanged list. The actual
request, handoff and second campaign selection then confirmed slot 02.

| Dev455 session lines | Recorded outcome |
| --- | --- |
| 3289–3350 | Combat reported failure at frame 7,075 without player death. Dialog 197 moved from 1226 to 1227. Load Game 145 opened on list 11035. |
| 3390–3438 | One Cross requested slot 02. The original owner finished teardown and released the failed world. |
| 3576–3606 | The frontend passed the same filename to the next M07 selection. The main menu did not activate between sessions. |
| 4411–4546 | The same process restored control with three objectives. The player had 100 health at frame 120. EVA showed objective 709 pending. |
| 4785–5016 | The second world completed 253 frames. EVA exit, session release, main menu and one Quit led to a clean end. |

Dev456 repeated the same route on the dedicated PSTV. The first
list activation logged one suppressed callback at line 553. Combat
failed the mission at frame 7,075, with no player death. WWUI
moved from 197/1226 to 197/1227 and then to 145/11035. The second
Cross on a save logged one suppressed callback at line 3374.
The actual slot 02 request followed at line 3378. The first world
finished teardown at 3420 and released at 3426. The handoff at
3564 selected the same M07 file at 3594 without reopening home.

At line 4404 the player regained control with three objectives.
At frame 120 the player still had 100 health at the same position.
EVA showed 709 pending. The second world ran 215 frames before
teardown. The main menu activated once after returning from play.
One Quit closed the title with zero recovered load failures.

For each build the device was idle after cleanup. The original
two saves, three configuration files and the installed executable
matched their expected hashes. Both tests used a vacant slot and
removed the temporary copy after matching its hash. Neither game
session wrote a save. No visual result is inferred from these logs.

## Campaign progress

The host pilot started four fresh profiles in M13. It used the
unchanged campaign routes, no assistance and a maximum of ten
retries per map. Every run earned M13 rank 4.

| Step | M01 deaths | M01 rank | M02 goal 11 |
| --- | ---: | ---: | --- |
| 16 ms | 1 | 2 | Driver seat restored, vehicle 1500000365 |
| 33 ms | 1 | 3 | Driver seat restored, vehicle 1500000375 |
| 50 ms | 7 | 2 | Driver seat restored, vehicle 1500000343 |
| Repeating 35, 33, 37, 36 ms | 11 | None | Did not reach M02 |

All three successful runs used both original campaign handoffs
before writing the checkpoint. The new process retained player
1500000205, the empty key ring, vehicle identity, seat zero, driver
status, control and the two ranks. All survived 120 neutral frames.

Each checkpoint was then tried separately at all three fixed
timings with the remaining 35 M02 goals, the same prior ranks and
no retries. Six runs ended in death on the first remaining goal.
Three reached 400990 and 400187 before dying on the third goal.
None completed M02. This comparison alone cannot attribute the
deaths to reloading.

A separate 33 ms run stayed in the same process without any checkpoint
reload. It retained M13 rank 4 and earned M01 rank 3 after six retries.
Across eleven M02 attempts it completed 11, 11, 13, 11, 13, 14, 13, 15,
15, 11 and 16 route goals. The final attempt ended in death during
goal 17 of 46. These are pilot instructions, not game objective IDs.
No run in this group finished M02.

The earlier standalone M03 inventory mismatch at 33 ms remains open.
A [subsequent PSTV run](DEV457_RESTART.md) verified M07 Restart on this build.
Handheld controls, visual checks, audio and sustained play still require
matching evidence. Public downloads are unchanged.

## Build and receipts

The stage verified 833 ordered patches. The player build used
`tools/build.sh`, with the demo and development checkpoint off.
All 711 ARM steps, the campaign link check and 18 manifest hashes
passed. The seven VPK entries contain only the executable and system
metadata and artwork. The installed Vita3K executable matched without
a launch. No handheld was accessed.

The canonical build reused the dev318 integrated host log and ran
fresh groups of 588, 5, 32, 1 and 1 tests. A separate focused run
passed 317 cases. All 191 pure modules passed 1,442 tests. Suites
overlap. The original dialog probes used the current host executable.

| Artifact | SHA-256 |
| --- | --- |
| Host | `04fb7a95e3e7c3d47d03e24508e93e84bc2e48a180ed3ef076db6df75e5e9ebd` |
| ELF | `3c7b6ab7c26a8c6821cece30af3a632ae7230930ef262c09c059866fa3873a87` |
| SELF | `c08d17648a6f333177f46b4239c329a7db8289b6bda6ea5ea4673bcea2309ba3` |
| VPK | `6c0afad97e6bcc9b531ae38b67ae42b4645a4f53badda5f733fe48946a3f61f2` |
| Dev455 M07 load receipt | `e487643e47064a7955fdf7a52049a0493ffc031e1e20aec11fc35080d1b83e7b` |
| Dev455 M07 load session | `86aaeb44cb126c067d7a10d1f79d5f685723ff72035a133e6a3f717eb77d886d` |
| Dev456 M07 load receipt | `cbdb9efcfb8fe270e57b156ffd09814d542ea5d80b6af914b26027a5216c8d59` |
| Dev456 M07 load session | `2bb62f298d0900061919c01874713b8ecc2f086359d5bb912c10c329b85773b2` |

Only the digests are published. Device backups, player saves, test
profiles, raw logs and the diagnostic executables stay private.

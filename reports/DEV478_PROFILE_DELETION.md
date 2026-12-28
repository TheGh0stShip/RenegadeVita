# Safe deletion in Controls

Internal player build A3.5-dev478 · December 28, 2026

Two problems affected **Controls → Save/Load → Delete**. A failed list
update could leave the player with a profile name and no bindings.
A successful deletion could leave the previous name in the edit field.
Saving again could rename the wrong profile.

## What changed

The [profile manager](../staging/commando/inputconfigmgr.cpp) writes the
proposed list and the surviving selection through the original chunk
writer before it changes the active controls or removes the old file.
If the card refuses the write, the dialog displays **Delete failed** and
keeps the row. The manager also refuses to delete the default profile,
to choose between duplicate filenames for the target or selection, or
to switch to an ambiguous default.

After a successful write, the manager removes the row and updates the
active index. Removing the active profile restores the default controls.
Cleanup applies only to generated binding filenames. A close after the
list commits can leave an unlisted file. The game still needs space to
write the replacement list.

The [Save/Load dialog](../staging/commando/dlgcontrolsaveload.cpp) now
refreshes the name and its edit state after the list moves the selection.
The next profile shows its own name. Empty Slot clears the field.

## Original host dialog

With two disposable custom rows, the test selected the first, pressed
Delete and confirmed Yes. Before the fix a refused list write lost the
row and its bindings. Restart could not recover them. In a separate run,
the next row kept the wrong name after a successful deletion.

All 14 deletion checks passed in two normal cycles and two more with
ASan and UBSan on the affected code. The tests covered a refusal at
open, a refusal at close, a mixed default and custom flag, the surviving
selection on restart, the warning, the next name and Empty Slot. Leak
detection was disabled in the focused sanitizer run.

## Paired PSTV

The original host manager created two custom profiles, then deleted the
earlier row. That left the default and the selected Survivor profile.
Forward was bound only to `MoveForward_Secondary=Joystick_Up`. The file
had no primary forward entry. The host test also generated a comparison
file with forward in the primary slot. This was the only line that differed.

The PSTV used the surviving list and binding file. When the transfer
acknowledgement timed out, a full readback matched the intended list.
The original list was still intact. The test continued with a single
launch. The host initially counted a binding file among the saves.
It rechecked slot 02 before confirming the selection once.

Both startup and the
return to the main menu logged a successful custom load at index 1.
Neither reported a fallback. The ordinary Load Game menu opened the
same numbered M02 dam save as [dev477](DEV477_CONTROL_RECOVERY.md).
The player had control and the mission had 18 objectives.

| Check | Observed result |
| --- | --- |
| Frame 120 | Grounded and stationary at 897.555, 905.762, 33.550 |
| One 700 ms forward input | The recorded position changed in frames 176–193. Total displacement was 2.099 game units. |
| Frames 240, 360, 480 and 600 | Grounded, zero velocity and 100 health at 899.618, 906.123, 33.689 |
| EVA | Objective 203 selected with its description |
| Quit | Clean exit. Both test files matched their original hashes. |

After the test, the two original saves, three original settings files
and earlier flight recorder data were restored. The PSTV was idle on
dev478. No mission assistance ran. The test covered startup, movement
and exit with the surviving profile. The deletion itself ran on the
host. The hardware dialog, warning appearance, full-card behavior,
handheld checks and general campaign readiness remain open.

## Frame time

Over the first 600 gameplay frames, the PSTV averaged 26.106 FPS.
Median frame time was 37.934 ms, p95 was 42.262 ms, p99 was 44.756 ms
and the worst was 50.412 ms. All 600 frames exceeded 33.33 ms. This
was a control test with a moving player. It cannot establish a
performance gain.

## Build

The ARM link retained 1,637 script registrations. The build ran 592
main tests and four smaller suites and reused the dev318 integrated
host log. The separate 415 focused tests and 1,431 tests in 190 pure
modules passed. These counts overlap. All 849 patch hashes matched.
The seven-file player package passed 19 identity checks and all 18
manifest hashes. Vita3K installed the matching executable and stayed
closed.

| Item | SHA-256 |
| --- | --- |
| VPK | `c1b4f89863cd7becde6374af1808b8bd2c621da09b9699488a8171b0418a989e` |
| SELF | `6245413705c15ace86b43f657e59eb6869ac372e1eeaaf61f7943d0e88997e0e` |
| ELF | `b5ced960ab7a97d346e3244a1945dfe1fa0036e1993ce099580802ff7a43c6af` |
| Surviving list | `b348af3ef383de31b87edacc725435a4d35cd09ec6d5ff8a094793912b1cccc5` |
| Binding file | `d06ac13e50e58b237d6ed91423585aa82c0989dba2632ce416c0da62dc87ab7b` |
| M02 save | `559a5a7a54cdbeecd1386a4ddc13f089bb45ef4524adc426ece7dc9a606a77ea` |
| PSTV receipt | `bb8e31e92b4e272207ce149c183e0aadcd5fb5cc1f663619c4940a01c11a285a` |
| PSTV session | `d14b3fd9d309a3acfcf8eb732cd579e067868a64fd5583c321ac807e58283b60` |

All test files, logs, saves and binaries remain private.

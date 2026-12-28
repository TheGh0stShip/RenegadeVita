# Recovering controls when a saved profile is unavailable

Internal player build A3.5-dev477 · December 28, 2026

The previous loader cleared the live bindings before it knew whether it
could read the requested file. It also used the primary slot to decide
whether to read the secondary one. A missing custom file could therefore
leave the player unable to move. A valid secondary binding could disappear
on restart whenever its primary slot was empty.

## What the player sees

- At startup, an unavailable custom profile falls back to the default Vita
  controls. Quitting without edits preserves the original list so a restored
  file can work again.
- A failed manual load leaves the current controls in place. Dismiss
  **Load failed** to return to the selected row.
- An unsuccessful save displays a warning. Changes in memory may last only
  until the game closes. Retry before quitting.

## How the original engine handles it

`Input` checks both binding slots before replacing live mappings. For custom
profiles it checks the six original settings through `TargetSteering`,
rejects unrecognized bindings and rejects nonfinite sensitivity. The Vita
camera setting remains optional. Custom profiles use the writable provider.
An empty local default can fall back to the retail default. A partly readable
default with a recognized binding may still pass. The checks cannot detect
every kind of file damage.

`InputConfigMgrClass` keeps filenames reserved while the list still names
them. For a new row, a rename or a change of profile, it saves fresh bindings
before publishing the list. A refused list write restores the previous row
and selection and attempts to remove the spare file. An ordinary edit to the
unchanged startup profile can use the provider's single-file replacement.
Closing the app between writes can leave an unlisted file. The list and
bindings still require separate writes.

## Host checks

The original Controls and Save/Load dialogs ran twice in one process and
twice with the affected code under ASan and UBSan. Checks covered missing,
empty and incomplete custom files, unknown bindings, nonfinite sensitivity,
old and new secondary-only profiles, an empty default override, selection
after a failed manual load, and refusal during binding and list writes.
The renamed profile also survived restart. The tests used disposable user
data. Leak detection was off during the focused sanitizer run.

## Paired PSTV

The test installed a disposable two-row list before launch. The second
row selected a deliberately absent custom file. The game read the list
and logged the fallback at index 1. The test left the Controls menu
alone, recorded zero home-screen control writes and restored the list.

Load Game opened the same M02 dam save as dev476 through slot 02. The
player had control, 100 health and 18 objectives. One 700 ms forward
stick input moved the player 2.064 game units. The recorded position
changed from frame 162 through 178 and then stayed fixed.

| Frame | Player position | Grounded | Speed |
| --- | --- | --- | --- |
| 120 | 897.555, 905.762, 33.550 | Yes | 0 |
| 240, 360, 480, 600 | 899.584, 906.117, 33.687 | Yes | 0 |

EVA selected objective 203 from 16 visible rows. Returning to the
main menu triggered the fallback again. The 166-byte list matched at
startup, on return and after a clean Quit. All inputs were released.
The two original saves, three configuration files and prior flight
recorder data were restored. The paired PSTV was idle on dev477.

The test establishes usable default controls in gameplay. It does
not distinguish the manager's default setup from the additional
binding pass at mission start. No mission assistance ran. The first
600 frames all exceeded the 33.33 ms budget. Handheld behavior, the
appearance of the warning on hardware and a full campaign remain open.
Delete has a separate failure path when the list cannot be updated.
Keep a backup before changing profiles.

## Build and provenance

The 415 focused tests passed on rerun after the first process stopped
with status 143. All 1,431 tests in 190 pure host modules passed. The
standard build ran 592 main tests and four additional suites. It reused
the earlier dev318 integrated host log. These suites overlap.

The 848 registered patches matched their hashes. All six changed source
files matched the expected before and after hashes. The ARM link included
1,637 original script registrations and the new Controls code. The
seven-file VPK passed 19 identity checks, and all 18 manifest entries
matched. Vita3K installed the matching executable and remained closed.
The player build disables the development checkpoint and tutorial demo.

| Item | SHA-256 |
| --- | --- |
| VPK | `5d4f5f6dba670da6815f88f548f883e4f0ef58b48bf37dc51756b6579710c34d` |
| SELF | `4b505b48bd5c6637c844cf360f23eccb2e2b14ca771322dbcdeed89b8b9df454` |
| ELF | `a35ffee268c392bdf78aed362bfe5b4aa199b77beb7da6dbac137fd534ffb175` |
| Test list | `5105f40d89d73a1224e1c0825df838ca3c2d3453d808c5f6e334ee09461161cd` |
| M02 save | `559a5a7a54cdbeecd1386a4ddc13f089bb45ef4524adc426ece7dc9a606a77ea` |
| PSTV receipt | `f178255a05af8140369967abab4a7e9eecb1fdc8edf4f474c20edd5dcab1617f` |
| PSTV session | `fbbb03c179a779ae18945e5c1b7cb84a1673206af213b82ab830c73ab637cc30` |

Saves, settings, binaries and raw diagnostic files remain private.

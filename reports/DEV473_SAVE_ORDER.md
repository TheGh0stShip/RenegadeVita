# Preserve a manual save when a quicksave finishes late

Internal player alpha A3.5-dev473 · December 28, 2026

If you overwrite quicksave B through **Save Game**, the next
**Select + Square** should write A. The reverse applies after
overwriting A. Choose **Empty Slot** for a separate numbered save.

## What went wrong

The pause menu waits up to five seconds for an earlier quicksave.
The file writer can finish later, while the player is still in
the menu. The menu recorded the slot the player just saved. On
resuming, the game processed the earlier result and reversed that
choice. With both slots occupied, the next quicksave erased the
newer manual progress.

| First quicksave | Manual overwrite | Next destination before | Next destination now |
| --- | --- | --- | --- |
| A | B | B | A |
| B | A | A | B |

The [original save dialog and game mode](../port/patches/commando-a55-manual-save-order.patch)
now share one operation for recording a successful quick slot.
A newer manual save supersedes the older quicksave's slot choice.
The writer keeps ownership of its file until it finishes. A late
success no longer changes the choice or displays another success
message. A failure still reaches the player. The slot being written
remains protected. Autosaves and numbered manual saves keep their
existing behavior.

## Reproduction and checks

The [rotation test](../tools/test_vita_user_settings.py) runs the staged
dialog and game mode with the real file writer, replacement logic
and registry. It substitutes four-byte payloads for the serialized
world. A callback holds a successful write after replacement and
before the game can observe completion. The original wait expires.
Separate cases overwrite the opposite slot just before or just after
completion, always before the next gameplay frame. The test checks the destination and
surviving bytes in the same process and after a fresh launch.

The [writer tests](../tools/test_quick_save_writer.py) also cover a
late failure, repeated manual overwrites, mission changes and
message counts. The focused save run passed 12 tests, including
AddressSanitizer, UndefinedBehaviorSanitizer and ThreadSanitizer.
The wider run passed 392 tests. The Python-only suite passed
1,431 tests in 190 modules. These suites overlap. The build ran
592 current contract tests and reused the retained dev318 host
integration log.

## Physical PSTV

The original Load Game dialog opened M02 from disposable slot 02.
Objective 203 was pending in the mission and complete in the two
old quicksaves. The initial preference chose B. The overwrite prompt
identified B before confirmation.

| Action | Write | Elapsed | Next slot |
| --- | --- | ---: | --- |
| Save Game confirmed B | 1,038,527 bytes | 294.025 ms | A |
| Select + Square once | 1,033,859 bytes | 293.733 ms | B |

After the first write, A and the source save were unchanged.
After the second write, B and the source were unchanged. The
game accepted one success message in the campaign window. Both
files passed the save length and checksum checks. Across the 18
objective records only the two age fields changed. The ID, type,
status, HUD priority and marker data matched the source.

The title exited cleanly. After restoring the original files, the
PSTV started a new process and loaded an exact copy of B from
numbered slot 02. The numbered row is identifiable in the trace.
Direct selection of the quicksave B row remains unverified. The
player regained control at the dam with 100 health, 18 objectives
and 203 pending in EVA. The two existing saves and three settings
files were verified after both tests.

The actual timeout remains a host reproduction. Verify it with a
naturally slow card and repeat on handheld. The save and preference
still use separate files. Power loss between writes can leave the
old preference after a restart.

## Build identity

The ARM menu calls the new game-mode method after the original
save operation. The full player build has development checkpoints
and the tutorial-only option disabled. The VPK contains the SELF
and six application metadata and artwork files. All 19
identity checks and 18 manifest entries passed. Vita3K
installed the matching executable without launch.

| Artifact | SHA-256 |
| --- | --- |
| VPK | `06aeafa4bc0352942705344591cb05bb93fe21c4811da29760907e88f2f5ba5f` |
| SELF | `4e835d3fb47655adfacdef71c67036144ecfe17e1f2029ac8bf4aa23309abe3d` |
| ELF | `50d94bcb2ceee0bbc74d45212c1a35292e753d410d2363535dda8939ea59ce6f` |
| Staged save dialog | `6480d77d85ee8785beb2b5432d5e17e45013eb15721e5ea6b9e99528adfb0f78` |
| Staged game mode | `1dbf1edada02d5d0b8ebddbc4ed703c4f72c5c45106239d2b61cbf59d4f97f2b` |
| PSTV manual overwrite receipt | `3e132605b5a58f4c20d2c433e433f359af6abc5a4abae490719f13fe961ebced` |
| PSTV manual overwrite session | `99b7e5d6c9fd8c9092f984cb0daf12017fc4101cd30aa4c337ca2480537d3486` |
| PSTV cold load receipt | `cfafb2f24289c60d908f642472e7c1c87bdc33acba19d317f45c47b7830d7192` |
| PSTV cold load session | `5d121ce0218e0dd00ef3e8fa10813e1702ad93418f6b7afb28d84cbc44fb7514` |

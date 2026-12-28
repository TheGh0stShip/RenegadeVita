# Keep the current mission when Load Game cannot open a save

December 28, 2026 · A3.5-dev472 · Internal player build

## What players see

A save can be intact and still point to a mission the game cannot
open. Load Game now checks the selected mission while the current
session is still available. If the check fails, dismiss the warning
and choose another slot. When paused during play, back out of the
menu to continue the current mission.

| Warning | What to do |
| --- | --- |
| This saved game does not name a supported campaign mission. | Keep a backup and choose a save from the original tutorial or campaign. Renaming a slot does not change its internal map. |
| Mission data is missing or unreadable. Check the retail Data folder. | Save current progress to a different slot before quitting. Verify the complete Data folder from your own PC installation. |

## Original load path

The [original dialog](../staging/commando/dlgloadspgame.cpp)
already checked pending writes, the logical filename and save
integrity. In a host reproduction, both legacy forms of a save naming
`X01.lsd` passed those checks without a warning. The native
[frontend](../port/platform/a4_frontend_lifecycle_boundary.cpp)
then rejected the requested map. The old ordering allowed the menu
to request a game change and reset inventory before that rejection.

The [staging patch](../port/patches/commando-a54-save-map-preflight.patch)
moves mission resolution ahead of backdrop selection, the game
change request and inventory reset. It uses the same save path as
the native loader. Tutorial and numbered campaign saves keep their
original filenames. Replays still enter difficulty selection and
Restart still loads the current map independently.

The [archive check](../port/filesystem/renegade_retail_mix_mounts.h)
uses the original MIX reader with the native rooted file factory.
It never attaches the temporary index to the live factory list.
The first implementation, dev471, stopped at a valid index. A host
test found that it accepted a different mission's level file, an
empty index and an empty level file. Dev471 passed its package
checks and was installed in Vita3K without launch. It received no
device trial.

Dev472 also opens the named static level file inside the selected
archive and asks the original chunk reader to peek at the first
chunk. The [save loader](../staging/combat/savegame.cpp) requires
this file even when the save supplies dynamic state. The check
releases its borrowed file before returning. It leaves startup
recovery and the contents of every save untouched.

## Host evidence

The [regression tests](../tools/test_sealed_save.py) run the staged
menu guard, save reader, frontend resolver and original archive
reader with AddressSanitizer and UndefinedBehaviorSanitizer. Both
legacy layouts were tested, one without a seal and one with an
empty placeholder. The unsupported slot and its readable backup
survived selection. The tests cover missing, empty and malformed
archives, a directory in place of a file, the wrong level, missing
or short data and a chunk whose declared length exceeds its bounds.
Mixed-case mission filenames and valid archives were accepted.

A separate read-only check used the installed retail archives with
the same host code. The tutorial and M01 through M11 plus M13
passed. No M12 archive was present and that request failed.
An M02 manual save and an M03 autosave passed. Both synthetic
slots were refused.
The original save hashes and the archive sizes and modification
times were unchanged.

## What the first device run established

The first PSTV run loaded a complete M02 save and then tried a
small test file in slot 03. It produced one OK dialog and returned
to the same row. Gameplay resumed and reached frame 399 without
reloading the map. No mission-specific refusal was recorded. Slot
04 was skipped. This run establishes recovery from a refused load
but cannot prove the new checks ran.

The small files contained Combat and Commando. The real campaign
also requires conversations, dynamic physics, the encyclopedia,
dynamic audio and the map. With all seven registered, the host
rejected both small files during the earlier integrity check.
The retained regression now includes all seven and checks that
removing any required identifier from a legacy save blocks it.

For the repeat, the original file writer created three disposable
copies with the complete M02 payload. The control matched the
original byte for byte. Only the map name and the corresponding
save checksum differed in the other two. All three passed the
seven-subsystem integrity check. The device's retail directory
contained M02 and no M12 archive. No retail files were changed.

A direct host comparison ran both versions of the original menu
guard on these same full saves under sanitizers. The previous
guard from [999a3f40](https://github.com/TheGh0stShip/RenegadeVita/commit/999a3f4025a75992ab0810f576a3fbf0f1a55df0)
let all three proceed. Dev472 let only M02 proceed and issued one
warning for each of the other two. None of the files changed.

## PSTV repeat with complete saves

The same dev472 executable loaded slot 02 through Single Player.
M02 started with 18 objectives. The game refused both unusable
saves while M02 was still paused. Neither request started a new session.

| Slot | Result in the session log | Selected line | Warning line | Same row restored |
| --- | --- | ---: | ---: | ---: |
| 03 | Unsupported map | 2031 | 2095 | 2146 |
| 04 | Missing mission archive | 2182 | 2245 | 2297 |

Each selection opened one single-OK dialog. The list became
inactive, then returned to the same slot after acknowledgment.
Backing out resumed the suspended mission. Gameplay checkpoints
advanced from frame 120 before pause to frame 360 after resume.
The session recorded one world and 419 gameplay frames,
all on the original M02 save. The player position stayed fixed.
The process quit normally with no save writes. Both original saves,
three configuration files and all three temporary saves matched
their expected hashes. The temporary files were removed.

## Retry after death on PSTV

The same dev472 executable entered M03 from slot 02. After the
player died, the original death dialog opened Load Game. Slot 03
named an unsupported map and slot 04 needed an absent archive.
Each warning returned to its own row. One confirmation on slot 05
released M03 after 687 frames and loaded M02 in the same process.
The new session had player control and 18 objectives. The first
120 frames averaged 25.46 FPS with a 42.55 ms p95. EVA opened and
the game quit cleanly after 160 frames in M02.

All four temporary saves matched their original hashes at quit.
The two existing saves and three settings files were restored and
verified. The private receipt covers 57 hashes and 77 events.

| Evidence | SHA-256 |
| --- | --- |
| Death-menu receipt | `2be1a56b9007545dd2a3512c7ae2a27f1e198076828549d93bfe93c66f3892c4` |
| Session | `3c3c8f81a9b0a17f05b39097692347747cc13f92168dbadd60c553ddc1d72ca7` |

Check legibility on both screens. The separate mission-failure
dialog and handheld recovery still need verification. Later data
damage and removal of the card can still interrupt loading.

## Build and evidence

Dev472 passed 392 focused tests and 1,431 pure host tests across
190 modules. These groups overlap other validation. The canonical
build passed its 592 main tests and reused the dev318 integrated
host log. It applied 844 pinned patches. The ARM dialog calls the
archive check before requesting a new game. The executable also
contains the original MIX lookup and first-chunk reader.

Four more checks passed after expanding the test saves to all
seven subsystems. The compiled save and archive tests ran under
AddressSanitizer and UndefinedBehaviorSanitizer.

All 19 identity checks and 18 manifest entries passed. The seven
VPK entries contain only the application and LiveArea files.
Vita3K installed the matching executable without launching. The
full frontend was enabled and development checkpoints were off.

| Artifact | SHA-256 |
| --- | --- |
| Dev472 VPK | `ad0ca6525524574eea0a6b78554ea408a04797a8f5553e7698e69e078bcb94b0` |
| Dev472 SELF | `be2297271d232d23074a725781754114c1987fb52f53bbe1fe9ad97b81374a95` |
| Dev472 ELF | `73030fec5a738e70456de29207f5666605f71f67fd5296065f36e2c4d3035a97` |
| Dev472 staged dialog | `afa090728067e8ff536683a0134cb9a734badcb106123d5594735344d39216b1` |
| PSTV receipt | `a3462dd0c2f0672ad239030f4631c8b8921a55af645f455f3b5d9eb475df599a` |
| PSTV session | `8742aba9ceaf409fcffdc67810a2147d22565897d6e7c2cd6691d67d4e8ebeee` |
| Intermediate dev471 VPK | `a86b965864d0a9410020d66a2d61ae2483a321af5dc22671e10badbf16c19716` |
| Intermediate dev471 SELF | `6c3df841c81c0167d745795ab8c5132f3777bf3f3c2095c7a75cc343a5149477` |

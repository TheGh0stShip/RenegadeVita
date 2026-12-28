# Dev447 quicksave recovery · December 28, 2026

See [dev468](DEV468_MANUAL_QUICKSAVE.md) for manual overwrites of
quicksave A or B from the campaign save menu.

## What changed for the player

A successful quicksave could leave the previous slot preference in
place when the following configuration write failed. If B had been
requested and both slots now existed, the next launch could overwrite
the new B instead of the older A. This is the restart limitation noted
in the [original rotation report](DEV254_QUICKSAVE_ROTATION.md).

The original `CombatGameModeClass::Quick_Save` still fills a missing
slot first. Its completion handler only advances after the file writer
reports success. The Vita registry forwards this single preference to
[the rotation store](../port/filesystem/renegade_quicksave_slot.h).
Dev447 adds one fallback write beside the saves when the normal
configuration write fails. Both records use the existing eight-byte
format. There is no change to the game save itself.

| File under the user directory | Purpose |
| --- | --- |
| `config/quicksave-v1.cfg` | Normal next slot |
| `save/quicksave-rotation.pending` | Next slot following an unsuccessful configuration update |
| `save/quicksaveA.sav` and `save/quicksaveB.sav` | Original player recovery points |

On startup a valid pending record takes priority. Invalid records are
ignored. A successful subsequent save refreshes a pending record first,
then writes the normal preference and removes the pending copy. Both
records use the existing temporary-file replacement and interrupted
rename recovery. The original Load Game dialog lists only `*.sav`.

## Host failure tests

The [sanitized test](../tools/test_vita_user_settings.py) runs the staged
Commando code with the real Vita registry adapter, rooted file factory,
enumerator and replacement code. It uses a small test payload instead
of a game world. The previous test made two saves with the marker
blocked. The second save happened to rotate back to the stale preference.

The new test made an odd number of saves, tied the two timestamps and
started another process. Before the fix it selected B again. After the
fix it selected A and preserved the previous B bytes. Coverage includes
both slot orders, a failed save attempt, a missing slot, malformed
metadata, interrupted replacement, multiple launches with refused
writes, a temporarily inaccessible config directory and restored
primary writes with an unavailable recovery temporary path.

## Physical PSTV test

The test used the internal player build and the [native dev446
M02 slot A](campaign/M02_READINESS.md). Before launch, the test
backed up the executable, two saves and three configuration files.
The quicksave paths were unused. It staged A and a preference of B
and created an empty directory at the absent path
`config/quicksave-v1.cfg.tmp` to make the normal update fail.

| Process | Load Game selection | New save | Bytes | Commit time | Gameplay frames |
| --- | --- | --- | ---: | ---: | ---: |
| Preference write refused | A | B | 1,113,273 | 512,107 µs | 344 |
| Cold restart | B | A | 1,104,359 | 419,933 µs | 421 |

Each process reported player control and 11 objectives at frame 0.
The player was in the vehicle at frames 0 and 120. Each session used
one Select + Square press and release. The original game committed B
in the first process. The primary record still said B and the pending
record said A. Before the second launch both slots and both records
were checked again. The temporary directory was already absent.
The parent inventory, directory listing and file status checks agree
on its absence. The logs do not establish what removed it.

The second process loaded B from the original menu and wrote A. The
new A differed from the starting file. B matched its first SHA-256
exactly. The pending record was gone and the primary record read B.
Its contents alone cannot establish whether the game rewrote it.
Both sessions quit cleanly with no reported render or load failures.
After removing the test copies, both original saves and all three
configuration files matched their backups. The title was left idle on
dev447. Session and save hashes are recorded under `dev447_20261228`
in [build state](BUILD_STATE.json). No save files are distributed.

## Limits

If neither directory accepts a preference write, rotation still works
in memory but the next launch may see stale metadata. An interruption
between the game save commit and either preference commit also remains
possible. The test does not establish full-card behavior, safe removal
of media or visible HUD feedback. Keep the complete user directory
together when backing up. Do not delete a pending record by hand.

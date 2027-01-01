# Troubleshooting

## First checks

| Symptom | Check first |
| --- | --- |
| The title exits before the menu | Verify the VPK digest, shader compiler and [retail layout](INSTALLING.md#filesystem-boundary). |
| Missing text, audio or movies | Check the two fonts beside Data, both INI files inside Data and the full Movies folder. |
| Autosave failed | On [internal dev464](../reports/DEV464_AUTOSAVE_WARNING.md), keep playing until you can pause safely. Check available storage, then save manually to a separate slot. Verify that save in Load Game before quitting. An older autosave may still be listed. |
| The mission rank could not be saved | On [internal dev461](../reports/DEV461_RANK_RECOVERY_AND_M02.md), choose Yes to retry after access returns. No leaves the old rank unchanged. Back up the entire user folder before investigating persistent errors. A missing or damaged profile remains protected. |
| Configuration shows **Save Error** | In the development build, audio and graphics changes can still take effect in the current mission. Check free space, then reopen Configuration in the same mission and close it to retry. The last saved choices remain on disk until a write succeeds. |
| Progress or settings are missing after an interrupted update | Close the game and back up the entire `user/config` directory, including `.previous` files. Keep both copies if the primary file looks damaged. [Dev459 recovery behaviour](../reports/DEV459_PROFILE_RECOVERY.md) |
| A quicksave is taking a long time | Leave the card in place. Use **Empty Slot** to keep a numbered save. [Internal dev473](../reports/DEV473_SAVE_ORDER.md) protects the other quicksave slot if you manually overwrite it while the earlier save finishes. |
| Load Game says the save does not name a supported campaign mission | On [internal dev472](../reports/DEV472_LOAD_GAME.md), keep the file and choose a save made in the tutorial or campaign. Renaming the file will not change the mission inside it. |
| Mission data is missing or unreadable | Back out of Load Game and save current progress to a different slot before quitting. Restore the complete retail Data folder from your own installation. Keep your saves. |
| Load Game reports an unsupported filename | Keep the original backup. On dev458 use a nonempty basename ending in .sav with at most 90 bytes including the extension. Avoid two consecutive dots and colons. [Details](../reports/DEV458_SAVE_IDENTITY.md) |
| A ladder prompt says E | Use Triangle and the left stick. [Control map](CONTROLS.md) |
| An NPC stops or a mission stalls | Note the last objective, dialogue and location. Compare a fresh start only after backing up your saves. |
| A floor or glass door disappears | Record the building, viewing direction and whether collision still works. Check the M02 lift from both levels and the reactor door from both sides. |
| The site and installed version differ | Compare your VPK against the [dev419 digest](INSTALLING.md) or the [dev433 prerelease digest](releases/A3.5-dev433.md). Check the build label in the runtime log. |
| Loading slows down or the game stalls after restarts | Record the mission, restart count, save source and whether the problem persists after a fresh launch. On dev433, M08 had less free graphics memory after two restarts. The cause remains open. |

## Texture Detail has no visible effect

In [internal dev540](../reports/DEV540_TEXTURES_AUDIO_AND_WEATHER.md), open
**Configuration → Performance → Expert Mode → Texture Detail**. Low uses a smaller
version of eligible opaque world textures. High restores the original
resolution. Compare the same wall or floor at close range. Menus, HUD
elements, grates and other transparent textures keep their full detail.

The Vita saves this setting in `ux0:data/renegade/user/config/options-v1.cfg`.
Use the menu to change it. There is no PC INI file to copy. The public
dev419 and dev433 builds predate this DDS fix.

## The game returns to LiveArea during startup

On the **dev419 release**, press **Triangle** once on the file
results screen to stop the timer. The screen will say **Timer stopped**.
Take a photo or copy the details, then press **X** to continue or close.
Without input, passing checks stay visible for 15 seconds. A controlled
failure before the renderer takes over stays visible for 90 seconds.
A crash can still cut the display short. On dev287, record a short video
and pause it just before the screen goes black.

| Screen entry | What to check |
| --- | --- |
| Retail/Data | Look for `ux0:data/renegade/retail/Data/`. An extra `Data/Data/` folder can put the files one level too deep. |
| Mission data | The three results correspond to `always.dat`, `Always2.dat` and `always.dbs` in order. For `PASS/FAIL/PASS`, check `Always2.dat`. |
| User folders or Persistent log | Copy the failing path and the hexadecimal return code. The log might be missing if storage failed. |
| Additional files | These lines show file presence only. A loose file may load from an archive. The two shader compiler paths are alternatives. |
| The game cannot start | The screen says what is missing and what to do. Include its last two lines, `Error` and `Log`. Older builds show `STARTUP STOPPED` with the stage and the file. |

**If both TTF lines say unavailable**, check the heading first. A pass
means you can continue with **X**. Those two lines check loose files in
`ux0:data/renegade/retail/` before the game opens its archives. The engine
can still find `54251___.TTF` through its file factory and look for
`ARI_____.TTF` in `ux0:data/renegade/user/fonts/`. If text looks wrong,
check the [recommended font locations](INSTALLING.md#filesystem-boundary)
and include the log lines containing `font probe` and `.TTF` in your report.

If the checks pass and the game still closes, include the last
`[STARTUP]` lines from the matching runtime log in
`ux0:data/renegade/user/logs/`. Remove personal details before posting
a [startup report](https://github.com/TheGh0stShip/RenegadeVita/issues/new?template=01-startup.yml).
Keep the original installation, saves and crash dumps locally.

**Dev433** includes all 1,386 precompiled fixed-function programs. Keep the compiler installed. You can skip the [developer cache ZIP](SHADERS.md) on both public builds. A stall can also come from level data, audio or graphics memory. If it happens once, that is worth reporting.

Dev419 includes 18 compiled vitaGL fixed-function programs. Only a matching
shader generator can use them. Existing local files take precedence and
other variants can still compile during play. Keep `libshacccg.suprx`
installed. If reporting a first-use hitch, compare the same scene on a
second launch and include the `ffp-program-cache` starter and prewarm lines
when available. Leave the cache in place.

After the first visit to a mission the game also remembers which files it had
to read during play and prepares them on the next loading screen. These lists
are `ux0:data/renegade/user/cache/*.first-use`. They hold file names only and
can be deleted at any time.

## A save disappears after an interrupted write

Close the game and back up the whole `user/save/` directory, including
files ending in `.previous` or `.pending`. Keep your configuration
backup with it. A `.sav.pending` file can be incomplete. Do not rename
it over a working save.

Since internal dev450, startup restores a missing slot from its
`.sav.previous` file. The usual load checks still apply.

With [internal dev463](../reports/DEV463_SAVE_RECOVERY.md), look in **Load Game**
for another manual save if the slot and its backup were both present.
A readable backup can appear under its original in-game description in
a new slot. The newer file keeps its name. Check the mission and the
saved position before you resume.

If you see **Save recovery** in [internal dev469](../reports/DEV469_SAVE_RECOVERY_AND_M02.md),
choose **Empty Slot** to keep playing. Preserve both files. Once you
have a backup, check the card for free space and restart the game
to retry recovery. You can still load a readable primary.

A storage error or a backup with different capitalization can keep
the warning active. Startup separates only exact pairs. Keep the
originals intact and work on copies if manual recovery is needed.
Earlier builds could delete both files when you deleted the visible
row. The public dev419 and dev433 downloads predate this protection.

## Saving after the player dies

In [internal dev466](../reports/DEV466_QUICKSAVE_FEEDBACK.md), pressing
**Select + Square** during the death animation requests the message
“Cannot save after death.” The previous save stays in place. The
campaign window can close as the Restart dialog opens.

Starting with internal dev453, manual saves and quicksaves are unavailable once
the character enters the death animation. The popup can take several
seconds to appear. Choose **Load Game** for an earlier save or
**Restart** to begin the mission again. On dev452, the dedicated PSTV
restored an [M03 save through Load Game](../reports/DEV453_RECOVERY.md)
from this popup. [Dev454 logs](../reports/DEV454_DEATH_RECOVERY.md)
identify the death dialog as 196 and mission failure as 197. Include
the build label and dialog ID when reporting a recovery problem.

## Restart takes me to the start of the mission

**Restart** begins the current mission again. Use **Load Game** to
return to a saved position. In the [M07 test](../reports/DEV457_RESTART.md),
Restart opened with one objective and the saved position had three.
In M03 the fresh mission can start with no objectives while the
introduction plays. Wait for the first assignment, then open EVA.
An empty list at the first frame alone does not mean progress was lost.
If Restart loads the previous position, report the build, mission,
menu choice and objective count. Keep saves and raw logs private.

## Load Game seems to process one selection twice

The internal [dev456 fix](../reports/DEV456_LOAD_REQUEST.md)
addresses a second request from one Cross press. A diagnostic about
a suppressed list activation means the first request was already
pending. If the wrong save loads, include the build label, the map
before and after loading and whether you used the list or Load
button. Keep private saves out of public reports.

## Quit takes me back to the main menu

On internal dev454, cancelling **Load Game** after death could leave
the mission suspended behind the main menu. In that case, confirm
Quit again after the menu reopens. [Dev455](../reports/DEV455_LOAD_RECOVERY.md)
released the M03 mission first and needed only one Quit on PSTV.
If this recurs, report the build, map, popup and number of Quit
confirmations. Keep your existing saves.

## Save in progress or no available save location

On internal dev451, wait for a quicksave to finish before loading,
overwriting or deleting that slot. If Empty Slot cannot select a
location, leave existing files in place. Close the game, back up
`user/save/` and `user/config/`, and check that the save directory
is readable. [The menu](../reports/DEV451_SAVE_MENU.md) also reserves
names with partial writes or recovery copies. These safeguards are
absent from dev419 and dev433.

## My custom controls are missing

[Internal dev477](../reports/DEV477_CONTROL_RECOVERY.md) starts with default
controls if it cannot read the selected custom profile. To recover that
profile, close the game and back up the entire `user/config` folder. Restore
`CONFIG.DAT` and its matching `inputNN.cfg` files together from a known
good backup. Restoring only the list cannot recover the bindings.

If **Load failed** appears in the menu, dismiss it and select a working
profile. If **Save failed** appears, check available space and retry before
exiting. A change that works in the current session may not survive a restart.

## My controls changed after deleting a profile

On older builds, deleting a profile above the one in use can shift
the selection. Open **Controls**, choose **Save/Load** and reselect
the profile you want. Check your bindings before returning to play.
[Internal dev475](../reports/DEV475_CONTROL_PROFILES.md) keeps the
selection with the surviving profile. It cannot reconstruct a deleted
file.

If **Delete failed** appears in [internal dev478](../reports/DEV478_PROFILE_DELETION.md),
the profile is still listed. Check free space and retry. If the warning
persists, close the game and back up the entire `user/config` folder.
An ambiguous list can also prevent deletion. Restore a known good list
and its matching binding files together.

## My manual save was replaced by a quicksave

Choose an **Empty Slot** in Save Game for progress you want to keep.
The two quicksave slots stay in rotation even after a manual save.
Before [internal dev468](../reports/DEV468_MANUAL_QUICKSAVE.md), the
very next quicksave could replace a manual save in the same slot.
Dev468 records the other slot after a successful overwrite. A later
quicksave can still return to the first slot.
If an older quicksave finishes while you are in the menu, earlier
builds can lose that choice. [Dev473](../reports/DEV473_SAVE_ORDER.md)
preserves the choice even after the pause wait expires.

## Quicksave rotation after a storage error

Back up the entire `ux0:data/renegade/user/` directory before making
changes. In internal dev447 a successful save can leave
`save/quicksave-rotation.pending` when the game cannot update its
preference in `config/`. Keep this file with your saves. It tells the
game which slot to use next, including when both save dates match.
See [quicksave recovery](../reports/DEV447_QUICKSAVE_ROTATION.md).

## Reporting a campaign problem

[Tell me what went wrong](https://github.com/TheGh0stShip/RenegadeVita/issues/new?template=physical-test-report.yml). A landmark and the last thing you did are enough to get started. You can skip the log and you don't have to repeat a crash.

If you know them, include the [build](INSTALLING.md), mission, last
objective, camera view, Vita or PSTV and whether you loaded a save or
started a campaign. Describe what happened before and after a hitch.
For sound problems, distinguish short gaps from a track that stays quiet.
For a dark gun barrel, record whether approaching or backing away changes
the material. A short sequence from one viewpoint helps isolate the change.

If Quit leaves a blank screen, note whether the confirmation appeared.
Wait for save activity to finish before closing the app through LiveArea.
Keep the matching log under `ux0:data/renegade/user/logs/` locally. Look for
`a35-dev419-runtime.log` or `a35-dev433-runtime.log` according to your build.
Share only relevant redacted details in [an issue](https://github.com/TheGh0stShip/RenegadeVita/issues/new/choose).
Do not upload saves, retail assets, credentials or private crash data.

## Build stops before CMake

For exit 12 and a message about retained host validation, see the [canonical build requirements](BUILDING.md#canonical-build). The release download does not require a build.

```bash
git submodule update --init --recursive
git -C upstream/CnC_Renegade status --short
${RENEGADE_VITASDK:-/usr/local/vitasdk}/bin/arm-vita-eabi-g++ --version
python3 --version
```

Set `RENEGADE_VITASDK` if VitaSDK is elsewhere. Do not edit the pinned upstream tree to work around a missing tool.

## Retail validation data is unavailable

Set a local, user-owned root for host validation:

```bash
export RENEGADE_RETAIL_ROOT=/path/to/Command_and_Conquer_Renegade
```

On Vita, retail data belongs below `ux0:data/renegade/retail/Data/`. Never commit or package it.

## The VPK launches but output is wrong

Confirm `ur0:/data/libshacccg.suprx` exists, then retain the matching candidate identity and runtime log. Record the exact visible state—intro, menu, loading, dialogue, HUD, world, or exit—not merely “graphics broken.”

A log is not visual proof. Use a reviewed screenshot or future VDB framebuffer capture for panel-content discussion.

## Missing text or audio

State the exact scene and interaction. For frontend text, dialogue text, and BINK audio, retain candidate identity and the relevant bounded runtime timing/glyph diagnostics. Do not substitute strings, overlays, or converted retail movies as a diagnostic shortcut.

## Crash or freeze

Preserve the matching VPK, ELF, map, symbols, runtime log, and any `psp2core-*.psp2dmp`. Note the input and the last visible state. Symbolicate only with the exact candidate artifacts.

## Experimental multiplayer fails

**The server list needs the file** `cacert.pem` (older builds: **Missing
cacert.pem**) means the browser could not read the CA bundle under
`ux0:data/renegade/user/config/`. **The server list is not available** (older
builds: **Directory unavailable**) means the refresh failed. Check Wi-Fi, the system clock and the trusted
bundle before retrying. **Direct IP** remains available from this screen.

If the address dialog says that the server needs the file `tt-identity-v1.txt`
(older builds: **Missing config/tt-identity-v1.txt**), follow
[Private Setup](MULTIPLAYER.md#private-setup) locally. Browsing requires
only the CA bundle. The native TT greeting also needs your private identity.
Do not post its contents or your serial in a bug report.

If **Multiplayer → Internet** says the nickname is already in use, check
which dialog you opened. Through dev328 the Direct IP popup displays a LAN
warning even before contacting a server. It expects a
[server address](MULTIPLAYER.md#direct-ip-in-the-multiplayer-menu).
The address must be valid before OK can be selected. Dev329 corrects the
labels and returns focus to OK after a valid keyboard entry.

Use [Multiplayer](MULTIPLAYER.md) and the candidate-matched runtime log. Distinguish
identity/admission, TLS/download, package validation, world loading, and gameplay
failures. Do not post the private identity file or raw packets. Keep certificate
verification enabled; a missing trusted CA bundle is not a reason to disable it.
The retail-compatible TTFS User-Agent fixed the observed repository HTTP 403,
but does not guarantee every server or later server policy is compatible.

Dev200's Vita3K run rendered the original purchase dialog and received a
successful response. Dev201 corrected specific ARM player/chat text formatting
call sites, but player-name appearance still needs a matching visual check.
Dev202's Practice loading screen rendered in a bounded Vita3K run, but online
multiplayer loading visuals and full Practice gameplay remain unverified. A
join or player-list entry alone does not establish complete multiplayer support.

## No recorder video appears

A red `R` marks recorder start, not a committed MP4. A crash can prevent finalization. Search only the recorder's expected `ux0:/video` output scope and retain a negative receipt when no MP4 exists. See [Evidence capture](DEMO_CAPTURE.md).

## Hygiene check fails

```bash
python3 tools/verify_repo_hygiene.py --root .
python3 tools/verify_public_docs.py --root .
```

Remove accidental tracked build products, retail data, raw dumps, credentials, or unrelated personal media from the index rather than moving them into another tracked location.

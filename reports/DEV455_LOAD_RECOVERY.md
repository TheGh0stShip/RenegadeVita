# Dev455 · Cancelling Load Game after a mission ends

December 28, 2026 · Internal alpha · [Beta checklist](campaign/BETA_READINESS.md)

After an M03 death on PlayStation TV, cancelling **Load Game** in
dev454 left the mission suspended behind the main menu. The first
Quit ended the mission and reopened the menu. The second closed the
game. Replaying the same native save on dev455 took **one Quit**.

## What changed

The original WWUI menu stack calls
`LoadSPGameMenuClass::On_Last_Menu_Ending` before removing its last
menu. The callback normally opens the main menu. That kept the
dialog count above zero while the terminal pause loop was waiting
for the last dialog to close.

The [staged change](../port/patches/commando-a45-load-menu-recovery.patch)
lets this callback return during a death or mission failure popup.
The existing pause loop can then request an exit when there is no
dialog, load or restart left. Combat consumes that request and the
frontend releases the session before the main menu activates. Ordinary
Load Game, EVA, Restart and successful load requests keep their original
handlers. A second fix excludes `.sav` names from mission rank lookup.
Earning an M02 rank could otherwise turn a save named `M02.sav` into
a mission replay. Mixed-case saves and map names are covered on the host.

The [runtime](../port/platform/vita/a31_vita_runtime.cpp) records at most
16 focus changes per terminal pause. A control must belong to the active
dialog, be visible and be enabled to count as ready. These records show which control was ready when input was sent. They cannot establish image quality.

## M03 on PlayStation TV

Both runs used the [same native slot](DEV452_SAVE_VALIDATION.md)
in a verified vacant location. Both waited for the original player
death callback, entered Load Game and pressed Circle once. The table
uses line numbers within each launch, excluding older log data.

| Event | Dev454 | Dev455 |
| --- | --- | --- |
| Death notice and Combat callback | Frames 382 and 546 | Frames 362 and 534 |
| Death popup 196 | Line 1697 | Line 1662 |
| Load Game 145 | Line 1726 | Line 1693 |
| First main menu activation after cancel | Line 1771 | Line 1960 |
| Mission teardown and release | Lines 1845 and 1851 | Lines 1771 and 1777 |
| Quit confirmation 129 | Lines 1785 and 2196 | Line 1974 |
| Clean end | Line 2236 | Line 2014 |

On dev455 the ready focus went from 1224 to 1180 in dialog 196,
then to 11035 in dialog 145. Circle left no pending load or restart
at line 1711. The pending exit still constructed an **inactive**
menu before teardown. Only `On_Menu_Activate` establishes activation. Resource 128 can
appear in the log earlier. The title closed with zero recovered
load failures. Neither run wrote a save. Both original saves and all
three configuration files matched their backups after cleanup.

## M07 mission failure

For an independent failure case the unassisted host pilot reached
objective 710 at 18.45 seconds in a standalone M07 session. A fresh
process loaded the checkpoint and observed the first terminal event
without pilot input. The callback reported failure with no player
death at frames 7,380, 3,586 and 2,367 at 16, 33 and 50 ms respectively.
This is about 118 seconds at every step. The key ring was empty in
the save and immediately after load. None of these tests needed an
assisted checkpoint.

The same host save opened on the dedicated PSTV through Load Game.
The player had control with three objectives. With no gameplay input,
the original Combat event reported failure at frame 7,075. The last
progress sample at frame 7,074 still showed player and control.
The final session record confirmed mission completion, failure and
no player death.

| Session line | Observation |
| --- | --- |
| 3278–3284 | Combat reported failure. Dialog 197 opened with 1226 ready. |
| 3321–3340 | Right selected 1227. Cross opened Load Game 145 with 11035 ready. |
| 3353–3376 | One Circle closed the terminal dialogs. The existing exit request was consumed. |
| 3413–3419 | Mission teardown and clean release. |
| 3602–3656 | The main menu activated. One Quit confirmation ended the title cleanly. |

The temporary slot was removed after checking its hash. There were
no game save writes. Both original saves, all three configuration
files and the installed executable matched their expected hashes.
The title was idle. A [later run on this build](DEV456_LOAD_REQUEST.md#loading-after-m07-fails)
reloaded the original slot through dialog 197. Restart and a different
save selection remain open.

## Claude’s pilot and campaign handoffs

The [integration review](campaign/CLAUDE_INTEGRATION_REVIEW.md)
covers the imported source and earlier runs. No route or mission script
changed in dev455. The [runner](../tools/run_campaign_pilot.py)
can start from a save, require the original score and campaign handoff,
then stop at a checkpoint on the last map. Starting saves require
zero retries. Earlier ranks are checked independently when supplied.

The host samples the live player ID and key ring after the initial
restore, before writing and before the first simulation frame on a
cold load. The runner independently follows the game's player reference
in each corresponding save. A new map can legitimately create a
different player. Comparing only two matching log lines would miss a
shared error. The checker rejects missing, duplicate, late or misplaced
samples. No change to the game save format was required.

| Unassisted host test | Observed result |
| --- | --- |
| Six M01 continuations from three terminal saves | Three deaths in M01. Three wins retained M13 rank 4, wrote M01 ranks 3, 3 and 2, reached M02 goal 11 and restored the same vehicle, driver seat and control for 120 frames. |
| Older M02 save before objective 203 | At 50 ms, rank 3 led to the original M03 handoff. Goal 1 saved player 1500000281 with key mask 32. A fresh process matched both and survived 120 frames. |
| M02 objective 203 with both preceding ranks | At 16, 33 and 50 ms, player 1500000205 went from mask 0 to 64. Only 203 and key 6 changed in the compared fields. Each reload passed 120 frames. |
| Three M02 continuations after key 6 | All reached 405117. The mask stayed 64 through save and ten frames of cold reload at each step. |

A separate repeat with the final verifier passed the M01 to M02
driver check, M02 to M03 beach check and all three dam checks.
The verifier now treats a timeout as final even if cleanup gets exit
code zero. It also rejects a mission failure in the neutral interval,
even if the player survived. In a 4,000-frame M07 check the writer
exited successfully, but the callback at frame 3,586 made the run fail.

## What still fails

- Three fresh M13 profiles ran at 33 ms, 50 ms and a repeating
  35, 33, 37, 36 ms. All earned rank 4 in M13. Each used four retries
  and ended with five M01 deaths. None entered M02.
- In twelve independent 33 ms starts at the first route goal, nine
  checkpoints passed 120 frames. M01 and M11 ended in death before a
  write. M01 passed at 50 ms. M11 also stopped before a write at 16
  and 50 ms. These are standalone starts.
- The M03 cold restore failed the full inventory comparison on three
  separate 33 ms attempts. The saved player, key mask 32, vitals and
  objectives matched. The 16 and 50 ms attempts passed. The successful
  M02 handoff into M03 has a different initial state. Keep the mismatch
  open and retain the strict check.
- The earlier fresh M02 approach stopped 4.89 seconds after 405117.
  The older save took 17.95 seconds to reach 400192 from there.
  The fresh player died before the later delay seen in the successful
  trace. This comparison does not establish a cause or justify skipping
  a waypoint.
- Handheld recovery, uninterrupted ordinary campaign play and visual
  review still need evidence. The [beta checklist](campaign/BETA_READINESS.md)
  stays open. Public downloads are unchanged.

## Build and evidence

The canonical player build disabled the demo and development checkpoint.
Staging verified 832 ordered, zero-fuzz patches against pristine upstream.
All 711 ARM steps passed. The link check counted 1,637 factories,
38 owner initializers, 40,925 slots and 5,148 overrides. All 18
manifest checks passed. The seven VPK entries contain the executable
and system metadata and artwork. Vita3K installed the matching SELF
without a launch. No handheld was accessed.

The build reused the dev318 integrated host log. Current checks
included a 680-step host rebuild, original handheld and PSTV menu
and M01 dialog probes on the host, and ASan/UBSan tests of the
staged rank and last-menu callbacks. The focused suite passed 332 tests. All 1,442 tests in the 191 pure host modules passed.

| Artifact | SHA-256 |
| --- | --- |
| Host runtime | `b35f44f653f39897bc8de93cb07194f7388251a9d26d4c2313e653e7c8b298e1` |
| ELF | `b885894344f08963d9e05d2ea4a3dddb0baa42f442dd3dc54966a45c03a0880e` |
| SELF | `f15865079ca795ebfe96ed271e151929059fa26cefdb6f68322b4a15e44dc1fa` |
| VPK | `c67f9f6abff1ab2a565cbec369b95a12df3a78fa31d7dfa0585bf56e9d4ba055` |
| Dev454 M03 receipt | `e97821d68270c3193c00e6842e77ec1cd160842ea96a891da3402c2774b62eca` |
| Dev455 M03 receipt | `6dbcbcca00c1f800a82208a5a124416198909516109ff0b4a7216b7286f56edd` |
| Dev455 M03 session | `a795d2aad08b70f85e819b63a1d3995de6c2c1650e154e68c194dcad1e5e76bf` |
| Dev455 M07 receipt | `682f65ac37b55075a4fcbeda4fd5fba46b9f4675f7ef63ac3113ad1ef9e59ace` |
| Dev455 M07 session | `a4878623e7778b52763b59d78969e7a36ec61b5f6d9ae5a454eb89aea1d80f61` |

Raw saves, device logs, backups and receipts remain private.

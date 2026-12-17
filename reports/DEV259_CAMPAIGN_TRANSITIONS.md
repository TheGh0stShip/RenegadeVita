# Dev259 | Campaign transitions and M01 gate events

## Failures reproduced

The original host target used an empty Save_Stats and omitted campaign
dialog resources. Linking the real score mode exposed missing dialog 239
in the host bundle. The host now builds campaign templates from chat.rc
and links scorescreen.cpp like the native target.

With those resources in place, the original WWUI close path freed the
score dialog during its own destruction. On_Destroy called Continue,
which deactivated Menu and flushed the still-registered dialog again.
Unregister freed it. The first End_Dialog then read the control list.
ASan captured both stacks in `build/dev258-ci/relay6/run.log`.

The score dialog now snapshots whether it can advance, clears its latch,
and finishes MenuDialogClass::End_Dialog before continuing. The base
call can delete the screen. Only the local decision is used afterward.
Forced teardown suppresses continuation. No change to global dialog
dispatch, rank submission or campaign.ini.

The next host failure was an invalid enum read in On_Logical_Heard.
Logical sounds carry uint32 values. The named CombatSoundType values
stop at 999, but M01 uses 400004 and 400005 for detention gate events.
Both Combat and Scripts now declare the same fixed 32-bit unsigned type.
Using the actual SmartGameObj and Mission01 compilation flags and the
respective headers, the ARM probe showed a two-byte type and UXTH in
dev258 and four bytes without truncation in dev259. Static assertions
verified the same 20-byte CombatSound layout and member offsets 0, 12
and 16 before and after. See `build/dev259-ci/layout.py` and `layout.log`.

## Scope of host results

The stock host executable passed two startup cycles each for M13 and
M01. Both M13 cycles passed camera, rappel and engineer checks. All
four cycles completed with finite physics and no audio decode errors.

Two separate host diagnostics linked the same sanitized engine objects,
substituting an instrumented main. Both loaded M13, observed 5,000
frames, then invoked the Area 4 finale timer. The original cinematic
produced the M13 success callback. Closing the real score dialog and
supplying movie completion selected M01, requested autosave and saved
20 bytes of campaign state. The next cycle restored that state and
loaded the M01 world. The host supplied mission-controller events
124, 200 and 125 directly. This order bypasses the pen interaction rule.
M01 produced two success callbacks. The harness counted both, asked
the engine to continue once, and verified M02 selection. It did not
load M02. A separate forced-close variant kept each current campaign
level unchanged before testing ordinary closure.

These diagnostics use the host combat-mode adapter and a callback
collector. They do not verify native input, real Bink playback, actual
autosave writes, inventory transfer or natural completion of either
mission. Evidence under `build/dev259-ci/` includes `normal`, `forced`,
`final-M13`, `final-M01`, `relay.cpp` and `link-relay.py`.

## Authored M01 objective order

The original gate 101117 requires the callback from objective object
100034 and its five-second delayed event. A direct mission-controller
event can bypass this rule. For a closer reproduction, the host invoked
the original terminal 107809 Poked handler, applied scripted player
damage through the original object, waited for removal and invoked
the gate Poked handler with the player.

The first run left the player far from the gate. It stalled. In the
trace pair, both runs accepted the terminal and opened the gate.
The synchronous check saw the old prisoner flag. With the player
far away no civilian gate response or second check was observed.
With the player placed nearby, civilians 101929–101931 received
the gate sound. A subsequent end check saw the updated flag and
success followed. This is why the original delayed callbacks matter.
No forced win or fallback timer was added. A save or route with
no responding prisoner still needs investigation.

The far and near runs use extra logging in a private Mission01.cpp.
The `gate` case uses the unmodified candidate script object. See
`build/dev259-ci/{gate,far,near}/run.log`. The active listener objects
in `dev258-listener.asm` and `dev259-listener.asm` show the type store
in SmartGameObj::On_Logical_Heard changed from STRH to STR at the
same stack offset, confirming the compiler probe in the real target.

## Final single-interaction runs

Both `single` and `earlier` used the integrated candidate script objects,
without the trace edits. Only the host entry point was replaced. In
`single`, the host invoked M13 area controller timer 9 after the intro.
In `earlier`, it invoked timer 6 instead, allowing the original script
to schedule the finale itself. Each crossed the score and movie boundary,
restored M01, invoked the terminal at frame 700, applied scripted damage
at 1100, positioned the player near the gate at 1125 and invoked the gate
once at 1130. Both got two M01 success notifications, closed one score
screen and selected M02 with an autosave request. Both processes exited
zero and released audio handles. The test supplied the player position
and interaction callbacks. It did not drive the full campaign by input.

Local reproduction files are `build/dev259-ci/routed.cpp`,
`link-routed.py`, `command-record.md` and `diagnostic-receipt.sha256`.
The tests reuse the sanitized Ninja tree in `build/dev258-ci/asan`.
The earlier host executable and original probe logs were retained
directly under `build/dev258-ci` before the incremental rebuild.
The two remote-interaction failures remain in the evidence.

## Build evidence

The 74 ASan/UBSan probes with leak detection, 1,690 Python contracts
and 583 canonical tests passed. All 697 ARM steps completed. The build
mapped 685 inputs including 635 original units with zero unmapped staged
inputs. The 18 manifest entries and 16 diagnostic files verified. The
installed Vita3K SELF matched the VPK. No launch or physical deployment.
The integrated host log is retained from dev211.

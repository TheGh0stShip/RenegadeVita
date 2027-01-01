# Campaign pilot

## Comparing the same checkpoint with continued play

For a fixed-step host run, try the [dev461 comparison](../../reports/DEV461_RANK_RECOVERY_AND_M02.md).

```sh
python3 tools/run_campaign_pilot.py M13 --missions 3 --step 33 --restarts 10 --checkpoint-goal 25 --observe-through-goal 27 --load-frames 120 --seconds 14400 --timeout 1100
```

The host saves after simulation consumes the checkpoint input.
The pilot continues on the next frame until the requested later
goal or the first failure. On success the host saves again. The runner
checks each save in a fresh process with no pilot input. The first
pair is `user/save/hostresume.sav` and its comparison file. The later
pair uses `hostafter.sav` and `hostafter.txt`. Its reload runs under
`after/` in a separate profile with a copy of the same ranks. The two
reload logs are `reload.log` and `after/reload.log`.

At the M02 dam the runner compares the player, objective table and key
ring from the two saves. It also checks the ordered live events. If the
pilot stops before the second goal, the first save still gets a cold
check and the overall run fails. The option requires fixed steps, no assistance
and a later goal in the same final mission. A cold pilot replay is a
separate run using the matching route suffix and prior ranks. The
pilot's own path and timers are local to its process.

## M02 dam routes

The campaign route checks for a replacement vehicle at the depot after
zone 400501. If the player is already driving, the pilot stays in that
vehicle. If the replacement is absent, it continues on foot. It gets
out at the dam before taking the path to the terminal. Only the original
mission script supplies vehicles.

For a fresh check of the terminal, run
`python3 tools/run_campaign_pilot.py M02 --easy --step 33 --checkpoint-goal 25 --observe-through-goal 27 --load-frames 20`.
On the dev528 campaign route these two saves bracket objective 203
and the grant of key six. The lower passage leads to the power plant.
Once the game reports objective 202 complete, the pilot returns through
the east lift. The scripts remove warning zones 405116 and 405117 when
the power goes off.

For a repeatable check of the two warnings on the upper road, run
`python3 tools/run_campaign_pilot.py M02 --easy --step 33 --route tools/campaign_pilot/checkpoints/M02-dam.route --checkpoint-goal 25 --observe-through-goal 27 --load-frames 20`.
This diagnostic route retains the older approach on foot and ends
after the second warning. Goal 25 here is the key grant. The two routes
use the same numbers for different checks.

[Dev460](../../reports/DEV460_ZONE_AND_RANK_RETRY.md) adds a host-only record for the player entering a zone.
For M02, run `python3 tools/check_m02_approach.py REFERENCE.log OTHER.log`
on unassisted logs. The comparison requires both 405116 and 405117 in one
attempt with completed objective 203, the same player, distinct positions
and ordered callbacks. A single checkpoint checks its requested marker
against the player in the save. Use the paired comparison for both zones.
Earlier logs without live callbacks cannot establish this result.

[Dev459](../../reports/DEV459_PROFILE_RECOVERY.md) checks the live
objective while a recovery path is active. An already satisfied goal
releases that path. The ordinary goal check still decides progression.
Distinguish an event that arrived late from one that was never recorded.

[Dev458](../../reports/DEV458_SAVE_IDENTITY.md) preserves the source
slot name on a saved start. The score screen uses the loaded mission,
so a later change to that slot cannot transfer its rank to a different
map. The standard runner still verifies that its input copy is intact.
The deliberate removal and replacement probes ran in separate profiles.

Plays a mission of the unmodified game through ordinary controller input, to
find out what stops a player. It reads engine state (positions, objectives,
enemies in sight, the original path solver) and answers with one controller
sample per frame. It collects useful pickups on
the way, sidesteps while shooting, holds its fire when a friend is in the line
of fire, and rides lifts. Where the path grid has a gap it looks for a walkable
way with the engine's own collision (`explore`). Without `--assist` it never teleports, changes health or grants
items; it never calls scripts. After a death or a failed mission it
can press Restart in the original popup (`--restarts N`);
otherwise a death or a failed mission ends the run and is reported.

The pilot releases the previous path and any pending solves when the
player enters, exits or switches vehicles. The next path uses the new
body’s shape. See the [M02 comparison](../../reports/DEV457_RESTART.md)
for the measured results and limitations.

    python3 tools/run_campaign_pilot.py M13 --step 33 [--step 16 --step 50] [--survey]

`port/developer/campaign_pilot.h` is the interface: `Campaign_Pilot_Start` with
the route text after the level is loaded, `Campaign_Pilot_Frame` once per frame
before input is read, `Campaign_Pilot_Stop` before the level is unloaded.
`DirectInput::Read` takes the sample through `Renegade_Set_Pad_Source`. Console
builds contain it only with `RENEGADE_VITA_DEVELOPMENT_CHECKPOINT`.

## Returning from the M02 power plant

Zone 400274 puts Havoc at the upper call point of the lift. The next
waypoint is on the lower floor. If the path grid cannot join them, a
directed walk first checks whether the two end points match the same
lift. The original game still moves the car. A regular walk and a
failed match keep their existing path search.

After the tram tunnel entrance at 401080, stay on the way to 401102.
A detour for a pickup near the side ledge held up one 16 ms replay for
over five minutes. The turn into 400193 starts the original scene.

## M03 · Taking the road above the base

Before the village, keep the three approach waypoints on the valley
bend free of optional pickup detours. Jump across the shallow end of
the pool. This shortens contact with Tiberium. The jump does not clear
the whole pool.

After the shore cannon and the final state of secondary objective 1004,
head straight for base entrance 1144628 with `direct`. The game’s
pathfinder takes the open road around the hillside. Zone 1144625 led
Havoc to the Tiberium cave, and the next zone, 1100014, had already
disappeared on the handheld. The route still goes through 1100005
and the construction yard before the keycard and mainframe. The last
leg to 2000817 also uses `direct` to avoid doubling back through the
submarine pen tunnel for supplies.

## Leaving an unreachable pickup

On an unassisted run the pilot returns to the current waypoint after
2.5 seconds of trying to collect an optional pickup without moving
0.6 metres. Movement in any direction counts, including a climb.
Combat, scenes and lift rides interrupt the wait. A slow frame can
add at most 0.1 seconds. The original time limit still bounds a
longer detour. A required key or scripted interaction remains a goal
until the game reports the result.

## Staying on the right deck in M04

Keep the prisoner conversation and the first key on a direct route.
An optional pickup below the cell deck can send the pilot back down
the lift. The waypoint across the ship uses a height of 6.5 so that
the arrival check cannot accept the deck at 3.0. Havoc must climb
the stairs and cross on the landing at 6.0.

## M05 western road

After clearing the debris by Hotwire’s house, walk along the open
side of the doorway before turning into zone 107478. Wait for the
game to complete objective 503 before leaving. Ignore optional pickups
on the approach and during the conversation and return trip through the
door. Resume normal collection on the road to zone 100007.

The bridge has a collision barrier. Visit the overlook and bridge, then
go back through the western road and the park. The route visits the
captive zones, follows the alley to the inn and goes upstairs for
supplies before talking to Deadeye. Both the bridge barrier and the
game’s own objective checks stay in place.

## M06 war room and laboratory

After the courtyard, follow the library and stairs to the war room.
Collect supplies along that line. Detours through the entrance door and
down the basement stairs can lead back to the same wall.

The war room computer drops a level 3 card. The end of its conversation
adds objective 603 even if Havoc walked away from the card. Keep the
normal approach and let the conversation finish. Before heading for the
lab, check the player's key ring with `take-key`. If the key is missing,
walk back to the card. If the card is gone and the key is missing, the
route cannot advance.

Descend to the lab floor before looking for supplies again. Once Sydney
joins Havoc, pass through zones 101572 and 101574 without detours into
the nearby rooms. The original script still controls her movement.

## M08 cliff and research gate

After 109604 the pilot used to turn back for three successive optional
health pickups. Short movements kept its standing-still timer from expiring.
Follow 109610, 100361, 109613, 109616 and 100008 with `direct` to stay
on the road. Resume normal pickup decisions at the wait for objective 803.
That wait checks the appearance of the objective, not its completion.

Compare attempts by zone entry. Count the attempts that reach 109604
separately from deaths in the cell block and yard. A successful bend
crossing alone does not show facility entry or a completed mission.

## M09 containment door

Once both keys are collected, goal 11 heads for the containment door.
`no-pickups` cancels optional supply detours for this leg. Normal navigation
and threat responses stay active. Optional pickups resume at the rotating door.

## Using the original difficulty menu settings

For the game's easy setting add `--easy` to a fresh host campaign run.
For example, `python3 tools/run_campaign_pilot.py M13 --easy --step 33 --missions 2 --seconds 2400`.
The runner checks the game's difficulty at each level start. A saved
start retains its own difficulty. This option is unavailable for the
tutorial and cannot be combined with `--assist`.

The internal dev526 handheld build accepts the one-shot request
`RVPL1 M13.mix unassisted easy` followed by a newline in
`ux0:data/renegade/user/config/dev-campaign-pilot-v1.txt`.
The original campaign selects the player stats and aim help for that
difficulty. The pilot does not replenish health, grant items or teleport.
Omitting just ` easy` preserves the existing unassisted request. Omitting
` unassisted` entirely selects the old assisted test mode.

## Following a climb on foot

On directed walks the pilot estimates the uphill slope from recent
grounded footsteps. The right stick gradually raises the view instead
of pointing at the ramp surface. On a descent it keeps the road ahead
in view. This leaves manual input, target tracking and driving unchanged.

## Moving through the M13 canyon

On the unassisted route, `direct` keeps the left stick on the waypoint
instead of diverting for pickups or sidestepping. During a direct wait the
pilot lets the scene play and ignores unseen enemies off the route. At the
repair stop it looks back at the previous waypoint between visible threats.
A change of target cannot restart a continuous sidestep on other routes.

For a vehicle crossing a wide script zone, `lane=-7` selects a point seven
world units along the negative direction of the longer horizontal axis of
the zone. The two M13 triggers use that offset to pass between the wrecks.
The original zone still has to register the player. The route does not
move a trigger or reposition the tank.

## Checking campaign progress

The runner checks the requested mission, assistance setting and retry
limit against every attempt, including the runs before a restart.
It checks the end of each level, saved campaign state, restored vitals
and inventory at the next level, and the final ranks. A run from M13
can request at most 12 missions. A later start has fewer available.

For a fixed-step comparison, repeat `--step` with distinct values. For
an uneven run, use one nominal step and a comma-separated sequence.

```bash
python3 tools/run_campaign_pilot.py M13 --missions 3 --step 33 \
  --steps 16,33,50,33,66,25,41,33 --seconds 4800 --restarts 3
```

Each value in `--steps` must be an integer from 1 to 200 milliseconds.
The sequence repeats during play. The log records the pattern per map
in `a31.campaign_pilot_steps_ms`. The per-map budget includes retries
and counts the actual simulation steps. The last complete step must
fit within the budget. The separate `--checkpoint-goal` reload runs
without the pilot at the fixed nominal step. A run from an assisted
save still depends on that setup, even when the current attempt uses
ordinary input.

Each run gets a fresh profile with separate save and configuration
directories. Use two missions to exercise a score screen, persist the
first mission's rank and reload it in the next mission.

```bash
python3 tools/run_campaign_pilot.py M08 \
  --binary build/host-a30-definitions/a31_m00_interactive_runtime \
  --step 33 --missions 2 --assist --restarts 0
```

The command returns failure if the engine fails or if a successful
campaign exit lacks the expected mission results, handoffs, rank reloads
or final rank file. A run ending before M11 stops at its last mission win.
That mission has no score screen until the next handoff. M11 also checks
the finale score, terminal state and return to the menu. The host can
skip movie playback at the provider boundary.

For the entire assisted sequence, start at M13 with `--missions 12`.
Check the assistance totals for every attempt, including failed ones.
Successful score persistence says nothing about whether a person could
complete that route unaided. Keep the generated profile and logs private.

### Checking the unassisted M01 handoff

Run from a fresh profile through the M02 arrival. The first command
continues into M02 and reports failure if M02 does not finish. The
second command checks just the first two wins and entry into M02.
Use the log path printed for the run and keep the profile beside it.

```bash
python3 tools/run_campaign_pilot.py M13 \
  --binary build/host-a30-definitions/a31_m00_interactive_runtime \
  --missions 3 --step 33 --restarts 3 --seconds 4800
python3 tools/check_m01_handoff.py path/to/run.log
```

The handoff check requires unassisted play, records retries separately
for M13 and M01, and checks primary objectives 106, 107, 108 and 113
on the winning M01 attempt. It verifies the saved rank file, both
score transitions, the engine's inventory and vitals checks, player
control and the first M02 route marker. It leaves the original run's
result unchanged. Keep the M02 outcome with the handoff result.

## Checking M02 from a dam save

Use a private copy of the pending 203 save taken after goal 8 of the
35-goal road segment, with 405118 next. The example uses a matching
native quicksave and both original reference files. The route for the
next mission must be beside the first one. Keep the generated files
and output private.

```bash
routes=$(mktemp -d)
sed -n '/^goto 405118 /,$p' tools/campaign_pilot/M02.route >"$routes/M02.route"
cp tools/campaign_pilot/M03.route "$routes/"
python3 tools/run_campaign_pilot.py M02 --missions 2 --step 50 --restarts 0 \
  --binary build/host-a30-definitions/a31_m00_interactive_runtime \
  --load-save native-before.sav --route "$routes/M02.route" --seconds 2700
```

Keep the full result, even on failure. Use the printed log path with
the profile beside it to test the transition separately.

```bash
python3 tools/check_m02_dam.py before.sav after.sav \
  --pending-copy native-before.sav --handoff-log path/to/run.log
```

The checker matches the starting file byte for byte, follows the dam
and rooftop objectives, both key checks, lift and win, then checks the
M02 rank, inventory, vitals and player control through the first M03
beach marker. It accepts the known disappearance of 400270 without
counting it as zone entry. A later M03 failure still fails the full run.

## Checking a checkpoint in a fresh process

To check the first M01 objective without assistance, run the beach
route from a new profile at each simulation step.

```bash
python3 tools/run_campaign_pilot.py M01 \
  --binary build/host-a30-definitions/a31_m00_interactive_runtime \
  --route tools/campaign_pilot/checkpoints/M01-beach.route \
  --step 16 --step 33 --step 50 --restarts 0 --checkpoint-goal 2 --load-frames 600
```

Goal 1 enters zone 116380. The mission script adds primary objective
106 after the opening conversation. Goal 2 requires its pending status.
The separate reload process compares the saved objective, inventory
and vitals before checking survival. This short route is for host
checkpoint testing only. The default M01 route still plays from spawn
to the mission ending.

For M03, use a copy of the initial beach autosave from the M02 handoff.
Reaching a position on the beach can precede the opening conversation's
completion. This route waits for primary 1000 to become pending and
then verifies its saved state in another process.

```bash
python3 tools/run_campaign_pilot.py M03 \
  --binary build/host-a30-definitions/a31_m00_interactive_runtime \
  --load-save beach-autosave.sav --route tools/campaign_pilot/checkpoints/M03-beach.route \
  --step 16 --step 33 --step 50 --restarts 0 --checkpoint-goal 1 --load-frames 600
```

Use a one-based goal number from the route's `goal_done` log. For example,
this runs past the M08 prison yard to waypoint 100361 and checks 6,363
idle frames after load.

```bash
python3 tools/run_campaign_pilot.py M08 \
  --binary build/host-a30-definitions/a31_m00_interactive_runtime \
  --step 33 --assist --restarts 0 --checkpoint-goal 12 --load-frames 6363
```

The writer must reach the requested goal and save through the original
game manager. The snapshot is taken at the end of that simulation frame.
The pilot can start or complete more than one goal in a frame. Inspect
the last events at that timestamp when selecting the remaining route.
The second process runs without the pilot or assistance.
It checks the archive, saved state, player and survival through the last
frame. The save must stay byte-identical. Review `run.log`, `reload.log`
and the private `user/save/hostresume.*` files together. A failure can
mean that an idle player died. Check the last frame and inventory
differences before attributing a failure to the reader.

For an in-vehicle checkpoint, add `--require-vehicle`. The player must
occupy the same vehicle and seat when the new process loads the save.
The test checks the driver role, human ownership, seated state and
control flag. A zero vehicle ID or missing seat record fails the check.
Use a rebuilt host binary that emits `a31.resume_seat`. The periodic
`a31.resume_vehicle` samples show later changes separately. The player
may leave the vehicle during the idle interval. The
[M02 road test](../../reports/campaign/M02_READINESS.md)
uses the original mission vehicle and no assistance.

```bash
python3 tools/run_campaign_pilot.py M02 \
  --binary build/host-a30-definitions/a31_m00_interactive_runtime \
  --step 33 --restarts 0 --checkpoint-goal 11 --require-vehicle
```

For a single map use zero restarts. The supported goal range is
1–128 and the idle interval is 1–36,000 frames (default 600). An assisted
setup remains assisted evidence even when the reload uses no assistance.

For a `goto` checkpoint, the runner now rejects a missing destination.
The pilot may continue past a one-shot zone that has already disappeared.
That event alone cannot verify arrival. The check applies to the
requested checkpoint, leaving earlier goal outcomes in the log for review.

During death-menu restarts, the host runs the clock in real time while
the original game waits. Runs with the same step can diverge after a
restart. Compare the first differing sample and retain every failed run.

To continue from a saved point, use `--load-save FILE --route TAIL.route`.
Supply the remaining goals for that map. The runner copies the input to
`user/save/pilotstart.sav` in a fresh profile and checks its actual level.
For a run through the score screens, put subsequent maps' route files
beside the tail and use `--missions N`. Only the first map may restore the
file. Later maps must start through their own campaign handoffs.

### Save after a campaign handoff

Start with an empty profile and use `--missions` with `--checkpoint-goal`
to save on the **last** map. Earlier maps must finish and write their
ranks. In this example M13 must finish, then the pilot saves on M01
after goal 2. A retry starts that map again and keeps its previous
attempts in the log. The reload uses M01 without a pilot.

```bash
python3 -B tools/run_campaign_pilot.py M13 --missions 2 \
  --binary build/host-a30-definitions/a31_m00_interactive_runtime \
  --step 33 --seconds 6000 --restarts 4 --checkpoint-goal 2 \
  --load-frames 120 --output build/campaign-pilot/m01-terminal
```

The runner checks each map's death total against its accepted retries.
A truncated log cannot omit a retry and still claim the same result.
Check the final attempt, prior score screens, rank file and cold
reload before using the save. A checkpoint leaves the final map
unfinished. A run can still end early through ordinary player death.

When continuing an earlier run from M13, `--load-save FILE --carry-ranks`
copies the original `user/config/mission-ranks-v1.cfg` next to
`user/save/`. Every preceding mission must appear once in campaign
order with a rank from 1 to 5. The new profile must retain the same
values. No other configuration files are copied. Keep the source log
and save digest with the continuation. The ranks alone cannot prove
that a starting file came from an unassisted run.

Use zero restarts with a starting save. On a multi-map route, put the
later maps' complete route files beside the first path supplied to
`--route`, even when that path is a symlink.

### Compare two points from the same save

Use `--load-save` with `--checkpoint-goal` and zero restarts. With
`--missions N`, the save supplies the first map and the goal number
refers to the **last** map. Each intervening score screen and handoff
must complete normally. For example, to finish M01 from a private
terminal save and verify the driver seat on M02, put the M01 tail
and the complete `M02.route` in the same directory. Use `--carry-ranks`
if the original profile has the required M13 rank.

```bash
python3 -B tools/run_campaign_pilot.py M01 --missions 2 --restarts 0 \
  --binary build/host-a30-definitions/a31_m00_interactive_runtime \
  --load-save "$M01_SAVE" --carry-ranks --route "$TAIL_DIR/M01.route" \
  --step 33 --seconds 5400 --checkpoint-goal 11 --load-frames 120 \
  --require-vehicle --output build/campaign-pilot/m02-driver
```

The host finishes the selected goal's input frame before writing
`user/save/hostresume.sav`. It cannot begin the next goal in that
frame. The runner checks the starting copy and original restore
events, then loads the new checkpoint in a separate process without
a pilot. Rebuild the host binary after updating the runner.

The player ID and key ring must match the corresponding save at
each restore and write. A new map can start with a different player.
A timeout, a failed mission during the cold interval or an inventory
mismatch fails the run even if the writer exits with status zero.
Check the final run verdict and the runner's exit code.

For example, set `M02_SAVE` to an occupied road save from the goal 11
command above or from your own matching player build. Run both tests.

```bash
exit_test=(python3 tools/run_campaign_pilot.py M02
  --binary build/host-a30-definitions/a31_m00_interactive_runtime
  --load-save "$M02_SAVE" --route tools/campaign_pilot/checkpoints/M02-exit.route
  --step 16 --step 33 --step 50 --load-frames 120)
"${exit_test[@]}" --checkpoint-goal 1 --require-vehicle --output build/campaign-pilot/seated &&
  "${exit_test[@]}" --checkpoint-goal 2 --output build/campaign-pilot/on-foot
```

Goal 1 must retain the driver in this example. For goal 2, check that the
initial status is occupied, `goal_done 2 exit` follows the wait, and
`a31.resume_moment` in `reload.log` reports `vehicle=0/0`. The word `exit`
alone also succeeds for an already dismounted player. See the
[M02 measurements](../../reports/campaign/M02_READINESS.md).
Keep saves, state snapshots and run logs out of Git.

## Assisted runs

`--assist` keeps health, armour and ammunition full and gives all weapons and
key cards at the start of each mission and after each restart. When a goal
blocks twice it teleports next to the target, and if that does not help it
skips the goal. The game refuses a key card the player already holds, and
scripts wait for the pickup, so within 5 m of a card its key is withheld until
the card is taken or left behind. A `keys-not` directive excludes the
listed keys from grants throughout the route. M02 excludes keys 1 and 6.
The pilot checks the dam terminal's objective and key grant, then has
to collect the rooftop card or receive the scripted fallback.
Each use is logged as `assist ...`. A teleport marks a place where a player may be stuck. Scripts,
objectives and damage dealt are never touched. Report assisted and unassisted
results separately. A host win shows that the engine reached the mission
result under those conditions. Player controls, visuals, audio and physical
device stability need their own checks.

The `restored` total is the rounded sum of health and armour points
replaced for the player and occupied vehicle. Ammunition is handled
separately. Do not interpret the number as a count of interventions.

## Tutorial regression

Run three independent starts without assistance or restarts from the
repository root. The host runtime and the local retail data must be present.

```bash
python3 tools/run_campaign_pilot.py M00 \
  --binary build/host-a30-definitions/a31_m00_interactive_runtime \
  --step 16 --step 33 --step 50 --seconds 3100 --restarts 0
```

Pass the three printed log paths to the English tutorial check.

```bash
python3 tools/check_tutorial_pilot.py path/to/16/run.log path/to/33/run.log path/to/50/run.log
```

It checks a single unassisted route per file, the order of the goals,
six lift movements, one health lesson, selected introduction messages,
objective 6 moving from status 3 to 0 to 1, zero deaths and the engine
result. The jump, barracks and refinery triggers remove themselves. A
missing target is accepted only after its lesson message. The text checks
require English output. Keep the run command with each log. The log
omits route tolerances and the variable timing sequence, so this check
cannot verify those settings or distinguish duplicate input files.
Checkpoint fragments and assisted runs have separate evidence. A pass
cannot establish that all speech played.

For the [dev443 timing variation](../../reports/campaign/CLAUDE_INTEGRATION_REVIEW.md),
replace the three step options with
`--step 33 --steps 16,33,50,33,66,25,41,33 --random-start 11`.
Lift steering can count a reached `at` or `jump` point immediately before
a `ride` on the correct floor. Directed jumps defer optional pickups.

## Soldiers who slide

`--slides` compares, on the host, how fast each soldier moves over the ground
with what his animation shows. More than 10 frames at over 0.5 m/s in a standing
animation give a line `slide watch: begins` and one with `ends`: the soldier, his
scripts, his state, the animation and, for someone carried by a film, the
animation the film gave him. `--slide-trace -1` adds every change of state of
those a film carries, `--slide-trace ID` of one soldier. Idle movements come at
random: `--random-start N` begins elsewhere in the random numbers, and
`--steps 33,50,33` gives uneven frame times. Example, the opening film of M13:

    python3 tools/run_campaign_pilot.py M13 --seconds 44 --slides --slide-trace=-1 --random-start 31677

## Routes

`Mxx.route` holds one goal per line in the form
`verb target [limit=SECONDS] [value=N] [direct | no-pickups] # note`.
Both modifiers cancel any pending optional pickup and defer new ones until
a goal without either modifier. `direct` also keeps the pilot on course in
unassisted play. `no-pickups` leaves combat decisions alone. Either way,
the pilot can walk onto an item or follow an explicit pickup goal.
A target is an object ID, a preset name or a script name; a name means the
nearest match. A goal that is not reached within its limit (120 s by default)
is reported as `goal_blocked` and tried again up to four times: from where it
started, after clearing the enemies nearby, and by two detours. When hurt it
collects health and armour close to its way. After that the
route ends as blocked. While it waits for something, the player goes after
enemies within 60 m. In a vehicle that stays stuck, the player gets out and walks.

Without help the player stands and shoots at a gun that can reach him while the
gun loses health and he does not, leaves alone what his weapons cannot break,
walks through Tiberium without stopping, and fetches ammunition when little is
left. In a tank the view follows the hull and the stick moves the crosshair, so
the player turns the tank towards tanks, launchers and fixed guns.

| Verb | Done when |
| --- | --- |
| `goto T` | the player stands in the zone, or within `value` metres of the object |
| `enter-for T value=N` | approach one of several entrances. The marker must retire and objective N must be pending or accomplished. A sibling entrance may have triggered the group earlier. |
| `at X Y Z` | the player is within `value` metres of the point |
| `board T` / `exit` | the player sits in the vehicle / is on foot |
| `kill T` | the object has no health left or is gone; a building is attacked through its master control terminal |
| `take T` | the pickup is gone; the player walks onto it and jumps when it lies higher |
| `take-key T value=N` | the player holds key N (1–30). Approach the card if present. A missing card alone cannot complete this goal. |
| `jump X Y Z` | as `at` (within 1 m by default); the player turns to the point, runs and jumps, for the top of a crate |
| `use T` | the action key was pressed on the object |
| `with T` | the companion is within `value` metres (8); after 10 s the player walks back for them |
| `escort T` | the living companion remains present and the zone with ID `value` is gone; until then the player stays beside T and enters the zone once T waits near it |
| `rally T value=Z` | the player and living companion T are both inside zone Z. The pilot returns to the zone if displaced. Only the original mission script can award a win. |
| `ride Z` | the lift has carried the player to height Z |
| `unaided` / `aided` | at once; switches the help off or on in assisted runs, for scenes that need Havoc hurt or disarmed |
| `keys-not N M` | excludes keys N and M from automatic grants and loans in assisted runs |
| `grant-key N` | at once; gives key N in assisted runs, for use after a pickup that may have failed |
| `wait value=S` | S seconds have passed |
| `until-present T` / `until-gone T` | such an object exists / no longer exists |
| `until-objective ID` / `until-objective-done ID` | the objective exists / is accomplished |
| `until-objective-pending ID` | the objective exists and its current status is pending |
| `until-secondary-final ID` | a secondary objective has succeeded or failed. The log retains the actual outcome. A hidden, pending, missing or primary objective cannot satisfy this wait. |
| `disable T value=N` | From the current position, focus on terminal T while objective N is pending. Only the game's accomplished status completes this goal. A missing terminal alone never counts. |

M08 checks for key 2 before entering the prison gate. The pilot then
crosses zone 100349 and checks that 802 is pending and 801 is complete.
The original script can update both objectives after death. Verify all
three goal completions on the same living attempt before counting a
successful exit. At the great lift, check for the approach, boarding,
`lift_moves model=BIG_ELEV`, the ride to −78 and exit through 109602.
An assisted teleport to the exit would bypass this check.

`--survey` lists every scripted object, zone and spawner with its parameters.

Where a walker gets lost, two questions help to place `at` points:

- `--paths "X,Y,Z;X,Y,Z;..."` asks the path solver for every pair, once without
  a key card, with card 1, 2 and 3, and with all of them. Each answer is five
  digits: 1 solved, 2 no sector at the start, 3 none at the goal, 4 no way.
  The path data of the levels has gaps that can be walked, such as the outside
  stairs of the ship in M04 and the valley behind the beach in M03.
- `--floors X0,Y0,X1,Y1,STEP,TOP,BOTTOM` lists the heights a soldier can stand
  on under a grid. `*` marks a place without room for one.

Two more for companions that stay behind:

- `--walkers NAME` logs every two seconds where soldiers of that preset are,
  where they want to go, whether they give way to another one, and who is near.
- `--walk "PRESET;X,Y,Z;X,Y,Z;..."` sends a new soldier to the first point from
  each of the others, one after the other, 20 seconds each. `*PRESET` repeats
  the order every second, as some mission scripts do. A path along a waypath can
  cut the corner of a wall, and a single order then never ends: in M04 from
  (9.8,-12.9,-9) to (-8.57,-0.72,-9).

The host also logs `death` lines: who died where, and by whose hand.

## Log

Lines start with `A4 campaign pilot: t=GAMETIME pos=X,Y,Z`: `goal_begin`, `goal_done`,
`goal_blocked`, `objective`, `engage`, `hurt`, `stuck`, `path_failed`, `explore`,
`trail_lost`, `lift_left`, `no_effect` (shots that hurt nobody, so another place is tried), a
`status` line every ten seconds, and the reason for the end. `ladder_on` and
`ladder_done` give the time since the foot of the ladder and the number of
presses, `lift_moves` and `lift_exit` follow a lift, `go_round` names the wreck
or vehicle that is being passed.

`killed` with `threat` lines names whoever stood near the player when he died:
distance, health, reach of the weapon, how much the player could do against it,
and speed (an enemy vehicle kills whoever it touches at speed). `duel` explains
every two seconds why a fight has no effect yet: line of sight, aiming error,
a friend in the way or an empty clip. `dodge` is a step out of a vehicle's way.

`hint "..."` and `message "..."` are the help texts and the captions
as the player gets them.

`stop seconds=S reason=R` reports each stop longer than 0.2 s, and `pace` sums
up a mission: seconds walking and standing (waiting for a path, for the
mission, in a fight, on a ladder, held up by an obstacle, at the goal), number
of stops, metres, mean speed and the speed that was possible.

`--missions N` goes on through the original score screen into the next missions.
`Campaign_Pilot_Enter_Level` puts a mission started from the menu into the
original campaign flow, so that a console session goes on the same way.

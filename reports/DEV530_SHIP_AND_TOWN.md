# Dev530 · The ship’s stairways and the way into town

December 31, 2026 · Internal development build

The paired handheld completed [M02 on dev529](DEV529_LIFT_AND_PARK.md)
and entered M03 through the original score screen and briefing. The
changes below affect the optional waypoint pilot on M04 and M05.
They leave the player controls, collision, inventory and mission
scripts unchanged.

## M04 · Cargo ship

On the original route the pilot left the cell deck to look for
supplies below it. Havoc returned to the cargo hold and died on that
attempt. The [new route](../tools/campaign_pilot/M04.route) stays on
the cell deck through the conversation, key pickup and door. It visits
supplies on the way to the stairs.

A second problem arose on the crossing near the captain. The arrival
check allows just under three metres of vertical separation. A trial
route accepted the port landing from the deck below. Havoc spent
116 seconds trying to reach the next stair. The new target height
of 6.5 keeps the actual landing at 6.0 within reach while excluding
the lower deck at 3.0. In the 33 ms run he crossed from the starboard
landing to the top of the port stairs in 6.31 seconds.

## M05 · Hotwire’s house

The old route aimed straight at zone 107478 from the debris outside
Hotwire’s house. The pilot kept trying to enter through a wall.
[Two short waypoints](../tools/campaign_pilot/M05.route) now line up
with the doorway. The route also follows the corners by the resistance
house and along the road to the park.

In matched 33 ms starts the debris cleared at 98.27 seconds. On the
old route Havoc entered the zone at 171.24 seconds. On the new one
he entered at 99.79 seconds. The original script marked objective
503 complete at 178.01 and 106.55 seconds respectively.

## Host results

These are fresh Easy starts with the unassisted pilot. The limited
search tries three locations per update as on the handheld. The
standard host search tries 500. Times are elapsed game seconds.

| Step and search | M04 | M05 |
| --- | --- | --- |
| 33 ms limited | Won in 726.62 s | Won in 1005.87 s |
| 50 ms limited | Won in 705.25 s | Won on attempt three |
| 17–35 ms variable, limited | Won in 677.45 s | Failed |
| 16 ms limited | Failed | Failed |
| 33 ms standard | Won in 716.68 s | Failed |

Two linked runs finished M04, one with 33 ms steps and one with
variable steps. Neither finished M05 in seven attempts. A shorter
doorway approach alone does not resolve that failure. The 50 ms
M04 run also had repeated collisions below decks. Both missions
need handheld review.

The [route tests](../tools/test_campaign_pilot_routes.py) cover the
cell deck, port landing and doorway. All 123 focused tests passed.

## Private build checks

The canonical build verified 1,954 staged files, reused the retained
dev318 host validation and ran 609 checks with one skip. All 22
recorded input hashes matched after the build. The ELF and packaged
executable passed 20 identity checks. All nine installed Vita3K
files matched the VPK. Vita3K remained closed. The private package
includes the owner’s local fonts and is excluded from publication.

| Artifact | SHA-256 |
| --- | --- |
| ELF | `07c80de3a8abf04cbac80dd81c383b77d5a6167d3eb47638404507c7d831895d` |
| eboot.bin | `fd2e3e44eb04b13256323a6947fdc76503adae050544eb966b382c791fec51b7` |
| VPK | `f6a92ade88fde384ca46f50fcfbb91df3a68ae626b9b4a35469413dd2b9e0414` |

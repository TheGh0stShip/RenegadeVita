# Campaign co-op review

January 1, 2027. Source investigation for dev553. Campaign co-op remains unavailable.

The original engine supplies a useful foundation. `Get_A_Star` chooses the nearest human soldier and `Is_A_Star` accepts human soldiers. The campaign startup in `commando/gameinitmgr.cpp` initializes single-player transport and `cGameDataSinglePlayer` limits the session to one player. The mission branch of `cGod::Think` creates the first player's body and attaches the opening script to it. Supporting additional humans requires an explicit campaign session design.

An ARM preprocessing audit examined the thirteen tutorial and campaign source units with the candidate's actual compiler definitions. Macro expansion matters because `Toolkit.h` defines `STAR` using the nearest human. The expanded units contain 1,071 nearest-human calls, 165 human checks, 35 mission completion calls, 59 key grants, 28 key checks, 468 conversation starts, 10 control changes, 13 cinematic freezes and 18 camera look commands. These are call sites, not proof of faults or executed behavior. They identify interactions needing tests.

The nearest human can change during a conversation or mission sequence. A co-op implementation needs to bind a participant for each sequence and define how shared objectives, keys, inventory grants and completion reach both players. It must preserve the original engine and script ownership.

## Admission checks

- Start a campaign map with two original WWNet clients and bind each client to its own soldier. Retain server ownership of scripts and mission progression.
- Replicate objective changes, HUD notices and mission completion to both clients. Confirm a distant second player cannot redirect a scripted exchange.
- Define keys and mission inventory as shared or individual, then test doors and item grants against that rule.
- Test conversations and cutscenes with players separated, either player entering first, and a disconnect during a sequence. Restore control and camera state on both clients.
- Define death, respawn and checkpoints. Save and reload without duplicating actors, grants or completion events.
- Test mission transitions and join refusal. Mid-mission joining needs an explicit state synchronization design before it can be offered.
- Verify memory and frame time on PS Vita and PSTV with two players and representative missions.

LAN bots use the existing C&C and Practice session paths. Their menu does not enable campaign co-op. This review establishes work and validation requirements for a future controlled prototype.

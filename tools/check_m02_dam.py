"""Compare original M02 saves across the dam event and optional device round trips."""
import argparse
from dataclasses import dataclass
from pathlib import Path
import re
import struct

if __package__:
    from . import tutorial_checkpoints as saves
    from .check_m01_handoff import PILOT, RANK, START, require_order
else:
    import tutorial_checkpoints as saves
    from check_m01_handoff import PILOT, RANK, START, require_order


# Current original save writers in combat/combatsaveload.cpp, combat.cpp,
# gameobjmanager.cpp and CombatChunkID.h. References are 32-bit save tokens.
GAME_OBJECT_MANAGER = 916991654
COMBAT_MANAGER = GAME_OBJECT_MANAGER + 1
THE_STAR = 916991712
OBJECTS = 916991653
SOLDIER = saves.CHUNKID_COMBAT + 0x100 + 14
OBJECT_DATA = 0x00100101  # wwsaveload/persistfactory.h
# The parent chain from Soldier through Smart, Armed, Physical and Damageable
# to ScriptableGameObj. Its referenceable token identifies the selected player.
SCRIPTABLE = (909991656, 910991119, 418001841, 910991155, 207011212)
REFERENCEABLE = 627001124
REF_VARIABLES = 913991844  # combat/reflist.h
REF_POINTER, REF_TARGET = 3, 4
BASE_PARENT, BASE_VARIABLES, INSTANCE_ID = 627001122, 910991407, 3
SOLDIER_VARIABLES, KEY_RING = 909991657, 15
DAM_KEY = 1 << 6


@dataclass(frozen=True)
class Progress:
    player: int
    keys: int
    objectives: dict


def inspect(data):
    """Read the actual player, never the first soldier or a nearby item."""
    info = saves.parse_save_bytes(data)
    if info["map"].lower() != "m02.lsd" or not info["objectives"]:
        raise ValueError("Expected an M02 save with original objectives")
    objectives = {row["id"]: (row["type"], row["status"]) for row in info["objectives"]}
    uid, keys = player_keys(data)
    return Progress(uid, keys, objectives)


def player_keys(data):
    """Follow the shared Combat player reference in any campaign save."""

    def descend(span, *path):
        for wanted in path:
            matches = [(a, b) for kind, a, b in saves.chunks(data, *span, "campaign player")
                       if kind == wanted]
            if len(matches) != 1:
                raise ValueError(f"Missing or ambiguous player chunk {wanted}")
            span = matches[0]
        return span

    def field(span, tag):
        values = [v for kind, v in saves.micro_chunks(data, *span, "campaign player") if kind == tag]
        if len(values) != 1 or len(values[0]) != 4:
            raise ValueError(f"Invalid campaign player field {tag}")
        return struct.unpack("<I", values[0])[0]

    combat = descend((0, len(data)), saves.LEVEL_DATA, saves.CHUNKID_COMBAT)
    target = field(descend(combat, COMBAT_MANAGER, THE_STAR, REF_VARIABLES), REF_TARGET)
    if not target:
        raise ValueError("No active campaign player")
    objects = descend(combat, GAME_OBJECT_MANAGER, OBJECTS)
    player = None
    for kind, start, end in saves.chunks(data, *objects, "campaign objects"):
        if kind != SOLDIER:
            continue
        soldier = descend((start, end), OBJECT_DATA)
        scriptable = descend(soldier, *SCRIPTABLE)
        ref = descend(scriptable, REFERENCEABLE, REF_VARIABLES)
        if field(ref, REF_POINTER) != target:
            continue
        if player is not None:
            raise ValueError("Ambiguous campaign player reference")
        uid = field(descend(scriptable, BASE_PARENT, BASE_VARIABLES), INSTANCE_ID)
        keys = field(descend(soldier, SOLDIER_VARIABLES), KEY_RING)
        player = (uid, keys)
    if player is None or not player[0]:
        raise ValueError("Missing campaign player")
    return player


def verify(before, after, pending_copies=(), completed_copies=()):
    """A paired fixture check, not a general test for mission completion."""
    # Mission02.cpp sends 203 accomplished and grants key 6 to STAR.
    if before.objectives.get(203) != (1, 0) or before.keys & DAM_KEY:
        raise ValueError("Expected pending primary 203 without key 6")
    expected = dict(before.objectives)
    expected[203] = (1, 1)
    if after != Progress(before.player, before.keys | DAM_KEY, expected):
        raise ValueError("Expected only primary 203 and key 6 to change")
    for stage, original, copies in (("pending", before, pending_copies),
                                    ("completed", after, completed_copies)):
        for copy in copies:
            if original != copy:
                raise ValueError(f"Player, key ring or objectives differ in {stage} copy")


def verify_scientist(before, after):
    """Compare the two saves immediately around the scientist sequence."""
    if (before.objectives.get(201) != (1, 0) or before.objectives.get(203) != (1, 1)
            or 205 in before.objectives or not before.keys & DAM_KEY or before.keys & (1 << 1)):
        raise ValueError("Expected primary 201 pending, 203 accomplished, key 6, no key 1 and no 205")
    # Mission02.cpp restores control and sends (201, 1) and (205, 0).
    expected = {**before.objectives, 201: (1, 1), 205: (1, 0)}
    # The delayed Level_01_Keycard grant and the rooftop pickup can both
    # supply key 1. The two files alone cannot distinguish these paths.
    if after != Progress(before.player, before.keys | (1 << 1), expected):
        raise ValueError("Expected 201 accomplished, 205 added pending and key 1 acquired")


def verify_handoff(log, ranks):
    """Verify the 27-goal dam continuation only through the first M03 marker."""
    lines = log.splitlines()
    rank = re.fullmatch(rb"RVRANK1\nCOUNT 1\nM02 ([1-5])\nEND\n", ranks)
    starts = [i for i, line in enumerate(lines) if line.startswith(START)]
    if not rank or len(starts) != 2 or any(
            "Renegade mission ranks: user-config" in line or
            line.startswith("a31.campaign_pilot_restarted=") or
            (line.startswith(PILOT) and " assist " in line) for line in lines):
        raise ValueError("Expected an unrestarted dam run with one saved M02 rank")
    first, second = starts
    if (lines[first] != START + "M02.mix goals=27 class=UNASSISTED" or
            not re.fullmatch(re.escape(START) + r"M03\.mix goals=[1-9]\d* class=UNASSISTED", lines[second])):
        raise ValueError("Wrong mission, route or assistance class")
    route = "a31.campaign_pilot_route_loaded=true"
    if lines[first + 1:first + 2] != [route] or lines[second + 1:second + 2] != [route]:
        raise ValueError("Expected both pilot routes to load")
    require_order(lines, [
        RANK + "true,count=0,error=0", "a31.campaign_checkpoint_present=true",
        "a31.campaign_resume_archive_admitted=true", "a31.campaign_checkpoint_restored=true",
        route, "a31.stage=campaign_original_score_movie_level_handoff",
        "a31.campaign_handoff_original_end_game=true", "a31.campaign_handoff_next_archive=M03.mix",
        "a31.campaign_handoff_state_saved=true", "a31.campaign_pilot_handed_off=true",
        "A3.1 original M02.mix pilot runtime: PASS", RANK + "true,count=1,error=0",
        "a31.campaign_handoff_state_restored=true", "a31.campaign_handoff_inventory_restored=true", route,
    ])
    section = lines[first:second]
    require_order(section, ["a31.campaign_pilot_deaths=0", "a31.campaign_pilot_mission_won=true",
                            "a31.stage=campaign_original_score_movie_level_handoff"])
    vitals = [line for line in section if line.startswith("a31.campaign_handoff_vitals ")]
    if len(vitals) != 1 or not vitals[0].endswith(" restored=1"):
        raise ValueError("Missing M03 vitals")
    # The pilot stops sampling objectives on the win frame. The original
    # win and score transition are required, not a synthetic final 205 row.
    events = []
    for line in section[:section.index("a31.campaign_pilot_deaths=0")]:
        match = re.fullmatch(r"A4 campaign pilot: t=\S+ pos=\S+ (.*)", line)
        if not match:
            continue
        event = match[1]
        if event.startswith(("objective id=201 ", "objective id=203 ", "objective id=205 ")):
            events.append(event)
        elif event.startswith(("goal_done 6 ", "goal_done 21 ", "goal_done 25 ", "goal_done 26 ")):
            events.append(event.partition(" seconds=")[0])
        elif event.startswith("mission_won "):
            events.append(event.split(" health=")[0].rstrip())
        elif event.startswith("goal_target_absent ") and event != "goal_target_absent target=400270":
            raise ValueError("Unexpected absent M02 waypoint")
    if events != [
            "objective id=203 type=1 status=0", "objective id=201 type=1 status=0",
            "objective id=203 type=1 status=1", "goal_done 6 take-key 1111116",
            "objective id=205 type=1 status=0", "objective id=201 type=1 status=1",
            "goal_done 21 take-key Level_01_Keycard", "goal_done 25 ride 23.1",
            "goal_done 26 goto 400194", "mission_won goal=27/27 wait"]:
        raise ValueError("Missing or out-of-order dam, rooftop, lift or win evidence")
    controlled = False
    for line in lines[second + 2:]:
        if line.startswith("a31.campaign_pilot_mission_won=") or line.startswith(PILOT + "end reason="):
            break
        if line.startswith(PILOT + "t="):
            if " status goal=1/" in line and " control=1 cinematic=0 " in line:
                controlled = True
            if " goal_done 1 at -91.5 -98.0 -0.3 seconds=" in line:
                if controlled:
                    return int(rank[1])
                break
    raise ValueError("Missing M03 control and beach arrival")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("before", type=Path)
    parser.add_argument("after", type=Path)
    parser.add_argument("--pending-copy", type=Path, action="append", default=[])
    parser.add_argument("--completed-copy", type=Path, action="append", default=[])
    parser.add_argument("--scientist", type=Path, nargs=2, metavar=("BEFORE", "AFTER"),
                        help="also compare two later M02 saves bracketing the scientist sequence")
    parser.add_argument("--handoff-log", type=Path,
                        help="M02 --missions 2 run.log from the pending save or one of its verified copies")
    args = parser.parse_args()

    def load(path):
        return inspect(saves.read_regular(path)[0])

    try:
        before, after = load(args.before), load(args.after)
        verify(before, after, map(load, args.pending_copy), map(load, args.completed_copy))
        if args.scientist:
            entry, exit_save = map(load, args.scientist)
            if entry.player != after.player or entry.keys != after.keys:
                raise ValueError("Scientist checkpoint differs from the dam player or keys")
            verify_scientist(entry, exit_save)
            print(f"PASS M02 scientist save pair, {len(entry.objectives)} to {len(exit_save.objectives)} "
                  "objectives, 201 accomplished, 205 pending, key 1 acquired and key 6 retained")
        if args.handoff_log:
            user = args.handoff_log.parent / "user"
            seed = saves.read_regular(user / "save/pilotstart.sav")[0]
            if not any(seed == saves.read_regular(path)[0] for path in [args.before, *args.pending_copy]):
                raise ValueError("Handoff did not use one of the supplied pending saves")
            rank = verify_handoff(args.handoff_log.read_text(errors="replace"),
                                  (user / "config/mission-ranks-v1.cfg").read_bytes())
            print(f"PASS unassisted M02 from the dam, rank {rank}, M03 control and beach marker. "
                  "M03 completion was not checked.")
    except (ValueError, OSError) as exc:
        parser.error(str(exc))
    print(f"PASS M02 player {before.player}, {len(before.objectives)} objectives, "
          f"primary 203 pending to accomplished, key 6 acquired, "
          f"{len(args.pending_copy)} pending and {len(args.completed_copy)} completed copies matched")


if __name__ == "__main__":
    main()

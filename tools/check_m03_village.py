"""Check the objective table and saved script state around M03 village objective 1002."""
import argparse
from pathlib import Path
import struct

if __package__:
    from . import tutorial_checkpoints as saves
else:
    import tutorial_checkpoints as saves


# CombatChunkID.h, combat/scripts.cpp and scripts/scripts.cpp. ScriptImpClass
# writes its registered fields in a 'csav' chunk, in registration-list order.
SCRIPTS = 916991659
ENTRY, HEADER, DATA = 131001134, 131001135, 131001136
AUTO = 0x63736176
CONTROLLER = b"M03_Objective_Controller\0"

# Original game object list, soldier, inherited state and inventory chunks.
# These are the nested chunk IDs in the M03 village pair. Never search the
# raw payload for an ID, since other objects can hold the same definition.
ACTOR = (saves.LEVEL_DATA, saves.CHUNKID_COMBAT, 916991654, 916991653,
         262414, 1048833, 909991656, 910991119)
BASE = (418001841, 910991155, 207011212, 627001122, 910991407)
BAG, SELECTION, ITEMS, ITEM, VARIABLES = 418001843, 921991503, 921991504, 921991505, 910991544
FIELDS = (26, 18, 19)


def inventory(data, owner, selected):
    """Match the player instance in the sidecar before comparing its seven rows."""
    def descend(span, path):
        if not path:
            yield span
            return
        for tag, start, end in saves.chunks(data, *span, "M03 inventory"):
            if tag == path[0]:
                yield from descend((start, end), path[1:])

    def one(spans):
        spans = iter(spans)
        match = next(spans, None)
        if match is None or next(spans, None) is not None:
            raise ValueError("Missing or ambiguous M03 inventory chunk")
        return match

    def integers(span, tags):
        fields = {}
        for key, value in saves.micro_chunks(data, *span, "M03 inventory"):
            if key in tags:
                if key in fields or len(value) != 4:
                    raise ValueError("Malformed M03 inventory field")
                fields[key] = struct.unpack("<i", value)[0]
        if len(fields) != len(tags):
            raise ValueError("Missing M03 inventory field")
        return [fields[tag] for tag in tags]

    actors = descend((0, len(data)), ACTOR)
    player = one(actor for actor in actors if integers(one(descend(actor, BASE)), (3,)) == [owner])
    bag = one(descend(player, (BAG,)))
    if integers(one(descend(bag, (SELECTION,))), (1,)) != [selected]:
        raise ValueError("M03 inventory selection disagrees with the host state")
    items = one(descend(bag, (ITEMS,)))
    values = []
    for item in descend(items, (ITEM,)):
        values.extend(integers(one(descend(item, (VARIABLES,))), FIELDS))
        if len(values) > 21:
            raise ValueError("Extra M03 inventory rows")
    if len(values) != 21:
        raise ValueError("Missing M03 inventory rows")
    return values


def compare_inventory(state, source, copy):
    """Compare with the original host checkpoint. Keep legacy conversions visible."""
    header = state.partition(b"\n")[0].split()
    if len(header) < 29 or header[7] != b"7":
        raise ValueError("Expected a seven-entry host inventory")
    owner, selected = int(header[0]), int(header[6])
    values = list(map(int, header[8:29]))
    if inventory(source, owner, selected) != values:
        raise ValueError("M03 checkpoint disagrees with the host inventory")
    actual = inventory(copy, owner, selected)
    changes = [f"row {i // 3 + 1} field {FIELDS[i % 3]} changed from {a} to {b}"
               for i, (a, b) in enumerate(zip(values, actual)) if a != b]
    if changes:
        raise ValueError(f"M03 inventory differs in {len(changes)} of 21 values. "
                         + ", ".join(changes))


def check(data, completed):
    """Check only the paired village fixtures, not arbitrary points in M03."""
    info = saves.parse_save_bytes(data)
    if info["map"].lower() != "m03.lsd" or not info["objectives"]:
        raise ValueError("Expected M03 with an objective table")
    rows = {row["id"]: (row["type"], row["status"]) for row in info["objectives"]}
    if rows != {1000: (1, 0), 1001: (2, 1), 1002: (2, int(completed))}:
        raise ValueError("Unexpected village objective IDs, types or statuses")

    def one(span, wanted):
        matches = [(a, b) for kind, a, b in saves.chunks(data, *span, "M03")
                   if kind == wanted]
        if len(matches) != 1:
            raise ValueError(f"Missing or ambiguous M03 chunk {wanted}")
        return matches[0]

    level = one((0, len(data)), saves.LEVEL_DATA)
    scripts = one(one(level, saves.CHUNKID_COMBAT), SCRIPTS)
    controller = None
    for kind, start, end in saves.chunks(data, *scripts, "M03 scripts"):
        if kind != ENTRY:
            raise ValueError("Unexpected M03 script entry")
        header = one((start, end), HEADER)
        names = [value for tag, value in saves.micro_chunks(data, *header, "M03 header") if tag == 1]
        if len(names) != 1:
            raise ValueError("Missing or ambiguous script name")
        if names[0].lower() != CONTROLLER.lower():
            continue
        if controller is not None:
            raise ValueError("Duplicate M03 objective controller")
        controller = one(one((start, end), DATA), AUTO)
    if controller is None:
        raise ValueError("Missing M03 objective controller")

    # Mission03.cpp registers the two counts, second boat flag and village
    # flags as IDs 1, 2, 7 and 12. The save does not identify the callback.
    expected = {1: 2 if completed else 0, 2: 0, 7: int(completed), 12: 3 if completed else 1}
    found = {}
    for tag, value in saves.micro_chunks(data, *controller, "M03 saved variables"):
        if tag not in expected:
            continue
        if tag in found or len(value) != (1 if tag == 7 else 4):
            raise ValueError(f"Invalid M03 variable {tag}")
        found[tag] = int.from_bytes(value, "little")
    if found != expected:
        raise ValueError("M03 saved counters or flags disagree with the village checkpoint")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("pending", type=Path)
    parser.add_argument("completed", type=Path)
    parser.add_argument("--completed-copy", type=Path, action="append", default=[])
    parser.add_argument("--inventory-state", type=Path,
                        help="also compare one completed copy with the original hostresume.txt")
    args = parser.parse_args()
    if args.inventory_state and len(args.completed_copy) != 1:
        parser.error("--inventory-state requires one --completed-copy")
    pair = []
    for index, path in enumerate([args.pending, args.completed, *args.completed_copy]):
        try:
            data = saves.read_regular(path)[0]
            check(data, completed=index != 0)
            if args.inventory_state and index:
                pair.append(data)
        except (ValueError, OSError) as exc:
            parser.error(f"{path.name}: {exc}")
    print(f"PASS M03 1002 pending to accomplished, 1000 and 1001 unchanged, "
          f"four script fields checked, {len(args.completed_copy)} completed copies")
    if args.inventory_state:
        try:
            compare_inventory(saves.read_regular(args.inventory_state)[0], *pair)
        except (ValueError, OSError) as exc:
            parser.error(str(exc))
        print("PASS all 21 M03 inventory values match the original host state")


if __name__ == "__main__":
    main()

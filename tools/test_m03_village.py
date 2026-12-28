"""Synthetic M03 save chunks for the village progression check."""
import struct
import unittest

from tools import check_m03_village as village
from tools.test_tutorial_checkpoints import chunk, micro
from tools.tutorial_checkpoints import (CHUNKID_COMBAT, COMBAT_OBJECTIVES, LEVEL_INFO,
                                        LEVEL_DATA, OBJECTIVE_ENTRY, OBJECTIVE_VARIABLES)


def field(tag, value):
    return micro(tag, struct.pack("<i", value))


def goal(identifier, kind, status):
    data = field(1, identifier) + field(2, kind) + field(3, status) + field(11, 0)
    return chunk(OBJECTIVE_ENTRY, chunk(OBJECTIVE_VARIABLES, data), True)


def fixture(done, *, extra=b"", duplicate=False, name=b"M03_Objective_Controller\0", other=1):
    info = micro(1, b"M03.lsd\0") + field(2, 0) + micro(3, b"A\0\0\0")
    goals = goal(1000, 1, 0) + goal(1001, 2, other) + goal(1002, 2, int(done))
    variables = (field(12, 3 if done else 1) + micro(7, bytes([int(done)])) +
                 field(2, 0) + field(1, 2 if done else 0) + extra)
    header = chunk(131001135, micro(1, name))
    data = chunk(131001136, chunk(0x63736176, variables), True)
    entry = chunk(131001134, header + data, True)
    scripts = chunk(916991659, entry * (2 if duplicate else 1), True)
    combat = chunk(CHUNKID_COMBAT, scripts + chunk(COMBAT_OBJECTIVES, goals, True), True)
    return chunk(LEVEL_INFO, info) + chunk(LEVEL_DATA, combat, True)


def inventory_fixture(first=0, *, extra=b"", groups=1, owner=42, selected=1):
    def wrap(path, payload):
        for tag in reversed(path):
            payload = chunk(tag, payload, True)
        return payload

    items = b""
    for i in range(7):
        row = field(26, 100 + i) + field(18, first if i == 0 else i) + field(19, -1)
        items += wrap((921991505, 910991544), row + extra)
    base = wrap((418001841, 910991155, 207011212, 627001122, 910991407), field(3, owner))
    bag = chunk(921991503, field(1, selected)) + chunk(921991504, items, True) * groups
    return wrap(village.ACTOR, base + chunk(418001843, bag, True))


class VillageSaveTests(unittest.TestCase):
    def test_inventory_matches_sidecar_and_rejects_legacy_change(self):
        header = "42 0 0 0 0 0 1 7 " + " ".join(f"{100 + i} {i} -1" for i in range(7))
        state = (header + " 3\n000 observer").encode()
        original = inventory_fixture()
        changed = inventory_fixture(12)
        village.compare_inventory(state, original, original)
        with self.assertRaisesRegex(ValueError, "1 of 21 values.*row 1 field 18.*0 to 12"):
            village.compare_inventory(state, original, changed)
        with self.assertRaisesRegex(ValueError, "disagrees"):
            village.compare_inventory(state, changed, changed)
        for bad in (b"", state.replace(b"1 7 ", b"1 6 "), state.replace(b"103 ", b"104 ")):
            with self.assertRaises(ValueError):
                village.compare_inventory(bad, original, original)

    def test_inventory_requires_one_complete_unambiguous_group(self):
        for invalid in (inventory_fixture(groups=2), inventory_fixture(groups=0),
                        inventory_fixture(owner=41), inventory_fixture(selected=2),
                        inventory_fixture() * 2,
                        inventory_fixture(extra=field(26, 1)), inventory_fixture()[:-1],
                        inventory_fixture().replace(field(18, 0), field(99, 0))):
            with self.assertRaises(ValueError):
                village.inventory(invalid, 42, 1)

    def test_pending_and_accomplished_are_distinct(self):
        for done in (False, True):
            village.check(fixture(done), done)
            with self.assertRaises(ValueError):
                village.check(fixture(done), not done)

    def test_table_alone_or_controller_name_in_payload_is_insufficient(self):
        for data in (fixture(True, other=0), fixture(True, duplicate=True),
                     fixture(True, name=b"Other\0", extra=micro(55, village.CONTROLLER)),
                     fixture(True).replace(b"M03.lsd", b"M02.lsd"),
                     fixture(True, extra=field(12, 3)), fixture(True)[:-1]):
            with self.assertRaises(ValueError):
                village.check(data, True)

    def test_controller_must_agree_with_visible_state(self):
        for original, changed in ((field(12, 3), field(12, 1)), (micro(7, b"\1"), micro(7, b"\0")),
                                  (field(2, 0), field(2, 1)), (field(1, 2), field(1, 0))):
            data = fixture(True)
            offset = data.index(original, data.index(b"vasc"))
            with self.subTest(original=original), self.assertRaises(ValueError):
                village.check(data[:offset] + changed + data[offset + len(original):], True)


if __name__ == "__main__":
    unittest.main()

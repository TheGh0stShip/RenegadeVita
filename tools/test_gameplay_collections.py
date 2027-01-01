"""Run the native path queue and compare pickup order with its original owner."""
from pathlib import Path
import subprocess
import tempfile
import unittest

from tools.original_owner_source_replay import replay_to_patch

ROOT = Path(__file__).resolve().parents[1]


def source(name):
    return (ROOT / "staging" / name).read_text(encoding="latin1")


def method(text, signature):
    offset = text.index(signature)
    first = text.rindex("\n", 0, offset) + 1
    return text[first:text.index("\n}", offset) + 2] + "\n"


def check_harness(folder, name):
    program = folder / name
    subprocess.run([
        "c++", "-std=c++17", "-O1", "-g", "-no-pie", "-fno-omit-frame-pointer",
        "-fsanitize=address,undefined", "-fno-sanitize-recover=all",
        "-I", folder, "-I", ROOT / "staging/wwlib",
        "-I", ROOT / "port/compatibility/include",
        ROOT / "tools" / (name + "_test.cpp"), "-o", program,
    ], check=True)
    return subprocess.check_output([program], text=True)


class GameplayCollectionsTests(unittest.TestCase):
    def test_last_portal_closes_before_reusing_slot_one(self):
        header = source("wwphys/pathnode.h")
        label = "PathNodeClass::Set_Heap_Location (uint32 location)"
        location = header.index(label)
        setter = header[header.rindex("inline void", 0, location):
                        header.index("\n}", location) + 2]
        with tempfile.TemporaryDirectory(prefix="renegade-path-heap-") as path:
            directory = Path(path)
            (directory / "path_node_location.inc").write_text(setter + "\n")
            self.assertIn("PASS path heap 50000 operations", check_harness(directory, "path_heap"))

    def test_pickups_preserve_grant_and_intersection_order(self):
        with tempfile.TemporaryDirectory(prefix="renegade-pickups-") as path:
            directory = Path(path)
            before, _ = replay_to_patch(directory, "combat", ("powerup.cpp",),
                                        "combat-pickup-order.patch")
            label = "PowerUpGameObj::Think( void )"
            old = method(before["powerup.cpp"], label)
            reference = old.replace("PowerUpGameObj::Think(", "PowerUpGameObj::Reference(")
            current = method(source("combat/powerup.cpp"), label)
            owner = method(source("combat/soldier.cpp"), "void SoldierGameObj::Set_Control_Owner(")
            (directory / "pickup_think.inc").write_text(owner + reference + current)
            self.assertIn("PASS pickups 25264 comparisons", check_harness(directory, "pickup_tick"))

    def test_pickup_membership_tracks_the_smart_list_and_human_control(self):
        manager = method(source("combat/gameobjmanager.cpp"), "GameObjManager::Think()")
        self.assertLess(manager.index("RenegadePickupFrame pickups;"), manager.index("objnode"))
        actor = source("combat/smartgameobj.cpp")
        self.assertRegex(actor, r"Add_Smart\( this \);\s*RenegadePickupFrame::Invalidate\(\);")
        self.assertRegex(actor, r"RenegadePickupFrame::Invalidate\(\);\s*GameObjManager::Remove_Smart")
        self.assertIn("return ControlOwner >= 0;", method(actor, "bool SmartGameObj::Is_Human_Controlled("))
        self.assertRegex(source("combat/soldier.h"),
                         r"Wants_Powerups\s*\(\s*void\s*\)\s*\{\s*return Is_Human_Controlled\(\);")
        self.assertRegex(source("combat/mendozabossgameobj.h"),
                         r"Wants_Powerups\s*\(\s*void\s*\)\s*\{\s*return true;")
        owner = method(source("combat/soldier.cpp"), "void SoldierGameObj::Set_Control_Owner(")
        self.assertLess(owner.index("RenegadePickupFrame::Invalidate();"),
                        owner.index("SmartGameObj::Set_Control_Owner("))


if __name__ == "__main__":
    unittest.main()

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
    def test_script_route_coordinates_and_integer_conversions(self):
        # The Scripts DLL sources carry a separate WWMath header. A pass in
        # Combat alone misses bad reads in the map point callbacks.
        with tempfile.TemporaryDirectory(prefix="script-math-") as tmp:
            exe = Path(tmp) / "validity"
            compat = ROOT / "port/compatibility/include"
            subprocess.run([
                "c++", "-std=c++17", "-O1", "-D_UNIX=1", "-DRENEGADE_VITA_PORT=1",
                "-DRENEGADE_HOST_ABI_TEST=1", "-DNDEBUG", "-I", ROOT / "staging/scripts",
                "-I", ROOT / "staging/wwlib", "-I", compat, "-include", compat / "msvc_compat.h",
                "-fsanitize=undefined", "-fno-sanitize-recover=all",
                ROOT / "tools/host_a35_wwmath_validity_test.cpp", "-o", exe,
            ], check=True)
            result = subprocess.check_output([exe], text=True, timeout=20)
            self.assertIn("WWMath integer conversion bit-pattern sweep PASS (1000000 samples)", result)

    def test_swept_boxes_match_owner_including_ties_and_lazy_normals(self):
        names = ("colmathaabtri.cpp", "colmathobbtri.cpp")
        with tempfile.TemporaryDirectory(prefix="renegade-sweeps-") as path:
            tmp = Path(path)
            before, _ = replay_to_patch(tmp, "wwmath", names, "physics-box-sweep-axes.patch")
            for name in names:
                (tmp / name).write_bytes(before[name].encode("latin1"))

            def trace(program, folder, *extra):
                binary = tmp / program
                subprocess.run([
                    "c++", "-std=gnu++17", "-O2", "-fno-strict-aliasing",
                    "-fno-omit-frame-pointer", "-no-pie", "-fsanitize=address,undefined",
                    "-fno-sanitize-recover=all", "-ffunction-sections", "-fdata-sections",
                    "-Wl,--gc-sections", "-DNDEBUG", "-D_UNIX=1",
                    "-DRENEGADE_VITA_PORT=1", "-DRENEGADE_HOST_ABI_TEST=1",
                    "-include", ROOT / "port/compatibility/include/msvc_compat.h",
                    "-I", ROOT / "port/compatibility/include", "-I", ROOT / "staging/wwlib",
                    "-I", ROOT / "upstream/CnC_Renegade/Code/wwdebug",
                    "-I", ROOT / "staging/wwmath", *extra, ROOT / "tools/box_sweep_test.cpp",
                    *(folder / name for name in names), "-o", binary,
                ], check=True)
                data = subprocess.check_output([binary])
                self.assertEqual(len(data), 40000 * 2 * 5 * 44)
                return data

            expected = trace("original", tmp)
            actual = trace("candidate", ROOT / "staging/wwmath", "-DTEST_LAZY_NORMAL")
            if expected != actual:
                byte = next(i for i, (a, b) in enumerate(zip(expected, actual)) if a != b)
                self.fail(f"Box sweep case {byte // 440}, result {(byte // 44) % 10}, "
                          f"field byte {byte % 44} differs")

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

    def test_load_region_never_excludes_a_reachable_goal(self):
        sector = source("wwphys/PathfindSector.h")
        scene = source("wwphys/Pathfind.cpp")
        with tempfile.TemporaryDirectory(prefix="renegade-path-region-") as path:
            directory = Path(path)
            mark = sector[sector.index("enum LoadMark"):sector.index("static bool RegionReady;")]
            query = sector[sector.index("static bool Known_Disconnected"):]
            (directory / "region_mark.inc").write_text(mark)
            (directory / "region_query.inc").write_text(query[:query.index("\n\t}") + 3])
            (directory / "region_build.inc").write_text(
                "void\n" + method(scene, "PathfindClass::Prepare_Load_Region (void)"))
            self.assertIn("PASS portal region", check_harness(directory, "path_region"))
        self.assertIn("RegionReady = false;", method(
            source("wwphys/PathfindSector.cpp"), "PathfindSectorClass::Invalidate_Portal_Data (void)"))
        self.assertIn("Invalidate_Portal_Data", method(
            source("wwphys/PathfindPortal.h"), "PathfindPortalClass::Add_Dest_Sector (int sector_index)"))
        self.assertIn("Invalidate_Portal_Data", method(sector, "PathfindSectorClass::Add_Portal (uint32 portal_id)"))
        self.assertIn("Invalidate_Portal_Data", method(
            source("wwphys/PathfindSector.cpp"), "PathfindSectorClass::Remove_Portal (uint32 portal_id)"))
        for name in ("Pathfind", "PathfindSector", "PathfindPortal", "PathNode"):
            self.assertEqual(source("wwphys/" + name + ".h"), source("wwphys/" + name.lower() + ".h"))

    def test_sight_order_and_observer_changes(self):
        actor = source("combat/smartgameobj.cpp")
        self.assertEqual(actor.count("RenegadeSightWalk::Invalidate();"), 2)
        self.assertIn("RenegadeSightWalk::Visit<SmartGameObj>", actor)
        with tempfile.TemporaryDirectory(prefix="renegade-sight-") as path:
            self.assertIn("PASS sight order", check_harness(Path(path), "sight_candidates"))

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

"""Guard the original precomputed-visibility (PVS) and culling ownership.

The Vita runtime must keep PhysicsSceneClass's original vis/frustum culling:
vis enabled by default, no port code or staging patch toggling it, the PVS
passed to both culling systems, and the sampled vis census staying a
read-only observer placed before any camera mutation of the frame.
"""
import hashlib
from pathlib import Path
import re
import unittest

ROOT = Path(__file__).resolve().parents[1]
UPSTREAM = ROOT / "upstream/CnC_Renegade/Code/wwphys"

VIS_TOGGLES = (
    "Enable_Vis(", "Invert_Vis(", "Reset_Vis(", "Set_Vis_Quick_And_Dirty(",
    "Enable_Vis_Sector_Fallback(", "Lock_Vis_Sample_Point(",
    "Enable_Hierarchical_Vis_Culling(",
)
PRISTINE_VIS_FILES = (
    "pscene_vis.cpp", "staticaabtreecull.cpp", "staticaabtreecull.h",
    "dynamicaabtreecull.cpp", "physaabtreecull.cpp", "physaabtreecull.h",
    "physgridcull.cpp", "vistable.cpp", "vistable.h", "vistablemgr.cpp",
    "vistablemgr.h",
)
# The tree also carries rays. A sight ray whose answer is known skips plain
# meshes and a weather ray searches the nearer branch first. The grid skips
# empty cells and visits cached boxes in the original order. Pin the two leaf
# bodies independently. test_grid_used_cells runs both with a recording PVS.
GRID_LEAF_SHA256 = (
    "748a0ccbb100d2156cf2ceb0d256aa4863eb28c0cb9a2bf1a5c38d57f6be376e",
    "e38e4c970e0e1a7915822c6a9563319e9a4916dbc020e207c21632a182261684",
)
# Pin both reviewed implementations of the static ray walk. Compare every
# byte outside the walk with upstream, including all visibility functions.
# test_nearest_first_ray exercises traversal order, ties and pose updates.
RAY_WALK_SHA256 = (
    "9db6bb72d3a05f687b0e6144d8bc13cdaccfea029dd1042ad586941d6d61e3f0",
    "47a3dacd7a158db3c58204e215d01f1bfd4d2ec1eed841dbbd76ad2725edfc4d",
)
RAY_CHANGES = {"physgridcull.cpp": (
    # A row steps over its empty cells: same cells with objects, same order.
    (b"\t\tint j,k;\n\t\tint address = map_indices", b"\t\tint i,j,k;\n\t\tint address = map_indices"),
    (b"""				const int row_end = address + delta_x;
				GRIDCULL_ROW_TRIVIALLY_ACCEPTED(delta_x);
				for (int cell=next_used_cell(address,row_end); cell<row_end; cell=next_used_cell(cell+1,row_end)) {
					collect_visible_objects_in_leaf(frustum,*pvs,cell);
				}
""", b"""				for (i=vol.Min[0]; i<vol.Max[0]; i++) {
					GRIDCULL_NODE_TRIVIALLY_ACCEPTED;
					collect_visible_objects_in_leaf(frustum,*pvs,address);
					address++;
				}
				address -= delta_x;
"""),
)}


def read(rel):
    return (ROOT / rel).read_text(errors="replace")


class VisCullingContractTests(unittest.TestCase):
    def test_original_vis_defaults(self):
        pscene = read("staging/wwphys/pscene.cpp")
        for token in ("VisEnabled(true)", "VisInverted(false)",
                      "VisResetNeeded(false)", "VisSectorFallbackEnabled(true)"):
            self.assertIn(token, pscene)
        self.assertIn("_HierarchicalVisCullingEnabled = true",
                      read("staging/wwphys/physaabtreecull.cpp"))
        self.assertIn("#define UMBRASUPPORT\t\t0",
                      read("staging/wwphys/umbrasupport.h"))

    def test_pre_render_passes_pvs_to_both_culling_systems(self):
        pscene = read("staging/wwphys/pscene.cpp")
        body = pscene.split("void PhysicsSceneClass::Pre_Render_Processing", 1)[1]
        body = body.split("void PhysicsSceneClass::Post_Render_Processing", 1)[0]
        self.assertIn("VisTableClass * pvs = Get_Vis_Table_For_Rendering(camera);", body)
        self.assertIn("StaticCullingSystem->Collect_Visible_Objects(camera.Get_Frustum(),pvs,", body)
        self.assertIn("DynamicCullingSystem->Collect_Visible_Objects(camera.Get_Frustum(),pvs,", body)
        self.assertIn("Optimize_LODs(camera,", body)

    def test_no_port_code_or_patch_toggles_vis(self):
        offenders = []
        for patch in sorted((ROOT / "port/patches").glob("*.patch")):
            for line in patch.read_text(errors="replace").splitlines():
                if line.startswith("+") and not line.startswith("+++"):
                    if any(t in line for t in VIS_TOGGLES):
                        offenders.append(f"{patch.name}: {line.strip()}")
        for src in sorted((ROOT / "port").rglob("*")):
            if src.suffix not in (".cpp", ".h", ".c", ".inl"):
                continue
            text = src.read_text(errors="replace")
            for t in VIS_TOGGLES:
                if re.search(r"(->|\.)" + re.escape(t), text):
                    offenders.append(f"{src.relative_to(ROOT)}: {t}")
        self.assertEqual(offenders, [])

    def test_vis_census_is_read_only_and_precedes_camera_mutation(self):
        source = read("port/platform/a31_gameplay_boundary.cpp")
        census = source.split("static void Sample_Original_Visibility_Census", 1)[1]
        census = census.split("A31InteractiveRenderTrace A31_Interactive_Run_Render_Frame", 1)[0]
        self.assertIn("Get_Vis_Table_For_Rendering(camera)", census)
        self.assertIn("REF_PTR_RELEASE(pvs);", census)
        self.assertIn("census_logs >= 1024U", census)
        for forbidden in ("Get_Vis_Table_Count", "Get_Vis_Table_Size",
                          "Internal_Vis_Reset", "Update_Vis") + VIS_TOGGLES:
            self.assertNotIn(forbidden, census)
        frame = source.split("A31InteractiveRenderTrace A31_Interactive_Run_Render_Frame", 1)[1]
        pre = frame.index("scene->Pre_Render_Processing(*camera);")
        sample = frame.index("Sample_Original_Visibility_Census(*scene, *camera);")
        begin = frame.index("WW3D::Begin_Render(")
        combat = frame.index("CombatManager::Render();")
        self.assertLess(pre, sample)
        # The expensive second pass must stay inside the profiler switch.
        self.assertRegex(frame[pre:begin], r"if \(g_renegade_frame_profile_active\) \{\s*"
                         r"Sample_Original_Visibility_Census\(\*scene, \*camera\);\s*\}")
        self.assertEqual(frame.count("Sample_Original_Visibility_Census("), 1)
        # Camera shakes are applied inside CombatManager::Render; the census
        # must see the exact camera Pre_Render_Processing used.
        self.assertLess(sample, begin)
        self.assertLess(sample, combat)
        between = frame[pre:sample]
        self.assertNotIn("camera->", between.replace("*camera", ""))

    @unittest.skipUnless((UPSTREAM / "pscene_vis.cpp").exists(),
                         "upstream source not present")
    def test_vis_sources_match_upstream(self):
        for name in PRISTINE_VIS_FILES:
            up = (UPSTREAM / name).read_bytes().replace(b"\r", b"")
            st = (ROOT / "staging/wwphys" / name).read_bytes().replace(b"\r", b"")
            if name == "physgridcull.cpp":
                start = b"inline void PhysGridCullClass::collect_visible_objects_in_leaf\n"
                bodies = []
                for source, expected in zip((up, st), GRID_LEAF_SHA256):
                    self.assertEqual(source.count(start), 1)
                    pos = source.index(start)
                    body = source[pos:source.index(b"\n}", pos) + 2]
                    self.assertEqual(hashlib.sha256(body).hexdigest(), expected)
                    bodies.append(body)
                st = st.replace(bodies[1], bodies[0], 1)
            if name == "physaabtreecull.cpp":
                prefix = b"return Verify_Recursive(RootNode,error_report);\n}\n\n\n"
                suffix = b"bool PhysAABTreeCullClass::Cast_AABox_Recursive"
                # Isolate the two reviewed sweep walkers first. Neither the ray
                # fingerprints above nor any visibility code changes with them.
                sweep = b"static inline bool Cast_Object(PhysClass *obj,PhysAABoxCollisionTestClass &boxtest)"
                end = b"bool PhysAABTreeCullClass::Intersection_Test(PhysAABoxIntersectionTestClass & boxtest)"
                bodies = []
                for src, start, expected in (
                        (up, suffix, "f81ad94fb01b11e1d3b65e7ac9e5c0a7f3275a4f7768cb2f29844e78473bc3b3"),
                        (st, sweep, "29fd252a0ef42d6d28ec796528ca80730290717e4f0ffbf85fbbeda88dc240a2")):
                    self.assertEqual(src.count(start), 1)
                    self.assertEqual(src.count(end), 1)
                    body = src[src.index(start):src.index(end)]
                    self.assertEqual(hashlib.sha256(body).hexdigest(), expected, name)
                    bodies.append(body)
                st = st.replace(bodies[1], bodies[0], 1)
                bodies = []
                for src, expected in zip((up, st), RAY_WALK_SHA256):
                    self.assertEqual(src.count(prefix), 1)
                    self.assertEqual(src.count(suffix), 1)
                    body = src.split(prefix, 1)[1].split(suffix, 1)[0]
                    self.assertEqual(hashlib.sha256(body).hexdigest(), expected, name)
                    bodies.append(body)
                st = st.replace(bodies[1], bodies[0], 1)
            for port, original in RAY_CHANGES.get(name, ()):
                self.assertEqual(st.count(port), 1, name)
                st = st.replace(port, original)
            self.assertEqual(up, st, name)


if __name__ == "__main__":
    unittest.main()

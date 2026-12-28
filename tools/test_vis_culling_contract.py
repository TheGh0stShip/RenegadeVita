"""Guard the original precomputed-visibility (PVS) and culling ownership.

The Vita runtime must keep PhysicsSceneClass's original vis/frustum culling:
vis enabled by default, no port code or staging patch toggling it, the PVS
passed to both culling systems, and the sampled vis census staying a
read-only observer placed before any camera mutation of the frame.
"""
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
# meshes, a ray of the weather searches the nearer branch first, and the grid of
# moving objects steps over its empty cells; these places are the whole difference,
# and none is visibility.
RAY_CHANGES = {"physaabtreecull.cpp": (
    (b"""/*
** A ray whose answer is known has no use for a plain mesh. A model with parts still sees it,
** to bring its pose up to date.
*/
static inline bool Has_Pose(PhysClass * obj)
{
	RenderObjClass * model = obj->Peek_Model();
	return model != NULL && model->Class_ID() != RenderObjClass::CLASSID_MESH;
}


""", b""),
    (b"""!obj->Is_Ignore_Me() &&
					(!raytest.Is_Enough() || Has_Pose(obj))) """, b"!obj->Is_Ignore_Me()) "),
    (b"""/*
** Whether the ray reaches the first box before the second. Only the order of the search
** depends on it.
*/
static inline bool Is_Nearer(const AABoxClass & first,const AABoxClass & second,const Vector3 & dir)
{
	const Vector3 center = first.Center - second.Center;
	const Vector3 extent = first.Extent - second.Extent;
	return Vector3::Dot_Product(center,dir) < WWMath::Fabs(dir.X)*extent.X +
				WWMath::Fabs(dir.Y)*extent.Y + WWMath::Fabs(dir.Z)*extent.Z;
}


""", b""),
    (b"raytest.NearestFirst ? raytest.Cull_Box(node->Box) : raytest.Cull(node->Box)", b"raytest.Cull(node->Box)"),
    (b"""	/*
	** The original searches the back first and keeps the first of several hits at the same
	** distance. When the front comes first here, a hit of the back at the same distance still
	** has to win: the back is searched up to the next larger fraction.
	*/
	if (	raytest.NearestFirst && node->Back && node->Front &&
			Is_Nearer(node->Front->Box,node->Back->Box,raytest.Ray.Get_Dir())	)
	{
		const float before = raytest.Result->Fraction;
		res = res | Cast_Ray_Recursive(node->Front,raytest);
		const float nearest = raytest.Result->Fraction;
		if (nearest < before) {
			const float limit = nextafterf(nearest,1.0f);
			raytest.Result->Fraction = limit;
			res = res | Cast_Ray_Recursive(node->Back,raytest);
			if (raytest.Result->Fraction == limit) {
				raytest.Result->Fraction = nearest;
			}
			return res;
		}
		return res | Cast_Ray_Recursive(node->Back,raytest);
	}

""", b""),
), "physgridcull.cpp": (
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
            for port, original in RAY_CHANGES.get(name, ()):
                self.assertEqual(st.count(port), 1, name)
                st = st.replace(port, original)
            self.assertEqual(up, st, name)


if __name__ == "__main__":
    unittest.main()

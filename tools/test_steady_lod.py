"""A vehicle in view keeps one level of detail; a soldier keeps the levels it had."""
from pathlib import Path
import re
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]

# Levels as in the retail archives: largest screen size, then the parts with
# class (0 mesh, 27 box), polygons, skin vertices, hidden. Boxes count for the
# cost of the optimizer, but are not drawn.
HARNESS = r'''
#include <cfloat>
#include <cstdio>
#include <vector>
#define RENEGADE_VITA_PORT 1
#define NO_MAX_SCREEN_SIZE FLT_MAX
enum { CLASSID_MESH = 0 };
struct MeshGeometryClass { enum { SKIN = 1 }; };
struct MeshModelClass { int skin; bool Get_Flag(int) const { return skin > 0; } int Get_Vertex_Count() const { return skin; } };
struct RenderObjClass {
	static const float AT_MIN_LOD, AT_MAX_LOD;
	int id, polys; MeshModelClass model; bool hidden;
	int Class_ID() const { return id; }
	int Get_Num_Polys() const { return polys; }
	bool Is_Not_Hidden_At_All() const { return !hidden; }
};
const float RenderObjClass::AT_MIN_LOD = FLT_MAX, RenderObjClass::AT_MAX_LOD = -1.0f;
struct MeshClass : RenderObjClass { MeshModelClass *Peek_Model() { return &model; } };
struct Node { RenderObjClass *Model; };
struct HLodClass : RenderObjClass {
	struct ModelArrayClass {
		float MaxScreenSize, NonPixelCost, PixelCostPerArea, BenefitFactor;
		int DrawnMeshes, MeshPolys, SkinVertices;
		std::vector<Node> parts;
		int Count() const { return int(parts.size()); }
		Node &operator[](int i) { return parts[i]; }
	};
	int LodCount, CurLod; ModelArrayClass *Lod; float Value[8], Cost[8], LODBias;
	void Recalculate_Static_LOD_Factors(void);
	int Calculate_Cost_Value_Arrays(float, float *, float *) const;
	int Settle_Min_LOD(float, int);
};
#include "hlod-production.inc"
struct Part { int id, polys, skin; bool hidden; };
struct Level { float size; std::vector<Part> parts; };
struct Vehicle : HLodClass {
	std::vector<ModelArrayClass> levels; int changes = 0; bool settle;
	Vehicle(const std::vector<Level> &from, bool settle_) : settle(settle_) {
		for (const Level &level : from) {
			ModelArrayClass a = {}; a.MaxScreenSize = level.size;
			for (const Part &p : level.parts) {
				MeshClass *m = new MeshClass; m->id = p.id; m->polys = p.polys; m->model.skin = p.skin; m->hidden = p.hidden;
				a.parts.push_back({m});
			}
			levels.push_back(a);
		}
		Lod = levels.data(); LodCount = int(levels.size()); CurLod = 0; LODBias = 1; Recalculate_Static_LOD_Factors();
	}
	~Vehicle() { for (auto &a : levels) for (Node &n : a.parts) delete static_cast<MeshClass *>(n.Model); }
	// Prepare_LOD, then the optimizer with a budget of zero: it lowers a model
	// until its value forbids it.
	int Frame(float size) {
		const int before = CurLod;
		int minlod = Calculate_Cost_Value_Arrays(size, Value, Cost);
		if (settle) minlod = Settle_Min_LOD(size, minlod);
		if (CurLod < minlod) CurLod = minlod;
		while (CurLod > 0 && Value[CurLod] != AT_MIN_LOD) --CurLod;
		if (before != CurLod) ++changes;
		return CurLod;
	}
	int Triangles() const { return Lod[CurLod].MeshPolys; }
};
static const float M = FLT_MAX;
static const std::vector<Level> tank = {
	{0.01923f, {{0,58,0,0}}},
	{0.2421f, {{0,67,0,0},{0,22,0,0},{0,16,0,0},{0,10,0,0},{0,10,0,0}}},
	{1.482f, {{0,110,0,0},{0,28,0,0},{0,78,0,0},{0,10,0,0},{0,4,0,0},{0,4,0,0},{0,31,68,0},{0,31,68,0},{0,71,69,0},{0,71,69,0}}},
	{M, {{27,12,0,0},{0,7,0,1},{0,178,0,0},{0,28,0,0},{0,150,0,0},{0,49,0,0},{0,8,0,0},{0,12,0,1},{0,31,68,0},{0,31,68,0},{0,71,69,0},{0,71,69,0},{0,10,0,1},{27,12,0,0}}}};
static const std::vector<Level> soldier = {
	{0.07646f, {{0,136,168,0}}}, {0.5157f, {{0,290,281,0}}}, {4.471f, {{0,484,402,0}}}, {M, {{0,702,536,0}}}};
static const std::vector<Level> truck = {
	{0.004748f, {{0,104,0,0}}}, {0.02411f, {{0,344,0,0}}}, {0.1924f, {{0,312,0,0},{0,400,0,0}}}, {M, {{0,396,0,0},{0,400,0,0}}}};
static const std::vector<Level> weapon = { {M, {{0,59,0,0}}}, {M, {{0,78,0,0}}}, {M, {{0,100,0,0}}} };
#define CHECK(x) do { if (!(x)) { std::printf("failed line %d: %s\n", __LINE__, #x); return 1; } } while (0)
int main() {
	// The screen size of the tank in the opening of M13 swings around its limit.
	const float intro[] = { 0.30f, 0.9f, 1.40f, 1.4819f, 1.52f, 1.47f, 1.426f, 1.46f, 1.4970f, 1.55f, 1.45f, 1.30f, 1.60f };
	Vehicle a(tank, false), b(tank, true);
	for (float size : intro) { a.Frame(size); b.Frame(size); CHECK(b.CurLod == 3); }
	std::printf("tank changes original=%d settled=%d\n", a.changes, b.changes);
	CHECK(a.changes >= 5 && b.changes == 1);
	for (float size : {0.2422f, 0.20f, 0.195f}) CHECK(b.Frame(size) == 3);
	CHECK(b.Frame(0.19f) == 1); CHECK(b.Frame(0.2420f) == 1); CHECK(b.Frame(0.01f) == 0);
	// A growing soldier switches where it did; a shrinking one not before 80 percent.
	Vehicle c(soldier, false), d(soldier, true);
	for (float size = 0.01f; size < 9.0f; size *= 1.01f) CHECK(c.Frame(size) == d.Frame(size));
	for (float size = 9.0f; size > 0.01f; size /= 1.01f) {
		const int plain = c.Frame(size), kept = d.Frame(size);
		CHECK(kept == plain || (kept == plain + 1 && size > 0.799f * soldier[plain].size));
	}
	CHECK(c.changes == 6 && d.changes == 6);
	// More meshes are never a cheap step, and a level without a limit forces none.
	Vehicle e(truck, true), f(weapon, true);
	CHECK(e.Frame(0.02f) == 1); CHECK(e.Frame(0.1f) == 3); CHECK(f.Frame(1.0f) == 0);
	std::printf("steady LOD PASS\n");
	return 0;
}
'''


class SteadyLODTests(unittest.TestCase):
    def test_levels_of_vehicles_and_soldiers(self):
        source = (ROOT / 'staging/ww3d2/hlod.cpp').read_text(encoding='latin-1')
        bodies = '\n'.join(re.search(r'^%s\(.*?^}' % re.escape(head), source, re.S | re.M).group(0) for head in (
            'void HLodClass::Recalculate_Static_LOD_Factors',
            'int HLodClass::Calculate_Cost_Value_Arrays',
            'int HLodClass::Settle_Min_LOD'))
        with tempfile.TemporaryDirectory(prefix='renegade-steady-lod-') as folder:
            p = Path(folder)
            (p / 'hlod-production.inc').write_text(bodies)
            (p / 'test.cpp').write_text(HARNESS)
            subprocess.run(['g++', '-std=c++17', '-O1', '-g', '-Wall', '-Wextra', '-Wno-missing-field-initializers',
                            '-fsanitize=address,undefined', '-I' + folder, str(p / 'test.cpp'), '-o', str(p / 'test')],
                           check=True)
            run = subprocess.run([str(p / 'test')], capture_output=True, text=True)
            self.assertEqual(run.returncode, 0, run.stdout + run.stderr)
            self.assertIn('steady LOD PASS', run.stdout)

    def test_rule_runs_before_the_optimizer(self):
        source = (ROOT / 'staging/ww3d2/hlod.cpp').read_text(encoding='latin-1')
        body = source[source.index('void HLodClass::Prepare_LOD('):]
        body = body[:body.index('PredictiveLODOptimizerClass::Add_Object(this);')]
        self.assertLess(body.index('Calculate_Cost_Value_Arrays(norm_area, Value, Cost)'),
                        body.index('minlod = Settle_Min_LOD(norm_area, minlod);'))
        self.assertLess(body.index('minlod = Settle_Min_LOD(norm_area, minlod);'),
                        body.index('Set_LOD_Level(minlod)'))

    def test_the_log_reaches_checkpoint_builds(self):
        # The option is handed to listed sources only. A user of the log that is
        # missing there compiles without a word and never writes a line.
        cmake = (ROOT / 'CMakeLists.txt').read_text()
        listed = cmake[cmake.index('set_property(SOURCE port/platform/vita/a31_vita_runtime.cpp'):]
        listed = listed[:listed.index('APPEND PROPERTY')].split()
        users = [path.relative_to(ROOT).as_posix() for path in sorted((ROOT / 'staging/wwphys').glob('*.cpp'))
                 if 'RENEGADE_VITA_LOD_LOG' in path.read_text(encoding='latin1')]
        self.assertEqual(users, ['staging/wwphys/phys.cpp', 'staging/wwphys/pscene.cpp'])
        for user in users:
            self.assertIn(user, listed)


if __name__ == '__main__':
    unittest.main()

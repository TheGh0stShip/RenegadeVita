"""Low geometry detail keeps impact and explosion particles.

The Vita starts with the original Low geometry budget of 0, and particle
buffers share that budget. The staged PhysicsSceneClass::Optimize_LODs and the
staged PredictiveLODOptimizerClass are compiled here with buffers that use
the original particle cost and value arrays.
"""
from pathlib import Path
import hashlib
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
SCENE = ROOT / 'staging/wwphys/pscene.cpp'
BUFFER = ROOT / 'staging/ww3d2/part_buf.cpp'
WW3D2 = ROOT / 'staging/ww3d2'
DEFAULTS = ROOT / 'port/platform'

RENDOBJ = r'''
#pragma once
#include <cassert>
#include <cstring>
#define WWASSERT(x) assert(x)
class CameraClass {};
class RenderObjClass {
public:
	static constexpr float AT_MIN_LOD = 1e30f, AT_MAX_LOD = -1.0f;
	enum { CLASSID_HLOD = 1, CLASSID_PARTICLEBUFFER = 2 };
	virtual ~RenderObjClass() {}
	virtual int Class_ID() const = 0;
	virtual void Prepare_LOD(CameraClass &) = 0;
	virtual void Increment_LOD() = 0;
	virtual void Decrement_LOD() = 0;
	virtual float Get_Cost() const = 0;
	virtual float Get_Value() const = 0;
	virtual float Get_Post_Increment_Value() const = 0;
	int Refs = 1;
	void Add_Ref() { ++Refs; }
	void Release_Ref() { --Refs; }
};
'''

MOCK = r'''
#include <cassert>
#include <cmath>
#include <vector>
#include "predlod.h"
#include "renegade_vita_performance_defaults.h"
#define RENEGADE_VITA_PORT 1
#define WWPROFILE(x)
#define WWMATH_EPSILON 0.0001f
enum { W3D_EMITTER_RENDER_MODE_TRI_PARTICLES, W3D_EMITTER_RENDER_MODE_QUAD_PARTICLES,
	W3D_EMITTER_RENDER_MODE_LINE, W3D_EMITTER_RENDER_MODE_LINEGRP_TETRA, W3D_EMITTER_RENDER_MODE_LINEGRP_PRISM };

// Same screen-size table as the console runtime and the original Game_Init.
const float Sizes[17] = {0.0025f, 0.0050f, 0.0075f, 0.0100f, 0.0300f, 0.0500f, 0.0700f, 0.0900f, 0.1000f,
	0.3000f, 0.5000f, 1.0000f, 1.2500f, 1.5000f, 1.7500f, 2.0000f, 3.4e38f};

@COST_HELPERS@
class ParticleBufferClass : public RenderObjClass {
public:
	ParticleBufferClass(unsigned particles, float area, int mode = W3D_EMITTER_RENDER_MODE_QUAD_PARTICLES,
		unsigned levels = 17) : RenderMode(mode), MaxNum(particles), LodCount(levels), Area(area) {
		Particle_LOD_Costs(RenderMode, MaxNum, LodCount, Cost);
	}
	int Original(float, float *, float *) const;
	int Class_ID() const override { return CLASSID_PARTICLEBUFFER; }
	void Prepare_LOD(CameraClass &) override {
		const int least = Calculate_Cost_Value_Arrays(Area, Value, Cost);
		if (Level < least) Level = least;
		PredictiveLODOptimizerClass::Add_Object(this);
	}
	int Calculate_Cost_Value_Arrays(float screen_area, float *values, float *costs) const;
	void Increment_LOD() override { if (Level < 16) ++Level; }
	void Decrement_LOD() override { if (Level > 0) --Level; }
	float Get_Cost() const override { return Cost[Level]; }
	float Get_Value() const override { return Value[Level]; }
	float Get_Post_Increment_Value() const override { return Value[Level + 1]; }
	int RenderMode = W3D_EMITTER_RENDER_MODE_QUAD_PARTICLES;
	unsigned MaxNum, LodCount = 17;
	float LodBias = 1, Area, Value[18], Cost[17];
	const float *LODMaxScreenSizes = Sizes;
	int Level = 0; // sixteenths of the particles that are drawn
};

// A soldier with two levels of detail.
class SoldierClass : public RenderObjClass {
public:
	int Class_ID() const override { return CLASSID_HLOD; }
	void Prepare_LOD(CameraClass &) override { PredictiveLODOptimizerClass::Add_Object(this); }
	void Increment_LOD() override { Level = 1; }
	void Decrement_LOD() override { Level = 0; }
	float Get_Cost() const override { return Level ? 1100.0f : 140.0f; }
	float Get_Value() const override { return Level ? 1e-4f : AT_MIN_LOD; }
	float Get_Post_Increment_Value() const override { return Level ? AT_MAX_LOD : 1e-4f; }
	int Level = 0;
};

struct PhysClass {
	RenderObjClass *Model; unsigned Seen = 0;
	RenderObjClass *Peek_Model() { return Model; }
	void Set_Last_Visible_Frame(unsigned frame) { assert(Seen != frame); Seen = frame; }
};
typedef std::vector<PhysClass *> RefPhysListClass;
struct RefPhysListIterator {
	RefPhysListClass *List; size_t At = 0;
	RefPhysListIterator(RefPhysListClass *list) : List(list) {}
	void First() { At = 0; }
	void First(RefPhysListClass *list) { List = list; At = 0; }
	void Next() { ++At; }
	bool Is_Done() { return At >= List->size(); }
	PhysClass *Peek_Obj() { return (*List)[At]; }
};
struct PhysicsSceneClass {
	int DynamicPolyBudget = 0, StaticPolyBudget = 0; unsigned CurrentFrameNumber = 0;
	void Optimize_LODs(CameraClass &, RefPhysListClass *, RefPhysListClass *, RefPhysListClass *);
};
'''

TABLES = r'''
// Compare active entries and guard words. Clones use a shorter LOD array.
// The clamp table and bias can change between consecutive frames.
void check_particle_tables() {
	unsigned state = 123;
	auto random = [&]() { state = state * 1664525u + 1013904223u; return state; };
	for (int mode = 0; mode <= 5; ++mode) {
		for (unsigned size : {1u, 2u, 3u, 4u, 7u, 8u, 9u, 10u, 16u, 17u, 18u,
				19u, 20u, 21u, 33u, 56u, 123u, 154u, 32767u}) {
			for (unsigned levels : {17u, size < 17 ? size : 17u}) {
				ParticleBufferClass item(size, 0.0f, mode, levels);
				float limits[17], costs[17], values[18];
				item.LODMaxScreenSizes = limits;
				for (unsigned step = 0; step < 256; ++step) {
					const float scale = (step % 4 + 1) * 0.25f;
					for (int i = 0; i < 17; ++i) limits[i] = Sizes[i] * scale;
					item.LodBias = (random() & 127u) / 31.0f;
					const float threshold = limits[step % 16];
					float area = (random() % 10000) * 0.0002f;
					if (step % 5 == 0) area = 0;
					if (step % 5 == 1) area = threshold;
					if (step % 5 == 2) area = std::nextafter(threshold, 0.0f);
					if (step % 5 == 3) area = std::nextafter(threshold, 4.0f);
					const int expected = item.Original(area, values, costs);
					assert(expected == item.Calculate_Cost_Value_Arrays(area, item.Value, item.Cost));
					assert(!std::memcmp(values, item.Value, (levels + 1) * sizeof(float)));
					assert(!std::memcmp(costs, item.Cost, levels * sizeof(float)));
					for (int offset : {0, 1, 18, 20}) {
						float a[40] = {}, b[40] = {};
						const int before = item.Original(area, a + 1, a + offset);
						assert(before == item.Calculate_Cost_Value_Arrays(area, b + 1, b + offset));
						assert(!std::memcmp(a, b, sizeof(a)));
					}
				}
			}
		}
	}
}
'''

QUEUES = r'''
#include <cstdio>
#include <vector>
static int calls;
#include "predlod.cpp"

using Optimizer = PredictiveLODOptimizerClass;
struct Model : RenderObjClass {
	int level = 0, highest = 2, step = 1;
	int Class_ID() const override { return CLASSID_HLOD; }
	void Prepare_LOD(CameraClass &) override {}
	void Increment_LOD() override {
		std::printf("+%d ", id);
		assert(level < highest);
		++level;
	}
	void Decrement_LOD() override {
		std::printf("-%d ", id);
		assert(level > 0);
		--level;
	}
	float Get_Cost() const override { return step * (1 + level); }
	float Get_Value() const override { return !level ? AT_MIN_LOD : 4 - level; }
	float Get_Post_Increment_Value() const override { return level == highest ? AT_MAX_LOD : 3 - level; }
};

int main() {
	for (int n : {1, 2, 3, 17, 101, 213}) {
		Optimizer::Free();
		std::vector<Model> models(n);
		auto frame = [&](int direction, int mode, bool duplicate = false) {
			for (int i = 0; i < n; ++i) {
				auto &obj = models[i];
				obj.id = i;
				obj.step = 1 + i % 5;
				obj.highest = 2 + i % 3;
				obj.level = direction < 0 ? 0 : obj.highest;
				if (mode == 2 || (mode == 1 && i == n - 1)) obj.level = 1;
				Optimizer::Add_Object(&obj);
			}
			if (duplicate) Optimizer::Add_Object(&models.front());
			Optimizer::Add_Cost(7);
			const float budget = Optimizer::Get_Total_Cost() + direction;
			calls = 0;
			Optimizer::Optimize_LODs(budget);
			assert(calls == (!FAST || mode != 0));
			assert(Optimizer::Get_Total_Cost() == 0);
			for (const auto &obj : models) {
				assert(obj.Refs == 1);
				std::printf("=%d ", obj.level);
			}
			std::puts("");
		};
		for (int direction : {-1, 0, 1}) {
			frame(direction, 0, true);
			frame(direction, 0);
			frame(direction, 1); // last is the only candidate
			frame(direction, 0);
			frame(direction, 2); // mixed with equal values
		}
	}
	Optimizer::Free();
}
'''

RUN = r'''
int main() {
	check_particle_tables();
	CameraClass camera;
	RefPhysListClass none;
	auto run = [&](int budget, std::vector<RenderObjClass *> models) {
		std::vector<PhysClass> objects;
		for (RenderObjClass *model : models) objects.push_back(PhysClass{model});
		RefPhysListClass list;
		for (PhysClass &object : objects) list.push_back(&object);
		PhysicsSceneClass scene;
		scene.DynamicPolyBudget = budget;
		for (scene.CurrentFrameNumber = 1; scene.CurrentFrameNumber < 4; ++scene.CurrentFrameNumber) {
			scene.Optimize_LODs(camera, &list, &none, &none);
			for (PhysClass &object : objects) assert(object.Seen == scene.CurrentFrameNumber);
		}
		for (RenderObjClass *model : models) assert(model->Refs == 1);
	};
	const int low = RenegadeVitaPerformanceDefaults::Vita_Default().dynamic_budget;
	assert(low == 0);
	{ // One bullet impact, small on screen, next to soldiers that stay at Low.
		ParticleBufferClass impact(10, 0.0004f);
		SoldierClass soldiers[2];
		run(low, {&soldiers[0], &impact, &soldiers[1]});
		assert(impact.Level == 16);
		assert(soldiers[0].Level == 0 && soldiers[1].Level == 0);
	}
	{ // Many large fires together stay near the budget.
		std::vector<ParticleBufferClass> fires(40, ParticleBufferClass(200, 0.0040f));
		std::vector<RenderObjClass *> models;
		for (ParticleBufferClass &fire : fires) models.push_back(&fire);
		run(low, models);
		float cost = 0;
		for (ParticleBufferClass &fire : fires) cost += fire.Get_Cost();
		assert(cost > RENEGADE_VITA_PARTICLE_LOD_BUDGET / 2 && cost <= RENEGADE_VITA_PARTICLE_LOD_BUDGET + 25);
	}
	{ // A Medium budget keeps the original shared optimization.
		ParticleBufferClass impact(10, 0.0004f);
		SoldierClass soldiers[2];
		run(5000, {&soldiers[0], &impact, &soldiers[1]});
		assert(impact.Level == 16 && soldiers[0].Level == 1 && soldiers[1].Level == 1);
	}
	PredictiveLODOptimizerClass::Free();
}
'''


def body(path, start):
    source = path.read_text(encoding='latin-1')
    first = source.index(start)
    return source[first:source.index('\n}', first) + 3]


class ParticleLodBudgetTests(unittest.TestCase):
    def setUp(self):
        self.work = tempfile.TemporaryDirectory()
        self.addCleanup(self.work.cleanup)
        self.folder = Path(self.work.name)
        original = self.folder / 'ww3d2'
        original.mkdir()
        for name in ('predlod.cpp', 'part_buf.cpp'):
            (original / name).write_bytes((WW3D2 / name).read_bytes())
        patch = ROOT / 'port/patches/ww3d2-beta-lod-work.patch'
        subprocess.run(['patch', '-R', '-p1', '--batch', '--fuzz=0', '-i', str(patch)],
                       cwd=self.folder, check=True, stdout=subprocess.DEVNULL)
        self.original = original
        for name, digest in (
            ('predlod.cpp', 'f64fc4d3ca659c654169b77441d22436934571aa453af37ac8a64201584e6967'),
            ('part_buf.cpp', 'fa641896d3bce016f0e0d116213e89cdafc89db71b7d49f63384535b1f762448'),
        ):
            self.assertEqual(hashlib.sha256((original / name).read_bytes()).hexdigest(), digest)
        (self.folder / 'predlod.h').write_bytes((WW3D2 / 'predlod.h').read_bytes())
        (self.folder / 'vector.h').write_text('')

    def test_decisions_release_order_and_no_heap_at_limit(self):
        render = RENDOBJ.replace('1e30f', '__FLT_MAX__').replace('int Refs', 'int id; int Refs')
        render = render.replace('--Refs;', 'std::printf("r%d ", id); --Refs;')
        (self.folder / 'rendobj.h').write_text(render)
        traces = []
        for fast, root in enumerate((self.original, WW3D2)):
            impl = (root / 'predlod.cpp').read_text(encoding='latin1')
            start = impl.index('{', impl.index('void PredictiveLODOptimizerClass::AllocVisibleObjArrays('))
            (self.folder / 'predlod.cpp').write_text(impl[:start + 1] + '\n\t++calls;' + impl[start + 1:])
            subprocess.run(['g++', '-std=c++17', '-O1', '-g', '-fsanitize=address,undefined',
                            '-fno-sanitize-recover=all', f'-DFAST={fast}', '-x', 'c++', '-', '-o', 'queues'],
                           input=QUEUES, text=True, cwd=self.folder, check=True)
            traces.append(subprocess.check_output([str(self.folder / 'queues')], timeout=15))
        self.assertEqual(len(traces[0].splitlines()), 90)
        self.assertEqual(traces[0], traces[1])

    def test_low_detail_draws_small_effects(self):
        folder = self.folder
        source = BUFFER.read_text(encoding='latin1')
        self.assertEqual(source.count('Particle_LOD_Costs(RenderMode, MaxNum, LodCount, Cost);'), 2)
        helpers = source[source.index('static void Particle_LOD_Costs('):
                         source.index('ParticleBufferClass::ParticleBufferClass')]
        signature = 'int ParticleBufferClass::Calculate_Cost_Value_Arrays('
        old = body(self.original / 'part_buf.cpp', signature).replace('::Calculate_Cost_Value_Arrays(', '::Original(')
        (folder / 'rendobj.h').write_text(RENDOBJ)
        (folder / 'predlod.cpp').write_bytes((WW3D2 / 'predlod.cpp').read_bytes())
        (folder / 'test.cpp').write_text(
            MOCK.replace('@COST_HELPERS@', helpers) + body(BUFFER, signature) + old + TABLES +
            body(SCENE, 'void PhysicsSceneClass::Optimize_LODs\n') + RUN)
        subprocess.run(['g++', '-std=c++17', '-w', '-O1', '-g', '-fsanitize=address,undefined',
                        '-fno-sanitize-recover=all', '-I', str(folder), '-I', str(DEFAULTS),
                        str(folder / 'test.cpp'), str(folder / 'predlod.cpp'), '-o',
                        str(folder / 'test')], check=True)
        result = subprocess.run([str(folder / 'test')], capture_output=True, text=True, timeout=25)
        self.assertEqual(result.returncode, 0, result.stderr[-2000:])


if __name__ == '__main__':
    unittest.main()

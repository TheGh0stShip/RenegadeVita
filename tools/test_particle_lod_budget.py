"""Low geometry detail keeps impact and explosion particles.

The Vita starts with the original Low geometry budget of 0, and particle
buffers share that budget. The staged PhysicsSceneClass::Optimize_LODs and the
original PredictiveLODOptimizerClass are compiled here with buffers that use
the original particle cost and value arrays.
"""
from pathlib import Path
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

class ParticleBufferClass : public RenderObjClass {
public:
	ParticleBufferClass(unsigned particles, float area) : MaxNum(particles), Area(area) {}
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

RUN = r'''
int main() {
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
    def test_low_detail_draws_small_effects(self):
        with tempfile.TemporaryDirectory() as folder:
            folder = Path(folder)
            (folder / 'rendobj.h').write_text(RENDOBJ)
            (folder / 'vector.h').write_text('')
            for name in ('predlod.h', 'predlod.cpp'):
                (folder / name).write_bytes((WW3D2 / name).read_bytes())
            (folder / 'test.cpp').write_text(
                MOCK + body(BUFFER, 'int ParticleBufferClass::Calculate_Cost_Value_Arrays(') +
                body(SCENE, 'void PhysicsSceneClass::Optimize_LODs\n') + RUN)
            subprocess.run(['g++', '-std=c++17', '-w', '-g', '-fsanitize=address,undefined',
                            '-fno-sanitize-recover=all', '-I', str(folder), '-I', str(DEFAULTS),
                            str(folder / 'test.cpp'), str(folder / 'predlod.cpp'), '-o',
                            str(folder / 'test')], check=True)
            result = subprocess.run([str(folder / 'test')], capture_output=True, text=True)
        self.assertEqual(result.returncode, 0, result.stderr[-2000:])


if __name__ == '__main__':
    unittest.main()

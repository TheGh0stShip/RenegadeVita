// The zone samples positions before the scene integrates this frame's motion.
#include <cstdio>
#include "colmath.h"
#include "lineseg.h"
#include "obbox.h"

#define Debug_Say(x) ((void)0)
constexpr int TICKS_PER_SECOND = 1000;
namespace WW3D {
unsigned int now;
unsigned int Get_Sync_Time() { return now; }
}
namespace TimeManager {
int step;
int Get_Frame_Ticks() { return step; }
}

struct SmartGameObj {
	int id = 1;
	Vector3 position;
	bool live = true;
	const SmartGameObj *Peek_Physical_Object() const { return live ? this : nullptr; }
	int Get_ID() const { return id; }
	void Get_Position(Vector3 *p) const { *p = position; }
};
struct ScriptZoneGameObj {
	OBBoxClass BoundingBox{Vector3(0, 0, 0), Vector3(.125f, 1, 1)};
#include "zone_fields.inc"
};
#include "zone_method.inc"

static unsigned cases, errors;
static void cross(int previous, int current, float distance, bool expected,
                  unsigned gap = 0, float y = 0, int id = 1, unsigned origin = 1000)
{
	ScriptZoneGameObj zone{};
	SmartGameObj actor;
	WW3D::now = origin;
	TimeManager::step = previous;
	actor.position.Set(-distance * .5f, y, 0);
	const bool first = zone.Update_Sweep_Sample(&actor);
	WW3D::now += current + gap;
	TimeManager::step = current;
	actor.position.X = distance * .5f;
	actor.id = id;
	const bool second = zone.Update_Sweep_Sample(&actor);
	const bool duplicate = zone.Update_Sweep_Sample(&actor);
	++cases;
	if (first || second != expected || duplicate) {
		if (++errors <= 6)
			std::fprintf(stderr, "%d to %d ms, %.4f m, gap %u, y %.2f, id %d: expected 0 %d 0, got %d %d %d\n",
			             previous, current, distance, gap, y, id, expected, first, second, duplicate);
	}
}

int main()
{
	cross(67, 16, 1.005f, true);
	cross(16, 67, 1.12f, false);
	cross(20, 20, 1.0f, true);
	cross(20, 20, 1.001f, false);
	cross(67, 16, 1.005f, true, 0, 0, 1, 0xfffffff8U);
	cross(67, 16, 1.005f, false, 1);
	cross(67, 16, 1.005f, false, 0, 1.25f);
	cross(67, 16, 1.005f, false, 0, 0, 2);
	cross(67, 0, 1.005f, false);
	cross(0, 67, 1.005f, false);
	cross(67, 67, 0, false);
	cross(67, 67, .25f, false);
	for (int previous = 1; previous <= 100; ++previous)
		for (int current = 1; current <= 100; ++current)
			for (int speed = 5; speed <= 75; speed += 5) {
				int millimetres = speed * previous;
				cross(previous, current, millimetres / 1000.0f,
				      millimetres > 250 && speed <= 50);
			}
	if (errors) {
		std::fprintf(stderr, "%u failures in %u cases\n", errors, cases);
		return 1;
	}
	std::printf("PASS %u zone samples\n", cases);
}

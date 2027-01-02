// Who opens a door: the answer of the original, which compared both sides of the
// door with every object of the level, without that search while nobody is near.
// door_checks.inc is cut out of the staged doors.cpp.
#include "always.h"
#include "wwdebug.h"
#include "colmath.h"
#include "colmathinlines.h"
#include "obbox.h"
#include "aabox.h"
#include "matrix3.h"
#include "matrix3d.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <vector>

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "line %d: %s\n", __LINE__, #x); std::exit(1); } } while (0)
#undef WWPROFILE
#define WWPROFILE(name) do {} while (0)
#define DIAG_LOG(x) do {} while (0)
enum { DOOR_OPEN_OK = 0, DOOR_OPEN_LOCKED, DOOR_OPEN_NOONE };

struct SoldierGameObj;
struct VehicleGameObj;
struct PhysicalGameObj;
struct CombatPhysObserverClass {
	virtual PhysicalGameObj *As_PhysicalGameObj() { return nullptr; }
};
struct PhysClass {
	AABoxClass box;
	CombatPhysObserverClass *observer = nullptr;
	bool in_scene = true;
	CombatPhysObserverClass *Get_Observer() { return observer; }
	const AABoxClass &Get_Cull_Box() const { return box; }
};
struct PhysicalGameObj : CombatPhysObserverClass {
	PhysClass *phys = nullptr;
	PhysicalGameObj *As_PhysicalGameObj() override { return this; }
	PhysClass *Peek_Physical_Object() { return phys; }
	virtual SoldierGameObj *As_SoldierGameObj() { return nullptr; }
	virtual VehicleGameObj *As_VehicleGameObj() { return nullptr; }
};
struct SmartGameObj : PhysicalGameObj {
	bool human = false;
	bool Is_Human_Controlled() { return human; }
};
struct SoldierGameObj : SmartGameObj {
	int keys = 0;
	SoldierGameObj *As_SoldierGameObj() override { return this; }
	bool Has_Key(int key) { return (keys >> key) & 1; }
	void Get_Position(Vector3 *at) { *at = phys->box.Center; }
};
struct VehicleGameObj : SmartGameObj {
	SoldierGameObj *driver = nullptr;
	VehicleGameObj *As_VehicleGameObj() override { return this; }
	SoldierGameObj *Get_Driver() { return driver; }
};
static SoldierGameObj *COMBAT_STAR = nullptr;

template<class T> struct SLNode {
	T *data; SLNode *next;
	T *Data() { return data; }
	SLNode *Next() { return next; }
};
template<class T> struct SList {
	SLNode<T> *head = nullptr;
	SLNode<T> *Head() { return head; }
	void Add(T *item) { head = new SLNode<T>{ item, head }; }
};
struct GameObjManager {
	static SList<SmartGameObj> smart;
	static SList<SmartGameObj> *Get_Smart_Game_Obj_List() { return &smart; }
};
SList<SmartGameObj> GameObjManager::smart;

struct NonRefPhysListClass { std::vector<PhysClass *> found; };
struct NonRefPhysListIterator {
	NonRefPhysListClass *list; size_t at = 0;
	explicit NonRefPhysListIterator(NonRefPhysListClass *of) : list(of) {}
	bool Is_Done() { return at >= list->found.size(); }
	void Next() { ++at; }
	PhysClass *Peek_Obj() { return list->found[at]; }
};
static std::vector<PhysClass *> things;
static unsigned searches = 0;
struct PhysicsSceneClass {
	static PhysicsSceneClass *Get_Instance() { static PhysicsSceneClass scene; return &scene; }
	void Collect_Objects(const OBBoxClass &box, bool, bool, NonRefPhysListClass *list)
	{
		++searches;
		for (PhysClass *thing : things)
			if (thing->in_scene && CollisionMath::Overlap_Test(box, thing->box) != CollisionMath::OUTSIDE)
				list->found.push_back(thing);
	}
};

struct DoorPhysDefClass { OBBoxClass TriggerZone1, TriggerZone2; int LockCode = 0; bool DoorOpensForVehicles = false; };
struct DoorPhysClass {
	DoorPhysDefClass def;
	Matrix3D transform;
	const DoorPhysDefClass *Get_DoorPhysDef() const { return &def; }
	const Matrix3D &Get_Transform() const { return transform; }
	int Get_ID() const { return 1; }
	int Can_Open_Door(void);
	int Check_Door_Trigger(const OBBoxClass &zone);
	bool Can_Unlock_Me(SoldierGameObj *soldier) const;
	int Original()
	{
		OBBoxClass zone1, zone2;
		OBBoxClass::Transform(transform, def.TriggerZone1, &zone1);
		OBBoxClass::Transform(transform, def.TriggerZone2, &zone2);
		const int first = Check_Door_Trigger(zone1);
		if (first == DOOR_OPEN_OK) return DOOR_OPEN_OK;
		const int second = Check_Door_Trigger(zone2);
		if (second == DOOR_OPEN_OK) return DOOR_OPEN_OK;
		return first == DOOR_OPEN_LOCKED || second == DOOR_OPEN_LOCKED ? DOOR_OPEN_LOCKED : DOOR_OPEN_NOONE;
	}
};
// Model the roster independently of the original human-control flag.
#define RENEGADE_A4_ORIGINAL_FRONTEND 1
#define RENEGADE_VITA_M00_DEMO 0
namespace RenegadeMatchBots {
static SoldierGameObj *member = nullptr;
struct Session {
	static bool Owns(SoldierGameObj *soldier) { return soldier && soldier == member; }
};
}
#include "door_checks.inc"

static unsigned seed = 21;
static float Random(float low, float high)
{
	seed = seed * 1103515245U + 12345U;
	return low + (high - low) * float((seed >> 8) & 0xffffU) / 65535.0F;
}

int main()
{
	std::vector<DoorPhysClass> doors(60);
	for (size_t i = 0; i < doors.size(); ++i) {
		DoorPhysClass &door = doors[i];
		door.transform.Make_Identity();
		door.transform.Rotate_Z(Random(-3.2F, 3.2F));
		door.transform.Set_Translation(Vector3(Random(-150.0F, 150.0F), Random(-150.0F, 150.0F), Random(-10.0F, 10.0F)));
		const Vector3 size(Random(1.0F, 2.5F), Random(1.0F, 2.5F), Random(1.0F, 2.0F));
		door.def.TriggerZone1 = OBBoxClass(Vector3(0.0F, size.Y, size.Z), size, Matrix3(true));
		door.def.TriggerZone2 = OBBoxClass(Vector3(0.0F, -size.Y, size.Z), size, Matrix3(true));
		door.def.LockCode = i % 3 == 0 ? int(i % 5) : 0;
		door.def.DoorOpensForVehicles = i % 2 == 0;
	}
	std::vector<SmartGameObj *> people;
	std::vector<CombatPhysObserverClass *> scenery;
	for (int i = 0; i < 420; ++i) {
		PhysClass *const thing = new PhysClass;
		if (i % 4 == 0) {
			SmartGameObj *obj;
			if (i % 20 == 0) {
				VehicleGameObj *const vehicle = new VehicleGameObj;
				if (i % 40 == 0 && !people.empty()) vehicle->driver = people.back()->As_SoldierGameObj();
				obj = vehicle;
			} else {
				SoldierGameObj *const soldier = new SoldierGameObj;
				soldier->human = i % 48 == 4;
				soldier->keys = int(Random(0.0F, 31.0F));
				if (soldier->human) COMBAT_STAR = soldier;
				obj = soldier;
			}
			// A list may hold someone who has no body.
			obj->phys = i == 408 ? nullptr : thing;
			thing->observer = obj;
			thing->in_scene = i % 28 != 0;
			GameObjManager::smart.Add(obj);
			people.push_back(obj);
			if (i == 408) thing->in_scene = false;
		} else if (i % 4 == 1) {
			thing->observer = new PhysicalGameObj;
		} else if (i % 4 == 2) {
			thing->observer = new CombatPhysObserverClass;
		}
		things.push_back(thing);
	}

	unsigned answers[3] = {}, asked = 0, original = 0;
	for (int round = 0; round < 400; ++round) {
		for (size_t i = 0; i < things.size(); ++i) {
			AABoxClass &box = things[i]->box;
			box.Extent = Vector3(Random(0.2F, 1.5F), Random(0.2F, 1.5F), Random(0.5F, 1.5F));
			if (i % 23 == 0) box.Extent[i % 3] = 0.0F;
			box.Center = Vector3(Random(-150.0F, 150.0F), Random(-150.0F, 150.0F), Random(-10.0F, 10.0F));
			if (i % 3 != 2) {
				// At a door, or a hair beside its zones.
				const DoorPhysClass &door = doors[(i + size_t(round)) % doors.size()];
				OBBoxClass zone;
				OBBoxClass::Transform(door.transform, door.def.TriggerZone1, &zone);
				Vector3 reach;
				zone.Compute_Axis_Aligned_Extent(&reach);
				const int axis = int(i / 3 % 3);
				box.Center = zone.Center;
				box.Center[axis] += (round % 2 ? 1.0F : -1.0F) * (reach[axis] + box.Extent[axis] + Random(-0.2F, 0.2F));
			}
		}
		for (DoorPhysClass &door : doors) {
			searches = 0;
			const int expected = door.Original();
			original += searches;
			searches = 0;
			CHECK(door.Can_Open_Door() == expected);
			asked += searches;
			++answers[expected];
		}
	}
	CHECK(answers[DOOR_OPEN_OK] > 500U && answers[DOOR_OPEN_LOCKED] > 100U && answers[DOOR_OPEN_NOONE] > 5000U);

	// The hour in which nobody comes along: no search at all.
	for (PhysClass *thing : things) thing->box.Center = Vector3(Random(-150.0F, 150.0F), Random(-150.0F, 150.0F), 80.0F);
	searches = 0;
	for (DoorPhysClass &door : doors) CHECK(door.Can_Open_Door() == DOOR_OPEN_NOONE);
	CHECK(searches == 0U);

	DoorPhysClass door = doors.front();
	OBBoxClass zone;
	OBBoxClass::Transform(door.transform, door.def.TriggerZone1, &zone);
	SoldierGameObj bot;
	PhysClass body;
	body.box.Center = zone.Center;
	body.box.Extent = Vector3(0.4f, 0.4f, 0.9f);
	bot.phys = &body;
	body.observer = &bot;
	things.push_back(&body);
	GameObjManager::smart.Add(&bot);
	door.def.LockCode = 0;
	CHECK(door.Can_Open_Door() == DOOR_OPEN_NOONE);
	RenegadeMatchBots::member = &bot;
	CHECK(door.Can_Open_Door() == DOOR_OPEN_OK);
	door.def.LockCode = 2;
	CHECK(door.Can_Open_Door() == DOOR_OPEN_LOCKED);
	bot.keys = 1 << 2;
	CHECK(door.Can_Open_Door() == DOOR_OPEN_OK);
	RenegadeMatchBots::member = nullptr;
	CHECK(door.Can_Open_Door() == DOOR_OPEN_NOONE);
	std::printf("doors PASS open=%u locked=%u nobody=%u searches=%u original=%u\n", answers[0], answers[1], answers[2],
		asked, original);
	std::fflush(stdout);
	std::_Exit(0);
}

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita

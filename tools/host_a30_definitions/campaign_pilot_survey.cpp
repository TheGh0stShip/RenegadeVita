// Lists what a route can refer to: scripted objects, zones and spawners.
#include "combat.h"
#include "combatchunkid.h"
#include "damageablegameobj.h"
#include "damagezone.h"
#include "doors.h"
#include "elevator.h"
#include "gameobjmanager.h"
#include "gameobjobserver.h"
#include "obbox.h"
#include "accessiblephys.h"
#include "movephys.h"
#include "physcoltest.h"
#include "staticphys.h"
#include "pathmgr.h"
#include "pathobject.h"
#include "pathsolve.h"
#include "phys.h"
#include "persistfactory.h"
#include "pscene.h"
#include "../../staging/scripts/scripts.h"
#include "pscene.h"
#include "scriptzone.h"
#include "smartgameobj.h"
#include "soldier.h"
#include "spawn.h"
#include "transition.h"

#include <chrono>
#include <stdio.h>
#include <stdlib.h>
#include <set>
#include <string>
#include <string.h>
#include <vector>

extern int Get_Script_Count(void);
extern const char *Get_Script_Name(int index);

static void Print_Zone(const char *name, const Matrix3D &tm, const OBBoxClass &local)
{
	OBBoxClass box;
	OBBoxClass::Transform(tm, local, &box);
	printf(" %s=%.1f,%.1f,%.1f/%.1f,%.1f,%.1f", name, box.Center.X, box.Center.Y, box.Center.Z,
		box.Extent.X, box.Extent.Y, box.Extent.Z);
}

// Lifts and doors with the zones that work them and the key they ask for.
static void Survey_Ways()
{
	PhysicsSceneClass *scene = PhysicsSceneClass::Get_Instance();
	{
		RefPhysListIterator it = scene->Get_Static_Anim_Object_Iterator();
		for (it.First(); !it.Is_Done(); it.Next()) {
			PhysClass *part = it.Peek_Obj();
			const Matrix3D &tm = part->Get_Transform();
			if (ElevatorPhysClass *lift = part->As_ElevatorPhysClass()) {
				const ElevatorPhysDefClass *def = lift->Get_ElevatorPhysDef();
				printf("survey lift id=%u model=%s key=%d", unsigned(lift->Get_ID()), lift->Peek_Model() ? lift->Peek_Model()->Get_Name() : "-",
					lift->Get_Lock_Code());
				static const char *const names[] = {"low_call", "low_inside", "high_call", "high_inside"};
				for (int i = 0; i < ZONE_MAX; ++i) Print_Zone(names[i], tm, def->Get_Zone(ELEVATOR_ZONE(i)));
				printf("\n");
			} else if (DoorPhysClass *door = part->As_DoorPhysClass()) {
				printf("survey door id=%u model=%s key=%d vehicles=%d", unsigned(door->Get_ID()),
					door->Peek_Model() ? door->Peek_Model()->Get_Name() : "-", door->Get_Lock_Code(), door->Get_DoorPhysDef()->Is_Vehicle_Door());
				Print_Zone("zone1", tm, door->Get_DoorPhysDef()->Get_Trigger_Zone1());
				Print_Zone("zone2", tm, door->Get_DoorPhysDef()->Get_Trigger_Zone2());
				printf("\n");
			}
		}
	}
}

void Campaign_Pilot_Survey()
{
	std::set<std::string> known;
	for (int i = 0; i < Get_Script_Count(); ++i) known.insert(Get_Script_Name(i));
	for (SLNode<BaseGameObj> *node = GameObjManager::Get_Game_Obj_List()->Head(); node; node = node->Next()) {
		ScriptableGameObj *object = node->Data()->As_ScriptableGameObj();
		if (!object) continue;
		Vector3 at(0, 0, 0);
		object->Get_Position(&at);
		DamageableGameObj *body = object->As_DamageableGameObj();
		printf("survey object id=%d preset=\"%s\" pos=%.1f,%.1f,%.1f team=%d", object->Get_ID(), object->Get_Definition().Get_Name(),
			at.X, at.Y, at.Z, body ? body->Get_Player_Type() : -9);
		if (ScriptZoneGameObj *zone = object->As_ScriptZoneGameObj()) {
			const OBBoxClass &box = zone->Get_Bounding_Box();
			printf(" zone=%.1f,%.1f,%.1f", box.Extent.X, box.Extent.Y, box.Extent.Z);
		}
		const GameObjObserverList &observers = object->Get_Observers();
		for (int i = 0; i < observers.Count(); ++i) {
			const char *name = observers[i]->Get_Name();
			if (!name || !known.count(name)) continue;
			char values[512] = {};
			static_cast<ScriptImpClass *>(observers[i])->Get_Parameters_String(values, sizeof(values));
			printf(" script=%s(%s)", name, values);
		}
		printf("\n");
	}
	for (SLNode<BaseGameObj> *node = GameObjManager::Get_Game_Obj_List()->Head(); node; node = node->Next()) {
		if (node->Data()->Get_Factory().Chunk_ID() != CHUNKID_GAME_OBJECT_DAMAGE_ZONE) continue;
		DamageZoneGameObj *zone = static_cast<DamageZoneGameObj *>(node->Data());
		const OBBoxClass &box = zone->Get_Bounding_Box();
		const Vector3 along = box.Basis.Get_X_Vector();
		printf("survey damage_zone id=%d preset=\"%s\" pos=%.1f,%.1f,%.1f zone=%.1f,%.1f,%.1f along=%.2f,%.2f\n", zone->Get_ID(),
			zone->Get_Definition().Get_Name(), box.Center.X, box.Center.Y, box.Center.Z, box.Extent.X, box.Extent.Y, box.Extent.Z,
			along.X, along.Y);
	}
	const DynamicVectorClass<SpawnerClass *> spawners = SpawnManager::Get_Spawner_List();
	for (int i = 0; i < spawners.Count(); ++i) {
		const Vector3 at = spawners[i]->Get_TM().Get_Translation();
		printf("survey spawner id=%d preset=\"%s\" pos=%.1f,%.1f,%.1f enabled=%d\n", spawners[i]->Get_ID(),
			spawners[i]->Get_Definition().Get_Name(), at.X, at.Y, at.Z, spawners[i]->Diagnostic_Enabled());
	}
	Survey_Ways();
}

// What the pathfinder can reach: "x,y,z;x,y,z;..." asks for every pair, with no key, key 1, 2, 3 and all of them.
void Campaign_Pilot_Survey_Paths(const char *points)
{
	std::vector<Vector3> list;
	for (const char *at = points; at && *at; at = strchr(at, ';'), at = at ? at + 1 : NULL) {
		Vector3 point;
		if (sscanf(at, "%f,%f,%f", &point.X, &point.Y, &point.Z) == 3) list.push_back(point);
	}
	DynamicVectorClass<TransitionInstanceClass *> ladders;
	TransitionManager::Build_Ladder_List(ladders);
	for (int i = 0; i < ladders.Count(); ++i) {
		const Vector3 at = ladders[i]->Get_Zone().Center, to = ladders[i]->Get_Ending_TM().Get_Translation();
		printf("survey ladder type=%d at=%.1f,%.1f,%.1f to=%.1f,%.1f,%.1f\n", ladders[i]->Get_Type(), at.X, at.Y, at.Z, to.X, to.Y, to.Z);
	}
	RefPhysListIterator statics = PhysicsSceneClass::Get_Instance()->Get_Static_Object_Iterator();
	for (statics.First(); !statics.Is_Done(); statics.Next()) {
		StaticPhysClass *fixed = statics.Peek_Obj()->As_StaticPhysClass();
		AccessiblePhysClass *lock = fixed ? fixed->As_AccessiblePhysClass() : NULL;
		if (!lock) continue;
		const Vector3 at = lock->Get_Transform().Get_Translation();
		printf("survey mechanism id=%d model=%s lock=%d lift=%d at=%.1f,%.1f,%.1f\n", lock->Get_ID(),
			lock->Peek_Model() ? lock->Peek_Model()->Get_Name() : "-", lock->Get_Lock_Code(), lock->As_ElevatorPhysClass() != NULL, at.X, at.Y, at.Z);
	}
	MoveablePhysClass *body = CombatManager::Get_The_Star()->Peek_Physical_Object()->As_MoveablePhysClass();
	for (size_t from = 0; from < list.size(); ++from) {
		printf("survey path from=%.1f,%.1f,%.1f to=", list[from].X, list[from].Y, list[from].Z);
		for (size_t to = 0; to < list.size(); ++to) {
			if (to == from) { printf(" -"); continue; }
			static const int rings[] = {0, 1 << 1, 1 << 2, 1 << 3, -1};
			char text[6] = {};
			double took = 0;	// longest search; one that is not over when a script repeats its order starts anew
			for (int keys = 0; keys < 5; ++keys) {
				PathSolveClass *solver = PathMgrClass::Request_Path_Object();
				PathObjectClass shape;
				shape.Initialize(*body);
				shape.Set_Key_Ring(rings[keys]);
				solver->Set_Path_Object(shape);
				solver->Set_Priority(1000);
				solver->Reset(list[from], list[to], 2.0f);
				const auto began = std::chrono::steady_clock::now();
				for (int i = 0; i < 4000 && solver->Get_State() == PathSolveClass::THINKING; ++i)
					PathMgrClass::Resolve_Paths(list[from], 5);
				took = std::max(took, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - began).count());
				text[keys] = char('0' + solver->Get_State());
				PathMgrClass::Return_Path_Object(solver);
			}
			printf(" %s/%.1fms", text, took);
		}
		printf("\n");
	}
	fflush(stdout);
}

// Floors under a grid: "x0,y0,x1,y1,step,top,bottom".
void Campaign_Pilot_Survey_Floors(const char *area)
{
	float x0, y0, x1, y1, step, top, bottom;
	if (sscanf(area, "%f,%f,%f,%f,%f,%f,%f", &x0, &y0, &x1, &y1, &step, &top, &bottom) != 7) return;
	PhysClass *body = CombatManager::Get_The_Star()->Peek_Physical_Object();
	body->Inc_Ignore_Counter();
	for (float y = y0; y <= y1; y += step) {
		printf("survey floor y=%.1f", y);
		for (float x = x0; x <= x1; x += step) {
			std::string floors;
			for (float z = top; z > bottom;) {
				CastResultStruct result;
				LineSegClass ray(Vector3(x, y, z), Vector3(x, y, bottom));
				PhysRayCollisionTestClass test(ray, &result, SOLDIER_COLLISION_GROUP);
				PhysicsSceneClass::Get_Instance()->Cast_Ray(test);
				if (result.StartBad) { z -= 0.3f; continue; }
				if (result.Fraction >= 1) break;
				z -= result.Fraction * (z - bottom);
				if (result.Normal.Z > 0.3f) {
					// '*': there is no room for a soldier here
					CastResultStruct room;
					OBBoxClass box(Vector3(x, y, z + 1.05f), Vector3(0.35f, 0.35f, 0.65f));
					PhysOBBoxCollisionTestClass fits(box, Vector3(0, 0, 0.05f), &room, SOLDIER_COLLISION_GROUP);
					PhysicsSceneClass::Get_Instance()->Cast_OBBox(fits);
					char text[16];
					snprintf(text, sizeof(text), "%s%.1f%s", floors.empty() ? "" : "/", z, room.StartBad ? "*" : "");
					floors += text;
				}
				z -= 0.3f;
			}
			printf(" %.1f:%s", x, floors.c_str());
		}
		printf("\n");
	}
	body->Dec_Ignore_Counter();
	fflush(stdout);
}

// Who killed whom: a failed mission is often the death of somebody far away.
namespace {
struct DeathReport final : GameObjObserverClass {
	static const char *Name(GameObject *object) {
		return object ? static_cast<ScriptableGameObj *>(object)->Get_Definition().Get_Name() : "-";
	}
	const char *Get_Name() override { return "pilot death report"; }
	void Attach(GameObject *) override {}
	void Detach(GameObject *) override {}
	void Created(GameObject *) override {}
	void Destroyed(GameObject *) override {}
	void Killed(GameObject *object, GameObject *killer) override {
		ScriptableGameObj *dead = static_cast<ScriptableGameObj *>(object);
		Vector3 at(0, 0, 0);
		dead->Get_Position(&at);
		printf("A4 campaign pilot: death id=%d preset=%s team=%d pos=%.1f,%.1f,%.1f by=%d %s\n", dead->Get_ID(), Name(object),
			dead->As_DamageableGameObj()->Get_Player_Type(), at.X, at.Y, at.Z,
			killer ? static_cast<ScriptableGameObj *>(killer)->Get_ID() : 0, Name(killer));
	}
	void Damaged(GameObject *, GameObject *, float) override {}
	void Custom(GameObject *, int, int, GameObject *) override {}
	void Sound_Heard(GameObject *, const CombatSound &) override {}
	void Enemy_Seen(GameObject *, GameObject *) override {}
	void Timer_Expired(GameObject *, int) override {}
	void Animation_Complete(GameObject *, const char *) override {}
	void Poked(GameObject *, GameObject *) override {}
	void Entered(GameObject *, GameObject *) override {}
	void Exited(GameObject *, GameObject *) override {}
	void Action_Complete(GameObject *, int, ActionCompleteReason) override {}
} death_report;
}

void Campaign_Pilot_Watch_Deaths()
{
	// Never the player: his observers are saved and travel to the next mission.
	for (SLNode<BaseGameObj> *node = GameObjManager::Get_Game_Obj_List()->Head(); node; node = node->Next()) {
		ScriptableGameObj *object = node->Data()->As_ScriptableGameObj();
		if (!object || !object->As_DamageableGameObj()) continue;
		if (static_cast<BaseGameObj *>(CombatManager::Get_The_Star()) == object) continue;
		if (!object->As_SmartGameObj() && !object->Get_Observers().Count()) continue;
		bool watched = false;
		for (int i = 0; i < object->Get_Observers().Count(); ++i) watched = watched || object->Get_Observers()[i] == &death_report;
		if (!watched) object->Add_Observer(&death_report);
	}
}

// Why does somebody stand still: every two seconds, for a preset name part, what he wants and who is in his way.
void Campaign_Pilot_Watch_Walkers(const char *name, unsigned milliseconds)
{
	static unsigned next = 0;
	if (milliseconds < next && next - milliseconds <= 2000) return;
	next = milliseconds + 2000;
	for (SLNode<BaseGameObj> *node = GameObjManager::Get_Game_Obj_List()->Head(); node; node = node->Next()) {
		PhysicalGameObj *physical = node->Data()->As_PhysicalGameObj();
		SoldierGameObj *soldier = physical ? physical->As_SoldierGameObj() : NULL;
		if (!soldier || soldier->Is_Human_Controlled() || !strstr(soldier->Get_Definition().Get_Name(), name)) continue;
		Vector3 at;
		soldier->Get_Position(&at);
		ActionClass *action = soldier->Get_Action();
		const Vector3 to = action->Get_Parameters().MoveLocation;
		printf("walker t=%.1f id=%d at=%.2f,%.2f,%.2f to=%.1f,%.1f,%.1f active=%d busy=%d priority=%.0f blocked=%d", milliseconds * 0.001f,
			soldier->Get_ID(), at.X, at.Y, at.Z, to.X, to.Y, to.Z, action->Is_Active(), action->Is_Busy(),
			float(action->Get_Parameters().Priority), soldier->Is_Soldier_Blocked(at));
		for (SLNode<BaseGameObj> *other = GameObjManager::Get_Game_Obj_List()->Head(); other; other = other->Next()) {
			PhysicalGameObj *body = other->Data()->As_PhysicalGameObj();
			SoldierGameObj *near_by = body ? body->As_SoldierGameObj() : NULL;
			Vector3 there;
			if (!near_by || near_by == soldier) continue;
			near_by->Get_Position(&there);
			if ((there - at).Length() > 3) continue;
			const Vector3 goal = near_by->Get_Action()->Get_Parameters().MoveLocation;
			printf(" near=%d:%s:%.2f,%.2f dead=%d goal=%.1f,%.1f", near_by->Get_ID(), near_by->Get_Definition().Get_Name(),
				there.X - at.X, there.Y - at.Y, near_by->Is_Dead(), goal.X, goal.Y);
		}
		printf("\n");
	}
}

// Does a soldier get there: "preset;goal;start;start;..." sends one after the other, 20 seconds each, and says where he ended.
// The order is given once, or again every second with a leading '*'.
void Campaign_Pilot_Survey_Walk(const char *spec, unsigned milliseconds)
{
	static std::string preset;
	static std::vector<Vector3> points;
	static size_t next = 1;
	static int walker = 0;
	static unsigned begin = 0, ordered = 0, moved = 0;
	static Vector3 last;
	static bool again = false;
	if (preset.empty()) {
		again = *spec == '*';
		preset = spec + again;
		for (size_t at = preset.find(';'); at != std::string::npos; at = preset.find(';', at + 1)) {
			Vector3 point;
			if (sscanf(preset.c_str() + at + 1, "%f,%f,%f", &point.X, &point.Y, &point.Z) == 3) points.push_back(point);
		}
		preset.resize(preset.find(';'));
	}
	if (points.size() < 2 || milliseconds < 3000) return;
	GameObject *object = walker ? Commands->Find_Object(walker) : NULL;
	const bool order = !object || (again && milliseconds - ordered >= 1000);
	if (!object) {
		if (walker) printf("survey walk start=%.2f,%.2f,%.2f gone\n", points[next - 1].X, points[next - 1].Y, points[next - 1].Z);
		walker = 0;
		if (next >= points.size()) return;
		object = Commands->Create_Object(preset.c_str(), points[next]);
		if (!object) return;
		walker = Commands->Get_ID(object);
		Commands->Innate_Disable(object);
		last = points[next++];
		begin = moved = milliseconds;
	}
	if (order) {
		ActionParamsStruct params;
		params.Set_Basic(0L, 100, 100);
		params.Set_Movement(points[0], .8f, 1.0f);
		Commands->Action_Goto(object, params);
		ordered = milliseconds;
	}
	const Vector3 at = Commands->Get_Position(object);
	if ((at - last).Length() > 0.05f) { last = at; moved = milliseconds; }
	const bool there = (at - points[0]).Length() < 1.6f;
	if (!there && milliseconds - begin < 20000) return;
	PhysicalGameObj *physical = object->As_PhysicalGameObj();
	SoldierGameObj *soldier = physical ? physical->As_SoldierGameObj() : NULL;
	printf("survey walk start=%.2f,%.2f,%.2f %s seconds=%.1f end=%.2f,%.2f,%.2f still=%.1f active=%d blocked=%d\n", points[next - 1].X, points[next - 1].Y,
		points[next - 1].Z, there ? "arrived" : "STOPPED", (milliseconds - begin) * 0.001f, at.X, at.Y, at.Z, (milliseconds - moved) * 0.001f,
		soldier && soldier->Get_Action()->Is_Active(), soldier && soldier->Is_Soldier_Blocked(at));
	Commands->Destroy_Object(object);
	walker = 0;
}

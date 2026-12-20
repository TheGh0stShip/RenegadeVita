#pragma once
#include "action.h"
#include "scriptevents.h"
#include "physcoltest.h"

// Test the two retail Bigguns cinematics through real damage callbacks.
struct M03CannonProbe {
	bool withdrawing = false;
	bool arrived = false;
	float initial_distance = 0;

	bool Trigger(bool direct) {
		return direct ? Hit(1100002) : Hit(300058) && Hit(300059);
	}

	// One cannon hit on either side of the save exercises the script's
	// persisted damage counter and the remaining shore SAM lookup together.
	bool Radio(unsigned cycle, int destroyed) {
		if (cycle == 1 && !Hit(destroyed)) return false;
		auto *removed = GameObjManager::Find_ScriptableGameObj(destroyed);
		auto *remaining = GameObjManager::Find_ScriptableGameObj(destroyed == 300058 ? 300059 : 300058);
		auto *sam = remaining ? remaining->As_DamageableGameObj() : nullptr;
		if (!sam || sam->Get_Defense_Object()->Get_Health() <= 0 ||
			(removed && !removed->Is_Delete_Pending() && (!removed->As_DamageableGameObj() ||
				removed->As_DamageableGameObj()->Get_Defense_Object()->Get_Health() > 0))) return false;
		auto *source = GameObjManager::Find_ScriptableGameObj(1100002);
		auto *gun = source && source->As_PhysicalGameObj() ? source->As_PhysicalGameObj()->As_ArmedGameObj() : nullptr;
		auto *target = GameObjManager::Find_ScriptableGameObj(1100003);
		auto *boat = target ? target->As_SmartGameObj() : nullptr;
		if (!gun || !boat) return false;
		const float before = boat->Get_Defense_Object()->Get_Health();
		OffenseObjectClass hit(1.0f, ArmorWarheadManager::Get_Warhead_Type("STEEL"), gun);
		boat->Apply_Damage_Extended(hit);
		const float after = boat->Get_Defense_Object()->Get_Health();
		bool warning = false;
		for (int i = 0; i < ConversationMgrClass::Get_Active_Conversation_Count(); ++i) {
			auto *active = ConversationMgrClass::Peek_Active_Conversation_For_Diagnostics(i);
			if (active && active->Get_Action_ID_For_Diagnostics() == 100029) warning = true;
		}
		printf("a31.m03_radio cycle=%u destroyed=%d health=%g/%g warning=%d\n",
			cycle, destroyed, before, after, warning);
		return after > 0 && warning == (cycle == 2);
	}

	bool Hit(int id) {
		auto *obj = GameObjManager::Find_ScriptableGameObj(id);
		auto *unit = obj ? obj->As_DamageableGameObj() : nullptr;
		auto *player = CombatManager::Get_The_Star();
		if (!unit || !player || unit->Get_Defense_Object()->Get_Health() <= 0) return false;
		printf("a31.m03_hit id=%d preset=%s\n", id, unit->Get_Definition().Get_Name());
		if (auto *target = unit->As_PhysicalGameObj()) {
			const auto origin = player->Get_Look_Transform().Get_Translation();
			const auto aim = target->Get_Bullseye_Position();
			CastResultStruct result;
			PhysRayCollisionTestClass ray(LineSegClass(origin, aim), &result, BULLET_COLLISION_GROUP);
			player->Peek_Physical_Object()->Inc_Ignore_Counter();
			PhysicsSceneClass::Get_Instance()->Cast_Ray(ray);
			player->Peek_Physical_Object()->Dec_Ignore_Counter();
			printf("a31.m03_sightline id=%d distance=%g start_bad=%d fraction=%g target_hit=%d\n",
				id, (aim - origin).Length(), result.StartBad, result.Fraction,
				ray.CollidedPhysObj == target->Peek_Physical_Object());
		}
		const auto &scripts = unit->Get_Observers();
		for (int i = 0; i < scripts.Count(); ++i) {
			auto *observer = scripts[i];
			if (!observer || !observer->Get_Name()) continue;
			char args[256] = {};
			if (!strcmp(observer->Get_Name(), "M00_Trigger_When_Killed_RMV"))
				static_cast<ScriptClass *>(observer)->Get_Parameters_String(args, sizeof(args) - 1);
			printf("a31.m03_binding id=%d name=%s args=%s\n", id, observer->Get_Name(), args);
		}
		OffenseObjectClass damage(50000.0f, ArmorWarheadManager::Get_Warhead_Type("STEEL"), player);
		unit->Apply_Damage(damage);
		return true;
	}

	bool Observe(unsigned frame, bool direct, bool last, bool full_route) {
		auto *obj = GameObjManager::Find_ScriptableGameObj(1100003);
		auto *boat = obj ? obj->As_SmartGameObj() : nullptr;
		if (!boat) return false;
		const auto &params = boat->Get_Action()->Get_Parameters();
		Vector3 pos;
		boat->Get_Position(&pos);
		const Vector3 goal(-58.0f,222.0f,-1.120f);
		const float distance = (pos - goal).Length();
		const bool active = boat->Get_Action()->Is_Acting();
		const bool retreat = active && params.ActionID == 40 && !params.MovePathfind &&
			(params.MoveLocation - goal).Length() < 0.01f;
		auto *gun = GameObjManager::Find_ScriptableGameObj(1100002);
		const bool cannon = gun != nullptr;
		int status = -1;
		for (int i = 0; i < ObjectiveManager::Get_Objective_Count(); ++i) {
			const auto *objective = ObjectiveManager::Get_Objective(i);
			if (objective && objective->ID == 1006) status = objective->Status;
		}
		const bool reached = !arrived && (retreat || withdrawing) && distance <= 5.0f;
		arrived |= reached;
		if (frame == 60 || frame == 61 || frame % 300 == 0 || retreat != withdrawing || last || reached)
			printf("a31.m03_cannon frame=%u cannon=%d asleep=%d status=%d active=%d action=%d retreat=%d distance=%g pos=%g,%g reached=%d\n",
				frame, cannon, gun && gun->Is_Hibernating(), status, active, params.ActionID, retreat, distance, pos.X, pos.Y, arrived);
		if (retreat && !withdrawing) initial_distance = distance;
		withdrawing = retreat;
		return !last || (!cannon && (full_route ? arrived && distance <= 5.0f && !active :
			retreat && distance < initial_distance) &&
			(!direct || status == ObjectiveManager::STATUS_ACCOMPLISHED));
	}
};

// Move the host player into a retail zone. Only the engine dispatches Entered.
static bool Enter_M03_Route_Zone(unsigned route)
{
	auto *player = CombatManager::Get_The_Star();
	if (!player) return false;
	ScriptableGameObj *selected = nullptr;
	const bool alternate = route == 2 && getenv("A31_HOST_M03_ALT_CANNON");
	int matches = 0;
	for (auto *node = GameObjManager::Get_Game_Obj_List()->Head(); node; node = node->Next()) {
		auto *obj = node->Data()->As_ScriptableGameObj();
		if (!obj || !obj->As_ScriptZoneGameObj() || obj->Is_Delete_Pending()) continue;
		const auto &scripts = obj->Get_Observers();
		for (int i = 0; i < scripts.Count(); ++i) {
			auto *observer = scripts[i];
			if (!observer || !observer->Get_Name() || strcmp(observer->Get_Name(), "RMV_Trigger_Zone")) continue;
			char args[128] = {};
			static_cast<ScriptClass *>(observer)->Get_Parameters_String(args, sizeof(args) - 1);
			if (strcmp(args, route == 1 ? "1100003,2000,1" : "1100003,2000,2")) continue;
			++matches;
			if (!selected || (alternate ? obj->Get_ID() > selected->Get_ID() : obj->Get_ID() < selected->Get_ID()))
				selected = obj;
			break;
		}
	}
	// Steam M03 has one village trigger and two cannon triggers.
	if (!selected || matches != (route == 1 ? 1 : 2)) return false;
	Vector3 center;
	selected->Get_Position(&center);
	printf("a31.m03_zone route=%u id=%d center=%g,%g,%g\n", route, selected->Get_ID(), center.X, center.Y, center.Z);
	player->Set_Position(center);
	return true;
}

static bool Check_M03_Route(unsigned route, unsigned frame, float &initial_distance, bool entered, bool last)
{
	auto *obj = GameObjManager::Find_ScriptableGameObj(1100003);
	auto *boat = obj ? obj->As_SmartGameObj() : nullptr;
	if (!boat) return false;
	const auto &params = boat->Get_Action()->Get_Parameters();
	const Vector3 expected = route == 1 ? Vector3(90.23f,-281.24f,0) : Vector3(296.09f,37.22f,0);
	Vector3 pos;
	boat->Get_Position(&pos);
	printf("a31.m03_route route=%u frame=%u pos=%g,%g target=%g,%g speed=%g active=%d path=%d\n",
		route, frame, pos.X, pos.Y, params.MoveLocation.X, params.MoveLocation.Y, params.MoveSpeed,
		boat->Get_Action()->Is_Acting(), params.MovePathfind);
	const float distance = (pos - expected).Length();
	if (entered) initial_distance = distance;
	return boat->Get_Action()->Is_Acting() && !params.MovePathfind &&
		(params.MoveLocation - expected).Length() < 0.01f && params.MoveSpeed > 0 &&
		(!last || distance < initial_distance);
}

static bool M03_Boat_Arrived(unsigned route, unsigned frame)
{
	auto *obj = GameObjManager::Find_ScriptableGameObj(1100003);
	auto *boat = obj ? obj->As_SmartGameObj() : nullptr;
	if (!boat) return false;
	const auto &params = boat->Get_Action()->Get_Parameters();
	const Vector3 destination = route == 1 ? Vector3(212.88f,-182.87f,0) : Vector3(289.90f,85.70f,0);
	Vector3 pos;
	boat->Get_Position(&pos);
	const bool arrived = (params.MoveLocation - destination).Length() < 0.01f &&
		(pos - destination).Length() <= 3.0f;
	if (arrived || frame % 300U == 0)
		printf("a31.m03_arrival route=%u frame=%u pos=%g,%g,%g target=%g,%g arrived=%d\n",
			route, frame, pos.X, pos.Y, pos.Z, params.MoveLocation.X, params.MoveLocation.Y, arrived);
	return arrived;
}

// Only attached during synchronous damage dispatch. Never saved.
struct M03InletObserver final : GameObjObserverClass {
	GameObject *expected = nullptr;
	unsigned received = 0;
	const char *Get_Name() override { return "HostM03InletObserver"; }
	void Custom(GameObject *, int type, int param, GameObject *from) override {
		if (from == expected && type == 7000 && param == 7000) ++received;
	}
	void Damaged(GameObject *, GameObject *, float) override {}
	void Killed(GameObject *, GameObject *) override {}
	void Attach(GameObject *) override {}
	void Detach(GameObject *) override {}
	void Created(GameObject *) override {}
	void Destroyed(GameObject *) override {}
	void Sound_Heard(GameObject *, const CombatSound &) override {}
	void Enemy_Seen(GameObject *, GameObject *) override {}
	void Action_Complete(GameObject *, int, ActionCompleteReason) override {}
	void Timer_Expired(GameObject *, int) override {}
	void Animation_Complete(GameObject *, const char *) override {}
	void Poked(GameObject *, GameObject *) override {}
	void Entered(GameObject *, GameObject *) override {}
	void Exited(GameObject *, GameObject *) override {}
};

// Exercise one real target's kill dispatch on each side of a manual save.
static bool Probe_M03_Gunboat(unsigned cycle)
{
	auto *obj = GameObjManager::Find_ScriptableGameObj(1100003);
	auto *boat = obj ? obj->As_SmartGameObj() : nullptr;
	auto *star = CombatManager::Get_The_Star();
	if (!boat || !star || !boat->Get_Action()->Is_Acting()) return false;
	const auto &params = boat->Get_Action()->Get_Parameters();
	const Vector3 target = params.MoveLocation;
	const float speed = params.MoveSpeed;
	for (auto *node = GameObjManager::Get_Game_Obj_List()->Head(); node; node = node->Next()) {
		auto *scriptable = node->Data()->As_ScriptableGameObj();
		auto *unit = scriptable ? scriptable->As_DamageableGameObj() : nullptr;
		if (!unit || unit->Is_Delete_Pending() || unit->Get_Defense_Object()->Get_Health() <= 0) continue;
		const auto &scripts = unit->Get_Observers();
		for (int i = 0; i < scripts.Count(); ++i) {
			auto *observer = scripts[i];
			if (!observer || !observer->Get_Name() || strcmp(observer->Get_Name(), "RMV_Trigger_Killed")) continue;
			char args[256] = {};
			static_cast<ScriptClass *>(observer)->Get_Parameters_String(args, sizeof(args) - 1);
			if (strcmp(args, "1100003,7000,7000")) continue;
			const int id = unit->Get_ID();
			OffenseObjectClass damage(50000.0f, ArmorWarheadManager::Get_Warhead_Type("STEEL"), star);
			M03InletObserver probe;
			probe.expected = unit;
			boat->Add_Observer(&probe);
			unit->Apply_Damage(damage);
			boat->Remove_Observer(&probe);
			auto *remaining = GameObjManager::Find_ScriptableGameObj(id);
			const bool dead = !remaining || (remaining == unit && unit->Get_Defense_Object()->Get_Health() <= 0);
			const bool preserved = boat->Get_Action()->Is_Acting() &&
				params.MoveLocation == target && params.MoveSpeed == speed && target.Length() > 1;
			printf("a31.m03_gunboat cycle=%u unit=%d dead=%d events=%u before=%g,%g after=%g,%g preserved=%d\n",
				cycle, id, dead, probe.received, target.X, target.Y, params.MoveLocation.X, params.MoveLocation.Y, preserved);
			return dead && probe.received == 1 && preserved;
		}
	}
	return false;
}

#include "renegade_match_bots.h"

#include "god.h"
#include "cnetwork.h"
#include "playermanager.h"
#include "gameobjmanager.h"
#include "gamedata.h"
#include "spawn.h"
#include "soldier.h"
#include "humanphys.h"
#include "action.h"
#include "timemgr.h"
#include "playertype.h"

#include "basecontroller.h"
#include "building.h"
#include "vehiclefactorygameobj.h"
#include "vehicle.h"
#include "playerterminal.h"
#include "simplegameobj.h"
#include "purchasesettings.h"
#include "teampurchasesettings.h"
#include "definitionmgr.h"
#include "vendor.h"
#include "sctextobj.h"
#include "weaponbag.h"
#include "weaponmanager.h"
#include "weapons.h"
#include "combatphysobserver.h"
#include "physcoltest.h"
#include "wwphysids.h"
#include "pathfind.h"
#include "pathfindsector.h"
#include "doors.h"
#include "pscene.h"

namespace RenegadeMatchBots {
// Match-local state. Never retain a world pointer across a death or level load.
// Orders run only on the original listen server. Soldiers still choose their
// own reactions via SoldierObserver and use normal Pathfind and physics.
namespace {
using Kind = BuildingConstants::BuildingType;
namespace BC = BuildingConstants;
using Page = PurchaseSettingsDefClass;

enum Order { Advance = 23013, Shop, Collect, Protect, Maintain, Support, Assault };

// SoldierObserver uses 50 and 70 for sounds and 90 for a spotted enemy.
// Finish an urgent job through distant noise. Yield to direct contact.
int Priority(int order)
{
	return order == Shop || order == Collect || order == Maintain || order == Support || order == Protect ? 75 : 35;
}
enum class Role { Infantry, Engineer, Driver, Guard };

struct Goal {
	int id = 0;
	Kind kind = BC::TYPE_NONE;
	Vector3 center{0,0,0};
	float urgency = 0, loss = 0;
};

struct Status {
	int id = 0;
	float health = 0, alert = 0;
	bool Hit(int object, float amount, float now)
	{
		if (id != object) alert = 0;
		else if (amount < health) alert = now + 9.0f;
		id = object;
		health = amount;
		return now < alert;
	}
};

struct Team {
	Status assets[BC::TYPE_COUNT], harvester;
	Goal defend, other, target, repairs[BC::TYPE_COUNT];
	int focus = 0, alarm = 0, stalled = 0;
	float changeBy = 0, retryAt = 0;
	int damaged = 0;
	int joined = 0;
	float nextMessage = 0, nextVehicle = 0;
	float repeatAt[3][BC::TYPE_COUNT + 1] = {};
	bool listeners = false, lastAttack = false;
};

// Some purchase rooms have a path in but no return path in the map's
// sector graph. Record the last few steps on the way in. If the engine
// cannot route back to the delivery, walk those steps in reverse.
struct Trail {
	Vector3 points[8];
	Trail() { for (auto &p : points) p.Set(0,0,0); }
	int count = 0, idle = 0, retrace = 0;

	void Record(const Vector3 &pos)
	{
		if (count && (pos - points[count - 1]).Length2() < 6.25f) return;
		if (count == 8) {
			for (int i = 1; i < count; ++i) points[i - 1] = points[i];
			--count;
		}
		points[count++] = pos;
	}

	bool Leave(SoldierGameObj &soldier, const Vector3 &pos, bool stalled)
	{
		if (!count) return false;
		if (!retrace) {
			idle = stalled ? idle + 1 : 0;
			if (idle < 2) return false;
			retrace = 3;
			idle = 0;
		}
		while (count && ((pos - points[count - 1]).Length2() < 2.25f || idle >= 4)) {
			--count;
			idle = 0;
			if (!--retrace) return false;
		}
		if (!count) return false;
		++idle;
		ActionParamsStruct plan;
		plan.Set_Basic(-1L, Priority(Collect), Collect);
		plan.Set_Movement(points[count - 1], 1, 0.8f);
		plan.MovePathfind = false;
		soldier.Get_Action()->Goto(plan);
		return true;
	}
};

struct Member {
	int player = 0, body = 0, team = -1, number = 0;
	Role role = Role::Infantry;
	float shopUntil = 0, deliveryUntil = 0, nextShop = 0;
	float closest = 0, progressBy = 0; // squared distance to the current station
	float nextMove = 0, checkProgress = 0, detourUntil = 0;
	Vector3 previous{0,0,0}, factory{0,0,0};
	int purchase = 0, terminal = 0, skipTerminal = 0, tool = 0, attempts = 0;
	int job = 0, deferred = 0;
	float bestDamage = 0, progressUntil = 0, deferUntil = 0, lastService = 0;
	int order = 0, route = 0;
	Vector3 goal{0,0,0}, waypoint{0,0,0};
	bool equipped = false, available = false;
	int duty = 0, priorDuty = 0;
	float seen = -10, nextDuty = 0;
	Vector3 position{0,0,0};
	Trail trail;
};

Role Assignment(int number)
{
	switch (number % 7) {
	case 1: return Role::Engineer;
	case 2: return Role::Driver;
	case 3: return Role::Guard;
	default: return Role::Infantry;
	}
}

float Importance(Kind kind)
{
	switch (kind) {
	case BC::TYPE_BASE_DEFENSE: return 5;
	case BC::TYPE_POWER_PLANT: return 4;
	case BC::TYPE_REFINERY: return 3;
	case BC::TYPE_VEHICLE_FACTORY: return 2;
	default: return 1;
	}
}

bool Regular(int team) { return team == PLAYERTYPE_NOD || team == PLAYERTYPE_GDI; }

void Consider(Goal &choice, const Goal &goal, float score)
{
	if (score > choice.urgency) {
		choice = goal;
		choice.urgency = score;
	}
}

void Alarm(Team &team, const Goal &goal, float score)
{
	if (team.alarm == goal.id) score += 1;
	if (score > team.defend.urgency) {
		team.other = team.defend;
		Consider(team.defend, goal, score);
	} else Consider(team.other, goal, score);
}

void Announce(Team &team, int sender, Order order, const Goal &goal, float now)
{
	// A fresh emergency can interrupt an attack call after five seconds.
	// Keep the original slot for the next call to bound team chatter.
	const float early = team.lastAttack && order != Assault ? 10.0f : 0.0f;
	if (!team.listeners || (order == Assault && team.defend.id) || now + early < team.nextMessage ||
		goal.kind < BC::TYPE_NONE || goal.kind >= BC::TYPE_COUNT) return;
	float &repeat = team.repeatAt[order == Maintain ? 0 : order == Protect ? 1 : 2][goal.kind + 1];
	if (now < repeat) return;
	const wchar_t *where = nullptr;
	switch (goal.kind) {
	case BC::TYPE_SOLDIER_FACTORY: where = L"infantry factory"; break;
	case BC::TYPE_VEHICLE_FACTORY: where = L"vehicle factory"; break;
	case BC::TYPE_BASE_DEFENSE: where = L"base defense"; break;
	case BC::TYPE_POWER_PLANT: where = L"power plant"; break;
	case BC::TYPE_REFINERY: where = L"refinery"; break;
	case BC::TYPE_NONE: where = L"harvester"; break;
	default: return;
	}
	const wchar_t *what = order == Maintain ? L"Repairing our" :
		order == Protect ? L"Help defend our" : L"Attacking their";
	WideStringClass text;
	text.Format(L"[Bot] %ls %ls.", what, where);
	(new cScTextObj)->Init(text, TEXT_MESSAGE_TEAM, false, sender);
	repeat = now + 60;
	team.lastAttack = order == Assault;
	team.nextMessage = WWMath::Max(now, team.nextMessage) + 15;
}

bool Engaged(ActionClass *action, int order)
{
	if (!action || !action->Is_Acting()) return false;
	const auto &p = action->Get_Parameters();
	if (p.ActionID >= Advance && p.ActionID <= Assault && p.Priority == Priority(p.ActionID)) return false;
	return p.Priority > Priority(order);
}

void Cancel(SmartGameObj &actor, Order order)
{
	auto *action = actor.Get_Action();
	if (action && action->Is_Acting() && action->Get_Parameters().ActionID == order &&
		action->Get_Parameters().Priority == Priority(order)) action->Reset(Priority(order));
}

// Choose an outdoor navigation sector for the driver. A building's control
// terminal is a sensible infantry destination but may be behind a narrow door.
Vector3 Approach(const Vector3 &pos, Vector3 goal, int route)
{
	auto *path = PathfindClass::Get_Instance();
	if (!path || !path->Does_Pathfind_Data_Exist()) return goal;
	Vector3 approach = pos - goal;
	approach.Z = 0;
	const float dist = approach.Length();
	if (dist > 1) {
		approach /= dist;
		if (route % 3) approach.Rotate_Z(route % 3 == 1 ? 0.8f : -0.8f);
		goal += approach * (dist > 35 ? 22.0f : dist * 0.45f);
	}
	DynamicVectorClass<PathfindSectorClass *> nearby;
	path->Collect_Sectors(nearby, AABoxClass(goal, Vector3(18,18,6)));
	float best = 1e6f;
	Vector3 result = goal;
	for (int i = 0; i < nearby.Count(); ++i) {
		const auto &box = nearby[i]->Get_Bounding_Box();
		if (box.Extent.X < 2 || box.Extent.Y < 2) continue;
		const Vector3 ext = box.Extent - Vector3(1.8f,1.8f,0);
		Vector3 candidate = box.Center;
		candidate.X += WWMath::Clamp(goal.X - box.Center.X, -ext.X, ext.X);
		candidate.Y += WWMath::Clamp(goal.Y - box.Center.Y, -ext.Y, ext.Y);
		candidate.Z -= box.Extent.Z - 0.5f;
		float score = (candidate - goal).Length2();
		if (score >= best) continue;
		result = candidate;
		best = score;
	}
	return result;
}

// A short direct order still uses the original human physics. Only
// leave a bad start sector when the soldier's swept box can fit.
bool Rejoin(SmartGameObj &actor, const Vector3 &pos, const Vector3 &goal, Vector3 &to)
{
	auto *path = PathfindClass::Get_Instance();
	auto *soldier = actor.As_SoldierGameObj();
	auto *body = soldier ? soldier->Peek_Human_Phys() : nullptr;
	if (!body || !path || !path->Does_Pathfind_Data_Exist()) return false;
	auto walk = [&](Vector3 point) {
		Matrix3D tm = actor.Get_Transform();
		point.Z = pos.Z;
		tm.Set_Translation(point);
		if (!body->Can_Move_To(tm)) return false;
		to = point;
		return true;
	};
	if ((pos - goal).Length2() < 100 && WWMath::Fabs(pos.Z - goal.Z) < 1.5f && walk(goal)) return true;
	if (path->Find_Sector(pos, 2.0f)) return false;
	DynamicVectorClass<PathfindSectorClass *> sectors;
	path->Collect_Sectors(sectors, AABoxClass(pos, Vector3(6,6,2)));
	float best = 1e6f;
	bool found = false;
	for (int i = 0; i < sectors.Count(); ++i) {
		const auto &box = sectors[i]->Get_Bounding_Box();
		if (!sectors[i]->Is_Valid() || !sectors[i]->Get_Portal_Count() ||
			box.Extent.X < 0.5f || box.Extent.Y < 0.5f) continue;
		Vector3 point = box.Center;
		point.X += WWMath::Clamp(pos.X - point.X, 0.4f - box.Extent.X, box.Extent.X - 0.4f);
		point.Y += WWMath::Clamp(pos.Y - point.Y, 0.4f - box.Extent.Y, box.Extent.Y - 0.4f);
		point.Z -= box.Extent.Z - 0.25f;
		if (WWMath::Fabs(pos.Z - point.Z) > 1.5f) continue;
		float score = (point - pos).Length2() + (point - goal).Length() * 0.5f;
		if (score < best && walk(point)) { best = score; found = true; }
	}
	return found;
}

// Some retail airstrip offices have a working door but no return edge
// in the path graph. After a refused route, approach the door from the
// near side and let normal triggers, keys and collision govern passage.
// Only detour for a delivery or a long trip. Inside a room, the short
// route recovery below can steer directly to the terminal.
bool DoorStep(const Vector3 &pos, const Vector3 &goal, Vector3 &point)
{
	auto *scene = PhysicsSceneClass::Get_Instance();
	if (!scene) return false;
	NonRefPhysListClass objects;
	scene->Collect_Objects(AABoxClass(pos, Vector3(12,12,2)), true, false, &objects);
	NonRefPhysListIterator it(&objects);
	float best = 12 * 12;
	bool found = false;
	for (it.First(); !it.Is_Done(); it.Next()) {
		auto *door = it.Peek_Obj()->As_DoorPhysClass();
		if (!door) continue;
		const auto *def = door->Get_DoorPhysDef();
		const auto &tm = door->Get_Transform();
		OBBoxClass first, second;
		OBBoxClass::Transform(tm, def->Get_Trigger_Zone1(), &first);
		OBBoxClass::Transform(tm, def->Get_Trigger_Zone2(), &second);
		const Vector3 center = (first.Center + second.Center) * 0.5f;
		const float score = (pos - center).Length2();
		Vector3 span = second.Center - first.Center;
		if (score >= best || WWMath::Fabs(pos.Z - center.Z) > 1.45f ||
			span.Length2() < 1 || span.Length2() > 49) continue;
		const float side = Vector3::Dot_Product(pos - center, span);
		if (side * Vector3::Dot_Product(goal - center, span) >= 0) continue;
		const Vector3 &near = side < 0 ? first.Center : second.Center;
		const Vector3 &far = side < 0 ? second.Center : first.Center;
		point = (near - pos).Length2() > 4.0f && score > 9 ? near : far;
		best = score;
		found = true;
	}
	return found;
}

void Move(SmartGameObj &actor, Member &m, Order order, const Vector3 &to, float near, float now)
{
	auto *action = actor.Get_Action();
	if (!action || Engaged(action, order) || now < m.nextMove) return;
	const auto &current = action->Get_Parameters();
	Vector3 pos;
	actor.Get_Position(&pos);
	const bool car = actor.As_VehicleGameObj() != nullptr;
	const bool same = m.order == order && (m.goal - to).Length2() < (car ? 64 : 4);
	if (!same) {
		m.goal = to;
		m.order = order;
		m.route = 0;
		m.detourUntil = 0;
		m.waypoint = car ? Approach(pos, to, 0) : to;
	}
	if (current.ActionID >= Advance && current.ActionID <= Assault &&
		current.ActionID != order && current.Priority == Priority(current.ActionID))
		action->Reset(current.Priority);

	if (car) near = 5;
	if ((pos - (car ? m.waypoint : to)).Length2() < near * near) {
		Cancel(actor, order);
		m.nextMove = now + 0.8f;
		return;
	}
	const bool active = action->Is_Acting() && current.ActionID == order;
	const bool progress = (pos - m.previous).Length2() >= 1.0f;
	if (same && active && (!m.detourUntil || now < m.detourUntil)) {
		if (now < m.checkProgress) return;
		if (progress) {
			m.checkProgress = now + 3;
			m.previous = pos;
			if (m.route) --m.route;
			return;
		}
	}

	bool direct = false;
	if (same) {
		const bool failed = !progress && current.ActionID == order;
		m.waypoint = to;
		m.detourUntil = 0;
		if (failed) ++m.route;
		if (car) {
			m.waypoint = Approach(pos, to, m.route);
		} else if (failed && !active && (order == Collect || (pos - to).Length2() > 25 * 25) &&
			DoorStep(pos, to, m.waypoint)) {
			m.detourUntil = now + 2;
			near = 0.65f;
			direct = true;
		} else if (order != Collect && failed && !active && Rejoin(actor, pos, to, m.waypoint)) {
			m.detourUntil = now + 2.0f;
			near = 0.6f;
			direct = true;
		} else if (failed && !active && (pos - to).Length2() > 144) {
			// The room can be disconnected from the outdoor navigation
			// sectors. Try an exterior approach before solving to it again.
			m.waypoint = Approach(pos, to, m.route);
			m.detourUntil = now + 6;
			near = 2;
		} else if (failed) {
			// Step aside briefly when blocked by another player's body.
			Vector3 step = to - pos;
			step.Z = 0;
			if (step.Length2() > 0.01f) {
				step.Normalize();
				step.Rotate_Z((m.route + m.number) % 2 ? 2.1f : -2.1f);
				m.waypoint = pos + step * 3;
				m.detourUntil = now + 1;
				near = 0.6f;
				direct = true;
			}
		}
	}
	m.previous = pos;
	m.checkProgress = now + 3;
	m.nextMove = now + (m.route >= 3 ? 2.8f : car ? 1.5f : 0.75f);
	ActionParamsStruct plan;
	plan.Set_Basic(-1L, Priority(order), order);
	plan.Set_Movement(m.waypoint, 1, near);
	if (direct || (!car && (order == Shop || order == Collect) && (pos - to).Length2() < 16))
		plan.MovePathfind = false;
	action->Goto(plan);
}

// A building's static geometry is not a PhysicalGameObj. Check the first
// collision before using a location order. The engine still decides whether
// anything hits and applies damage, repair, scoring and replication.
bool Visible(SmartGameObj &actor, int id, const Vector3 &to, Vector3 &point)
{
	auto *phys = actor.Peek_Physical_Object();
	if (!phys || !COMBAT_SCENE) return false;
	const Vector3 start = actor.Get_Muzzle().Get_Translation();
	LineSegClass ray(start, to);
	CastResultStruct hit;
	PhysRayCollisionTestClass test(ray, &hit, BULLET_COLLISION_GROUP, COLLISION_TYPE_PROJECTILE);
	phys->Inc_Ignore_Counter();
	COMBAT_SCENE->Cast_Ray(test);
	phys->Dec_Ignore_Counter();
	if (!test.CollidedPhysObj || !test.CollidedPhysObj->Get_Observer()) return false;
	auto *observer = static_cast<CombatPhysObserverClass *>(test.CollidedPhysObj->Get_Observer());
	auto *building = observer->As_BuildingGameObj();
	if (!building || building->Get_ID() != id) return false;
	ray.Compute_Point(hit.Fraction, &point);
	return true;
}

bool Repairs(SoldierGameObj &soldier, WeaponClass *item, DefenseObjectClass &defense)
{
	if (!item || !item->Get_Definition()) return false;
	auto *ammo = WeaponManager::Find_Ammo_Definition(item->Get_Definition()->PrimaryAmmoDefID);
	return ammo && defense.Is_Repair(OffenseObjectClass(ammo->Damage, ammo->Warhead, &soldier));
}

int RepairSlot(SoldierGameObj &soldier, DefenseObjectClass &defense)
{
	auto *bag = soldier.Get_Weapon_Bag();
	if (!bag) return 0;
	for (int i = 1; i < bag->Get_Count(); ++i)
		if (Repairs(soldier, bag->Peek_Weapon(i), defense)) return i;
	return 0;
}

// The original observer may holster the current item or remember the tool
// as the last selection. Put it away before resuming a combat order.
void Equip(Member &m, SoldierGameObj &soldier, DefenseObjectClass *objective = nullptr)
{
	auto *bag = soldier.Get_Weapon_Bag();
	if (!bag) return;
	auto *current = soldier.Get_Weapon();
	if (!objective) {
		if (!m.tool || (bag->Get_Index() && bag->Get_Index() != m.tool)) return;
	} else if (current && current->Get_Total_Rounds() &&
		!Repairs(soldier, current, *objective)) return;
	float best = -1;
	int slot = 0;
	for (int i = 1; i < bag->Get_Count(); ++i) {
		auto *item = bag->Peek_Weapon(i);
		if (i == m.tool || !item || !item->Get_Definition() ||
			item->Get_Style() == WEAPON_HOLD_STYLE_C4 || item->Get_Style() == WEAPON_HOLD_STYLE_BEACON ||
			!item->Get_Total_Rounds() || item->Get_Rating() <= best ||
			(objective && Repairs(soldier, item, *objective))) continue;
		best = item->Get_Rating();
		slot = i;
	}
	if (slot != bag->Get_Index()) bag->Select_Index(slot);
}

bool Work(SmartGameObj &actor, Member &m, const Goal &goal, bool repairing, float now)
{
	BuildingGameObj *building = nullptr;
	for (auto *n = GameObjManager::Get_Building_Game_Obj_List()->Head(); n; n = n->Next()) {
		if (n->Data()->Get_ID() == goal.id) { building = n->Data(); break; }
	}
	if (!building || building->Is_Destroyed() || building->Is_Delete_Pending() ||
		(building->Get_Player_Type() == m.team) != repairing) return false;
	auto *soldier = actor.As_SoldierGameObj();
	Vector3 destination = goal.center;
	if (repairing) {
		auto *condition = building->Get_Defense_Object();
		if (!soldier || !BuildingGameObj::Get_Can_Repair_Buildings() ||
			condition->Get_Health() >= condition->Get_Health_Max()) return false;
		const int index = RepairSlot(*soldier, *condition);
		if (!index) return false;
		auto *bag = soldier->Get_Weapon_Bag();
		m.tool = index;
		if (bag->Get_Index() != index) bag->Select_Index(index);
	} else if (soldier) {
		// The observer can holster when idle. Resume only this bot's
		// own objective, using a usable item from its current loadout.
		Equip(m, *soldier, building->Get_Defense_Object());
	}
	const Order order = repairing ? Maintain : Assault;
	auto *item = actor.Get_Weapon();
	Vector3 pos, contact;
	actor.Get_Position(&pos);
	const float range = item ? item->Get_Range() : 0;
	if (range > 0 && (pos - destination).Length2() < (range + 20) * (range + 20) &&
		Visible(actor, goal.id, destination, contact) && (pos - contact).Length2() < range * range) {
		auto *action = actor.Get_Action();
		if (action->Is_Acting() && action->Get_Parameters().ActionID == order &&
			(action->Get_Parameters().AttackLocation - contact).Length2() < 4) return true;
		ActionParamsStruct plan;
		plan.Set_Basic(-1L, Priority(order), order);
		plan.Set_Attack(contact, range, 0, true);
		// AttackCheckBlocked only recognizes enemy physical actors. The
		// first-hit check above also covers friendly building aggregates.
		plan.AttackCheckBlocked = false;
		action->Attack(plan);
	} else {
		Cancel(actor, order);
		Move(actor, m, repairing ? Support : Advance, destination,
			repairing ? 2.5f : (soldier ? 7.0f : 19.0f), now);
	}
	return true;
}

struct Station {
	int id, team;
	Vector3 pos, approach;

	// Terminal zones can sit in a wall or just outside the navigation
	// mesh. Cache a reachable point within the retail interaction radius.
	// Arrival is always checked against the live zone, never this point.
	bool Locate()
	{
		approach = pos;
		auto *path = PathfindClass::Get_Instance();
		if (!path || !path->Does_Pathfind_Data_Exist()) return true;
		auto *sector = path->Find_Sector(pos);
		if (sector && sector->Is_Valid() && sector->Get_Portal_Count()) return true;
		DynamicVectorClass<PathfindSectorClass *> nearby;
		path->Collect_Sectors(nearby, AABoxClass(pos, Vector3(2,2,2)));
		float best = 1e6f;
		bool found = false;
		for (int i = 0; i < nearby.Count(); ++i) {
			auto *s = nearby[i];
			if (!s->Is_Valid() || !s->Get_Portal_Count() || s->As_PathfindWaypathSectorClass()) continue;
			const auto &box = s->Get_Bounding_Box();
			const Vector3 ext = box.Extent - Vector3(0.2f,0.2f,0);
			// Match PathfindClass::Find_Sector's minimum width.
			if (box.Extent.X <= 0.325f || box.Extent.Y <= 0.325f) continue;
			Vector3 point = box.Center;
			point.X += WWMath::Clamp(pos.X - point.X, -ext.X, ext.X);
			point.Y += WWMath::Clamp(pos.Y - point.Y, -ext.Y, ext.Y);
			point.Z -= box.Extent.Z - 0.35f;
			const float separation = (point - pos).Length2();
			if (separation > 1.7f * 1.7f) continue;
			// Avoid queuing at a busy intersection for a marginally shorter walk.
			const float distance = separation + 0.12f * s->Get_Portal_Count();
			if (distance < best) {
				approach = point;
				best = distance;
				found = true;
			}
		}
		return found;
	}
};

struct Offer {
	VendorClass::PURCHASE_TYPE type = VendorClass::TYPE_CHARACTER;
	int index = -1;
};

int WornCost(SoldierGameObj &soldier, Page *page)
{
	if (page) {
		const unsigned body = soldier.Get_Definition().Get_ID();
		for (int i = 0; i < 10; ++i)
			if (unsigned(page->Get_Definition(i)) == body) return page->Get_Cost(i);
	}
	return 0;
}

// A quote never spends credits. Recheck the catalog, owner and price on
// arrival, then let the normal server vendor perform the entire transaction.
Offer Quote(SoldierGameObj &soldier, const Member &m, const Team &team, float now)
{
	auto *base = BaseControllerClass::Find_Base(m.team);
	auto *wallet = soldier.Get_Player_Data();
	if (!base || !wallet) return {};
	const auto side = m.team == PLAYERTYPE_NOD ? Page::TEAM_NOD : Page::TEAM_GDI;
	const int budget = int(wallet->Get_Money()) / (base->Is_Base_Powered() ? 1 : 2);
	const bool driver = m.role == Role::Driver && base->Can_Generate_Vehicles();
	if (driver) {
		auto *building = base->Find_Building(BC::TYPE_VEHICLE_FACTORY);
		auto *factory = building && !building->Is_Destroyed() ? building->As_VehicleFactoryGameObj() : nullptr;
		auto *vehicles = Page::Find_Definition(Page::TYPE_VEHICLES, side);
		if (vehicles && factory) {
			// Reserve one vehicle slot for a human and keep saving when a
			// teammate already ordered. Aircraft need another driver.
			if (now < team.nextVehicle ||
				factory->Get_Team_Vehicle_Count() + 1 >= factory->Get_Max_Vehicles_Per_Team()) return {};
			for (int i = 5; i >= 0; --i) {
				if (!vehicles->Is_Available(i) || !vehicles->Get_Definition(i) ||
					vehicles->Get_Cost(i) < 0 || vehicles->Get_Cost(i) > budget) continue;
				auto *def = DefinitionMgrClass::Find_Definition(vehicles->Get_Definition(i));
				if (!def || def->Get_Class_ID() != CLASSID_GAME_OBJECT_DEF_VEHICLE) continue;
				const auto type = static_cast<VehicleGameObjDef *>(def)->Get_Vehicle_Type();
				if (type != VEHICLE_TYPE_FLYING && type != VEHICLE_TYPE_TURRET)
					return {VendorClass::TYPE_VEHICLE, i};
			}
			auto *refinery = base->Find_Building(BC::TYPE_REFINERY);
			if (refinery && !refinery->Is_Destroyed()) return {};
		}
	}

	const unsigned body = soldier.Get_Definition().Get_ID();
	auto *classes = Page::Find_Definition(Page::TYPE_CLASSES, side);
	const bool engineer = m.role == Role::Engineer;
	const int lane = m.number % 3;
	const int worn = WornCost(soldier, classes);
	if (classes) {
		if (base->Can_Generate_Soldiers()) {
			for (int i = engineer ? 9 : lane + 6; i >= 0; i -= 3) {
				if (classes->Is_Available(i) && classes->Get_Definition(i) &&
					classes->Get_Cost(i) > worn && classes->Get_Cost(i) <= budget)
					return {VendorClass::TYPE_CHARACTER, i};
				if (engineer) break;
			}
		}
	}
	if (worn > 0) return {};
	const int recruit = engineer ? 3 : lane;
	auto *free = TeamPurchaseSettingsDefClass::Get_Definition(static_cast<TeamPurchaseSettingsDefClass::TEAM>(side));
	if (free && free->Is_Available(recruit) && free->Get_Enlisted_Definition(recruit) &&
		unsigned(free->Get_Enlisted_Definition(recruit)) != body)
		return {VendorClass::TYPE_ENLISTED_CHARACTER, recruit};
	return {};
}

void EndVisit(SoldierGameObj &soldier, Member &m, float now, bool failed)
{
	Cancel(soldier, Shop);
	m.equipped = true;
	m.terminal = 0;
	if (failed && m.attempts < 3) ++m.attempts;
	if (!failed) m.attempts = m.skipTerminal = 0;
	m.nextShop = now + float(5 << m.attempts);
}

bool CollectVehicle(SoldierGameObj &soldier, Member &m, float now)
{
	if (!m.deliveryUntil) return false;
	// Observe the factory's lock owner, never commandeer a human's vehicle.
	VehicleGameObj *vehicle = nullptr;
	for (auto *n = GameObjManager::Get_Smart_Game_Obj_List()->Head(); n; n = n->Next()) {
		auto *v = n->Data()->As_VehicleGameObj();
		if (v && !v->Is_Delete_Pending() && (v->Get_Lock_Owner() == &soldier ||
			(m.purchase && v->Get_ID() == m.purchase))) {
			vehicle = v;
			break;
		}
	}
	if (vehicle) {
		const bool mine = vehicle->Get_Lock_Owner() == &soldier;
		if (vehicle->Get_Driver() || (!mine && (vehicle->Is_Locked() || now >= m.deliveryUntil))) {
			m.deliveryUntil = 0;
			m.purchase = 0;
			Cancel(soldier, Collect);
			return false;
		}
		m.purchase = vehicle->Get_ID();
		if (mine && m.deliveryUntil < now + 2) m.deliveryUntil = now + 2;
		Vector3 point;
		bool entered;
		Vector3 delivered;
		vehicle->Get_Position(&delivered);
		if (delivered.Z < m.factory.Z + 5 && vehicle->Approach_Entry(soldier, point, entered)) {
			if (entered) {
				Cancel(soldier, Collect);
				return true;
			}
			Vector3 pos;
			soldier.Get_Position(&pos);
			auto *a = soldier.Get_Action();
			const bool stalled = m.order == Collect && (!a->Is_Acting() ||
				a->Get_Parameters().ActionID != Collect) && (pos - m.previous).Length2() < 1;
			if ((pos - point).Length2() <= 36 || !m.trail.Leave(soldier, pos, stalled))
				Move(soldier, m, Collect, point, 0.4f, now);
			return true;
		}
	} else if (m.purchase || now >= m.deliveryUntil) {
		Cancel(soldier, Collect);
		m.purchase = 0;
		m.deliveryUntil = 0;
		return false;
	}
	Move(soldier, m, Collect, m.factory, 7.0f, now);
	return true;
}
} // namespace

class Director {
public:
	explicit Director(int count) : rosterSize(count) {}
	void Review(SoldierGameObj &soldier, float now);

private:
	static constexpr int StationLimit = 64;
	Station stations[StationLimit];
	Member members[MaxExtra];
	Team teams[2];
	int numStations = 0;
	const int rosterSize;
	bool initialized = false;
	float nextSurvey = 0;

	Member *Assign(SoldierGameObj &soldier, float now);
	void Survey(float now);
	void Dispatch(int side, float now);
	void Volunteer(SoldierGameObj &soldier, Member &m, float now);
	bool Visit(SoldierGameObj &soldier, Member &m, const Vector3 &pos, float now);
	const Goal *Repair(Member &m, float now);
};

Member *Director::Assign(SoldierGameObj &soldier, float now)
{
	const int id = soldier.Get_Control_Owner(), team = soldier.Get_Player_Type();
	if (!Regular(team) || id >= -1) return nullptr;
	for (Member &m : members) {
		if (m.player && m.player != id) continue;
		if (m.body != soldier.Get_ID() || m.team != team) {
			const int number = m.team == team ? m.number : teams[team].joined++;
			m = Member{};
			m.number = number;
			m.role = Assignment(number);
			m.nextDuty = now + (rosterSize > 4 ? 4 : 0);
			m.player = id;
			m.body = soldier.Get_ID();
			m.team = team;
			m.shopUntil = now + (m.role == Role::Driver ? 32 : m.role == Role::Engineer ? 27 : 11);
			if (m.role == Role::Driver && Quote(soldier, m, teams[team], now).index < 0) m.equipped = true;
			soldier.Get_Position(&m.previous);
		}
		return &m;
	}
	return nullptr;
}

void Director::Survey(float now)
{
	nextSurvey = now + 0.65f;
	if (!initialized) {
		// PCT zones are fixed map fixtures. Cache their coordinates, then
		// revalidate the object once the soldier reaches interaction distance.
		for (auto *n = GameObjManager::Get_Game_Obj_List()->Head(); n && numStations < StationLimit; n = n->Next()) {
			auto *physical = n->Data()->As_PhysicalGameObj();
			auto *zone = physical ? physical->As_SimpleGameObj() : nullptr;
			if (!zone || zone->Is_Delete_Pending()) continue;
			auto type = zone->Get_Definition().Get_Player_Terminal_Type();
			if (type != PlayerTerminalClass::TYPE_NOD && type != PlayerTerminalClass::TYPE_GDI) continue;
			Station &s = stations[numStations];
			s.id = zone->Get_ID();
			s.team = type == PlayerTerminalClass::TYPE_NOD ? PLAYERTYPE_NOD : PLAYERTYPE_GDI;
			zone->Get_Position(&s.pos);
			if (s.Locate()) ++numStations;
		}
		initialized = true;
	}
	for (Team &t : teams) {
		t.damaged = 0;
		t.alarm = t.defend.id;
		t.defend = t.other = t.target = Goal{};
		if (t.focus && now >= t.changeBy) {
			// A protracted stalemate earns another objective a turn.
			t.stalled = t.focus;
			t.retryAt = now + 45;
			t.changeBy = now + 75;
		}
		t.listeners = false;
	}
	for (auto *n = cPlayerManager::Get_Player_Object_List()->Head(); n; n = n->Next()) {
		auto *p = n->Data();
		if (p->Is_Human() && p->Get_Is_Active().Is_True() && p->Get_Is_In_Game().Is_True() &&
			Regular(p->Get_Player_Type())) teams[p->Get_Player_Type()].listeners = true;
	}
	// Public building state and friendly distress only. Enemy actors must
	// still be spotted by the original observer.
	for (auto *n = GameObjManager::Get_Building_Game_Obj_List()->Head(); n; n = n->Next()) {
		auto *b = n->Data();
		const int team = b->Get_Player_Type();
		const Kind kind = b->Get_Definition().Get_Type();
		if (!Regular(team) || b->Is_Delete_Pending() || b->Is_Destroyed() ||
			kind < 0 || kind >= BC::TYPE_COUNT) continue;
		auto *defense = b->Get_Defense_Object();
		const float hp = defense->Get_Health(), full = defense->Get_Health_Max();
		if (hp <= 0 || full <= 0) continue;
		Goal goal;
		goal.kind = kind;
		goal.id = b->Get_ID();
		b->Get_Position(&goal.center);
		b->Get_Control_Terminal_Position(goal.center);
		goal.loss = 1 - hp / full;
		const float value = Importance(kind) + 6 * goal.loss;
		Team &home = teams[team];
		if (home.assets[kind].Hit(goal.id, hp, now)) Alarm(home, goal, value);
		if (hp < full && home.damaged < BC::TYPE_COUNT) {
			Goal &job = home.repairs[home.damaged++];
			job = goal;
			job.urgency = 1 - hp / full;
		}
		// Enemy priorities use known buildings, not live enemy health.
		Team &away = teams[1-team];
		const bool stalled = away.stalled == goal.id && now < away.retryAt;
		Consider(away.target, goal, stalled ? 0.5f :
			Importance(kind) + (away.focus == goal.id ? 0.75f : 0.0f));
	}
	for (int i = 0; i < 2; ++i) {
		if (teams[i].focus != teams[i].target.id) {
			teams[i].focus = teams[i].target.id;
			teams[i].changeBy = now + 75;
		}
		auto *base = BaseControllerClass::Find_Base(i);
		auto *truck = base ? base->Get_Harvester_Vehicle() : nullptr;
		if (!truck || truck->Is_Delete_Pending()) continue;
		auto *d = truck->Get_Defense_Object();
		if (d->Get_Health() > 0 && teams[i].harvester.Hit(truck->Get_ID(), d->Get_Health() + d->Get_Shield_Strength(), now)) {
			Goal goal;
			goal.id = truck->Get_ID();
			truck->Get_Position(&goal.center);
			const float full = d->Get_Health_Max() + d->Get_Shield_Strength_Max();
			if (full > 0) goal.loss = 1 - (d->Get_Health() + d->Get_Shield_Strength()) / full;
			Alarm(teams[i], goal, 4 + 6 * goal.loss);
		}
	}
	Dispatch(0, now);
	Dispatch(1, now);
}

// Reconsider distress calls at survey time, using positions recorded by
// normal reviews. Leave the rest of the team on its objective. This has
// fixed storage and never scans the world once per player.
void Director::Dispatch(int side, float now)
{
	Team &team = teams[side];
	int size = 0;
	for (Member &m : members) {
		if (m.team != side) continue;
		m.priorDuty = m.duty;
		m.duty = 0;
		if (now - m.seen < 3) ++size;
	}
	if (!size || !team.defend.id) return;
	int remaining = (size + 1) / 2;
	for (const Goal *alarm : {&team.defend, &team.other}) {
		if (!alarm->id || !remaining) break;
		int needed = (size + 3) / 4;
		if (alarm->loss >= 0.5f) needed *= 2;
		while (needed-- && remaining) {
			float best = 1e10f;
			Member *nearest = nullptr;
			for (Member &m : members) {
				if (m.team != side || m.duty || !m.available || now - m.seen >= 3 ||
					(m.role == Role::Engineer && team.damaged)) continue;
				float score = (m.position - alarm->center).Length2();
				// Do not cross the map for a scratch while at their base.
				if (alarm->loss < 0.5f && team.target.id && score > 45 * 45 &&
					(m.position - team.target.center).Length2() < score) continue;
				if (m.priorDuty == alarm->id) score *= 0.6f;
				if (m.role == Role::Guard) score *= 0.75f;
				if (score < best) { best = score; nearest = &m; }
			}
			if (!nearest) break;
			nearest->duty = alarm->id;
			--remaining;
		}
	}
}

bool Director::Visit(SoldierGameObj &soldier, Member &m, const Vector3 &pos, float now)
{
	Team &team = teams[m.team];
	if (m.equipped) {
		if (now < m.nextShop) return false;
		m.nextShop = now + 5;
		auto *action = soldier.Get_Action();
		const bool needsTool = m.role == Role::Engineer && team.damaged && !m.tool;
		if (!needsTool && ((team.defend.id && m.role != Role::Driver) ||
			(m.role == Role::Engineer && team.damaged) ||
			(action->Is_Acting() && action->Get_Parameters().ActionID == Assault))) return false;
		if (Quote(soldier, m, team, now).index < 0) return false;
		m.equipped = false;
		m.shopUntil = now + (m.role == Role::Driver ? 45 : 14);
		m.trail = Trail{};
	} else if (now >= m.shopUntil) {
		m.skipTerminal = m.route > 1 ? m.terminal : 0;
		EndVisit(soldier, m, now, true);
		return false;
	}
	const Station *near = nullptr;
	auto *base = BaseControllerClass::Find_Base(m.team);
	const bool posted = m.role == Role::Driver || m.role == Role::Engineer;
	auto *b = base && posted ? base->Find_Building(BC::TYPE_VEHICLE_FACTORY) : nullptr;
	auto *factory = b && !b->Is_Destroyed() ? b->As_VehicleFactoryGameObj() : nullptr;
	Vector3 origin = pos;
	if (factory) factory->Get_Control_Terminal_Position(origin);
	// Use a nearby terminal first. Otherwise equip the engineer on
	// the way to the post instead of crowding the spawn room.
	if (factory && !m.terminal) {
		for (int i = 0; i < numStations; ++i) {
			if (stations[i].team == m.team && (stations[i].pos - pos).Length2() <= 144) {
				origin = pos;
				break;
			}
		}
	}
	// Return visits stay local to the current objective. Drivers can
	// traverse their base to collect a newly affordable vehicle.
	float best = m.nextShop && !posted ? 24 * 24 : 42 * 42;
	for (int i = 0; i < numStations; ++i) {
		const Station &s = stations[i];
		if (s.team != m.team || s.id == m.skipTerminal) continue;
		if (s.id == m.terminal) { near = &s; break; }
		const Vector3 offset = s.pos - origin;
		const float d = offset.Length2() + 5 * offset.Z * offset.Z;
		if (d < best) { near = &s; best = d; }
	}
	if (m.role == Role::Driver) m.trail.Record(pos);
	if (near && (near->pos - pos).Length2() > 4) {
		// A terminal on another floor can be close horizontally but unreachable.
		const float distance = (near->pos - pos).Length2();
		if (near->id != m.terminal || distance + 1 < m.closest) {
			m.closest = distance;
			m.progressBy = now + 6;
		} else if (((m.role == Role::Engineer && WWMath::Fabs(near->pos.Z - pos.Z) > 2.0f) ||
			m.role == Role::Driver) && distance < 100 && now >= m.progressBy) {
			Cancel(soldier, Shop);
			m.skipTerminal = near->id;
			m.terminal = 0;
			return true;
		}
		m.terminal = near->id;
		Move(soldier, m, Shop, near->approach, 0.65f, now);
		if (m.order == Shop && m.route >= 4) {
			m.terminal = 0;
			m.skipTerminal = near->id;
		}
		return true;
	}
	Cancel(soldier, Shop);
	if (!near) {
		// A one-terminal base must remain usable after a failed visit.
		m.skipTerminal = 0;
		EndVisit(soldier, m, now, true);
		return false;
	}
	auto *obj = GameObjManager::Find_PhysicalGameObj(near->id);
	auto *zone = obj ? obj->As_SimpleGameObj() : nullptr;
	const auto type = m.team == PLAYERTYPE_NOD ? PlayerTerminalClass::TYPE_NOD : PlayerTerminalClass::TYPE_GDI;
	Vector3 actual;
	if (!zone || zone->Is_Delete_Pending() || zone->Get_Definition().Get_Player_Terminal_Type() != type) {
		EndVisit(soldier, m, now, true);
		return false;
	}
	zone->Get_Position(&actual);
	const auto offer = Quote(soldier, m, team, now);
	if (offer.index < 0 || (actual - pos).Length2() > 4) {
		EndVisit(soldier, m, now, false);
		return false;
	}
	// A newly started map may still be producing the first harvester.
	if (offer.type == VendorClass::TYPE_VEHICLE && (!factory || !factory->Is_Available())) return true;
	const bool bought = VendorClass::Purchase_Item(&soldier, offer.type, offer.index, -1, false) ==
		VendorClass::PERR_SUCCESS;
	EndVisit(soldier, m, now, !bought);
	if (!bought) return false;
	if (offer.type == VendorClass::TYPE_VEHICLE) {
		m.factory = factory->Get_Creation_TM().Get_Translation();
		factory->Get_Control_Terminal_Position(m.factory);
		m.purchase = 0;
		m.deliveryUntil = now + 42;
		team.nextVehicle = now + 35;
	} else {
		m.tool = 0;
	}
	return true;
}

const Goal *Director::Repair(Member &m, float now)
{
	const auto &team = teams[m.team];
	const Goal *choice = nullptr;
	float best = 0;
	for (int i = 0; i < team.damaged; ++i) {
		const Goal &job = team.repairs[i];
		if (job.id == m.job) {
			if (job.urgency < m.bestDamage) {
				m.bestDamage = job.urgency;
				m.progressUntil = now + 8;
			} else if (now >= m.progressUntil) {
				m.deferred = job.id;
				m.deferUntil = now + 14;
			}
		}
		if (job.id == m.deferred && now < m.deferUntil && team.damaged > 1) continue;
		// Finish a productive repair instead of leaving to chase a scratch.
		// Send a second engineer to another job unless this one is critical.
		float score = (4 + Importance(job.kind)) * job.urgency;
		if (job.id == m.job && now < m.progressUntil) score += 1.5f;
		else for (const Member &other : members) {
			if (&other != &m && other.team == m.team && other.job == job.id && now - other.lastService < 2) {
				score *= 0.45f;
				break;
			}
		}
		if (score > best) { choice = &job; best = score; }
	}
	if (choice && choice->id != m.job) {
		m.job = choice->id;
		m.bestDamage = choice->urgency;
		m.progressUntil = now + 22;
	}
	m.lastService = now;
	return choice;
}

// The first player in a small squad fills a vacancy through a normal
// purchase visit. A volunteer keeps a paid class and never displaces a
// dedicated driver or engineer. Give up an unproductive job on timeout.
void Director::Volunteer(SoldierGameObj &soldier, Member &m, float now)
{
	if (m.number || m.deliveryUntil || now < m.nextDuty || Engaged(soldier.Get_Action(), Protect)) return;
	Team &team = teams[m.team];
	if (m.role != Role::Infantry) {
		if (m.role == Role::Engineer && team.damaged && m.job && now < m.progressUntil) return;
		Cancel(soldier, Shop);
		Cancel(soldier, Support);
		Cancel(soldier, Maintain);
		Equip(m, soldier);
		m.role = Role::Infantry;
		m.job = 0;
		m.terminal = m.skipTerminal = 0;
		m.equipped = true;
		m.nextDuty = now + 30;
		return;
	}
	m.nextDuty = now + 5;
	bool engineer = false, driver = false;
	for (Member &other : members) {
		if (&other == &m || other.team != m.team || now - other.seen > 12) continue;
		if (other.role == Role::Engineer) engineer = true;
		if (other.role == Role::Driver) driver = true;
	}
	if (!engineer) {
		for (int i = 0; i < team.damaged; ++i) {
			auto &asset = team.repairs[i];
			if (asset.urgency < 0.25f || (m.position - asset.center).Length2() > 65 * 65) continue;
			const auto side = m.team == PLAYERTYPE_NOD ? Page::TEAM_NOD : Page::TEAM_GDI;
			if (!WornCost(soldier, Page::Find_Definition(Page::TYPE_CLASSES, side))) m.role = Role::Engineer;
			break;
		}
	}
	if (m.role == Role::Infantry && !driver && !team.defend.id) {
		m.role = Role::Driver;
		const auto offer = Quote(soldier, m, team, now);
		if (offer.index < 0 || offer.type != VendorClass::TYPE_VEHICLE) m.role = Role::Infantry;
	}
	if (m.role == Role::Infantry) return;
	m.nextDuty = now + 42;
	m.equipped = false;
	m.terminal = m.skipTerminal = 0;
	m.nextShop = 0;
	m.shopUntil = now + 30;
	m.trail = Trail{};
}

void Director::Review(SoldierGameObj &soldier, float now)
{
	if (soldier.Is_Delete_Pending() || !soldier.Get_Action() || soldier.In_Transition() ||
		soldier.Get_Defense_Object()->Get_Health() <= 0) return;
	if (now >= nextSurvey) Survey(now);
	Member *member = Assign(soldier, now);
	if (!member) return;
	Member &m = *member;
	Team &team = teams[m.team];
	VehicleGameObj *car = soldier.Get_Vehicle();
	if (car && (car->Get_Driver() != &soldier || car->Is_Delete_Pending() ||
		car->Get_ID() != m.purchase)) return;
	SmartGameObj &actor = car ? static_cast<SmartGameObj &>(*car) : soldier;
	actor.Get_Position(&m.position);
	if (!car && Session::Active()->Small_Roster()) Volunteer(soldier, m, now);
	const bool repairing = !car && m.role == Role::Engineer && team.damaged;
	const bool collecting = !car && now < m.deliveryUntil;
	m.seen = now;
	m.available = (car || (m.equipped && !collecting && !repairing)) &&
		!Engaged(actor.Get_Action(), Protect);
	const Goal *emergency = !m.duty ? nullptr : m.duty == team.defend.id ? &team.defend :
		m.duty == team.other.id ? &team.other : nullptr;
	const bool responding = emergency != nullptr;
	const bool restock = !car && (!m.equipped || (m.role == Role::Driver && now >= m.nextShop));
	const Order intent = collecting ? Collect : repairing ? Maintain : responding ? Protect : restock ? Shop : Advance;
	if (!actor.Get_Action() || Engaged(actor.Get_Action(), intent)) {
		if (!car && m.tool) Equip(m, soldier);
		return;
	}
	const Vector3 &pos = m.position;
	if (!car) {
		if (CollectVehicle(soldier, m, now) || Visit(soldier, m, pos, now)) return;
		if (repairing) {
			auto *job = Repair(m, now);
			if (job && Work(actor, m, *job, true, now)) {
				Announce(team, m.player, Maintain, *job, now);
				return;
			}
		}
		m.job = 0;
		Cancel(soldier, Maintain);
		Equip(m, soldier);
	}
	const bool support = m.role == Role::Engineer || m.role == Role::Guard ||
		(!car && m.role == Role::Driver && team.nextVehicle <= now);
	if (responding) {
		Announce(team, m.player, Protect, *emergency, now);
		Move(actor, m, Protect, emergency->center, car ? 17 : 9, now);
		return;
	}
	if (support) {
		auto *base = BaseControllerClass::Find_Base(m.team);
		auto *asset = base ? base->Find_Building(m.role == Role::Guard ? BC::TYPE_REFINERY : BC::TYPE_VEHICLE_FACTORY) : nullptr;
		if (asset && !asset->Is_Destroyed()) {
			Vector3 home;
			asset->Get_Position(&home);
			asset->Get_Control_Terminal_Position(home);
			float radius = 10;
			for (int i = 0; i < numStations; ++i)
				if (stations[i].team == m.team && (pos - stations[i].pos).Length2() < 9) { radius = 3.0f; break; }
			Move(actor, m, Protect, home, radius, now);
			return;
		}
	}
	if (team.target.id && Work(actor, m, team.target, false, now)) {
		// Only a bot that can currently see and act on this target can
		// report progress. Keep working together when it is paying off.
		auto *action = actor.Get_Action();
		if (action->Is_Acting() && action->Get_Parameters().ActionID == Assault &&
			team.target.loss > 0) team.changeBy = now + 75;
		Announce(team, m.player, Assault, team.target, now);
		return;
	}
	if (!actor.Get_Action()->Is_Acting()) {
		const auto dest = SpawnManager::Get_Multiplayer_Spawn_Location(1 - m.team, &soldier);
		Move(actor, m, Advance, dest.Get_Translation(), 16, now);
	}
}

Session *Session::Host = nullptr;

Session::~Session()
{
	if (Host == this) Host = nullptr;
	delete Orders;
}

int Capacity(int humans)
{
	if (humans < 1 || humans >= NetworkObjectClass::MAX_CLIENT_COUNT) return 0;
	const int available = NetworkObjectClass::MAX_CLIENT_COUNT - 1 - humans;
	return available < MaxExtra ? available : MaxExtra;
}

bool Session::Start(int extra)
{
	if (extra == 0) return true;
	if (Host || extra < 0 || extra > MaxExtra || !cNetwork::I_Am_Server() ||
		!PTheGameData || (!The_Game()->Is_Cnc() && !The_Game()->Is_Skirmish())) return false;
	// cGod and the LAN browser count active players, including AI. Leave
	// cConnection's peer allocation and the saved host options unchanged.
	const int humans = The_Game()->Get_Max_Players();
	if (extra > Capacity(humans) ||
		!The_Game()->Set_Max_Players(humans + extra)) return false;
	Count = extra;
	Host = this;
	return true;
}

SoldierGameObj *Session::Body(cPlayer &player)
{
	// Avoid a full smart-object list scan per extra player per frame. Fall
	// back to the original lookup across death, vehicle and ownership changes.
	SmartGameObj *object = player.Get_GameObj();
	if (object && !object->Is_Delete_Pending() && object->Get_Control_Owner() == player.Get_Id()) {
		if (SoldierGameObj *soldier = object->As_SoldierGameObj()) return soldier;
	}
	return GameObjManager::Find_Soldier_Of_Client_ID(player.Get_Id());
}

bool Session::Owns(SoldierGameObj *soldier)
{
	if (!Host || !soldier || soldier->Is_Delete_Pending() || soldier->Get_Control_Owner() >= -1) return false;
	if (soldier->Get_Control_Owner() <= cPlayer::INVALID_ID) return false;
	auto *p = cPlayerManager::Find_Player(soldier->Get_Control_Owner());
	return p && !p->Is_Human() && p->Get_Is_Active().Is_True() &&
		p->Get_Is_In_Game().Is_True() && p == soldier->Get_Player_Data();
}

void Session::Share_Refinery(int team, int funds)
{
	// Match the base controller's existing per-teammate distribution. Do
	// not add bots to StarGameObjList, which also controls human targeting.
	if (!Regular(team) || !funds || Host != this || !cNetwork::I_Am_Server()) return;
	for (auto *node = cPlayerManager::Get_Player_Object_List()->Head(); node; node = node->Next()) {
		auto *p = node->Data();
		if (p->Get_Id() >= -1 || p->Get_Player_Type() != team ||
			!p->Get_Is_Active().Is_True() || !p->Get_Is_In_Game().Is_True()) continue;
		auto *body = Body(*p);
		if (body && !body->Is_Delete_Pending() && !body->Is_Human_Controlled() &&
			body->Get_Player_Data() == p && body->Get_Player_Type() == team)
			p->Increment_Money(funds);
	}
}

void Session::Clear_Spawn(SoldierGameObj &soldier, Matrix3D &transform)
{
	// SpawnManager falls back to an occupied start when every start is in
	// use. Skirmish00 has only one per team. Keep its facing and ask the
	// original human physics for nearby standing room.
	auto *phys = soldier.Peek_Human_Phys();
	Vector3 point;
	if (phys && !phys->Can_Teleport(transform, true) &&
		phys->Find_Teleport_Location(transform.Get_Translation(), 4.0f, &point)) {
		transform.Set_Translation(point);
	}
}

void Session::Spawned(SoldierGameObj &soldier)
{
	soldier.Enable_Hibernation(false);
}

void Session::Reset_Round()
{
	delete Orders;
	Orders = nullptr;
	NextJoin = NextOrder = LastTick = 0;
	Cursor = 0;
}

void Session::Think()
{
	if (The_Game()->IsIntermission.Is_True()) return;
	const float now = TimeManager::Get_Total_Seconds();
	if (now < LastTick) Reset_Round();
	if (!Orders) Orders = new Director(Count);
	LastTick = now;
	if (now < NextJoin && now < NextOrder) return;

	// Recount across map rotation and disconnects. A listen server may be
	// waiting for its first human. Never generate a roster on an empty map.
	int bots = 0;
	bool human = false;
	cPlayer *review = nullptr;
	for (auto *node = cPlayerManager::Get_Player_Object_List()->Head(); node; node = node->Next()) {
		cPlayer *player = node->Data();
		if (!player->Get_Is_Active().Is_True() || !player->Get_Is_In_Game().Is_True()) continue;
		if (player->Is_Human()) {
			// Leave the first spawn and any team selection to the human.
			if (player->Get_GameObj()) human = true;
		} else if (bots++ == Cursor) review = player;
	}
	if (now >= NextJoin) {
		// One join at a time spreads pathfinding, replication and spawn costs.
		NextJoin = now + (bots < Count ? 0.35f : 2.0f);
		if (human && bots < Count && cPlayerManager::Count() < The_Game()->Get_Max_Players()) {
			cGod::Create_Ai_Player();
		}
	}
	if (now >= NextOrder) {
		// One decision per tick at most. Per-soldier cooldowns limit replanning.
		NextOrder = now + 0.65f / Count;
		Cursor = Cursor + 1 < bots ? Cursor + 1 : 0;
		if (human && review) {
			if (SoldierGameObj *body = Body(*review)) Orders->Review(*body, now);
		}
	}
}
}

#include "renegade_match_bots.h"
#include "renegade_bot_radio.h"
#include "renegade_bot_routes.h"
#include "renegade_bot_squad.h"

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
#include "announceevent.h"
#include "cncmodesettings.h"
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
// Ignore distant noise during support moves. A hit interrupts an engineer's
// repair and lets its normal defensive response take over.
int Priority(int order)
{
	if (order == Maintain || order == Support) return 92;
	return order == Shop || order == Collect || order == Protect ? 75 : 35;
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
	Radio::Gate radio;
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

	bool Leave(SoldierGameObj &soldier, const Vector3 &pos, bool stalled, Order order = Collect)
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
		plan.Set_Basic(-1L, Priority(order), order);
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
	int purchase = 0, terminal = 0, skipTerminal = 0, priorTerminal = 0;
	int tool = 0, attempts = 0;
	// A paid vehicle. claimLimit bounds every extension of deliveryUntil.
	bool landed = false;
	int returns = 0, turn = 0;
	float claimLimit = 0, pad = 0, gap = 1e10f;
	float refusedAt = 0, aroundUntil = 0, queueUntil = 0;
	Vector3 around{0,0,0};
	int job = 0, deferred = 0;
	Vector3 servicePoint{0,0,0};
	bool repositioning = false, nearPanel = false, stepLeft = false;
	float previousLoss = 0, lastSample = 0, repositionAt = 0;
	float health = 0, respondBy = 0;
	float bestDamage = 0, progressUntil = 0, deferUntil = 0, lastService = 0;
	int order = 0, route = 0, interrupted = 0;
	Vector3 goal{0,0,0}, waypoint{0,0,0};
	bool equipped = false, available = false, extended = false;
	int duty = 0, priorDuty = 0;
	float seen = -10, nextDuty = 0;
	Vector3 position{0,0,0};
	Trail trail;
	Radio::Escort escort;
	Radio::Reply reply;
	Vector3 anchor{0,0,0};
	bool driving = false;
	float passAfter = 0, nextPost = 0, leaveBy = 0;
	int post = 0, flank = 0;
	Vector3 perimeter{0,0,0};

	// A driver can alternate between two nearby terminals forever if
	// both entrances are blocked. Forget the pair at the end of the visit.
	void Skip_Station(int id)
	{
		if (role == Role::Driver) priorTerminal = skipTerminal;
		skipTerminal = id;
		terminal = 0;
	}

	void Allow_Detour(float now, float distanceSquared)
	{
		// The initial visit has a shorter deadline. Give the first long
		// detour a chance without renewing the deadline at every review.
		if (priorTerminal && !terminal && !extended && !nextShop &&
			distanceSquared > 24 * 24 && shopUntil < now + 17) {
			shopUntil = now + 17;
			extended = true;
		}
	}
};

Role Assignment(int number)
{
	switch (number % 7) {
	case 1: return Role::Engineer;
	case 2: case 5: return Role::Driver;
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

// Say a job is under way only once it is. Until then, say where the bot is going.
void Announce(Team &team, int sender, Order order, const Goal &goal, bool working, float now)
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
	const wchar_t *what = order == Protect ? L"Help defend our" :
		order == Maintain ? (working ? L"Repairing our" : L"Going to repair our") :
		working ? L"Attacking their" : L"Moving to attack their";
	WideStringClass text;
	text.Format(L"[Bot] %ls %ls.", what, where);
	(new cScTextObj)->Init(text, TEXT_MESSAGE_TEAM, false, sender);
	repeat = now + 60;
	team.lastAttack = order == Assault;
	team.nextMessage = WWMath::Max(now, team.nextMessage) + 15;
}

// An order to walk somewhere is not yet the job itself.
bool Doing(SmartGameObj &actor, Order order)
{
	auto *action = actor.Get_Action();
	return action && action->Is_Acting() && action->Get_Parameters().ActionID == order;
}

// Describe a human from live state. Anyone unable to lead has no body ID.
Radio::Caller Describe(int player, Vector3 &pos)
{
	Radio::Caller caller;
	auto *p = player >= 0 ? cPlayerManager::Find_Player(player) : nullptr;
	if (!p || !p->Is_Human() || !p->Get_Is_In_Game().Is_True()) return caller;
	auto *soldier = Session::Body(*p);
	if (!soldier || soldier->Is_Delete_Pending() || soldier->Get_Player_Type() != p->Get_Player_Type() ||
		soldier->Get_Defense_Object()->Get_Health() <= 0) return caller;
	auto *car = soldier->Get_Vehicle();
	if (car && car->Is_Delete_Pending()) return caller;
	if (car) car->Get_Position(&pos);
	else soldier->Get_Position(&pos);
	caller.player = player;
	caller.body = soldier->Get_ID();
	caller.team = p->Get_Player_Type();
	caller.flying = car && car->Is_Aircraft();
	return caller;
}

// The original radio event carries the text, sound and icon to the team.
void Say(int bot, int team, int command)
{
	auto *settings = CNCModeSettingsDef::Get_Instance();
	const int text = settings ? settings->Get_Radio_Command(command) : 0;
	if (text > 0) (new SCAnnouncement)->Init(team, bot, text, ANNOUNCEMENT_TEAM, command);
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
	DynamicVectorClass<PathfindSectorClass *> nearby(64);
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

// A vehicle doesn't run its driver's SoldierObserver. Keep a single
// engine action for both tasks so a new target doesn't discard the route.
SmartGameObj *Contact(VehicleGameObj &car, const Vector3 &pos)
{
	auto *driver = car.Get_Driver();
	auto *item = car.Get_Weapon();
	if (!driver || driver != car.Get_Actual_Gunner() || !item || !item->Get_Total_Rounds() ||
		!car.Peek_Physical_Object() || !COMBAT_SCENE) return nullptr;
	const float range = WWMath::Min(item->Get_Range(), 105.0f);
	auto *old = car.Get_Action()->Get_Parameters().AttackObjectRef.Get_Ptr();
	struct Pick { SmartGameObj *obj; float score; };
	Pick closest[4] = {};
	for (auto *n = GameObjManager::Get_Smart_Game_Obj_List()->Head(); n; n = n->Next()) {
		auto *other = n->Data();
		if (other == &car || other->Is_Delete_Pending() || !other->Is_Visible() ||
			!other->Is_Targetable() || other->Is_Stealthed() ||
			(other->Peek_Model() && other->Peek_Model()->Is_Hidden()) ||
			!other->Peek_Physical_Object() || !car.Is_Enemy(other) ||
			other->Get_Defense_Object()->Get_Health() <= 0) continue;
		auto *infantry = other->As_SoldierGameObj();
		if (infantry && (infantry->Get_Vehicle() || infantry->Is_Dead())) continue;
		Vector3 point;
		other->Get_Position(&point);
		const float d = (point - pos).Length2();
		if (d > range * range) continue;
		Pick entry = {other, other == old ? d * 0.4f : d};
		for (auto &pick : closest) {
			if (!pick.obj) { pick = entry; break; }
			if (entry.score < pick.score) {
				const auto skipped = pick;
				pick = entry;
				entry = skipped;
			}
		}
	}
	for (const auto &pick : closest)
		if (pick.obj && item->Cast_Weapon(pick.obj->Get_Bullseye_Position()) == pick.obj) return pick.obj;
	return nullptr;
}

void Aim(VehicleGameObj &car, SmartGameObj *other, ActionParamsStruct &plan)
{
	plan.AttackActive = other != nullptr;
	if (other) plan.Set_Attack(other, car.Get_Weapon()->Get_Range(), 0, true);
	plan.AttackFaceTarget = false;
}

// Test a short lane change with a swept central volume and a supported
// end point. The driver, wheels and full collision shape stay authoritative.
bool Clear_Lane(VehicleGameObj &car, const Vector3 &pos, const Vector3 &end)
{
	auto *phys = car.Peek_Physical_Object();
	auto *path = PathfindClass::Get_Instance();
	if (!phys || !COMBAT_SCENE || !path || !path->Does_Pathfind_Data_Exist()) return false;
	auto *s = path->Find_Sector(end, 2.5f);
	if (!s || !s->Is_Valid() || !s->Get_Portal_Count() || s->As_PathfindWaypathSectorClass()) return false;
	AABoxClass lane(pos + Vector3(0,0,0.85f), Vector3(1.35f,1.35f,0.4f));
	CastResultStruct hit;
	PhysAABoxCollisionTestClass test(lane, end - pos, &hit, phys->Get_Collision_Group(), COLLISION_TYPE_PHYSICAL);
	phys->Inc_Ignore_Counter();
	COMBAT_SCENE->Cast_AABox(test);
	phys->Dec_Ignore_Counter();
	return !hit.StartBad && hit.Fraction >= 1.0f;
}

// Only after Clear_Lane succeeds. A direct order has a short deadline.
// It ends with a fresh path request to the original objective.
void Pass(VehicleGameObj &car, Member &m, Order order, const Vector3 &end, bool reverse, float now)
{
	m.detourUntil = now + (reverse ? 1.6f : 2.3f);
	m.waypoint = end;
	m.nextMove = m.detourUntil;
	ActionParamsStruct plan;
	plan.Set_Basic(-1L, Priority(order), order);
	plan.Set_Movement(end, reverse ? 0.6f : 0.8f, 1.5f);
	plan.MovePathfind = false;
	plan.MoveBackup = reverse;
	plan.AttackActive = false;
	car.Get_Action()->Attack(plan);
}

// When the driver behind a jam cannot pass an oncoming harvester, give
// the driver in front room to reverse. At close range avoid crossing the
// truck's nose. Every candidate still needs a clear path and support.
bool Back_Out(VehicleGameObj &car, const Vector3 &pos, const Vector3 &forward,
	const Vector3 &left, float across, bool queued, Vector3 &end)
{
	const Vector3 back = pos - forward * (queued ? 9.0f : 8.0f);
	const Vector3 shoulder = left * (across >= 0 ? -5.0f : 5.0f);
	end = back + shoulder;
	if (Clear_Lane(car, pos, end)) return true;
	if (queued) {
		end = back - shoulder;
		if (Clear_Lane(car, pos, end)) return true;
	}
	end = back;
	return Clear_Lane(car, pos, end);
}

// A slow-moving friendly harvester also makes forward progress. Give
// it space before the ordinary stationary check has a reason to replan.
float Traffic(VehicleGameObj &car, const Vector3 &pos, Member &m, Order order, float now)
{
	auto *base = BaseControllerClass::Find_Base(m.team);
	auto *truck = base ? base->Get_Harvester_Vehicle() : nullptr;
	if (!truck || truck == &car || truck->Is_Delete_Pending()) return 1;
	Vector3 point;
	truck->Get_Position(&point);
	const Vector3 offset = point - pos;
	// On slopes, measure vertical separation in the driver's frame.
	// The truck can be several world units higher on the same ramp.
	if (offset.Length2() > 25 * 25 || (WWMath::Fabs(offset.Z) > 4 &&
		WWMath::Fabs(Vector3::Dot_Product(offset, car.Get_Transform().Get_Z_Vector())) > 4)) return 1;
	const Vector3 forward = car.Get_Transform().Get_X_Vector();
	const Vector3 left = car.Get_Transform().Get_Y_Vector();
	const float along = Vector3::Dot_Product(forward, offset);
	const float across = Vector3::Dot_Product(left, offset);
	if (along < (order == Protect ? -9 : -6) || WWMath::Fabs(across) > 6.7f) return 1;
	if (now >= m.passAfter) {
		bool reverse = along > 0 && along < 10;
		Vector3 end;
		bool available = false;
		if (along <= 0) {
			end = pos + forward * 10 + left * (across > 0 ? -4.5f : 4.5f);
			available = Clear_Lane(car, pos, end);
		} else if (!reverse) {
			const float length = WWMath::Clamp(along + 2, 10.0f, 21.0f);
			const Vector3 side = left * (across >= 0 ? -8.0f : 8.0f);
			end = pos + forward * length + side;
			available = Clear_Lane(car, pos, end);
			if (!available && WWMath::Fabs(across) < 1.8f) {
				end = pos + forward * length - side;
				available = Clear_Lane(car, pos, end);
			}
			if (!available && along < 21 &&
				Vector3::Dot_Product(forward, truck->Get_Transform().Get_X_Vector()) < -0.6f) {
				available = Back_Out(car, pos, forward, left, across, true, end);
				reverse = available;
			}
		} else {
			const float facing = Vector3::Dot_Product(forward, truck->Get_Transform().Get_X_Vector());
			if (along > 3 && facing < -0.6f) {
				available = Back_Out(car, pos, forward, left, across, false, end);
			} else {
				end = pos - forward * 8;
				available = Clear_Lane(car, pos, end);
			}
			if (!available && along < 3 && WWMath::Fabs(across) > 4) {
				// The truck has caught our side. The rear can be blocked
				// by another car waiting for the same lane.
				end = pos + forward * 4 + left * (across > 0 ? -2.0f : 2.0f);
				available = Clear_Lane(car, pos, end);
				reverse = !available;
				if (!available) {
					end = pos - forward * 5;
					available = Clear_Lane(car, pos, end);
				}
			} else if (!available && facing < -0.2f) {
				const Vector3 side = left * (across >= 0 ? -4.5f : 4.5f);
				end = pos - forward * 5 + side;
				available = Clear_Lane(car, pos, end);
				if (!available) {
					end = pos - forward * 5 - side;
					available = Clear_Lane(car, pos, end);
				}
			}
		}
		m.passAfter = now + 1.2f;
		if (available) {
			m.passAfter = now + (reverse ? 5 : 2.8f);
			Pass(car, m, order, end, reverse, now);
			return 0;
		}
	}
	if (along <= 0) return 1;
	return WWMath::Clamp((along - 10) * 0.052f, 0.07f, 0.75f);
}

void Move(SmartGameObj &actor, Member &m, Order order, const Vector3 &to, float near, float now)
{
	auto *action = actor.Get_Action();
	if (!action || Engaged(action, order)) return;
	const auto &current = action->Get_Parameters();
	auto *car = actor.As_VehicleGameObj();
	if (!car && now < m.nextMove) return;
	Vector3 pos;
	actor.Get_Position(&pos);
	float speed = 1;
	if (car) {
		if (m.detourUntil && now < m.detourUntil) return;
		if (m.detourUntil) {
			m.detourUntil = 0;
			m.order = 0;
		}
		speed = Traffic(*car, pos, m, order, now);
		if (!speed) return;
		if (current.ActionID == order && current.Priority == Priority(order))
			action->Get_Parameters().MoveSpeed = speed;
	}
	auto *target = car ? Contact(*car, pos) : nullptr;
	if (car && action->Is_Acting() && current.ActionID == order && current.Priority == Priority(order) &&
		(current.AttackObjectRef.Get_Ptr() != target || current.AttackActive != bool(target))) {
		ActionParamsStruct plan;
		Aim(*car, target, plan);
		action->Modify(plan, false, true);
	}
	if (now < m.nextMove) return;
	const bool same = m.order == order && (m.goal - to).Length2() < (car ? 64 : 4);
	if (!same) {
		m.goal = to;
		m.order = order;
		m.route = 0;
		m.interrupted = 0;
		m.detourUntil = 0;
		m.waypoint = car ? Approach(pos, to, 0) : to;
	}
	if (current.ActionID >= Advance && current.ActionID <= Assault &&
		current.ActionID != order && current.Priority == Priority(current.ActionID))
		action->Reset(current.Priority);

	if (car) near = 5;
	if ((pos - (car ? m.waypoint : to)).Length2() < near * near) {
		if (target) {
			if (!Doing(actor, order)) {
				ActionParamsStruct plan;
				plan.Set_Basic(-1L, Priority(order), order);
				Aim(*car, target, plan);
				action->Attack(plan);
			}
		} else Cancel(actor, order);
		m.nextMove = now + 0.8f;
		return;
	}
	const bool active = action->Is_Acting() && current.ActionID == order;
	const bool progress = (pos - m.previous).Length2() >= 1.0f;
	if (same && active && (!m.detourUntil || now < m.detourUntil)) {
		if (now < m.checkProgress) return;
		if (progress) {
			m.interrupted = 0;
			m.checkProgress = now + 3;
			m.previous = pos;
			if (m.route) --m.route;
			return;
		}
	}

	// Retrace near the purchase room only. Moving sideways and
	// returning to the same wall twice does not count as progress.
	if (!car && order != Collect && order != Shop && m.trail.count && now < m.leaveBy &&
		(pos - m.trail.points[m.trail.count - 1]).Length2() < 12 * 12 &&
		(pos - to).Length2() > 144 && actor.As_SoldierGameObj() &&
		m.trail.Leave(*actor.As_SoldierGameObj(), pos, same && (!progress ||
			(m.detourUntil && m.route && (pos - to).Length2() >= (m.previous - to).Length2())), order)) {
		m.nextMove = now + 0.6f;
		m.previous = pos;
		m.detourUntil = now + 0.6f;
		return;
	}
	bool direct = false;
	if (same) {
		// An innate action can replace the order between reviews. After
		// three stationary retries, let normal obstacle recovery run.
		if (!progress && current.ActionID != order) {
			if (m.interrupted < 3) ++m.interrupted;
		} else {
			m.interrupted = 0;
		}
		const bool failed = !progress && (current.ActionID == order || m.interrupted >= 3);
		m.waypoint = to;
		m.detourUntil = 0;
		if (failed) ++m.route;
		if (car) {
			// Repeated path failures against a factory wall need a turn
			// before the driver can follow a different approach.
			if (failed && m.route % 3 == 2 && now >= m.passAfter) {
				const auto &tm = car->Get_Transform();
				const Vector3 end = pos - tm.Get_X_Vector() * 7 +
					tm.Get_Y_Vector() * (m.route % 2 ? 3.0f : -3.0f);
				if (Clear_Lane(*car, pos, end)) {
					m.passAfter = now + 4;
					Pass(*car, m, order, end, true, now);
					return;
				}
			}
			m.waypoint = Approach(pos, to, m.route);
		} else if (failed && !active && (order == Collect || order == Support || (pos - to).Length2() > 25 * 25) &&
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
	plan.Set_Movement(m.waypoint, speed, near);
	if (direct || (!car && (order == Shop || order == Collect) && (pos - to).Length2() < 16))
		plan.MovePathfind = false;
	if (car) {
		Aim(*car, target, plan);
		action->Attack(plan);
	} else action->Goto(plan);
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

// A door or a teammate can hide the control panel. An engineer may
// still reach the wall beside it. Require the same original building
// as the first physical contact, within the live tool's actual range.
bool Contact_Point(SmartGameObj &actor, const Goal &goal, const Vector3 &pos, float range, bool repairing, Vector3 &hit)
{
	const Vector3 delta = goal.center - pos;
	if (range <= 0 || delta.Length2() >= (range + 20) * (range + 20)) return false;
	auto check = [&](const Vector3 &point) {
		return Visible(actor, goal.id, point, hit) && (pos - hit).Length2() < range * range;
	};
	if (check(goal.center)) return true;
	if (!repairing || delta.Length2() > (range + 12) * (range + 12)) return false;
	Vector3 side(-delta.Y, delta.X, 0);
	if (side.Length2() < 1) return false;
	side.Normalize();
	side *= 6.0f;
	return check(goal.center + side) || check(goal.center - side);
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
	// A collision at the surface of a building is not proof of healing.
	// Close the distance first. If the bot is already against the panel,
	// step back and to one side for a different angle. Keep the same
	// destination throughout the attempt. Never move by editing position.
	const bool shift = repairing && m.repositionAt && now >= m.repositionAt;
	if (shift && now < m.repositionAt + 3) {
		if (!m.repositioning) {
			m.repositioning = true;
			m.servicePoint = destination;
			m.nearPanel = (pos - destination).Length2() < 16;
			if (m.nearPanel) {
				Vector3 step = pos - destination;
				step.Z = 0;
				if (step.Length2() < 0.01f) step.Set(1, 0, 0);
				else step.Normalize();
				m.stepLeft = !m.stepLeft;
				step.Rotate_Z(m.stepLeft ? 0.8f : -0.8f);
				m.servicePoint = pos + step * 2.5f;
			}
		}
		Cancel(actor, Maintain);
		Move(actor, m, Support, m.servicePoint, m.nearPanel ? 0.65f : 2.5f, now);
		return true;
	}
	auto *car = actor.As_VehicleGameObj();
	if ((!car || car->Get_Actual_Gunner() == car->Get_Driver()) &&
		Contact_Point(actor, goal, pos, range, repairing, contact)) {
		if (repairing && (!m.repositionAt || shift)) {
			m.repositionAt = now + 5;
			m.lastSample = goal.urgency;
			m.repositioning = false;
		}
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
	// Rotate the class column as well as the row. Fixed jobs such as
	// the second driver would otherwise claim the same column.
	const int lane = (m.number + m.number / 3) % 3;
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
	m.leaveBy = now + 19;
	m.priorTerminal = 0;
	m.extended = false;
	m.terminal = 0;
	m.queueUntil = 0;
	if (failed && m.attempts < 3) ++m.attempts;
	if (!failed) m.attempts = m.skipTerminal = 0;
	m.nextShop = now + float(5 << m.attempts);
}

void Forget(Member &m)
{
	m.purchase = m.returns = 0;
	m.deliveryUntil = m.claimLimit = 0;
	m.refusedAt = m.aroundUntil = 0;
	m.gap = 1e10f;
	m.landed = false;
}

void Hold(Member &m, float until)
{
	if (until > m.claimLimit) until = m.claimLimit;
	if (m.deliveryUntil < until) m.deliveryUntil = until;
}

// The factory starts its own clock when an order is placed. Give the buyer
// time to walk from the moment the vehicle is really on the ground.
void Land(Member &m, float now, float walk, float limit)
{
	m.landed = true;
	m.gap = 1e10f;
	m.claimLimit = now + limit;
	Hold(m, now + walk);
}

// Each side of a vehicle has its own entry zone and a wall can block one of
// them. After a few refusals walk to the other side, clear of the hull.
bool OtherSide(Member &m, const Vector3 &pos, const Vector3 &point, const Vector3 &center, float now)
{
	if (now < m.aroundUntil) {
		if ((pos - m.around).Length2() > 2.25f) return true;
		m.aroundUntil = 0;
	}
	Vector3 offset = pos - point;
	offset.Z = 0;
	if (offset.Length2() > 2.25f) {
		m.refusedAt = 0;
		return false;
	}
	if (!m.refusedAt) m.refusedAt = now;
	if (now - m.refusedAt < 3) return false;
	m.refusedAt = 0;
	offset = pos - center;
	offset.Z = 0;
	if (offset.Length2() < 0.01f) offset.Set(1,0,0);
	offset.Normalize();
	offset.Rotate_Z(m.turn++ % 2 ? -2.1f : 2.1f);
	m.around = center + offset * 6;
	m.around.Z = pos.Z;
	m.aroundUntil = now + 6;
	return true;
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
		if (vehicle->Get_Driver() || now >= m.deliveryUntil || (!mine && vehicle->Is_Locked())) {
			Forget(m);
			Cancel(soldier, Collect);
			return false;
		}
		m.purchase = vehicle->Get_ID();
		if (mine && m.landed) Hold(m, now + 2);
		Vector3 point;
		bool entered;
		Vector3 delivered;
		vehicle->Get_Position(&delivered);
		// The airstrip owns a hidden vehicle well before the drop, and
		// clears the landing zone with lethal damage. Wait for the handover.
		if (!m.landed && !(vehicle->Peek_Model() && vehicle->Peek_Model()->Is_Hidden()) &&
			delivered.Z < m.pad + 5) Land(m, now, 40, 90);
		if (!m.landed) {
			// Approach the office without crossing the delivery pad.
			if ((m.position - m.factory).Length2() > 49.0f) Move(soldier, m, Collect, m.factory, 7.0f, now);
			return true;
		}
		if (vehicle->Approach_Entry(soldier, point, entered)) {
			if (entered) {
				Cancel(soldier, Collect);
				return true;
			}
			Vector3 pos;
			soldier.Get_Position(&pos);
			const float gap = (pos - point).Length();
			if (gap + 1 < m.gap) {
				m.gap = gap;
				Hold(m, now + 12);
			}
			if (OtherSide(m, pos, point, delivered, now)) {
				Move(soldier, m, Collect, m.around, 0.8f, now);
				return true;
			}
			auto *a = soldier.Get_Action();
			const bool stalled = m.order == Collect && (!a->Is_Acting() ||
				a->Get_Parameters().ActionID != Collect) && (pos - m.previous).Length2() < 1;
			if ((pos - point).Length2() <= 36 || !m.trail.Leave(soldier, pos, stalled))
				Move(soldier, m, Collect, point, 0.4f, now);
			return true;
		}
	} else if (m.purchase || now >= m.deliveryUntil) {
		Cancel(soldier, Collect);
		Forget(m);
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
	void Hear(int sender, int side, int command, float now);

private:
	static constexpr int StationLimit = 64;
	Station stations[StationLimit];
	Member members[MaxExtra];
	Team teams[2];
	static_assert(Squad::Slots == MaxExtra, "one squad slot per extra player");
	Squad squads[2];
	Rally rallies[2];
	Patrol patrols[MaxExtra];
	Vector3 homes[2] = {Vector3(0,0,0), Vector3(0,0,0)};
	bool settled[2] = {};
	int numStations = 0;
	const int rosterSize;
	bool initialized = false;
	float nextSurvey = 0;

	Member *Assign(SoldierGameObj &soldier, float now);
	void Retire();
	bool Regroup(SoldierGameObj &soldier, Member &m, float now);
	void Survey(float now);
	void Dispatch(int side, float now);
	void Volunteer(SoldierGameObj &soldier, Member &m, float now);
	bool Visit(SoldierGameObj &soldier, Member &m, const Vector3 &pos, float now);
	const Goal *Repair(Member &m, float now);
	Member *Helper(int side, int command, float now);
	void Lead(SmartGameObj &actor, Member &m, float now);
	void Answer(Member &m, float now);
};

// A score entry can outlive its player. Release the assignment on a
// disconnect or team change, but leave it intact between lives.
void Director::Retire()
{
	for (int i = 0; i < MaxExtra; ++i) {
		Member &m = members[i];
		if (!m.player) continue;
		auto *p = cPlayerManager::Find_Player(m.player);
		if (p && !p->Is_Human() && p->Get_Player_Type() == m.team) continue;
		squads[m.team].Leave(i, false);
		rallies[m.team].Leave(i);
		--teams[m.team].joined;
		m = Member{};
	}
}

Member *Director::Assign(SoldierGameObj &soldier, float now)
{
	const int id = soldier.Get_Control_Owner(), team = soldier.Get_Player_Type();
	if (!Regular(team) || id >= -1) return nullptr;
	int slot = -1;
	for (int i = 0; i < MaxExtra; ++i) {
		if (members[i].player != id || members[i].team != team) continue;
		if (members[i].body == soldier.Get_ID()) return &members[i];
		slot = i;
		break;
	}

	int number = 0;
	if (slot < 0) {
		Retire();
		unsigned taken = 0;
		for (int i = 0; i < MaxExtra; ++i) {
			if (!members[i].player && slot < 0) slot = i;
			if (members[i].team == team) taken |= 1u << members[i].number;
		}
		if (slot < 0) return nullptr;
		while (taken & (1u << number)) ++number;
		++teams[team].joined;
	} else {
		number = members[slot].number;
		squads[team].Leave(slot, true);
		rallies[team].Leave(slot);
	}
	patrols[slot] = {};
	patrols[slot].choice = unsigned(number);
	Member &m = members[slot];
	const Member last = m;
	m = Member{};
	m.number = number;
	m.role = Assignment(number);
	m.nextDuty = now + (rosterSize > 4 ? 4 : 0);
	m.player = id;
	m.body = soldier.Get_ID();
	m.team = team;
	m.shopUntil = now + (m.role == Role::Driver ? 32 : m.role == Role::Engineer ? 27 : 24);
	if (m.role == Role::Driver && Quote(soldier, m, teams[team], now).index < 0) m.equipped = true;
	// A replacement body can still collect the vehicle its player
	// paid for. The factory lock died with the buyer, so anyone may
	// take it first. Do not chase the same one forever.
	if (last.team == team && last.purchase && last.returns < 2) {
		m.purchase = last.purchase;
		m.returns = last.returns + 1;
		m.factory = last.factory;
		m.pad = last.pad;
		m.deliveryUntil = now + 40;
		if (last.landed) Land(m, now, 40, 90);
		m.equipped = true;
	}
	soldier.Get_Position(&m.previous);
	return &m;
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
		// Base positions set the scale for a regroup point. Destroyed
		// buildings still mark where the base is.
		int count[2] = {};
		for (auto *n = GameObjManager::Get_Building_Game_Obj_List()->Head(); n; n = n->Next()) {
			const int team = n->Data()->Get_Player_Type();
			if (!Regular(team) || n->Data()->Is_Delete_Pending()) continue;
			Vector3 pos;
			n->Data()->Get_Position(&pos);
			n->Data()->Get_Control_Terminal_Position(pos);
			homes[team] += pos;
			++count[team];
		}
		for (int i = 0; i < 2; ++i) {
			settled[i] = count[i] > 0;
			if (settled[i]) homes[i] /= float(count[i]);
		}
		initialized = true;
	}
	for (Team &t : teams) {
		const bool regrouping = squads[&t - teams].Waiting(now);
		t.damaged = 0;
		t.alarm = t.defend.id;
		t.defend = t.other = t.target = Goal{};
		if (t.focus && now >= t.changeBy && !regrouping) {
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
	const bool posted = m.role == Role::Driver || m.role == Role::Engineer || !m.nextShop;
	auto *b = base && posted ? base->Find_Building(BC::TYPE_VEHICLE_FACTORY) : nullptr;
	auto *factory = b && !b->Is_Destroyed() ? b->As_VehicleFactoryGameObj() : nullptr;
	Vector3 origin = pos;
	if (factory) factory->Get_Control_Terminal_Position(origin);
	// First visits favor a nearby counter. Otherwise try the factory,
	// which has a navigable delivery approach on both sides of the
	// stock maps. A return visit by infantry stays near its objective.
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
		if (s.team != m.team || s.id == m.skipTerminal || s.id == m.priorTerminal) continue;
		if (s.id == m.terminal) { near = &s; break; }
		const Vector3 offset = s.pos - origin;
		const float d = offset.Length2() + (posted ? 5 : 64) * offset.Z * offset.Z;
		if (d < best) { near = &s; best = d; }
	}
	// The vehicle post may have no counter of its own. The order can be
	// placed at any terminal in the base, so walk back to the closest one.
	if (!near && factory && m.role == Role::Driver) {
		best = 150 * 150;
		for (int i = 0; i < numStations; ++i) {
			const Station &s = stations[i];
			if (s.team != m.team || s.id == m.skipTerminal || s.id == m.priorTerminal) continue;
			const float d = (s.pos - pos).Length2();
			if (d < best) { near = &s; best = d; }
		}
	}
	m.trail.Record(pos);
	if (near && (near->pos - pos).Length2() > 4) {
		// A terminal on another floor can be close horizontally but unreachable.
		const float distance = (near->pos - pos).Length2();
		if (near->id != m.terminal || distance + 1 < m.closest) {
			m.closest = distance;
			m.progressBy = now + 6;
		} else if (((m.role == Role::Engineer && WWMath::Fabs(near->pos.Z - pos.Z) > 2.0f) ||
			m.role == Role::Driver) && distance < 100 && now >= m.progressBy) {
			Cancel(soldier, Shop);
			m.Skip_Station(near->id);
			return true;
		}
		m.Allow_Detour(now, distance);
		m.terminal = near->id;
		Move(soldier, m, Shop, near->approach, 0.65f, now);
		if (m.order == Shop && m.route >= 4) m.Skip_Station(near->id);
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
	// Keep a place at the counter for one build, even if the walk was long.
	if (offer.type == VendorClass::TYPE_VEHICLE && (!factory || !factory->Is_Available())) {
		// Someone can bump a waiting buyer out of range. Start counting
		// a blocked approach after leaving the counter, not on arrival.
		m.progressBy = now + 6;
		if (!m.queueUntil) m.queueUntil = now + 16;
		const float wait = now + 2 < m.queueUntil ? now + 2 : m.queueUntil;
		if (factory && m.shopUntil < wait) m.shopUntil = wait;
		return true;
	}
	const bool bought = VendorClass::Purchase_Item(&soldier, offer.type, offer.index, -1, false) ==
		VendorClass::PERR_SUCCESS;
	EndVisit(soldier, m, now, !bought);
	if (!bought) return false;
	if (offer.type == VendorClass::TYPE_VEHICLE) {
		Forget(m);
		m.factory = factory->Get_Creation_TM().Get_Translation();
		m.pad = m.factory.Z;
		factory->Get_Control_Terminal_Position(m.factory);
		m.pad = WWMath::Max(m.pad, m.factory.Z);
		m.deliveryUntil = now + 42;
		// The real production slot still belongs to the factory. Space
		// orders without making a squad wait through a second build.
		team.nextVehicle = now + 8;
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
			// Measure the rate against the latest setback. A few hits
			// landing on the wall can mask a blocked repair angle.
			if (job.urgency > m.previousLoss) m.lastSample = job.urgency;
			if (job.urgency < m.previousLoss && job.urgency + 0.03f <= m.lastSample) {
				m.repositionAt = 0;
				m.lastSample = job.urgency;
			}
			m.previousLoss = job.urgency;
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
		m.bestDamage = m.previousLoss = m.lastSample = choice->urgency;
		m.progressUntil = now + 22;
		m.repositionAt = 0;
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
		m.terminal = m.skipTerminal = m.priorTerminal = 0;
		m.extended = false;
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
	m.terminal = m.skipTerminal = m.priorTerminal = 0;
	m.extended = false;
	m.nextShop = 0;
	m.shopUntil = now + 30;
	m.trail = Trail{};
}

// Who is doing what the caller asked about, if anyone.
Member *Director::Helper(int side, int command, float now)
{
	for (Member &m : members) {
		if (m.team != side || now - m.seen >= 3) continue;
		if (command == Radio::NeedsRepairs ? m.role == Role::Engineer && m.job && now - m.lastService < 3 :
			m.duty != 0) return &m;
	}
	return nullptr;
}

void Director::Hear(int sender, int side, int command, float now)
{
	Vector3 from(0,0,0);
	const Radio::Caller caller = Describe(sender, from);
	if (!Radio::Heard(caller, side, command)) return;
	Team &team = teams[side];
	Radio::Listener all[MaxExtra];
	for (int i = 0; i < MaxExtra; ++i) {
		Member &m = members[i];
		all[i].escort = &m.escort;
		all[i].present = m.team == side && now - m.seen < 3;
		all[i].free = m.available && !m.duty && m.role != Role::Engineer &&
			(m.driving || m.role != Role::Driver);
		all[i].distance2 = (m.position - from).Length2();
	}
	Radio::Outcome result;
	if (command == Radio::FollowMe || command == Radio::CoverMe) {
		result = Radio::Follow(all, MaxExtra, caller, now, command == Radio::CoverMe);
		for (Member &m : members) if (m.escort.Of(caller)) m.anchor = from;
	} else if (command == Radio::StandClear) {
		result = Radio::Release(all, MaxExtra, caller);
	} else {
		// Report on the real job. With nothing to fix or defend, say nothing.
		if (command == Radio::NeedsRepairs ? !team.damaged : !team.defend.id) return;
		Member *helper = Helper(side, command, now);
		if (helper) result = {int(helper - members), Radio::Affirmative};
		else result.speaker = Radio::Nearest(all, MaxExtra);
	}
	for (Member &m : members) if (m.escort.Active()) m.available = false;
	if (result.speaker >= 0 && team.radio.Allow(sender, command, result.answer, now))
		members[result.speaker].reply.Set(result.answer, command, caller, now);
}

// Check the order each review, even in a fight. A dead or absent leader
// returns the bot to its normal job.
void Director::Lead(SmartGameObj &actor, Member &m, float now)
{
	if (!m.escort.Active()) return;
	Vector3 pos(0,0,0);
	const Radio::Caller leader = Describe(m.escort.player, pos);
	if (!m.escort.Keeps(leader, m.team, (pos - m.position).Length2(), now) ||
		(!m.driving && (m.role == Role::Driver || m.deliveryUntil > now))) {
		m.escort.Stop();
		Cancel(actor, Protect);
	} else if ((pos - m.anchor).Length2() > 36) {
		// Follow in steps. A new path for every pace would be wasted work.
		m.anchor = pos;
	}
}

// Speak only if the answer is still true when it is this bot's turn.
void Director::Answer(Member &m, float now)
{
	const Radio::Reply reply = m.reply;
	if (reply.answer < 0 || now < reply.after) return;
	m.reply = Radio::Reply{};
	if (now >= reply.before) return;
	Vector3 pos(0,0,0);
	const Radio::Caller caller = Describe(reply.player, pos);
	if (!Radio::Heard(caller, m.team, reply.command) || caller.body != reply.body) return;
	const bool yes = reply.answer == Radio::Affirmative;
	bool valid;
	if (reply.command == Radio::FollowMe || reply.command == Radio::CoverMe) valid = m.escort.Of(caller) == yes;
	else if (reply.command == Radio::StandClear) valid = !m.escort.Of(caller);
	else {
		const Team &team = teams[m.team];
		valid = (reply.command == Radio::NeedsRepairs ? team.damaged != 0 : team.defend.id != 0) &&
			(Helper(m.team, reply.command, now) != nullptr) == yes;
	}
	if (valid) Say(m.player, m.team, reply.answer);
}

bool Director::Regroup(SoldierGameObj &soldier, Member &m, float now)
{
	const Goal &goal = teams[m.team].target;
	Squad &squad = squads[m.team];
	const int slot = int(&m - members);
	auto *action = soldier.Get_Action();
	if (!goal.id || !settled[m.team] ||
		(action->Is_Acting() && action->Get_Parameters().ActionID == Assault)) {
		squad.Leave(slot, false);
		return false;
	}
	// A group stopped in a narrow passage would block other players.
	auto room = [&] {
		auto *path = PathfindClass::Get_Instance();
		if (!path || !path->Does_Pathfind_Data_Exist()) return true;
		auto *sector = path->Find_Sector(m.position, 1.0f);
		if (!sector || !sector->Is_Valid()) return false;
		const auto &extent = sector->Get_Bounding_Box().Extent;
		return extent.X >= 3 && extent.Y >= 3;
	};
	const float span = (homes[m.team] - goal.center).Length();
	SquadPoint point;
	if (!squad.Hold(slot, m.player, m.body, goal.id, {m.position.X, m.position.Y, m.position.Z},
		{goal.center.X, goal.center.Y, goal.center.Z}, span, now, point, room)) return false;
	Move(soldier, m, Advance, Vector3(point.x, point.y, point.z), 5.0f, now);
	return true;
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
	if (car) {
		// Allow a short return to this vehicle after an ejection.
		m.returns = 0;
		Land(m, now, 20, 45);
	}
	m.driving = car != nullptr;
	Lead(actor, m, now);
	Answer(m, now);
	if (!car && !m.escort.Active() && Session::Active()->Small_Roster()) Volunteer(soldier, m, now);
	auto *condition = soldier.Get_Defense_Object();
	const float health = condition->Get_Health() + condition->Get_Shield_Strength();
	if (m.health > health) m.respondBy = now + 4;
	m.health = health;
	const bool repairing = !car && m.role == Role::Engineer && team.damaged && now >= m.respondBy;
	if (!repairing && m.job && now < m.respondBy) {
		Cancel(soldier, Support);
		Cancel(soldier, Maintain);
		Equip(m, soldier);
	}
	const bool collecting = !car && now < m.deliveryUntil;
	m.seen = now;
	m.available = (car || (m.equipped && !collecting && !repairing)) &&
		!m.escort.Active() && !Engaged(actor.Get_Action(), Protect);
	const Goal *emergency = !m.duty ? nullptr : m.duty == team.defend.id ? &team.defend :
		m.duty == team.other.id ? &team.other : nullptr;
	const bool distress = emergency != nullptr;
	const auto &factory = team.assets[BC::TYPE_VEHICLE_FACTORY];
	// With no third teammate to cover a repair, stay by a damaged
	// factory until the engineer has it nearly back in service.
	if (!emergency && car && team.joined <= 2 && !m.escort.Active() &&
		factory.alert > 0 && now < factory.alert + 15) {
		for (int i = 0; i < team.damaged; ++i) {
			const auto &site = team.repairs[i];
			if (site.kind == BC::TYPE_VEHICLE_FACTORY && site.id == factory.id && site.urgency > 0.10f &&
				(m.position - site.center).Length2() < 55 * 55) {
				for (const auto &friendBot : members) {
					if (friendBot.team == m.team && friendBot.job == site.id &&
						friendBot.progressUntil > now && now - friendBot.seen < 4) {
						emergency = &site;
						break;
					}
				}
				break;
			}
		}
	}
	const bool responding = emergency != nullptr;
	const int slot = int(&m - members);
	if (!m.available || responding || m.escort.Active() || m.role == Role::Engineer || m.role == Role::Guard) {
		squads[m.team].Leave(slot, Engaged(actor.Get_Action(), Protect));
		rallies[m.team].Leave(slot);
	}
	const bool restock = !car && (!m.equipped || (m.role == Role::Driver && now >= m.nextShop));
	const Order intent = collecting ? Collect : repairing ? Maintain :
		(responding || m.escort.Active()) ? Protect : restock ? Shop : Advance;
	if (!actor.Get_Action() || Engaged(actor.Get_Action(), intent)) {
		if (!car && m.tool) Equip(m, soldier);
		// A firefight is not a failed walk to the vehicle.
		if (collecting && m.landed) Hold(m, now + 8);
		return;
	}
	const Vector3 &pos = m.position;
	if (m.escort.Active()) {
		if (!car) Equip(m, soldier);
		const float spacing = m.escort.cover ? 8.0f : 4.0f;
		Move(actor, m, Protect, m.anchor, spacing + m.number % 3, now);
		return;
	}
	if (!car) {
		if (CollectVehicle(soldier, m, now) || Visit(soldier, m, pos, now)) return;
		if (repairing) {
			auto *job = Repair(m, now);
			if (job && Work(actor, m, *job, true, now)) {
				Announce(team, m.player, Maintain, *job, Doing(actor, Maintain), now);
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
		if (distress) Announce(team, m.player, Protect, *emergency, true, now);
		// Keep the road free. The harvester needs both the field and
		// its docking lane. Hold a supporting position once in range.
		if (car && emergency->kind == BC::TYPE_NONE && (pos - emergency->center).Length2() < 32 * 32) {
			Move(actor, m, Protect, pos, 6, now);
		} else Move(actor, m, Protect, emergency->center, car ? 17 : 9, now);
		return;
	}
	if (support) {
		Patrol &patrol = patrols[slot];
		if (m.role == Role::Guard && patrol.Resolve(m.team, car != nullptr, pos, now)) {
			Move(actor, m, Protect, patrol.node.center, patrol.node.Radius(Points::Kind::Patrol), now);
			return;
		}
		auto *base = BaseControllerClass::Find_Base(m.team);
		auto *asset = base ? base->Find_Building(m.role == Role::Guard ? BC::TYPE_REFINERY : BC::TYPE_VEHICLE_FACTORY) : nullptr;
		if (asset && !asset->Is_Destroyed()) {
			// Move would wait for this cooldown after scanning all stations.
			if (now < m.nextMove) return;
			Vector3 home;
			asset->Get_Position(&home);
			asset->Get_Control_Terminal_Position(home);
			if (m.role == Role::Guard) {
				// No authored patrol. Cover outside approaches instead of
				// repeatedly trying to reach the panel inside the refinery.
				if (now >= m.nextPost || m.post != asset->Get_ID()) {
					Vector3 face = team.target.id ? team.target.center - home : pos - home;
					face.Z = 0;
					if (face.Length2() < 1) face.Set(1, 0, 0);
					else face.Normalize();
					m.post = asset->Get_ID();
					m.nextPost = now + 12;
					m.perimeter = Approach(home + face * 50, home, 1 + (m.flank++ + m.number) % 2);
				}
				Move(actor, m, Protect, m.perimeter, 3, now);
				return;
			}
			// A two-person team has no spare engineer to cover a long return.
			float radius = m.role == Role::Engineer && team.joined <= 2 ? 7 : 10;
			for (int i = 0; i < numStations; ++i)
				if (stations[i].team == m.team && (pos - stations[i].pos).Length2() < 9) { radius = 3.0f; break; }
			Move(actor, m, Protect, home, radius, now);
			return;
		}
	}
	if (m.available && !support && team.target.id && !Doing(actor, Assault)) {
		Points::Node point;
		if (rallies[m.team].Resolve(m.team, slot, team.joined, team.target.id, car != nullptr, pos, now, point)) {
			squads[m.team].Leave(slot, false);
			Move(actor, m, Advance, point.center, point.Radius(Points::Kind::Rally), now);
			return;
		}
		if (!car && Regroup(soldier, m, now)) return;
	}
	if (team.target.id && Work(actor, m, team.target, false, now)) {
		// Only a bot that can currently see and act on this target can
		// report progress. Keep working together when it is paying off.
		const bool working = Doing(actor, Assault);
		if (working && team.target.loss > 0) team.changeBy = now + 75;
		Announce(team, m.player, Assault, team.target, working, now);
		return;
	}
	if (!actor.Get_Action()->Is_Acting()) {
		const auto dest = SpawnManager::Get_Multiplayer_Spawn_Location(1 - m.team, &soldier);
		Move(actor, m, Advance, dest.Get_Translation(), 16, now);
	}
}

// Match orders use a private range with no script observer. Passenger
// changes must leave both scripted vehicles and human controls alone.
static bool Driving_Order(VehicleGameObj &vehicle)
{
	auto *action = vehicle.Get_Action();
	if (!Session::Active() || !action || !action->Is_Acting()) return false;
	const auto &p = action->Get_Parameters();
	return p.ObserverID == -1 && (p.ActionID == Advance || p.ActionID == Protect || p.ActionID == Assault) &&
		p.Priority == Priority(p.ActionID);
}

void Session::Change_Seat(VehicleGameObj &vehicle)
{
	if (!Driving_Order(vehicle)) return;
	auto *driver = vehicle.Get_Driver();
	auto *action = vehicle.Get_Action();
	if (!Owns(driver)) {
		action->Reset(action->Get_Parameters().Priority);
	} else if (vehicle.Get_Actual_Gunner() != driver) {
		if (Doing(vehicle, Assault)) Cancel(vehicle, Assault);
		else {
			ActionParamsStruct idle;
			idle.AttackActive = false;
			action->Modify(idle, false, true);
		}
	}
}

// Some player vehicles have tracking rounds and an immobile turret.
// Accept a target in front of the vehicle. AttackAction still checks
// obstruction, targeting, range, ammunition and the engine's fire rate.
bool Session::Tracking_Aim(VehicleGameObj &vehicle, const Vector3 &point)
{
	auto *driver = vehicle.Get_Driver();
	auto *item = vehicle.Get_Weapon();
	if (!driver || !item || !item->Get_Definition() || !Driving_Order(vehicle) ||
		vehicle.Get_Actual_Gunner() != driver || !Owns(driver)) return false;
	auto *ammo = WeaponManager::Find_Ammo_Definition(item->Get_Definition()->PrimaryAmmoDefID);
	if (!ammo || !ammo->IsTracking) return false;
	const auto &tm = vehicle.Get_Transform();
	const Vector3 d = point - tm.Get_Translation();
	const float ahead = Vector3::Dot_Product(d, tm.Get_X_Vector());
	return ahead > 0 && ahead * ahead > 0.5f * d.Length2();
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
	HumanSlots = humans;
	Host = this;
	return true;
}

int Session::Config_Limit(const cGameData &game)
{
	// Game_Over_Processing also reads the file into a temporary validation
	// object. Only the live host has already reserved the extra players.
	const int total = game.Get_Max_Players();
	return Host && &game == PTheGameData ? total - Host->Count : total;
}

int Session::Roster_Limit(const cGameData &game, int humans)
{
	if (!Host || &game != PTheGameData) return humans;
	if (humans < 1) return game.Get_Max_Players();
	// WWNet allocated its peer array at startup. A smaller setting takes
	// effect now. Additional human seats require a fresh host session.
	if (humans > Host->HumanSlots) humans = Host->HumanSlots;
	return humans + Host->Count;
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

void Session::Radio_Command(int sender, int team, int command)
{
	if (Host != this || !Orders || !Radio::Understood(command) || !cNetwork::I_Am_Server() ||
		!PTheGameData || The_Game()->IsIntermission.Is_True()) return;
	const float now = TimeManager::Get_Total_Seconds();
	if (now >= LastTick) Orders->Hear(sender, team, command, now);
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

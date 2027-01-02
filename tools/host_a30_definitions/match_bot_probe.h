#ifndef RENEGADE_HOST_MATCH_BOT_PROBE_H
#define RENEGADE_HOST_MATCH_BOT_PROBE_H

#include "renegade_match_bots.h"
#include "renegade_bot_observation.h"
#include "basecontroller.h"
#include "playermanager.h"
#include "connect.h"
#include "gameobjmanager.h"
#include "soldier.h"
#include "soldierobserver.h"
#include "simplegameobj.h"
#include "playerterminal.h"
#include "pathfind.h"
#include "pathfindsector.h"
#include "pathsolve.h"
#include "pathmgr.h"
#include "humanphys.h"
#include "objlibrary.h"
#include "../../staging/combat/scripts.h"
#include "action.h"
#include "building.h"
#include "messagewindow.h"
#include "announceevent.h"
#include "renegade_bot_radio.h"
#include "purchasesettings.h"
#include "vehicle.h"
#include "weapons.h"
#include "weaponmanager.h"
#include <cmath>
#include <chrono>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

// Observe the original player roster and world independently in both
// processes. Control-owner -99999 NPCs are authored map actors, not players.
class MatchBotProbe {
public:
	static int Requested()
	{
		const char *s = getenv("A31_HOST_LOCAL_BOTS");
		if (!s) return 0;
		int value = 0;
		if (!*s) return -1;
		for (; *s; ++s) {
			if (*s < '0' || *s > '9') return -1;
			value = value * 10 + *s - '0';
			if (value > RenegadeMatchBots::MaxExtra) return -1;
		}
		return value;
	}

	static bool Multiple_Targets()
	{
		const char *mode = getenv("A31_HOST_BOT_TEAMPLAY");
		return mode && !strcmp(mode, "multi");
	}

	void Tick(int expected, bool server, bool check_respawn = false, int human_slots = 1)
	{
		if (++Frames % 30) return;
		if (!expected) {
			for (auto *node = cPlayerManager::Get_Player_Object_List()->Head(); node; node = node->Next())
				if (!node->Data()->Is_Human() && node->Data()->Get_Is_Active().Is_True()) Valid = false;
			return;
		}
		Expected = expected;
		if (server && (!cNetwork::PServerConnection || cNetwork::PServerConnection->Get_Max_RHost() != human_slots ||
			The_Game()->Get_Max_Players() != human_slots + expected)) Valid = false;
		if (RadioTest && server && !check_respawn) Check_Radio();
		if (RouteTest && server && !Placed && Frames >= 120 && !PathMgrClass::Peek_Active_Path()) {
			Placed = true;
			Place_Points();
		}
		if (Teamplay) Check_Repairs(server);
		if (Teamplay) Check_Messages();
		if ((Teamplay || Economy) && check_respawn) {
			const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
				std::chrono::steady_clock::now().time_since_epoch()).count();
			for (auto *node = GameObjManager::Get_Smart_Game_Obj_List()->Head(); node; node = node->Next()) {
				auto *vehicle = node->Data()->As_VehicleGameObj();
				auto *driver = vehicle ? vehicle->Get_Driver() : nullptr;
				if (!driver || driver->Get_Control_Owner() >= -1) continue;
				Vector3 pos;
				vehicle->Get_Position(&pos);
				auto *viewer = !check_respawn ? nullptr : cPlayerManager::Find_Player(L"PS Vita");
				auto *human = viewer ? viewer->Get_GameObj() : nullptr;
				int peer = viewer ? viewer->Get_Id() : -1;
				Vector3 eye = pos;
				if (human) human->Get_Position(&eye);
				printf("a31.bot_driver frame=%u team=%d vehicle=%d owner=%d seat=%d active=%d pos=%.1f,%.1f,%.1f "
					"distance=%.1f imports=%d priority=%.3f rate=%d dormant=%d ms=%lld bytes=%u\n",
					Frames, driver->Get_Player_Type(), vehicle->Get_ID(), driver->Get_Control_Owner(),
					driver->Get_Vehicle() == vehicle, !driver->In_Transition(), pos.X, pos.Y, pos.Z,
					human ? (pos - eye).Length() : -1, vehicle->Get_Import_State_Count(),
					server && peer > 0 ? vehicle->Get_Cached_Priority_2(peer) : 0.0f,
					server && peer > 0 ? vehicle->Get_Update_Rate(peer) : 0, vehicle->Is_Hibernating(),
					static_cast<long long>(ms), unsigned(vehicle->Get_Frequent_Update_Export_Size()));
			}
		}
		int count = 0, sides[2] = {}, bodies = 0, orders = 0, moved = 0;
		int driving[2] = {}, activeClasses[2] = {}, paid[2] = {};
		unsigned preset[2][RenegadeMatchBots::MaxExtra] = {};
		int ids[RenegadeMatchBots::MaxExtra] = {};
		for (auto *node = cPlayerManager::Get_Player_Object_List()->Head(); node; node = node->Next()) {
			cPlayer *p = node->Data();
			if (p->Is_Human() || !p->Get_Is_Active().Is_True()) continue;
			if (count >= expected || p->Get_Id() >= -1 || p->Get_Id() <= cPlayer::INVALID_ID ||
				p->Get_Player_Type() < 0 || p->Get_Player_Type() > 1) {
				Valid = false;
				return;
			}
			for (int i = 0; i < count; ++i) if (p->Get_Id() == ids[i]) Valid = false;
			ids[count++] = p->Get_Id();
			++sides[p->Get_Player_Type()];
			const int mask = 1 << p->Get_Player_Type();
			auto *b = GameObjManager::Find_Soldier_Of_Client_ID(p->Get_Id());
			if (!b) continue;
			if (server && RenegadeMatchBots::Session::Body(*p) != b) Valid = false;
			++bodies;
			if (server && !b->Is_Dead() && !b->Is_Delete_Pending()) {
				++Alive;
				auto *ai = b->Get_Innate_Observer();
				int timers = ai ? b->Diagnostic_Observer_Timers(ai->Get_ID()) : 0;
				if (!timers) ++MissingTimers;
				if (timers > 1) ++ExtraTimers;
			}
			if (b->Get_Action() && b->Get_Action()->Is_Acting()) ++orders;
			Vector3 pos;
			b->Get_Position(&pos);
			if (!std::isfinite(pos.X) || !std::isfinite(pos.Y) || !std::isfinite(pos.Z)) Valid = false;
			// The player list can be reordered when a body is replaced.
			int slot = 0;
			while (slot < expected && Tracks[slot].Player && Tracks[slot].Player != p->Get_Id()) ++slot;
			if (slot == expected) { Valid = false; return; }
			auto &track = Tracks[slot];
			if (track.Body != b->Get_ID() || track.Team != p->Get_Player_Type()) {
				track = Track{};
				track.Player = p->Get_Id();
				track.Team = p->Get_Player_Type();
				track.Body = b->Get_ID();
				track.Start = pos;
				track.Money = p->Get_Money();
				track.Score = p->Get_Score();
			}
			if (RouteTest && server && b->Get_Action() && b->Get_Action()->Is_Acting() && !b->Get_Vehicle()) {
				const auto &a = b->Get_Action()->Get_Parameters();
				for (int i = track.Team; i < 4; i += 2) {
					const unsigned mask = 1u << i;
					if (!(Markers & mask) || a.ActionID != (i < 2 ? 23013 : 23016)) continue;
					int target = i;
					if ((a.MoveLocation - Targets[target]).Length2() > 0.01f) target = i ^ 2;
					if ((a.MoveLocation - Targets[target]).Length2() > 0.01f) continue;
					Ordered |= mask;
					const float distance = (pos - Targets[target]).Length();
					float &from = track.From[i][target == i ? 0 : 1];
					if (!from) from = distance;
					if (distance + 1 < from) Approached |= mask;
				}
			}
			if ((pos - track.Start).Length2() > 9) ++moved;
			if (!Teamplay && !p->Get_Score() && !track.Score && p->Get_Money() > track.Money)
				Earned |= mask;
			if (Teamplay || Economy) {
				if (Teamplay && server && Healed[track.Team] && p->Get_Score() > track.Score &&
					b->Get_Action() && b->Get_Action()->Is_Acting()) {
					const auto &action = b->Get_Action()->Get_Parameters();
					auto *tool = b->Get_Weapon();
					auto *ammo = tool && tool->Get_Definition() ?
						WeaponManager::Find_Ammo_Definition(tool->Get_Definition()->PrimaryAmmoDefID) : nullptr;
					if (ammo && (pos - action.AttackLocation).Length2() <= tool->Get_Range() * tool->Get_Range() &&
						Healed[track.Team]->Is_Repair(OffenseObjectClass(ammo->Damage, ammo->Warhead, b))) Served |= mask;
				}
				auto *classes = PurchaseSettingsDefClass::Find_Definition(PurchaseSettingsDefClass::TYPE_CLASSES,
					p->Get_Player_Type() == PLAYERTYPE_GDI ? PurchaseSettingsDefClass::TEAM_GDI :
					PurchaseSettingsDefClass::TEAM_NOD);
				if (classes && classes->Get_Cost(9) > 0 && classes->Get_Definition(9) &&
					unsigned(classes->Get_Definition(9)) == b->Get_Definition().Get_ID()) Upgraded |= mask;
				if (Economy && classes && track.Money > p->Get_Money()) {
					for (int i = 0; i < 10; ++i)
						if (classes->Get_Cost(i) > 0 && classes->Get_Definition(i) &&
							unsigned(classes->Get_Definition(i)) == b->Get_Definition().Get_ID()) Paid |= mask;
				}
				auto *v = b->Get_Vehicle();
				if (server && !v && !b->Is_Dead() && !b->Is_Delete_Pending()) {
					int &n = activeClasses[track.Team];
					const unsigned id = b->Get_Definition().Get_ID();
					int i = 0;
					while (i < n && preset[track.Team][i] != id) ++i;
					if (i == n) preset[track.Team][n++] = id;
					if (classes) for (i = 0; i < 10; ++i) {
						if (classes->Get_Cost(i) > 0 && unsigned(classes->Get_Definition(i)) == id) {
							++paid[track.Team];
							break;
						}
					}
				}
				if (v && v->Get_Driver() == b && !v->Is_Delete_Pending() && !b->In_Transition()) {
					++driving[track.Team];
					Vector3 current;
					v->Get_Position(&current);
					if (track.Vehicle != v->Get_ID()) {
						track.Vehicle = v->Get_ID();
						track.Boarded = current;
						track.Close = track.Slow = 0;
					}
					if (server) {
						auto *mount = v->Get_Actual_Gunner() == b ? v->Get_Weapon() : nullptr;
						if (mount && mount->Get_Definition() && !b->Is_Dead() && !b->Is_Delete_Pending()) {
							const int fired = track.Sample.Observe(Frames, 30, track.Body, track.Vehicle,
								mount->Get_ID(), mount->Get_Total_Rounds_Fired());
							if (fired) {
								Shots[track.Team] += fired;
								Fired[track.Team] |= 1u << slot;
							}
						}
						auto *base = BaseControllerClass::Find_Base(track.Team);
						auto *truck = base ? base->Get_Harvester_Vehicle() : nullptr;
						// Passing at normal speed is different from blocking the truck.
						bool near = false, slow = false;
						if (truck && !truck->Is_Delete_Pending() && truck != v) {
							Vector3 center;
							truck->Get_Position(&center);
							near = (center - current).Length2() < 8 * 8;
							const bool same = track.Truck == truck->Get_ID() && Frames - track.LastDrive == 30;
							if (!same) track.Close = track.Slow = 0;
							slow = near && track.Close && (current - track.PriorCar).Length2() < 1 &&
								(center - track.PriorTruck).Length2() < 1;
							track.PriorCar = current;
							track.PriorTruck = center;
							track.LastDrive = Frames;
							track.Truck = truck->Get_ID();
						}
						track.Close = near ? track.Close + 1 : 0;
						track.Slow = slow ? track.Slow + 1 : 0;
						if (track.Close > LongestClose) LongestClose = track.Close;
						if (track.Slow > LongestSlow) LongestSlow = track.Slow;
					}
					if ((current - track.Boarded).Length2() > 100) Drove |= mask;
				} else track.Vehicle = 0;
			}
			track.Money = p->Get_Money();
			track.Score = p->Get_Score();
			// On loopback only, detach one AI body and check that cGod
			// creates a new one for the same player without adding a slot.
			if (check_respawn && !Economy && server && Frames >= 900 && !Removed) {
				Removed = p->Get_Id();
				OldBody = b->Get_ID();
				cNetwork::Delete_Player_Objects(Removed);
			} else if (Removed == p->Get_Id() && OldBody != b->Get_ID()) Replaced = true;
		}
		for (int team = 0; team < 2; ++team) {
			if (driving[team] > Drivers[team]) Drivers[team] = driving[team];
			if (activeClasses[team] > Classes[team]) Classes[team] = activeClasses[team];
			if (paid[team] > PaidBodies[team]) PaidBodies[team] = paid[team];
		}
		if (moved > Moved) Moved = moved;
		if (count == expected && bodies == expected && (expected == 1 || (sides[0] && sides[1]))) Full = true;
		if (orders) Acting = true;
		if (!server && RenegadeMatchBots::Session::Active()) Valid = false;
		if (Frames % 120 == 0) {
			printf("a31.bots frame=%u active=%d nod=%d gdi=%d bodies=%d actions=%d moved=%d\n",
				Frames, count, sides[0], sides[1], bodies, orders, moved);
		}
	}

	bool Passed(bool server, bool check_respawn = false) const
	{
		if (!Expected) {
			printf("a31.bots_disabled=%s\n", Valid && Frames >= 30 ? "PASS" : "FAIL");
			return Valid && Frames >= 30;
		}
		bool ok = Valid && Full && Moved > 0 && (!server || (Acting && (!check_respawn || Economy || Replaced)));
		if (server) {
			ok = ok && Alive && !MissingTimers && !ExtraTimers;
			printf("a31.bot_innate active=%u missing=%u multiple=%u\n", Alive, MissingTimers, ExtraTimers);
		}
		if (server && (Teamplay || Economy)) {
			printf("a31.bot_roles drivers=%d/%d classes=%d/%d paid=%d/%d fired=%u/%u shots=%u/%u close=%d slow=%d\n",
				Drivers[0], Drivers[1], Classes[0], Classes[1], PaidBodies[0], PaidBodies[1],
				Fired[0], Fired[1], Shots[0], Shots[1], LongestClose, LongestSlow);
		}
		if (RouteTest) {
			const bool routes = Markers == 15 && Ordered == 15 && Approached == 15;
			printf("a31.bot_routes=%s markers=%u orders=%u approached=%u\n",
				routes ? "PASS" : "FAIL", Markers, Ordered, Approached);
			ok = ok && routes;
		}
		if (RadioTest) {
			ok = ok && Sent == 4 && Replies >= 2 && Replies + Refused <= Sent && EscortMoves > 0;
			printf("a31.bot_radio=%s sent=%d yes=%d no=%d escorts=%d\n", ok ? "PASS" : "FAIL",
				Sent, Replies, Refused, EscortMoves);
		}
		if (Economy) {
			ok = ok && Drove == 3 && Earned == 3 && (!server || Paid == 3);
			printf("a31.bot_economy=%s earned=%d paid=%d drove=%d moved=%d\n",
				ok ? "PASS" : "FAIL", Earned, Paid, Drove, Moved);
		}
		if (Teamplay) {
			ok = ok && Moved * 4 >= Expected * 3 && Upgraded == 3 && Repaired == (Multiple ? 15 : 3) && Drove == 3;
			if (server) {
				ok = ok && Served == 3;
				printf("a31.bot_repair_contribution=%d\n", Served);
			}
			if (!server || !check_respawn) ok = ok && Focus && Response && Calls <= (Multiple ? 9 : 5);
			printf("a31.bot_teamplay=%s upgraded=%d repaired=%d drove=%d moved=%d calls=%d focus=%d response=%d\n",
				ok ? "PASS" : "FAIL", Upgraded, Repaired, Drove, Moved, Calls, Focus, Response);
		}
		if (server && check_respawn && !Economy) printf("a31.bots_body_replaced=%d\n", Replaced);
		if (check_respawn && !Teamplay) printf("a31.bot_income_without_score=%d\n", Earned);
		printf("a31.bots_%s=%s full=%d valid=%d orders=%d moved=%d\n",
			server ? "server" : "client", ok ? "PASS" : "FAIL", Full, Valid, Acting, Moved);
		return ok;
	}

private:
	// The optional local fixture starts on an intact two-base map with 400
	// credits and at least four bots per team. Only this host test creates
	// the damage. Everything after that must come from normal simulation.
	// The longer "multi" case damages two assets per side simultaneously.
	void Check_Repairs(bool server)
	{
		Healed[0] = Healed[1] = nullptr;
		for (auto *n = GameObjManager::Get_Building_Game_Obj_List()->Head(); n; n = n->Next()) {
			auto *b = n->Data();
			const int side = b->Get_Player_Type();
			const auto kind = b->Get_Definition().Get_Type();
			if (side < 0 || side > 1 || (kind != BuildingConstants::TYPE_VEHICLE_FACTORY &&
				(!Multiple || kind != BuildingConstants::TYPE_REFINERY))) continue;
			const bool second = kind == BuildingConstants::TYPE_REFINERY;
			const int index = second ? side + 2 : side;
			auto *d = b->Get_Defense_Object();
			if (server && Frames == 1200 && !b->Is_Destroyed() && d->Get_Health() > 0) {
				// Earlier crossfire can already have nicked the building.
				// Always require the full test loss. Never heal it here.
				const float loss = second ? 0.45f : 0.65f;
				const float before = d->Get_Health();
				if (before > loss * d->Get_Health_Max()) b->Set_Normalized_Health(loss);
				const float after = d->Get_Health();
				if (after > 0 && after <= loss * d->Get_Health_Max() && after <= before)
					Damaged[index] = b->Get_ID();
				printf("a31.repair_target slot=%d id=%d before=%.3f after=%.3f max=%.3f\n",
					index, Damaged[index], before, after, d->Get_Health_Max());
			} else if (!server && d->Get_Health() > 0 && d->Get_Health() < 0.8f * d->Get_Health_Max()) {
				Damaged[index] = b->Get_ID();
			} else if (Damaged[index] == b->Get_ID() && !b->Is_Destroyed() &&
				d->Get_Health() == d->Get_Health_Max()) Repaired |= 1 << index;
			if (Damaged[index] == b->Get_ID() && Previous[index] > 0 &&
				d->Get_Health() > Previous[index]) Healed[side] = d;
			Previous[index] = d->Get_Health();
		}
	}

	// Attach real TT markers to existing stationary objects in the test
	// world only. Observe the resulting host orders and a closing distance
	// to each marker separately. Retail files stay untouched.
	bool Placed = false;
	bool RouteTest = getenv("A31_HOST_BOT_ROUTES") != nullptr;
	Vector3 Targets[4] = {Vector3(0,0,0), Vector3(0,0,0), Vector3(0,0,0), Vector3(0,0,0)};
	unsigned Markers = 0, Ordered = 0, Approached = 0;
	// Pick open ground near each landmark. A purchase terminal can be
	// embedded in a wall and cannot double as a walkable patrol point.
	PhysicalGameObj *Make_Point(Vector3 &target, SoldierGameObj &walker)
	{
		auto *nav = PathfindClass::Get_Instance();
		if (!nav || !nav->Does_Pathfind_Data_Exist()) return nullptr;
		DynamicVectorClass<PathfindSectorClass *> sectors;
		nav->Collect_Sectors(sectors, AABoxClass(target, Vector3(24,24,5)));
		// A large sector can still be isolated. Verify a foot path from
		// the actual team's spawn before creating either marker.
		auto *body = walker.Peek_Human_Phys();
		if (!body) return nullptr;
		Vector3 start;
		walker.Get_Position(&start);
		PathObjectClass path;
		path.Initialize(*body);
		path.Set_Max_Speed(walker.Get_Max_Speed());
		path.Set_Turn_Radius(0);
		path.Set_Flag(PathObjectClass::IS_VEHICLE, false);
		path.Set_Key_Ring(walker.Get_Key_Ring());
		auto *solve = new PathSolveClass;
		solve->Set_Path_Object(path);
		float best = 24 * 24;
		Vector3 chosen = target;
		for (int i = 0; i < sectors.Count(); ++i) {
			auto *sector = sectors[i];
			if (!sector->Is_Valid() || sector->As_PathfindWaypathSectorClass() ||
				sector->Get_Portal_Count() < 2) continue;
			const auto &box = sector->Get_Bounding_Box();
			if (box.Extent.X < 2 || box.Extent.Y < 2) continue;
			Vector3 p = box.Center;
			p.Z -= box.Extent.Z - 0.35f;
			float d = (p - target).Length2();
			if (d >= best || !nav->Find_Sector(p)) continue;
			if (solve->Reset(start, p, 2.0f) != PathSolveClass::THINKING) continue;
			solve->Process_Initial_Sector();
			auto state = solve->Timestep(250);
			solve->Unlink_Pathfind_Hooks();
			if (state != PathSolveClass::SOLVED_PATH) continue;
			best = d;
			chosen = p;
		}
		solve->Release_Ref();
		if (best >= 24 * 24) {
			std::printf("a31.bot_marker=unreachable candidates=%d start=%.1f,%.1f,%.1f\n",
				sectors.Count(), start.X, start.Y, start.Z);
			return nullptr;
		}
		auto *point = ObjectLibraryManager::Create_Object("Invisible_Object");
		if (!point) return nullptr;
		Matrix3D tm(true);
		tm.Set_Translation(chosen);
		point->Set_Transform(tm);
		point->Start_Observers();
		point->Get_Position(&target);
		return point;
	}

	void Place_Points()
	{
		for (int side = 0; side < 2; ++side) {
			bool found = false;
			float spread = 0;
			for (auto *n = GameObjManager::Get_Game_Obj_List()->Head(); n; n = n->Next()) {
				auto *physical = n->Data()->As_PhysicalGameObj();
				auto *zone = physical ? physical->As_SimpleGameObj() : nullptr;
				if (!zone || zone->Is_Delete_Pending()) continue;
				auto team = zone->Get_Definition().Get_Player_Terminal_Type();
				if (team != (side == PLAYERTYPE_NOD ? PlayerTerminalClass::TYPE_NOD :
					PlayerTerminalClass::TYPE_GDI)) continue;
				Vector3 pos;
				zone->Get_Position(&pos);
				if (!found) {
					Targets[side] = pos;
					found = true;
				}
				const float d = (pos - Targets[side]).Length2();
				if (d > spread) {
					spread = d;
					Targets[side + 2] = pos;
				}
			}
			if (spread < 400) continue;
			PhysicalGameObj *first = nullptr, *last = nullptr;
			// A single spawn can be disconnected from the rest of the team.
			for (auto *node = cPlayerManager::Get_Player_Object_List()->Head(); node; node = node->Next()) {
				auto *p = node->Data();
				if (p->Is_Human() || p->Get_Player_Type() != side) continue;
				auto *walker = GameObjManager::Find_Soldier_Of_Client_ID(p->Get_Id());
				if (!walker) continue;
				if (!first) first = Make_Point(Targets[side], *walker);
				if (!last) last = Make_Point(Targets[side + 2], *walker);
				if (first && last) break;
			}
			if (!first || !last || (Targets[side] - Targets[side + 2]).Length2() < 400) continue;
			for (int kind = 0; kind < 2; ++kind) {
				unsigned attached = 0;
				for (int step = 0; step < 2; ++step) {
					auto *zone = kind == step ? first : last;
					auto *script = ScriptManager::Create_Script(kind ? "MS_AI_Patrol_Point" : "MS_AI_Rally_Point");
					if (!script) continue;
					char params[24];
					snprintf(params, sizeof(params), "%d,2,%d,1", side, step);
					script->Set_Parameters_String(params);
					zone->Add_Observer(script);
					++attached;
				}
				if (attached == 2) Markers |= 1u << (side + kind * 2);
			}
		}
	}

	// Send real team events on the local listen server. Test the recipient's
	// movement and the reply reaching the original message window separately.
	bool RadioTest = getenv("A31_HOST_BOT_RADIO") != nullptr;
	int RadioLines = 0, Replies = 0, Sent = 0, EscortMoves = 0, Refused = 0;
	void Check_Radio()
	{
		using namespace RenegadeMatchBots::Radio;
		auto *human = cNetwork::Get_My_Player_Object();
		auto *window = CombatManager::Get_Message_Window();
		auto *settings = CNCModeSettingsDef::Get_Instance();
		if (!human || !window || !settings || !human->Get_GameObj()) return;
		const int team = human->Get_Player_Type();
		if (Frames == 900 || Frames == 1560 || Frames == 2160 || Frames == 2880) {
			const int command = Frames == 900 ? FollowMe : Frames == 2160 ? CoverMe : StandClear;
			const int message = settings->Get_Radio_Command(command);
			printf("a31.radio_request frame=%u team=%d command=%d text=%d\n", Frames, team, command, message);
			if (!message) { Valid = false; return; }
			(new CSAnnouncement)->Init(team, message, ANNOUNCEMENT_TEAM, command);
			++Sent;
		}
		if (!Sent) { RadioLines = window->Get_Log_Count(); return; }
		Vector3 leader;
		human->Get_GameObj()->Get_Position(&leader);
		if (RadioLines > window->Get_Log_Count()) RadioLines = 0;
		auto *yes = TranslateDBClass::Find_Object(settings->Get_Radio_Command(Affirmative));
		auto *no = TranslateDBClass::Find_Object(settings->Get_Radio_Command(Negative));
		if (!yes || !no) { Valid = false; return; }
		for (auto *n = cPlayerManager::Get_Player_Object_List()->Head(); n; n = n->Next()) {
			auto *p = n->Data();
			if (p->Is_Human() || !p->Get_Is_Active().Is_True()) continue;
			auto *body = RenegadeMatchBots::Session::Body(*p);
			const bool teammate = p->Get_Player_Type() == team;
			if (teammate && body && (Sent == 1 || Sent == 3)) {
				auto *action = body->Get_Action();
				if (action && action->Is_Acting()) {
					auto &params = action->Get_Parameters();
					if (params.ActionID == 23016 && (params.MoveLocation - leader).Length2() < 0.1f)
						++EscortMoves;
				}
			}
			WideStringClass positive, negative;
			positive.Format(L"%ls: %ls", static_cast<const WCHAR *>(p->Get_Name()), static_cast<const WCHAR *>(yes->Get_String()));
			negative.Format(L"%ls: %ls", static_cast<const WCHAR *>(p->Get_Name()), static_cast<const WCHAR *>(no->Get_String()));
			for (int i = RadioLines; i < window->Get_Log_Count(); ++i) {
				const auto &actual = window->Get_Log_Entry(i);
				const bool accepted = positive == actual;
				if (!accepted && !(negative == actual)) continue;
				if (!teammate) Valid = false;
				printf("a31.radio_reply frame=%u friendly=%u accepted=%u\n", Frames, unsigned(teammate), unsigned(accepted));
				if (accepted) ++Replies;
				else ++Refused;
			}
		}
		RadioLines = window->Get_Log_Count();
	}

	void Check_Messages()
	{
		if (!cNetwork::I_Am_Client()) return;
		auto *window = CombatManager::Get_Message_Window();
		auto *human = cNetwork::Get_My_Player_Object();
		if (!window || !human) return;
		if (Lines > window->Get_Log_Count()) Lines = 0;
		while (Lines < window->Get_Log_Count()) {
			WideStringClass entry(window->Get_Log_Entry(Lines++));
			StringClass line;
			entry.Convert_To(line);
			const char *text = line.Peek_Buffer();
			const char *call = strstr(text, ": [Bot] ");
			if (!call) continue;
			bool friendly = false;
			for (auto *n = cPlayerManager::Get_Player_Object_List()->Head(); n; n = n->Next()) {
				auto *p = n->Data();
				if (p->Is_Human() || !p->Get_Is_Active().Is_True()) continue;
				StringClass name;
				p->Get_Name().Convert_To(name);
				if (name.Get_Length() == call - text && !strncmp(text, name.Peek_Buffer(), call - text))
					friendly = p->Get_Player_Type() == human->Get_Player_Type();
			}
			if (!friendly) Valid = false;
			if (strstr(call, "Attacking their") || strstr(call, "Moving to attack their")) ++Focus;
			if (strstr(call, "Help defend our") || strstr(call, "Repairing our") ||
				strstr(call, "Going to repair our")) ++Response;
			++Calls;
		}
	}

	struct Track {
		int Player = 0, Team = -1, Body = 0, Vehicle = 0, Truck = 0;
		int Close = 0, Slow = 0;
		unsigned LastDrive = 0;
		Vector3 PriorCar{0,0,0}, PriorTruck{0,0,0};
		RenegadeMatchBots::DriverSample Sample;
		float Money = 0, Score = 0;
		float From[4][2] = {};
		Vector3 Start{0,0,0}, Boarded{0,0,0};
	};
	bool Multiple = Multiple_Targets();
	bool Teamplay = getenv("A31_HOST_BOT_TEAMPLAY") != nullptr;
	bool Economy = getenv("A31_HOST_BOT_ECONOMY") != nullptr;
	DefenseObjectClass *Healed[2] = {};
	float Previous[4] = {};
	int Served = 0, Paid = 0;
	int Drivers[2] = {}, Classes[2] = {}, PaidBodies[2] = {}, LongestClose = 0, LongestSlow = 0;
	unsigned Fired[2] = {}, Shots[2] = {};
	int Damaged[4] = {}, Repaired = 0, Upgraded = 0, Drove = 0, Expected = 0;
	int Lines = 0, Calls = 0, Focus = 0, Response = 0, Earned = 0;
	Track Tracks[RenegadeMatchBots::MaxExtra];
	unsigned Frames = 0, Alive = 0, MissingTimers = 0, ExtraTimers = 0;
	int Moved = 0;
	int Removed = 0, OldBody = 0;
	bool Replaced = false;
	bool Valid = true, Full = false, Acting = false;
};
#endif

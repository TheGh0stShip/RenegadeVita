#ifndef RENEGADE_HOST_MATCH_BOT_PROBE_H
#define RENEGADE_HOST_MATCH_BOT_PROBE_H

#include "renegade_match_bots.h"
#include "playermanager.h"
#include "connect.h"
#include "gameobjmanager.h"
#include "soldier.h"
#include "action.h"
#include "building.h"
#include "messagewindow.h"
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

	void Tick(int expected, bool server, bool check_respawn = false)
	{
		if (++Frames % 30) return;
		if (!expected) {
			for (auto *node = cPlayerManager::Get_Player_Object_List()->Head(); node; node = node->Next())
				if (!node->Data()->Is_Human() && node->Data()->Get_Is_Active().Is_True()) Valid = false;
			return;
		}
		Expected = expected;
		if (server && (!cNetwork::PServerConnection || cNetwork::PServerConnection->Get_Max_RHost() != 1 ||
			The_Game()->Get_Max_Players() != 1 + expected)) Valid = false;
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
				if (v && v->Get_Driver() == b && !b->In_Transition()) {
					Vector3 current;
					v->Get_Position(&current);
					if (track.Vehicle != v->Get_ID()) {
						track.Vehicle = v->Get_ID();
						track.Boarded = current;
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
			if (server && Frames == 1200 && d->Get_Health() == d->Get_Health_Max()) {
				b->Set_Normalized_Health(second ? 0.45f : 0.65f);
				if (d->Get_Health() < d->Get_Health_Max()) Damaged[index] = b->Get_ID();
			} else if (!server && d->Get_Health() > 0 && d->Get_Health() < 0.8f * d->Get_Health_Max()) {
				Damaged[index] = b->Get_ID();
			} else if (Damaged[index] == b->Get_ID() && !b->Is_Destroyed() &&
				d->Get_Health() == d->Get_Health_Max()) Repaired |= 1 << index;
			if (Damaged[index] == b->Get_ID() && Previous[index] > 0 &&
				d->Get_Health() > Previous[index]) Healed[side] = d;
			Previous[index] = d->Get_Health();
		}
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
			if (strstr(call, "Attacking their")) ++Focus;
			if (strstr(call, "Help defend our") || strstr(call, "Repairing our")) ++Response;
			++Calls;
		}
	}

	struct Track {
		int Player = 0, Team = -1, Body = 0, Vehicle = 0;
		float Money = 0, Score = 0;
		Vector3 Start{0,0,0}, Boarded{0,0,0};
	};
	bool Multiple = Multiple_Targets();
	bool Teamplay = getenv("A31_HOST_BOT_TEAMPLAY") != nullptr;
	bool Economy = getenv("A31_HOST_BOT_ECONOMY") != nullptr;
	DefenseObjectClass *Healed[2] = {};
	float Previous[4] = {};
	int Served = 0, Paid = 0;
	int Damaged[4] = {}, Repaired = 0, Upgraded = 0, Drove = 0, Expected = 0;
	int Lines = 0, Calls = 0, Focus = 0, Response = 0, Earned = 0;
	Track Tracks[RenegadeMatchBots::MaxExtra];
	unsigned Frames = 0;
	int Moved = 0;
	int Removed = 0, OldBody = 0;
	bool Replaced = false;
	bool Valid = true, Full = false, Acting = false;
};
#endif

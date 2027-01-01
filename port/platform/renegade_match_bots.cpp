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

namespace RenegadeMatchBots {
Session *Session::Host = nullptr;

Session::~Session()
{
	if (Host == this) Host = nullptr;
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

static void Advance(SoldierGameObj &soldier)
{
	const int team = soldier.Get_Player_Type();
	auto *action = soldier.Get_Action();
	// Same priority as the original Skirmish patrol. Innate reactions,
	// including taking cover and fighting, take precedence over marching.
	if ((team != PLAYERTYPE_NOD && team != PLAYERTYPE_GDI) || !action || soldier.Get_Defense_Object()->Get_Health() <= 0 ||
		(action->Is_Acting() && action->Get_Parameters().Priority >= 35)) return;
	const Matrix3D destination = SpawnManager::Get_Multiplayer_Spawn_Location(1 - team, &soldier);
	ActionParamsStruct order;
	order.Set_Basic(-1L, 35, 23013);
	order.Set_Movement(destination.Get_Translation(), 1.0f, 16.0f);
	action->Goto(order);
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
	Advance(soldier);
}

void Session::Think()
{
	if (The_Game()->IsIntermission.Is_True()) return;
	const float now = TimeManager::Get_Total_Seconds();
	if (now < LastTick) NextJoin = NextOrder = 0;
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
		// Revisit one idle player at a time, roughly once per four seconds.
		NextOrder = now + 4.0f / Count;
		Cursor = Cursor + 1 < bots ? Cursor + 1 : 0;
		if (human && review) {
			if (SoldierGameObj *body = Body(*review)) Advance(*body);
		}
	}
}
}

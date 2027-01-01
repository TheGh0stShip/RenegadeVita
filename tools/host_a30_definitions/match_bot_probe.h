#ifndef RENEGADE_HOST_MATCH_BOT_PROBE_H
#define RENEGADE_HOST_MATCH_BOT_PROBE_H

#include "renegade_match_bots.h"
#include "playermanager.h"
#include "connect.h"
#include "gameobjmanager.h"
#include "soldier.h"
#include "action.h"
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

	void Tick(int expected, bool server, bool check_respawn = false)
	{
		if (!expected || ++Frames % 30) return;
		if (server && (!cNetwork::PServerConnection || cNetwork::PServerConnection->Get_Max_RHost() != 1 ||
			The_Game()->Get_Max_Players() != 1 + expected)) Valid = false;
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
			auto *b = GameObjManager::Find_Soldier_Of_Client_ID(p->Get_Id());
			if (!b) continue;
			if (server && RenegadeMatchBots::Session::Body(*p) != b) Valid = false;
			++bodies;
			if (b->Get_Action() && b->Get_Action()->Is_Acting()) ++orders;
			Vector3 pos;
			b->Get_Position(&pos);
			auto &track = Tracks[count - 1];
			if (track.Body != b->Get_ID()) {
				track.Body = b->Get_ID();
				track.Start = pos;
			}
			if ((pos - track.Start).Length2() > 9) ++moved;
			// On loopback only, detach one AI body and check that cGod
			// creates a new one for the same player without adding a slot.
			if (check_respawn && server && Frames >= 900 && !Removed) {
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
		const bool ok = Valid && Full && (!server || (Acting && Moved > 0 && (!check_respawn || Replaced)));
		if (server && check_respawn) printf("a31.bots_body_replaced=%d\n", Replaced);
		printf("a31.bots_%s=%s full=%d valid=%d orders=%d moved=%d\n",
			server ? "server" : "client", ok ? "PASS" : "FAIL", Full, Valid, Acting, Moved);
		return ok;
	}

private:
	struct Track {
		int Body = 0;
		Vector3 Start;
	};
	Track Tracks[RenegadeMatchBots::MaxExtra];
	unsigned Frames = 0;
	int Moved = 0;
	int Removed = 0, OldBody = 0;
	bool Replaced = false;
	bool Valid = true, Full = false, Acting = false;
};
#endif

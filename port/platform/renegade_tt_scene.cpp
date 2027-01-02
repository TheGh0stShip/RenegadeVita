#include "renegade_tt_scene.h"
#include "gameobjmanager.h"
#include "physicalgameobj.h"
#include "animcontrol.h"
#include "cinematicgameobj.h"
#include "dynamicanimphys.h"
#include "combat.h"
#include "soldier.h"
#include "messagewindow.h"
#include "widestring.h"

namespace RenegadeScene {
int Nearest(ScriptableGameObj *owner, const char *preset)
{
	auto *host = owner ? owner->As_PhysicalGameObj() : nullptr;
	if (!host || !preset || !*preset) return 0;
	Vector3 origin;
	host->Get_Position(&origin);
	float best = 0;
	int id = 0;
	for (auto *n = GameObjManager::Get_Game_Obj_List()->Head(); n; n = n->Next()) {
		auto *obj = n->Data()->As_PhysicalGameObj();
		if (!obj || obj->Is_Delete_Pending() || stricmp(obj->Get_Definition().Get_Name(), preset)) continue;
		Vector3 p;
		obj->Get_Position(&p);
		const float d = (origin - p).Length2();
		if (!id || d < best) {
			id = obj->Get_ID();
			best = d;
		}
	}
	return id;
}

static DynamicAnimPhysClass *Cinematic(PhysicalGameObj *obj)
{
	auto *physical = obj && obj->As_CinematicGameObj() ? obj->Peek_Physical_Object() : nullptr;
	return physical ? physical->As_DynamicAnimPhysClass() : nullptr;
}

float Frame(ScriptableGameObj *obj)
{
	auto *body = obj ? obj->As_PhysicalGameObj() : nullptr;
	if (auto *cine = Cinematic(body)) return cine->Get_Animation_Manager().Get_Current_Frame();
	auto *anim = body ? body->Get_Anim_Control() : nullptr;
	return anim ? anim->Get_Current_Frame() : 0;
}

void Stop(ScriptableGameObj *obj)
{
	auto *body = obj ? obj->As_PhysicalGameObj() : nullptr;
	if (!body) return;
	if (auto *cine = Cinematic(body)) {
		auto &mgr = cine->Get_Animation_Manager();
		mgr.Set_Target_Frame(mgr.Get_Current_Frame());
		mgr.Set_Animation_Mode(AnimCollisionManagerClass::ANIMATE_TARGET);
	} else if (auto *anim = body->Get_Anim_Control()) {
		anim->Set_Mode(ANIM_MODE_STOP, anim->Get_Current_Frame());
	} else return;
	body->Set_Object_Dirty_Bit(NetworkObjectClass::BIT_RARE, true);
}

void Message(const char *text, int team, int red, int green, int blue)
{
	if (!text || !*text || (team != 2 && (!COMBAT_STAR || COMBAT_STAR->Get_Player_Type() != team))) return;
	auto *window = CombatManager::Get_Message_Window();
	if (!window) return;
	auto channel = [](int v) { return v < 0 ? 0.0f : v > 255 ? 1.0f : v / 255.0f; };
	WideStringClass line;
	line.Convert_From(text);
	window->Add_Message(line, Vector3(channel(red),channel(green),channel(blue)));
}
}

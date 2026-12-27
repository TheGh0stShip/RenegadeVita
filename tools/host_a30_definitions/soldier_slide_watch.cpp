#include "soldier_slide_watch.h"

#include "action.h"
#include "animcontrol.h"
#include "combatchunkid.h"
#include "definitionmgr.h"
#include "gameobjmanager.h"
#include "gameobjobserver.h"
#include "hanim.h"
#include "globalsettings.h"
#include "humanphys.h"
#include "humanstate.h"
#include "phys.h"
#include "rendobj.h"
#include "smartgameobj.h"
#include "soldier.h"
#include "timemgr.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#include <map>
#include <set>
#include <string>

#define SLIDE_LOG(...) (printf("A4 slide watch: " __VA_ARGS__), putchar('\n'))

namespace {

const float SLIDE_SPEED = 0.5f;		// metres per second over the ground
const float TELEPORT_SPEED = 25.0f;	// placed somewhere else, not moved
const unsigned SLIDE_FRAMES = 10;
const unsigned HISTORY = 8;
const float FILM_LAG = 0.35f;		// seconds a film's animation may be off

struct Look {
	float time = 0;
	int state = -1, sub = 0, action = 0;
	bool locked = false;
	char anim[40] = "";
};

struct Watched {
	Vector3 at = Vector3(0, 0, 0);
	bool known = false;
	unsigned seen = 0, frames = 0, history = 0;
	float seconds = 0, metres = 0, fastest = 0;
	bool reported = false;
	Look look[HISTORY];
	char film[40] = "";	// the animation his film gave him last
	// In a film the soldier hangs on a bone and his animation was made for its way,
	// so it has to run at the film's speed: where it should be, and where it is.
	std::string clip;
	float clip_frame = 0, clip_due = 0, clip_lag = 0, clip_worst = 0;
	float clip_seconds = 0;
	bool clip_reported = false;
};

std::map<int, Watched> soldiers;
int trace_id = 0;	// every change of this soldier, or of all in films with -1
unsigned watch_frame = 0, episodes = 0, films_off = 0;
float watch_seconds = 0;

std::string Upper(const char *text)
{
	std::string upper(text);
	for (char &c : upper) if (c >= 'a' && c <= 'z') c -= 'a' - 'A';
	return upper;
}

// The names of the walking set are H_A_<arms><legs>; see the tables in humanstate.cpp.
bool Shows_Legs_Moving(const char *name)
{
	const char *dot = strrchr(name, '.');
	if (dot) name = dot + 1;
	if (strlen(name) == 8 && name[3] == '_') {
		const char legs = name[6] & ~0x20, way = name[7];
		if ((legs == 'A' || legs == 'B' || legs == 'C') && way >= '1' && way <= '6') return true;
		if (legs == 'J' || legs == 'L') return true;	// jumping and landing
	}
	// Some presets walk and run with an animation of their own.
	static std::set<std::string> own;
	if (own.empty()) {
		for (DefinitionClass *def = DefinitionMgrClass::Get_First(CLASSID_GLOBAL_SETTINGS_DEF_HUMAN_ANIM_OVERRIDE, DefinitionMgrClass::ID_CLASS);
			def; def = DefinitionMgrClass::Get_Next(def, CLASSID_GLOBAL_SETTINGS_DEF_HUMAN_ANIM_OVERRIDE, DefinitionMgrClass::ID_CLASS)) {
			const HumanAnimOverrideDef *set = static_cast<HumanAnimOverrideDef *>(def);
			const StringClass *moving[] = { &set->RunEmptyHands, &set->WalkEmptyHands, &set->RunAtChest,
				&set->WalkAtChest, &set->RunAtHip, &set->WalkAtHip };
			for (const StringClass *one : moving) {
				const char *text = one->Peek_Buffer(), *point = strrchr(text, '.');
				own.insert(Upper(point ? point + 1 : text));
			}
		}
		own.insert("-");
	}
	return own.count(Upper(name)) != 0;
}

// Moved by something other than his legs, or not standing on them.
bool Excused(SoldierGameObj *soldier, const char *anim, const char *film)
{
	switch (soldier->Get_Human_State()->Get_State()) {
		case HumanStateClass::UPRIGHT: case HumanStateClass::LAND: case HumanStateClass::ANIMATION:
		case HumanStateClass::WOUNDED: case HumanStateClass::LOITER: case HumanStateClass::LOCKED_ANIMATION:
			break;
		default:
			return true;
	}
	// Far away he sleeps and his animation with him; a visceroid has one for everything.
	if (soldier->Get_Vehicle() || soldier->Is_Hibernating() || soldier->Get_Human_State()->Get_Loiter_Anim_Control()->Get_Skeleton() == 'V') return true;
	// A film carries him and gives him the animation for it.
	if (soldier->Is_Attached_To_An_Object()) return !film[0] || !stricmp(film, anim);
	HumanPhysClass *phys = soldier->Peek_Human_Phys();
	if (!phys || !phys->Is_In_Contact()) return true;
	PhysClass *ground = phys->Peek_Ground_Object();
	return ground && (ground->As_MoveablePhysClass() || ground->As_ElevatorPhysClass());
}

void Print_Report(const char *what, SoldierGameObj *soldier, const Watched &w)
{
	ActionClass *action = soldier->Get_Action();
	const ActionParamsStruct &order = action->Get_Parameters();
	char scripts[160] = "";
	const GameObjObserverList &observers = soldier->Get_Observers();
	for (int i = 0; i < observers.Count(); ++i) {
		const size_t used = strlen(scripts);
		snprintf(scripts + used, sizeof(scripts) - used, "%s%s", used ? "," : "", observers[i]->Get_Name() ? observers[i]->Get_Name() : "?");
	}
	HumanStateClass *human = soldier->Get_Human_State();
	AnimControlClass *control = soldier->Get_Anim_Control();
	SLIDE_LOG("%s t=%.2f id=%d preset=%s model=%s pos=%.2f,%.2f,%.2f frames=%u seconds=%.2f metres=%.2f fastest=%.2f state=%s sub=%d locked=%d "
		"anim=%s at=%.1f%s film=%s action=%d priority=%d active=%d frozen=%d scripts=%s", what, watch_seconds, soldier->Get_ID(),
		soldier->Get_Definition().Get_Name(), soldier->Peek_Model() ? soldier->Peek_Model()->Get_Name() : "-", w.at.X, w.at.Y, w.at.Z, w.frames, w.seconds, w.metres, w.fastest,
		human->Get_State_Name(), human->Get_Sub_State(), human->Is_Locked(), control ? control->Get_Animation_Name() : "-",
		control ? control->Get_Current_Frame() : 0.0f, control && control->Is_Complete() ? " ended" : "", w.film[0] ? w.film : "-", order.ActionID, int(order.Priority),
		action->Is_Active(), GameObjManager::Is_Cinematic_Freeze_Active(), scripts);
}

void Print_History(int id, const Watched &w)
{
	const unsigned first = w.history > HISTORY ? w.history - HISTORY : 0;
	for (unsigned i = first; i < w.history; ++i) {
		const Look &l = w.look[i % HISTORY];
		SLIDE_LOG("  before id=%d t=%.2f state=%d sub=%d locked=%d action=%d anim=%s", id, l.time, l.state, l.sub, l.locked, l.action, l.anim);
	}
}

void Watch(SoldierGameObj *soldier, float seconds)
{
	Watched &w = soldiers[soldier->Get_ID()];
	HumanStateClass *human = soldier->Get_Human_State();
	AnimControlClass *control = soldier->Get_Anim_Control();
	Look now;
	now.time = watch_seconds;
	now.state = human->Get_State();
	now.sub = human->Get_Sub_State();
	now.locked = human->Is_Locked();
	now.action = soldier->Get_Action()->Get_Parameters().ActionID;
	snprintf(now.anim, sizeof(now.anim), "%s", control ? control->Get_Animation_Name() : "-");
	const Look &last = w.look[(w.history - 1) % HISTORY];
	if (!w.history || last.state != now.state || last.sub != now.sub || last.locked != now.locked ||
		last.action != now.action || strcmp(last.anim, now.anim)) {
		w.look[w.history++ % HISTORY] = now;
		if (trace_id == soldier->Get_ID() || (trace_id < 0 && soldier->Is_Attached_To_An_Object()))
			SLIDE_LOG("look t=%.2f id=%d state=%s sub=%d locked=%d action=%d anim=%s", now.time, soldier->Get_ID(),
				human->Get_State_Name(), now.sub, now.locked, now.action, now.anim);
	}

	if (!soldier->Is_Attached_To_An_Object()) w.film[0] = 0;
	else if (now.state == HumanStateClass::ANIMATION) snprintf(w.film, sizeof(w.film), "%s", now.anim);

	Vector3 at;
	soldier->Get_Position(&at);
	const bool followed = w.known && w.seen + 1 == watch_frame;
	const float step = followed ? sqrtf((at.X - w.at.X) * (at.X - w.at.X) + (at.Y - w.at.Y) * (at.Y - w.at.Y)) : 0;
	w.at = at;
	w.known = true;
	w.seen = watch_frame;
	const float speed = step / seconds;
	const bool sliding = followed && speed > SLIDE_SPEED && speed < TELEPORT_SPEED && !Excused(soldier, now.anim, w.film) &&
		!Shows_Legs_Moving(now.anim);
	if (sliding) {
		++w.frames;
		w.seconds += seconds;
		w.metres += step;
		if (speed > w.fastest) w.fastest = speed;
		if (w.frames > SLIDE_FRAMES && !w.reported) {
			w.reported = true;
			++episodes;
			Print_Report("begins", soldier, w);
			Print_History(soldier->Get_ID(), w);
		}
		return;
	}
	if (w.reported) Print_Report("ends", soldier, w);
	w.reported = false;
	w.frames = 0;
	w.seconds = w.metres = w.fastest = 0;
}

void Watch_Film(SoldierGameObj *soldier, float seconds)
{
	Watched &w = soldiers[soldier->Get_ID()];
	AnimControlClass *control = soldier->Get_Anim_Control();
	HAnimClass *anim = control ? control->Peek_Animation() : NULL;
	HumanStateClass *human = soldier->Get_Human_State();
	const float rate = anim ? anim->Get_Frame_Rate() : 0;
	const float frame = control ? control->Get_Current_Frame() : 0;
	const bool on = anim && rate > 0 && soldier->Is_Attached_To_An_Object() && human->Is_Locked();
	const bool goes_on = on && w.clip == control->Get_Animation_Name() && frame >= w.clip_frame;
	if (goes_on && !control->Is_Complete()) {
		w.clip_due += seconds * rate;
		w.clip_seconds += seconds;
		w.clip_lag = (w.clip_due - frame) / rate;
		if (fabsf(w.clip_lag) > fabsf(w.clip_worst)) w.clip_worst = w.clip_lag;
		if (fabsf(w.clip_lag) > FILM_LAG && !w.clip_reported) {
			w.clip_reported = true;
			++films_off;
			SLIDE_LOG("film t=%.2f id=%d preset=%s anim=%s frame=%.1f due=%.1f state=%s sub=%d", watch_seconds, soldier->Get_ID(),
				soldier->Get_Definition().Get_Name(), w.clip.c_str(), frame, w.clip_due, human->Get_State_Name(), human->Get_Sub_State());
		}
	} else if (!goes_on) {
		if (!w.clip.empty() && (w.clip_reported || w.clip_seconds > 3))
			SLIDE_LOG("film clip t=%.2f id=%d preset=%s anim=%s seconds=%.2f lag=%.2f worst=%.2f", watch_seconds, soldier->Get_ID(),
				soldier->Get_Definition().Get_Name(), w.clip.c_str(), w.clip_seconds, w.clip_lag, w.clip_worst);
		w.clip = on ? control->Get_Animation_Name() : "";
		w.clip_due = frame;
		w.clip_seconds = w.clip_lag = w.clip_worst = 0;
		w.clip_reported = false;
	}
	w.clip_frame = frame;
}

}

void Soldier_Slide_Watch_Frame(bool everybody)
{
	const float seconds = TimeManager::Get_Frame_Seconds();
	if (seconds <= 0) return;
	++watch_frame;
	watch_seconds += seconds;
	for (SLNode<BaseGameObj> *node = GameObjManager::Get_Game_Obj_List()->Head(); node; node = node->Next()) {
		PhysicalGameObj *physical = node->Data()->As_PhysicalGameObj();
		SoldierGameObj *soldier = physical ? physical->As_SoldierGameObj() : NULL;
		if (soldier && soldier->Peek_Physical_Object() && (everybody || !soldier->Is_Human_Controlled())) {
			Watch(soldier, seconds);
			Watch_Film(soldier, seconds);
		}
	}
}

void Soldier_Slide_Watch_Trace(int id) { trace_id = id; }

void Soldier_Slide_Watch_End()
{
	SLIDE_LOG("total t=%.1f soldiers=%u episodes=%u films_off=%u", watch_seconds, unsigned(soldiers.size()), episodes, films_off);
	soldiers.clear();
	watch_frame = episodes = films_off = 0;
	watch_seconds = 0;
}

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita

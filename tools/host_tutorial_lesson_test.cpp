// Runs the original tutorial scripts against a small world: objects, events,
// timers and conversations. Built once as the port and once as retail, which
// shows where retail waits for ever and that a normal run is the same in both.
#include <cassert>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <vector>

#include "../staging/scripts/Mission00.cpp"

struct SavedField { int id; std::vector<unsigned char> bytes; };
struct SavedChunk { unsigned id; std::vector<SavedField> fields; };
class ScriptSaver { public: std::vector<SavedChunk> chunks; };
class ScriptLoader {
public:
	explicit ScriptLoader(const ScriptSaver &saved) : chunks(saved.chunks) {}
	const std::vector<SavedChunk> &chunks;
	size_t chunk = 0, field = 0;
};

struct Thing { int id; std::vector<ScriptClass *> scripts; Vector3 position; };
struct Timer { GameObject *object; ScriptClass *script; float due; int id; };
struct Talk { int action; GameObject *monitor; };
struct Shown { float time; int text; };

static std::map<int, Thing> Things;
static std::vector<Timer> Timers;
static std::vector<Talk> Talks;		// started and not yet over
static std::vector<Shown> Hints;
static std::vector<std::string> Effects;	// what the scripts did to the game
static float Now;
static int Next_ID = 900000, Next_Talk;
static bool Green_Key;
static const int STAR_ID = 1;

static Thing *Of(GameObject *object) { return reinterpret_cast<Thing *>(object); }
static GameObject *Object(int id)
{
	Thing &thing = Things[id];
	thing.id = id;
	return reinterpret_cast<GameObject *>(&thing);
}
static void Effect(const char *format, ...)
{
	char text[256];
	va_list args;
	va_start(args, format);
	vsnprintf(text, sizeof(text), format, args);
	va_end(args);
	Effects.push_back(text);
}
static int Count(const char *start)
{
	int count = 0;
	for (const std::string &effect : Effects) count += !effect.compare(0, strlen(start), start);
	return count;
}
static void Send(GameObject *from, GameObject *to, int type, int param)
{
	const std::vector<ScriptClass *> scripts = Of(to)->scripts;
	for (ScriptClass *script : scripts) script->Custom(to, type, param, from);
}
static void Advance(float seconds)
{
	const float end = Now + seconds;
	for (;;) {
		size_t first = Timers.size();
		for (size_t i = 0; i < Timers.size(); ++i)
			if (Timers[i].due <= end && (first == Timers.size() || Timers[i].due < Timers[first].due)) first = i;
		if (first == Timers.size()) break;
		const Timer timer = Timers[first];
		Timers.erase(Timers.begin() + first);
		Now = std::max(Now, timer.due);
		timer.script->Timer_Expired(timer.object, timer.id);
	}
	Now = end;
}
static void End_Talk(ActionCompleteReason reason)
{
	assert(!Talks.empty());
	const Talk talk = Talks.front();
	Talks.erase(Talks.begin());
	if (!talk.monitor) return;
	const std::vector<ScriptClass *> scripts = Of(talk.monitor)->scripts;
	for (ScriptClass *script : scripts) script->Action_Complete(talk.monitor, talk.action, reason);
}
template <class Script> static Script *Attach(int id)
{
	Script *script = new Script;
	GameObject *object = Object(id);
	*script->Get_Owner_Ptr() = object;
	script->Register_Auto_Save_Variables();
	Of(object)->scripts.push_back(script);
	script->Created(object);
	return script;
}
static void Reset()
{
	Things.clear();
	Timers.clear();
	Talks.clear();
	Hints.clear();
	Effects.clear();
	Now = 0;
	Green_Key = false;
}

static void *Nothing() { return nullptr; }
static ScriptCommands Make_Commands()
{
	ScriptCommands c = {};
	c.Find_Object = [](int id) -> GameObject * { return Things.count(id) ? Object(id) : nullptr; };
	c.Get_The_Star = []() { return Object(STAR_ID); };
	c.Get_A_Star = [](const Vector3 &) { return Object(STAR_ID); };
	c.Get_ID = [](GameObject *object) { return Of(object)->id; };
	c.Get_Position = [](GameObject *object) { return Of(object)->position; };
	c.Get_Distance = [](const Vector3 &a, const Vector3 &b) { return (a - b).Length(); };
	c.Has_Key = [](GameObject *, int) { return Green_Key; };
	c.Get_Random_Int = [](int low, int) { return low; };
	c.Get_Max_Health = [](GameObject *) { return 100.0F; };
	c.Get_Max_Shield_Strength = [](GameObject *) { return 100.0F; };
	c.Send_Custom_Event = [](GameObject *from, GameObject *to, int type, int param, float) { Send(from, to, type, param); };
	c.Start_Timer = [](GameObject *object, ScriptClass *script, float seconds, int id) {
		Timers.push_back({object, script, Now + seconds, id});
	};
	c.Attach_Script = [](GameObject *object, const char *name, const char *) {
		Effect("attach %s", name);
#if defined(RENEGADE_VITA_PORT)
		if (!strcmp(name, "MTU_Lesson_Hints")) Attach<MTU_Lesson_Hints>(Of(object)->id);
#else
		(void)object;
#endif
	};
	c.Create_Object = [](const char *name, const Vector3 &position) {
		Effect("create %s", name);
		GameObject *object = Object(++Next_ID);
		Of(object)->position = position;
		return object;
	};
	c.Create_Conversation = [](const char *name, int, float, bool) { Effect("say %s", name); return ++Next_Talk; };
	c.Join_Conversation = [](GameObject *, int, bool, bool, bool) {};
	c.Start_Conversation = [](int, int action) { Talks.push_back({action, nullptr}); };
	c.Monitor_Conversation = [](GameObject *object, int) { Talks.back().monitor = object; };
	c.Set_HUD_Help_Text = [](int id, const Vector3 &) { Hints.push_back({Now, id}); };
	c.Enable_HUD_Pokable_Indicator = [](GameObject *, bool) {};
	c.Control_Enable = [](GameObject *, bool enable) { Effect("control %d", enable); };
	c.Set_Animation_Frame = [](GameObject *object, const char *, int frame) { Effect("gate %d frame %d", Of(object)->id, frame); };
	c.Set_Animation = [](GameObject *object, const char *, bool, const char *, float, float, bool) { Effect("gate %d", Of(object)->id); };
	c.Action_Goto = [](GameObject *object, const ActionParamsStruct &) { Effect("goto %d", Of(object)->id); };
	c.Action_Attack = [](GameObject *object, const ActionParamsStruct &) { Effect("attack %d", Of(object)->id); };
	c.Action_Reset = [](GameObject *object, float) { Effect("reset %d", Of(object)->id); };
	c.Set_Health = [](GameObject *object, float value) { Effect("health %d %.0f", Of(object)->id, value); };
	c.Set_Shield_Strength = [](GameObject *object, float value) { Effect("shield %d %.0f", Of(object)->id, value); };
	c.Select_Weapon = [](GameObject *, const char *) {};
	c.Reveal_Encyclopedia_Weapon = [](int) { return true; };
	c.Reveal_Encyclopedia_Building = [](int) { return true; };
	c.Reveal_Map = []() {};
	c.Innate_Disable = [](GameObject *) {};
	c.Enable_Hibernation = [](GameObject *, bool) {};
	c.Set_Loiters_Allowed = [](GameObject *, bool) {};
	c.Enable_Enemy_Seen = [](GameObject *, bool) {};
	c.Set_Shield_Type = [](GameObject *, const char *) {};
	c.Set_Facing = [](GameObject *, float) {};
	c.Force_Camera_Look = [](const Vector3 &) {};
	c.Add_Objective = [](int, int, int, int, char *, int) {};
	c.Set_Objective_Status = [](int id, int status) {
		if (id == MTU_OBJECTIVE_06)
			Effect("final %s", status == OBJECTIVE_STATUS_PENDING ? "pending" :
				status == OBJECTIVE_STATUS_ACCOMPLISHED ? "done" : "unexpected");
	};
	c.Set_Objective_HUD_Info = [](int id, float, const char *texture, int message) {
		if (id == MTU_OBJECTIVE_06) {
			assert(!strcmp(texture, "POG_M00_1_06.tga") && message == IDS_POG_ELIMINATE);
			Effect("final HUD");
		}
	};
	c.Mission_Complete = [](bool won) { Effect("mission %d", won); };
	c.Set_Position = [](GameObject *object, const Vector3 &position) { Of(object)->position = position; };
	c.Set_Obj_Radar_Blip_Shape = [](GameObject *, int) {};
	c.Set_Obj_Radar_Blip_Color = [](GameObject *, int) {};
	c.Trigger_Spawner = [](int) -> GameObject * { return nullptr; };
	c.Begin_Chunk = [](ScriptSaver &saved, unsigned id) { saved.chunks.push_back({id, {}}); };
	c.End_Chunk = [](ScriptSaver &) {};
	c.Save_Data = [](ScriptSaver &saved, int id, int size, void *data) {
		const unsigned char *bytes = static_cast<unsigned char *>(data);
		saved.chunks.back().fields.push_back({id, {bytes, bytes + size}});
	};
	c.Open_Chunk = [](ScriptLoader &loader, unsigned *id) {
		if (loader.chunk == loader.chunks.size()) return false;
		*id = loader.chunks[loader.chunk].id;
		loader.field = 0;
		return true;
	};
	c.Close_Chunk = [](ScriptLoader &loader) { ++loader.chunk; };
	c.Load_Begin = [](ScriptLoader &loader, int *id) {
		const std::vector<SavedField> &fields = loader.chunks[loader.chunk].fields;
		if (loader.field == fields.size()) return false;
		*id = fields[loader.field].id;
		return true;
	};
	c.Load_Data = [](ScriptLoader &loader, int size, void *data) {
		const std::vector<unsigned char> &bytes = loader.chunks[loader.chunk].fields[loader.field].bytes;
		assert(size_t(size) == bytes.size());
		memcpy(data, bytes.data(), bytes.size());
	};
	c.Load_End = [](ScriptLoader &loader) { ++loader.field; };
	// The rest of the table (sounds, trace messages) does nothing here.
	static_assert(sizeof(c) % sizeof(void *) == 0, "a table of functions");
	void **entries = reinterpret_cast<void **>(&c);
	for (size_t i = 1; i < sizeof(c) / sizeof(void *); ++i)
		if (!entries[i]) entries[i] = reinterpret_cast<void *>(Nothing);
	return c;
}

static void Print(const char *title)
{
	printf("== %s\n", title);
	for (const std::string &effect : Effects) puts(effect.c_str());
}

// ---------------------------------------------------------------- the waits
static int Gate_Openings(const char *ending)
{
	Reset();
	Object(MTU_GATE_04);
	Object(STAR_ID);
	MTU_GDI_Soldier *guard = Attach<MTU_GDI_Soldier>(MTU_GATE_GUARD);
	guard->Poked(Object(MTU_GATE_GUARD), Object(STAR_ID));
	Advance(1.6F);
	assert(Talks.size() == 1);
	Advance(3.0F);
	if (!strcmp(ending, "ended")) End_Talk(ACTION_COMPLETE_CONVERSATION_ENDED);
	if (!strcmp(ending, "interrupted")) End_Talk(ACTION_COMPLETE_CONVERSATION_INTERRUPTED);
	if (!strcmp(ending, "late")) { Advance(20); End_Talk(ACTION_COMPLETE_CONVERSATION_ENDED); }
	Advance(60);
	return Count("gate");
}

// Sydney shoots twice. Returns how far her lesson came: 4 is the end.
static int Sydney(int hits, bool late = false)
{
	Reset();
	Attach<MTU_Tutorial_Instructor>(MTU_SYDNEY);
	Attach<MTU_Commando>(STAR_ID);
	GameObject *sydney = Object(MTU_SYDNEY), *star = Object(STAR_ID);
	const auto hit = [&]() {
		assert(Count("attack") > 0);
		const std::vector<ScriptClass *> scripts = Of(star)->scripts;
		if (late) Advance(30);
		for (int i = 0; i < hits; ++i)
			for (ScriptClass *script : scripts) script->Damaged(star, sydney, 5);
		Advance(60);
	};
	const auto speak = [&]() { while (!Talks.empty()) End_Talk(ACTION_COMPLETE_CONVERSATION_ENDED); };
	Send(nullptr, sydney, MTU_TYPE_SYDNEY, MTU_PARAM_SPEECH_SYDNEY_START);
	speak();
	hit();
	if (Talks.empty()) return 0;	// she waits for a hit that never comes
	speak();
	if (!Count("create POW_Health_100")) return 1;
	Send(nullptr, sydney, MTU_TYPE_SYDNEY, MTU_PARAM_SPEECH_PICKUP);
	speak();
	if (!Count("create POW_Armor_100")) return 2;
	Send(nullptr, sydney, MTU_TYPE_SYDNEY, MTU_PARAM_SPEECH_SHOOT_AGAIN);
	speak();
	hit();
	if (Talks.empty()) return 3;
	return 4;
}

#if defined(RENEGADE_VITA_PORT)
// -------------------------------------------------------------- the lessons
static RenegadeVitaLessonState Player;
bool Renegade_Vita_Sample_Lesson_State(RenegadeVitaLessonState &state)
{
	state = Player;
	return true;
}
static int Rounds = 10;
int Renegade_Vita_Player_Rounds(const char *) { return Rounds; }
static int Told(int text)
{
	int count = 0;
	for (const Shown &hint : Hints) count += hint.text == text;
	return count;
}
static MTU_Lesson_Hints *Begin(int lesson)
{
	Reset();
	Player = RenegadeVitaLessonState();
	Player.in_control = true;
	Player.weapon = "";
	Object(STAR_ID);
	MTU_Lesson_Hints *hints = Attach<MTU_Lesson_Hints>(MTU_CONTROLLER);
	Send(nullptr, Object(MTU_CONTROLLER), MTU_TYPE_LESSON, lesson);
	return hints;
}
static void Event(int type, int param = 0) { Send(nullptr, Object(MTU_CONTROLLER), type, param); }

// Hints come again while the player is stuck, but never on top of each other.
static void Check_Repeats(int lesson, int text)
{
	Begin(lesson);
	Advance(120);
	assert(Told(text) >= 5 && Told(text) == int(Hints.size()));
	for (size_t i = 1; i < Hints.size(); ++i) assert(Hints[i].time - Hints[i - 1].time >= 10);
	assert(Effects.empty());	// only texts: nothing in the game was touched
	Event(MTU_TYPE_LESSON, MTU_LESSON_NONE);
	const size_t before = Hints.size();
	Advance(120);
	assert(Hints.size() == before);
}

// Who has talked to the guard is not told to talk to him again.
static void Check_Guard_Lesson_Ends()
{
	Begin(MTU_LESSON_GUARD);
	Object(MTU_GATE_04);
	Advance(40);
	const int before = Told(IDS_MTUDSGN_DSGN0385I1DSGN_TXT);
	assert(before > 0);
	Attach<MTU_GDI_Soldier>(MTU_GATE_GUARD)->Poked(Object(MTU_GATE_GUARD), Object(STAR_ID));
	Advance(120);
	assert(Told(IDS_MTUDSGN_DSGN0385I1DSGN_TXT) == before);
}

static void Check_Lessons()
{
	Check_Guard_Lesson_Ends();
	Check_Repeats(MTU_LESSON_GUARD, IDS_MTUDSGN_DSGN0385I1DSGN_TXT);
	Check_Repeats(MTU_LESSON_KEYCARD, IDS_MTUDSGN_DSGN0386I1DSGN_TXT);
	Check_Repeats(MTU_LESSON_HEALTH, IDS_MTUDSGN_DSGN0387I1DSGN_TXT);
	Check_Repeats(MTU_LESSON_ARMOR, IDS_MTUDSGN_DSGN0388I1DSGN_TXT);
	Check_Repeats(MTU_LESSON_CLIMB, IDS_MTUDSGN_DSGN0383I1DSGN_TXT);

	// Not in a scene, not over another text.
	Begin(MTU_LESSON_GUARD);
	Player.in_control = false;
	Advance(60);
	Player.in_control = true;
	Player.hint_visible = true;
	Advance(60);
	assert(Hints.empty());

	// First steps, then the view once; again at the range, unless it was changed.
	// The game starts in first person, and the script runs before the first lesson.
	for (bool first_person : {false, true}) for (bool changed : {false, true}) {
		Reset();
		Player = RenegadeVitaLessonState();
		Player.in_control = true;
		Player.weapon = "";
		Player.first_person = first_person;
		Object(STAR_ID);
		Attach<MTU_Lesson_Hints>(MTU_CONTROLLER);
		Advance(3);
		Event(MTU_TYPE_LESSON, MTU_LESSON_MOVE);
		Advance(40);
		assert(Told(IDS_M01DSGN_DSGN0515I1DSGN_TXT) == 2 && !Told(RENEGADE_VITA_HINT_VIEW));
		Of(Object(STAR_ID))->position = Vector3(5, 0, 0);
		Advance(60);
		assert(Told(RENEGADE_VITA_HINT_VIEW) == 1 && Hints.size() == 3);
		Player.first_person = changed != first_person;
		Advance(5);
		Event(MTU_TYPE_RANGE_SETUP_HANDGUN);
		Player.weapon = "Weapon_Pistol_Player";
		Advance(120);
		assert(Told(RENEGADE_VITA_HINT_VIEW) == (changed ? 1 : 2));
	}

	// A player who is through each lesson before its hint is due still gets
	// every tip once, one at a time, while the next speech runs.
	Object(MTU_LOGAN);
	Begin(MTU_LESSON_MOVE);
	Advance(1);
	Of(Object(STAR_ID))->position = Vector3(5, 0, 0);
	Advance(2);
	for (int lesson : {MTU_LESSON_CLIMB, MTU_LESSON_GUARD, MTU_LESSON_KEYCARD}) {
		Event(MTU_TYPE_LESSON, lesson);
		Green_Key = lesson == MTU_LESSON_KEYCARD;
		Advance(3);
	}
	assert(Hints.empty());
	Event(MTU_TYPE_LESSON, MTU_LESSON_NONE);
	Advance(40);
	assert(Told(RENEGADE_VITA_HINT_VIEW) == 1 && Told(IDS_M01DSGN_DSGN0525I1DSGN_TXT) == 1);
	Event(MTU_TYPE_LESSON, MTU_LESSON_EVA);
	Advance(5);
	Event(MTU_TYPE_LESSON, MTU_LESSON_NONE);
	Advance(60);
	assert(Told(IDS_M01DSGN_DSGN0516I1DSGN_TXT) == 1 && Told(IDS_M01DSGN_DSGN0517I1DSGN_TXT) == 1);
	assert(Told(RENEGADE_VITA_HINT_CYCLE_OBJECTIVES) == 1 && Hints.size() == 5);
	for (size_t i = 1; i < Hints.size(); ++i) assert(Hints[i].time - Hints[i - 1].time >= 10);
	Green_Key = false;

	// At the low passage its hint does not wait for an older one to go.
	Begin(MTU_LESSON_NONE);
	Player.hint_visible = true;
	Event(MTU_TYPE_LESSON, MTU_LESSON_CROUCH);
	Advance(2);
	assert(Told(IDS_MTUDSGN_DSGN0382I1DSGN_TXT) == 1);
	Advance(60);
	assert(Hints.size() == 1);

	Begin(MTU_LESSON_CROUCH);
	Advance(2);
	assert(Told(IDS_MTUDSGN_DSGN0382I1DSGN_TXT) == 1);
	Player.crouched = true;
	Advance(1);
	Player.crouched = false;
	Advance(60);
	assert(Hints.size() == 1);

	// The ladder below, the jump on top of it, and nothing on the rungs.
	Begin(MTU_LESSON_CLIMB);
	Player.climbing = true;
	Advance(60);
	assert(Hints.empty());
	Player.climbing = false;
	Of(Object(STAR_ID))->position = Vector3(0, 0, 2);
	Advance(2);
	assert(Told(RENEGADE_VITA_HINT_JUMP_ACROSS) == 1 && Hints.size() == 1);

	Begin(MTU_LESSON_KEYCARD);
	Green_Key = true;
	Advance(120);
	assert(Told(IDS_M01DSGN_DSGN0525I1DSGN_TXT) == 1 && Told(IDS_M00DSGN_DSGN1013I1EVAG_TXT) >= 3);
	Send(nullptr, Object(MTU_CONTROLLER), MTU_TYPE_LESSON, MTU_LESSON_NONE);
	const size_t told = Hints.size();
	Advance(120);
	assert(Hints.size() == told);

	// Objectives, map and the change of objectives once, between the reminders
	// of the way to Logan.
	Object(MTU_LOGAN);
	Begin(MTU_LESSON_EVA);
	Advance(130);
	assert(Told(IDS_M01DSGN_DSGN0516I1DSGN_TXT) == 1 && Told(IDS_M01DSGN_DSGN0517I1DSGN_TXT) == 1);
	assert(Told(RENEGADE_VITA_HINT_CYCLE_OBJECTIVES) == 1 && Told(IDS_MTUDSGN_DSGN0389I1DSGN_TXT) >= 2);

	// Weapons: the right one first, then its use; then quiet.
	const struct { int event; const char *weapon; int select, use, times; } weapons[] = {
		{MTU_TYPE_RANGE_SETUP_HANDGUN, "Weapon_Pistol_Player", IDS_MTUDSGN_DSGN0390I1DSGN_TXT, MX0_HELPTEXT_04, 2},
		{MTU_TYPE_RANGE_SETUP_SNIPER_RIFLE, "Weapon_SniperRifle_Player", IDS_M01DSGN_DSGN0518I1DSGN_TXT, RENEGADE_VITA_HINT_SCOPE, 3},
		{MTU_TYPE_RANGE_SETUP_AUTORIFLE, "Weapon_AutoRifle_Player", IDS_MTUDSGN_DSGN0392I1DSGN_TXT, RENEGADE_VITA_HINT_RELOAD, 1},
		{MTU_TYPE_RANGE_SETUP_ROCKET, "Weapon_RocketLauncher_Player", IDS_MTUDSGN_DSGN0393I1DSGN_TXT, 0, 0},
		{MTU_TYPE_RANGE_SETUP_C4, "Weapon_MineRemote_Player", IDS_M01DSGN_DSGN0519I1DSGN_TXT, RENEGADE_VITA_HINT_C4, 5},
		{MTU_TYPE_RANGE_SETUP_ION, "Weapon_IonCannonBeacon_Player", IDS_MTUDSGN_DSGN0394I1DSGN_TXT, RENEGADE_VITA_HINT_BEACON, 5},
	};
	for (const auto &item : weapons) {
		Begin(MTU_LESSON_NONE)->view_taught = true;
		Player.weapon = "Weapon_Shotgun_Player";
		Event(item.event);
		Advance(50);
		assert(Told(item.select) >= 3 && Told(item.select) == int(Hints.size()));
		Player.weapon = item.weapon;
		const int before = Told(item.select);
		Advance(300);
		assert(Told(item.select) == before && Told(item.use) == item.times);
		assert(int(Hints.size()) == before + item.times);
		Event(MTU_TYPE_RANGE_CLEANUP_TARGETS);
		Player.weapon = "";
		Advance(60);
		assert(int(Hints.size()) == before + item.times);
	}

	// Nothing left of the beacon: quiet while the strike comes, then the way to
	// the next one, then the weapon again. The pistol never runs out.
	Begin(MTU_LESSON_NONE);
	Player.weapon = "Weapon_IonCannonBeacon_Player";
	Event(MTU_TYPE_RANGE_SETUP_ION);
	Advance(20);
	assert(Told(RENEGADE_VITA_HINT_BEACON) == 2);
	Rounds = 0;
	Player.weapon = "Weapon_Pistol_Player";
	const size_t planted = Hints.size();
	Advance(28);
	assert(Hints.size() == planted);
	Advance(45);
	assert(Told(RENEGADE_VITA_HINT_AMMUNITION) >= 2 && Hints.size() == planted + Told(RENEGADE_VITA_HINT_AMMUNITION));
	Rounds = 1;
	Advance(20);
	assert(Told(IDS_MTUDSGN_DSGN0394I1DSGN_TXT) >= 1);
	// C4 that lies on its target still has to be set off.
	Begin(MTU_LESSON_NONE);
	Player.weapon = "Weapon_MineRemote_Player";
	Event(MTU_TYPE_RANGE_SETUP_C4);
	Rounds = 0;
	Advance(60);
	assert(Told(RENEGADE_VITA_HINT_C4) >= 3 && !Told(RENEGADE_VITA_HINT_AMMUNITION));
	Rounds = -1;
	Begin(MTU_LESSON_NONE);
	Event(MTU_TYPE_RANGE_SETUP_HANDGUN);
	Advance(60);
	assert(!Told(RENEGADE_VITA_HINT_AMMUNITION));
	Rounds = 10;

	// Humm-Vee: go there, get in, drive, come back and get out.
	Begin(MTU_LESSON_NONE);
	Object(MTU_HOTWIRE);
	Of(Object(800))->position = Vector3(100, 0, 0);
	Of(Object(STAR_ID))->position = Vector3(0, 0, 0);
	Event(MTU_TYPE_WEAP_CREATE_HUMMVEE);
	Event(MTU_TYPE_LESSON_VEHICLE, 800);
	Advance(16);
	assert(Told(IDS_MTUDSGN_DSGN0395I1DSGN_TXT) == 1 && Hints.size() == 1);
	Of(Object(STAR_ID))->position = Vector3(95, 0, 0);
	Advance(22);
	assert(Told(IDS_M02DSGN_DSGN0186I1DSGN_TXT) >= 1);
	Player.in_vehicle = true;
	Advance(60);
	assert(Told(RENEGADE_VITA_HINT_DRIVE) == 1 && Told(IDS_MTUDSGN_DSGN0396I1DSGN_TXT) >= 1);
	for (int i = 0; i < 4; ++i) Event(MTU_TYPE_ADD_CHECKPOINT);
	Advance(10);
	assert(Told(RENEGADE_VITA_HINT_BACK_TO_FACTORY) == 1 && !Told(RENEGADE_VITA_HINT_VEHICLE_EXIT));
	Of(Object(STAR_ID))->position = Vector3(5, 0, 0);
	Advance(30);
	assert(Told(RENEGADE_VITA_HINT_VEHICLE_EXIT) >= 1);

	// Tank: get in, go to Logan, get out next to him.
	Begin(MTU_LESSON_NONE);
	Object(800);
	Of(Object(MTU_LOGAN))->position = Vector3(200, 0, 0);
	Event(MTU_TYPE_WEAP_CREATE_MEDTANK);
	Event(MTU_TYPE_LESSON_VEHICLE, 800);
	Advance(16);
	assert(Told(IDS_MTUDSGN_DSGN0397I1DSGN_TXT) == 1);
	Player.in_vehicle = true;
	Advance(40);
	assert(Told(IDS_MTUDSGN_DSGN0389I1DSGN_TXT) >= 1);
	Of(Object(STAR_ID))->position = Vector3(190, 0, 0);
	Advance(40);
	assert(Told(RENEGADE_VITA_HINT_MEET_LOGAN) >= 1);
	assert(Effects.empty());
}

// The officers are active during the lieutenant's final conversation. The
// completed objective and its three-second end timer must survive a late reply.
static void Check_Finale(ActionCompleteReason reason, int before_reply, bool legacy)
{
	Reset();
	Object(STAR_ID);
	Player = RenegadeVitaLessonState();
	Player.in_control = true;
	MTU_Tutorial_Controller *controller = Attach<MTU_Tutorial_Controller>(MTU_CONTROLLER);
	MTU_Tutorial_Instructor *lieutenant = Attach<MTU_Tutorial_Instructor>(700);
	Timers.clear();
	controller->Attach_Lesson_Hints(Object(MTU_CONTROLLER));
	if (!legacy) {
		lieutenant->Action_Complete(Object(700), MTU_SPEECH_LIEUTENANT_MCT, ACTION_COMPLETE_CONVERSATION_ENDED);
		assert(Count("create Nod_Minigunner_1Off") == 2 && Count("say MTU_LIEUTENANT_AFTER") == 1);
		Advance(12); // A repeat would otherwise land during the end timer.
	}
	const int early = Count("final pending");
	for (int i = 0; i < before_reply; ++i) Event(MTU_TYPE_COUNT_OFFICERS);
	assert(Count("final done") == (before_reply == 2));

	// Restore both scripts without Created. Earlier saves only have the count.
	ScriptSaver save, speech;
	controller->Save(save);
	lieutenant->Save(speech);
	// An experimental save used controller IDs 24-26 for other lessons.
	for (int id : {24, 25, 26}) save.chunks.back().fields.push_back({id, {1}});
	auto &fields = speech.chunks.back().fields;
	const size_t all = fields.size();
	if (legacy) {
		for (size_t i = fields.size(); i-- > 0;) if (fields[i].id == 21) fields.erase(fields.begin() + i);
		assert(fields.size() + 1 == all);
	}
	lieutenant = new MTU_Tutorial_Instructor();
	*lieutenant->Get_Owner_Ptr() = Object(700);
	lieutenant->Register_Auto_Save_Variables();
	ScriptLoader speech_loader(speech);
	lieutenant->Load(speech_loader);
	Of(Object(700))->scripts.front() = lieutenant;
	auto *restored = new MTU_Tutorial_Controller();
	*restored->Get_Owner_Ptr() = Object(MTU_CONTROLLER);
	restored->Register_Auto_Save_Variables();
	ScriptLoader loader(save);
	restored->Load(loader);
	assert(restored->officer_count == before_reply);
	Of(Object(MTU_CONTROLLER))->scripts.front() = restored;
	for (Timer &timer : Timers) if (timer.script == controller) timer.script = restored;
	if (legacy) lieutenant->Action_Complete(Object(700), MTU_SPEECH_LIEUTENANT_AFTER, reason);
	else End_Talk(reason);
	if (before_reply == 2) assert(Count("final pending") == early);
	assert(early == (legacy ? 0 : 1));
	assert(Count("goto 700") == 1);
	const int announcements = legacy && before_reply == 2 ? 0 : 1;
	assert(Count("final pending") == announcements && Count("final HUD") == announcements);
	assert(Told(IDS_MTUDSGN_DSGN0398I1DSGN_TXT) == announcements);
	for (int i = before_reply; i < 2; ++i) Event(MTU_TYPE_COUNT_OFFICERS);
	Event(MTU_TYPE_COUNT_OFFICERS); // Redelivery cannot arm a second end timer.
	assert(Count("final done") == 1 && Told(IDS_MENU_TEXT795) == 1);
	Advance(2.9F);
	assert(Count("mission") == 0 && Told(IDS_MTUDSGN_DSGN0398I1DSGN_TXT) == announcements);
	Advance(0.2F);
	assert(Count("mission 1") == 1 && Count("mission") == 1);
}

static void Check_Saves()
{
	// The lesson goes on after a load.
	MTU_Lesson_Hints *hints = Begin(MTU_LESSON_KEYCARD);
	hints->start_z = 1.5F;
	hints->view_taught = true;
	hints->tips = MTU_TIP_MAP;
	ScriptSaver saved;
	hints->Save(saved);
	MTU_Lesson_Hints *loaded = new MTU_Lesson_Hints;
	loaded->Register_Auto_Save_Variables();
	ScriptLoader loader(saved);
	loaded->Load(loader);
	assert(loaded->lesson == MTU_LESSON_KEYCARD && loaded->start_z == 1.5F && loaded->view_taught &&
		loaded->tips == MTU_TIP_MAP);

	// A save from before this change has no field for the hints. Its
	// controller loads and attaches them once.
	Reset();
	Object(STAR_ID);
	MTU_Tutorial_Controller *controller = Attach<MTU_Tutorial_Controller>(MTU_CONTROLLER);
	controller->officer_count = 1;
	ScriptSaver old;
	controller->Save(old);
	std::vector<SavedField> &fields = old.chunks.back().fields;
	const size_t all = fields.size();
	for (size_t i = fields.size(); i-- > 0;) if (fields[i].id == 23) fields.erase(fields.begin() + i);
	assert(fields.size() + 1 == all);
	controller->officer_count = 0;
	ScriptLoader old_loader(old);
	controller->Load(old_loader);
	assert(controller->officer_count == 1 && !controller->lesson_hints);
	Timers.clear();
	controller->Timer_Expired(Object(MTU_CONTROLLER), MTU_TIMER_FLYOVERS);
	Advance(90);
	assert(Count("attach MTU_Lesson_Hints") == 1);
}
#endif

int main()
{
	ScriptCommands commands = Make_Commands();
	Commands = &commands;
	const int ended = Gate_Openings("ended");
	Print("guard");
	const int interrupted = Gate_Openings("interrupted"), silent = Gate_Openings("silent");
	const int slow = Gate_Openings("late");
	fprintf(stderr, "gate ended=%d interrupted=%d silent=%d late=%d\n", ended, interrupted, silent, slow);
	const int hit = Sydney(1);
	Print("sydney");
	const int missed = Sydney(0), late = Sydney(1, true);
	fprintf(stderr, "sydney hit=%d missed=%d late=%d speeches=%d attacks=%d\n", hit, missed, late,
		Count("say"), Count("attack"));
#if defined(RENEGADE_VITA_PORT)
	for (auto reason : {ACTION_COMPLETE_CONVERSATION_ENDED, ACTION_COMPLETE_CONVERSATION_INTERRUPTED,
			ACTION_COMPLETE_CONVERSATION_UNABLE_TO_INIT})
		for (int count = 2; count >= 0; --count)
			for (bool legacy : {false, true}) Check_Finale(reason, count, legacy);
	fprintf(stderr, "final objective and reloads PASS\n");
	Check_Lessons();
	Check_Saves();
	fprintf(stderr, "lessons and saves PASS\n");
#endif
	return 0;
}

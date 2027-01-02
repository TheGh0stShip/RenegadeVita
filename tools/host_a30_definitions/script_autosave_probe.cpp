// Exercise the statically registered script provider and the real Combat
// save/load commands. Keep all test records in a WWLib RAM file.
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

#include "chunkio.h"
#include "ramfile.h"
#include "../../staging/wwtranslatedb/stringtwiddler.h"
#include "renegade_tt_map_points.h"
#include "../../staging/combat/scripts.h"
#include "../../staging/combat/scriptcommands.h"

namespace {

using Bytes = std::vector<unsigned char>;
using Fields = std::map<unsigned, Bytes>;
using Script = std::unique_ptr<ScriptClass, decltype(&Destroy_Script)>;
constexpr unsigned Wrapper = 131001136u; // CHUNKID_SCRIPT_DATA in combat/scripts.cpp
constexpr unsigned Variables = 0x63736176u; // 'csav' in scripts/scripts.cpp

void Require(bool ok, const char *name, const char *detail)
{
	if (!ok) {
		std::fprintf(stderr, "Script autosave failed for %s (%s)\n", name, detail);
		std::abort();
	}
}

Fields Save(ScriptClass &script)
{
	const char *name = script.Get_Name();
	unsigned char bytes[8192] = {};
	RAMFileClass file(bytes, sizeof(bytes));
	Require(file.Open(FileClass::WRITE), name, "write open");
	ChunkSaveClass save(&file);
	save.Begin_Chunk(Wrapper);
	ScriptSaver saver(save);
	script.Save(saver);
	save.End_Chunk();
	const int length = file.Tell();
	Require(!save.Has_Error() && length >= 8 && length <= int(sizeof(bytes)), name, "chunk write");
	file.Close();

	RAMFileClass source(bytes, length);
	Require(source.Open(FileClass::READ), name, "read open");
	ChunkLoadClass load(&source);
	Require(load.Open_Chunk() && load.Cur_Chunk_ID() == Wrapper, name, "parent");
	Fields fields;
	while (load.Open_Chunk()) {
		Require(load.Cur_Chunk_ID() == Variables && fields.empty(), name, "auto variables");
		while (load.Open_Micro_Chunk()) {
			const auto id = load.Cur_Micro_Chunk_ID();
			const auto size = load.Cur_Micro_Chunk_Length();
			Require(!fields.count(id) && size > 0 && size <= 250, name, "duplicate or invalid field");
			auto &field = fields[id];
			field.resize(size);
			Require(load.Read(field.data(), size) == size, name, "field payload");
			load.Close_Micro_Chunk();
		}
		load.Close_Chunk();
	}
	load.Close_Chunk();
	Require(!load.Has_Error() && source.Tell() == length, name, "complete save");
	source.Close();
	return fields;
}

bool Load(ScriptClass &script, unsigned id, const Bytes &field)
{
	const char *name = script.Get_Name();
	unsigned char bytes[256] = {};
	RAMFileClass file(bytes, sizeof(bytes));
	Require(file.Open(FileClass::WRITE), name, "input open");
	ChunkSaveClass save(&file);
	save.Begin_Chunk(Wrapper);
	save.Begin_Chunk(Variables);
	save.Begin_Micro_Chunk(id);
	if (!field.empty()) save.Write(field.data(), field.size());
	save.End_Micro_Chunk();
	save.End_Chunk();
	save.End_Chunk();
	const int length = file.Tell();
	Require(!save.Has_Error(), name, "input construction");
	file.Close();
	RAMFileClass source(bytes, length);
	Require(source.Open(FileClass::READ), name, "load open");
	ChunkLoadClass load(&source);
	Require(load.Open_Chunk() && load.Cur_Chunk_ID() == Wrapper, name, "input parent");
	ScriptLoader loader(load);
	script.Load(loader);
	load.Close_Chunk();
	const bool ok = !load.Has_Error() && source.Tell() == length;
	source.Close();
	return ok;
}

struct EnumCase {
	const char *owner;
	unsigned id;
	int low, high;
};

// Declaration bounds in Mission01, Mission03, Mission04, Mission11 and
// Toolkit_Triggers. These script IDs exist in the stock PC registration table.
const EnumCase cases[] = {
	{"M01_Mission_Controller_JDG", 77, 0, 3},
	{"M01_Mission_Controller_JDG", 78, 0, 3},
	{"M01_Mission_Controller_JDG", 79, 0, 14},
	{"M01_Ambient_Sound_Controller_JDG", 1, 0, 1},
	{"M01_Ambient_Sound_Controller_JDG", 2, 0, 1},
	{"M01_Ambient_Sound_Controller_JDG", 3, 0, 5},
	{"M01_Whack_A_Mole_Minigunner_JDG", 6, 0, 1},
	{"M01_CHURCH_Chinook_Spawned_Soldier01_GDI", 1, 0, 1},
	{"M01_CHURCH_Chinook_Spawned_Soldier02_GDI", 1, 0, 1},
	{"M01_COMM_Chinook_Spawned_Soldier_GDI", 1, 0, 1},
	{"M03_Gunboat_Controller_RMV", 1, 0, 4},
	{"M03_Gunboat_Controller_RMV", 2, 0, 4},
	{"M04_EngineRoom_ChiefEngineer_JDG", 5, 0, 9},
	{"M11_FirstFloor_Stuff_Controller_JDG", 1, 0, 1},
	{"M11_MutantCrypt_Spawner06_Guy_JDG", 1, 0, 2},
	{"M11_MutantCrypt_Spawner05_Guy_JDG", 1, 0, 2},
	{"M11_MutantCrypt_Spawner04_Guy_JDG", 1, 0, 2},
	{"M11_MutantCrypt_Spawner03_Guy_JDG", 1, 0, 2},
	{"M11_MutantCrypt_Spawner02_Guy_JDG", 1, 0, 2},
	{"M11_Petrova_Script_JDG", 1, -1, 8},
	{"M11_Sydney_Script_JDG", 1, 0, 8},
	{"M00_Trigger_Zone_Entered_RMV", 4, 0, 2},
	{"M00_Trigger_Zone_Exited_RMV", 4, 0, 2},
};

Bytes Word(int value)
{
	const auto u = static_cast<uint32_t>(value);
	return {uint8_t(u), uint8_t(u >> 8), uint8_t(u >> 16), uint8_t(u >> 24)};
}

void CheckEnum(const EnumCase &item)
{
	Script script(Create_Script(item.owner), Destroy_Script);
	Require(script != nullptr, item.owner, "factory");
	Fields expected = Save(*script);
	Require(expected.count(item.id) && expected.at(item.id) == Word(0), item.owner, "native save width");
	for (int value = item.low; value <= item.high; ++value) {
		// Reuse a populated object. Upper bytes from a previous -1 must not
		// survive a short load, and an old 0xff must still mean -1 in M11.
		for (const auto &payload : {Word(value), Bytes{static_cast<uint8_t>(value)}}) {
			Require(Load(*script, item.id, Word(item.low)), item.owner, "priming load");
			Require(Load(*script, item.id, payload), item.owner, "valid load");
			expected[item.id] = Word(value);
			Require(Save(*script) == expected, item.owner, "round trip and adjacent fields");
		}
	}
	for (unsigned size : {0u, 2u, 3u, 5u}) {
		Require(!Load(*script, item.id, Bytes(size, 0xff)), item.owner, "malformed enum accepted");
		Require(Save(*script) == expected, item.owner, "malformed enum changed state");
	}
	Require(Load(*script, item.id, Word(item.low)), item.owner, "recovery");
	expected[item.id] = Word(item.low);
	Require(Save(*script) == expected, item.owner, "recovery after invalid input");
}

void CheckCampaignFields()
{
	struct Field { const char *owner; unsigned id, size; };
	const Field fields[] = {
		{"M04_BigSam_Script_JDG", 1, 4},
		{"M04_BigSam_Script_JDG", 2, 4},
		{"M05_Park_Controller", 9, 12},
		{"M05_Park_Controller", 10, 12},
		{"M05_Park_Controller", 11, 12},
		{"M05_Building_Collapse", 2, 4},
		{"M06_Alarm_Behavior", 7, 32},
		{"M06_Alarm_Behavior", 8, 4},
		{"M06_Alarm_Behavior", 9, 4},
		{"M06_Alarm_Engineer", 2, 4},
		{"M08_Patrol_Inactive", 3, 1},
		{"M09_Invincible_MrShuman", 1, 1},
		{"M09_Gunner", 1, 4},
		{"M09_KeyCard_Zone", 3, 1}, // Player in zone
		{"M09_KeyCard_Zone", 4, 1}, // Door check sent this visit
		{"M09_KeyCard_Zone", 5, 1}, // Distance timer outstanding
		{"MX0_GDI_ORCA", 2, 4},
		{"MX0_A03_END_ZONE", 2, 4},
	};
	for (const auto &item : fields) {
		Script source(Create_Script(item.owner), Destroy_Script);
		Script restored(Create_Script(item.owner), Destroy_Script);
		Require(source && restored, item.owner, "campaign script factory");
		source->Set_Parameters_String("0.25,0.5");
		restored->Set_Parameters_String("0.25,0.5");
		Bytes payload(item.size, 0);
		payload[0] = 1;
		if (item.size > 1) payload.back() = 0x3f;
		Require(Load(*source, item.id, payload), item.owner, "campaign field import");
		const auto record = Save(*source);
		Require(record.count(item.id) && record.at(item.id) == payload,
			item.owner, "campaign field save");
		Require(Load(*restored, item.id, record.at(item.id)), item.owner, "campaign field reload");
		Require(Save(*restored).at(item.id) == payload, item.owner, "campaign field mismatch");
	}
	std::printf("script_autosave.campaign_fields=%zu PASS\n", sizeof(fields) / sizeof(fields[0]));
}

// Opaque handles only. Exercise the real registered scripts through the
// public command table without needing physics objects in this fixture.
alignas(16) unsigned char handles[10][16];
GameObject *Handle(int id)
{
	return id > 0 && id < 10 ? reinterpret_cast<GameObject *>(handles[id]) : nullptr;
}
int HandleID(GameObject *obj)
{
	for (int i = 1; i < 10; ++i) if (Handle(i) == obj) return i;
	return 0;
}

#include "tt_map_events_probe.h"
#include "tt_objective_events_probe.h"

// Drive actual callbacks and chunk IO, including a pending timer on a
// restored instance where the engine intentionally skips Created().
void CheckSpeechLines()
{
	struct EnglishOnly : TDBObjClass {
		EnglishOnly() { EnglishString = "Default"; }
	} none;
	Require(none.Get_String(UINT32_MAX)[0] == 'D' && !none.Contains_Translation(UINT32_MAX),
		"translation", "English-only fallback");

	TranslateDBClass::Initialize();
	TranslateDBClass::Set_Current_Language(TranslateDBClass::LANGID_ENGLISH);
	{
		StringTwiddlerClass lines;
		for (int i = 0; i < 2; ++i) {
			auto *line = new TDBObjClass;
			line->Set_ID(1000 + i);
			line->Set_ID_Desc(i ? "TEST_B" : "TEST_A");
			line->Set_String(0, i ? L"B has a longer line" : L"A");
			line->Set_String(1, i ? L"Y" : L"X");
			line->Set_Sound_ID(i ? 222 : 111);
			line->Set_Animation_Name(i ? "B" : "A");
			Require(TranslateDBClass::Add_Object(line), "translation", "register line");
			lines.Add_String(1000 + i);
		}
		TDBObjClass *dialogue = &lines;
		int choices = 0;
		for (int sample = 0; sample < 256; ++sample) {
			const WCHAR *text = dialogue->Get_String();
			const int pick = text[0] - 'A';
			Require(pick == 0 || pick == 1, "translation", "English line");
			choices |= 1 << pick;
			const auto voice = dialogue->Get_Sound_ID();
			const char *animation = dialogue->Get_Animation_Name();
			const char *english = dialogue->Get_English_String();
			Require(voice == (pick ? 222U : 111U) && animation[0] == 'A' + pick &&
				english[0] == 'A' + pick && text[0] == 'A' + pick,
				"translation", "text/voice/animation");
			const WCHAR *translated = dialogue->Get_String(1);
			Require(translated[0] == (dialogue->Get_Sound_ID() == 111 ? 'X' : 'Y'),
				"translation", "explicit language");
		}
		Require(choices == 3 && dialogue->Get_String(UINT32_MAX)[0] >= 'A',
			"translation", "two choices and bounded fallback");
	}
	TranslateDBClass::Shutdown();
	std::puts("script_autosave.speech=256 PASS");
}

void CheckSoundResume(ScriptCommandsClass &original)
{
	static constexpr auto name = "M00_Sound_Play_3D_On_Object_RAD";
	static unsigned timers, plays;
	static int timer;
	static float lastDelay;
	ScriptCommands commands = *original.Commands;
	commands.Get_Position = [](GameObject *obj) { return Vector3(1, 2, float(HandleID(obj))); };
	commands.Start_Timer = [](GameObject *obj, ScriptClass *, float seconds, int number) {
		Require(obj == Handle(1), name, "timer owner");
		lastDelay = seconds;
		timer = number;
		++timers;
	};
	commands.Create_Sound = [](const char *sound, const Vector3 &pos, GameObject *obj) {
		Require(obj == Handle(1) && pos.Z == 1 && !std::strcmp(sound, "probe"), name, "playback");
		++plays;
		return 1;
	};
	commands.Get_Random = [](float, float) {
		Require(false, name, "invalid range");
		return 0.0f;
	};
	ScriptCommandsClass mock;
	mock.Commands = &commands;
	Require(Set_Script_Commands(&mock), name, "command table");
	auto make = []() {
		Script s(Create_Script(name), Destroy_Script);
		Require(bool(s), name, "factory");
		s->Set_Parameters_String("1,10,1,0,0,probe,3,1.75,1.25,0");
		s->Attach(Handle(1));
		return s;
	};
	timers = plays = 0;
	auto live = make();
	live->Created(Handle(1));
	Require(timers == 1 && lastDelay == 0.1f && !plays, name, "first delay");
	live->Timer_Expired(Handle(1), timer);
	Require(timers == 2 && lastDelay == 1.75f && plays == 1, name, "bounded repeat");
	auto fields = Save(*live);
	Require(fields.size() == 3, name, "save repeat counters");
	live.reset();
	auto resumed = make();
	for (const auto &field : fields)
		Require(Load(*resumed, field.first, field.second), name, "load repeat counters");
	Require(Save(*resumed) == fields, name, "round trip");
	resumed->Timer_Expired(Handle(1), timer + 1);
	Require(timers == 2 && plays == 1, name, "unrelated timer");
	for (int i = 0; i < 3; ++i) resumed->Timer_Expired(Handle(1), timer);
	Require(timers == 4 && lastDelay == 1.75f && plays == 3, name, "stop at authored count");
	// An old file contains no count. Reconstruct the finite repeat limit.
	timers = plays = 0;
	auto legacy = make();
	for (int i = 0; i < 4; ++i) legacy->Timer_Expired(Handle(1), timer);
	Require(timers == 3 && lastDelay == 1.75f && plays == 3, name, "legacy fallback");

	// Both restored listeners and freshly created listeners must filter on
	// the two authored selectors and pass the correct origin to the engine.
	static int flat, bone, preset;
	commands.Create_2D_WAV_Sound = [](const char *wav) {
		Require(!std::strcmp(wav, "test.wav"), name, "2D wave");
		return ++flat;
	};
	commands.Create_3D_WAV_Sound_At_Bone = [](const char *wav, GameObject *obj, const char *where) {
		Require(obj == Handle(1) && !std::strcmp(wav, "test.wav") &&
			!std::strcmp(where, "ROOTTRANSFORM"), name, "3D wave");
		return ++bone;
	};
	commands.Create_Sound = [](const char *sound, const Vector3 &pos, GameObject *obj) {
		Require(obj == Handle(1) && !std::strcmp(sound, "probe") &&
			pos.X == 4 && pos.Y == -5 && pos.Z == 6, name, "authored origin");
		return ++preset;
	};
	for (bool fresh : {false, true}) {
		flat = bone = preset = 0;
		for (int variant = 0; variant < 3; ++variant) {
			const char *listener = variant == 2 ? "RMV_Audio_Sound_Player_Preset" : "RMV_Audio_Sound_Player_WAV";
			Script s(Create_Script(listener), Destroy_Script);
			Require(bool(s), listener, "factory");
			s->Set_Parameters_String(variant == 2 ? "probe,4,7,4 -5 6" :
				variant ? "test.wav,1,4,7" : "test.wav,0,4,7");
			s->Attach(Handle(1));
			if (fresh) s->Created(Handle(1));
			s->Custom(Handle(1), 4, 6, Handle(2));
			s->Custom(Handle(1), 3, 7, Handle(2));
			s->Custom(Handle(1), 4, 7, Handle(2));
		}
		Require(flat == 1 && bone == 1 && preset == 1, name, "sound listener selection");
	}
	Require(Set_Script_Commands(&original), name, "restore command table");
	std::puts("script_autosave.sound_repeat=PASS");
}

void CheckMapPoints(ScriptCommandsClass &original)
{
	using namespace RenegadeMapPoints;
	ScriptCommands commands = *original.Commands;
	commands.Find_Object = Handle;
	commands.Get_ID = HandleID;
	commands.Get_Position = [](GameObject *obj) { return Vector3(1, 2, float(HandleID(obj))); };
	ScriptCommandsClass mock;
	mock.Commands = &commands;
	Require(Set_Script_Commands(&mock), "map points", "command table");
	auto point = [](const char *name, const char *params, int id) {
		Script s(Create_Script(name), Destroy_Script);
		Require(bool(s), name, "factory");
		s->Set_Parameters_String(params);
		s->Attach(Handle(id));
		s->Created(Handle(id));
		return s;
	};
	RenegadeMapPoints::Node n, start;
	const char *r = "MS_AI_Rally_Point";
	const char *p = "MS_AI_Patrol_Point";
	Require(!Next(Kind::Rally, 0, false, start, 0, n), r, "empty level");
	{
		auto r0 = point(r, "0,4,0,0", 1);
		auto r1 = point(r, "0,4,1,1", 2);
		auto r2 = point(r, "1,4,1,0", 3);
		auto p0 = point(p, "0,3,0,0", 4);
		auto p1 = point(p, "0,3,1,0", 5);
		Require(Next(Kind::Rally, 0, true, start, 0, n) && n.id == 1 && n.center.Z == 1 &&
			n.Radius(Kind::Rally) == 20, r, "team and group start");
		Require(!Next(Kind::Rally, 0, true, n, 0, start), r, "infantry only");
		Require(Next(Kind::Rally, 0, false, n, 0, n) && n.id == 2 &&
			n.Radius(Kind::Rally) == 12, r, "next checkpoint");
		Require(!Next(Kind::Rally, 0, false, n, 0, start), r, "stop at end");
		Require(!Refresh(Kind::Rally, 1, false, n), r, "other team");
		r1->Destroyed(Handle(2));
		Require(!Refresh(Kind::Rally, 0, false, n), r, "destroyed");
		Require(!Next(Kind::Rally, 1, false, start, 0, n), r, "missing start");
		Require(Next(Kind::Patrol, 0, true, start, 0, n) && n.id == 4, p, "patrol start");
		auto p2 = point(p, "0,7,0,1", 6);
		Require(Next(Kind::Patrol, 0, true, n, 0, n) && n.id == 5, p, "patrol advance");
		RenegadeMapPoints::Node car = n;
		Require(Next(Kind::Patrol, 0, false, n, 0, n) && n.id == 6, p, "change group");
		Require(Next(Kind::Patrol, 0, true, car, 0, car) && car.id == 4, p, "vehicle wrap");
		// The save loader assigns remapped owners without a second Created callback.
		*p2->Get_Owner_Ptr() = Handle(7);
		Require(!Refresh(Kind::Patrol, 0, false, n), p, "old owner");
		Require(Next(Kind::Patrol, 0, false, start, 1, n) && n.id == 7, p, "new owner");
	}
	Require(!Next(Kind::Patrol, 0, false, start, 0, n) &&
		!Next(Kind::Rally, 0, false, start, 0, n), p, "round cleanup");
	Require(Set_Script_Commands(&original), p, "restore command table");
	std::puts("script_autosave.map_points=PASS");
}

} // namespace

int Run_Script_Autosave_Probe()
{
	ScriptCommandsClass api;
	api.Commands = Get_Script_Commands();
	Require(Set_Script_Commands(&api), "provider", "command ABI");
	const int count = Get_Script_Count();
	const int retail_factories = 1636;
	const int map_points = 2;
	const int tt_events = 102;
	Require(count == retail_factories + 1 + map_points + tt_events, "provider", "retail, tutorial and TT registrations");
	std::set<std::string> names;
	size_t fields = 0;
	for (int i = 0; i < count; ++i) {
		const char *name = Get_Script_Name(i);
		Require(name && *name && names.insert(name).second, "provider", "factory name");
		Script script(Create_Script(name), Destroy_Script);
		Require(script && std::strcmp(script->Get_Name(), name) == 0, name, "factory ownership");
		// Test_Cinematic uses a separate save format and has its own tests.
		if (!std::strcmp(name, "Test_Cinematic") || !std::strcmp(name, "JFW_Cinematic")) continue;
		auto saved = Save(*script);
		for (const auto &field : saved)
			std::printf("script_field %s %u %zu\n", name, field.first, field.second.size());
		fields += saved.size();
	}
	Require(names.count("MTU_Lesson_Hints") == 1, "provider", "tutorial extension");
	std::printf("script_autosave.factories=%d fields=%zu\n", count, fields);
	std::fflush(stdout);
	for (const auto &item : cases) CheckEnum(item);
	CheckCampaignFields();
	CheckMapPoints(api);
	CheckSoundResume(api);
	CheckSpeechLines();
	CheckMapEvents(api);
	CheckObjectiveEvents(api);
	std::puts("script_autosave.pc_and_legacy_enum_fields=23 PASS");
	return 0;
}

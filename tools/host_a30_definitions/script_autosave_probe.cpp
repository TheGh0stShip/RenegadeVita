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

} // namespace

int Run_Script_Autosave_Probe()
{
	ScriptCommandsClass api;
	api.Commands = Get_Script_Commands();
	Require(Set_Script_Commands(&api), "provider", "command ABI");
	const int count = Get_Script_Count();
	const int retail_factories = 1636;
	Require(count == retail_factories + 1, "provider", "retail factories plus tutorial extension");
	std::set<std::string> names;
	size_t fields = 0;
	for (int i = 0; i < count; ++i) {
		const char *name = Get_Script_Name(i);
		Require(name && *name && names.insert(name).second, "provider", "factory name");
		Script script(Create_Script(name), Destroy_Script);
		Require(script && std::strcmp(script->Get_Name(), name) == 0, name, "factory ownership");
		// Test_Cinematic uses a separate save format and has its own tests.
		if (std::strcmp(name, "Test_Cinematic") == 0) continue;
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
	std::puts("script_autosave.pc_and_legacy_enum_fields=23 PASS");
	return 0;
}

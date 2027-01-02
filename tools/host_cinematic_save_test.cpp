#include <algorithm>
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>
#include <string>

// Exercise the original script directly; only the chunk transport is a fixture.
#define RENEGADE_TT_CINEMATIC_TEST 1
#include "../staging/scripts/Test_Cinematic.cpp"

static int SceneNearest, SceneStopped, SceneMessages, SceneAnimations;
static GameObject *SceneActor()
{
	alignas(16) static unsigned char handle[16];
	return reinterpret_cast<GameObject *>(handle);
}
namespace RenegadeScene {
int Nearest(GameObject *, const char *name)
{
	assert(!strcmp(name, "SceneActor"));
	++SceneNearest;
	return 7;
}
void Stop(GameObject *obj)
{
	assert(obj == SceneActor());
	++SceneStopped;
}
void Message(const char *s, int team, int r, int g, int b)
{
	assert(!strcmp(s, "Hello, World") && team == 1 && r == 50 && g == 100 && b == 150);
	++SceneMessages;
}
}

struct SavedField {
	int id;
	std::vector<unsigned char> bytes;
};
struct SavedChunk {
	unsigned id;
	std::vector<SavedField> fields;
};
class ScriptSaver {
public:
	std::vector<SavedChunk> chunks;
	bool open = false;
};
class ScriptLoader {
public:
	const std::vector<SavedChunk> &chunks;
	size_t chunk = 0;
	size_t field = 0;
	explicit ScriptLoader(const ScriptSaver &saved) : chunks(saved.chunks) {}
};

static Test_Cinematic *Running = nullptr;
static void Quiet(char *, ...) {}
static unsigned Clock = 1000;
static std::vector<std::string> PlayedCues;

static void Check_Command_Parameters()
{
	const std::vector<std::pair<std::string, std::vector<std::string>>> cases = {
		{"", {"", ""}},
		{" a , b ", {"a", "b", ""}},
		{"\"a,b\", c", {"a,b", "c", ""}},
		{",x,", {"", "x", "", ""}},
		{"\"unterminated", {"unterminated", ""}},
		{"one", {"one", "", ""}},
		{std::string(600, 'x') + ",end", {std::string(600, 'x'), "end", ""}},
	};
	for (const auto &item : cases) {
		Test_Cinematic script;
		assert(strcmp(script.Get_Next_Parameter(), "") == 0);
		std::string input = item.first;
		for (size_t i = 0; i < item.second.size(); ++i) {
			const char *value = i == 0 ? script.Get_First_Parameter(input.data()) : script.Get_Next_Parameter();
			assert(value != nullptr && item.second[i] == value);
		}
	}
	Test_Cinematic first, second;
	char first_input[] = "a,b";
	char second_input[] = "c,d";
	assert(strcmp(first.Get_First_Parameter(first_input), "a") == 0);
	assert(strcmp(second.Get_First_Parameter(second_input), "c") == 0);
	assert(strcmp(first.Get_Next_Parameter(), "b") == 0);
	assert(strcmp(second.Get_Next_Parameter(), "d") == 0);
	puts("Original cinematic command parameter parsing: 7 cases and independent cursors PASS");
}

static void Check_Saved_Command_Bounds()
{
	static_assert(sizeof(int) == 4, "Original saved command length is 32-bit");
	for (int length : {-1, 0, 200, 4}) {
		SavedField size_field = {CHUNKID_CONTROL_COMMAND_SIZE, std::vector<unsigned char>(sizeof(length))};
		memcpy(size_field.bytes.data(), &length, sizeof(length));
		ScriptSaver saved;
		saved.chunks.push_back({CHUNKID_CONTROL_LINES, {
			size_field, {CHUNKID_CONTROL_COMMAND, {'n', 'o', 'n', 'e'}}}});
		ScriptLoader loader(saved);
		Test_Cinematic restored;
		restored.Load(loader);
		assert(restored.Controls == nullptr);
	}
	puts("Original cinematic malformed command lengths and termination: 4 cases PASS");
}

int main()
{
	Check_Command_Parameters();
	ScriptCommands commands = {};
	commands.Debug_Message = Quiet;
	commands.Get_Sync_Time = []() { return Clock; };
	commands.Get_ID = [](GameObject *) { return 1; };
	commands.Start_Timer = [](GameObject *, ScriptClass *, float duration, int) {
		assert(duration >= 0);
	};
	commands.Destroy_Object = [](GameObject *) {};
	commands.Create_2D_Sound = [](const char *name) {
		PlayedCues.emplace_back(name);
		if (Running && !strcmp(name, "Primary")) {
			Running->Custom(nullptr, M00_CUSTOM_CINEMATIC_PRIMARY_KILLED, 0, nullptr);
			// A synchronous callback cannot free its caller's line.
			assert(!strcmp(name, "Primary"));
		}
		return static_cast<int>(PlayedCues.size());
	};
	commands.Begin_Chunk = [](ScriptSaver &saved, unsigned id) {
		assert(!saved.open);
		saved.chunks.push_back({id, {}});
		saved.open = true;
	};
	commands.End_Chunk = [](ScriptSaver &saved) { assert(saved.open); saved.open = false; };
	commands.Save_Data = [](ScriptSaver &saved, int id, int size, void *data) {
		assert(saved.open && size >= 0);
		const auto *bytes = static_cast<unsigned char *>(data);
		saved.chunks.back().fields.push_back({id, {bytes, bytes + size}});
	};
	commands.Open_Chunk = [](ScriptLoader &loader, unsigned *id) {
		if (loader.chunk == loader.chunks.size()) return false;
		*id = loader.chunks[loader.chunk].id;
		loader.field = 0;
		return true;
	};
	commands.Close_Chunk = [](ScriptLoader &loader) { ++loader.chunk; };
	commands.Load_Begin = [](ScriptLoader &loader, int *id) {
		const auto &fields = loader.chunks[loader.chunk].fields;
		if (loader.field == fields.size()) return false;
		*id = fields[loader.field].id;
		return true;
	};
	commands.Load_Data = [](ScriptLoader &loader, int size, void *data) {
		const auto &bytes = loader.chunks[loader.chunk].fields[loader.field].bytes;
		assert(size >= 0 && static_cast<size_t>(size) == bytes.size());
		memcpy(data, bytes.data(), bytes.size());
	};
	commands.Load_End = [](ScriptLoader &loader) { ++loader.field; };
	Commands = &commands;
	Check_Saved_Command_Bounds();

	for (bool camera : {false, true}) {
		Test_Cinematic original;
		original.IsCameraCinematic = camera;
		original.PrimaryKilled = false;
		original.Time = 12.25f;
		original.LastSyncTime = 975;
		original.ObjectSlots[3] = 123456;
		original.Add_Control_Line(13.0f, "Play_Animation,3,Example.Example,0");
		ScriptSaver saved;
		original.Save(saved);
		assert(!saved.open);
		Clock = 5000;
		ScriptLoader loader(saved);
		Test_Cinematic restored;
		restored.IsCameraCinematic = !camera;
		restored.Load(loader);
		assert(restored.IsCameraCinematic == camera);
		assert(restored.Time == original.Time && restored.LastSyncTime == 4975);
		assert(restored.ObjectSlots[3] == 123456 && restored.ObjectSlots[2] == 0);
		assert(restored.Controls && restored.Controls->Time == 13.0f);
		assert(strcmp(restored.Controls->Command, original.Controls->Command) == 0);
		assert(restored.Controls->Next == NULL);

		// Older saves have no camera-state microchunk; loading must be deterministic.
		for (auto &chunk : saved.chunks) {
			if (chunk.id != CHUNKID_VARIABLES) continue;
			chunk.fields.erase(std::remove_if(chunk.fields.begin(), chunk.fields.end(),
				[](const SavedField &field) { return field.id == 8; }), chunk.fields.end());
		}
		ScriptLoader legacy_loader(saved);
		Test_Cinematic legacy;
		legacy.IsCameraCinematic = true;
		legacy.Load(legacy_loader);
		assert(!legacy.IsCameraCinematic);
		Clock = 1000;
	}
	{
		Test_Cinematic original;
		original.IsCameraCinematic = false;
		original.PrimaryKilled = false;
		original.Time = 0;
		original.LastSyncTime = 1000;
		original.Add_Control_Line(0.5f, "Play_Audio,Cue_Before_Save");
		original.Add_Control_Line(1.5f, "Play_Audio,Cue_After_Save");
		Clock = 1600;
		original.Parse_Commands(NULL);
		assert((PlayedCues == std::vector<std::string>{"Cue_Before_Save"}));
		ScriptSaver saved;
		original.Save(saved);
		Clock = 5000;
		ScriptLoader loader(saved);
		Test_Cinematic restored;
		restored.Load(loader);
		restored.Parse_Commands(NULL);
		assert(PlayedCues.size() == 1);
		Clock = 5800;
		restored.Parse_Commands(NULL);
		assert(PlayedCues.size() == 1);
		Clock = 6000;
		restored.Parse_Commands(NULL);
		assert((PlayedCues == std::vector<std::string>{"Cue_Before_Save", "Cue_After_Save"}));
		assert(restored.Controls == NULL);
	}
	{
		Test_Cinematic nested;
		nested.IsCameraCinematic = false;
		nested.PrimaryKilled = false;
		nested.Time = 0;
		nested.LastSyncTime = Clock;
		nested.Add_Control_Line(0.0f, "Play_Audio,Primary");
		nested.Add_Control_Line(1.0f, "Play_Audio,Skipped");
		nested.Add_Control_Line(999001.0f, "Play_Audio,Tail");
		PlayedCues.clear();
		Running = &nested;
		nested.Parse_Commands(nullptr);
		Running = nullptr;
		assert((PlayedCues == std::vector<std::string>{"Primary", "Tail"}));
		assert(!nested.Controls && !nested.IsParsing && nested.PrimaryKilled);
		assert(!nested.Find_Slot_Object(-1) && !nested.Find_Slot_Object(40));
	}
	puts("Original cinematic primary callback and tail dispatch PASS");
	puts("Original cinematic pending audio executes once after save/load PASS");
	puts("Original cinematic save/load camera, clock, slots and commands PASS");
	{
		static int next;
		commands.Text_File_Open = [](const char *) { next = 0; return 1; };
		commands.Text_File_Get_String = [](int, char *buffer, int bytes) {
			const char *lines[] = {
				"0 Add_Object,40,Invalid", "0 Add_Object,3,SceneActor",
				"0 Play_Complete_Animation,3,run", "0 Show_Message,\"Hello, World\",1,50,100,150",
				"0.25 Stop_Animation,3", nullptr
			};
			if (!lines[next]) return false;
			snprintf(buffer, bytes, "%s", lines[next++]);
			return true;
		};
		commands.Text_File_Close = [](int) {};
		commands.Enable_Hibernation = [](GameObject *, bool) {};
		commands.Find_Object = [](int id) { return id == 7 ? SceneActor() : nullptr; };
		commands.Set_Animation = [](GameObject *obj, const char *name, bool loop, const char *part,
			float first, float last, bool blend) {
			assert(obj == SceneActor() && !strcmp(name, "run") && !loop && !part);
			assert(first == 0 && last == -1 && !blend);
			++SceneAnimations;
		};
		JFW_Cinematic scene;
		scene.SetFactory(&_JFW_CinematicRegistrant);
		scene.Set_Parameters_String("scene.txt,1");
		scene.Created(nullptr);
		assert(scene.WaitingForStart && scene.Controls && !SceneNearest);
		scene.Custom(nullptr, 10005, 1234, nullptr);
		ScriptSaver paused;
		scene.Save(paused);
		ScriptLoader loader(paused);
		JFW_Cinematic restored;
		restored.SetFactory(&_JFW_CinematicRegistrant);
		restored.Set_Parameters_String("scene.txt,1");
		restored.Load(loader);
		assert(restored.WaitingForStart && restored.ObjectSlots[5] == 1234);
		Clock += 9000;
		restored.Timer_Expired(nullptr, 0);
		assert(restored.Time == 0 && !SceneNearest);
		restored.Custom(nullptr, 99000, 0, nullptr);
		assert(!restored.WaitingForStart && restored.Time == 0 && restored.ObjectSlots[3] == 7);
		assert(SceneNearest == 1 && SceneAnimations == 1 && SceneMessages == 1 && !SceneStopped);
		Clock += 200;
		restored.Custom(nullptr, 99000, 0, nullptr);
		Clock += 50;
		restored.Timer_Expired(nullptr, 0);
		assert(SceneNearest == 1 && SceneAnimations == 1 && SceneMessages == 1 && SceneStopped == 1);
	}
	puts("TT cinematic delayed start, restored slots, animation and local message PASS");
	Commands = NULL;
	return 0;
}

// Retail-free observation of the registered M01 callbacks. Object arguments
// are opaque identities. Nothing advances time, loads a world or runs AI.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

#include "../../staging/scripts/scripts.h"
#include "ScriptRegistrar.h"
#include "mission1.h"

namespace {

void Check(bool ok, const char *what)
{
	if (!ok) {
		std::fprintf(stderr, "M01 reinforcement contract failed at %s\n", what);
		std::abort();
	}
}

// The first six IDs come from the persisted M01.LDD script owners. The
// building is the mission constant. The other tokens are fixture identities.
struct alignas(16) Token {
	int id;
	GameObject *ptr() { return reinterpret_cast<GameObject *>(this); }
};
Token site{100031}, mission{100376}, inside{123846}, outside{123847}, monitor{124044}, speech{124260};
Token building{M01_HAND_OF_NOD_JDG}, player{1}, first{2}, second{3}, host{4};
const int conversation = 1017;

struct Event {
	GameObject *from, *to;
	int parameter;
	float delay;
};
struct Trace {
	std::vector<Event> events;
	std::vector<std::string> controls;
	std::vector<GameObject *> speakers;
	std::vector<int> moves;
	float building_health = 1.0f;
	bool first_alive = true;
	int conversations = 0, started = 0, monitored = 0, removed = 0;
	GameObject *damaged = nullptr;
} trace;

using Script = std::unique_ptr<GameObjObserverClass>;

Script Create(const char *name, Token &owner)
{
	Script script(ScriptRegistrar::CreateScript(name));
	Check(script != nullptr, name);
	script->Attach(owner.ptr());
	script->Created(owner.ptr());
	return script;
}

void Expect_Event(size_t index, Token &from, Token &to, int param, float delay)
{
	Check(index < trace.events.size(), "missing event");
	const Event &event = trace.events[index];
	Check(event.from == from.ptr() && event.to == to.ptr() && event.parameter == param &&
		event.delay == delay, "sender / receiver / parameter / delay");
}

void Deliver(const Script &script, size_t index)
{
	Check(index < trace.events.size(), "missing callback input");
	const Event event = trace.events[index];
	script->Custom(event.to, 0, event.parameter, event.from);
}

ScriptCommands Recorder()
{
	ScriptCommands api = {};
	api.Find_Object = [](int id) -> GameObject * {
		for (auto *token : {&mission, &site, &building, &monitor, &speech, &first, &second, &player}) {
			if (id == token->id && (token != &first || trace.first_alive)) return token->ptr();
		}
		return nullptr;
	};
	api.Get_ID = [](GameObject *obj) {
		Check(obj == first.ptr() || obj == second.ptr(), "actor ID lookup");
		return obj == first.ptr() ? first.id : second.id;
	};
	api.Get_Health = [](GameObject *obj) {
		Check(obj == building.ptr(), "building lookup");
		return trace.building_health;
	};
	api.Get_Position = [](GameObject *) { return Vector3(0, 0, 0); };
	api.Get_A_Star = [](const Vector3 &) { return player.ptr(); };
	api.Get_Random = [](float lo, float hi) {
		Check((lo == 0 && hi == 2) || (lo == 2 && hi == 4), "two authored delay windows");
		return (lo + hi) * 0.5f;
	};
	api.Send_Custom_Event = [](GameObject *from, GameObject *to, int type, int param, float delay) {
		Check(type == 0, "custom event type");
		trace.events.push_back({from, to, param, delay});
	};
	api.Create_Object = [](const char *type, const Vector3 &) {
		Check(std::strcmp(type, "Invisible_Object") == 0, "cinematic controller type");
		return host.ptr();
	};
	api.Set_Facing = [](GameObject *obj, float) { Check(obj == host.ptr(), "controller facing"); };
	api.Attach_Script = [](GameObject *obj, const char *name, const char *params) {
		Check(obj == host.ptr() && std::strcmp(name, "Test_Cinematic") == 0, "cinematic owner");
		trace.controls.emplace_back(params);
	};
	api.Set_Wind = [](float, float, float, float) {};
	api.Set_Rain = [](float, float, bool) {};
	api.Set_Lightning = [](float, float, float, float, float, float) {};
	api.Reveal_Encyclopedia_Character = api.Reveal_Encyclopedia_Building =
		api.Reveal_Encyclopedia_Vehicle = api.Reveal_Encyclopedia_Weapon = [](int) { return true; };
	api.Enable_Hibernation = api.Set_Innate_Is_Stationary = [](GameObject *, bool) {};
	api.Innate_Soldier_Enable_Gunshot_Heard = api.Innate_Soldier_Enable_Bullet_Heard =
		[](GameObject *, bool) { return true; };
	api.Action_Goto = [](GameObject *, const ActionParamsStruct &params) { trace.moves.push_back(params.ActionID); };
	api.Apply_Damage = [](GameObject *obj, float, const char *, GameObject *) { trace.damaged = obj; };
	api.Create_Conversation = [](const char *name, int priority, float distance, bool interruptible) {
		Check(std::strcmp(name, "M01_GDI_HON_MCT") == 0 && priority == 100 &&
			distance == 1000 && !interruptible, "original MCT explanation");
		++trace.conversations;
		return conversation;
	};
	api.Join_Conversation = [](GameObject *actor, int id, bool, bool, bool) {
		Check(id == conversation, "join conversation");
		trace.speakers.push_back(actor);
	};
	api.Start_Conversation = [](int id, int action) {
		Check(id == conversation && action == conversation, "conversation action ID");
		++trace.started;
	};
	api.Monitor_Conversation = [](GameObject *obj, int id) {
		Check(obj == speech.ptr() && id == conversation, "speech zone monitors conversation");
		++trace.monitored;
	};
	api.Destroy_Object = [](GameObject *obj) {
		Check(obj == speech.ptr(), "remove speech zone");
		++trace.removed;
	};
	return api;
}

void Check_Drops()
{
	trace = {};
	auto controller = Create("M01_Mission_Controller_JDG", mission);
	auto sam = Create("M01_HandOfNod_SAMSite_Script", site);
	sam->Killed(site.ptr(), player.ptr());
	Expect_Event(0, site, mission, M01_HON_SAMSITE_HAS_BEEN_DESTROYED_JDG, 5);
	trace.building_health = 0;
	Deliver(controller, 0);
	Check(trace.events.size() == 1 && trace.controls.empty(), "destroyed building suppresses drops");
	trace.building_health = 1;
	Deliver(controller, 0);
	Check(trace.events.size() == 4, "announcement and two drops");
	Expect_Event(1, mission, mission, M01_ANNOUNCE_REINFORCEMENTS_JDG, 3);
	Expect_Event(2, mission, mission, M01_SEND_HON_REINFORCEMENTS_A_JDG, 1);
	Expect_Event(3, mission, mission, M01_SEND_HON_REINFORCEMENTS_B_JDG, 3);
	Deliver(controller, 2);
	Deliver(controller, 3);
	Check(trace.controls == std::vector<std::string>{"X1I_GDI_HON_TroopDrop01a.txt",
		"X1I_GDI_HON_TroopDrop01b.txt"}, "paired control files");
}

void Check_Speech(bool player_first, bool backup)
{
	trace = {};
	auto watch = Create("M01_HON_WarroomController_JDG", monitor);
	auto zone = Create("M01_GiveMCTSpeech_Zone_JDG", speech);
	auto in_zone = Create("M01_Havoc_In_WarroomZone_JDG", inside);
	auto out_zone = Create("M01_Havoc_Out_WarroomZone_JDG", outside);
	auto one = Create("M01_HON_Chinook_Spawned_Soldier_01_GDI_JDG", first);
	auto two = Create("M01_HON_Chinook_Spawned_Soldier_02_GDI_JDG", second);
	Expect_Event(0, first, monitor, M01_ROPE_IS_SENDING_ID_JDG, 0);
	Expect_Event(1, first, speech, M01_ROPE_IS_SENDING_ID_JDG, 0);
	Expect_Event(2, second, monitor, M01_WAYPATH_IS_SENDING_ID_JDG, 0);
	Expect_Event(3, second, speech, M01_WAYPATH_IS_SENDING_ID_JDG, 0);
	Deliver(watch, 0);
	Deliver(zone, 1);
	Deliver(watch, 2);
	Deliver(zone, 3);
	Token &leader = backup ? second : first;
	const auto &actor = backup ? two : one;
	trace.first_alive = !backup;
	actor->Animation_Complete(leader.ptr(), "unrelated");
	Check(trace.events.size() == 4, "unrelated animation");
	actor->Animation_Complete(leader.ptr(), "S_A_Human.H_A_TroopDrop");
	Expect_Event(4, leader, leader, M01_WALKING_WAYPATH_01_JDG, 0);
	Deliver(actor, 4);
	in_zone->Entered(inside.ptr(), leader.ptr());
	const size_t entry = trace.events.size();
	in_zone->Entered(inside.ptr(), player.ptr());
	Expect_Event(entry, inside, monitor, M01_PLAYER_IS_INSIDE_REFINERY_JDG, 0);
	Deliver(watch, entry);
	watch->Entered(monitor.ptr(), leader.ptr());
	Expect_Event(entry + 1, monitor, leader, M01_START_ACTING_JDG, 0);
	Deliver(actor, entry + 1);
	Check(trace.moves == std::vector<int>{M01_WALKING_WAYPATH_01_JDG, M01_WALKING_WAYPATH_02_JDG},
		"two movement stages");
	auto enter = [&]() {
		const size_t index = trace.events.size();
		zone->Entered(speech.ptr(), player.ptr());
		Expect_Event(index, speech, speech, M01_MODIFY_YOUR_ACTION_JDG, 0);
		Deliver(zone, index);
	};
	if (player_first) enter();
	Check(!trace.conversations, "player alone cannot start the speech");
	const size_t arrived = trace.events.size();
	actor->Action_Complete(leader.ptr(), M01_WALKING_WAYPATH_02_JDG, ACTION_COMPLETE_NORMAL);
	Expect_Event(arrived, leader, speech, M01_START_ACTING_JDG, 0);
	Deliver(zone, arrived);
	Expect_Event(arrived + 1, speech, speech, M01_MODIFY_YOUR_ACTION_JDG, 0);
	Deliver(zone, arrived + 1);
	if (!player_first) {
		Check(!trace.conversations, "actor alone cannot start the speech");
		enter();
	}
	enter();
	Check(trace.conversations == 1 && trace.started == 1 && trace.monitored == 1 &&
		trace.speakers == std::vector<GameObject *>{leader.ptr(), player.ptr()}, "single conversation and participants");
	zone->Action_Complete(speech.ptr(), conversation + 1, ACTION_COMPLETE_CONVERSATION_ENDED);
	Check(!trace.removed, "other conversation completion ignored");
	const size_t finished = trace.events.size();
	zone->Action_Complete(speech.ptr(), conversation, ACTION_COMPLETE_CONVERSATION_ENDED);
	Check(trace.removed == 1 && trace.events.size() == finished + (backup ? 1 : 2), "release surviving actors");
	if (!backup) Expect_Event(finished, speech, first, M01_GOTO_INNATE_JDG, 0);
	Expect_Event(trace.events.size() - 1, speech, second, M01_GOTO_INNATE_JDG, 0);
	const size_t leave = trace.events.size();
	out_zone->Entered(outside.ptr(), player.ptr());
	Expect_Event(leave, outside, monitor, M01_PLAYER_IS_OUTSIDE_REFINERY_JDG, 0);
	Deliver(watch, leave);
	watch->Entered(monitor.ptr(), leader.ptr());
	Check(trace.damaged == leader.ptr(), "outside-player branch");
}

void Check_Replacement()
{
	trace = {};
	auto watch = Create("M01_HON_WarroomController_JDG", monitor);
	auto one = Create("M01_HON_Chinook_Spawned_Soldier_01_GDI_JDG", first);
	auto two = Create("M01_HON_Chinook_Spawned_Soldier_02_GDI_JDG", second);
	Deliver(watch, 0);
	Deliver(watch, 2);
	one->Killed(first.ptr(), player.ptr());
	Expect_Event(4, first, monitor, M01_IVE_BEEN_KILLED_JDG, 0);
	Deliver(watch, 4);
	Check(trace.controls.empty(), "one loss does not trigger a replacement");
	two->Killed(second.ptr(), player.ptr());
	Expect_Event(5, second, monitor, M01_IVE_BEEN_KILLED_JDG, 0);
	Deliver(watch, 5);
	Check(trace.controls == std::vector<std::string>{"X1I_GDI_HON_TroopDrop01a.txt"},
		"two losses trigger only the first drop");
}

} // namespace

int Run_M01_Reinforcements_Probe()
{
	ScriptCommands api = Recorder();
	ScriptCommands *previous = Commands;
	Commands = &api;
	Check_Drops();
	Check_Replacement();
	for (bool player_first : {false, true}) {
		for (bool backup : {false, true}) Check_Speech(player_first, backup);
	}
	Commands = previous;
	std::puts("M01 registered callback contract PASS drops=2 speech_cases=4 replacements=1");
	return 0;
}

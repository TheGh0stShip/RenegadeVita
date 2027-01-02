// Run through the original provider, parameter parser and observer dispatch.
// Compare the actual objective and radar commands rather than just factory names.
void CheckObjectiveEvents(ScriptCommandsClass &original)
{
	static std::string events;
	static ScriptClass *receiver;
	static int timers;
	ScriptCommands commands = *original.Commands;
	commands.Find_Object = Handle;
	commands.Get_ID = HandleID;
	commands.Get_Player_Type = [](GameObject *obj){return HandleID(obj) % 2;};
	commands.Reveal_Map = []{events += "map";};
	commands.Mission_Complete = [](bool won){events += won ? "won" : "lost";};
	commands.Set_Num_Tertiary_Objectives = [](int count){
		Require(count == 7, "count", "value");
		events += "count";
	};
	commands.Add_Objective = [](int id, int kind, int status, int title, char *sound, int description){
		Require(id == 42 && kind == 2 && title == 456 && description == 987 &&
			!std::strcmp(sound, "voice"), "add", "objective fields");
		events += status == OBJECTIVE_STATUS_HIDDEN ? "hidden" : status == 2 ? "add" : "?";
	};
	commands.Remove_Objective = [](int id){
		Require(id == 42, "remove", "id");
		events += "remove";
	};
	commands.Change_Objective_Type = [](int id, int type){
		Require(id == 42 && type == 2, "change", "type");
		events += "change";
	};
	commands.Set_Objective_Status = [](int id, int status){
		Require(id == 42 && status == 3, "status", "value");
		events += "status";
	};
	commands.Set_Objective_Radar_Blip = [](int id, const Vector3 &p){
		Require(id == 42 && p.X == 1 && p.Y == -3 && p.Z == 5, "blip", "position");
		events += "location";
	};
	commands.Set_Objective_Radar_Blip_Object = [](int id, GameObject *target){
		Require(id == 42 && target == Handle(7), "blip", "object");
		events += "track";
	};
	commands.Set_Objective_HUD_Info = [](int id, float priority, const char *texture, int text){
		Require(id == 42 && priority == 0.5f && !std::strcmp(texture,"pog") && text == 129, "HUD", "info");
		events += "info";
	};
	commands.Set_Objective_HUD_Info_Position = [](int id, float priority, const char *texture, int text, const Vector3 &p){
		Require(id == 42 && priority == 0.5f && !std::strcmp(texture,"pog") && text == 129 &&
			p.X == 1 && p.Y == -3 && p.Z == 5, "HUD", "at position");
		events += "position";
	};
	commands.Set_HUD_Help_Text = [](int text, const Vector3 &rgb){
		Require(text == 112 && rgb.X == 0 && rgb.Y == 51.0f/255 && rgb.Z == 1, "help", "text and color");
		events += "help";
	};
	commands.Add_Radar_Marker = [](int id, const Vector3 &p, int shape, int color){
		Require(id == 43 && p.X == 1 && p.Y == -3 && p.Z == 5 && shape == 4 && color == 2, "marker", "fields");
		events += "mark";
	};
	commands.Clear_Radar_Marker = [](int id){
		Require(id == 43, "clear", "marker");
		events += "clear";
	};
	commands.Set_Obj_Radar_Blip_Shape = [](GameObject *obj, int shape){
		Require(obj == Handle(1) && shape == 4, "icon", "shape");
		events += "shape";
	};
	commands.Set_Obj_Radar_Blip_Color = [](GameObject *obj, int color){
		Require(obj == Handle(1) && color == 2, "icon", "color");
		events += "color";
	};
	commands.Start_Timer = [](GameObject *obj, ScriptClass *script, float seconds, int id){
		Require(obj == Handle(7) && script == receiver && seconds == 1.25f && id == 23, "timer", "attributes");
		++timers;
	};
	commands.Send_Custom_Event = [](GameObject *from, GameObject *to, int type, int data, float delay){
		Require(from == Handle(1) && data == 0 && delay == 0, "objective", "synchronous event");
		if (type == 72) {
			Require(to == from, "add", "self trigger");
			events += "trigger";
			return;
		}
		Require(type == 81 && to == Handle(7) && receiver, "timer", "recipient");
		const int before = timers;
		receiver->Custom(to, type, 1, from);
		receiver->Custom(to, type, 0, Handle(3));
		receiver->Custom(Handle(6), type, 0, from);
		receiver->Custom(to, 80, 0, from);
		Require(timers == before, "timer", "ignore unrelated events");
		receiver->Custom(to, type, data, from);
		Require(timers == before + 1, "timer", "arm exactly once");
	};
	ScriptCommandsClass mock;
	mock.Commands = &commands;
	Require(Set_Script_Commands(&mock), "objective", "command table");
	auto *obj = Handle(1), *other = Handle(2);
	std::set<std::string> names;
	auto make = [&](const char *name, const char *args, GameObject *owner){
		Script script(Create_Script(name), Destroy_Script);
		Require(bool(script), name, "factory");
		names.insert(name);
		script->Set_Parameters_String(args);
		script->Attach(owner);
		return script;
	};
	auto expect = [&](const char *name, const char *want){
		Require(events == want, name, want);
		events.clear();
	};
	auto check = [&](const char *name, const char *args, const char *want, bool message = true){
		auto script = make(name, args, obj);
		script->Created(obj);
		if (message) {
			script->Custom(obj, 8, 9, other);
			expect(name, "");
			script->Custom(obj, 9, 8, other);
		}
		expect(name, want);
	};
	check("JFW_Add_Objective_Startup", "42,2,456,voice,987", "hidden", false);
	check("JFW_Reveal_Map", "", "map", false);
	check("JFW_Set_Objective_Status_Custom", "9,42,3", "status");
	check("JFW_Set_Objective_Radar_Blip_Custom", "9,42,1 -3 5", "location");
	check("JFW_Set_Objective_Radar_Blip_Object_Custom", "9,42,7", "track");
	check("JFW_Set_Objective_Radar_Blip_Object_Custom", "9,42,15", "");
	check("JFW_Set_Objective_HUD_Info_Custom", "9,42,0.5,pog,129", "info");
	check("JFW_Set_Objective_HUD_Info_Position_Custom", "9,42,0.5,pog,129,1 -3 5", "position");
	check("JFW_Mission_Complete_Custom", "9,0", "lost");
	check("JFW_HUD_Help_Text", "9,112,0,51,255", "help");
	check("JFW_Add_Radar_Marker", "9,43,1 -3 5,4,2", "mark");
	check("JFW_Clear_Radar_Marker", "9,43", "clear");
	check("JFW_Set_Radar_Blip_State", "9,2,4", "colorshape");
	check("JFW_Add_Objective", "0,0,42,2,456,2,voice,987,81,72", "addtrigger", false);
	check("JFW_Set_Objective_Status", "3,9,42,3,81", "status");
	check("JFW_Change_Objective_Type", "3,9,42,2,81", "change");
	check("JFW_Set_Objective_Radar_Blip", "3,9,42,1 -3 5,81", "location");
	check("JFW_Set_Objective_Radar_Blip_Object", "3,9,42,7,81", "track");
	check("JFW_Set_Objective_Radar_Blip_Object", "3,9,42,15,81", "");
	check("JFW_Set_Objective_HUD_Info", "3,9,42,0.5,pog,129,81", "info");
	check("JFW_Set_Objective_HUD_Info_Position", "3,9,42,0.5,pog,129,1 -3 5,81", "position");
	check("JFW_Set_Num_Tertary_Objectives", "3,9,7,81", "count");
	check("JFW_Mission_Complete", "3,9,1,81", "won");
	auto enter = make("JFW_Remove_Objective", "1,0,42,81", obj);
	auto death = make("JFW_Remove_Objective", "2,0,42,81", obj);
	auto poke = make("JFW_Remove_Objective", "4,0,42,81", obj);
	enter->Entered(obj, nullptr);
	enter->Entered(obj, Handle(3));
	enter->Killed(obj, other);
	death->Poked(obj, other);
	poke->Entered(obj, other);
	expect("triggers", "");
	enter->Entered(obj, other);
	death->Killed(obj, other);
	poke->Poked(obj, other);
	expect("triggers", "removeremoveremove");

	for (int repeat = 0; repeat <= 1; ++repeat) {
		const char *name = "JFW_Remove_Objective";
		const char *args = "5,23,42,81";
		auto *to = Handle(7);
		auto timed = make(name, args, to);
		receiver = timed.get();
		timers = 0;
		timed->Custom(to, 81, 0, obj);
		check("JFW_Start_Timer", "0,0,15,23,1.25,1,81", "", false);
		Require(!timers, name, "no timer without a valid request");
		check("JFW_Start_Timer", repeat ? "0,0,7,23,1.25,1,81" : "0,0,7,23,1.25,0,81", "", false);
		timed->Custom(to, 81, 0, obj);
		auto fields = Save(*timed);
		Require(timers == 1 && fields.size() == 3, name, "no stale timer request");
		timed = make(name, args, to);
		receiver = timed.get();
		for (const auto &f : fields) Require(Load(*timed, f.first, f.second), name, "load");
		Require(Save(*timed) == fields, name, "countdown round trip");
		timed->Timer_Expired(to, 22);
		Require(timers == 1, name, "ignore unrelated timer");
		expect(name, "");
		timed->Timer_Expired(to, 23);
		expect(name, "remove");
		Require(timers == 1 + repeat, name, "repeat after reload");
		receiver = nullptr;
	}
	Require(names.size() == 23, "objectives", "all handlers exercised");
	std::printf("script_autosave.tt_objectives=%zu PASS\n", names.size());
	Require(Set_Script_Commands(&original), "objectives", "restore commands");
}

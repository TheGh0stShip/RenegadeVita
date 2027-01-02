// Map script compatibility with Jonathan Wilson's JFW registrations in
// Tiberian Technologies Scripts 4.8 Update 4. The names and parameter
// layouts below are the public map interface. These native handlers use
// the original EA script provider, timers, observers and save commands.
#include "../../staging/scripts/scripts.h"
#include "renegade_tt_scene.h"

#include <climits>
#include <cmath>
#include <strings.h>

namespace {
template<class T> class Binding final : public ScriptFactory {
	const typename T::Kind kind;
public:
	Binding(typename T::Kind code, const char *name, const char *parameters)
		: ScriptFactory(name, parameters), kind(code) {}

	ScriptImpClass *Create() override
	{
		auto *script = new T(kind);
		script->SetFactory(this);
		script->Register_Auto_Save_Variables();
		return script;
	}
};

// Timer parameters belong to the current, synchronous command on the game
// thread. Keep the event's integer parameter at zero. No object address
// crosses a save file or the network. Nested relays install their own scope.
struct Countdown {
	GameObject *from, *to;
	int message, number;
	float seconds;
	bool repeat;
};
const Countdown *activeCountdown = nullptr;

class EventScript : public ScriptImpClass {
protected:
	bool Accept(GameObject *actor, const char *field = "Player_Type")
	{
		if (!actor) return false;
		const int side = Get_Int_Parameter(field);
		if (side == 3) return actor == Commands->Get_A_Star(Commands->Get_Position(Owner()));
		return side == 2 || side == Commands->Get_Player_Type(actor);
	}

	void Send(GameObject *from, GameObject *to, int message, int data = 0, float delay = 0,
		const Countdown *request = nullptr)
	{
		// Immediate custom events are synchronous. Contain accidental cycles
		// between map relays on the game thread without adding frame work.
		static unsigned depth = 0;
		if (!to || !std::isfinite(delay) || depth >= 32) return;
		const auto *outer = activeCountdown;
		activeCountdown = request;
		++depth;
		Commands->Send_Custom_Event(from, to, message, data, delay);
		--depth;
		activeCountdown = outer;
	}

	GameObject *Target(const char *field = "ID")
	{
		return Commands->Find_Object(Get_Int_Parameter(field));
	}

	void Schedule(GameObject *obj, float delay, int id)
	{
		if (std::isfinite(delay)) Commands->Start_Timer(obj, this, delay, id);
	}
};

struct Cue final : EventScript {
	enum class Kind {
		Startup, Custom, AtPosition, AtSender, AtBone, SetTrack, FadeTrack, StopTrack,
		EnterSet, EnterFade, EnterStop, Entry, EntryAtActor, Poke, PokeAt, PokeOnce,
		PokeOnceAt, Damage, DamageAt, LowHealth, LowHealthAt
	};
	const Kind kind;
	explicit Cue(Kind code) : kind(code) {}
	bool ready = true;

	void Register_Auto_Save_Variables() override
	{
		switch (kind) {
		case Kind::Damage: case Kind::DamageAt: case Kind::LowHealth: case Kind::LowHealthAt:
		case Kind::PokeOnce: case Kind::PokeOnceAt:
			Auto_Save_Field(&ready, 1);
			break;
		default: break;
		}
	}

	void Created(GameObject *) override
	{
		if (kind == Kind::Startup) {
			Commands->Create_2D_Sound(Get_Parameter("Sound"));
			Destroy_Script();
		}
	}

	void Track()
	{
		switch (kind) {
		case Kind::SetTrack: case Kind::EnterSet:
			Commands->Set_Background_Music(Get_Parameter("Music"));
			break;
		case Kind::FadeTrack: case Kind::EnterFade:
			Commands->Fade_Background_Music(Get_Parameter("Music"),
				Get_Int_Parameter("unk1"), Get_Int_Parameter("unk2"));
			break;
		case Kind::StopTrack: case Kind::EnterStop:
			Commands->Stop_Background_Music();
			break;
		default: break;
		}
	}

	void Custom(GameObject *obj, int type, int, GameObject *sender) override
	{
		switch (kind) {
		case Kind::SetTrack: case Kind::FadeTrack: case Kind::StopTrack:
			if (type == Get_Int_Parameter("Message")) Track();
			break;
		case Kind::Custom: case Kind::AtPosition: case Kind::AtSender: case Kind::AtBone: {
			if (type != Get_Int_Parameter("Message")) break;
			const char *preset = Get_Parameter("Preset");
			if (kind == Kind::Custom) Commands->Create_2D_Sound(preset);
			if (kind == Kind::AtPosition) Commands->Create_Sound(preset, Get_Vector3_Parameter("Position"), obj);
			if (kind == Kind::AtSender && sender) Commands->Create_Sound(preset, Commands->Get_Position(sender), obj);
			if (kind == Kind::AtBone) Commands->Create_3D_Sound_At_Bone(preset, obj, Get_Parameter("Bone"));
			break;
		}
		default: break;
		}
	}

	void Entered(GameObject *obj, GameObject *actor) override
	{
		switch (kind) {
		case Kind::EnterSet: case Kind::EnterFade: case Kind::EnterStop:
			// Never change the host's soundtrack when a different player enters.
			if (actor && actor == Commands->Get_The_Star()) Track();
			break;
		case Kind::Entry: case Kind::EntryAtActor:
			if (!Accept(actor)) return;
			if (kind == Kind::Entry) Commands->Create_2D_Sound(Get_Parameter("Sound"));
			else Commands->Create_Sound(Get_Parameter("Sound"), Commands->Get_Position(actor), obj);
			break;
		default: break;
		}
	}

	void Poked(GameObject *obj, GameObject *actor) override
	{
		const bool cooldown = kind == Kind::PokeOnce || kind == Kind::PokeOnceAt;
		if ((!cooldown && kind != Kind::Poke && kind != Kind::PokeAt) || !ready || !Accept(actor)) return;
		if (cooldown) {
			ready = false;
			Schedule(obj, Get_Float_Parameter("Time"), Get_Int_Parameter("TimerNum"));
		}
		const char *name = Get_Parameter("Sound");
		if (kind == Kind::PokeAt || kind == Kind::PokeOnceAt)
			Commands->Create_Sound(name, Get_Vector3_Parameter("Position"), obj);
		else Commands->Create_2D_Sound(name);
	}

	void Timer_Expired(GameObject *, int number) override
	{
		if ((kind == Kind::PokeOnce || kind == Kind::PokeOnceAt) &&
			number == Get_Int_Parameter("TimerNum")) ready = true;
	}

	void Damaged(GameObject *obj, GameObject *, float amount) override
	{
		const bool range = kind == Kind::LowHealth || kind == Kind::LowHealthAt;
		if (!range && kind != Kind::Damage && kind != Kind::DamageAt) return;
		// The single-threshold 2D variant only samples on positive damage.
		if (kind == Kind::Damage && amount <= 0) return;
		const float hp = Commands->Get_Health(obj);
		if (hp > Get_Float_Parameter(range ? "MinHealth" : "Health")) {
			if (!range || hp >= Get_Float_Parameter("MaxHealth")) ready = true;
		} else if (ready) {
			ready = false;
			const char *name = Get_Parameter("Sound");
			if (kind == Kind::DamageAt || kind == Kind::LowHealthAt)
				Commands->Create_Sound(name, Commands->Get_Position(obj) + Get_Vector3_Parameter("Offset"), obj);
			else Commands->Create_2D_Sound(name);
		}
	}
};

Binding<Cue> cueBindings[] = {
	{Cue::Kind::Startup, "JFW_2D_Sound_Startup",
		"Sound:string"},
	{Cue::Kind::Custom, "JFW_2D_Sound_Custom",
		"Message:int,Preset:string"},
	{Cue::Kind::AtPosition, "JFW_3D_Sound_Custom",
		"Message:int,Preset:string,Position:vector3"},
	{Cue::Kind::AtSender, "JFW_3D_Sound_Custom_2",
		"Message:int,Preset:string"},
	{Cue::Kind::AtBone, "JFW_3D_Sound_Custom_Bone",
		"Message:int,Preset:string,Bone:string"},
	{Cue::Kind::SetTrack, "JFW_Set_Background_Music_On_Custom",
		"Message:int,Music:string"},
	{Cue::Kind::FadeTrack, "JFW_Fade_Background_Music_On_Custom",
		"Message:int,Music:string,unk1:int,unk2:int"},
	{Cue::Kind::StopTrack, "JFW_Stop_Background_Music_On_Custom",
		"Message:int"},
	{Cue::Kind::EnterSet, "JFW_Set_Background_Music_On_Enter",
		"Music:string"},
	{Cue::Kind::EnterFade, "JFW_Fade_Background_Music_On_Enter",
		"Music:string,unk1:int,unk2:int"},
	{Cue::Kind::EnterStop, "JFW_Stop_Background_Music_On_Enter",
		""},
	{Cue::Kind::Entry, "JFW_2D_Sound_Zone",
		"Player_Type:int,Sound:string"},
	{Cue::Kind::EntryAtActor, "JFW_3D_Sound_Zone",
		"Player_Type:int,Sound:string"},
	{Cue::Kind::Poke, "JFW_Poke_Play_2D_Sound",
		"Player_Type:int,Sound:string"},
	{Cue::Kind::PokeAt, "JFW_Poke_Play_3D_Sound",
		"Player_Type:int,Sound:string,Position:vector3"},
	{Cue::Kind::PokeOnce, "JFW_Poke_Play_2D_Sound_Timer",
		"Player_Type:int,Sound:string,Time:float,TimerNum:int"},
	{Cue::Kind::PokeOnceAt, "JFW_Poke_Play_3D_Sound_Timer",
		"Player_Type:int,Sound:string,Position:vector3,Time:float,TimerNum:int"},
	{Cue::Kind::Damage, "JFW_2D_Sound_Damage",
		"Sound:string,Health:float"},
	{Cue::Kind::DamageAt, "JFW_3D_Sound_Damage",
		"Sound:string,Health:float,Offset:vector3"},
	{Cue::Kind::LowHealth, "JFW_2D_Sound_Damage_Range",
		"Sound:string,MinHealth:float,MaxHealth:float"},
	{Cue::Kind::LowHealthAt, "JFW_3D_Sound_Damage_Range",
		"Sound:string,MinHealth:float,MaxHealth:float,Offset:vector3"},
};

struct Timer final : EventScript {
	enum class Kind {
		Flat, Spatial, RandomFlat, RandomSpatial, Health, Event, RandomEvent
	};
	const Kind kind;
	explicit Timer(Kind code) : kind(code) {}
	void Created(GameObject *obj) override
	{
		const bool random = kind == Kind::RandomFlat || kind == Kind::RandomSpatial || kind == Kind::RandomEvent;
		const float min = Get_Float_Parameter(random ? "Time_Min" : "Time");
		const float max = random ? Get_Float_Parameter("Time_Max") : min;
		const float delay = random && max > min ? Commands->Get_Random(min, max) : min;
		Schedule(obj, delay, Get_Int_Parameter("TimerNum"));
	}

	void Timer_Expired(GameObject *obj, int number) override
	{
		if (number != Get_Int_Parameter("TimerNum")) return;
		switch (kind) {
		case Kind::Event: case Kind::RandomEvent:
			Send(obj, Target(), Get_Int_Parameter("Message"), kind == Kind::Event ? Get_Int_Parameter("Param") : 0);
			break;
		case Kind::Spatial:
			Commands->Create_Sound(Get_Parameter("Sound"),
				Commands->Get_Position(obj) + Get_Vector3_Parameter("Offset"), obj);
			break;
		case Kind::RandomSpatial:
			Commands->Create_Sound(Get_Parameter("Sound"), Get_Vector3_Parameter("Position"), obj);
			break;
		case Kind::Health: {
			const float hp = Commands->Get_Health(obj);
			if (hp >= Get_Float_Parameter("Min_Health") && hp <= Get_Float_Parameter("Max_Health"))
				Commands->Create_2D_Sound(Get_Parameter("Sound"));
			break;
		}
		default:
			Commands->Create_2D_Sound(Get_Parameter("Sound"));
			break;
		}
		if (Get_Int_Parameter("Repeat") == 1) Created(obj);
	}
};

Binding<Timer> timerBindings[] = {
	{Timer::Kind::Flat, "JFW_2D_Sound_Timer",
		"Time:float,TimerNum:int,Repeat:int,Sound:string"},
	{Timer::Kind::Spatial, "JFW_3D_Sound_Timer",
		"Time:float,TimerNum:int,Repeat:int,Sound:string,Offset:vector3"},
	{Timer::Kind::RandomFlat, "JFW_2D_Sound_Timer_Random",
		"Time_Min:float,Time_Max:float,TimerNum:int,Repeat:int,Sound:string"},
	{Timer::Kind::RandomSpatial, "JFW_3D_Sound_Timer_Random",
		"Time_Min:float,Time_Max:float,TimerNum:int,Repeat:int,Sound:string,Position:vector3"},
	{Timer::Kind::Health, "JFW_2D_Sound_Timer_Health",
		"Time:float,TimerNum:int,Repeat:int,Sound:string,Min_Health:float,Max_Health:float"},
	{Timer::Kind::Event, "JFW_Timer_Custom",
		"Time:float,TimerNum:int,Repeat:int,ID:int,Message:int,Param:int"},
	{Timer::Kind::RandomEvent, "JFW_Random_Custom",
		"Message:int,ID:int,TimerNum:int,Time_Min:float,Time_Max:float,Repeat:int"},
};

struct Relay final : EventScript {
	enum class Kind {
		Spawn, Startup, Self, Death, DeathID, Damage, Amount, HitPoints, Enemy, Forward,
		Count, Cycle, Probability, Range, Group, Delayed, Reflect, Echo, Enter, Exit, Cross,
		Interact, Poke, Ordered, Scatter, All
	};
	const Kind kind;
	explicit Relay(Kind code) : kind(code) {}
	int count = 0;
	unsigned char state = 1;

	void Register_Auto_Save_Variables() override
	{
		if (kind == Kind::Count || kind == Kind::Cycle || kind == Kind::Ordered || kind == Kind::All)
			Auto_Save_Field(&count, 1);
		if (kind == Kind::Interact || kind == Kind::HitPoints || kind == Kind::Count || kind == Kind::All)
			Auto_Save_Field(&state, 2);
	}

	void Created(GameObject *obj) override
	{
		switch (kind) {
		case Kind::Spawn: case Kind::Startup:
			Send(obj, Target(), Get_Int_Parameter("Message"));
			Destroy_Script();
			break;
		case Kind::Self:
			Send(obj, obj, Get_Int_Parameter("Message"), Get_Int_Parameter("Param"),
				float(Get_Int_Parameter("Delay")));
			Destroy_Script();
			break;
		case Kind::Enemy: Commands->Enable_Enemy_Seen(obj, true); break;
		case Kind::Interact:
			state = Get_Int_Parameter("Activate_Message") ? 0 : 1;
			Commands->Enable_HUD_Pokable_Indicator(obj, true);
			break;
		case Kind::All:
			// An unused input is already satisfied.
			for (int i = 0; i < 8; ++i) if (!Get_Int_Parameter(i)) count |= 1 << i;
			break;
		default: break;
		}
	}

	void Poked(GameObject *obj, GameObject *actor) override
	{
		if (kind == Kind::Poke && Accept(actor))
			Send(obj, Target(), Get_Int_Parameter("Message"), Get_Int_Parameter("Param"));
		if (kind != Kind::Interact) return;
		if (state == 0) {
			Commands->Create_Sound(Get_Parameter("Sound_Name"), Commands->Get_Position(obj), obj);
		} else if (state == 1) {
			state = 2;
			Commands->Enable_HUD_Pokable_Indicator(obj, false);
			Send(obj, Target("Object_Id"), Get_Int_Parameter("Message"),
				Get_Int_Parameter("Param"), Get_Float_Parameter("Delay"));
		}
	}

	void Entered(GameObject *obj, GameObject *actor) override
	{
		if (kind == Kind::Enter && Accept(actor)) Send(obj, actor, Get_Int_Parameter("Message"));
		if (kind == Kind::Cross && Accept(actor, "Team_ID"))
			Send(obj, actor, Get_Int_Parameter("EnterMessage"), Get_Int_Parameter("EnterParam"));
	}

	void Exited(GameObject *obj, GameObject *actor) override
	{
		if (kind == Kind::Exit && Accept(actor)) Send(obj, actor, Get_Int_Parameter("Message"));
		if (kind == Kind::Cross && Accept(actor, "Team_ID"))
			Send(obj, actor, Get_Int_Parameter("ExitMessage"), Get_Int_Parameter("ExitParam"));
	}

	void Killed(GameObject *obj, GameObject *) override
	{
		if (kind != Kind::Death && kind != Kind::DeathID) return;
		Send(obj, Target(), Get_Int_Parameter("Message"),
			kind == Kind::DeathID ? Commands->Get_ID(obj) : Get_Int_Parameter("Param"));
		Destroy_Script();
	}

	void Enemy_Seen(GameObject *obj, GameObject *enemy) override
	{
		if (kind == Kind::Enemy && enemy)
			Send(obj, Target(), Get_Int_Parameter("Message"), Commands->Get_ID(enemy));
	}

	void Damaged(GameObject *obj, GameObject *, float amount) override
	{
		if (kind == Kind::Damage) Send(obj, Target(), Get_Int_Parameter("Message"));
		if (kind == Kind::Amount)
			Send(obj, Target(), Get_Int_Parameter(amount < Get_Float_Parameter("Damage") ? "Message1" : "Message2"));
		if (kind != Kind::HitPoints) return;
		const float hp = Commands->Get_Health(obj) + Commands->Get_Shield_Strength(obj);
		const float threshold = Get_Float_Parameter("Health");
		if ((state && hp < threshold) || (!state && hp > threshold)) {
			state = !state;
			Send(obj, Target(state ? "ID2" : "ID1"), Get_Int_Parameter(state ? "Message2" : "Message1"));
		}
	}

	void Custom(GameObject *obj, int type, int param, GameObject *sender) override
	{
		switch (kind) {
		case Kind::Reflect: case Kind::Echo:
			Send(obj, sender, type, param, kind == Kind::Echo ? Get_Float_Parameter("Delay") : 0);
			break;
		case Kind::Delayed:
			if (type == Get_Int_Parameter("Message"))
				Send(sender, Target(), type, param, Get_Float_Parameter("Delay"));
			break;
		case Kind::Interact:
			if (type == Get_Int_Parameter("Activate_Message")) {
				state = param == 0 ? 0 : (param == 1 ? 1 : 2);
				Commands->Enable_HUD_Pokable_Indicator(obj, state != 2);
			}
			break;
		case Kind::Range: {
			const int base = Get_Int_Parameter("BaseMessage");
			const long long offset = static_cast<long long>(type) - base;
			if (offset >= 0 && offset <= INT_MAX && type <= Get_Int_Parameter("Limit"))
				Send(obj, Target(), base, int(offset));
			break;
		}
		case Kind::Forward: case Kind::Probability: case Kind::Count: case Kind::Cycle:
			// "Recieve" is the spelling in the map editor's interface.
			if (!state || type != Get_Int_Parameter("RecieveMessage")) return;
			if (kind == Kind::Probability && Commands->Get_Random_Int(0,100) >= Get_Int_Parameter("Percentage")) return;
			if (kind == Kind::Count || kind == Kind::Cycle) {
				if (count == INT_MAX || ++count != Get_Int_Parameter("RecieveCount")) return;
				state = kind == Kind::Cycle;
				count = 0;
			}
			Send(obj, Target("SendID"), Get_Int_Parameter("SendMessage"), Get_Int_Parameter("SendParam"));
			break;
		case Kind::All:
			if (!state) return;
			for (int i = 0; i < 8; ++i) if (Get_Int_Parameter(i) == type) count |= 1 << i;
			if (count == 255) {
				state = 0;
				Send(obj, Target(), Get_Int_Parameter("Message"), Get_Int_Parameter("Param"));
			}
			break;
		case Kind::Group: case Kind::Scatter: case Kind::Ordered:
			if (type != Get_Int_Parameter("WaitCustom")) return;
			if (kind == Kind::Ordered) {
				const int slot = count & 7;
				count = (slot + 1) & 7;
				Send(obj, Commands->Find_Object(Get_Int_Parameter(slot)), Get_Int_Parameter(slot + 8));
			} else {
				for (int i = 0; i < 8; ++i)
					Send(obj, Commands->Find_Object(Get_Int_Parameter(i)),
						Get_Int_Parameter(kind == Kind::Group ? 9 : i + 8));
			}
			break;
		default: break;
		}
	}
};

Binding<Relay> relayBindings[] = {
	{Relay::Kind::Spawn, "JFW_Created_Send_Custom",
		"ID:int,Message:int"},
	{Relay::Kind::Startup, "JFW_Startup_Custom",
		"Message:int,ID:int"},
	{Relay::Kind::Self, "JFW_Startup_Custom_Self",
		"Message:int,Param=0:int,Delay=0:int"},
	{Relay::Kind::Death, "JFW_Death_Send_Custom",
		"ID:int,Message:int,Param:int"},
	{Relay::Kind::DeathID, "JFW_Death_Send_Custom_ID",
		"ID:int,Message:int"},
	{Relay::Kind::Damage, "JFW_Damaged_Send_Custom",
		"ID:int,Message:int"},
	{Relay::Kind::Amount, "JFW_Damaged_Send_Custom_Amount",
		"ID:int,Message1:int,Message2:int,Damage:float"},
	{Relay::Kind::HitPoints, "JFW_Send_Custom_On_Damage",
		"Message1:int,ID1:int,Message2:int,ID2:int,Health:float"},
	{Relay::Kind::Enemy, "JFW_Enemy_Seen_Send_Custom",
		"ID:int,Message:int"},
	{Relay::Kind::Forward, "JFW_Custom_Send_Custom",
		"RecieveMessage:int,SendMessage:int,SendParam:int,SendID:int"},
	{Relay::Kind::Count, "JFW_Custom_Multiple_Send_Custom",
		"RecieveMessage:int,RecieveCount:int,SendMessage:int,SendParam:int,SendID:int"},
	{Relay::Kind::Cycle, "JFW_Custom_Multiple_Send_Custom_2",
		"RecieveMessage:int,RecieveCount:int,SendMessage:int,SendParam:int,SendID:int"},
	{Relay::Kind::Probability, "JFW_Custom_Send_Random_Custom",
		"RecieveMessage:int,SendMessage:int,SendParam:int,SendID:int,Percentage:int"},
	{Relay::Kind::Range, "JFW_Custom_Send_Custom_Parameter",
		"ID:int,BaseMessage:int,Limit:int"},
	{Relay::Kind::Group, "JFW_Custom_Send_Custom_Multiple_IDs",
		"ID1:int,ID2:int,ID3:int,ID4:int,ID5:int,ID6:int,ID7:int,ID8:int,WaitCustom:int,SendCustom:int"},
	{Relay::Kind::Delayed, "JFW_Delay_Custom",
		"Message:int,Delay:float,ID:int"},
	{Relay::Kind::Reflect, "JFW_Reflect_Custom",
		""},
	{Relay::Kind::Echo, "JFW_Reflect_Custom_Delay",
		"Delay:float"},
	{Relay::Kind::Enter, "JFW_Zone_Send_Custom_Enter",
		"Player_Type:int,Message:int"},
	{Relay::Kind::Exit, "JFW_Zone_Send_Custom_Exit",
		"Player_Type:int,Message:int"},
	{Relay::Kind::Cross, "JFW_Send_Custom_Zone_Enter",
		"EnterMessage:int,EnterParam:int,ExitMessage:int,ExitParam:int,Team_ID:int"},
	{Relay::Kind::Interact, "JFW_Poke_Send_Custom",
		"Sound_Name:string,Activate_Message:int,Object_Id:int,Message:int,Param:int,Delay:float"},
	{Relay::Kind::Poke, "JFW_Poke_Send_Custom_2",
		"Player_Type:int,ID:int,Message:int,Param:int"},
	{Relay::Kind::Ordered, "JFW_Custom_Send_Ordered_Customs",
		"ID1:int,ID2:int,ID3:int,ID4:int,ID5:int,ID6:int,ID7:int,ID8:int,Custom1:int,Custom2:int,Custom3:int,Custom4:int,Custom5:int,Custom6:int,Custom7:int,Custom8:int,WaitCustom:int"},
	{Relay::Kind::Scatter, "JFW_Custom_Send_Customs",
		"ID1:int,ID2:int,ID3:int,ID4:int,ID5:int,ID6:int,ID7:int,ID8:int,Custom1:int,Custom2:int,Custom3:int,Custom4:int,Custom5:int,Custom6:int,Custom7:int,Custom8:int,WaitCustom:int"},
	{Relay::Kind::All, "JFW_Customs_Send_Custom",
		"Message1:int,Message2:int,Message3:int,Message4:int,Message5:int,Message6:int,Message7:int,Message8:int,Message:int,Param:int,ID:int"},
};

struct Control final : EventScript {
	enum class Kind {
		Spawner, Stealth, Render, Radar, Model, SenderModel
	};
	const Kind kind;
	explicit Control(Kind code) : kind(code) {}
	void Custom(GameObject *obj, int type, int param, GameObject *sender) override
	{
		if (type != Get_Int_Parameter("Message")) return;
		switch (kind) {
		case Kind::Spawner: Commands->Enable_Spawner(Get_Int_Parameter("ID"), Get_Int_Parameter("Enable") != 0); break;
		case Kind::Stealth: Commands->Enable_Stealth(obj, Get_Int_Parameter("Enable") != 0); break;
		case Kind::Render: Commands->Set_Is_Rendered(obj, Get_Int_Parameter("Visible") != 0); break;
		case Kind::Radar: Commands->Enable_Radar(param != 0); break;
		case Kind::Model: Commands->Set_Model(obj, Get_Parameter("Model")); break;
		case Kind::SenderModel: if (sender) Commands->Set_Model(sender, Get_Parameter("Model")); break;
		}
	}
};

Binding<Control> controlBindings[] = {
	{Control::Kind::Spawner, "JFW_Enable_Spawner_On_Custom",
		"ID:int,Enable:int,Message:int"},
	{Control::Kind::Stealth, "JFW_Enable_Stealth_On_Custom",
		"Message:int,Enable:int"},
	{Control::Kind::Render, "JFW_Custom_Toggle_Visible",
		"Message:int,Visible:int"},
	{Control::Kind::Radar, "JFW_Custom_Toggle_Radar",
		"Message:int"},
	{Control::Kind::Model, "JFW_Set_Model_On_Custom",
		"Model:string,Message:int"},
	{Control::Kind::SenderModel, "JFW_Set_Model_On_Custom_Sender",
		"Message:int,Model:string"},
};

struct Weather final : EventScript {
	enum class Kind {
		Fog, Flash, Lightning, Wind, Precipitation, Clouds
	};
	const Kind kind;
	explicit Weather(Kind code) : kind(code) {}
	void Custom(GameObject *obj, int type, int, GameObject *) override
	{
		if (type != Get_Int_Parameter("Message")) return;
		const float delay = Get_Float_Parameter("Delay");
		if (delay > 0) Schedule(obj, delay, 1);
		else Apply();
	}

	void Timer_Expired(GameObject *, int number) override
	{
		if (number == 1) Apply();
	}

	void Apply()
	{
		switch (kind) {
		case Kind::Fog: {
			const bool on = Get_Int_Parameter("Fog_Enable") != 0;
			Commands->Set_Fog_Enable(on);
			if (on) Commands->Set_Fog_Range(Get_Float_Parameter("Fog_Start_Distance"),
				Get_Float_Parameter("Fog_End_Distance"), 1);
			break;
		}
		case Kind::Flash: case Kind::Lightning: {
			const auto change = kind == Kind::Flash ? Commands->Set_War_Blitz : Commands->Set_Lightning;
			change(Get_Float_Parameter(0), Get_Float_Parameter(1), Get_Float_Parameter(2),
				Get_Float_Parameter(3), Get_Float_Parameter(4), 1);
			break;
		}
		case Kind::Wind:
			Commands->Set_Wind(Get_Float_Parameter("Wind_Heading"), Get_Float_Parameter("Wind_Speed"),
				Get_Float_Parameter("Wind_Variability"), 1);
			break;
		case Kind::Clouds:
			Commands->Set_Clouds(Get_Float_Parameter("Cloud_Cover"), Get_Float_Parameter("Cloud_Gloominess"), 1);
			break;
		case Kind::Precipitation: {
			const char *type = Get_Parameter("Type");
			const float density = Get_Float_Parameter("Density");
			const auto change = !strcasecmp(type, "Rain") ? Commands->Set_Rain :
				!strcasecmp(type, "Snow") ? Commands->Set_Snow :
				!strcasecmp(type, "Ash") ? Commands->Set_Ash : nullptr;
			if (!change || Get_Int_Parameter("Reset_Precipitation") > 0) {
				Commands->Set_Snow(0, 0, true);
				Commands->Set_Ash(0, 0, true);
				Commands->Set_Rain(0, 0, true);
			}
			if (change) change(density, density, true);
			break;
		}
		}
	}
};

Binding<Weather> weatherBindings[] = {
	{Weather::Kind::Fog, "JFW_Fog_Custom",
		"Fog_Enable:int,Fog_Start_Distance=0.000:float,Fog_End_Distance=0.000:float,Delay=0.000:float,Message:int"},
	{Weather::Kind::Flash, "JFW_War_Blitz_Custom",
		"War_Blitz_Intensity=0.000:float,Start_Distance=0.000:float,End_Distance=1.000:float,War_Blitz_Heading=0.000:float,War_Blitz_Distribution=1.000:float,Delay=0.000:float,Message:int"},
	{Weather::Kind::Lightning, "JFW_Lightning_Custom",
		"Lightning_Intensity=0.000:float,Start_Distance=0.000:float,End_Distance=1.000:float,Lightning_Heading=0.000:float,Lightning_Distribution=1.000:float,Delay=0.000:float,Message:int"},
	{Weather::Kind::Wind, "JFW_Wind_Custom",
		"Wind_Heading=0.000:float,Wind_Speed=0.000:float,Wind_Variability=0.000:float,Delay=0.000:float,Message:int"},
	{Weather::Kind::Precipitation, "JFW_Precipitation_Custom",
		"Type=Rain:string,Density=0.000:float,Delay=0.000:float,Reset_Precipitation=0:int,Message:int"},
	{Weather::Kind::Clouds, "JFW_Clouds_Custom",
		"Cloud_Cover=0.000:float,Cloud_Gloominess=0.000:float,Delay=0.000:float,Message:int"},
};

struct Scene final : EventScript {
	enum class Kind {
		Zone, Death, Timer, Custom, All, Loop, RandomDelay, RandomScene, RandomBoth
	};
	const Kind kind;
	explicit Scene(Kind code) : kind(code) {}
	unsigned char pending = 0;

	void Register_Auto_Save_Variables() override
	{
		if (kind == Kind::All) Auto_Save_Field(&pending, 1);
	}

	void Play()
	{
		const bool choose = kind == Kind::RandomScene || kind == Kind::RandomBoth;
		const char *file;
		if (choose) {
			const int first = Get_Parameter_Index("Script_Name1");
			file = Get_Parameter(first + Commands->Get_Random_Int(1,5) - 1);
		} else file = Get_Parameter("Script_Name");
		if (!file || !*file) return;
		GameObject *host = Commands->Create_Object("Invisible_Object", Get_Vector3_Parameter("Location"));
		if (host) {
			Commands->Set_Facing(host, Get_Float_Parameter("Facing"));
			Commands->Attach_Script(host, "JFW_Cinematic", file);
		}
	}

	void Next(GameObject *obj)
	{
		float wait;
		if (kind == Kind::RandomDelay || kind == Kind::RandomBoth) {
			const float low = Get_Float_Parameter("TimeMin");
			const float high = Get_Float_Parameter("TimeMax");
			wait = high > low ? Commands->Get_Random(low, high) : low;
		} else wait = Get_Float_Parameter("Time");
		Schedule(obj, wait, Get_Int_Parameter("TimerNum"));
	}

	void Created(GameObject *obj) override
	{
		switch (kind) {
		case Kind::Loop: Next(obj); Play(); break;
		case Kind::Timer: case Kind::RandomDelay: case Kind::RandomScene: case Kind::RandomBoth:
			Next(obj);
			break;
		case Kind::All:
			for (int i = 0; i < 8; ++i) if (Get_Int_Parameter(i)) pending |= 1 << i;
			break;
		default: break;
		}
	}

	void Timer_Expired(GameObject *obj, int number) override
	{
		if (kind == Kind::All || kind == Kind::Custom || kind == Kind::Zone || kind == Kind::Death) return;
		if (number != Get_Int_Parameter("TimerNum")) return;
		if (kind == Kind::Loop) Next(obj);
		Play();
		if (kind != Kind::Loop && Get_Int_Parameter("Repeat") == 1) Next(obj);
	}

	void Entered(GameObject *, GameObject *actor) override
	{
		if (kind == Kind::Zone && Accept(actor)) Play();
	}

	void Killed(GameObject *, GameObject *) override
	{
		if (kind == Kind::Death) Play();
	}

	void Custom(GameObject *, int type, int, GameObject *) override
	{
		if (kind == Kind::Custom && type == Get_Int_Parameter("Message")) Play();
		if (kind != Kind::All || !pending) return;
		for (int i = 0; i < 8; ++i) if (Get_Int_Parameter(i) == type) pending &= ~(1 << i);
		if (!pending) Play();
	}
};

Binding<Scene> sceneBindings[] = {
	{Scene::Kind::Zone, "JFW_Zone_Play_Cinematic",
		"Script_Name:string,location:vector3,Player_Type:int,Facing:float"},
	{Scene::Kind::Death, "JFW_Death_Play_Cinematic",
		"Script_Name:string,location:vector3,Facing:float"},
	{Scene::Kind::Timer, "JFW_Timer_Play_Cinematic",
		"Time:float,TimerNum:int,Repeat:int,Script_Name:string,Location:vector3,Facing:float"},
	{Scene::Kind::Custom, "JFW_Custom_Play_Cinematic",
		"Message:int,Script_Name:string,Location:vector3,Facing:float"},
	{Scene::Kind::All, "JFW_Customs_Play_Cinematic",
		"Message1:int,Message2:int,Message3:int,Message4:int,Message5:int,Message6:int,Message7:int,Message8:int,Script_Name:string,Location:vector3,Facing:float"},
	{Scene::Kind::Loop, "JFW_Looping_Cinematic",
		"Script_Name:string,Location:vector3,Facing:float,Time:float,TimerNum:int"},
	{Scene::Kind::RandomDelay, "JFW_Random_Timer_Play_Cinematic",
		"TimeMin:float,TimeMax:float,TimerNum:int,Repeat:int,Script_Name:string,Location:vector3,Facing:float"},
	{Scene::Kind::RandomScene, "JFW_Timer_Play_Random_Cinematic",
		"Time:float,TimerNum:int,Repeat:int,Script_Name1:string,Script_Name2:string,Script_Name3:string,Script_Name4:string,Script_Name5:string,Location:vector3,Facing:float"},
	{Scene::Kind::RandomBoth, "JFW_Random_Timer_Play_Random_Cinematic",
		"TimeMin:float,TimeMax:float,TimerNum:int,Repeat:int,Script_Name1:string,Script_Name2:string,Script_Name3:string,Script_Name4:string,Script_Name5:string,Location:vector3,Facing:float"},
};

struct Animation final : EventScript {
	enum class Kind {
		Begin, Model, Toggle
	};
	const Kind kind;
	explicit Animation(Kind code) : kind(code) {}
	bool playing = false;
	void Register_Auto_Save_Variables() override
	{
		if (kind == Kind::Toggle) Auto_Save_Field(&playing, 1);
	}

	void Custom(GameObject *obj, int type, int, GameObject *) override
	{
		const bool toggle = kind == Kind::Toggle;
		if (toggle) {
			if (playing && type == Get_Int_Parameter("Disable")) {
				playing = false;
				RenegadeScene::Stop(obj);
				return;
			}
			if (playing || type != Get_Int_Parameter("Enable")) return;
			playing = true;
		} else if (type != Get_Int_Parameter("Message")) return;
		if (kind == Kind::Model) Commands->Set_Model(obj, Get_Parameter("Model"));
		const char *sub = Get_Parameter("Subobject");
		if (sub && *sub == '0' && !sub[1]) sub = nullptr;
		float first = Get_Float_Parameter("FirstFrame");
		if (first == -1) first = RenegadeScene::Frame(obj);
		Commands->Set_Animation(obj, Get_Parameter("Animation"), toggle || Get_Int_Parameter("Loop") != 0,
			sub, first, toggle ? -1 : Get_Float_Parameter("LastFrame"), Get_Int_Parameter("Blended") != 0);
	}
};

Binding<Animation> animationBindings[] = {
	{Animation::Kind::Begin, "JFW_Set_Animation_On_Custom",
		"Animation:string,Loop:int,Subobject:string,FirstFrame:float,LastFrame:float,Blended:int,Message:int"},
	{Animation::Kind::Model, "JFW_Set_Model_Animation_On_Custom",
		"Animation:string,Loop:int,Subobject:string,FirstFrame:float,LastFrame:float,Blended:int,Model:string,Message:int"},
	{Animation::Kind::Toggle, "JFW_Enable_Disable_Animation_On_Custom",
		"Animation:string,Subobject:string,FirstFrame:float,LastFrame:float,Blended:int,Enable:int,Disable:int"},
};

// The startup and message variants expose different field names from the
// selectable triggers below. Preserve the map editor's field order and type
// labels, including Position:int in the legacy location message.
struct Briefing final : EventScript {
	enum class Kind {
		Startup, Status, Location, Unit, Details, Position, Complete, Help,
		Mark, Clear, Icon, Reveal
	};
	const Kind kind;
	explicit Briefing(Kind k) : kind(k) {}

	void Created(GameObject *) override
	{
		if (kind == Kind::Startup)
			Commands->Add_Objective(Get_Int_Parameter("ObjectiveID"), Get_Int_Parameter("ObjectiveType"),
				OBJECTIVE_STATUS_HIDDEN, Get_Int_Parameter("ShortDescription"),
				const_cast<char *>(Get_Parameter("Sound")), Get_Int_Parameter("LongDescription"));
		else if (kind == Kind::Reveal)
			Commands->Reveal_Map();
	}

	void Custom(GameObject *obj, int type, int, GameObject *) override
	{
		if (kind == Kind::Startup || kind == Kind::Reveal || type != Get_Int_Parameter("Message")) return;
		switch (kind) {
		case Kind::Complete:
			Commands->Mission_Complete(Get_Int_Parameter("Success") != 0);
			break;
		case Kind::Help:
			Commands->Set_HUD_Help_Text(Get_Int_Parameter("StringID"),
				Vector3(Get_Int_Parameter("Red") / 255.0f, Get_Int_Parameter("Green") / 255.0f,
					Get_Int_Parameter("Blue") / 255.0f));
			break;
		case Kind::Status:
			Commands->Set_Objective_Status(Get_Int_Parameter("ObjectiveID"), Get_Int_Parameter("Status"));
			break;
		case Kind::Location:
			Commands->Set_Objective_Radar_Blip(Get_Int_Parameter("ObjectiveID"), Get_Vector3_Parameter("Position"));
			break;
		case Kind::Unit:
			if (auto *unit = Target())
				Commands->Set_Objective_Radar_Blip_Object(Get_Int_Parameter("ObjectiveID"), unit);
			break;
		case Kind::Details:
			Commands->Set_Objective_HUD_Info(Get_Int_Parameter("ObjectiveID"), Get_Float_Parameter("Priority"),
				Get_Parameter("Texture"), Get_Int_Parameter("StringID"));
			break;
		case Kind::Position:
			Commands->Set_Objective_HUD_Info_Position(Get_Int_Parameter("ObjectiveID"), Get_Float_Parameter("Priority"),
				Get_Parameter("Texture"), Get_Int_Parameter("StringID"), Get_Vector3_Parameter("Position"));
			break;
		case Kind::Mark:
			Commands->Add_Radar_Marker(Get_Int_Parameter("MarkerID"), Get_Vector3_Parameter("Position"),
				Get_Int_Parameter("BlipShape"), Get_Int_Parameter("BlipColor"));
			break;
		case Kind::Clear:
			Commands->Clear_Radar_Marker(Get_Int_Parameter("MarkerID"));
			break;
		case Kind::Icon:
			Commands->Set_Obj_Radar_Blip_Color(obj, Get_Int_Parameter("BlipColor"));
			Commands->Set_Obj_Radar_Blip_Shape(obj, Get_Int_Parameter("BlipShape"));
			break;
		case Kind::Startup: case Kind::Reveal:
			break;
		}
	}
};

Binding<Briefing> briefingBindings[] = {
	{Briefing::Kind::Startup, "JFW_Add_Objective_Startup",
		"ObjectiveID:int,ObjectiveType:int,ShortDescription:int,Sound:string,LongDescription:int"},
	{Briefing::Kind::Status, "JFW_Set_Objective_Status_Custom",
		"Message:int,ObjectiveID:int,Status:int"},
	{Briefing::Kind::Location, "JFW_Set_Objective_Radar_Blip_Custom",
		"Message:int,ObjectiveID:int,Position:int"},
	{Briefing::Kind::Unit, "JFW_Set_Objective_Radar_Blip_Object_Custom",
		"Message:int,ObjectiveID:int,ID:int"},
	{Briefing::Kind::Details, "JFW_Set_Objective_HUD_Info_Custom",
		"Message:int,ObjectiveID:int,Priority:float,Texture:string,StringID:int"},
	{Briefing::Kind::Position, "JFW_Set_Objective_HUD_Info_Position_Custom",
		"Message:int,ObjectiveID:int,Priority:float,Texture:string,StringID:int,Position:vector3"},
	{Briefing::Kind::Complete, "JFW_Mission_Complete_Custom",
		"Message:int,Success:int"},
	{Briefing::Kind::Help, "JFW_HUD_Help_Text",
		"Message:int,StringID:int,Red:int,Green:int,Blue:int"},
	{Briefing::Kind::Mark, "JFW_Add_Radar_Marker",
		"Message:int,MarkerID:int,Position:vector3,BlipShape:int,BlipColor:int"},
	{Briefing::Kind::Clear, "JFW_Clear_Radar_Marker",
		"Message:int,MarkerID:int"},
	{Briefing::Kind::Icon, "JFW_Set_Radar_Blip_State",
		"Message:int,BlipColor:int,BlipShape:int"},
	{Briefing::Kind::Reveal, "JFW_Reveal_Map",
		""},
};

// JFW's selectable triggers use 0 creation, 1 zone entry, 2 death,
// 3 custom message, 4 poke, and 5 timer expiration.
struct Objective final : EventScript {
	enum class Kind {
		Add, Remove, Status, Change, Location, Unit, Details, Position, Count, Complete, Arm
	};
	const Kind kind;
	explicit Objective(Kind k) : kind(k) {}

	bool repeat = false;
	float seconds = 0;
	int number = 0;

	void Register_Auto_Save_Variables() override
	{
		if (kind == Kind::Arm) return;
		Auto_Save_Field(&repeat, 1);
		Auto_Save_Field(&seconds, 2);
		Auto_Save_Field(&number, 3);
	}

	void Created(GameObject *obj) override
	{
		if (Get_Int_Parameter("Type") == 0) Apply(obj);
	}
	void Entered(GameObject *obj, GameObject *actor) override
	{
		if (Get_Int_Parameter("Type") == 1 && Accept(actor, "TypeVal")) Apply(obj);
	}
	void Killed(GameObject *obj, GameObject *) override
	{
		if (Get_Int_Parameter("Type") == 2) Apply(obj);
	}
	void Poked(GameObject *obj, GameObject *) override
	{
		if (Get_Int_Parameter("Type") == 4) Apply(obj);
	}

	void Custom(GameObject *obj, int type, int data, GameObject *sender) override
	{
		const auto *request = activeCountdown;
		if (kind != Kind::Arm && request && request->to == obj && request->from == sender &&
			request->message == type && data == 0 && type == Get_Int_Parameter("Timer_Custom")) {
			seconds = request->seconds;
			number = request->number;
			repeat = request->repeat;
			Schedule(obj, seconds, number);
		}
		if (Get_Int_Parameter("Type") == 3 && type == Get_Int_Parameter("TypeVal")) Apply(obj);
	}

	void Timer_Expired(GameObject *obj, int id) override
	{
		if (kind == Kind::Arm || Get_Int_Parameter("Type") != 5 || id != Get_Int_Parameter("TypeVal")) return;
		if (repeat) Schedule(obj, seconds, number);
		Apply(obj);
	}

	void Apply(GameObject *obj)
	{
		switch (kind) {
		case Kind::Arm: {
			const auto delay = Get_Float_Parameter("Timer_Time");
			auto *dest = Target("Timer_Object");
			if (!dest || !std::isfinite(delay)) return;
			const Countdown request{obj, dest, Get_Int_Parameter("Timer_Custom"),
				Get_Int_Parameter("Timer_Number"), delay, Get_Int_Parameter("Repeat") != 0};
			Send(obj, dest, request.message, 0, 0, &request);
			return;
		}
		case Kind::Count:
			Commands->Set_Num_Tertiary_Objectives(Get_Int_Parameter("Count"));
			return;
		case Kind::Complete:
			Commands->Mission_Complete(Get_Int_Parameter("Won") != 0);
			return;
		default:
			break;
		}
		const int objective = Get_Int_Parameter("Objective_Num");
		switch (kind) {
		case Kind::Add:
			// The editor calls the initial status Unknown.
			Commands->Add_Objective(objective, Get_Int_Parameter("Objective_Type"), Get_Int_Parameter("Unknown"),
				Get_Int_Parameter("Title_ID"), const_cast<char *>(Get_Parameter("Sound_Name")),
				Get_Int_Parameter("Description_ID"));
			if (int trigger = Get_Int_Parameter("Trigger")) Send(obj, obj, trigger);
			break;
		case Kind::Remove:
			Commands->Remove_Objective(objective);
			break;
		case Kind::Status:
			Commands->Set_Objective_Status(objective, Get_Int_Parameter("Status"));
			break;
		case Kind::Change:
			Commands->Change_Objective_Type(objective, Get_Int_Parameter("Objective_Type"));
			break;
		case Kind::Location:
			Commands->Set_Objective_Radar_Blip(objective, Get_Vector3_Parameter("Pos"));
			break;
		case Kind::Unit:
			if (auto *unit = Target("Object")) Commands->Set_Objective_Radar_Blip_Object(objective, unit);
			break;
		case Kind::Details:
			Commands->Set_Objective_HUD_Info(objective, Get_Float_Parameter("Priority"),
				Get_Parameter("Pog_File"), Get_Int_Parameter("Pog_Title_ID"));
			break;
		case Kind::Position:
			Commands->Set_Objective_HUD_Info_Position(objective, Get_Float_Parameter("Priority"),
				Get_Parameter("Pog_File"), Get_Int_Parameter("Pog_Title_ID"), Get_Vector3_Parameter("Position"));
			break;
		default:
			break;
		}
	}
};

Binding<Objective> objectiveBindings[] = {
	{Objective::Kind::Add, "JFW_Add_Objective",
		"Type:int,TypeVal:int,Objective_Num:int,Objective_Type:int,Title_ID:int,Unknown:int,Sound_Name:string,Description_ID:int,Timer_Custom:int,Trigger:int"},
	{Objective::Kind::Remove, "JFW_Remove_Objective",
		"Type:int,TypeVal:int,Objective_Num:int,Timer_Custom:int"},
	{Objective::Kind::Status, "JFW_Set_Objective_Status",
		"Type:int,TypeVal:int,Objective_Num:int,Status:int,Timer_Custom:int"},
	{Objective::Kind::Change, "JFW_Change_Objective_Type",
		"Type:int,TypeVal:int,Objective_Num:int,Objective_Type:int,Timer_Custom:int"},
	{Objective::Kind::Location, "JFW_Set_Objective_Radar_Blip",
		"Type:int,TypeVal:int,Objective_Num:int,Pos:vector3,Timer_Custom:int"},
	{Objective::Kind::Unit, "JFW_Set_Objective_Radar_Blip_Object",
		"Type:int,TypeVal:int,Objective_Num:int,Object:int,Timer_Custom:int"},
	{Objective::Kind::Details, "JFW_Set_Objective_HUD_Info",
		"Type:int,TypeVal:int,Objective_Num:int,Priority:float,Pog_File:string,Pog_Title_ID:int,Timer_Custom:int"},
	{Objective::Kind::Position, "JFW_Set_Objective_HUD_Info_Position",
		"Type:int,TypeVal:int,Objective_Num:int,Priority:float,Pog_File:string,Pog_Title_ID:int,Position:vector3,Timer_Custom:int"},
	{Objective::Kind::Count, "JFW_Set_Num_Tertary_Objectives",
		"Type:int,TypeVal:int,Count:int,Timer_Custom:int"},
	{Objective::Kind::Complete, "JFW_Mission_Complete",
		"Type:int,TypeVal:int,Won:int,Timer_Custom:int"},
	{Objective::Kind::Arm, "JFW_Start_Timer",
		"Type:int,TypeVal:int,Timer_Object:int,Timer_Number:int,Timer_Time:float,Repeat:int,Timer_Custom:int"},
};
} // namespace

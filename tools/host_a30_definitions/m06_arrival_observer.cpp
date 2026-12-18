#include "../../staging/combat/scripts.h"
#include "../../staging/combat/scriptcommands.h"

extern ScriptCommands *Commands;

// M06_Sydney_Mobius sets home with radius 4 only on ACTION_COMPLETE_NORMAL.
// Forward the real command and count those callbacks during this run.
namespace {
decltype(ScriptCommands::Set_Innate_Soldier_Home_Location) original = nullptr;
unsigned arrivals = 0;
}

unsigned M06_Arrivals() { return arrivals; }

void M06_Observe_Arrivals(bool enable) {
	if (!enable && !original) return;
	auto *api = Commands;
	if (!api) return;
	if (!enable) {
		api->Set_Innate_Soldier_Home_Location = original;
		original = nullptr;
		return;
	}
	arrivals = 0;
	original = api->Set_Innate_Soldier_Home_Location;
	api->Set_Innate_Soldier_Home_Location = [](GameObject *obj, const Vector3 &pos, float radius) {
		original(obj, pos, radius);
		if (obj && Commands->Get_ID(obj) == 101010 && radius == 4.0f) ++arrivals;
	};
}

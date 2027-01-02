// The real NetworkObjectClass beside one byte per client written as the original does.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <random>
#include "networkobject.h"
#include "networkobjectmgr.h"
#include "systimer.h"
#include "renegade_sim_options.h"

bool g_renegade_box_face_axes_first = false;

int NetworkObjectMgrClass::Get_New_Dynamic_ID(void) { return 1; }
void NetworkObjectMgrClass::Register_Object(NetworkObjectClass *) {}
void NetworkObjectMgrClass::Unregister_Object(NetworkObjectClass *) {}
void NetworkObjectMgrClass::Register_Object_For_Deletion(NetworkObjectClass *) {}
void NetworkObjectMgrClass::Forget_Object_For_Deletion(NetworkObjectClass *) {}
SysTimeClass SystemTime;
void SysTimeClass::Reset(void) {}

class ObjectClass : public NetworkObjectClass
{
public:
	virtual void Delete(void) {}
};

static const int CLIENTS = NetworkObjectClass::MAX_CLIENT_COUNT;

int main(void)
{
	const char *values[] = {"RVSM1 0\n", "RVSM1 1\n", "RVSM1 9\n", "RVSM1 1", "RVSM2 0\n", ""};
	for (unsigned i = 0; i < 6; i++) {
		const unsigned got = Renegade_Sim_Options_Parse(values[i], strlen(values[i]));
		if (got != (i < 2 ? i : (unsigned)RENEGADE_SIM_OPTIONS_ALL)) { printf("FAIL flag %u\n", i); return 1; }
	}
	std::mt19937 random(20261224);
	const NetworkObjectClass::DIRTY_BIT bits[] = {NetworkObjectClass::BIT_FREQUENT,
		NetworkObjectClass::BIT_OCCASIONAL, NetworkObjectClass::BIT_RARE, NetworkObjectClass::BIT_CREATION};
	unsigned long steps = 0, repeats = 0;
	for (int round = 0; round < 400; round++) {
		Renegade_Sim_Options_Apply(round % 8 == 0 ? 0U : (unsigned)RENEGADE_SIM_OPTIONS_ALL);
		NetworkObjectClass::Set_Is_Server(true);
		ObjectClass object;
		unsigned char expected[CLIENTS] = {};
		for (int step = 0; step < 400; step++, steps++) {
			const unsigned action = random() % 16;
			const NetworkObjectClass::DIRTY_BIT bit = bits[random() % 4];
			// The first and the last client are special to the callers, so they come up often.
			const int client = random() % 4 == 0 ? 0 : random() % 4 == 0 ? CLIENTS - 1 : (int)(random() % CLIENTS);
			const bool on = random() % 4 != 0;
			if (action < 9) {
				const bool server = random() % 16 != 0;
				NetworkObjectClass::Set_Is_Server(server);
				bool same = true;
				for (int i = 1; i < CLIENTS; i++) if ((expected[i] & bit) != bit) same = false;
				if (same && on && server) repeats++;
				object.Set_Object_Dirty_Bit(bit, on);
				if (server) for (int i = 1; i < CLIENTS; i++) expected[i] = on ? expected[i] | bit : expected[i] & ~bit;
			} else if (action < 13) {
				object.Set_Object_Dirty_Bit(client, bit, on);
				expected[client] = on ? expected[client] | bit : expected[client] & ~bit;
			} else if (action < 15) {
				const unsigned char value = (unsigned char)(random() & 0x0f);
				object.Set_Object_Dirty_Bits(client, value);
				expected[client] = value;
			} else if (random() % 4 == 0) {
				object.Clear_Object_Dirty_Bits();
				memset(expected, 0, sizeof(expected));
			}
			for (int i = 0; i < CLIENTS; i++) if (object.Get_Object_Dirty_Bits(i) != expected[i] ||
				object.Get_Object_Dirty_Bits_2(i) != expected[i]) {
				printf("FAIL round %d step %d action %u client %d: %02x instead of %02x\n", round, step, action, i,
					object.Get_Object_Dirty_Bits(i), expected[i]);
				return 1;
			}
		}
	}
	if (repeats < 1000) { printf("FAIL only %lu repeats\n", repeats); return 1; }
	printf("PASS steps=%lu repeats=%lu\n", steps, repeats);
	return 0;
}

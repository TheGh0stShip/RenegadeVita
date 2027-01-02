#ifndef RENEGADE_MATCH_BOTS_H
#define RENEGADE_MATCH_BOTS_H

class cGameData;
class cPlayer;
class DialogBaseClass;
class Matrix3D;
class SoldierGameObj;
class VehicleGameObj;
class Vector3;

namespace RenegadeMatchBots {
// Extra player slots only. The map's authored actors are never counted here.
constexpr int MaxExtra = 24;

class Director;
class Session {
public:
	Session() = default;
	~Session();
	Session(const Session &) = delete;
	Session &operator=(const Session &) = delete;

	// Call once on the local host after WWNet reserves its human connections.
	bool Start(int extra);
	// The host preset counts human seats. The live scoreboard counts both.
	static int Config_Limit(const cGameData &game);
	static int Roster_Limit(const cGameData &game, int humans);
	void Reset_Round();
	static Session *Active() { return Host; }
	bool Small_Roster() const { return Count < 8; }
	void Think();
	void Share_Refinery(int team, int funds);
	void Radio_Command(int sender, int team, int command);
	void Clear_Spawn(SoldierGameObj &soldier, Matrix3D &transform);
	void Spawned(SoldierGameObj &soldier);
	static SoldierGameObj *Body(cPlayer &player);
	static bool Owns(SoldierGameObj *soldier);
	static void Change_Seat(VehicleGameObj &vehicle);
	static bool Tracking_Aim(VehicleGameObj &vehicle, const Vector3 &point);

private:
	static Session *Host;
	Director *Orders = nullptr;
	int Count = 0;
	int HumanSlots = 0;
	float NextJoin = 0;
	float NextOrder = 0;
	float LastTick = 0;
	int Cursor = 0;
};

enum class Mode { Practice, LAN };
constexpr int Confirmed = 0x5242;
int Selected(Mode mode);
int Capacity(int humans);

// Local WWUI control ID. The draft belongs to one host dialog, not to the
// network game or an on-disk retail server preset.
constexpr int HostCountID = 0x6b12;
void Add_Host_Count(DialogBaseClass &owner, int humans);
void Limit_Host_Count(DialogBaseClass &owner, int humans);
void Apply_Host_Count(DialogBaseClass &owner, int humans);
bool Handle_Host_Key(DialogBaseClass &owner, DialogBaseClass *maps, unsigned key, unsigned data);
void Choose_Practice(DialogBaseClass &owner, int command);
bool Confirming_Practice(const DialogBaseClass *owner, const DialogBaseClass *previous);
}
#endif

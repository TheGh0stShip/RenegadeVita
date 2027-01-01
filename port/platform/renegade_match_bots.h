#ifndef RENEGADE_MATCH_BOTS_H
#define RENEGADE_MATCH_BOTS_H

class cPlayer;
class DialogBaseClass;
class Matrix3D;
class SoldierGameObj;

namespace RenegadeMatchBots {
// Extra player slots only. The map's authored actors are never counted here.
constexpr int MaxExtra = 24;

class Session {
public:
	Session() = default;
	~Session();
	Session(const Session &) = delete;
	Session &operator=(const Session &) = delete;

	// Call once on the local host after WWNet reserves its human connections.
	bool Start(int extra);
	static Session *Active() { return Host; }
	void Think();
	void Clear_Spawn(SoldierGameObj &soldier, Matrix3D &transform);
	void Spawned(SoldierGameObj &soldier);
	static SoldierGameObj *Body(cPlayer &player);

private:
	static Session *Host;
	int Count = 0;
	float NextJoin = 0;
	float NextOrder = 0;
	float LastTick = 0;
	int Cursor = 0;
};

enum class Mode { Practice, LAN };
constexpr int Confirmed = 0x5242;
int Selected(Mode mode);
int Capacity(int humans);
void Choose(DialogBaseClass &owner, int command, Mode mode, int humans = 1);
}
#endif

#ifndef RENEGADE_BOT_SQUAD_H
#define RENEGADE_BOT_SQUAD_H

#include "renegade_match_bots.h"

namespace RenegadeMatchBots {
struct SquadPoint { float x = 0, y = 0, z = 0; };

// One short regroup on the way to a shared objective. The point is where the
// first attacker stands at half the distance between the bases, so it needs
// no map data and at least one teammate has already walked there. Only IDs and
// positions are kept. A hold ends when everyone called has arrived or dropped
// out, on contact at the point, when the objective changes or at a deadline
// fixed when it starts.
class Squad {
public:
	static constexpr int Slots = MaxExtra, Limit = 8;
	static constexpr float Fresh = 3.0f, Near = 6.5f, Reach = 70.0f, Pause = 45.0f;

	// Report an attacker on foot. True means wait at the returned point.
	// Room is asked only when a runner could stop the others where it stands.
	template<class Room> bool Hold(int slot, int player, int body, int objective,
		const SquadPoint &pos, const SquadPoint &goal, float span, float now, SquadPoint &rally, Room room)
	{
		if (slot < 0 || slot >= Slots || !player || !objective) return false;
		if (now < clock) *this = Squad{};
		clock = now;
		if (target != objective) {
			Release();
			for (Runner &r : runners) r.behind = false;
			target = objective;
			setback = 0;
		}
		Runner &me = runners[slot];
		if (me.player != player || me.body != body) {
			Leave(slot, true);
			me = Runner{};
			me.player = player;
			me.body = body;
		}
		me.pos = pos;
		me.seen = now;

		// Bases this close together have no useful ground between them.
		// Move the line back towards home after contact at the last point.
		const float line = span < 80 ? 0 : Least((span > 220 ? 110 : span * 0.5f) + setback, span * 0.7f);
		const float left = Flat(pos, goal);
		const bool crossed = line > 0 && me.behind && left <= line * line;
		me.behind = line > 0 && left > line * line;

		if (active) {
			if (me.called && Gap(pos, point) <= Near * Near) me.arrived = true;
			Settle(now);
		} else if (crossed && now >= nextCall) {
			// Walk on a little from a doorway or tunnel before stopping.
			if (room()) Call(slot, now);
			else me.behind = left > (line - 25) * (line - 25);
		}
		if (!active || !me.called) return false;
		rally = point;
		return true;
	}

	// The runner has another job. Contact where the squad is waiting sends
	// everyone on instead of leaving them standing under fire.
	void Leave(int slot, bool contact)
	{
		if (slot < 0 || slot >= Slots) return;
		Runner &r = runners[slot];
		const bool waiting = r.called && r.arrived;
		r.called = r.arrived = r.behind = false;
		if (active && contact && waiting) {
			setback = Least(setback + 20, 40);
			Release();
		}
	}

	// Stays bounded even if every runner has stopped reporting.
	bool Waiting(float now) const { return active && now >= clock && now < deadline; }

private:
	struct Runner {
		int player = 0, body = 0;
		SquadPoint pos;
		float seen = -10;
		bool behind = false, called = false, arrived = false;
	};
	Runner runners[Slots];
	SquadPoint point;
	int target = 0;
	float clock = 0, deadline = 0, nextCall = 0, setback = 0;
	bool active = false;

	static float Least(float a, float b) { return a < b ? a : b; }

	static float Flat(const SquadPoint &a, const SquadPoint &b)
	{
		return (a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y);
	}

	// Another floor is a longer walk than its height suggests.
	static float Gap(const SquadPoint &a, const SquadPoint &b)
	{
		return Flat(a, b) + 5 * (a.z - b.z) * (a.z - b.z);
	}

	void Release()
	{
		active = false;
		for (Runner &r : runners) r.called = r.arrived = false;
	}

	void Settle(float now)
	{
		int called = 0, missing = 0;
		for (int i = 0; i < Slots; ++i) {
			Runner &r = runners[i];
			if (r.called && now - r.seen >= Fresh) Leave(i, true);
			if (!r.called) continue;
			++called;
			if (!r.arrived) ++missing;
		}
		if (called < 2 || !missing || now >= deadline) Release();
	}

	void Call(int leader, float now)
	{
		point = runners[leader].pos;
		int called = 1;
		float farthest = 0;
		for (; called < Limit; ++called) {
			float best = Reach * Reach;
			Runner *next = nullptr;
			for (Runner &r : runners) {
				if (!r.behind || r.called || now - r.seen >= Fresh) continue;
				const float gap = Gap(r.pos, point);
				if (gap <= best) { best = gap; next = &r; }
			}
			if (!next) break;
			next->called = true;
			farthest = best;
		}
		// Do not stop a runner who is alone or a group already together.
		if (farthest <= Near * Near) { Release(); return; }
		runners[leader].called = runners[leader].arrived = true;
		active = true;
		// Six seconds for a near teammate, up to about thirteen for the farthest.
		deadline = now + 6 + farthest * (7.0f / (Reach * Reach));
		nextCall = now + Pause;
	}
};
}
#endif

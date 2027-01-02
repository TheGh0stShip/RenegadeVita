#ifndef RENEGADE_BOT_ROUTES_H
#define RENEGADE_BOT_ROUTES_H

#include "renegade_match_bots.h"
#include "renegade_tt_map_points.h"

namespace RenegadeMatchBots {
namespace Points = RenegadeMapPoints;

// The first step of each patrol is a map marker numbered zero. If the
// marker moves, disappears or cannot be reached, do not strand the guard.
struct Patrol {
	Points::Node node;
	float changeBy = 0;
	unsigned choice = 0;

	bool Resolve(int team, bool driving, const Vector3 &pos, float now)
	{
		constexpr auto kind = Points::Kind::Patrol;
		if (node.id && !Points::Refresh(kind, team, driving, node)) node = {};
		if (node.id) {
			const float radius = node.Radius(kind);
			if (now < changeBy && (pos - node.center).Length2() > radius * radius) return true;
		}
		if (!Points::Next(kind, team, driving, node, choice++, node)) {
			node = {};
			return false;
		}
		changeBy = now + 35;
		return true;
	}
};

// A route belongs to one side for the duration of a push. Never pin a
// participant in place while waiting for a dead or reassigned teammate.
class Rally {
	static_assert(MaxExtra <= 32, "rally masks must hold the largest roster");
	Points::Node node;
	unsigned joined = 0, arrived = 0;
	unsigned choice = 0;
	float registerBy = 0, finishBy = 0, againAt = 0;
	int goal = 0;
	float seen[MaxExtra] = {};

	void End(float now)
	{
		joined = arrived = 0;
		node = {};
		againAt = now + 45;
	}

public:
	void Leave(int slot)
	{
		joined &= ~(1u << slot);
		arrived &= joined;
	}

	bool Resolve(int side, int slot, int size, int objective, bool driving,
		const Vector3 &pos, float now, Points::Node &out)
	{
		constexpr auto kind = Points::Kind::Rally;
		const unsigned bit = 1u << slot;
		if (node.id) {
			for (int i = 0; i < MaxExtra; ++i)
				if ((joined & (1u << i)) && now - seen[i] > 4) Leave(i);
			if (!joined || objective != goal || now >= finishBy ||
				!Points::Refresh(kind, side, false, node)) {
				End(now);
				return false;
			}
		} else {
			if (now < againAt || size < 2 || !objective) return false;
			if (!Points::Next(kind, side, driving, {}, choice, node)) {
				againAt = now + 2;
				return false;
			}
			++choice;
			goal = objective;
			registerBy = now + 6;
			finishBy = now + 45;
		}
		if (driving && node.infantry) { Leave(slot); return false; }
		if (!(joined & bit)) {
			const int count = __builtin_popcount(joined);
			if (now >= registerBy || count >= 8 || count >= (size + 1) / 2) return false;
			joined |= bit;
		}
		seen[slot] = now;
		const float radius = node.Radius(kind);
		if ((pos - node.center).Length2() <= radius * radius) arrived |= bit;
		if (now >= registerBy && arrived == joined) {
			if (!Points::Next(kind, side, false, node, choice++, node)) {
				End(now);
				return false;
			}
			arrived = 0;
			finishBy = now + 45;
			if (driving && node.infantry) { Leave(slot); return false; }
		}
		out = node;
		return true;
	}
};
}
#endif

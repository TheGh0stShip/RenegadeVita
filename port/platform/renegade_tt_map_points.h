#ifndef RENEGADE_TT_MAP_POINTS_H
#define RENEGADE_TT_MAP_POINTS_H

#include "vector3.h"

// Map-authored MS_AI routes for the original listen server. The director
// keeps value snapshots only. An owner can leave or move between reviews.
namespace RenegadeMapPoints {
enum class Kind { Patrol, Rally };
struct Node {
	int id = 0;
	int group = 0;
	int step = 0;
	bool infantry = false;
	Vector3 center{0,0,0};

	float Radius(Kind type) const
	{
		return type == Kind::Patrol ? (infantry ? 3.0f : 6.0f) : (infantry ? 12.0f : 20.0f);
	}
};

bool Next(Kind type, int team, bool driving, const Node &previous, unsigned choice, Node &out);
bool Refresh(Kind type, int team, bool driving, Node &current);
}
#endif

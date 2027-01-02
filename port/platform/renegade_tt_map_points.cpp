// Native support for map points authored for Daniel Szabo's MS_AI scripts
// in Tiberian Technologies Scripts 4.8 Update 4. The EA script provider owns
// creation, parameters and save/load. The host director consumes the points.
#include "../../staging/scripts/scripts.h"
#include "renegade_tt_map_points.h"
#include <climits>

namespace RenegadeMapPoints {
namespace {
// Owner() is set by Attach on creation, or by the original pointer remapper
// on load. Keep only the script instances in this index. No secondary list
// of level objects, saved addresses or map-specific sidecar is needed.
class Point : public ScriptImpClass {
public:
	static Point *head;
	Point *next;
	const Kind type;

	explicit Point(Kind k) : next(head), type(k) { head = this; }
	~Point() override { Unlink(); }
	void Destroyed(GameObject *) override { Unlink(); }

	bool Read(Kind requested, int side, bool driving, Node &n)
	{
		if (type != requested || !Owner() || !Commands) return false;
		if ((Get_Int_Parameter(0) == 1 ? 1 : 0) != side) return false;
		n.infantry = Get_Int_Parameter(3) == 1;
		if (driving && n.infantry) return false;
		n.group = Get_Int_Parameter(1);
		n.step = Get_Int_Parameter(2);
		n.id = Commands->Get_ID(Owner());
		return n.id > 0 && n.step >= 0;
	}

	bool Position(Node &n)
	{
		if (Commands->Find_Object(n.id) != Owner()) return false;
		n.center = Commands->Get_Position(Owner());
		return n.center.Is_Valid();
	}

private:
	void Unlink()
	{
		Point **p = &head;
		while (*p && *p != this) p = &(*p)->next;
		if (*p) *p = next;
		next = nullptr;
	}
};
Point *Point::head = nullptr;

template<Kind K> struct RoutePoint final : Point {
	RoutePoint() : Point(K) {}
};
constexpr const char *Params = "Team=0:int,NodeGroup=0:int,NodeNum=0:int,IsInfantryOnly=0:int";
ScriptRegistrant<RoutePoint<Kind::Rally>> rally("MS_AI_Rally_Point", Params);
ScriptRegistrant<RoutePoint<Kind::Patrol>> patrol("MS_AI_Patrol_Point", Params);

// Continue in the same group. Patrols can wrap to the first point,
// preferring another group. A rally ends at its final checkpoint.
int Rank(Kind type, const Node &previous, const Node &n)
{
	if (!previous.id) return n.step == 0 ? 1 : 0;
	if (n.group == previous.group && previous.step < INT_MAX && n.step == previous.step + 1)
		return 3;
	if (type != Kind::Patrol || n.step) return 0;
	return n.group == previous.group ? 1 : 2;
}
}

bool Next(Kind type, int side, bool driving, const Node &previous, unsigned choice, Node &out)
{
	int best = 0;
	unsigned count = 0;
	Node pick;
	for (Point *p = Point::head; p; p = p->next) {
		Node n;
		if (!p->Read(type, side, driving, n)) continue;
		const int rank = Rank(type, previous, n);
		if (!rank || rank < best || !p->Position(n)) continue;
		if (rank > best) {
			count = 0;
			best = rank;
		}
		// Rotate alternatives without consuming campaign or network RNG.
		if (choice % ++count == 0) pick = n;
	}
	if (!count) return false;
	out = pick;
	return true;
}

bool Refresh(Kind type, int side, bool driving, Node &current)
{
	if (!current.id) return false;
	for (Point *p = Point::head; p; p = p->next) {
		Node n;
		if (p->Read(type, side, driving, n) && n.id == current.id && n.group == current.group &&
			n.step == current.step && p->Position(n)) {
			current = n;
			return true;
		}
	}
	return false;
}
}

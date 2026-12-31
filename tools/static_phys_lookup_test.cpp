// Compile the real staged setter, index and lookup with instrumented list links.
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <vector>

using uint32 = uint32_t;
class PhysClass;
class PhysicsSceneClass;
#include "lookup.inc"

class PhysClass {
public:
	uint32 InstanceID;
	explicit PhysClass(uint32 id) : InstanceID(id) {}
	uint32 Get_ID() const { return InstanceID; }
#include "setter.inc"
};

class StaticPhysClass : public PhysClass {
public:
	using PhysClass::PhysClass;
	~StaticPhysClass() { StaticPhysLookup::Invalidate(); }
};

struct List {
	std::vector<PhysClass *> nodes;
	bool Is_In_List(PhysClass *p) const {
		return std::find(nodes.begin(), nodes.end(), p) != nodes.end();
	}
};

static unsigned scans;
struct RefPhysListIterator {
	List *list;
	unsigned i;
	explicit RefPhysListIterator(List *l) : list(l) { ++scans; }
	void First() { i = 0; }
	bool Is_Done() const { return i == list->nodes.size(); }
	void Next() { ++i; }
	PhysClass *Peek_Obj() const { return list->nodes[i]; }
};

class PhysicsSceneClass {
public:
	List StaticObjList;
	void Add(PhysClass *p) {
		StaticPhysLookup::Invalidate();
		StaticObjList.nodes.insert(StaticObjList.nodes.begin(), p);
	}
	StaticPhysClass *Find_Static_Object(int instance_id)
#include "query.inc"
	void Check(int id) {
		PhysClass *expected = nullptr;
		for (auto *p : StaticObjList.nodes) {
			if (int(p->Get_ID()) == id) { expected = p; break; }
		}
		assert(Find_Static_Object(id) == expected);
	}
};

int main()
{
	PhysicsSceneClass a, b;
	StaticPhysClass first(17), next(18), alias(145), high(UINT32_MAX), zero(0);
	a.Check(17);
	for (auto *p : {&first, &next, &alias, &high, &zero}) a.Add(p);
	a.Check(17);
	const unsigned initial = scans;
	for (int i = 0; i < 10000; ++i) a.Check(17);
	assert(scans == initial);
	for (int id : {145, 17, 0, -1, -129, 145, 17}) a.Check(id);
	next.Set_ID(17); // An earlier object now wins the duplicate ID.
	a.Check(17);
	next.Set_ID(18);
	a.Check(17);
	assert(a.Find_Static_Object(17) == &first);
	auto *other = new StaticPhysClass(17);
	b.Add(other);
	for (int i = 0; i < 5; ++i) { a.Check(17); b.Check(17); }
	a.Add(other);
	a.Check(17);
	// A detached object may still be alive through another reference.
	a.StaticObjList.nodes.erase(a.StaticObjList.nodes.begin());
	a.Check(17);
	b.Check(17);
	b.StaticObjList.nodes.clear();
	delete other;
	b.Check(17);
	a.Check(17);
	first.Set_ID(0);
	a.Check(17);
	a.Check(0);
	return 0;
}

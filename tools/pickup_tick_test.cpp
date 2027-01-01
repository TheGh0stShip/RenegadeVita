// Compare the staged Think and owner setter with the pre-change Think.
// The test supplies list, driver, intersection and grant observers.
#include <array>
#include <cassert>
#include <cstdio>
#include <random>
#include <vector>
#include "renegade_pickup_candidates.h"

#define WWASSERT assert
#define WWPROFILE(scope)
enum { DEFAULT_COLLISION_GROUP, COLLISION_TYPE_PHYSICAL, STATE_GRANTING };
struct AABoxClass {};
struct PhysAABoxIntersectionTestClass {
	PhysAABoxIntersectionTestClass(AABoxClass, int, int) {}
};
struct CombatManager {
	static inline bool server = true;
	static bool I_Am_Server() { return server; }
};
struct Model {
	AABoxClass Get_Bounding_Box() { return {}; }
};
template<class T> class SLNode {
public:
	T *value;
	SLNode *next;
	SLNode *Next() { return next; }
	T *Data() { return value; }
};
struct SoldierGameObj;
struct VehicleGameObj;
struct SmartGameObj {
	int id = 0;
	int owner = -1;
	bool overlap = false;
	virtual SoldierGameObj *As_SoldierGameObj() { return nullptr; }
	virtual VehicleGameObj *As_VehicleGameObj() { return nullptr; }
	bool Is_Human_Controlled() const { return owner >= 0; }
	virtual void Set_Control_Owner(int value) { owner = value; }
	SmartGameObj *Peek_Physical_Object() { return this; }
	bool Intersection_Test(PhysAABoxIntersectionTestClass &);
};
struct SoldierGameObj : SmartGameObj {
	SoldierGameObj *As_SoldierGameObj() override { return this; }
	virtual bool Wants_Powerups() { return Is_Human_Controlled(); }
	void Set_Control_Owner(int) override;
};
struct Boss : SoldierGameObj {
	bool Wants_Powerups() override { return true; }
};
struct VehicleGameObj : SmartGameObj {
	SoldierGameObj *driver = nullptr;
	VehicleGameObj *As_VehicleGameObj() override { return this; }
	SoldierGameObj *Get_Driver() { return driver; }
};
using Node = SLNode<SmartGameObj>;
struct GameObjManager {
	Node *first = nullptr;
	Node *Head() { return first; }
	static GameObjManager *Get_Smart_Game_Obj_List()
	{
		static GameObjManager list;
		return &list;
	}
	static void Add_Star(SoldierGameObj *) {}
	static void Remove_Star(SoldierGameObj *) {}
};
static auto *list = GameObjManager::Get_Smart_Game_Obj_List();
static std::vector<int> visited;
bool SmartGameObj::Intersection_Test(PhysAABoxIntersectionTestClass &)
{
	visited.push_back(id);
	return overlap;
}
struct SimpleGameObj {
	int updates = 0;
	void Think() { ++updates; }
};
struct PowerUpGameObj : SimpleGameObj {
	Model model;
	int State = 0;
	unsigned grants = 0;
	SoldierGameObj *winner = nullptr;
	Model *Peek_Model() { return &model; }
	void Update_State() { ++updates; }
	void Grant(SoldierGameObj *s) { winner = s; ++grants; }
	void Reference();
	void Think();
};

#include "pickup_think.inc"

static unsigned comparisons;
static SoldierGameObj *Compare(int state = 0)
{
	PowerUpGameObj old, current;
	old.State = current.State = state;
	visited.clear();
	old.Reference();
	auto expected = visited;
	visited.clear();
	current.Think();
	assert(expected == visited && current.winner == old.winner);
	assert(current.grants == old.grants && current.grants <= 1);
	assert(current.updates == 2 && old.updates == current.updates);
	++comparisons;
	return current.winner;
}

static void Check_Changes()
{
	SoldierGameObj first, second;
	VehicleGameObj vehicle;
	Boss boss;
	SmartGameObj prop;
	first.id = 1; second.id = 2; vehicle.id = 3; boss.id = 4;
	first.overlap = second.overlap = vehicle.overlap = boss.overlap = true;
	Node d{&boss,nullptr}, c{&second,&d}, b{&vehicle,&c}, a{&first,&b}, p{&prop,&a};
	list->first = &p;
	assert(Compare() == &boss);
	{
		RenegadePickupFrame tick;
		assert(Compare() == &boss);
		second.Set_Control_Owner(0);
		assert(Compare() == &second && visited[0] == 2);
		vehicle.driver = &second;
		assert(Compare() == &second && visited[0] == 3);
		vehicle.driver = nullptr;
		assert(Compare() == &second && visited[0] == 2);
		first.Set_Control_Owner(1);
		assert(Compare() == &first);
		first.overlap = false;
		assert(Compare() == &second);
		{
			RenegadePickupFrame nested;
			second.Set_Control_Owner(-1);
			assert(Compare() == &boss);
		}
		first.Set_Control_Owner(-1);
		assert(Compare() == &boss);
		CombatManager::server = false;
		assert(!Compare());
		CombatManager::server = true;
		assert(!Compare(STATE_GRANTING));
		list->first = new Node{&second,&p};
		second.Set_Control_Owner(2);
		RenegadePickupFrame::Invalidate();
		assert(Compare() == &second);
		delete list->first;
		list->first = &p;
		second.Set_Control_Owner(-1);
		RenegadePickupFrame::Invalidate();
		assert(Compare() == &boss);
	}
	list->first = nullptr;
	assert(!Compare());
}

static void Check_Overflow_And_Order()
{
	std::array<SoldierGameObj, 96> people;
	std::array<VehicleGameObj, 12> vehicles;
	std::array<Node, 108> nodes;
	for (size_t i = 0; i < nodes.size(); ++i) {
		SmartGameObj *actor = i < people.size() ? static_cast<SmartGameObj *>(&people[i]) : &vehicles[i-people.size()];
		actor->id = static_cast<int>(i);
		nodes[i] = {actor, i+1 < nodes.size() ? &nodes[i+1] : nullptr};
	}
	list->first = nodes.data();
	std::mt19937 rng(711);
	for (unsigned pass = 0; pass < 250; ++pass) {
		RenegadePickupFrame frame;
		for (size_t i = 0; i < people.size(); ++i) {
			people[i].Set_Control_Owner(i < pass%97 ? 0 : -1);
			people[i].overlap = false;
		}
		people.back().overlap = true;
		for (auto &v : vehicles) { v.overlap = false; v.driver = nullptr; }
		Compare();
		for (unsigned step = 0; step < 100; ++step) {
			auto &person = people[rng()%people.size()];
			auto &vehicle = vehicles[rng()%vehicles.size()];
			person.overlap = rng()%7 == 0;
			vehicle.overlap = rng()%7 == 0;
			if (rng()%3 == 0) person.Set_Control_Owner(rng()%2 == 0 ? 0 : -1);
			vehicle.driver = rng()%2 == 0 ? &person : nullptr;
			Compare();
		}
	}
	list->first = nullptr;
}

static void Check_Reentry()
{
	SoldierGameObj first, second;
	Node b{&second, nullptr}, a{&first,&b};
	auto eligible = [](SmartGameObj *obj) { return obj->Is_Human_Controlled(); };
	RenegadePickupFrame frame;
	first.Set_Control_Owner(1);
	unsigned seen = 0;
	RenegadePickupFrame::Visit(&a, eligible, [&](SmartGameObj *obj) {
		++seen;
		if (obj == &first) {
			second.Set_Control_Owner(0);
			unsigned count = 0;
			RenegadePickupFrame::Visit(&a,eligible,[&](SmartGameObj *) { ++count; return false; });
			assert(count == 2);
		}
		return false;
	});
	assert(seen == 2);
	auto *head = new Node{&first,&b};
	RenegadePickupFrame::Invalidate();
	RenegadePickupFrame::Visit(head, eligible, [&](SmartGameObj *obj) {
		assert(obj == &first);
		RenegadePickupFrame::Invalidate();
		delete head;
		return true;
	});
}

int main()
{
	Check_Changes();
	Check_Overflow_And_Order();
	Check_Reentry();
	std::printf("PASS pickups %u comparisons\n", comparisons);
}

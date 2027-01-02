// Exercise the path solver's actual one-based open list and portal hook.
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>
#include "binheap.h"
#include "renegade_path_width_cache.h"

#define CHECK(e) do { if (!(e)) { std::fprintf(stderr, "line %d: %s\n", __LINE__, #e); std::exit(1); } } while (0)

struct Portal {
	uint32 slot = 0;
	void Set_Heap_Location(uint32 i) { slot = i; }
};

struct PathNodeClass final : HeapNodeClass<float> {
	Portal storage;
	Portal *m_Portal = &storage;
	uint32 m_HeapLocation = 0;
	bool m_InClosedList = true;
	float cost = 0;
	uint32 Get_Heap_Location() const override { return m_HeapLocation; }
	float Heap_Key() const override { return cost; }
	void Set_Heap_Location(uint32) override;
};

#include "path_node_location.inc"

static void Test_Reused_Slot()
{
	BinaryHeapClass<float> open(10000);
	PathNodeClass previous, next;
	previous.cost = 2;
	next.cost = 48;
	open.Insert(&previous);
	CHECK(open.Remove_Min() == &previous);
	CHECK(open.Get_Number_Of_Elements() == 0);
	CHECK(open.Remove_Min() == nullptr);
	open.Insert(&next);
	// A return via the earlier portal must not overwrite a different
	// route just because it became the first node in the queue.
	CHECK(previous.storage.slot == 0 && previous.m_InClosedList);
	CHECK(next.storage.slot == 1 && open.Peek_Node(1) == &next);
	CHECK(open.Remove_Min() == &next && next.storage.slot == 0);
	CHECK(!open.Peek_Node(1));
}

template<class Heap>
static void Test_Order_And_Membership()
{
	constexpr unsigned int size = 128;
	Heap open(size + 1);
	PathNodeClass nodes[size];
	bool live[size] = {};
	std::mt19937 rng(11804);
	for (unsigned i = 0; i != 50000; ++i) {
		const unsigned index = rng() % size;
		PathNodeClass &node = nodes[index];
		if (!live[index]) {
			node.cost = static_cast<float>(rng() % 127);
			open.Insert(&node);
			live[index] = true;
		} else if (rng() % 3 == 0) {
			node.cost -= 1.0f;
			open.Percolate_Up(node.storage.slot);
		} else {
			auto *first = static_cast<PathNodeClass *>(open.Remove_Min());
			CHECK(first && first->storage.slot == 0 && first->m_InClosedList);
			const auto k = first - nodes;
			CHECK(k >= 0 && k < size && live[k]);
			live[k] = false;
			for (unsigned j = 0; j < size; ++j)
				CHECK(!live[j] || first->cost <= nodes[j].cost);
		}
		unsigned count = 0;
		for (unsigned k = 0; k < size; ++k) {
			const unsigned slot = nodes[k].storage.slot;
			CHECK(slot == nodes[k].Get_Heap_Location());
			CHECK(nodes[k].m_InClosedList == !live[k]);
			CHECK((slot != 0) == live[k]);
			if (!live[k]) continue;
			CHECK(slot <= open.Get_Number_Of_Elements() && open.Peek_Node(slot) == &nodes[k]);
			++count;
		}
		CHECK(open.Get_Number_Of_Elements() == count);
		if (count < size) CHECK(!open.Peek_Node(count + 1));
	}
	// The solver unlinks its nodes before releasing them, then flushes.
	open.Flush_Array();
	CHECK(!open.Remove_Min());
	for (unsigned i = 0; i <= size; ++i) CHECK(!open.Peek_Node(i));
	for (auto &n : nodes) open.Insert(&n);
	while (open.Remove_Min()) {}
	for (unsigned i = 0; i <= size; ++i) CHECK(!open.Peek_Node(i));
}

static void Test_Flush()
{
	BinaryHeapClass<float> owned(10000);
	auto *node = new PathNodeClass;
	owned.Insert(node);
	delete node;
	owned.Flush_Array();
	owned.Flush_Array();
	for (unsigned i = 0; i < 10000; ++i) CHECK(!owned.Peek_Node(i));
	PathNodeClass entry;
	HeapNodeClass<float> *borrowed[17];
	for (auto &ptr : borrowed) ptr = &entry;
	BinaryHeapClass<float> external(borrowed, 17);
	external.Flush_Array();
	for (auto *ptr : borrowed) CHECK(!ptr);
	external.Insert(&entry);
	CHECK(external.Remove_Min() == &entry);
	CHECK(entry.storage.slot == 0);
}

static void Test_Passage_Widths()
{
	RenegadePath::PassageWidths cache;
	int sides[2] = {};
	float width = -1.0f;
	CHECK(!cache.Find(&sides[0], 0, &width));
	cache.Store(&sides[0], 0, 2.5f);
	CHECK(!cache.Find(&sides[1], 0, &width));
	CHECK(cache.Find(&sides[0], 0, &width) && width == 2.5f);

	// Two portal IDs share a slot. The evicted lookup must recompute
	// even if both approaches are from the same sector.
	cache.Store(&sides[0], 2048, 0.0f);
	CHECK(!cache.Find(&sides[0], 0, &width));
	CHECK(cache.Find(&sides[0], 2048, &width) && width == 0.0f);
	cache.Store(&sides[1], 128000, 3.25f);
	cache.Invalidate();
	CHECK(!cache.Find(&sides[0], 2048, &width));
	CHECK(!cache.Find(&sides[1], 128000, &width));
	cache.Store(&sides[1], 128000, 1.75f);
	CHECK(cache.Find(&sides[1], 128000, &width) && width == 1.75f);
}

int main()
{
	Test_Reused_Slot();
	Test_Order_And_Membership<BinaryHeapClass<float>>();
	Test_Order_And_Membership<BinaryHeapClass<float, PathNodeClass>>();
	Test_Passage_Widths();
	Test_Flush();
	std::puts("PASS path heap 50000 operations per heap type, passage widths, portal membership, slot reuse and both storage modes");
}

// Check native sight ordering, overflow, and a script that changes
// the object list between two visibility checks.
#include <cassert>
#include <cstdio>
#include <vector>
#include "renegade_sight_candidates.h"

struct Actor {
	int index;
	bool smart;
	Actor *As_SmartGameObj() { return smart ? this : nullptr; }
};
struct Entry {
	Actor *actor;
	Entry *next;
	Entry *Next() const { return next; }
	Actor *Data() const { return actor; }
};
struct List {
	Entry *head = nullptr;
	Entry *Head() const { return head; }
};

static void Compare(int count, bool mutate)
{
	std::vector<Actor> actors(count * 2 + 1);
	std::vector<Entry> original(actors.size()), smart(actors.size());
	List all, targets;
	for (int i = 0; i < count * 2; ++i) {
		actors[i] = {i, i % 2 == 1};
		original[i] = {&actors[i], all.Head()};
		all.head = &original[i];
		if (!actors[i].smart) continue;
		smart[i] = {&actors[i], nullptr};
		if (i == 1) targets.head = &smart[i];
		else smart[i-2].next = &smart[i];
	}
	std::vector<int> walked;
	RenegadeSightWalk::Visit<Actor>(targets, all, [&](Actor *actor) {
		walked.push_back(actor->index);
		if (mutate && walked.size() == 1) {
			// A new head was born too late. The following target was
			// removed and must never be dereferenced via the snapshot.
			const int i = count * 2;
			actors[i] = {i, true};
			original[i] = {&actors[i], all.head};
			all.head = &original[i];
			smart[i] = {&actors[i], nullptr};
			smart[i-1].next = &smart[i];
			original[i-2].next = original[i-3].next;
			smart[i-5].next = &smart[i-1];
			RenegadeSightWalk::Invalidate();
		}
	});
	std::vector<int> expected;
	for (int i = count * 2 - 1; i >= 1; i -= 2)
		if (!mutate || i != count * 2 - 3) expected.push_back(i);
	assert(walked == expected);
}

int main()
{
	for (int n : {0, 1, 3, 24, 127, 128, 129, 512}) {
		Compare(n, false);
		if (n >= 3) Compare(n, true);
	}
	std::puts("PASS sight order, overflow and observer changes");
}

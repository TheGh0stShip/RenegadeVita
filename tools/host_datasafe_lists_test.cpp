// The list that the data safe picks for a new value: the same one, with the same
// random numbers, as the original search, without a look at the lists of other
// types and at full ones. Built with the address checker, which guards those.
#include "crandom.h"
#include "datasafe.h"
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <vector>
#include <sanitizer/asan_interface.h>

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "line %d: %s\n", __LINE__, #x); std::exit(1); } } while (0)

struct Safe_ : GenericDataSafeClass {
	static int Lists() { return NumLists; }

	// The original search. -1: a new list is needed.
	static int Search(int type, CRandom &random)
	{
		std::vector<int> contenders;
		for (int i = 0; i < NumLists; ++i) {
			if ((Safe[i]->EntryType == type || Safe[i]->EntryType == -1) &&
				Safe[i]->EntryCount < MAX_ENTRIES_PER_LIST) contenders.push_back(i);
		}
		if (contenders.empty()) return -1;
		return contenders[contenders.size() > 1 ? random.Get_Int(0, int(contenders.size()) - 1) : 0];
	}

	static void Compare(int type)
	{
		CRandom before = FreeRandom;
		const int lists = NumLists;
		int expected = Search(type, before);
		if (expected == -1) expected = lists;
		std::vector<int> guarded;
		for (int i = 0; i < NumLists; ++i) {
			const bool usable = (Safe[i]->EntryType == type || Safe[i]->EntryType == -1) &&
				Safe[i]->EntryCount < MAX_ENTRIES_PER_LIST;
			if (!usable) guarded.push_back(i);
		}
		for (int i : guarded) ASAN_POISON_MEMORY_REGION(Safe[i], sizeof(*Safe[i]));
		const int found = Get_Random_List_For_Insertion(type);
		for (int i : guarded) ASAN_UNPOISON_MEMORY_REGION(Safe[i], sizeof(*Safe[i]));
		CHECK(found == expected);
		CHECK(FreeRandom.Get_Int(0, 1 << 30) == before.Get_Int(0, 1 << 30));
	}
};

template<class T> struct Values {
	std::vector<std::unique_ptr<SafeDataClass<T>>> values;
	std::vector<T> expected;
	void Add(T value) { values.emplace_back(new SafeDataClass<T>(value)); expected.push_back(value); }
	void Drop(size_t at)
	{
		values[at] = std::move(values.back()); values.pop_back();
		expected[at] = expected.back(); expected.pop_back();
	}
	void Check() { for (size_t i = 0; i < values.size(); ++i) CHECK((T)*values[i] == expected[i]); }
};

int main()
{
	Values<int> whole;
	Values<float> part;
	Values<unsigned int> plain;
	unsigned seed = 11;
	const auto next = [&seed](unsigned below) { seed = seed * 1103515245U + 12345U; return (seed >> 16) % below; };
	// A level fills the safe, a fight changes it, the next level empties it.
	for (int round = 0; round < 3; ++round) {
		for (int step = 0; step < 6000; ++step) {
			const unsigned grow = step < 3000 ? 8U : step < 4500 ? 5U : 2U;
			if (next(10U) < grow) {
				switch (next(3U)) {
				case 0: whole.Add(int(next(30000U))); break;
				case 1: part.Add(float(next(30000U)) * 0.25F); break;
				default: plain.Add(next(30000U)); break;
				}
			} else {
				if (!whole.values.empty() && next(2U)) whole.Drop(next(unsigned(whole.values.size())));
				if (!part.values.empty() && next(2U)) part.Drop(next(unsigned(part.values.size())));
				if (!plain.values.empty() && next(2U)) plain.Drop(next(unsigned(plain.values.size())));
			}
			if (step % 16 == 0) for (int type = 0; type < 4; ++type) Safe_::Compare(type);
		}
		whole.Check();
		part.Check();
		plain.Check();
	}
	CHECK(Safe_::Lists() > 100);
	std::printf("datasafe lists PASS lists=%d\n", Safe_::Lists());
	return 0;
}

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita

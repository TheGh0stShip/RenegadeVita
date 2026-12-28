// Exercise the actual WWUI row swaps and EVA callback, with no game assets.
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <vector>

using std::min;
using uint32 = unsigned;
#define CALLBACK
struct Objective { int ID, Status; };
namespace ObjectiveManager {
enum { STATUS_IS_PENDING, STATUS_ACCOMPLISHED, STATUS_FAILED, STATUS_HIDDEN };
std::vector<Objective> entries;
int Get_Objective_Count() { return int(entries.size()); }
Objective *Get_Objective(int i) { return &entries.at(i); }
}
int CurrentObjectiveIndex;

struct ListCtrlClass;
using LISTCTRL_SORT_CALLBACK = int (*)(ListCtrlClass *, int, int, uint32);
struct ListRowClass { int index; };
struct ListCtrlClass {
	int CurrSel = -1;
	std::vector<ListRowClass *> RowInfoList;
	struct Column {
		std::vector<int> data;
		void Swap_Entries(int i, int j) { std::swap(data.at(i), data.at(j)); }
	};
	struct {
		Column column;
		int Count() const { return 1; }
		Column *operator[](int i) { assert(i == 0); return &column; }
	} ColList;
	int Get_Entry_Data(int i, int col) { return ColList[col]->data.at(i); }
	int Get_Entry_Count() const { return int(RowInfoList.size()); }
	void Sort(LISTCTRL_SORT_CALLBACK, uint32);
	void Quick_Sort(int, int, LISTCTRL_SORT_CALLBACK, uint32);
	void Set_Dirty() {}
};
struct EvaObjectivesTabClass { static int ListSortCallback(ListCtrlClass *, int, int, uint32); };
#include "eva_sort.inc"

static void Check(int current)
{
	using namespace ObjectiveManager;
	CurrentObjectiveIndex = current;
	const int n = Get_Objective_Count();
	ListCtrlClass list;
	std::vector<ListRowClass> rows(n);
	for (int i = 0; i < n; ++i) {
		if (entries[i].Status == STATUS_HIDDEN) continue;
		rows[i].index = i;
		list.RowInfoList.push_back(&rows[i]);
		list.ColList[0]->data.push_back(i);
	}
	// Walk from the marker in objective-manager order, completed rows last.
	std::vector<int> expected;
	for (bool completed : {false, true}) {
		for (int step = 0; step < n; ++step) {
			const int i = (current + step) % n;
			if (entries[i].Status != STATUS_HIDDEN &&
				(entries[i].Status == STATUS_ACCOMPLISHED) == completed) expected.push_back(i);
		}
	}
	list.Sort(EvaObjectivesTabClass::ListSortCallback, 0);
	for (int row = 0; row < list.Get_Entry_Count(); ++row) {
		const int index = list.Get_Entry_Data(row, 0);
		assert(index == list.RowInfoList.at(row)->index);
		if (index != expected.at(row)) {
			std::fprintf(stderr, "visible=%d current=%d row=%d expected=%d actual=%d\n",
				list.Get_Entry_Count(), current, row, entries[expected[row]].ID, entries[index].ID);
			std::abort();
		}
	}
}

int main()
{
	using namespace ObjectiveManager;
	// M02 before and after objective 203, then the later 21-row mission list.
	for (auto pending : {std::vector<int>{203,202,217,211,210,208,207,201},
		std::vector<int>{202,217,211,210,208,207,201},
		std::vector<int>{204,205,220,219,218,202,217,211,210,208,207}}) {
		entries.clear();
		for (int id : pending) entries.push_back({id, STATUS_IS_PENDING});
		const int visible = pending.size() == 11 ? 21 : 16;
		while (Get_Objective_Count() < visible)
			entries.push_back({300 + Get_Objective_Count(), STATUS_ACCOMPLISHED});
		entries.push_back({222, STATUS_HIDDEN});
		entries.push_back({223, STATUS_HIDDEN});
		for (int i = 0; i < int(pending.size()); ++i) Check(i);
	}
	entries.clear();
	Check(0);
	for (int n = 1; n <= 40; ++n) {
		entries.push_back({1000 + n, (n * 7) % 4});
		for (int i = 0; i < n; ++i)
			if (entries[i].Status == STATUS_IS_PENDING) Check(i);
	}
	std::puts("EVA objective order PASS");
}

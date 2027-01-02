// Renegade Vita. See LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
// A sight check only considers smart objects, a small part of the master
// object list. Both lists receive an object while it is constructed: the
// master list at its head, the smart list at its tail. The smart list read
// backwards is therefore the order in which the original walk met them.
#pragma once

class RenegadeSightWalk {
	enum { Capacity = 128 };

	static unsigned &Changes()
	{
		static unsigned changes = 0;
		return changes;
	}

public:
	// Every addition to or removal from the smart list must report here.
	static void Invalidate() { ++Changes(); }

	template<class Smart, class SmartList, class MasterList, class Visitor>
	static void Visit(const SmartList &smart_list, const MasterList &master_list, Visitor visit)
	{
		Smart *order[Capacity];
		unsigned count = 0;
		auto *smart_node = smart_list.Head();
		for (; smart_node && count < Capacity; smart_node = smart_node->Next())
			order[count++] = smart_node->Data();

		auto *node = master_list.Head();
		if (!smart_node) {
			const unsigned changes = Changes();
			Smart *last = nullptr;
			while (count) {
				last = order[--count];
				visit(last);
				if (Changes() != changes) break;
			}
			if (Changes() == changes) return;
			// A callback added or removed objects. The rest of the snapshot may
			// be stale, and so is the old head of the master list. Go on from
			// here in the list the original walked.
			node = master_list.Head();
			while (node && node->Data()->As_SmartGameObj() != last) node = node->Next();
			if (!node) return;
			node = node->Next();
		}
		for (; node; node = node->Next()) {
			Smart *obj = node->Data()->As_SmartGameObj();
			if (obj) visit(obj);
		}
	}
};

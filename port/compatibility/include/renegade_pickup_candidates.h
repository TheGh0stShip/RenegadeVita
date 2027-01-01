// A pickup can skip computer-controlled soldiers that never accept it.
// Share the filter only within one game-thread Think pass. The original
// smart list still owns the objects, their order and ties at a pickup.
#pragma once

template<class T> class SLNode;
class SmartGameObj;

template<class Node>
class RenegadePickupList {
	enum { Capacity = 64, TooMany = Capacity + 1, Empty = Capacity + 2 };
	Node *Order[Capacity];
	unsigned Count = Empty;
	bool Visiting = false;
	RenegadePickupList *Previous;

	static RenegadePickupList *&Active()
	{
		static RenegadePickupList *current = nullptr;
		return current;
	}

	template<class Eligible>
	void Collect(Node *head, Eligible eligible)
	{
		unsigned count = 0;
		for (Node *node = head; node; node = node->Next()) {
			if (!eligible(node->Data())) continue;
			if (count == Capacity) {
				Count = TooMany;
				return;
			}
			Order[count++] = node;
		}
		Count = count;
	}

public:
	RenegadePickupList() : Previous(Active()) { Active() = this; }
	RenegadePickupList(const RenegadePickupList &) = delete;
	RenegadePickupList &operator=(const RenegadePickupList &) = delete;
	~RenegadePickupList()
	{
		Active() = Previous;
		Invalidate();
	}

	static void Invalidate()
	{
		if (Active()) Active()->Count = Empty;
	}

	template<class Eligible, class Attempt>
	static void Visit(Node *head, Eligible eligible, Attempt attempt)
	{
		RenegadePickupList *list = Active();
		if (list && !list->Visiting) {
			if (list->Count == Empty) list->Collect(head, eligible);
			if (list->Count <= Capacity) {
				list->Visiting = true;
				Node *resume = nullptr;
				for (unsigned i = 0; i < list->Count; ++i) {
					Node *node = list->Order[i];
					// A grant can remove actors. Never touch that node again.
					if (attempt(node->Data())) break;
					if (list->Count == Empty) {
						// The original loop also advances from the current
						// node after an unsuccessful intersection.
						resume = node->Next();
						break;
					}
				}
				list->Visiting = false;
				head = resume;
			}
		}
		// No active tick, a nested visit, overflow or mid-walk change.
		for (Node *node = head; node; node = node->Next()) {
			if (attempt(node->Data())) return;
		}
	}
};

using RenegadePickupFrame = RenegadePickupList<SLNode<SmartGameObj>>;

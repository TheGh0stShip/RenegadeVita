// The lock around list nodes: nothing is lost when threads meet, in both kinds.
#include "mutex.h"
#include "mempool.h"
#include <thread>
#include <vector>
#include <stdio.h>
#include <string.h>

struct Node : public AutoPoolClass<Node, 256> { unsigned long value[3]; };
DEFINE_AUTO_POOL(Node, 256);

static FastCriticalSectionClass Section;
static unsigned long Counter;

int main(int argc, char **argv)
{
	const char good[] = "RVFS1 3\n";
	unsigned mask = 7U;
	if (!Renegade_Frame_Savings_Parse(good, 8U, &mask) || mask != 3U) return 1;
	for (const char *bad : {"RVFS1 G\n", "RVFS1 3 ", "RVFS2 3\n", "RVFS1 x\n", "RVFS1 -\n"}) {
		if (Renegade_Frame_Savings_Parse(bad, 8U, &mask) || mask != 3U) return 1;
	}
	if (Renegade_Frame_Savings_Parse(good, 7U, &mask) || Renegade_Frame_Savings_Parse(good, 9U, &mask)) return 1;
	for (unsigned kind : {0U, unsigned(RENEGADE_SAVE_LIST_LOCKS)}) {
		g_renegade_frame_savings = kind;
		Counter = 0;
		std::vector<std::thread> threads;
		unsigned long broken = 0;
		for (unsigned long t = 1; t <= 4; ++t) threads.emplace_back([t, &broken] {
			Node *held[64] = {};
			for (unsigned long i = 0; i < 200000; ++i) {
				{
					FastCriticalSectionClass::LockClass lock(Section);
					const unsigned long seen = *const_cast<volatile unsigned long *>(&Counter);
					*const_cast<volatile unsigned long *>(&Counter) = seen + 1;
				}
				Node *&slot = held[i % 64];
				if (slot != 0) {
					if (slot->value[0] != t || slot->value[2] != i - 64) __atomic_add_fetch(&broken, 1, __ATOMIC_RELAXED);
					delete slot;
				}
				slot = new Node;
				slot->value[0] = t; slot->value[2] = i;
			}
			for (Node *node : held) delete node;
		});
		for (std::thread &thread : threads) thread.join();
		printf("kind=%u count=%lu broken=%lu\n", kind, Counter, broken);
		if (Counter != 800000UL || broken != 0) return 1;
	}
	return 0;
}

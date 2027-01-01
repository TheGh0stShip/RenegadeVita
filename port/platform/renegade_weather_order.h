#ifndef RENEGADE_WEATHER_ORDER_H
#define RENEGADE_WEATHER_ORDER_H

#include <stdlib.h>

// Cache only the traversal order. The engine's pool and linked list still
// own the particles, including deletion, spawn order and the draw order.
template<class Particle>
class RenegadeWeatherOrder {
public:
	RenegadeWeatherOrder() = default;
	RenegadeWeatherOrder(const RenegadeWeatherOrder &) = delete;
	RenegadeWeatherOrder &operator=(const RenegadeWeatherOrder &) = delete;
	~RenegadeWeatherOrder() { free(slots); }

	// Kill also runs outside Update. No cached pointer may survive such a call.
	void Invalidate() { used = 0; }

	class Walk {
	public:
		Walk(RenegadeWeatherOrder &order, Particle *head, unsigned count)
			: owner(order), total(count), remaining(count)
		{
			if (order.Prepare(head, count)) {
				items = order.slots;
				capacity = order.capacity;
				read = write = order.first;
				ahead = read + Lookahead;
				if (ahead >= capacity) ahead -= capacity;
			}
			// Only a completed walk publishes its compacted list of survivors.
			owner.Invalidate();
		}
		Walk(const Walk &) = delete;
		Walk &operator=(const Walk &) = delete;
		~Walk() { if (items && !remaining) owner.used = kept; }

		Particle *Next(Particle *current)
		{
			if (!items) {
#if defined(__GNUC__)
				if (current->Next) __builtin_prefetch(current->Next);
#endif
				return current->Next;
			}
			--remaining;
#if defined(__GNUC__)
			if (remaining >= Lookahead) __builtin_prefetch(items[ahead]);
			ahead = Increment(ahead);
#endif
			read = Increment(read);
			return remaining ? items[read] : nullptr;
		}

		void Keep(Particle *current)
		{
			if (!items) return;
			// Write only to a slot already visited, never over the next entry.
			if (kept + remaining + 1U != total) items[write] = current;
			write = Increment(write);
			++kept;
		}

	private:
		enum : unsigned { Lookahead = 6 };
		unsigned Increment(unsigned i) const { return i + 1 == capacity ? 0 : i + 1; }
		RenegadeWeatherOrder &owner;
		const unsigned total;
		unsigned remaining;
		Particle **items = nullptr;
		unsigned capacity = 0, read = 0, write = 0, ahead = 0, kept = 0;
	};

private:
	bool Prepare(Particle *head, unsigned count)
	{
		// Same upper bound as Spawn. At most 43,688 bytes of pointers on ARM.
		constexpr unsigned limit = 65535U / (2U * 3U);
		if (disabled || count < 256 || count > limit) return false;
		if (count > capacity) {
			// Growth can rebuild from the list. Do not hold two arrays at once.
			free(slots);
			capacity = (count + 511U) & ~511U;
			if (capacity > limit) capacity = limit;
			slots = static_cast<Particle **>(malloc(capacity * sizeof(Particle *)));
			used = 0;
			if (!slots) {
				disabled = true;
				return false;
			}
		}
		// Spawn prepends at the head. Attach the new prefix to last frame's
		// survivors without moving their records or changing their order.
		if (count < used) used = 0;
		const unsigned added = count - used;
		first = first >= added ? first - added : first + capacity - added;
		unsigned at = first;
		for (unsigned i = 0; i < added; ++i) {
			if (!head) return false;
			slots[at] = head;
			head = head->Next;
			if (++at == capacity) at = 0;
		}
		return used ? head == slots[at] : head == nullptr;
	}

	Particle **slots = nullptr;
	unsigned capacity = 0, first = 0, used = 0;
	bool disabled = false;
};

#endif

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita

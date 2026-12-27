#pragma once

// Finds the entries of a long list by their name without visiting each of them.
//
// The original compares a wanted name with every script and every definition in
// turn. Each comparison reads two places that are rarely in the cache, there are
// thousands of entries, and one new soldier asks several times, in the middle of
// a fight.
//
// The index keeps positions by the hash of the name, regardless of case like the
// comparisons of the original. Positions with an equal hash come in the order of
// the list, so the first one that the caller accepts is the one that a walk from
// the start would have found. The caller still compares the name. Whoever changes
// the list calls Clear; the next search builds the index again.
//
// For objects with static storage: there is no destructor, because entries that
// are destroyed at the end of the program still call Clear.

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

class RenegadeNameIndex {
public:
	static constexpr unsigned None = 0xffffU;

	constexpr RenegadeNameIndex() = default;
	RenegadeNameIndex(const RenegadeNameIndex &) = delete;
	RenegadeNameIndex &operator=(const RenegadeNameIndex &) = delete;

	bool Is_Built() const { return first != nullptr; }

	void Clear()
	{
		free(first);
		first = next = tag = nullptr;
	}

	// name_of(position) may answer null: such an entry is never found. False
	// without memory or with too many entries; the caller then walks its list.
	template<class NameOf> bool Build(unsigned count, NameOf name_of)
	{
		Clear();
		if (count >= None) return false;
		unsigned slots = 1U;
		while (slots < count) slots <<= 1U;
		first = static_cast<uint16_t *>(malloc((slots + 2U * count) * sizeof(uint16_t)));
		if (first == nullptr) return false;
		next = first + slots;
		tag = next + count;
		mask = slots - 1U;
		memset(first, 0xff, slots * sizeof(uint16_t));
		for (unsigned at = count; at-- > 0U;) {
			const char *const name = name_of(at);
			if (name == nullptr) continue;
			const uint32_t hash = Hash(name);
			tag[at] = static_cast<uint16_t>(hash >> 16U);
			next[at] = first[hash & mask];
			first[hash & mask] = static_cast<uint16_t>(at);
		}
		return true;
	}

	// The positions that may have this name, in the order of the list:
	// for (unsigned at = index.First(name); at != None; at = index.Next(at))
	unsigned First(const char *name) const
	{
		if (name == nullptr) return None;
		const uint32_t hash = Hash(name);
		return Match(first[hash & mask], static_cast<uint16_t>(hash >> 16U));
	}
	unsigned Next(unsigned at) const { return Match(next[at], tag[at]); }

private:
	uint16_t *first = nullptr, *next = nullptr, *tag = nullptr;
	uint32_t mask = 0U;

	unsigned Match(unsigned at, uint16_t wanted) const
	{
		while (at != None && tag[at] != wanted) at = next[at];
		return at;
	}

	static uint32_t Hash(const char *name)
	{
		uint32_t hash = UINT32_C(0x811c9dc5);
		for (; *name != 0; ++name) {
			const unsigned char c = static_cast<unsigned char>(*name);
			hash = (hash ^ (c >= 'A' && c <= 'Z' ? c + 32U : c)) * UINT32_C(0x01000193);
		}
		return hash ^ (hash >> 15U);
	}
};

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita

// Renegade Vita. See LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
#pragma once

#include <stdint.h>

namespace RenegadePath {

// The original path manager runs one solver at a time. Only a narrow
// portal needs the expensive search for neighbours. Cache the combined
// span on that side of the portal. Access rights, direction, the direct
// width test and object clearance are still evaluated for every request.
class PassageWidths {
public:
	bool Find(const void *sector, uint32_t id, float *width) const
	{
		const Entry &entry = entries[Slot(sector, id)];
		if (entry.revision != revision || entry.sector != sector || entry.id != id) return false;
		*width = entry.width;
		return true;
	}

	void Store(const void *sector, uint32_t id, float width)
	{
		entries[Slot(sector, id)] = {sector, id, revision, width};
	}

	// Called when a portal box, list or ID mapping changes. Loading a map
	// can add thousands of portals, so avoid clearing the table on each edit.
	void Invalidate()
	{
		if (++revision == 0) {
			for (auto &entry : entries) entry = {};
		}
	}

private:
	struct Entry {
		const void *sector;
		uint32_t id, revision;
		float width;
	};

	static constexpr unsigned Capacity = 2048;

	static unsigned Slot(const void *sector, uint32_t id)
	{
		return ((reinterpret_cast<uintptr_t>(sector) >> 3) ^ id) & (Capacity - 1);
	}

	Entry entries[Capacity] = {};
	uint32_t revision = 0;
};

} // namespace RenegadePath

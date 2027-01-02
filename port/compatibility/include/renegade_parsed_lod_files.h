#pragma once
#include <cstring>

// A level dependency can supply the entire W3D before the HLOD asks for
// its first child. Keep only successful, bare detail-file names. The retail
// archives have 259 such names, all under 20 bytes. Overflow, other naming
// schemes and different case take the ordinary path. Only the loader writes.
class RenegadeParsedLodFiles {
	static constexpr unsigned Slots = 320, Width = 20;
	const void *owner = nullptr;
	const void *factory = nullptr;
	unsigned count = 0;
	char names[Slots][Width] = {};

	static unsigned Length(const char *name)
	{
		if (!name) return 0;
		for (unsigned i = 0; i < Width; ++i) {
			const char c = name[i];
			if (!c) {
				return i >= 8 && name[i - 7] == '_' && name[i - 6] == 'L' &&
					name[i - 5] >= '0' && name[i - 5] <= '9' && !std::strcmp(name + i - 4, ".w3d") ? i : 0;
			}
			if (c == '/' || c == '\\' || c == ':') break;
		}
		return 0;
	}

public:
	static RenegadeParsedLodFiles &Get()
	{
		static RenegadeParsedLodFiles files;
		return files;
	}

	void Clear() { count = 0; owner = factory = nullptr; }

	void Remember(const void *manager, const void *root, const char *name)
	{
		const unsigned length = Length(name);
		if (!length || !manager || !root) return;
		if (owner != manager || factory != root) {
			Clear();
			owner = manager;
			factory = root;
		}
		if (count < Slots) std::memcpy(names[count++], name, length + 1U);
	}

	bool Has(const void *manager, const void *root, const char *name) const
	{
		if (!count || manager != owner || root != factory || !Length(name)) return false;
		for (unsigned i = count; i; --i)
			if (!std::strcmp(names[i - 1], name)) return true;
		return false;
	}
};

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita

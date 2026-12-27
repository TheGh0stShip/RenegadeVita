#pragma once

// The files one mission still had to read while it was played: models,
// animations and sounds, by archive member name. The table has a fixed size
// and allocates nothing, because names are added during play. Its text form
// lives in user/cache/<mission>.first-use, holds names and load times only and
// may be deleted at any time: the next game writes it again.

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <strings.h>

class A35FirstUseList {
public:
	static constexpr unsigned Capacity = 2048U, NameBytes = 64U, TextBytes = 48U * 1024U;

	unsigned Count() const { return count; }
	unsigned Omitted() const { return omitted; }
	char Kind(unsigned i) const { return entries[i].kind; }
	uint32_t Microseconds(unsigned i) const { return entries[i].us; }
	const char *Name(unsigned i) const { return text + entries[i].name; }

	void Clear() { count = used = omitted = 0U; }

	// 'm' is any .w3d file, model or animation, 's' a .wav file.
	static bool Valid(char kind, const char *name)
	{
		const size_t length = name != nullptr ? std::strlen(name) : 0U;
		if (length < 5U || length >= NameBytes) return false;
		for (const char *c = name; *c != 0; ++c)
			if (*c < ' ' || *c > '~' || std::strchr("/\\:*?\"<>|", *c) != nullptr) return false;
		const char *const ending = name + length - 4U;
		return (kind == 'm' && !strcasecmp(ending, ".w3d")) || (kind == 's' && !strcasecmp(ending, ".wav"));
	}

	// True when the name is new. A known name keeps its longest time.
	bool Add(char kind, const char *name, uint32_t us)
	{
		if (!Valid(kind, name)) return false;
		for (unsigned i = 0U; i < count; ++i) {
			if (entries[i].kind != kind || strcasecmp(Name(i), name) != 0) continue;
			entries[i].us = std::max(entries[i].us, us);
			return false;
		}
		const unsigned length = static_cast<unsigned>(std::strlen(name)) + 1U;
		if (count == Capacity || used + length > TextBytes) { ++omitted; return false; }
		std::memcpy(text + used, name, length);
		entries[count++] = Entry{ used, us, kind };
		used += length;
		return true;
	}

	// Drops an entry. The later ones move up, their order stays.
	void Remove(unsigned i)
	{
		if (i >= count) return;
		std::copy(entries + i + 1U, entries + count, entries + i);
		--count;
	}

	// The entries of one kind, the longest load first, equal ones in the order
	// in which play asked for them.
	unsigned Order(char kind, uint16_t (&order)[Capacity]) const
	{
		unsigned found = 0U;
		for (unsigned i = 0U; i < count; ++i)
			if (entries[i].kind == kind) order[found++] = static_cast<uint16_t>(i);
		std::sort(order, order + found, [this](uint16_t a, uint16_t b) {
			return entries[a].us != entries[b].us ? entries[a].us > entries[b].us : a < b;
		});
		return found;
	}

	std::string Write(const char *mission) const
	{
		std::string out = std::string("RVFIRST1 ") + mission + "\n";
		char line[NameBytes + 32U];
		for (unsigned i = 0U; i < count; ++i) {
			std::snprintf(line, sizeof(line), "%c %u %s\n", entries[i].kind,
				static_cast<unsigned>(entries[i].us), Name(i));
			out += line;
		}
		std::snprintf(line, sizeof(line), "END %u\n", count);
		return out + line;
	}

	// A file of another mission, a damaged or a truncated one leaves the list
	// empty.
	bool Read(std::FILE *file, const char *mission)
	{
		Clear();
		char line[NameBytes + 32U];
		const std::string head = std::string("RVFIRST1 ") + mission + "\n";
		if (std::fgets(line, sizeof(line), file) == nullptr || strcasecmp(line, head.c_str()) != 0) return false;
		while (std::fgets(line, sizeof(line), file) != nullptr) {
			char *const end = std::strchr(line, '\n');
			if (end == nullptr) break;
			*end = 0;
			char *rest = nullptr;
			if (!std::strncmp(line, "END ", 4U)) {
				const unsigned long lines = std::strtoul(line + 4, &rest, 10);
				if (rest == line + 4 || *rest != 0 || lines != count || std::fgetc(file) != EOF) break;
				return true;
			}
			if (line[0] == 0 || line[1] != ' ' || line[2] < '0' || line[2] > '9') break;
			const unsigned long us = std::strtoul(line + 2, &rest, 10);
			if (*rest != ' ' || us > UINT32_MAX || !Add(line[0], rest + 1, static_cast<uint32_t>(us))) break;
		}
		Clear();
		return false;
	}

private:
	struct Entry { uint32_t name, us; char kind; };
	Entry entries[Capacity];
	char text[TextBytes];
	unsigned count = 0U, used = 0U, omitted = 0U;
};

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita

#include "compiler_profile.h"

#if RENEGADE_COMPILER_PROFILE
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// The compiler puts one pointer per instrumented unit into this section
// (-fprofile-info-section=renegade_profile_info). Nothing runs at start or at
// exit: the console closes a title without its exit handlers.
// The toolchain has the function in libgcov.a, but not its header gcov.h.
struct gcov_info;
extern "C" {
extern const struct gcov_info *const __start_renegade_profile_info[];
extern const struct gcov_info *const __stop_renegade_profile_info[];
void __gcov_info_to_gcda(const struct gcov_info *info,
	void (*filename)(const char *, void *), void (*dump)(const void *, unsigned, void *),
	void *(*allocate)(unsigned, void *), void *argument);
}

namespace {

// File: "RVPROF1\n", then per unit "N" + 32-bit length + object name and "D" +
// 32-bit length + data, in any number of pieces, and "E" + 32-bit unit count
// at the end. A file without the end record was cut off.
struct ProfileFile
{
	FILE *file;
	bool good;
	char buffer[32768];
	unsigned used;

	void Flush()
	{
		if (used && good) good = fwrite(buffer, 1U, used, file) == used;
		used = 0U;
	}
	void Put(const void *data, unsigned size)
	{
		const char *from = static_cast<const char *>(data);
		while (size) {
			if (used == sizeof(buffer)) Flush();
			const unsigned part = size < sizeof(buffer) - used ? size : unsigned(sizeof(buffer) - used);
			memcpy(buffer + used, from, part);
			used += part;
			from += part;
			size -= part;
		}
	}
	void Record(char kind, const void *data, unsigned size)
	{
		const uint32_t length = size;
		Put(&kind, 1U);
		Put(&length, sizeof(length));
		Put(data, size);
	}
};

void On_Name(const char *name, void *file)
{
	static_cast<ProfileFile *>(file)->Record('N', name, unsigned(strlen(name)));
}

void On_Data(const void *data, unsigned size, void *file)
{
	static_cast<ProfileFile *>(file)->Record('D', data, size);
}

void *On_Allocate(unsigned size, void *)
{
	return malloc(size);
}

}

unsigned Renegade_Write_Compiler_Profile(const char *folder, const char *name)
{
	char path[256], part[264];
	if (snprintf(path, sizeof(path), "%s/%s", folder, name) >= int(sizeof(path))) return 0U;
	snprintf(part, sizeof(part), "%s.part", path);
	ProfileFile *out = static_cast<ProfileFile *>(malloc(sizeof(ProfileFile)));
	if (!out) return 0U;
	out->file = fopen(part, "wb");
	out->good = out->file != NULL;
	out->used = 0U;
	uint32_t units = 0U;
	if (out->good) {
		out->Put("RVPROF1\n", 8U);
		const struct gcov_info *const *unit = __start_renegade_profile_info;
		const struct gcov_info *const *const stop = __stop_renegade_profile_info;
		// The two symbols are different objects to the compiler.
		__asm__("" : "+r"(unit));
		for (; unit != stop; ++unit, ++units) __gcov_info_to_gcda(*unit, On_Name, On_Data, On_Allocate, out);
		out->Record('E', &units, sizeof(units));
		out->Flush();
		if (fclose(out->file) != 0) out->good = false;
		remove(path);
		if (out->good) out->good = rename(part, path) == 0;
		if (!out->good) remove(part);
	}
	const bool good = out->good;
	free(out);
	return good ? units : 0U;
}
#endif

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita

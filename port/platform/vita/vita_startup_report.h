#pragma once

#include <stdint.h>

// Snapshot the actual filesystem checks. A later diagnostic must never
// silently replace a failed check with a successful second stat.
namespace VitaStartup {
constexpr unsigned FailureMs = 90000U;

// Ignore buttons already down when this screen appears, including the
// launch press. Only a valid sample can arm or release a button.
struct DisplayTimer {
	bool sampled, cross_down, triangle_down, paused;
	bool Done(unsigned elapsed_ms, unsigned limit_ms, bool valid, bool cross, bool triangle) {
		if (valid) {
			const bool advance = sampled && cross && !cross_down;
			if (sampled && triangle && !triangle_down) paused = true;
			sampled = true;
			cross_down = cross;
			triangle_down = triangle;
			if (advance) return true;
		}
		return !paused && elapsed_ms >= limit_ms;
	}
};

// Keeps the screen of a failure for FailureMs, or for as long as the player wants.
void Wait_For_Photo();

struct Entry {
	const char *path;
	int result;
	int64_t bytes;
	bool regular, directory;
	const char *Type() const {
		if (result < 0) return "unavailable";
		return regular ? "file" : directory ? "directory" : "other";
	}
};

enum Check { Retail, Data, Always, Always2, Database, Nested, Tutorial,
	Style, Audio, Font, Bold, Shader, ExternalShader, Count };

struct Report {
	Entry paths[Count];
	const char *directory_failure;
	int directory_result;

	// Only the original checks decide admission. A missing loose file can
	// resolve through MIX, and only vitaGL knows whether a module can load.
	const char *Failure(int log_result) const {
		if (directory_failure) return "user-directory";
		if (log_result < 0) return "runtime-log";
		if (!paths[Retail].directory) return "retail-root";
		if (!paths[Data].directory) return "retail-data";
		for (unsigned i = Always; i <= Database; ++i)
			if (!paths[i].regular)
				return paths[Nested].directory ? "nested-data" : "mission-file";
		return nullptr;
	}
};

template<class Stat>
void Inspect(Report &report, Stat stat)
{
	const char *const names[] = {
		"ux0:data/renegade/retail",
		"ux0:data/renegade/retail/Data",
		"ux0:data/renegade/retail/Data/always.dat",
		"ux0:data/renegade/retail/Data/Always2.dat",
		"ux0:data/renegade/retail/Data/always.dbs",
		"ux0:data/renegade/retail/Data/Data",
		"ux0:data/renegade/retail/Data/M00_Tutorial.mix",
		"ux0:data/renegade/retail/Data/stylemgr.ini",
		"ux0:data/renegade/retail/Data/WWAudio.ini",
#if defined(__vita__) && !defined(RENEGADE_EXTERNAL_FONTS_ONLY)
		"app0:/fonts/54251___.TTF",
		"app0:/fonts/ARI_____.TTF",
#else
		"ux0:data/renegade/retail/54251___.TTF",
		"ux0:data/renegade/retail/ARI_____.TTF",
#endif
		"ur0:data/libshacccg.suprx",
		"ur0:data/external/libshacccg.suprx"
	};
	static_assert(sizeof(names) / sizeof(names[0]) == Count, "startup path list");
	for (unsigned i = 0; i < Count; ++i) report.paths[i] = stat(names[i]);
}
} // namespace VitaStartup

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita

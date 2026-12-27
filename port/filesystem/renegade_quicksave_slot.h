#pragma once

#include "renegade_find_files.h"
#include <stdio.h>
#include <string.h>
#include <unistd.h>

bool Renegade_Replace_File(const char *source, const char *destination);
bool Renegade_Recover_Interrupted_Replace(const char *destination);

// Persist only the original Options\QuicksaveA preference. CombatGameMode
// owns the missing-slot overrides and flips this bit after a successful save.
namespace RenegadeQuicksave {
struct Store {
	char key[96] = {};
	char path[1024] = {};
	int next = -1;
};
inline Store &State() { static Store state; return state; }

inline bool Matches(const char *key, const char *name)
{
	return State().key[0] && key && name && !strcmp(key, State().key) &&
		!strcmp(name, "QuicksaveA");
}

inline bool Timestamp(const RenegadePathRoots &roots, const char *pattern, FILETIME &stamp)
{
	// Match the recovery performed by the rooted factory on File_Exists.
	// Otherwise a restored slot may appear only after rotation was decided.
	const RenegadeResolvedPath path = Renegade_Resolve_Path(roots, pattern, RENEGADE_PATH_READ);
	if (!path.success || !path.writable_namespace) return false;
	(void)Renegade_Recover_Interrupted_Replace(path.physical);
	WIN32_FIND_DATA info = {};
	HANDLE find = Renegade_Find_First(pattern, &info);
	if (find == INVALID_HANDLE_VALUE) return false;
	Renegade_Find_Close(find);
	stamp = info.ftLastWriteTime;
	return !(info.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) &&
		(stamp.dwHighDateTime || stamp.dwLowDateTime);
}

inline void Configure(const RenegadePathRoots &roots, const char *key)
{
	Store &s = State();
	s = Store{};
	if (!key || !*key || strlen(key) >= sizeof(s.key)) return;
	const RenegadeResolvedPath path = Renegade_Resolve_Path(roots,
		"user/config/quicksave-v1.cfg", RENEGADE_PATH_WRITE);
	if (!path.success || !path.writable_namespace || strlen(path.physical) >= sizeof(s.path)) return;
	strcpy(s.key, key);
	strcpy(s.path, path.physical);
	(void)Renegade_Recover_Interrupted_Replace(s.path);
	if (FILE *file = fopen(s.path, "rb")) {
		char data[9] = {};
		const size_t count = fread(data, 1, sizeof(data), file);
		const bool valid = count == 8 && feof(file) && !ferror(file);
		fclose(file);
		if (valid && !memcmp(data, "RVQS1 A\n", 8)) s.next = 1;
		if (valid && !memcmp(data, "RVQS1 B\n", 8)) s.next = 0;
	}
	// Older builds have no preference. Only infer it from two distinct,
	// valid write times. A tie preserves the original engine default.
	if (s.next < 0) {
		FILETIME a = {}, b = {};
		if (Timestamp(roots, "data/save/quicksaveA.sav", a) &&
			Timestamp(roots, "data/save/quicksaveB.sav", b)) {
			const LONG order = CompareFileTime(&a, &b);
			if (order) s.next = order < 0;
		}
	}
}

inline bool Set(bool next_a)
{
	Store &s = State();
	s.next = next_a;
	if (!s.path[0]) return false;
	char tmp[sizeof(s.path) + 4];
	const int length = snprintf(tmp, sizeof(tmp), "%s.tmp", s.path);
	if (length < 0 || static_cast<size_t>(length) >= sizeof(tmp)) return false;
	FILE *file = fopen(tmp, "wb");
	if (!file) return false;
	bool ok = fputs(next_a ? "RVQS1 A\n" : "RVQS1 B\n", file) >= 0 &&
		fflush(file) == 0 && fsync(fileno(file)) == 0;
	if (fclose(file) != 0) ok = false;
	if (ok) ok = Renegade_Replace_File(tmp, s.path);
	if (!ok) remove(tmp);
	return ok;
}
} // namespace RenegadeQuicksave

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita

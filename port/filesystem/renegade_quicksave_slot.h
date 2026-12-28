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
	char recovery[1024] = {};
	bool pending = false;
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

inline int Read_Preference(const char *path)
{
	if (!path[0]) return -1;
	(void)Renegade_Recover_Interrupted_Replace(path);
	FILE *file = fopen(path, "rb");
	if (!file) return -1;
	char data[9] = {};
	const size_t count = fread(data, 1, sizeof(data), file);
	const bool valid = count == 8 && feof(file) && !ferror(file);
	fclose(file);
	if (valid && !memcmp(data, "RVQS1 A\n", 8)) return 1;
	if (valid && !memcmp(data, "RVQS1 B\n", 8)) return 0;
	return -1;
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
	// A save may have committed while config was unwritable. Its pending
	// preference lives beside the saves and wins even on a timestamp tie.
	const RenegadeResolvedPath recovery = Renegade_Resolve_Path(roots,
		"user/save/quicksave-rotation.pending", RENEGADE_PATH_WRITE);
	if (recovery.success && recovery.writable_namespace && strlen(recovery.physical) < sizeof(s.recovery))
		strcpy(s.recovery, recovery.physical);
	s.next = Read_Preference(s.recovery);
	s.pending = s.next >= 0;
	if (!s.pending) s.next = Read_Preference(s.path);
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

inline bool Write_Preference(const char *path, bool next_a)
{
	if (!path[0]) return false;
	char tmp[sizeof(Store::path) + 4];
	const int length = snprintf(tmp, sizeof(tmp), "%s.tmp", path);
	if (length < 0 || static_cast<size_t>(length) >= sizeof(tmp)) return false;
	FILE *file = fopen(tmp, "wb");
	if (!file) return false;
	bool ok = fputs(next_a ? "RVQS1 A\n" : "RVQS1 B\n", file) >= 0 &&
		fflush(file) == 0 && fsync(fileno(file)) == 0;
	if (fclose(file) != 0) ok = false;
	if (ok) ok = Renegade_Replace_File(tmp, path);
	if (!ok) remove(tmp);
	return ok;
}

inline bool Set(bool next_a)
{
	Store &s = State();
	s.next = next_a;
	// Refresh a pending record first. If cleanup is interrupted, it must
	// still agree with the new config record on the next launch.
	const bool refreshed = s.pending && Write_Preference(s.recovery, next_a);
	if (Write_Preference(s.path, next_a)) {
		if (!s.pending) return true;
		if (remove(s.recovery) == 0) s.pending = false;
		return !s.pending || refreshed;
	}
	if (s.pending) return refreshed;
	s.pending = Write_Preference(s.recovery, next_a);
	return s.pending;
}
} // namespace RenegadeQuicksave

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita

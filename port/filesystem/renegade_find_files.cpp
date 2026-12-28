#include "renegade_find_files.h"

#include <algorithm>
#include <dirent.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <vector>
#if defined(__vita__)
#include "a30_vita_runtime.h"
#include <atomic>
#include <psp2/appmgr.h>
#include <psp2/io/devctl.h>
#include <psp2/io/stat.h>
#include <psp2/rtc.h>
#else
#include <sys/statvfs.h>
#endif

// Query the writer without pulling WWLib into the directory-only boundary.
bool Renegade_File_Factory_Is_Pending_Save_Slot(const char *name);

namespace {

RenegadePathRoots Roots = {};

struct FindContext
{
	DIR *directory;
	char physical_directory[1024];
	char pattern[256];
};

void Set_Last_Write_Time(const FindContext *context, const char *name,
	WIN32_FIND_DATA *result)
{
	if (context == NULL || name == NULL || result == NULL) return;
	char physical_name[1536];
	const int length = snprintf(physical_name, sizeof(physical_name), "%s/%s",
		context->physical_directory, name);
	if (length < 0 || static_cast<size_t>(length) >= sizeof(physical_name)) return;
#if defined(__vita__)
	SceIoStat info = {};
	SceUInt64 ticks = 0;
	if (sceIoGetstat(physical_name, &info) < 0 ||
		sceRtcGetWin32FileTime(&info.st_mtime, &ticks) < 0) return;
	if (SCE_S_ISDIR(info.st_mode)) result->dwFileAttributes |= FILE_ATTRIBUTE_DIRECTORY;
#else
	struct stat info;
	if (stat(physical_name, &info) != 0 || info.st_mtime < 0) return;
	if (S_ISDIR(info.st_mode)) result->dwFileAttributes |= FILE_ATTRIBUTE_DIRECTORY;
	const uint64_t ticks = (static_cast<uint64_t>(info.st_mtime) + 11644473600ULL) * 10000000ULL;
#endif
	result->ftLastWriteTime.dwLowDateTime = static_cast<DWORD>(ticks & 0xffffffffULL);
	result->ftLastWriteTime.dwHighDateTime = static_cast<DWORD>(ticks >> 32U);
}

char Fold_Ascii(char value)
{
	return value >= 'A' && value <= 'Z' ? (char)(value + ('a' - 'A')) : value;
}

// The original menu asks only for DOS-style filename globs.  Keep matching
// local and ASCII case-insensitive so the Vita path never relies on a host
// extension such as FNM_CASEFOLD, which Vita's libc intentionally omits.
bool Match_Pattern(const char *pattern, const char *name)
{
	const char *star = NULL;
	const char *retry = NULL;
	while (*name != 0) {
		if (*pattern == '?' || Fold_Ascii(*pattern) == Fold_Ascii(*name)) {
			++pattern;
			++name;
			continue;
		}
		if (*pattern == '*') {
			star = ++pattern;
			retry = name;
			continue;
		}
		if (star != NULL) {
			pattern = star;
			name = ++retry;
			continue;
		}
		return false;
	}
	while (*pattern == '*') ++pattern;
	return *pattern == 0;
}

bool Normalize_Pattern(const char *logical_pattern, char *directory,
	size_t directory_capacity, char *pattern, size_t pattern_capacity)
{
	if (logical_pattern == NULL || directory == NULL || pattern == NULL) return false;
	char normalized[768];
	const size_t length = strlen(logical_pattern);
	if (length == 0U || length >= sizeof(normalized)) return false;
	for (size_t index = 0U; index <= length; ++index) {
		normalized[index] = logical_pattern[index] == '\\' ? '/' : logical_pattern[index];
	}
	char *slash = strrchr(normalized, '/');
	if (slash == NULL || slash == normalized || slash[1] == 0) return false;
	*slash = 0;
	if (strlen(normalized) >= directory_capacity || strlen(slash + 1) >= pattern_capacity) {
		return false;
	}
	strcpy(directory, normalized);
	strcpy(pattern, slash + 1);
	return true;
}

BOOL Next_Match(FindContext *context, WIN32_FIND_DATA *result)
{
	if (context == NULL || context->directory == NULL || result == NULL) return 0;
	for (dirent *entry = readdir(context->directory); entry != NULL;
		entry = readdir(context->directory)) {
		if (!Match_Pattern(context->pattern, entry->d_name)) continue;
		if (strlen(entry->d_name) >= sizeof(result->cFileName)) continue;
		memset(result, 0, sizeof(*result));
		strcpy(result->cFileName, entry->d_name);
		Set_Last_Write_Time(context, entry->d_name, result);
		return 1;
	}
	return 0;
}

} // namespace

bool Renegade_Get_User_Free_Space(uint64_t &bytes)
{
	bytes = 0;
	if (Roots.user == NULL || Roots.user[0] == '\0') return false;
#if defined(__vita__)
	// Writable game state is restricted to the user's ux0 volume.
	if (strncmp(Roots.user, "ux0:", 4) != 0) return false;
	// The device answers only titles with extended permissions, and this one
	// asks for none. The application manager answers the others.
	SceIoDevInfo info = {};
	uint64_t total = 0, available = 0;
	const int device = sceIoDevctl("ux0:", 0x3001, NULL, 0, &info, sizeof(info));
	const bool from_device = device >= 0 && info.max_size > 0 &&
		info.free_size >= 0 && info.free_size <= info.max_size;
	const int manager = from_device ? 0 : sceAppMgrGetDevInfo("ux0:", &total, &available);
	const bool known = from_device || (manager >= 0 && total != 0 && available <= total);
	if (known) bytes = from_device ? static_cast<uint64_t>(info.free_size) : available;
	static std::atomic<bool> told(false);
	if (!told.exchange(true)) {
		A30_Vita_Log("A4 free space: known=%d source=%s device=%08X manager=%08X free=%llu total=%llu\n",
			known ? 1 : 0, !known ? "none" : from_device ? "device" : "manager",
			static_cast<unsigned>(device), static_cast<unsigned>(manager),
			static_cast<unsigned long long>(bytes),
			static_cast<unsigned long long>(from_device ? static_cast<uint64_t>(info.max_size) : total));
	}
	if (!known) return false;
#else
	struct statvfs info = {};
	if (statvfs(Roots.user, &info) != 0 || info.f_frsize == 0 ||
		static_cast<uint64_t>(info.f_bavail) > UINT64_MAX / info.f_frsize) return false;
	bytes = static_cast<uint64_t>(info.f_bavail) * info.f_frsize;
#endif
	return true;
}

int Renegade_Manual_Save_Slot_Number(const char *name, bool include_companions)
{
	if (!name || strncasecmp(name, "savegame", 8)) return 0;
	const char *digits = name + 8;
	const char *tail = digits;
	int number = 0;
	while (*tail >= '0' && *tail <= '9') {
		const int digit = *tail++ - '0';
		if (number > (INT_MAX - digit) / 10) return 0;
		number = number * 10 + digit;
	}
	// The original formatter pads to at least two digits, never more.
	if (tail - digits < 2 || (tail - digits > 2 && *digits == '0')) return 0;
	if (!strcasecmp(tail, ".sav")) return number;
	if (include_companions && (!strcasecmp(tail, ".sav.previous") ||
		!strcasecmp(tail, ".sav.pending"))) return number;
	return 0;
}

// A failed read does not prove first use. Leave unreadable profiles and
// interrupted replacements alone, including case variants of the filenames.
bool Renegade_Control_List_Missing()
{
	const auto folder = Renegade_Resolve_Path(Roots, "user/config", RENEGADE_PATH_READ);
	struct stat status;
	if (!folder.success || !folder.writable_namespace || !folder.existing_case_matched ||
		lstat(folder.physical, &status) != 0 || !S_ISDIR(status.st_mode)) return false;
	DIR *directory = opendir(folder.physical);
	if (!directory) return false;
	bool missing = false;
	for (;;) {
		errno = 0;
		const dirent *entry = readdir(directory);
		if (!entry) {
			missing = errno == 0;
			break;
		}
		if (!strcasecmp(entry->d_name, "CONFIG.DAT") ||
			!strcasecmp(entry->d_name, "CONFIG.DAT.pending") ||
			!strcasecmp(entry->d_name, "CONFIG.DAT.previous")) break;
	}
	return closedir(directory) == 0 && missing;
}

int Renegade_First_Free_Manual_Save_Slot()
{
	// An unreadable save still occupies its name. Reserve interrupted writes
	// too, even when neither companion is visible in the original *.sav list.
	const auto folder = Renegade_Resolve_Path(Roots, "save", RENEGADE_PATH_READ);
	struct stat status;
	if (!folder.success || !folder.writable_namespace || !folder.existing_case_matched ||
		lstat(folder.physical, &status) != 0 || !S_ISDIR(status.st_mode)) return 0;
	DIR *directory = opendir(folder.physical);
	if (!directory) return 0;
	std::vector<int> occupied;
	for (;;) {
		errno = 0;
		const dirent *entry = readdir(directory);
		if (!entry) {
			const bool complete = errno == 0;
			if (closedir(directory) != 0 || !complete) return 0;
			break;
		}
		const int number = Renegade_Manual_Save_Slot_Number(entry->d_name, true);
		if (number) occupied.push_back(number);
	}
	std::sort(occupied.begin(), occupied.end());
	int slot = 1;
	for (int number : occupied) {
		if (number > slot) break;
		if (number < slot) continue;
		if (slot == INT_MAX) return 0;
		++slot;
	}
	return slot;
}

static bool Backup_Clear(const RenegadeResolvedPath &slot)
{
	// Resolve the companion with the same case folding as the original menus.
	// A failed directory scan cannot establish that a recovery copy is absent.
	if (!slot.success || !slot.writable_namespace ||
		strncasecmp(slot.normalized_logical, "save/", 5) != 0 ||
		strchr(slot.normalized_logical + 5, '/')) return false;
	char logical[sizeof(slot.normalized_logical)];
	const int length = snprintf(logical, sizeof(logical), "%s.previous", slot.normalized_logical);
	if (length <= 0 || static_cast<size_t>(length) >= sizeof(logical)) return false;
	const auto backup = Renegade_Resolve_Path(Roots, logical, RENEGADE_PATH_READ);
	struct stat status;
	return backup.success && backup.writable_namespace && backup.confirmed_missing &&
		lstat(backup.physical, &status) != 0 && errno == ENOENT;
}

bool Renegade_Save_Recovery_Blocked(const char *logical_path)
{
	if (!logical_path) return true;
	const size_t length = strlen(logical_path);
	// The load menu also lists .MIX entries. Leave those to its original check.
	if (length <= 4 || strcasecmp(logical_path + length - 4, ".sav")) return false;
	if (Backup_Clear(Renegade_Resolve_Path(Roots, logical_path, RENEGADE_PATH_READ))) return false;
#if defined(__vita__)
	A30_Vita_Log("A4 save recovery: slot change blocked before confirmation\n");
#endif
	return true;
}

bool Renegade_Delete_User_Save(const char *logical_path)
{
	// The resolver strips trailing separators. Reject directory spellings
	// before the writer checks the last component of the raw filename.
	if (!logical_path || !*logical_path) return false;
	const char last = logical_path[strlen(logical_path) - 1];
	if (last == '/' || last == '\\' ||
		Renegade_File_Factory_Is_Pending_Save_Slot(logical_path)) return false;
	const RenegadeResolvedPath resolved = Renegade_Resolve_Path(Roots,
		logical_path, RENEGADE_PATH_READ);
	if (!resolved.success || !resolved.writable_namespace || !resolved.existing_case_matched ||
		strncasecmp(resolved.normalized_logical, "save/", 5) != 0) return false;
	const char *name = resolved.normalized_logical + 5;
	const size_t length = strlen(name);
	struct stat status;
	if (length <= 4 || strchr(name, '/') || strcasecmp(name + length - 4, ".sav") ||
		lstat(resolved.physical, &status) != 0 || !S_ISREG(status.st_mode) ||
		!Backup_Clear(resolved)) return false;
	if (remove(resolved.physical) != 0) return false;
	// Only an uncommitted write is disposable. Recovery owns .previous.
	char pending[sizeof(resolved.physical) + sizeof(".pending")];
	snprintf(pending, sizeof(pending), "%s.pending", resolved.physical);
	if (lstat(pending, &status) == 0 && S_ISREG(status.st_mode)) remove(pending);
	return true;
}

void Renegade_Set_Find_Roots(const RenegadePathRoots &roots)
{
	Roots = roots;
}

HANDLE Renegade_Find_First(const char *logical_pattern, WIN32_FIND_DATA *result)
{
	char logical_directory[768];
	char pattern[256];
	if (!Normalize_Pattern(logical_pattern, logical_directory, sizeof(logical_directory),
		pattern, sizeof(pattern))) return INVALID_HANDLE_VALUE;
	const RenegadeResolvedPath resolved = Renegade_Resolve_Path(Roots,
		logical_directory, RENEGADE_PATH_READ);
	if (!resolved.success) return INVALID_HANDLE_VALUE;
	FindContext *context = static_cast<FindContext *>(calloc(1U, sizeof(FindContext)));
	if (context == NULL) return INVALID_HANDLE_VALUE;
	context->directory = opendir(resolved.physical);
	if (context->directory == NULL) {
		free(context);
		return INVALID_HANDLE_VALUE;
	}
	strcpy(context->physical_directory, resolved.physical);
	strcpy(context->pattern, pattern);
	if (!Next_Match(context, result)) {
		closedir(context->directory);
		free(context);
		return INVALID_HANDLE_VALUE;
	}
	return context;
}

BOOL Renegade_Find_Next(HANDLE handle, WIN32_FIND_DATA *result)
{
	return Next_Match(static_cast<FindContext *>(handle), result);
}

BOOL Renegade_Find_Close(HANDLE handle)
{
	FindContext *context = static_cast<FindContext *>(handle);
	if (context == NULL || context == INVALID_HANDLE_VALUE) return 0;
	const int status = context->directory == NULL ? 0 : closedir(context->directory);
	free(context);
	return status == 0 ? 1 : 0;
}

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita

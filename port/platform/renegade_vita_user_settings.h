#pragma once

// Versioned user preferences only. No retail paths, device selectors, save
// state or serialized engine objects cross this platform boundary.
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>

#include "../filesystem/renegade_profile_file.h"

namespace RenegadeVitaUserSettings {
// RVOPT1 records end before the shadow values. They stay readable; without the
// Shadows bit the reader applies the default for those two values only.
enum { Audio = 1, Performance = 2, Shadows = 4, CountV1 = 13, Count = 15 };
struct Record { unsigned value[Count] = {}; };
struct Store {
	Record record;
	char path[1024] = {};
	bool pending_write = false;
};
inline Store &State() { static Store state; return state; }

inline bool Valid(const Record &r)
{
	if (r.value[0] > 7) return false;
	for (int i = 1; i <= 4; ++i) if (r.value[i] > 100) return false;
	for (int i = 5; i <= 8; ++i) if (r.value[i] > 1) return false;
	return r.value[9] <= 1000000 && r.value[10] <= 1000000 &&
		r.value[11] <= 2 && r.value[12] <= 2 && r.value[13] <= 3 && r.value[14] <= 1;
}

inline bool Parse(const char *text, Record &result)
{
	if (text == NULL) return false;
	const bool first_version = strncmp(text, "RVOPT1 ", 7) == 0;
	if (!first_version && strncmp(text, "RVOPT2 ", 7) != 0) return false;
	const int count = first_version ? CountV1 : Count;
	const char *cursor = text + 7;
	Record candidate;
	for (int i = 0; i < count; ++i) {
		if (*cursor < '0' || *cursor > '9') return false;
		unsigned value = 0;
		do {
			if (value > 1000000U) return false;
			value = value * 10U + static_cast<unsigned>(*cursor++ - '0');
		} while (*cursor >= '0' && *cursor <= '9');
		candidate.value[i] = value;
		if (i + 1 < count && *cursor++ != ' ') return false;
	}
	if (strcmp(cursor, "\n") != 0 || !Valid(candidate)) return false;
	if (first_version && candidate.value[0] > (Audio | Performance)) return false;
	result = candidate;
	return true;
}

// Called by the lifecycle with its own user/config path, never by UI text.
// Missing preferences preserve the candidate's existing defaults.
inline bool Configure(const char *path)
{
	Store &state = State();
	state = Store{};
	if (path == NULL || strlen(path) + 5 >= sizeof(state.path)) return false;
	RenegadeProfileFile::Reader reader;
	FILE *file;
	if (!reader.Open(path, file)) return false;
	if (!file) { strcpy(state.path, path); return true; }
	char text[256] = {};
	const size_t count = fread(text, 1, sizeof(text) - 1, file);
	const bool read_ok = !ferror(file) && feof(file) && count != 0 &&
		memchr(text, 0, count) == NULL;
	const bool closed = fclose(file) == 0;
	if (!read_ok || !closed || !Parse(text, state.record)) return false;
	reader.Validated();
	strcpy(state.path, path);
	return true;
}

inline bool Save(const Record &record)
{
	Store &state = State();
	if (state.path[0] == 0 || !Valid(record)) return false;
	const char suffix[] = ".tmp";
	char temporary[sizeof(state.path) - 1 + sizeof(suffix)];
	const char *end = static_cast<const char *>(memchr(state.path, 0, sizeof(state.path)));
	if (end == NULL) return false;
	const size_t length = static_cast<size_t>(end - state.path);
	memcpy(temporary, state.path, length);
	memcpy(temporary + length, suffix, sizeof(suffix));
	FILE *file = fopen(temporary, "wb");
	if (file == NULL) return false;
	bool ok = fputs("RVOPT2", file) >= 0;
	for (int i = 0; i < Count; ++i) ok = fprintf(file, " %u", record.value[i]) > 0 && ok;
	ok = fputc('\n', file) != EOF && ok;
	ok = fflush(file) == 0 && ok;
	ok = fsync(fileno(file)) == 0 && ok;
	ok = fclose(file) == 0 && ok;
	if (ok) ok = Renegade_Replace_File(temporary, state.path);
	if (!ok) { remove(temporary); return false; }
	state.record = record;
	state.pending_write = false;
	return true;
}

// WWUI applies tabs synchronously on the frontend thread. A write failure
// on Audio would stop the tab loop before it reached Performance. Collect
// both panels here and publish their combined record only after the loop.
class TabEdit {
	static Record *&Draft() { static Record *draft = NULL; return draft; }
	Record next;
	Record *previous;
public:
	TabEdit() : next(Current()), previous(Draft()) { Draft() = &next; }
	~TabEdit() { Draft() = previous; }
	TabEdit(const TabEdit &) = delete;
	TabEdit &operator=(const TabEdit &) = delete;

	static const Record &Current() { return Draft() ? *Draft() : State().record; }
	static bool Submit(const Record &record)
	{
		if (!Draft()) return Save(record);
		if (!Valid(record)) return false;
		*Draft() = record;
		return true;
	}

	bool Commit()
	{
		Draft() = previous;
		if (previous) return Submit(next);
		Store &state = State();
		if (state.path[0] && !state.pending_write &&
				memcmp(next.value, state.record.value, sizeof(next.value)) == 0) return true;
		if (Save(next)) return true;
		// The frame loop reads this record on every update. Keep both validated
		// tabs live and retry the exact values on the next close, even when
		// neither slider changed. Save still refuses an unusable profile path.
		state.record = next;
		state.pending_write = true;
		return false;
	}
};

inline bool &Save_Error_Pending()
{
	static bool pending = false;
	return pending;
}
} // namespace RenegadeVitaUserSettings

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita

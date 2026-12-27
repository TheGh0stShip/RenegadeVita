#pragma once

// Versioned user preferences only. No retail paths, device selectors, save
// state or serialized engine objects cross this platform boundary.
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>

// Use the rooted factory's replacement and recovery path for occupied
// files. Vita newlib's rename can remove the old settings before a failure.
bool Renegade_Replace_File(const char *source, const char *destination);
bool Renegade_Recover_Interrupted_Replace(const char *destination);

namespace RenegadeVitaUserSettings {
// RVOPT1 records end before the shadow values. They stay readable; without the
// Shadows bit the reader applies the default for those two values only.
enum { Audio = 1, Performance = 2, Shadows = 4, CountV1 = 13, Count = 15 };
struct Record { unsigned value[Count] = {}; };
struct Store { Record record; char path[1024] = {}; };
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
	strcpy(state.path, path);
	(void)Renegade_Recover_Interrupted_Replace(path);
	FILE *file = fopen(path, "rb");
	if (file == NULL) return errno == ENOENT;
	char text[256] = {};
	const size_t count = fread(text, 1, sizeof(text) - 1, file);
	const bool read_ok = !ferror(file) && feof(file) && count != 0 &&
		memchr(text, 0, count) == NULL;
	const bool closed = fclose(file) == 0;
	return read_ok && closed && Parse(text, state.record);
}

inline bool Save(const Record &record)
{
	Store &state = State();
	if (state.path[0] == 0 || !Valid(record)) return false;
	char temporary[sizeof(state.path) + 4];
	snprintf(temporary, sizeof(temporary), "%s.tmp", state.path);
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
	return true;
}
} // namespace RenegadeVitaUserSettings

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita

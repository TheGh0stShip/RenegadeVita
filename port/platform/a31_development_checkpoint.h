#ifndef RENEGADE_A31_DEVELOPMENT_CHECKPOINT_H
#define RENEGADE_A31_DEVELOPMENT_CHECKPOINT_H

#include <stddef.h>
#include <string.h>

// Development launch metadata only. Original SaveGameManager owns save data.
namespace A31DevelopmentCheckpoint {
inline bool Alphanumeric(char value)
{
	return (value >= 'a' && value <= 'z') ||
		(value >= 'A' && value <= 'Z') || (value >= '0' && value <= '9');
}

// "<prefix><slot>.sav\n" where prefix is six bytes such as "RVCP1 ".
inline bool Parse_Save_Slot_Request(const char *prefix, const char *data,
	size_t bytes, char *source, size_t capacity)
{
	if (source == NULL || capacity == 0U) return false;
	source[0] = '\0';
	if (prefix == NULL || data == NULL || bytes < 12U || bytes > 76U ||
		memcmp(data, prefix, 6U) != 0 || data[bytes - 1U] != '\n') return false;
	size_t end = bytes - 1U;
	if (data[end - 1U] == '\r') --end;
	const size_t length = end - 6U;
	if (length < 5U || length > 68U || !Alphanumeric(data[6])) return false;
	const size_t extension = end - 4U;
	if (data[extension] != '.' ||
		(data[extension + 1U] != 's' && data[extension + 1U] != 'S') ||
		(data[extension + 2U] != 'a' && data[extension + 2U] != 'A') ||
		(data[extension + 3U] != 'v' && data[extension + 3U] != 'V')) return false;
	for (size_t index = 6U; index < extension; ++index) {
		if (!Alphanumeric(data[index]) && data[index] != '_' && data[index] != '-') return false;
	}
	if (capacity < 5U + length + 1U) return false;
	memcpy(source, "save/", 5U);
	memcpy(source + 5U, data + 6U, length);
	source[5U + length] = '\0';
	return true;
}

// One-shot request (dev-checkpoint-launch-v1.txt), consumed at startup.
inline bool Parse(const char *data, size_t bytes, char *source, size_t capacity)
{
	return Parse_Save_Slot_Request("RVCP1 ", data, bytes, source, capacity);
}

// Sticky tutorial request (tutorial-checkpoint-v1.flag), retained on disk.
inline bool Parse_Tutorial_Sticky(const char *data, size_t bytes, char *source,
	size_t capacity)
{
	return Parse_Save_Slot_Request("RVTC1 ", data, bytes, source, capacity);
}

inline bool Parse_Mission(const char *data, size_t bytes, char *source,
	size_t capacity)
{
	if (source == NULL || capacity == 0U) return false;
	source[0] = '\0';
	static const char tutorial_request[] = "RVMS1 M00_Tutorial.mix\n";
	if (data != NULL && bytes == sizeof(tutorial_request) - 1U &&
		memcmp(data, tutorial_request, bytes) == 0) {
		static const char tutorial_source[] = "M00_Tutorial.mix";
		if (capacity < sizeof(tutorial_source)) return false;
		memcpy(source, tutorial_source, sizeof(tutorial_source));
		return true;
	}
	if (data == NULL || (bytes != 14U && bytes != 15U) ||
		memcmp(data, "RVMS1 ", 6U) != 0 || data[bytes - 1U] != '\n' ||
		(bytes == 15U && data[13U] != '\r')) return false;
	const char *map = data + 6U;
	if (map[0] != 'M' || map[1] < '0' || map[1] > '9' ||
		map[2] < '0' || map[2] > '9' ||
		memcmp(map + 3U, ".mix", 4U) != 0 || capacity < 8U) return false;
	memcpy(source, map, 7U);
	source[7U] = '\0';
	return true;
}

// "RVPL1 Mxx.mix\n" plays assisted, "RVPL1 Mxx.mix unassisted\n" without help.
// Only a fresh unassisted campaign start accepts the original easy setting.
enum { PILOT_REQUEST_CAPACITY = 40 };
inline bool Parse_Campaign_Pilot(const char *data, size_t bytes, char *source,
	size_t capacity, bool &assisted, bool *easy = NULL)
{
	if (easy) *easy = false;
	if (source == NULL || capacity == 0U) return false;
	source[0] = '\0';
	if (data == NULL || bytes < 14U || bytes >= PILOT_REQUEST_CAPACITY ||
		memcmp(data, "RVPL1 ", 6U) != 0 || data[bytes - 1U] != '\n') return false;
	size_t end = bytes - 1U;
	if (data[end - 1U] == '\r') --end;
	static const char unassisted[] = " unassisted";
	const size_t option = sizeof(unassisted) - 1U;
	const bool easier = end >= 18U && !memcmp(data + end - 5U, " easy", 5U);
	if (easier) {
		if (!easy || end != 13U + option + 5U) return false;
		end -= 5U;
	}
	assisted = end < 13U + option ||
		memcmp(data + end - option, unassisted, option) != 0;
	if (!assisted) end -= option;
	if ((easier && assisted) || data[end - 1U] == '\r') return false;
	char mission[PILOT_REQUEST_CAPACITY] = "RVMS1 ";
	memcpy(mission + 6U, data + 6U, end - 6U);
	mission[end] = '\n';
	if (!Parse_Mission(mission, end + 1U, source, capacity)) return false;
	if (easier) {
		const int number = 10 * (source[1] - '0') + source[2] - '0';
		if (number != 13 && (number < 1 || number > 11)) {
			source[0] = '\0';
			return false;
		}
		*easy = true;
	}
	return true;
}

inline bool Parse_M13_Completion(const char *data, size_t bytes)
{
	static const char request[] = "RVMC1 M13.mix\n";
	return data != NULL && bytes == sizeof(request) - 1U &&
		memcmp(data, request, sizeof(request) - 1U) == 0;
}

inline bool Parse_M13_Death(const char *data, size_t bytes)
{
	static const char request[] = "RVMD1 M13.mix\n";
	return data != NULL && bytes == sizeof(request) - 1U &&
		memcmp(data, request, sizeof(request) - 1U) == 0;
}

inline bool Parse_M13_A03_Field(const char *data, size_t bytes)
{
	static const char request[] = "RVMF1 M13.mix\n";
	return data != NULL && bytes == sizeof(request) - 1U &&
		memcmp(data, request, sizeof(request) - 1U) == 0;
}
} // namespace A31DevelopmentCheckpoint

#endif

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita

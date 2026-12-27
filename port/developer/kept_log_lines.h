#pragma once

// The lines of a development run that must not end with the runtime log's size
// limit: who used the controller, what the campaign pilot reached and with what
// help, which pictures the run recorder took, and the frame times of each window.
// A long run reaches the limit inside the second mission. No files or globals, so the host tests run it.
#include <initializer_list>
#include <string.h>

namespace RenegadeKeptLogLines {

// For the note in the log. Tools that watch a run look for these words.
static const char kNames[] = "physical input, campaign pilot, run recorder, frames";

inline const char *Find(const char *data, const char *end, const char *text)
{
	const size_t length = strlen(text);
	for (; static_cast<size_t>(end - data) >= length; ++data) {
		if (memcmp(data, text, length) == 0) return data + length;
	}
	return NULL;
}

// data is one line and not terminated by a zero.
inline bool Keep(const char *data, unsigned length)
{
	const char *const end = data + length;
	if (Find(data, end, "A4 physical input: ") != NULL || Find(data, end, "Run recorder: ") != NULL ||
		Find(data, end, "A4 frames: ") != NULL) return true;
	const char *at = Find(data, end, "A4 campaign pilot: ");
	if (at == NULL) return false;
	// "t=12.50 pos=1.0,2.0,3.0 goal_done 3 ...": the pilot at work. Its status,
	// path and fight lines come all the time and are not worth the room.
	const bool at_work = end - at > 2 && memcmp(at, "t=", 2U) == 0;
	if (!at_work) return true;
	at = Find(at, end, " pos=");
	at = at != NULL ? Find(at, end, " ") : NULL;
	if (at == NULL) return false;
	for (const char *event : {"goal_begin ", "goal_done ", "assist "}) {
		const size_t size = strlen(event);
		if (static_cast<size_t>(end - at) >= size && memcmp(at, event, size) == 0) return true;
	}
	return false;
}

} // namespace RenegadeKeptLogLines

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita

#ifndef RENEGADE_SLEEPING_BLOCKER_H
#define RENEGADE_SLEEPING_BLOCKER_H

// DELIBERATE DIFFERENCE FROM THE ORIGINAL. This does not repair a fault of the
// port: by its source the original game stops in the same way.
//
// A soldier under orders waits while a soldier with a lower number and an
// unfinished order of his own stands beside him: the other one goes first.
// Soldiers the player has not seen for 30 seconds sleep and never go. Somebody
// who does not sleep himself, like the people the player escorts, then waits
// until the player comes back, which a one-way lift can rule out: the mission
// cannot be finished any more.
//
// Here somebody who is not an enemy of the player goes past them after ten
// seconds in one place with only sleepers in the way, and past others he meets
// until nobody has been in his way for ten seconds. Enemies, and everybody who
// is held by a soldier awake, wait as in the original.
//
// ux0:data/renegade/user/config/sleeping-blocker-v1.flag with exactly
// "RVSB1 0\n" brings back the original rule for all; "RVSB1 1\n", another
// content or no file is the rule above. It is read once, the first time
// somebody who is no enemy is held by sleepers alone.

#include <stdio.h>
#include <string.h>

// 0 or 1 for an exact record, else -1.
inline int Renegade_Sleeping_Blocker_Parse(const char *value, size_t size)
{
	if (size != 8U || memcmp(value, "RVSB1 ", 6U) != 0 || value[7] != '\n') return -1;
	return value[6] == '0' ? 0 : value[6] == '1' ? 1 : -1;
}

inline bool Renegade_Sleeping_Blocker_Read(const char *path, const char **source)
{
	*source = "default";
	FILE *file = fopen(path, "rb");
	if (file == NULL) return true;
	char value[9] = {};
	const int word = Renegade_Sleeping_Blocker_Parse(value, fread(value, 1U, sizeof(value), file));
	fclose(file);
	*source = word < 0 ? "malformed" : "file";
	return word != 0;
}

#if defined(__vita__)
int A30_Vita_Log(const char *format, ...) __attribute__((format(printf, 1, 2)));
#endif

inline bool Renegade_Sleeping_Blocker_Enabled()
{
#if defined(__vita__)
	static int enabled = -1;
	if (enabled < 0) {
		const char *source;
		enabled = Renegade_Sleeping_Blocker_Read(
			"ux0:data/renegade/user/config/sleeping-blocker-v1.flag", &source) ? 1 : 0;
		A30_Vita_Log("A4 sleeping blocker v1: enabled=%d source=%s\n", enabled, source);
	}
	return enabled != 0;
#else
	return true;
#endif
}

class RenegadeSleepingBlocker {
public:
	static constexpr float PatienceSeconds = 10.0f;

	// Call once for each step he wants to take. True: he has to wait. As in the
	// original for an enemy and for anybody held by a soldier awake.
	bool Must_Wait(bool blocked, bool as_original, float x, float y, float z, float seconds)
	{
		if (!blocked) {
			// His way can lead a step back out of the other one's reach first.
			// Coming in again he does not start to wait anew.
			waited_ = 0.0f;
			free_ += seconds;
			if (free_ >= PatienceSeconds) passing_ = false;
			return false;
		}
		free_ = 0.0f;
		const float dx = x - x_, dy = y - y_, dz = z - z_;
		if (dx * dx + dy * dy + dz * dz > StepLength * StepLength) {
			x_ = x;
			y_ = y;
			z_ = z;
			waited_ = 0.0f;
		}
		waited_ += seconds;
		if (as_original) {
			passing_ = false;
			return true;
		}
		if (!passing_ && waited_ < PatienceSeconds) return true;
		passing_ = true;
		return false;
	}

	bool Is_Passing() const { return passing_; }

private:
	static constexpr float StepLength = 0.25f;

	float x_ = 0.0f;
	float y_ = 0.0f;
	float z_ = 0.0f;
	float waited_ = 0.0f;
	float free_ = 0.0f;
	bool passing_ = false;
};

#endif

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita

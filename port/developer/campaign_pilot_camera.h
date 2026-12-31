#pragma once

// Normalized right-stick response in the development campaign pilot only.
// The game still owns sensitivity, inversion, targeting and camera motion.
namespace CampaignPilotCamera {
// Measured in game seconds. Switching targets cannot renew a sidestep.
// Leave the left stick to the waypoint solver between short movements.
struct Sidestep {
	float next = 0.0f;
	float until = 0.0f;

	bool Active(float now)
	{
		if (now >= next) {
			until = now + 0.65f;
			next = now + 3.0f;
		}
		return now < until;
	}
};

// Raise the view on a climb using real steps. Looking down on the way
// back would hide the road beyond the bend. A goal may be on another floor.
inline float Road_Slope(float previous, float distance, float rise, float seconds)
{
	if (!(seconds > 0 && seconds < 0.25f && distance > 0.01f) ||
		rise > distance || rise < -distance) return 0;
	const float slope = rise / distance;
	const float limited = slope < 0.10f ? 0.0f : slope > 0.45f ? 0.45f : slope;
	return previous + (limited - previous) * seconds / (0.20f + seconds);
}

inline float Axis(float request, float previous, float seconds, bool tracking)
{
	// A full deflection from neutral takes about 80 ms, independent of the
	// rendering rate. Release immediately on alignment or a change of side.
	if (request == 0.0f || !(seconds > 0.0f)) return 0.0f;
	const float sign = request < 0.0f ? -1.0f : 1.0f;
	const float prior = previous * sign > 0.0f ? previous * sign : 0.0f;
	const float limit = prior + 12.5f * seconds;
	const float wanted = request * sign * (tracking ? 1.08f : 1.0f);
	const float response = wanted < limit ? wanted : limit;
	return sign * (response < 1.0f ? response : 1.0f);
}
}

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita

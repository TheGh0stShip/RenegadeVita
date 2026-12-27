#pragma once

#include <stdint.h>

// The FFmpeg provider uses int-sized enums; original engine objects use the
// Vita short-enum ABI. Only opaque pointers and explicit-width scalars cross
// this interface. In particular, do not include subtitlemanager.h here.
class FontCharsClass;
struct RenegadeMovieSubtitles;

extern "C" {
RenegadeMovieSubtitles *Renegade_Movie_Subtitles_Create(
	const char *movie_name, const char *subtitle_name, FontCharsClass *font);
void Renegade_Movie_Subtitles_Process(RenegadeMovieSubtitles *subtitles,
	uint32_t ticks);
void Renegade_Movie_Subtitles_Render(RenegadeMovieSubtitles *subtitles);
void Renegade_Movie_Subtitles_Destroy(RenegadeMovieSubtitles *subtitles);
}

// The released subtitle owner consumes 60-Hz ticks. Derive these from the
// displayed video's normalized PTS, never the decoder's read-ahead count.
// Scale directly from the stream time base. Rounding 2/15 s to 133333 us
// before flooring to ticks would produce 7 instead of 8.
inline uint32_t Renegade_Movie_Subtitle_Ticks(uint64_t elapsed,
	uint32_t numerator, uint32_t denominator)
{
	if (!numerator || !denominator) return 0;
	// A product wider than 64 bits already exceeds the tick range even
	// with the largest 32-bit denominator.
	if (elapsed > UINT64_MAX / numerator) return UINT32_MAX;
	const uint64_t scaled = elapsed * numerator;
	const uint64_t seconds = scaled / denominator;
	if (seconds > UINT32_MAX / UINT64_C(60)) return UINT32_MAX;
	const uint64_t ticks = seconds * UINT64_C(60) +
		(scaled % denominator) * UINT64_C(60) / denominator;
	return ticks > UINT32_MAX ? UINT32_MAX : static_cast<uint32_t>(ticks);
}

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita

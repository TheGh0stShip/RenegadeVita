#pragma once

// Sounds that play before anybody has read them. WWAudio used to open and read
// a sound's file on the game thread when the sound was created, and the frame
// waited for the storage. Now the sound is created from what its header says,
// one thread reads and decodes the file, and the voice starts when the data is
// there. Positions, volumes, loops and the sound's end stay the engine's: they
// follow the clock and the header, not the data.
//
// Every call belongs to the thread that uses WWAudio.

#include <cstddef>
#include <cstdint>

struct RenegadeSoundLoad;

struct RenegadeSoundFormat {
	unsigned rate, channels, bits, type;
	unsigned samples; // by the header
};

// Where the provider finds a stream: a member of an archive that never changes,
// or its bytes, allocated with new[] and owned by the provider from then on.
struct RenegadeSoundPlace {
	char archive[1024];
	uint32_t start;
	size_t bytes;
	unsigned char *image;
};
typedef int (*RenegadeSoundPlaceCallback)(const char *name, RenegadeSoundPlace *place);

enum RenegadeSoundArrivalsMode {
	RENEGADE_SOUNDS_READ_AT_ONCE = 0, // as before
	RENEGADE_SOUNDS_LOADING = 1,      // files are read at once, decoding is not
	RENEGADE_SOUNDS_ARRIVE = 2        // play: neither is waited for
};
void Renegade_Sound_Arrivals_Set_Mode(RenegadeSoundArrivalsMode mode);
void Renegade_Sound_Arrivals_Set_Places(RenegadeSoundPlaceCallback callback);

// The index of sound headers. The file is read, and written again after an
// archive was added, by the reading thread. An archive that is in the index
// already costs one look at its size.
void Renegade_Sound_Index_Open(const char *file);
void Renegade_Sound_Index_Add_Archive(const char *path);

// What the header of an archive member says; false if it is not known.
bool Renegade_Sound_Describe(const char *name, const char *archive, uint32_t start, size_t bytes,
	RenegadeSoundFormat *format);

// A sound that WWAudio keeps in memory. Null: the caller reads it itself.
// Otherwise the image has its place and gets its bytes later.
RenegadeSoundLoad *Renegade_Sound_Load_Begin(const char *name, const char *archive, uint32_t start, size_t bytes,
	RenegadeSoundFormat *format);
// The same for a file that has been read. On success the image, allocated with
// new[], belongs to the load.
RenegadeSoundLoad *Renegade_Sound_Load_Adopt(const char *name, unsigned char *image, size_t bytes);
unsigned char *Renegade_Sound_Load_Image(RenegadeSoundLoad *load);
void Renegade_Sound_Load_Release(RenegadeSoundLoad *load);

struct RenegadeSoundArrivalStats {
	uint32_t described;   // sounds created without a read
	uint32_t unknown;     // no entry in the index: read at once
	uint32_t waited;      // voices that began before their data was there
	uint32_t arrived;     // reads and decodes finished on the thread
	uint32_t failed;
	uint32_t replayed;    // streams whose decoded data was still there
	uint32_t waiting;     // now
	uint32_t late_peak_us, late_total_us; // from the request to the data
	uint32_t late_over_50ms;
	uint64_t bytes_read;
	uint32_t index_entries, index_archives, index_bytes;
	uint32_t index_scanning;
	// Identity of the same request as late_peak_us. Reuse the existing
	// index key so the mixer never copies a path or formats a string.
	uint64_t late_peak_key;
	uint32_t late_peak_bytes;
	bool late_peak_archive;
};
void Renegade_Sound_Arrivals_Get_Stats(RenegadeSoundArrivalStats *stats);

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita

#pragma once

// The video of the run recorder (run_recorder.h). Only run_recorder.cpp uses
// it, in development checkpoint builds.
//
// The graphics chip copies the presented frame at half its size into a slot.
// A thread on another core has the JPEG hardware encode it and appends it to
// video-001.mjpeg and the files after it. The game thread starts the copy and
// nothing else: it never waits, and a frame that finds no free slot is dropped.
#include <stddef.h>
#include <stdint.h>

namespace RunRecorderVideo {

enum { SLOTS = 8 };		// cover card-write stalls without waiting on the game thread

struct Limits {
	uint64_t bytes, free_space, file_bytes;	// of the video, left on the card, of one file
};

// The file is opened and the hardware prepared with the first frame, because
// the renderer has to run by then.
void Start(const char *folder, unsigned rate, const Limits &limits, bool audio = false);
// Optional first-session capture of successful stereo hardware submissions.
bool Exclude_Music();
void Audio_Submitted(const int16_t *samples, size_t frames);
// Game thread, once after each presented frame.
void Frame(const char *mission, unsigned frame, uint64_t now_us);
// Game thread, end of a session: everything taken so far goes to the file.
void Settle();

// The hardware (run_recorder_vita.cpp). The host test brings its own.
struct Hardware_Info {
	unsigned width, height;
	const char *memory;
};
// Game thread. A second attempt uses other memory; false: no attempt is left.
bool Hardware_Open(unsigned attempt, Hardware_Info &info);
// Game thread. Starts copying the frame on screen into a slot.
bool Hardware_Copy(unsigned slot);
// Encoder thread. False: the copy did not arrive in time.
bool Hardware_Wait(unsigned slot, unsigned timeout_ms);
// Encoder thread. The size of the JPEG picture, negative: an error code. The
// picture is valid until the next call.
int Hardware_Encode(unsigned slot, const uint8_t *&picture);

} // namespace RunRecorderVideo

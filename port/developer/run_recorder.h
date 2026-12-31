#pragma once

// Development diagnostic: leaves pictures of a run on the card, so that a run
// nobody watched can be looked at afterwards. It is off unless the one-shot
// request user/config/run-recorder-v1.txt exists when the title starts, and it
// is empty unless RENEGADE_VITA_DEVELOPMENT_CHECKPOINT is set.
//
// "RVEV1 stills=15\n" takes a picture at every event and at least every 15
// seconds in between. The files go to user/captures/run-<date>-<time>. Reading
// the picture back costs the game thread time, which every log line states; a
// run with the recorder on is no frame time measurement. "RVEV1 stills=15
// video=10\n" also writes a video of 10 pictures a second (run_recorder_video.h).
//
// Everything here belongs to the game thread, outside of a frame being drawn.
#if RENEGADE_VITA_DEVELOPMENT_CHECKPOINT && !RENEGADE_VITA_M00_DEMO
// Reads and removes the request. Only the first call of a process looks.
void Run_Recorder_Latch();
bool Run_Recorder_Active();
// A line of the campaign pilot. Goals, help and a stuck player ask for a
// picture; other lines are ignored.
void Run_Recorder_Note(const char *pilot_line);
// Asks for a picture of the next presented frame, or of one wait_ms later.
void Run_Recorder_Event(const char *reason, unsigned wait_ms = 0U);
// Once after each presented frame.
void Run_Recorder_Frame(const char *mission, unsigned frame);
// Takes the frame on screen at once, before the caller tears the world down.
void Run_Recorder_Event_Now(const char *reason, const char *mission, unsigned frame);
// End of a session: waits for the last file and logs the totals.
void Run_Recorder_Settle();
#else
inline void Run_Recorder_Latch() {}
inline bool Run_Recorder_Active() { return false; }
inline void Run_Recorder_Note(const char *) {}
inline void Run_Recorder_Event(const char *, unsigned = 0U) {}
inline void Run_Recorder_Frame(const char *, unsigned) {}
inline void Run_Recorder_Event_Now(const char *, const char *, unsigned) {}
inline void Run_Recorder_Settle() {}
#endif

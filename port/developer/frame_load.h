#pragma once

// Development diagnostic: how long the GPU works on each frame, how long the
// game thread waits for the display, and which of the two misses a vblank.
// Empty unless RENEGADE_VITA_DEVELOPMENT_CHECKPOINT is set.
//
// The GPU reports the end of every vertex and fragment job through sceGxm
// notifications; one thread on user core 2 sleeps until each of them and reads
// the clock. The game thread adds one table entry per scene and two clock
// reads per frame. CMakeLists.txt routes sceGxmEndScene,
// sceGxmDisplayQueueAddEntry, sceDisplaySetFrameBuf,
// sceDisplayWaitVblankStartMulti and sceKernelCreateThread through this module
// in development builds only (linker option --wrap).
//
// Every 120 presents one line "A4 frame-load v1: ..." and one line
// "A4 thread-load v1: ..." with the time each thread ran. The frame profile
// line ends with gpu_busy_us, gpu_max_us and gpu_frames.
//
// user/config/frame-load-v1.flag "RVFL1 0\n" turns the GPU timing off, to
// measure its own cost. Default: on.
// user/config/display-queue-order-v1.flag "RVDQ1 1\n" gives the display queue
// the previous buffer as the old one and the new buffer as the new one, as the
// sceGxm header describes it; the pinned vitaGL passes them the other way
// round. Default: off, the order of vitaGL.
#include <stddef.h>
#include <stdint.h>

#if RENEGADE_VITA_DEVELOPMENT_CHECKPOINT && !RENEGADE_VITA_M00_DEMO
// Once, after vglInit and before the first swap, on the game thread.
void Frame_Load_Start();
// Right after each vglSwapBuffers, on the game thread.
void Frame_Load_Presented(uint32_t frame, uint32_t vcount);
// " gpu_busy_us=... gpu_max_us=... gpu_frames=..." since the last call, or "".
void Frame_Load_Profile_Fields(char *text, size_t capacity);
// Call once on the worker after placement. The tag must have static lifetime.
void Frame_Load_Worker_Ready(const char *role);
// Lines about threads that started since the last call: name, core mask,
// priority and FPSCR at the start.
void Frame_Load_Log_New_Threads();
// Only for recording single-player loading screens over USB. A successful
// start must be paired with a stop before releasing the loading screen.
bool USB_Loading_Display_Start();
void USB_Loading_Display_Stop();
#else
inline void Frame_Load_Start() {}
inline void Frame_Load_Presented(uint32_t, uint32_t) {}
inline void Frame_Load_Profile_Fields(char *text, size_t capacity) { if (capacity != 0U) text[0] = 0; }
inline void Frame_Load_Log_New_Threads() {}
inline bool USB_Loading_Display_Start() { return false; }
inline void USB_Loading_Display_Stop() {}
#endif

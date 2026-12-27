#ifndef RENEGADE_AUDIO_OUTPUT_BUFFERS_H
#define RENEGADE_AUDIO_OUTPUT_BUFFERS_H

#include <array>
#include <cstddef>
#include <cstdint>

constexpr int kRenegadeAudioYieldMinimumFrames = 768;

// Only the development mixer supplies the extended budget. Record whether
// the original cutoff was actually crossed before a successful attempt.
struct RenegadeLowQueueTrial {
    bool extended = false;
    uint32_t elapsed_us = 0;
};

// No sleeping with a low queue. Bound both elapsed time and attempts in
// case the clock stalls. The default path retains the original 16 us.
template<class Clock, class TryLock>
bool RenegadeRetryLowQueue(Clock now, TryLock try_lock, RenegadeLowQueueTrial *trial = nullptr)
{
    const uint32_t start = now();
    uint32_t elapsed = 0;
    for (unsigned attempt = 0; attempt < (trial ? 128U : 32U); ++attempt) {
        if (try_lock()) {
            if (trial) {
                trial->extended = elapsed >= 16U || attempt >= 32U;
                trial->elapsed_us = now() - start;
            }
            return true;
        }
        elapsed = now() - start;
        if (elapsed >= (trial ? 96U : 16U)) break;
    }
    return false;
}

// Called only after the first nonblocking mixer lock attempt failed.
// At 48 kHz, require 16 ms of queued audio before each short yield.
// A failed query retains the silence fallback. A low queue cannot afford
// a yield, but the owner may have released the mutex during the query.
template<class Remaining, class Delay, class TryLock, class Clock>
bool RenegadeRetryAudioLock(Remaining remaining, Delay delay, TryLock try_lock, Clock now,
    RenegadeLowQueueTrial *trial = nullptr)
{
    if (trial) *trial = {};
    for (unsigned attempt = 0; attempt < 3; ++attempt) {
        const int queued = remaining();
        if (queued < 0) return false;
        if (queued < kRenegadeAudioYieldMinimumFrames)
            return RenegadeRetryLowQueue(now, try_lock, trial);
        if (delay(300) < 0) return false;
        if (try_lock()) return true;
    }
    return false;
}

// Native output can retain the newly submitted pointer while the previous
// buffer finishes. Keep each submitted block intact until the next submit.
// The owner must drain its port before destroying this storage.
template <std::size_t Samples> struct RenegadeAudioOutputBuffers {
    static_assert((Samples * sizeof(int16_t)) % 64 == 0, "Vita audio block alignment");
    alignas(64) std::array<int16_t, Samples> blocks[2] = {};
    unsigned next = 0;
    std::array<int16_t, Samples> &Next() {
        auto &block = blocks[next];
        next ^= 1U;
        return block;
    }
};

#endif

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita

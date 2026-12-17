#ifndef RENEGADE_AUDIO_OUTPUT_BUFFERS_H
#define RENEGADE_AUDIO_OUTPUT_BUFFERS_H

#include <array>
#include <cstddef>
#include <cstdint>

constexpr int kRenegadeAudioYieldMinimumFrames = 768;

// Called only after the first nonblocking mixer lock attempt failed.
// At 48 kHz, require 16 ms of queued audio before each short yield.
// A failed query retains the silence fallback. A low queue cannot afford
// a yield, but the owner may have released the mutex during the query.
template<class Remaining, class Delay, class TryLock>
bool RenegadeRetryAudioLock(Remaining remaining, Delay delay, TryLock try_lock)
{
    for (unsigned attempt = 0; attempt < 3; ++attempt) {
        const int queued = remaining();
        if (queued < 0) return false;
        if (queued < kRenegadeAudioYieldMinimumFrames) return try_lock();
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

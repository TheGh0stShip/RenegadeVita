#include "renegade_audio_output_buffers.h"
#include <algorithm>
#include <atomic>
#include <cassert>
#include <cstdio>
#include <vector>
#include <pthread.h>
constexpr int kAudioFramesPerBuffer=1024, kAudioChannels=2;
constexpr size_t kAudioStartupSamples=12288;
pthread_mutex_t g_audio_mutex=PTHREAD_MUTEX_INITIALIZER;
std::vector<int16_t> g_audio_ring;
size_t g_audio_read=0, g_audio_write=0, g_audio_count=0;
bool g_audio_enabled=true, g_audio_drop_logged=false, g_audio_thread_running=true;
bool g_audio_thread_entry_logged=false, g_audio_first_output_logged=false;
int g_audio_port=7;
const char *g_movie_name="generated";
std::atomic<bool> g_audio_stop(false), g_audio_drained(false), g_audio_decode_eof(true);
std::atomic<bool> g_playback_error(false);
bool g_decoders_flushed=false;
int video, audio, filter;
constexpr int AVERROR_EOF=-2;
int *g_video_decoder=&video, *g_audio_decoder=&audio, *g_resampler=&filter;
std::vector<int16_t> g_audio_conversion;
int sends=0, receives=0, converts=0, tail=0, port_result=1024;
int avcodec_send_packet(int *, void *packet) { assert(!packet); ++sends; return 0; }
void Decode_Audio_Frames() { ++receives; }
void Log_FFmpeg_Error(const char *,int) {}
int swr_convert(int *context,uint8_t *const *out,int limit,const uint8_t *const *in,int count) {
    assert(context==&filter && !in && count==0 && limit>0 && limit<=1024);
    assert(static_cast<size_t>(limit*2)<=g_audio_ring.size()-g_audio_count);
    ++converts;
    if (tail<0) return tail;
    const int frames=std::min(tail,limit);
    auto *pcm=reinterpret_cast<int16_t *>(out[0]);
    for (int i=0;i<frames;++i) { pcm[2*i]=tail; pcm[2*i+1]=-tail; --tail; }
    return frames;
}
std::atomic<int64_t> g_presentation_start_us(1);
std::atomic<uint64_t> g_audio_wait_count(0), g_audio_output_buffers(0);
std::atomic<uint64_t> g_audio_output_samples(0), g_audio_partial_output_buffers(0);
std::atomic<uint64_t> g_audio_high_water_samples(0), g_audio_nonzero_samples(0);
std::atomic<unsigned> g_audio_peak(0);
void A30_Vita_Log(const char *,...) {}
void sceKernelDelayThread(unsigned) { assert(false && "fixture must not starve"); }
bool Start_Audio_Output_Thread() { g_audio_thread_running=true; return true; }
const int16_t *pending=nullptr;
std::vector<int16_t> pending_copy, consumed;
bool drained=false;
int sceAudioOutOutput(int port,const void *pointer) {
    assert(port==7);
    assert(!g_audio_drained); // The last block and the port drain are both in flight here.
    if (pending) {
        assert(std::equal(pending_copy.begin(),pending_copy.end(),pending));
        consumed.insert(consumed.end(),pending_copy.begin(),pending_copy.end());
    }
    pending=static_cast<const int16_t *>(pointer);
    if (pending) {
        assert(reinterpret_cast<uintptr_t>(pointer)%64==0);
        pending_copy.assign(pending,pending+2048);
    } else drained=true;
    return port_result; // Success is nonnegative, not necessarily zero.
}
// RVCK1 thread placement is a Vita kernel affinity call; a no-op on the host.
namespace RenegadeVitaClocks { inline void Place_Audio_Worker_Thread() {} }
#include "bink-audio-production.inc"
int main() {
    for (int ready : {1, 2, 3, 4}) {
        int attempts = 0, waits = 0;
        bool acquired = RenegadeRetryAudioLock([] { return 768; },
            [&](unsigned us) { assert(us == 300); ++waits; return 0; },
            [&] { return ++attempts == ready; }, [] { return 0U; });
        assert(acquired == (ready <= 3));
        assert(attempts == std::min(ready, 3) && waits == attempts);
    }
    for (int remaining : {-1, 0, 1, 767}) {
        for (bool released : {false, true}) {
            int waits = 0, attempts = 0, queries = 0;
            bool ready = false;
            bool acquired = RenegadeRetryAudioLock(
                [&] { ++queries; ready = released; return remaining; },
                [&](unsigned) { ++waits; return 0; },
                [&] { ++attempts; return ready; }, [] { return 0U; });
            assert(acquired == (remaining >= 0 && released));
            assert(queries == 1 && !waits && attempts == (remaining < 0 ? 0 : released ? 1 : 32));
        }
    }
    {
        int waits = 0, attempts = 0;
        assert(RenegadeRetryAudioLock([&] { return waits ? 767 : 768; },
            [&](unsigned) { ++waits; return 0; }, [&] { return ++attempts == 2; },
            [] { return 0U; }));
        assert(waits == 1 && attempts == 2);
    }
    int queries = 0, retries = 0;
    assert(!RenegadeRetryAudioLock([&] { return ++queries == 1 ? 800 : 750; },
        [](unsigned) { return 0; }, [&] { ++retries; return false; }, [] { return 0U; }));
    assert(queries == 2 && retries == 33);
    assert(!RenegadeRetryAudioLock([] { return 900; }, [](unsigned) { return -1; },
        [&] { ++retries; return true; }, [] { return 0U; }));
    assert(retries == 33);
    for (unsigned release : {1U, 6U, 9U, 15U, 16U, 24U}) {
        uint32_t tick = UINT32_MAX - 7U;
        unsigned attempts = 0;
        const bool acquired = RenegadeRetryAudioLock([] { return 0; },
            [](unsigned) { assert(false); return -1; },
            [&] { return attempts++ == release; }, [&] { return tick++; });
        assert(acquired == (release < 16U));
        assert(attempts == std::min(release + 1U, 16U));
    }
    for (unsigned release : {0U,15U,16U,70U,95U,96U,311U}) {
        RenegadeLowQueueTrial trial;
        unsigned attempts = 0;
        uint32_t tick = UINT32_MAX - 10U;
        const bool acquired = RenegadeRetryAudioLock([] { return 0; },
            [](unsigned) { assert(false); return -1; },
            [&] { return attempts++ == release; }, [&] { return tick++; }, &trial);
        assert(acquired == (release < 96U));
        assert(trial.extended == (acquired && release >= 16U));
        assert(trial.elapsed_us == (acquired ? release+1U : 0U));
        assert(attempts == std::min(release+1U,96U));
    }
    RenegadeLowQueueTrial frozen;
    unsigned tries = 0;
    assert(!RenegadeRetryAudioLock([] { return 767; }, [](unsigned) { return -1; },
        [&] { ++tries; return false; }, [] { return 0U; }, &frozen));
    assert(tries == 128U);
    // Both producer and consumer wrap; final hardware block is partial/padded.
    for (size_t offset : {0U,1U,2047U,6999U}) {
        g_audio_ring.assign(7000,0);
        g_audio_read=g_audio_write=offset; g_audio_count=0;
        consumed.clear(); pending=nullptr; drained=false;
        g_audio_drained=false;
        std::vector<int16_t> input(6147);
        for (size_t i=0;i<input.size();++i) input[i]=int16_t(i%60000-30000);
        Queue_Audio(input.data(),3100);
        Queue_Audio(input.data()+3100,input.size()-3100);
        assert(g_audio_count==input.size());
        Audio_Output_Thread(nullptr);
        assert(drained && g_audio_drained && pending==nullptr && g_audio_count==0);
        assert(consumed.size()==8192);
        assert(std::equal(input.begin(),input.end(),consumed.begin()));
        for (size_t i=input.size();i<consumed.size();++i) assert(consumed[i]==0);
    }
    // A full ring yields without consuming filter state. One stereo frame
    // then fits at the end of the ring, the rest wrap to the beginning.
    g_audio_ring.assign(4096,0);
    g_audio_count=g_audio_ring.size();
    g_audio_read=g_audio_write=4094;
    g_audio_drained=false;
    g_audio_decode_eof=false;
    tail=17;
    Flush_Decoders();
    assert(!converts && !g_audio_decode_eof);
    g_audio_read=0; g_audio_count-=2;
    Flush_Decoders();
    assert(converts==1 && tail==16 && g_audio_count==4096 && !g_audio_decode_eof);
    g_audio_read=4094; g_audio_count=2;
    Flush_Decoders();
    assert(!tail && g_audio_count==34 && g_audio_decode_eof);
    Flush_Decoders();
    Flush_Decoders();
    assert(g_audio_decode_eof && converts==3 && sends==2 && receives==1);
    g_audio_thread_running=false;
    Drain_Deferred_Audio_Output();
    assert(g_audio_thread_running && !g_audio_drained);
    consumed.clear(); drained=false;
    Audio_Output_Thread(nullptr);
    assert(drained && g_audio_drained && consumed.size()==2048 && !g_playback_error);
    for (int i=0;i<17;++i) assert(consumed[2*i]==17-i && consumed[2*i+1]==i-17);
    // Failed conversion terminates and does not poll forever.
    g_audio_decode_eof=false; g_audio_drained=false; tail=-1;
    Flush_Decoders();
    assert(g_audio_decode_eof && g_playback_error);
    g_playback_error=false; g_audio_decode_eof=false; tail=0;
    Flush_Decoders();
    assert(g_audio_decode_eof && !g_playback_error && !g_audio_count);
    port_result=-1;
    Audio_Output_Thread(nullptr);
    assert(g_playback_error && g_audio_drained);
    // The failed worker cannot free any more space.
    g_audio_decode_eof=false; g_audio_count=g_audio_ring.size();
    Flush_Decoders();
    assert(g_audio_decode_eof && converts==5);
    std::puts("native audio lifetime, wrapped PCM transfer and bounded SWR tail PASS");
}

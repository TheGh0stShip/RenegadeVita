"""Host checks for the Vita game-thread frame profiler.

Compiles port/platform/vita/renegade_vita_frame_profile.cpp against a fake
psp2 clock/thread API (ASan/UBSan) and checks: disabled scopes never read the
clock, once-per-frame scopes stay exact, hot scopes read the clock for a
bounded share of entries while their reported time stays an unbiased
estimate, other threads are ignored, and the report line keeps its fields.
"""
from pathlib import Path
import re
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
PROFILE_CPP = ROOT / "port/platform/vita/renegade_vita_frame_profile.cpp"
PROFILE_INCLUDE = ROOT / "port/compatibility/include"

PROCESSMGR_H = r'''
#pragma once
#include <stdint.h>
typedef uint64_t SceUInt64;
typedef uint32_t SceUInt32;
SceUInt64 sceKernelGetProcessTimeWide(void);
SceUInt32 sceKernelGetProcessTimeLow(void);
'''

THREADMGR_H = r'''
#pragma once
#include <stddef.h>
#include <stdint.h>
typedef int SceUID;
typedef int SceInt32;
typedef int64_t SceInt64;
typedef struct SceKernelThreadInfo {
    size_t size;
    void *stack;
    SceInt32 stackSize;
    unsigned long long runClocks;
    unsigned threadReleaseCount, threadPreemptCount, intrPreemptCount;
} SceKernelThreadInfo;
SceUID sceKernelGetThreadId(void);
int sceKernelGetThreadInfo(SceUID thid, SceKernelThreadInfo *info);
SceInt64 sceKernelGetSystemTimeWide(void);
'''

HARNESS = r'''
#include "renegade_vita_frame_profile.h"
#include "renegade_io_activity.h"
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/threadmgr.h>
#include <pthread.h>
#include <cassert>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <thread>
#include <vector>

static uint64_t g_now = 1000000000ULL;   // starts past 2^32 to cover truncation
static unsigned g_clock_reads = 0U;
static int g_thread_id = 0x40010003;
static bool g_thread_info_ok = true;
static std::vector<std::string> g_lines;

SceUInt64 sceKernelGetProcessTimeWide(void) { ++g_clock_reads; return g_now; }
SceUInt32 sceKernelGetProcessTimeLow(void) { ++g_clock_reads; return static_cast<SceUInt32>(g_now); }
SceInt64 sceKernelGetSystemTimeWide(void) { ++g_clock_reads; return static_cast<SceInt64>(g_now); }
SceUID sceKernelGetThreadId(void) { return g_thread_id; }
int sceKernelGetThreadInfo(SceUID, SceKernelThreadInfo *info)
{
    if (!g_thread_info_ok) return -1;
    info->runClocks = g_now * 2;
    pthread_attr_t attr;
    void *stack = nullptr;
    size_t size = 0U;
    pthread_getattr_np(pthread_self(), &attr);
    pthread_attr_getstack(&attr, &stack, &size);
    pthread_attr_destroy(&attr);
    info->stack = stack;
    info->stackSize = static_cast<SceInt32>(size);
    return 0;
}
int A30_Vita_Log(const char *format, ...)
{
    char buffer[4096];
    va_list arguments;
    va_start(arguments, format);
    vsnprintf(buffer, sizeof(buffer), format, arguments);
    va_end(arguments);
    g_lines.push_back(buffer);
    return 0;
}
// port/developer/frame_load.cpp: the GPU time of the same frames.
void Frame_Load_Profile_Fields(char *text, size_t capacity)
{
    snprintf(text, capacity, " gpu_busy_us=8123 gpu_max_us=9456 gpu_frames=119");
}

static const char kFrameName[] = "Once Per Frame";
static const char kHotName[] = "Hot Per Object";
static const char kChildName[] = "Hot Child";

static void Work(uint64_t us) { g_now += us; }

static std::string Last_Line(const char *prefix)
{
    for (auto it = g_lines.rbegin(); it != g_lines.rend(); ++it) {
        if (it->compare(0, strlen(prefix), prefix) == 0) return *it;
    }
    return std::string();
}

static unsigned long long Field(const std::string &line, const char *key)
{
    const std::string needle = std::string(" ") + key + "=";
    const size_t at = line.find(needle);
    assert(at != std::string::npos);
    return strtoull(line.c_str() + at + needle.size(), nullptr, 10);
}

static double Scope_Avg(const std::string &line, const char *mangled)
{
    const std::string needle = std::string(" ") + mangled + "=";
    const size_t at = line.find(needle);
    assert(at != std::string::npos);
    return strtod(line.c_str() + at + needle.size(), nullptr);
}

int main(int argc, char **argv)
{
    const bool use_thread_id = argc > 1 && strcmp(argv[1], "thread-id") == 0;
    g_thread_info_ok = !use_thread_id;

    // Disabled before Configure: no clock read, no state.
    {
        RENEGADE_FRAME_PROFILE(kHotName);
        Work(5);
    }
    assert(g_clock_reads == 0U);

    Renegade_Frame_Profile_Configure();
    const std::string configured = Last_Line("A3.6 frame-profile: configured");
    assert(configured.find("enabled=1") != std::string::npos);
    assert(configured.find(use_thread_id ? "thread_test=thread-id" : "thread_test=stack-range") !=
        std::string::npos);
    assert(!Last_Line("A3.6 frame-profile: clock-cost").empty());

    // Another thread never touches profiler state.
    const int main_thread_id = g_thread_id;
    std::thread other([&]() {
        if (use_thread_id) g_thread_id = main_thread_id + 1;
        RENEGADE_FRAME_PROFILE(kFrameName);
    });
    other.join();
    g_thread_id = main_thread_id;

    // One window of 120 frames: one exact scope (variable duration) plus a
    // hot scope entered 1000 times per frame with a nested child.
    srand(12345);
    uint64_t true_frame_total = 0U;
    uint64_t true_hot_total = 0U;
    uint64_t true_child_total = 0U;
    const unsigned reads_before = g_clock_reads;
    unsigned timed_entries = 0U;
    for (unsigned frame = 0U; frame < 120U; ++frame) {
        Renegade_Frame_Profile_Begin_Frame();
        const uint64_t frame_begin = g_now;
        {
            RENEGADE_FRAME_PROFILE(kFrameName);
            const uint64_t scope_begin = g_now;
            for (unsigned call = 0U; call < 1000U; ++call) {
                RENEGADE_FRAME_PROFILE(kHotName);
                const uint64_t hot_begin = g_now;
                Work(2U + static_cast<uint64_t>(rand() % 7));
                {
                    RENEGADE_FRAME_PROFILE(kChildName);
                    const uint64_t child = 1U + static_cast<uint64_t>(rand() % 3);
                    Work(child);
                    true_child_total += child;
                }
                true_hot_total += g_now - hot_begin;
            }
            Work(100U + frame);
            true_frame_total += g_now - scope_begin;
        }
        Renegade_Frame_Profile_End_Frame(static_cast<uint32_t>(g_now - frame_begin));
    }
    timed_entries = (g_clock_reads - reads_before) / 2U;

    const std::string report = Last_Line("A3.6 frame-profile: version=2");
    assert(!report.empty());
    assert(Field(report, "frames") == 120U);
    assert(Field(report, "scopes_per_frame") == 2001U);
    const unsigned long long timed = Field(report, "timed_per_frame");
    // Expected 1 + 2 * (2 + 998 / 16) = ~130 timed entries of 2001.
    assert(timed >= 100U && timed <= 170U);
    assert(timed_entries / 120U == timed);
    assert(Field(report, "exact_calls") == 2U);
    assert(Field(report, "overflow") == 0U);
    // Behind the scopes, where the readers of the scopes pass over it.
    const std::string gpu = " gpu_busy_us=8123 gpu_max_us=9456 gpu_frames=119\n";
    assert(report.size() > gpu.size() && report.substr(report.size() - gpu.size()) == gpu);
    assert(report.find(" sample=1/16 ") != std::string::npos);

    // The once-per-frame scope is exact; hot scopes are unbiased estimates.
    const double frame_avg = Scope_Avg(report, "Once_Per_Frame");
    assert(static_cast<unsigned long long>(frame_avg) == true_frame_total / 120U);
    const double hot_avg = Scope_Avg(report, "Hot_Per_Object");
    const double child_avg = Scope_Avg(report, "Hot_Child");
    const double true_hot = static_cast<double>(true_hot_total) / 120.0;
    const double true_child = static_cast<double>(true_child_total) / 120.0;
    printf("frame=%.0f hot=%.0f/%.0f child=%.0f/%.0f timed=%llu\n",
        frame_avg, hot_avg, true_hot, child_avg, true_child, timed);
    assert(std::fabs(hot_avg - true_hot) / true_hot < 0.03);
    assert(std::fabs(child_avg - true_child) / true_child < 0.03);
    assert(report.find("Hot_Per_Object=") != std::string::npos);
    assert(report.find("/1000.0") != std::string::npos);
    const std::string worst = Last_Line("A3.6 frame-profile-worst:");
    assert(worst.find("Once_Per_Frame=") != std::string::npos);

    // Constant-duration hot scope: the estimate is exact.
    for (unsigned frame = 0U; frame < 120U; ++frame) {
        Renegade_Frame_Profile_Begin_Frame();
        const uint64_t frame_begin = g_now;
        for (unsigned call = 0U; call < 500U; ++call) {
            RENEGADE_FRAME_PROFILE(kHotName);
            Work(3);
        }
        for (unsigned i = 0; i < 10; ++i) {
            RENEGADE_FRAME_PROFILE("Vita Render Submit Mesh");
            Work(2);
            {
                RENEGADE_FRAME_PROFILE("Vita Render Immediate Mesh Pass");
                { RENEGADE_FRAME_PROFILE("Vita Direct Range"); Work(1); }
                { RENEGADE_FRAME_PROFILE("Vita Direct Colors"); Work(i); }
                { RENEGADE_FRAME_PROFILE("Vita Direct Draw"); Work(i * 2); }
            }
        }
        for (unsigned i = 0; i < 10; ++i) {
            RENEGADE_FRAME_PROFILE("Vita Render Indexed Triangles");
            Work(i);
            if (i % 2 == 0) {
                RENEGADE_FRAME_PROFILE("Vita Sequential Batch");
                Work(i + 1);
            }
        }
        for (unsigned i = 0; i < 10; ++i) {
            { RENEGADE_FRAME_PROFILE("Vita Mesh State"); Work(i); }
            { RENEGADE_FRAME_PROFILE("Vita Mixed Gather"); Work(i * 2); }
            { RENEGADE_FRAME_PROFILE("Vita Uniform Gather"); Work(i * 3); }
            { RENEGADE_FRAME_PROFILE("Vita Remap Draw"); Work(i * 4); }
            { RENEGADE_FRAME_PROFILE("Vita Mesh Fallback"); Work(i * 5); }
        }
        {
            RENEGADE_FRAME_PROFILE("Scene Cast AABox");
            Work(17);
        }
        // Few calls of very different length are all timed.
        for (const unsigned us : {200U, 90U, 1U}) {
            RENEGADE_FRAME_PROFILE("Post Timestep");
            Work(us);
        }
        // One frame with more calls than before, and maybe none of the later sampled.
        for (unsigned call = 0U; call < (frame == 119U ? 9U : 1U); ++call) {
            RENEGADE_FRAME_PROFILE("Weather");
            Work(100U);
        }
        {
            // Smaller than sixteen others, so only the fixed line can show it.
            RENEGADE_FRAME_PROFILE("Campaign Pilot");
            Work(7U);
            RENEGADE_FRAME_PROFILE("Scene Cast Ray");
            Work(3U);
        }
        {
            RENEGADE_FRAME_PROFILE("Shared CS Think");
        }
        {
            RENEGADE_FRAME_PROFILE("Skin Cache Path");
            Work(5);
            RENEGADE_FRAME_PROFILE("Skin Deform Cached");
            Work(11);
        }
        Renegade_Frame_Profile_End_Frame(static_cast<uint32_t>(g_now - frame_begin));
    }
    const std::string constant = Last_Line("A3.6 frame-profile: version=2");
    assert(static_cast<unsigned>(Scope_Avg(constant, "Hot_Per_Object")) == 1500U);
    const std::string detail = Last_Line("A4 workload: version=1");
    const auto mesh = Last_Line("A4 mesh-exact v1:");
    assert(Field(mesh,"submit_us")==19800 && Field(mesh,"immediate_us")==17400);
    const auto arrays = Last_Line("A4 arrays v1:");
    assert(Field(arrays,"window")==Field(mesh,"window"));
    assert(Field(arrays,"range_us")==1200 && Field(arrays,"range_calls")==1200);
    assert(Field(arrays,"colors_us")==5400 && Field(arrays,"colors_calls")==1200);
    assert(Field(arrays,"draw_us")==10800 && Field(arrays,"draw_calls")==1200);
    assert(Field(arrays,"indexed_us")==8400 && Field(arrays,"indexed_calls")==1200);
    assert(Field(arrays,"sequential_us")==3000 && Field(arrays,"sequential_calls")==600);
    const auto batches = Last_Line("A4 batches v1:");
    assert(Field(batches,"window")==Field(mesh,"window"));
    assert(Field(batches,"state_us")==5400 && Field(batches,"state_calls")==1200);
    assert(Field(batches,"mixed_us")==10800 && Field(batches,"mixed_calls")==1200);
    assert(Field(batches,"uniform_us")==16200 && Field(batches,"uniform_calls")==1200);
    assert(Field(batches,"remap_us")==21600 && Field(batches,"remap_calls")==1200);
    assert(Field(batches,"fallback_us")==27000 && Field(batches,"fallback_calls")==1200);
    assert(Field(mesh,"submit_calls")==1200 && Field(mesh,"immediate_calls")==1200);
    assert(detail.find("Scene_Cast_AABox=17/1.0") != std::string::npos);
    assert(detail.find("Skin_Cache_Path=16/1.0") != std::string::npos);
    assert(detail.find("Skin_Deform_Cached=11/1.0") != std::string::npos);
    assert(detail.find("Skin_Deform_Scratch=0/0.0") != std::string::npos);
    const std::string fixed = Last_Line("A4 fixed: version=1");
    assert(fixed.find("Post_Timestep=291/3.0") != std::string::npos);
    assert(fixed.find("Weather_Render=0/0.0") != std::string::npos);
    assert(fixed.find("Weather_Rays=0/0.0") != std::string::npos);
    assert(fixed.find("Weather_Drops=0/0.0") != std::string::npos);
    assert(fixed.find("Weather=106/1.1") != std::string::npos);  // (119 * 100 + 900) / 120
    assert(fixed.find("Campaign_Pilot=10/1.0") != std::string::npos);  // its rays included
    const std::string rest = Last_Line("A4 rest: version=1");
    assert(rest.find("Shared_CS_Think=0/1.0") != std::string::npos);
    assert(rest.find("Mission_Progress_State=0/0.0") != std::string::npos);  // the whole list fits
    assert(Field(constant, "exact_up_to") == 8U);

    // Scopes recorded outside a frame (loading, pause) are discarded.
    {
        RENEGADE_FRAME_PROFILE(kChildName);
        Work(1000000);
    }
    for (unsigned frame = 0U; frame < 120U; ++frame) {
        Renegade_Frame_Profile_Begin_Frame();
        const uint64_t frame_begin = g_now;
        {
            RENEGADE_FRAME_PROFILE(kFrameName);
            Work(10);
        }
        Renegade_Frame_Profile_End_Frame(static_cast<uint32_t>(g_now - frame_begin));
    }
    const std::string discarded = Last_Line("A3.6 frame-profile: version=2");
    assert(discarded.find("Hot_Child=") == std::string::npos);
    assert(static_cast<unsigned>(Scope_Avg(discarded, "Once_Per_Frame")) == 10U);

    // Profile names persist across levels. Exercise more than the old table
    // could hold, with many identically aligned name addresses.
    static char names[320][64];
    for (int i=0; i<320; ++i) snprintf(names[i],64,"Scope%03d",i);
    for (int frame=0; frame<120; ++frame) {
        Renegade_Frame_Profile_Begin_Frame();
        for (int i=0; i<320; ++i) {
            auto token=Renegade_Frame_Profile_Begin(names[i]);
            assert(token != 0U);
            Work(1);
            Renegade_Frame_Profile_End(token);
        }
        Renegade_Frame_Profile_End_Frame(320);
    }
    const std::string full = Last_Line("A3.6 frame-profile: version=2");
    assert(Field(full,"overflow") == 0U);
    assert(Field(full,"timed_per_frame") == 320U);

    // A discarded iteration and a load outside a frame must not leak in.
    auto load = [](unsigned read, bool ok) {
        RenegadeSoundLoadProfile p;
        Work(2);
        if (ok) Renegade_Frame_Profile_Archive_Seek(2);
        p.Mark(RenegadeSoundLoadProfile::Open);
        Renegade_Frame_Profile_Archive_Seek(99); // outside the open interval
        Work(3); p.Mark(RenegadeSoundLoadProfile::Allocate);
        Work(read); p.Mark(RenegadeSoundLoadProfile::Read);
        Work(7); p.Mark(RenegadeSoundLoadProfile::Lock);
        Work(11); p.Mark(RenegadeSoundLoadProfile::Publish);
        Work(13); p.Finish("dir/test.wav", 42, ok);
    };
    load(90000, false);
    Renegade_Frame_Profile_Begin_Frame();
    load(80000, false);
    { RenegadeIOActivity dropped(RenegadeIO::Read, 77); Work(99000); }
    { RenegadeW3DLoadProfile dropped; Work(99999); dropped.Finish("drop.w3d", false); }
    for (unsigned frame=0; frame<120; ++frame) {
        Renegade_Frame_Profile_Begin_Frame();
        if (frame==0) load(4, false);
        if (frame==1) { RenegadeW3DLoadProfile missing; Work(10); missing.Finish("none", false); }
        if (frame==3) {
            { RenegadeW3DLoadProfile outer;
              Work(25); outer.Found();
              { RenegadeW3DLoadProfile nested; Work(30); nested.Finish("inner", false); }
              Work(50); outer.Finish("dir/tank hull.w3d", true); }
            { RenegadeW3DLoadProfile second; Work(12); second.Found(); second.Finish("../miss", false); }
            RenegadeSoundRequestProfile request("fx/member.wav");
            { RenegadeSoundRequestProfile nested("other.wav"); load(64, true); }
            {
                RenegadeIOActivity sync(RenegadeIO::Sync);
                RenegadeIOActivity read(RenegadeIO::Positional, 4096);
                { RenegadeIOActivity write(RenegadeIO::Write); }
                { RenegadeIOActivity flight(RenegadeIO::Flight); }
                g_thread_id = main_thread_id + 1;
                { RenegadeIOActivity worker(RenegadeIO::Read, 100); }
                g_thread_id = main_thread_id;
                load(40000, true);
            }
            { RenegadeIOActivity read(RenegadeIO::Read, 12); Work(5); }
            { RenegadeSeekActivity seek; Work(2300); }
        }
        const uint64_t start = 100000ULL * (frame+1);
        Renegade_Frame_Profile_Stages(start,start+5,start+(frame==3 ? 49000 : 900),
            start+(frame==3 ? 50000 : 1000));
        Renegade_Frame_Profile_End_Frame(frame==3 ? 50000 : 1000);
    }
    const auto sound=Last_Line("A4 sound-load v2:");
    const auto io=Last_Line("A4 io v2:");
    assert(Field(io,"mask")==29 && Field(io,"flight")==1 && Field(io,"peak_frame")==484 && Field(io,"calls")==2);
    assert(Field(io,"slow")==1 && Field(io,"alone")==0 && Field(io,"positional")==1);
    puts(io.c_str());
    puts(Last_Line("A4 seek v1:").c_str());
    assert(Field(sound,"calls")==3 && Field(sound,"failed")==1);
    assert(Field(sound,"peak_us")==40036 && Field(sound,"read_us")==40000);
    assert(Field(sound,"peak_frame")==484 && Field(sound,"frame_us")==50000);
    assert(Field(sound,"total_us")==40176 && Field(sound,"in_slow_us")==40136);
    assert(Field(sound,"lock_us")==7 && sound.find("source=test.wav name=member.wav")!=std::string::npos);
    const auto budget=Last_Line("A4 budget v1:");
    const auto frames=Last_Line("A4 frames:");
    assert(Field(frames,"n")==120 && Field(frames,"max")==50000 && frames.find(" late=1/0\n")!=std::string::npos);
    assert(frames.size()<60U); // for every window of a run of hours
    assert(Field(budget,"over_33333")==1 && Field(budget,"excess_us")==16667);
    assert(Field(budget,"slow_sim_us")==48995 && Field(budget,"slow_render_us")==1000);
    assert(Field(budget,"worst_index")==3 && Field(budget,"sync_us")==5);
    assert(Field(budget,"gaps")==119 && Field(budget,"peak_gap_us")==99000);
    puts(sound.c_str());
    puts(Last_Line("A4 w3d-probe v1:").c_str());
    assert(Last_Line("A4 w3d-probe v1:").find("first=0 omitted=0 DM:10:none PF:12:miss")!=std::string::npos);
    assert(Field(sound,"thread_valid")==unsigned(g_thread_info_ok));
    assert(Field(sound,"run_clocks")==unsigned(g_thread_info_ok ? 80072 : 0));
    puts(Last_Line("A4 w3d-load v1:").c_str());
    puts(budget.c_str());
    puts(Last_Line("A3.6 frame-profile: version=2").c_str());
    puts(Last_Line("A3.6 frame-profile-worst:").c_str());
    // Two scenes and a small overlay in one scope: 20 + 9 + 0.1 ms, not 43.5.
    static const char kScenes[] = "WW3D::Render";
    for (unsigned window=0; window<2; ++window) for (unsigned i=0; i<120; ++i) {
        Renegade_Frame_Profile_Begin_Frame();
        for (unsigned us : { 20000U, 9000U, 100U }) { RENEGADE_FRAME_PROFILE(kScenes); Work(us); }
        Renegade_Frame_Profile_End_Frame(30000);
    }
    const double scenes = Scope_Avg(Last_Line("A3.6 frame-profile: version=2"), "WW3D::Render");
    assert(scenes >= 29099 && scenes <= 29101);
    // Every successful load is listed once with its frame, failed ones are not.
    Renegade_Frame_Profile_Configure();
    for (unsigned i=0; i<120; ++i) {
        Renegade_Frame_Profile_Begin_Frame();
        if (i == 4) for (unsigned n=0; n<70; ++n) {
            RenegadeW3DLoadProfile one; one.Found(); Work(7);
            one.Finish("..\\H_A_D3B4.w3d", n != 1);
        }
        { RENEGADE_FRAME_PROFILE("Scene Projectors"); Work(9); }
        if (i == 5) for (unsigned n=0; n<20; ++n) {
            RenegadeTextureRequestProfile t("ux0:folder/hidden\\detail.tga");
            Work(211);
        }
        Renegade_Frame_Profile_End_Frame(1000);
    }
    const auto scene=Last_Line("A4 scene: version=1");
    assert(scene.find(" Scene_Frame_Updates=0/0.0") != std::string::npos);
    assert(scene.find(" Scene_Projectors=9/1.0") != std::string::npos);
    assert(scene.find(" dynamic_objects=0/0.0") != std::string::npos);
    const auto textures=Last_Line("A4 texture-request v1:");
    assert(Field(textures,"window")==0 && Field(textures,"first")==15 && Field(textures,"omitted")==4);
    assert(textures.find(" 6:t:211:detail.tga") != std::string::npos);
    assert(textures.find("folder")==std::string::npos && textures.find("hidden")==std::string::npos);
    const auto plays=Last_Line("A4 play-load v1:");
    assert(Field(plays,"window")==0 && Field(plays,"first")==60 && Field(plays,"omitted")==5);
    assert(plays.find(" 5:m:") != std::string::npos && plays.find(":H_A_D3B4.w3d") != std::string::npos);
    assert(plays.find("..") == std::string::npos);
    // M13 was replayed after 7599 frames on PSTV. Its 39-frame tail
    // must not shift frame numbers or add teardown time to the new scene.
    for (unsigned i=0; i<39; ++i) {
        Renegade_Frame_Profile_Begin_Frame();
        { RenegadeTextureRequestProfile t("previous.tga"); Work(1); }
        { RenegadeIOActivity read(RenegadeIO::Read, 12); Work(41000); }
        uint64_t t=20000000ULL+i*100000;
        Renegade_Frame_Profile_Stages(t,t,t+45000,t+50000);
        Renegade_Frame_Profile_End_Frame(50000);
    }
    Renegade_Frame_Profile_Configure();
    for (unsigned i=0; i<120; ++i) {
        Renegade_Frame_Profile_Begin_Frame();
        if (i == 0) { RenegadeIOActivity read(RenegadeIO::Read, 12); Work(10); }
        uint64_t t=90000000ULL+i*2000;
        Renegade_Frame_Profile_Stages(t,t,t+500,t+1000);
        Renegade_Frame_Profile_End_Frame(1000);
    }
    const auto replay=Last_Line("A4 budget v1:");
    assert(Last_Line("A4 texture-request v1:")==textures);
    assert(Field(replay,"window")==0 && Field(replay,"over_33333")==0);
    assert(Field(replay,"gaps")==119 && Field(replay,"peak_gap_us")==1000);
    assert(Field(Last_Line("A4 io v2:"),"calls")==1);
    assert(Field(Last_Line("A4 io v2:"),"peak_frame")==1);
    assert(Field(Last_Line("A3.6 frame-profile: version=2"),"worst_frame_us")==1000);
    // Disabled again: no clock read per scope.
    g_renegade_frame_profile_active = false;
    const unsigned disabled_reads = g_clock_reads;
    { RenegadeTextureRequestProfile t("disabled.tga"); Work(1); }
    load(123, true);
    for (unsigned call = 0U; call < 1000U; ++call) {
        RENEGADE_FRAME_PROFILE(kHotName);
    }
    assert(g_clock_reads == disabled_reads);
    puts("frame profile host checks passed");
    return 0;
}
'''


class FrameProfileHostTests(unittest.TestCase):
    def test_match_render_deltas_and_combat_only_on_complete_windows(self):
        from tools.frame_budget_report import window_workloads
        def checkpoint(frame, meshes):
            return (f"A3.5 perf: frames={frame} rolling_samples=120 avg_fps=30 frame_us "
                    f"min/p50/p95/p99/max=1/10/25/30/80 draws meshes={meshes} triangles=100 backend_errors=0\n"
                    "A3.5 skin: submissions=20 deformed_vertices=120 deformation_failures=0\n"
                    "A3.5 indexed: submissions=60 triangles=90 state_applications=60 rejected=0\n")
        text = checkpoint(120, 80) + checkpoint(240, 95) + checkpoint(360, 10)
        text += checkpoint(480, 15).replace("A3.5 skin:", "lost:")
        text += checkpoint(600, 40)
        casts = ("A4 combat casts: frames=240 window=120 combat_avg_us=9241 "
                 "soldiers_awake/hibernating_per_frame=12.8/0.0 per_frame "
                 "ray_cull/ray_region/aabox_cull/aabox_region/obbox_cull/obbox_region=8.8/0.0/27.3/0.0/0.0/0.0\n")
        combat, draws, perf = window_workloads(text + casts + casts.replace("240 window=120", "360 window=240"))
        self.assertEqual(list(draws), [240])
        self.assertEqual(draws[240]["meshes"], 15)
        self.assertEqual(draws[240]["deformed_vertices"], 0)
        self.assertEqual(list(combat), [240])
        self.assertEqual(combat[240]["casts_per_frame"]["aabox_cull"], 27.3)
        self.assertEqual(perf[240], dict(p50=10, p95=25, p99=30))
        self.assertNotIn(480, perf)

    def test_rank_sustained_pressure_with_gameplay_context(self):
        from tools.frame_budget_report import gameplay_pressure
        log = """A3.5 mission progress: frame=0 star/control=1/0 objectives=0
A4 M13 actor snapshot: frame=120 star=(1,2,3) soldiers=6 vehicles=2 cinematic_freeze=1
A4 workload: version=1 window=0 frames=120 avg_frame_us=33333 inclusive=1 avg_us/calls_per_frame: Scene_Cast_Ray=10/2.0 Scene_Cast_AABox=70/4.0 Scene_Cast_OBBox=0/0.0 Skin_Cache_Path=15/1.0 Skin_Deform_Cached=13/1.0 Skin_Deform_Scratch=50/4.0 Vita_Render_Immediate_Mesh_Pass=120/3.0 Phys3::Timestep=80/7.0
A3.6 frame-profile: version=2 window=0 frames=120 top avg_us/calls_per_frame: Mesh=1234/10.0 Mesh=117/1.0
A3.5 mission progress: frame=130 star/control=1/1 objectives=1
A3.5 mission progress: frame=241 star/control=1/0 objectives=2"""
        stages = dict(slow_sync_us=12, slow_sim_us=14000, slow_render_us=86000)
        rows = gameplay_pressure(log, {0: dict(over_33333=2, excess_us=33346, **stages),
                                      1: dict(over_33333=1, excess_us=66679, **stages)})
        self.assertEqual([r["first_frame"] for r in rows], [1, 121])
        self.assertTrue(rows[0]["actors_at_end"]["cinematic_freeze"])
        self.assertFalse(rows[0]["last_observed_state"]["control"])
        self.assertEqual([s["avg_us"] for s in rows[0]["inclusive_scopes"]], [1234, 117])
        self.assertEqual(rows[1]["last_observed_state"]["objectives"], 1)
        self.assertIsNone(rows[1]["actors_at_end"])
        self.assertIsNone(rows[1]["inclusive_scopes"])
        self.assertEqual(rows[0]["inclusive_workload_estimates"]["Scene_Cast_AABox"]["avg_us"], 70)
        self.assertIsNone(rows[1]["inclusive_workload_estimates"])
        with self.assertRaises(ValueError):
            gameplay_pressure(log.replace(" Phys3::Timestep=80/7.0", ""), {})
        second = log.splitlines()[2].replace("window=0", "window=1").replace("120/3.0", "80/1.0")
        both = log + "\n" + second
        budgets = {0: dict(over_33333=2, excess_us=33346, **stages),
                   1: dict(over_33333=0, excess_us=0, slow_sync_us=0, slow_sim_us=0, slow_render_us=0)}
        span = gameplay_pressure(both, budgets, (1, 240))
        self.assertEqual(span["missed"], 2)
        self.assertEqual(span["late_stage_us"]["render"], 86000)
        costs = span["inclusive_workload_estimates"]
        self.assertEqual(costs["Vita_Render_Immediate_Mesh_Pass"],
                         dict(avg_us=100, calls_per_frame=2, us_per_call=50))
        self.assertIsNone(costs["Scene_Cast_OBBox"]["us_per_call"])
        self.assertIsNone(span["inclusive_mesh_exact"])
        first = "\nA4 mesh-exact v1: window=0 submit_us=600 submit_calls=2 immediate_us=450 immediate_calls=3"
        last = "\nA4 mesh-exact v1: window=1 submit_us=120 submit_calls=1 immediate_us=0 immediate_calls=0"
        self.assertIsNone(gameplay_pressure(both + first, budgets, (1, 240))["inclusive_mesh_exact"])
        measured = gameplay_pressure(both + first + last, budgets, (1, 240))["inclusive_mesh_exact"]
        self.assertEqual(measured["submit"], dict(total_us=720, calls=3, us_per_frame=3, us_per_call=240))
        self.assertEqual(measured["immediate"]["us_per_call"], 150)
        self.assertIsNone(gameplay_pressure(both + last, budgets, (121, 240))
                          ["inclusive_mesh_exact"]["immediate"]["us_per_call"])
        for bad in (first + first, first[:-1], first.replace("450", "700"), first.replace("calls=3", "calls=0")):
            with self.assertRaises(ValueError):
                gameplay_pressure(both + bad, budgets, (1, 120))
        for text, bounds in [(log, (1, 240)), (both, (1, 360)), (both, (2, 120)),
                             (both, (1, 239)), (both + "\n" + second, (1, 240))]:
            with self.assertRaises(ValueError):
                gameplay_pressure(text, budgets, bounds)

    def test_every_watched_scope_exists(self):
        # A name that nobody measures would be printed as 0 for ever.
        profile = (ROOT / "port/platform/vita/renegade_vita_frame_profile.cpp").read_text(encoding="utf-8")
        watched = {}
        for name in ("fixed", "rest", "scene"):
            body = profile.split("static const char *const %s[] = {" % name, 1)[1].split("};", 1)[0]
            watched[name] = re.findall(r'"([^"]+)"', body)
        self.assertEqual(len(watched["rest"]), 15)
        self.assertEqual(len(watched["scene"]), 10)
        measured = set()
        for folder in ("port/platform", "port/renderer", "staging/combat", "staging/commando",
                       "staging/wwphys", "staging/ww3d2"):
            for path in (ROOT / folder).rglob("*.cpp"):
                measured.update(re.findall(r'(?:WWPROFILE|RENEGADE_FRAME_PROFILE)\s*\(\s*"([^"]+)"\s*\)',
                                           path.read_text(encoding="latin-1")))
        for name in watched["fixed"] + watched["rest"] + watched["scene"]:
            self.assertIn(name, measured)

    def test_campaign_pilot_scope_covers_only_the_pilot(self):
        runtime = (ROOT / "port/platform/vita/a31_vita_runtime.cpp").read_text(encoding="latin-1")
        scoped = re.findall(r'\{\s*RENEGADE_FRAME_PROFILE\("Campaign Pilot"\);\s*'
                            r'state = Campaign_Pilot_Frame\(\);\s*\}', runtime)
        self.assertEqual(len(scoped), 1)
        self.assertEqual(runtime.count("Campaign_Pilot_Frame()"), 1)

    def test_storage_floor(self):
        from tools.frame_budget_report import storage_floor
        budget = dict(sync_us=0, sim_us=30000, render_us=23333,
                      over_33333=5, excess_us=50000)
        read = dict(calls=4, worst_calls=3, total_us=50000, worst_read_us=20000)
        seek = dict(calls=1, worst_calls=1, total_us=10, worst_seek_us=10)
        # Three reads in one frame cannot rescue three different frames.
        self.assertEqual(storage_floor(budget, read, seek),
                         dict(min_missed=3, min_excess_us=3, read_us=50000, seek_us=10))
        read.update(calls=20, total_us=1200, worst_read_us=200)
        row = storage_floor(budget, read, seek)
        self.assertEqual((row["min_missed"], row["min_excess_us"]), (3, 48790))
        self.assertIsNone(storage_floor(budget, read, None))
        self.assertIsNone(storage_floor(budget, {}, seek))
        with self.assertRaises(ValueError):
            storage_floor(dict(budget, over_33333=1), read, seek)

        # Exhaustive small windows include ties, on-time frames, both
        # probes and costs that leave a frame exactly on budget.
        from itertools import product
        for frames in product(((33333, 5, 0), (33334, 0, 0), (33340, 7, 0),
                               (33340, 0, 2), (33345, 9, 5)), repeat=3):
            worst = max(frames, key=lambda f: f[0])
            if worst[0] <= 33333:
                continue
            budget = dict(sync_us=0, sim_us=worst[0], render_us=0,
                          over_33333=sum(t > 33333 for t, _, _ in frames),
                          excess_us=sum(t - 33333 for t, _, _ in frames))
            def probe(index, key):
                return dict(calls=sum(f[index] > 0 for f in frames),
                            worst_calls=int(worst[index] > 0),
                            total_us=sum(f[index] for f in frames), **{key: worst[index]})
            bounds = storage_floor(budget, probe(1, "worst_read_us"), probe(2, "worst_seek_us"))
            actual = [max(0, t - r - s - 33333) for t, r, s in frames]
            self.assertLessEqual(bounds["min_missed"], sum(x > 0 for x in actual))
            self.assertLessEqual(bounds["min_excess_us"], sum(actual))

    def test_shader_cache_renderer_restart_and_prefix(self):
        from tools.frame_budget_report import shader_cache_samples
        sample = ("[A3.5-dev398 ffp-program-cache 142] window: version=1 frame=120 window=120 "
                  "compiles=0/1 compile_ms=0.005 disk_loads=1/5 disk_ms=448.584 rejects=0\n")
        marker = "A4 level preparation: complete owner=initial-load archive=M13.mix elapsed_us=8889511\n"
        log = sample + marker + sample + sample.replace("frame=120", "frame=240")
        self.assertEqual(shader_cache_samples(log, {0}), [
            dict(renderer_frame=120, vertex_loads=1, fragment_loads=5,
                 disk_us=448584, compiles=1, compile_us=5, rejects=0)])
        self.assertIsNone(shader_cache_samples(sample, {0}))
        self.assertIsNone(shader_cache_samples(log + sample, {0}))
        self.assertIsNone(shader_cache_samples(log + marker, {0}))

    def test_intro_order_and_percentiles(self):
        from tools.frame_budget_report import intro_phases
        trace = "".join(f"A4 M01 intro phase: frame={i} phase={phase}\n"
                        for i in range(120)
                        for phase in (f"simulation-begin t_us={i*30000}",
                                      f"render-begin simulation_us={100+i}",
                                      "audio-begin render_us=2000", "audio-end"))
        stats = intro_phases(trace)
        self.assertEqual(stats["start_to_start_us"], 119*30000)
        self.assertEqual(stats["simulation_percentiles_us"]["95"], 213)
        with self.assertRaises(ValueError):
            intro_phases(trace.replace("frame=9 ", "frame=10 "))
        with self.assertRaises(ValueError):
            intro_phases(trace[:500])

    def test_development_hold_across_storage_polls(self):
        with tempfile.TemporaryDirectory(prefix="input-poll-") as tmp:
            folder = Path(tmp)
            for header in ("psp2/ctrl.h", "psp2/kernel/processmgr.h", "psp2/io/fcntl.h",
                           "psp2/io/stat.h", "psp2/rtc.h", "vita_runtime_log.h"):
                path = folder / header
                path.parent.mkdir(parents=True, exist_ok=True)
                path.touch()
            binary = folder / "poll"
            source = r"""
#include <cassert>
#include <cstdint>
#include <cstring>
using SceUID = int;
using SceOff = long long;
struct SceDateTime { unsigned year, month, day, hour, minute, second, microsecond; };
struct SceIoStat { SceOff st_size; SceDateTime st_mtime; };
struct SceRtcTick { uint64_t tick; };
struct SceCtrlData { unsigned buttons=0; unsigned char lx=128,ly=128,rx=128,ry=128; };
enum { SCE_CTRL_START=8, SCE_O_RDONLY=1, SCE_O_WRONLY=2, SCE_O_CREAT=4, SCE_O_TRUNC=8 };
uint64_t clock_us, stat_delay;
int clocks, stats, reads, writes;
bool marker=true, fail_read=false;
uint64_t sceKernelGetProcessTimeWide(){ ++clocks; return clock_us; }
int sceRtcGetCurrentTick(SceRtcTick*) { return -1; }
int sceIoOpen(const char *path, int flags, int) {
    if (flags != SCE_O_RDONLY) return 1;
    return strstr(path,"enable") ? (marker ? 2 : -1) : 3;
}
int sceIoRead(int fd, char *out, unsigned size) {
    if (fd==3) { ++reads; if (fail_read) return -1; }
    const char *text=fd==2 ? "RVDEV1\n" : "RVDEV1 1 1 16 255 128 128 128 2000\n";
    assert(strlen(text)<size);
    memcpy(out,text,strlen(text));
    return strlen(text);
}
int sceIoGetstat(const char *, SceIoStat *info) {
    ++stats; clock_us+=stat_delay; info->st_size=40; return 0;
}
int sceIoWrite(int, const char *, unsigned n){ ++writes; return n; }
int sceIoClose(int){ return 0; }
int sceIoRemove(const char*){ return 0; }
int Vita_Append_A22_Runtime_Breadcrumb(const char*, const char*, ...){ return 0; }
#include "renegade_vita_dev_input.h"
using namespace RenegadeVitaDevInput;
SceCtrlData read_pad(unsigned buttons=0) {
    SceCtrlData pad;
    pad.buttons=buttons;
    pad.ry=75;
    Apply(pad);
    assert(pad.ry==75);
    return pad;
}
int main() {
    read_pad();
    assert(!clocks && !stats && !reads && !writes);
    auto &s=Get_State();
    s.enabled=true; s.token=1;
    for(unsigned frame=0;frame<120;++frame) {
        clock_us=uint64_t(frame)*1000000/60;
        auto pad=read_pad(32);
        assert(pad.buttons==48 && pad.lx==255);
    }
    assert(stats==20 && reads==1 && writes==1);
    clock_us=2000000;
    assert(read_pad(32).buttons==32 && !s.active && writes==2);
    s.active=true; s.expires=clock_us+150000;
    clock_us+=100000; stat_delay=80000;
    assert(read_pad().buttons==0 && !s.active && writes==3);
    s.active=true; s.expires=clock_us+3000000;
    assert(read_pad(SCE_CTRL_START).buttons==SCE_CTRL_START && !s.enabled);
    s.enabled=s.active=true; s.expires=clock_us+3000000; marker=false;
    assert(read_pad().buttons==0 && !s.enabled);
    marker=true; s.enabled=true; s.token=1; stat_delay=0; fail_read=true;
    assert(read_pad().buttons==0 && !s.command_stat_valid);
    clock_us+=100000; fail_read=false;
    assert(read_pad().buttons==16 && s.active && reads==3);
}
"""
            subprocess.run(["g++", "-std=c++17", "-O1", "-fsanitize=address,undefined",
                            "-fno-sanitize-recover=all", "-I", folder, "-I", PROFILE_INCLUDE,
                            "-I", ROOT / "port/platform", "-x", "c++", "-", "-o", binary],
                           input=source, text=True, check=True)
            subprocess.run([binary], check=True, timeout=10)

    def _run(self, mode):
        compiler = shutil.which("g++")
        if compiler is None:
            self.skipTest("g++ unavailable")
        with tempfile.TemporaryDirectory(prefix="frame-profile-") as folder:
            folder = Path(folder)
            kernel = folder / "psp2/kernel"
            kernel.mkdir(parents=True)
            (kernel / "processmgr.h").write_text(PROCESSMGR_H)
            (kernel / "threadmgr.h").write_text(THREADMGR_H)
            harness = folder / "harness.cpp"
            harness.write_text(HARNESS)
            binary = folder / "frame_profile"
            subprocess.run([
                compiler, "-std=c++17", "-O1", "-g", "-Wall", "-Wextra", "-Werror",
                "-fsanitize=address,undefined", "-fno-sanitize-recover=all",
                "-DRENEGADE_VITA_FRAME_PROFILE=1",
                "-DRENEGADE_VITA_FRAME_PROFILE_DEFAULT=1",
                "-DRENEGADE_VITA_DEVELOPMENT_CHECKPOINT=1",
                "-I", str(folder), "-I", str(PROFILE_INCLUDE),
                str(PROFILE_CPP), str(harness), "-o", str(binary), "-pthread",
            ], check=True)
            result = subprocess.run([str(binary), mode], check=True,
                capture_output=True, text=True)
            self.assertIn("frame profile host checks passed", result.stdout)
            from tools.frame_budget_report import summarize
            data = summarize(result.stdout)
            reads = data["game_thread_reads"]
            floor = data["windows_by_missed_frames"][0]["if_measured_reads_and_seeks_free"]
            self.assertEqual(floor["seek_us"], 2300)
            self.assertEqual(data["game_thread_seeks"]["total_us"], 2300)
            self.assertEqual(data["highest_excess_windows"][0]["seek_us"], 2300)
            self.assertEqual(reads["totals"]["slow"], 1)
            self.assertEqual(data["highest_excess_windows"][0]["read_us"], 40041)
            spikes = data["late_window_worst_frames"]
            self.assertEqual(spikes["with_read_timing"], 1)
            self.assertEqual(spikes["within_budget_if_reads_free"], 1)
            self.assertEqual(spikes["by_remaining_excess"], [])
            spike = spikes["by_duration"][0]
            self.assertEqual(spike["frame"], 484)
            self.assertEqual(spike["frame_us"], sum(spike["stage_us"].values()))
            self.assertEqual(spike["read_us"], 40041)
            self.assertEqual(spike["seek_us"], 2300)
            self.assertGreater(spike["seek_calls"], 0)
            self.assertGreater(spike["peak_seek_same_frame_us"], 0)
            self.assertEqual(spike["inclusive_scope_estimates_us"],
                             data["highest_excess_windows"][0]["inclusive_scope_estimates_us"])
            no_seeks = summarize("\n".join(line for line in result.stdout.splitlines()
                                           if "A4 seek v1:" not in line))
            for key in ("seek_us", "seek_calls", "peak_seek_same_frame_us"):
                self.assertIsNone(no_seeks["late_window_worst_frames"]["by_duration"][0][key])
            self.assertEqual(spike["sound_peak_same_frame"], "member.wav")
            self.assertEqual(spike["w3d_load_us"], 117)
            self.assertEqual(spike["w3d_largest_member"], "tank_hull.w3d")
            no_reads = summarize("\n".join(line for line in result.stdout.splitlines()
                                           if "A4 io v2:" not in line))
            unmeasured = no_reads["late_window_worst_frames"]
            self.assertEqual(unmeasured["with_read_timing"], 0)
            self.assertIsNone(unmeasured["by_duration"][0]["excess_without_reads_us"])
            with self.assertRaises(ValueError):
                summarize(result.stdout.replace("worst_read_us=40041", "worst_read_us=60000"))
            self.assertEqual(reads["window_peaks"][0]["peak_overlap"], ["worker", "writer", "sync", "flight"])
            self.assertEqual(reads["totals"]["flight"], 1)
            legacy = result.stdout.replace("A4 io v2:", "A4 io v1:").replace(" flight=1", "").replace("mask=29", "mask=13")
            old = summarize(legacy)["game_thread_reads"]
            self.assertNotIn("flight", old["totals"])
            self.assertEqual(old["window_peaks"][0]["peak_overlap"], ["worker", "writer", "sync"])
            with self.assertRaises(ValueError):
                summarize(legacy.replace("mask=13 ", "mask=16 "))
            with self.assertRaises(ValueError):
                summarize(result.stdout.replace(" flight=1", ""))
            with self.assertRaises(ValueError):
                summarize(result.stdout.replace("mask=29 ", "mask=32 "))
            self.assertIsNone(data["archive_streams_at_end"])
            first = result.stdout.replace("window=4 ", "window=0 ").replace("peak_frame=484 ", "peak_frame=4 ")
            first += "\nA3.6 load-io: frame=120 mask=3 archive_streams=hit/miss/reject:3/2/1\n"
            self.assertNotIn("initial_preparation_us", data["timing"])
            prep = "A4 level preparation: complete owner=initial-load archive=M13.mix elapsed_us=700\n"
            timed = summarize(prep + first, 1)
            extra = "A4 opening member: bytes=16 elapsed_us=45\n"
            trial = summarize(prep + extra + first, 1)
            music = summarize(prep + extra + "A4 opening music: bytes=15 elapsed_us=57\n" + first, 1)
            self.assertEqual(music["timing"]["preparation_active_gaps_min_us"],
                             trial["timing"]["preparation_active_gaps_min_us"] + 57)
            self.assertEqual(trial["timing"]["preparation_active_gaps_min_us"],
                             timed["timing"]["preparation_active_gaps_min_us"] + 45)
            t = timed["timing"]
            self.assertEqual(t["active_min_us"], (169000 // 120) * 120)
            self.assertEqual(t["active_max_us"], t["active_min_us"] + 119)
            self.assertEqual(t["preparation_active_gaps_max_us"],
                             700 + timed["outside_frame_us"] + t["active_max_us"])
            self.assertEqual(summarize(first + result.stdout, 1)["archive_streams_at_end"],
                             dict(hits=3, misses=2, rejects=1))
            positional = first.rstrip() + " pread=reads/bytes/fallback:2/49152/1\n"
            self.assertEqual(summarize(positional, 1)["archive_streams_at_end"],
                             dict(hits=3, misses=2, rejects=1, positional_reads=2,
                                  positional_bytes=49152, positional_fallbacks=1))
            with self.assertRaises(ValueError):
                summarize(first + result.stdout, 2)
            launches = ("[LIFECYCLE] START candidate=A\n" + first +
                        "[LIFECYCLE] START candidate=B\n" + first)
            with self.assertRaises(ValueError):
                summarize(launches, 1)
            with self.assertRaises(ValueError):
                summarize(launches, 1, 3)
            self.assertEqual(summarize(launches, 1, 1)["candidate"], "A")
            self.assertEqual(summarize(launches, 1, 2)["candidate"], "B")
            boundary = "A3.6 frame-profile: configured enabled=1\n"
            replay = launches.replace("candidate=B\n", "candidate=B\n" + boundary) + boundary + first
            with self.assertRaisesRegex(ValueError, "Multiple profiler sessions"):
                summarize(replay, 1, 2)
            with self.assertRaisesRegex(ValueError, "outside"):
                summarize(replay, 1, 2, 3)
            with self.assertRaisesRegex(ValueError, "fresh profiler"):
                summarize(replay.rsplit(boundary, 1)[0] + boundary + result.stdout, 1, 2, 2)
            second = summarize(replay, 1, 2, 2)
            self.assertEqual((second["candidate"], second["launch"], second["session"]), ("B", 2, 2))
            self.assertEqual(data["sound_inside_slow_frames_us"], 40136)
            w3d = data["w3d_named_loads"]
            self.assertEqual((w3d["calls"], w3d["failed"], w3d["in_slow_us"]), (3, 2, 117))
            self.assertEqual(data["highest_excess_windows"][0]["w3d_us"], 117)
            self.assertEqual(w3d["window_peaks"][0]["load_return_us"], 80)
            probes = w3d["window_peaks"][0]["failed_probes"]["requests"]
            self.assertEqual(w3d["failed_by_leaf"][0], dict(leaf="miss", calls=1,
                             parent_calls=1, found_calls=1, elapsed_us=12))
            self.assertEqual(w3d["unattributed_failures"], 0)
            self.assertEqual(probes[1], dict(parent=True, found=True, elapsed_us=12, leaf="miss"))
            with self.assertRaises(ValueError):
                summarize(result.stdout.replace("first=0 omitted=0", "first=0 omitted=1"))
            self.assertEqual(data["highest_excess_windows"][0]["w3d_peak_same_frame"], "tank_hull.w3d")
            with self.assertRaises(ValueError):
                summarize(result.stdout.replace("lookup_us=25 ", "lookup_us=24 "))
            self.assertEqual(data["missed_30fps"], 1)
            self.assertEqual(data["largest_sound_per_window"][0]["largest_phase"], "read_us")
            self.assertEqual(data["highest_excess_windows"][0]["sound_peak_same_frame"], "member.wav")
            self.assertEqual(data["late_sound_phases_us"]["read_us"], 40064)
            self.assertEqual(data["late_sound_reuse"], dict(seeks=2, seek_us_inside_open=4))
            self.assertEqual(data["largest_sound_per_window"][0]["seek_us"], 2)
            with self.assertRaises(ValueError):
                summarize(result.stdout.replace("seek_us=2 ", "seek_us=3 "))
            with self.assertRaises(ValueError):
                summarize(result.stdout.replace("peak_us=40036", "peak_us=40037"))
            with self.assertRaises(ValueError):
                summarize(result.stdout * 2)
            return result.stdout

    def test_stack_range_thread_test(self):
        self._run("stack-range")

    def test_residual_excess_bounds(self):
        from tools.frame_budget_report import residual_excess
        b = dict(over_33333=2, excess_us=80000)
        s = dict(in_slow_us=70000, peak_us=60000, frame_us=90000)
        self.assertEqual(residual_excess(b, None), (80000, 80000))
        self.assertEqual(residual_excess(b, s), (10000, 53333))
        self.assertEqual(residual_excess(dict(b, over_33333=1), s), (10000, 10000))
        self.assertEqual(residual_excess(dict(b, over_33333=1, excess_us=56667), s), (0, 0))
        with self.assertRaises(ValueError):
            residual_excess(b, dict(s, in_slow_us=59000))
        with self.assertRaises(ValueError):
            residual_excess(b, dict(s, in_slow_us=150000))

    def test_thread_id_fallback(self):
        self._run("thread-id")

    def test_vita_performance_counter_matches_newlib_monotonic(self):
        # VitaSDK newlib clock_gettime(CLOCK_MONOTONIC): t = process time us,
        # tv_sec = t / 10^6 (32-bit time_t), tv_nsec = (t % 10^6) * 1000. The
        # former QueryPerformanceCounter combined them; the Vita path is t*1000.
        import random
        generator = random.Random(7)
        samples = [0, 1, 999999, 1000000, 2**32 - 1, 2**32, 2**40 + 12345]
        samples += [generator.randrange(0, 2**45) for _ in range(10000)]
        for t in samples:
            tv_sec = (t // 1000000) & 0xFFFFFFFF
            tv_nsec = (t % 1000000) * 1000
            self.assertEqual(tv_sec * 1000000000 + tv_nsec, t * 1000)
        compat = (PROFILE_INCLUDE / "win32_compat.h").read_text()
        self.assertIn(
            "*counter = (LARGE_INTEGER)sceKernelGetProcessTimeWide() * INT64_C(1000);",
            compat)
        self.assertIn("*frequency = INT64_C(1000000000);", compat)

    def test_report_documents_estimates(self):
        source = PROFILE_CPP.read_text()
        self.assertIn("version=2", source)
        self.assertRegex(source, r"timed_per_frame=%llu")
        header = (PROFILE_INCLUDE / "renegade_vita_frame_profile.h").read_text()
        self.assertIn("probability 1/16", header)
        self.assertTrue(re.search(r"kExactCallsPerFrame = 2U", source))
        self.assertTrue(re.search(r"kSampleShift = 4U", source))

    def test_builds_for_play_start_without_it(self):
        cmake = shutil.which("cmake")
        if cmake is None:
            self.skipTest("cmake unavailable")
        lines = (PROFILE_INCLUDE.parents[2] / "CMakeLists.txt").read_text()
        value = re.search(r"  RENEGADE_VITA_FRAME_PROFILE_DEFAULT=(\$<.*>)\)", lines)[1]
        self.assertEqual(lines.count("RENEGADE_VITA_FRAME_PROFILE_DEFAULT="), 1)
        with tempfile.TemporaryDirectory(prefix="frame-profile-default-") as folder:
            Path(folder, "CMakeLists.txt").write_text(
                "cmake_minimum_required(VERSION 3.16)\nproject(t NONE)\n"
                f'file(GENERATE OUTPUT ${{CMAKE_BINARY_DIR}}/value CONTENT "{value}")\n')
            for wanted, checkpoint, expected in (("ON", "ON", "1"), ("ON", "OFF", "0"), ("OFF", "ON", "0")):
                subprocess.run([cmake, "-S", folder, "-B", folder + "/b",
                                "-DRENEGADE_VITA_FRAME_PROFILE_DEFAULT=" + wanted,
                                "-DRENEGADE_VITA_DEVELOPMENT_CHECKPOINT=" + checkpoint],
                               check=True, capture_output=True)
                self.assertEqual(Path(folder, "b/value").read_text(), expected)
        # The switch works in both directions, whatever the build starts with.
        source = PROFILE_CPP.read_text()
        self.assertIn("enabled = value[6] == '1';", source)


if __name__ == "__main__":
    unittest.main()

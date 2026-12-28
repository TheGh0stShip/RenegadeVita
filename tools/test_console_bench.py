"""Host checks of the console measurements (port/developer/console_bench*).

The real module runs from the request file to its last log line against a small
fake of the system and of vitaGL that counts everything handed out and keeps
the render state. The numbers mean nothing here; the checks are that a run
ends in time, gives everything back, survives refusals and leaves lines that
tools/console_bench_table.py understands.
"""
from pathlib import Path
import contextlib
import io
import re
import shutil
import subprocess
import tempfile
import unittest

from tools import console_bench_table as table

ROOT = Path(__file__).resolve().parents[1]
DEVELOPER = ROOT / "port/developer"

FAKE = r'''
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef int SceUID; typedef unsigned SceSize; typedef unsigned SceUInt; typedef int SceMode; typedef int64_t SceOff;
typedef int (*SceKernelThreadEntry)(SceSize, void *);
struct SceKernelThreadInfo { SceSize size; uint64_t runClocks; };
struct SceKernelSystemInfo { SceSize size; };
struct SceRtcTick { uint64_t tick; };
struct SceKernelLwMutexWork { void *p; };
struct SceKernelLwCondWork { void *p; };
typedef int SceKernelMemBlockType;
enum { SCE_KERNEL_CPU_MASK_USER_0 = 0x10000, SCE_KERNEL_CPU_MASK_USER_1 = 0x20000, SCE_KERNEL_CPU_MASK_USER_2 = 0x40000,
	SCE_EVENT_WAITMULTIPLE = 0x1000, SCE_EVENT_WAITOR = 1, SCE_EVENT_WAITCLEAR_PAT = 4,
	SCE_KERNEL_MEMBLOCK_TYPE_USER_RW = 1, SCE_KERNEL_MEMBLOCK_TYPE_USER_RW_UNCACHE = 2,
	SCE_O_RDONLY = 1, SCE_O_WRONLY = 2, SCE_O_CREAT = 0x200, SCE_O_TRUNC = 0x400, SCE_SEEK_SET = 0 };
extern "C" {
uint64_t sceKernelGetProcessTimeWide(void); unsigned sceKernelGetProcessTimeLow(void); int64_t sceKernelGetSystemTimeWide(void);
int sceRtcGetCurrentTick(SceRtcTick *); int sceDisplayGetVcount(void); SceUID sceKernelGetThreadId(void);
int sceKernelGetThreadInfo(SceUID, SceKernelThreadInfo *); int sceKernelGetSystemInfo(SceKernelSystemInfo *);
int sceKernelGetThreadCurrentPriority(void); int sceKernelGetThreadCpuAffinityMask(SceUID);
int sceKernelDelayThread(unsigned);
SceUID sceKernelCreateThread(const char *, SceKernelThreadEntry, int, SceSize, SceUInt, int, const void *);
int sceKernelStartThread(SceUID, SceSize, void *); int sceKernelWaitThreadEnd(SceUID, int *, SceUInt *); int sceKernelDeleteThread(SceUID);
SceUID sceKernelCreateSema(const char *, SceUInt, int, int, const void *); int sceKernelSignalSema(SceUID, int); int sceKernelWaitSema(SceUID, int, SceUInt *); int sceKernelDeleteSema(SceUID);
SceUID sceKernelCreateMutex(const char *, SceUInt, int, const void *); int sceKernelLockMutex(SceUID, int, SceUInt *); int sceKernelUnlockMutex(SceUID, int); int sceKernelDeleteMutex(SceUID);
SceUID sceKernelCreateEventFlag(const char *, int, unsigned, const void *); int sceKernelSetEventFlag(SceUID, unsigned); int sceKernelWaitEventFlag(SceUID, unsigned, unsigned, unsigned *, SceUInt *); int sceKernelDeleteEventFlag(SceUID);
int sceKernelCreateLwMutex(SceKernelLwMutexWork *, const char *, SceUInt, int, const void *); int sceKernelLockLwMutex(SceKernelLwMutexWork *, int, SceUInt *); int sceKernelUnlockLwMutex(SceKernelLwMutexWork *, int); int sceKernelDeleteLwMutex(SceKernelLwMutexWork *);
int sceKernelCreateLwCond(SceKernelLwCondWork *, const char *, SceUInt, SceKernelLwMutexWork *, const void *); int sceKernelSignalLwCond(SceKernelLwCondWork *); int sceKernelWaitLwCond(SceKernelLwCondWork *, SceUInt *); int sceKernelDeleteLwCond(SceKernelLwCondWork *);
SceUID sceKernelAllocMemBlock(const char *, SceKernelMemBlockType, SceSize, void *); int sceKernelGetMemBlockBase(SceUID, void **); int sceKernelFreeMemBlock(SceUID);
SceUID sceKernelAllocMemBlockForVM(const char *, SceSize); int sceKernelSyncVMDomain(SceUID, void *, SceSize); int sceKernelOpenVMDomain(void); int sceKernelCloseVMDomain(void);
void *sceClibMemcpy(void *, const void *, SceSize); int sceDmacMemcpy(void *, const void *, SceSize);
SceUID sceIoOpen(const char *, int, SceMode); int sceIoClose(SceUID); int sceIoRead(SceUID, void *, SceSize); int sceIoWrite(SceUID, const void *, SceSize);
int sceIoPread(SceUID, void *, SceSize, SceOff); long sceIoLseek32(SceUID, int, int); int sceIoSyncByFd(SceUID, int); int sceIoRemove(const char *);
}
struct SceGxmContext; struct SceGxmVertexProgram; struct SceGxmFragmentProgram; struct SceGxmProgram; struct SceGxmTexture;
enum { SCE_GXM_PRIMITIVE_TRIANGLES, SCE_GXM_INDEX_FORMAT_U16 };
extern "C" {
const SceGxmProgram *sceGxmVertexProgramGetProgram(const SceGxmVertexProgram *); unsigned sceGxmProgramGetDefaultUniformBufferSize(const SceGxmProgram *);
void sceGxmSetVertexProgram(SceGxmContext *, const SceGxmVertexProgram *); void sceGxmSetFragmentProgram(SceGxmContext *, const SceGxmFragmentProgram *);
int sceGxmSetFragmentTexture(SceGxmContext *, unsigned, const SceGxmTexture *); int sceGxmReserveVertexDefaultUniformBuffer(SceGxmContext *, void **);
int sceGxmSetVertexStream(SceGxmContext *, unsigned, const void *); int sceGxmDraw(SceGxmContext *, int, int, const void *, unsigned);
}
typedef unsigned GLuint, GLenum; typedef int GLint, GLsizei; typedef float GLfloat; typedef unsigned char GLboolean; typedef void GLvoid;
enum : unsigned { GL_FALSE, GL_TRUE, GL_NO_ERROR = 0, GL_TRIANGLES = 4, GL_ARRAY_BUFFER = 100, GL_ELEMENT_ARRAY_BUFFER, GL_STATIC_DRAW, GL_READ_ONLY, GL_TEXTURE_2D, GL_RGBA,
	GL_UNSIGNED_BYTE, GL_UNSIGNED_SHORT, GL_FLOAT, GL_TEXTURE_MIN_FILTER, GL_TEXTURE_MAG_FILTER, GL_LINEAR, GL_TEXTURE0, GL_TEXTURE1, GL_VERTEX_ARRAY, GL_COLOR_ARRAY,
	GL_TEXTURE_COORD_ARRAY, GL_BLEND, GL_ALPHA_TEST, GL_CULL_FACE, GL_FOG, GL_DEPTH_TEST, GL_LEQUAL, GL_ALWAYS, GL_GREATER, GL_PROJECTION, GL_MODELVIEW,
	GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_COLOR_BUFFER_BIT = 0x4000, GL_DEPTH_BUFFER_BIT = 0x100 };
enum vglMemType { VGL_MEM_VRAM, VGL_MEM_RAM };
void glActiveTexture(GLenum); void glAlphaFunc(GLenum, GLfloat); void glBindBuffer(GLenum, GLuint); void glBindTexture(GLenum, GLuint); void glBlendFunc(GLenum, GLenum);
void glBufferData(GLenum, GLsizei, const GLvoid *, GLenum); void glClear(unsigned); void glClearColor(GLfloat, GLfloat, GLfloat, GLfloat); void glClientActiveTexture(GLenum);
void glColorPointer(GLint, GLenum, GLsizei, const GLvoid *); void glDeleteBuffers(GLsizei, const GLuint *); void glDeleteTextures(GLsizei, const GLuint *); void glDepthFunc(GLenum); void glDepthMask(GLboolean);
void glDisable(GLenum); void glDisableClientState(GLenum); void glDrawElements(GLenum, GLsizei, GLenum, const GLvoid *); void glEnable(GLenum); void glEnableClientState(GLenum); void glFinish();
void glGenBuffers(GLsizei, GLuint *); void glGenTextures(GLsizei, GLuint *); GLenum glGetError(); void glLoadIdentity(); void glLoadMatrixf(const GLfloat *); void *glMapBuffer(GLenum, GLenum);
void glMatrixMode(GLenum); void glTexCoordPointer(GLint, GLenum, GLsizei, const GLvoid *); void glTexImage2D(GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, const GLvoid *);
void glTexParameteri(GLenum, GLenum, GLint); void glUnmapBuffer(GLenum); void glVertexPointer(GLint, GLenum, GLsizei, const GLvoid *);
void *vglAlloc(uint32_t, vglMemType); void vglFree(void *); SceGxmTexture *vglGetGxmTexture(GLenum); void vglSwapBuffers(GLboolean);
int A30_Vita_Log(const char *, ...) __attribute__((format(printf, 1, 2))); void A30_Vita_Log_Flush();
unsigned Fake_Time(); 
#define TIMEGETTIME Fake_Time
namespace RenegadeVitaRenderer { bool Restore_Default_Render_Target(); }
'''

HARNESS = r'''
#include "fake.h"
#include "console_bench.h"
#include <atomic>
#include <condition_variable>
#include <cstdarg>
#include <cstdlib>
#include <map>
#include <mutex>
#include <set>
#include <string>
#include <thread>
#include <chrono>
#include <unistd.h>
#include <vector>
#define CHECK(x) do { if (!(x)) { fprintf(stderr, "line %d: %s\n", __LINE__, #x); std::_Exit(1); } } while (0)
typedef std::chrono::steady_clock Clock;
static const Clock::time_point g_start = Clock::now();
static bool g_expire_after_clock = false;
static std::atomic<uint64_t> g_clock_offset_us{0};
static bool g_refuse = false, g_late = false;
static std::atomic<int> g_id{1}, g_live{0};
static const char *g_request;

struct Object { std::mutex m; std::condition_variable c; int count = 0; unsigned bits = 0; std::thread thread; SceKernelThreadEntry entry = nullptr; std::vector<char> argument; std::string memory; FILE *file = nullptr; std::vector<char> block; };
static std::mutex g_table; static std::map<int, Object *> g_objects;
static int Add(Object *o) { std::lock_guard<std::mutex> l(g_table); const int id = g_id++; g_objects[id] = o; ++g_live; return id; }
static Object &Get(int id) { std::lock_guard<std::mutex> l(g_table); CHECK(g_objects.count(id) == 1); return *g_objects[id]; }
static int Remove(int id) { std::lock_guard<std::mutex> l(g_table); CHECK(g_objects.count(id) == 1); delete g_objects[id]; g_objects.erase(id); --g_live; return 0; }
template<class P> static int Wait(Object &o, SceUInt *timeout, P ready, bool delay_wakeup = false)
{
	std::unique_lock<std::mutex> l(o.m);
	// A signalled thread can miss the owner's next scheduling turn.
	if (delay_wakeup) {
		const auto until = Clock::now() + std::chrono::milliseconds(timeout ? 500 : 10000);
		while (!ready()) {
			if (Clock::now() >= until) return -1;
			l.unlock();
			std::this_thread::sleep_for(std::chrono::milliseconds(1));
			l.lock();
		}
		return 0;
	}
	if (!o.c.wait_for(l, std::chrono::microseconds(timeout ? *timeout * 20ull : 10000000ull), ready)) return -1;
	return 0;
}
static thread_local int g_self = 0;
extern "C" {
uint64_t sceKernelGetProcessTimeWide(void) { return std::chrono::duration_cast<std::chrono::microseconds>(Clock::now() - g_start).count() + g_clock_offset_us.load(); }
unsigned sceKernelGetProcessTimeLow(void) { return sceKernelGetProcessTimeWide(); }
int64_t sceKernelGetSystemTimeWide(void) { return sceKernelGetProcessTimeWide(); }
int sceRtcGetCurrentTick(SceRtcTick *t) { t->tick = 1; return 0; }
int sceDisplayGetVcount(void) { return 1; } SceUID sceKernelGetThreadId(void) { return g_self; }
int sceKernelGetThreadInfo(SceUID, SceKernelThreadInfo *i) { i->runClocks = sceKernelGetProcessTimeWide(); return 0; }
int sceKernelGetSystemInfo(SceKernelSystemInfo *) { return 0; }
int sceKernelGetThreadCurrentPriority(void) { return 0xA0; } int sceKernelGetThreadCpuAffinityMask(SceUID) { return 0x10000; }
int sceKernelDelayThread(unsigned us) { std::this_thread::sleep_for(std::chrono::microseconds(us)); return 0; }
SceUID sceKernelCreateThread(const char *, SceKernelThreadEntry e, int, SceSize, SceUInt, int, const void *) { if (g_refuse) return -1; Object *o = new Object; o->entry = e; return Add(o); }
int sceKernelStartThread(SceUID id, SceSize n, void *a) { Object &o = Get(id); o.argument.assign((char *)a, (char *)a + n); o.thread = std::thread([&o, id, n] { g_self = id; o.entry(n, n ? o.argument.data() : nullptr); }); return 0; }
int sceKernelWaitThreadEnd(SceUID id, int *, SceUInt *) { Object &o = Get(id); if (o.thread.joinable()) o.thread.join(); return 0; }
int sceKernelDeleteThread(SceUID id) { CHECK(!Get(id).thread.joinable()); return Remove(id); }
SceUID sceKernelCreateSema(const char *, SceUInt, int n, int, const void *) { if (g_refuse) return -1; Object *o = new Object; o->count = n; return Add(o); }
int sceKernelSignalSema(SceUID id, int n) { Object &o = Get(id); std::lock_guard<std::mutex> l(o.m); o.count += n; o.c.notify_all(); return 0; }
int sceKernelWaitSema(SceUID id, int n, SceUInt *t) { Object &o = Get(id); return Wait(o, t, [&] { if (o.count < n) return false; o.count -= n; return true; }); }
int sceKernelDeleteSema(SceUID id) { return Remove(id); }
SceUID sceKernelCreateMutex(const char *, SceUInt, int, const void *) { return sceKernelCreateSema("", 0, 1, 1, nullptr); }
int sceKernelLockMutex(SceUID id, int, SceUInt *t) {
	Object &o = Get(id);
	return Wait(o, t, [&] { if (!o.count) return false; --o.count; return true; }, g_late);
}
int sceKernelUnlockMutex(SceUID id, int) { return sceKernelSignalSema(id, 1); } int sceKernelDeleteMutex(SceUID id) { return Remove(id); }
SceUID sceKernelCreateEventFlag(const char *, int, unsigned, const void *) { return sceKernelCreateSema("", 0, 0, 1, nullptr); }
int sceKernelSetEventFlag(SceUID id, unsigned b) { Object &o = Get(id); std::lock_guard<std::mutex> l(o.m); o.bits |= b; o.c.notify_all(); return 0; }
int sceKernelWaitEventFlag(SceUID id, unsigned b, unsigned, unsigned *out, SceUInt *t) { Object &o = Get(id); return Wait(o, t, [&] { if (!(o.bits & b)) return false; *out = o.bits; o.bits &= ~b; return true; }); }
int sceKernelDeleteEventFlag(SceUID id) { return Remove(id); }
int sceKernelCreateLwMutex(SceKernelLwMutexWork *w, const char *, SceUInt, int, const void *) { if (g_refuse) return -1; w->p = new std::mutex; ++g_live; return 0; }
int sceKernelLockLwMutex(SceKernelLwMutexWork *w, int, SceUInt *) { ((std::mutex *)w->p)->lock(); return 0; } int sceKernelUnlockLwMutex(SceKernelLwMutexWork *w, int) { ((std::mutex *)w->p)->unlock(); return 0; }
int sceKernelDeleteLwMutex(SceKernelLwMutexWork *w) { delete (std::mutex *)w->p; --g_live; return 0; }
struct Cond { std::condition_variable c; std::mutex *m; };
int sceKernelCreateLwCond(SceKernelLwCondWork *w, const char *, SceUInt, SceKernelLwMutexWork *m, const void *) { w->p = new Cond{{}, (std::mutex *)m->p}; ++g_live; return 0; }
int sceKernelSignalLwCond(SceKernelLwCondWork *w) { ((Cond *)w->p)->c.notify_one(); return 0; }
int sceKernelWaitLwCond(SceKernelLwCondWork *w, SceUInt *t) { Cond &c = *(Cond *)w->p; std::unique_lock<std::mutex> l(*c.m, std::adopt_lock); const bool ok = c.c.wait_for(l, std::chrono::microseconds(*t * 20ull)) == std::cv_status::no_timeout; l.release(); return ok ? 0 : -1; }
int sceKernelDeleteLwCond(SceKernelLwCondWork *w) { delete (Cond *)w->p; --g_live; return 0; }
SceUID sceKernelAllocMemBlock(const char *, int, SceSize n, void *) { if (g_refuse) return -2; Object *o = new Object; o->block.resize(n + 4096); return Add(o); }
int sceKernelGetMemBlockBase(SceUID id, void **p) { *p = (void *)(((uintptr_t)Get(id).block.data() + 4095) & ~4095ul); return 0; } int sceKernelFreeMemBlock(SceUID id) { return Remove(id); }
SceUID sceKernelAllocMemBlockForVM(const char *n, SceSize s) { return sceKernelAllocMemBlock(n, 0, s, nullptr); }
static int g_domain = 0; int sceKernelOpenVMDomain(void) { ++g_domain; return 0; } int sceKernelCloseVMDomain(void) { --g_domain; return 0; }
int sceKernelSyncVMDomain(SceUID, void *, SceSize) { CHECK(g_domain == 1); return 0; }
void *sceClibMemcpy(void *d, const void *s, SceSize n) { return memcpy(d, s, n); } int sceDmacMemcpy(void *d, const void *s, SceSize n) { if (g_refuse) return -3; memcpy(d, s, n); return 0; }
static unsigned g_opens = 0;
SceUID sceIoOpen(const char *p, int f, SceMode) { ++g_opens; if (g_refuse) return -4; FILE *h = fopen(p, (f & SCE_O_WRONLY) ? "wb" : "rb"); if (!h) return -5; Object *o = new Object; o->file = h; return Add(o); }
int sceIoClose(SceUID id) { fclose(Get(id).file); return Remove(id); }
int sceIoRead(SceUID id, void *d, SceSize n) { return fread(d, 1, n, Get(id).file); } int sceIoWrite(SceUID id, const void *d, SceSize n) { return fwrite(d, 1, n, Get(id).file); }
int sceIoPread(SceUID id, void *d, SceSize n, SceOff o) { fseek(Get(id).file, o, SEEK_SET); return fread(d, 1, n, Get(id).file); } long sceIoLseek32(SceUID id, int o, int) { return fseek(Get(id).file, o, SEEK_SET); }
int sceIoSyncByFd(SceUID id, int) { return fflush(Get(id).file); } int sceIoRemove(const char *p) { return remove(p); }
unsigned Console_Bench_Walk_Lines(unsigned p, unsigned v) { return v + p; } unsigned Console_Bench_Walk_Pages(unsigned p, unsigned v) { return v + p; }
}
// Render state, as far as the module may touch it.
static std::map<std::string, std::string> g_state;
static GLenum g_unit = GL_TEXTURE0, g_client = GL_TEXTURE0, g_mode = GL_MODELVIEW;
static std::map<GLuint, std::vector<char>> g_buffers; static std::set<GLuint> g_textures; static std::set<void *> g_pool;
static GLuint g_name = 1; static unsigned g_draws = 0, g_swaps = 0, g_invalid = 0, g_unattributed = 0;
static void Set(const std::string &k, long v) { g_state[k] = std::to_string(v); }
void glActiveTexture(GLenum u) { g_unit = u; } void glClientActiveTexture(GLenum u) { g_client = u; } void glMatrixMode(GLenum m) { g_mode = m; }
void glAlphaFunc(GLenum, GLfloat) {} void glBlendFunc(GLenum, GLenum) {} void glClear(unsigned) {} void glClearColor(GLfloat, GLfloat, GLfloat, GLfloat) {} void glFinish() {}
void glBindBuffer(GLenum t, GLuint b) { CHECK(b == 0 || g_buffers.count(b)); Set("buffer" + std::to_string(t), b); }
void glBindTexture(GLenum, GLuint t) { CHECK(t == 0 || g_textures.count(t)); Set("texture" + std::to_string(g_unit), t); }
static std::vector<char> &Bound(GLenum t) { return g_buffers.at(std::stoul(g_state["buffer" + std::to_string(t)])); }
void glBufferData(GLenum t, GLsizei n, const GLvoid *d, GLenum) { Bound(t).assign((const char *)d, (const char *)d + n); } void *glMapBuffer(GLenum t, GLenum) { return g_refuse ? nullptr : Bound(t).data(); } void glUnmapBuffer(GLenum) {}
void glColorPointer(GLint, GLenum, GLsizei, const GLvoid *) {} void glVertexPointer(GLint, GLenum, GLsizei, const GLvoid *) {} void glTexCoordPointer(GLint, GLenum, GLsizei, const GLvoid *) {}
void glGenBuffers(GLsizei n, GLuint *o) { while (n--) { *o = g_name++; g_buffers[*o++]; } } void glDeleteBuffers(GLsizei n, const GLuint *b) { while (n--) CHECK(g_buffers.erase(*b++) == 1); }
void glGenTextures(GLsizei n, GLuint *o) { while (n--) { *o = g_name++; g_textures.insert(*o++); } } void glDeleteTextures(GLsizei n, const GLuint *t) { while (n--) { if (*t) CHECK(g_textures.erase(*t) == 1); ++t; } }
void glDepthFunc(GLenum f) { Set("depth_func", f); } void glDepthMask(GLboolean m) { Set("depth_mask", m); }
void glEnable(GLenum c) { Set("cap" + std::to_string(c), 1); } void glDisable(GLenum c) { Set("cap" + std::to_string(c), 0); }
static std::string Array(GLenum a) { return "array" + std::to_string(a) + (a == GL_TEXTURE_COORD_ARRAY ? "." + std::to_string(g_client) : ""); }
void glEnableClientState(GLenum a) { Set(Array(a), 1); } void glDisableClientState(GLenum a) { Set(Array(a), 0); }
GLenum glGetError() { return GL_NO_ERROR; }
void glLoadIdentity() { g_state["matrix" + std::to_string(g_mode)] = "identity"; } void glLoadMatrixf(const GLfloat *) { g_state["matrix" + std::to_string(g_mode)] = "own"; }
void glTexImage2D(GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, const GLvoid *) {} void glTexParameteri(GLenum, GLenum, GLint) {}
void glDrawElements(GLenum, GLsizei count, GLenum, const GLvoid *)
{
	const std::vector<char> &i = Bound(GL_ELEMENT_ARRAY_BUFFER), &v = Bound(GL_ARRAY_BUFFER);
	CHECK(count * 2 == (int)i.size());
	if (++g_draws <= 2) for (int n = 0; n < count; ++n) CHECK(((const uint16_t *)i.data())[n] < v.size() / 32);
	if (g_state["array" + std::to_string(GL_VERTEX_ARRAY)] != "1") ++g_unattributed;
}
void *vglAlloc(uint32_t n, vglMemType) { if (g_refuse) return nullptr; void *p = malloc(n); g_pool.insert(p); return p; } void vglFree(void *p) { CHECK(g_pool.erase(p) == 1); free(p); }
SceGxmTexture *vglGetGxmTexture(GLenum) { return (SceGxmTexture *)1; } void vglSwapBuffers(GLboolean) { ++g_swaps; g_draws = 0; }
extern "C" void vglRenegadeInvalidateVertexAttributes(void) { ++g_invalid; }
extern "C" { SceGxmContext *gxm_context; SceGxmVertexProgram *ffp_vertex_program_patched = (SceGxmVertexProgram *)1; SceGxmFragmentProgram *ffp_fragment_program_patched = (SceGxmFragmentProgram *)1;
const SceGxmProgram *sceGxmVertexProgramGetProgram(const SceGxmVertexProgram *) { return (SceGxmProgram *)1; } unsigned sceGxmProgramGetDefaultUniformBufferSize(const SceGxmProgram *) { return 128; }
void sceGxmSetVertexProgram(SceGxmContext *, const SceGxmVertexProgram *) {} void sceGxmSetFragmentProgram(SceGxmContext *, const SceGxmFragmentProgram *) {}
int sceGxmSetFragmentTexture(SceGxmContext *, unsigned, const SceGxmTexture *) { return 0; } static char g_uniforms[128]; int sceGxmReserveVertexDefaultUniformBuffer(SceGxmContext *, void **p) { *p = g_uniforms; return 0; }
int sceGxmSetVertexStream(SceGxmContext *, unsigned s, const void *) { CHECK(s < 3); return 0; } int sceGxmDraw(SceGxmContext *, int, int, const void *, unsigned) { return 0; } }
static unsigned g_restored = 0; namespace RenegadeVitaRenderer { bool Restore_Default_Render_Target() { ++g_restored; return true; } }
unsigned Fake_Time() { return 1; }
static unsigned g_flushes = 0;
void A30_Vita_Log_Flush() {
	++g_flushes;
	if (g_expire_after_clock && g_flushes == 3) g_clock_offset_us = 20000000u;
}
static std::vector<std::string> g_lines;
int A30_Vita_Log(const char *f, ...)
{
	char l[2048]; va_list a; va_start(a, f); const int n = vsnprintf(l, sizeof(l), f, a); va_end(a);
	CHECK(n > 0 && l[n - 1] == '\n');
	// The request is gone before the first measurement.
	if (strstr(l, "begin=1")) CHECK(access(g_request, F_OK) != 0);
	g_lines.push_back(l); fputs(l, stdout); return 0;
}
#include "console_bench_policy.h"
static void Policy()
{
	using namespace ConsoleBench;
	unsigned g = 7;
	const auto parse = [&](const char *t) { return Parse_Request(t, strlen(t), g); };
	CHECK(parse("RVBN1 all\n") && g == GROUP_ALL && parse("RVBN1 all\r\n") && g == GROUP_ALL);
	CHECK(parse("RVBN1 clock,draw\n") && g == (GROUP_CLOCK | GROUP_DRAW) && parse("RVBN1 io\n") && g == GROUP_IO);
	for (const char *bad : {"RVBN1 all", "RVBN1 \n", "RVBN1 clock,\n", "RVBN1 clock,clock\n", "RVBN1 clocks\n", "RVBN1 all,io\n", "RVBN2 all\n", "RVBN1 all\nx\n", "", "\n"}) CHECK(!parse(bad) && g == 0);
	Series s; CHECK(s.Result().samples == 0);
	for (uint64_t us : {9u, 1u, 5u, 3u}) s.Add(us, 1); 
	CHECK(s.Result().minimum == 1000 && s.Result().median == 3000 && s.Result().maximum == 9000 && s.Result().samples == 4);
	s.Clear(); s.Add(10, 3); CHECK(s.Result().median == 3333); s.Add(1, 0); CHECK(s.Count() == 1); s.Add(~0ull / 2000, 1); CHECK(s.Result().maximum == 0xFFFFFFFFu);
	for (int i = 0; i < 100; ++i) s.Add(1, 1);
	CHECK(s.Full() && s.Count() == Series::CAPACITY);
	const Deadline d(100, 50); CHECK(!d.Expired(149) && d.Expired(150) && d.Left(120) == 30 && d.Left(500) == 0);
	CHECK(d.Part(120, 10).Expired(130) && !d.Part(120, 100).Expired(149) && d.Part(120, 100).Expired(150));
}
int main(int argc, char **argv)
{
	CHECK(argc == 4); g_request = argv[1]; const std::string mode = argv[2]; const char *scratch = argv[3];
	Policy();
	// The state after the start of the renderer.
	g_state["matrix" + std::to_string(GL_PROJECTION)] = g_state["matrix" + std::to_string(GL_MODELVIEW)] = "identity";
	for (GLenum c : {GL_TEXTURE_2D, GL_BLEND, GL_ALPHA_TEST, GL_CULL_FACE, GL_FOG}) glDisable(c);
	glEnable(GL_DEPTH_TEST); glDepthFunc(GL_LEQUAL); glDepthMask(1); glBindTexture(GL_TEXTURE_2D, 0);
	for (GLenum u : {GL_TEXTURE1, GL_TEXTURE0}) { glClientActiveTexture(u); glDisableClientState(GL_TEXTURE_COORD_ARRAY); }
	glDisableClientState(GL_VERTEX_ARRAY); glDisableClientState(GL_COLOR_ARRAY); glBindBuffer(GL_ARRAY_BUFFER, 0); glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
	const auto before = g_state;
	if (mode == "deadline") g_expire_after_clock = true;
	if (mode == "refuse") g_refuse = true;
	if (mode == "late") g_late = true;
	const uint64_t begin = sceKernelGetProcessTimeWide();
	Console_Bench_Run_If_Requested();
	const uint64_t took = sceKernelGetProcessTimeWide() - begin;
	const size_t lines = g_lines.size();
	Console_Bench_Run_If_Requested();
	CHECK(g_lines.size() == lines);							// once per start
	CHECK(g_live == 0 && g_domain == 0 && g_pool.empty() && g_buffers.empty() && g_textures.empty());
	CHECK(g_state == before && g_unit == GL_TEXTURE0 && g_client == GL_TEXTURE0 && g_mode == GL_MODELVIEW);
	CHECK(access(scratch, F_OK) != 0 && g_unattributed == 0);
	if (mode == "none" || mode == "bad") { CHECK(g_swaps == 0 && g_opens == 0 && lines == (mode == "bad" ? 1u : 0u)); }
	else {
		CHECK(access(g_request, F_OK) != 0 && g_flushes >= 2);
		if (mode == "all" || mode == "refuse") CHECK(g_flushes == 13 && g_restored >= 1);
		fprintf(stderr, "took_us=%llu\n", (unsigned long long)took);
		CHECK(took < 25000000u);
	}
	puts("console bench host checks passed"); fflush(stdout); std::_Exit(0);
}
'''

NEON = r'''
#pragma once
#include <stdint.h>
struct float32x4_t { float v[4]; }; struct float32x2_t { float v[2]; }; struct uint32x4_t { uint32_t v[4]; };
struct float32x4x2_t { float32x4_t val[2]; }; struct float32x4x3_t { float32x4_t val[3]; };
#define EACH(n) for (int i = 0; i < n; ++i)
inline float32x4_t vld1q_f32(const float *p) { float32x4_t r; EACH(4) r.v[i] = p[i]; return r; }
inline void vst1q_f32(float *p, float32x4_t a) { EACH(4) p[i] = a.v[i]; }
inline void vst1_f32(float *p, float32x2_t a) { EACH(2) p[i] = a.v[i]; }
inline void vst1q_lane_f32(float *p, float32x4_t a, int l) { *p = a.v[l]; }
inline void vst1q_u32(uint32_t *p, uint32x4_t a) { EACH(4) p[i] = a.v[i]; }
inline float32x2_t vget_low_f32(float32x4_t a) { return {{a.v[0], a.v[1]}}; }
inline float32x2_t vget_high_f32(float32x4_t a) { return {{a.v[2], a.v[3]}}; }
inline float32x4_t vcombine_f32(float32x2_t a, float32x2_t b) { return {{a.v[0], a.v[1], b.v[0], b.v[1]}}; }
inline float32x4_t vdupq_n_f32(float f) { return {{f, f, f, f}}; }
inline uint32x4_t vdupq_n_u32(uint32_t f) { return {{f, f, f, f}}; }
inline float32x4_t vaddq_f32(float32x4_t a, float32x4_t b) { EACH(4) a.v[i] += b.v[i]; return a; }
inline float32x4_t vmulq_f32(float32x4_t a, float32x4_t b) { EACH(4) a.v[i] *= b.v[i]; return a; }
inline float32x4_t vmulq_n_f32(float32x4_t a, float f) { EACH(4) a.v[i] *= f; return a; }
inline float32x4_t vmulq_lane_f32(float32x4_t a, float32x2_t b, int l) { return vmulq_n_f32(a, b.v[l]); }
inline float32x4_t vmlaq_n_f32(float32x4_t s, float32x4_t a, float f) { EACH(4) { volatile float p = a.v[i] * f; s.v[i] += p; } return s; }
inline float32x4_t vmlaq_lane_f32(float32x4_t s, float32x4_t a, float32x2_t b, int l) { return vmlaq_n_f32(s, a, b.v[l]); }
inline float32x4_t vmaxq_f32(float32x4_t a, float32x4_t b) { EACH(4) if (b.v[i] > a.v[i]) a.v[i] = b.v[i]; return a; }
inline float32x4_t vminq_f32(float32x4_t a, float32x4_t b) { EACH(4) if (b.v[i] < a.v[i]) a.v[i] = b.v[i]; return a; }
inline float32x4x2_t vtrnq_f32(float32x4_t a, float32x4_t b) { return {{{{a.v[0], b.v[0], a.v[2], b.v[2]}}, {{a.v[1], b.v[1], a.v[3], b.v[3]}}}}; }
inline float32x4x3_t vld3q_f32(const float *p) { float32x4x3_t r; EACH(12) r.val[i % 3].v[i / 3] = p[i]; return r; }
inline uint32x4_t vcvtq_u32_f32(float32x4_t a) { uint32x4_t r; EACH(4) r.v[i] = a.v[i] > 0 ? (uint32_t)a.v[i] : 0; return r; }
inline uint32x4_t vorrq_u32(uint32x4_t a, uint32x4_t b) { EACH(4) a.v[i] |= b.v[i]; return a; }
inline uint32x4_t vshlq_n_u32(uint32x4_t a, int n) { EACH(4) a.v[i] <<= n; return a; }
'''

KERNELS = r'''
#include "console_bench_kernels.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
using namespace ConsoleBenchKernels;
static float R() { return (rand() % 20001 - 10000) / 4096.0f; }
int main()
{
	assert(CONSOLE_BENCH_NEON);
	for (int round = 0; round < 300; ++round) {
		float a[16], b[16], x[16], y[16];
		for (int i = 0; i < 16; ++i) { a[i] = R(); b[i] = R(); }
		Multiply_Scalar(x, a, b); Multiply_Neon(y, a, b); assert(!memcmp(x, y, sizeof(x)));
		const unsigned n = 64;
		std::vector<Vertex> p(n), q(n), p1(n + 1), q1(n + 1), p2(n + 1), q2(n + 1); std::vector<uint16_t> bone(n); std::vector<Matrix34> m(7);
		for (auto &v : p) v = {R(), R(), R()};
		for (auto &v : q) v = {R() / 3, R() / 3, R() / 3};
		for (auto &k : bone) k = rand() % 7;
		for (auto &k : m) for (auto &r : k.m) for (float &f : r) f = R();
		p1[n] = p2[n] = {7, 7, 7}; q1[n] = q2[n] = {8, 8, 8};
		Skin_Scalar(p1.data(), q1.data(), p.data(), q.data(), bone.data(), m.data(), n);
		Skin_Neon(p2.data(), q2.data(), p.data(), q.data(), bone.data(), m.data(), n);
		assert(!memcmp(p1.data(), p2.data(), (n + 1) * sizeof(Vertex)) && !memcmp(q1.data(), q2.data(), (n + 1) * sizeof(Vertex)));
		const float ambient[3] = {0.1f, 0.2f, 0.0f}; Light l[4]; std::vector<uint32_t> c(n + 1, 5), d(n + 1, 5);
		for (Light &k : l) for (int i = 0; i < 3; ++i) { k.direction[i] = R() / 3; k.colour[i] = R() / 8 + 0.3f; }
		for (unsigned count = 0; count <= 4; ++count) {
			Light_Scalar(c.data(), q.data(), n, ambient, l, count); Light_Neon(d.data(), q.data(), n, ambient, l, count); assert(c == d);
		}
	}
	puts("kernels agree");
}
'''

INCLUDES = ("psp2/display.h psp2/gxm.h psp2/io/fcntl.h psp2/io/stat.h psp2/kernel/clib.h psp2/kernel/dmac.h "
            "psp2/kernel/processmgr.h psp2/kernel/sysmem.h psp2/kernel/threadmgr.h psp2/rtc.h vitaGL.h "
            "a30_vita_runtime.h ww3d_vita_renderer.h systimer.h").split()


class ConsoleBench(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        if shutil.which("g++") is None:
            raise unittest.SkipTest("g++ unavailable")
        shared = tempfile.TemporaryDirectory(prefix="console-bench-")
        cls.addClassCleanup(shared.cleanup)
        cls.folder = folder = Path(shared.name)
        (folder / "fake.h").write_text(FAKE)
        for name in INCLUDES:
            (folder / name).parent.mkdir(parents=True, exist_ok=True)
            (folder / name).write_text('#pragma once\n#include "fake.h"\n')
        (folder / "frame_load.h").write_text("inline void Frame_Load_Log_New_Threads() {}\n")
        source = (DEVELOPER / "console_bench.cpp").read_text()
        cls.paths = sorted(set(re.findall(r'"(ux0:[^"]+)"', source)))
        (folder / "console_bench.cpp").write_text(source.replace("ux0:data/renegade/user", str(folder / "user")))
        for name in ("console_bench.h", "console_bench_kernels.h", "console_bench_policy.h"):
            shutil.copy(DEVELOPER / name, folder / name)
        (folder / "harness.cpp").write_text(HARNESS)
        (folder / "user/config").mkdir(parents=True)
        cls.flags = ["g++", "-std=c++17", "-O1", "-g", "-Wall", "-Wextra", "-Werror",
                     "-fsanitize=address,undefined", "-fno-sanitize-recover=all", "-pthread",
                     "-DRENEGADE_VITA_DEVELOPMENT_CHECKPOINT=1", "-DRENEGADE_VITA_M00_DEMO=0", "-I", str(folder)]
        subprocess.run([*cls.flags, "-c", str(folder / "harness.cpp"), "-o", str(folder / "harness.o")], check=True)
        cls.binary = cls.build("console_bench.cpp", "bench")

    @classmethod
    def build(cls, source, name):
        subprocess.run([*cls.flags, str(cls.folder / source), str(cls.folder / "harness.o"),
                        "-o", str(cls.folder / name)], check=True)
        return cls.folder / name

    def run_bench(self, mode, request, binary=None, fails=False):
        path = self.folder / "user/config/dev-bench-v1.txt"
        path.unlink(missing_ok=True)
        if request is not None:
            path.write_text(request)
        scratch = self.folder / "user/dev-bench-v1.tmp"
        scratch.unlink(missing_ok=True)  # a wrong version may have left it
        result = subprocess.run([str(binary or self.binary), str(path), mode, str(scratch)],
                                capture_output=True, text=True, timeout=120)
        if fails:
            self.assertNotEqual(result.returncode, 0, "passed with the mistake")
            return result.stderr, path
        self.assertEqual(result.returncode, 0, result.stderr + result.stdout[-2000:])
        return result.stdout, path

    def test_whole_run_gives_everything_back(self):
        text, _ = self.run_bench("all", "RVBN1 all\n")
        run = table.read_bench(text)
        self.assertTrue(run["complete"])
        self.assertEqual(run["groups"], "threads clock sync heap memory copy cache code kernel draw gpu io".split())
        self.assertEqual(run["skipped"], {})
        names = re.findall(r"name=(\S+) unit", text)
        self.assertEqual(len(names), len(set(names)))
        self.assertGreater(len(names), 200)
        for name in ("clock.process_low", "sync.semaphore.core0-2", "sync.mutex.core0-0", "copy.normal_to_vram.256K.dma",
                     "draw.gl.state+attributes+uniform+draw.100", "draw.gxm.all.1", "draw.split.uniform",
                     "gpu.layers.blend4", "io.read_32K", "code.pages.64", "heap.malloc_free.64"):
            self.assertIn(name, run["results"])
        for row in run["results"].values():
            self.assertLessEqual(row["min"], row["median"])
            self.assertLessEqual(row["median"], row["max"])
        log = self.folder / "run.log"
        log.write_text(text)
        output = io.StringIO()
        with contextlib.redirect_stdout(output):
            self.assertEqual(table.bench_report([log, log], None, False), 0)
            self.assertEqual(table.bench_report([log], "draw", False), 0)
        self.assertIn("1.00", output.getvalue())
        self.assertIn("directly through sceGxm", output.getvalue())

    def test_mistakes_are_noticed(self):
        mistakes = [
            ("draw", "	glDisable(GL_TEXTURE_2D);\n	glDisable(GL_BLEND);\n	glDisable(GL_ALPHA_TEST);\n	glDisable(GL_CULL_FACE);\n	glDisable(GL_FOG);\n	glEnable(GL_DEPTH_TEST);\n",
                "	glDisable(GL_BLEND);\n	glDisable(GL_ALPHA_TEST);\n	glDisable(GL_CULL_FACE);\n	glDisable(GL_FOG);\n	glEnable(GL_DEPTH_TEST);\n"),
            ("draw", "		glDeleteBuffers(1, &mesh.indices);\n", ""),
            ("clock", "	if (remove(kRequest) != 0) {", "	if (kRequest == NULL) {"),
            ("copy", "	if (graphics != NULL) vglFree(graphics);\n", ""),
            ("io", "	sceIoRemove(kScratchFile);\n", ""),
            ("cache", "		if (opened >= 0) sceKernelCloseVMDomain();\n", "		(void)opened;\n"),
        ]
        source = (self.folder / "console_bench.cpp").read_text()
        for number, (group, old, new) in enumerate(mistakes):
            with self.subTest(removed=old.strip()):
                self.assertEqual(source.count(old), 1)
                (self.folder / f"wrong{number}.cpp").write_text(source.replace(old, new))
                self.run_bench("part", f"RVBN1 {group}\n", self.build(f"wrong{number}.cpp", f"wrong{number}"), fails=True)
        for group in {row[0] for row in mistakes}:
            self.run_bench("part", f"RVBN1 {group}\n")

    def test_no_request_or_a_wrong_one_does_nothing(self):
        self.assertEqual(self.run_bench("none", None)[0], "console bench host checks passed\n")
        text, path = self.run_bench("bad", "RVBN1 everything\n")
        self.assertIn("request=rejected", text)
        self.assertTrue(path.exists())

    def test_refusals_are_reported_and_survived(self):
        run = table.read_bench(self.run_bench("refuse", "RVBN1 all\n")[0])
        self.assertTrue(run["complete"])
        self.assertTrue({"memory", "draw", "gpu", "io", "cache.sync", "sync.spin.core0-2"} <= set(run["skipped"]))

    def test_mutex_handoffs_survive_late_wakeups(self):
        run = table.read_bench(self.run_bench("late", "RVBN1 sync\n")[0])
        self.assertTrue(run["complete"])
        for name in ("sync.mutex.core0-0", "sync.mutex.core0-2"):
            self.assertIn(name, run["results"], run["skipped"])

    def test_time_limit_ends_the_run(self):
        # Cross the production deadline between groups regardless of host speed.
        run = table.read_bench(self.run_bench("deadline", "RVBN1 all\n")[0])
        self.assertTrue(run["complete"])
        self.assertIn("clock.process_low", run["results"])
        self.assertEqual(set(run["skipped"]), set("sync heap memory copy cache code kernel draw gpu io".split()))
        self.assertEqual({row["skipped"] for row in run["skipped"].values()}, {"time_limit"})

    def test_writes_only_below_user(self):
        self.assertEqual(self.paths, ["ux0:data/renegade/user/config/dev-bench-v1.txt",
                                      "ux0:data/renegade/user/dev-bench-v1.tmp"])
        self.assertNotRegex((DEVELOPER / "console_bench.cpp").read_text(), r"scePower|ChangeThread|SetArmClock")

    def test_both_forms_of_the_kernels_agree(self):
        folder = self.folder / "neon"
        folder.mkdir()
        (folder / "arm_neon.h").write_text(NEON)
        (folder / "kernels.cpp").write_text(KERNELS)
        # No fused operations, as on the Cortex-A9.
        subprocess.run(["g++", "-std=c++17", "-O1", "-ffp-contract=off", "-D__ARM_NEON", "-I", str(folder),
                        "-I", str(DEVELOPER), str(folder / "kernels.cpp"), "-o", str(folder / "kernels")], check=True)
        result = subprocess.run([str(folder / "kernels")], capture_output=True, text=True)
        self.assertEqual(result.returncode, 0, result.stderr)
        # One rounding for product and sum is a different result.
        (folder / "arm_neon.h").write_text(NEON.replace("volatile float p = a.v[i] * f; s.v[i] += p;",
                                                        "s.v[i] = __builtin_fmaf(a.v[i], f, s.v[i]);"))
        subprocess.run(["g++", "-std=c++17", "-O1", "-ffp-contract=off", "-D__ARM_NEON", "-I", str(folder),
                        "-I", str(DEVELOPER), str(folder / "kernels.cpp"), "-o", str(folder / "kernels")], check=True)
        result = subprocess.run([str(folder / "kernels")], capture_output=True, text=True)
        self.assertNotEqual(result.returncode, 0)

    def test_code_block_layout(self):
        """Every jump of the block lands on the start of the line it should."""
        text = re.search(r'__asm__\(R"\((.*?)\)"\);', (DEVELOPER / "console_bench.cpp").read_text(), re.S).group(1)
        out, pages, stack = [], {}, []
        lines = [line.strip() for line in text.splitlines() if line.strip()]

        def expand(at, end, sink):
            while at < end:
                line = lines[at]
                if line.startswith(".rept"):
                    depth, stop = 1, at + 1
                    while depth:
                        depth += lines[stop].startswith(".rept") - (lines[stop] == ".endr")
                        stop += 1
                    for _ in range(int(line.split()[1])):
                        expand(at + 1, stop - 1, sink)
                    at = stop
                    continue
                if not line.startswith(".") and not line.endswith(":"):
                    sink.append(line)
                at += 1
        expand(0, len(lines), out)
        self.assertEqual(len(out), 64 * 1024 + 10)  # two ways out behind the last page
        for index, line in enumerate(out):
            jump = re.match(r"b \. \+ (\d+)$", line)
            if not jump:
                continue
            target = index + int(jump.group(1)) // 4
            page, line_number = divmod(index // 8, 128)
            self.assertEqual(target % 8, 0)
            wanted = {0: page * 128 + 2, 1: (page + 1) * 128 + 1}.get(line_number, index // 8 + 1)
            self.assertEqual(target // 8, wanted)


class Table(unittest.TestCase):
    LOAD = ("x A4 frame-load v1: configured gpu=1 order=0 buffers=3 result=00000000\n"
            "x A4 frame-load v1: window=0 frame=120 frames=120 wall_us=2400000 cpu_busy_us=15000 cpu_max_us=30000 wait_us=1000 wait_max_us=2000 "
            "gpu_busy_us=8000 gpu_max_us=9000 gpu_frames=119 scenes=240 missed_vblanks=3 max_vblanks=2 late_cpu=2 late_gpu=0 late_both=0 "
            "late_other=1 shown_early=4 early_max_us=700 untimed=0 wait_errors=0 stalls=0 stall_max_us=0 order=0\n"
            "x A4 thread-load v1: window=0 wall_us=2400000 idle_us=9/9/9/9 run_us: game=99\n"
            "x A4 thread-load v1: window=1 wall_us=2000000 idle_us=500000/1000000/1900000/0 run_us: game=1500000 audio#1=900000\n")

    def test_load_table(self):
        with tempfile.TemporaryDirectory() as folder:
            log = Path(folder) / "a.log"
            log.write_text(self.LOAD + self.LOAD.replace("window=0 frame=120", "window=1 frame=240"))
            output = io.StringIO()
            with contextlib.redirect_stdout(output):
                self.assertEqual(table.load_report([log], False), 0)
        text = output.getvalue()
        self.assertIn("core 0 75 %, core 1 50 %, core 2 5 %", text)
        self.assertRegex(text, r"game +25\.00 ms per frame +75\.0 %")
        self.assertRegex(text, r"0 +120 +15\.0 +30\.0 +1\.0 +8\.0 +9\.0 +3 +2 +0 +0 +1 +4 +0\.7 +0")

    def test_interrupted_run_names_its_group(self):
        text = ("A4 bench v1: begin=1 groups=FFF limit_us=20000000\nA4 bench v1: group=copy at_us=5\n"
                "A4 bench v1: name=copy.a.1K.dma unit=ns per=copy min=100 median=200 max=300 reps=8 ops=64 bytes=1024\n")
        run = table.read_bench(text)
        self.assertFalse(run["complete"])
        self.assertEqual(run["groups"][-1], "copy")
        self.assertEqual(table.rate(run["results"]["copy.a.1K.dma"]), "5120")


if __name__ == "__main__":
    unittest.main()

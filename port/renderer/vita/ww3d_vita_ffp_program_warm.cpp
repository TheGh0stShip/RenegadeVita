#include "ww3d_vita_ffp_program_warm.h"
#include "ww3d_vita_ffp_program_keys.h"
#include "ww3d_vita_ffp_program_pack.h"
#include "ww3d_vita_ffp_program_select.h"

#if defined(__vita__)
#include "vita_runtime_log.h"

#include <psp2/gxm.h>
#include <psp2/io/fcntl.h>
#include <psp2/io/stat.h>
#include <psp2/kernel/processmgr.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

// Renegade extensions from vitagl-ffp-program-cache.patch and
// vitagl-ffp-program-set.patch.
extern "C" const char *vglRenegadeGetFfpCacheTag(void);
extern "C" const char *vglRenegadeGetFfpCachePath(void);
extern "C" uint32_t vglRenegadeGetFfpStats(uint32_t *out, uint32_t max_count);
// From vitagl-purge-lists.patch: swaps, most elements marked in one frame,
// elements dropped, then swaps by the number of unfinished collector cycles.
extern "C" uint32_t vglRenegadeGetPurgeStats(uint32_t *out, uint32_t max_count);
extern "C" void vglRenegadeGetFfpKeys(uint32_t *vert, int max_vert, int *n_vert,
	uint32_t *frag, int max_frag, int *n_frag);
extern "C" void vglRenegadePrewarmFfpPrograms(const uint32_t *vert, int n_vert,
	const uint32_t *frag, int n_frag, int *vert_loaded, int *frag_loaded);
extern "C" int vglRenegadePrewarmFfpLinks(const uint32_t *links, int n_links);
extern "C" void vglRenegadeSetFfpProgramSource(const void *(*source)(int, uint32_t, uint32_t, uint32_t));
extern "C" uint32_t vglRenegadeTakeFfpEvents(uint32_t *out, uint32_t max_events);
extern "C" uint32_t vglRenegadeCompileFfpProgram(int fragment, uint32_t mask,
	uint32_t combiner_low, uint32_t combiner_high, void **out);
extern "C" void vglFree(void *addr);

namespace RenegadeVitaFfpProgramWarm {
namespace {

using namespace RenegadeVitaFfpProgramKeys;

// vitaGL's RAM program cache holds at most this many programs of each kind.
enum {
	kResidentVertexCapacity = 256,
	kResidentFragmentCapacity = 1536,
	kMaxWindowLines = 600,
	kMaxFirstUseLines = 400,
	kEvents = 64,
	kEventWords = 6
};
// vitaGL's RENEGADE_FFP_EVENT_* values.
enum { EVENT_PACK, EVENT_STORAGE, EVENT_COMPILE, EVENT_LINK, EVENT_KINDS };

KeySet g_record;
// Set once vglInit has configured the cache path (Prewarm_From_Record runs
// right after it); recording before that would bind the wrong directory.
bool g_cache_configured = false;
bool g_record_loaded = false;
char g_file_buffer[kMaxFileBytes];
uint32_t g_resident_vertex[kResidentVertexCapacity];
uint32_t g_resident_fragment[kResidentFragmentCapacity * 3];
uint32_t g_previous[STAT_COUNT];
unsigned g_windows = 0U;
unsigned g_window_lines = 0U;
unsigned g_first_use_lines = 0U;
char g_level[32] = "menu";
bool g_playing = false;
bool g_unpacked = false;
unsigned g_frame = 0U;
struct FirstUseAccount {
	unsigned count[EVENT_KINDS];
	uint32_t total_us[EVENT_KINDS];
	uint32_t max_us[EVENT_KINDS];
};
FirstUseAccount g_account = {}; // of play only

bool Key_File_Path(char *path, size_t capacity, const char *leaf)
{
	const int written = snprintf(path, capacity, "%s/%s", vglRenegadeGetFfpCachePath(), leaf);
	return written > 0 && static_cast<size_t>(written) < capacity;
}

const void *Pack_Source(int fragment, uint32_t mask, uint32_t low, uint32_t high)
{
	return RenegadeVitaFfpProgramPack::Find(fragment != 0, mask, low, high);
}

// Creates the likely programs of the pack, then their blended variants.
void Prewarm_Pack()
{
	using namespace RenegadeVitaFfpProgramPack;
	const uint64_t started_us = sceKernelGetProcessTimeWide();
	unsigned count = 0U;
	unsigned likely = 0U;
	const Entry *entries = Entries(count, likely);
	int vertex_loaded = 0;
	int fragment_loaded = 0;
	for (unsigned index = 0U; index < likely; ++index) {
		const Entry &entry = entries[index];
		const uint32_t key[3] = { entry.mask, entry.combiner_low, entry.combiner_high };
		const bool vertex = Is_Vertex(entry);
		int vertices = 0;
		int fragments = 0;
		vglRenegadePrewarmFfpPrograms(key, vertex ? 1 : 0, key, vertex ? 0 : 1,
			&vertices, &fragments);
		vertex_loaded += vertices;
		fragment_loaded += fragments;
	}
	const uint64_t programs_us = sceKernelGetProcessTimeWide() - started_us;
	unsigned link_count = 0U;
	const Link *links = Links(link_count);
	int linked = 0;
	for (unsigned index = 0U; index < link_count; ++index) {
		if (links[index].entry >= count) continue;
		const Entry &entry = entries[links[index].entry];
		const uint32_t link[5] = { links[index].vertex, entry.mask, entry.combiner_low,
			entry.combiner_high, links[index].blend };
		linked += vglRenegadePrewarmFfpLinks(link, 1);
	}
	const Statistics pack = Get_Statistics();
	Vita_Append_A22_Runtime_Breadcrumb("ffp-program-cache",
		"pack: version=1 programs=%u likely=%u loaded=%d/%d links=%u linked=%d packed_bytes=%u open_bytes=%u blocks=%u/%u failures=%u programs_us=%llu links_us=%llu",
		pack.entries, likely, vertex_loaded, fragment_loaded, link_count, linked,
		pack.packed_bytes, pack.bytes_open, pack.blocks_open, pack.blocks, pack.failures,
		static_cast<unsigned long long>(programs_us),
		static_cast<unsigned long long>(sceKernelGetProcessTimeWide() - started_us - programs_us));
}

bool Read_Prewarm_Enabled()
{
	bool enabled = true;
	FILE *file = fopen("ux0:data/renegade/user/config/ffp-prewarm-v1.flag", "rb");
	if (file != NULL) {
		char value[9] = {};
		const size_t size = fread(value, 1U, sizeof(value), file);
		const bool read_ok = !ferror(file);
		fclose(file);
		if (read_ok && size == 8U && memcmp(value, "RVPW1 ", 6U) == 0 &&
			value[7] == '\n' && (value[6] == '0' || value[6] == '1')) {
			enabled = value[6] == '1';
		}
	}
	return enabled;
}

// Reads and validates the record once per process. A missing, stale-tag or
// damaged file yields an empty record that the next save replaces.
const char *Load_Record()
{
	if (g_record_loaded) return "cached";
	g_record_loaded = true;
	Clear(g_record);
	char path[256];
	if (!Key_File_Path(path, sizeof(path), "program-keys.txt")) return "program-key-path-too-long";
	const SceUID file = sceIoOpen(path, SCE_O_RDONLY, 0);
	if (file < 0) return "absent";
	const SceOff end = sceIoLseek(file, 0, SCE_SEEK_END);
	const char *status = "rejected";
	if (end > 0 && end <= static_cast<SceOff>(kMaxFileBytes) &&
		sceIoLseek(file, 0, SCE_SEEK_SET) == 0) {
		const unsigned size = static_cast<unsigned>(end);
		if (sceIoRead(file, g_file_buffer, size) == static_cast<int>(size) &&
			Parse(g_file_buffer, size, vglRenegadeGetFfpCacheTag(), g_record)) {
			status = "valid";
		}
	}
	sceIoClose(file);
	return status;
}

// Writes the record to a temporary file, then replaces the previous one.
int Write_Record(unsigned &bytes)
{
	bytes = 0U;
	const size_t size = Serialize(g_record, vglRenegadeGetFfpCacheTag(),
		g_file_buffer, sizeof(g_file_buffer));
	if (size == 0U) return -1;
	char path[256];
	char temporary[256];
	if (!Key_File_Path(path, sizeof(path), "program-keys.txt") ||
		!Key_File_Path(temporary, sizeof(temporary), "program-keys.tmp")) return -2;
	const SceUID file = sceIoOpen(temporary, SCE_O_WRONLY | SCE_O_CREAT | SCE_O_TRUNC, 0777);
	if (file < 0) return file;
	const int written = sceIoWrite(file, g_file_buffer, size);
	const int closed = sceIoClose(file);
	if (written != static_cast<int>(size) || closed < 0) {
		sceIoRemove(temporary);
		return written < 0 ? written : -3;
	}
	sceIoRemove(path);
	const int renamed = sceIoRename(temporary, path);
	if (renamed < 0) return renamed;
	bytes = static_cast<unsigned>(size);
	return 0;
}

int Drop_Packed(uint32_t *keys, int count, bool fragment)
{
	const int words = fragment ? 3 : 1;
	int kept = 0;
	for (int index = 0; index < count; ++index) {
		const uint32_t *key = keys + index * words;
		if (RenegadeVitaFfpProgramPack::Find(fragment, key[0], fragment ? key[1] : 0U,
			fragment ? key[2] : 0U) != NULL) continue;
		memmove(keys + kept * words, key, words * sizeof(*keys));
		++kept;
	}
	return kept;
}

void Report_First_Uses()
{
	uint32_t events[kEvents][kEventWords];
	const uint32_t count = vglRenegadeTakeFfpEvents(&events[0][0], kEvents);
	static const char *const names[EVENT_KINDS] = { "pack", "storage", "compile", "link" };
	for (uint32_t index = 0U; index < count; ++index) {
		const uint32_t *event = events[index];
		const unsigned kind = event[0] & 0xffU;
		if (kind >= EVENT_KINDS) continue;
		if (g_playing) {
			++g_account.count[kind];
			g_account.total_us[kind] += event[5];
			if (event[5] > g_account.max_us[kind]) g_account.max_us[kind] = event[5];
		}
		// What costs a stall is always written; the cheap kinds share a limit.
		const bool late = kind == EVENT_COMPILE || kind == EVENT_STORAGE;
		if (!late && g_first_use_lines >= kMaxFirstUseLines) continue;
		if (!late) ++g_first_use_lines;
		Vita_Append_A22_Runtime_Breadcrumb("ffp-program-cache",
			"first-use: version=1 kind=%s phase=%s level=%s frame=%u stage=%c key=%08X:%08X:%08X blend=%08X us=%u",
			names[kind], g_playing ? "play" : "load", g_level, g_frame,
			(event[0] >> 8U) != 0U ? 'f' : 'v', event[1], event[2], event[3], event[4], event[5]);
	}
}

void Unpack_Rest()
{
	const RenegadeVitaFfpProgramPack::Statistics before = RenegadeVitaFfpProgramPack::Get_Statistics();
	if (g_unpacked || before.blocks_open == before.blocks) return;
	g_unpacked = true;
	const uint64_t started_us = sceKernelGetProcessTimeWide();
	const bool complete = RenegadeVitaFfpProgramPack::Unpack_All();
	const RenegadeVitaFfpProgramPack::Statistics after = RenegadeVitaFfpProgramPack::Get_Statistics();
	Vita_Append_A22_Runtime_Breadcrumb("ffp-program-cache",
		"unpack: version=1 complete=%d blocks=%u/%u open_bytes=%u failures=%u elapsed_us=%llu",
		complete ? 1 : 0, after.blocks_open, after.blocks, after.bytes_open, after.failures,
		static_cast<unsigned long long>(sceKernelGetProcessTimeWide() - started_us));
}

void Close_Account(const char *owner)
{
	Report_First_Uses();
	if (!g_playing) return;
	Vita_Append_A22_Runtime_Breadcrumb("ffp-program-cache",
		"first-use total: version=1 level=%s owner=%s compile=%u storage=%u pack=%u link=%u compile_us=%u storage_us=%u pack_us=%u link_us=%u link_max_us=%u",
		g_level, owner != NULL ? owner : "(none)", g_account.count[EVENT_COMPILE],
		g_account.count[EVENT_STORAGE], g_account.count[EVENT_PACK], g_account.count[EVENT_LINK],
		g_account.total_us[EVENT_COMPILE], g_account.total_us[EVENT_STORAGE],
		g_account.total_us[EVENT_PACK], g_account.total_us[EVENT_LINK],
		g_account.max_us[EVENT_LINK]);
	memset(&g_account, 0, sizeof(g_account));
	g_playing = false;
	g_first_use_lines = 0U;
}

#if RENEGADE_VITA_DEVELOPMENT_CHECKPOINT
// "RVFB1 <step>\n" in ffp-batch-v1.txt compiles every <step>th program of the
// whole set once, one per frame, compares it with the pack and leaves a
// receipt. Programs that differ or that the pack lacks are written next to it.
#define RENEGADE_FFP_BATCH_ROOT "ux0:data/renegade/user/ffp-batch"
struct Batch {
	FILE *receipt;
	unsigned step;
	unsigned next;
	unsigned same;
	unsigned different;
	unsigned added;
	unsigned failed;
	uint64_t started_us;
	uint64_t compile_us;
};
Batch g_batch = {};

void Begin_Batch()
{
	static const char request[] = "ux0:data/renegade/user/config/ffp-batch-v1.txt";
	FILE *file = fopen(request, "rb");
	if (file == NULL) return;
	unsigned step = 0U;
	char end = 0;
	const bool valid = fscanf(file, "RVFB1 %4u%c", &step, &end) == 2 && end == '\n' && step != 0U;
	fclose(file);
	// One request, one run: a console that restarts goes on as usual.
	sceIoRemove(request);
	if (!valid) return;
	sceIoMkdir(RENEGADE_FFP_BATCH_ROOT, 0777);
	sceIoMkdir(RENEGADE_FFP_BATCH_ROOT "/v", 0777);
	sceIoMkdir(RENEGADE_FFP_BATCH_ROOT "/f", 0777);
	g_batch.receipt = fopen(RENEGADE_FFP_BATCH_ROOT "/receipt.txt", "wb");
	if (g_batch.receipt == NULL) return;
	g_batch.step = step;
	g_batch.started_us = sceKernelGetProcessTimeWide();
	fprintf(g_batch.receipt, "renegade-ffp-batch 1\ntag %s\nstep %u\n",
		vglRenegadeGetFfpCacheTag(), step);
	Vita_Append_A22_Runtime_Breadcrumb("ffp-program-cache",
		"batch: version=1 state=begin step=%u programs=%u", step,
		static_cast<unsigned>(RenegadeVitaFfpProgramSelect::kPrograms) / step);
}

// As in pack_ffp_programs.py, the GXP header length rounds up to a whole
// word. Extra alignment padding between packed programs is not file data.
bool Matches_Program_Size(const void *program, uint32_t size)
{
	if (program == NULL || size < 128U || size > 8192U || memcmp(program, "GXP\0", 4U) != 0)
		return false;
	uint32_t length;
	memcpy(&length, static_cast<const unsigned char *>(program) + 8U, sizeof(length));
	return size == ((length + 3U) & ~3U);
}

void Batch_Program(bool fragment, uint32_t mask, uint32_t low, uint32_t high)
{
	void *program = NULL;
	const uint64_t started_us = sceKernelGetProcessTimeWide();
	const uint32_t size = vglRenegadeCompileFfpProgram(fragment ? 1 : 0, mask, low, high, &program);
	const uint64_t elapsed_us = sceKernelGetProcessTimeWide() - started_us;
	g_batch.compile_us += elapsed_us;
	const char *result = "failed";
	if (!Matches_Program_Size(program, size)) ++g_batch.failed;
	else {
		const void *packed = RenegadeVitaFfpProgramPack::Find(fragment, mask, low, high);
		if (Matches_Program_Size(packed, size) && memcmp(packed, program, size) == 0) {
			result = "same";
			++g_batch.same;
		} else {
			char path[128];
			if (fragment) snprintf(path, sizeof(path), RENEGADE_FFP_BATCH_ROOT "/f/%08X-%08X%08X.gxp", mask, high, low);
			else snprintf(path, sizeof(path), RENEGADE_FFP_BATCH_ROOT "/v/%08X-0.gxp", mask);
			FILE *file = fopen(path, "wb");
			bool written = false;
			if (file != NULL) {
				written = fwrite(program, 1U, size, file) == size;
				if (fclose(file) != 0) written = false;
				if (!written) sceIoRemove(path);
			}
			if (written) {
				result = packed != NULL ? "different" : "added";
				++(packed != NULL ? g_batch.different : g_batch.added);
			} else {
				result = "unwritten";
				++g_batch.failed;
			}
		}
	}
	if (program != NULL) vglFree(program);
	fprintf(g_batch.receipt, "%c %08X %08X %08X size=%u us=%llu %s\n", fragment ? 'f' : 'v',
		mask, low, high, size, static_cast<unsigned long long>(elapsed_us), result);
}

void Step_Batch()
{
	using namespace RenegadeVitaFfpProgramSelect;
	if (g_batch.receipt == NULL) return;
	if (g_batch.next < kPrograms) {
		const ProgramKey key = Select(Program_Inputs(g_batch.next));
		// The first inputs of each texture count carry the vertex programs.
		static uint32_t vertex_done[kVertexPrograms];
		static unsigned vertex_count = 0U;
		bool known = false;
		for (unsigned index = 0U; index < vertex_count; ++index)
			known = known || vertex_done[index] == key.vertex;
		if (!known && vertex_count < kVertexPrograms) {
			vertex_done[vertex_count++] = key.vertex;
			Batch_Program(false, key.vertex, 0U, 0U);
		}
		Batch_Program(true, key.fragment.mask, key.fragment.combiner_low,
			key.fragment.combiner_high);
		g_batch.next += g_batch.step;
		return;
	}
	const unsigned long long elapsed_ms =
		(sceKernelGetProcessTimeWide() - g_batch.started_us) / 1000ULL;
	fprintf(g_batch.receipt, "end same=%u different=%u added=%u failed=%u compile_ms=%llu elapsed_ms=%llu\n",
		g_batch.same, g_batch.different, g_batch.added, g_batch.failed,
		static_cast<unsigned long long>(g_batch.compile_us / 1000ULL), elapsed_ms);
	fclose(g_batch.receipt);
	g_batch.receipt = NULL;
	Vita_Append_A22_Runtime_Breadcrumb("ffp-program-cache",
		"batch: version=1 state=end same=%u different=%u added=%u failed=%u compile_ms=%llu elapsed_ms=%llu",
		g_batch.same, g_batch.different, g_batch.added, g_batch.failed,
		static_cast<unsigned long long>(g_batch.compile_us / 1000ULL), elapsed_ms);
}
#else
void Begin_Batch() {}
void Step_Batch() {}
#endif

unsigned Delta(const uint32_t *now, Stat stat)
{
	return now[stat] - g_previous[stat];
}

} // namespace

void Prewarm_From_Record(const char *owner)
{
	const uint64_t started_us = sceKernelGetProcessTimeWide();
	g_cache_configured = true;
	const char *status = Load_Record();
	const bool enabled = Read_Prewarm_Enabled();
	const bool pack_open = RenegadeVitaFfpProgramPack::Open(vglRenegadeGetFfpCacheTag());
	if (pack_open) {
		vglRenegadeSetFfpProgramSource(Pack_Source);
		if (enabled) Prewarm_Pack();
	} else {
		vglRenegadeSetFfpProgramSource(NULL);
	}
	const KeySet &keys = g_record;
	int vertex_loaded = 0;
	int fragment_loaded = 0;
	if (enabled && (keys.vertex_count != 0U || keys.fragment_count != 0U)) {
		uint32_t fragment[kMaxFragmentKeys * 3];
		for (unsigned i = 0U; i < keys.fragment_count; ++i) {
			fragment[i * 3U + 0U] = keys.fragment[i].mask;
			fragment[i * 3U + 1U] = keys.fragment[i].combiner_low;
			fragment[i * 3U + 2U] = keys.fragment[i].combiner_high;
		}
		vglRenegadePrewarmFfpPrograms(keys.vertex, static_cast<int>(keys.vertex_count),
			fragment, static_cast<int>(keys.fragment_count), &vertex_loaded, &fragment_loaded);
	}
	uint32_t stats[STAT_COUNT] = {};
	vglRenegadeGetFfpStats(stats, STAT_COUNT);
	// Gameplay windows report only first-use work after this boot pre-warm.
	memcpy(g_previous, stats, sizeof(g_previous));
	Vita_Append_A22_Runtime_Breadcrumb("ffp-program-cache",
		"prewarm: version=1 owner=%s enabled=%d path=%s tag=%s record=%s keys=%u/%u loaded=%d/%d bytes=%u disk_us=%u rejects=%u elapsed_us=%llu pack=%d",
		owner != NULL ? owner : "(none)", enabled ? 1 : 0, vglRenegadeGetFfpCachePath(),
		vglRenegadeGetFfpCacheTag(), status, keys.vertex_count, keys.fragment_count,
		vertex_loaded, fragment_loaded, stats[STAT_PREWARM_BYTES], stats[STAT_DISK_US],
		stats[STAT_DISK_REJECTS],
		static_cast<unsigned long long>(sceKernelGetProcessTimeWide() - started_us),
		pack_open ? 1 : 0);
	Begin_Batch();
}

void Record_Resident_Keys(const char *owner)
{
	if (!g_cache_configured) return;
	Close_Account(owner);
	if (owner != NULL && strcmp(owner, "level-prepare") == 0) Unpack_Rest();
	const uint64_t started_us = sceKernelGetProcessTimeWide();
	const char *status = Load_Record();
	int vertex_count = 0;
	int fragment_count = 0;
	vglRenegadeGetFfpKeys(g_resident_vertex, kResidentVertexCapacity, &vertex_count,
		g_resident_fragment, kResidentFragmentCapacity, &fragment_count);
	// Programs of the pack need no record; what is left was built or loaded.
	vertex_count = Drop_Packed(g_resident_vertex, vertex_count, false);
	fragment_count = Drop_Packed(g_resident_fragment, fragment_count, true);
	const unsigned added = Merge(g_record, g_resident_vertex, static_cast<unsigned>(vertex_count),
		g_resident_fragment, static_cast<unsigned>(fragment_count));
	if (added == 0U) return;
	unsigned bytes = 0U;
	const int result = Write_Record(bytes);
	Vita_Append_A22_Runtime_Breadcrumb("ffp-program-cache",
		"record: version=1 owner=%s previous=%s resident=%d/%d added=%u keys=%u/%u bytes=%u rc=%08X elapsed_us=%llu",
		owner != NULL ? owner : "(none)", status, vertex_count, fragment_count, added,
		g_record.vertex_count, g_record.fragment_count, bytes, static_cast<unsigned>(result),
		static_cast<unsigned long long>(sceKernelGetProcessTimeWide() - started_us));
}

void Level_Ready(const char *label)
{
	Report_First_Uses(); // still the loading screen's
	snprintf(g_level, sizeof(g_level), "%s", label != NULL ? label : "(none)");
	g_playing = true;
}

void End_Frame(unsigned frame)
{
	g_frame = frame;
	Report_First_Uses();
	Step_Batch();
}

void Sample_Window(unsigned frame)
{
	uint32_t now[STAT_COUNT] = {};
	if (vglRenegadeGetFfpStats(now, STAT_COUNT) != STAT_COUNT) return;
	++g_windows;
	const unsigned first_use = Delta(now, STAT_VERT_COMPILES) + Delta(now, STAT_FRAG_COMPILES) +
		Delta(now, STAT_VERT_DISK_LOADS) + Delta(now, STAT_FRAG_DISK_LOADS) +
		Delta(now, STAT_DISK_REJECTS) + Delta(now, STAT_LINK_FAILURES);
	// First-use windows always; otherwise a steady-state sample every tenth
	// window for the per-draw key-change and re-patch rates.
	// Include the first window after the renderer frame counter restarts.
	// An explicitly warm window is distinguishable from a missing sample.
	if ((frame == 120U || first_use != 0U || g_windows % 10U == 1U) && g_window_lines < kMaxWindowLines) {
		++g_window_lines;
		const unsigned compile_us = Delta(now, STAT_COMPILE_US);
		const unsigned disk_us = Delta(now, STAT_DISK_US);
		Vita_Append_A22_Runtime_Breadcrumb("ffp-program-cache",
			"window: version=1 frame=%u window=120 compiles=%u/%u compile_ms=%u.%03u disk_loads=%u/%u disk_ms=%u.%03u rejects=%u mask_changes=%u repatches=%u/%u resident=%u/%u total_compiles=%u total_compile_ms=%u max_compile_ms=%u.%03u pack=%u/%u links=%u/%u link_us=%u link_max_us=%u link_failures=%u events_lost=%u",
			frame, Delta(now, STAT_VERT_COMPILES), Delta(now, STAT_FRAG_COMPILES),
			compile_us / 1000U, compile_us % 1000U,
			Delta(now, STAT_VERT_DISK_LOADS), Delta(now, STAT_FRAG_DISK_LOADS),
			disk_us / 1000U, disk_us % 1000U, Delta(now, STAT_DISK_REJECTS),
			Delta(now, STAT_MASK_CHANGES), Delta(now, STAT_VERT_REPATCHES),
			Delta(now, STAT_FRAG_REPATCHES), now[STAT_VERT_CACHE_SIZE], now[STAT_FRAG_CACHE_SIZE],
			now[STAT_VERT_COMPILES] + now[STAT_FRAG_COMPILES], now[STAT_COMPILE_US] / 1000U,
			now[STAT_COMPILE_MAX_US] / 1000U, now[STAT_COMPILE_MAX_US] % 1000U,
			Delta(now, STAT_VERT_BUILTIN), Delta(now, STAT_FRAG_BUILTIN),
			Delta(now, STAT_VERT_LINKS), Delta(now, STAT_FRAG_LINKS),
			Delta(now, STAT_LINK_US), now[STAT_LINK_MAX_US],
			Delta(now, STAT_LINK_FAILURES), Delta(now, STAT_EVENTS_LOST));
		uint32_t purge[8] = {};
		vglRenegadeGetPurgeStats(purge, 8U);
		Vita_Append_A22_Runtime_Breadcrumb("purge-lists",
			"window: version=1 frame=%u swaps=%u most_in_frame=%u dropped=%u unfinished_cycles_0_to_4=%u/%u/%u/%u/%u",
			frame, purge[0], purge[1], purge[2], purge[3], purge[4], purge[5], purge[6], purge[7]);
	}
	memcpy(g_previous, now, sizeof(g_previous));
}

} // namespace RenegadeVitaFfpProgramWarm
#endif

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita

// Host harness for vitagl-ffp-program-cache.patch and
// vitagl-ffp-program-set.patch. The test driver extracts the patched ffp.c
// cache types, program sources, link memo, key export and pre-warm into
// ffp_extract.inc; this file supplies minimal GXM, compiler and IO mocks.
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define VGL_GIT_HASH "6e7fe40"
#define FFP_SHADER_CACHE_MAGIC 28
#define WVP_ON_GPU 0
#define RENEGADE_VGL_FFP_CACHE_DIGEST "0123456789ab"
enum { VERTEX_UNIFORMS_NUM = 20, FRAGMENT_UNIFORMS_NUM = 24, FFP_ATTRIBS_NUM = 8, FFP_VERTEX_ATTRIBS_NUM = 8 };
typedef unsigned char GLboolean;
#define GL_TRUE 1
#define GL_FALSE 0
typedef int SceUID;
typedef long long SceOff;
typedef unsigned int SceGxmShaderPatcherId;
typedef struct SceGxmProgram SceGxmProgram;
#define SCE_O_RDONLY 1
#define SCE_O_WRONLY 2
#define SCE_O_CREAT 4
#define SCE_O_TRUNC 8
#define SCE_SEEK_SET 0
#define SCE_SEEK_END 2

// In-memory files.
#define MAX_FILES 32
static struct { char name[256]; unsigned char *data; unsigned size; } files[MAX_FILES];
static int file_count;
static struct { int file; SceOff pos; int used; } fds[8];
static int opens, closes;

static void put_file(const char *name, const void *data, unsigned size)
{
	snprintf(files[file_count].name, sizeof(files[file_count].name), "%s", name);
	files[file_count].data = malloc(size ? size : 1);
	memcpy(files[file_count].data, data, size);
	files[file_count].size = size;
	file_count++;
}

static SceUID sceIoOpen(const char *name, int flags, int mode)
{
	(void)mode;
	if (flags & SCE_O_CREAT) {
		int i = 0;
		while (i < file_count && strcmp(files[i].name, name) != 0) i++;
		if (i == file_count) put_file(name, "", 0);
		files[i].size = 0;
	}
	for (int i = 0; i < file_count; i++) {
		if (strcmp(files[i].name, name) == 0) {
			for (int fd = 0; fd < 8; fd++) {
				if (!fds[fd].used) {
					fds[fd].used = 1; fds[fd].file = i; fds[fd].pos = 0;
					opens++;
					return fd;
				}
			}
		}
	}
	return -1;
}
static SceOff sceIoLseek(SceUID fd, SceOff off, int whence)
{
	fds[fd].pos = whence == SCE_SEEK_END ? (SceOff)files[fds[fd].file].size + off : off;
	return fds[fd].pos;
}
static int sceIoRead(SceUID fd, void *out, unsigned size)
{
	unsigned avail = files[fds[fd].file].size - (unsigned)fds[fd].pos;
	unsigned n = size < avail ? size : avail;
	memcpy(out, files[fds[fd].file].data + fds[fd].pos, n);
	fds[fd].pos += n;
	return (int)n;
}
static int sceIoWrite(SceUID fd, const void *data, unsigned size)
{
	if (fd < 0) return -1;
	free(files[fds[fd].file].data);
	files[fds[fd].file].data = malloc(size);
	memcpy(files[fds[fd].file].data, data, size);
	files[fds[fd].file].size = size;
	return (int)size;
}
static int sceIoClose(SceUID fd) { if (fd < 0) return -1; fds[fd].used = 0; closes++; return 0; }

// GXP header: "GXP\0", version bytes, u32 total size at offset 8.
static int sceGxmProgramCheck(const SceGxmProgram *p) { return memcmp(p, "GXP\0", 4) == 0 ? 0 : -1; }
static unsigned sceGxmProgramGetSize(const SceGxmProgram *p) { uint32_t s; memcpy(&s, (const char *)p + 8, 4); return s; }
static unsigned sceGxmProgramGetDefaultUniformBufferSize(const SceGxmProgram *p) { (void)p; return 32; }
static void *gxm_shader_patcher;
static unsigned next_id = 100;
static int register_fail_on;
static int sceGxmShaderPatcherRegisterProgram(void *patcher, const SceGxmProgram *p, SceGxmShaderPatcherId *id)
{
	(void)patcher; (void)p;
	if (register_fail_on && next_id == (unsigned)register_fail_on) { next_id++; return -1; }
	*id = next_id++;
	return 0;
}
static unsigned unregistered;
static int sceGxmShaderPatcherForceUnregisterProgram(void *patcher, SceGxmShaderPatcherId id)
{
	(void)patcher; (void)id;
	unregistered++;
	return 0;
}
// The patcher: every call creates another program, so a repeated one shows.
typedef struct SceGxmFragmentProgram SceGxmFragmentProgram;
typedef struct SceGxmVertexProgram SceGxmVertexProgram;
typedef struct { uint16_t streamIndex, offset; uint8_t format, componentCount; uint16_t regIndex; } SceGxmVertexAttribute;
typedef struct { uint16_t stride, indexSource; } SceGxmVertexStream;
typedef struct { uint32_t bits; } SceGxmBlendInfo;
typedef union { SceGxmBlendInfo info; uint32_t raw; } blend_config;
enum { SCE_GXM_OUTPUT_REGISTER_FORMAT_UCHAR4 };
static int msaa_mode = 2;
static uintptr_t fragment_links, vertex_links;
static int patcher_error;
static int sceGxmShaderPatcherCreateFragmentProgram(void *patcher, SceGxmShaderPatcherId id, int format,
	int msaa, const SceGxmBlendInfo *blend, const SceGxmProgram *vertex, SceGxmFragmentProgram **out)
{
	(void)patcher; (void)id; (void)format; (void)blend; (void)vertex;
	if (patcher_error || msaa != msaa_mode) return -1;
	*out = (SceGxmFragmentProgram *)(0x10000 + ++fragment_links);
	return 0;
}
static int sceGxmShaderPatcherCreateVertexProgram(void *patcher, SceGxmShaderPatcherId id,
	const SceGxmVertexAttribute *attrs, unsigned n_attrs, const SceGxmVertexStream *streams,
	unsigned n_streams, SceGxmVertexProgram **out)
{
	(void)patcher; (void)id; (void)attrs; (void)streams;
	if (patcher_error || n_attrs != n_streams) return -1;
	*out = (SceGxmVertexProgram *)(0x20000 + ++vertex_links);
	return 0;
}
#define sceClibMemset memset
#define sceClibMemcpy memcpy
#define sceClibMemcmp memcmp
#define vgl_fast_memcpy memcpy
static uint32_t fake_time;
static uint32_t sceKernelGetProcessTimeLow(void) { return fake_time += 7; }
static long live_allocations;
static void *vglMalloc(unsigned size) { live_allocations++; return malloc(size ? size : 1); }
static void vgl_free(void *p) { live_allocations--; free(p); }

// Globals the patched code saves/restores and the uniform reloaders set.
static SceGxmProgram *ffp_vertex_program, *ffp_fragment_program;
static int *ffp_vertex_params, *ffp_vertex_attribs, *ffp_fragment_params;
static SceGxmProgram *reloaded_vertex, *reloaded_fragment;
static void reload_vertex_uniforms_and_attributes(int *params, int *attribs)
{
	reloaded_vertex = ffp_vertex_program;
	params[0] = 1;
	ffp_vertex_params = params;
	ffp_vertex_attribs = attribs;
}
static void reload_fragment_uniforms(int *params)
{
	reloaded_fragment = ffp_fragment_program;
	params[0] = 2;
	ffp_fragment_params = params;
}

#include "source/ffp_program_text.h"

// The runtime compiler.
typedef enum { SHARK_VERTEX_SHADER, SHARK_FRAGMENT_SHADER } shark_type;
static const int compiler_opts = 3, compiler_fastmath = 1, compiler_fastprecision = 0, compiler_fastint = 1;
static GLboolean is_shark_online;
static int compiler_missing;
static unsigned compiles, starts;
static char compiled_text[FFP_PROGRAM_TEXT_SIZE];
static shark_type compiled_type;
static unsigned char compiled_gxp[44];
static GLboolean start_shader_compiler(void)
{
	starts++;
	is_shark_online = !compiler_missing;
	return is_shark_online;
}
static SceGxmProgram *shark_compile_shader_extended(const char *text, uint32_t *size, shark_type type,
	int opt, int fastmath, int fastprecision, int fastint)
{
	if (opt != 3 || !fastmath || fastprecision || !fastint || *size != strlen(text)) return NULL;
	compiles++;
	compiled_type = type;
	memcpy(compiled_text, text, *size + 1);
	const uint32_t bytes = sizeof(compiled_gxp);
	memset(compiled_gxp, 0xC0 + (int)compiles, bytes);
	memcpy(compiled_gxp, "GXP\0", 4);
	memcpy(compiled_gxp + 8, &bytes, 4);
	*size = bytes;
	return (SceGxmProgram *)compiled_gxp;
}
static void shark_clear_output(void) {}

#include "ffp_extract.inc"

static int failures;
#define CHECK(x) do { if (!(x)) { fprintf(stderr, "%s:%d CHECK(%s)\n", __FILE__, __LINE__, #x); failures++; } } while (0)

static unsigned make_gxp(void *buffer, unsigned size, unsigned header_size, unsigned char fill)
{
	unsigned char *out = buffer;
	memset(out, fill, size);
	memcpy(out, "GXP\0", 4);
	memcpy(out + 8, &header_size, 4);
	return size;
}

static _Alignas(16) unsigned char shipped_vertex[40], shipped_fragment[40];
static int asked;
static const void *shipped(int fragment, uint32_t mask, uint32_t low, uint32_t high)
{
	asked++;
	if (!fragment && mask == 0x00000020u) return shipped_vertex;
	if (fragment && mask == 0x000300EFu && low == 0x002A0200u && high == 0) return shipped_fragment;
	return NULL;
}

static void test_program_sources(void)
{
	// First use: the shipped program, then storage, then the compiler, whose
	// output is stored and found there the next time.
	uint32_t events[4 * RENEGADE_FFP_EVENT_WORDS];
	GLboolean builtin;
	(void)vglRenegadeTakeFfpEvents(events, 4);
	uint32_t before[RENEGADE_FFP_STAT_COUNT], after[RENEGADE_FFP_STAT_COUNT];
	vglRenegadeGetFfpStats(before, RENEGADE_FFP_STAT_COUNT);
	make_gxp(shipped_vertex, 40, 40, 0xD1);
	make_gxp(shipped_fragment, 40, 40, 0xD2);
	vglRenegadeSetFfpProgramSource(shipped);
	const int files_before = file_count, opens_before = opens;
	SceGxmProgram *prog = renegade_obtain_ffp_program(1, 0x000300EFu, 0x002A0200u, GL_FALSE, &builtin);
	CHECK((void *)prog == shipped_fragment && builtin && compiles == 0 && opens == opens_before);
	prog = renegade_obtain_ffp_program(1, 0x000300E7u, 0, GL_TRUE, &builtin);
	CHECK(prog == NULL && !builtin && compiles == 0 && file_count == files_before); // pre-warm never compiles
	prog = renegade_obtain_ffp_program(1, 0x000300E7u, 0, GL_FALSE, &builtin);
	CHECK(prog != NULL && !builtin && compiles == 1 && starts == 1 && file_count == files_before + 1);
	CHECK(compiled_type == SHARK_FRAGMENT_SHADER && strstr(compiled_text, "#define num_textures 0") != NULL);
	vgl_free(prog);
	prog = renegade_obtain_ffp_program(1, 0x000300E7u, 0, GL_FALSE, &builtin);
	CHECK(prog != NULL && !builtin && compiles == 1);
	vgl_free(prog);
	compiler_missing = 1;
	is_shark_online = GL_FALSE;
	CHECK(renegade_obtain_ffp_program(1, 0x000300E6u, 0, GL_FALSE, &builtin) == NULL);
	compiler_missing = 0;
	CHECK(vglRenegadeTakeFfpEvents(events, 4) == 3);
	CHECK(events[0] == (RENEGADE_FFP_EVENT_BUILTIN | 1 << 8) && events[1] == 0x000300EFu && events[2] == 0x002A0200u);
	CHECK((events[6] & 0xff) == RENEGADE_FFP_EVENT_COMPILE && events[7] == 0x000300E7u && events[11] != 0);
	CHECK((events[12] & 0xff) == RENEGADE_FFP_EVENT_STORAGE);
	CHECK(vglRenegadeTakeFfpEvents(events, 4) == 0);
	vglRenegadeGetFfpStats(after, RENEGADE_FFP_STAT_COUNT);
	CHECK(after[RENEGADE_FFP_STAT_FRAG_BUILTIN] == before[RENEGADE_FFP_STAT_FRAG_BUILTIN] + 1);
	CHECK(after[RENEGADE_FFP_STAT_FRAG_DISK_LOADS] == before[RENEGADE_FFP_STAT_FRAG_DISK_LOADS] + 1);

	// The batch entry point compiles without touching storage or the caches,
	// and unread combiner arguments do not change what it compiles.
	const int files_now = file_count, resident = frag_shader_cache_size;
	void *out = NULL;
	CHECK(vglRenegadeCompileFfpProgram(1, 0x0003002Fu, 0x16AA0224u, 0, &out) == 44 && out != NULL);
	char first[sizeof(compiled_text)];
	strcpy(first, compiled_text);
	vgl_free(out);
	CHECK(vglRenegadeCompileFfpProgram(1, 0x0003002Fu, renegade_ffp_canonical_combiner(0x16AA0224u), 0, &out) == 44);
	CHECK(strcmp(first, compiled_text) == 0 && renegade_ffp_canonical_combiner(0x16AA0224u) != 0x16AA0224u);
	vgl_free(out);
	CHECK(file_count == files_now && frag_shader_cache_size == resident);

	// A full event ring counts what it could not keep.
	for (int i = 0; i < RENEGADE_FFP_EVENTS + 5; i++)
		renegade_ffp_event(RENEGADE_FFP_EVENT_LINK, 1, i, 0, 0, 1);
	vglRenegadeGetFfpStats(after, RENEGADE_FFP_STAT_COUNT);
	CHECK(after[RENEGADE_FFP_STAT_EVENTS_LOST] == 5 && vglRenegadeTakeFfpEvents(events, 4) == 4);
}

static void test_links(void)
{
	// Shipped programs are registered in place and never freed.
	const uint32_t v = 0x00000020u, f[3] = { 0x000300EFu, 0x16AA0200u, 0u };
	int vl = 0, fl = 0;
	const long before = live_allocations;
	vglRenegadePrewarmFfpPrograms(&v, 1, f, 1, &vl, &fl);
	CHECK(vl == 1 && fl == 1 && live_allocations == before + 2); // two uniform buffers
	const int entry = renegade_find_fragment(0x000300EFu, 0x002A0200u);
	CHECK(entry >= 0 && (void *)frag_shader_cache[entry].prog == shipped_fragment);
	CHECK(renegade_find_fragment(0x000300EFu, 0x16AA0200u) < 0);

	// A variant created ahead of time is not created again by the draw.
	const uint32_t links[] = {
		0x00000020u, 0x000300EFu, 0x002A0200u, 0u, 0x0154000Fu,
		0x00000020u, 0x000300EFu, 0x002A0200u, 0u, 0x0154000Fu,
		0x00000020u, 0x000300EFu, 0x002A0200u, 0u, 0x5454110Fu,
		0x00000020u, 0x00000001u, 0u, 0u, 0x0154000Fu, // not resident
	};
	CHECK(vglRenegadePrewarmFfpLinks(links, 4) == 2 && fragment_links == 2);
	SceGxmFragmentProgram *program = NULL;
	const SceGxmProgram *vertex = vert_shader_cache[vert_shader_cache_idx].prog;
	CHECK((void *)vertex == shipped_vertex);
	uint32_t link_us = UINT32_MAX;
	const uint32_t hit_time = fake_time;
	CHECK(!renegade_link_fragment(frag_shader_cache[entry].id, vertex, 0x5454110Fu, &program, &link_us));
	CHECK(fake_time == hit_time && link_us == UINT32_MAX);
	CHECK(program == (SceGxmFragmentProgram *)0x10002 && fragment_links == 2);
	patcher_error = 1;
	CHECK(!renegade_link_fragment(frag_shader_cache[entry].id, vertex, 0x1111110Fu, &program, &link_us));
	CHECK(program == (SceGxmFragmentProgram *)0x10002); // an error keeps the previous program
	patcher_error = 0;
	// Many more variants than the memo holds: always the right one, at worst
	// created again.
	for (uint32_t round = 0; round < 2; round++) {
		for (uint32_t blend = 1; blend <= 3000; blend++) {
			const uintptr_t links_before = fragment_links;
			const GLboolean created = renegade_link_fragment(1, vertex, blend, &program, &link_us);
			CHECK(created == (fragment_links != links_before));
			if (created) CHECK(link_us == 7);
			const uint32_t time_before = fake_time;
			SceGxmFragmentProgram *again = NULL;
			CHECK(!renegade_link_fragment(1, vertex, blend, &again, &link_us) && again == program);
			CHECK(fake_time == time_before);
		}
	}
	SceGxmVertexAttribute attrs[2] = {{0, 0, 1, 3, 0}, {0, 12, 1, 2, 4}};
	SceGxmVertexStream streams[2] = {{24, 0}, {24, 0}};
	SceGxmVertexProgram *first = NULL, *second = NULL;
	fake_time = UINT32_MAX - 10; // wrap between the two patcher timestamps
	CHECK(renegade_link_vertex(7, attrs, streams, 2, &first, &link_us));
	CHECK(link_us == 7 && fake_time == 3);
	CHECK(!renegade_link_vertex(7, attrs, streams, 2, &second, &link_us) && first == second);
	CHECK(fake_time == 3);
	attrs[1].offset = 16;
	CHECK(renegade_link_vertex(7, attrs, streams, 2, &second, &link_us) && first != second);
	CHECK(renegade_link_vertex(8, attrs, streams, 2, &second, &link_us));
	uint32_t stats[RENEGADE_FFP_STAT_COUNT];
	vglRenegadeGetFfpStats(stats, RENEGADE_FFP_STAT_COUNT);
	CHECK(stats[RENEGADE_FFP_STAT_FRAG_LINKS] == fragment_links && stats[RENEGADE_FFP_STAT_VERT_LINKS] == vertex_links);
	CHECK(stats[RENEGADE_FFP_STAT_LINK_FAILURES] == 1);
	CHECK(stats[RENEGADE_FFP_STAT_LINK_US] == 7 * (fragment_links + vertex_links));

	// Offset bit 5 and stride bit 0 both reach bit 21 of the layout hash.
	// Force a collision in an empty table, then retrieve both programs.
	renegade_forget_links();
	SceGxmVertexAttribute pair_attr[2] = {{0, 0, 1, 3, 0}, {0, 32, 1, 3, 0}};
	SceGxmVertexStream pair_stream[2] = {{64, 0}, {65, 0}};
	SceGxmVertexProgram *pair[2] = {NULL, NULL};
	for (int k = 0; k < 2; ++k)
		CHECK(renegade_link_vertex(7, pair_attr + k, pair_stream + k, 1, pair + k, &link_us));
	CHECK(pair[0] != pair[1] && renegade_vert_link_count == 2);
	const uint32_t pair_time = fake_time;
	for (int k = 0; k < 8; ++k) {
		int i = k & 1;
		SceGxmVertexProgram *again = NULL;
		CHECK(!renegade_link_vertex(7, pair_attr + i, pair_stream + i, 1, &again, &link_us));
		CHECK(again == pair[i] && fake_time == pair_time);
	}

	// The SDK permits two-byte alignment. Include a zero-length layout
	// with null arrays and every nonempty size at a halfword offset.
	struct {
		uint16_t pad;
		SceGxmVertexAttribute attrs[FFP_VERTEX_ATTRIBS_NUM];
		SceGxmVertexStream streams[FFP_VERTEX_ATTRIBS_NUM];
	} _Alignas(4) half = {0};
	CHECK(((uintptr_t)half.attrs & 3U) == 2 && ((uintptr_t)half.streams & 3U) == 2);
	for (unsigned n = 0; n <= FFP_VERTEX_ATTRIBS_NUM; ++n) {
		SceGxmVertexAttribute *ha = n ? half.attrs : NULL;
		SceGxmVertexStream *hs = n ? half.streams : NULL;
		for (unsigned k = 0; k < n; ++k) {
			ha[k] = (SceGxmVertexAttribute){k, k * 12, 1, 3, k * 4};
			hs[k] = (SceGxmVertexStream){16 + k * 4, k & 1};
		}
		CHECK(renegade_link_vertex(14, ha, hs, n, &first, &link_us));
		CHECK(!renegade_link_vertex(14, ha, hs, n, &second, &link_us) && second == first);
	}
	renegade_forget_links();

	// Change every descriptor byte in turn and retrieve the original.
	SceGxmVertexAttribute a[FFP_VERTEX_ATTRIBS_NUM] = {0};
	SceGxmVertexStream s[FFP_VERTEX_ATTRIBS_NUM] = {0};
	const renegade_vert_link empty = {0};
	CHECK(renegade_layout_equal(empty.layout, NULL, NULL, 0));
	for (unsigned n = 1; n <= FFP_VERTEX_ATTRIBS_NUM; ++n) {
		CHECK(renegade_layout_equal(empty.layout, a, s, n));
		CHECK(renegade_link_vertex(9, a, s, n, &first, &link_us));
		for (unsigned j = 0; j < n * (sizeof(*a) + sizeof(*s)); ++j) {
			unsigned char *b = j < n * sizeof(*a) ? (unsigned char *)a + j :
				(unsigned char *)s + (j - n * sizeof(*a));
			*b ^= 0x40;
			// Bypass the hash so a changed slot cannot mask a partial comparison.
			CHECK(!renegade_layout_equal(empty.layout, a, s, n));
			CHECK(renegade_link_vertex(9, a, s, n, &second, &link_us) && first != second);
			const uint32_t stamp = fake_time;
			SceGxmVertexProgram *again = NULL;
			CHECK(!renegade_link_vertex(9, a, s, n, &again, &link_us) && again == second);
			CHECK(fake_time == stamp);
			*b ^= 0x40;
			// A full cache may have been cleared during the insertion.
			if (renegade_link_vertex(9, a, s, n, &again, &link_us)) {
				CHECK(renegade_vert_link_count == 2);
				first = again;
			}
			CHECK(again == first && first != second);
		}
	}
	patcher_error = 1;
	second = first;
	CHECK(!renegade_link_vertex(10, a, s, 1, &second, &link_us) && first == second);
	patcher_error = 0;
	CHECK(!renegade_link_vertex(10, a, s, FFP_VERTEX_ATTRIBS_NUM + 1, &second, &link_us));
	CHECK(first == second);
	CHECK(renegade_link_vertex(10, a, s, 1, &second, &link_us) && first != second);
}

static void test_full_ring(void)
{
	// The fragment ring holds every program of the title. Beyond it the
	// oldest goes, its key is no longer found and every other one still is.
	const uint32_t mask = 0x000300EFu;
	while (frag_shader_cache_size < FRAG_SHADER_CACHE_SIZE) {
		SceGxmProgram *prog = (SceGxmProgram *)vglMalloc(40);
		make_gxp((unsigned char *)prog, 40, 40, 0xE0);
		CHECK(renegade_insert_fragment_program(mask, 0x100000000ull + frag_shader_cache_size, prog, GL_FALSE) != NULL);
	}
	CHECK(unregistered == 0 && frag_shader_cache_size >= 1380);
	const uint32_t oldest = frag_shader_cache[0].mask.raw;
	const uint64_t oldest_combiner = frag_shader_cache[0].cmb_mask.raw;
	CHECK(renegade_find_fragment(oldest, oldest_combiner) == 0);
	const long before = live_allocations;
	SceGxmProgram *prog = (SceGxmProgram *)vglMalloc(40);
	make_gxp((unsigned char *)prog, 40, 40, 0xE1);
	CHECK(renegade_insert_fragment_program(mask, 0x200000000ull, prog, GL_FALSE) != NULL);
	CHECK(unregistered == 1 && live_allocations == before && frag_shader_cache_size == FRAG_SHADER_CACHE_SIZE);
	CHECK(renegade_find_fragment(oldest, oldest_combiner) < 0);
	for (int i = 0; i < frag_shader_cache_size; i++)
		CHECK(renegade_find_fragment(frag_shader_cache[i].mask.raw, frag_shader_cache[i].cmb_mask.raw) == i);
}

int main(void)
{
	unsigned char gxp[64];
	char name[256];
	snprintf(vgl_renegade_ffp_cache_path, sizeof(vgl_renegade_ffp_cache_path), "cache/ffp-%s", vglRenegadeGetFfpCacheTag());
	CHECK(strcmp(vglRenegadeGetFfpCacheTag(), "6e7fe40-m28-w0-p0123456789ab") == 0);

	// Valid vertex GXPs for two keys, one truncated, one bad magic.
	const uint32_t vkeys[] = { 0x00000038u, 0x80000008u, 0x00000030u, 0x00000010u, 0x00000038u, 0x00000001u };
	snprintf(name, sizeof(name), "%s/v/%08X-%d.gxp", vgl_renegade_ffp_cache_path, 0x00000038u, 0);
	put_file(name, gxp, make_gxp(gxp, 40, 40, 0xA1));
	snprintf(name, sizeof(name), "%s/v/%08X-%d.gxp", vgl_renegade_ffp_cache_path, 0x80000008u, 0);
	put_file(name, gxp, make_gxp(gxp, 48, 44, 0xA2)); // padded: header <= file accepted
	snprintf(name, sizeof(name), "%s/v/%08X-%d.gxp", vgl_renegade_ffp_cache_path, 0x00000030u, 0);
	put_file(name, gxp, make_gxp(gxp, 24, 40, 0xA3)); // truncated
	snprintf(name, sizeof(name), "%s/v/%08X-%d.gxp", vgl_renegade_ffp_cache_path, 0x00000010u, 0);
	make_gxp(gxp, 40, 40, 0xA4); gxp[0] = 'X';
	put_file(name, gxp, 40);
	snprintf(name, sizeof(name), "%s/v/%08X-%d.gxp", vgl_renegade_ffp_cache_path, 0x00000001u, 0);
	put_file(name, gxp, make_gxp(gxp, 40, 40, 0xA5)); // key outside VERTEX_SHADER_MASK: never read
	const uint32_t fkeys[] = {
		0x00000003u, 0u, 0u,
		0x00000003u, 0x40u, 0x80u,
		0x00000007u, 0u, 0u, // no file
	};
	snprintf(name, sizeof(name), "%s/f/%08X-%016llX.gxp", vgl_renegade_ffp_cache_path, 0x00000003u, 0ull);
	put_file(name, gxp, make_gxp(gxp, 36, 36, 0xB1));
	snprintf(name, sizeof(name), "%s/f/%08X-%016llX.gxp", vgl_renegade_ffp_cache_path, 0x00000003u, 0x0000008000000040ull);
	put_file(name, gxp, make_gxp(gxp, 52, 52, 0xB2));

	// Pretend a program is active; pre-warm must not disturb it.
	SceGxmProgram *active_v = (SceGxmProgram *)"active-v", *active_f = (SceGxmProgram *)"active-f";
	int active_vp[4], active_va[4], active_fp[4];
	ffp_vertex_program = active_v; ffp_vertex_params = active_vp; ffp_vertex_attribs = active_va;
	ffp_fragment_program = active_f; ffp_fragment_params = active_fp;

	int vl = -1, fl = -1;
	vglRenegadePrewarmFfpPrograms(vkeys, 6, fkeys, 3, &vl, &fl);
	CHECK(vl == 2 && fl == 2);
	CHECK(vert_shader_cache_size == 2 && frag_shader_cache_size == 2);
	CHECK(vert_shader_cache_idx == 1 && frag_shader_cache_idx == 1);
	CHECK(vert_shader_cache[0].mask.raw == 0x00000038u && vert_shader_cache[1].mask.raw == 0x80000008u);
	CHECK(((unsigned char *)vert_shader_cache[0].prog)[20] == 0xA1 && ((unsigned char *)vert_shader_cache[1].prog)[47] == 0xA2);
	CHECK(vert_shader_cache[1].vert_unifs[0] == 1 && reloaded_vertex == vert_shader_cache[1].prog);
	CHECK(frag_shader_cache[1].cmb_mask.raw == 0x0000008000000040ull && frag_shader_cache[1].frag_unifs[0] == 2);
	CHECK(((unsigned char *)frag_shader_cache[1].prog)[51] == 0xB2 && reloaded_fragment == frag_shader_cache[1].prog);
	CHECK(vert_shader_cache[0].unif_buf_size == 32 && vert_shader_cache[0].unif_buf != NULL);
	CHECK(ffp_vertex_program == active_v && ffp_vertex_params == active_vp && ffp_vertex_attribs == active_va);
	CHECK(ffp_fragment_program == active_f && ffp_fragment_params == active_fp);
	CHECK(opens == closes);
	uint32_t stats[40] = {0};
	CHECK(vglRenegadeGetFfpStats(stats, 40) == RENEGADE_FFP_STAT_COUNT);
	CHECK(stats[RENEGADE_FFP_STAT_VERSION] == 1);
	CHECK(stats[RENEGADE_FFP_STAT_PREWARM_VERT] == 2 && stats[RENEGADE_FFP_STAT_PREWARM_FRAG] == 2);
	CHECK(stats[RENEGADE_FFP_STAT_DISK_REJECTS] == 2); // truncated + bad magic
	CHECK(stats[RENEGADE_FFP_STAT_PREWARM_BYTES] == 40 + 44 + 36 + 52 + 4 * 32);
	CHECK(stats[RENEGADE_FFP_STAT_VERT_CACHE_SIZE] == 2 && stats[RENEGADE_FFP_STAT_COMPILE_US] == 0);
	CHECK(live_allocations == 8); // 4 programs + 4 uniform buffers

	// A second pre-warm with the same keys loads nothing (all resident).
	vglRenegadePrewarmFfpPrograms(vkeys, 6, fkeys, 3, &vl, &fl);
	CHECK(vl == 0 && fl == 0 && vert_shader_cache_size == 2 && frag_shader_cache_size == 2);

	// Key export reproduces insertion order and the combiner split.
	uint32_t ev[8], ef[24];
	int nv = 0, nf = 0;
	vglRenegadeGetFfpKeys(ev, 8, &nv, ef, 8, &nf);
	CHECK(nv == 2 && nf == 2 && ev[0] == 0x38u && ev[1] == 0x80000008u);
	CHECK(ef[3] == 0x3u && ef[4] == 0x40u && ef[5] == 0x80u);
	vglRenegadeGetFfpKeys(ev, 1, &nv, ef, 1, &nf);
	CHECK(nv == 1 && nf == 1);

	// Registration failure frees the program and inserts nothing.
	snprintf(name, sizeof(name), "%s/f/%08X-%016llX.gxp", vgl_renegade_ffp_cache_path, 0x00000007u, 0ull);
	put_file(name, gxp, make_gxp(gxp, 36, 36, 0xB3));
	register_fail_on = (int)next_id;
	long before = live_allocations;
	vglRenegadePrewarmFfpPrograms(vkeys, 0, fkeys, 3, &vl, &fl);
	CHECK(fl == 0 && frag_shader_cache_size == 2 && live_allocations == before);
	register_fail_on = 0;

	// Capacity: a full ring is never wrapped by pre-warm.
	vert_shader_cache_size = SHADER_CACHE_SIZE;
	snprintf(name, sizeof(name), "%s/v/%08X-%d.gxp", vgl_renegade_ffp_cache_path, 0x00000008u, 0);
	put_file(name, gxp, make_gxp(gxp, 40, 40, 0xA6));
	const uint32_t extra = 0x00000008u;
	vglRenegadePrewarmFfpPrograms(&extra, 1, fkeys, 0, &vl, &fl);
	CHECK(vl == 0 && vert_shader_cache_idx == 1);

	vert_shader_cache_size = 2;
	test_program_sources();
	test_links();
	test_full_ring();

	if (failures) {
		fprintf(stderr, "%d failure(s)\n", failures);
		return 1;
	}
	puts("vitagl_ffp_prewarm_test: OK");
	return 0;
}

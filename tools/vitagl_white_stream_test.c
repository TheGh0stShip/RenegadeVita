// Single colour attribute. Use the pinned glColorPointer, range dispatch and
// actual fixed-function upload loop with a bounded mapped frame pool.
#include <stdlib.h>
#include <assert.h>
#include <stdio.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>
typedef float GLfloat;
typedef int GLsizei;
typedef uint16_t GLushort;
typedef struct {
	uint16_t streamIndex, offset;
	uint8_t format, componentCount;
	uint16_t regIndex;
} SceGxmVertexAttribute;
typedef struct { uint16_t stride, indexSource; } SceGxmVertexStream;
typedef struct { void *ptr; unsigned last_frame; } vbo;
enum {
	FFP_ATTRIB_COLOR = 2, FFP_ATTRIB_NORMAL = 3, GL_TRIANGLES = 4,
	GL_UNSIGNED_SHORT = 5123, SCE_GXM_ATTRIBUTE_FORMAT_F32 = 1
};
static SceGxmVertexAttribute ffp_vertex_attrib_config[8] = {[2] = {2, 0, 1, 4, 0}};
static SceGxmVertexStream ffp_vertex_stream_config[8] = {[2] = {16, 0}}, *ffp_lighting_streams;
static uintptr_t ffp_vertex_attrib_offsets[8], ffp_vertex_attrib_vbo[8];
static float *materials, *lighting_attr_ptr[8];
static struct { struct { float x, y, z; } nor; } current_vtx;
static int vgl_circular_idx, lighting_state, attr_num = 1, attr_idxs[] = {2};
static unsigned vgl_framecount = 55;
static _Alignas(16) unsigned char pool[131072], other[131072];
static unsigned char *circular_data_pool[] = {pool};
static unsigned char *circular_data_pool_limit[] = {pool + sizeof(pool)};
static unsigned offset, copies, draws;
static int overflow, gxm_context;
static void *last;

static void *gpu_alloc_mapped_temp(unsigned size)
{
	const unsigned old = offset;
	offset += size;
	assert(offset <= sizeof(pool));
	return (overflow ? other : pool) + old;
}

static void vgl_fast_memcpy(void *d, const void *s, unsigned size)
{
	++copies;
	memcpy(d, s, size);
}

static void sceGxmSetVertexStream(int ctx, int stream, void *p)
{
	assert(!ctx && !stream);
	last = p;
}

#define FFP_ATTRIB_IS_LIGHT(x) (0)
#define FFP_ATTRIB_LIGHT_COEFF(x) (x)
#define SKIP_ERROR_HANDLING
#define THREAD_SAFE()
typedef unsigned GLenum, GLuint, GLboolean, SceGxmPrimitiveType;
typedef int GLint;
typedef void GLvoid;
static unsigned vertex_array_unit, ffp_dirty_vert_attr, cur_program, ffp_vertex_attrib_state = 7;
struct VAO { uintptr_t index_array_unit; } vao, *cur_vao = &vao;
enum {
	GL_TRUE = 1, GL_UNSIGNED_INT = 6, GL_FLOAT = 7, GL_SHORT, GL_BYTE, GL_UNSIGNED_BYTE,
	SCE_GXM_ATTRIBUTE_FORMAT_S16N, SCE_GXM_ATTRIBUTE_FORMAT_U16N,
	SCE_GXM_ATTRIBUTE_FORMAT_S8N, SCE_GXM_ATTRIBUTE_FORMAT_U8N,
	SCE_GXM_INDEX_SOURCE_INDEX_16BIT, SCE_GXM_INDEX_SOURCE_INDEX_32BIT,
	SCE_GXM_INDEX_FORMAT_U32, SCE_GXM_INDEX_FORMAT_U16
};
#define SET_GL_ERROR_WITH_VALUE(a,b) abort();
#define gl_primitive_to_gxm(m,x,c) ((x) = (m))
#define scene_reset() ((void)0)
#define restore_polygon_mode(m) ((void)0)
#define setup_elements_indices(t) t *ptr = (t *)src
#define _glDrawElements_CustomShadersIMPL(...) 0

static void sceGxmDraw(int c, int p, int format, const void *ptr, int count)
{
	assert(c == 0 && p == GL_TRIANGLES && format == SCE_GXM_INDEX_FORMAT_U16 && ptr && count == 3);
	++draws;
}

static void upload(uint32_t top_idx, uint32_t base_idx);
static void _glDrawElements_FixedFunctionIMPL(const uint16_t *src, int count,
	uint32_t top_idx, uint32_t base_idx, int ix)
{
	assert(src && count == 3 && ix == SCE_GXM_INDEX_SOURCE_INDEX_16BIT);
	upload(top_idx, base_idx);
}

#include "white_upload.inc"

static float white[4 * 260], different[4 * 260];
static const GLushort indices[3] = {0, 1, 2};

static void *draw(unsigned vertices)
{
	vglRenegadeDrawWhiteRange(white, vertices, 3, indices);
	assert(!rv_white_source && !rv_white_count);
	return last;
}

static void swap(void)
{
	vglRenegadeForgetWhiteStream();
	++vgl_framecount;
	offset = 0;
	memset(pool, 0x99, sizeof(pool));
}

int main(void)
{
	for (int i = 0; i < 4 * 260; ++i) {
		white[i] = 1.0f;
		different[i] = i * 0.0025f;
	}
	glColorPointer(4, GL_FLOAT, 0, white);
	assert(ffp_vertex_attrib_offsets[2] == (uintptr_t)white);
	assert(ffp_vertex_stream_config[2].stride == 16);
#if defined(DISABLE_CIRCULAR_POOL) || defined(CIRCULAR_POOL_SPEEDHACK)
	assert(draw(100) == pool);
	assert(draw(100) == pool + 1600);
	assert(!rv_white_stream && copies == 2);
	return 0;
#endif
	// Reusing bytes out of the preceding frame would expose poisoned data.
	for (unsigned n = 4; n <= 260; ++n) {
		swap();
		void *first = draw(n);
		assert(first == pool && !memcmp(first, white, 16 * n));
		for (unsigned m = n; m >= 4; --m) {
			assert(draw(m) == first);
			assert(!memcmp(last, white, 16 * m));
		}
		assert(offset == n * 16);
	}
	swap();
	void *a = draw(12);
	void *b = draw(24);
	assert(a != b && draw(16) == b && !memcmp(a, white, 192));
	// Range endpoints need not occur in the index list. The next draw
	// must use its own colour array even if it repeats the same indices.
	const GLushort sparse[3] = {6, 2, 4};
	unsigned submitted = draws;
	vglRenegadeDrawWhiteRange(white, 9, 3, sparse);
	assert(last == b && draws == submitted + 1 && !rv_white_source);
	glColorPointer(4, GL_FLOAT, 0, different);
	glDrawRangeElements(GL_TRIANGLES, 0, 8, 3, GL_UNSIGNED_SHORT, sparse);
	assert(last != b && draws == submitted + 2 && !memcmp(last, different, 9 * 16));
	glColorPointer(4, GL_FLOAT, 0, white);
	// Unmarked and mismatched arrays must still be copied.
	ffp_vertex_attrib_offsets[2] = (uintptr_t)different;
	assert(draw(12) != b && !memcmp(last, different, 192));
	ffp_vertex_attrib_offsets[2] = (uintptr_t)white;
	white[0] = 0;
	upload(12, 0);
	assert(last != b && !memcmp(last, white, 192));
	white[0] = 1;
	assert(draw(24) == b && !memcmp(b, white, 384));
	rv_white_source = white;
	rv_white_count = 12;
	upload(20, 0);
	assert(last != b);
	upload(12, 4);
	assert(last != b);
	rv_white_source = NULL;
	ffp_vertex_stream_config[2].stride = 8;
	assert(draw(12) != b);
	ffp_vertex_stream_config[2].stride = 16;
	ffp_vertex_attrib_config[2].componentCount = 3;
	assert(draw(12) != b);
	ffp_vertex_attrib_config[2].componentCount = 4;
	ffp_vertex_attrib_config[2].offset = 4;
	assert(draw(12) != b);
	ffp_vertex_attrib_config[2].offset = 0;
	ffp_vertex_attrib_config[2].format = 3;
	assert(draw(12) != b);
	ffp_vertex_attrib_config[2].format = SCE_GXM_ATTRIBUTE_FORMAT_F32;
	lighting_state = 1;
	assert(draw(12) != b);
	lighting_state = 0;
	assert(draw(12) == b);
	vbo buffer = {different, 0};
	ffp_vertex_attrib_vbo[2] = (uintptr_t)&buffer;
	ffp_vertex_attrib_offsets[2] = 0;
	assert(draw(12) == different && buffer.last_frame == vgl_framecount);
	ffp_vertex_attrib_vbo[2] = 0;
	ffp_vertex_attrib_offsets[2] = (uintptr_t)white;
	swap();
	offset = 2;
	draw(12);
	assert(!rv_white_stream);
	swap();
	overflow = 1;
	assert(draw(12) == other && !rv_white_stream);
	overflow = 0;
	assert(draw(12) == pool + 192 && rv_white_stream);

	// Distribute the observed M11 constant-vertex count across synthetic,
	// entirely opaque draws. The order and reuse rate are fixture inputs.
	uint32_t stats[3];
	vglRenegadeTakeWhiteStats(stats);
	for (unsigned frame = 0; frame < 120; ++frame) {
		swap();
		const unsigned total = 2238 + (frame < 108);
		for (unsigned j = 0; j < 12; ++j) {
			const unsigned n = total / 12 + (j < total % 12);
			assert(!memcmp(draw(n), white, n * 16));
		}
	}
	vglRenegadeTakeWhiteStats(stats);
	assert(stats[0] == 268668 && stats[1] == 1320 && stats[2] == 246228);
	vglRenegadeTakeWhiteStats(stats);
	assert(!(stats[0] | stats[1] | stats[2]));
	return 0;
}

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita

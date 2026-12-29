// Feed real renderer draws to the pinned vitaGL range and colour upload paths.
// Check all opt-in guards and the immediate-mode state left by the last index.
#include <cassert>
#include <cstdint>
#include <cstring>

#define RENEGADE_VITA_KERNELS 1
typedef int GLsizei;
enum {
	GL_TRIANGLES = 4, GL_FLOAT = 7, GL_UNSIGNED_SHORT = 5123, GL_ARRAY_BUFFER,
	GL_ELEMENT_ARRAY_BUFFER, GL_VERTEX_ARRAY, GL_COLOR_ARRAY, GL_TEXTURE_COORD_ARRAY,
	GL_TEXTURE0, GL_TEXTURE1
};
extern "C" {
void glDrawRangeElements(unsigned, unsigned, unsigned, int, unsigned, const void *);
void glColorPointer(int, unsigned, int, const void *);
void vglRenegadeDrawWhiteRange(const float *, uint32_t, int, const uint16_t *);
void vglRenegadeTakeWhiteStats(uint32_t *);
void vglRenegadeForgetWhiteStream();
}

static bool g_white_stream, g_logged_first_vertex_array_batch;
static unsigned g_vertex_array_batches, g_vertex_array_corners, g_vertex_array_vertices;
static unsigned active, invalidations, enables;
static float current[4], uv[2][2];

static void glColor4f(float r, float g, float b, float a)
{
	current[0] = r;
	current[1] = g;
	current[2] = b;
	current[3] = a;
}
static void glMultiTexCoord2f(unsigned u, float x, float y)
{
	uv[u - GL_TEXTURE0][0] = x;
	uv[u - GL_TEXTURE0][1] = y;
}
static unsigned bit(int state)
{
	return 1u << (state - GL_VERTEX_ARRAY + (state == GL_TEXTURE_COORD_ARRAY ? active : 0));
}
static void glBindBuffer(int, unsigned x) { assert(x == 0); }
static void glEnableClientState(int state) { enables |= bit(state); }
static void glDisableClientState(int state) { enables &= ~bit(state); }
static void glClientActiveTexture(unsigned x) { active = x - GL_TEXTURE0; }
static void glVertexPointer(int, unsigned, int, const float *) {}
static void glTexCoordPointer(int, unsigned, int, const float *) {}
static void vglRenegadeInvalidateVertexAttributes() { ++invalidations; }
static void Vita_Append_A22_Runtime_Breadcrumb(const char *, const char *, ...) {}

#include "white_draw.inc"

int main()
{
	static float colors[48], positions[36], tex[24], detail[24];
	static uint16_t indices[3] = {6, 2, 4};
	for (float &n : colors) n = 1;
	for (int j = 0; j < 24; ++j) {
		tex[j] = float(j);
		detail[j] = float(-j);
	}
	VertexArrayStreams streams = {positions, colors, tex, detail, indices, 3, 12, 4, true};
	auto draw = [&](bool skin, bool textured, bool detail_pass) {
		const unsigned before = invalidations;
		Draw_Vertex_Arrays(streams, textured, detail_pass, "probe", skin);
		assert(active == 0 && !enables && invalidations == before + 2);
		assert(!std::memcmp(current, colors + 16, sizeof(current)));
		if (textured) assert(!std::memcmp(uv[0], tex + 8, sizeof(uv[0])));
		if (detail_pass) assert(!std::memcmp(uv[1], detail + 8, sizeof(uv[1])));
	};
	draw(true, true, true);
	draw(true, true, false);
	uint32_t stats[3];
	vglRenegadeTakeWhiteStats(stats);
	assert(!stats[0] && !stats[1] && !stats[2]);
	g_white_stream = true;
	draw(true, true, false);
	draw(true, true, true);
	streams.vertices = 8;
	draw(true, true, false);
	draw(true, false, false);
	draw(false, true, false);
	streams.opaque_white = false;
	colors[19] = -0.0f;
	draw(true, true, true);
	colors[19] = 1;
	streams.opaque_white = true;
	vglRenegadeForgetWhiteStream();
	draw(true, true, true);
	vglRenegadeTakeWhiteStats(stats);
	assert(stats[0] == 40 && stats[1] == 2 && stats[2] == 20);
	assert(g_vertex_array_batches == 9 && invalidations == 18);
}

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita

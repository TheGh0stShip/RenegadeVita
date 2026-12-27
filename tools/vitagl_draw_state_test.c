/*
 * Drives the draw state shortcut of vitagl-draw-state.patch with random draws
 * and compares what GXM would draw with, against the same draws handed over
 * without it.
 *
 * The stand-in for GXM remembers as little as possible: a new program voids
 * the slots that belong to it, and a new scene voids everything. A shortcut
 * that relies on more than that draws with a voided slot and is found.
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { uint32_t control_words[4]; } SceGxmTexture;
typedef struct { int programs; } SceGxmVertexProgram;
typedef struct { int programs; } SceGxmFragmentProgram;
typedef struct { const void *vertex, *fragment, *streams[16]; uint32_t textures[16][4]; uint32_t calls; } SceGxmContext;
typedef void SceGxmRenderTarget;
typedef void SceGxmValidRegion;
typedef void SceGxmSyncObject;
typedef void SceGxmColorSurface;
typedef void SceGxmDepthStencilSurface;
typedef void SceGxmShaderPatcher;
typedef void *SceGxmShaderPatcherId;

static void void_streams(SceGxmContext *c) { memset(c->streams, 0xEE, sizeof c->streams); }
static void void_textures(SceGxmContext *c) { memset(c->textures, 0xEE, sizeof c->textures); }

static void sceGxmSetVertexProgram(SceGxmContext *c, const SceGxmVertexProgram *p) { c->calls++; c->vertex = p; void_streams(c); }
static void sceGxmSetFragmentProgram(SceGxmContext *c, const SceGxmFragmentProgram *p) { c->calls++; c->fragment = p; void_textures(c); }
static int sceGxmSetVertexStream(SceGxmContext *c, unsigned int i, const void *d) { c->calls++; c->streams[i] = d; return 0; }
static int sceGxmSetFragmentTexture(SceGxmContext *c, unsigned int i, const SceGxmTexture *t) { c->calls++; memcpy(c->textures[i], t, 16); return 0; }
static int sceGxmBeginScene(SceGxmContext *c, unsigned int f, const SceGxmRenderTarget *t, const SceGxmValidRegion *r, SceGxmSyncObject *v,
	SceGxmSyncObject *s, const SceGxmColorSurface *k, const SceGxmDepthStencilSurface *d) {
	(void)f; (void)t; (void)r; (void)v; (void)s; (void)k; (void)d;
	c->vertex = c->fragment = NULL;
	void_streams(c);
	void_textures(c);
	return 0;
}

static SceGxmContext *g_unregister_context;
/* The slot of an unregistered program is used again by the next one. */
static int sceGxmShaderPatcherForceUnregisterProgram(SceGxmShaderPatcher *p, SceGxmShaderPatcherId id) {
	(void)p; (void)id;
	g_unregister_context->vertex = g_unregister_context->fragment = NULL;
	void_streams(g_unregister_context);
	void_textures(g_unregister_context);
	return 0;
}

/* The calls as they reach GXM without the shortcut. */
static void plain_draw(SceGxmContext *c, const SceGxmVertexProgram *v, const SceGxmFragmentProgram *f, int streams, const void *const *data, int units, const SceGxmTexture *t) {
	sceGxmSetVertexProgram(c, v);
	sceGxmSetFragmentProgram(c, f);
	for (int i = 0; i < units; i++) sceGxmSetFragmentTexture(c, i, &t[i]);
	for (int i = 0; i < streams; i++) sceGxmSetVertexStream(c, i, data[i]);
}
static void plain_scene(SceGxmContext *c) { sceGxmBeginScene(c, 0, 0, 0, 0, 0, 0, 0); }
static void plain_unregister(SceGxmContext *c) { g_unregister_context = c; sceGxmShaderPatcherForceUnregisterProgram(0, 0); }

#include "draw_state.h"
draw_state_record draw_state;

static void short_draw(SceGxmContext *c, const SceGxmVertexProgram *v, const SceGxmFragmentProgram *f, int streams, const void *const *data, int units, const SceGxmTexture *t) {
	sceGxmSetVertexProgram(c, v);
	sceGxmSetFragmentProgram(c, f);
	for (int i = 0; i < units; i++) sceGxmSetFragmentTexture(c, i, &t[i]);
	for (int i = 0; i < streams; i++) sceGxmSetVertexStream(c, i, data[i]);
}
static void short_scene(SceGxmContext *c) { sceGxmBeginScene(c, 0, 0, 0, 0, 0, 0, 0); }
static void short_unregister(SceGxmContext *c) { g_unregister_context = c; sceGxmShaderPatcherForceUnregisterProgram(0, 0); }

static uint32_t random_state = 1;
static uint32_t pick(uint32_t limit) {
	random_state = random_state * 1664525u + 1013904223u;
	return (random_state >> 8) % limit;
}

int main(int argc, char **argv) {
	const int enabled = argc > 1 ? atoi(argv[1]) : 1;
	static SceGxmVertexProgram vertex[4];
	static SceGxmFragmentProgram fragment[6];
	static char buffers[64];
	SceGxmTexture textures[3] = {{{1, 2, 3, 4}}, {{5, 6, 7, 8}}, {{9, 10, 11, 12}}};
	const void *data[4] = {buffers, buffers, buffers, buffers};
	SceGxmContext plain = {0}, quick = {0};
	draw_state.enabled = enabled;
	plain_scene(&plain);
	short_scene(&quick);
	int v = 0, f = 0;
	const int draws = 200000;
	for (int draw = 0; draw < draws; draw++) {
		if (pick(100) == 0) { plain_scene(&plain); short_scene(&quick); }
		if (pick(500) == 0) { plain_unregister(&plain); short_unregister(&quick); }
		if (pick(4) == 0) v = pick(4);
		if (pick(3) == 0) f = pick(6);
		if (pick(2) == 0) data[pick(4)] = &buffers[pick(8)];
		/* Every control word changes alone, for a texture that stays where it is. */
		if (pick(3) == 0) textures[pick(3)].control_words[pick(4)] ^= 1u << pick(32);
		const int streams = 1 + v, units = f % 4;
		plain_draw(&plain, &vertex[v], &fragment[f], streams, data, units, textures);
		short_draw(&quick, &vertex[v], &fragment[f], streams, data, units, textures);
		if (plain.vertex != quick.vertex || plain.fragment != quick.fragment ||
			memcmp(plain.streams, quick.streams, streams * sizeof *plain.streams) ||
			memcmp(plain.textures, quick.textures, units * sizeof *plain.textures)) {
			printf("different=%d\n", draw);
			return 1;
		}
	}
	printf("same=%d plain=%u handed_over=%u counted=%u\n", draws, plain.calls, quick.calls, draw_state.sets);
	return 0;
}

// Lockstep test of RVTO1 (texture-stage-once-v1.flag).
//
// tools/test_vita_texture_stage_once.py extracts the renderer's texture
// environment code, the environment part of Apply_Original_Shader_State and
// Apply_DX8_Texture_Stage_State, and compiles them twice over a stand-in for
// the texture environment of vitaGL: with the switch on and off. Random cached
// batches, immediate batches and DX8 stage changes run through both, and each
// draw must see the same environment.
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef unsigned int GLenum;
typedef int GLint;
typedef float GLfloat;
enum : GLenum {
	GL_NO_ERROR = 0, GL_REPLACE = 0x1E01, GL_ADD = 0x0104, GL_MODULATE = 0x2100, GL_SUBTRACT = 0x84E7,
	GL_COMBINE = 0x8570, GL_INTERPOLATE = 0x8575, GL_CONSTANT = 0x8576, GL_PRIMARY_COLOR = 0x8577,
	GL_PREVIOUS = 0x8578, GL_TEXTURE = 0x1702, GL_TEXTURE_2D = 0x0DE1, GL_TEXTURE0 = 0x84C0,
	GL_TEXTURE_ENV = 0x2300, GL_TEXTURE_ENV_MODE = 0x2200, GL_TEXTURE_ENV_COLOR = 0x2201,
	GL_COMBINE_RGB = 0x8571, GL_COMBINE_ALPHA = 0x8572, GL_SRC0_RGB = 0x8580, GL_SRC1_RGB, GL_SRC2_RGB,
	GL_SRC0_ALPHA = 0x8588, GL_SRC1_ALPHA, GL_SRC2_ALPHA, GL_OPERAND0_RGB = 0x8590, GL_OPERAND1_RGB,
	GL_OPERAND2_RGB, GL_OPERAND0_ALPHA = 0x8598, GL_OPERAND1_ALPHA, GL_OPERAND2_ALPHA,
	GL_SRC_COLOR = 0x0300, GL_SRC_ALPHA = 0x0302
};
enum : uint32_t {
	D3DTOP_DISABLE = 1, D3DTOP_SELECTARG1, D3DTOP_SELECTARG2, D3DTOP_MODULATE, D3DTOP_ADD = 7,
	D3DTOP_SUBTRACT = 10, D3DTOP_ADDSMOOTH = 11, D3DTOP_BLENDTEXTUREALPHA = 13, D3DTOP_BLENDCURRENTALPHA = 16,
	D3DTA_DIFFUSE = 0, D3DTA_CURRENT = 1, D3DTA_TEXTURE = 2
};
struct MeshMatDescClass { enum { MAX_TEX_STAGES = 2 }; };
struct ShaderClass {
	enum { TEXTURING_DISABLE, TEXTURING_ENABLE };
	enum { GRADIENT_DISABLE, GRADIENT_MODULATE, GRADIENT_ADD };
	int texturing, gradient;
	int Get_Texturing() const { return texturing; }
	int Get_Primary_Gradient() const { return gradient; }
};
static void Vita_Append_A22_Runtime_Breadcrumb(const char *, const char *, ...) {}

struct Unit { bool enabled; GLint mode, rgb[7], alpha[7]; GLfloat constant[4]; };
struct Model { Unit unit[2]; unsigned active; unsigned long long writes; };

// What the generated fragment program depends on: operands that the chosen
// operation does not read are left out, as in vitaGL's program text.
static bool Same_Unit(const Unit &a, const Unit &b)
{
	if (a.enabled != b.enabled) return false;
	if (!a.enabled) return true;
	if (a.mode != b.mode) return false;
	if (static_cast<GLenum>(a.mode) != GL_COMBINE) return true;
	const GLint *pairs[2][2] = { { a.rgb, b.rgb }, { a.alpha, b.alpha } };
	for (const auto &pair : pairs) {
		const GLint *x = pair[0], *y = pair[1];
		if (x[0] != y[0]) return false;
		const int used = static_cast<GLenum>(x[0]) == GL_REPLACE ? 1 : static_cast<GLenum>(x[0]) == GL_INTERPOLATE ? 3 : 2;
		for (int i = 0; i < used; ++i) {
			if (x[1 + i] != y[1 + i] || x[4 + i] != y[4 + i]) return false;
			if (static_cast<GLenum>(x[1 + i]) == GL_CONSTANT && memcmp(a.constant, b.constant, sizeof(a.constant)) != 0) return false;
		}
	}
	return true;
}

#define RUN once
#include "texture_stage_once_run.inc"
#undef RUN
#define RUN twice
#include "texture_stage_once_run.inc"
#undef RUN

static uint64_t g_random = 88172645463325252ULL;
static uint32_t Below(uint32_t limit)
{
	g_random ^= g_random << 13; g_random ^= g_random >> 7; g_random ^= g_random << 17;
	return static_cast<uint32_t>(g_random >> 20) % limit;
}

static const uint32_t kOperations[] = { D3DTOP_DISABLE, D3DTOP_SELECTARG1, D3DTOP_SELECTARG2, D3DTOP_MODULATE,
	D3DTOP_ADD, D3DTOP_SUBTRACT, D3DTOP_ADDSMOOTH, D3DTOP_BLENDTEXTUREALPHA, D3DTOP_BLENDCURRENTALPHA };

int main()
{
	once::g_texture_stage_once_enabled = true;
	twice::g_texture_stage_once_enabled = false;
	Combiner stage_state[2] = { { D3DTOP_MODULATE, 2, 1, D3DTOP_SELECTARG1, 2, 1 }, { D3DTOP_DISABLE, 2, 1, D3DTOP_DISABLE, 2, 1 } };
	Combiner own[6];
	for (Combiner &c : own) c = { kOperations[Below(9)], Below(3), Below(3), kOperations[Below(9)], Below(3), Below(3) };
	const int steps = 400000;
	for (int step = 0; step < steps; ++step) {
		const uint32_t kind = Below(20);
		if (kind == 0) {
			// A DX8 stage state change between batches.
			const uint32_t stage = Below(2);
			stage_state[stage] = { kOperations[Below(9)], Below(3), Below(3), kOperations[Below(9)], Below(3), Below(3) };
			const bool texture = Below(2) != 0;
			once::Boundary_Combiner(stage, stage_state[stage], texture);
			twice::Boundary_Combiner(stage, stage_state[stage], texture);
		} else {
			Batch batch;
			batch.cached = kind < 15;
			// A draw that relies on the environment of ShaderClass alone.
			batch.plain = kind == 19;
			batch.shader.texturing = Below(8) != 0;
			batch.shader.gradient = static_cast<int>(Below(3));
			batch.shader_known = Below(3) == 0;
			batch.texture0 = Below(6) != 0;
			batch.texture1 = batch.texture0 && Below(4) == 0;
			batch.changed0 = Below(2) != 0;
			batch.changed1 = Below(2) != 0;
			batch.own[0] = own[Below(6)];
			batch.own[1] = own[Below(6)];
			once::Apply(batch, stage_state);
			twice::Apply(batch, stage_state);
		}
		for (int unit = 0; unit < 2; ++unit) {
			if (!Same_Unit(once::g_model.unit[unit], twice::g_model.unit[unit]) || once::g_model.active != twice::g_model.active) {
				printf("different step=%d unit=%d\n", step, unit);
				return 1;
			}
		}
	}
	if (twice::g_texture_stage_once_combiners != 0U || twice::g_texture_stage_once_modes != 0U) return 2;
	printf("same steps=%d writes=%llu/%llu\n", steps, once::g_model.writes, twice::g_model.writes);
	return 0;
}

// Compares ww3d_vita_ffp_program_select.h with the code that runs on the
// console: the renderer's ShaderClass translation (renderer_state.inc) over
// vitaGL's own texture environment, alpha test, blend and program key code
// (vitagl_key.inc). tools/test_vita_ffp_program_set.py extracts both.
//
// Every relevant ShaderClass value is drawn with every fog, texture and
// projection input, in a random order and with the renderer's caches on, so a
// key that depended on an earlier draw would differ.
#include "ww3d_vita_ffp_program_select.h"
#include "d3d8.h"

#include <algorithm>
#include <array>
#include <random>
#include <set>
#include <stdio.h>
#include <string.h>
#include <vector>

typedef unsigned int GLenum;
typedef int GLint;
typedef float GLfloat;
typedef unsigned char GLboolean;
#define GL_FALSE 0
#define GL_TRUE 1
#define GL_NO_ERROR 0
#include "gl_names.inc"

extern "C" {
#include "source/ffp_program_key.h"
}

// ---- vitaGL -------------------------------------------------------------
enum { TEXTURE_COORDS_NUM = 2, base_texture_id = 0 };
enum { FFP_ATTRIB_POSITION, FFP_ATTRIB_TEX0, FFP_ATTRIB_COLOR = 7 };
#define FFP_ATTRIB_TEX(i) ((i) == 0 ? 1 : 2)
enum {
	SCE_GXM_COLOR_MASK_NONE = 0, SCE_GXM_COLOR_MASK_A = 1, SCE_GXM_COLOR_MASK_R = 2,
	SCE_GXM_COLOR_MASK_G = 4, SCE_GXM_COLOR_MASK_B = 8
};
enum { SCE_GXM_BLEND_FUNC_NONE, SCE_GXM_BLEND_FUNC_ADD };
enum {
	SCE_GXM_BLEND_FACTOR_ZERO, SCE_GXM_BLEND_FACTOR_ONE, SCE_GXM_BLEND_FACTOR_SRC_COLOR,
	SCE_GXM_BLEND_FACTOR_ONE_MINUS_SRC_COLOR, SCE_GXM_BLEND_FACTOR_SRC_ALPHA,
	SCE_GXM_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA, SCE_GXM_BLEND_FACTOR_DST_COLOR,
	SCE_GXM_BLEND_FACTOR_ONE_MINUS_DST_COLOR, SCE_GXM_BLEND_FACTOR_DST_ALPHA,
	SCE_GXM_BLEND_FACTOR_ONE_MINUS_DST_ALPHA, SCE_GXM_BLEND_FACTOR_SRC_ALPHA_SATURATE
};
struct {
	struct { uint8_t colorMask, colorFunc, alphaFunc, colorSrc, colorDst, alphaSrc, alphaDst; } info;
} blend_info;
unsigned blend_color_mask = 15U, blend_func_rgb = SCE_GXM_BLEND_FUNC_ADD,
	blend_func_a = SCE_GXM_BLEND_FUNC_ADD, blend_sfactor_rgb = 1U, blend_dfactor_rgb = 0U,
	blend_sfactor_a = 1U, blend_dfactor_a = 0U;
GLboolean blend_state, alpha_test_state, ffp_dirty_frag, fogging, renegade_projective_immediate;
GLenum alpha_func = GL_ALWAYS;
int alpha_op = ALWAYS, internal_fog_mode = DISABLED;
const int shading_mode = 0, point_sprite_state = 0, normalize = 0, ffp_vertex_attrib_fixed_mask = 0,
	ffp_vertex_attrib_fixed_pos_mask = 0, fast_perspective_correction_hint = 0, srgb_mode = 0;
struct texture_unit {
	int env_mode;
	combiner_state combiner;
	int rgb_scale, a_scale;
	uint32_t state;
};
texture_unit texture_units[TEXTURE_COORDS_NUM];
int server_texture_unit;
unsigned errors;
#define THREAD_SAFE()
#define SET_GL_ERROR(value) { ++errors; return; }
#define SET_GL_ERROR_WITH_VALUE(value, name) { ++errors; return; }
#include "vitagl_state.inc"

void glActiveTexture(GLenum unit) { server_texture_unit = static_cast<int>(unit - GL_TEXTURE0); }
void Capability(GLenum name, bool enabled)
{
	switch (name) {
	case GL_TEXTURE_2D:
		texture_units[server_texture_unit].state = enabled ? 2U : 0U;
		break;
	case GL_ALPHA_TEST:
		alpha_test_state = enabled;
		update_alpha_test_settings();
		break;
	case GL_BLEND:
		blend_state = enabled;
		if (enabled) change_blend_factor(); else change_blend_mask();
		break;
	default:
		break;
	}
}
void glEnable(GLenum name) { Capability(name, true); }
void glDisable(GLenum name) { Capability(name, false); }
void glAlphaFunc(GLenum function, GLfloat)
{
	alpha_func = function;
	update_alpha_test_settings();
}
void glColorMask(GLboolean red, GLboolean, GLboolean, GLboolean)
{
	blend_color_mask = red ? 15U : 0U;
	if (blend_state) change_blend_factor(); else change_blend_mask();
}
void glTexEnvfv(GLenum, GLenum, const GLfloat *) {}
GLenum glGetError() { const unsigned count = errors; errors = 0U; return count; }

// vitaGL's key for the current state, as reload_ffp_shaders computes it for
// an immediate draw with colour and one coordinate set per texture stage.
void Current_Key(shader_mask &mask, combiner_mask &cmb_mask)
{
	const bool attrs = true;
	const unsigned ffp_vertex_attrib_state = (1U << FFP_ATTRIB_POSITION) |
		(1U << FFP_ATTRIB_TEX(0)) | (1U << FFP_ATTRIB_TEX(1)) | (1U << FFP_ATTRIB_COLOR);
	unsigned draw_mask_state = ffp_vertex_attrib_state;
	mask.raw = 0U;
	cmb_mask.raw = 0U;
#include "vitagl_key.inc"
	(void)draw_mask_state;
}

// ---- renderer -----------------------------------------------------------
struct MeshMatDescClass { enum { MAX_TEX_STAGES = 2 }; };
static bool g_scene_fog = false;
struct Caps { bool Is_Fog_Allowed() const { return true; } };
struct DX8Wrapper {
	static unsigned Get_Fog_Color() { return 0U; }
	static bool Get_Fog_Enable() { return g_scene_fog; }
	static const Caps *Get_Current_Caps() { static Caps caps; return &caps; }
};
bool ShaderClass::ShaderDirty = true;
unsigned long ShaderClass::CurrentShader = 0;
bool ShaderClass::Is_Backface_Culling_Inverted() { return false; }
struct {
	uint64_t state_changes, backend_errors, texture_combiner_skips, texture_stage_enable_skips;
} g_statistics;
unsigned g_render_work_cache_mode = 15U;
uint64_t g_texture_env_writes, g_texture_env_skips;
bool g_original_shader_state_known, g_original_shader_culling_inverted;
uint32_t g_original_shader_state_bits;
bool g_logged_first_original_shader_state_skip, g_logged_first_state_cache_skip;
void Vita_Append_A22_Runtime_Breadcrumb(const char *, const char *, ...) {}
void Record_Texture_Unsupported_Stage(uint32_t) { ++errors; }
void Invalidate_Render_State_Cache(uint32_t) {}
// This program-key comparison supplies resident inputs for every enabled
// stage. The sampler draw regression also exercises missing and replaced images.
static unsigned resident_stages;
unsigned RenegadeVita_Prepare_DX8_Texture_Stages(unsigned active, uint32_t, uint32_t)
{
	if (active != resident_stages) ++errors;
	return active & resident_stages;
}
bool Apply_DX8_Render_State(uint32_t state, uint32_t value)
{
	if (state == D3DRS_FOGENABLE) {
		fogging = value != 0U;
		internal_fog_mode = fogging ? LINEAR : DISABLED; // fog mode is always GL_LINEAR
	}
	return true;
}
void Shadow_Alpha_Test(bool on) { Capability(GL_ALPHA_TEST, on); }
void Shadow_Alpha_Func(GLenum function, float reference) { glAlphaFunc(function, reference); }
void Shadow_Blend(bool on) { Capability(GL_BLEND, on); }
void Shadow_Blend_Func(GLenum source, GLenum destination) { glBlendFunc(source, destination); }
void Shadow_Depth_Func(GLenum) {}
void Shadow_Depth_Mask(GLboolean) {}
void Shadow_Color_Mask(GLboolean r, GLboolean g, GLboolean b, GLboolean a) { glColorMask(r, g, b, a); }
void Shadow_Cull(bool) {}
void Shadow_Cull_Face(GLenum) {}
using namespace RenegadeVitaRenderer;
#include "renderer_state.inc"

// ---- comparison -----------------------------------------------------------
using namespace RenegadeVitaFfpProgramSelect;

int main()
{
	std::vector<uint32_t> shaders;
	// Every field that reaches the program or its blend, with depth and cull
	// (which do not) left at one value each.
	for (uint32_t source = 0; source < ShaderClass::SRCBLEND_MAX; ++source)
	for (uint32_t destination = 0; destination < ShaderClass::DSTBLEND_MAX; ++destination)
	for (uint32_t color = 0; color < 2U; ++color)
	for (uint32_t fog = 0; fog < ShaderClass::FOG_MAX; ++fog)
	for (uint32_t gradient = 0; gradient < ShaderClass::GRADIENT_MAX; ++gradient)
	for (uint32_t texturing = 0; texturing < 2U; ++texturing)
	for (uint32_t alpha = 0; alpha < 2U; ++alpha) {
		// Unused post-detail functions must not change a one-texture key.
		for (uint32_t detail = 0; detail < 16U * 8U; ++detail) {
			if (destination != 0U && detail % 11U != 0U) continue;
			shaders.push_back((source << SHIFT_SRCBLEND) | (destination << SHIFT_DSTBLEND) |
				(color << SHIFT_COLORMASK) | (fog << SHIFT_FOG) |
				(gradient << SHIFT_PRIGRADIENT) | (texturing << SHIFT_TEXTURING) |
				(alpha << SHIFT_ALPHATEST) | ((detail / 8U) << SHIFT_POSTDETAILCOLORFUNC) |
				((detail % 8U) << SHIFT_POSTDETAILALPHAFUNC));
		}
	}
	std::set<std::array<uint32_t, 3>> programs;
	std::set<uint32_t> vertex_programs;
	for (unsigned index = 0U; index < kPrograms; ++index) {
		const ProgramKey key = Select(Program_Inputs(index));
		programs.insert({ key.fragment.mask, key.fragment.combiner_low, key.fragment.combiner_high });
		vertex_programs.insert(key.vertex);
	}
	if (programs.size() != kPrograms || vertex_programs.size() != kVertexPrograms) {
		fprintf(stderr, "enumeration repeats itself\n");
		return 1;
	}
	std::mt19937 random(20241224U);
	std::set<std::array<uint32_t, 3>> reached;
	unsigned long draws = 0UL;
	for (unsigned round = 0U; round < 16U; ++round) {
		std::shuffle(shaders.begin(), shaders.end(), random);
		for (const uint32_t bits : shaders) {
			const uint32_t dice = random();
			DrawInputs draw = {};
			draw.shader_bits = bits;
			draw.scene_fog = g_scene_fog = (dice & 1U) != 0U;
			draw.stage0 = (dice & 2U) != 0U;
			draw.stage1 = (dice & 4U) != 0U;
			resident_stages = (draw.stage0 ? 1U : 0U) | (draw.stage1 ? 2U : 0U);
			draw.projective = (dice & 8U) != 0U;
			const ShaderClass shader(bits);
			// Half of the draws are batches of the static mesh cache, which leave
			// out what their own combiner replaces.
			const bool cached = (dice & 16U) != 0U;
			if (cached) Begin_Batch_Texture_State(draw.stage0);
			Apply_Original_Shader_State(shader);
			Apply_Original_Texture_Stage_State(shader, draw.stage0, draw.stage1);
			if (cached) End_Batch_Texture_State();
			renegade_projective_immediate = draw.projective;
			shader_mask mask;
			combiner_mask combiner;
			Current_Key(mask, combiner);
			const auto &info = blend_info.info;
			const uint32_t blend = info.colorMask | (info.colorFunc << 8) | (info.alphaFunc << 12) |
				(info.colorSrc << 16) | (info.colorDst << 20) | (info.alphaSrc << 24) |
				(static_cast<uint32_t>(info.alphaDst) << 28);
			// A lone second stage: the program text cannot name stage 0's
			// combiner, vitaGL draws it as one modulated texture.
			const ProgramKey key = Select(draw);
			const std::array<uint32_t, 3> actual = { mask.raw & FRAGMENT_SHADER_MASK,
				combiner.pass0.raw, combiner.pass1.raw };
			const std::array<uint32_t, 3> expected = { key.fragment.mask,
				key.fragment.combiner_low, key.fragment.combiner_high };
			if (actual != expected || (mask.raw & VERTEX_SHADER_MASK) != key.vertex ||
				blend != key.blend || errors != 0U) {
				fprintf(stderr, "bits=%08X fog=%d stages=%d%d projective=%d errors=%u\n"
					" runs   v=%08X f=%08X:%08X:%08X blend=%08X\n"
					" listed v=%08X f=%08X:%08X:%08X blend=%08X\n", bits, draw.scene_fog,
					draw.stage0, draw.stage1, draw.projective, errors,
					mask.raw & VERTEX_SHADER_MASK, actual[0], actual[1], actual[2], blend,
					key.vertex, expected[0], expected[1], expected[2], key.blend);
				return 1;
			}
			if (programs.count(actual) == 0U || vertex_programs.count(key.vertex) == 0U) {
				fprintf(stderr, "bits=%08X selects a program outside the list\n", bits);
				return 1;
			}
			reached.insert(actual);
			++draws;
		}
	}
	printf("OK draws=%lu programs=%zu reached=%zu\n", draws, programs.size(), reached.size());
	return reached.size() == programs.size() ? 0 : 1;
}

// One side of vita_texture_stage_once_test.cpp.
#ifndef TEXTURE_STAGE_ONCE_TYPES
#define TEXTURE_STAGE_ONCE_TYPES
struct Combiner { uint32_t color_op, color_arg1, color_arg2, alpha_op, alpha_arg1, alpha_arg2; };
struct Batch { bool cached, plain, shader_known, texture0, texture1, changed0, changed1; ShaderClass shader; Combiner own[2]; };
#endif
namespace RUN {
static Model g_model;
static void glActiveTexture(GLenum unit) { g_model.active = unit - GL_TEXTURE0; }
static void glEnable(GLenum) { g_model.unit[g_model.active].enabled = true; }
static void glDisable(GLenum) { g_model.unit[g_model.active].enabled = false; }
static GLenum glGetError() { return GL_NO_ERROR; }
static void glTexEnvfv(GLenum, GLenum, const GLfloat *value) { memcpy(g_model.unit[g_model.active].constant, value, 16); ++g_model.writes; }
static void glTexEnvi(GLenum, GLenum name, GLint value)
{
	Unit &unit = g_model.unit[g_model.active];
	++g_model.writes;
	switch (name) {
	case GL_TEXTURE_ENV_MODE: unit.mode = value; break;
	case GL_COMBINE_RGB: unit.rgb[0] = value; break;
	case GL_COMBINE_ALPHA: unit.alpha[0] = value; break;
	default:
		if (name >= GL_SRC0_RGB && name <= GL_SRC2_RGB) unit.rgb[1 + name - GL_SRC0_RGB] = value;
		else if (name >= GL_OPERAND0_RGB && name <= GL_OPERAND2_RGB) unit.rgb[4 + name - GL_OPERAND0_RGB] = value;
		else if (name >= GL_SRC0_ALPHA && name <= GL_SRC2_ALPHA) unit.alpha[1 + name - GL_SRC0_ALPHA] = value;
		else if (name >= GL_OPERAND0_ALPHA && name <= GL_OPERAND2_ALPHA) unit.alpha[4 + name - GL_OPERAND0_ALPHA] = value;
		else abort();
	}
}
static struct { uint64_t state_changes, backend_errors, texture_combiner_skips, texture_stage_enable_skips; } g_statistics;
static uint32_t g_render_work_cache_mode = 1U, g_texture_env_skips, g_texture_env_writes;
static bool g_logged_first_state_cache_skip = true;
static void Record_Texture_Unsupported_Stage(uint32_t) { abort(); }
#include "extracted.inc"

static void Boundary_Combiner(uint32_t stage, const Combiner &c, bool texture)
{
	if (Texture_Combiner_Follows()) return;
	Apply_DX8_Texture_Stage_State(stage, c.color_op, c.color_arg1, c.color_arg2, c.alpha_op, c.alpha_arg1, c.alpha_arg2, texture);
}

static void Apply(const Batch &batch, const Combiner *stage_state)
{
	if (batch.cached) Begin_Batch_Texture_State(batch.texture0);
	if (!batch.shader_known) Shader_Environment(batch.shader);
	if (batch.texture0) {
		Set_Texture_Stage_Enabled(0U, true);
		if (batch.changed0) Boundary_Combiner(0U, stage_state[0], true);
	} else Set_Texture_Stage_Enabled(0U, false);
	if (batch.texture1) {
		Set_Texture_Stage_Enabled(1U, true);
		if (batch.changed1) Boundary_Combiner(1U, stage_state[1], true);
	} else Set_Texture_Stage_Enabled(1U, false);
	if (batch.plain) return;
	const bool textures[2] = { batch.texture0, batch.texture1 };
	for (uint32_t stage = 0U; stage < 2U; ++stage) {
		const Combiner &c = batch.own[stage];
		Apply_DX8_Texture_Stage_State(stage, c.color_op, c.color_arg1, c.color_arg2, c.alpha_op, c.alpha_arg1, c.alpha_arg2, textures[stage]);
	}
	if (batch.cached) End_Batch_Texture_State();
}
}

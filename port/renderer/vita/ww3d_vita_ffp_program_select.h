#pragma once

// Which vitaGL fixed-function program a draw selects, as a pure function of
// the few values that reach it. Every draw of this title applies its
// ShaderClass through Apply_Original_Shader_State and
// Apply_Original_Texture_Stage_State, so the inputs below are complete and
// the set of programs is finite. The shipped program set, the pre-warm list
// and the census of the retail data are all made from this one function;
// test_vita_ffp_program_set compares it with the renderer's own state code
// running on vitaGL's own key code for every input.
//
// Keys are canonical (vitagl-ffp-program-set.patch): combiner operands that
// the function does not read, and the second stage of a one-texture draw,
// are zero. Vita and host; no GL or platform header.

#include "ww3d_vita_ffp_program_keys.h"
#include "ww3d_vita_render_state_contract.h"

#include <stdint.h>

namespace RenegadeVitaFfpProgramSelect {

struct DrawInputs {
	uint32_t shader_bits;   // ShaderClass::Get_Bits()
	bool scene_fog;         // DX8Wrapper fog enabled and allowed
	bool stage0;            // a texture is bound to stage 0
	bool stage1;            // a texture is bound to stage 1 for this draw
	bool projective;        // any stage divides by a projected coordinate
};

struct ProgramKey {
	uint32_t vertex;
	RenegadeVitaFfpProgramKeys::FragmentKey fragment;
	uint32_t blend;         // SceGxmBlendInfo selecting the patched variant
};

// vitaGL enum values stored in the key (source/ffp_program_key.h).
enum {
	ENV_MODULATE = 0, ENV_ADD = 3, ENV_REPLACE = 4, ENV_SUBTRACT = 5, ENV_COMBINE = 6,
	ENV_INTERPOLATE = 2,
	SOURCE_TEXTURE = 0, SOURCE_CONSTANT = 1, SOURCE_PRIMARY = 2, SOURCE_PREVIOUS = 3,
	OPERAND_COLOR = 0, OPERAND_ALPHA = 2,
	ALPHA_GEQUAL = 0, ALPHA_LEQUAL = 4, ALPHA_ALWAYS = 7,
	FOG_LINEAR = 0, FOG_NONE = 3
};

struct CombinerHalf {
	unsigned function;
	unsigned source[3];
	unsigned operand[3];
};

inline CombinerHalf Half(unsigned function, unsigned operand, unsigned source0,
	unsigned source1 = 0U, unsigned source2 = 0U, unsigned operand2 = 0U)
{
	CombinerHalf half = { function, { source0, source1, source2 }, { operand, 0U, 0U } };
	if (function != ENV_REPLACE) half.operand[1] = operand;
	if (function == ENV_INTERPOLATE) half.operand[2] = operand2;
	return half;
}

inline uint32_t Pack_Combiner(const CombinerHalf &rgb, const CombinerHalf &alpha)
{
	uint32_t raw = rgb.function | (alpha.function << 3);
	for (unsigned argument = 0U; argument < 3U; ++argument) {
		raw |= (rgb.operand[argument] | (alpha.operand[argument] << 2) |
			(rgb.source[argument] << 4) | (alpha.source[argument] << 6)) << (6U + argument * 8U);
	}
	return raw;
}

inline uint32_t Primary_Combiner(const ShaderClass &shader, bool texturing)
{
	if (!texturing) {
		return Pack_Combiner(Half(ENV_REPLACE, OPERAND_COLOR, SOURCE_PREVIOUS),
			Half(ENV_REPLACE, OPERAND_ALPHA, SOURCE_PREVIOUS));
	}
	switch (shader.Get_Primary_Gradient()) {
	case ShaderClass::GRADIENT_DISABLE:
		return Pack_Combiner(Half(ENV_REPLACE, OPERAND_COLOR, SOURCE_TEXTURE),
			Half(ENV_REPLACE, OPERAND_ALPHA, SOURCE_TEXTURE));
	case ShaderClass::GRADIENT_ADD:
		return Pack_Combiner(Half(ENV_ADD, OPERAND_COLOR, SOURCE_TEXTURE, SOURCE_PRIMARY),
			Half(ENV_MODULATE, OPERAND_ALPHA, SOURCE_TEXTURE, SOURCE_PRIMARY));
	default:
		return Pack_Combiner(Half(ENV_MODULATE, OPERAND_COLOR, SOURCE_TEXTURE, SOURCE_PRIMARY),
			Half(ENV_MODULATE, OPERAND_ALPHA, SOURCE_TEXTURE, SOURCE_PRIMARY));
	}
}

inline CombinerHalf Detail_Color(const ShaderClass &shader)
{
	switch (shader.Get_Post_Detail_Color_Func()) {
	case ShaderClass::DETAILCOLOR_DETAIL:
		return Half(ENV_REPLACE, OPERAND_COLOR, SOURCE_TEXTURE);
	case ShaderClass::DETAILCOLOR_SCALE:
		return Half(ENV_MODULATE, OPERAND_COLOR, SOURCE_TEXTURE, SOURCE_PREVIOUS);
	case ShaderClass::DETAILCOLOR_INVSCALE:
		return Half(ENV_INTERPOLATE, OPERAND_COLOR, SOURCE_CONSTANT, SOURCE_TEXTURE,
			SOURCE_PREVIOUS, OPERAND_COLOR);
	case ShaderClass::DETAILCOLOR_ADD:
		return Half(ENV_ADD, OPERAND_COLOR, SOURCE_TEXTURE, SOURCE_PREVIOUS);
	case ShaderClass::DETAILCOLOR_SUB:
		return Half(ENV_SUBTRACT, OPERAND_COLOR, SOURCE_TEXTURE, SOURCE_PREVIOUS);
	case ShaderClass::DETAILCOLOR_SUBR:
		return Half(ENV_SUBTRACT, OPERAND_COLOR, SOURCE_PREVIOUS, SOURCE_TEXTURE);
	case ShaderClass::DETAILCOLOR_BLEND:
		return Half(ENV_INTERPOLATE, OPERAND_COLOR, SOURCE_TEXTURE, SOURCE_PREVIOUS,
			SOURCE_TEXTURE, OPERAND_ALPHA);
	case ShaderClass::DETAILCOLOR_DETAILBLEND:
		return Half(ENV_INTERPOLATE, OPERAND_COLOR, SOURCE_TEXTURE, SOURCE_PREVIOUS,
			SOURCE_PREVIOUS, OPERAND_ALPHA);
	default:
		return Half(ENV_REPLACE, OPERAND_COLOR, SOURCE_PREVIOUS);
	}
}

inline CombinerHalf Detail_Alpha(const ShaderClass &shader)
{
	switch (shader.Get_Post_Detail_Alpha_Func()) {
	case ShaderClass::DETAILALPHA_DETAIL:
		return Half(ENV_REPLACE, OPERAND_ALPHA, SOURCE_TEXTURE);
	case ShaderClass::DETAILALPHA_SCALE:
		return Half(ENV_MODULATE, OPERAND_ALPHA, SOURCE_TEXTURE, SOURCE_PREVIOUS);
	case ShaderClass::DETAILALPHA_INVSCALE:
		return Half(ENV_INTERPOLATE, OPERAND_ALPHA, SOURCE_CONSTANT, SOURCE_TEXTURE,
			SOURCE_PREVIOUS, OPERAND_ALPHA);
	default:
		return Half(ENV_REPLACE, OPERAND_ALPHA, SOURCE_PREVIOUS);
	}
}

inline uint32_t Blend_Factor(RenegadeVitaRenderer::BlendFactorContract factor)
{
	// SceGxmBlendFactor lists the six factors ShaderClass knows in this order.
	return static_cast<uint32_t>(factor);
}

inline ProgramKey Select(const DrawInputs &draw)
{
	const ShaderClass shader(draw.shader_bits);
	const RenegadeVitaRenderer::ShaderStateContract state =
		RenegadeVitaRenderer::Translate_Shader_State(shader);
	const bool texturing = shader.Get_Texturing() == ShaderClass::TEXTURING_ENABLE;
	const unsigned textures = (draw.stage0 ? 1U : 0U) + (draw.stage1 ? 1U : 0U);
	const uint32_t alpha = !state.alpha_test ? ALPHA_ALWAYS :
		state.alpha_compare == ShaderClass::PASS_LEQUAL ? ALPHA_LEQUAL : ALPHA_GEQUAL;
	const uint32_t fog = draw.scene_fog && shader.Get_Fog_Func() != ShaderClass::FOG_DISABLE ?
		FOG_LINEAR : FOG_NONE;
	const uint32_t shared = (textures << 3) | (1U << 5) | (draw.projective ? 0x80000000U : 0U);

	ProgramKey key = {};
	key.vertex = shared;
	key.fragment.mask = shared | alpha | (fog << 6);
	if (draw.stage0) {
		key.fragment.mask |= ENV_COMBINE << 15;
		key.fragment.combiner_low = Primary_Combiner(shader, texturing);
		if (draw.stage1) {
			key.fragment.mask |= ENV_COMBINE << 18;
			key.fragment.combiner_high = texturing ?
				Pack_Combiner(Detail_Color(shader), Detail_Alpha(shader)) :
				Primary_Combiner(shader, false);
		}
	}
	// A lone second stage is drawn by vitaGL as one plainly modulated texture.

	const uint32_t color_mask = state.color_write ? 15U : 0U;
	if (state.blend) {
		const uint32_t source = Blend_Factor(state.source_blend);
		const uint32_t destination = Blend_Factor(state.destination_blend);
		key.blend = color_mask | (1U << 8) | (1U << 12) | (source << 16) |
			(destination << 20) | (source << 24) | (destination << 28);
	} else {
		// vitaGL's fixed value while GL_BLEND is off.
		key.blend = color_mask | (4U << 16) | (5U << 20) | (1U << 24);
	}
	return key;
}

// Every program there is: kPrograms inputs with kPrograms different fragment
// keys. Vertex programs depend on two of the inputs only and repeat.
enum {
	kBases = 3,             // primary gradient: disabled, added, modulated
	kDetails = 9 * 4,       // post-detail colour and alpha functions
	kStageSets = 4 + kBases + kBases * kDetails,
	kPrograms = 12 * kStageSets,
	kVertexPrograms = 6
};

inline DrawInputs Program_Inputs(unsigned index)
{
	const unsigned variant = index % 12U;
	unsigned set = index / 12U;
	const unsigned alpha = variant / 4U;
	DrawInputs draw = {};
	draw.scene_fog = (variant & 1U) != 0U;
	draw.projective = (variant & 2U) != 0U;
	// Alpha test off, on, and on with the inverted source alpha.
	const uint32_t shared = (alpha != 0U ? 1U << SHIFT_ALPHATEST : 0U) |
		((alpha == 2U ? ShaderClass::SRCBLEND_ONE_MINUS_SRC_ALPHA :
			ShaderClass::SRCBLEND_ONE) << SHIFT_SRCBLEND) |
		(ShaderClass::FOG_ENABLE << SHIFT_FOG) | (1U << SHIFT_COLORMASK);
	static const unsigned gradients[kBases] = { ShaderClass::GRADIENT_DISABLE,
		ShaderClass::GRADIENT_ADD, ShaderClass::GRADIENT_MODULATE };
	draw.shader_bits = shared;
	if (set == 0U) return draw;                     // no texture
	draw.stage0 = set != 1U;
	draw.stage1 = set == 1U || set == 3U || set >= 4U + kBases;
	if (set <= 3U) return draw;                     // bound but not textured
	set -= 4U;
	unsigned gradient = set;
	if (set >= kBases) {
		const unsigned detail = (set - kBases) % kDetails;
		gradient = (set - kBases) / kDetails;
		draw.shader_bits |= ((detail / 4U) << SHIFT_POSTDETAILCOLORFUNC) |
			((detail % 4U) << SHIFT_POSTDETAILALPHAFUNC);
	}
	draw.shader_bits |= (1U << SHIFT_TEXTURING) | (gradients[gradient] << SHIFT_PRIGRADIENT);
	return draw;
}

} // namespace RenegadeVitaFfpProgramSelect

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita

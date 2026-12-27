#pragma once

// First-run Performance defaults for the Vita, expressed only in values the
// original option system can hold. On the PC, WWConfig's AutoConfigSettings
// (Code/Tools/WWConfig/PerformanceConfigDialog.cpp) wrote the System Settings
// registry values once from the detected hardware class, and the in-game
// Performance tab (dlgconfigperformancetab.cpp) overrode them afterwards.
// The Vita has no WWConfig run, so a missing Performance record resolves to
// the values below; a record saved by the original Performance tab always
// wins. Engine-independent so host tests can check it without WW3D/WWPhys.
#include "renegade_vita_user_settings.h"

// Optional build overrides, each limited to an original option value:
//   RENEGADE_VITA_DEFAULT_GEOMETRY_DETAIL  original Geometry detail slider
//     (0=Low, 1=Medium, 2=High); unset uses the AutoConfigSettings budget.
//   RENEGADE_VITA_DEFAULT_SURFACE_EFFECT_DETAIL  SurfaceEffectsManager mode
//     (0=Off, 1=No Emitters, 2=Full).
//   RENEGADE_VITA_DEFAULT_SHADOW_MODE  original Shadow_Mode
//     (0=None, 1=Blobs, 2=Blobs plus, 3=Rendered).
//   RENEGADE_VITA_DEFAULT_STATIC_PROJECTORS  original Static_Projectors (0, 1).
// A PC without registry entries used blobs plus and static projectors, both in
// SystemSettings and in the Performance tab. Blobs plus adds a rendered shadow
// only for objects that ask for one. No object does, so blobs draws the same
// picture without the unused shadow texture and its depth buffer.
#ifndef RENEGADE_VITA_DEFAULT_SURFACE_EFFECT_DETAIL
#define RENEGADE_VITA_DEFAULT_SURFACE_EFFECT_DETAIL 2
#endif
static_assert(RENEGADE_VITA_DEFAULT_SURFACE_EFFECT_DETAIL >= 0 &&
	RENEGADE_VITA_DEFAULT_SURFACE_EFFECT_DETAIL <= 2, "original surface effect mode");
// Particle buffers share the dynamic budget with characters and vehicles. With
// the Low budget of 0 every buffer stays at the least detail its size on screen
// allows, which for bullet impacts, footsteps and small explosions is no
// particle at all, while their emitters still run. PhysicsSceneClass gives
// particle buffers this budget of their own whenever the dynamic budget is
// smaller. 0 restores the shared budget.
#ifndef RENEGADE_VITA_PARTICLE_LOD_BUDGET
#define RENEGADE_VITA_PARTICLE_LOD_BUDGET 2000
#endif
static_assert(RENEGADE_VITA_PARTICLE_LOD_BUDGET >= 0 &&
	RENEGADE_VITA_PARTICLE_LOD_BUDGET <= 10000, "original budget range");
// Rendered (3) gives soldiers and vehicles a shadow of their own shape. On the
// console the slowest missions lost no more by it than two equal runs differ;
// the opening film of M13, with 26 shadow parts in view, 2.7 ms a frame. A level
// without memory for the shadow textures shows blobs.
#ifndef RENEGADE_VITA_DEFAULT_SHADOW_MODE
#define RENEGADE_VITA_DEFAULT_SHADOW_MODE 3
#endif
#ifndef RENEGADE_VITA_DEFAULT_STATIC_PROJECTORS
#define RENEGADE_VITA_DEFAULT_STATIC_PROJECTORS 1
#endif
static_assert(RENEGADE_VITA_DEFAULT_SHADOW_MODE >= 0 && RENEGADE_VITA_DEFAULT_SHADOW_MODE <= 3 &&
	RENEGADE_VITA_DEFAULT_STATIC_PROJECTORS >= 0 && RENEGADE_VITA_DEFAULT_STATIC_PROJECTORS <= 1,
	"original shadow options");
#if defined(RENEGADE_VITA_DEFAULT_GEOMETRY_DETAIL)
static_assert(RENEGADE_VITA_DEFAULT_GEOMETRY_DETAIL >= 0 &&
	RENEGADE_VITA_DEFAULT_GEOMETRY_DETAIL <= 2, "original geometry detail position");
#endif

namespace RenegadeVitaPerformanceDefaults {

// Hardware facts consumed by the original AutoConfigSettings.
struct OriginalAutoConfigInputs {
	bool dxtc;               // caps.Support_DXTC()
	bool hardware_tnl;       // caps.Support_TnL()
	bool high_end_processor; // SSE, or AMD Athlon or later
	bool render_to_texture;  // caps.Support_Render_To_Texture_Format(display)
};

// System Settings registry values written by the original AutoConfigSettings.
struct OriginalAutoConfig {
	int texture_resolution;  // Texture_Resolution (WW3D texture reduction)
	int dynamic_lod_budget;  // Dynamic_LOD_Budget
	int static_lod_budget;   // Static_LOD_Budget
	int shadow_mode;         // Shadow_Mode
	int static_shadows;      // Static_Projectors
	int surface_effect;      // Surface_Effect_Detail
	int particle_detail;     // Particle_Detail
};

// Transcription of the original decision table, kept branch-for-branch.
inline OriginalAutoConfig Original_Auto_Config(const OriginalAutoConfigInputs &in)
{
	OriginalAutoConfig out = {};
	out.texture_resolution = in.dxtc ? 0 : 1;
	if (in.hardware_tnl) {
		out.dynamic_lod_budget = out.static_lod_budget = 10000;
	} else if (in.high_end_processor) {
		out.dynamic_lod_budget = out.static_lod_budget = 5000;
	} else {
		out.dynamic_lod_budget = out.static_lod_budget = 0;
	}
	if (in.render_to_texture) {
		out.shadow_mode = in.hardware_tnl ? 3 : 2;
		out.static_shadows = in.hardware_tnl ? 1 : 0;
	} else {
		out.static_shadows = 0;
		out.shadow_mode = in.high_end_processor ? 1 : 0;
	}
	if (in.hardware_tnl) out.surface_effect = 2;
	else out.surface_effect = in.high_end_processor ? 1 : 0;
	if (in.hardware_tnl && in.high_end_processor) out.particle_detail = 2;
	else if (in.hardware_tnl || in.high_end_processor) out.particle_detail = 1;
	else out.particle_detail = 0;
	return out;
}

// The Vita classified against those inputs: DXT upload and render targets
// exist at the DX8 boundary; measured frames are CPU-bound in the mesh/skin
// boundary, so neither hardware T&L headroom nor an SSE-class CPU applies.
inline OriginalAutoConfigInputs Vita_Auto_Config_Inputs()
{
	const OriginalAutoConfigInputs in = {true, false, false, true};
	return in;
}

// Original Performance tab Geometry detail -> budget (MAX_LOD_LOW/MED/HIGH),
// written to both the static and dynamic budget like the original On_Apply.
inline int Original_Geometry_Detail_Budget(int geometry_detail)
{
	return geometry_detail <= 0 ? 0 : (geometry_detail == 1 ? 5000 : 10000);
}

// Fields of the persisted Performance record (value[9..14]).
struct Performance {
	unsigned static_budget;
	unsigned dynamic_budget;
	unsigned texture_reduction;
	unsigned surface_effect_mode;
	unsigned shadow_mode;       // PhysicsSceneClass::ShadowEnum
	unsigned static_projectors; // projected shadows of trees and other scenery
};

inline Performance Vita_Default()
{
	const OriginalAutoConfig original = Original_Auto_Config(Vita_Auto_Config_Inputs());
	Performance p = {};
#if defined(RENEGADE_VITA_DEFAULT_GEOMETRY_DETAIL)
	const int budget = Original_Geometry_Detail_Budget(RENEGADE_VITA_DEFAULT_GEOMETRY_DETAIL);
	p.static_budget = static_cast<unsigned>(budget);
	p.dynamic_budget = static_cast<unsigned>(budget);
#else
	p.static_budget = static_cast<unsigned>(original.static_lod_budget);
	p.dynamic_budget = static_cast<unsigned>(original.dynamic_lod_budget);
#endif
	p.texture_reduction = static_cast<unsigned>(original.texture_resolution);
	// Off would also silence footstep/impact/tread sounds and decals, so the
	// engine's own MODE_FULL initializer stays unless deliberately changed.
	p.surface_effect_mode = RENEGADE_VITA_DEFAULT_SURFACE_EFFECT_DETAIL;
	p.shadow_mode = RENEGADE_VITA_DEFAULT_SHADOW_MODE;
	p.static_projectors = RENEGADE_VITA_DEFAULT_STATIC_PROJECTORS;
	return p;
}

// A saved Performance record always overrides the first-run defaults.
inline Performance Effective(const RenegadeVitaUserSettings::Record &r)
{
	Performance p = Vita_Default();
	if ((r.value[0] & RenegadeVitaUserSettings::Performance) != 0) {
		p.static_budget = r.value[9];
		p.dynamic_budget = r.value[10];
		p.texture_reduction = r.value[11];
		p.surface_effect_mode = r.value[12];
	}
	// A record from before the shadow options holds no choice about them.
	if ((r.value[0] & RenegadeVitaUserSettings::Shadows) != 0) {
		p.shadow_mode = r.value[13];
		p.static_projectors = r.value[14];
	}
	return p;
}

// Rendered shadows need textures of their own. A level that has no memory for
// them shows blobs, and the stored choice waits for the next level: saving what
// the scene shows must not replace it.
inline unsigned Shadow_Mode_Shown(unsigned wanted, bool no_memory)
{
	return no_memory && wanted > 1U ? 1U : wanted;
}
inline unsigned Shadow_Mode_To_Store(unsigned shown, unsigned stored, bool no_memory)
{
	return no_memory && shown == 1U && stored > 1U ? stored : shown;
}

// "RVSH1 M S\n" in shadow-mode-v1.flag replaces both shadow values for a test
// run, so that one build can be compared with and without shadows. The options
// record stays as it is.
inline bool Parse_Shadow_Override(const char *text, size_t size, Performance &p)
{
	if (size != 10U || memcmp(text, "RVSH1 ", 6U) != 0 || text[6] < '0' || text[6] > '3' ||
		text[7] != ' ' || text[8] < '0' || text[8] > '1' || text[9] != '\n') return false;
	p.shadow_mode = static_cast<unsigned>(text[6] - '0');
	p.static_projectors = static_cast<unsigned>(text[8] - '0');
	return true;
}

} // namespace RenegadeVitaPerformanceDefaults

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita

#pragma once

#include "renegade_vita_user_settings.h"
#include "renegade_vita_performance_defaults.h"
#include "wwaudio.h"
#include "ww3d.h"
#include "pscene.h"
#include "surfaceeffects.h"

#include <stdio.h>

namespace RenegadeVitaOptions {
inline bool Save_Audio(WWAudioClass &audio)
{
	using namespace RenegadeVitaUserSettings;
	Record r = TabEdit::Current();
	r.value[0] |= Audio;
	const float volumes[] = {audio.Get_Sound_Effects_Volume(), audio.Get_Music_Volume(),
		audio.Get_Dialog_Volume(), audio.Get_Cinematic_Volume()};
	for (int i = 0; i < 4; ++i) {
		if (!(volumes[i] >= 0 && volumes[i] <= 1)) return false;
		r.value[i + 1] = static_cast<unsigned>(volumes[i] * 100.0F + 0.5F);
	}
	r.value[5] = audio.Are_Sound_Effects_On();
	r.value[6] = audio.Is_Music_On();
	r.value[7] = audio.Is_Dialog_On();
	r.value[8] = audio.Is_Cinematic_Sound_On();
	return TabEdit::Submit(r);
}

inline void Apply_Audio(WWAudioClass &audio)
{
	using namespace RenegadeVitaUserSettings;
	const Record &r = State().record;
	if ((r.value[0] & Audio) == 0) {
		// The Vita opens the device without the desktop registry. Let
		// WWAudio read the same INI settings and supply its own defaults.
		int music, effects, dialog, cinematic;
		audio.Load_Default_Volume(music, effects, dialog, cinematic);
		audio.Set_Music_Volume(music / 100.0F);
		audio.Set_Sound_Effects_Volume(effects / 100.0F);
		audio.Set_Dialog_Volume(dialog / 100.0F);
		audio.Set_Cinematic_Volume(cinematic / 100.0F);
		return;
	}
	audio.Set_Sound_Effects_Volume(r.value[1] / 100.0F);
	audio.Set_Music_Volume(r.value[2] / 100.0F);
	audio.Set_Dialog_Volume(r.value[3] / 100.0F);
	audio.Set_Cinematic_Volume(r.value[4] / 100.0F);
	audio.Allow_Sound_Effects(r.value[5] != 0);
	audio.Allow_Music(r.value[6] != 0);
	audio.Allow_Dialog(r.value[7] != 0);
	audio.Allow_Cinematic_Sound(r.value[8] != 0);
}

inline bool Save_Performance(const RenegadeVitaPerformanceDefaults::Performance &p)
{
	using namespace RenegadeVitaUserSettings;
	Record r = TabEdit::Current();
	r.value[0] |= Performance | Shadows;
	r.value[9] = p.static_budget;
	r.value[10] = p.dynamic_budget;
	r.value[11] = p.texture_reduction;
	r.value[12] = p.surface_effect_mode;
	r.value[13] = p.shadow_mode;
	r.value[14] = p.static_projectors;
	return TabEdit::Submit(r);
}

// Read once. The two values count only when this returns true.
inline bool Shadow_Override(RenegadeVitaPerformanceDefaults::Performance &p)
{
	static RenegadeVitaPerformanceDefaults::Performance replaced = {};
	static int state = -1;
	if (state < 0) {
		state = 0;
#if defined(__vita__)
		if (FILE *file = fopen("ux0:data/renegade/user/config/shadow-mode-v1.flag", "rb")) {
			char text[11] = {};
			const size_t size = fread(text, 1U, sizeof(text), file);
			state = !ferror(file) &&
				RenegadeVitaPerformanceDefaults::Parse_Shadow_Override(text, size, replaced);
			fclose(file);
		}
#endif
	}
	if (state == 0) return false;
	p.shadow_mode = replaced.shadow_mode;
	p.static_projectors = replaced.static_projectors;
	return true;
}

// Set for a level that has no memory for the textures of rendered shadows.
inline bool &No_Rendered_Shadows()
{
	static bool no_memory = false;
	return no_memory;
}

inline bool Save_Performance(PhysicsSceneClass &scene)
{
	int stat = 0, dynamic = 0;
	scene.Get_Polygon_Budgets(&stat, &dynamic);
	if (stat < 0 || dynamic < 0) return false;
	RenegadeVitaPerformanceDefaults::Performance p = {
		unsigned(stat), unsigned(dynamic), unsigned(WW3D::Get_Texture_Reduction()),
		unsigned(SurfaceEffectsManager::Get_Mode()), unsigned(scene.Get_Shadow_Mode()),
		scene.Are_Static_Projectors_Enabled() ? 1U : 0U};
	const RenegadeVitaPerformanceDefaults::Performance stored =
		RenegadeVitaPerformanceDefaults::Effective(RenegadeVitaUserSettings::State().record);
	p.shadow_mode = RenegadeVitaPerformanceDefaults::Shadow_Mode_To_Store(
		p.shadow_mode, stored.shadow_mode, No_Rendered_Shadows());
	// A test run shows its own shadow values in the scene; keep the stored ones.
	RenegadeVitaPerformanceDefaults::Performance replaced = p;
	if (Shadow_Override(replaced)) {
		p.shadow_mode = stored.shadow_mode;
		p.static_projectors = stored.static_projectors;
	}
	return Save_Performance(p);
}

// The stored choice, or that of a test run.
inline RenegadeVitaPerformanceDefaults::Performance Wanted_Shadows()
{
	RenegadeVitaPerformanceDefaults::Performance p =
		RenegadeVitaPerformanceDefaults::Effective(RenegadeVitaUserSettings::State().record);
	Shadow_Override(p);
	return p;
}

// SystemSettings::Apply_All did this on the PC. A scene starts with no shadow
// mode and both projector lists off.
inline void Apply_Shadows(PhysicsSceneClass &scene)
{
	static_assert(PhysicsSceneClass::SHADOW_MODE_HARDWARE == 3, "record stores original mode values");
	RenegadeVitaPerformanceDefaults::Performance p = Wanted_Shadows();
	p.shadow_mode = RenegadeVitaPerformanceDefaults::Shadow_Mode_Shown(p.shadow_mode, No_Rendered_Shadows());
	scene.Enable_Dynamic_Projectors(p.shadow_mode != PhysicsSceneClass::SHADOW_MODE_NONE);
	scene.Enable_Static_Projectors(p.static_projectors != 0);
	scene.Set_Shadow_Mode(static_cast<PhysicsSceneClass::ShadowEnum>(p.shadow_mode));
}

// A saved Performance record wins; otherwise the original-option first-run
// defaults stand in for the System Settings WWConfig would have written.
inline void Apply_Performance(PhysicsSceneClass &scene)
{
	static_assert(SurfaceEffectsManager::MODE_FULL == 2, "record stores original mode values");
	const RenegadeVitaPerformanceDefaults::Performance p =
		RenegadeVitaPerformanceDefaults::Effective(RenegadeVitaUserSettings::State().record);
	scene.Set_Polygon_Budgets(p.static_budget, p.dynamic_budget);
	WW3D::Set_Texture_Reduction(p.texture_reduction);
	SurfaceEffectsManager::Set_Mode(static_cast<SurfaceEffectsManager::MODE>(p.surface_effect_mode));
	Apply_Shadows(scene);
}
} // namespace RenegadeVitaOptions

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita

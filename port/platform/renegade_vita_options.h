#pragma once

#include "renegade_vita_user_settings.h"
#include "renegade_vita_performance_defaults.h"
#include "wwaudio.h"
#include "ww3d.h"
#include "pscene.h"
#include "surfaceeffects.h"

namespace RenegadeVitaOptions {
inline bool Save_Audio(WWAudioClass &audio)
{
	using namespace RenegadeVitaUserSettings;
	Record r = State().record;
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
	return Save(r);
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
	Record r = State().record;
	r.value[0] |= Performance;
	r.value[9] = p.static_budget;
	r.value[10] = p.dynamic_budget;
	r.value[11] = p.texture_reduction;
	r.value[12] = p.surface_effect_mode;
	return Save(r);
}

inline bool Save_Performance(PhysicsSceneClass &scene)
{
	int stat = 0, dynamic = 0;
	scene.Get_Polygon_Budgets(&stat, &dynamic);
	if (stat < 0 || dynamic < 0) return false;
	return Save_Performance(RenegadeVitaPerformanceDefaults::Performance{
		unsigned(stat), unsigned(dynamic), unsigned(WW3D::Get_Texture_Reduction()),
		unsigned(SurfaceEffectsManager::Get_Mode())});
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
}
} // namespace RenegadeVitaOptions

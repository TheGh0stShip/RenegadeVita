// RVTP1 tutorial first-use preparation (M00_Tutorial.mix only, default on).
// Included by a31_vita_runtime.cpp inside its anonymous namespace, after the
// RVPL1 helpers it reuses (Level_Preload_Memory_Floor_Reached,
// Add_Level_Preload_Reference, Prewarm_Level_Sound_Definition,
// Prepare_Explosion_Choice, A35_Vita_Warm_Render_Obj); not a standalone
// translation unit. Called from Prepare_Original_Level_Loading_Resources.
//
// A user config file containing exactly "RVTP1 <hex>\n" selects a mask:
// bit 0 tutorial weapons (third-person, back and first-person models,
// first-person weapon/hands animations, clip, projectile, muzzle-flash and
// shell models, HUD weapon icons), bit 1 preset models and killed or
// projectile explosions, bit 2 decoded-PCM sounds (weapon, explosion,
// pick-up, HUD help text, EVA objectives), bit 3 the tutorial weapons' hold
// styles added to the RVPL1 soldier animation set (needs RVPL1 bit 0).
// "RVTP1 F\n" is the default, "RVTP1 0\n" switches it off. Roots:
// a35_tutorial_prewarm.h, their assets: a35_tutorial_prewarm_plan.h. Like RVPL1 this
// only loads original assets through their original owners; it creates no
// game object and changes no script, spawn, timing or RNG state.
enum {
	TUTORIAL_PREWARM_WEAPONS = 1U,
	TUTORIAL_PREWARM_PRESETS = 2U,
	TUTORIAL_PREWARM_SOUNDS = 4U,
	TUTORIAL_PREWARM_HOLD_STYLES = 8U,
	TUTORIAL_PREWARM_DEFAULT = 15U
};

static unsigned Read_Tutorial_Prewarm_Mode()
{
	unsigned mode = TUTORIAL_PREWARM_DEFAULT;
	FILE *file = fopen("ux0:data/renegade/user/config/tutorial-prewarm-v1.flag", "rb");
	if (file != NULL) {
		char value[9] = {};
		const size_t size = fread(value, 1U, sizeof(value), file);
		const bool read_ok = !ferror(file);
		fclose(file);
		if (read_ok && size == 8U && memcmp(value, "RVTP1 ", 6U) == 0 && value[7] == '\n') {
			const char digit = value[6];
			if (digit >= '0' && digit <= '9') mode = static_cast<unsigned>(digit - '0');
			else if (digit >= 'A' && digit <= 'F') mode = static_cast<unsigned>(digit - 'A' + 10);
			else if (digit >= 'a' && digit <= 'f') mode = static_cast<unsigned>(digit - 'a' + 10);
		}
	}
	return mode;
}

#include "a35_tutorial_prewarm_plan.h"
#include "a35_weapon_view_prepare.h"

static void Warm_First_Person_Weapon(const char *filename, unsigned &models,
	unsigned &animations, unsigned &animation_misses)
{
	if (!Prepare_First_Person_Weapon(filename, models, animations, animation_misses,
			A35_Vita_Warm_Render_Obj) && filename && *filename) {
		A30_Vita_Log("A4 first-person preparation: model=%s created=0\n", filename);
	}
}

// Loads the plan on the loading screen, most valuable first: first-person
// weapon sets, weapon models, explosions, sounds, then preset models (most
// are already in m00_tutorial.dep). Each indivisible original load is
// preceded by the 3 s budget check and the shared free-memory floor; the original loading screen is redrawn as the
// other preparation steps do.
static void Warm_Tutorial_First_Use_Resources(A31VitaLoadingPresenter &presenter,
	const char *label, unsigned mode, const TutorialPrewarmPlan &plan, A35SoundReadahead *ahead)
{
	const uint64_t started_us = sceKernelGetProcessTimeWide();
	const uint64_t time_limit_us = 3000000ULL;
	unsigned steps = 0U;
	bool memory_floor = false, time_limit = false;
	const auto may_continue = [&]() -> bool {
		if (time_limit || memory_floor) return false;
		if (steps % 4U == 0U && Level_Preload_Memory_Floor_Reached()) {
			memory_floor = true;
			return false;
		}
		if (sceKernelGetProcessTimeWide() - started_us > time_limit_us) {
			time_limit = true;
			return false;
		}
		if (steps != 0U && steps % 8U == 0U) {
			presenter.Render_Original_Progress("after_tutorial_first_use_prepare");
		}
		++steps;
		return true;
	};
	WW3DAssetManager *assets = WW3DAssetManager::Get_Instance();
	unsigned first_person_models = 0U, animations = 0U, animation_misses = 0U, icons = 0U;
	unsigned weapon_models = 0U, weapon_attempts = 0U;
	if ((mode & TUTORIAL_PREWARM_WEAPONS) != 0U && assets != NULL) {
		std::vector<std::string> icon_names;
		for (const TutorialPrewarmWeapon &weapon : plan.weapons) {
			if (!weapon.first_person) continue;
			if (!may_continue()) break;
			Warm_First_Person_Weapon(weapon.definition->FirstPersonModel.Peek_Buffer(),
				first_person_models, animations, animation_misses);
			// HUD weapon icons: Render2DClass::Set_Texture(const char *)
			// (render2d.cpp:133) creates them with MIP_LEVELS_1 and Inits them.
			if (weapon.definition->IconTextureName.Is_Empty()) continue;
			StringClass icon(true);
			Strip_Path_From_Filename(icon, weapon.definition->IconTextureName.Peek_Buffer());
			const size_t known = icon_names.size();
			Add_Tutorial_Prewarm_Name(icon_names, icon.Peek_Buffer());
			if (icon_names.size() == known) continue;
			TextureClass *texture = assets->Get_Texture(icon.Peek_Buffer(), TextureClass::MIP_LEVELS_1);
			if (texture != NULL) {
				texture->Init();
				texture->Release_Ref();
				++icons;
			}
		}
		for (const std::string &name : plan.weapon_models) {
			if (!may_continue()) break;
			++weapon_attempts;
			if (A35_Vita_Warm_Render_Obj(name.c_str())) ++weapon_models;
		}
	}
	unsigned explosions = 0U, explosion_attempts = 0U, preset_models = 0U, preset_attempts = 0U;
	if ((mode & TUTORIAL_PREWARM_PRESETS) != 0U) {
		for (int id : plan.explosions) {
			if (!may_continue()) break;
			DefinitionClass *definition = DefinitionMgrClass::Find_Definition(id, false);
			++explosion_attempts;
			if (Prepare_Explosion_Choice(definition,
				definition != NULL ? definition->Get_Name() : "(missing)", 0U)) ++explosions;
		}
	}
	unsigned sound_attempts = 0U, cached = 0U, present = 0U, skipped = 0U, missing = 0U;
	bool cache_full = false;
	uint64_t read_bytes = 0U, retained_bytes = 0U;
	if ((mode & TUTORIAL_PREWARM_SOUNDS) != 0U) {
		for (const std::pair<int, unsigned> &sound : plan.sounds) {
			if (sound_attempts >= 96U || !may_continue()) break;
			const LevelSoundPrewarmOutcome outcome = Prewarm_Level_Sound_Definition(sound.first,
				read_bytes, retained_bytes, nullptr, nullptr, ahead);
			if (outcome == LEVEL_SOUND_NOT_ATTEMPTED) continue;
			++sound_attempts;
			if (outcome == LEVEL_SOUND_MISSING) ++missing;
			else if (outcome == LEVEL_SOUND_CACHED) ++cached;
			else if (outcome == LEVEL_SOUND_PRESENT) ++present;
			else if (outcome == LEVEL_SOUND_FULL) { cache_full = true; break; }
			else ++skipped;
		}
	}
	if ((mode & TUTORIAL_PREWARM_PRESETS) != 0U) {
		for (const std::string &name : plan.preset_models) {
			if (!may_continue()) break;
			++preset_attempts;
			if (A35_Vita_Warm_Render_Obj(name.c_str())) ++preset_models;
		}
	}
	A30_Vita_Log("A4 %s tutorial first-use preparation: mode=%u roots=%u unresolved=%u weapons=%u style_mask=%03X first_person_models=%u animations=%u animation_misses=%u icons=%u weapon_models=%u/%u/%u explosions=%u/%u/%u sounds=%u attempted=%u cached=%u present=%u skipped=%u missing=%u read_bytes=%llu retained_bytes=%llu cache_full=%u preset_models=%u/%u/%u memory_floor=%u time_limit=%u elapsed_us=%llu\n",
		label, mode, plan.roots, static_cast<unsigned>(plan.unresolved.size()), static_cast<unsigned>(plan.weapons.size()),
		plan.style_mask, first_person_models, animations, animation_misses, icons,
		weapon_models, weapon_attempts, static_cast<unsigned>(plan.weapon_models.size()),
		explosions, explosion_attempts, static_cast<unsigned>(plan.explosions.size()),
		static_cast<unsigned>(plan.sounds.size()), sound_attempts, cached, present, skipped,
		missing, static_cast<unsigned long long>(read_bytes),
		static_cast<unsigned long long>(retained_bytes), cache_full ? 1U : 0U,
		preset_models, preset_attempts, static_cast<unsigned>(plan.preset_models.size()),
		memory_floor ? 1U : 0U, time_limit ? 1U : 0U,
		static_cast<unsigned long long>(sceKernelGetProcessTimeWide() - started_us));
}

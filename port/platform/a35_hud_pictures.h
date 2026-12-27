#pragma once
// Pictures that play shows without warning: what the HUD puts up for a pick-up,
// a mission event or a seat in a vehicle, the weapon icons, rain, snow, ash and
// lightning. The PC game loads each one in the frame that needs it.
#include "assets.h"
#include "backgroundmgr.h"
#include "combatchunkid.h"
#include "definitionmgr.h"
#include "texture.h"
#include "weaponmanager.h"
#include "weathermgr.h"
#include <set>
#include <string>
#include <strings.h>

// Named in hud.cpp.
static const char *const HudEventPictures[] = {
	"hud_armedal.tga", "hud_armor1.tga", "hud_armor2.tga", "hud_armor3.tga", "hud_cd_rom.tga",
	"hud_driverseat.tga", "hud_gunseat.tga", "hud_health1.tga", "hud_health2.tga", "hud_health3.tga",
	"hud_hemedal.tga", "hud_keycard_green.tga", "hud_keycard_red.tga", "hud_keycard_yellow.tga",
	"hud_passseat.tga", "hud_TibRVoltR.tga", "p_eva1.tga", "p_eva2.tga",
};

// Named in WeatherMgr.cpp and backgroundmgr.cpp.
static const char *const WeatherSoundPresets[] = { "Rainfall01", "Wind01" };
static const char *const ThunderSoundPresets[] = {
	"Thunder01", "Thunder02", "Thunder03", "Thunder04", "Thunder05", "Thunder06" };

// Whether the level begins with rain, snow, ash or wind, or its mission scripts
// can start them.
static inline bool Level_Has_Weather(const char *archive)
{
	for (const char *mission : { "M01", "M03", "M07", "M09" })
		if (archive != NULL && strncasecmp(archive, mission, 3U) == 0) return true;
	float heading, speed, variability, density;
	WeatherMgrClass::Get_Wind(heading, speed, variability);
	if (speed > 0.0f) return true;
	for (int kind = WeatherMgrClass::PRECIPITATION_FIRST; kind < WeatherMgrClass::PRECIPITATION_COUNT; ++kind) {
		WeatherMgrClass::Get_Precipitation(WeatherMgrClass::PrecipitationEnum(kind), density);
		if (density > 0.0f) return true;
	}
	return false;
}

// The same for lightning.
static inline bool Level_Has_Lightning(const char *archive)
{
	for (const char *stormy : { "M01", "M09" })
		if (archive != NULL && strncasecmp(archive, stormy, 3U) == 0) return true;
	float intensity, start, end, heading, distribution;
	BackgroundMgrClass::Get_Lightning(intensity, start, end, heading, distribution);
	return intensity > 0.0f;
}

// Calls load(name, mip levels) as the two managers ask for their pictures.
template <typename Load>
unsigned For_Each_Weather_Picture(const char *archive, Load load)
{
	unsigned count = 0U;
	if (Level_Has_Weather(archive)) {
		load("WeatherParticles.tga", TextureClass::MIP_LEVELS_5);
		++count;
	}
	if (Level_Has_Lightning(archive)) {
		load("LightningBolt.tga", TextureClass::MIP_LEVELS_3);
		load("LightningSource.tga", TextureClass::MIP_LEVELS_ALL);
		count += 2U;
	}
	return count;
}

// Calls load(name) once for each HUD picture. Pick-ups, scripts, purchases and
// vehicles can bring any weapon, and all of them share about 30 small icons.
template <typename Load>
unsigned For_Each_Hud_Picture(Load load)
{
	struct Without_Case {
		bool operator()(const std::string &a, const std::string &b) const { return strcasecmp(a.c_str(), b.c_str()) < 0; }
	};
	std::set<std::string, Without_Case> names(std::begin(HudEventPictures), std::end(HudEventPictures));
	for (DefinitionClass *definition = DefinitionMgrClass::Get_First(CLASSID_DEF_WEAPON); definition != NULL;
		definition = DefinitionMgrClass::Get_Next(definition, CLASSID_DEF_WEAPON)) {
		const StringClass &icon = static_cast<WeaponDefinitionClass *>(definition)->IconTextureName;
		if (icon.Is_Empty()) continue;
		StringClass name(true);
		Strip_Path_From_Filename(name, icon);
		names.insert(name.Peek_Buffer());
	}
	for (const std::string &name : names) load(name.c_str());
	return unsigned(names.size());
}

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita

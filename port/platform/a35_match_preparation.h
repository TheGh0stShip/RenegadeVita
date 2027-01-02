#pragma once
#include <strings.h>

// What the game thread still opened after the level dependencies and
// shared store in the two-round retail match tests. Other archives keep
// their own on-demand behavior. See tools/test_match_preparation.py.
namespace A35MatchPreparation {
enum Map : unsigned {
	Canyon = 1U << 0,
	City = 1U << 1,
	CityFlying = 1U << 2,
	Complex = 1U << 3,
	Field = 1U << 4,
	GlacierFlying = 1U << 5,
	Hourglass = 1U << 6,
	Islands = 1U << 7,
	Mesa = 1U << 8,
	Practice = 1U << 9,
	Under = 1U << 10,
	Volcano = 1U << 11,
	Walls = 1U << 12,
	WallsFlying = 1U << 13,
	Flying = CityFlying | GlacierFlying | WallsFlying
};

inline unsigned Select(const char *archive)
{
	if (!archive) return 0;
	if (!strcasecmp(archive, "C&C_Canyon.mix")) return Canyon;
	if (!strcasecmp(archive, "C&C_City.mix")) return City;
	if (!strcasecmp(archive, "C&C_City_Flying.mix")) return CityFlying;
	if (!strcasecmp(archive, "C&C_Complex.mix")) return Complex;
	if (!strcasecmp(archive, "C&C_Field.mix")) return Field;
	if (!strcasecmp(archive, "C&C_Glacier_Flying.mix")) return GlacierFlying;
	if (!strcasecmp(archive, "C&C_Hourglass.mix")) return Hourglass;
	if (!strcasecmp(archive, "C&C_Islands.mix")) return Islands;
	if (!strcasecmp(archive, "C&C_Mesa.mix")) return Mesa;
	if (!strcasecmp(archive, "Skirmish00.mix")) return Practice;
	if (!strcasecmp(archive, "C&C_Under.mix")) return Under;
	if (!strcasecmp(archive, "C&C_Volcano.mix")) return Volcano;
	if (!strcasecmp(archive, "C&C_Walls.mix")) return Walls;
	if (!strcasecmp(archive, "C&C_Walls_Flying.mix")) return WallsFlying;
	return 0;
}

enum Kind { ArchiveMember, ParentModel };
struct File { const char *name; unsigned maps; Kind kind = ArchiveMember; };
static constexpr File Files[] = {
	{ "v_invs_turret.w3d", City | Field | GlacierFlying | Hourglass | Mesa | Practice | Under },
	{ "v_nod_cgun.w3d", GlacierFlying },
	{ "c_nod_mgo_", Flying, ParentModel },
	{ "c_gdi_mgo_", Flying, ParentModel },
	{ "c_gdi_mgo_head.w3d", GlacierFlying },
	{ "c_nod_tc_", Flying, ParentModel },
	{ "c_nod_tc_head.w3d", GlacierFlying },
	{ "c_nod_en_", Flying, ParentModel },
	{ "c_nod_en_head.w3d", GlacierFlying },
	{ "c_gdi_hotw_", Flying, ParentModel },
	{ "c_gdi_hotw_head.w3d", GlacierFlying },
	{ "c_gdi_en_", GlacierFlying, ParentModel },
	{ "c_gdi_en_head.w3d", GlacierFlying },
	{ "v_nod_hrvstr.w3d", GlacierFlying },
	{ "m_cargo-drop_sm.w3d", GlacierFlying },
	{ "v_nod_cargop_sm.w3d", GlacierFlying },
	{ "c_nod_rko_", Flying, ParentModel },
	{ "c_gdi_gun_", Flying, ParentModel },
	{ "c_nod_rk_", Flying, ParentModel },
	{ "c_gdi_rk_", Flying, ParentModel },
	{ "c_nod_fl_", Flying, ParentModel },
	{ "c_gdi_gun_head.w3d", GlacierFlying },
	{ "c_nod_stlth_", Flying, ParentModel },
	{ "v_gdi_hrvstr.w3d", GlacierFlying },
	{ "c_gdi_syd_", Flying, ParentModel },
	{ "c_gdi_rk_head.w3d", GlacierFlying },
	{ "c_gdi_gr_", Flying, ParentModel },
	{ "c_gdi_gr_head.w3d", GlacierFlying },
	{ "c_gdi_syd_head.w3d", GlacierFlying },
	{ "v_nod_buggy.w3d", GlacierFlying },
	{ "v_gdi_humvee.w3d", GlacierFlying },
	{ "v_nod_artlry.w3d", Canyon | City | Complex | Field | GlacierFlying | Hourglass |
		Islands | Mesa | Practice | Under | Volcano | Walls },
	{ "v_gdi_mrls.w3d", GlacierFlying },
	{ "c_gdi_ptch_", Flying, ParentModel },
	{ "c_nod_chemt_", Flying, ParentModel },
	{ "c_gdi_rko_", CityFlying | WallsFlying, ParentModel },
	{ "c_gdi_dead_", GlacierFlying | WallsFlying, ParentModel },
	{ "c_nod_rsold_", Flying, ParentModel },
	{ "c_gdi_dead_head.w3d", GlacierFlying },
	{ "c_gdi_ptch_head.w3d", GlacierFlying },
	{ "c_nod_sniper_", Canyon | Complex | Field | GlacierFlying | Hourglass |
		Islands | Mesa | Under | Volcano | Walls | WallsFlying, ParentModel },
};

struct Result {
	unsigned named, present, loaded, missing;
	bool stopped;
};

// The game thread owns the asset manager. Creating a parent once also
// resolves its child levels of detail. Only WW3D retains any references.
template<class Assets, class Present, class Continue>
Result Prepare(unsigned map, Assets &assets, Present present, Continue more)
{
	Result result = {};
	for (const File &file : Files) {
		if (!(map & file.maps)) continue;
		++result.named;
		if (result.stopped) continue;
		if (file.kind == ArchiveMember && present(file.name)) {
			++result.present;
			continue;
		}
		if (!more()) {
			result.stopped = true;
			continue;
		}
		if (file.kind == ParentModel) {
			auto *object = assets.Create_Render_Obj(file.name);
			if (object) {
				object->Release_Ref();
				++result.loaded;
			} else ++result.missing;
		} else if (assets.Load_3D_Assets(file.name)) ++result.loaded;
		else ++result.missing;
	}
	return result;
}

// HUD logos use a single level. Match the effect definitions' full mip chains.
template<class Flat, class Effect>
unsigned Pictures(unsigned map, Flat flat, Effect effect)
{
	if (!map) return 0;
	flat("hud_c&c_nodlogo.tga");
	flat("hud_c&c_gdilogo.tga");
	unsigned count = 2;
	if (map & (Canyon | City | Flying | Complex | Field | Hourglass | Under | Volcano)) {
		effect("19_RLFlare.tga");
		++count;
	}
	if (map == Field) {
		effect("Grnshl_01.TGA");
		++count;
	}
	return count;
}
}

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita

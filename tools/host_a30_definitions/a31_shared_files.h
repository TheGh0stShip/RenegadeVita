// The console's shared files (a35_shared_files.h) in the host engine, and a
// report of every archive member that the game thread opens on storage while a
// frame of play runs. tools/test_play_storage.py turns positions into names.
#pragma once
#include "a35_shared_files.h"
#include "a35_match_preparation.h"
#include "gameobjmanager.h"
#include "crandom.h"
#include "a35_game_random.h"
#include "a31_console_preparation.h"
#include "a35_effect_pictures.h"
#include "a35_hud_pictures.h"
#include "a35_level_texts.h"
#include "a35_objective_markers.h"
#include "hashtemplate.h"
#include <cstdio>
#include <cstdlib>
#include <set>
#include <utility>

class HostSharedFiles {
	inline static std::set<std::pair<std::string, int> > opened;
	inline static unsigned long opens = 0U;
	inline static pthread_t game;
	inline static std::atomic<bool> playing{false};
	inline static unsigned long frame = 0U;

	inline static std::set<std::string> drawn;	// pictures that play need not open

	template <typename Visit> static void For_Each_Picture(Visit visit)
	{
		HashTemplateIterator<StringClass, TextureClass *> it(WW3DAssetManager::Get_Instance()->Texture_Hash());
		for (it.First(); !it.Is_Done(); it.Next()) if (it.Peek_Value() != nullptr) visit(*it.Peek_Value());
	}

	// The console's steps for pictures, in its order. This engine shows none,
	// but its textures are asked for and opened as there.
	static void Prepare_Pictures(const char *level)
	{
		For_Each_Picture([](TextureClass &texture) { if (texture.Num_Refs() > 1) texture.Init(); });
		const auto load = [](const char *name, TextureClass::MipCountType levels) {
			TextureClass *texture = WW3DAssetManager::Get_Instance()->Get_Texture(name, levels);
			if (texture == nullptr) return;
			texture->Init();
			texture->Release_Ref();
		};
		const auto flat = [&](const char *name) { load(name, TextureClass::MIP_LEVELS_1); };
		For_Each_Objective_Marker(level, flat);
		For_Each_Hud_Picture(flat);
		A35MatchPreparation::Pictures(A35MatchPreparation::Select(level), flat,
			[&](const char *name) { load(name, TextureClass::MIP_LEVELS_ALL); });
		For_Each_Weather_Picture(level, load);
		unsigned effects = 0U;
		For_Each_Effect_Picture([&](TextureClass &texture) { effects += !texture.Is_Initialized(); texture.Init(); });
		const auto &stats = RenegadeVitaRenderer::Get_Statistics();
		const auto uploads = stats.texture_uploads, missing = stats.texture_missing;
		const auto fallback = stats.texture_checkerboard_fallbacks;
		const unsigned decals = For_Each_Decal_Picture([] { return true; }, [](TextureClass &texture) {
			if (!texture.Is_Initialized()) texture.Init();
		});
		printf("a31.surface_decals map=%s named=%u uploads=%llu missing=%llu fallback=%llu\n", level, decals,
			static_cast<unsigned long long>(stats.texture_uploads - uploads),
			static_cast<unsigned long long>(stats.texture_missing - missing),
			static_cast<unsigned long long>(stats.texture_checkerboard_fallbacks - fallback));
		unsigned all = 0U;
		uint64_t bytes = 0U;
		For_Each_Picture([&](TextureClass &texture) { ++all; bytes += texture.Get_Width() * texture.Get_Height(); });
		printf("a31.pictures map=%s all=%u effects=%u pixels=%llu\n", level, all, effects, (unsigned long long)bytes);
	}

	static void Report_Pictures()
	{
		For_Each_Picture([](TextureClass &texture) {
			if (texture.Is_Initialized() && drawn.insert(texture.Get_Texture_Name().Peek_Buffer()).second && playing)
				printf("a31.play_picture frame=%lu name=%s\n", frame, texture.Get_Texture_Name().Peek_Buffer());
		});
	}

	static void Opened(const char *archive, int start, int length)
	{
		if (!playing || !pthread_equal(pthread_self(), game)) return;
		++opens;
		if (opened.insert({ archive, start }).second)
			printf("a31.play_storage frame=%lu archive=%s start=%d length=%d\n", frame, archive, start, length);
	}

public:
	static bool Wanted() { return getenv("A31_HOST_PLAY_STORAGE") != nullptr; }

	// "off" leaves everything on the card, for comparison.
	static void Start(const RenegadePathRoots &roots)
	{
		if (!Wanted()) return;
		game = pthread_self();
		Renegade_File_Factory_Set_Member_Open_Hook(Opened);
		if (!strcmp(getenv("A31_HOST_PLAY_STORAGE"), "off") || A35SharedFiles::Get().Tried()) return;
		static const char *const archives[] = { "Data\\Always2.dat", "Data\\Always.dat" };
		static void *const memory = malloc(32U * 1024U * 1024U);
		A35SharedFiles::Get().Start(roots, archives, 2U, memory, 32U * 1024U * 1024U);
	}

	static bool Prepare(const char *level, FileFactoryClass &root_factory)
	{
		if (!Wanted() || !A35SharedFiles::Get().Started()) return true;
		const unsigned waited = A35SharedFiles::Get().Finish(60000U, [] {});
		const A35KeepGameRandom keep_random;	// as on the console
		const unsigned texts = A35LevelTexts::Get().Prepare(*_TheFileFactory, root_factory, level);
		Host_Prepare_Level_As_Console(level, root_factory);
		if (const unsigned map = A35MatchPreparation::Select(level)) {
			auto *assets = WW3DAssetManager::Get_Instance();
			if (!assets) return false;
			const auto random = [] { return std::string(reinterpret_cast<const char *>(&FreeRandom), sizeof(FreeRandom)); };
			const std::string before = random();
			const int objects = GameObjManager::Get_Game_Obj_List()->Get_Count();
			const auto result = A35MatchPreparation::Prepare(map, *assets,
				[](const char *file) { return A35FirstUseRecorder::Get().Has(file); },
				[] { return true; });
			const bool same = random() == before && objects == GameObjManager::Get_Game_Obj_List()->Get_Count();
			printf("a31.match_preparation map=%s named=%u present=%u loaded=%u missing=%u random_and_objects_unchanged=%d\n",
				level, result.named, result.present, result.loaded, result.missing, int(same));
			if (!same) return false;
		}
		const A35SharedFiles::Prepared listed = A35SharedFiles::Get().Load_Listed([] { return true; });
		for (const char *file : listed.rejected)
			if (file) printf("a31.shared_rejected map=%s file=%.96s\n", level, file);
		Prepare_Pictures(level);
		printf("a31.level_texts map=%s kept=%u bytes=%u\n", level, texts, A35LevelTexts::Get().Bytes());
		const RenegadeAssetStore::Statistics files = A35SharedFiles::Get().Get_Statistics();
		printf("a31.shared_files map=%s models=%u textures=%u texts=%u bytes=%u left_out=%u failed=%u waited_ms=%u listed=%u present=%u loaded=%u not_loaded=%u\n",
			level, files.models, files.textures, files.texts, files.bytes, files.left_out, files.failed, waited,
			listed.named, listed.present, listed.loaded, listed.failed);
		return A35SharedFiles::Get().Ready() && files.left_out == 0U && files.failed == 0U;
	}

	static void Playing(bool on, unsigned long now = 0U)
	{
		if (!on && playing) {
			Report_Pictures(); // include the last partial sampling interval
			printf("a31.play_trace members=%zu opens=%lu\n", opened.size(), opens);
		}
		frame = now;
		const bool begins = on && !playing;
		if (on && !begins && now % 16U != 0U) return;	// often enough for the pictures
		playing = false;
		if (!Wanted()) return;
		if (begins) {
			// An offset seen last round can stall this round again.
			opened.clear();
			opens = 0U;
			drawn.clear();
		}
		playing = on && !begins;
		Report_Pictures();
		playing = on;
	}
};

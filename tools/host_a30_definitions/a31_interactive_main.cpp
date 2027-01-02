// Host proof for the A3.1 original interactive path.  This intentionally
// enters the original Combat manager's scene, level, control and think
// ordering; the only local implementation is the offline transport contract
// required below CombatManager's existing network-handler seam.

#include "host_frame_counters.h"
#include "../../port/developer/compiler_profile.h"
#include "renegade_light_map_mode.h"
#include "renegade_file_factory.h"
#if defined(RENEGADE_A35_ORIGINAL_WWAUDIO)
#include "assets.h"
#include "renegade_miles_test.h"
#include "renegade_miles_runtime_stats.h"
#include "renegade_sound_arrivals.h"
#include <unistd.h>
#include <sys/stat.h>
#include "audio_release_probe.h"
#include "audio_restore_probe.h"
#include "host_stepped_time.h"
#endif
#include "renegade_find_files.h"
#include "renegade_mission_ranks.h"
#include "renegade_vita_options.h"
#include "renegade_vita_text.h"
#include "a31_interactive_runtime_policy.h"
#include "a4_frontend_lifecycle_boundary.h"

#include "assetmgr.h"
#include "part_ldr.h"
#include "part_emt.h"
#include "part_buf.h"
#include "sphereobj.h"
#include "ringobj.h"
#include "soundrobj.h"
#include "a35_hud_pictures.h"
#include "a35_level_texts.h"
#include "_globals.h"
#include "campaign.h"
#include "scorescreen.h"
#include "encyclopediamgr.h"
#include "chunkio.h"
#include "combat.h"
#include "combatgmode.h"
#include "savegame.h"
#include "commandosaveload.h"
#include "renegade_sim_options.h"
#include "conversationmgr.h"
#include "pscene.h"
#include "coltest.h"
#include "cnetwork.h"
#include "cstextobj.h"
#include "messagewindow.h"
#include "rhost.h"
#include "definitionfactorymgr.h"
#include "definitionmgr.h"
#include "definition.h"
#include "damage.h"
#include "damageablegameobj.h"
#include "physicalgameobj.h"
#include "humanphys.h"
#include "soldier.h"
#include "explosion.h"
#include "directinput.h"
#include "hud_bitmap_atlas_probe.h"
#include "m13_runtime_inventory.h"
#include "mission_rank_probe.h"
#include "wwnet_packet_probe.h"
#include "local_session_probe.h"
#include "ttfs_factory_probe.h"
#include "direct_client_probe.h"
#include "tt_soldier_probe.h"
#include "tt_vehicle_probe.h"
#include <memory>
#include <atomic>
#include <fstream>
#include <iterator>
#include <string>
#include "purchase_probe.h"
#include "asset_corpus_probe.h"
#include "explosion_repeat_probe.h"
#include "campaign_resume_probe.h"
#include "damaged_save_sweep.h"
#include "signal_reload_probe.h"
#include "activeconversation.h"
#include "tt_purchase_probe.h"
#include "tt_c4_probe.h"
#include "state_machine_probe.h"
#include "m13_cinematic_probe.h"
#if defined(RENEGADE_ORIGINAL_SORTING) && defined(RENEGADE_HOST_ABI_TEST)
#include "sorting_renderer_probe.h"
#include "light_environment_probe.h"
#endif
#include "dinput.h"
#include "networkobjectmgr.h"
#include "ffactory.h"
#include "ffactorylist.h"
#include "font3d.h"
#include "gamedata.h"
#include "gameinitmgr.h"
#include "gameobjmanager.h"
#include "gamemode.h"
#include "gdsingleplayer.h"
#include "gdskirmish.h"
#include "gdcnc.h"
#include "hanim.h"
#include "gametype.h"
#include "god.h"
#include "hud.h"
#include "input.h"
#include "mixfile.h"
#include "a36_round_archive_swap.h"
#include "a31_player_binding.h"
#include "spawn.h"
#include "action.h"
#include "weapons.h"
#include "mapmgr.h"
#include "texture.h"
#include "netinterface.h"
#include "pathmgr.h"
#include "crandom.h"
#include "Path.h"
#include "../../port/developer/campaign_pilot.h"
#include "soldier_slide_watch.h"
void Campaign_Pilot_Survey();
void Campaign_Pilot_Survey_Paths(const char *points);
void Campaign_Pilot_Survey_Floors(const char *area);
void Campaign_Pilot_Watch_Deaths();
void Campaign_Pilot_Watch_Walkers(const char *name, unsigned milliseconds);
void Campaign_Pilot_Survey_Walk(const char *spec, unsigned milliseconds);
#include "playermanager.h"
#include "radar.h"
#include "renegadedialogmgr.h"
#include "renegadecheatmgr.h"
#include "rendobj.h"
#include "render2dsentence.h"
#include "serverfps.h"
#include "singlepl.h"
#include "scriptablegameobj.h"
#include "stylemgr.h"
#include "teammanager.h"
#include "timemgr.h"
#include "timeddecophys.h"
#include "twiddler.h"
#include "ww3d.h"
#include "ww3d_vita_renderer.h"
#include "wwaudio.h"
#include "wwfile.h"
#include "wwmath.h"
#include "wwphys.h"
#include "saveload.h"
#include "translatedb.h"
#include "wwsaveload.h"

#include "a31_console_stub.h"
#include "dialogmgr.h"
#include "dialogcontrol.h"
#include "dialogtests.h"
#include "dialogresource.h"
#include "dlgmainmenu.h"
#include "dlgtechoptions.h"
#include "dlgmessagebox.h"
#include "dlgconfigaudiotab.h"
#include "dlgconfigperformancetab.h"
#include "dlgcontrols.h"
#include "inputctrl.h"
#include "dlgcncwinscreen.h"
#include "childdialog.h"
#include "sliderctrl.h"
#include "listctrl.h"
#include "tabctrl.h"
#include "gamemenu.h"
#include "movie.h"

#include <stdio.h>
#include <chrono>
#if __has_include(<valgrind/callgrind.h>)
#include <valgrind/callgrind.h>
#else
#define CALLGRIND_START_INSTRUMENTATION ((void)0)
#define CALLGRIND_STOP_INSTRUMENTATION ((void)0)
#define CALLGRIND_ZERO_STATS ((void)0)
#define CALLGRIND_DUMP_STATS_AT(label) ((void)0)
#endif
#include <stdlib.h>
#include <string.h>
#include <vector>
#include "movephys.h"
#include "htree.h"
#include "a35_weapon_view_prepare.h"
#include "spawn.h"
#include "powerup.h"
#include "a35_level_first_use.h"
#include "a31_play_loads.h"
#include "a31_shared_files.h"
#include "lan_scene_probe.h"
#include "match_bot_probe.h"
#include "first_use_list_probe.h"
#include "a35_recorded_first_use.h"

static HostPlayLoads play_loads;

// The loading screen's first-use plan on a real level: every model it names
// exists, and collecting and loading leave the objects and the star alone.
static bool Check_Level_First_Use(const char *level)
{
	LevelFirstUsePlan plan, again;
	const int objects = GameObjManager::Get_Game_Obj_List()->Get_Count();
	plan.Collect();
	again.Collect();
	unsigned missing = 0, animations = 0, misses = 0, view_models = 0;
	const auto load = [](const char *name) {
		auto *object = WW3DAssetManager::Get_Instance()->Create_Render_Obj(name);
		if (!object) return false;
		object->Release_Ref();
		return true;
	};
	for (const auto &view : plan.views) {
		printf("a31.first_use map=%s view=%s uses=%u\n", level, view.value.c_str(), view.uses);
		if (!Prepare_First_Person_Weapon(view.value.c_str(), view_models, animations, misses, load)) ++missing;
	}
	for (const auto &model : plan.models) {
		const bool found = load(model.value.c_str());
		printf("a31.first_use map=%s model=%s uses=%u found=%d\n",
			level, model.value.c_str(), model.uses, int(found));
		if (!found) ++missing;
	}
	for (const auto &explosion : plan.explosions) {
		auto *definition = DefinitionMgrClass::Find_Definition(explosion.value, false);
		printf("a31.first_use map=%s explosion=%s uses=%u\n",
			level, definition ? definition->Get_Name() : "?", explosion.uses);
		if (!definition) ++missing;
	}
	unsigned recorded = 0;
	for (const auto &entry : RecordedFirstUseNames) {
		if (stricmp(entry.mission, level)) continue;
		++recorded;
		auto *assets = WW3DAssetManager::Get_Instance();
		HAnimClass *animation = entry.kind == RecordedFirstUse::Animation ? assets->Get_HAnim(entry.name) : nullptr;
		const bool found = entry.kind == RecordedFirstUse::Animation ? animation != nullptr :
			entry.kind == RecordedFirstUse::Hierarchy ? assets->Get_HTree(entry.name) != nullptr : load(entry.name);
		if (!found) {
			printf("a31.first_use map=%s recorded=%s found=0\n", level, entry.name);
			++missing;
		}
		if (animation) animation->Release_Ref();
	}
	printf("a31.first_use map=%s recorded=%u\n", level, recorded);
	printf("a31.first_use map=%s views=%zu models=%zu explosions=%zu animations=%u missing=%u\n",
		level, plan.views.size(), plan.models.size(), plan.explosions.size(), animations, missing);
	return !missing && again.views.size() == plan.views.size() &&
		again.models.size() == plan.models.size() && again.explosions.size() == plan.explosions.size() &&
		objects == GameObjManager::Get_Game_Obj_List()->Get_Count();
}
#include "soundrobj.h"
#include "a35_hud_pictures.h"
#include "a35_level_texts.h"

// Everything the HUD and the weather show is found, stays loaded after the
// loading screen let go of it, and a copied sound object has a live definition.
static bool Check_Hud_Pictures(const char *level)
{
	WW3DAssetManager *assets = WW3DAssetManager::Get_Instance();
	std::vector<std::pair<std::string, TextureClass::MipCountType> > names;
	For_Each_Hud_Picture([&](const char *name) { names.push_back({ name, TextureClass::MIP_LEVELS_1 }); });
	const unsigned weather = For_Each_Weather_Picture(level, [&](const char *name, TextureClass::MipCountType levels) {
		names.push_back({ name, levels }); });
	unsigned before = 0U, ready = 0U, held = 0U;
	const auto In_Archives = [](std::string name) {
		bool there = false;
		for (const char *type : { ".tga", ".dds" }) {
			name.replace(name.rfind('.'), std::string::npos, type);
			FileClass *file = _TheFileFactory->Get_File(name.c_str());
			there = there || (file && file->Is_Available());
			if (file) _TheFileFactory->Return_File(file);
		}
		return there;
	};
	for (int pass = 0; pass < 2; ++pass) for (const auto &entry : names) {
		const std::string &name = entry.first;
		TextureClass *texture = assets->Get_Texture(name.c_str(), entry.second);
		const bool loaded = texture->Is_Initialized();
		(pass ? held : before) += loaded;
		if (!pass) {
			texture->Init();
			const bool found = texture->Is_Initialized() && In_Archives(name);
			ready += found;
			printf("a31.hud_picture map=%s name=%s width=%d found=%d before=%d\n", level, name.c_str(),
				texture->Get_Width(), int(found), int(loaded));
		}
		texture->Release_Ref();
	}
	bool copies = true;
	for (const char *name : { "orca_loop", "a10_loop", "chinook loop" }) {
		auto *object = static_cast<SoundRenderObjClass *>(assets->Create_Render_Obj(name));
		if (object == NULL) { copies = false; continue; }
		auto *copy = static_cast<SoundRenderObjClass *>(object->Clone());
		const bool same = object->Peek_Sound() && copy->Peek_Sound() &&
			copy->Peek_Sound()->Get_Definition() == object->Peek_Sound()->Get_Definition();
		printf("a31.sound_copy name=%s same_definition=%d\n", name, int(same));
		copies = copies && same;
		copy->Release_Ref();
		object->Release_Ref();
	}
	printf("a31.hud_pictures map=%s weather=%u named=%zu before=%u ready=%u held=%u copies=%d\n",
		level, weather, names.size(), before, ready, held, int(copies));
	return ready == names.size() && held == names.size() && copies;
}
#include "a35_level_sound_plan.h"
#include "tutorial_probe.h"
#include "mesh_draw_probe.h"

static bool Check_Campaign_View_Cache(const char *level, bool early_inventory)
{
	auto *star = CombatManager::Get_The_Star();
	auto *bag = star ? star->Get_Weapon_Bag() : nullptr;
	if (!bag || !Check_Level_First_Use(level)) return false;
	const int count = bag->Get_Count(), selected = bag->Get_Index();
	const int first = selected > 0 && selected < count ? selected : 1;
	printf("a31.view_binding map=%s early=%d count=%d selected=%d\n",
		level, int(early_inventory), count, selected);
	const auto clip = [](const char *name) {
		auto *object = WW3DAssetManager::Get_Instance()->Create_Render_Obj(name);
		if (!object) return false;
		object->Release_Ref();
		return true;
	};
	unsigned attempted = 0;
	for (int offset = 0; offset < count - 1 && attempted < 8; ++offset) {
		const int index = 1 + (first - 1 + offset) % (count - 1);
		auto *weapon = bag->Peek_Weapon(index);
		if (!weapon || !weapon->Get_Definition()) continue;
		const char *model = weapon->Get_First_Person_Model_Name();
		if (!model || !*model) continue;
		++attempted;
		const int rounds = weapon->Get_Total_Rounds();
		unsigned expected[3] = {};
		for (unsigned pass = 0; pass < 2; ++pass) {
			unsigned stats[3] = {};
			const auto start = std::chrono::steady_clock::now();
			const bool found = Prepare_First_Person_Weapon(model, stats[0], stats[1], stats[2], clip);
			const auto us = std::chrono::duration_cast<std::chrono::microseconds>(
				std::chrono::steady_clock::now() - start).count();
			printf("a31.campaign_view map=%s pass=%u slot=%d id=%d found=%d models=%u animations=%u misses=%u us=%lld\n",
				level, pass, index, weapon->Get_ID(), int(found), stats[0], stats[1], stats[2], static_cast<long long>(us));
			if ((pass && memcmp(stats, expected, sizeof(stats))) ||
					star != CombatManager::Get_The_Star() || bag != star->Get_Weapon_Bag() ||
					bag->Get_Count() != count || bag->Get_Index() != selected ||
					bag->Peek_Weapon(index) != weapon || weapon->Get_Total_Rounds() != rounds) return false;
			memcpy(expected, stats, sizeof(stats));
		}
	}
	return true;
}

// Repeat the same asset-manager requests before spawning. No soldier or
// weapon selection is required. Timings measure host lookups, not Vita FPS.
static bool Check_C4_View_Cache()
{
	C4ViewPlan plan;
	plan.Collect();
	const auto clip = [](const char *name) {
		auto *object = WW3DAssetManager::Get_Instance()->Create_Render_Obj(name);
		if (!object) return false;
		object->Release_Ref();
		return true;
	};
	unsigned expected[3][3] = {};
	for (unsigned pass = 0; pass < 2; ++pass) {
		for (unsigned i = 0; i < 3; ++i) {
			if (!plan.model[i]) return false;
			unsigned models = 0, animations = 0, misses = 0;
			const auto start = std::chrono::steady_clock::now();
			const bool found = Prepare_First_Person_Weapon(plan.model[i], models, animations, misses, clip);
			const auto us = std::chrono::duration_cast<std::chrono::microseconds>(
				std::chrono::steady_clock::now() - start).count();
			printf("a31.c4_view pass=%u slot=%u models=%u animations=%u misses=%u us=%lld\n",
				pass, i, models, animations, misses, static_cast<long long>(us));
			if (!found || !animations || animations + misses != 8) return false;
			unsigned counts[] = {models, animations, misses};
			if (pass && memcmp(expected[i], counts, sizeof(counts)) != 0) return false;
			memcpy(expected[i], counts, sizeof(counts));
		}
	}
	return true;
}

#include "m03_gunboat_probe.h"
#include "m04_sabotage_probe.h"
#include "m04_rescue_probe.h"
#include "m04_mess_hall_probe.h"
#include "m05_cathedral_probe.h"
#include "m05_reinforcement_probe.h"
#include "m06_chateau_probe.h"
#include "m06_collapse_probe.h"
#include "m07_evac_probe.h"
#include "m08_raveshaw_probe.h"
#include "m09_mobius_probe.h"
#include "m10_base_probe.h"
#include "m11_finale_probe.h"
#include "m02_rooftop_probe.h"
#include "m02_secure_probe.h"
static PhysicalGameObj *Host_Use_Object(SoldierGameObj *player, int id) {
	auto *obj = GameObjManager::Find_ScriptableGameObj(id);
	auto *target = obj ? obj->As_PhysicalGameObj() : nullptr;
	if (!target || !target->Is_HUD_Pokable_Indicator_Enabled() || !player->Is_Control_Enabled())
		return nullptr;
	Vector3 position;
	target->Get_Position(&position);
	player->Set_Position(position + Vector3(1, 0, 0));
	HUDInfo::Set_Info_Object(target);
	player->Set_Boolean_Control(ControlClass::BOOLEAN_ACTION);
	player->Apply_Control();
	player->Set_Boolean_Control(ControlClass::BOOLEAN_ACTION, false);
	HUDInfo::Set_Info_Object(nullptr);
	printf("a31.host_use id=%d indicator=%d\n", id, target->Is_HUD_Pokable_Indicator_Enabled());
	return target;
}

#include "m01_detention_probe.h"
#include "m07_resistance_probe.h"
static unsigned HostReplayFrameMilliseconds = 16U;
#if defined(RENEGADE_A35_ORIGINAL_WWAUDIO)
// Same basename adapter as the native Commando/WWAudio boundary.
#include "level_sound_probe.h"
#include "a35_vehicle_waves.h"
#include "a35_sound_foresight.h"
#include "a35_start_sounds.h"
// A sound file of the level that cannot be used, for A31_HOST_SOUND_REFUSE:
// "cut" loses the end of its data, "short" cannot be read at all.
class HostRefusedWave final : public RAMFileClass {
public:
	static FileClass *Create(FileClass *file, const char *how) {
		std::vector<unsigned char> data;
		if (file != NULL && file->Is_Available() && file->Open()) {
			data.resize(file->Size());
			file->Read(data.data(), int(data.size()));
			file->Close();
		}
		if (data.size() < 128) return NULL;
		if (!strcmp(how, "cut")) data.resize(data.size() / 2);
		return new HostRefusedWave(std::move(data), !strcmp(how, "short"));
	}
	int Read(void *buffer, int bytes) override { return Unreadable ? 0 : RAMFileClass::Read(buffer, bytes); }
private:
	HostRefusedWave(std::vector<unsigned char> &&data, bool unreadable) :
		RAMFileClass(data.data(), int(data.size())), Data(std::move(data)), Unreadable(unreadable) {}
	std::vector<unsigned char> Data;
	bool Unreadable;
};

class HostAudioFileFactory final : public SimpleFileFactoryClass {
public:
	A35VehicleWaves vehicles;
	A35OpeningStreams opening;
	A35TroopWaves troops;
	A35EquipMusic equip_music;
	A35EffectWave effect_wave;
	A35SoundForesight foresight;
	unsigned requests = 0;
	// Reads of WAVE members on the game thread while the level runs.
	bool playing = false, trace_reads = getenv("A31_HOST_SOUND_READS") != nullptr;
	unsigned archive_waves = 0;
	// Files the game thread opened for sounds of any kind while the level runs,
	// by the file layer's own count.
	unsigned opened = 0;
	FileClass *watched = NULL;
	uint32_t opens_before = 0;
	void Return_File(FileClass *file) override {
		if (file != NULL && file == watched) {
			const unsigned now = Renegade_File_Factory_Get_Statistics().open_attempts - opens_before;
			if (now && trace_reads) printf("a31.sound_open name=%s opens=%u\n", file->File_Name(), now);
			opened += now;
			watched = NULL;
		}
		SimpleFileFactoryClass::Return_File(file);
	}
	// A31_HOST_SOUND_REFUSE=<start of the file name>:<absent|short|cut>
	const char *refuse = Refused_Sounds();
	const size_t refuse_length = refuse ? strcspn(refuse, ":") : 0U;
	static const char *Refused_Sounds() {
		const char *value = getenv("A31_HOST_SOUND_REFUSE");
		return value && strchr(value, ':') ? value : nullptr;
	}
	explicit HostAudioFileFactory(FileFactoryClass *base) : Base(base) {}
	FileClass *Get_File(const char *name) override {
		if (name == NULL || Base == NULL) return NULL;
		++requests;
		StringClass stripped(true);
		Strip_Path_From_Filename(stripped, name);
		if (refuse && !strnicmp(stripped.Peek_Buffer(), refuse, refuse_length)) {
			const char *how = refuse + refuse_length + 1;
			printf("a31.sound_refused name=%s how=%s\n", stripped.Peek_Buffer(), how);
			if (!strcmp(how, "absent")) return NULL;
			FileClass *file = Base->Get_File(stripped);
			FileClass *refused = HostRefusedWave::Create(file, how);
			Base->Return_File(file);
			return refused;
		}
		if (auto *image = vehicles.Take(stripped.Peek_Buffer())) return image;
		if (auto *image = opening.Get(stripped.Peek_Buffer())) return image;
		if (auto *image = troops.Get(stripped.Peek_Buffer())) return image;
		if (auto *image = equip_music.Get(stripped.Peek_Buffer())) return image;
		if (auto *image = effect_wave.Get(stripped.Peek_Buffer())) return image;
		if (auto *image = foresight.ahead.Get(stripped.Peek_Buffer())) return image;
		if (playing && stripped.Get_Length() > 4 &&
			!stricmp(stripped.Peek_Buffer() + stripped.Get_Length() - 4, ".wav")) {
			++archive_waves;
			if (trace_reads) printf("a31.sound_read name=%s\n", stripped.Peek_Buffer());
		}
		opens_before = Renegade_File_Factory_Get_Statistics().open_attempts;
		FileClass *const file = Base->Get_File(stripped);
		watched = playing ? file : NULL;
		A35FirstUseRecorder::Get().Sound_File(stripped.Peek_Buffer(), file);
		return file;
	}
private:
	FileFactoryClass *Base;
};
#endif
#ifndef __vita__
static bool HostFixedSimulationClock = false;
#if defined(RENEGADE_A35_ORIGINAL_WWAUDIO)
static std::atomic<uint32_t> HostAudioClockMilliseconds{1U};
// The stepped clock stands still between frames. Work that waits for elapsed
// time gets one of these: the same clock runs on in real time while it exists.
struct RunningClock {
	const std::chrono::steady_clock::time_point begin = std::chrono::steady_clock::now();
	RunningClock();
	~RunningClock();
	uint32_t Elapsed() const { return uint32_t(std::chrono::duration_cast<std::chrono::milliseconds>(
		std::chrono::steady_clock::now() - begin).count()); }
};
static std::atomic<const RunningClock *> HostRunningClock{nullptr};
RunningClock::RunningClock() { HostRunningClock = this; }
RunningClock::~RunningClock() { HostAudioClockMilliseconds += Elapsed(); HostRunningClock = nullptr; }
extern "C" int Renegade_Host_Audio_Clock(DWORD *milliseconds)
{
	if (!HostFixedSimulationClock) return 0;
	const RunningClock *clock = HostRunningClock;
	*milliseconds = HostAudioClockMilliseconds.load(std::memory_order_relaxed) +
		(clock ? clock->Elapsed() : 0U);
	return 1;
}
#endif
// Equal frames alone do not make equal runs: the path finder works for 5 ms of real
// time. Each reading counts as 2 us here, about what a node takes on a free machine.
// A31_HOST_REAL_PATH_CLOCK=1 goes back to real time.
extern "C" int Renegade_Host_Path_Clock(LARGE_INTEGER *counter)
{
	static const bool real_time = getenv("A31_HOST_REAL_PATH_CLOCK") != NULL;
	if (!HostFixedSimulationClock || real_time) return 0;
	static LARGE_INTEGER counted = 0;
	counted += 2000;
	*counter = counted;
	return 1;
}
extern "C" float __real__ZN4WW3D28Get_Movie_Capture_Frame_RateEv();
extern "C" float __wrap__ZN4WW3D28Get_Movie_Capture_Frame_RateEv()
{
	return HostFixedSimulationClock ? 1000.0F / HostReplayFrameMilliseconds :
		__real__ZN4WW3D28Get_Movie_Capture_Frame_RateEv();
}

#endif

// The original source uses this deliberate linker anchor to retain the
// Soldier definition/persist factories when the game is linked from static
// source pools.  It is not a replacement definition or a custom player.
extern void _Force_Link_Soldier(void);

/* This is the original campaign.cpp-owned retail flow table.  The narrow host
 * contract observes it only to prove that CampaignManager consumed
 * campaign.ini through the original FileFactory/MIX route; it does not invent
 * a campaign sequence or bypass GameInitMgrClass::Start_Game. */
extern DynamicVectorClass<StringClass> CampaignFlowDescriptions;
extern void A31_Host_Set_Menu_Pad(bool, unsigned char, unsigned char, bool, int, float);

bool Host_Validate_Dialog_Controls();
bool Host_Validate_Mission_Dialog_Controls();

namespace {

const char *const kAlways2Archive = "Data\\Always2.dat";
const char *const kAlwaysDbsArchive = "Data\\always.dbs";
const char *const kAlwaysArchive = "Data\\Always.dat";
const char *const kM00Archive = "Data\\M00_Tutorial.mix";

class SettingsDialogProbe : public TechOptionsMenuClass
{
public:
	ChildDialogClass *Find_Tab(int id)
	{
		for (int i = 0; i < ChildDialogList.Count(); ++i)
			if (ChildDialogList[i]->Get_Dlg_ID() == id) return ChildDialogList[i];
		return NULL;
	}
};

class ConfirmationChoiceProbe : public Observer<DlgMsgBoxEvent>
{
public:
	DlgMsgBoxEvent::EventID choice = DlgMsgBoxEvent::None;
	void HandleNotification(DlgMsgBoxEvent &event)
	{
		if (event.Event() == DlgMsgBoxEvent::Yes || event.Event() == DlgMsgBoxEvent::No)
			choice = event.Event();
	}
};

bool Validate_Original_Confirmation_Controller()
{
	ConfirmationChoiceProbe observer;
	if (!DlgMsgBox::DoDialog(L"Controller test", L"Select No", DlgMsgBox::YesNo, &observer)) return false;
	DialogBaseClass *dialog = DialogMgrClass::Get_Active_Dialog();
	if (dialog == NULL) return false;
	dialog->Add_Ref();
	DialogControlClass *yes = dialog->Get_Dlg_Item(IDYES);
	DialogControlClass *no = dialog->Get_Dlg_Item(IDNO);
	bool valid = yes && no;
	auto press = [](int key) {
		A4_Frontend_Set_Test_WWUI_Key_State(key, true);
		A4_Frontend_Pump_WWUI_Key_Transitions();
		A4_Frontend_Set_Test_WWUI_Key_State(key, false);
		A4_Frontend_Pump_WWUI_Key_Transitions();
	};
	if (valid) {
		DialogMgrClass::Set_Focus(yes);
		press(VK_RIGHT); valid = (DialogMgrClass::Get_Focus() == no) && valid;
		press(VK_RIGHT); valid = (DialogMgrClass::Get_Focus() == yes) && valid;
		press(VK_LEFT); valid = (DialogMgrClass::Get_Focus() == no) && valid;
		press(VK_UP); valid = (DialogMgrClass::Get_Focus() == yes) && valid;
		press(VK_DOWN); valid = (DialogMgrClass::Get_Focus() == no) && valid;
		yes->Enable(false);
		valid = (dialog->Find_Next_Control(no) == no) && valid;
		yes->Enable(true); no->Show(false);
		valid = (dialog->Find_Next_Control(yes) == yes) && valid;
		no->Show(true); yes->Enable(false); no->Enable(false);
		valid = (dialog->Find_Next_Control(no) == NULL) && valid;
		yes->Enable(true); no->Enable(true);
		DialogMgrClass::Set_Focus(yes);
		press(VK_RIGHT); press(VK_RETURN);
		valid = observer.choice == DlgMsgBoxEvent::No && valid;
	}
	dialog->End_Dialog();
	REF_PTR_RELEASE(dialog);
	return valid;
}

#if defined(RENEGADE_A35_ORIGINAL_WWAUDIO)
static int Validate_First_Run_Audio()
{
	using namespace RenegadeVitaUserSettings;
	char scratch[] = "build/wwaudio-options-XXXXXX";
	if (!mkdtemp(scratch)) return 1;
	char ini[128], settings[128], empty[128];
	snprintf(empty, sizeof(empty), "%s/empty", scratch);
	snprintf(ini, sizeof(ini), "%s/WWAudio.ini", scratch);
	snprintf(settings, sizeof(settings), "%s/options.cfg", scratch);
	FileFactoryClass *previous = _TheFileFactory;
	bool ok = Configure(settings);
	for (int pass = 0; pass < 3 && ok; ++pass) {
		// Retail directory listings are immutable. Give the missing-file
		// case a separate root from the two runs with authored settings.
		RenegadePathRoots roots = {pass == 0 ? empty : scratch, scratch, scratch, scratch};
		RenegadeRootedFileFactoryClass factory(roots);
		if (pass == 1) {
			FILE *file = fopen(ini, "wb");
			if (!file) { ok = false; break; }
			ok = fputs("[Default Volume]\nMUSIC_VOLUME=9\nSOUND_VOLUME=27\n"
				"DIALOG_VOLUME=78\nCINEMATIC_VOLUME=66\n", file) >= 0;
			ok = fclose(file) == 0 && ok;
			Record performance;
			performance.value[0] = Performance;
			performance.value[9] = 12345;
			ok = ok && Save(performance);
		}
		ok = ok && Configure(settings);
		_TheFileFactory = &factory;
		WWAudioClass audio(false);
		audio.Initialize();
		RenegadeVitaOptions::Apply_Audio(audio);
		const int expected[][4] = {{31,43,50,100}, {9,27,78,66}, {15,37,0,95}};
		const float actual[] = {audio.Get_Music_Volume(), audio.Get_Sound_Effects_Volume(),
			audio.Get_Dialog_Volume(), audio.Get_Cinematic_Volume()};
		for (int i = 0; i < 4; ++i)
			ok = ok && WWMath::Fabs(actual[i] - expected[pass][i] / 100.0F) < 0.0001F;
		ok = ok && audio.Is_Music_On() == (pass != 2) && audio.Are_Sound_Effects_On()
			&& audio.Is_Dialog_On() && audio.Is_Cinematic_Sound_On();
		if (pass != 0) ok = ok && State().record.value[9] == 12345;
		printf("audio_defaults pass=%d music=%.2f effects=%.2f dialog=%.2f cinematic=%.2f enabled=%d ok=%d\n",
			pass, actual[0], actual[1], actual[2], actual[3], int(audio.Is_Music_On()), int(ok));
		if (pass == 1 && ok) {
			audio.Set_Music_Volume(0.15F);
			audio.Set_Sound_Effects_Volume(0.37F);
			audio.Set_Dialog_Volume(0.0F);
			audio.Set_Cinematic_Volume(0.95F);
			audio.Allow_Music(false);
			ok = RenegadeVitaOptions::Save_Audio(audio);
		}
		_TheFileFactory = previous;
	}
	Configure(NULL);
	remove(ini);
	remove(settings);
	return rmdir(scratch) == 0 && ok ? 0 : 1;
}
#endif

bool Validate_Pre_Scene_Settings()
{
	if (COMBAT_SCENE) return false;
	char scratch[] = "renegade-pre-scene-XXXXXX";
	if (!mkdtemp(scratch)) return false;
	char path[256];
	snprintf(path, sizeof(path), "%s/options.cfg", scratch);
	const auto original = RenegadeVitaUserSettings::State();
	bool valid = RenegadeVitaUserSettings::Configure(path);
	const int old_texture = WW3D::Get_Texture_Reduction();
	for (int pass = 0; valid && pass < 3; ++pass) {
		if (pass == 1)
			valid = RenegadeVitaOptions::Save_Performance(
				RenegadeVitaPerformanceDefaults::Performance{12345,6789,1,2,3,0});
		SettingsDialogProbe *dialog = new SettingsDialogProbe;
		dialog->Start_Dialog();
		auto *performance = static_cast<DlgConfigPerformanceTabClass *>(dialog->Find_Tab(IDD_CONFIG_PERFORMANCE));
		valid = valid && performance && performance->On_Apply() && !COMBAT_SCENE;
		if (valid && pass) {
			auto *surface = static_cast<SliderCtrlClass *>(performance->Get_Dlg_Item(IDC_SURFACE_DETAIL_SLIDER));
			auto *geometry = static_cast<SliderCtrlClass *>(performance->Get_Dlg_Item(IDC_GEOMETRY_DETAIL_SLIDER));
			valid = surface && geometry && surface->Get_Pos() == (pass == 1 ? 2 : 1);
			if (valid && pass == 1) surface->Set_Pos(1);
			if (valid && pass == 2) geometry->Set_Pos(1);
			auto *shadows = static_cast<SliderCtrlClass *>(performance->Get_Dlg_Item(IDC_CHAR_SHADOWS_SLIDER));
			valid = valid && shadows && shadows->Get_Pos() == (pass == 1 ? 3 : 1) &&
				performance->Is_Dlg_Button_Checked(IDC_TERRAIN_SHADOW_CHECK) == (pass == 2);
			if (valid) shadows->Set_Pos(pass == 1 ? 1 : 0);
			if (valid) performance->Check_Dlg_Button(IDC_TERRAIN_SHADOW_CHECK, true);
			valid = valid && performance->On_Apply() && RenegadeVitaUserSettings::Configure(path);
			const auto saved = RenegadeVitaPerformanceDefaults::Effective(RenegadeVitaUserSettings::State().record);
			valid = valid && saved.surface_effect_mode == 1 && saved.texture_reduction == 1 &&
				saved.static_budget == (pass == 1 ? 12345U : 5000U) &&
				saved.dynamic_budget == (pass == 1 ? 6789U : 5000U) &&
				saved.shadow_mode == (pass == 1 ? 1U : 0U) && saved.static_projectors == 1U;
		}
		dialog->End_Dialog();
		REF_PTR_RELEASE(dialog);
	}
	RenegadeVitaUserSettings::State() = original;
	remove(path);
	return rmdir(scratch) == 0 && valid && !COMBAT_SCENE && WW3D::Get_Texture_Reduction() == old_texture;
}

// Close the real three-tab dialog. Calling On_Apply separately misses the
// early exit in TabCtrl when the first tab cannot write its preferences.
bool Validate_Settings_Close(MenuGameModeClass2 &menu, const char *path)
{
	using namespace RenegadeVitaUserSettings;
	char blocked[320];
	snprintf(blocked, sizeof(blocked), "%s.tmp", path);
	const Record committed = State().record;
	WWAudioClass *sound = WWAudioClass::Get_Instance();
	const auto original = SurfaceEffectsManager::Get_Mode();
	const int next = original == SurfaceEffectsManager::MODE_FULL ? 1 : 2;
	if (!menu.Is_Active()) menu.Activate();
	auto *parent = new MenuDialogClass(IDD_MENU_OPTIONS);
	parent->Start_Dialog();
	bool ok = menu.Is_Active() && !Save_Error_Pending();
	for (int pass = 0; pass < 3 && ok; ++pass) {
		// Fail a changed close, retry it, then block an unchanged close.
		if (pass != 1 && mkdir(blocked, 0700) != 0) { ok = false; break; }
		auto *dialog = new SettingsDialogProbe;
		dialog->Start_Dialog();
		auto *audio = dialog->Find_Tab(IDD_CONFIG_AUDIO);
		auto *perf = dialog->Find_Tab(IDD_CONFIG_PERFORMANCE);
		auto *volume = audio ? static_cast<SliderCtrlClass *>(audio->Get_Dlg_Item(IDC_SOUND_EFFECTS_SLIDER)) : NULL;
		auto *surface = perf ? static_cast<SliderCtrlClass *>(perf->Get_Dlg_Item(IDC_SURFACE_DETAIL_SLIDER)) : NULL;
		ok = volume && surface;
		if (ok && pass == 0) {
			volume->Set_Pos(53, false);
			surface->Set_Pos(next, false);
		} else if (ok) {
			ok = volume->Get_Pos() == 53 && surface->Get_Pos() == next;
		}
		dialog->End_Dialog();
		REF_PTR_RELEASE(dialog);
		if (pass != 1 && rmdir(blocked) != 0) ok = false;
		ok = ok && WWMath::Fabs(sound->Get_Sound_Effects_Volume() - 0.53F) < 0.001F &&
			SurfaceEffectsManager::Get_Mode() == next &&
			Save_Error_Pending() == (pass == 0) && !DlgMsgBox::Get_Current_Count();
		// Scene startup and frame updates consult the live choices. A failed
		// write must leave those choices in effect until the user can retry.
		ok = ok && State().pending_write == (pass == 0) &&
			State().record.value[1] == 53 && State().record.value[12] == unsigned(next) &&
			State().record.value[9] == 12345 && State().record.value[10] == 6789;
		if (!pass) {
			RenegadeVitaOptions::Apply_Audio(*sound);
			RenegadeVitaOptions::Apply_Performance(*COMBAT_SCENE);
			int stat = 0, dynamic = 0;
			COMBAT_SCENE->Get_Polygon_Budgets(&stat, &dynamic);
			ok = ok && stat == 12345 && dynamic == 6789 &&
				WWMath::Fabs(sound->Get_Sound_Effects_Volume() - 0.53F) < 0.001F &&
				SurfaceEffectsManager::Get_Mode() == next;
			// Inspect the file independently without discarding the failed
			// edit's retry state or resetting either live owner.
			const auto live = State();
			ok = ok && Configure(path) && !memcmp(State().record.value, committed.value, sizeof(committed.value));
			State() = live;
			menu.Think();
			DialogBaseClass *alert = DialogMgrClass::Get_Active_Dialog();
			ok = ok && !Save_Error_Pending() && DlgMsgBox::Get_Current_Count() == 1 && alert && alert != parent;
			if (alert && alert != parent) alert->End_Dialog();
		} else {
			ok = ok && Configure(path) && State().record.value[1] == 53 &&
				State().record.value[12] == unsigned(next) &&
				State().record.value[9] == 12345 && State().record.value[10] == 6789;
		}
		menu.Think();
		ok = ok && !DlgMsgBox::Get_Current_Count() && DialogMgrClass::Get_Active_Dialog() == parent;
	}
	parent->End_Dialog();
	REF_PTR_RELEASE(parent);
	return ok;
}

bool Validate_Original_Native_Settings()
{
	char scratch[] = "renegade-options-ui-XXXXXX";
	if (mkdtemp(scratch) == NULL) return false;
	char settings_path[256];
	snprintf(settings_path, sizeof(settings_path), "%s/options.cfg", scratch);
	if (!RenegadeVitaUserSettings::Configure(settings_path)) return false;
	ConsoleBox.Set_Exclusive(false);
	A4_Frontend_Begin_Pause_Loop();
	RenegadeDialogMgrClass::Initialize();
	MenuGameModeClass2 menu_mode;
	GameModeManager::Add(&menu_mode);
	int old_static = 0, old_dynamic = 0;
	const bool confirmation_valid = Validate_Original_Confirmation_Controller();
	COMBAT_SCENE->Get_Polygon_Budgets(&old_static, &old_dynamic);
	// A non-preset budget exposes unwanted rounding when merely closing Options.
	COMBAT_SCENE->Set_Polygon_Budgets(12345, 6789);
	const int texture_reduction = WW3D::Get_Texture_Reduction();
	const SurfaceEffectsManager::MODE old_surface = SurfaceEffectsManager::Get_Mode();
	const PhysicsSceneClass::ShadowEnum old_shadows = COMBAT_SCENE->Get_Shadow_Mode();
	const bool old_projectors = COMBAT_SCENE->Are_Static_Projectors_Enabled();
	COMBAT_SCENE->Set_Shadow_Mode(PhysicsSceneClass::SHADOW_MODE_BLOBS_PLUS);
	COMBAT_SCENE->Enable_Static_Projectors(true);
	const float old_volume = WWAudioClass::Get_Instance()->Get_Sound_Effects_Volume();
	SettingsDialogProbe *dialog = new SettingsDialogProbe;
	dialog->Start_Dialog();
	TabCtrlClass *tabs = static_cast<TabCtrlClass *>(dialog->Get_Dlg_Item(IDC_TABCTRL));
	DlgConfigAudioTabClass *audio = static_cast<DlgConfigAudioTabClass *>(dialog->Find_Tab(IDD_CONFIG_AUDIO));
	DlgConfigPerformanceTabClass *performance = static_cast<DlgConfigPerformanceTabClass *>(dialog->Find_Tab(IDD_CONFIG_PERFORMANCE));
	ChildDialogClass *video = dialog->Find_Tab(IDD_CONFIG_VIDEO);
	bool valid = confirmation_valid && tabs && tabs->Get_Tab_Count() == 3 && audio && performance && video;
	if (valid) {
		valid = !audio->Is_Dlg_Item_Enabled(IDC_RATE_COMBO) &&
			!video->Is_Dlg_Item_Enabled(IDC_GAMMA_SLIDER) &&
			performance->Is_Dlg_Item_Enabled(IDC_CHAR_SHADOWS_SLIDER) &&
			performance->Is_Dlg_Item_Enabled(IDC_TERRAIN_SHADOW_CHECK) && performance->On_Apply();
		SliderCtrlClass *volume = static_cast<SliderCtrlClass *>(audio->Get_Dlg_Item(IDC_SOUND_EFFECTS_SLIDER));
		valid = valid && volume != NULL;
		if (volume) {
			volume->Set_Pos(37);
			valid = valid && audio->On_Apply() &&
				WWMath::Fabs(WWAudioClass::Get_Instance()->Get_Sound_Effects_Volume() - 0.37F) < 0.001F;
		}
		for (int i = 0; i < 3; ++i) tabs->Set_Curr_Tab(i);
		SliderCtrlClass *surface = static_cast<SliderCtrlClass *>(performance->Get_Dlg_Item(IDC_SURFACE_DETAIL_SLIDER));
		if (surface) {
			surface->Set_Pos(old_surface == SurfaceEffectsManager::MODE_FULL ? 1 : 2);
			valid = performance->On_Apply() && valid;
		} else valid = false;
	}
	dialog->End_Dialog();
	REF_PTR_RELEASE(dialog);
	int after_static = 0, after_dynamic = 0;
	COMBAT_SCENE->Get_Polygon_Budgets(&after_static, &after_dynamic);
	valid = valid && after_static == 12345 && after_dynamic == 6789 &&
		WW3D::Get_Texture_Reduction() == texture_reduction;
	// Discard all process-local preference state and mutate the live owners,
	// then restore through the same boundary used by a native session reload.
	valid = RenegadeVitaUserSettings::Configure(settings_path) && valid;
	COMBAT_SCENE->Set_Polygon_Budgets(111, 222);
	COMBAT_SCENE->Set_Shadow_Mode(PhysicsSceneClass::SHADOW_MODE_NONE);
	COMBAT_SCENE->Enable_Static_Projectors(false);
	COMBAT_SCENE->Enable_Dynamic_Projectors(false);
	WWAudioClass::Get_Instance()->Set_Sound_Effects_Volume(1.0F);
	RenegadeVitaOptions::Apply_Audio(*WWAudioClass::Get_Instance());
	RenegadeVitaOptions::Apply_Performance(*COMBAT_SCENE);
	COMBAT_SCENE->Get_Polygon_Budgets(&after_static, &after_dynamic);
	valid = valid && after_static == 12345 && after_dynamic == 6789 &&
		COMBAT_SCENE->Get_Shadow_Mode() == PhysicsSceneClass::SHADOW_MODE_BLOBS_PLUS &&
		COMBAT_SCENE->Are_Static_Projectors_Enabled() && COMBAT_SCENE->Are_Dynamic_Projectors_Enabled() &&
		WWMath::Fabs(WWAudioClass::Get_Instance()->Get_Sound_Effects_Volume() - 0.37F) < 0.001F;
	const bool close_valid = Validate_Settings_Close(menu_mode, settings_path);
	printf("a31.options_combined_close_retry=%s\n", close_valid ? "true" : "false");
	valid = valid && close_valid;
	COMBAT_SCENE->Set_Polygon_Budgets(old_static, old_dynamic);
	SurfaceEffectsManager::Set_Mode(old_surface);
	COMBAT_SCENE->Set_Shadow_Mode(old_shadows);
	COMBAT_SCENE->Enable_Dynamic_Projectors(old_shadows != PhysicsSceneClass::SHADOW_MODE_NONE);
	COMBAT_SCENE->Enable_Static_Projectors(old_projectors);
	WWAudioClass::Get_Instance()->Set_Sound_Effects_Volume(old_volume);
	RenegadeVitaUserSettings::Configure(NULL);
	remove(settings_path);
	rmdir(scratch);
	menu_mode.Deactivate();
	GameModeManager::Safely_Deactivate();
	GameModeManager::Remove(&menu_mode);
	RenegadeDialogMgrClass::Shutdown();
	A4_Frontend_End_Menu_Loop();
	ConsoleBox.Set_Exclusive(true);
	return valid;
}

// The direct M00 host harness owns the original CombatManager lifecycle below
// GameModeManager. This inert registry entry preserves cGameData's existing
// query contract without pretending to be the Vita frontend implementation.
class A4HostHarnessCombatMode final : public CombatGameModeClass {
public:
	void Resume() override { GameModeClass::Resume(); }
	void Suspend() override { GameModeClass::Suspend(); }
	const char *Name(void) override { return "Combat"; }
	void Init(void) override {}
	void Shutdown(void) override {}
	void Render(void) override {}
	void Think(void) override {}
};

A4HostHarnessCombatMode g_a4_host_harness_combat_mode;
bool g_a4_host_harness_combat_registered = false;

void Register_A4_Host_Harness_Combat_Mode()
{
	if (!g_a4_host_harness_combat_registered &&
		GameModeManager::Find("Combat") == NULL) {
		GameModeManager::Add(&g_a4_host_harness_combat_mode);
		g_a4_host_harness_combat_registered = true;
	}
}

bool Validate_Frontend_Campaign_First_Latch()
{
	if (!g_a4_host_harness_combat_mode.Is_Inactive()) {
		g_a4_host_harness_combat_mode.Deactivate();
		GameModeManager::Safely_Deactivate();
	}
	A4_Frontend_Reset_Trace();
	A4_Frontend_Begin_Menu_Loop();
	MovieGameModeClass movie_mode;
	ScoreScreenGameModeClass score_mode;
	GameModeManager::Add(&movie_mode);
	GameModeManager::Add(&score_mode);
	GameInitMgrClass::Initialize_SP();
	CampaignManager::Start_Campaign(1);
	const A4FrontendTrace trace = A4_Frontend_Get_Trace();
	const bool valid = trace.tutorial_start_latched &&
		::strcmp(trace.tutorial_map, "M13.mix") == 0 &&
		PTheGameData != NULL;
	GameModeManager::Remove(&score_mode);
	GameModeManager::Remove(&movie_mode);
	GameInitMgrClass::Shutdown();
	CampaignManager::Reset();
	A4_Frontend_End_Menu_Loop();
	return valid;
}

// Initialize only the previous catalog position. Continue owns the authored
// level selection, backdrop and autosave request. No mission success is
// inferred from this isolated intermission-to-level fixture.
static bool Begin_Campaign_Level_Probe(const char *archive, bool consume_autosave, bool easy)
{
	MovieGameModeClass movie;
	ScoreScreenGameModeClass score;
	GameModeManager::Add(&movie);
	GameModeManager::Add(&score);
	A4_Frontend_Reset_Trace();
	A4_Frontend_Begin_Menu_Loop();
	CombatManager::Request_Autosave(false);
	const bool entered = Campaign_Pilot_Enter_Level(archive, easy);
	const A4FrontendTrace trace = A4_Frontend_Get_Trace();
	A4_Frontend_End_Menu_Loop();
	GameModeManager::Remove(&score);
	GameModeManager::Remove(&movie);
	const bool requested = CombatManager::Is_Autosave_Requested();
	if (!consume_autosave) CombatManager::Request_Autosave(false);
	const bool first = CampaignFlowDescriptions.Count() > 0 && !stricmp(CampaignFlowDescriptions[0], StringClass("Level ") + archive);
	printf("a31.campaign_request index=%d archive=%s autosave=%d campaign=%d\n",
		first ? 0 : 1, trace.tutorial_map, requested, trace.campaign_level_start);
	if (!entered || !trace.campaign_level_start || !trace.tutorial_start_latched ||
		stricmp(trace.tutorial_map, archive) || requested == first ||
		!CampaignManager::Current_Level_Matches_Archive(archive)) return false;

	// Use the same bounded transfer as the native intermission.
	unsigned char state[64] = {};
	RAMFileClass output(state, sizeof(state));
	if (!output.Open(FileClass::WRITE)) return false;
	ChunkSaveClass writer(&output);
	const bool saved = CampaignManager::Save(writer);
	const int bytes = output.Size();
	output.Close();
	if (!saved || bytes <= 0 || bytes > int(sizeof(state))) return false;
	CampaignManager::Reset();
	RAMFileClass input(state, bytes);
	if (!input.Open(FileClass::READ)) return false;
	ChunkLoadClass reader(&input);
	const bool ok = CampaignManager::Load(reader);
	input.Close();
	return ok && CampaignManager::Current_Level_Matches_Archive(archive);
}

static bool Find_Next_Campaign_Level(const char *archive, char *next,
	size_t next_size)
{
	bool found = false;
	for (int i = 0; i < CampaignFlowDescriptions.Count(); ++i) {
		const char *entry = CampaignFlowDescriptions[i];
		if (!found) {
			found = !strncmp(entry, "Level ", 6) && !stricmp(entry + 6, archive);
			continue;
		}
		if (strncmp(entry, "Level ", 6)) continue;
		const size_t length = strlen(entry + 6);
		if (length == 0U || length >= next_size) return false;
		memcpy(next, entry + 6, length + 1U);
		return true;
	}
	return false;
}

static bool Save_Campaign_Handoff_State(unsigned char *state, size_t capacity,
	unsigned &size)
{
	RAMFileClass output(state, static_cast<int>(capacity));
	if (!output.Open(FileClass::WRITE)) return false;
	ChunkSaveClass writer(&output);
	const bool saved = CampaignManager::Save(writer);
	const int bytes = output.Size();
	output.Close();
	if (!saved || writer.Has_Error() || bytes <= 0 ||
		static_cast<size_t>(bytes) > capacity) return false;
	size = static_cast<unsigned>(bytes);
	return true;
}

static bool Load_Campaign_Handoff_State(const unsigned char *state, unsigned size,
	const char *archive)
{
	if (size == 0U) return false;
	RAMFileClass input(const_cast<unsigned char *>(state), static_cast<int>(size));
	if (!input.Open(FileClass::READ)) return false;
	ChunkLoadClass reader(&input);
	const bool loaded = CampaignManager::Load(reader);
	input.Close();
	return loaded && !reader.Has_Error() &&
		CampaignManager::Current_Level_Matches_Archive(archive);
}

void Print(const char *name, bool value)
{
	printf("a31.%s=%s\n", name, value ? "true" : "false");
	fflush(stdout);
}

unsigned Count_Definitions(uint32 class_id)
{
	unsigned count = 0;
	for (DefinitionClass *definition = DefinitionMgrClass::Get_First();
		definition != NULL;
		definition = DefinitionMgrClass::Get_Next(definition)) {
		if (class_id == 0 || definition->Get_Class_ID() == class_id) {
			++count;
		}
	}
	return count;
}

	void Print_Number(const char *name, unsigned value)
	{
		printf("a31.%s=%u\n", name, value);
		fflush(stdout);
	}

	void Print_Text(const char *name, const char *value)
	{
		printf("a31.%s=%s\n", name, value != NULL ? value : "");
		fflush(stdout);
	}

	unsigned Wide_Text_Length(const WCHAR *text)
	{
		// This harness uses -fshort-wchar, but host libc/ASan wide-string
		// interceptors use four-byte wchar_t. Keep the engine's UTF-16 ABI.
		return text != NULL ? static_cast<unsigned>(rv_utf16_length(text)) : 0U;
	}

	bool Is_Valid_Translated_Text(const WCHAR *text)
	{
		return text != NULL &&
			Wide_Text_Length(text) > 0U &&
			rv_utf16_compare(text, STRING_NOT_FOUND) != 0 &&
			rv_utf16_strstr(text, L"IDS_") == NULL;
	}

	bool Text_Has_Renderable_Glyphs(FontCharsClass *font, const WCHAR *text,
		unsigned *covered_glyphs_out, unsigned *advance_out)
	{
		if (covered_glyphs_out != NULL) *covered_glyphs_out = 0U;
		if (advance_out != NULL) *advance_out = 0U;
		if (font == NULL || text == NULL) return false;
		unsigned covered_glyphs = 0U;
		unsigned advance = 0U;
		for (const WCHAR *cursor = text; *cursor != 0; ++cursor) {
			if (*cursor <= L' ') continue;
			const int width = font->Get_Char_Width(*cursor);
			const int spacing = font->Get_Char_Spacing(*cursor);
			if (width > 0) ++covered_glyphs;
			if (spacing > 0) advance += static_cast<unsigned>(spacing);
		}
		if (covered_glyphs_out != NULL) *covered_glyphs_out = covered_glyphs;
		if (advance_out != NULL) *advance_out = advance;
		return covered_glyphs > 0U && advance > 0U;
	}

	bool Load_Original_Strings_Database(FileFactoryClass &factory,
		unsigned *object_count_out, unsigned *version_out)
	{
		if (object_count_out != NULL) *object_count_out = 0U;
		if (version_out != NULL) *version_out = 0U;
		TranslateDBClass::Initialize();
		FileClass *file = factory.Get_File("STRINGS.TDB");
		if (file == NULL) return false;

		bool loaded = false;
		if (file->Open(FileClass::READ)) {
			if (file->Is_Available()) {
				ChunkLoadClass cload(file);
				loaded = SaveLoadSystemClass::Load(cload);
			}
			file->Close();
		}
		factory.Return_File(file);
		if (object_count_out != NULL) {
			*object_count_out = static_cast<unsigned>(TranslateDBClass::Get_Object_Count());
		}
		if (version_out != NULL) {
			*version_out = static_cast<unsigned>(TranslateDBClass::Get_Version_Number());
		}
		if (loaded) Renegade_Vita_Install_Text();
		return loaded && TranslateDBClass::Is_Loaded();
	}

	struct MainMenuTextProbe {
		int control_id;
		const char *desc;
	};

	const MainMenuTextProbe kMainMenuTextProbes[] = {
		{ IDC_MENU_START_SP_GAME_BUTTON, "IDS_MENU_TEXT073" },
		{ IDC_MENU_MP_INTERNET_GAME_BUTTON, "IDS_MENU_TEXT276" },
		{ IDC_MENU_MP_LAN_GAME_BUTTON, "IDS_MENU_TEXT277" },
		{ IDC_MENU_START_PRACTICE_GAME_BUTTON, "IDS_MENU_TEXT513" },
		{ IDC_MENU_OPTIONS_BUTTON, "IDS_MENU_TEXT076" },
		{ IDC_MENU_QUIT_BUTTON, "IDS_MENU_TEXT077" },
	};

	bool Validate_Main_Menu_Translation_Table(unsigned *valid_count_out)
	{
		if (valid_count_out != NULL) *valid_count_out = 0U;
		unsigned valid_count = 0U;
		for (unsigned index = 0U;
			index < sizeof(kMainMenuTextProbes) / sizeof(kMainMenuTextProbes[0]);
			++index) {
			const MainMenuTextProbe &probe = kMainMenuTextProbes[index];
			TDBObjClass *object = TranslateDBClass::Find_Object(probe.desc);
			const WCHAR *text = TranslateDBClass::Get_String(probe.desc);
			const bool valid = object != NULL && Is_Valid_Translated_Text(text);
			printf("a31.frontend_mainmenu_translation_%s=%s,len=%u\n",
				probe.desc, valid ? "valid" : "invalid", Wide_Text_Length(text));
			fflush(stdout);
			if (valid) ++valid_count;
		}
		if (valid_count_out != NULL) *valid_count_out = valid_count;
		return valid_count ==
			sizeof(kMainMenuTextProbes) / sizeof(kMainMenuTextProbes[0]);
	}

	bool Validate_Main_Menu_Control_Text(MainMenuDialogClass *menu,
		unsigned *valid_count_out, unsigned *renderable_count_out)
	{
		if (valid_count_out != NULL) *valid_count_out = 0U;
		if (renderable_count_out != NULL) *renderable_count_out = 0U;
		if (menu == NULL) return false;
		FontCharsClass *font = StyleMgrClass::Get_Font(StyleMgrClass::FONT_MENU);
		if (font == NULL) return false;

		unsigned valid_count = 0U;
		unsigned renderable_count = 0U;
		for (unsigned index = 0U;
			index < sizeof(kMainMenuTextProbes) / sizeof(kMainMenuTextProbes[0]);
			++index) {
			const MainMenuTextProbe &probe = kMainMenuTextProbes[index];
			DialogControlClass *control = menu->Get_Dlg_Item(probe.control_id);
			const WCHAR *text = control != NULL ? control->Get_Text() : NULL;
			unsigned covered_glyphs = 0U;
			unsigned advance = 0U;
			const bool valid = Is_Valid_Translated_Text(text);
			const bool renderable = Text_Has_Renderable_Glyphs(font, text,
				&covered_glyphs, &advance);
			printf("a31.frontend_mainmenu_control_%s=%s,renderable=%s,len=%u,glyphs=%u,advance=%u\n",
				probe.desc, valid ? "valid" : "invalid",
				renderable ? "true" : "false", Wide_Text_Length(text),
				covered_glyphs, advance);
			fflush(stdout);
			if (valid) ++valid_count;
			if (renderable) ++renderable_count;
		}
		REF_PTR_RELEASE(font);
		if (valid_count_out != NULL) *valid_count_out = valid_count;
		if (renderable_count_out != NULL) *renderable_count_out = renderable_count;
		const unsigned expected =
			sizeof(kMainMenuTextProbes) / sizeof(kMainMenuTextProbes[0]);
		return valid_count == expected && renderable_count == expected;
	}

	void Stage(const char *name)
	{
	fprintf(stderr, "a31.stage=%s\n", name);
	fflush(stderr);
}

bool Client_Connection_Present(const char *stage)
{
	const bool present = cNetwork::PClientConnection != NULL;
	if (!present) {
		fprintf(stderr, "a31.network_client_connection.%s=missing\n", stage);
		fflush(stderr);
	}
	return present;
}

bool Validate_Frontend_Render_Object(WW3DAssetManager *asset_manager,
	const char *name)
{
	if (asset_manager == NULL || name == NULL) return false;
	RenderObjClass *object = asset_manager->Create_Render_Obj(name);
	const bool available = object != NULL;
	REF_PTR_RELEASE(object);
	return available;
}

bool Validate_Frontend_Font_File(FileFactoryClass &factory, const char *name,
	unsigned *byte_count)
{
	if (byte_count != NULL) *byte_count = 0;
	FileClass *file = factory.Get_File(name);
	if (file == NULL || !file->Is_Available()) {
		if (file != NULL) factory.Return_File(file);
		return false;
	}
	const int size = file->Size();
	unsigned char signature[4] = {};
	const bool opened = file->Open(FileClass::READ) != 0;
	const int read = opened ? file->Read(signature, sizeof(signature)) : 0;
	if (opened) file->Close();
	factory.Return_File(file);
	if (byte_count != NULL && size > 0) *byte_count = static_cast<unsigned>(size);
	/* TrueType/OpenType containers accepted by FreeType.  This proves the real
	** retail font is reachable through Renegade's factory/MIX path, without
	** treating a generic blob as a usable frontend font. */
	const bool recognized =
		(signature[0] == 0x00 && signature[1] == 0x01 &&
		 signature[2] == 0x00 && signature[3] == 0x00) ||
		(signature[0] == 'O' && signature[1] == 'T' &&
		 signature[2] == 'T' && signature[3] == 'O') ||
		(signature[0] == 't' && signature[1] == 'r' &&
		 signature[2] == 'u' && signature[3] == 'e');
	return size > 4 && read == static_cast<int>(sizeof(signature)) && recognized;
}

bool Validate_Frontend_Font_Glyph(WW3DAssetManager *asset_manager,
	const char *family, WCHAR glyph, unsigned *width_out, unsigned *height_out,
	unsigned *covered_pixels_out)
{
	if (width_out != NULL) *width_out = 0;
	if (height_out != NULL) *height_out = 0;
	if (covered_pixels_out != NULL) *covered_pixels_out = 0;
	if (asset_manager == NULL) return false;
	FontCharsClass *font = asset_manager->Get_FontChars(family, 12, false);
	if (font == NULL) return false;
	const int width = font->Get_Char_Width(glyph);
	const int height = font->Get_Char_Height();
	bool valid = width > 0 && height > 0 && width <= 128 && height <= 128;
	unsigned covered_pixels = 0;
	if (valid) {
		std::vector<uint16> pixels(static_cast<size_t>(width) * static_cast<size_t>(height));
		font->Blit_Char(glyph, pixels.data(), width * static_cast<int>(sizeof(uint16)), 0, 0);
		for (uint16 pixel : pixels) {
			if ((pixel & 0xF000U) != 0) ++covered_pixels;
		}
		valid = covered_pixels != 0;
	}
	REF_PTR_RELEASE(font);
	if (width_out != NULL && width > 0) *width_out = static_cast<unsigned>(width);
	if (height_out != NULL && height > 0) *height_out = static_cast<unsigned>(height);
	if (covered_pixels_out != NULL) *covered_pixels_out = covered_pixels;
	return valid;
}

/*
** Exercise the actual single-player frontend owner before the direct M00
** development route begins.  The Vita console boundary intentionally has no
** desktop console window, but it must not suppress the original WWUI setup:
** RenegadeDialogMgrClass owns StyleMgr, MenuDialog, input installation, and
** the dialog resource route.  This deliberately uses Goto_Location rather
** than a locally constructed presenter, and restores the former console
** state before gameplay setup continues.
*/
		bool Validate_Authentic_Main_Menu_Lifecycle(unsigned *control_count_out,
			unsigned *render_frames_out, bool *mode_lifecycle_out,
			unsigned *valid_label_count_out, unsigned *renderable_label_count_out)
	{
		if (control_count_out != NULL) *control_count_out = 0;
		if (render_frames_out != NULL) *render_frames_out = 0;
		if (mode_lifecycle_out != NULL) *mode_lifecycle_out = false;
		if (valid_label_count_out != NULL) *valid_label_count_out = 0U;
		if (renderable_label_count_out != NULL) *renderable_label_count_out = 0U;

	ConsoleBox.Set_Exclusive(false);
	RenegadeDialogMgrClass::Initialize();
	/* The original menu owner is deliberately registered for this bounded
	 * lifecycle rather than represented by a headless mode.  Combat is already
	 * registered as the direct M00 route's query owner, so MenuGameMode's
	 * GameInitMgr check preserves original single-player semantics. */
	MenuGameModeClass2 menu_mode;
	GameModeManager::Add(&menu_mode);
	/* Goto_Location owns MainMenuDialog construction and, in the released
	 * frontend, activates the already-registered Menu mode.  Keep that exact
	 * ordering here: direct Activate would conceal a missing manager owner. */
	RenegadeDialogMgrClass::Goto_Location(RenegadeDialogMgrClass::LOC_MAIN_MENU);

		MainMenuDialogClass *const menu = MainMenuDialogClass::Get_Instance();
		const unsigned controls = menu != NULL && menu->Get_Control_Count() > 0
			? static_cast<unsigned>(menu->Get_Control_Count()) : 0U;
		unsigned valid_label_count = 0U;
		unsigned renderable_label_count = 0U;
		const bool menu_labels_valid = Validate_Main_Menu_Control_Text(menu,
			&valid_label_count, &renderable_label_count);
		const unsigned initial_dialog_count =
			static_cast<unsigned>(DialogMgrClass::Get_Dialog_Count());
	unsigned rendered_frames = 0;
	for (unsigned frame = 0; menu != NULL && frame < 3U; ++frame) {
		GameModeManager::Think();
		DialogMgrClass::On_Frame_Update();
		DialogMgrClass::Render();
		++rendered_frames;
	}

	const bool settings_before_scene = Validate_Pre_Scene_Settings();
	Print("frontend_settings_before_scene", settings_before_scene);
	const bool mode_active = settings_before_scene && menu_mode.Is_Active() &&
		GameModeManager::Find("Menu") == &menu_mode;
	// Exercise the original auto-link command after every manager re-entry.
	// Directly constructing Load would conceal factories deleted at shutdown.
	const int dialogs_before_load = DialogMgrClass::Get_Dialog_Count();
	if (menu != NULL) menu->On_Command(IDC_MENU_LOAD_SP_GAME_BUTTON, BN_CLICKED, 0);
	const bool load_factory_created_dialog =
		DialogMgrClass::Get_Dialog_Count() == dialogs_before_load + 1;
	Print("frontend_load_factory_after_reinitialize", load_factory_created_dialog);
	bool load_focus_valid = true;
	if (::getenv("RENEGADE_HOST_LOAD_FOCUS_FIXTURE") != NULL) {
		// Optional private original-save fixture; never required by public builds.
		for (unsigned frame = 0; frame < 180U; ++frame) {
			WW3D::Sync(WW3D::Get_Sync_Time() + 16U);
			DialogMgrClass::On_Frame_Update();
			DialogMgrClass::Render();
		}
		DialogBaseClass *load = DialogMgrClass::Get_Active_Dialog();
		load_focus_valid = load != NULL && load->Get_Dlg_ID() == IDD_MENU_LOAD_SP_GAME;
		if (load_focus_valid) {
			ListCtrlClass *list = static_cast<ListCtrlClass *>(load->Get_Dlg_Item(IDC_LOAD_GAME_LIST_CTRL));
			DialogControlClass *remove = load->Get_Dlg_Item(IDC_DELETE_GAME_BUTTON);
			load_focus_valid = list != NULL && remove != NULL;
			if (load_focus_valid) {
				for (int row = 0; row < list->Get_Entry_Count(); ++row) {
					list->Set_Curr_Sel(row);
					if (remove->Is_Enabled()) break;
				}
				load_focus_valid = remove->Is_Enabled() && remove->Is_Visible();
				A4_Frontend_Reset_Trace();
				A4_Frontend_Begin_Menu_Loop();
				DialogMgrClass::Set_Focus(list);
				bool reached_delete = false;
				for (unsigned step = 0; step < 4U; ++step) {
					A4_Frontend_Set_Test_WWUI_Key_State(VK_TAB, true);
					A4_Frontend_Pump_WWUI_Key_Transitions();
					A4_Frontend_Set_Test_WWUI_Key_State(VK_TAB, false);
					A4_Frontend_Pump_WWUI_Key_Transitions();
					DialogControlClass *focus = DialogMgrClass::Get_Focus();
					printf("a31.load_focus_step=%u id=%d delete=%d\n", step + 1,
						focus != NULL ? focus->Get_ID() : -1, IDC_DELETE_GAME_BUTTON);
					reached_delete = reached_delete || focus == remove;
					DialogMgrClass::On_Frame_Update();
				}
				A4_Frontend_End_Menu_Loop();
				load_focus_valid = load_focus_valid && reached_delete;
			}
		}
		Print("frontend_load_list_to_delete_controller_focus", load_focus_valid);
	}
	menu_mode.Deactivate();
	GameModeManager::Safely_Deactivate();
	const bool mode_shutdown = menu_mode.Is_Inactive();
		GameModeManager::Remove(&menu_mode);
		const bool valid = menu != NULL && controls > 0U &&
			initial_dialog_count > 0U && rendered_frames == 3U &&
			mode_active && mode_shutdown && menu_labels_valid && load_factory_created_dialog && load_focus_valid;
		RenegadeDialogMgrClass::Shutdown();
		ConsoleBox.Set_Exclusive(true);

		if (control_count_out != NULL) *control_count_out = controls;
		if (render_frames_out != NULL) *render_frames_out = rendered_frames;
		if (valid_label_count_out != NULL) *valid_label_count_out = valid_label_count;
		if (renderable_label_count_out != NULL) *renderable_label_count_out =
			renderable_label_count;
			if (mode_lifecycle_out != NULL) *mode_lifecycle_out =
				mode_active && mode_shutdown;
			return valid;
	}

	bool Validate_Frontend_Controller_Navigation(unsigned *control_count_out)
	{
		if (control_count_out != NULL) *control_count_out = 0;
		ConsoleBox.Set_Exclusive(false);
		RenegadeDialogMgrClass::Initialize();
		MenuGameModeClass2 menu_mode;
		GameModeManager::Add(&menu_mode);
		RenegadeDialogMgrClass::Goto_Location(RenegadeDialogMgrClass::LOC_MAIN_MENU);
		for (unsigned pump_index = 0; pump_index < 180U &&
				(DialogMgrClass::Get_Active_Dialog() == NULL ||
				 DialogMgrClass::Get_Focus() == NULL);
			 ++pump_index) {
			WW3D::Sync(WW3D::Get_Sync_Time() + 16U);
			DialogMgrClass::On_Frame_Update();
			DialogMgrClass::Render();
		}

		MainMenuDialogClass *const menu = MainMenuDialogClass::Get_Instance();
		DialogControlClass *const initial_focus = DialogMgrClass::Get_Focus();
		if (control_count_out != NULL && menu != NULL) {
			*control_count_out = static_cast<unsigned>(menu->Get_Control_Count());
		}

		A4_Frontend_Reset_Trace();
		A4_Frontend_Begin_Menu_Loop();
		A4_Frontend_Set_Test_WWUI_Key_State(VK_DOWN, true);
		A4_Frontend_Pump_WWUI_Key_Transitions();
		DialogMgrClass::On_Frame_Update();
		DialogControlClass *const after_down_focus = DialogMgrClass::Get_Focus();
		A4_Frontend_Set_Test_WWUI_Key_State(VK_DOWN, false);
		A4_Frontend_Pump_WWUI_Key_Transitions();
		DialogMgrClass::On_Frame_Update();
		A4_Frontend_Set_Test_WWUI_Key_State(VK_UP, true);
		A4_Frontend_Pump_WWUI_Key_Transitions();
		DialogMgrClass::On_Frame_Update();
		DialogControlClass *const after_up_focus = DialogMgrClass::Get_Focus();
		A4_Frontend_Set_Test_WWUI_Key_State(VK_UP, false);
		A4_Frontend_Pump_WWUI_Key_Transitions();
		DialogMgrClass::On_Frame_Update();
		const bool dialog_controls = ::getenv("RENEGADE_HOST_DIALOG_CONTROLS") == NULL ||
			Host_Validate_Dialog_Controls();
		A4_Frontend_End_Menu_Loop();

		if (DialogMgrClass::Get_Active_Dialog() != NULL) {
			DialogMgrClass::Set_Active_Dialog(NULL);
			for (unsigned pump_index = 0; pump_index < 180U &&
					DialogMgrClass::Get_Active_Dialog() != NULL;
				 ++pump_index) {
				WW3D::Sync(WW3D::Get_Sync_Time() + 16U);
				DialogMgrClass::Render();
			}
		}

		menu_mode.Deactivate();
		GameModeManager::Safely_Deactivate();
		GameModeManager::Remove(&menu_mode);
		RenegadeDialogMgrClass::Shutdown();
		ConsoleBox.Set_Exclusive(true);

		return dialog_controls && menu != NULL && initial_focus != NULL &&
			after_down_focus != NULL && after_down_focus != initial_focus &&
			after_up_focus == initial_focus;
	}

#include "menu_pointer_probe.h"
#include "memory_growth_probe.h"

	bool Validate_Frontend_Movie_Provider_Route(unsigned *play_requests_out,
		unsigned *skip_requests_out, char *last_movie_out, unsigned last_movie_size)
	{
		if (play_requests_out != NULL) *play_requests_out = 0;
		if (skip_requests_out != NULL) *skip_requests_out = 0;
		if (last_movie_out != NULL && last_movie_size != 0U) last_movie_out[0] = '\0';

		ConsoleBox.Set_Exclusive(false);
		A4_Frontend_Reset_Trace();
		A4_Frontend_Begin_Menu_Loop();
		RenegadeDialogMgrClass::Initialize();
		MenuGameModeClass2 menu_mode;
		MovieGameModeClass movie_mode;
		GameModeManager::Add(&menu_mode);
		GameModeManager::Add(&movie_mode);
		movie_mode.Activate();
		movie_mode.Startup_Movies();

		for (unsigned frame = 0; frame < 4U; ++frame) {
			GameModeManager::Think();
			DialogMgrClass::On_Frame_Update();
		}
		const A4FrontendTrace trace = A4_Frontend_Get_Trace();
		if (play_requests_out != NULL) *play_requests_out = trace.movie_play_requests;
		if (skip_requests_out != NULL) *skip_requests_out = trace.movie_skip_requests;
		if (last_movie_out != NULL && last_movie_size != 0U) {
			::strncpy(last_movie_out, trace.last_movie, last_movie_size - 1U);
			last_movie_out[last_movie_size - 1U] = '\0';
		}

		const bool valid = trace.movie_play_requests >= 2U &&
			trace.movie_skip_requests >= 2U &&
			::strstr(trace.last_movie, "R_INTRO.BIK") != NULL &&
			MainMenuDialogClass::Get_Instance() != NULL &&
			DialogMgrClass::Get_Dialog_Count() > 0;

		menu_mode.Deactivate();
		movie_mode.Deactivate();
		GameModeManager::Safely_Deactivate();
		GameModeManager::Remove(&movie_mode);
		GameModeManager::Remove(&menu_mode);
		RenegadeDialogMgrClass::Shutdown();
		A4_Frontend_End_Menu_Loop();
		ConsoleBox.Set_Exclusive(true);
		return valid;
	}

	bool Validate_Frontend_Tutorial_Start_Latch(char *map_out, unsigned map_size)
	{
		if (map_out != NULL && map_size != 0U) map_out[0] = '\0';
		ConsoleBox.Set_Exclusive(false);
		A4_Frontend_Reset_Trace();
		A4_Frontend_Begin_Menu_Loop();
		RenegadeDialogMgrClass::Initialize();
		MenuGameModeClass2 menu_mode;
		GameModeManager::Add(&menu_mode);

		StartSPGameDialogClass *dialog = new StartSPGameDialogClass;
		dialog->Start_Dialog();
		dialog->On_Command(IDC_MENU_START_TUTORIAL_BUTTON, BN_CLICKED, 0);
		REF_PTR_RELEASE(dialog);

		const A4FrontendTrace trace = A4_Frontend_Get_Trace();
		if (map_out != NULL && map_size != 0U) {
			::strncpy(map_out, trace.tutorial_map, map_size - 1U);
			map_out[map_size - 1U] = '\0';
		}
		const bool valid = trace.tutorial_start_latched &&
			::strcmp(trace.tutorial_map, "M00_Tutorial.mix") == 0 &&
			trace.tutorial_team_choice == -1 &&
			GameModeManager::Find("Combat") != NULL && !trace.reload_requested;
		// A load from pause remains a request until the outer session owner
		// has destroyed menu references and completed the original teardown.
		A4_Frontend_Begin_Pause_Loop();
		GameInitMgrClass::Start_Game("M00_Tutorial.mix", -1, 0);
		const A4FrontendTrace reload = A4_Frontend_Get_Trace();
		A4_Frontend_End_Menu_Loop();
		const bool deferred_reload = reload.reload_requested &&
			A4_Frontend_Get_Trace().reload_requested &&
			::strcmp(reload.tutorial_map, "M00_Tutorial.mix") == 0;
		A4_Frontend_Begin_Menu_Loop();
		const bool fresh_menu_clears_request = !A4_Frontend_Get_Trace().reload_requested;

		menu_mode.Deactivate();
		GameModeManager::Safely_Deactivate();
		GameModeManager::Remove(&menu_mode);
		RenegadeDialogMgrClass::Shutdown();
		GameInitMgrClass::Shutdown();
		A4_Frontend_End_Menu_Loop();
		ConsoleBox.Set_Exclusive(true);
		return valid && deferred_reload && fresh_menu_clears_request;
	}


	bool Prepare_Explosion_Choice_For_Smoke(DefinitionClass *definition,
		const char *name, unsigned depth)
	{
		if (definition == NULL || depth >= 4U) {
			printf("a31.m13_sam_prewarm=%s missing_or_deep=%u\n", name, depth);
			return false;
		}
		if (definition->Get_Class_ID() == CLASSID_TWIDDLERS) {
			const TwiddlerClass *twiddler = (const TwiddlerClass *)definition;
			const int count = twiddler->Get_Referenced_Definition_Count();
			bool all_ready = count > 0;
			printf("a31.m13_sam_prewarm_twiddler=%s choices=%d\n", name, count);
			for (int index = 0; index < count; ++index) {
				DefinitionClass *choice = DefinitionMgrClass::Find_Definition(
					twiddler->Get_Referenced_Definition_ID(index), false);
				if (!Prepare_Explosion_Choice_For_Smoke(choice, name, depth + 1U)) {
					all_ready = false;
				}
			}
			return all_ready;
		}
		if (definition->Get_Class_ID() != CLASSID_DEF_EXPLOSION) {
			printf("a31.m13_sam_prewarm=%s unexpected_class=%u\n", name,
				static_cast<unsigned>(definition->Get_Class_ID()));
			return false;
		}
		ExplosionDefinitionClass *explosion =
			(ExplosionDefinitionClass *)definition;
		PhysDefClass *phys_def = static_cast<PhysDefClass *>(
			DefinitionMgrClass::Find_Definition(explosion->PhysDefID));
		TimedDecorationPhysClass *phys = phys_def != NULL &&
			phys_def->Is_Type("TimedDecorationPhysDef") ?
			static_cast<TimedDecorationPhysClass *>(phys_def->Create()) : NULL;
		const bool ready = phys != NULL && phys->Peek_Model() != NULL;
		printf("a31.m13_sam_prewarm=%s variant=%s ready=%d\n", name,
			explosion->Get_Name(), ready ? 1 : 0);
		if (phys != NULL) phys->Release_Ref();
		return ready;
	}

	} // namespace

#if !defined(__vita__)
int Run_M01_Reinforcements_Probe();
int Run_Script_Autosave_Probe();
int Run_Conversation_Reset_Probe();
int Run_Mission_Mode_Probe();
int Run_Mission_Startup_Probe();
#if defined(RENEGADE_A35_ORIGINAL_WWAUDIO)
int Run_Vehicle_Animation_Probe();
#endif
#endif

// What a player does after dying or failing: press Restart in the original popup.
static bool Restart_Mission_After_Death(GameModeClass *combat_mode, const char *level_mix, bool failed = false)
{
#if defined(RENEGADE_A35_ORIGINAL_WWAUDIO)
	const RunningClock clock; // Continue_Game waits for elapsed time
#endif
	if (failed) cGod::Mission_Failed(); else cGod::Star_Killed();
	DialogBaseClass *popup = DialogMgrClass::Get_Active_Dialog();
	if (!popup || popup->Get_Dlg_ID() != (failed ? IDD_FAILED_OPTIONS : IDD_DEATH_OPTIONS)) return false;
	popup->Add_Ref();
	popup->On_Command(failed ? IDC_FAILED_OPTION_RESTART : IDC_DEATH_OPTION_RESTART, BN_CLICKED, 0);
	popup->Release_Ref();
	if (!combat_mode->Is_Active() || !cGod::Has_Pending_Restart()) return false;
	TimeManager::Set_Time_Scale(1.0f);
	cGod::Restart();
	SoldierGameObj *star = CombatManager::Get_The_Star();
	return A35_Level_Load_Get_Failure() == A35_LOAD_NO_FAILURE && star &&
		!stricmp(level_mix, The_Game()->Get_Map_Name()) &&
		A31_Interactive_Restart_Mission_Completion_Observation();
}

// Every session returns before the next one starts, as on the console, so that
// its archives do not stay open and count as growth.
constexpr int kNextSession = -1;
static int Run_Session(int argc, char **argv);

#if !defined(__vita__)
// Enumerate the linked provider without loading a level or creating a script.
// Byte encoding keeps parameter lists with whitespace unambiguous.
static int Report_Script_Registry()
{
	extern int Get_Script_Count();
	extern const char *Get_Script_Name(int);
	extern const char *Get_Script_Param_Description(int);
	const int count = Get_Script_Count();
	if (count <= 0 || Get_Script_Name(count)) return 1;
	for (int i = 0; i < count; ++i) {
		const char *name = Get_Script_Name(i);
		const char *params = Get_Script_Param_Description(i);
		if (!name || !*name) return 1;
		printf("a31.script_factory %d ", i);
		for (const char *p = name; *p; ++p) printf("%02x", (unsigned char)*p);
		putchar(' ');
		for (const char *p = params; p && *p; ++p) printf("%02x", (unsigned char)*p);
		putchar('\n');
	}
	printf("a31.script_factories=%d\n", count);
	return ferror(stdout) ? 1 : 0;
}
#endif

int main(int argc, char **argv)
{
	int result;
	do result = Run_Session(argc, argv); while (result == kNextSession);
	return result;
}

static int Run_Session(int argc, char **argv)
{
#if !defined(__vita__)
	if (argc == 2 && strcmp(argv[1], "--script-registry") == 0)
		return Report_Script_Registry();
	if (argc == 2 && strcmp(argv[1], "--m01-reinforcements-selftest") == 0)
		return Run_M01_Reinforcements_Probe();
	if (argc == 2 && strcmp(argv[1], "--script-autosave-selftest") == 0)
		return Run_Script_Autosave_Probe();
	if (argc == 2 && strcmp(argv[1], "--conversation-reset-selftest") == 0)
		return Run_Conversation_Reset_Probe();
	if (argc == 2 && strcmp(argv[1], "--mission-mode-selftest") == 0)
		return Run_Mission_Mode_Probe();
	if (argc == 2 && strcmp(argv[1], "--mission-startup-selftest") == 0)
		return Run_Mission_Startup_Probe();
#endif
#if defined(RENEGADE_ORIGINAL_SORTING) && defined(RENEGADE_HOST_ABI_TEST)
	if (argc == 3 && strcmp(argv[1], "--sorting-selftest") == 0) {
		WWMath::Init();
		if (WW3D::Init(NULL, NULL, true) != WW3D_ERROR_OK) return 1;
		bool passed = false;
		if (strcmp(argv[2], "basic") == 0) passed = Check_Original_Sorting_Renderer();
		if (strcmp(argv[2], "strip") == 0) passed = Check_Native_Strip_Renderer();
		if (strcmp(argv[2], "statistics") == 0) passed = Check_Original_Frame_Statistics();
		if (strcmp(argv[2], "lights") == 0) passed = Check_Original_Light_Environment();
		if (strcmp(argv[2], "nodes") == 0) passed = Check_Original_Sorting_Capacity(4097, 3, 1);
		if (strcmp(argv[2], "vertices") == 0) passed = Check_Original_Sorting_Capacity(3000, 24, 1);
		if (strcmp(argv[2], "indices") == 0) passed = Check_Original_Sorting_Capacity(2, 3, 11000);
		if (strcmp(argv[2], "zero") == 0) passed = Check_Original_Sorting_Capacity(1, 3, 0);
		if (strcmp(argv[2], "index-limit") == 0) passed = Check_Original_Sorting_Capacity(1, 3, 21845);
		if (strcmp(argv[2], "vertex-limit") == 0) passed = Check_Original_Sorting_Capacity(1, 65535, 1);
		if (strcmp(argv[2], "interleaved") == 0) passed = Check_Original_Sorting_Capacity(1000, 72, 2, true);
		if (strcmp(argv[2], "merge") == 0) passed = Check_Sorting_Run_Merge(0U) &&
			Check_Sorting_Run_Merge(1U) && Check_Sorting_Run_Merge(2U);
		if (strncmp(argv[2], "mesh-", 5) == 0) passed = Check_Mesh_Draw_Contract(argv[2] + 5);
		WW3D::Shutdown();
		return passed ? 0 : 1;
	}
#endif
    if (argc == 2 && strcmp(argv[1], "--state-machine-selftest") == 0)
        return OriginalStateMachineProbe::Run();
    if (argc >= 3 && argc <= 258 && strcmp(argv[1], "--persist-factories") == 0) {
        for (int i = 2; i < argc; ++i) {
            char *end = NULL;
            const unsigned long id = strtoul(argv[i], &end, 10);
            if (!*argv[i] || *end || id > 0xffffffffUL) return 2;
            printf("persist_factory.%lu=%d\n", id,
                SaveLoadSystemClass::Find_Persist_Factory(static_cast<uint32>(id)) != NULL);
        }
        return 0;
    }
	if ((argc == 3 || argc == 4) && strcmp(argv[1], "--export-resource-options") == 0)
		return DirectClientProbe::Export_Resource_Options(argv[2], argc == 4 ? argv[3] : "C&C_ResourceFixture.mix");
	if (argc == 2 && strcmp(argv[1], "--direct-client-selftest") == 0)
		return DirectClientProbe::Run();
	if (argc == 4 && strcmp(argv[1], "--options-wire-probe") == 0)
		return DirectClientProbe::Replay_Options(argv[2], argv[3]);
	if (argc == 2 && strcmp(argv[1], "--tt-server-info-selftest") == 0)
		return DirectClientProbe::TT_Server_Info_Test();
	if (argc == 2 && strcmp(argv[1], "--tt-client-greeting-selftest") == 0)
		return DirectClientProbe::TT_Client_Greeting_Test();
	if (argc == 2 && strcmp(argv[1], "--missing-network-preset-selftest") == 0)
		return DirectClientProbe::Run_Missing_Preset();
	if (argc == 2 && strcmp(argv[1], "--building-factory-selftest") == 0)
		return DirectClientProbe::Building_Factory_Test();
	if (argc == 2 && strcmp(argv[1], "--announcement-selftest") == 0)
		return DirectClientProbe::Announcement_Test();
	if (argc == 2 && strcmp(argv[1], "--connection-timeout-selftest") == 0)
		return DirectClientProbe::Run_Timeout();
	if (argc == 2 && strcmp(argv[1], "--client-options-selftest") == 0)
		return DirectClientProbe::Run_Options();
	if (argc == 2 && strcmp(argv[1], "--tt-physical-rare-selftest") == 0)
		return DirectClientProbe::Physical_Rare_Test();
	if (argc == 2 && strcmp(argv[1], "--tt-soldier-rare-selftest") == 0)
		return Validate_TT_Soldier_Rare();
	if (argc == 2 && strcmp(argv[1], "--tt-smart-frequent-selftest") == 0)
		return Validate_TT_Smart_Frequent();
	if (argc == 2 && strcmp(argv[1], "--tt-soldier-frequent-selftest") == 0)
		return Validate_TT_Soldier_Frequent();
	if (argc == 2 && strcmp(argv[1], "--tt-vehicle-selftest") == 0)
		return Validate_TT_Vehicle_Vectors();
	if (argc == 2 && strcmp(argv[1], "--tt-purchase-catalog-selftest") == 0)
		return Validate_TT_Purchase_Catalogs();
	if (argc == 2 && strcmp(argv[1], "--tt-c4-selftest") == 0)
		return Validate_TT_C4_Vectors();
	if (argc == 2 && strcmp(argv[1], "--tt-defense-selftest") == 0)
		return Validate_TT_Defense();
	static unsigned interactive_cycle = 0;
	static int saved_player_id = 0;
	static CampaignResumeProbe saved_state;
	static CampaignDamageProbe damage_probe;
	static Vector3 saved_position(0, 0, 0);
	static SignalReloadProbe signals;
	// "save" ends after writing the game and "load" starts from that file.
	const char *fresh_process = getenv("A31_HOST_FRESH_PROCESS");
	if (fresh_process && !strcmp(fresh_process, "load") && !interactive_cycle) interactive_cycle = 1;
	struct HandoffWeapon {
		int id;
		int rounds;
		bool owned;
		std::string name;
	};
	static std::vector<HandoffWeapon> handoff_weapons;
	static unsigned char handoff_state[64] = {};
	static unsigned handoff_state_size = 0U;
	static char handoff_next_archive[96] = {};
	static float handoff_health = 0.0f;
	static float handoff_shield = 0.0f;
	if (argc == 2 && strcmp(argv[1], "--network-selftest") == 0)
		return Validate_Original_WWNet_Packets();
#if defined(RENEGADE_A35_ORIGINAL_WWAUDIO)
	if (argc == 2 && strcmp(argv[1], "--audio-defaults-selftest") == 0)
		return Validate_First_Run_Audio();
	if (argc == 2 && strcmp(argv[1], "--audio-release-selftest") == 0)
		return AudioReleaseProbe::Run();
	if (argc == 2 && strcmp(argv[1], "--audio-release-owner-selftest") == 0)
		return AudioReleaseProbe::Run_Release_Owner();
	if (argc == 2 && strcmp(argv[1], "--audio-restore-selftest") == 0)
		return AudioReleaseProbe::Run_Restored_Sound();
	if (argc == 2 && strcmp(argv[1], "--audio-sound-end-selftest") == 0)
		return AudioReleaseProbe::Run_Sound_Ends();
	if (argc == 2 && strcmp(argv[1], "--audio-start-sounds-selftest") == 0)
		return AudioReleaseProbe::Run_Start_Sounds();
	if (argc == 2 && strcmp(argv[1], "--audio-cache-growth-selftest") == 0)
		return AudioReleaseProbe::Run_Cache_Growth();
	if (argc == 2 && strcmp(argv[1], "--audio-resident-wave-selftest") == 0)
		return AudioReleaseProbe::Run_Resident_Wave();
	if (argc == 2 && strcmp(argv[1], "--audio-spatial-reuse-selftest") == 0)
		return AudioReleaseProbe::Run_Spatial_Reuse();
	if (argc == 2 && strcmp(argv[1], "--audio-flush-enqueue-selftest") == 0)
		return AudioReleaseProbe::Run_Flush_Enqueue();
	if (argc == 2 && strcmp(argv[1], "--audio-logical-removal-selftest") == 0)
		return AudioReleaseProbe::Run_Logical_Removal();
	if (argc == 2 && strcmp(argv[1], "--audio-audible-removal-selftest") == 0)
		return AudioReleaseProbe::Run_Audible_Removal();
	if (argc == 2 && strcmp(argv[1], "--audio-completed-sounds-selftest") == 0)
		return AudioReleaseProbe::Run_Completed_Sounds();
	if (argc == 2 && strcmp(argv[1], "--audio-continuous-removal-selftest") == 0)
		return AudioReleaseProbe::Run_Continuous_Removal();
	if (argc == 2 && strcmp(argv[1], "--audio-spatial-mix-selftest") == 0)
		return AudioReleaseProbe::Run_Spatial_Mix();
	if (argc == 2 && strcmp(argv[1], "--audio-scene-motion-selftest") == 0)
		return AudioReleaseProbe::Run_Scene_Motion();
	if (argc == 2 && strcmp(argv[1], "--vehicle-animation-load-selftest") == 0)
		return Run_Vehicle_Animation_Probe();
	if (argc == 2 && strcmp(argv[1], "--audio-camera-listener-selftest") == 0)
		return AudioReleaseProbe::Run_Camera_Listener();
#endif
	if (argc == 2 && strcmp(argv[1], "--local-session-selftest") == 0)
		return Validate_Local_Session_Boundaries();
	if (argc == 2 && strcmp(argv[1], "--mission-ranks-selftest") == 0)
		return MissionRankProbe::Run();
	if (argc == 3 && strcmp(argv[1], "--ttfs-cache-selftest") == 0)
		return Validate_TTFS_Fixture_Factory(argv[2]);
	if (argc == 3 && strcmp(argv[1], "--ttfs-archive-selftest") == 0)
		return Validate_TTFS_Fixture_Factory(argv[2], true);
	const unsigned cycle = ++interactive_cycle;
	if (argc != 5 && argc != 6 && argc != 7 && argc != 8) {
		fprintf(stderr, "usage: %s RETAIL_ROOT USER_ROOT CACHE_ROOT MODS_ROOT [LEVEL_MIX] [M13_INVENTORY|M13_INTRO_SMOKE|M13_SAM_DAMAGE_SMOKE|M13_SAM_PREWARM_SMOKE|SKIRMISH_SMOKE|PRACTICE_SOAK|PRACTICE_ROUND|PRACTICE_ROTATE|CAMPAIGN_RESUME|CAMPAIGN_AUTOSAVE|CAMPAIGN_RESTART|CAMPAIGN_HANDOFF|CAMPAIGN_FINALE|CAMPAIGN_PILOT]\n", argv[0]);
		return 2;
	}
	const char *requested_level_mix = argc >= 6 ? argv[5] : "M00_Tutorial.mix";
	if (argc == 7 && !strcmp(argv[6], "CAMPAIGN_RESTART"))
		requested_level_mix = MemoryGrowthProbe::Map(cycle, requested_level_mix);
	const bool handoff_requested = argc == 7 &&
		!strcmp(argv[6], "CAMPAIGN_HANDOFF");
	const bool finale_requested = argc == 7 &&
		!strcmp(argv[6], "CAMPAIGN_FINALE");
	// A pilot run may carry on through the campaign, one mission per cycle.
	const char *pilot_missions = argc == 7 && !strcmp(argv[6], "CAMPAIGN_PILOT") ?
		getenv("A31_HOST_PILOT_MISSIONS") : nullptr;
	const unsigned pilot_mission_count = pilot_missions ? unsigned(atoi(pilot_missions)) : 1U;
	const std::string arrival_archive = handoff_next_archive;
	const char *level_mix = ((handoff_requested && cycle == 2U) || (pilot_missions && cycle > 1U)) &&
		!arrival_archive.empty() ? arrival_archive.c_str() : requested_level_mix;
	std::string negotiated_map;
	const bool remote_purchase = argc == 8 && (strcmp(argv[6], "REMOTE_SERVER_PURCHASE_SMOKE") == 0 ||
		strcmp(argv[6], "REMOTE_CLIENT_PURCHASE_SMOKE") == 0);
	const bool remote_server = argc == 8 && (strcmp(argv[6], "REMOTE_SERVER_SMOKE") == 0 ||
		strcmp(argv[6], "REMOTE_SERVER_PURCHASE_SMOKE") == 0);
	const bool tt_admission = argc == 8 && strcmp(argv[6], "TT_ADMISSION_PROBE") == 0;
	const bool tt_soak = argc == 8 && strcmp(argv[6], "TT_WORLD_SOAK") == 0;
	bool tt_world = tt_soak || (argc == 8 && strcmp(argv[6], "TT_WORLD_PROBE") == 0);
	const bool resource_fixture = argc == 8 && strcmp(argv[6], "RESOURCE_ADMISSION_FIXTURE") == 0;
	const bool remote_admission = tt_admission || resource_fixture ||
		(argc == 8 && strcmp(argv[6], "REMOTE_ADMISSION_PROBE") == 0);
	const bool remote_client = tt_world || remote_admission || (argc == 8 && (strcmp(argv[6], "REMOTE_CLIENT_SMOKE") == 0 ||
		strcmp(argv[6], "REMOTE_CLIENT_PURCHASE_SMOKE") == 0));
	const bool remote_smoke = remote_server || remote_client;
	const bool local_scene = argc == 8 && getenv("A31_HOST_LOCAL_SCENE") &&
		(!strcmp(argv[6], "REMOTE_SERVER_SMOKE") || !strcmp(argv[6], "REMOTE_CLIENT_SMOKE"));
	const bool harvester_lifetime = argc == 7 && strcmp(argv[6], "HARVESTER_LIFETIME_SMOKE") == 0;
	const bool tt_soldier_smoke = argc == 7 && strcmp(argv[6], "TT_SOLDIER_STATE_SMOKE") == 0;
	const bool tt_vehicle_smoke = argc == 7 && strcmp(argv[6], "TT_VEHICLE_STATE_SMOKE") == 0;
	unsigned remote_port = 0;
	bool tt_client_request = false;
	if ((remote_purchase || local_scene) && strchr(argv[7], ':')) return 2; // Isolated loopback experiment only.
	RenegadeNetworkProvider::Endpoint remote_endpoint;
	remote_endpoint.Address = INADDR_LOOPBACK;
	if (remote_admission || (remote_client && strchr(argv[7], ':') != NULL)) {
		if (!RenegadeNetworkProvider::Parse_Client_Request(argv[7], 0, remote_endpoint, tt_client_request)) return 2;
		remote_port = remote_endpoint.PortNumber;
		if (tt_client_request && remote_client && !remote_admission) tt_world = true;
	} else if (remote_smoke) {
		char *end = nullptr;
		unsigned long port = strtoul(argv[7], &end, 10);
		if (!*argv[7] || *end || port < 1024 || port > 65535) return 2;
		remote_port = port;
	}
	const bool m13_sam_prewarm_smoke = argc == 7 &&
		strcmp(level_mix, "M13.mix") == 0 &&
		strcmp(argv[6], "M13_SAM_PREWARM_SMOKE") == 0;
	const bool m13_sam_damage_smoke = argc == 7 &&
		strcmp(level_mix, "M13.mix") == 0 &&
		(strcmp(argv[6], "M13_SAM_DAMAGE_SMOKE") == 0 ||
			m13_sam_prewarm_smoke);
	const bool m13_inventory = argc == 7 &&
		strcmp(level_mix, "M13.mix") == 0 &&
		strcmp(argv[6], "M13_INVENTORY") == 0;
	const bool m13_intro_smoke = argc == 7 &&
		strcmp(level_mix, "M13.mix") == 0 &&
		strcmp(argv[6], "M13_INTRO_SMOKE") == 0;
	const bool m13_save_replay = argc == 7 &&
		strcmp(level_mix, "M13.mix") == 0 &&
		strcmp(argv[6], "M13_SAVE_REPLAY") == 0;
	const bool m01_intro_smoke = argc == 7 &&
		strcmp(level_mix, "M01.mix") == 0 &&
		strcmp(argv[6], "M01_INTRO_SMOKE") == 0;
	const bool m01_save_replay = argc == 7 &&
		strcmp(level_mix, "M01.mix") == 0 &&
		strcmp(argv[6], "M01_SAVE_REPLAY") == 0;
	const bool campaign_map =
		strlen(level_mix) == 7 && level_mix[0] == 'M' && !strcmp(level_mix + 3, ".mix") &&
		((level_mix[1] == '0' && level_mix[2] >= '1' && level_mix[2] <= '9') ||
		 (level_mix[1] == '1' && (level_mix[2] == '0' || level_mix[2] == '1' || level_mix[2] == '3')));
	const bool campaign_auto = campaign_map && argc == 7 && !strcmp(argv[6], "CAMPAIGN_AUTOSAVE") &&
		stricmp(level_mix, "M13.mix");
	const bool campaign_resume = campaign_auto ||
		(campaign_map && argc == 7 && !strcmp(argv[6], "CAMPAIGN_RESUME"));
	const bool campaign_restart = campaign_map && argc == 7 && !strcmp(argv[6], "CAMPAIGN_RESTART");
	const bool campaign_pilot = (campaign_map || !strcmp(level_mix, "M00_Tutorial.mix")) &&
		argc == 7 && !strcmp(argv[6], "CAMPAIGN_PILOT");
	const char *pilot_route = getenv("A31_HOST_PILOT_ROUTE");
	// A starting save belongs to the first map only. Later maps are selected
	// by the original score handoff and must load their own level archive.
	const char *pilot_save = campaign_pilot && cycle == 1U ? getenv("A31_HOST_PILOT_SAVE") : nullptr;
	const char *checkpoint_goal = getenv("A31_HOST_PILOT_CHECKPOINT_GOAL");
	unsigned save_after_goal = 0;
	if (checkpoint_goal) {
		char *end = nullptr;
		const unsigned long number = strtoul(checkpoint_goal, &end, 10);
		// The runner copies an input save to pilotstart.sav in a new profile.
		// Never reuse the source as the hostresume.sav output.
		if (!campaign_pilot || !campaign_map || !pilot_mission_count || pilot_mission_count > 12 ||
			(pilot_save && strcmp(pilot_save, "save\\pilotstart.sav")) ||
			!number || number > 128 || *end) return 2;
		// Earlier missions must complete the original score and level handoff.
		if (cycle == pilot_mission_count) save_after_goal = static_cast<unsigned>(number);
	}
	unsigned observe_through_goal = 0;
	bool live_snapshot_written = false;
	if (const char *through = getenv("A31_HOST_PILOT_OBSERVE_THROUGH")) {
		char *end = nullptr;
		const unsigned long number = strtoul(through, &end, 10);
		if (!checkpoint_goal || getenv("A31_HOST_PILOT_ASSIST") || getenv("A31_HOST_PILOT_STEPS") ||
			*end || !number || number > 128 || number <= save_after_goal) return 2;
		if (save_after_goal) observe_through_goal = static_cast<unsigned>(number);
	}
	if (campaign_pilot && !pilot_route) return 2;
	const bool campaign_handoff = campaign_map && handoff_requested &&
		stricmp(requested_level_mix, "M13.mix") &&
		stricmp(requested_level_mix, "M11.mix");
	const bool handoff_arrival = cycle > 1U && (campaign_pilot || (campaign_handoff && cycle == 2U));
	const bool campaign_finale = campaign_map && finale_requested &&
		!stricmp(level_mix, "M11.mix");
	const char *resume_path = campaign_auto ? "save\\autosave.sav" : "save\\hostresume.sav";
	const char *signal_mode = getenv("A31_HOST_SIGNAL_RELOAD");
	if (signal_mode && !campaign_resume) return 2;
	signals.stop_after_load = signal_mode && !strcmp(signal_mode, "stop");
	const std::string resume_notes = std::string(argv[2]) + "/save/hostresume.txt";
	const std::string after_notes = std::string(argv[2]) + "/save/hostafter.txt";
	auto write_resume_notes = [&](bool after = false) -> bool {
		FILE *notes = fopen((after ? after_notes : resume_notes).c_str(), after ? "wx" : "w");
		if (!notes) return false;
		const bool written = fprintf(notes, "%d %a %a %a ", saved_player_id,
			saved_position.X, saved_position.Y, saved_position.Z) > 0 &&
			saved_state.Write(notes) && (!signal_mode || signals.Write(notes));
		return !fclose(notes) && written;
	};
	if (fresh_process && (!campaign_resume || campaign_auto ||
		(strcmp(fresh_process, "save") && strcmp(fresh_process, "load")))) return 2;
	if (fresh_process && cycle == 2U) {
		FILE *notes = fopen(resume_notes.c_str(), "r");
		const bool read = notes && fscanf(notes, "%d %a %a %a", &saved_player_id,
			&saved_position.X, &saved_position.Y, &saved_position.Z) == 4 &&
			saved_state.Read(notes) && (!signal_mode || signals.Read(notes));
		if (notes) fclose(notes);
		if (!read) return 2;
	}
	const bool trace_m03 = getenv("A31_HOST_M03_BRIEFING") != NULL;
	const char *sabotage = getenv("A31_HOST_M04_SABOTAGE");
	const bool rescue = getenv("A31_HOST_M04_RESCUE") != nullptr;
	const char *mess = getenv("A31_HOST_M04_MESS");
	if (mess && (strcmp(mess, "1") || rescue || sabotage || campaign_auto || !campaign_resume ||
			stricmp(requested_level_mix, "M04.mix"))) return 2;
	const char *m05_mode = getenv("A31_HOST_M05_CATHEDRAL");
	const char *drops = getenv("A31_HOST_M05_DROPS");
	if (drops && (strcmp(drops, "1") || m05_mode || campaign_auto || !campaign_resume ||
			stricmp(requested_level_mix, "M05.mix"))) return 2;
	const bool town = m05_mode && !strcmp(m05_mode, "town");
	if (m05_mode && (stricmp(requested_level_mix, "M05.mix") || campaign_auto ||
		(town ? !campaign_handoff : strcmp(m05_mode, "1") || !campaign_resume))) return 2;
	const bool rescue_chain = rescue && !strcmp(getenv("A31_HOST_M04_RESCUE"), "chain");
	if (rescue && !rescue_chain && strcmp(getenv("A31_HOST_M04_RESCUE"), "1")) return 2;
	const bool rescue_handoff = rescue_chain && campaign_handoff;
	const char *chateau = getenv("A31_HOST_M06_CHATEAU");
	const bool m06_collapse = chateau && !strcmp(chateau, "collapse");
	const bool lab_save = chateau && !strcmp(chateau, "lab");
	const bool m06_escort = chateau && !strcmp(chateau, "escort");
	const bool m06_appearance = chateau && !strcmp(chateau, "appearance");
	const bool m06_reload = lab_save || m06_appearance || (chateau && !strcmp(chateau, "boss"));
	static unsigned m06_save_frame;
	if (cycle == 1) m06_save_frame = lab_save ? 4500U : 8800U;
	if (chateau && (stricmp(requested_level_mix, "M06.mix") || campaign_auto ||
		((m06_reload || m06_collapse) ? !campaign_resume : (!m06_escort && strcmp(chateau, "1")) || !campaign_handoff))) return 2;
	if (m06_collapse && (fresh_process || getenv("A31_HOST_ASSET_CORPUS") || getenv("A31_HOST_EXPLOSION_REPEAT"))) return 2;
	const char *evac = getenv("A31_HOST_M07_EVAC");
	const char *resistance = getenv("A31_HOST_M07_RESCUE");
	if (resistance && (evac || campaign_auto || !campaign_resume || stricmp(requested_level_mix, "M07.mix") ||
		(strcmp(resistance, "immediate") && strcmp(resistance, "delayed") && strcmp(resistance, "control")))) return 2;
	const bool rope = evac && !strcmp(evac, "rope");
	if (evac && (stricmp(requested_level_mix, "M07.mix") || campaign_auto ||
		(rope ? !campaign_resume : strcmp(evac, "1") || (!campaign_resume && !campaign_handoff)))) return 2;
	const char *raveshaw = getenv("A31_HOST_M08_RAVESHAW");
	const bool m08_midtro_save = raveshaw && !strcmp(raveshaw, "midtro");
	const bool m08_boss_save = raveshaw && !strcmp(raveshaw, "boss");
	const bool m08_reload = m08_midtro_save || m08_boss_save;
	if (raveshaw && (stricmp(requested_level_mix, "M08.mix") || campaign_auto ||
		(m08_reload ? !campaign_resume : strcmp(raveshaw, "1") || !campaign_handoff))) return 2;
	const char *mobius = getenv("A31_HOST_M09_MOBIUS");
	const bool m09_reload = mobius && !strcmp(mobius, "escort");
	if (mobius && (stricmp(requested_level_mix, "M09.mix") || campaign_auto ||
		(m09_reload ? !campaign_resume : strcmp(mobius, "1") || !campaign_handoff))) return 2;
	const char *m10_base = getenv("A31_HOST_M10_BASE");
	const bool m10_reload = m10_base && !strcmp(m10_base, "checkpoint");
	if (m10_base && (stricmp(requested_level_mix, "M10.mix") || campaign_auto ||
		(m10_reload ? !campaign_resume : strcmp(m10_base, "1") || !campaign_handoff))) return 2;
	const char *m11_route = getenv("A31_HOST_M11_ROUTE");
	const bool m11_reload = m11_route && !strcmp(m11_route, "checkpoint");
	if (m11_route && (stricmp(requested_level_mix, "M11.mix") ||
		(m11_reload ? !campaign_resume : strcmp(m11_route, "1") || !campaign_finale))) return 2;
	const char *rooftop = getenv("A31_HOST_M02_ROOFTOP");
	static M02SecureProbe secure;
	if (cycle == 1) secure = M02SecureProbe{};
	const char *area = getenv("A31_HOST_M02_SECURE");
	if (area && (rooftop || !campaign_resume || campaign_auto || stricmp(requested_level_mix, "M02.mix"))) return 2;
	const bool rooftop_scene = rooftop && (!strcmp(rooftop, "lock") || !strcmp(rooftop, "sniper"));
	const bool rooftop_reload = rooftop && (rooftop_scene || !strcmp(rooftop, "checkpoint"));
	const bool rooftop_cold = rooftop && (!strcmp(rooftop, "cold") || !strcmp(rooftop, "legacy"));
	const bool rooftop_archive = rooftop_cold || (rooftop && !strcmp(rooftop, "archive"));
	if (rooftop && (stricmp(requested_level_mix, "M02.mix") ||
		(rooftop_reload ? !campaign_resume || campaign_auto :
			(!rooftop_archive && strcmp(rooftop, "1")) || !campaign_handoff))) return 2;
	const char *pen = getenv("A31_HOST_M01_PEN");
	const bool pen_handoff = pen && !strcmp(pen, "handoff");
	if (pen && (stricmp(requested_level_mix, "M01.mix") || campaign_auto ||
		(pen_handoff ? !campaign_handoff : !campaign_resume ||
			(strcmp(pen, "terminal") && strcmp(pen, "sam") && strcmp(pen, "gate") &&
			 strcmp(pen, "finale") && strcmp(pen, "soldier") && strcmp(pen, "civilian"))))) return 2;
	const bool live_handoff = campaign_pilot || pen_handoff || rooftop || rescue_handoff || town ||
		((chateau || evac || (raveshaw && !m08_reload) || mobius || m10_base) && campaign_handoff);
	const bool return_fire = rescue_chain && getenv("A31_HOST_M04_RETURN_FIRE");
	if (rescue && (sabotage || (!campaign_resume && !rescue_handoff) || campaign_auto || stricmp(requested_level_mix, "M04.mix"))) return 2;
	if (sabotage && (!campaign_resume || campaign_auto || stricmp(level_mix, "M04.mix") ||
		(strcmp(sabotage, "torpedo") && strcmp(sabotage, "early") &&
		 strcmp(sabotage, "engine") && strcmp(sabotage, "missile")))) return 2;
	const bool move_m03 = getenv("A31_HOST_M03_STRAFE") != NULL;
	const bool gunboat_m03 = getenv("A31_HOST_M03_GUNBOAT") != NULL;
	const bool routes_m03 = getenv("A31_HOST_M03_ROUTES") != NULL;
	const bool arrivals_m03 = getenv("A31_HOST_M03_ARRIVALS") != NULL;
	const char *cannon_mode = getenv("A31_HOST_M03_CANNON");
	const char *radio_sam = getenv("A31_HOST_M03_RADIO");
	if (radio_sam && ((!campaign_resume || campaign_auto || stricmp(level_mix, "M03.mix")) ||
		cannon_mode || routes_m03 || trace_m03 || gunboat_m03 ||
		(strcmp(radio_sam, "300058") && strcmp(radio_sam, "300059")))) return 2;
	const bool direct_cannon = cannon_mode && !strcmp(cannon_mode, "direct");
	const bool save_strike = cannon_mode && !strcmp(cannon_mode, "orca-save");
	if (cannon_mode && ((!direct_cannon && !save_strike && strcmp(cannon_mode, "orca")) ||
		!campaign_resume || campaign_auto || stricmp(level_mix, "M03.mix") ||
		(routes_m03 && (!arrivals_m03 || save_strike)) || trace_m03 || gunboat_m03)) return 2;
	if (arrivals_m03 && (!routes_m03 || trace_m03)) return 2;
	if ((gunboat_m03 || routes_m03) && (!campaign_resume || campaign_auto || stricmp(level_mix, "M03.mix"))) return 2;
	if (move_m03 && !trace_m03) return 2;
	if (trace_m03 && (!campaign_resume || campaign_auto || stricmp(level_mix, "M03.mix"))) return 2;
	// The original intro chains three conversation actions into objectives
	// 1000 and 1001. A reload must resume the same point in that chain.
	const unsigned m03_states[] = {0, 1, 2, 4 | 8, 8 | 16};
	// main re-enters for the reload. Retain the last sampled phase across it.
	static unsigned m03_index = 0;
	bool m03_ordered = true;
	char skirmish_archive[96];
	const bool purchase_smoke = argc == 7 && strcmp(argv[6], "PURCHASE_SMOKE") == 0;
	const bool practice_soak = argc == 7 && strcmp(argv[6], "PRACTICE_SOAK") == 0;
	const bool rotate = argc == 7 && strcmp(argv[6], "PRACTICE_ROTATE") == 0 &&
		(!stricmp(level_mix, "Skirmish00.mix") || !stricmp(level_mix, "C&C_City.mix"));
	const bool practice_round = rotate || (argc == 7 && strcmp(argv[6], "PRACTICE_ROUND") == 0);
	const char *round_map = !rotate ? level_mix :
		!stricmp(level_mix, "Skirmish00.mix") ? "C&C_City.mix" : "Skirmish00.mix";
	const bool skirmish_smoke = argc == 7 &&
		(strcmp(argv[6], "SKIRMISH_SMOKE") == 0 || purchase_smoke || practice_soak || practice_round) &&
		A4_Frontend_Resolve_Skirmish_Archive(level_mix, skirmish_archive, sizeof(skirmish_archive));
	const int local_bots = MatchBotProbe::Requested();
	const bool bot_round_end = remote_server && getenv("A31_HOST_BOT_ROUND_END");
	if (bot_round_end && (!remote_smoke || !local_bots)) return 2;
	const bool bot_economy = local_bots && getenv("A31_HOST_BOT_ECONOMY");
	const bool bot_multiple = local_bots && MatchBotProbe::Multiple_Targets();
	if (bot_multiple && (!practice_soak || local_bots < 8)) return 2;
	if (bot_economy && ((!practice_soak && !remote_smoke) || local_bots < 8 ||
		getenv("A31_HOST_BOT_TEAMPLAY"))) return 2;
	if (local_bots < 0 || (local_bots && !practice_soak && !practice_round &&
		(!remote_smoke || tt_world || remote_admission || tt_client_request || remote_purchase ||
		 local_scene || remote_endpoint.Address != INADDR_LOOPBACK))) return 2;
	if (argc >= 7 && !campaign_pilot && !remote_smoke && !harvester_lifetime && !tt_soldier_smoke && !tt_vehicle_smoke && !m13_sam_damage_smoke && !m13_inventory && !m13_intro_smoke && !m13_save_replay && !m01_intro_smoke && !m01_save_replay && !skirmish_smoke && !campaign_resume && !campaign_restart && !campaign_handoff && !campaign_finale) return 2;
#ifndef __vita__
	// Restart runs Continue_Game's elapsed-time audio service inside a frame.
	// A frame-stepped timeGetTime cannot advance during that callback.
	HostFixedSimulationClock = campaign_pilot || practice_soak || practice_round || campaign_resume || campaign_handoff || campaign_finale || m13_inventory || m13_intro_smoke || m13_save_replay || m01_intro_smoke || m01_save_replay;
#if defined(RENEGADE_A35_ORIGINAL_WWAUDIO)
	const char *clock_start = getenv("A31_HOST_CLOCK_START_MS");
	if (HostFixedSimulationClock ? !Host_Start_Stepped_Time(HostAudioClockMilliseconds, clock_start) : clock_start != NULL) {
		fprintf(stderr, "A31_HOST_CLOCK_START_MS requires a replay mode and 1..1000000000 milliseconds\n");
		return 2;
	}
	if (HostFixedSimulationClock) printf("a31.host_clock_start_ms=%lu\n", (unsigned long)SystemTime.Get());
#endif
	const char *sim_options = getenv("A31_HOST_SIM_OPTIONS");
	if (sim_options != NULL) {
		char *end = NULL;
		const unsigned long value = strtoul(sim_options, &end, 10);
		if (sim_options[0] == '\0' || *end != '\0' || value > RENEGADE_SIM_OPTIONS_ALL) {
			fprintf(stderr, "A31_HOST_SIM_OPTIONS requires 0..%d\n", (int)RENEGADE_SIM_OPTIONS_ALL);
			return 2;
		}
		Renegade_Sim_Options_Apply((unsigned)value);
	}
	const char *replay_frame_ms = getenv("A31_HOST_REPLAY_FRAME_MS");
	if (replay_frame_ms != NULL) {
		char *end = NULL;
		const unsigned long value = strtoul(replay_frame_ms, &end, 10);
		if (!HostFixedSimulationClock || replay_frame_ms[0] == '\0' ||
			*end != '\0' || value < 1UL || value > 200UL) {
			fprintf(stderr, "A31_HOST_REPLAY_FRAME_MS requires a replay mode and 1..200 milliseconds\n");
			return 2;
		}
		HostReplayFrameMilliseconds = static_cast<unsigned>(value);
	}
	const char *ray_options = getenv("A31_HOST_RAY_OPTIONS");
	if (ray_options != NULL) {
		char *end = NULL;
		g_renegade_ray_options = strtoul(ray_options, &end, 10);
		if (ray_options[0] == '\0' || *end != '\0' || g_renegade_ray_options > RAY_OPTIONS_ALL) {
			fprintf(stderr, "A31_HOST_RAY_OPTIONS requires 0..%u\n", (unsigned)RAY_OPTIONS_ALL);
			return 2;
		}
	}
	if (drops && HostReplayFrameMilliseconds != 16 && HostReplayFrameMilliseconds != 40) return 2;
	if (HostFixedSimulationClock)
		printf("a31.host_replay_frame_ms=%u native_timing_changed=0\n", HostReplayFrameMilliseconds);
#else
	if (m13_intro_smoke || m01_intro_smoke) return 2;
#endif
	if (area && !secure.Configure(area, HostReplayFrameMilliseconds)) return 2;
	if (m06_appearance && HostReplayFrameMilliseconds != 16) return 2;
	char level_archive[96] = {};
	char level_ldd_name[96] = {};
	snprintf(level_archive, sizeof(level_archive), "Data\\%s", level_mix);
	snprintf(level_ldd_name, sizeof(level_ldd_name), "%s", level_mix);
	char *extension = strrchr(level_ldd_name, '.');
	if (extension == NULL) { fprintf(stderr, "invalid level archive name: %s\n", level_mix); return 2; }
	snprintf(extension, sizeof(level_ldd_name) - static_cast<size_t>(extension - level_ldd_name), ".ldd");
	Print_Number("hardware_equivalent_cycle", cycle);

	const RenegadePathRoots roots = { argv[1], argv[2], argv[3], argv[4] };
	const RenegadeResolvedPath ranks_path = Renegade_Resolve_Path(
		roots, "user/config/mission-ranks-v1.cfg", RENEGADE_PATH_WRITE);
	const char *ranks_key = Build_Registry_Location_String(
		const_cast<char *>(APP_SUB_KEY), NULL, const_cast<char *>("Ranks"));
	const bool ranks_loaded = RenegadeMissionRanks::Configure(
		ranks_path.success ? ranks_path.physical : NULL, ranks_key);
	const RenegadeMissionRanks::Status ranks_status = RenegadeMissionRanks::Get_Status();
	printf("a31.mission_ranks_loaded=%s,count=%u,error=%d\n",
		ranks_loaded ? "true" : "false", ranks_status.count, ranks_status.error);
	Renegade_Set_Find_Roots(roots);
	RenegadeRootedFileFactoryClass root_factory(roots);
	MixFileFactoryClass always2_factory(kAlways2Archive, &root_factory);
	MixFileFactoryClass always_dbs_factory(kAlwaysDbsArchive, &root_factory);
	MixFileFactoryClass always_factory(kAlwaysArchive, &root_factory);
	std::unique_ptr<MixFileFactoryClass> level_factory(new MixFileFactoryClass(level_archive, &root_factory));
	std::unique_ptr<MixFileFactoryClass> round_factory;
	if (rotate) {
		const std::string archive = std::string("Data\\") + round_map;
		round_factory.reset(new MixFileFactoryClass(archive.c_str(), &root_factory));
		if (!round_factory->Is_Valid()) return 1;
	}
	std::unique_ptr<MixFileFactoryClass> negotiated_factory;
	A35FileFactoryList factory_list;
	factory_list.Add_FileFactory(&root_factory, "");
	factory_list.Add_FileFactory(&always2_factory, "Always2.dat");
	factory_list.Add_FileFactory(&always_dbs_factory, "Always.dbs");
	factory_list.Add_FileFactory(&always_factory, "Always.dat");
	if (!tt_world) factory_list.Add_FileFactory(level_factory.get(), level_mix);
	A36RoundArchiveSwap swap = { &factory_list, &level_factory, &round_factory, round_map,
		nullptr, rotate, nullptr, nullptr, false };

	FileFactoryClass *previous_read_factory = _TheFileFactory;
	FileFactoryClass *previous_write_factory = _TheWritingFileFactory;
	_TheFileFactory = &factory_list;
	_TheWritingFileFactory = &root_factory;
	const unsigned recovered_saves = Renegade_Recover_Interrupted_Saves(roots,
		SaveGameManager::Is_Intact, Renegade_First_Free_Manual_Save_Slot);
	if (recovered_saves) printf("a31.interrupted_saves_restored=%u\n", recovered_saves);
	HostSharedFiles::Start(roots);

	bool passed = always2_factory.Is_Valid() && always_dbs_factory.Is_Valid() &&
		always_factory.Is_Valid() && (tt_world || level_factory->Is_Valid());
	bool math_initialized = false;
	bool path_manager_initialized = false;
	bool ww3d_initialized = false;
	bool wwphys_initialized = false;
	bool wwsaveload_initialized = false;
	bool input_initialized = false;
	bool combat_initialized = false;
	bool radar_initialized = false;
		bool stylemgr_initialized = false;
		const bool session_ui = campaign_pilot || skirmish_smoke || remote_smoke || campaign_restart || campaign_handoff || campaign_finale ||
			(campaign_resume && ::getenv("RENEGADE_HOST_MISSION_DIALOG_CONTROLS") != NULL);
		const bool was_exclusive = ConsoleBox.Is_Exclusive();
		MenuGameModeClass2 multiplayer_menu;
		bool translatedb_initialized = false;
		bool global_conversations_initialized = false;
		bool campaign_initialized = false;
	bool session_initialized = false;
	bool single_player_transport_initialized = false;
	bool level_loaded = false;
	bool campaign_handoff_end_game_consumed = false;
	A31ClientConnect remote_join;
	RenegadeMatchBots::Session bot_session;
	MatchBotProbe bot_probe;
	cConnection *accepted_connection = nullptr;
	WW3DAssetManager *asset_manager = NULL;
	{
		Stage("audio_construct");
#if defined(RENEGADE_A35_ORIGINAL_WWAUDIO)
		Renegade_Miles_Reset_Runtime_Stats();
		HostAudioFileFactory audio_factory(&factory_list);
		HostLevelAudio audio;
		audio.Initialize();
		audio.Set_File_Factory(&audio_factory, true);
		const bool audio_ready = audio.Get_Sound_Scene() != NULL &&
			audio.Get_2D_Driver() != NULL && audio.Get_3D_Driver() != 0;
		Print("host_original_audio_scene_and_drivers", audio_ready);
		passed = passed && audio_ready;
		std::vector<int16_t> audio_mix(HostReplayFrameMilliseconds * 48U * 2U);
#else
		WWAudioClass audio(true);
#endif
		// The original campaign loader persists its own cheat history.  Keep the
		// original manager alive for that serialized lifecycle.
		RenegadeCheatMgrClass cheat_manager;
		const bool run_rescue = rescue && (!rescue_handoff || cycle == 1);
		const bool cathedral = m05_mode && (!town || cycle == 1);
		const bool run_chateau = chateau && (m06_reload || cycle == 1);
		const bool save_chateau = m06_reload && cycle == 1;
		const bool run_evac = evac && (campaign_resume || cycle == 1);
		const bool save_evac = evac && campaign_resume && cycle == 1;
		const bool watch_rescue = run_rescue && rescue_chain;
		const bool run_raveshaw = raveshaw && (m08_reload || cycle == 1);
		const bool save_raveshaw = m08_reload && cycle == 1;
		const bool run_mobius = mobius && (m09_reload || cycle == 1);
		const bool save_mobius = m09_reload && cycle == 1;
		const bool run_m10_base = m10_base && (m10_reload || cycle == 1);
		const bool save_m10_base = m10_reload && cycle == 1;
		const bool run_m11_finale = m11_route && (m11_reload || cycle == 1);
		const bool save_m11_finale = m11_reload && cycle == 1;
		const bool run_rooftop = rooftop && (rooftop_reload || cycle == 1);
		const bool save_rooftop = rooftop_reload && cycle == 1;
		const bool run_pen = pen && (cycle == 1 || !pen_handoff);
		const bool watch_resume = campaign_resume && cycle == 2U && fresh_process &&
			getenv("A31_HOST_LOAD_FRAMES") && getenv("A31_HOST_RESUME_TERMINAL");
		bool reported_terminal = false;
		const bool observe_campaign = watch_resume || campaign_pilot || run_pen || run_rooftop || campaign_restart || watch_rescue || cathedral || run_chateau || run_evac || run_raveshaw || run_mobius || run_m10_base || run_m11_finale;
		do {
			if (!passed) break;
			Stage("wwmath_init");
			WWMath::Init();
			math_initialized = true;
			/* Match original Commando lifecycle: the global solver pool begins
			 * after WWMath and must be released after the asset manager rather
			 * than surviving a load/play/exit harness cycle. */
			PathMgrClass::Initialize();
			path_manager_initialized = true;
			{
				const Vector3 point(12.0f, -4.0f, 2.0f);
				PathClass zero_path;
				zero_path.Initialize(point, point);
				Vector3 next;
				const bool zero_path_valid = zero_path.Evaluate_Next_Point(point, next) &&
					zero_path.Get_State() == PathClass::STATE_PATH_COMPLETE &&
					next.Is_Valid() && next.X == point.X && next.Y == point.Y && next.Z == point.Z;
				Print("zero_length_original_path_completes", zero_path_valid);
				if (!zero_path_valid) { passed = false; break; }
			}
			asset_manager = new A35RecordingAssetManager;
			asset_manager->Set_WW3D_Load_On_Demand(true);
			// Mirror the Vita startup before any level or aggregate is loaded.
			asset_manager->Register_Prototype_Loader(&_ParticleEmitterLoader);
			asset_manager->Register_Prototype_Loader(&_SphereLoader);
			asset_manager->Register_Prototype_Loader(&_RingLoader);
			asset_manager->Register_Prototype_Loader(&_SoundRenderObjLoader);
			asset_manager->Set_Activate_Fog_On_Load(true);
			ParticleEmitterClass::Set_Default_Remove_On_Complete(false);
			static const float particle_lod_max_screen_sizes[17] = {
				0.0025f, 0.0050f, 0.0075f, 0.0100f, 0.0300f,
				0.0500f, 0.0700f, 0.0900f, 0.1000f, 0.3000f,
				0.5000f, 1.0000f, 1.2500f, 1.5000f, 1.7500f,
				2.0000f, WWMATH_FLOAT_MAX
			};
			for (unsigned lod = 0; lod < 17U; ++lod) {
				ParticleBufferClass::Set_LOD_Max_Screen_Size(
					static_cast<int>(lod), particle_lod_max_screen_sizes[lod]);
			}
			Stage("ww3d_init");
			// Match interactive Vita initialization. Lite mode omits DAZZLE.INI
			// and turns authored vehicle lights into missing HLOD children.
			ww3d_initialized = WW3D::Init(NULL, NULL, false) == WW3D_ERROR_OK;
			WW3D::Enable_Static_Sort_Lists(true); // as Game_Init and the console runtime do
			// The console's light map mode; the variable takes the digit of its file.
			const char *light_maps = getenv("A31_HOST_LIGHT_MAPS");
			const std::string light_map_flag = std::string("RVLM1 ") + (light_maps != nullptr ? light_maps : "") + "\n";
			WW3D::Set_Prelit_Mode(static_cast<WW3D::PrelitModeEnum>(
				Renegade_Light_Map_Mode_Parse(light_map_flag.data(), light_map_flag.size())));
			if (!ww3d_initialized) { passed = false; break; }
#if defined(RENEGADE_ORIGINAL_SORTING) && defined(RENEGADE_HOST_ABI_TEST)
			const bool sorting_ready = Check_Original_Sorting_Renderer();
			Print("original_sorting_queue_draw_cleanup", sorting_ready);
			if (!sorting_ready) { passed = false; break; }
#endif
			Stage("wwphys_init");
			WWPhys::Init();
			wwphys_initialized = true;
				WWSaveLoad::Init();
				wwsaveload_initialized = true;
				Stage("strings_database_load");
				unsigned translatedb_objects = 0U;
				unsigned translatedb_version = 0U;
				const bool translatedb_loaded = Load_Original_Strings_Database(
					factory_list, &translatedb_objects, &translatedb_version);
				Print("strings_database_loaded", translatedb_loaded);
				Print_Number("strings_database_objects", translatedb_objects);
				Print_Number("strings_database_version", translatedb_version);
				if (!translatedb_loaded) { passed = false; break; }
				translatedb_initialized = true;
				Stage("global_conversation_database_load");
				uint32_t global_conversation_count = 0U;
				global_conversations_initialized = A31_Interactive_Load_Global_Conversations(
					factory_list, &global_conversation_count);
				Print("global_conversation_database_loaded", global_conversations_initialized);
				Print_Number("global_conversation_database_records", global_conversation_count);
				if (!global_conversations_initialized) { passed = false; break; }
				unsigned main_menu_translation_count = 0U;
				const bool main_menu_translations =
					Validate_Main_Menu_Translation_Table(&main_menu_translation_count);
				Print("frontend_mainmenu_translations_resolved",
					main_menu_translations);
				Print_Number("frontend_mainmenu_translation_labels",
					main_menu_translation_count);
				if (!main_menu_translations) { passed = false; break; }

				Stage("input_init");
			Input::Init(true);
			A31_Interactive_Configure_Vita_Controls();
			const bool vita_control_bindings =
				Input::Get_Primary_Key_For_Function(INPUT_FUNCTION_MOVE_FORWARD) == Input::SLIDER_JOYSTICK_UP &&
				Input::Get_Primary_Key_For_Function(INPUT_FUNCTION_MOVE_BACKWARD) == Input::SLIDER_JOYSTICK_DOWN &&
				Input::Get_Primary_Key_For_Function(INPUT_FUNCTION_MOVE_LEFT) == Input::SLIDER_JOYSTICK_LEFT &&
				Input::Get_Primary_Key_For_Function(INPUT_FUNCTION_MOVE_RIGHT) == Input::SLIDER_JOYSTICK_RIGHT &&
					Input::Get_Secondary_Key_For_Function(INPUT_FUNCTION_MOVE_FORWARD) == 0 &&
					Input::Get_Secondary_Key_For_Function(INPUT_FUNCTION_MOVE_BACKWARD) == 0 &&
					Input::Get_Secondary_Key_For_Function(INPUT_FUNCTION_MOVE_LEFT) == 0 &&
					Input::Get_Secondary_Key_For_Function(INPUT_FUNCTION_MOVE_RIGHT) == 0 &&
					Input::Get_Primary_Key_For_Function(INPUT_FUNCTION_WEAPON_LEFT) == Input::SLIDER_MOUSE_LEFT &&
					Input::Get_Primary_Key_For_Function(INPUT_FUNCTION_WEAPON_RIGHT) == Input::SLIDER_MOUSE_RIGHT &&
					Input::Get_Primary_Key_For_Function(INPUT_FUNCTION_WEAPON_UP) == Input::SLIDER_MOUSE_UP &&
					Input::Get_Primary_Key_For_Function(INPUT_FUNCTION_WEAPON_DOWN) == Input::SLIDER_MOUSE_DOWN &&
					Input::Get_Secondary_Key_For_Function(INPUT_FUNCTION_WEAPON_LEFT) == 0 &&
					Input::Get_Secondary_Key_For_Function(INPUT_FUNCTION_WEAPON_RIGHT) == 0 &&
					Input::Get_Secondary_Key_For_Function(INPUT_FUNCTION_WEAPON_UP) == 0 &&
					Input::Get_Secondary_Key_For_Function(INPUT_FUNCTION_WEAPON_DOWN) == 0 &&
					Input::Get_Primary_Key_For_Function(INPUT_FUNCTION_TURN_LEFT) == 0 &&
					Input::Get_Secondary_Key_For_Function(INPUT_FUNCTION_TURN_LEFT) == 0 &&
					Input::Get_Primary_Key_For_Function(INPUT_FUNCTION_TURN_RIGHT) == 0 &&
					Input::Get_Secondary_Key_For_Function(INPUT_FUNCTION_TURN_RIGHT) == 0 &&
					Input::Get_Primary_Key_For_Function(INPUT_FUNCTION_VEHICLE_TURN_LEFT) == 0 &&
					Input::Get_Secondary_Key_For_Function(INPUT_FUNCTION_VEHICLE_TURN_LEFT) == 0 &&
					Input::Get_Primary_Key_For_Function(INPUT_FUNCTION_VEHICLE_TURN_RIGHT) == 0 &&
					Input::Get_Secondary_Key_For_Function(INPUT_FUNCTION_VEHICLE_TURN_RIGHT) == 0 &&
					Input::Get_Primary_Key_For_Function(INPUT_FUNCTION_ACTION) == DIK_E &&
					Input::Get_Primary_Key_For_Function(INPUT_FUNCTION_CYCLE_POG) == DIK_BACK &&
					Input::Get_Secondary_Key_For_Function(INPUT_FUNCTION_CYCLE_POG) == 0 &&
					Input::Get_Secondary_Key_For_Function(INPUT_FUNCTION_ACTION) == 0 &&
					Input::Get_Primary_Key_For_Function(INPUT_FUNCTION_RELOAD_WEAPON) == DIK_R &&
					Input::Get_Secondary_Key_For_Function(INPUT_FUNCTION_RELOAD_WEAPON) == 0 &&
					Input::Get_Primary_Key_For_Function(INPUT_FUNCTION_FIRST_PERSON_TOGGLE) == DIK_F &&
					Input::Get_Secondary_Key_For_Function(INPUT_FUNCTION_FIRST_PERSON_TOGGLE) == 0 &&
					Input::Get_Primary_Key_For_Function(INPUT_FUNCTION_PREV_WEAPON) == DIK_LEFT &&
					Input::Get_Secondary_Key_For_Function(INPUT_FUNCTION_PREV_WEAPON) == 0 &&
					Input::Get_Primary_Key_For_Function(INPUT_FUNCTION_NEXT_WEAPON) == DIK_RIGHT &&
					Input::Get_Secondary_Key_For_Function(INPUT_FUNCTION_NEXT_WEAPON) == 0 &&
					Input::Get_Primary_Key_For_Function(INPUT_FUNCTION_ZOOM_IN) == DIK_UP &&
					Input::Get_Secondary_Key_For_Function(INPUT_FUNCTION_ZOOM_IN) == 0 &&
					Input::Get_Primary_Key_For_Function(INPUT_FUNCTION_ZOOM_OUT) == DIK_DOWN &&
					Input::Get_Secondary_Key_For_Function(INPUT_FUNCTION_ZOOM_OUT) == 0 &&
					Input::Get_Primary_Key_For_Function(
						INPUT_FUNCTION_EVA_MISSION_OBJECTIVES_TOGGLE) == 0 &&
						Input::Get_Secondary_Key_For_Function(
							INPUT_FUNCTION_EVA_MISSION_OBJECTIVES_TOGGLE) == 0 &&
						// Triangle/DIK_E is Action only. The original setter derives the
						// edge-triggered UseWeapon function (sniper scope on/off, remote C4
						// detonation) from FireWeaponSecondary, which is the L trigger.
						Input::Get_Primary_Key_For_Function(INPUT_FUNCTION_FIRE_WEAPON_PRIMARY) ==
							DirectInput::BUTTON_JOYSTICK_B &&
						Input::Get_Primary_Key_For_Function(INPUT_FUNCTION_FIRE_WEAPON_SECONDARY) ==
							DirectInput::BUTTON_JOYSTICK_A &&
						Input::Get_Primary_Key_For_Function(INPUT_FUNCTION_USE_WEAPON) ==
							DirectInput::BUTTON_JOYSTICK_A &&
						Input::Get_Secondary_Key_For_Function(INPUT_FUNCTION_USE_WEAPON) == 0 &&
						// Original setters mirror Jump/Crouch onto MoveUp/MoveDown.
						Input::Get_Primary_Key_For_Function(INPUT_FUNCTION_JUMP) == DIK_SPACE &&
						Input::Get_Primary_Key_For_Function(INPUT_FUNCTION_MOVE_UP) == DIK_SPACE &&
						Input::Get_Primary_Key_For_Function(INPUT_FUNCTION_CROUCH) == DIK_LCONTROL &&
						Input::Get_Primary_Key_For_Function(INPUT_FUNCTION_MOVE_DOWN) == DIK_LCONTROL;
			Print("vita_controls_use_original_action_sliders", vita_control_bindings);
			if (!vita_control_bindings) { passed = false; break; }
			input_initialized = true;
			Stage("campaign_catalog_init");
			CampaignManager::Init();
			EncyclopediaMgrClass::Initialize();
			campaign_initialized = CampaignFlowDescriptions.Count() > 0;
			Print_Number("campaign_flow_entries",
				static_cast<unsigned>(CampaignFlowDescriptions.Count()));
			Print("campaign_catalog_loaded", campaign_initialized);
			if (!campaign_initialized) { passed = false; break; }
			if (getenv("RENEGADE_TRACE_CAMPAIGN_FLOW") != nullptr) {
				for (int index = 0; index < CampaignFlowDescriptions.Count(); ++index) {
					printf("campaign_flow[%d]=%s\n", index,
						CampaignFlowDescriptions[index].Peek_Buffer());
				}
			}
			Stage("frontend_mainmenu_lifecycle");
			Register_A4_Host_Harness_Combat_Mode();
			// Start_Campaign intentionally clears carried inventory. The second
			// half of the handoff proof has already crossed that boundary through
			// the original M01 End_Game, so do not run the unrelated new-campaign
			// frontend probe over the inventory under test.
			const bool campaign_first_latch = handoff_arrival ?
				true : Validate_Frontend_Campaign_First_Latch();
			Print("frontend_campaign_first_latched", campaign_first_latch);
			if (handoff_arrival)
				Print("campaign_handoff_new_campaign_reset_skipped", true);
			if (!campaign_first_latch) { passed = false; break; }
				unsigned main_menu_control_count = 0;
				unsigned main_menu_render_frames = 0;
				unsigned main_menu_valid_labels = 0U;
				unsigned main_menu_renderable_labels = 0U;
				bool original_menu_mode_lifecycle = false;
				const bool authentic_main_menu_lifecycle =
					Validate_Authentic_Main_Menu_Lifecycle(&main_menu_control_count,
						&main_menu_render_frames, &original_menu_mode_lifecycle,
						&main_menu_valid_labels, &main_menu_renderable_labels);
					Print("frontend_dialog_manager_initialized", authentic_main_menu_lifecycle);
					Print("frontend_original_menu_mode_lifecycle", original_menu_mode_lifecycle);
					Print_Number("frontend_mainmenu_original_controls", main_menu_control_count);
					Print_Number("frontend_mainmenu_original_render_frames", main_menu_render_frames);
					Print_Number("frontend_mainmenu_valid_labels", main_menu_valid_labels);
					Print_Number("frontend_mainmenu_renderable_labels",
						main_menu_renderable_labels);
					if (!authentic_main_menu_lifecycle) { passed = false; break; }
				Stage("frontend_controller_navigation");
				unsigned frontend_navigation_controls = 0;
				const bool frontend_controller_navigation =
					Validate_Frontend_Controller_Navigation(&frontend_navigation_controls);
				Print("frontend_controller_navigation_mapping", frontend_controller_navigation);
				Print_Number("frontend_controller_navigation_controls",
					frontend_navigation_controls);
				if (!frontend_controller_navigation) { passed = false; break; }
				if (getenv("A31_HOST_MENU_POINTER") != NULL) {
					Stage("menu_pointer");
					const bool menu_pointer = Validate_Menu_Pointer();
					Print("menu_pointer_original_dialogs", menu_pointer);
					if (!menu_pointer) { passed = false; break; }
				}
				Stage("frontend_movie_provider_route");
				unsigned frontend_movie_play_requests = 0;
				unsigned frontend_movie_skip_requests = 0;
				char frontend_last_movie[160] = {};
				const bool frontend_movie_route = Validate_Frontend_Movie_Provider_Route(
					&frontend_movie_play_requests, &frontend_movie_skip_requests,
					frontend_last_movie, sizeof(frontend_last_movie));
				Print("frontend_movie_provider_fail_closed", frontend_movie_route);
				Print_Number("frontend_movie_play_requests",
					frontend_movie_play_requests);
				Print_Number("frontend_movie_skip_requests",
					frontend_movie_skip_requests);
				Print_Text("frontend_movie_last_request", frontend_last_movie);
				if (!frontend_movie_route) { passed = false; break; }
				Stage("frontend_tutorial_start_latch");
				char frontend_tutorial_map[96] = {};
				const bool frontend_tutorial_latch = handoff_arrival ?
					true : Validate_Frontend_Tutorial_Start_Latch(frontend_tutorial_map,
						sizeof(frontend_tutorial_map));
				Print("frontend_tutorial_start_latched", frontend_tutorial_latch);
				if (handoff_arrival)
					Print("campaign_handoff_new_tutorial_reset_skipped", true);
				Print_Text("frontend_tutorial_latched_map", frontend_tutorial_map);
				if (!frontend_tutorial_latch) { passed = false; break; }
				Stage("gamedata_create");
			// The original local session owns both WWNet endpoints.  Rendering/UI
			// one-time setup remains under the existing Vita presentation path.
			if (!remote_client) cServerFps::Create_Instance();
			Stage(skirmish_smoke ? "gameinit_skirmish" : "gameinit_sp");
			/* Preserve the original single-player session owner rather than
			 * reproducing its cSinglePlayerData/nickname/game-data setup in the
			 * direct M00 development harness.  The level-loader remains below this
			 * boundary until the full desktop mode graph is portable. */
			if (remote_smoke) {
				if (!GameInitMgrClass::Initialize_Direct_IP(remote_server)) { passed = false; break; }
			} else if (skirmish_smoke) GameInitMgrClass::Initialize_Skirmish();
			else GameInitMgrClass::Initialize_SP();
			single_player_transport_initialized = cSinglePlayerData::Is_Single_Player();
			Print(skirmish_smoke ? "original_gameinit_skirmish_initialized" : "original_gameinit_sp_initialized",
				single_player_transport_initialized && PTheGameData != NULL &&
				cGameType::Get_Game_Type() == (skirmish_smoke ? GAMETYPE_SKIRMISH : GAMETYPE_MISSION));
			if ((!remote_smoke && !single_player_transport_initialized) ||
				(remote_smoke && single_player_transport_initialized) || PTheGameData == NULL) {
				passed = false;
				break;
			}
			if (PTheGameData == NULL) { passed = false; break; }
			GameModeClass *combat_mode = GameModeManager::Find("Combat");
			if (combat_mode == NULL) { passed = false; break; }
			// The tutorial was already chosen in the original menu above.
			if (((campaign_pilot && campaign_map) || campaign_resume || campaign_handoff || campaign_finale) && cycle == 1U) {
				const char *easy = campaign_pilot ? getenv("A31_HOST_PILOT_EASY") : NULL;
				const bool selected = Begin_Campaign_Level_Probe(level_mix, campaign_auto,
					easy != NULL && !strcmp(easy, "1"));
				Print(campaign_handoff ? "campaign_handoff_level_selected" :
					campaign_finale ? "campaign_finale_level_selected" :
					"campaign_resume_level_selected", selected);
				if (!selected) { passed = false; break; }
			}
			if (handoff_arrival) {
				const bool restored = Load_Campaign_Handoff_State(handoff_state,
					handoff_state_size, level_mix);
				Print("campaign_handoff_state_restored", restored);
				if (!restored) { passed = false; break; }
			}
			combat_mode->Activate();
			if (skirmish_smoke || remote_smoke) combat_mode->Suspend();
			// Match the Vita start path. A saved start keeps the slot name
			// in cGameData while the loaded world owns the mission identity.
			const char *checkpoint = pilot_save ? pilot_save : run_rooftop && rooftop_archive ? "save\\m02route.sav" :
				m13_save_replay ? "save\\savegame05.sav" :
				m01_save_replay ? "save\\savegame04.sav" : nullptr;
			const char *load_source = campaign_resume && cycle == 2U ? resume_path :
				checkpoint ? checkpoint : level_mix;
			StringClass map_name(load_source, true);
			The_Game()->Set_Map_Name(map_name);
			if (skirmish_smoke) The_Game()->Set_Map_Cycle(0, map_name);
			// Exercise stock Practice separately from the zero-credit start.
			// Both runs leave the map, buyers and damage entirely to the game.
			const bool stock_economy = bot_economy && practice_soak &&
				strcmp(getenv("A31_HOST_BOT_ECONOMY"), "practice") == 0;
			if (bot_economy && !remote_client && !stock_economy) {
				if (auto *practice = The_Game()->As_Skirmish()) practice->Set_Starting_Credits(0);
				else if (!The_Game()->As_Cnc() || The_Game()->As_Cnc()->Get_Starting_Credits()) {
					passed = false;
					break;
				}
			}
			if (rotate) The_Game()->Set_Map_Cycle(1, StringClass(round_map));
			if (remote_smoke) {
				The_Game()->Set_Ip_Address(htonl(remote_endpoint.Address));
				The_Game()->Set_Port(remote_port);
				// Original one-slot C&C games permit play without an opposing human.
				The_Game()->Set_Max_Players(bot_round_end ? 4 : 1);
				The_Game()->Set_Map_Cycle(0, map_name);
				// The optional economy fixture matches Practice. Normal
				// loopback runs retain the LAN default of zero credits.
				if (remote_server && local_bots && getenv("A31_HOST_BOT_TEAMPLAY")) {
					auto *cnc = The_Game()->As_Cnc();
					if (!cnc) { passed = false; break; }
					cnc->Set_Starting_Credits(400);
				}
				if (bot_round_end) {
					// The LAN host dialog saves the human limit before starting WWNet.
					The_Game()->Set_Time_Limit_Minutes(4);
					The_Game()->Save_To_Server_Config();
				}
			}
			_Force_Link_Soldier();
			// Own the local authoritative session through the original cNetwork
			// lifecycle.  This follows GameInitMgrClass::Start_Client_Server:
			// server first, then client, then service the original single-player
			// in-memory packet queues until the client has its negotiated ID.
			// Never manufacture connection pointers or player IDs for gameplay.
			Stage("network_onetime_init");
			cNetwork::Onetime_Init();
			Stage("network_server_init");
			if (!remote_client) cNetwork::Init_Server();
			if (!remote_client && !bot_session.Start(local_bots)) { passed = false; break; }
			Stage("network_client_init");
			if (tt_admission || tt_world || tt_client_request) Renegade_Arm_TT_Greeting_Probe();
			if (!remote_server) cNetwork::Init_Client(0, tt_admission || tt_world || tt_client_request);
			if (remote_client && !remote_join.Begin()) { passed = false; break; }
			if (remote_client) remote_join.Configure_Resources((std::string(argv[3]) + "/ttfs").c_str());
			PacketManager.Set_Is_Server(!remote_client);
			if (!remote_server && !Client_Connection_Present("after_init")) { passed = false; break; }
			session_initialized = true;
			if (remote_admission) {
				Print_Text("direct_admission_endpoint", argv[7]);
				passed = DirectClientProbe::Admission(remote_join, resource_fixture);
				break;
			}
			Stage("combat_scene_init");
			CombatManager::Scene_Init();
			if (!remote_server && !Client_Connection_Present("after_scene_init")) { passed = false; break; }
			/* Exercise the original Font3D asset route before Combat owns the HUD:
			 * FileFactory -> Targa -> CPU SurfaceClass -> TextureClass -> Vita edge. */
			Stage("font3d_render_capability");
			Font3DInstanceClass *large_font = asset_manager->Get_Font3DInstance("FONT12x16.TGA");
			Font3DInstanceClass *small_font = asset_manager->Get_Font3DInstance("FONT6x8.TGA");
			Print("font3d_large_available", large_font != NULL);
			Print("font3d_small_available", small_font != NULL);
			if (large_font == NULL || small_font == NULL) { passed = false; break; }
			const bool large_digits = Probe_Original_HUD_Digit_Atlas(large_font, "FONT12x16.TGA");
			const bool small_digits = Probe_Original_HUD_Digit_Atlas(small_font, "FONT6x8.TGA");
			Print("font3d_large_digits_match_source", large_digits);
			Print("font3d_small_digits_match_source", small_digits);
			REF_PTR_RELEASE(large_font);
			REF_PTR_RELEASE(small_font);
			if (!large_digits || !small_digits) { passed = false; break; }
			/* These are the original main-menu backdrop/logo/gizmo render-object
			 * names owned by MenuGameModeClass2/MainMenuDialogClass.  Probe the
			 * actual retail factory path without substituting a menu presenter. */
			Stage("frontend_asset_probe");
			const bool menu_backdrop_available =
				Validate_Frontend_Render_Object(asset_manager, "IF_BACK01");
			const bool menu_logo_available =
				Validate_Frontend_Render_Object(asset_manager, "IF_RENLOGO");
			const bool menu_gizmo_available =
				Validate_Frontend_Render_Object(asset_manager, "IF_EVAGIZMO");
			Print("frontend_menu_backdrop_available", menu_backdrop_available);
			Print("frontend_menu_logo_available", menu_logo_available);
			Print("frontend_menu_gizmo_available", menu_gizmo_available);
			unsigned regatta_font_bytes = 0;
			unsigned arial_font_bytes = 0;
			const bool regatta_font_available = Validate_Frontend_Font_File(
				factory_list, "54251___.TTF", &regatta_font_bytes);
			const bool arial_font_available = Validate_Frontend_Font_File(
				factory_list, "ARI_____.TTF", &arial_font_bytes);
			Print("frontend_regatta_font_available", regatta_font_available);
			Print("frontend_arial_font_available", arial_font_available);
			Print_Number("frontend_regatta_font_bytes", regatta_font_bytes);
			Print_Number("frontend_arial_font_bytes", arial_font_bytes);
			unsigned regatta_glyph_width = 0;
			unsigned regatta_glyph_height = 0;
			unsigned regatta_glyph_coverage = 0;
			unsigned arial_glyph_width = 0;
			unsigned arial_glyph_height = 0;
			unsigned arial_glyph_coverage = 0;
			const bool regatta_glyph_rasterized = Validate_Frontend_Font_Glyph(
				asset_manager, "Regatta Condensed LET", static_cast<WCHAR>('R'),
				&regatta_glyph_width, &regatta_glyph_height, &regatta_glyph_coverage);
			const bool arial_glyph_rasterized = Validate_Frontend_Font_Glyph(
				asset_manager, "Arial MT", static_cast<WCHAR>('A'),
				&arial_glyph_width, &arial_glyph_height, &arial_glyph_coverage);
			Print("frontend_regatta_glyph_rasterized", regatta_glyph_rasterized);
			Print("frontend_arial_glyph_rasterized", arial_glyph_rasterized);
			Print_Number("frontend_regatta_glyph_width", regatta_glyph_width);
			Print_Number("frontend_regatta_glyph_height", regatta_glyph_height);
			Print_Number("frontend_regatta_glyph_covered_pixels", regatta_glyph_coverage);
			Print_Number("frontend_arial_glyph_width", arial_glyph_width);
			Print_Number("frontend_arial_glyph_height", arial_glyph_height);
			Print_Number("frontend_arial_glyph_covered_pixels", arial_glyph_coverage);
			if (!menu_backdrop_available || !menu_logo_available ||
				!menu_gizmo_available || !regatta_font_available || !arial_font_available ||
				!regatta_glyph_rasterized || !arial_glyph_rasterized) { passed = false; break; }
			Stage("frontend_stylemgr_init");
			if (session_ui) {
				ConsoleBox.Set_Exclusive(false);
				RenegadeDialogMgrClass::Initialize();
				GameModeManager::Add(&multiplayer_menu);
			} else {
				StyleMgrClass::Initialize_From_INI("stylemgr.ini");
			}
			stylemgr_initialized = true;
			FontCharsClass *menu_font = StyleMgrClass::Get_Font(StyleMgrClass::FONT_MENU);
			FontCharsClass *ingame_font = StyleMgrClass::Get_Font(StyleMgrClass::FONT_INGAME_TXT);
			const bool stylemgr_font_contract = menu_font != NULL && ingame_font != NULL;
			Print("frontend_stylemgr_initialized", stylemgr_font_contract);
			REF_PTR_RELEASE(menu_font);
			REF_PTR_RELEASE(ingame_font);
			if (!stylemgr_font_contract) { passed = false; break; }
			Stage("combat_init_shared_hud_policy");
			CombatManager::Init(A31_Interactive_Render_HUD_Available());
			combat_initialized = true;
			if (!remote_server && !Client_Connection_Present("after_combat_init")) { passed = false; break; }
			Stage("network_handshake");
			for (unsigned update_count = 0; !remote_server && update_count < (remote_client ? 30000U : 120U); ++update_count) {
				if (!Client_Connection_Present("before_update")) { passed = false; break; }
				if (remote_client && remote_join.Poll() == A31ClientConnect::WaitingResources)
					remote_join.Prepare_Resources();
				if (remote_client && remote_join.Poll() != A31ClientConnect::WaitingOptions &&
					remote_join.Poll() != A31ClientConnect::WaitingResources) break;
				if (cNetwork::PClientConnection->Is_Established() &&
					(!remote_client || remote_join.Poll() == A31ClientConnect::Ready)) break;
				cNetwork::Update();
				if (remote_client) { PacketManager.Flush(true); usleep(1000); }
				if (!Client_Connection_Present("after_update")) { passed = false; break; }
			}
			const bool transport_established = remote_server || (cNetwork::PClientConnection != NULL &&
				cNetwork::PClientConnection->Is_Established());
			Print("original_singleplayer_transport_established", transport_established);
			if (!transport_established) {
				passed = false;
				break;
			}
			if (remote_client) {
				if (tt_world) {
					char archive[96];
					if (remote_join.Poll() != A31ClientConnect::Ready ||
						!A4_Frontend_Resolve_Skirmish_Archive(The_Game()->Get_Map_Name(), archive, sizeof(archive))) {
						passed = false; break;
					}
					negotiated_map = archive;
					level_mix = negotiated_map.c_str();
					std::string retail_archive = std::string("Data\\") + negotiated_map;
					negotiated_factory.reset(new MixFileFactoryClass(retail_archive.c_str(), &root_factory));
					if (negotiated_factory->Is_Valid())
						factory_list.Add_FileFactory(negotiated_factory.get(), level_mix);
					else if (!A31ClientConnect::Is_Prepared_Map(level_mix)) { passed = false; break; }
					snprintf(level_ldd_name, sizeof(level_ldd_name), "%s", level_mix);
					strcpy(strrchr(level_ldd_name, '.'), ".ldd");
					Print_Text("remote_negotiated_world", level_mix);
				}
				A4_Frontend_Begin_Menu_Loop();
				bool start = remote_join.Request_Start(1, 0);
				A4_Frontend_End_Menu_Loop();
				if (!start || !remote_join.Begin_World_Load() ||
					stricmp(The_Game()->Get_Map_Name(), level_mix) != 0) { passed = false; break; }
				accepted_connection = cNetwork::PClientConnection;
			}
			FileClass *objects_ddb = factory_list.Get_File("Objects.DDB");
			Print("objects_ddb_visible_before_load",
				objects_ddb != NULL && objects_ddb->Is_Available());
			if (objects_ddb != NULL) {
				factory_list.Return_File(objects_ddb);
			}
			FileClass *level_ldd = factory_list.Get_File(level_ldd_name);
			Print("level_ldd_visible_before_load",
				level_ldd != NULL && level_ldd->Is_Available());
			if (level_ldd != NULL) {
				factory_list.Return_File(level_ldd);
			}
			if (checkpoint) {
				FileClass *file = root_factory.Get_File(checkpoint);
				const bool present = file && file->Is_Available() && file->Size() > 0;
				if (file) root_factory.Return_File(file);
				Print("campaign_checkpoint_present", present);
				if (!present) { passed = false; break; }
				if (rooftop_archive || (pilot_save && campaign_map)) {
					StringClass map;
					const std::string expected = std::string(level_mix, 3) + ".lsd";
					if (!SaveGameManager::Peek_Map_Name(checkpoint, map) ||
						stricmp(map, expected.c_str())) { passed = false; break; }
				}
			}
			Stage("combat_preload");
			if (observe_campaign) A31_Interactive_Begin_Mission_Completion_Observation();
			if (campaign_pilot || remote_smoke || practice_round || campaign_restart)
				CombatGameModeClass::Vita_Begin_Level_Load(nullptr, remote_smoke);
			CombatManager::Pre_Load_Level(false);
			NetworkObjectMgrClass::Set_Is_Level_Loading(true);
			Stage("combat_load");
			if (campaign_resume && cycle == 2U) g_damaged_save.Begin(resume_path);
			CombatManager::Load_Level_Threaded(load_source, false);
			while (!CombatManager::Is_Load_Level_Complete()) {
				if (remote_smoke) { cNetwork::Update(); usleep(1000); }
			}
			Stage("post_load_processing");
			if ((checkpoint || (campaign_resume && cycle == 2U)) && SaveLoadSystemClass::Has_Reported_Load_Failure()) {
				Print("campaign_resume_factory_failure", true);
				SaveLoadSystemClass::Discard_Post_Load_Callbacks();
				NetworkObjectMgrClass::Set_Is_Level_Loading(false);
				passed = false;
				level_loaded = true;
				break;
			}
			if ((campaign_resume && cycle == 2U) || (pilot_save && campaign_map)) {
				const bool admitted = CampaignManager::Loaded_Save_State_Matches_Archive(level_mix) &&
					CampaignManager::Current_Level_Matches_Archive(level_mix) &&
					!CampaignManager::Loaded_Save_State_Matches_Archive(
						!stricmp(level_mix, "M13.mix") ? "M01.mix" : "M13.mix");
				Print("campaign_resume_archive_admitted", admitted);
				if (!admitted) {
					SaveLoadSystemClass::Discard_Post_Load_Callbacks();
					NetworkObjectMgrClass::Set_Is_Level_Loading(false);
					passed = false;
					level_loaded = true;
					break;
				}
			}
			SaveLoadSystemClass::Post_Load_Processing(remote_smoke ? &cNetwork::Update : NULL);
			NetworkObjectMgrClass::Set_Is_Level_Loading(false);
			Stage("combat_postload");
			CombatManager::Post_Load_Level();
			if (checkpoint) {
				auto *player = CombatManager::Get_The_Star();
				const bool restored = player && player->Peek_Human_Phys() &&
					!stricmp(SaveGameManager::Get_Current_Game_Filename(), checkpoint);
				Print("campaign_checkpoint_restored", restored);
				if (!restored) { passed = false; level_loaded = true; break; }
				if (pilot_save) CampaignResumeProbe::Report_Keys("start", *player);
			}
			if (campaign_resume && cycle == 2U) {
				// Check the restored player before cGod can create a replacement.
				SoldierGameObj *restored = CombatManager::Get_The_Star();
				Vector3 position(0, 0, 0);
				if (restored && restored->Peek_Human_Phys()) restored->Get_Position(&position);
				const bool loaded = !stricmp(SaveGameManager::Get_Current_Game_Filename(), resume_path) &&
					restored && restored->Peek_Human_Phys() && restored->Get_ID() == saved_player_id &&
					(position - saved_position).Length2() < 0.0001f &&
					saved_state.Matches(*restored);
				Print("campaign_resume_loaded", loaded);
				// The player of a damaged save may be another one or missing; the game goes on, as on the console.
				if (!loaded && !g_damaged_save.Is_Case()) { passed = false; level_loaded = true; break; }
			}
			if (campaign_pilot || remote_smoke || practice_round || campaign_restart) {
				CombatGameModeClass::Vita_Finalize_Loaded_Level(nullptr, remote_smoke);
				radar_initialized = true;
				if (combat_mode->Is_Suspended()) combat_mode->Resume();
				level_loaded = true;
			}
			if (skirmish_smoke && !practice_round) {
				if (getenv("A31_HOST_C4_VIEW_CACHE") && !Check_C4_View_Cache()) {
					passed = false;
					break;
				}
				The_Game()->Reset_Game(true);
				GameObjManager::Init_Buildings();
				The_Game()->On_Game_Begin();
				combat_mode->Resume();
				Print("original_skirmish_game_started", IS_SKIRMISH);
			}
			if (strcmp(level_mix, "M13.mix") == 0) {
				ScriptableGameObj *controller =
					GameObjManager::Find_ScriptableGameObj(1500017);
				bool area4_script = false;
				if (controller != NULL) {
					const GameObjObserverList &observers = controller->Get_Observers();
					for (int index = 0; index < observers.Count(); ++index) {
						GameObjObserverClass *observer = observers[index];
						if (observer != NULL && observer->Get_Name() != NULL &&
							strcmp(observer->Get_Name(), "MX0_Area4_Controller_DLS") == 0) {
							area4_script = true;
						}
					}
				}
				Print("m13_area4_controller_script_registered", area4_script);
				if (!area4_script) { passed = false; break; }
			}
			if (strcmp(level_mix, "M00_Tutorial.mix") == 0) {
				StringClass map_name;
				MapMgrClass::Get_Map_Texture_Filename(map_name);
				TextureClass *map = asset_manager->Get_Texture(map_name, TextureClass::MIP_LEVELS_1);
				// Do not initialize here: the original map owner must already
				// have dimensions before Combat starts revealing explored cells.
				// The retail M00 map is 512x512. A positive-size check also
				// accepted the 2x2 diagnostic fallback after failed DDS parsing.
				const bool map_ready = map != NULL && map->Get_Width() == 512 && map->Get_Height() == 512;
				Print("eva_map_dimensions_ready_before_first_frame", map_ready);
				REF_PTR_RELEASE(map);
				if (!map_ready) { passed = false; break; }
			}
			level_loaded = CombatManager::Get_Scene() != NULL;
			A31_Interactive_Apply_Render_Capabilities();
			/* CombatGameModeClass owns radar creation after the original level
			 * post-load sequence.  This direct M00 development route retains that
			 * ownership ordering whenever the real render HUD is enabled; without
			 * it HUDClass::Think legitimately has no RadarManager renderer. */
			if (A31_Interactive_Render_HUD_Available() && !radar_initialized) {
				Stage("combat_mode_radar_init");
				RadarManager::Init();
				RadarManager::Set_Radar_Mode(The_Game()->Get_Radar_Mode());
				radar_initialized = true;
			}
			const A31InteractiveHUDState post_load_hud =
				A31_Interactive_Get_HUD_State();
			Print("postload_hud_serialized_enabled", post_load_hud.serialized_enabled);
			Print("postload_hud_resources_available", post_load_hud.render_resources_available);
			Print("postload_hud_effectively_displayable", post_load_hud.effectively_displayable);
			Print("soldier_definition_factory_registered",
				DefinitionFactoryMgrClass::Find_Factory("Soldier") != NULL);
			Print_Number("definitions_total", Count_Definitions(0));
			Print_Number("soldier_definitions_loaded",
				Count_Definitions(CLASSID_GAME_OBJECT_DEF_SOLDIER));
			Print("commando_definition_loaded",
				DefinitionMgrClass::Find_Typed_Definition("Commando", CLASSID_GAME_OBJECTS) != NULL);
			if (!DirectClientProbe::Weapon_Definition_Test()) { passed = false; break; }
			if (harvester_lifetime) {
				passed = DirectClientProbe::Harvester_Lifetime_Test() == 0;
				break;
			}
			if (remote_smoke) {
				if (remote_client && remote_purchase && getenv("A31_HOST_REMOTE_LOADING_HOLD")) {
					const auto end = std::chrono::steady_clock::now() + std::chrono::milliseconds(18250);
					while (std::chrono::steady_clock::now() < end) {
						const auto elapsed = std::chrono::steady_clock::now().time_since_epoch();
						A31ClientConnect::Service_Loading(uint32_t(std::chrono::duration_cast<std::chrono::milliseconds>(elapsed).count()));
						usleep(5000);
					}
					printf("remote_loading_services=%u max_gap_ms=%u\n", remote_join.Loading_Services(),
						remote_join.Loading_Longest_Gap());
					if (remote_join.Loading_Services() < 300 || remote_join.Loading_Services() > 914) {
						passed = false; break;
					}
				}
				if (remote_client && (accepted_connection != cNetwork::PClientConnection ||
					!cNetwork::I_Am_Only_Client() || cPlayerManager::Count() != 0 ||
					!remote_join.Complete_World_Load(1, 0))) { passed = false; break; }
				Print(remote_server ? "remote_server_ready" : "remote_client_world_loaded", true);
				const bool local_soak = remote_purchase && getenv("A31_HOST_LOCAL_PURCHASE_SOAK");
				const bool longer_run = tt_soak || local_soak || (local_bots && getenv("A31_HOST_BOT_TEAMPLAY"));
				const unsigned required_frames = bot_economy ? 15000U : longer_run ? 3600U : local_bots ? 1500U : local_scene ? 1260U : 60U;
				const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(bot_economy ? 540 : longer_run ? 180 : 60);
				int previous_rx = -1;
				bool received_player = false;
				unsigned verified_frames = 0;
				RemotePurchaseProbe purchase_probe;
				LanSceneProbe scene_probe;
				bool sent_chat = false, received_chat = false, received_broadcast = false;
				bool received_team = false;
				while (std::chrono::steady_clock::now() < deadline) {
					A31_Interactive_Run_Simulation_Frame();
					if (remote_purchase) purchase_probe.Tick(remote_server);
					bot_probe.Tick(local_bots, remote_server, true, bot_round_end ? 4 : 1);
					PacketManager.Flush(true);
					if (remote_client) {
						received_player = remote_join.Poll() == A31ClientConnect::InGame;
						if (received_player) ++verified_frames;
						if (local_scene && received_player) scene_probe.Tick(false, COMBAT_STAR);
						// Purchase fixtures are restricted to the local two-process world.
						if (remote_purchase && received_player && !sent_chat) {
							WideStringClass text(L"LocalChat348");
							(new cCsTextObj)->Init(text, TEXT_MESSAGE_PUBLIC, cNetwork::Get_My_Id(), -1);
							WideStringClass team_text(L"LocalTeam348");
							(new cCsTextObj)->Init(team_text, TEXT_MESSAGE_TEAM, cNetwork::Get_My_Id(), -1);
							sent_chat = true;
						}
						if (remote_purchase && sent_chat && (!received_chat || !received_broadcast || !received_team)) {
							auto *window = CombatManager::Get_Message_Window();
							for (int i = 0; window && i < window->Get_Log_Count(); ++i) {
								WideStringClass line(window->Get_Log_Entry(i));
								line.Trim();
								if (line == L"PS Vita: LocalChat348") received_chat = true;
								if (line == L"PS Vita: LocalBroadcast348") received_broadcast = true;
								if (line == L"PS Vita: LocalTeam348") received_team = true;
							}
						}
						if (local_soak && received_player && verified_frames % 600 == 0) {
							auto *host = cNetwork::Get_Client_Rhost();
							if (!host || host->Get_Unreliable_Packet_Rcv_Id() <= previous_rx) {
								received_player = false;
								break;
							}
							previous_rx = host->Get_Unreliable_Packet_Rcv_Id();
							Print_Number("local_soak_rx", previous_rx);
							Print_Number("local_soak_reliable", host->Get_Reliable_Packet_Rcv_Id());
						}
						if (received_player && verified_frames >= required_frames &&
							(!remote_purchase || purchase_probe.Passed())) break;
						if (remote_join.Poll() == A31ClientConnect::ConnectionLost ||
							remote_join.Poll() == A31ClientConnect::ProtocolMismatch) break;
					} else {
						cPlayer *player = cPlayerManager::Find_Player(L"PS Vita");
						if (player && player->Get_GameObj()) received_player = true;
						if (local_scene && player) scene_probe.Tick(true, player->Get_GameObj());
						if (remote_purchase && player && player->Get_GameObj() && !sent_chat) {
							// A public message has no individual recipient. Slot zero
							// on this dedicated server has no corresponding player.
							WideStringClass text(L"LocalBroadcast348");
							(new cScTextObj)->Init(text, TEXT_MESSAGE_PUBLIC, false, player->Get_Id(), 0);
							sent_chat = true;
						}
						if (received_player && !player && cPlayerManager::Count() == local_bots) break;
					}
					usleep(16000);
				}
				const bool disconnected = remote_server && received_player &&
					cPlayerManager::Count() == local_bots && !cPlayerManager::Find_Player(L"PS Vita");
				passed = (remote_server ? disconnected : received_player && verified_frames >= required_frames) &&
					(!remote_purchase || purchase_probe.Passed());
				if (local_scene) passed = scene_probe.Passed(remote_server) && passed;
				if (local_bots || (remote_smoke && !remote_purchase && !local_scene && !tt_world))
					passed = bot_probe.Passed(remote_server, true) && passed;
				if (remote_client) Print_Number("remote_verified_simulation_frames", verified_frames);
				if (remote_purchase && remote_client) {
					Print("remote_public_chat_echo", received_chat);
					Print("remote_public_chat_broadcast", received_broadcast);
					Print("remote_team_chat_echo", received_team);
					passed = passed && received_chat && received_broadcast && received_team;
				}
				if (bot_round_end && disconnected && passed) {
					// Detect an actual reload. A skipped read would leave six minutes.
					The_Game()->Set_Time_Limit_Minutes(6);
					The_Game()->Game_Over_Processing();
					auto limits_ok = [&]() {
						return The_Game()->Get_Max_Players() == 4 + local_bots &&
							cNetwork::PServerConnection->Get_Max_RHost() == 4 &&
							cPlayerManager::Count() == local_bots;
					};
					passed = The_Game()->IsIntermission.Is_True() &&
						The_Game()->Get_Time_Limit_Minutes() == 4 && limits_ok();
					Print("round_end_slots", passed);
					// Saving and loading again must never persist or double the bot count.
					if (passed) {
						The_Game()->Save_To_Server_Config();
						cGameDataCnc validation;
						validation.Load_From_Server_Config();
						The_Game()->Load_From_Server_Config();
						passed = validation.Get_Max_Players() == 4 && limits_ok();
					}
					Print("round_reload_slots", passed);
				}
				if (remote_server) Print("remote_server_observed_disconnect", disconnected);
				Print(remote_server ? "remote_server_created_player" : "remote_client_replicated_star", received_player);
				break;
			}
			WideStringClass local_player_name;
			local_player_name.Convert_From(skirmish_smoke ? "PS Vita" : "Renegade");
			const bool check_team_switch = practice_soak && getenv("A31_HOST_PRACTICE_SWITCH");
			const bool trace_practice_ai = practice_soak && getenv("A31_HOST_PRACTICE_AI");
			const int practice_start = check_team_switch && cycle == 2U ? PLAYERTYPE_NOD : PLAYERTYPE_GDI;
			Stage("player_create");
			cPlayer *local_player = cGod::Create_Player(cNetwork::Get_My_Id(),
				local_player_name, skirmish_smoke ? practice_start : -1, 0);
			Print("original_session_player_created", local_player != NULL);
			Print("original_session_player_registered", cPlayerManager::Count() == 1);
			const bool eva_player_ready = local_player != NULL &&
				cNetwork::Get_My_Player_Object() == local_player;
			Print("eva_statistics_original_player_available", eva_player_ready);
			if (!eva_player_ready) { passed = false; break; }
			Stage("god_think");
			const bool check_views = campaign_map && getenv("A31_HOST_CAMPAIGN_VIEWS");
			auto *early_star = check_views ? CombatManager::Get_The_Star() : nullptr;
			auto *early_bag = early_star ? early_star->Get_Weapon_Bag() : nullptr;
			const bool early_inventory = early_bag && early_bag->Get_Count() > 1;
			cGod::Think();
			if (check_views && !Check_Campaign_View_Cache(level_mix, early_inventory)) {
				passed = false;
				break;
			}
			const char *tutorial_probe = !strcmp(level_mix, "M00_Tutorial.mix") ? getenv("A31_HOST_TUTORIAL") : nullptr;
			TutorialProbe tutorial;
			if (tutorial_probe && (!TutorialProbe::Prepare(!strcmp(tutorial_probe, "prepared")) || !TutorialProbe::Tour()))
				passed = false;
			if (getenv("A31_HOST_PLAY_LOADS")) {
				// What the console's loading screen prepares is no first use.
				if (!tutorial_probe || !strcmp(tutorial_probe, "prepared")) Check_Level_First_Use(level_mix);
				play_loads.Begin();
			}
			if (HostSharedFiles::Wanted()) {
				if (!HostSharedFiles::Prepare(level_mix, root_factory)) passed = false;
				const A35KeepGameRandom keep_random;	// this check is not part of the game
				Check_Level_First_Use(level_mix);
			}
			if (getenv("A31_HOST_FIRST_USE") && !Prepare_First_Use_List(level_mix, roots.user)) passed = false;
			Print("original_god_created_commando", CombatManager::Get_The_Star() != NULL);
			if (handoff_arrival) {
				SoldierGameObj *star = CombatManager::Get_The_Star();
				WeaponBagClass *bag = star != NULL ? star->Get_Weapon_Bag() : NULL;
				DefenseObjectClass *defense = star != NULL ?
					star->Get_Defense_Object() : NULL;
				const bool authored_m08_reset = !stricmp(level_mix, "M08.mix");
				const bool health_restored = defense != NULL &&
					defense->Get_Health() >= handoff_health &&
					defense->Get_Health_Max() >= handoff_health;
				const bool shield_matches = defense != NULL &&
					(authored_m08_reset ? defense->Get_Shield_Strength() == 0.0f :
					 defense->Get_Shield_Strength() >= handoff_shield &&
					 defense->Get_Shield_Strength_Max() >= handoff_shield);
				const bool vitals_restored = health_restored && shield_matches;
				printf("a31.campaign_handoff_vitals health=%g/%g shield=%g/%g restored=%d\n",
					handoff_health, defense != NULL ? defense->Get_Health() : 0.0f,
					handoff_shield, defense != NULL ? defense->Get_Shield_Strength() : 0.0f,
					vitals_restored ? 1 : 0);
				unsigned matched = 0U;
				bool authored_sentinel_removed = false;
				for (const HandoffWeapon &expected : handoff_weapons) {
					WeaponClass *actual = NULL;
					for (int i = 1; bag != NULL && i < bag->Get_Count(); ++i) {
						WeaponClass *candidate = bag->Peek_Weapon(i);
						if (candidate != NULL && candidate->Get_ID() == expected.id) {
							actual = candidate;
							break;
						}
					}
					const bool same = actual != NULL && actual->Get_Definition() != NULL &&
						!stricmp(actual->Get_Definition()->Get_Name(), expected.name.c_str()) &&
						(!expected.owned || actual->Does_Weapon_Exist()) &&
						(actual->Get_Total_Rounds() == -1 ||
						 actual->Get_Total_Rounds() >= expected.rounds);
					printf("a31.campaign_handoff_weapon id=%d name=%s rounds=%d/%d owned=%d/%d match=%d\n",
						expected.id, expected.name.c_str(), expected.rounds,
						actual != NULL ? actual->Get_Total_Rounds() : -2,
						expected.owned ? 1 : 0,
						actual != NULL && actual->Does_Weapon_Exist() ? 1 : 0,
						same ? 1 : 0);
					if (authored_m08_reset &&
						!stricmp(expected.name.c_str(), "Weapon_AutoRifle_Player"))
						authored_sentinel_removed = actual == NULL ||
							!actual->Does_Weapon_Exist();
					if (same) ++matched;
				}
				if (authored_m08_reset && evac) {
					unsigned owned = 0;
					bool pistol = false;
					for (int i = 1; bag && i < bag->Get_Count(); ++i) {
						auto *weapon = bag->Peek_Weapon(i);
						if (!weapon || !weapon->Does_Weapon_Exist()) continue;
						++owned;
						if (!stricmp(weapon->Get_Definition()->Get_Name(), "Weapon_Pistol_Player")) pistol = true;
					}
					authored_sentinel_removed = owned == 1 && pistol && star && star->Has_Key(10);
					Print("m08_pistol_only_and_key", authored_sentinel_removed);
				}
				const bool weapons_match = authored_m08_reset ? authored_sentinel_removed :
					!handoff_weapons.empty() && matched == handoff_weapons.size();
				const bool inventory_restored = vitals_restored && weapons_match;
				Print_Number("campaign_handoff_weapons_restored", matched);
				if (authored_m08_reset)
					Print("campaign_handoff_m08_authored_inventory_reset", weapons_match);
				Print("campaign_handoff_inventory_restored", inventory_restored);
				if (!inventory_restored) { passed = false; break; }
			}
			if (m06_collapse) {
				auto *camera = CombatManager::Get_Camera();
				if (!camera) { passed = false; break; }
				const Matrix3D original = camera->Get_Transform();
				unsigned elapsed = 0;
				passed = passed && M06CollapseProbe::Run(HostReplayFrameMilliseconds, [&](const Matrix3D *view) {
#if defined(RENEGADE_A35_ORIGINAL_WWAUDIO)
					HostAudioClockMilliseconds += HostReplayFrameMilliseconds;
#endif
					elapsed += HostReplayFrameMilliseconds;
					WW3D::Sync(elapsed);
					A31_Interactive_Run_Simulation_Frame();
					if (view) camera->Set_Transform(*view);
					const auto drawn = A31_Interactive_Run_Render_Frame();
					return drawn.scene_available && drawn.combat_render_called && drawn.end_render_completed;
				});
				camera->Set_Transform(original);
				break;
			}
			if (const char *corpus = getenv("A31_HOST_ASSET_CORPUS")) {
				passed = AssetCorpusProbe::Run(corpus);
				break;
			}
			if (const char *repeat = getenv("A31_HOST_EXPLOSION_REPEAT")) {
				passed = ExplosionRepeatProbe::Run(static_cast<unsigned>(atoi(repeat)),
					HostReplayFrameMilliseconds);
				break;
			}
			// The original end of the campaign after M11: score, finale and main menu.
			const auto finish_campaign = [&]() -> bool {
				Stage("campaign_original_m11_finale");
				MovieGameModeClass movie_mode;
				ScoreScreenGameModeClass score_mode;
				GameModeManager::Add(&movie_mode);
				GameModeManager::Add(&score_mode);
				const bool main_menu_clear = MainMenuDialogClass::Get_Instance() == NULL;
				A4_Frontend_Reset_Trace();
				A4_Frontend_Begin_Menu_Loop();
				CombatManager::Request_Autosave(false);
				const bool saved_fixed_clock = HostFixedSimulationClock;
				HostFixedSimulationClock = false;

				// M11 first advances through the original Score owner. Exercise the
				// same dialog close and movie-completion callbacks as real input rather
				// than stepping the campaign catalog directly from the harness.
				CampaignManager::Continue();
				const bool original_end_game = combat_mode->Is_Inactive();
				campaign_handoff_end_game_consumed = original_end_game;
				GameModeManager::Think();
				DialogBaseClass *score_dialog = DialogMgrClass::Get_Active_Dialog();
				const bool score_dialog_active = score_mode.Is_Active() &&
					score_dialog != NULL && score_dialog->Get_Dlg_ID() == IDD_SCORE_SCREEN;
				const A4FrontendTrace score_trace = A4_Frontend_Get_Trace();
				const bool score_boundary = original_end_game && score_dialog_active &&
					movie_mode.Is_Inactive() && score_trace.movie_play_requests == 0U &&
					!score_trace.tutorial_start_latched &&
					!CombatManager::Is_Autosave_Requested();
				Print("campaign_finale_original_end_game", original_end_game);
				Print("campaign_finale_score_dialog", score_dialog_active);
				Print("campaign_finale_score_boundary", score_boundary);

				bool movie_boundary = false;
				if (score_boundary) {
					score_dialog->Add_Ref();
					static_cast<ScoreScreenDialogClass *>(score_dialog)->End_Dialog();
					score_dialog->Release_Ref();
					GameModeManager::Think();
					const A4FrontendTrace movie_trace = A4_Frontend_Get_Trace();
					const bool movie_playback_pending = movie_mode.Is_Active() &&
						movie_trace.movie_skip_requests == 0U;
					const bool movie_fail_closed = movie_mode.Is_Inactive() &&
						movie_trace.movie_skip_requests == 1U &&
						MainMenuDialogClass::Get_Instance() != NULL;
					movie_boundary = score_mode.Is_Inactive() &&
						movie_trace.movie_play_requests == 1U &&
						!stricmp(movie_trace.last_movie, "Data\\Movies\\R_Finale.bik") &&
						(movie_playback_pending || movie_fail_closed) &&
						!movie_trace.tutorial_start_latched &&
						!CombatManager::Is_Autosave_Requested();
					Print_Text("campaign_finale_movie", movie_trace.last_movie);
					Print_Number("campaign_finale_movie_skip_requests",
						movie_trace.movie_skip_requests);
					Print("campaign_finale_movie_playback_pending", movie_playback_pending);
					Print("campaign_finale_movie_fail_closed", movie_fail_closed);
					Print("campaign_finale_movie_boundary", movie_boundary);
				}

				if (movie_boundary && movie_mode.Is_Active()) {
					movie_mode.Movie_Done();
					GameModeManager::Think();
				}
				HostFixedSimulationClock = saved_fixed_clock;
				const A4FrontendTrace trace = A4_Frontend_Get_Trace();
				char nonexistent_next[96] = {};
				unsigned char terminal_state[64] = {};
				unsigned char reset_state[64] = {};
				unsigned terminal_size = 0U;
				unsigned reset_size = 0U;
				const bool terminal_saved = Save_Campaign_Handoff_State(terminal_state,
					sizeof(terminal_state), terminal_size);
				CampaignManager::Reset();
				const bool reset_saved = Save_Campaign_Handoff_State(reset_state,
					sizeof(reset_state), reset_size);
				const bool terminal_state_is_reset = terminal_saved && reset_saved &&
					terminal_size == reset_size &&
					!memcmp(terminal_state, reset_state, terminal_size);
				GameModeClass *menu_mode = GameModeManager::Find("Menu");
				const bool terminal_menu = main_menu_clear && movie_boundary &&
					MainMenuDialogClass::Get_Instance() != NULL &&
					DialogMgrClass::Get_Dialog_Count() > 0 &&
					menu_mode != NULL && !menu_mode->Is_Inactive() &&
					movie_mode.Is_Inactive() && score_mode.Is_Inactive() &&
					!trace.tutorial_start_latched &&
					!CampaignManager::Current_Level_Matches_Archive("M11.mix") &&
					!Find_Next_Campaign_Level("M11.mix", nonexistent_next,
						sizeof(nonexistent_next)) &&
					terminal_state_is_reset &&
					!CombatManager::Is_Autosave_Requested();
				Print_Number("campaign_finale_terminal_state_bytes", terminal_size);
				Print("campaign_finale_terminal_state_reset", terminal_state_is_reset);
				Print("campaign_finale_main_menu", terminal_menu);
				ScoreScreenDialogClass::Set_Forced_Teardown(true);
				DialogMgrClass::Flush_Dialogs();
				ScoreScreenDialogClass::Set_Forced_Teardown(false);
				movie_mode.Deactivate();
				score_mode.Deactivate();
				GameModeManager::Safely_Deactivate();
				GameModeManager::Remove(&score_mode);
				GameModeManager::Remove(&movie_mode);
				A4_Frontend_End_Menu_Loop();
				return terminal_menu;
			};
			// Original End_Game, score, movie and next level latch.
			const auto hand_off_mission = [&]() -> bool {
				Stage("campaign_original_score_movie_level_handoff");
				SoldierGameObj *star = CombatManager::Get_The_Star();
				WeaponBagClass *bag = star != NULL ? star->Get_Weapon_Bag() : NULL;
				DefenseObjectClass *defense = star != NULL ?
					star->Get_Defense_Object() : NULL;
				WeaponClass *sentinel = !live_handoff && bag != NULL ?
					bag->Add_Weapon("Weapon_AutoRifle_Player", 73, true) : NULL;
				if (live_handoff && defense) {
					handoff_health = defense->Get_Health();
					handoff_shield = defense->Get_Shield_Strength();
				} else if (defense != NULL) {
					handoff_health = 137.0f;
					handoff_shield = 119.0f;
					defense->Set_Health_Max(handoff_health);
					defense->Set_Health(handoff_health);
					defense->Set_Shield_Strength_Max(handoff_shield);
					defense->Set_Shield_Strength(handoff_shield);
				}
				const bool sentinel_ready = defense && (live_handoff ? bag && handoff_health > 0 :
					sentinel && sentinel->Does_Weapon_Exist());
				Print(m10_base ? "m10_live_inventory_ready" : mobius ? "m09_live_inventory_ready" : raveshaw ? "m08_live_inventory_ready" : evac ? "m07_live_inventory_ready" : chateau ? "m06_live_inventory_ready" : town ? "m05_live_inventory_ready" : rescue_handoff ? "m04_live_inventory_ready" :
					"campaign_handoff_sentinel_ready", sentinel_ready);
				if (!sentinel_ready) return false;
				handoff_weapons.clear();
				for (int i = 1; bag != NULL && i < bag->Get_Count(); ++i) {
					WeaponClass *weapon = bag->Peek_Weapon(i);
					if (weapon == NULL || weapon->Get_Definition() == NULL) {
						return false;
					}
					if (!weapon->Does_Weapon_Exist()) continue;
					handoff_weapons.push_back({weapon->Get_ID(),
						weapon->Get_Total_Rounds(), true,
						weapon->Get_Definition()->Get_Name()});
				}
				Print_Number("campaign_handoff_weapons_stored",
					static_cast<unsigned>(handoff_weapons.size()));
				char expected_next[96] = {};
				if (handoff_weapons.empty() || !Find_Next_Campaign_Level(level_mix, expected_next,
						sizeof(expected_next))) return false;

				MovieGameModeClass movie_mode;
				ScoreScreenGameModeClass score_mode;
				GameModeManager::Add(&movie_mode);
				GameModeManager::Add(&score_mode);
				A4_Frontend_Reset_Trace();
				A4_Frontend_Begin_Menu_Loop();
				CombatManager::Request_Autosave(false);
				bool original_end_game = false;
				unsigned directives = 0U;
				// End_Game drains the original audio provider against elapsed wall
				// time. A frame-stepped clock cannot advance inside that synchronous
				// owner, so use the normal host clock only for the intermission.
				const bool saved_fixed_clock = HostFixedSimulationClock;
				HostFixedSimulationClock = false;
				while (directives++ < static_cast<unsigned>(CampaignFlowDescriptions.Count())) {
					CampaignManager::Continue();
					if (directives == 1U) {
						original_end_game = combat_mode->Is_Inactive();
						campaign_handoff_end_game_consumed = original_end_game;
						// The host Combat registry entry is deliberately inert. Original
						// End_Game owns session/player cleanup here, while the direct
						// harness still owns the scene and radar it loaded below that mode.
						const int stale = SpawnManager::Get_Spawner_List().Count();
						Print("campaign_handoff_original_end_game", original_end_game);
						Print_Number("campaign_handoff_host_spawners_before_unload", stale);
						if (!original_end_game) break;
					}
					if (A4_Frontend_Get_Trace().tutorial_start_latched) break;
				}
				HostFixedSimulationClock = saved_fixed_clock;
				const A4FrontendTrace trace = A4_Frontend_Get_Trace();
				const bool source_latched = original_end_game &&
					trace.tutorial_start_latched && trace.campaign_level_start &&
					!stricmp(trace.tutorial_map, expected_next) &&
					CampaignManager::Current_Level_Matches_Archive(expected_next) &&
					CombatManager::Is_Autosave_Requested();
				if (source_latched) {
					strncpy(handoff_next_archive, trace.tutorial_map,
						sizeof(handoff_next_archive) - 1U);
					handoff_next_archive[sizeof(handoff_next_archive) - 1U] = '\0';
				}
				const bool state_saved = source_latched &&
					Save_Campaign_Handoff_State(handoff_state,
						sizeof(handoff_state), handoff_state_size);
				Print_Number("campaign_handoff_directives", directives);
				Print_Text("campaign_handoff_next_archive", trace.tutorial_map);
				Print("campaign_handoff_source_latched", source_latched);
				Print_Number("campaign_handoff_state_bytes", handoff_state_size);
				Print("campaign_handoff_state_saved", state_saved);
				DialogMgrClass::Flush_Dialogs();
				movie_mode.Deactivate();
				score_mode.Deactivate();
				GameModeManager::Safely_Deactivate();
				GameModeManager::Remove(&score_mode);
				GameModeManager::Remove(&movie_mode);
				A4_Frontend_End_Menu_Loop();
				return state_saved;
			};
			auto save_checkpoint = [&](bool after = false) -> bool {
				const char *destination = after ? "save\\hostafter.sav" : resume_path;
				const char *phase = after ? "after" : "save";
				FileClass *file = root_factory.Get_File(destination);
				const bool unused = file && !file->Is_Available();
				if (file) root_factory.Return_File(file);
				auto *player = CombatManager::Get_The_Star();
				if (!unused || !player) return false;
				// An observation writes twice in one process. Never append rows
				// from the new world state to the first comparison record.
				if (after) saved_state = CampaignResumeProbe{};
				if (!saved_state.Capture(*player)) return false;
				CampaignResumeProbe::Report_Seat(phase, *player);
				CampaignResumeProbe::Report_Keys(phase, *player);
				saved_player_id = player->Get_ID();
				player->Get_Position(&saved_position);
				if (campaign_auto) {
					Stage("original_campaign_autosave");
					if (!CombatManager::Is_Autosave_Requested()) return false;
					CombatGameModeClass::Process_Autosave_Request();
					if (CombatManager::Is_Autosave_Requested()) return false;
				} else {
					Stage("campaign_resume_write");
					SaveGameManager::Save_Game(destination, &_CommandoSaveLoad, NULL);
				}
				StringClass map;
				return SaveGameManager::Last_Save_Write_Succeeded() &&
					SaveGameManager::Peek_Map_Name(destination, map) &&
					!stricmp(map, SaveGameManager::Get_Map_Filename());
			};
			if (campaign_pilot) {
				Stage("campaign_pilot");
				if (getenv("A31_HOST_PILOT_SURVEY")) Campaign_Pilot_Survey();
				if (const char *points = getenv("A31_HOST_PILOT_PATHS")) Campaign_Pilot_Survey_Paths(points);
				if (const char *area = getenv("A31_HOST_PILOT_FLOORS")) Campaign_Pilot_Survey_Floors(area);
				const char *limit = getenv("A31_HOST_PILOT_SECONDS");
				const unsigned budget_ms = (limit ? unsigned(atoi(limit)) : 3600U) * 1000U;
				std::string route_path = pilot_route;
				if (cycle > 1U) route_path = route_path.substr(0, route_path.find_last_of('/') + 1) +
					std::string(level_mix, 3) + ".route";
				std::ifstream route_file(route_path);
				const std::string route((std::istreambuf_iterator<char>(route_file)), std::istreambuf_iterator<char>());
				const char *ending = "time_limit";
				const bool assisted = getenv("A31_HOST_PILOT_ASSIST") != NULL;
				printf("a31.campaign_pilot_difficulty=%d\n", CombatManager::Get_Difficulty_Level());
				passed = Campaign_Pilot_Start(route.c_str(), level_mix, assisted);
				if (passed && save_after_goal) Campaign_Pilot_Stop_After_Goal(save_after_goal);
				Print("campaign_pilot_route_loaded", passed);
				const char *restarts = getenv("A31_HOST_PILOT_RESTARTS");
				unsigned lives = restarts ? unsigned(atoi(restarts)) : 0U;
				unsigned deaths = 0U;
				// "first,count": only these frames are counted, then the run ends.
				HostFrameCounters counters;
				unsigned count_first = 0U, count_frames = 0U;
				if (const char *window = getenv("A31_HOST_COUNT_FRAMES")) {
					if (sscanf(window, "%u,%u", &count_first, &count_frames) != 2) passed = false;
				}
				// "16,50,33": these steps in turn instead of one, as on the console.
				std::vector<unsigned> steps;
				if (const char *list = getenv("A31_HOST_PILOT_STEPS")) {
					for (const char *at = list; ; ) {
						char *end = nullptr;
						const unsigned long value = strtoul(at, &end, 10);
						if (*at < '0' || *at > '9' || value < 1 || value > 200 || (*end && *end != ',')) {
							passed = false;
							break;
						}
						steps.push_back(unsigned(value));
						if (!*end) break;
						at = end + 1;
					}
					if (passed) printf("a31.campaign_pilot_steps_ms=%s\n", list);
				}
				// Another place in the free random numbers, as after a longer or shorter time in the menus.
				if (const char *drawn = getenv("A31_HOST_RANDOM_START"))
					for (int left = atoi(drawn); left > 0; --left) FreeRandom.Get_Int();
				const char *slide_watch = getenv("A31_HOST_SLIDE_WATCH");
				if (const char *trace = getenv("A31_HOST_SLIDE_TRACE")) Soldier_Slide_Watch_Trace(atoi(trace));
				unsigned game_milliseconds = 0U;
				for (unsigned frame = 0; passed; ++frame) {
					// Bound each mission by simulated time, including restarts.
					// The nominal step is only the baseline for a variable replay.
					const unsigned step = steps.empty() ? HostReplayFrameMilliseconds : steps[frame % steps.size()];
					if (step > budget_ms - game_milliseconds) break;
					if (!steps.empty()) {
						HostReplayFrameMilliseconds = step;
#if defined(RENEGADE_A35_ORIGINAL_WWAUDIO)
						audio_mix.assign(HostReplayFrameMilliseconds * 48U * 2U, 0);
#endif
					}
					HostSharedFiles::Playing(true, frame);
					if (frame == 0U) MemoryGrowthProbe::Report("mission_start", cycle, frame);
					MemoryGrowthProbe::Watch(frame, 1000U / HostReplayFrameMilliseconds);
					MemoryGrowthProbe::In_Play(cycle, frame);
					if (count_frames && frame == count_first) {
						counters.Start();
					} else if (count_frames && frame == count_first + count_frames) {
						counters.Stop(count_frames);
						ending = "frames_counted";
						break;
					}
					// Diagnostic death watchers are transient observers. A save probe
					// must compare only the observers installed by the original game.
					if (!save_after_goal && frame % 8U == 0U) Campaign_Pilot_Watch_Deaths();
					if (const char *shadows = getenv("A31_HOST_SHADOW_WATCH")) Watch_Campaign_Shadows(shadows, frame);
					if (const char *walk = getenv("A31_HOST_PILOT_WALK")) Campaign_Pilot_Survey_Walk(walk, game_milliseconds);
					if (const char *walker = getenv("A31_HOST_PILOT_WALKERS")) Campaign_Pilot_Watch_Walkers(walker, game_milliseconds);
					if (Campaign_Pilot_Frame() == PILOT_BLOCKED) { ending = "blocked"; break; }
					game_milliseconds += step;
#if defined(RENEGADE_A35_ORIGINAL_WWAUDIO)
					HostAudioClockMilliseconds += HostReplayFrameMilliseconds;
#endif
					WW3D::Sync(game_milliseconds);
					A31_Interactive_Run_Simulation_Frame();
					if (slide_watch) Soldier_Slide_Watch_Frame(slide_watch[0] == '2');
#if defined(RENEGADE_A35_ORIGINAL_WWAUDIO)
					audio.On_Frame_Update(HostReplayFrameMilliseconds);
					for (size_t offset = 0; offset < audio_mix.size() / 2U; ) {
						const size_t frames = std::min<size_t>(1024U, audio_mix.size() / 2U - offset);
						if (!Renegade_Miles_Mix_For_Test(audio_mix.data() + offset * 2U, frames)) passed = false;
						offset += frames;
					}
#endif
					const A31InteractiveRenderTrace drawn = A31_Interactive_Run_Render_Frame();
					if (!drawn.end_render_completed || !drawn.post_render_completed) passed = false;
					const A31MissionCompletionState state = A31_Interactive_Get_Mission_Completion_State();
					const bool failed = state.completion_observed && !state.mission_succeeded;
					if (!live_snapshot_written && (state.star_killed_observed || failed) && ++deaths <= lives) {
						HostSharedFiles::Playing(false);
						Campaign_Pilot_Stop(failed ? "restart_failed_mission" : "restart");
						passed = Restart_Mission_After_Death(combat_mode, level_mix, failed) &&
							Campaign_Pilot_Start(route.c_str(), level_mix, assisted);
						if (passed && save_after_goal) Campaign_Pilot_Stop_After_Goal(save_after_goal);
						Print("campaign_pilot_restarted", passed);
						continue;
					}
					if (state.completion_observed || state.star_killed_observed) {
						ending = state.completion_observed && state.mission_succeeded ? "mission_won" :
							state.star_killed_observed ? "star_killed" : "mission_failed";
						break;
					}
					if (live_snapshot_written && Campaign_Pilot_Completed_Goal(observe_through_goal)) {
						// Preserve the first save even if writing the second one fails.
						passed = passed && save_checkpoint(true) && write_resume_notes(true);
						Print("pilot_observation_saved", passed);
						ending = "observation";
						break;
					}
					if (passed && !live_snapshot_written && save_after_goal && Campaign_Pilot_Completed_Goal(save_after_goal)) {
						if (observe_through_goal) {
							// Save after consuming this frame. No simulation or input
							// runs between the snapshot and the next normal frame.
							passed = save_checkpoint() && write_resume_notes() &&
								Campaign_Pilot_Continue_From_Checkpoint(save_after_goal, observe_through_goal);
							if (!passed) break;
							live_snapshot_written = true;
							printf("a31.pilot_snapshot goal=%u through=%u frame=%u elapsed_ms=%u retries=%u\n",
								save_after_goal, observe_through_goal, frame, game_milliseconds, deaths);
							fflush(stdout);
							continue;
						}
						ending = "checkpoint";
						break;
					}
					if (frame % 256U == 0U) fflush(stdout);
				}
				HostSharedFiles::Playing(false);
				if (!passed) ending = "engine_stopped";
				Campaign_Pilot_Stop(ending);
				Print_Number("campaign_pilot_simulated_ms", game_milliseconds);
				if (slide_watch) Soldier_Slide_Watch_End();
				if (const char *folder = getenv("A31_HOST_PROFILE_FOLDER"))
					Print_Number("compiler_profile_units", Renegade_Write_Compiler_Profile(folder, "profile.bin"));
				MemoryGrowthProbe::Report_Highest(cycle);
				Print_Number("campaign_pilot_deaths", deaths);
				if (save_after_goal) {
					if (observe_through_goal) {
						passed = passed && live_snapshot_written;
						Print("pilot_observation_reached", passed && !strcmp(ending, "observation"));
					} else {
						passed = passed && !strcmp(ending, "checkpoint") && save_checkpoint();
					}
					Print_Number("campaign_pilot_checkpoint_goal", save_after_goal);
					Print("campaign_resume_written", passed);
					break;
				}
				passed = passed && !strcmp(ending, "mission_won");
				Print("campaign_pilot_mission_won", passed);
				if (passed && !stricmp(level_mix, "M11.mix")) {
					passed = finish_campaign();
					Print("campaign_pilot_campaign_finished", passed);
					break;
				}
				if (passed && cycle < pilot_mission_count) {
					passed = hand_off_mission();
					Print("campaign_pilot_handed_off", passed);
				}
				break;
			}
			if (getenv("A31_HOST_INVENTORY_PROBE")) {
				passed = Probe_Campaign_Inventory(CombatManager::Get_The_Star());
				Print("inventory_valid_weapon_restored", passed);
				break;
			}
			// Keep the diagnostic observer out of the saved player. Attach it
			// during live play or after the original reload has been verified.
			const bool defend_rescue = return_fire && run_rescue && (rescue_handoff || cycle == 2U);
			if (drops || (run_evac && (!save_evac || rope)) || (run_chateau && !save_chateau) || defend_rescue || (((campaign_resume && cycle == 2U) ||
				(live_handoff && cycle == 1U)) && getenv("A31_HOST_RESUME_DAMAGE")))
				CombatManager::Get_The_Star()->Add_Observer(&damage_probe);
#if defined(RENEGADE_A35_ORIGINAL_WWAUDIO)
			const char *voice_order = getenv("A31_HOST_M13_VOICES");
			const char *byte_order = getenv("A31_HOST_M13_BYTES");
			const char *troop_order = getenv("A31_HOST_M13_TROOPS");
			const char *effect_order = getenv("A31_HOST_INTRO_EFFECTS");
			if (effect_order && (m13_intro_smoke || m01_intro_smoke) &&
				cycle == (!strcmp(effect_order, "BA") ? 1U : 2U)) {
				auto *assets = WW3DAssetManager::Get_Instance();
				const unsigned bob = Prepare_Camera_Bob();
				const char *name = m13_intro_smoke ? M13TankStart : M01AircraftBlast;
				auto &wave = audio_factory.effect_wave;
				const bool explosion = m13_intro_smoke || (assets &&
					(assets->Render_Obj_Exists("ag_explosion_1") ||
					 (assets->Load_3D_Assets("ag_explosion_1.w3d") && assets->Render_Obj_Exists("ag_explosion_1"))));
				const bool ready = wave.Prepare(factory_list, name, A35EffectLimit);
				printf("a31.intro_effects cycle=%u bob=%u explosion=%d bytes=%u\n", cycle, bob, explosion, wave.Bytes());
				if (bob != 3 || !explosion || !ready || wave.Hits()) { passed = false; break; }
			}
			if (m13_intro_smoke && troop_order) {
				auto &bank = audio_factory.troops;
				const bool prepare = cycle == (!strcmp(troop_order, "BA") ? 1U : 2U);
				auto &music = audio_factory.equip_music;
				if (music.Bytes() || music.Hits() || music.Prepare(factory_list, M13EquipTrack, 4096U) ||
					(prepare && !music.Prepare(factory_list, M13EquipTrack, M13EquipLimit))) {
					passed = false;
					break;
				}
				if (prepare) {
					auto *star = CombatManager::Get_The_Star();
					auto *bag = star ? star->Get_Weapon_Bag() : nullptr;
					if (!bag) { passed = false; break; }
					const int count = bag->Get_Count(), selected = bag->Get_Index();
					unsigned models = 0, animations = 0, misses = 0;
					const bool ready = Prepare_M13_Equip_View(models, animations, misses, [](const char *name) {
						auto *clip = WW3DAssetManager::Get_Instance()->Create_Render_Obj(name);
						if (!clip) return false;
						clip->Release_Ref();
						return true;
					});
					printf("a31.equip_view cycle=%u models=%u animations=%u misses=%u\n",
						cycle, models, animations, misses);
					if (!ready || models != 2 || animations != 8 || misses ||
						bag != star->Get_Weapon_Bag() || count != bag->Get_Count() ||
						selected != bag->Get_Index()) { passed = false; break; }
				}
				unsigned single = 0, multi = 0, matched = 0;
				Visit_M13_Remarks({"MX0CON002"}, [&](int) { ++single; return true; });
				if ((strcmp(troop_order, "AB") && strcmp(troop_order, "BA")) ||
					Prepare_M13_Troop_Voices(bank, factory_list, 11, [] { return true; }) ||
					Prepare_M13_Troop_Voices(bank, factory_list, M13TroopBudget, [] { return false; }) ||
					(prepare && Prepare_M13_Troop_Voices(bank, factory_list, M13TroopBudget, [] { return true; }) <= 6)) {
					passed = false;
					break;
				}
				// Both participants of this scripted exchange must resolve via
				// the mounted language, without creating a playback request.
				Visit_M13_Remarks({"MX0CON002"}, [&](int id) {
					++multi;
					const char *name = M13_Remark_Member(id);
					if (name && bank.Contains(name)) ++matched;
					return true;
				}, true);
				printf("a31.engineer_remarks cycle=%u single=%u multi=%u prepared=%u\n",
					cycle, single, multi, matched);
				if (single || multi != 2 || matched != (prepare ? 2U : 0U) || bank.Hits()) {
					passed = false;
					break;
				}
			}
			if (m13_intro_smoke && byte_order) {
				const bool use_bytes = cycle == (!strcmp(byte_order, "BA") ? 1U : 2U);
				if (voice_order || (strcmp(byte_order, "AB") && strcmp(byte_order, "BA")) ||
					!audio.Check_Opening_Lifetime() ||
					!audio.Measure_Opening_Voices(true, use_bytes ? &audio_factory.opening : nullptr)) {
					passed = false;
					break;
				}
			} else if (m13_intro_smoke && voice_order &&
				!audio.Measure_Opening_Voices(cycle == (!strcmp(voice_order, "BA") ? 1U : 2U))) {
				passed = false;
				break;
			}
			if (getenv("A31_HOST_HUD_PICTURES") && !Check_Hud_Pictures(level_mix)) passed = false;
			const char *foresight_megabytes = getenv("A31_HOST_SOUND_AHEAD");
			if (foresight_megabytes) {
				auto &foresight = audio_factory.foresight;
				foresight.Clear();
				foresight.ahead.Set_Budget(size_t(atoi(foresight_megabytes)) << 20);
				if (const char *decoded = getenv("A31_HOST_DECODED_SOUNDS"))
					Renegade_Miles_Begin_Pcm_Cache(size_t(atoi(decoded)) << 20);
				DynamicVectorClass<StringClass> members;
				if (level_factory && level_factory->Build_Filename_List(members)) for (int i = 0; i < members.Count(); ++i) {
					const char *member = members[i];
					if (strlen(member) < 4 || stricmp(member + strlen(member) - 4, ".txt")) continue;
					FileClass *file = level_factory->Get_File(member);
					if (!file) continue;
					std::string text;
					if (file->Open() && file->Size() > 0) {
						text.resize(file->Size());
						if (file->Read(&text[0], int(text.size())) != int(text.size())) text.clear();
						file->Close();
					}
					level_factory->Return_File(file);
					foresight.plan.Add_Script(text);
				}
				foresight.plan.Set_Mission(level_mix);
				if (tutorial_probe) For_Each_Tutorial_Preset([&foresight](int id) { foresight.plan.Add_Object(id); });
				if (getenv("A31_HOST_FIRST_USE")) A35FirstUseRecorder::Get().For_Each_Sound(
					[&foresight](const char *name) { foresight.plan.Add_Noted(name); });
				foresight.Begin_Level(factory_list);
				if (getenv("A31_HOST_SOUND_PLAN")) for (const auto &sound : foresight.plan.Sounds()) {
					FileClass *file = factory_list.Get_File(sound.name.c_str());
					const int size = file && file->Is_Available() && file->Open(FileClass::READ) ? file->Size() : -1;
					if (file) { if (size >= 0) file->Close(); factory_list.Return_File(file); }
					printf("a31.sound_plan group=%s positional=%d bytes=%d name=%s\n",
						A35LevelSoundPlan::Group_Name(sound.group), sound.positional, size, sound.name.c_str());
				}
				const unsigned ready = foresight.Prepare(factory_list, [] { return true; });
				printf("a31.sound_ahead cycle=%u planned=%u ready=%u bytes=%zu\n", cycle,
					foresight.ahead.Stats().planned, ready, foresight.ahead.Stats().bytes);
			}
			// 1 prepares the first audio update as the console does, 0 only counts.
			if (const char *start_sounds = getenv("A31_HOST_START_SOUNDS")) {
				Vector3 position(0.0f, 0.0f, 0.0f);
				SoldierGameObj *star = CombatManager::Get_The_Star();
				if (star) star->Get_Position(&position);
				A35StartSounds sounds;
				if (atoi(start_sounds)) {
					A35_Release_Previous_Level_Sounds();
					if (star) sounds = A35_Prepare_Start_Sounds(position);
				}
				printf("a31.start_sounds cycle=%u star=%d audible=%u decoded=%u present=%u left=%u bytes=%zu\n", cycle,
					star != nullptr, sounds.audible, sounds.decoded, sounds.present, sounds.left, sounds.retained_bytes);
			}
			// The sounds of the level arrive as on the console.
			if (const char *index = getenv("A31_HOST_SOUND_ARRIVE")) {
				Renegade_Sound_Index_Open(index);
				Renegade_Sound_Index_Add_Archive(Renegade_Resolve_Path(roots, kAlwaysArchive, RENEGADE_PATH_READ).physical);
				Renegade_Sound_Index_Add_Archive(Renegade_Resolve_Path(roots, level_archive, RENEGADE_PATH_READ).physical);
				RenegadeSoundArrivalStats known;
				do {
					usleep(2000);
					Renegade_Sound_Arrivals_Get_Stats(&known);
				} while (known.index_scanning);
				printf("a31.sound_index cycle=%u entries=%u archives=%u bytes=%u\n", cycle,
					known.index_entries, known.index_archives, known.index_bytes);
				Renegade_Sound_Arrivals_Set_Mode(RENEGADE_SOUNDS_ARRIVE);
			}
			audio_factory.playing = true;
			audio_factory.archive_waves = 0;
			audio_factory.opened = 0;
			const char *wave_order = getenv("A31_HOST_WAVE_FIRST_USE");
			if (getenv("A31_HOST_VEHICLE_WAVES") && !stricmp(level_mix, "M03.mix")) {
				auto &waves = audio_factory.vehicles;
				if (waves.Prepare(factory_list, 11, [] { return true; }) ||
					waves.Prepare(factory_list, LevelWaveBudget, [] { return false; })) {
					passed = false;
					break;
				}
				const unsigned bytes = waves.Prepare(factory_list, LevelWaveBudget, [] { return true; });
				printf("a31.vehicle_waves cycle=%u bytes=%u count=%u\n", cycle, bytes, waves.Count());
				if (!bytes || bytes > LevelWaveBudget || waves.Count() > 4) {
					passed = false;
					break;
				}
			}
			if (getenv("A31_HOST_REPEAT_2D") && !audio.Measure_Repeat_2D(&audio_factory, audio_factory.requests, cycle)) {
				Print("repeat_2d_verified", false);
				passed = false;
				break;
			}
			if (wave_order && !audio.Measure_First_Use(cycle == (!strcmp(wave_order, "BA") ? 1U : 2U),
				audio_factory.requests)) {
				passed = false;
				break;
			}
#endif
			if (m01_intro_smoke) {
				HumanPhysClass *phys = CombatManager::Get_The_Star() != NULL ?
					CombatManager::Get_The_Star()->Peek_Human_Phys() : NULL;
				Vector3 before, after;
				if (phys != NULL) {
					phys->Get_Velocity(&before);
					phys->Jump_To_Point(phys->Get_Transform().Get_Translation());
					phys->Get_Velocity(&after);
				}
				const bool finite_jump = phys != NULL &&
					WWMath::Is_Valid_Float(after.X) && WWMath::Is_Valid_Float(after.Y) &&
					WWMath::Is_Valid_Float(after.Z) &&
					before.X == after.X && before.Y == after.Y && before.Z == after.Z;
				Print("m01_zero_distance_jump_preserves_velocity", finite_jump);
				if (!finite_jump) { passed = false; break; }
			}
			if (tt_soldier_smoke || tt_vehicle_smoke) {
				A31_Interactive_Run_Simulation_Frame();
				passed = CombatManager::Get_The_Star() &&
					(tt_vehicle_smoke ? Validate_TT_Vehicle_Runtime(CombatManager::Get_The_Star()->Get_Definition()) :
					Validate_TT_Soldier_Runtime(CombatManager::Get_The_Star()->Get_Definition()));
                if (tt_soldier_smoke) passed = Validate_TT_C4_Runtime(*CombatManager::Get_The_Star()) && passed;
				break;
			}
			int previous_star_id = 0, requested_side = PLAYERTYPE_GDI;
			auto select_practice_team = [&]() {
				DialogBaseClass *dialog = DialogMgrClass::Get_Active_Dialog();
				if (!passed || !skirmish_smoke || !dialog || dialog->Get_Dlg_ID() != IDD_MP_TEAM_SELECT) return;
				if (check_team_switch) {
					auto *star = CombatManager::Get_The_Star();
					if (!star) return;
					previous_star_id = star->Get_ID();
					requested_side = star->Get_Player_Type() == PLAYERTYPE_GDI ? PLAYERTYPE_NOD : PLAYERTYPE_GDI;
					printf("a31.practice_switch old=%d from=%d to=%d\n",
						previous_star_id, int(star->Get_Player_Type()), requested_side);
				}
				dialog->Add_Ref();
				auto press = [](int key) {
					A4_Frontend_Set_Test_WWUI_Key_State(key, true);
					A4_Frontend_Pump_WWUI_Key_Transitions();
					A4_Frontend_Set_Test_WWUI_Key_State(key, false);
					A4_Frontend_Pump_WWUI_Key_Transitions();
				};
				DialogControlClass *start = dialog->Get_Dlg_Item(IDC_STARTGAME);
				const bool ready = start && DialogMgrClass::Get_Focus() == start;
				const int target = requested_side == PLAYERTYPE_GDI ? IDC_TEAM_GDI_CHECK : IDC_TEAM_NOD_CHECK;
				if (check_team_switch) {
					for (int i = 0; i < 2 && !dialog->Is_Dlg_Button_Checked(target); ++i)
						press(requested_side == PLAYERTYPE_GDI ? VK_LEFT : VK_RIGHT);
				}
				const bool selected = !check_team_switch || dialog->Is_Dlg_Button_Checked(target);
				const bool focused = DialogMgrClass::Get_Focus() == start;
				press(VK_RETURN);
				const bool confirmed = ready && selected && focused && DialogMgrClass::Get_Active_Dialog() != dialog;
				dialog->Release_Ref();
				Print("practice_team_dialog_confirmed", confirmed);
				passed = passed && confirmed;
			};
			if (purchase_smoke) {
				A31_Interactive_Run_Simulation_Frame();
				select_practice_team();
				passed = passed && Validate_Original_Purchases();
				break;
			}
			const bool starting_weapon_revealed = EncyclopediaMgrClass::Is_Object_Revealed(
				EncyclopediaMgrClass::TYPE_WEAPON, 14);
			Print("fresh_m00_original_script_weapon_discovery", starting_weapon_revealed);
			if (strcmp(level_mix, "M00_Tutorial.mix") == 0 && !starting_weapon_revealed) {
				passed = false; break;
			}

			Stage(campaign_restart ? "campaign_death_restart" :
				practice_round ? "practice_original_round_transition" :
				practice_soak ? "practice_soak_3600_frame_loop" :
				campaign_handoff ? "campaign_handoff_600_frame_loop" :
				campaign_finale ? "campaign_finale_600_frame_loop" :
				campaign_resume ? "campaign_resume_600_frame_loop" : "hardware_equivalent_120_frame_loop");
			M13CinematicProbe cinematic_probe;
			unsigned previous_m03 = ~0U;
			bool m03_finished_alive = false;
			Vector3 m03_origin(0, 0, 0);
			bool m03_moved = false;
			float route_initial_distance = 0;
			unsigned arrival_route = 1;
			unsigned route_refills = 0;
			const bool follow_boat = arrivals_m03 && cycle == 2U;
			// Preserve the reference 16 ms route's trigger and save times.
			const auto route_frame = [](unsigned ms) {
				return (ms + HostReplayFrameMilliseconds - 1U) / HostReplayFrameMilliseconds;
			};
			const unsigned village_entry = route_frame(3840U);
			M03CannonProbe cannon_probe;
			M04SabotageProbe sabotage_probe;
			static M04MessHallProbe mess_probe;
			static M02RooftopProbe rooftop_probe;
			if (run_rooftop && cycle == 1) rooftop_probe = M02RooftopProbe{};
			if (rooftop_scene) rooftop_probe.scene = rooftop;
			if (run_rooftop && rooftop_cold) {
				rooftop_probe.cold = true;
				rooftop_probe.legacy = !strcmp(rooftop, "legacy");
			}
			if (run_rooftop && rooftop_archive && !rooftop_probe.Resume_Dam()) {
				passed = false;
				break;
			}
			M04RescueProbe rescue_probe;
			M05CathedralProbe cathedral_probe;
			static M05ReinforcementProbe drop_probe;
			static M06ChateauProbe chateau_probe;
			static M07EvacProbe evac_probe;
			static M08RaveshawProbe raveshaw_probe;
			static M09MobiusProbe mobius_probe;
			static M10BaseProbe m10_base_probe;
			static M11FinaleProbe m11_finale_probe;
			const unsigned m11_offset = m11_reload && cycle == 2 ? m11_finale_probe.saved_frame : 0U;
			const unsigned m10_offset = m10_reload && cycle == 2 ? m10_base_probe.saved_frame : 0U;
			const unsigned m09_offset = m09_reload && cycle == 2 ? mobius_probe.saved_frame : 0U;
			const unsigned m08_offset = m08_reload && cycle == 2 ? raveshaw_probe.saved_frame : 0U;
			const unsigned evac_offset = evac && campaign_resume && cycle == 2 ? evac_probe.saved_frame : 0U;
			M06ArrivalObserver arrival_observer(run_chateau && m06_escort);
			const unsigned m06_offset = m06_reload && cycle == 2 ? m06_save_frame : 0U;
			const bool test_cannon = cannon_mode && cycle == 2U;
			// Wait for the missile briefing to enable the racks before using them.
			M01DetentionProbe detention;
			detention.route = pen;
			detention.step = HostReplayFrameMilliseconds;
			const bool save_pen = run_pen && campaign_resume && cycle == 1;
			unsigned target_frames = run_pen ? (save_pen ? detention.SaveFrame() : detention.Frame(90000)) :
				run_rooftop ? 120U + 90000U / HostReplayFrameMilliseconds : run_m11_finale ?
				(save_m11_finale ? 60000U : 120000U - m11_offset) : run_m10_base ?
				(m10_reload ? 2000U - m10_offset : 30000U) : run_mobius ?
				(save_mobius ? 7200U : (m09_reload ? 20000U - m09_offset : 120000U)) : run_raveshaw ?
				(save_raveshaw ? (m08_midtro_save ? 3500U : 6600U) : 9000U - m08_offset) :
				run_evac ? (save_evac && !rope ? 1600U : 32000U - evac_offset) :
				run_chateau ? (m06_escort ? 37000U : save_chateau ? m06_save_frame : 17500U - m06_offset) :
				cathedral ? (town ? 14250U : cycle == 1 ? 4050U : 5000U) :
				watch_rescue ? (rescue_handoff ? 12050U : cycle == 1 ? 1850U : 10200U) :
				run_rescue && cycle == 2 ? 70000U / HostReplayFrameMilliseconds :
				sabotage && cycle == 1U && !strcmp(sabotage, "missile") ?
				210U + 10000U / HostReplayFrameMilliseconds :
				test_cannon ? (follow_boat ? 210000U : 36000U) / HostReplayFrameMilliseconds :
				follow_boat ? 150000U / HostReplayFrameMilliseconds :
				routes_m03 ? route_frame(9600U) :
				trace_m03 && cycle == 2U ?
				(32000U + HostReplayFrameMilliseconds - 1U) / HostReplayFrameMilliseconds :
				practice_soak ? (bot_economy ? 15000U : bot_multiple ? 7200U : 3600U) : practice_round ? (local_bots ? 1800U : 600U) :
				(campaign_resume || campaign_handoff || campaign_finale) ? 600U : m13_intro_smoke ? 5000U :
				m13_save_replay ? 600U :
				m01_save_replay ? 1800U :
				m01_intro_smoke ? 1800U : campaign_restart ? MemoryGrowthProbe::Frames() : 120U;
			/* Make each cycle's first-frame geometry a per-cycle measurement,
			** matching the Vita adapter's reset immediately before its loop. */
			RenegadeVitaRenderer::Reset_Statistics();
			unsigned complete_frames = 0;
			unsigned practice_round_restarts = 0;
			bool practice_round_armed = false;
			bool practice_win_screen_seen = false;
			bool practice_win_screen_valid = false;
			bool practice_win_screen_closed = false;
			bool death_seen = false;
			bool restarted = false;
			bool player_missing = false;
			bool first_frame_geometry = false;
			M07ResistanceProbe fighters{HostReplayFrameMilliseconds, resistance};
			if (resistance) target_frames = fighters.Frames(cycle);
			if (area) target_frames = secure.Frames(cycle);
			// Save at another moment, such as inside a cinematic or conversation.
			if (const char *frame = getenv("A31_HOST_SAVE_FRAME"); frame && campaign_resume && cycle == 1U)
				target_frames = strtoul(frame, nullptr, 10);
			if (const char *frames = getenv("A31_HOST_LOAD_FRAMES"); frames && fresh_process && cycle == 2U) {
				char *end = nullptr;
				const unsigned long count = strtoul(frames, &end, 10);
				if (!count || count > 36000 || *end) { passed = false; break; }
				target_frames = static_cast<unsigned>(count);
			}
			if (tutorial_probe) target_frames = tutorial.Frames();
			target_frames = g_damaged_save.Frames_To_Play(target_frames);
			for (; complete_frames < target_frames; ++complete_frames) {
				MemoryGrowthProbe::In_Play(cycle, complete_frames);
				A35FirstUseRecorder::Get().Playing(true);
				HostSharedFiles::Playing(true, complete_frames);
				if (tutorial_probe) tutorial.Step(complete_frames);
				if (complete_frames == 60U && getenv("A31_HOST_DRAW_ORDER"))
					Report_Campaign_Draw_Order(level_mix, atoi(getenv("A31_HOST_DRAW_ORDER")), getenv("A31_HOST_DRAW_TARGET"));
				if (complete_frames == 60U && getenv("A31_HOST_LIGHT_MAP_ALPHA")) Report_Light_Map_Alpha(level_mix);
				if (complete_frames == 60U && getenv("A31_HOST_EFFECTS")) Report_Campaign_Effects(level_mix);
				if (complete_frames == 60U && getenv("A31_HOST_HUD_PICTURES")) {
					// Which files does the first rain ask for on the game thread?
					WeatherMgrClass::Set_Wind(60.0f, 3.0f, 0.5f, 0.0f);
					WeatherMgrClass::Set_Precipitation(WeatherMgrClass::PRECIPITATION_RAIN, 0.75f, 0.0f);
					BackgroundMgrClass::Set_Lightning(1.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f);
				}
				if (complete_frames == 60U && getenv("A31_HOST_SHADOWS")) Report_Campaign_Shadows(level_mix);
				if (complete_frames == 60U && getenv("A31_HOST_LODS")) Report_LOD_Census(getenv("A31_HOST_LODS"));
				damage_probe.frame = complete_frames + 1U;
				if (signal_mode && !signals.Step(cycle, complete_frames, target_frames)) {
					passed = false;
					break;
				}
				if (const char *type = getenv("A31_HOST_SAVE_VEHICLE"); type && campaign_resume &&
						!CampaignResumeProbe::Vehicle_Step(type, cycle, complete_frames, target_frames)) {
					Print_Number("save_vehicle_failure_frame", complete_frames);
					passed = false;
					break;
				}
				if (area && !secure.Step(rooftop_probe, cycle, complete_frames)) {
					Print_Number("m02_secure_failure_frame", complete_frames);
					passed = false;
					break;
				}
				if (resistance && !fighters.Step(cycle, complete_frames)) {
					Print_Number("m07_rescue_failure_frame", complete_frames);
					passed = false;
					break;
				}
				if (run_pen && !detention.Step(cycle, complete_frames)) {
					Print_Number("m01_pen_failure_frame", complete_frames);
					passed = false;
					break;
				}
				if (mess && !mess_probe.Step(cycle, complete_frames)) {
					Print_Number("m04_mess_failure_frame", complete_frames);
					passed = false;
					break;
				}
				if (drops && ((cycle == 1 && complete_frames == 5 && !drop_probe.Trigger()) ||
						(cycle == 2 && !complete_frames && !drop_probe.Restored()))) {
					passed = false;
					break;
				}
				if (radio_sam && complete_frames == 60U && !cannon_probe.Radio(cycle, atoi(radio_sam))) {
					Print("m03_radio_matched", false);
					passed = false;
					break;
				}
				if (run_rooftop && ((rooftop_reload && cycle == 2 && !complete_frames &&
					!rooftop_probe.At_Checkpoint()) || !rooftop_probe.Step(complete_frames))) {
					Print_Number("m02_failure_frame", complete_frames);
					passed = false;
					break;
				}
				if (run_m11_finale && ((m11_offset && !complete_frames && !m11_finale_probe.Checkpoint(false)) ||
					!m11_finale_probe.Step(m11_offset + complete_frames, damage_probe.attacker_id, HostReplayFrameMilliseconds))) {
					Print_Number("m11_failure_frame", m11_offset + complete_frames);
					passed = false;
					break;
				}
				if (save_m11_finale && m11_finale_probe.Ready_To_Save())
					target_frames = complete_frames + 1U;
				if (run_m10_base && ((m10_offset && !complete_frames && !m10_base_probe.Checkpoint(false)) ||
					!m10_base_probe.Step(m10_offset + complete_frames, damage_probe.attacker_id))) {
					Print_Number("m10_failure_frame", m10_offset + complete_frames);
					passed = false;
					break;
				}
				if (run_mobius && ((m09_offset && !complete_frames && !mobius_probe.Checkpoint(false)) ||
					!mobius_probe.Step(m09_offset + complete_frames, damage_probe.attacker_id))) {
					Print_Number("m09_failure_frame", m09_offset + complete_frames);
					passed = false;
					break;
				}
				if (run_raveshaw && ((m08_offset && !complete_frames &&
					!raveshaw_probe.Checkpoint(m08_boss_save, false)) ||
					!raveshaw_probe.Step(m08_offset + complete_frames, damage_probe.attacker_id))) {
					Print_Number("m08_failure_frame", m08_offset + complete_frames);
					passed = false;
					break;
				}
				if (run_evac && ((evac_offset && !complete_frames && !evac_probe.Checkpoint(rope)) ||
					!evac_probe.Step(evac_offset + complete_frames, damage_probe.attacker_id))) {
					Print_Number("m07_failure_frame", complete_frames + evac_offset);
					passed = false;
					break;
				}
				if (m06_appearance && save_chateau && !chateau_probe.appearance &&
					chateau_probe.Status(604) == ObjectiveManager::STATUS_IS_PENDING) {
					chateau_probe.appearance = complete_frames;
					m06_save_frame = target_frames = complete_frames + 1U;
				}
				if (run_chateau && ((m06_offset && !complete_frames && !chateau_probe.Checkpoint(false, lab_save)) ||
					(m06_appearance && cycle == 2 && !chateau_probe.Check_Clearance(complete_frames, damage_probe.attacker_id)) ||
					!chateau_probe.Step(complete_frames + m06_offset, damage_probe.attacker_id, m06_escort))) {
					Print_Number("m06_failure_frame", complete_frames);
					passed = false;
					break;
				}
				const bool second_phase = rescue_handoff && complete_frames >= 1850U;
				if ((defend_rescue || drops) && !rescue_probe.Return_Fire(damage_probe.attacker_id)) {
					Print_Number(drops ? "m05_return_fire_failure_frame" : "m04_return_fire_failure_frame", complete_frames);
					passed = false;
					break;
				}
				if (cathedral && !cathedral_probe.Step(cycle, complete_frames, town)) {
					Print_Number("m05_failure_frame", complete_frames);
					passed = false;
					break;
				}
				if (run_rescue && !rescue_probe.Step(second_phase ? 2 : cycle,
					second_phase ? complete_frames - 1850U : complete_frames,
					rescue_handoff ? (second_phase ? 10200U : 1850U) : target_frames, rescue_chain)) {
					Print_Number("m04_rescue_failure_frame", complete_frames);
					passed = false;
					break;
				}
				if (sabotage && !sabotage_probe.Step(cycle, complete_frames, target_frames, sabotage)) {
					Print_Number("m04_sabotage_failure_frame", complete_frames);
					passed = false;
					break;
				}
				// Isolate navigation from stationary player deaths after reload.
				// Never applied to the cycle that writes the checkpoint.
				if ((follow_boat || test_cannon) && getenv("A31_HOST_M03_ROUTE_REFILL")) {
					auto *player = CombatManager::Get_The_Star();
					auto *defense = player ? player->Get_Defense_Object() : nullptr;
					if (defense && defense->Get_Health() > 0 && defense->Get_Health() < defense->Get_Health_Max()) {
						defense->Set_Health(defense->Get_Health_Max());
						++route_refills;
					}
				}
				// Save with one second left on the original two-second Orca timer.
				const bool hit_cannon = save_strike ?
					cycle == 1U && complete_frames + 1000U / HostReplayFrameMilliseconds == target_frames :
					test_cannon && !follow_boat && complete_frames == 60U;
				if (hit_cannon && !cannon_probe.Trigger(direct_cannon)) {
					Print("m03_cannon_target_found", false);
					passed = false;
					break;
				}
				if (routes_m03 && !follow_boat && complete_frames == village_entry && !Enter_M03_Route_Zone(cycle)) {
					Print("m03_route_zone_found", false);
					passed = false;
					break;
				}
				if (move_m03 && cycle == 2U) {
					extern void A31_Host_Set_Left_Stick(unsigned char, unsigned char);
					const unsigned elapsed = complete_frames * HostReplayFrameMilliseconds;
					// Strafe through the exposed beach briefing, then release.
					const unsigned phase = elapsed % 4000U;
					A31_Host_Set_Left_Stick(elapsed >= 24000U ? 128 :
						(phase < 2000U ? 255 : 0), 128);
					auto *player = CombatManager::Get_The_Star();
					if (player && player->Peek_Human_Phys() && !player->Is_Dead()) {
						Vector3 position;
						player->Get_Position(&position);
						if (!complete_frames) m03_origin = position;
						if (elapsed >= 2000U && elapsed < 2000U + HostReplayFrameMilliseconds) {
							const float distance = (position - m03_origin).Length();
							printf("a31.m03_strafe distance=%g\n", distance);
							m03_moved = distance > 1.0f;
						}
					}
				}
#if defined(RENEGADE_A35_ORIGINAL_WWAUDIO)
				HostAudioClockMilliseconds += HostReplayFrameMilliseconds;
#endif
				if (!m13_inventory && !m13_intro_smoke && !m01_intro_smoke)
					WW3D::Sync((complete_frames + 1U) * HostReplayFrameMilliseconds);
				const bool strafe_m11 = run_m11_finale && m11_finale_probe.Strafe_On_Second_Lift(
					m11_offset + complete_frames, HostReplayFrameMilliseconds);
				extern void A31_Host_Set_Left_Stick(unsigned char, unsigned char);
				if (strafe_m11) A31_Host_Set_Left_Stick(255, 128);
				A31_Interactive_Run_Simulation_Frame();
				if (watch_resume && !reported_terminal) {
					const auto state = A31_Interactive_Get_Mission_Completion_State();
					if (state.star_killed_observed || state.completion_observed) {
						reported_terminal = true;
						printf("a31.resume_terminal frame=%u completion=%d success=%d star_killed=%d\n",
							complete_frames + 1U, state.completion_observed,
							state.mission_succeeded, state.star_killed_observed);
					}
				}
				if (strafe_m11) A31_Host_Set_Left_Stick(128, 128);
				if (watch_rescue && !rescue_probe.Observe(complete_frames)) {
					Print_Number("m04_unexpected_outcome_frame", complete_frames);
					passed = false;
					break;
				}
				// Finish rendering the win frame and let the campaign consume it.
				if (save_evac && rope && evac_probe.rope_start)
					target_frames = evac_probe.rope_start + 45;
				if (save_rooftop && rooftop_probe.At_Checkpoint()) target_frames = complete_frames + 1U;
				// Checkpoint between the power plant and comm center. The first
				// gate's dialogue makes the absolute frame depend on replay timing.
				if (save_m10_base && m10_base_probe.power_plant && !m10_base_probe.comm_center &&
					m10_base_probe.Status(1001) == ObjectiveManager::STATUS_ACCOMPLISHED)
					target_frames = complete_frames + 1U;
				if (run_pen || run_rooftop || cathedral || run_chateau || run_evac || run_m10_base || run_m11_finale) {
					auto result = A31_Interactive_Get_Mission_Completion_State();
					// M10's probe observes the original completion at the start of the
					// following frame. Do not stop on the win frame before it can record
					// that result; failures still terminate immediately.
					if (result.star_killed_observed ||
						(result.completion_observed && (!run_m10_base || m10_base_probe.victory) &&
							(!run_m11_finale || m11_finale_probe.victory)))
						target_frames = complete_frames + 1U;
				}
				if (watch_rescue && rescue_probe.success) target_frames = complete_frames + 1U;
				if (test_cannon && !cannon_probe.Observe(complete_frames, direct_cannon, complete_frames + 1U == target_frames, follow_boat)) {
					Print("m03_cannon_withdrawal", false);
					passed = false;
					break;
				}
				if (follow_boat && arrival_route <= 2 && M03_Boat_Arrived(arrival_route, complete_frames)) {
					++arrival_route;
					if (test_cannon && arrival_route == 3 && !cannon_probe.Trigger(direct_cannon)) {
						Print("m03_cannon_target_found", false);
						passed = false;
						break;
					}
					if (arrival_route == 2 && !Enter_M03_Route_Zone(2)) {
						Print("m03_cannon_zone_available", false);
						passed = false;
						break;
					}
				}
				if (routes_m03 && !follow_boat && ((cycle == 2 && complete_frames + 1U == route_frame(256U)) ||
					complete_frames == village_entry || complete_frames == village_entry + 1U ||
					complete_frames + 1U == route_frame(4800U) || complete_frames + 1U == target_frames) &&
					!Check_M03_Route(complete_frames < village_entry ? 1U : cycle, complete_frames, route_initial_distance,
						complete_frames == village_entry, complete_frames + 1U == target_frames)) {
					Print("m03_route_order", false);
					passed = false;
					break;
				}
				if (gunboat_m03 && complete_frames == 299U && !Probe_M03_Gunboat(cycle)) {
					Print("m03_gunboat_order_preserved", false);
					passed = false;
					break;
				}
				if (campaign_auto && cycle == 1U && complete_frames == 0U) {
					passed = save_checkpoint();
					Print("campaign_autosave_written", passed);
					if (!passed) break;
				}
				if (campaign_restart && MemoryGrowthProbe::Due(complete_frames)) {
					MemoryGrowthProbe::Report("before_restart", cycle, complete_frames);
					// Drive the death notification without relying on enemy timing.
					SoldierGameObj *star = CombatManager::Get_The_Star();
					if (!star) { passed = false; break; }
					star->Set_Delete_Pending();
					if (!A31_Interactive_Get_Mission_Completion_State().star_killed_observed) {
						passed = false; break;
					}
					cGod::Star_Killed();
					auto *popup = DialogMgrClass::Get_Active_Dialog();
					if (!popup || popup->Get_Dlg_ID() != IDD_DEATH_OPTIONS || !combat_mode->Is_Suspended()) {
						passed = false; break;
					}
					popup->Add_Ref();
					popup->On_Command(IDC_DEATH_OPTION_RESTART, BN_CLICKED, 0);
					popup->Release_Ref();
					Print("campaign_restart_pending", cGod::Has_Pending_Restart());
					if (!combat_mode->Is_Active() || !cGod::Has_Pending_Restart()) {
						passed = false; break;
					}
					TimeManager::Set_Time_Scale(1.0f);
					cGod::Restart();
					auto *fresh = CombatManager::Get_The_Star();
					restarted = A35_Level_Load_Get_Failure() == A35_LOAD_NO_FAILURE &&
						!cGod::Has_Pending_Restart() && !stricmp(level_mix, The_Game()->Get_Map_Name()) &&
						cPlayerManager::Count() == 1 && fresh && !fresh->Is_Delete_Pending() &&
						fresh->Get_Defense_Object()->Get_Health() > 0 &&
						A31_Player_Bound(cNetwork::Get_My_Player_Object(), fresh, cNetwork::Get_My_Id());
					Print("campaign_restart_bound", restarted);
					if (!restarted) { passed = false; break; }
				}
				if (campaign_resume) {
					if (g_damaged_save.Seen_Enough(complete_frames)) break;
					// After a cold vehicle load, distinguish a later loss of the
					// vehicle in the simulation from a seat missing on arrival.
					if (cycle == 2U && saved_state.vehicle && !g_damaged_save.Is_Case() &&
						((complete_frames + 1U) % 120U == 0U || complete_frames + 1U == target_frames)) {
						auto *ride = GameObjManager::Find_PhysicalGameObj(saved_state.vehicle);
						auto *vehicle = ride ? ride->As_VehicleGameObj() : nullptr;
						auto *player = CombatManager::Get_The_Star();
						const bool seated = player && vehicle && player->Get_Vehicle() == vehicle &&
							player->Is_In_Vehicle() && vehicle->Contains_Occupant(player);
						printf("a31.resume_vehicle frame=%u present=%d health=%g seat=%d driver=%d control=%d\n",
							complete_frames + 1U, vehicle != nullptr,
							vehicle ? vehicle->Get_Defense_Object()->Get_Health() : 0.0f,
							seated ? vehicle->Find_Seat(player) : -1, seated && vehicle->Get_Driver() == player,
							player && player->Is_Control_Enabled());
					}
					if (trace_m03) {
						unsigned state = 0;
						for (int i = 0; i < ConversationMgrClass::Get_Active_Conversation_Count(); ++i) {
							auto *active = ConversationMgrClass::Peek_Active_Conversation_For_Diagnostics(i);
							if (!active) continue;
							switch (active->Get_Action_ID_For_Diagnostics()) {
							case 100039: state |= 1; break;
							case 100001: state |= 2; break;
							case 100012: state |= 4; break;
							}
						}
						for (int i = 0; i < ObjectiveManager::Get_Objective_Count(); ++i) {
							const auto *objective = ObjectiveManager::Get_Objective(i);
							if (objective && objective->ID == 1000) state |= 8;
							if (objective && objective->ID == 1001) state |= 16;
						}
						if (state != previous_m03) {
							if (state != m03_states[m03_index]) {
								if (complete_frames && m03_index < 4 && state == m03_states[m03_index + 1])
									++m03_index;
								else
									m03_ordered = false;
							}
							printf("a31.m03_intro cycle=%u frame=%u dialogue_mask=%u objective_mask=%u\n",
								cycle, complete_frames, state & 7U, state >> 3);
						}
						previous_m03 = state;
					}
					auto *star = CombatManager::Get_The_Star();
					const bool dead = star && (star->Is_Dead() || star->Is_Destroyed());
					if (trace_m03 && (!star || dead) && !m03_finished_alive)
						m03_ordered = false;
					if (trace_m03 && m03_index == 4 && star && !dead)
						m03_finished_alive = true;
					if ((dead && !death_seen) || (!star && !player_missing) ||
						(star && (complete_frames + 1U) % 150U == 0U)) {
						printf("a31.resume_player cycle=%u frame=%u present=%d dead=%d health=%g shield=%g\n",
							cycle, complete_frames + 1U, star != nullptr, dead,
							star ? star->Get_Defense_Object()->Get_Health() : 0.0f,
							star ? star->Get_Defense_Object()->Get_Shield_Strength() : 0.0f);
					}
					death_seen |= dead;
					player_missing |= !star;
				}
				if (skirmish_smoke && (!check_team_switch || complete_frames >= 120U)) select_practice_team();
				if (local_bots) bot_probe.Tick(local_bots, true);
				if (check_team_switch && (complete_frames == 121U || complete_frames == 240U ||
					complete_frames == 599U)) {
					bool retained = false;
					for (auto *n = GameObjManager::Get_Game_Obj_List()->Head(); n; n = n->Next())
						if (n->Data()->Get_ID() == previous_star_id) retained = true;
					auto *star = CombatManager::Get_The_Star();
					const bool switched = previous_star_id != 0 && !retained && star &&
						star->Get_ID() != previous_star_id && star->Get_Player_Type() == requested_side;
					printf("a31.practice_switch frame=%u old_present=%d current=%d switched=%d\n",
						complete_frames + 1U, int(retained), star ? star->Get_ID() : 0, int(switched));
					if (complete_frames == 599U && !switched) { passed = false; break; }
				}
				if (practice_round && !practice_round_armed && (!local_bots || complete_frames >= 660U) &&
					DialogMgrClass::Get_Active_Dialog() == NULL) {
					The_Game()->Set_Time_Remaining_Seconds(1.0f);
					The_Game()->Set_Intermission_Time_Seconds(1);
					practice_round_armed = true;
					Print("practice_round_short_limits_armed", true);
				}
				if (practice_round && !practice_win_screen_valid) {
					DialogBaseClass *dialog = DialogMgrClass::Get_Active_Dialog();
					if (dialog != NULL && dialog->Get_Dlg_ID() == IDD_CNC_WINSCREEN) {
						dialog->Add_Ref();
						auto *winner = static_cast<ListCtrlClass *>(
							dialog->Get_Dlg_Item(IDC_WIN1_LIST_CTRL));
						auto *loser = static_cast<ListCtrlClass *>(
							dialog->Get_Dlg_Item(IDC_LOSE1_LIST_CTRL));
						DialogControlClass *title = dialog->Get_Dlg_Item(IDC_TITLE_TEXT_1);
						DialogControlClass *reason = dialog->Get_Dlg_Item(IDC_TITLE_TEXT_2);
						DialogControlClass *winner_score =
							dialog->Get_Dlg_Item(IDC_WINNER_TEAM_SCORE_TEXT);
						DialogControlClass *loser_score =
							dialog->Get_Dlg_Item(IDC_LOSER_TEAM_SCORE_TEXT);
						DialogControlClass *next_map =
							dialog->Get_Dlg_Item(IDC_MENU_TEXT_NEXT_MAP);
						const int winner_entries = winner != NULL ? winner->Get_Entry_Count() : -1;
						const int loser_entries = loser != NULL ? loser->Get_Entry_Count() : -1;
						const bool text_ready = title != NULL && title->Get_Text()[0] != 0 &&
							reason != NULL && reason->Get_Text()[0] != 0 &&
							winner_score != NULL && winner_score->Get_Text()[0] != 0 &&
							loser_score != NULL && loser_score->Get_Text()[0] != 0 &&
							next_map != NULL && next_map->Get_Text()[0] != 0;
						practice_win_screen_seen = true;
						practice_win_screen_valid = winner != NULL && loser != NULL &&
							winner->Get_Column_Count() == 4 && loser->Get_Column_Count() == 4 &&
							winner_entries + loser_entries == cPlayerManager::Count() &&
							winner_entries + loser_entries == 1 + local_bots && text_ready;
						DialogMgrClass::On_Frame_Update();
						DialogMgrClass::Render();
						printf("a31.practice_win_screen winner_entries=%d loser_entries=%d valid=%s\n",
							winner_entries, loser_entries,
							practice_win_screen_valid ? "true" : "false");
						dialog->Release_Ref();
					}
				}
				if (practice_round && g_a4_host_harness_combat_mode.Process_Core_Restart_Request(
						rotate ? Commit_Round_Archive_Swap_After_Core_Shutdown : nullptr, &swap)) {
					++practice_round_restarts;
					DialogBaseClass *dialog = DialogMgrClass::Get_Active_Dialog();
					practice_win_screen_closed = practice_win_screen_seen &&
						(dialog == NULL || dialog->Get_Dlg_ID() != IDD_CNC_WINSCREEN);
					Print("practice_win_screen_closed", practice_win_screen_closed);
					auto *retained = cNetwork::Get_My_Player_Object();
					const bool detached = retained && retained->Get_Is_Active().Is_True() &&
						retained->Get_Is_In_Game().Is_True() && !retained->Get_GameObj() &&
						!CombatManager::Get_The_Star();
					Print("practice_round_detached", detached);
					if (!detached) { passed = false; break; }
					if (SaveLoadSystemClass::Has_Reported_Load_Failure() ||
						stricmp(The_Game()->Get_Map_Name(), round_map) != 0 ||
						(rotate && (round_factory || !level_factory || !level_factory->Is_Valid()))) {
						Print("practice_round_reload_failed", true);
						passed = false;
						break;
					}
					printf("a31.practice_round_restart frame=%u count=%u\n",
						complete_frames + 1U, practice_round_restarts);
					if (rotate) Print_Text("practice_new_map", The_Game()->Get_Map_Name());
					if (local_bots) {
						passed = bot_probe.Passed(true) && passed;
						bot_probe = MatchBotProbe();
					}
				}
				if (trace_practice_ai && complete_frames % 30U == 0U) {
					for (auto *node = GameObjManager::Get_Game_Obj_List()->Head(); node; node = node->Next()) {
						auto *obj = node->Data()->As_ScriptableGameObj();
						auto *soldier = obj ? obj->As_SoldierGameObj() : NULL;
						if (!soldier || !soldier->Peek_Human_Phys()) continue;
						const auto &scripts = soldier->Get_Observers();
						bool bot = false;
						for (int i = 0; i < scripts.Count(); ++i) {
							const char *name = scripts[i]->Get_Name();
							if (name && !strcmp(name, "MSK_Soldier")) bot = true;
						}
						if (!bot) continue;
						const Vector3 pos = soldier->Peek_Human_Phys()->Get_Position();
						auto *action = soldier->Get_Action();
						auto &params = action->Get_Parameters();
						auto *target = params.AttackObjectRef.Get_Ptr();
						auto *weapon = soldier->Get_Weapon();
						printf("a31.practice_ai cycle=%u frame=%u id=%d preset=%s team=%d pos=%.2f,%.2f,%.2f "
							"health=%.1f acting=%d action=%d priority=%d path=%d target=%d shots=%d\n",
							cycle, complete_frames + 1U, soldier->Get_ID(), soldier->Get_Definition().Get_Name(),
							soldier->Get_Player_Type(), pos.X, pos.Y, pos.Z,
							soldier->Get_Defense_Object()->Get_Health(), int(action->Is_Acting()),
							params.ActionID, params.Priority, params.WaypathID, target ? target->Get_ID() : 0,
							weapon ? weapon->Get_Total_Rounds_Fired() : 0);
					}
				}
				if (practice_soak && (complete_frames + 1U) % 600U == 0U) {
					const bool session_valid = The_Game() != NULL && The_Game()->Is_Skirmish() &&
						cPlayerManager::Count() == 1 + local_bots && cNetwork::Get_My_Player_Object() != NULL &&
						CombatManager::Get_The_Star() != NULL && CombatManager::Get_Scene() != NULL &&
						CombatManager::Get_Camera() != NULL;
					printf("a31.practice_soak_checkpoint frame=%u objects=%ld player_id=%d valid=%s\n",
						complete_frames + 1U, GameObjManager::Get_Game_Obj_List()->Get_Count(),
						CombatManager::Get_The_Star() != NULL ? CombatManager::Get_The_Star()->Get_ID() : 0,
						session_valid ? "true" : "false");
					if (!session_valid) { passed = false; break; }
				}
#if defined(RENEGADE_A35_ORIGINAL_WWAUDIO)
				RenegadeMilesRuntimeStats before_update = {};
				const bool first_update = complete_frames == 0U && getenv("A31_HOST_START_SOUNDS");
				if (first_update) Renegade_Miles_Get_Runtime_Stats(&before_update);
				audio.On_Frame_Update(HostReplayFrameMilliseconds);
				if (first_update) {
					RenegadeMilesRuntimeStats after_update = {};
					Renegade_Miles_Get_Runtime_Stats(&after_update);
					printf("a31.first_audio_update cycle=%u decodes=%u\n", cycle,
						after_update.pcm_decodes - before_update.pcm_decodes);
				}
				if (getenv("A31_HOST_SOUND_AHEAD")) audio_factory.foresight.Frame(factory_list);
				bool mixed = true;
				// Match the provider's bounded output blocks, including long replay steps.
				for (size_t offset = 0; offset < audio_mix.size() / 2U; ) {
					const size_t frames = std::min<size_t>(1024U, audio_mix.size() / 2U - offset);
					if (!Renegade_Miles_Mix_For_Test(audio_mix.data() + offset * 2U, frames)) {
						mixed = false;
						break;
					}
					offset += frames;
				}
				if (!mixed) {
					Print("host_original_audio_mix", false);
					passed = false;
					break;
				}
#endif
				if (m13_save_replay || m13_intro_smoke || m01_save_replay || m01_intro_smoke) {
					unsigned checked = 0;
					for (SLNode<BaseGameObj> *node = GameObjManager::Get_Game_Obj_List()->Head();
						node != NULL; node = node->Next()) {
						PhysicalGameObj *object = node->Data()->As_PhysicalGameObj();
						PhysClass *phys = object != NULL ? object->Peek_Physical_Object() : NULL;
						if (phys == NULL) continue;
						const Matrix3D &transform = phys->Get_Transform();
						Vector3 velocity(0.0f, 0.0f, 0.0f);
						MoveablePhysClass *moving = phys->As_MoveablePhysClass();
						if (moving != NULL) moving->Get_Velocity(&velocity);
						bool valid = velocity.Is_Valid();
						for (int row = 0; row < 3; ++row)
							for (int column = 0; column < 4; ++column)
								valid = valid && WWMath::Is_Valid_Float(transform[row][column]);
						if (!valid) {
							printf("a31.invalid_mission_physics map=%s frame=%u id=%d preset=%s\n",
								level_mix, complete_frames + 1U, object->Get_ID(), object->Get_Definition().Get_Name());
							passed = false;
							break;
						}
						++checked;
					}
					if (!passed) break;
					if (checkpoint && !checked) { passed = false; break; }
					if (complete_frames + 1U == target_frames)
						printf("a31.mission_physics_finite map=%s frames=%u final_objects=%u\n",
							level_mix, target_frames, checked);
				}
				if (m13_save_replay) {
					for (int id : {1500000055, 1500000059}) {
						ScriptableGameObj *obj = GameObjManager::Find_ScriptableGameObj(id);
						SoldierGameObj *soldier = obj != NULL ? obj->As_SoldierGameObj() : NULL;
						if (soldier == NULL || soldier->Peek_Human_Phys() == NULL) {
							printf("a31.m13_missing_engineer frame=%u id=%d\n", complete_frames + 1U, id);
							passed = false;
							break;
						}
						HumanPhysClass *phys = soldier->Peek_Human_Phys();
						Vector3 velocity;
						phys->Get_Velocity(&velocity);
						const Vector3 position = phys->Get_Position();
						if (!position.Is_Valid() || !velocity.Is_Valid()) {
							printf("a31.m13_first_invalid_engineer frame=%u id=%d pos=%.6f,%.6f,%.6f vel=%.6f,%.6f,%.6f\n",
								complete_frames + 1U, id, position.X, position.Y, position.Z,
								velocity.X, velocity.Y, velocity.Z);
							passed = false;
							break;
						}
						if (complete_frames + 1U == target_frames)
							printf("a31.m13_engineer_final id=%d pos=%.6f,%.6f,%.6f vel=%.6f,%.6f,%.6f\n",
								id, position.X, position.Y, position.Z,
								velocity.X, velocity.Y, velocity.Z);
					}
					if (!passed) break;
				}
				const A31InteractiveRenderTrace render_trace =
					A31_Interactive_Run_Render_Frame();
				if (m13_intro_smoke) cinematic_probe.Observe(complete_frames);
				if (complete_frames == 0U) {
					Print("interactive_scene_available", render_trace.scene_available);
					Print("interactive_camera_available", render_trace.camera_available);
					Print("interactive_star_available", render_trace.star_available);
					Print("interactive_pre_render_completed", render_trace.pre_render_completed);
					Print("interactive_combat_render_called", render_trace.combat_render_called);
					Print("interactive_post_render_completed", render_trace.post_render_completed);
					Print_Number("interactive_first_frame_meshes",
						static_cast<unsigned>(render_trace.mesh_submissions));
					Print_Number("interactive_first_frame_vertices",
						static_cast<unsigned>(render_trace.vertex_submissions));
					Print_Number("interactive_first_frame_triangles",
						static_cast<unsigned>(render_trace.triangle_submissions));
					Print_Number("interactive_first_frame_rejected",
						static_cast<unsigned>(render_trace.rejected_submissions));
					Print_Number("interactive_first_frame_unsupported",
						static_cast<unsigned>(render_trace.unsupported_submissions));
					Print_Number("interactive_static_objects",
						render_trace.static_object_count);
					Print_Number("interactive_dynamic_objects",
						render_trace.dynamic_object_count);
					Print_Number("interactive_static_lights",
						render_trace.static_light_count);
					Print_Number("interactive_visibility_table_size",
						render_trace.visibility_table_size);
					Print_Number("interactive_visibility_table_count",
						render_trace.visibility_table_count);
					first_frame_geometry = render_trace.mesh_submissions > 0U &&
						render_trace.vertex_submissions > 0U &&
						render_trace.triangle_submissions > 0U &&
						render_trace.rejected_submissions == 0U &&
						render_trace.unsupported_submissions == 0U;
				}
				if (!render_trace.end_render_completed ||
					!render_trace.post_render_completed) {
					Print("hardware_equivalent_render_frame", false);
					passed = false;
					break;
				}
			}
			Print_Number("hardware_equivalent_complete_frames", complete_frames);
			if (save_m11_finale) {
				m11_finale_probe.saved_frame = complete_frames;
				passed = passed && complete_frames == target_frames && m11_finale_probe.Checkpoint(true);
			} else if (run_m11_finale)
				passed = passed && m11_finale_probe.Passed(m11_offset + complete_frames);
			if (save_m10_base) {
				m10_base_probe.saved_frame = complete_frames;
				passed = passed && complete_frames == target_frames && m10_base_probe.Checkpoint(true);
			} else if (run_m10_base)
				passed = passed && m10_base_probe.Passed(m10_offset + complete_frames);
			if (save_mobius) {
				mobius_probe.saved_frame = complete_frames;
				passed = passed && complete_frames == target_frames && mobius_probe.Checkpoint(true);
			} else if (run_mobius)
				passed = passed && mobius_probe.Passed(m09_offset + complete_frames);
			if (save_raveshaw) {
				raveshaw_probe.saved_frame = complete_frames;
				passed = passed && complete_frames == target_frames &&
					raveshaw_probe.Checkpoint(m08_boss_save, true);
			} else if (run_raveshaw)
				passed = passed && raveshaw_probe.Passed(m08_offset + complete_frames);
			if (save_evac) {
				if (rope && CombatManager::Get_The_Star())
					CombatManager::Get_The_Star()->Remove_Observer(&damage_probe);
				damage_probe.attacker_id = 0;
				evac_probe.saved_frame = complete_frames;
				passed = passed && complete_frames == target_frames && evac_probe.Checkpoint(rope);
			} else if (run_evac) passed = passed && evac_probe.Passed(complete_frames + evac_offset);
			if (run_chateau) passed = passed && (save_chateau ?
				(!m06_appearance || chateau_probe.appearance) && complete_frames == m06_save_frame &&
				chateau_probe.Checkpoint(true, lab_save) :
				(!m06_appearance || chateau_probe.clearance_checked) && chateau_probe.Passed());
			if (drops) {
				auto *player = CombatManager::Get_The_Star();
				if (player) player->Remove_Observer(&damage_probe);
				damage_probe.attacker_id = 0;
				passed = passed && player && !player->Is_Dead() && !death_seen &&
					complete_frames == target_frames && drop_probe.Check(cycle, HostReplayFrameMilliseconds);
			}
			if (cathedral) {
				auto result = A31_Interactive_Get_Mission_Completion_State();
				const int contact = cathedral_probe.Status(504), battle = cathedral_probe.Status(506);
				printf("a31.cathedral_end cycle=%u frames=%u contact=%d battle=%d success=%d killed=%d\n",
					cycle, complete_frames, contact, battle, result.mission_succeeded, result.star_killed_observed);
				const bool expect_win = town || cycle == 2;
				passed = passed && !result.star_killed_observed && result.completion_observed == expect_win &&
					cathedral_probe.Rescued() && (!town || cathedral_probe.TownComplete()) &&
					(!expect_win ? contact == ObjectiveManager::STATUS_IS_PENDING && battle == -1 &&
					cathedral_probe.Find("M05_Cathedral_Apache") != nullptr :
					result.mission_succeeded && contact == ObjectiveManager::STATUS_ACCOMPLISHED &&
					battle == ObjectiveManager::STATUS_ACCOMPLISHED);
			}
			if (watch_rescue) {
				const auto result = A31_Interactive_Get_Mission_Completion_State();
				printf("a31.m04_result cycle=%u observed=%d success=%d killed=%d\n", cycle,
					result.completion_observed, result.mission_succeeded, result.star_killed_observed);
				const bool expected = rescue_handoff || cycle == 2;
				passed = passed && !result.star_killed_observed && result.completion_observed == expected &&
					result.mission_succeeded == expected && rescue_probe.success == expected;
			}
			if (sabotage) {
				extern void A31_Host_Set_Left_Stick(unsigned char, unsigned char);
				A31_Host_Set_Left_Stick(128, 128);
				auto *player = CombatManager::Get_The_Star();
				passed = passed && player && !player->Is_Dead() && !player->Is_Destroyed();
			}
			if (test_cannon) Print_Number("m03_cannon_health_refills", route_refills);
			if (follow_boat) {
				Print_Number("m03_route_health_refills", route_refills);
				Print("m03_both_arrivals", arrival_route == 3);
				passed = passed && arrival_route == 3;
			}
			if (campaign_restart) {
				MemoryGrowthProbe::Report("after_restarts", cycle, complete_frames);
				passed = passed && restarted && combat_mode->Is_Active();
			}
			if (skirmish_smoke) {
				int soldiers = 0;
				int controllers = 0;
				for (SLNode<BaseGameObj> *node = GameObjManager::Get_Game_Obj_List()->Head();
						node; node = node->Next()) {
					ScriptableGameObj *obj = node->Data()->As_ScriptableGameObj();
					if (!obj) continue;
					const GameObjObserverList &observers = obj->Get_Observers();
					for (int i = 0; i < observers.Count(); ++i) {
						const char *name = observers[i]->Get_Name();
						if (name && strcmp(name, "MSK_Soldier") == 0) ++soldiers;
						if (name && strcmp(name, "MSK_Controller") == 0) ++controllers;
					}
				}
				Print_Number("practice_soldier_scripts", soldiers);
				Print_Number("practice_controllers", controllers);
				// The Practice controller triggers 14 spawners on Skirmish00.
				// Standard multiplayer maps such as City ship without it.
				if (!stricmp(round_map, "Skirmish00.mix") || controllers > 0)
					passed = passed && soldiers > 0;
				if (rotate) passed = passed && (!stricmp(round_map, "Skirmish00.mix") ?
					controllers == 1 : controllers == 0 && soldiers == 0);
				for (int team : {PLAYERTYPE_GDI, PLAYERTYPE_NOD}) {
					auto *base = BaseControllerClass::Find_Base(team);
					const bool ready = base && base->Find_Building(BuildingConstants::TYPE_VEHICLE_FACTORY);
					printf("a31.practice_base team=%d vehicle_factory=%d\n", team, ready);
					passed = passed && ready;
				}
			}
			if (local_bots) passed = bot_probe.Passed(true) && passed;
			if (practice_round) {
				Print_Number("practice_round_restarts", practice_round_restarts);
				Print("practice_win_screen_seen", practice_win_screen_seen);
				Print("practice_win_screen_valid", practice_win_screen_valid);
				const bool bound = A31_Player_Bound(cNetwork::Get_My_Player_Object(),
					CombatManager::Get_The_Star(), cNetwork::Get_My_Id());
				Print("practice_round_bound", bound);
				passed = passed && bound && practice_round_armed && practice_win_screen_seen &&
					practice_win_screen_valid && practice_win_screen_closed &&
					practice_round_restarts == 1U &&
					The_Game() != NULL && The_Game()->Is_Skirmish() &&
					CombatManager::Get_The_Star() != NULL && cPlayerManager::Count() == 1 + local_bots;
			}
#if defined(RENEGADE_A35_ORIGINAL_WWAUDIO)
			RenegadeMilesRuntimeStats audio_stats = {};
			Renegade_Miles_Get_Runtime_Stats(&audio_stats);
			if (effect_order && (m13_intro_smoke || m01_intro_smoke)) {
				auto &wave = audio_factory.effect_wave;
				const bool prepared = cycle == (!strcmp(effect_order, "BA") ? 1U : 2U);
				const char *name = m13_intro_smoke ? M13TankStart : M01AircraftBlast;
				const unsigned hits = wave.Hits();
				FileClass *image = wave.Get(name);
				FileClass *original = factory_list.Get_File(name);
				bool match = !prepared && !image && !hits && !wave.Bytes();
				if (prepared && image && original && original->Open(FileClass::READ) &&
					image->Open(FileClass::READ) && original->Size() == int(wave.Bytes()) &&
					image->Size() == original->Size()) {
					const int n = original->Size();
					std::vector<unsigned char> a(n), b(n);
					match = image->Read(a.data(), n) == n && original->Read(b.data(), n) == n && a == b;
				}
				if (image) audio_factory.Return_File(image);
				if (original) factory_list.Return_File(original);
				printf("a31.effect_wave cycle=%u name=%s requests=%u match=%d\n", cycle, name, hits, match);
				passed = passed && match && (prepared ? hits > 0 : hits == 0);
				wave.Clear();
			}
			if (getenv("A31_HOST_VEHICLE_WAVES") && !stricmp(level_mix, "M03.mix")) {
				auto &waves = audio_factory.vehicles;
				printf("a31.vehicle_waves cycle=%u hits=%u\n", cycle, waves.Hits());
				passed = passed && waves.Hits() > 0 && waves.Hits() <= waves.Count();
				waves.Clear();
				passed = passed && !waves.Count() && !waves.Hits();
			}
			printf("a31.host_audio starts=%u mixed_nonzero=%llu decode_failures=%u active_samples=%u manual_clock=%d\n",
				audio_stats.sample_start_successes,
				static_cast<unsigned long long>(audio_stats.mixed_nonzero_buffers),
				audio_stats.sample_file_load_failures + audio_stats.sample_3d_file_load_failures,
				audio_stats.active_samples, HostFixedSimulationClock ? 1 : 0);
			if (m13_intro_smoke || m13_save_replay || m01_intro_smoke || m01_save_replay)
				passed = passed && audio_stats.sample_start_successes > 0 && audio_stats.mixed_nonzero_buffers > 0;
#endif
			Print("hardware_equivalent_render_frame", complete_frames == target_frames);
			if (trace_m03) {
				const bool valid = m03_ordered && (cycle == 1U ?
					(m03_index >= 1 && m03_index <= 3) : m03_index == 4 && (!move_m03 || m03_moved));
				Print(cycle == 1U ? "m03_save_during_briefing" : "m03_briefing_restored_in_order", valid);
				passed = passed && valid;
			}
			Print("interactive_first_frame_geometry", first_frame_geometry);
			const bool campaign_player_outcome_valid = !campaign_resume ||
				CombatManager::Get_The_Star() != NULL || (death_seen && player_missing);
			if (campaign_resume)
				Print("campaign_resume_later_player_outcome_valid", campaign_player_outcome_valid);
			if (campaign_resume && cycle == 2U && getenv("A31_HOST_LOAD_FRAMES")) {
				auto *star = CombatManager::Get_The_Star();
				Print("campaign_resume_survived", star && !star->Is_Dead() && !star->Is_Destroyed() &&
					!death_seen && !player_missing);
			}
			passed = passed && complete_frames == target_frames && first_frame_geometry &&
				CombatManager::Get_Scene() != NULL &&
				CombatManager::Get_Camera() != NULL &&
				campaign_player_outcome_valid;
			if (run_pen) passed = detention.Check(save_pen) && passed;
			if (signal_mode && cycle == 1U) signals.Before_Save();
			if (signal_mode && cycle == 2U) passed = signals.Passed() && passed;
			if (passed && campaign_resume && !campaign_auto && cycle == 1U) {
				passed = (!mess || mess_probe.Checkpoint()) && save_checkpoint();
				if (passed && ::getenv("RENEGADE_HOST_MISSION_DIALOG_CONTROLS") != NULL) {
					HostFixedSimulationClock = false;
					passed = Host_Validate_Mission_Dialog_Controls();
					HostFixedSimulationClock = true;
				}
				Print("campaign_resume_written", passed);
			}
			if (run_rooftop) passed = (save_rooftop ? rooftop_probe.At_Checkpoint() : rooftop_probe.Passed()) && passed;
			if (passed && campaign_handoff && cycle == 1U) {
				passed = hand_off_mission();
				if (!passed) break;
			}
			if (passed && campaign_finale && cycle == 1U) {
				passed = finish_campaign();
				if (!passed) break;
			}
			if (m13_intro_smoke) {
				const bool intro_passed = cinematic_probe.Validate();
#if defined(RENEGADE_A35_ORIGINAL_WWAUDIO)
				if (audio_factory.opening.Bytes()) {
					printf("a31.voice_bytes cycle=%u bytes=%u requests=%u\n", cycle,
						audio_factory.opening.Bytes(), audio_factory.opening.Hits());
					passed = passed && audio_factory.opening.Hits() >= 30;
					audio_factory.opening.Clear();
				}
				if (getenv("A31_HOST_M13_TROOPS")) {
					auto &bank = audio_factory.troops;
					printf("a31.troop_bytes cycle=%u bytes=%u requests=%u\n", cycle, bank.Bytes(), bank.Hits());
					// Measure real requests before opening anything for this comparison.
					const bool prepared = cycle == (!strcmp(getenv("A31_HOST_M13_TROOPS"), "BA") ? 1U : 2U);
					if (prepared) passed = passed && bank.Hits() > 0 && bank.Bytes() <= M13TroopBudget;
					auto &music = audio_factory.equip_music;
					const unsigned requests = music.Hits(), bytes = music.Bytes();
					FileClass *header = audio_factory.Get_File(M13EquipTrack);
					FileClass *stream = audio_factory.Get_File(M13EquipTrack);
					FileClass *source = factory_list.Get_File(M13EquipTrack);
					const bool served = music.Hits() == requests + (prepared ? 2U : 0U);
					music.Clear(); // Both cursors must survive cache retirement.
					bool match = false;
					if (source && header && stream && source->Open(FileClass::READ) &&
						header->Open(FileClass::READ) && stream->Open(FileClass::READ)) {
						const int n = source->Size();
						if (n > 4096 && unsigned(n) <= M13EquipLimit && header->Size() == n &&
							stream->Size() == n && bytes == (prepared ? unsigned(n) : 0U)) {
							std::vector<unsigned char> a(n), b(n), prefix(4096);
							match = source->Read(a.data(), n) == n && header->Read(prefix.data(), 4096) == 4096 &&
								stream->Read(b.data(), n) == n && a == b && !memcmp(a.data(), prefix.data(), 4096);
						}
					}
					if (source) factory_list.Return_File(source);
					if (header) audio_factory.Return_File(header);
					if (stream) audio_factory.Return_File(stream);
					printf("a31.equip_music cycle=%u bytes=%u requests=%u served=%d match=%d\n",
						cycle, bytes, requests, served, match);
					passed = passed && requests == (prepared ? 2U : 0U) && served && match;
					unsigned patrol = 0, identical = 0;
					Visit_M13_Remarks({"MX0_GDITROOPER4_060", "MX0_GDITROOPER2_056",
						"MX0_GDITROOPER1_057", "MX0_GDITROOPER4_054"}, [&](int id) {
						const char *name = M13_Remark_Member(id);
						if (!name) return false;
						++patrol;
						FileClass *copy = bank.Get(name);
						if (!copy) return !prepared;
						FileClass *original = factory_list.Get_File(name);
						if (original && original->Open(FileClass::READ) && copy->Open(FileClass::READ)) {
							const int size = original->Size();
							if (size >= 12 && size <= 32768 && copy->Size() == size) {
								std::vector<unsigned char> a(size), b(size);
								if (original->Read(a.data(), size) == size &&
									copy->Read(b.data(), size) == size && a == b) ++identical;
							}
						}
						if (original) factory_list.Return_File(original);
						audio_factory.Return_File(copy);
						return prepared;
					});
					printf("a31.patrol_remarks cycle=%u resolved=%u identical=%u\n", cycle, patrol, identical);
					passed = passed && patrol == 4 && identical == (prepared ? 4U : 0U);
					bank.Clear();
				}
#endif
				Print("m13_intro_scripted_actor_contract", intro_passed);
				passed = passed && intro_passed;
			}
			if (passed && m13_inventory) {
				Dump_M13_Linked_Scripts();
				Dump_M13_Runtime_Inventory();
				const bool presets_ready = Dump_M13_Cinematic_Preset_Definitions();
				const bool w3d_ready = Dump_M13_W3D_Dependencies(*level_factory);
				passed = presets_ready && w3d_ready;
			}
			if (passed && m13_sam_damage_smoke) {
				if (m13_sam_prewarm_smoke) {
					struct WorldExplosionUse { int id; unsigned count; } uses[64] = {};
					unsigned use_count = 0;
					for (SLNode<BaseGameObj> *node =
						GameObjManager::Get_Game_Obj_List()->Head(); node != NULL;
						node = node->Next()) {
						PhysicalGameObj *physical =
							node->Data()->As_PhysicalGameObj();
						if (physical == NULL) continue;
						const int id = physical->Get_Definition().Get_Killed_Explosion_ID();
						if (id <= 0) continue;
						unsigned index = 0;
						for (; index < use_count && uses[index].id != id; ++index) {}
						if (index == use_count) {
							if (use_count == 64U) { passed = false; break; }
							uses[use_count++] = {id, 0U};
							DefinitionClass *explosion =
								DefinitionMgrClass::Find_Definition(id, false);
							printf("a31.m13_world_explosion_id=%d preset=%s explosion=%s\n",
								id, physical->Get_Definition().Get_Name(),
								explosion != NULL ? explosion->Get_Name() : "(missing)");
						}
						++uses[index].count;
					}
					printf("a31.m13_world_explosion_unique=%u\n", use_count);
					for (unsigned index = 0; index < use_count; ++index) {
						printf("a31.m13_world_explosion_count_id=%d count=%u\n",
							uses[index].id, uses[index].count);
						DefinitionClass *definition = DefinitionMgrClass::Find_Definition(
							uses[index].id, false);
						const bool ready = Prepare_Explosion_Choice_For_Smoke(
							definition, definition != NULL ? definition->Get_Name() :
								"(missing)", 0U);
						printf("a31.m13_world_explosion_ready_id=%d ready=%d\n",
							uses[index].id, ready ? 1 : 0);
						if (!ready) passed = false;
					}
					const char *const names[] = {
						"Explosion_SAM_Site",
						"Rocket Launcher Explosion Twiddler",
						"Ground Explosions Twiddler",
						"Air Explosions Twiddler"
					};
					bool all_prepared = true;
					for (const char *name : names) {
						if (!Prepare_Explosion_Choice_For_Smoke(
							DefinitionMgrClass::Find_Named_Definition(name, false),
							name, 0U)) all_prepared = false;
					}
					passed = passed && all_prepared;
					const char *const intro_models[] = {
						"X00_MTank_traj", "X00_Humvee_Traj", "X00_apc_Traj",
						"X00_GDI_Troops", "X00_Havoc_Traj", "X00_Trnspt_traj",
						"X00_Rope", "X00_Ltank_traj", "X00_NOD_Troops",
						"X00_Scorpion", "X00_ROC2_traj", "X00_ENG1_traj",
						"X00_ENG2_traj"
					};
					for (const char *name : intro_models) {
						RenderObjClass *object = WW3DAssetManager::Get_Instance()->Create_Render_Obj(name);
						printf("a31.m13_intro_model=%s ready=%d\n", name, object != NULL ? 1 : 0);
						if (object != NULL) object->Release_Ref();
						else passed = false;
					}
					const char *const intro_animations[] = {
						"X00_MTank_traj.X00_MTank_traj",
						"v_gdi_medtnk.x00_Mtank_anim",
						"X00_Humvee_Traj.X00_Humvee_Traj",
						"X00_apc_Traj.X00_apc_Traj",
						"X00_GDI_Troops.X00_GDI_Troops",
						"S_A_Human.H_A_x00_walk_01",
						"S_A_Human.H_A_X00_WALK_04",
						"S_A_Human.H_A_X00_Walk_02",
						"X00_Havoc_Traj.X00_Havoc_Traj",
						"S_A_Human.H_A_X00_Havoc",
						"X00_Trnspt_traj.X00_Trnspt_traj",
						"V_GDI_Trnspt.X00_Trnspt_anim",
						"X00_Rope.X00_Rope",
						"X00_Ltank_traj.X00_Ltank_traj",
						"V_Nod_Ltank.X00_Ltank_Anim",
						"X00_NOD_Troops.X00_NOD_Troops",
						"X00_Scorpion.X00_Scorpion",
						"X00_ROC2_traj.X00_ROC2_traj",
						"S_A_Human.H_A_X00_ROC2",
						"X00_ENG1_traj.X00_ENG1_traj",
						"S_A_Human.H_A_X00_ENG1",
						"X00_ENG2_traj.X00_ENG2_traj",
						"S_A_Human.H_A_X00_ENG2"
					};
					for (const char *name : intro_animations) {
						HAnimClass *animation = WW3DAssetManager::Get_Instance()->Get_HAnim(name);
						const int frames = animation != NULL ? animation->Get_Num_Frames() : 0;
						printf("a31.m13_intro_animation=%s frames=%d\n", name, frames);
						if (animation != NULL) animation->Release_Ref();
						if (frames <= 0) passed = false;
					}
					struct IntroAttachment {
						const char *model;
						const char *bone;
					};
					const IntroAttachment attachments[] = {
						{"X00_Havoc_Traj", "BN_Havoc"},
						{"X00_ENG1_traj", "BN_ENGINEER_1"},
						{"X00_ENG2_traj", "BN_ENGINEER_2"}
					};
					for (const IntroAttachment &attachment : attachments) {
						RenderObjClass *object = WW3DAssetManager::Get_Instance()->Create_Render_Obj(attachment.model);
						const int bone = object != NULL ? object->Get_Bone_Index(attachment.bone) : -1;
						printf("a31.m13_intro_attachment=%s bone=%s index=%d\n",
							attachment.model, attachment.bone, bone);
						if (object != NULL) object->Release_Ref();
						if (bone < 0) passed = false;
					}
					RenderObjClass *trajectory = WW3DAssetManager::Get_Instance()->Create_Render_Obj("X00_Havoc_Traj");
					HAnimClass *rappel = WW3DAssetManager::Get_Instance()->Get_HAnim("X00_Havoc_Traj.X00_Havoc_Traj");
					if (trajectory != NULL && rappel != NULL) {
						trajectory->Set_Animation(rappel, 0.0f);
						const Vector3 start = trajectory->Get_Bone_Transform("BN_Havoc").Get_Translation();
						trajectory->Set_Animation(rappel, 200.0f);
						const Vector3 end = trajectory->Get_Bone_Transform("BN_Havoc").Get_Translation();
						const float movement = (end - start).Length();
						printf("a31.m13_havoc_rappel_bone_movement=%.3f start_z=%.3f end_z=%.3f\n",
							movement, start.Z, end.Z);
						if (movement <= 0.1f) passed = false;
					} else {
						passed = false;
					}
					if (rappel != NULL) rappel->Release_Ref();
					if (trajectory != NULL) trajectory->Release_Ref();
				}
				if (!passed) break;
				const WarheadType steel = ArmorWarheadManager::Get_Warhead_Type("STEEL");
				for (int sam_id = 1500015; sam_id <= 1500016; ++sam_id) {
					ScriptableGameObj *object =
						GameObjManager::Find_ScriptableGameObj(sam_id);
					DamageableGameObj *sam = object != NULL ?
						object->As_DamageableGameObj() : NULL;
					if (sam == NULL) { passed = false; break; }
					printf("a31.m13_sam_damage_smoke_id=%d health_before=%.1f\n",
						sam_id, sam->Get_Defense_Object()->Get_Health());
					fflush(stdout);
					// Retail SAM bindings exempt player damage but protect against
					// unattributed/non-player damage until the controller disables
					// their modifier. Exercise the player destruction path here.
					SoldierGameObj *attacker = CombatManager::Get_The_Star();
					if (attacker == NULL) { passed = false; break; }
					OffenseObjectClass damage(50000.0f, steel, attacker);
					const bool profile_sam = cycle == 1U && sam_id ==
						(m13_sam_prewarm_smoke ? 1500015 : 1500016);
					if (profile_sam) {
						CALLGRIND_ZERO_STATS;
						CALLGRIND_START_INSTRUMENTATION;
					}
					const auto damage_start = std::chrono::steady_clock::now();
					sam->Apply_Damage(damage);
					const auto damage_end = std::chrono::steady_clock::now();
					if (profile_sam) {
						CALLGRIND_STOP_INSTRUMENTATION;
						CALLGRIND_DUMP_STATS_AT(m13_sam_prewarm_smoke ?
							"m13_first_sam_damage" : "m13_second_sam_damage");
					}
					printf("a31.m13_sam_damage_us_id=%d elapsed=%lld\n", sam_id,
						static_cast<long long>(std::chrono::duration_cast<
							std::chrono::microseconds>(damage_end - damage_start).count()));
					fflush(stdout);
					for (unsigned settle = 0U; settle < 2U; ++settle) {
						A31_Interactive_Run_Simulation_Frame();
						A31_Interactive_Run_Render_Frame();
					}
					object = GameObjManager::Find_ScriptableGameObj(sam_id);
					sam = object != NULL ? object->As_DamageableGameObj() : NULL;
					float remaining_health = sam != NULL ?
						sam->Get_Defense_Object()->Get_Health() : 0.0f;
					// The second retail SAM scales player damage to 10 percent
					// and accumulates damage across callbacks. One lethal offense
					// therefore does not destroy it. Keep a bounded player route
					// through those callbacks rather than bypassing the modifier.
					unsigned hits = 1U;
					while (remaining_health > 0.0f && hits < 16U) {
						sam->Apply_Damage(damage);
						++hits;
						for (unsigned settle = 0U; settle < 2U; ++settle) {
							A31_Interactive_Run_Simulation_Frame();
							A31_Interactive_Run_Render_Frame();
						}
						object = GameObjManager::Find_ScriptableGameObj(sam_id);
						sam = object != NULL ? object->As_DamageableGameObj() : NULL;
						remaining_health = sam != NULL ?
							sam->Get_Defense_Object()->Get_Health() : 0.0f;
					}
					printf("a31.m13_sam_damage_smoke_id=%d player_hits=%u\n", sam_id, hits);
					printf("a31.m13_sam_damage_smoke_id=%d health_after=%.1f\n",
						sam_id, remaining_health);
					if (remaining_health > 0.0f) { passed = false; break; }
				}
				Print("m13_sam_damage_smoke_completed", passed);
			}
		} while (false);

		Print("factory_chain_ready", always2_factory.Is_Valid() &&
			always_dbs_factory.Is_Valid() && always_factory.Is_Valid() &&
			level_factory && level_factory->Is_Valid());
		Print("combat_scene_owned", CombatManager::Get_Scene() != NULL);
		Print("original_camera_owned", CombatManager::Get_Camera() != NULL);
		Print("original_star_restored", CombatManager::Get_The_Star() != NULL);
		if (!remote_admission) Print("one_original_control_think_frame", passed);

			if (observe_campaign) A31_Interactive_End_Mission_Completion_Observation();
			if (stylemgr_initialized && session_ui) {
				DialogMgrClass::Flush_Dialogs();
				multiplayer_menu.Deactivate();
				GameModeManager::Safely_Deactivate();
				GameModeManager::Remove(&multiplayer_menu);
				RenegadeDialogMgrClass::Shutdown();
				ConsoleBox.Set_Exclusive(was_exclusive);
				stylemgr_initialized = false;
			}
			if (passed && combat_initialized) {
				Stage("original_native_settings");
				if (stylemgr_initialized) StyleMgrClass::Shutdown();
				stylemgr_initialized = false;
				const bool settings_valid = Validate_Original_Native_Settings();
				Print("original_settings_volume_and_unchanged_budgets", settings_valid);
				passed = passed && settings_valid;
			}
			Stage("teardown");
			/* Preserve the original Core_Shutdown dependency order for the direct
			 * M00 route: stop player respawn, free level-owned objects/assets, then
			 * release radar before Combat's process-level state. */
			if (level_loaded) {
				cGod::Exit();
				if (skirmish_smoke || remote_smoke) The_Game()->On_Game_End();
#if defined(RENEGADE_A35_ORIGINAL_WWAUDIO)
				{
					const auto &ahead = audio_factory.foresight.ahead.Stats();
					RenegadeMilesRuntimeStats decoded_sounds = {};
					Renegade_Miles_Get_Runtime_Stats(&decoded_sounds);
					printf("a31.decoded_sounds cycle=%u decodes=%u evicted=%u cached=%u bytes=%u\n", cycle,
						decoded_sounds.pcm_decodes, decoded_sounds.pcm_cache_evictions,
						decoded_sounds.pcm_cache_entries, decoded_sounds.pcm_cache_bytes);
					printf("a31.sound_reads cycle=%u on_game_thread=%u ahead read=%u used=%u overtaken=%u late=%u failed=%u evicted=%u peak_bytes=%zu unavailable=%u\n",
						cycle, audio_factory.archive_waves, ahead.read, ahead.used, ahead.overtaken, ahead.late,
						ahead.failed, ahead.evicted, ahead.peak_bytes, ahead.unavailable);
					RenegadeSoundArrivalStats arrivals;
					Renegade_Sound_Arrivals_Get_Stats(&arrivals);
					printf("a31.sound_arrivals cycle=%u opened_by_game_thread=%u described=%u unknown=%u waited=%u arrived=%u failed=%u replayed=%u\n",
						cycle, audio_factory.opened, arrivals.described, arrivals.unknown, arrivals.waited,
						arrivals.arrived, arrivals.failed, arrivals.replayed);
					Renegade_Sound_Arrivals_Set_Mode(RENEGADE_SOUNDS_READ_AT_ONCE);
					audio_factory.playing = false;
					audio_factory.foresight.Clear();
				}
#endif
				HostSharedFiles::Playing(false);
				play_loads.Report(level_mix);
				if (getenv("A31_HOST_FIRST_USE") && !Save_First_Use_List(cycle)) passed = false;
				CombatManager::Unload_Level();
				const int stale_spawners = SpawnManager::Get_Spawner_List().Count();
				Print_Number("spawners_after_unload", stale_spawners);
				passed = passed && stale_spawners == 0;
				level_loaded = false;
				g_damaged_save.Finish();
			}
			if (radar_initialized) RadarManager::Shutdown();
			if (session_initialized && !campaign_handoff_end_game_consumed) {
				/* This is the original GameInitMgrClass shutdown order.  In
				 * particular, the client-goodbye event must be registered before
				 * NetworkObjectMgr drains pending objects, and server-owned teams
				 * must leave before the next in-process campaign cycle. */
				cNetwork::Flush();
				cNetwork::Cleanup_Client();
				cNetwork::Cleanup_Server();
				cPlayerManager::Remove_All();
				cTeamManager::Remove_All();
				NetworkObjectMgrClass::Set_All_Delete_Pending();
				NetworkObjectMgrClass::Delete_Pending();
				cGod::Reset();
			}
			if (campaign_handoff_end_game_consumed)
			{
				// The explicit host scene unload entered EXITING after original
				// End_Game had already reset cGod. Return only that lifecycle state
				// to UNINITIALIZED. Reset does not clear LevelStartInventory.
				cGod::Reset();
				Print("campaign_handoff_duplicate_session_cleanup_skipped", true);
				Print("campaign_handoff_god_state_reset_after_host_unload", true);
			}
			if (combat_initialized) CombatManager::Shutdown();
			if (stylemgr_initialized) StyleMgrClass::Shutdown();
				if (campaign_initialized) {
					CampaignManager::Shutdown();
					EncyclopediaMgrClass::Shutdown();
					Print("campaign_catalog_shutdown",
						CampaignFlowDescriptions.Count() == 0);
				}
				if (translatedb_initialized) {
					if (global_conversations_initialized && !combat_initialized) {
						ConversationMgrClass::Shutdown();
					}
					global_conversations_initialized = false;
					TranslateDBClass::Shutdown();
					translatedb_initialized = false;
				}
		if (session_initialized) {
			/* GameInitMgr owns the matching SP data/transport shutdown.  Network
			 * one-time shutdown remains at the outer application lifecycle, as in
			 * the original shutdown ordering. */
			GameInitMgrClass::Shutdown();
			cNetwork::Onetime_Shutdown();
		}
		if (session_initialized && cServerFps::Get_Instance()) cServerFps::Destroy_Instance();
		if (input_initialized) Input::Shutdown();
	}

#if defined(RENEGADE_A35_ORIGINAL_WWAUDIO)
	RenegadeMilesRuntimeStats teardown_audio = {};
	Renegade_Miles_Get_Runtime_Stats(&teardown_audio);
	const bool audio_released = teardown_audio.allocated_samples == 0 && teardown_audio.active_streams == 0;
	Print("host_original_audio_handles_released", audio_released);
	passed = passed && audio_released;
#endif
	if (asset_manager != NULL) WW3DAssetManager::Delete_This();
	if (path_manager_initialized) PathMgrClass::Shutdown();
	if (math_initialized) WWMath::Shutdown();
	if (wwsaveload_initialized) WWSaveLoad::Shutdown();
	if (ww3d_initialized) WW3D::Shutdown();
	if (wwphys_initialized) WWPhys::Shutdown();
	if (campaign_restart || campaign_pilot) MemoryGrowthProbe::Report("session_end", cycle, 0U);
	_TheFileFactory = previous_read_factory;
	_TheWritingFileFactory = previous_write_factory;

	if (remote_smoke) {
		printf("A3.1 original remote %s: %s\n", remote_admission ? "admission probe (not gameplay)" :
			remote_server ? "server runtime" : "client runtime", passed ? "PASS" : "FAIL");
		return passed ? 0 : 1;
	}
	if (campaign_pilot && !save_after_goal) {
		printf("A3.1 original %s pilot runtime: %s\n", level_mix, passed ? "PASS" : "FAIL");
		if (passed && cycle < pilot_mission_count && stricmp(level_mix, "M11.mix")) return kNextSession;
		return passed ? 0 : 1;
	}
	// These stop before the first cycle writes its save, so there is no second.
	if (m06_collapse || getenv("A31_HOST_ASSET_CORPUS") || getenv("A31_HOST_EXPLOSION_REPEAT")) {
		printf("A3.1 original %s resource probe: %s\n", level_mix, passed ? "PASS" : "FAIL");
		return passed ? 0 : 1;
	}
	if (campaign_finale) {
		printf("A3.1 original M11 finale runtime: %s (single terminal cycle)\n",
			passed && cycle == 1U ? "PASS" : "FAIL");
		return passed && cycle == 1U ? 0 : 1;
	}
	if ((fresh_process && cycle == 1U) || save_after_goal) {
		passed = passed && (live_snapshot_written || write_resume_notes());
		Print("campaign_resume_fresh_process_written", passed);
		return passed ? 0 : 1;
	}
	// Load the same saved game a second time in one process.
	static bool loaded_again = false;
	if (passed && fresh_process && !loaded_again && getenv("A31_HOST_LOAD_AGAIN")) {
		loaded_again = true;
		interactive_cycle = 1U;
		Stage("campaign_resume_second_load");
		return kNextSession;
	}
	const unsigned sessions = campaign_restart ? MemoryGrowthProbe::Sessions() : 2U;
	if (passed && cycle < sessions) {
		Stage("start_equivalent_exit_and_second_cycle");
		return kNextSession;
	}
	printf("A3.1 original %s interactive runtime: %s (two in-process cycles)\n",
		level_mix, passed && cycle == sessions ? "PASS" : "FAIL");
	return passed && cycle == sessions ? 0 : 1;
}

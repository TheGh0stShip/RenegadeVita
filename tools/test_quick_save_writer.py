"""A quick save is written by a thread beside the game; it is complete or the old one stays."""
from pathlib import Path
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
STAGE = ROOT / 'staging'

HARNESS = r'''
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <pthread.h>
#include <string>
#include <sys/stat.h>
#include <unistd.h>
#include "renegade_file_factory.h"
#include "renegade_find_files.h"
#include "wwstring.h"
#define CHECK(x) do { if (!(x)) { fprintf(stderr, "line %d: %s\n", __LINE__, #x); abort(); } } while (0)

// Exercise the real menu decision with the real writer. Stop just before
// decoding a selected save, so the writer fixture can use simple byte patterns.
static int notices, inspected, accepted;
struct DlgMsgBox {
    static void DoDialog(const wchar_t *, const wchar_t *) { ++notices; }
};
struct SaveGameManager {
    static bool Is_Intact(const char *) { ++inspected; return true; }
};
static void Select(const char *name) {
    StringClass save_name(name, true);
@LOAD_GATE@
    ++accepted;
}
static int prompts;
static void RequestChange(const char *name) {
    StringClass filename(name, true);
@CHANGE_GATE@
    ++prompts;
}

static std::atomic<bool> hold(false);
static std::atomic<int> reports(0), good_reports(0);
static pthread_t game;
// The writer reports before it is done, so holding this holds the write.
static void Report(const char *, int bytes, unsigned long long, bool success, unsigned long long, unsigned long long, bool)
{
	++reports; if (success && bytes > 0) ++good_reports;
	while (hold.load() && !pthread_equal(pthread_self(), game)) usleep(500);
}
// Holds the thread INSIDE the write: half of the save is in the temporary file.
static std::atomic<bool> hold_inside(false), inside(false);
extern "C" size_t __real_fwrite(const void *data, size_t size, size_t count, FILE *stream);
extern "C" size_t __wrap_fwrite(const void *data, size_t size, size_t count, FILE *stream)
{
	if (!hold_inside.load() || pthread_equal(pthread_self(), game)) return __real_fwrite(data, size, count, stream);
	const size_t half = count / 2;
	if (__real_fwrite(data, size, half, stream) != half || fflush(stream) != 0) return 0;
	inside = true;
	while (hold_inside.load()) usleep(500);
	return half + __real_fwrite(static_cast<const char *>(data) + half * size, size, count - half, stream);
}
static RenegadeRootedFileFactoryClass *factory;

static bool Save(const char *name, char letter, int size, bool beside, bool abort_it = false)
{
	if (beside) Renegade_File_Factory_Write_Next_Beside_Play();
	FileClass *file = factory->Get_File(name);
	if (!file->Open(FileClass::WRITE)) { factory->Return_File(file); return false; }
	const std::string half(size / 2, letter);
	file->Write("head", 4); file->Write(half.data(), size / 2); file->Write(half.data(), size / 2);
	file->Seek(0, SEEK_SET); file->Write("HEAD", 4);	// as a chunk header is completed
	if (abort_it) file->Abort_Write();
	file->Close();
	const bool written = !file->Has_Write_Failed();
	factory->Return_File(file);
	return written;
}
static std::string Read(const char *name)
{
	FileClass *file = factory->Get_File(name);
	if (!file->Open(FileClass::READ)) { factory->Return_File(file); return "missing"; }
	std::string all(file->Size(), 0); CHECK(file->Read(&all[0], all.size()) == (int)all.size());
	file->Close(); factory->Return_File(file); return all;
}
static RenegadeSaveWriteState Wait()
{
	Renegade_File_Factory_Finish_Write();
	const RenegadeSaveWriteState state = Renegade_File_Factory_Poll_Write();
	CHECK(Renegade_File_Factory_Poll_Write() == RENEGADE_SAVE_WRITE_NONE);	// told once
	return state;
}
static bool Is_Whole(const char *name, char letter, int size)
{
	const std::string all = Read(name);
	return all.size() == size + 4u && all.compare(0, 4, "HEAD") == 0 && all.find_first_not_of(letter, 4) == std::string::npos;
}
static void *Release_Later(void *) { usleep(100000); hold_inside = false; return NULL; }
static bool Exists(const char *path) { struct stat status; return stat(path, &status) == 0; }

int main()
{
	game = pthread_self();
	for (const char *folder : {"retail", "retail/data", "user", "user/save", "cache", "mods"}) mkdir(folder, 0777);
	FILE *retail = fopen("retail/data/sound.wav", "wb"); CHECK(retail && fwrite("retail", 1, 6, retail) == 6); fclose(retail);
	const RenegadePathRoots roots = {"retail", "user", "cache", "mods"};
	RenegadeRootedFileFactoryClass files(roots); factory = &files;
	Renegade_Set_Find_Roots(roots);
	Renegade_File_Factory_Set_Atomic_Write_Report_Hook(Report);
	const char *const A = "data/save/a.sav", *const B = "data/save/b.sav";
	const int SIZE = 1200000;

	// The thread leaves the same bytes as the ordinary way.
	CHECK(Save(B, 'x', SIZE, false) && Renegade_File_Factory_Poll_Write() == RENEGADE_SAVE_WRITE_NONE);
	CHECK(Save(A, 'x', SIZE, true) && Wait() == RENEGADE_SAVE_WRITE_DONE);
	CHECK(Read(A) == Read(B) && Read(A).size() == SIZE + 4u && !Exists("user/save/a.sav.pending"));

	// While it writes, the game polls and reads retail files; the save itself is read whole.
	hold = true;
	CHECK(Save(A, 'y', SIZE, true));
	CHECK(Renegade_File_Factory_Poll_Write() == RENEGADE_SAVE_WRITE_RUNNING);
	CHECK(Read("data/sound.wav") == "retail");
	CHECK(Renegade_File_Factory_Poll_Write() == RENEGADE_SAVE_WRITE_RUNNING);
	hold = false;
	CHECK(Read(A)[10] == 'y' && Wait() == RENEGADE_SAVE_WRITE_DONE);

	// Saves one after the other: the later one waits, nothing is lost.
	for (int i = 0; i < 20; i++) CHECK(Save(i & 1 ? A : B, 'a' + i, 70000 + i, true));
	CHECK(Wait() == RENEGADE_SAVE_WRITE_DONE && Read(A)[10] == 'a' + 19 && Read(B)[10] == 'a' + 18);

	// Failures keep the old save and leave no temporary file: a save that was
	// not collected completely, and a slot that cannot be replaced.
	CHECK(!Save(A, 'z', SIZE, true, true) && Wait() == RENEGADE_SAVE_WRITE_FAILED);
	CHECK(Read(A)[10] == 'a' + 19 && !Exists("user/save/a.sav.pending"));
	mkdir("user/save/c.sav", 0777);
	Save("data/save/c.sav", 'z', SIZE, true);
	CHECK(Wait() == RENEGADE_SAVE_WRITE_FAILED && !Exists("user/save/c.sav.pending"));
	CHECK(!Renegade_File_Factory_Is_Pending_Save_Slot("c.sav"));

	// A card that does not answer: nobody waits longer than the limit, the next
	// save is written the ordinary way, and the first one still arrives.
	hold = true;
	CHECK(Save(A, 'p', SIZE, true) && !Renegade_File_Factory_Finish_Write());
	CHECK(Renegade_File_Factory_Poll_Write() == RENEGADE_SAVE_WRITE_RUNNING);
	CHECK(Save(B, 'q', SIZE, true) && Renegade_File_Factory_Poll_Write() == RENEGADE_SAVE_WRITE_DONE);
	hold = false;
	RenegadeSaveWriteState late;
	while ((late = Renegade_File_Factory_Poll_Write()) == RENEGADE_SAVE_WRITE_RUNNING) usleep(1000);
	CHECK(late == RENEGADE_SAVE_WRITE_DONE && Read(A)[10] == 'p' && Read(B)[10] == 'q');

	// The same with the thread inside the write, and a save by hand over the slot
	// that is being written: refused, also in other letters and for a direct
	// session or a deletion. The old save can be read, and the first one arrives.
	hold_inside = true;
	CHECK(Save(A, 's', SIZE, true));
	while (!inside) usleep(500);
	const int reported = good_reports;
	CHECK(rename("user/save/a.sav", "user/save/a.sav.previous") == 0);
	CHECK(Renegade_Recover_Interrupted_Saves(roots) == 0);
	CHECK(!Exists("user/save/a.sav") && Exists("user/save/a.sav.previous"));
	CHECK(rename("user/save/a.sav.previous", "user/save/a.sav") == 0);
	CHECK(!Renegade_File_Factory_Is_Pending_Save_Slot(nullptr));
	CHECK(!Renegade_File_Factory_Is_Pending_Save_Slot("aa.sav"));
	Select("A.SAV");
	CHECK(notices == 1 && !inspected && !accepted);
	Select("b.sav");
	CHECK(notices == 1 && inspected == 1 && accepted == 1);
	CHECK(!Save(A, 'h', SIZE, false) && !Save("data/save/A.SAV", 'h', SIZE, false) && !Save(A, 'h', SIZE, true));
	FileClass *same = factory->Get_File(A);
	CHECK(!same->Open(FileClass::READ | FileClass::WRITE) && !same->Create() && !same->Delete());
	factory->Return_File(same);
	CHECK(Renegade_File_Factory_Poll_Write() == RENEGADE_SAVE_WRITE_RUNNING);
	CHECK(good_reports == reported && Is_Whole(A, 'p', SIZE) && Save(B, 'o', SIZE, false) && Is_Whole(B, 'o', SIZE));
	Select("save\\a.sav");
	Select(A);
	CHECK(notices == 3 && inspected == 1 && accepted == 1);
	// Both the initial prompt and the Yes callback recheck the writer.
	RequestChange("A.SAV");
	RequestChange("save\\a.sav");
	RequestChange("b.sav");
	CHECK(notices == 5 && prompts == 1);
	CHECK(!Renegade_Delete_User_Save("data\\save\\A.SAV"));
	CHECK(!Renegade_Delete_User_Save("a.sav"));
	CHECK(!Renegade_Delete_User_Save("data/save/A.SAV/"));
	CHECK(!Renegade_Delete_User_Save("save\\a.sav\\"));
	CHECK(!Renegade_Delete_User_Save("data//save///A.SAV"));
	CHECK(Is_Whole(A, 'p', SIZE) && Exists("user/save/a.sav.pending"));
	CHECK(Renegade_Delete_User_Save(B) && !Exists("user/save/b.sav"));
	CHECK(Renegade_File_Factory_Poll_Write() == RENEGADE_SAVE_WRITE_RUNNING);
	hold_inside = false;
	while ((late = Renegade_File_Factory_Poll_Write()) == RENEGADE_SAVE_WRITE_RUNNING) usleep(1000);
	CHECK(late == RENEGADE_SAVE_WRITE_DONE && Is_Whole(A, 's', SIZE) && !Exists("user/save/a.sav.pending"));
	Select("a.sav");
	CHECK(notices == 5 && inspected == 2 && accepted == 2);
	RequestChange(A);
	CHECK(!Renegade_Delete_User_Save(nullptr) && !Renegade_Delete_User_Save(""));
	CHECK(!Renegade_Delete_User_Save("a.sav/") && Is_Whole(A, 's', SIZE));
	// A backup can appear after the prompt. Recheck on confirmation and
	// protect the pair even if deletion bypasses either menu.
	FILE *prior = fopen("user/save/a.sav.previous", "wb");
	CHECK(prior && fputs("intact", prior) >= 0 && !fclose(prior));
	RequestChange("A.SAV");
	CHECK(prompts == 2 && notices == 6);
	CHECK(!Renegade_Delete_User_Save("a.sav") && !Renegade_Delete_User_Save("data\\save\\A.SAV"));
	CHECK(Is_Whole(A, 's', SIZE) && Read("save/a.sav.previous") == "intact");
	CHECK(!rename("user/save/a.sav.previous", "user/save/A.sav.Previous"));
	RequestChange("save\\a.sav");
	CHECK(prompts == 2 && notices == 7 && !Renegade_Delete_User_Save(A));
	CHECK(Is_Whole(A, 's', SIZE) && Read("save/A.sav.Previous") == "intact");
	CHECK(!remove("user/save/A.sav.Previous"));
	FILE *stale = fopen("user/save/a.sav.pending", "wb");
	CHECK(stale && !fclose(stale));
	CHECK(prompts == 2 && Renegade_Delete_User_Save(A) && !Exists("user/save/a.sav"));
	CHECK(!Exists("user/save/a.sav.pending"));
	CHECK(Save(A, 'h', SIZE, false) && Is_Whole(A, 'h', SIZE));

	// The same file object again, at once: its known path does not skip the wait.
	Renegade_File_Factory_Write_Next_Beside_Play();
	same = factory->Get_File(A);
	const std::string first(SIZE, 'f'), second(SIZE, 'g');
	hold_inside = true;
	CHECK(same->Open(FileClass::WRITE) && same->Write(first.data(), SIZE) == SIZE); same->Close();
	pthread_t later; CHECK(pthread_create(&later, NULL, Release_Later, NULL) == 0);
	CHECK(same->Open(FileClass::WRITE) && same->Write(second.data(), SIZE) == SIZE); same->Close();
	CHECK(!same->Has_Write_Failed()); factory->Return_File(same); pthread_join(later, NULL);
	CHECK(Wait() == RENEGADE_SAVE_WRITE_DONE && Read(A) == second);

	// A load of the slot while the thread is inside the write waits, and reads the new save whole.
	inside = false; hold_inside = true;
	CHECK(Save(A, 't', SIZE, true));
	while (!inside) usleep(500);
	CHECK(pthread_create(&later, NULL, Release_Later, NULL) == 0);
	CHECK(Is_Whole(A, 't', SIZE)); pthread_join(later, NULL);
	CHECK(Wait() == RENEGADE_SAVE_WRITE_DONE && Is_Whole(A, 't', SIZE));

	// Exercise the actual autosave pathname, including a refused .pending
	// open. The original file remains readable until the replacement commits.
	const char *autosave = "save\\autosave.sav";
	CHECK(Save(autosave, 'o', SIZE, false));
	CHECK(mkdir("user/save/autosave.sav.pending", 0777) == 0);
	CHECK(!Save(autosave, 'n', SIZE, true));
	CHECK(Renegade_File_Factory_Poll_Write() == RENEGADE_SAVE_WRITE_NONE);
	CHECK(Is_Whole(autosave, 'o', SIZE));
	CHECK(rmdir("user/save/autosave.sav.pending") == 0);
	inside = false; hold_inside = true;
	CHECK(Save(autosave, 'n', SIZE, true));
	while (!inside) usleep(500);
	CHECK(Renegade_File_Factory_Poll_Write() == RENEGADE_SAVE_WRITE_RUNNING);
	CHECK(Renegade_File_Factory_Is_Pending_Save_Slot("AUTOSAVE.SAV"));
	CHECK(!Renegade_Delete_User_Save(autosave));
	hold_inside = false;
	CHECK(Wait() == RENEGADE_SAVE_WRITE_DONE && Is_Whole(autosave, 'n', SIZE));

	// A request that found no file to write does not reach the next one.
	Renegade_File_Factory_Write_Next_Beside_Play();
	CHECK(Renegade_File_Factory_Poll_Write() == RENEGADE_SAVE_WRITE_NONE);
	const int before = reports;
	CHECK(Save(B, 'c', 100, false) && reports == before + 1);
	CHECK(Renegade_File_Factory_Poll_Write() == RENEGADE_SAVE_WRITE_NONE);
	printf("reports %d good %d\nPASS\n", (int)reports, (int)good_reports);
}
'''


# The two functions of the game mode, with everything around them replaced.
SLOTS = r'''
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#define RENEGADE_VITA_PORT 1
#define CHECK(x) do { if (!(x)) { fprintf(stderr, "line %d: %s\n", __LINE__, #x); abort(); } } while (0)
#define Debug_Say(x) ((void)0)
#define WWASSERT(x) CHECK(x)
#define TRANSLATE(x) x
#define APPLICATION_SUB_KEY_NAME_OPTIONS ""
enum { IDS_SAVE_QUICKSAVE_A = 1, IDS_SAVE_QUICKSAVE_B };
#define IDS_M00DSGN_DSGN1017I1DSGN_TXT L"Translated quick save"
using WCHAR = wchar_t;
struct WideStringClass : std::wstring {
	using std::wstring::wstring;
	WideStringClass(const char *s) : std::wstring(s, s + strlen(s)) {}
	bool Is_Empty() const { return empty(); }
};
enum RenegadeSaveWriteState { RENEGADE_SAVE_WRITE_NONE, RENEGADE_SAVE_WRITE_RUNNING, RENEGADE_SAVE_WRITE_DONE, RENEGADE_SAVE_WRITE_FAILED };
struct Vector3 { Vector3(float, float, float) {} };
static int texts = 0, waits = 0, running_seen = 0; static bool slot_a = true, exists = false;
static std::string last; static bool fails = false, hangs = false; static int frames = 0;	// until the card is done
static RenegadeSaveWriteState state = RENEGADE_SAVE_WRITE_NONE; static bool armed = false;
static void Renegade_File_Factory_Finish_Write() { ++waits; if (hangs) return; frames = 0; if (state == RENEGADE_SAVE_WRITE_RUNNING) state = fails ? RENEGADE_SAVE_WRITE_FAILED : RENEGADE_SAVE_WRITE_DONE; }
static void Renegade_File_Factory_Write_Next_Beside_Play() { CHECK(state != RENEGADE_SAVE_WRITE_RUNNING); armed = true; }
static RenegadeSaveWriteState Renegade_File_Factory_Poll_Write()
{
	armed = false;
	if (state == RENEGADE_SAVE_WRITE_RUNNING && frames-- <= 0) state = fails ? RENEGADE_SAVE_WRITE_FAILED : RENEGADE_SAVE_WRITE_DONE;
	const RenegadeSaveWriteState now = state; if (now != RENEGADE_SAVE_WRITE_RUNNING) state = RENEGADE_SAVE_WRITE_NONE; else ++running_seen;
	return now;
}
enum { GOD_STATE_SINGLE_RUNNING, GOD_STATE_SINGLE_DEAD, GOD_STATE_SINGLE_INIT, GOD_STATE_MULTIPLAYER };
struct SoldierGameObj {
	enum { ALIVE, DEATH, DESTROY } phase = ALIVE;
	bool Is_Dead() { return phase == DEATH; }
	bool Is_Destroyed() { return phase == DESTROY; }
};
static SoldierGameObj star, *COMBAT_STAR = &star;
struct cGod {
	static int State;
	static bool Can_Save_Current_State();
};
int cGod::State = GOD_STATE_SINGLE_RUNNING;
@CAN_SAVE@
static bool requested = false;
struct MessageWindowClass;
static MessageWindowClass *window;
struct CombatManager {
	static MessageWindowClass *Get_Message_Window() { return window; }
	static bool Is_Autosave_Requested() { return requested; }
	static void Request_Autosave(bool on) { requested = on; }
};
#define WWPROFILE(x) ((void)0)
#define TIMEGETTIME() 0
enum { IDS_SAVE_AUTOSAVE = 100 };
static int auto_writes = 0, refusals = 0, manual_requests = 0;
enum WritePath { WORKER, OPEN_FAILED, DIRECT_OK, DIRECT_FAILED };
static WritePath auto_path = DIRECT_OK;
static void Vita_Report_Manual_Save_Failure(const wchar_t *) { ++refusals; }
static void Try_Manual_Save() {
@MANUAL_GATE@
	++manual_requests;
}
struct cMiscUtil { static bool File_Exists(const char *) { return exists; } };
static int errors = 0, busy = 0, unavailable = 0, dead = 0, accepted = 0;
static WideStringClass hint(L"Mission instruction");
struct HUDInfo {
	static const WideStringClass &Get_HUD_Help_Text() { return hint; }
	static void Set_HUD_Help_Text(const wchar_t *message, Vector3) { hint.assign(message); }
};
struct MessageWindowClass {
	bool ready = true;
	int entries = 1;
	int Get_Log_Count() const { return entries; }
	bool Has_Data() const { return entries > 0; }
	void Add_Message(const WideStringClass &message, Vector3, void *actor, float seconds) {
		CHECK(!actor && seconds == 4.0f);
		if (!ready) return;
		++entries;
		if (message == L"Translated quick save") ++texts;
		else if (message.find(L"Quick save failed") == 0) ++errors;
		else if (message.find(L"Still saving") == 0) ++busy;
		else if (message == L"Cannot save after death.") ++dead;
		else if (message == L"Quick save unavailable right now.") ++unavailable;
		else CHECK(false);
	}
};
struct RegistryClass {
	RegistryClass(const char *) {} bool Is_Valid() { return true; }
	bool Get_Bool(const char *, bool) { return slot_a; } void Set_Bool(const char *, bool value) { slot_a = value; }
};
static int _CommandoSaveLoad;
struct SaveGameManager {
	static bool Last_Save_Write_Succeeded() { return state != RENEGADE_SAVE_WRITE_FAILED; }
	static void Set_Description(int) {}
	static void Save_Game(const char *name, ...) {
		if (!strcmp(name, "save\\autosave.sav")) {
			CHECK(armed); ++auto_writes;
			if (auto_path == OPEN_FAILED) return;
			armed = false;
			state = auto_path == WORKER ? RENEGADE_SAVE_WRITE_RUNNING :
				auto_path == DIRECT_OK ? RENEGADE_SAVE_WRITE_DONE : RENEGADE_SAVE_WRITE_FAILED;
			frames = 3;
			return;
		}
		CHECK(armed); armed = false; last = name; state = RENEGADE_SAVE_WRITE_RUNNING; frames = 3;
	}
};
struct CombatGameModeClass {
	static void Quick_Save();
	static void Process_Quick_Save(bool wait);
	static void Record_Quick_Save_Slot(bool saved_a);
	static void Process_Autosave_Request();
};
#define __vita__ 1
#define RENEGADE_A4_ORIGINAL_FRONTEND 1
#define RENEGADE_VITA_M00_DEMO 0
static int rejections;
static int A30_Vita_Log(const char *message, int present, int death, int destroyed) {
	CHECK(std::string(message) == "A4 quicksave: ineligible player=%d death=%d destroyed=%d\n");
	CHECK(present == (COMBAT_STAR != nullptr));
	CHECK(death == (COMBAT_STAR && COMBAT_STAR->Is_Dead()));
	CHECK(destroyed == (COMBAT_STAR && COMBAT_STAR->Is_Destroyed()));
	return ++rejections;
}
static int completions, warnings, submissions;
static int A30_Vita_Log(const char *message, int value, int current) {
	if (std::string(message).find("A4 autosave: complete=") == 0) {
		++completions;
		if (!value && current) ++warnings;
	} else {
		CHECK(std::string(message).find("A4 autosave: game_thread_ms=") == 0);
		++submissions;
	}
	return 0;
}
static int A30_Vita_Log(const char *s);
@AUTOSAVE@
@SOURCE@
#define RENEGADE_A4_ORIGINAL_GAMEMODE 1
static int dialogs = 0, shown = 0, notices_logged = 0;
struct DialogMgrClass { static int Get_Dialog_Count() { return dialogs; } };
static int discarded_requests = 0;
static int A30_Vita_Log(const char *s) {
	if (!strcmp(s, "A4 quicksave: message accepted by MessageWindow\n")) return ++accepted;
	if (!strcmp(s, "A4 campaign: cleared deferred autosave before restart\n")) return ++discarded_requests;
	CHECK(!strcmp(s, "A4 autosave: warning accepted by MessageWindow\n"));
	return ++notices_logged;
}
static void Restart() {
@RESTART@
	A31_Vita_Reset_Autosave_Notice();
}
#define RENEGADE_FRAME_PROFILE(name) ((void)0)
struct Combat { bool active; bool Is_Active() { return active; } };
struct Display {
	bool ready = false;
	int entries = 1; // A mission line is already in the log.
	int Get_Log_Count() const { return entries; }
	bool Has_Data() const { return ready && entries > 0; }
	void Add_Message(const WideStringClass &s, Vector3, void *actor, float seconds) {
		CHECK(s.find(L"Autosave failed.") == 0 && actor == nullptr && seconds == 8.0f);
		if (!ready) return;
		++entries;
		++shown;
	}
	void Render() {}
};
static void Draw(bool present, Combat *combat_mode, Display *message_window) {
	struct { bool message_window_render_called = false; } trace;
@DRAW@
}
static bool NeedsRefresh(int queued, int cached) {
	struct { int n; int Get_Count() { return n; } } ScrollLines = {queued};
	struct { int n; int Count() { return n; } } RendererLines = {cached};
	bool TextChanged = false;
@CHANGED@
	return changed;
}
static void Check_Refusal()
{
	const int before = refusals;
	CombatGameModeClass::Quick_Save();
	CHECK(rejections == before + 1);
	CHECK(last.empty() && slot_a && !armed && state == RENEGADE_SAVE_WRITE_NONE);
	Try_Manual_Save();
	CHECK(refusals == before + 1 && manual_requests == 0);
	CombatGameModeClass::Process_Autosave_Request();
	CHECK(requested && auto_writes == 0);
}
int main()
{
	const std::string A = "save\\quicksaveA.sav", B = "save\\quicksaveB.sav";
	MessageWindowClass campaign;
	window = &campaign;
	// The character dies before the original popup changes cGod's state.
	requested = true;
	star.phase = SoldierGameObj::DEATH; Check_Refusal();
	star.phase = SoldierGameObj::DESTROY; Check_Refusal();
	COMBAT_STAR = nullptr; Check_Refusal();
	COMBAT_STAR = &star; star.phase = SoldierGameObj::ALIVE;
	cGod::State = GOD_STATE_SINGLE_DEAD; Check_Refusal();
	cGod::State = GOD_STATE_MULTIPLAYER; Check_Refusal();
	cGod::State = GOD_STATE_SINGLE_INIT; Check_Refusal();
	CHECK(dead == 2 && unavailable == 4 && accepted == 6);
	cGod::State = GOD_STATE_SINGLE_RUNNING;
	Try_Manual_Save(); CHECK(manual_requests == 1 && refusals == 6);
	CombatGameModeClass::Process_Autosave_Request();
	CombatGameModeClass::Process_Autosave_Request();
	CHECK(!requested && auto_writes == 1);
	CombatGameModeClass::Process_Quick_Save(false); CombatGameModeClass::Process_Quick_Save(true);
	CHECK(texts == 0 && waits == 0);
	exists = true;
	CombatGameModeClass::Quick_Save(); CHECK(last == A && slot_a && texts == 0);
	// The text and the next slot come with the finished file, once.
	for (int i = 0; i < 10; i++) { CombatGameModeClass::Process_Quick_Save(false); CHECK((texts == 1) == !slot_a && texts <= 1); }
	CHECK(running_seen == 3 && texts == 1 && !slot_a && waits == 0);
	// Pressed again while the card is busy: it waits and takes the other slot.
	CombatGameModeClass::Quick_Save(); CHECK(last == B);
	CombatGameModeClass::Quick_Save(); CHECK(last == A && waits == 1 && texts == 2);
	CombatGameModeClass::Process_Quick_Save(true); CHECK(!slot_a && texts == 3 && waits == 2);
	// A failed write and a file that never opened each notify once.
	CHECK(errors == 0 && busy == 0);
	fails = true; CombatGameModeClass::Quick_Save(); CombatGameModeClass::Process_Quick_Save(true);
	CombatGameModeClass::Process_Quick_Save(false);
	CHECK(last == B && !slot_a && texts == 3 && errors == 1);
	CombatGameModeClass::Quick_Save(); state = RENEGADE_SAVE_WRITE_NONE;
	CombatGameModeClass::Process_Quick_Save(false); CombatGameModeClass::Process_Quick_Save(false);
	CHECK(last == B && !slot_a && texts == 3 && errors == 2);
	fails = false; CombatGameModeClass::Quick_Save(); CombatGameModeClass::Process_Quick_Save(true);
	CHECK(last == B && slot_a && texts == 4);
	// The card hangs: no second save over the first, and its end still counts.
	CombatGameModeClass::Quick_Save(); CHECK(last == A);
	hangs = true; frames = 100; last.clear(); CombatGameModeClass::Quick_Save(); CHECK(last.empty() && slot_a && texts == 4);
	CombatGameModeClass::Process_Quick_Save(false); CHECK(busy == 1 && errors == 2);
	hangs = false; CombatGameModeClass::Process_Quick_Save(true); CHECK(!slot_a && texts == 5);
	CombatGameModeClass::Process_Quick_Save(false); CHECK(!slot_a && texts == 5 && busy == 1 && errors == 2);
	star.phase = SoldierGameObj::DEATH; last.clear(); CombatGameModeClass::Quick_Save();
	CHECK(last.empty() && !slot_a && !armed && texts == 5);
	CHECK(rejections == 7);
	star.phase = SoldierGameObj::ALIVE;
	CHECK(submissions == 1 && completions == 1 && warnings == 0);
	// A quick save owns the slot first. Repeated Thinks must preserve the request.
	auto_path = WORKER;
	CombatGameModeClass::Quick_Save(); CHECK(last == B);
	requested = true; frames = 100;
	int before_waits = waits;
	CombatGameModeClass::Process_Autosave_Request();
	CombatGameModeClass::Process_Autosave_Request();
	CHECK(requested && auto_writes == 1 && before_waits == waits && !slot_a);
	frames = 0;
	CombatGameModeClass::Process_Autosave_Request();
	CHECK(!requested && auto_writes == 2 && slot_a && texts == 6 && !armed);
	CHECK(submissions == 2 && completions == 1);
	// A quick save during an autosave should return without waiting or rotating.
	last.clear(); CombatGameModeClass::Quick_Save();
	CHECK(last.empty() && busy == 2 && waits == before_waits && slot_a);
	hangs = true; frames = 100;
	CombatGameModeClass::Process_Quick_Save(true);
	CHECK(!A31_Vita_Autosave_Notice_Pending() && completions == 1);
	hangs = false; frames = 0;
	CombatGameModeClass::Process_Quick_Save(false);
	CHECK(completions == 2 && warnings == 0 && texts == 6 && slot_a);
	// Early open failure disarms the next-write flag. Direct and delayed
	// failures also issue one warning, separate from the quicksave HUD.
	for (auto path : { OPEN_FAILED, DIRECT_FAILED, WORKER }) {
		requested = true; auto_path = path; fails = true;
		int previous = warnings;
		CombatGameModeClass::Process_Autosave_Request();
		CHECK(!requested && !armed);
		if (path == WORKER) CHECK(!A31_Vita_Autosave_Notice_Pending());
		CombatGameModeClass::Process_Quick_Save(true);
		CombatGameModeClass::Process_Quick_Save(false);
		Combat mode{true}; Display display;
		const int initial = shown;
		for (int draw = 0; draw < 8; ++draw) Draw(false, &mode, &display);
		Draw(true, nullptr, &display);
		Draw(true, &mode, nullptr);
		mode.active = false; Draw(true, &mode, &display);
		mode.active = true; dialogs = 1; Draw(true, &mode, &display);
		CHECK(shown == initial && notices_logged == initial);
		dialogs = 0; Draw(true, &mode, &display);
		CHECK(A31_Vita_Autosave_Notice_Pending() && shown == initial && notices_logged == initial);
		display.ready = true;
		Draw(true, &mode, &display); Draw(true, &mode, &display);
		CHECK(display.entries == 2);
		CHECK(shown == initial + 1 && notices_logged == shown && !A31_Vita_Autosave_Notice_Pending());
		CHECK(warnings == previous + 1 && slot_a && texts == 6 && errors == 2);
	}
	// A prior mission's delayed failure or an already superseded warning
	// must never interrupt the next mission.
	requested = true;
	CombatGameModeClass::Process_Autosave_Request();
	A31_Vita_Reset_Autosave_Notice();
	int old_count = auto_writes;
	requested = true;
	CombatGameModeClass::Process_Autosave_Request();
	CHECK(requested && auto_writes == old_count);
	CombatGameModeClass::Process_Quick_Save(true);
	CHECK(!A31_Vita_Autosave_Notice_Pending() && requested);
	fails = false;
	CombatGameModeClass::Process_Autosave_Request();
	CombatGameModeClass::Process_Autosave_Request();
	CombatGameModeClass::Process_Quick_Save(true);
	CHECK(!requested && auto_writes == old_count + 1 && !A31_Vita_Autosave_Notice_Pending());
	// Repeat the busy handoff, but restart before the new world can save.
	requested = true;
	CombatGameModeClass::Process_Autosave_Request();
	A31_Vita_Reset_Autosave_Notice();
	old_count = auto_writes;
	requested = true;
	CombatGameModeClass::Process_Autosave_Request();
	CHECK(requested && state == RENEGADE_SAVE_WRITE_RUNNING);
	Restart();
	CHECK(!requested && discarded_requests == 1 && state == RENEGADE_SAVE_WRITE_RUNNING);
	CombatGameModeClass::Process_Quick_Save(true);
	CombatGameModeClass::Process_Autosave_Request();
	CombatGameModeClass::Process_Autosave_Request();
	CHECK(auto_writes == old_count && !A31_Vita_Autosave_Notice_Pending());
	Restart();
	CHECK(discarded_requests == 1);
	CHECK(NeedsRefresh(0, 1) && NeedsRefresh(1, 2) && !NeedsRefresh(0, 0));
	auto_path = DIRECT_FAILED; requested = true;
	CombatGameModeClass::Process_Autosave_Request();
	auto_path = DIRECT_OK; requested = true; fails = false;
	CombatGameModeClass::Process_Autosave_Request();
	CHECK(!A31_Vita_Autosave_Notice_Pending());
	CHECK(completions == submissions && submissions == auto_writes && slot_a);
	CHECK(dead == 3 && unavailable == 4 && hint == L"Mission instruction");
	CHECK(accepted == texts + errors + busy + dead + unavailable);
	CHECK(campaign.entries == accepted + 1);
	// Save Game has already replaced B. A late success for A must neither
	// change the next slot nor add a misleading success message.
	for (bool failed : {false, true}) {
		fails = failed;
		CombatGameModeClass::Quick_Save();
		CHECK(last == A && state == RENEGADE_SAVE_WRITE_RUNNING);
		CombatGameModeClass::Record_Quick_Save_Slot(false);
		const int previous = accepted;
		CombatGameModeClass::Process_Quick_Save(false);
		CHECK(slot_a && accepted == previous && state == RENEGADE_SAVE_WRITE_RUNNING);
		CombatGameModeClass::Process_Quick_Save(true);
		CombatGameModeClass::Process_Quick_Save(false);
		CHECK(slot_a && accepted == previous + int(failed) && texts == 6);
	}
	CHECK(errors == 3);
	// Two manual writes while the completed A still awaits a game frame.
	fails = false;
	CombatGameModeClass::Quick_Save();
	CHECK(last == A);
	state = RENEGADE_SAVE_WRITE_DONE;
	CombatGameModeClass::Record_Quick_Save_Slot(true);
	CHECK(!slot_a);
	CombatGameModeClass::Record_Quick_Save_Slot(false);
	A31_Vita_Reset_Autosave_Notice();
	CombatGameModeClass::Process_Quick_Save(false);
	CHECK(slot_a && texts == 6 && errors == 3);
	// A missing window or rejected addition cannot consume the mission hint.
	const int count = accepted;
	campaign.ready = false;
	Vita_Report_Quick_Save(L"Still saving.", Vector3(1,1,0));
	window = nullptr;
	Vita_Report_Quick_Save(L"Still saving.", Vector3(1,1,0));
	CHECK(accepted == count && hint == L"Mission instruction");
	hint.clear();
	star.phase = SoldierGameObj::DEATH;
	Vita_Report_Quick_Save(L"Cannot save after death.", Vector3(1,1,0));
	CHECK(hint.empty());
	star.phase = SoldierGameObj::ALIVE;
	Vita_Report_Quick_Save(L"Still saving.", Vector3(1,1,0));
	CHECK(hint == L"Still saving.");
	puts("PASS");
}
'''


class QuickSaveWriterTests(unittest.TestCase):
    def run_with(self, sanitizer, *defines, prefix=()):
        with tempfile.TemporaryDirectory(prefix='renegade-quick-save-') as folder:
            work = Path(folder)
            dialog = (STAGE / 'commando/dlgloadspgame.cpp').read_text('latin1')
            start = dialog.index('#if defined(RENEGADE_VITA_PORT)', dialog.index('StringClass save_name(filename->Peek_Buffer(),true);'))
            # The save gate also contains a nested full-frontend path check.
            end = dialog.index('#if defined(RENEGADE_VITA_FRONTEND_SINGLEPLAYER)', start)
            save = (STAGE / 'commando/dlgsavegame.cpp').read_text('latin1')
            gates = []
            for text, method in ((dialog, 'Delete_Game'), (save, 'Delete_Game'), (save, 'Save_Game')):
                function = text.index('::' + method + ' (bool prompt)')
                slot = text.index('StringClass filename =', function)
                prompt = text.index('if (prompt)', slot)
                gate = text.index('#if defined(RENEGADE_VITA_PORT)', slot, prompt)
                gates.append(text[gate:text.index('#endif', gate, prompt) + len('#endif')])
            self.assertEqual(gates, [gates[0]] * 3)
            source = HARNESS.replace('@LOAD_GATE@', dialog[start:end]).replace('@CHANGE_GATE@', gates[0])
            (work / 'test.cpp').write_text(source)
            wwlib = [str(STAGE / 'wwlib' / name) for name in ('rawfile.cpp', 'bufffile.cpp', 'wwstring.cpp')]
            subprocess.run(['g++', '-std=c++17', '-O1', '-fsanitize=' + sanitizer, '-g', '-D_UNIX=1', '-pthread',
                            '-DRENEGADE_VITA_PORT=1', '-DNDEBUG=1', '-fno-strict-aliasing', '-fshort-wchar', '-w', *defines,
                            '-include', str(ROOT / 'port/compatibility/include/msvc_compat.h'),
                            '-I' + str(ROOT / 'port/compatibility/include'), '-I' + str(ROOT / 'port/filesystem'),
                            '-I' + str(STAGE / 'wwlib'), '-I' + str(STAGE / 'wwmath'), '-I' + str(STAGE / 'wwdebug'),
                            str(work / 'test.cpp'), str(ROOT / 'port/filesystem/renegade_file_factory.cpp'),
                            str(ROOT / 'port/filesystem/renegade_find_files.cpp'),
                            str(ROOT / 'port/filesystem/renegade_paths.cpp'), *wwlib,
                            '-Wl,--wrap=fwrite', '-o', str(work / 'test')], check=True)
            done = subprocess.run([*prefix, str(work / 'test')], cwd=work, capture_output=True, text=True, timeout=300)
        self.assertEqual(done.returncode, 0, done.stderr[-4000:])
        self.assertIn('PASS', done.stdout)

    def test_memory_and_files(self):
        self.run_with('address,undefined')

    def test_threads(self):
        # Its shadow memory does not fit every randomised address layout.
        self.run_with('thread', prefix=('setarch', '-R'))

    def test_slot_and_message_follow_the_finished_file(self):
        text = (STAGE / 'commando/combatgmode.cpp').read_text('latin1').replace('\r\n', '\n')
        owner = text.index('#if defined(RENEGADE_VITA_PORT)\n// Only the game thread owns this slot.')
        start = text.index('#if defined(RENEGADE_VITA_PORT)\nvoid\tCombatGameModeClass::Process_Quick_Save')
        source = text[start:text.index('\n}\n', text.index('CombatGameModeClass::Quick_Save( void )', start)) + 3]
        god = (STAGE / 'commando/god.cpp').read_text('latin1')
        gate = god.index('bool cGod::Can_Save_Current_State(')
        auto = text.index('void CombatGameModeClass::Process_Autosave_Request()')
        manual = (STAGE / 'commando/dlgsavegame.cpp').read_text('latin1')
        guard = manual.index('#if defined(RENEGADE_VITA_PORT)', manual.index('::Save_Game (bool prompt)'))
        frame = (ROOT / 'port/platform/a31_gameplay_boundary.cpp').read_text()
        draw = frame.index('if (message_window != NULL)', frame.index('trace.message_window_available ='))
        display = (STAGE / 'commando/textdisplay.cpp').read_text('latin1')
        changed = display.index('bool changed=', display.index('TextDisplayGameModeClass::Render()'))
        runtime = (ROOT / 'port/platform/vita/a31_vita_runtime.cpp').read_text()
        restart = runtime.index('cGod::Restart();')
        branch = runtime.rindex('if (campaign_restart) {', 0, restart)
        guard_start = runtime.index('if (CombatManager::Is_Autosave_Requested())', branch, restart)
        guard_end = runtime.index('TimeManager::Set_Time_Scale(', guard_start, restart)
        harness = (SLOTS.replace('@SOURCE@', source)
                   .replace('@RESTART@', runtime[guard_start:guard_end])
                   .replace('@DRAW@', frame[draw:frame.index('\n\t\t}', draw) + 4])
                   .replace('@CHANGED@', display[changed:display.index(';', changed) + 1])
                   .replace('@CAN_SAVE@', god[gate:god.index('\n}\n', gate) + 3])
                   .replace('@AUTOSAVE@', text[owner:text.index('\n}\n', auto) + 3])
                   .replace('@MANUAL_GATE@', manual[guard:manual.index('#endif', guard) + 6]))
        with tempfile.TemporaryDirectory(prefix='renegade-quick-slot-') as folder:
            work = Path(folder)
            (work / 'test.cpp').write_text(harness, 'latin1')
            subprocess.run(['g++', '-std=c++17', '-g', '-w', '-fsanitize=address,undefined', str(work / 'test.cpp'),
                            '-o', str(work / 'test')], check=True)
            done = subprocess.run([str(work / 'test')], capture_output=True, text=True, timeout=60)
        self.assertEqual(done.returncode, 0, done.stderr[-2000:])

    def test_menu_and_session_end_wait_for_the_file(self):
        runtime = (ROOT / 'port/platform/vita/a31_vita_runtime.cpp').read_text('latin1')
        menu = runtime[runtime.index('bool Run_Original_Gameplay_Pause_Menu('):]
        self.assertLess(menu.index('Process_Quick_Save(true);'), menu.index('combat_mode->Suspend();'))
        self.assertRegex(runtime, r'Process_Quick_Save\(true\);\s+Renegade_File_Factory_Reset_Archive_Streams\(false\);\s+A35_Campaign_Flight_Shutdown')
        frame = (ROOT / 'port/platform/a31_gameplay_boundary.cpp').read_text('latin1')
        self.assertLess(frame.index('CombatGameModeClass::Quick_Save();'), frame.index('CombatGameModeClass::Process_Quick_Save(false);'))

    def test_a_platform_that_does_not_replace_files(self):
        self.run_with('address,undefined', '-DRENEGADE_TEST_REFUSING_RENAME=1')


if __name__ == '__main__':
    unittest.main()

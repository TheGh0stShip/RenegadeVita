"""Production user-settings persistence with independent malformed fixtures."""
from pathlib import Path
import os
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
STAGE = ROOT / 'staging'
UPSTREAM = Path(os.environ.get('RENEGADE_UPSTREAM_CODE', ROOT / 'upstream/CnC_Renegade/Code'))

class UserSettingsTests(unittest.TestCase):
    def test_quicksave_rotation_across_processes(self):
        # Run the staged engine function with real registry, path and file
        # replacement code. Only the game world, HUD and serializer are absent.
        game = (STAGE/'commando/combatgmode.cpp').read_text()
        owner = game.index('#if defined(RENEGADE_VITA_PORT)\n// Only the game thread owns this slot.')
        start = game.index('#if defined(RENEGADE_VITA_PORT)\nvoid\tCombatGameModeClass::Process_Quick_Save')
        quick_save = (game[owner:game.index('void CombatGameModeClass::Process_Autosave_Request()', owner)]
                      + game[start:game.index('\n}', game.index('CombatGameModeClass::Quick_Save( void )', start)) + 2])
        dialog = (STAGE/'commando/dlgsavegame.cpp').read_text('latin1')
        start = dialog.index('void\nSaveGameMenuClass::Save_Game (bool prompt)')
        manual_save = dialog[start:dialog.index('\n}\n', start) + 3]
        source = r'''
#include "renegade_quicksave_slot.h"
#include "renegade_file_factory.h"
#include "registry.h"
#include <atomic>
#include <pthread.h>
#include <unistd.h>
#include <string>
#include <stdlib.h>
#define APPLICATION_SUB_KEY_NAME_OPTIONS "Renegade\\Options"
#define Debug_Say(x) ((void)0)
#define TRANSLATE(x) L"Quick Saved"
struct cGod { static bool Can_Save_Current_State() { return true; } };
struct Vector3 { Vector3(float, float, float) {} };
static unsigned save_errors;
static_assert(sizeof(WCHAR) == 2);
struct HUDInfo {
    static bool Starts_With(const WCHAR *message, const WCHAR *prefix) {
        while (*prefix) if (*message++ != *prefix++) return false;
        return true;
    }
    static void Set_HUD_Help_Text(const wchar_t *message, Vector3) {
        if (Starts_With(message, L"Quick Saved")) return;
        if (!Starts_With(message, L"Quick save failed")) abort();
        ++save_errors;
    }
};
static int _CommandoSaveLoad;
static RenegadePathRoots roots;
static bool fail, manual, prompted;
static std::atomic<bool> hold_write(false), reporting(false);
static pthread_t game_thread;
static void Report(const char *, int bytes, unsigned long long, bool success,
                   unsigned long long, unsigned long long, bool) {
    if (!success || bytes != 4 || pthread_equal(pthread_self(), game_thread)) return;
    reporting = true;
    while (hold_write) usleep(500);
}
struct cMiscUtil {
    static bool File_Exists(const char *name) {
        RenegadeRootedFileClass file(roots, name);
        return file.Is_Available();
    }
};
struct SaveGameManager {
    static void Set_Description(const wchar_t *) {}
    static bool Last_Save_Write_Succeeded() { return !fail; }
    static void Save_Game(const char *name, ...) {
        puts(name);
        if (fail) return;
        RenegadeRootedFileClass file(roots, name);
        if (!file.Open(FileClass::WRITE) || file.Write(manual ? "menu" : "test", 4) != 4) abort();
        file.Close();
    }
};
struct CombatGameModeClass {
    static void Quick_Save();
    static void Process_Quick_Save(bool wait);
    static void Record_Quick_Save_Slot(bool saved_a);
};
''' + quick_save + r'''
#include "wwstring.h"
enum { IDC_LOAD_GAME_LIST_CTRL, IDC_SAVE_GAME_BUTTON, IDC_FILENAME_EDIT,
       IDS_MENU_SAVE_OVERWRITE_TITLE, IDS_MENU_SAVE_OVERWRITE_MSG, MBEVENT_OVERWRITE_PROMPT };
static StringClass target;
static void *Renegade_Ui_Pointer_From_Token(unsigned) { return &target; }
static void Vita_Report_Manual_Save_Failure(const WCHAR *) { if(!fail) abort(); }
struct ListCtrlClass {
    int Get_Curr_Sel() { return 0; }
    unsigned Get_Entry_Data(int,int) { return 1; }
};
struct DlgMsgBox {
    enum { YesNo };
    static void DoDialog(...) { if (prompted) abort(); prompted = true; }
};
struct SaveGameMenuClass {
    void Save_Game(bool prompt);
    ListCtrlClass list;
    ListCtrlClass *Get_Dlg_Item(int) { return &list; }
    bool Is_Dlg_Item_Enabled(int) { return true; }
    const WCHAR *Get_Dlg_Item_Text(int) { return L"new manual progress"; }
    void Get_Unique_Save_Filename(StringClass &) { abort(); }
    bool Check_HD_Space() { return true; }
    void End_Dialog() {}
};
''' + manual_save + r'''
int main(int argc, char **argv) {
    roots = {argv[1], argv[1], argv[1], argv[1]};
    Renegade_Set_Find_Roots(roots);
    unsigned recovered = Renegade_Recover_Interrupted_Saves(roots);
    RenegadeQuicksave::Configure(roots, APPLICATION_SUB_KEY_NAME_OPTIONS);
    if (!strcmp(argv[2], "?")) {
        printf("%u\n", recovered);
        WIN32_FIND_DATA info = {};
        HANDLE f = Renegade_Find_First("data\\save\\*.sav", &info);
        if (f != INVALID_HANDLE_VALUE) {
            do { puts(info.cFileName); } while (Renegade_Find_Next(f, &info));
            Renegade_Find_Close(f);
        }
        return 0;
    }
    RegistryClass other("Other");
    other.Set_Bool("QuicksaveA", false);
    for (const char *p = argv[2]; *p; ++p) {
        if (*p == 'a' || *p == 'b') {
            // Time out on entry to pause. Let the worker finish while the
            // menu is up, without a gameplay frame to consume its result.
            const char *prior = *p == 'a' ? "quicksaveA.sav" : "quicksaveB.sav";
            target = *p == 'a' ? "quicksaveB.sav" : "quicksaveA.sav";
            game_thread = pthread_self();
            Renegade_File_Factory_Set_Atomic_Write_Report_Hook(Report);
            reporting = false;
            hold_write = true;
            fail = manual = false;
            CombatGameModeClass::Quick_Save();
            CombatGameModeClass::Process_Quick_Save(true);
            if (!reporting || !Renegade_File_Factory_Is_Pending_Save_Slot(prior)) abort();
            manual = true;
            SaveGameMenuClass menu;
            auto overwrite = [&]() {
                prompted = false;
                menu.Save_Game(false);
                if (prompted) abort();
            };
            if (argc > 3) overwrite();
            hold_write = false;
            for (int i = 0; i < 5000 && Renegade_File_Factory_Is_Pending_Save_Slot(prior); ++i)
                usleep(1000);
            if (Renegade_File_Factory_Is_Pending_Save_Slot(prior)) abort();
            if (argc == 3) overwrite();
            CombatGameModeClass::Process_Quick_Save(false);
            continue;
        }
        manual = *p != 's' && *p != 'f';
        fail = *p == 'f' || *p == 'x';
        if (manual) {
            CombatGameModeClass::Process_Quick_Save(true);
            target = *p == 'B' ? "quicksaveB.sav" :
                (*p == 'M' ? "savegame01.sav" : "quicksaveA.sav");
            SaveGameMenuClass menu;
            prompted = false;
            menu.Save_Game(*p == 'p'); // 'p' stops at the prompt, all other overwrites are confirmed
            if (prompted != (*p == 'p')) abort();
        } else CombatGameModeClass::Quick_Save();
    }
    CombatGameModeClass::Process_Quick_Save(true);	// as at the end of a session
    unsigned failures = 0;
    for (const char *p = argv[2]; *p; ++p) failures += *p == 'f';
    if (save_errors != failures) abort();
}
'''
        with tempfile.TemporaryDirectory(prefix='vita-quicksave-') as folder:
            d = Path(folder)
            (d/'main.cpp').write_text(source)
            fs = ROOT/'port/filesystem'
            (d/'config').mkdir()
            (d/'save').mkdir()
            subprocess.run(['g++', '-std=c++17', '-w', '-D_UNIX=1', '-DNDEBUG=1',
                            '-DRENEGADE_VITA_PORT=1', '-DRENEGADE_TEST_REFUSING_RENAME=1',
                            '-DRENEGADE_SHORT_WCHAR_ABI=1', '-fshort-wchar',
                            '-ffunction-sections', '-fdata-sections', '-Wl,--gc-sections',
                            '-fsanitize=address,undefined', '-fno-omit-frame-pointer', '-no-pie',
                            '-include', ROOT/'port/compatibility/include/msvc_compat.h',
                            *['-I'+str(i) for i in (ROOT/'port/compatibility/include', fs,
                              STAGE/'wwlib', STAGE/'wwmath', UPSTREAM/'wwdebug', UPSTREAM/'wwlib')],
                            d/'main.cpp', fs/'renegade_registry.cpp', fs/'renegade_find_files.cpp',
                            fs/'renegade_file_factory.cpp', fs/'renegade_paths.cpp',
                            STAGE/'wwlib/rawfile.cpp', STAGE/'wwlib/bufffile.cpp',
                            STAGE/'wwlib/wwstring.cpp', STAGE/'wwlib/chunkio.cpp',
                            '-o', d/'probe'], check=True)

            def run(actions, slots, *, while_writing=False):
                args = [d/'probe', d, actions]
                if while_writing:
                    args.append('before-completion')
                output = subprocess.check_output(args, text=True, timeout=30,
                    env={**os.environ, 'ASAN_OPTIONS':'detect_leaks=1:halt_on_error=1',
                         'UBSAN_OPTIONS':'halt_on_error=1'})
                self.assertEqual(output.splitlines(), [
                    'save\\savegame01.sav' if s == '1' else f'save\\quicksave{s}.sav' for s in slots])

            # A valid preference skips timestamp probes. The first *.sav
            # listing must work without an exact-name open of either slot.
            profile = d/'recovery'
            saves = profile/'save'
            saves.mkdir(parents=True)
            (profile/'config').mkdir()
            preference = profile/'config/quicksave-v1.cfg'
            preference.write_bytes(b'RVQS1 A\n')
            expected = ['savegame03.sav', 'quicksaveB.sav', 'Savegame04.SAV']
            for name in expected:
                (saves/(name+'.previous')).write_bytes(name.encode())
                (saves/(name+'.pending')).write_bytes(b'partial')
            untouched = {
                'save/keep.sav': b'current', 'save/keep.sav.previous': b'old',
                'save/KEEP.SAV.previous': b'other case', 'save/new.sav.pending': b'partial',
                'save/other.dat.previous': b'other', 'config/not.sav.previous': b'config',
                'save/sub/inner.sav.previous': b'nested', 'save/.sav.previous': b'empty',
            }
            (saves/'sub').mkdir()
            for name, data in untouched.items():
                (profile/name).write_bytes(data)
            (saves/'folder.sav.previous').mkdir()
            (saves/'link.sav.previous').symlink_to('keep.sav')
            for count in (3, 0):
                rows = subprocess.check_output([d/'probe', profile, '?'], text=True).splitlines()
                self.assertEqual(rows[0], str(count))
                self.assertCountEqual(rows[1:], [*expected, 'keep.sav'])
                for name in expected:
                    self.assertEqual((saves/name).read_bytes(), name.encode())
                    self.assertFalse((saves/(name+'.previous')).exists())
                    self.assertEqual((saves/(name+'.pending')).read_bytes(), b'partial')
                for name, data in untouched.items():
                    self.assertEqual((profile/name).read_bytes(), data)
                self.assertTrue((saves/'folder.sav.previous').is_dir())
                self.assertTrue((saves/'link.sav.previous').is_symlink())
                self.assertEqual(preference.read_bytes(), b'RVQS1 A\n')

            a, b = [d/'save'/f'quicksave{s}.sav' for s in 'AB']
            marker = d/'config/quicksave-v1.cfg'
            # Check a manual overwrite before and after the writer publishes
            # success. In both cases no gameplay frame has consumed the result.
            for first, second in ('AB', 'BA'):
                for early in (False, True):
                    with self.subTest(first=first, while_writing=early):
                        a.write_bytes(b'prev')
                        b.write_bytes(b'prev')
                        marker.write_bytes(f'RVQS1 {first}\n'.encode())
                        if early:
                            run(first.lower(), first + second, while_writing=True)
                            self.assertEqual(marker.read_bytes(), f'RVQS1 {first}\n'.encode())
                            run('s', first)
                        else:
                            run(first.lower() + 's', first + second + first)
                        self.assertEqual((a if second == 'A' else b).read_bytes(), b'menu')
                        self.assertEqual(marker.read_bytes(), f'RVQS1 {second}\n'.encode())
            # Both slots already exist. A manual overwrite must survive a
            # quicksave in the same process and after a fresh launch.
            for setup, slot, expected in [('ss', 'A', 'AB'), ('sss', 'B', 'ABA')]:
                other = 'B' if slot == 'A' else 'A'
                for cold in (False, True):
                    for path in (a, b, marker):
                        path.unlink(missing_ok=True)
                    if cold:
                        run(setup + slot, expected + slot)
                        self.assertEqual(marker.read_bytes(), f'RVQS1 {other}\n'.encode())
                        run('s', other)
                    else:
                        run(setup + slot + 's', expected + slot + other)
                    self.assertEqual((a if slot == 'A' else b).read_bytes(), b'menu')
                    self.assertEqual((b if slot == 'A' else a).read_bytes(), b'test')
            # No confirmation, a failed write or a normal manual slot leaves A next.
            run('s', 'B')
            original = (a.read_bytes(), b.read_bytes())
            run('p', '')
            self.assertEqual(marker.read_bytes(), b'RVQS1 A\n')
            run('x', 'A')
            self.assertEqual((a.read_bytes(), b.read_bytes()), original)
            self.assertEqual(marker.read_bytes(), b'RVQS1 A\n')
            run('M', '1')
            self.assertEqual(marker.read_bytes(), b'RVQS1 A\n')
            (d/'save/savegame01.sav').unlink()
            for path in (a, b, marker):
                path.unlink()
            run('sss', 'ABA')
            for slot in (a, b):
                os.utime(slot, (1700000000, 1700000000))
            run('f', 'B')
            self.assertEqual(marker.read_bytes(), b'RVQS1 B\n')
            marker.rename(str(marker)+'.previous')
            run('s', 'B')
            run('fs', 'AA')
            # A missing slot overrides the persisted preference in either direction.
            a.unlink()
            run('s', 'A')
            run('s', 'B')
            b.unlink()
            run('s', 'B')
            marker.unlink()
            os.utime(b, (1600000000, 1600000000))
            # A was moved aside by an interrupted replacement. Restore
            # it before comparing timestamps, then write only older B.
            a.write_bytes(b'newer A')
            a.rename(str(a)+'.previous')
            run('s', 'B')
            self.assertEqual(a.read_bytes(), b'newer A')
            marker.write_bytes(b'RVQS1 B\nextra')
            os.utime(a, (1600000000, 1600000000))
            run('s', 'A')
            self.assertEqual(marker.read_bytes(), b'RVQS1 B\n')
            # Even if the card refuses a preference write, the current
            # process must still alternate without corrupting the record.
            Path(str(marker)+'.tmp').mkdir()
            run('ss', 'BA')
            self.assertEqual(marker.read_bytes(), b'RVQS1 B\n')

            # One more successful B, then a new process. The old preference
            # alone would pick B again. Equal timestamps cannot break the tie.
            run('s', 'B')
            for slot in (a, b):
                os.utime(slot, (1700000000, 1700000000))
            run('f', 'A')
            self.assertEqual(marker.read_bytes(), b'RVQS1 B\n')
            recovery = d/'save/quicksave-rotation.pending'
            self.assertEqual(recovery.read_bytes(), b'RVQS1 A\n')
            recovery.rename(str(recovery)+'.previous')
            run('s', 'A')
            self.assertEqual(recovery.read_bytes(), b'RVQS1 B\n')
            self.assertFalse(Path(str(recovery)+'.previous').exists())
            run('s', 'B')
            # Restore config writes. Keep the last good B through recovery.
            Path(str(marker)+'.tmp').rmdir()
            b.write_bytes(b'last good B')
            for slot in (a, b):
                os.utime(slot, (1700000000, 1700000000))
            run('s', 'A')
            self.assertEqual(b.read_bytes(), b'last good B')
            self.assertFalse(recovery.exists())
            self.assertEqual(marker.read_bytes(), b'RVQS1 B\n')
            run('s', 'B')
            self.assertEqual(marker.read_bytes(), b'RVQS1 A\n')

            # Mirrored case. A stale, truncated recovery cannot override
            # the primary. A missing slot still takes priority in Commando.
            recovery.write_bytes(b'RVQS1 B\nextra')
            run('f', 'A')
            Path(str(marker)+'.tmp').mkdir()
            run('s', 'A')
            for slot in (a, b):
                os.utime(slot, (1700000000, 1700000000))
            run('f', 'B')
            a.unlink()
            run('s', 'A')
            Path(str(marker)+'.tmp').rmdir()
            run('s', 'B')
            self.assertFalse(recovery.exists())

            # The config directory itself can be unavailable while the
            # save directory remains writable. Keep the normal marker intact.
            config = d/'config'
            config.rename(d/'config-away')
            config.write_bytes(b'not a directory')
            run('s', 'A')
            self.assertEqual(recovery.read_bytes(), b'RVQS1 B\n')
            self.assertEqual(config.read_bytes(), b'not a directory')
            config.unlink()
            (d/'config-away').rename(config)
            self.assertEqual(marker.read_bytes(), b'RVQS1 A\n')
            # The restored primary must supersede the pending copy even
            # if a new temporary file beside that copy cannot be opened.
            pending_tmp = Path(str(recovery)+'.tmp')
            pending_tmp.mkdir()
            run('s', 'B')
            self.assertFalse(recovery.exists())
            self.assertTrue(pending_tmp.is_dir())
            self.assertEqual(marker.read_bytes(), b'RVQS1 A\n')
            run('s', 'A')

    def test_atomic_round_trip_validation_and_failed_write(self):
        self.run_contract([])

    def test_vita_rename_refuses_existing_destination(self):
        self.run_contract(['-DRENEGADE_TEST_REFUSING_RENAME=1'])

    def run_contract(self, defines):
        source = r'''
#include <assert.h>
#include <string>
#include <sys/stat.h>
#include <fstream>
// Exercise the same profile headers as Vita against the separately
// compiled factory, including the non-replacing rename test platform.
#define __vita__ 1
#include "renegade_vita_user_settings.h"
#include "renegade_mission_ranks.h"
#include "renegade_movie_unlocks.h"
#undef __vita__
static std::string fail_restore, fail_stat;
static int syncs;
extern "C" int __real_fsync(int);
extern "C" int __wrap_fsync(int fd) {
 ++syncs;
 return __real_fsync(fd);
}
extern "C" int __real_rename(const char *, const char *);
extern "C" int __wrap_rename(const char *old_path, const char *new_path) {
 if (old_path == fail_restore) {
  fail_restore.clear();
  errno = EACCES;
  return -1;
 }
 return __real_rename(old_path, new_path);
}
extern "C" int __real_lstat(const char *, struct stat *);
extern "C" int __wrap_lstat(const char *path, struct stat *info) {
 if (path == fail_stat) {
  fail_stat.clear();
  errno = EIO;
  return -1;
 }
 return __real_lstat(path, info);
}
static std::string bytes(const std::string &path) {
 std::ifstream in(path, std::ios::binary);
 assert(in);
 return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
}
template<class Configure, class Write>
static void interrupted(const std::string &path, Configure configure, Write write) {
 const std::string backup = path + ".previous", expected = bytes(path);
 assert(!rename(path.c_str(), backup.c_str()));
 for (auto fault : {&fail_restore, &fail_stat}) {
  *fault = backup;
  assert(!configure() && fault->empty());
  assert(!write());
  assert(access(path.c_str(), F_OK) != 0 && errno == ENOENT);
  assert(bytes(backup) == expected);
 }
 assert(configure() && bytes(path) == expected);
 assert(access(backup.c_str(), F_OK) != 0 && errno == ENOENT);
 assert(write() && configure());
 // A corrupt primary must not consume a valid recovery copy.
 const auto committed = bytes(path);
 assert(!rename(path.c_str(), backup.c_str()));
 std::ofstream(path, std::ios::binary) << "incomplete";
 assert(!configure() && !write() && bytes(backup) == committed);
 assert(!unlink(path.c_str()) && configure() && bytes(path) == committed);
}
using namespace RenegadeVitaUserSettings;
int main(int argc, char **argv) {
 assert(argc == 2);
 {
  namespace R = RenegadeMissionRanks;
  const std::string ranks = std::string(argv[1]) + "/ranks.cfg";
  auto load = [&] { return R::Configure(ranks.c_str(), "Ranks"); };
  assert(load() && R::Set("M13", 3) && R::Set("M01", 4));
  interrupted(ranks, load, [&] {return R::Set("M03", 2);});
  assert(R::Get("M13") == 3 && R::Get("M01") == 4 && R::Get("M03") == 2);
  namespace M = RenegadeMovieUnlocks;
  const std::string movies = std::string(argv[1]) + "/movies.cfg";
  auto open = [&] { return M::Configure(movies.c_str(), "Movies"); };
  assert(open() && M::Set("first.bik", "one"));
  interrupted(movies, open, [&] {return M::Set("second.bik", "two");});
  char value[8];
  assert(M::Get("first.bik", value, sizeof(value)) && !strcmp(value, "one"));
  assert(M::Get("second.bik", value, sizeof(value)) && !strcmp(value, "two"));
 }
 const std::string path = std::string(argv[1]) + "/options.cfg";
 assert(Configure(path.c_str()));
 assert(State().record.value[0] == 0);
 Record r;
 assert(Parse("RVOPT1 3 37 22 50 100 1 0 1 1 12345 6789 0 2\n",r));
 assert(Save(r));
 r.value[3] = 65;
 assert(Save(r)); // Existing destination must be replaced atomically.
 State().record = Record{};
 assert(Configure(path.c_str()));
 assert(State().record.value[1] == 37 && State().record.value[3] == 65);
 assert(State().record.value[9] == 12345 && State().record.value[10] == 6789);
 // Both tabs submit, but only the dialog close may publish a record.
 const int before = syncs;
 {
  TabEdit edit;
  Record audio = TabEdit::Current(); audio.value[1] = 53;
  assert(TabEdit::Submit(audio) && State().record.value[1] == 37);
  Record perf = TabEdit::Current(); perf.value[12] = 1;
  assert(TabEdit::Submit(perf) && syncs == before && edit.Commit());
 }
 assert(syncs == before + 1 && Configure(path.c_str()));
 assert(State().record.value[1] == 53 && State().record.value[12] == 1);
 {
  TabEdit edit;
  assert(TabEdit::Submit(State().record) && edit.Commit());
 }
 {
  TabEdit edit;
  assert(TabEdit::Submit(r));
  Record invalid = TabEdit::Current(); invalid.value[12] = 3;
  assert(!TabEdit::Submit(invalid)); // A rejected tab aborts the whole edit.
 }
 assert(syncs == before + 1 && TabEdit::Current().value[1] == 53);
 assert(Save(r));
 // A full card must leave the old file intact. Each frame and the next
 // tab edit should keep the unrounded live choices until a retry works.
 const std::string saved_bytes = bytes(path);
 const std::string blocked = path + ".tmp";
 assert(!mkdir(blocked.c_str(), 0700));
 Record live = r;
 live.value[1] = 89;
 live.value[9] = 32123;
 live.value[11] = 1;
 live.value[0] |= Shadows;
 live.value[13] = 2;
 for (int i = 0; i < 2; ++i) {
  TabEdit edit;
  if (!i) assert(TabEdit::Submit(live));
  assert(!edit.Commit());
  assert(bytes(path) == saved_bytes);
  assert(!memcmp(State().record.value, live.value, sizeof(live.value)));
 }
 assert(!rmdir(blocked.c_str()));
 const int retry_start = syncs;
 for (int i = 0; i < 2; ++i) {
  TabEdit edit;
  assert(edit.Commit());
 }
 assert(syncs == retry_start + 1);
 assert(Configure(path.c_str()) && !memcmp(State().record.value, live.value, sizeof(live.value)));
 assert(Save(r));
 // A record of an earlier build stays readable and holds no shadow choice.
 Record shadows;
 assert(Parse("RVOPT1 3 37 22 50 100 1 0 1 1 12345 6789 0 2\n",shadows));
 assert(shadows.value[0] == (Audio | Performance) && shadows.value[12] == 2);
 assert(Parse("RVOPT2 7 37 22 50 100 1 0 1 1 12345 6789 0 2 3 1\n",shadows));
 assert(shadows.value[0] == (Audio | Performance | Shadows) && shadows.value[13] == 3 && shadows.value[14] == 1);
 const std::string second = path + "2";
 assert(Configure(second.c_str()) && Save(shadows));
 State().record = Record{};
 assert(Configure(second.c_str()) && memcmp(&State().record, &shadows, sizeof(shadows)) == 0);
 assert(remove(second.c_str()) == 0 && Configure(path.c_str()));
 const char *invalid[] = {
  "RVOPT2 3 37 22 50 100 1 0 1 1 12345 6789 0 2\n",
  "RVOPT2 7 37 22 50 100 1 0 1 1 12345 6789 0 2 4 1\n",
  "RVOPT2 7 37 22 50 100 1 0 1 1 12345 6789 0 2 3 2\n",
  "RVOPT2 8 37 22 50 100 1 0 1 1 12345 6789 0 2 3 1\n",
  "RVOPT1 3 37 22 50 100 1 0 1 1 12345 6789 0 2 3 1\n",
  "RVOPT3 3 37 22 50 100 1 0 1 1 12345 6789 0 2\n",
  "RVOPT1 4 37 22 50 100 1 0 1 1 12345 6789 0 2\n",
  "RVOPT1 3 101 22 50 100 1 0 1 1 12345 6789 0 2\n",
  "RVOPT1 3 -1 22 50 100 1 0 1 1 12345 6789 0 2\n",
  "RVOPT1 3 37 22 50 100 1 2 1 1 12345 6789 0 2\n",
  "RVOPT1 3 37 22 50 100 1 0 1 1 4294967296 6789 0 2\n",
  "RVOPT1 3 37 22 50 100 1 0 1 1 12345 6789 3 2\n",
  "RVOPT1 3 37 22 50 100 1 0 1 1 12345 6789 0 3\n",
  "RVOPT1 3 37 22 50 100 1 0 1 1 12345 6789 0 2\nextra",
  "RVOPT1 3 37 22 50 100 1 0 1 1 12345 6789 0 2",
  "RVOPT1 3", "RVOPT1 ", ""
 };
 for (const char *bad : invalid) {
  Record unchanged = r;
  assert(!Parse(bad, unchanged));
  assert(memcmp(&r, &unchanged, sizeof(r)) == 0);
 }
 Record invalid_write = r; invalid_write.value[11] = 3;
 assert(!Save(invalid_write));
 assert(Configure(path.c_str()) && State().record.value[3] == 65);
 strcpy(State().path, (std::string(argv[1])+"/missing/options.cfg").c_str());
 assert(!Save(r));
 assert(Configure(path.c_str()) && State().record.value[9] == 12345);
 // Interrupted replace: only options.cfg.previous survives; Configure restores it.
 interrupted(path, [&] {return Configure(path.c_str());}, [&] {return Save(r);});
 assert(rename(path.c_str(), (path + ".previous").c_str()) == 0);
 State().record = Record{};
 assert(Configure(path.c_str()) && State().record.value[9] == 12345);
 FILE *file = fopen(path.c_str(), "wb"); assert(file);
 assert(fwrite("RVOPT1 3\0ignored", 1, 16, file) == 16); fclose(file);
 assert(!Configure(path.c_str()) && State().record.value[0] == 0);
 const std::string rejected = bytes(path);
 {
  TabEdit edit;
  assert(TabEdit::Submit(live) && !edit.Commit());
  assert(State().record.value[9] == 32123 && bytes(path) == rejected);
 }
 puts("Vita user preferences: replacement, malformed/corrupt data, failed writes and exact budgets PASS");
}
'''
        with tempfile.TemporaryDirectory(prefix='vita-options-contract-') as folder:
            directory = Path(folder)
            (directory/'main.cpp').write_text(source)
            subprocess.run(['g++','-std=c++17','-Wall','-Wextra','-Werror',
                            '-fsanitize=address,undefined','-fno-omit-frame-pointer','-fno-pie','-no-pie',
                            '-I'+str(ROOT/'port/platform'),'-I'+str(ROOT/'port/filesystem'),str(directory/'main.cpp'),
                            '-o',str(directory/'main.o'),'-c'],check=True)
            # Link the real replacement owner (and its staged wwlib deps).
            subprocess.run(['g++','-std=c++17',*defines,'-D_UNIX=1','-DRENEGADE_VITA_PORT=1',
                            '-DNDEBUG=1','-fno-strict-aliasing','-w',
                            '-fsanitize=address,undefined','-fno-omit-frame-pointer','-fno-pie','-no-pie',
                            '-include',str(ROOT/'port/compatibility/include/msvc_compat.h'),
                            '-I'+str(ROOT/'port/compatibility/include'),
                            '-I'+str(ROOT/'port/filesystem'),
                            '-I'+str(STAGE/'wwlib'),'-I'+str(STAGE/'wwmath'),
                            '-I'+str(UPSTREAM/'wwdebug'),'-I'+str(UPSTREAM/'wwlib'),
                            str(directory/'main.o'),
                            str(ROOT/'port/filesystem/renegade_file_factory.cpp'),
                            str(ROOT/'port/filesystem/renegade_paths.cpp'),
                            str(STAGE/'wwlib/rawfile.cpp'),str(STAGE/'wwlib/bufffile.cpp'),
                            str(STAGE/'wwlib/wwstring.cpp'),str(STAGE/'wwlib/chunkio.cpp'),
                            '-Wl,--wrap=rename', '-Wl,--wrap=lstat', '-Wl,--wrap=fsync',
                            '-o',str(directory/'test')],check=True)
            subprocess.run([str(directory/'test'),str(directory)],check=True,
                           env={**os.environ,'ASAN_OPTIONS':'detect_leaks=1:halt_on_error=1',
                                'UBSAN_OPTIONS':'halt_on_error=1'})

if __name__ == '__main__': unittest.main()

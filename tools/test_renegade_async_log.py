"""Execute the background runtime-log ring and pin its game-thread contract."""
from pathlib import Path
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


def function(source, start):
    begin = source.index(start)
    return source[begin:source.index('\n}\n', begin) + 3]


# The console's file calls round the unchanged functions of the title.
WRITER = r'''
#include <cassert>
#include <cstdio>
#include <string>
#include <unistd.h>
#include "renegade_async_log.h"
typedef int SceUID;
enum { SCE_O_WRONLY = 1, SCE_O_CREAT = 2, SCE_O_APPEND = 4 };
static const char *const kLogPath = "log";
static std::string g_card;
static int g_next = 1, g_alive = 0, g_open = 0, g_calls = 0;
static bool g_full = false;
static int g_sync_failures = 0;
static SceUID sceIoOpen(const char *, int flags, int) { assert(flags == 7); ++g_open; return g_alive = g_next++; }
static int sceIoClose(SceUID) { --g_open; return 0; }
static int sceIoWrite(SceUID file, const char *data, unsigned length)
{
	++g_calls;
	if (file != g_alive || g_full) return -1;
	if (length > 7U) length = 7U; // the card takes a part
	g_card.append(data, length);
	return static_cast<int>(length);
}
static int sceIoSyncByFd(SceUID file, int) {
    if (g_sync_failures > 0) { --g_sync_failures; return -1; }
    return file == g_alive ? 0 : -1;
}
static SceUID g_runtime_log_writer_file = -1;
static RenegadeAsyncLogRing g_runtime_log_ring;
static bool Start_Runtime_Log_Writer() { return true; }
#include "writer.inc"
static void *Writer(void *) { g_runtime_log_ring.Run(5U); return NULL; }
int main()
{
	g_runtime_log_ring.Configure(Runtime_Log_Writer_Write, Runtime_Log_Writer_Sync, NULL);
	pthread_t thread;
	assert(pthread_create(&thread, NULL, Writer, NULL) == 0);
	g_runtime_log_ring.Mark_Running();
	const auto log = [](const char *line) { return Renegade_Runtime_Log_Enqueue(line, static_cast<unsigned>(strlen(line))); };
	assert(log("before standby\n"));
	g_runtime_log_ring.Flush();
	g_alive = 0; // the handle died while the console slept
	assert(log("after standby\n"));
	g_runtime_log_ring.Flush();
	assert(!g_runtime_log_ring.Failed() && g_card == "before standby\nafter standby\n" && g_open == 1);
	assert(Runtime_Log_Writer_Sync(NULL));
	g_alive = 0; // the same, noticed by the sync first
	assert(Runtime_Log_Writer_Sync(NULL) && log("and again\n"));
	g_runtime_log_ring.Flush();
	assert(!g_runtime_log_ring.Failed() && g_card.substr(g_card.size() - 10U) == "and again\n" && g_open == 1);
	g_sync_failures = 2;
	assert(!Runtime_Log_Writer_Sync(NULL)); // reopening alone is not a sync
	g_sync_failures = 1;
	assert(Runtime_Log_Writer_Sync(NULL));
	// A full card ends the writer after a second handle. Outside play the caller
	// writes for itself as before, during held play it never touches the card.
	g_full = true;
	log("too much\n");
	for (int i = 0; i < 200 && !g_runtime_log_ring.Failed(); ++i) usleep(5000U);
	assert(g_runtime_log_ring.Failed() && !log("loading\n"));
	g_runtime_log_ring.Frame_Tick();
	assert(!log("play without the hold\n"));
	g_runtime_log_ring.Set_Frame_Hold(30000U);
	const int calls = g_calls;
	for (int i = 0; i < 1000; ++i) { g_runtime_log_ring.Frame_Tick(); assert(log("play\n")); }
	assert(g_calls == calls && g_open == 1);
	pthread_join(thread, NULL);
	puts("log writer PASS");
}
'''


class AsyncRuntimeLogTests(unittest.TestCase):
    def test_incomplete_async_flush_never_uses_direct_storage(self):
        runtime = (ROOT / 'port/platform/vita/a30_vita_runtime.cpp').read_text()
        body = function(runtime, 'int Sync_Runtime_Log_File()')
        program = r'''
#include <cassert>
using SceUID = int;
enum RenegadeRuntimeLogFlushResult { RENEGADE_LOG_DIRECT, RENEGADE_LOG_DURABLE, RENEGADE_LOG_INCOMPLETE, RENEGADE_LOG_FAILED };
static RenegadeRuntimeLogFlushResult outcome;
static bool gA30RuntimeLogDirectDirty;
static int opens, syncs, handle = 3, sync_result = 0;
RenegadeRuntimeLogFlushResult Renegade_Runtime_Log_Flush() { return outcome; }
SceUID Ensure_Runtime_Log_File() { ++opens; return handle; }
int sceIoSyncByFd(SceUID, int) { ++syncs; return sync_result; }
@BODY@
int main() {
    outcome = RENEGADE_LOG_INCOMPLETE;
    assert(Sync_Runtime_Log_File() < 0 && opens == 0 && syncs == 0);
    outcome = RENEGADE_LOG_DURABLE;
    assert(Sync_Runtime_Log_File() == 0 && opens == 0 && syncs == 0);
    gA30RuntimeLogDirectDirty = true; // direct bytes must receive their own sync
    assert(Sync_Runtime_Log_File() == 0 && opens == 1 && syncs == 1 && !gA30RuntimeLogDirectDirty);
    outcome = RENEGADE_LOG_DIRECT;
    assert(Sync_Runtime_Log_File() == 0 && opens == 2 && syncs == 2);
    handle = -5;
    assert(Sync_Runtime_Log_File() == -5 && opens == 3 && syncs == 2);
    handle = 3; sync_result = -7; gA30RuntimeLogDirectDirty = true;
    assert(Sync_Runtime_Log_File() == -7 && opens == 4 && syncs == 3 && gA30RuntimeLogDirectDirty);
    outcome = RENEGADE_LOG_INCOMPLETE;
    assert(Sync_Runtime_Log_File() < 0 && opens == 4 && syncs == 3 && gA30RuntimeLogDirectDirty);
    outcome = RENEGADE_LOG_FAILED; sync_result = 0;
    assert(Sync_Runtime_Log_File() < 0 && opens == 5 && syncs == 4 && !gA30RuntimeLogDirectDirty);
    assert(Sync_Runtime_Log_File() < 0 && opens == 5 && syncs == 4);
}
'''
        with tempfile.TemporaryDirectory() as directory:
            source = Path(directory) / 'flush.cpp'
            source.write_text(program.replace('@BODY@', body))
            binary = Path(directory) / 'flush'
            subprocess.run(['c++', '-std=c++17', '-fsanitize=address,undefined',
                            '-DRENEGADE_VITA_M00_DEMO=0', str(source), '-o', str(binary)], check=True)
            subprocess.run([str(binary)], check=True)

    def test_a_dead_handle_is_replaced_and_a_full_card_leaves_play_alone(self):
        platform = (ROOT / 'port/platform/vita/vita_platform.cpp').read_text()
        text = ''.join(function(platform, start) for start in (
            'bool Open_Runtime_Log_Writer_File()', 'bool Runtime_Log_Writer_Write(',
            'bool Runtime_Log_Writer_Sync(', 'bool Renegade_Runtime_Log_Enqueue('))
        for wrong, right in (('', ''), ('if (reopened || !Open_Runtime_Log_Writer_File()) return false;', 'return false;'),
                             ('(Open_Runtime_Log_Writer_File() && sceIoSyncByFd(g_runtime_log_writer_file, 0) >= 0)', 'Open_Runtime_Log_Writer_File()'),
                             (' || g_runtime_log_ring.Holds_Play()', '')):
            with self.subTest(wrong=wrong), tempfile.TemporaryDirectory(prefix='renegade-log-writer-') as folder:
                self.assertIn(wrong, text)
                (Path(folder) / 'writer.inc').write_text(text.replace(wrong, right) if wrong else text)
                (Path(folder) / 'main.cpp').write_text(WRITER)
                subprocess.run(['g++', '-std=c++17', '-O1', '-g', '-fsanitize=address,undefined', '-pthread',
                                '-I' + folder, '-I' + str(ROOT / 'port/platform'), str(Path(folder) / 'main.cpp'),
                                '-o', str(Path(folder) / 'test')], check=True)
                result = subprocess.run([str(Path(folder) / 'test')], capture_output=True, text=True, timeout=60)
                self.assertEqual('log writer PASS' in result.stdout, not wrong, result.stderr)

    def test_ring_under_sanitizers(self):
        for sanitizer in ('address,undefined', 'thread'):
            with self.subTest(sanitizer=sanitizer), \
                    tempfile.TemporaryDirectory(prefix='renegade-async-log-') as folder:
                binary = Path(folder) / 'test'
                subprocess.run(['g++', '-std=c++17', '-O1', '-g', '-fsanitize=' + sanitizer,
                                '-fno-omit-frame-pointer', '-Wall', '-Wextra', '-Werror',
                                '-pthread', '-I' + str(ROOT / 'port/platform'),
                                '-I' + str(ROOT / 'port/developer'),
                                str(ROOT / 'tools/renegade_async_log_test.cpp'),
                                '-o', str(binary)], check=True)
                subprocess.run([str(binary)], check=True, timeout=120)

    def test_kept_lines_are_those_the_title_writes(self):
        kept = (ROOT / 'port/developer/kept_log_lines.h').read_text()
        pilot = (ROOT / 'port/developer/campaign_pilot.cpp').read_text()
        for line in ('"A4 campaign pilot: %s", text', 'Say("t=%.2f pos=%.1f,%.1f,%.1f %s"', 'Log("goal_begin ',
                     'Log("goal_done ', 'Log("assist teleport ', 'Log("assist skip '):
            self.assertIn(line, pilot)
        for path, start in (('port/platform/renegade_directinput.cpp', 'A4 physical input: '),
                            ('port/developer/run_recorder.cpp', 'Run recorder: '),
                            ('port/platform/vita/a31_vita_runtime.cpp', 'A4 campaign pilot: '),
                            ('port/platform/vita/renegade_vita_frame_profile.cpp', 'A4 frames: ')):
            self.assertIn(f'"{start}', (ROOT / path).read_text())
            self.assertIn(f'"{start}"', kept)

    def test_only_development_builds_keep_lines(self):
        platform = (ROOT / 'port/platform/vita/vita_platform.cpp').read_text()
        switch = '#if RENEGADE_VITA_DEVELOPMENT_CHECKPOINT\n'
        self.assertIn(switch + '#include "kept_log_lines.h"\n#endif\n', platform)
        self.assertIn(switch + '\t\tg_runtime_log_ring.Set_Kept_Lines(RenegadeKeptLogLines::Keep, '
                      'RenegadeKeptLogLines::kNames);\n#endif\n', platform)
        self.assertEqual(platform.count('RenegadeKeptLogLines'), 2)
        # Several files share the ring. One of them does not know the switch,
        # so the class must not depend on it.
        self.assertNotIn('DEVELOPMENT_CHECKPOINT', (ROOT / 'port/platform/renegade_async_log.h').read_text())
        cmake = (ROOT / 'CMakeLists.txt').read_text()
        listed = cmake[:cmake.index('RENEGADE_VITA_DEVELOPMENT_CHECKPOINT=$<BOOL:')]
        self.assertIn('port/platform/vita/vita_platform.cpp', listed[listed.rindex('set_property(SOURCE'):])

    def test_game_thread_paths_enqueue_instead_of_syncing(self):
        platform = (ROOT / 'port/platform/vita/vita_platform.cpp').read_text()
        breadcrumb = platform[platform.index('int Vita_Append_A22_Runtime_Breadcrumb('):]
        enqueue = breadcrumb.index('if (Renegade_Runtime_Log_Enqueue(queued, length)) return 0;')
        self.assertLess(enqueue, breadcrumb.index('Write_Durable_Log_Line(file, line, length)'))
        self.assertIn('SCE_KERNEL_CPU_MASK_USER_2', platform)
        runtime = (ROOT / 'port/platform/vita/a30_vita_runtime.cpp').read_text()
        write = runtime[runtime.index('int Write_Runtime_Log_Line('):
                        runtime.index('int Sync_Runtime_Log_File()')]
        self.assertLess(write.index('Renegade_Runtime_Log_Enqueue(line, length)'),
                        write.index('sceIoWrite'))
        interactive = (ROOT / 'port/platform/vita/a31_vita_runtime.cpp').read_text()
        checkpoint = interactive[interactive.index('Log_Audio_Runtime_Statistics("checkpoint"'):]
        checkpoint = checkpoint[:checkpoint.index('\n\t\t\t\t}')]
        self.assertNotIn('A30_Vita_Log_Flush();', checkpoint)
        # The hold follows gameplay frames, so loading and hangs write normally.
        self.assertEqual(interactive.count('Renegade_Runtime_Log_Frame_Tick();'), 1)
        self.assertIn('++result.frames;\n#if !RENEGADE_VITA_M00_DEMO\n'
                      '\t\t\t\tRenegade_Runtime_Log_Frame_Tick();', interactive)
        self.assertIn('RENEGADE_QUIET_STORAGE_FLAG_PATH, !RENEGADE_VITA_DEVELOPMENT_CHECKPOINT)', interactive)
        self.assertIn('Renegade_Runtime_Log_Set_Frame_Hold(quiet_storage_ms);', interactive)
        self.assertIn('A35_Campaign_Flight_Set_Gameplay_Flush_Interval(quiet_storage_ms);', interactive)
        main = (ROOT / 'port/platform/vita/a30_main.cpp').read_text()
        self.assertEqual(main.count('A30_Vita_Log_Flush();\n\tsceKernelExitProcess(exit_code);'), 1)


if __name__ == '__main__':
    unittest.main()

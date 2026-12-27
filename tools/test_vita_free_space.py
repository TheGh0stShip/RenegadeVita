"""What the title learns about free space on the card, call by call as the console answers."""
from pathlib import Path
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "port/filesystem/renegade_find_files.cpp"

PROGRAM = r"""
#include <assert.h>
#include <atomic>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <string>
typedef int64_t SceOff;
struct SceIoDevInfo { SceOff max_size, free_size; unsigned cluster_size; void *unk; };
struct { const char *user; } Roots;
static int device_result, manager_result, device_calls, manager_calls;
static SceIoDevInfo device_info;
static uint64_t manager_total, manager_free;
static std::string logged;
int sceIoDevctl(const char *device, unsigned command, const void *in, int in_size, void *out, int out_size)
{
	assert(strcmp(device, "ux0:") == 0 && command == 0x3001 && in == NULL && in_size == 0 && out_size == sizeof(SceIoDevInfo));
	++device_calls;
	if (device_result >= 0) memcpy(out, &device_info, sizeof(device_info));
	return device_result;
}
int sceAppMgrGetDevInfo(const char *device, uint64_t *total, uint64_t *available)
{
	assert(strcmp(device, "ux0:") == 0);
	++manager_calls;
	if (manager_result >= 0) { *total = manager_total; *available = manager_free; }
	return manager_result;
}
int A30_Vita_Log(const char *format, ...)
{
	char text[256];
	va_list args;
	va_start(args, format);
	vsnprintf(text, sizeof(text), format, args);
	va_end(args);
	logged += text;
	return 0;
}
#define __vita__ 1
#include "function.inc"
int main(int count, char **)
{
	uint64_t bytes = 7;
	assert(!Renegade_Get_User_Free_Space(bytes) && bytes == 0);
	Roots.user = "uma0:data/renegade/user";
	assert(!Renegade_Get_User_Free_Space(bytes) && device_calls == 0 && manager_calls == 0);
	Roots.user = "ux0:data/renegade/user";
	const uint64_t total = 60ULL << 30, left = 5ULL << 30;
	// A title without extended permissions: the device refuses, the manager answers.
	device_result = static_cast<int>(0x80010001U);
	manager_total = total;
	manager_free = left;
	if (count > 1) manager_result = static_cast<int>(0x80802013U);
	const bool known = Renegade_Get_User_Free_Space(bytes);
	if (count > 1) {
		assert(!known && bytes == 0);
		assert(logged == "A4 free space: known=0 source=none device=80010001 manager=80802013 free=0 total=0\n");
		return 0;
	}
	assert(known && bytes == left);
	assert(logged == "A4 free space: known=1 source=manager device=80010001 manager=00000000 free=5368709120 total=64424509440\n");
	// A full card is an answer too.
	manager_free = 0;
	assert(Renegade_Get_User_Free_Space(bytes) && bytes == 0);
	// Nonsense is none.
	manager_free = total + 1;
	assert(!Renegade_Get_User_Free_Space(bytes) && bytes == 0);
	manager_total = manager_free = 0;
	assert(!Renegade_Get_User_Free_Space(bytes) && bytes == 0);
	// The device's own answer is enough.
	manager_calls = 0;
	device_result = 0;
	device_info.max_size = total;
	device_info.free_size = left - 1;
	assert(Renegade_Get_User_Free_Space(bytes) && bytes == left - 1 && manager_calls == 0);
	// Success without content is not an answer.
	device_info.max_size = device_info.free_size = 0;
	manager_total = total;
	manager_free = left;
	assert(Renegade_Get_User_Free_Space(bytes) && bytes == left && manager_calls == 1);
	assert(logged.find('\n') == logged.size() - 1);	// one line in a run
	return 0;
}
"""


def run(function, *words):
    with tempfile.TemporaryDirectory(prefix="renegade-free-space-") as folder:
        (Path(folder) / "function.inc").write_text(function)
        subprocess.run(["g++", "-std=c++17", "-O1", "-g", "-Wall", "-Werror", "-fsanitize=address,undefined",
                        "-fno-sanitize-recover=all", "-I", folder, "-x", "c++", "-", "-o", folder + "/test"],
                       input=PROGRAM, text=True, check=True)
        return subprocess.run([folder + "/test", *words], capture_output=True, text=True, timeout=60)


class VitaFreeSpaceTests(unittest.TestCase):
    def setUp(self):
        text = SOURCE.read_text()
        start = text.index("bool Renegade_Get_User_Free_Space(uint64_t &bytes)")
        self.function = text[start:text.index("\n}\n", start) + 3]

    def test_a_title_without_extended_permissions_gets_an_answer(self):
        result = run(self.function)
        self.assertEqual(result.returncode, 0, result.stderr)

    def test_no_answer_at_all_leaves_both_codes_in_the_log(self):
        result = run(self.function, "none")
        self.assertEqual(result.returncode, 0, result.stderr)

    def test_the_device_alone_is_noticed(self):
        call = 'sceAppMgrGetDevInfo("ux0:", &total, &available)'
        self.assertEqual(self.function.count(call), 1)
        self.assertNotEqual(run(self.function.replace(call, "-1")).returncode, 0)


if __name__ == "__main__":
    unittest.main()

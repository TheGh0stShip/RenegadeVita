"""The local input channel of development runs: what it takes, refuses and says."""
from pathlib import Path
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
HEADER = ROOT / "port/platform/renegade_vita_dev_input.h"

FAKES = {
    "psp2/ctrl.h": """#pragma once
#include <stdint.h>
enum { SCE_CTRL_SELECT = 0x1, SCE_CTRL_L3 = 0x2, SCE_CTRL_R3 = 0x4, SCE_CTRL_START = 0x8, SCE_CTRL_CROSS = 0x4000 };
struct SceCtrlData { uint32_t buttons; uint8_t lx, ly, rx, ry; };
""",
    "psp2/io/fcntl.h": """#pragma once
#include <stdint.h>
typedef int SceUID; typedef int64_t SceOff; typedef unsigned SceSize;
enum { SCE_O_RDONLY = 1, SCE_O_WRONLY = 2, SCE_O_CREAT = 4, SCE_O_TRUNC = 8 };
int sceIoOpen(const char *, int, int); int sceIoRead(int, void *, SceSize);
int sceIoWrite(int, const void *, SceSize); int sceIoClose(int); int sceIoRemove(const char *);
""",
    "psp2/io/stat.h": """#pragma once
struct SceDateTime { unsigned short year, month, day, hour, minute, second; unsigned microsecond; };
struct SceIoStat { SceOff st_size; SceDateTime st_mtime; };
int sceIoGetstat(const char *, SceIoStat *);
""",
    "psp2/kernel/processmgr.h": "#pragma once\n#include <stdint.h>\nuint64_t sceKernelGetProcessTimeWide();\n",
    "psp2/rtc.h": "#pragma once\n#include <stdint.h>\nstruct SceRtcTick { uint64_t tick; };\nint sceRtcGetCurrentTick(SceRtcTick *);\n",
    "vita_runtime_log.h": "#pragma once\nvoid Vita_Append_A22_Runtime_Breadcrumb(const char *, const char *, ...);\n",
    "renegade_vita_frame_profile.h": "#pragma once\n#define RENEGADE_FRAME_PROFILE(name) ((void)0)\n",
}

PROGRAM = r"""
#include "renegade_vita_dev_input.h"
#include <assert.h>
#include <stdarg.h>
#include <map>
#include <string>
using namespace RenegadeVitaDevInput;
struct File { std::string data; unsigned written; };
static std::map<std::string, File> files;
static std::string names[8], logged;
static uint64_t now = 1000000;
static unsigned writes;
int sceIoOpen(const char *path, int flags, int)
{
	if (flags & SCE_O_WRONLY) files[path] = File{"", ++writes};
	if (!files.count(path)) return -1;
	for (int i = 0; i < 8; ++i) if (names[i].empty()) { names[i] = path; return i; }
	return -1;
}
int sceIoRead(int file, void *to, SceSize size)
{
	const std::string &data = files[names[file]].data;
	const unsigned count = data.size() < size ? data.size() : size;
	memcpy(to, data.data(), count);
	return count;
}
int sceIoWrite(int file, const void *from, SceSize size) { files[names[file]].data.assign(static_cast<const char *>(from), size); return size; }
int sceIoClose(int file) { names[file].clear(); return 0; }
int sceIoRemove(const char *path) { return files.erase(path) ? 0 : -1; }
int sceIoGetstat(const char *path, SceIoStat *status)
{
	if (!files.count(path)) return -1;
	status->st_size = files[path].data.size();
	status->st_mtime.microsecond = files[path].written;
	return 0;
}
uint64_t sceKernelGetProcessTimeWide() { return now; }
int sceRtcGetCurrentTick(SceRtcTick *tick) { tick->tick = 0xAB; return 0; }
void Vita_Append_A22_Runtime_Breadcrumb(const char *, const char *format, ...)
{
	char text[256];
	va_list args;
	va_start(args, format);
	vsnprintf(text, sizeof(text), format, args);
	va_end(args);
	logged += std::string(text) + "\n";
}
static uint32_t Send(const char *rest)
{
	files[kCommand] = File{std::string("RVDEV1 00000000000000ab ") + rest, ++writes};
	logged.clear();
	uint32_t seen = 0;
	for (int frame = 0; frame < 12; ++frame) {
		now += 33000;
		SceCtrlData controller = {0, 128, 128, 128, 128};
		Apply(controller);
		seen |= controller.buttons;
	}
	return seen;
}
static bool Says(const char *text) { return logged.find(text) != std::string::npos; }
int main()
{
	files[kEnable] = File{"RVDEV1\n", ++writes};
	Initialize(true);
	assert(Get_State().enabled && files.count(kSession));
	// Every button that the title reads, each alone.
	unsigned sequence = 0;
	char text[96];
	for (uint32_t button = 1; button <= 0x8000U; button <<= 1) {
		if (button == 0x400U || button == 0x800U) continue;
		snprintf(text, sizeof(text), "%u %u 128 128 128 128 200\n", ++sequence, button);
		assert(Send(text) == button);
		assert(Says("accepted sequence=") && !Says("refused"));
	}
	// What the title does not know is refused, once, and with the reason.
	snprintf(text, sizeof(text), "%u %u 128 128 128 128 200\n", sequence + 1, 0x10001U);
	assert(Send(text) == 0);
	assert(Says("refused sequence=15 buttons=00010001 unknown_buttons=00010000 ") && !Says("accepted"));
	assert(logged.find("refused") == logged.rfind("refused"));
	snprintf(text, sizeof(text), "%u 1 128 128 128 128 3001\n", sequence + 1);
	assert(Send(text) == 0 && Says("unknown_buttons=00000000 axes=128/128/128/128 hold_ms=3001"));
	snprintf(text, sizeof(text), "%u 1 300 128 128 128 200\n", sequence + 1);
	assert(Send(text) == 0 && Says("axes=300/128/128/128"));
	// The number is still free, and an old one is neither used nor worth a line.
	snprintf(text, sizeof(text), "%u 16384 128 128 128 128 200\n", sequence + 1);
	assert(Send(text) == SCE_CTRL_CROSS && Says("accepted sequence=15"));
	assert(Send("3 1 128 128 128 128 200\n") == 0 && logged.empty());
	// The real Start button ends the channel.
	SceCtrlData controller = {SCE_CTRL_START, 128, 128, 128, 128};
	Apply(controller);
	assert(controller.buttons == SCE_CTRL_START && !Get_State().enabled && Says("local input channel stopped"));
	return 0;
}
"""


def run(header):
    with tempfile.TemporaryDirectory(prefix="renegade-dev-input-") as folder:
        root = Path(folder)
        for name, text in FAKES.items():
            (root / name).parent.mkdir(parents=True, exist_ok=True)
            (root / name).write_text(text)
        (root / HEADER.name).write_text(header)
        subprocess.run(["g++", "-std=c++17", "-O1", "-g", "-Wall", "-Werror", "-fsanitize=address,undefined",
                        "-fno-sanitize-recover=all", "-I", folder, "-x", "c++", "-", "-o", str(root / "test")],
                       input=PROGRAM, text=True, check=True)
        return subprocess.run([str(root / "test")], capture_output=True, text=True, timeout=60)


class VitaDevInputTests(unittest.TestCase):
    def test_commands(self):
        result = run(HEADER.read_text())
        self.assertEqual(result.returncode, 0, result.stderr)

    def test_the_old_mask_is_noticed(self):
        text = HEADER.read_text()
        self.assertEqual(text.count("0x0000f3ffU"), 1)
        self.assertNotEqual(run(text.replace("0x0000f3ffU", "0x0000f3f9U")).returncode, 0)


if __name__ == "__main__":
    unittest.main()

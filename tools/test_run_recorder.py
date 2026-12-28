"""The run recorder: which pictures it takes, what it writes, and that release builds have none of it."""
import re
import struct
import subprocess
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
INCLUDES = [f"-I{ROOT / name}" for name in (
    "port/developer", "port/platform", "port/platform/vita", "port/filesystem",
    "port/renderer/vita", "port/compatibility/include", "port/validation")]
FLAGS = ["-std=gnu++17", "-O1", "-g", "-Wall", "-Wextra", "-Werror", "-fsanitize=address,undefined",
         "-fno-sanitize-recover=all"]

POLICY = r'''
#include "run_recorder_policy.h"
#include <initializer_list>
using namespace RunRecorderPolicy;
#define CHECK(test) do { if (!(test)) { printf("line %d: %s\n", __LINE__, #test); return 1; } } while (0)

static const uint64_t S = 1000000U;
static const Stills::Limits LIMITS = {8U, 1000U, 500U, 500000U, 3U};

static Options Every(unsigned seconds) { Options options = {seconds, 0U}; return options; }

static int Request_File()
{
	Options options;
	CHECK(Parse_Request("RVEV1 stills=15\n", 16U, options) && options.still_seconds == 15U);
	CHECK(Parse_Request("RVEV1 stills=600\r\n", 18U, options) && options.still_seconds == 600U);
	CHECK(Parse_Request("RVEV1 stills=0\n", 15U, options) && options.still_seconds == 0U && options.video_rate == 0U);
	CHECK(Parse_Request("RVEV1 stills=15 video=10\n", 25U, options) && options.still_seconds == 15U && options.video_rate == 10U);
	CHECK(Parse_Request("RVEV1 stills=0 video=1\r\n", 24U, options) && options.still_seconds == 0U && options.video_rate == 1U);
	const char *const bad[] = {"", "RVEV1 stills=15", "RVEV1 stills=\n", "RVEV1 stills=\r\n", "RVEV1 stills=1\n",
		"RVEV1 stills=601\n", "RVEV1 stills=0015\n", "RVEV1 stills=-5\n", "RVEV1 stills=15 \n",
		"RVEV1 stills=15\nx", "RVEV1 stills=15\n\n", "RVEV2 stills=15\n", "RVEV1 clips=15\n", "\n", "\r\n",
		"RVEV1 stills=15 video=0\n", "RVEV1 stills=15 video=61\n", "RVEV1 stills=15 video=\n", "RVEV1 stills=15 \n",
		"RVEV1 stills=0 audio=1\n", "RVEV1 stills=0 video=60 audio=2\n",
		"RVEV1 stills=15 video=10 \n", "RVEV1 stills=15 video=10 video=10\n", "RVEV1 video=10\n", "RVEV1 stills=15  video=10\n"};
	for (const char *text : bad) {
		CHECK(!Parse_Request(text, strlen(text), options));
		CHECK(options.still_seconds == 0U);
	}
	CHECK(!Parse_Request(NULL, 16U, options));
	return 0;
}

static int Names()
{
	const struct { const char *line, *reason; } lines[] = {
		{"goal_done 3 reach 10,20,30 seconds=4.0", "goal_done_3"},
		{"assist key 4", "assist_key_4"},
		{"assist key 4 withheld for pickup", "assist_key_4"},
		{"assist all_weapons", "assist_all_weapons"},
		{"assist teleport from 1.0,2.0,3.0 to 4.0,5.0,6.0 goal=2 reason=walk", "assist_teleport"},
		{"assist skip goal=3 use lift", "assist_skip"},
		{"stuck count=2 wanted=1.0,2.0,3.0", "stuck"},
		{"recover attempt=1 detour=1.0,2.0,3.0", "recover"},
		{"goal_done", "goal_done"}};
	char reason[40];
	for (auto &entry : lines) {
		CHECK(Reason_From_Line(entry.line, reason, sizeof(reason)));
		CHECK(strcmp(reason, entry.reason) == 0);
	}
	const char *const ignored[] = {"", " ", "goal_begin 3 line=4", "hurt health=3", "goal_done3 x", "stuck_count", "path_slow"};
	for (const char *line : ignored)
		CHECK(!Reason_From_Line(line, reason, sizeof(reason)));
	CHECK(!Reason_From_Line(NULL, reason, sizeof(reason)));
	char tiny[6];
	CHECK(Reason_From_Line("assist teleport", tiny, sizeof(tiny)) && strcmp(tiny, "assis") == 0);

	char mission[Stills::MISSION_CAPACITY];
	Mission_Name("M13.mix", mission, sizeof(mission)); CHECK(strcmp(mission, "M13") == 0);
	Mission_Name("Data\\M00_Tutorial.mix", mission, sizeof(mission)); CHECK(strcmp(mission, "M00_Tutorial") == 0);
	Mission_Name("save/a b.sav", mission, sizeof(mission)); CHECK(strcmp(mission, "a_b") == 0);
	Mission_Name("", mission, sizeof(mission)); CHECK(strcmp(mission, "_") == 0);
	Mission_Name(NULL, mission, sizeof(mission)); CHECK(strcmp(mission, "_") == 0);
	return 0;
}

static int Timer_And_Events()
{
	Stills stills;
	Stills::Shot shot;
	char file[160];
	stills.Request("early", 0U);
	CHECK(!stills.Active() && !stills.Next("M13.mix", 1U, 100U * S, true, true, shot));

	stills.Start(Every(15U), LIMITS, 100U * S);
	CHECK(!stills.Next("M13.mix", 1U, 114U * S, true, false, shot));
	CHECK(stills.Next("M13.mix", 450U, 115U * S, true, false, shot));
	CHECK(Still_File_Name(shot, file, sizeof(file)) && strcmp(file, "0001-M13-f000450-s0015-timer.bmp") == 0);
	CHECK(shot.merged == 0U && !stills.Next("M13.mix", 451U, 115U * S + 33333U, true, false, shot));

	// A burst becomes one picture that names every reason once, and any
	// picture starts the period again.
	stills.Request("goal_done_1", 120U * S);
	stills.Request("assist_key_1", 120U * S);
	stills.Request("goal_done_1", 120U * S);
	CHECK(stills.Next("M13.mix", 600U, 120U * S, true, false, shot));
	CHECK(Still_File_Name(shot, file, sizeof(file)) &&
		strcmp(file, "0002-M13-f000600-s0020-goal_done_1-assist_key_1.bmp") == 0);
	CHECK(shot.merged == 2U && shot.requested_frame == 451U);
	CHECK(!stills.Next("M13.mix", 601U, 134U * S, true, false, shot));

	// While the writer works nothing is taken and nothing is lost.
	stills.Request("stuck", 135U * S - 1U);
	CHECK(!stills.Next("M13.mix", 602U, 136U * S, false, false, shot));
	stills.Request("recover", 136U * S);
	CHECK(stills.Next("M13.mix", 603U, 137U * S, true, false, shot));
	CHECK(strcmp(shot.reason, "stuck-recover") == 0 && shot.requested_frame == 601U && shot.frame == 603U);

	// Two pictures keep a distance; an event before a reload does not wait.
	stills.Request("death", 137U * S + 1000U);
	CHECK(!stills.Next("M13.mix", 604U, 137U * S + 1000U, true, false, shot));
	CHECK(!stills.Next("M13.mix", 604U, 137U * S + 1000U, false, true, shot));
	CHECK(stills.Next("M13.mix", 604U, 137U * S + 1000U, true, true, shot));

	// The first frames of a level are black; the picture comes later.
	stills.Request("level_start", 140U * S, 1500000U);
	CHECK(!stills.Next("M13.mix", 1U, 141U * S, true, false, shot));
	CHECK(stills.Next("M13.mix", 20U, 141U * S + 500000U, true, false, shot) && shot.number == 5U);

	// More reasons than a name holds.
	char reason[16];
	for (unsigned at = 0U; at < 40U; ++at) {
		snprintf(reason, sizeof(reason), "event_%u", at);
		stills.Request(reason, 150U * S);
	}
	CHECK(stills.Next("M00_Tutorial_With_A_Long_Name.mix", 4000000000U, 150U * S, true, false, shot));
	CHECK(shot.merged == 39U && strlen(shot.reason) < sizeof(shot.reason));
	CHECK(Still_File_Name(shot, file, sizeof(file)));

	stills.Start(Every(0U), LIMITS, 0U);
	CHECK(!stills.Next("M13.mix", 1U, 100000U * S, true, false, shot));
	stills.Request("goal_done_1", 100000U * S);
	CHECK(stills.Next("M13.mix", 1U, 100000U * S, true, false, shot));
	return 0;
}

static int Take(Stills &stills, uint64_t &now, bool event, Stills::Shot &shot)
{
	now += 20U * S;
	if (event) stills.Request("event", now);
	return stills.Next("M13.mix", 1U, now, true, false, shot) ? 1 : 0;
}

static int Limited()
{
	Stills stills;
	Stills::Shot shot;
	uint64_t now = 0U;

	// Eight pictures: six by the timer at most, the rest are for events.
	stills.Start(Every(15U), LIMITS, now);
	for (unsigned at = 0U; at < 6U; ++at) {
		CHECK(Take(stills, now, false, shot) == 1);
		stills.Finished(true, 10U, 10000U);
	}
	CHECK(stills.Timer_Stopped() && stills.Reached() == Stills::NONE && Take(stills, now, false, shot) == 0);
	for (unsigned at = 0U; at < 2U; ++at) {
		CHECK(Take(stills, now, true, shot) == 1);
		stills.Finished(true, 10U, 10000U);
	}
	CHECK(stills.Reached() == Stills::COUNT && Take(stills, now, true, shot) == 0);
	CHECK(stills.Written() == 8U && stills.Skipped() == 1U && stills.Bytes() == 80U);

	// Bytes: the next picture of the same size must still fit.
	stills.Start(Every(15U), LIMITS, now);
	CHECK(Take(stills, now, true, shot) == 1); stills.Finished(true, 400U, 10000U);
	CHECK(stills.Reached() == Stills::NONE && !stills.Timer_Stopped());
	CHECK(Take(stills, now, true, shot) == 1); stills.Finished(true, 400U, 10000U);
	CHECK(stills.Reached() == Stills::BYTES && Take(stills, now, true, shot) == 0);

	// The card keeps its free space.
	stills.Start(Every(15U), LIMITS, now);
	CHECK(Take(stills, now, true, shot) == 1); stills.Finished(true, 100U, 600U);
	CHECK(stills.Reached() == Stills::NONE);
	CHECK(Take(stills, now, true, shot) == 1); stills.Finished(true, 100U, 599U);
	CHECK(stills.Reached() == Stills::SPACE);

	// Three failures in a row end it, single ones do not.
	stills.Start(Every(15U), LIMITS, now);
	const bool written[] = {false, false, true, false, false, false};
	for (bool good : written) {
		CHECK(stills.Reached() == Stills::NONE && Take(stills, now, true, shot) == 1);
		stills.Finished(good, 10U, 10000U);
	}
	CHECK(stills.Reached() == Stills::ERRORS && stills.Written() == 1U && stills.Failed() == 5U);
	CHECK(strcmp(Stills::Name(stills.Reached()), "write_errors") == 0);

	// Without a figure for the card the first failure ends it.
	Stills::Limits careful = LIMITS;
	careful.errors = 1U;
	stills.Start(Every(15U), careful, now);
	CHECK(Take(stills, now, true, shot) == 1);
	stills.Finished(false, 10U, 10000U);
	CHECK(stills.Reached() == Stills::ERRORS);
	CHECK(Assumed_Free_Space(100U, 0U) == 100U + kAssumedRoom);
	CHECK(Assumed_Free_Space(100U, kAssumedRoom) == 100U);
	CHECK(Assumed_Free_Space(100U, kAssumedRoom + 1U) == 0U);
	return 0;
}

static int Video()
{
	// Ten a second out of thirty frames; a pause does not lead to a burst.
	Video_Clock clock;
	clock.Start(10U, 5U * S);
	unsigned taken = 0U;
	for (unsigned frame = 0U; frame < 300U; ++frame) taken += clock.Due(5U * S + frame * 33334U) ? 1U : 0U;
	CHECK(taken >= 99U && taken <= 101U);
	CHECK(clock.Due(60U * S) && !clock.Due(60U * S + 33334U) && !clock.Due(60U * S + 66668U) && clock.Due(60U * S + 100002U));

	Video_Queue<4U> queue;
	CHECK(queue.Empty() && queue.Next() == -1);
	for (int slot = 0; slot < 4; ++slot) { CHECK(queue.Free_Slot() == slot); queue.Push(); }
	CHECK(queue.Free_Slot() == -1 && queue.Next() == 0 && !queue.Empty());
	queue.Pop();
	CHECK(queue.Free_Slot() == 0 && queue.Next() == 1);
	queue.Push();
	CHECK(queue.Free_Slot() == -1);
	for (int slot : {1, 2, 3, 0}) { CHECK(queue.Next() == slot); queue.Pop(); }
	CHECK(queue.Empty() && queue.Next() == -1 && queue.Free_Slot() == 1);

	uint8_t head[96];
	const size_t bytes = Video_Picture_Head(head, sizeof(head), 123456789ULL, 4512U, "M13.mix");
	const char text[] = "RVF1 123456789 4512 M13";
	CHECK(bytes == 6U + sizeof(text) - 1U && memcmp(head + 6U, text, sizeof(text) - 1U) == 0);
	CHECK(head[0] == 0xFF && head[1] == 0xD8 && head[2] == 0xFF && head[3] == 0xFE && head[4] == 0 && head[5] == bytes - 4U);
	CHECK(Video_Picture_Head(head, 16U, 123456789ULL, 4512U, "M13.mix") == 0U && Video_Picture_Head(head, 3U, 1U, 1U, "") == 0U);
	return 0;
}

int main() { return Video() || Request_File() || Names() || Timer_And_Events() || Limited(); }
'''

# Hardware for the video: pictures of a known size that take a known time.
HARDWARE = r'''
#include "run_recorder_video.h"
#include "renegade_find_files.h"
#include "a30_vita_runtime.h"
#include <atomic>
#include <chrono>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

static std::atomic<int> encode_ms{1}, refuse_attempts{0}, attempts{0}, never_arrives{0}, fail_after{1 << 30};
static std::atomic<unsigned> encoded{0U}, in_use{0U}, overlaps{0U};
static uint8_t picture[4096];
static unsigned content[RunRecorderVideo::SLOTS], copies, refuse_after = 1U << 30;

bool RunRecorderVideo::Hardware_Open(unsigned attempt, Hardware_Info &info)
{
	if (in_use != 0U) ++overlaps;		// the memory must not change under the encoder
	if (attempt >= 2U) return false;
	++attempts;
	info = {480U, 272U, attempt == 0U ? "first" : "second"};
	return true;
}
bool RunRecorderVideo::Hardware_Copy(unsigned slot)
{
	if (in_use & (1U << slot)) ++overlaps;	// a slot must not change while it is encoded
	if (copies >= refuse_after) return false;
	content[slot] = ++copies;
	return true;
}
bool RunRecorderVideo::Hardware_Wait(unsigned, unsigned) { return never_arrives == 0; }
int RunRecorderVideo::Hardware_Encode(unsigned slot, const uint8_t *&data)
{
	in_use |= 1U << slot;
	const unsigned number = content[slot];
	usleep(static_cast<unsigned>(encode_ms) * 1000U);
	if (number != content[slot]) ++overlaps;
	in_use &= ~(1U << slot);
	data = picture;
	if (attempts <= refuse_attempts) return static_cast<int>(0x80650206U);
	if (static_cast<int>(++encoded) > fail_after) return -5;
	memset(picture, 0x55, sizeof(picture));
	const uint8_t head[] = {0xFF, 0xD8, 0xFF, 0xDB};
	memcpy(picture, head, sizeof(head));
	memcpy(picture + 8U, &number, 4U);
	picture[sizeof(picture) - 2U] = 0xFF;
	picture[sizeof(picture) - 1U] = 0xD9;
	return sizeof(picture);
}
int A30_Vita_Log(const char *format, ...)
{
	va_list args;
	va_start(args, format);
	vprintf(format, args);
	va_end(args);
	return 0;
}
'''

# The module itself with a drawn frame and a card that is a folder.
MODULE = HARDWARE + r'''
#include "run_recorder.h"
#include "ww3d_vita_renderer.h"

static unsigned captures;
static unsigned count_frames = 2000U;	// far more than a slow machine needs
static uint64_t free_space = 4ULL << 30;

bool RenegadeVitaRenderer::Capture_Resolved_Frame_RGBA(uint8_t *output, size_t bytes, bool presented)
{
	if (!presented || bytes != 960U * 544U * 4U) return false;
	++captures;
	for (unsigned at = 0U; at < 960U * 544U; ++at) {	// bottom row first
		const unsigned x = at % 960U, y = at / 960U;
		output[at * 4U] = uint8_t(x); output[at * 4U + 1U] = uint8_t(y);
		output[at * 4U + 2U] = uint8_t(captures); output[at * 4U + 3U] = 255U;
	}
	return true;
}
static bool space_known = true;
bool Renegade_Get_User_Free_Space(uint64_t &bytes) { bytes = space_known ? free_space : 0U; return space_known; }

static void Play_Until(unsigned wanted)
{
	static unsigned frame = 0U;
	for (unsigned left = count_frames; left != 0U && captures < wanted; --left) {
		Run_Recorder_Frame("M13.mix", ++frame);
		usleep(10000);
	}
}

int main(int count, char **words)
{
	const bool full = count > 1 && strcmp(words[1], "full") == 0;
	if (full) free_space = 1U << 20;
	space_known = count < 2 || full;
	if (access("user/config/run-recorder-v1.txt", F_OK) != 0 || full) count_frames = 5U;
	Run_Recorder_Event("before");
	Run_Recorder_Frame("M13.mix", 1U);
	Run_Recorder_Latch();
	if (count > 1 && strcmp(words[1], "unwritable") == 0) {
		count_frames = 40U;
		if (system("chmod 500 user/captures/run-*") != 0) return 1;
	}
	Run_Recorder_Event("level_start");
	Play_Until(1U);
	if (RunRecorderVideo::Exclude_Music()) {
		int16_t samples[2048] = {123, -456};
		RunRecorderVideo::Audio_Submitted(samples, 1023U);
		RunRecorderVideo::Audio_Submitted(samples, 1024U);
		samples[0] = 789;
		RunRecorderVideo::Audio_Submitted(samples, 1024U);
	}
	Run_Recorder_Note("goal_done 1 reach x");
	Run_Recorder_Note("goal_begin 2 reach y");
	Run_Recorder_Note("assist teleport from a to b");
	Play_Until(2U);
	Run_Recorder_Event_Now("mission_won", "M13.mix", 5000U);
	Run_Recorder_Event_Now("death", "M13.mix", 5001U);
	Run_Recorder_Settle();
	Run_Recorder_Latch();		// one request, one run
	Run_Recorder_Settle();
	printf("captures=%u\n", captures);
	return 0;
}
'''

VIDEO = HARDWARE + r'''
static uint64_t Now()
{
	return static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::microseconds>(
		std::chrono::steady_clock::now().time_since_epoch()).count());
}
static uint64_t free_space = 4ULL << 30;
bool Renegade_Get_User_Free_Space(uint64_t &bytes) { bytes = free_space; return true; }

int main(int, char **words)
{
	const char *const what = words[1];
	RunRecorderVideo::Limits limits = {1ULL << 30, 1ULL << 28, 1ULL << 25};
	unsigned frames = 60U;
	if (strcmp(what, "slow") == 0) encode_ms = 400;
	if (strcmp(what, "second") == 0) refuse_attempts = 1;
	if (strcmp(what, "none") == 0) refuse_attempts = 2;
	if (strcmp(what, "bytes") == 0) limits.bytes = 20000U;
	if (strcmp(what, "space") == 0) limits.free_space = 5ULL << 30;
	if (strcmp(what, "lost") == 0) never_arrives = 1;
	if (strcmp(what, "breaks") == 0) fail_after = 6;
	if (strcmp(what, "refused") == 0) refuse_after = 4U;
	if (strcmp(what, "files") == 0) limits.file_bytes = 40000U;
	RunRecorderVideo::Start(strcmp(what, "folder") == 0 ? "missing" : ".", 15U, limits);
	uint64_t longest = 0U;
	for (unsigned frame = 1U; frame <= frames; ++frame) {
		const uint64_t begin = Now();
		RunRecorderVideo::Frame("M13.mix", frame, begin);
		if (frame > 1U && Now() - begin > longest) longest = Now() - begin;
		usleep(33000U);
		if (frame == 30U) RunRecorderVideo::Settle();
	}
	RunRecorderVideo::Settle();
	RunRecorderVideo::Settle();
	printf("longest_frame_us=%llu overlaps=%u\n", static_cast<unsigned long long>(longest), overlaps.load());
	return 0;
}
'''

CALLER = r'''
#include "run_recorder.h"
int main()
{
	Run_Recorder_Latch();
	Run_Recorder_Note("goal_done 1");
	Run_Recorder_Event("death");
	Run_Recorder_Frame("M13.mix", 1U);
	Run_Recorder_Event_Now("death", "M13.mix", 1U);
	Run_Recorder_Settle();
	return 0;
}
'''


def uses_without_header(source):
    """Lines that call the recorder where its header may be missing.

    The empty functions of a release build come from the header too, so the
    include has to be outside of every condition, or in one that also encloses
    each call, as in a file that is compiled for development builds only.
    """
    branches, opened, include, bad = [], 0, None, []
    for number, line in enumerate(source.splitlines(), 1):
        directive = re.match(r"\s*#\s*(if|elif|else|endif)", line)
        if directive:
            if directive[1] != "if":
                branches.pop()
            if directive[1] != "endif":
                opened += 1
                branches.append(opened)
        elif re.search(r'#\s*include\s+"(?:[^"]*/)?run_recorder(?:_video)?\.h"', line):
            include = include if include is not None else list(branches)
        elif re.search(r"\b(?:Run_Recorder_\w+\(|RunRecorder\w*::)", line.split("//")[0]):
            if include is None or branches[:len(include)] != include:
                bad.append(number)
    return bad


class RunRecorder(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.folder = tempfile.TemporaryDirectory()
        cls.addClassCleanup(cls.folder.cleanup)
        cls.decisions = cls.build("decisions", POLICY)
        cls.module = cls.build("module", MODULE, "-DRENEGADE_VITA_DEVELOPMENT_CHECKPOINT=1",
                               '-DRENEGADE_RUN_RECORDER_USER="user"',
                               str(ROOT / "port/developer/run_recorder.cpp"),
                               str(ROOT / "port/developer/run_recorder_video.cpp"),
                               str(ROOT / "port/developer/a31_capture_telemetry.cpp"))
        cls.video = cls.build("video", VIDEO, "-DRENEGADE_VITA_DEVELOPMENT_CHECKPOINT=1",
                              str(ROOT / "port/developer/run_recorder_video.cpp"))

    @classmethod
    def build(cls, name, text, *extra):
        source = Path(cls.folder.name) / f"{name}.cpp"
        source.write_text(text)
        binary = Path(cls.folder.name) / name
        result = subprocess.run(["g++", *FLAGS, *INCLUDES, *extra, str(source), "-o", str(binary), "-pthread"],
                                capture_output=True, text=True)
        if result.returncode:
            raise AssertionError(result.stderr[-3000:])
        return binary

    def test_decisions(self):
        result = subprocess.run([self.decisions], capture_output=True, text=True)
        self.assertEqual((result.returncode, result.stdout, result.stderr), (0, "", ""))

    def run_module(self, folder, request, *arguments):
        user = Path(folder) / "user"
        (user / "config").mkdir(parents=True)
        if request is not None:
            (user / "config/run-recorder-v1.txt").write_text(request)
        result = subprocess.run([self.module, *arguments], capture_output=True, text=True, timeout=120, cwd=folder)
        self.assertEqual((result.returncode, result.stderr), (0, ""))
        self.assertFalse((user / "config/run-recorder-v1.txt").exists())
        return result.stdout, sorted((user / "captures").glob("*/*")) if (user / "captures").exists() else []

    def test_pictures_of_a_run(self):
        with tempfile.TemporaryDirectory() as folder:
            log, files = self.run_module(folder, "RVEV1 stills=15\n")
            self.assertEqual(log.count("Run recorder: begin"), 1)
            lines = re.findall(r"Run recorder: still PASS n=(\d+) file=(run-\d{8}-\d{6}/(\S+)) frame=\d+ "
                               r"requested_frame=(\d+) merged=(\d+) wait_us=\d+ readback_us=\d+ write_us=\d+ "
                               r"bytes=1566774\n", log)
            self.assertEqual([re.sub(r"-f\d{6}-s\d{4}-", "-", line[2]) for line in lines],
                             ["0001-M13-level_start.bmp", "0002-M13-goal_done_1-assist_teleport.bmp",
                              "0003-M13-mission_won.bmp", "0004-M13-death.bmp"])
            self.assertEqual([line[4] for line in lines], ["0", "1", "0", "0"])
            self.assertEqual([str(path)[-len(line[1]):] for path, line in zip(files, lines)],
                             [line[1] for line in lines])
            self.assertEqual(len(files), 4)
            for number, path in enumerate(files, 1):
                data = path.read_bytes()
                self.assertEqual(len(data), 1566774)
                self.assertEqual((data[:2], struct.unpack_from("<iiHH", data, 18)), (b"BM", (960, 544, 1, 24)))
                for x, y in ((0, 0), (959, 0), (0, 543), (700, 300)):
                    at = 54 + (y * 960 + x) * 3
                    self.assertEqual(tuple(data[at:at + 3]), (number, y & 255, x & 255))
            self.assertRegex(log, r"Run recorder: total folder=\S+ stills=4 failed=0 skipped=0 bytes=6267096 ")
            self.assertIn("captures=4\n", log)

    def test_request_word_has_one_owner(self):
        owners = [path.name for folder in ("port", "tools") for path in (ROOT / folder).rglob("*")
                  if path.suffix in (".cpp", ".h", ".inc", ".py") and "RVEV1 " in path.read_text(errors="replace")]
        self.assertEqual([name for name in owners if "run_recorder" not in name], [])

    @staticmethod
    def pictures(path):
        """(time in microseconds, frame, mission, number of the drawn picture) of every picture in the file"""
        data = path.read_bytes()
        starts = [found.start() for found in re.finditer(rb"\xff\xd8\xff\xfe..RVF1 ", data, re.S)]
        result = []
        for start, end in zip(starts, starts[1:] + [len(data)]):
            length = struct.unpack_from(">H", data, start + 4)[0]
            word, time, frame, mission = data[start + 6:start + 4 + length].decode().split(" ")
            rest = data[start + 4 + length:end]
            assert (word, len(rest), rest[:2], rest[-2:]) == ("RVF1", 4094, b"\xff\xdb", b"\xff\xd9"), (word, len(rest))
            result.append((int(time), int(frame), mission, struct.unpack_from("<I", rest, 6)[0]))
        return result

    def run_video(self, what):
        with tempfile.TemporaryDirectory() as folder:
            result = subprocess.run([self.video, what], capture_output=True, text=True, timeout=120, cwd=folder)
            self.assertEqual((result.returncode, result.stderr), (0, ""))
            self.assertIn("overlaps=0\n", result.stdout)
            files = sorted(Path(folder).glob("video-*.mjpeg"))
            self.assertEqual([path.name for path in files], [f"video-{number:03}.mjpeg" for number in range(1, len(files) + 1)])
            self.files = [len(self.pictures(path)) for path in files]
            totals = re.findall(r"video total taken=(\d+) written=(\d+) dropped=(\d+) lost=(\d+) kilobytes=(\d+) "
                                r"copy_us mean=\d+ max=\d+ encode_us mean=\d+ max=\d+ write_us max=\d+\n", result.stdout)
            return (result.stdout, sum((self.pictures(path) for path in files), []),
                    [tuple(map(int, total)) for total in totals])

    def test_video(self):
        log, pictures, totals = self.run_video("normal")
        self.assertIn("video begin folder=. size=480x272 rate=15 memory=first attempt=1 last_error=00000000", log)
        taken, written, dropped, lost, kilobytes = totals[-1]
        self.assertEqual((written, len(pictures), lost), (taken, taken, 0))
        self.assertGreaterEqual(taken + dropped, 20)
        self.assertEqual(len(totals), 3)
        self.assertEqual([picture[3] for picture in pictures], list(range(1, taken + 1)))
        for earlier, later in zip(pictures, pictures[1:]):
            self.assertLess(earlier[1], later[1])
            self.assertGreaterEqual(later[0] - earlier[0], 30000)
        self.assertEqual({picture[2] for picture in pictures}, {"M13"})
        self.assertEqual(len(self.files), 1)

    def test_a_long_video_comes_in_several_files(self):
        log, pictures, totals = self.run_video("files")
        self.assertGreater(len(self.files), 1)
        self.assertTrue(all(self.files), self.files)
        self.assertEqual([picture[3] for picture in pictures], list(range(1, totals[-1][0] + 1)))

    def test_a_slow_encoder_drops_pictures_and_never_holds_the_game(self):
        log, pictures, totals = self.run_video("slow")
        taken, written, dropped, lost, _ = totals[-1]
        self.assertGreater(dropped, 5)
        self.assertEqual((written, len(pictures), lost), (taken, taken, 0))
        # One encoding takes 400 ms; a busy machine may stop the test for some.
        self.assertLess(int(re.search(r"longest_frame_us=(\d+)", log)[1]), 200000)

    def test_other_memory_when_the_first_does_not_suit_the_encoder(self):
        log, pictures, totals = self.run_video("second")
        self.assertIn("memory=second attempt=2 last_error=80650206", log)
        self.assertGreater(len(pictures), 5)
        log, pictures, totals = self.run_video("none")
        self.assertIn("video stopped reason=hardware error=80650206; the game goes on without it\n", log)
        self.assertEqual((pictures, log.count("video stopped"), len(totals)), ([], 1, 1))

    def test_video_stops_once_and_says_why(self):
        for what, reason, some in (("bytes", "limit_bytes", None), ("space", "limit_free_space", False),
                                   ("lost", "copy", False), ("breaks", "encode", True), ("folder", "file", False)):
            with self.subTest(what):
                log, pictures, totals = self.run_video(what)
                self.assertEqual(log.count(f"video stopped reason={reason} "), 1, log)
                self.assertEqual((log.count("video stopped"), len(totals)), (1, 1 if what != "bytes" else len(totals)))
                if some is not None:
                    self.assertEqual(bool(pictures), some)
        self.assertLessEqual(4096 * len(self.run_video("bytes")[1]), 20000)
        for what, reason, good in (("breaks", "encode", 6), ("refused", "copy", 4)):    # the good ones before it are kept
            with self.subTest(what):
                log, pictures, totals = self.run_video(what)
                self.assertEqual(log.count(f"video stopped reason={reason} "), 1, log)
                self.assertEqual((totals[-1][1], len(pictures)), (good, good))

    def test_video_beside_the_pictures(self):
        with tempfile.TemporaryDirectory() as folder:
            log, files = self.run_module(folder, "RVEV1 stills=15 video=15\n")
            self.assertEqual([path.suffix for path in files], [".bmp"] * 4 + [".mjpeg"])
            self.assertRegex(log, r"video begin folder=user/captures/run-\d{8}-\d{6} size=")
            self.assertGreater(len(self.pictures(files[-1])), 0)

    def test_stereo_submissions_share_the_video_clock(self):
        with tempfile.TemporaryDirectory() as folder:
            log, files = self.run_module(folder, "RVEV1 stills=0 video=60 audio=1\n")
            self.assertIn("rate=60", log)
            self.assertIn("stereo blocks=2 dropped=0 close=0", log)
            pcm, = (path for path in files if path.suffix == ".rvpcm")
            data = pcm.read_bytes()
            self.assertEqual(len(data), 2 * 4104)
            first, left, right = struct.unpack_from("<Qhh", data)
            second, next_left = struct.unpack_from("<Qh", data, 4104)
            self.assertEqual((left, right, next_left), (123, -456, 789))
            self.assertGreaterEqual(second, first)
            frames = self.pictures(next(path for path in files if path.suffix == ".mjpeg"))
            self.assertLessEqual(frames[0][0], first)
            self.assertLess(first, frames[-1][0])

    def test_no_request_no_pictures(self):
        with tempfile.TemporaryDirectory() as folder:
            self.assertEqual(self.run_module(folder, None), ("captures=0\n", []))

    def test_wrong_request_and_full_card(self):
        with tempfile.TemporaryDirectory() as folder:
            log, files = self.run_module(folder, "RVEV1 stills=15")
            self.assertEqual((log, files), ("Run recorder: off reason=invalid_request\ncaptures=0\n", []))
        with tempfile.TemporaryDirectory() as folder:
            log, files = self.run_module(folder, "RVEV1 stills=15\n", "full")
            self.assertEqual((log, files), ("Run recorder: off reason=free_space free=1048576\ncaptures=0\n", []))

    def test_a_console_that_does_not_tell_the_free_space(self):
        with tempfile.TemporaryDirectory() as folder:
            log, files = self.run_module(folder, "RVEV1 stills=15 video=15\n", "unknown")
            self.assertEqual([path.suffix for path in files], [".bmp"] * 4 + [".mjpeg"])
            self.assertIn(" free=512MB (assumed, the console does not say); frame times", log)
            self.assertGreater(len(self.pictures(files[-1])), 0)
        with tempfile.TemporaryDirectory() as folder:
            log, files = self.run_module(folder, "RVEV1 stills=15\n", "unwritable")
            self.assertEqual((log.count(": still "), log.count(": still FAIL"), files), (1, 1, []), log)
            self.assertIn("limit reached reason=write_errors stills=0 ", log)

    def test_release_builds_have_none_of_it(self):
        modules = [str(path) for path in sorted((ROOT / "port/developer").glob("run_recorder*.cpp"))]
        self.assertEqual(len(modules), 3)
        for module, define in ((module, define) for module in modules for define in ([], ["-DRENEGADE_VITA_DEVELOPMENT_CHECKPOINT=0"],
                       ["-DRENEGADE_VITA_DEVELOPMENT_CHECKPOINT=1", "-DRENEGADE_VITA_M00_DEMO=1"])):
            with tempfile.TemporaryDirectory() as folder:
                plain = ["-std=gnu++17", "-Os", *INCLUDES, *define]
                unit = Path(folder) / "unit.o"
                subprocess.run(["g++", *plain, "-c", module, "-o", str(unit)], check=True)
                symbols = subprocess.run(["nm", str(unit)], capture_output=True, text=True, check=True)
                self.assertEqual(symbols.stdout.strip(), "")
                self.assertNotIn(b"RVEV1", unit.read_bytes())
                # Every call disappears: the caller links without the module.
                source = Path(folder) / "caller.cpp"
                source.write_text(CALLER)
                caller = Path(folder) / "caller"
                subprocess.run(["g++", *plain, str(source), "-o", str(caller)], check=True)
                data = caller.read_bytes()
                self.assertNotIn(b"Run_Recorder", data.replace(b"inline", b""))
                self.assertNotIn(b"goal_done", data)

    def test_switch_is_off_by_default_and_given_to_every_user(self):
        cmake = (ROOT / "CMakeLists.txt").read_text()
        self.assertRegex(cmake, r'option\(RENEGADE_VITA_DEVELOPMENT_CHECKPOINT\s+"[^"]*" OFF\)')
        listed = cmake[:cmake.index("RENEGADE_VITA_DEVELOPMENT_CHECKPOINT=$<BOOL:")]
        listed = listed[listed.rindex("set_property(SOURCE"):]
        users = [path.relative_to(ROOT).as_posix() for path in (ROOT / "port").rglob("*.cpp")
                 if '"run_recorder.h"' in path.read_text(errors="replace") or
                 "/run_recorder.h\"" in path.read_text(errors="replace") or
                 '"run_recorder_video.h"' in path.read_text(errors="replace")]
        self.assertIn("port/developer/run_recorder.cpp", users)
        self.assertIn("port/platform/vita/a31_vita_runtime.cpp", users)
        for user in users:
            self.assertIn(user, listed)
            self.assertEqual(uses_without_header((ROOT / user).read_text(errors="replace")), [], user)

    def test_uses_without_the_header_are_found(self):
        header, use = '#include "run_recorder.h"\n', "Run_Recorder_Settle();\n"
        self.assertEqual(uses_without_header(header + "#if A\n" + use + "#endif\n" + use), [])
        self.assertEqual(uses_without_header("#if A || B\n" + header + "#if C\n" + use + "#else\n" + use + "#endif\n#endif\n"), [])
        self.assertEqual(uses_without_header("#if A\n" + header + "#endif\n" + use), [4])
        self.assertEqual(uses_without_header("#if A\n" + header + "#endif\n#if A\n" + use + "#endif\n"), [5])
        self.assertEqual(uses_without_header("#if A\n" + header + "#else\n" + use + "#endif\n"), [4])
        self.assertEqual(uses_without_header(use + header), [1])


if __name__ == "__main__":
    unittest.main()

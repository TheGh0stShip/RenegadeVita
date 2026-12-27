// The lines a script reads from a text file, as with one read for each letter,
// and the names of tank tracks, as with a full comparison at each letter.
// script_text.inc and track_names.inc are cut out of the staged sources.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <strings.h>
#include <vector>

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "line %d: %s\n", __LINE__, #x); std::exit(1); } } while (0)

struct FileClass {
	std::string data;
	int at = 0, reads = 0;
	int Read(void *to, int size)
	{
		++reads;
		const int left = int(data.size()) - at, length = size < left ? size : left;
		std::memcpy(to, data.data() + at, size_t(length));
		at += length;
		return length;
	}
	int Seek(int by, int from)
	{
		CHECK(from == SEEK_CUR);
		at += by;
		CHECK(at >= 0 && at <= int(data.size()));
		return at;
	}
	void Close() {}
};
struct Factory { void Return_File(FileClass *) {} } factory, *_TheFileFactory = &factory;
static std::vector<FileClass *> open_files;
#define RENEGADE_HOST_ABI_TEST 1
static void *Renegade_Ui_Pointer_From_Token(int token) { return token ? open_files[size_t(token - 1)] : nullptr; }
static void *Renegade_Ui_Take_Pointer_Token(int token) { return Renegade_Ui_Pointer_From_Token(token); }
#include "script_text.inc"

static int compared = 0;
static int strnicmp(const char *a, const char *b, size_t length) { ++compared; return strncasecmp(a, b, length); }
#include "track_names.inc"

static unsigned seed = 5;
static unsigned Next(unsigned below) { seed = seed * 1103515245U + 12345U; return (seed >> 16) % below; }

// What the original did.
static bool Letter_By_Letter(FileClass &file, char *buffer, int size)
{
	char ch[4];
	char *b = buffer;
	while (file.Read(&ch[0], 1) == 1) {
		if (size > 0) { *b++ = ch[0]; size--; }
		if (ch[0] == '\n') break;
	}
	*b = 0;
	return buffer[0] != 0;
}

static bool Naive(const char *name, const char *const *begin, const char *const *anywhere)
{
	const char *const dot = strchr(name, '.');
	const char *const sub = dot ? dot + 1 : name;
	for (int i = 0; i < 4; ++i) if (strncasecmp(sub, begin[i], strlen(begin[i])) == 0) return true;
	for (int i = 0; i < 6; ++i) if (strcasestr(name, anywhere[i])) return true;
	return false;
}

int main()
{
	for (int round = 0; round < 200; ++round) {
		FileClass files[3], same[3];
		open_files.clear();
		size_t letters = 0;
		for (int i = 0; i < 3; ++i) {
			const unsigned length = Next(6000U);
			for (unsigned n = 0; n < length; ++n) {
				const unsigned kind = Next(60U);
				files[i].data += kind == 0 ? '\n' : kind == 1 && Next(40U) == 0 ? '\0' : char(32U + kind);
			}
			same[i].data = files[i].data;
			letters += length;
			open_files.push_back(&files[i]);
		}
		const bool mixed = round % 2 != 0;
		bool more[3] = { true, true, true };
		for (int i = 0, steps = 0; more[0] || more[1] || more[2]; ++steps) {
			if (mixed ? Next(3U) == 0 : !more[i]) i = (i + 1) % 3;
			if (!more[i]) { if (mixed) i = (i + 1) % 3; continue; }
			char line[300], expected[300];
			const int size = Next(4U) ? 199 : int(Next(40U));
			std::memset(line, 'x', sizeof(line));
			std::memset(expected, 'x', sizeof(expected));
			const bool got = Text_File_Get_String(i + 1, line, size);
			CHECK(got == Letter_By_Letter(same[i], expected, size));
			CHECK(std::memcmp(line, expected, sizeof(line)) == 0);
			if (same[i].at == int(same[i].data.size())) more[i] = false;
		}
		int reads = 0;
		for (int i = 0; i < 3; ++i) { reads += files[i].reads; Text_File_Close(i + 1); }
		if (!mixed) CHECK(size_t(reads) <= letters / 1024U + 6U);
	}
	CHECK(!Text_File_Get_String(0, nullptr, 0));

	static const char *const left[] = { "V_TRACK-L", "V_TREAD-L", "V_TRACK_L", "V_TREAD_L" };
	static const char *const right[] = { "V_TRACK-R", "V_TREAD-R", "V_TRACK_R", "V_TREAD_R" };
	static const char *const left_any[] = { "TRACK-L", "TREAD-L", "TRACK_L", "TREAD_L", "TRACKL", "TREADL" };
	static const char *const right_any[] = { "TRACK-R", "TREAD-R", "TRACK_R", "TREAD_R", "TRACKR", "TREADR" };
	static const char *const parts[] = { "V_", "TRACK", "tread", "Track", "-", "_", ".", "L", "r", "R01", "T", "TT", "wheel",
		"turret", "V_NOD_LTANK", "\x14rack-l" };
	int found = 0, letters = 0;
	compared = 0;
	for (int i = 0; i < 20000; ++i) {
		std::string name;
		for (unsigned n = 1U + Next(6U); n-- > 0U;) name += parts[Next(16U)];
		CHECK(_is_left_track_name(name.c_str()) == Naive(name.c_str(), left, left_any));
		CHECK(_is_right_track_name(name.c_str()) == Naive(name.c_str(), right, right_any));
		found += _is_left_track_name(name.c_str());
	}
	CHECK(found > 100);
	compared = 0;
	for (const char *name : { "V_NOD_LTANK_A.V_CHASSIS", "V_NOD_LTANK_A.V_BARREL", "V_NOD_LTANK_A.WHEELP01" }) {
		CHECK(!_is_left_track_name(name) && !_is_right_track_name(name));
		letters += int(strlen(name));
	}
	CHECK(compared < 2 * letters);
	std::puts("script text PASS");
	return 0;
}

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita

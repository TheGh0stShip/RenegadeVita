// Runs ww3d_vita_ffp_program_warm.cpp with the shipped pack over a small
// model of vitaGL's program cache. The test driver supplies stand-ins for the
// platform headers and an empty working directory.
// The shared headers are host headers here; only the file itself is not.
#include "ww3d_vita_ffp_program_select.h"
#define __vita__ 1
#include "ww3d_vita_ffp_program_warm.cpp"
#undef __vita__

#include <stdlib.h>

#include <array>
#include <map>
#include <set>
#include <string>
#include <vector>

#include <stdarg.h>

namespace {

std::vector<std::string> log_lines;
const char *cache_tag = "";
const void *(*program_source)(int, uint32_t, uint32_t, uint32_t);
std::set<std::array<uint32_t, 4>> resident;  // stage, mask, low, high
std::vector<std::array<uint32_t, 5>> linked;
std::vector<std::array<uint32_t, 6>> events;
unsigned compiles;
unsigned short_output_at;
uint32_t broken_mask;   // compiles to another program
uint32_t failing_mask;  // does not compile
int failures;

bool Logged(const std::string &text)
{
	for (const std::string &line : log_lines) if (line.find(text) != std::string::npos) return true;
	return false;
}

std::string Contents(const char *path)
{
	std::string text;
	if (FILE *file = fopen(path, "rb")) {
		for (int c; (c = fgetc(file)) != EOF;) text.push_back(static_cast<char>(c));
		fclose(file);
	}
	return text;
}

#define CHECK(condition) do { if (!(condition)) { \
	fprintf(stderr, "line %d: %s\n", __LINE__, #condition); ++failures; } } while (0)

} // namespace

uint64_t sceKernelGetProcessTimeWide() { static uint64_t now; return now += 10U; }
void Vita_Append_A22_Runtime_Breadcrumb(const char *subsystem, const char *format, ...)
{
	char line[1024];
	va_list arguments;
	va_start(arguments, format);
	const int length = vsnprintf(line, sizeof(line), format, arguments);
	va_end(arguments);
	CHECK(length > 0 && length < 700 && strcmp(subsystem, "ffp-program-cache") == 0);
	log_lines.push_back(line);
}
const char *vglRenegadeGetFfpCacheTag(void) { return cache_tag; }
const char *vglRenegadeGetFfpCachePath(void) { return "cache"; }
uint32_t vglRenegadeGetFfpStats(uint32_t *out, uint32_t count) { memset(out, 0, count * 4U); return count; }
uint32_t vglRenegadeGetPurgeStats(uint32_t *out, uint32_t count) { memset(out, 0, count * 4U); return count; }
void vglRenegadeGetFfpKeys(uint32_t *vert, int max_vert, int *n_vert, uint32_t *frag, int max_frag, int *n_frag)
{
	*n_vert = *n_frag = 0;
	for (const auto &key : resident) {
		if (key[0] == 0U && *n_vert < max_vert) vert[(*n_vert)++] = key[1];
		if (key[0] == 1U && *n_frag < max_frag) memcpy(frag + 3 * (*n_frag)++, &key[1], 12U);
	}
}
void vglRenegadePrewarmFfpPrograms(const uint32_t *vert, int n_vert, const uint32_t *frag, int n_frag,
	int *vert_loaded, int *frag_loaded)
{
	*vert_loaded = *frag_loaded = 0;
	for (int i = 0; i < n_vert; ++i) {
		if (program_source != NULL && program_source(0, vert[i], 0U, 0U) != NULL &&
			resident.insert({ 0U, vert[i], 0U, 0U }).second) ++*vert_loaded;
	}
	for (int i = 0; i < n_frag; ++i, frag += 3) {
		if (program_source != NULL && program_source(1, frag[0], frag[1], frag[2]) != NULL &&
			resident.insert({ 1U, frag[0], frag[1], frag[2] }).second) ++*frag_loaded;
	}
}
int vglRenegadePrewarmFfpLinks(const uint32_t *links, int count)
{
	for (int i = 0; i < count; ++i, links += 5) {
		CHECK(resident.count({ 0U, links[0], 0U, 0U }) == 1U);
		CHECK(resident.count({ 1U, links[1], links[2], links[3] }) == 1U);
		linked.push_back({ links[0], links[1], links[2], links[3], links[4] });
	}
	return count;
}
void vglRenegadeSetFfpProgramSource(const void *(*source)(int, uint32_t, uint32_t, uint32_t)) { program_source = source; }
uint32_t vglRenegadeTakeFfpEvents(uint32_t *out, uint32_t max_events)
{
	const uint32_t count = static_cast<uint32_t>(events.size() < max_events ? events.size() : max_events);
	memcpy(out, events.data(), count * 24U);
	events.clear();
	return count;
}
uint32_t vglRenegadeCompileFfpProgram(int fragment, uint32_t mask, uint32_t low, uint32_t high, void **out)
{
	++compiles;
	*out = NULL;
	if (fragment && mask == failing_mask) return 0U;
	const void *program = RenegadeVitaFfpProgramPack::Find(fragment != 0, mask, low, high);
	uint32_t size = 128U;
	if (program != NULL) {
		memcpy(&size, static_cast<const char *>(program) + 8, 4U);
		size = (size + 3U) & ~3U;
		// One compilation returns just a prefix of the packed binary.
		if (fragment && mask != broken_mask && !short_output_at) {
			short_output_at = compiles;
			size -= 4U;
		}
	}
	unsigned char *copy = static_cast<unsigned char *>(calloc(1U, size));
	if (program != NULL) memcpy(copy, program, size);
	else {
		memcpy(copy, "GXP\0", 4U);
		memcpy(copy + 8U, &size, sizeof(size));
	}
	if (fragment && mask == broken_mask) copy[size - 1U] ^= 1U;
	*out = copy;
	return size;
}
void vglFree(void *address) { free(address); }

int main(int argc, char **argv)
{
	using namespace RenegadeVitaFfpProgramWarm;
	CHECK(argc == 3);
	const bool open = strcmp(argv[1], "closed") != 0;
	const char *request = "ux0:data/renegade/user/config/ffp-batch-v1.txt";
	const char *receipt_path = "ux0:data/renegade/user/ffp-batch/receipt.txt";
	cache_tag = open ? argv[2] : "6e7fe40-m28-w0-p000000000000";
	FILE *file = fopen(request, "wb");
	fputs("RVFB1 7\n", file);
	fclose(file);

	// The batch runs one program per End_Frame, so also during the checks below.
	broken_mask = 0x001B0037U;
	failing_mask = 0x001B00F7U;
	Prewarm_From_Record("renderer-init");
	unsigned count = 0U, likely = 0U, links = 0U;
	(void)RenegadeVitaFfpProgramPack::Entries(count, likely);
	(void)RenegadeVitaFfpProgramPack::Links(links);
	CHECK(resident.size() == likely && linked.size() == links);
	CHECK((program_source != NULL) == open && (likely != 0U) == open && Logged("pack: version=1") == open);
	CHECK(Logged(open ? " pack=1" : " pack=0"));

	// First uses: the loading screen's own are not play, the first one after
	// it is, and the level's account is closed by the next loading screen.
	const std::array<uint32_t, 6> pack_event = {{ 0x100U, 0x3002FU, 1U, 0U, 0U, 900U }};
	const std::array<uint32_t, 6> compile_event = {{ 0x102U, 0x3002FU, 2U, 0U, 0U, 91000U }};
	const std::array<uint32_t, 6> link_event = {{ 0x103U, 0x3002FU, 1U, 0U, 0x0154000FU, 120U }};
	events = { compile_event };
	End_Frame(1U);
	CHECK(Logged("first-use: version=1 kind=compile phase=load level=menu frame=1 stage=f key=0003002F:00000002:00000000 blend=00000000 us=91000"));
	events = { compile_event };
	Level_Ready("M13.mix");
	CHECK(!Logged("phase=play"));
	events = { pack_event, link_event };
	End_Frame(2U);
	CHECK(Logged("kind=pack phase=play level=M13.mix frame=2"));
	CHECK(Logged("kind=link phase=play level=M13.mix frame=2 stage=f key=0003002F:00000001:00000000 blend=0154000F us=120"));
	for (unsigned index = 0U; index < 2U * kMaxFirstUseLines; ++index) {
		events = { link_event };
		End_Frame(3U);
	}
	events = { compile_event };
	End_Frame(4U); // the limit on cheap lines never hides an expensive one
	CHECK(Logged("kind=compile phase=play level=M13.mix frame=4"));
	Record_Resident_Keys("level-prepare");
	CHECK(Logged("first-use total: version=1 level=M13.mix owner=level-prepare compile=1 storage=0 pack=1 link=801 "));
	const RenegadeVitaFfpProgramPack::Statistics pack = RenegadeVitaFfpProgramPack::Get_Statistics();
	CHECK(Logged("unpack: version=1 complete=1") == open && (pack.blocks_open == pack.blocks) == open);
	CHECK(pack.failures == 0U);
	log_lines.clear();
	Record_Resident_Keys("renderer-shutdown");
	CHECK(!Logged("first-use total"));

	// Only a program the pack lacks goes into the record.
	CHECK(Contents("cache/program-keys.txt").empty());
	resident.insert({ 1U, 0x000300EFU, 0x00123456U, 0U });
	Record_Resident_Keys("level-prepare");
	const std::string record = Contents("cache/program-keys.txt");
	CHECK(record.find("00123456") != std::string::npos && record.find("0003002F") == std::string::npos);

#if RENEGADE_VITA_DEVELOPMENT_CHECKPOINT
	CHECK(Contents(request).empty() && compiles != 0U);
	for (unsigned frame = 5U; Contents(receipt_path).find("\nend ") == std::string::npos && frame < 400U; ++frame)
		End_Frame(frame);
	const std::string receipt = Contents(receipt_path);
	CHECK(receipt.find(std::string("tag ") + cache_tag + "\nstep 7\n") != std::string::npos);
	unsigned rows = 0U, same = 0U, different = 0U, added = 0U, failed = 0U;
	for (size_t at = 0U; (at = receipt.find("\nf ", at)) != std::string::npos; ++at) ++rows;
	CHECK(rows == 198U); // 1380 in steps of 7
	CHECK(sscanf(receipt.c_str() + receipt.find("\nend "), "\nend same=%u different=%u added=%u failed=%u",
		&same, &different, &added, &failed) == 4);
	CHECK(same + different + added + failed >= rows && compiles == same + different + added + failed);
	const bool blocked = strcmp(argv[1], "blocked") == 0;
	const bool unwritten = receipt.find(" unwritten\n") != std::string::npos;
	CHECK(unwritten == blocked);
	if (open) {
		CHECK(same > 100U && added == 0U && failed != 0U);
		CHECK(blocked ? different == 0U : different != 0U);
		CHECK(short_output_at != 0U);
		size_t row = receipt.find("\nstep 7\n") + 8U;
		for (unsigned i = 1U; i < short_output_at; ++i) row = receipt.find('\n', row) + 1U;
		const std::string line = receipt.substr(row, receipt.find('\n', row) - row);
		CHECK(line.find(" failed") != std::string::npos);
	} else CHECK(same == 0U && different == 0U && added > 100U && failed != 0U);
	char name[128];
	unsigned stored = 0U;
	for (size_t at = 0U; (at = receipt.find(open ? " different\n" : " added\n", at)) != std::string::npos; ++at) {
		const size_t row = receipt.rfind('\n', at - 1U) + 1U;
		char stage;
		unsigned mask, low, high, size;
		CHECK(sscanf(receipt.c_str() + row, "%c %x %x %x size=%u", &stage, &mask, &low, &high, &size) == 5);
		snprintf(name, sizeof(name), stage == 'f' ? "ux0:data/renegade/user/ffp-batch/f/%08X-%08X%08X.gxp" :
			"ux0:data/renegade/user/ffp-batch/v/%08X-0.gxp", mask, high, low);
		CHECK(Contents(name).size() == size);
		++stored;
	}
	CHECK(stored == different + added);
	// One request, one run.
	const unsigned before = compiles;
	End_Frame(500U);
	CHECK(compiles == before);
#else
	// Release builds never look at the request.
	(void)receipt_path;
	CHECK(Contents(request) == "RVFB1 7\n" && compiles == 0U);
#endif
	if (open) {
		cache_tag = "6e7fe40-m28-w0-p000000000000";
		Prewarm_From_Record("renderer-restart");
		CHECK(program_source == NULL);
		cache_tag = argv[2];
		Prewarm_From_Record("renderer-restart");
		CHECK(program_source != NULL);
	}
	if (failures == 0) printf("OK %s\n", argv[1]);
	return failures == 0 ? 0 : 1;
}

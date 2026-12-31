// Runs the real loader on the shipped program pack. "intact": every program
// comes back whole, at a stable and aligned address. "damaged": one block
// reads broken bytes; only the lookup that met them fails.
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <zlib.h>

static unsigned g_unpacks;
static unsigned g_damaged_unpack;

static int Test_Uncompress(Bytef *out, uLongf *size, const Bytef *in, uLong length)
{
	if (++g_unpacks != g_damaged_unpack) return uncompress(out, size, in, length);
	Bytef *copy = static_cast<Bytef *>(malloc(length));
	memcpy(copy, in, length);
	copy[length / 2U] ^= 0x55U;
	const int result = uncompress(out, size, copy, length);
	free(copy);
	return result;
}

#define uncompress Test_Uncompress
#include "ww3d_vita_ffp_program_pack.cpp"
#undef uncompress

using namespace RenegadeVitaFfpProgramPack;

#define CHECK(condition) do { if (!(condition)) { \
	fprintf(stderr, "line %d: %s\n", __LINE__, #condition); return 1; } } while (0)

static int Test_Damaged(const char *tag)
{
	g_damaged_unpack = 2U; // the index is the first
	CHECK(Open(tag));
	unsigned count = 0U;
	unsigned likely = 0U;
	const Entry *entries = Entries(count, likely);
	CHECK(!Unpack_All() && Get_Statistics().blocks_open == Get_Statistics().blocks - 1U);
	g_damaged_unpack = g_unpacks + 1U; // and once more on the next try
	unsigned lost = 0U;
	for (unsigned index = 0U; index < count; ++index) {
		const Entry &entry = entries[index];
		if (Find(!Is_Vertex(entry), entry.mask, entry.combiner_low,
			entry.combiner_high) == NULL) ++lost;
	}
	CHECK(lost == 1U && Get_Statistics().failures == 2U);
	CHECK(Unpack_All());
	printf("OK damaged lost=%u\n", lost);
	return 0;
}

static int Test_Intact(const char *tag)
{
	unsigned count = 1U;
	unsigned likely = 1U;
	// Closed: no index, no programs, and a foreign tag does not open it.
	CHECK(Find(false, 0x20U, 0U, 0U) == NULL);
	CHECK(Entries(count, likely) == NULL && count == 0U && likely == 0U);
	CHECK(!Open("6e7fe40-m28-w0-p000000000000") && !Open(NULL) && !Unpack_All());
	CHECK(Open(tag) && Open(tag));
	CHECK(Get_Statistics().blocks_open == 0U);
	const Entry *entries = Entries(count, likely);
	CHECK(count > likely && likely != 0U);
	// The likely programs alone need only the leading blocks.
	for (unsigned index = 0U; index < likely; ++index) {
		CHECK(Find(!Is_Vertex(entries[index]), entries[index].mask, entries[index].combiner_low,
			entries[index].combiner_high) != NULL);
	}
	CHECK(Get_Statistics().blocks_open == (likely + 47U) / 48U);
	// A renderer restart can present a different generator tag. No pointer
	// handed out earlier may move on a return to the original tag.
	const Entry first = entries[0];
	const void *saved = Find(!Is_Vertex(first), first.mask, first.combiner_low, first.combiner_high);
	const unsigned before = g_unpacks;
	CHECK(!Open("6e7fe40-m28-w0-p000000000000"));
	CHECK(Find(!Is_Vertex(first), first.mask, first.combiner_low, first.combiner_high) == NULL);
	CHECK(!Unpack_All() && Entries(count, likely) == NULL && !count && !likely);
	CHECK(Open(tag) && Entries(count, likely) == entries);
	CHECK(!Open(NULL) && Open(tag));
	CHECK(Find(!Is_Vertex(first), first.mask, first.combiner_low, first.combiner_high) == saved);
	CHECK(g_unpacks == before);
	static const void *address[4096];
	CHECK(count <= 4096U);
	for (unsigned round = 0U; round < 2U; ++round) {
		for (unsigned index = 0U; index < count; ++index) {
			const Entry &entry = entries[index];
			const void *program = Find(!Is_Vertex(entry), entry.mask, entry.combiner_low,
				entry.combiner_high);
			CHECK(program != NULL && memcmp(program, "GXP\0", 4) == 0);
			CHECK((reinterpret_cast<uintptr_t>(program) & 15U) == 0U);
			if (round == 0U) address[index] = program;
			CHECK(address[index] == program);
			// The other stage with the same numbers is another program.
			CHECK(Find(Is_Vertex(entry), entry.mask, entry.combiner_low,
				entry.combiner_high) != program);
		}
	}
	unsigned links = 0U;
	const Link *link = Links(links);
	for (unsigned index = 0U; index < links; ++index) {
		CHECK(link[index].entry < likely && !Is_Vertex(entries[link[index].entry]));
		CHECK(Find(false, link[index].vertex, 0U, 0U) != NULL);
	}
	CHECK(Unpack_All());
	const Statistics statistics = Get_Statistics();
	CHECK(statistics.blocks_open == statistics.blocks && statistics.failures == 0U);
	CHECK(g_unpacks == statistics.blocks + 1U);
	printf("OK programs=%u likely=%u links=%u blocks=%u unpacked=%u packed=%u\n", count, likely,
		links, statistics.blocks, statistics.bytes_open, statistics.packed_bytes);
	return 0;
}

int main(int argc, char **argv)
{
	CHECK(argc == 3);
	return strcmp(argv[1], "damaged") == 0 ? Test_Damaged(argv[2]) : Test_Intact(argv[2]);
}

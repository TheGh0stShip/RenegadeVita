#include "ww3d_vita_ffp_program_pack.h"

#include <stdlib.h>
#include <string.h>
#include <zlib.h>

namespace RenegadeVitaFfpProgramPack {
namespace {

struct Block {
	uint32_t start;         // byte offset in PackData
	uint32_t packed;
	uint32_t unpacked;
};

#include "ffp_program_pack.inc"

const unsigned kBlocks = sizeof(PackBlocks) / sizeof(PackBlocks[0]);

unsigned char *g_blocks[kBlocks];
unsigned char *g_index;     // Entry[PackEntries], uint16_t order[PackEntries], Link[PackLinks]
unsigned g_open_blocks;
unsigned g_open_bytes;
unsigned g_failures;
bool g_tried;
unsigned char *g_loaded_index; // retained across renderer restarts

unsigned char *Unpack(const Block &block)
{
	unsigned char *bytes = static_cast<unsigned char *>(malloc(block.unpacked));
	if (bytes == NULL) return NULL;
	uLongf size = block.unpacked;
	const unsigned char *source = reinterpret_cast<const unsigned char *>(PackData) + block.start;
	if (uncompress(bytes, &size, source, block.packed) != Z_OK || size != block.unpacked) {
		free(bytes);
		return NULL;
	}
	return bytes;
}

const Entry *Index() { return reinterpret_cast<const Entry *>(g_index); }

const uint16_t *Order()
{
	return reinterpret_cast<const uint16_t *>(g_index + PackEntries * sizeof(Entry));
}

const Link *Link_Table()
{
	return reinterpret_cast<const Link *>(g_index + PackEntries * sizeof(Entry) +
		((PackEntries * sizeof(uint16_t) + 3U) & ~3U));
}

const unsigned char *Open_Block(unsigned number)
{
	if (number >= kBlocks) return NULL;
	unsigned char *&bytes = g_blocks[number];
	if (bytes == NULL) {
		bytes = Unpack(PackBlocks[number]);
		if (bytes == NULL) {
			++g_failures;
			return NULL;
		}
		++g_open_blocks;
		g_open_bytes += PackBlocks[number].unpacked;
	}
	return bytes;
}

int Compare(const Entry &entry, bool fragment, uint32_t mask, uint32_t low, uint32_t high)
{
	if (Is_Vertex(entry) == fragment) return Is_Vertex(entry) ? -1 : 1;
	if (entry.mask != mask) return entry.mask < mask ? -1 : 1;
	if (entry.combiner_low != low) return entry.combiner_low < low ? -1 : 1;
	if (entry.combiner_high != high) return entry.combiner_high < high ? -1 : 1;
	return 0;
}

} // namespace

bool Is_Vertex(const Entry &entry) { return (entry.offset & 0x8000U) != 0U; }

bool Open(const char *cache_tag)
{
	// A new renderer may have a different program generator. Keep the
	// allocation alive, but expose it only to a matching cache tag.
	if (cache_tag == NULL || strcmp(cache_tag, PackTag) != 0) {
		g_index = NULL;
		return false;
	}
	if (!g_tried) {
		g_tried = true;
		g_loaded_index = Unpack(PackIndex);
		if (g_loaded_index == NULL) ++g_failures;
	}
	g_index = g_loaded_index;
	return g_index != NULL;
}

const void *Find(bool fragment, uint32_t mask, uint32_t combiner_low, uint32_t combiner_high)
{
	if (g_index == NULL) return NULL;
	const Entry *entries = Index();
	const uint16_t *order = Order();
	unsigned first = 0U;
	unsigned last = PackEntries;
	while (first < last) {
		const unsigned middle = (first + last) / 2U;
		const Entry &entry = entries[order[middle]];
		const int side = Compare(entry, fragment, mask, combiner_low, combiner_high);
		if (side < 0) first = middle + 1U;
		else if (side > 0) last = middle;
		else {
			const unsigned char *bytes = Open_Block(entry.block);
			return bytes != NULL ? bytes + (entry.offset & 0x7fffU) * 16U : NULL;
		}
	}
	return NULL;
}

bool Unpack_All()
{
	if (g_index == NULL) return false;
	bool complete = true;
	for (unsigned number = 0U; number < kBlocks; ++number)
		complete = Open_Block(number) != NULL && complete;
	return complete;
}

const Entry *Entries(unsigned &count, unsigned &likely)
{
	count = g_index != NULL ? PackEntries : 0U;
	likely = g_index != NULL ? PackLikely : 0U;
	return Index();
}

const Link *Links(unsigned &count)
{
	count = g_index != NULL ? PackLinks : 0U;
	return g_index != NULL ? Link_Table() : NULL;
}

Statistics Get_Statistics()
{
	Statistics statistics = {};
	statistics.entries = PackEntries;
	statistics.likely = PackLikely;
	statistics.links = PackLinks;
	statistics.blocks = kBlocks;
	statistics.blocks_open = g_open_blocks;
	statistics.bytes_open = g_open_bytes;
	statistics.packed_bytes = sizeof(PackData);
	statistics.failures = g_failures;
	return statistics;
}

} // namespace RenegadeVitaFfpProgramPack

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita

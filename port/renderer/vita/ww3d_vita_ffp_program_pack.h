#pragma once

// The shipped vitaGL fixed-function programs. The pack holds the compiled
// program of every key RenegadeVitaFfpProgramSelect can return, so no draw
// of this title needs the runtime shader compiler or a storage read. It is
// made by tools/pack_ffp_programs.py from the console compiler's own output
// and is bound to the vitaGL program cache tag: a different text generator
// leaves the pack closed and programs are built on first use as before.
//
// Programs are stored in independently compressed blocks, the likely ones
// (tools/census_ffp_programs.py) first. A block is unpacked when one of its
// programs is asked for, or on the first loading screen, and then stays, so
// programs keep their address.
// zlib only; no Vita or GL header (host-tested).

#include <stdint.h>

namespace RenegadeVitaFfpProgramPack {

struct Entry {
	uint32_t mask;
	uint32_t combiner_low;
	uint32_t combiner_high;
	uint16_t block;
	uint16_t offset;        // in 16-byte units; bit 15 marks a vertex program
};

// A patched variant worth creating before its first draw.
struct Link {
	uint32_t vertex;
	uint32_t blend;
	uint32_t entry;         // index of the fragment program
};

struct Statistics {
	unsigned entries;
	unsigned likely;        // leading entries of the likely blocks
	unsigned links;
	unsigned blocks;
	unsigned blocks_open;
	unsigned bytes_open;    // unpacked bytes held
	unsigned packed_bytes;  // size in the executable
	unsigned failures;
};

// True when the pack belongs to this program cache tag and its index is
// intact. Repeated calls are cheap.
bool Open(const char *cache_tag);
// The program bytes, or NULL when the pack is closed or lacks the key.
const void *Find(bool fragment, uint32_t mask, uint32_t combiner_low, uint32_t combiner_high);
// Index access for pre-warm: entries [0, count) in pack order.
const Entry *Entries(unsigned &count, unsigned &likely);
const Link *Links(unsigned &count);
bool Is_Vertex(const Entry &entry);
// Unpacks what is still packed (under 1 MB for the whole set), so that a
// program first used in play costs no decompression. False if a block failed.
bool Unpack_All();
Statistics Get_Statistics();

} // namespace RenegadeVitaFfpProgramPack

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita

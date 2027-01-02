// Writes the same trees of chunks through whichever ChunkSaveClass it is linked
// with and prints what the file got, what the calls returned and how many calls
// the file took. test_save_chunk_window.py compares two builds of this.
#include <climits>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "chunkio.h"
#include "wwfile.h"

namespace {

class MemoryFile : public FileClass {
public:
	explicit MemoryFile(size_t limit = SIZE_MAX) : limit(limit) {}
	std::vector<unsigned char> bytes;
	size_t position = 0, limit;
	unsigned long calls = 0;

	char const *File_Name(void) const override { return "memory"; }
	char const *Set_Name(char const *) override { return "memory"; }
	int Create(void) override { return 1; }
	int Delete(void) override { return 1; }
	bool Is_Available(int = false) override { return true; }
	bool Is_Open(void) const override { return true; }
	int Open(char const *, int = READ) override { return 1; }
	int Open(int = READ) override { return 1; }
	int Read(void *, int) override { return 0; }
	int Size(void) override { return int(bytes.size()); }
	void Close(void) override {}
	void Error(int, int = false, char const * = NULL) override {}
	void Bias(int, int = -1) override {}
	int Tell(void) override { return int(position); }
	int Seek(int pos, int dir = SEEK_CUR) override
	{
		++calls;
		position = size_t((dir == SEEK_SET ? 0 : dir == SEEK_CUR ? long(position) : long(bytes.size())) + pos);
		return int(position);
	}
	int Write(void const *buffer, int size) override
	{
		++calls;
		const size_t room = limit > position ? limit - position : 0;
		const size_t count = size_t(size) < room ? size_t(size) : room;
		if (count == 0) return 0;
		if (position + count > bytes.size()) bytes.resize(position + count);
		memcpy(bytes.data() + position, buffer, count);
		position += count;
		return int(count);
	}
};

uint32_t seed;
uint32_t Next(uint32_t below)
{
	seed = seed * 1664525U + 1013904223U;
	return (seed >> 8) % below;
}

unsigned char data[9000];

void Data(ChunkSaveClass &save)
{
	const uint32_t variables = Next(12);
	for (uint32_t i = 0; i < variables; ++i) {
		save.Begin_Micro_Chunk(Next(256));
		// The size of a micro chunk is one byte and the original does not stop
		// at 255: such a variable must come out as it always did.
		const uint32_t parts = Next(4);
		for (uint32_t part = 0; part < parts; ++part)
			save.Write(data + Next(100), Next(20) == 0 ? Next(400) : Next(14));
		save.End_Micro_Chunk();
	}
	// Around the size of the window too.
	static const uint32_t sizes[] = {0, 1, 4, 12, 700, 2039, 2040, 2041, 2047, 2048, 2049, 4096, 8191};
	if (Next(3) == 0) save.Write(data + Next(100), sizes[Next(13)]);
}

void Tree(ChunkSaveClass &save, unsigned depth)
{
	save.Begin_Chunk(Next(0x7fffffff));
	if (depth < 14 && Next(3) != 0) {
		for (uint32_t children = Next(5); children != 0; --children) Tree(save, depth + 1);
	} else Data(save);
	save.End_Chunk();
}

uint32_t Sum(const std::vector<unsigned char> &bytes)
{
	uint32_t hash = 2166136261U;
	for (unsigned char byte : bytes) hash = (hash ^ byte) * 16777619U;
	return hash;
}

} // namespace

int main()
{
	// A script string's terminator belongs to the payload. Both single
	// writes and several smaller writes must fit the one-byte length.
	for (unsigned initial : {0U, 1U, 254U}) {
		MemoryFile valid, oversized;
		ChunkSaveClass ok(&valid), bad(&oversized);
		for (ChunkSaveClass *save : {&ok, &bad}) {
			if (!save->Begin_Chunk(1) || !save->Begin_Micro_Chunk(7)) return 3;
			if (initial && save->Write(data, initial) != initial) return 4;
		}
		if (ok.Write(data, 255 - initial) != 255 - initial ||
			!ok.End_Micro_Chunk() || !ok.End_Chunk() || ok.Has_Error()) return 5;
		if (valid.bytes.size() != 8 + 2 + 255 || valid.bytes[9] != 255) return 6;
		if (bad.Write(data, 256 - initial) != 0 || !bad.Has_Error()) return 7;
		bad.End_Micro_Chunk();
		bad.End_Chunk();
	}
	for (size_t i = 0; i < sizeof(data); ++i) data[i] = (unsigned char)(i * 7 + i / 256);
	unsigned long calls = 0;
	for (uint32_t round = 1; round <= 120; ++round) {
		MemoryFile file;
		ChunkSaveClass save(&file);
		seed = round;
		// A file may hold something before, between and after its chunks.
		for (unsigned part = 0; part < 6; ++part) {
			file.Write(data, int(Next(3)));
			Tree(save, 0);
			if (file.Tell() != file.Size()) return 1;
		}
		calls += file.calls;
		std::printf("tree %u bytes=%zu sum=%08x error=%d depth=%d\n", round, file.bytes.size(),
			Sum(file.bytes), save.Has_Error(), save.Cur_Chunk_Depth());
		// A full card must be known at the latest when the outermost chunk ends.
		const size_t whole = file.bytes.size();
		if (round > 12 || whole == 0) continue;
		for (unsigned step = 0; step <= 40; ++step) {
			MemoryFile small(whole * step / 40);
			ChunkSaveClass limited(&small);
			seed = round;
			bool done = true;
			for (unsigned part = 0; part < 6; ++part) {
				small.Write(data, int(Next(3)));
				Tree(limited, 0);
				done = done && !limited.Has_Error();
			}
			if (step < 40 && done && small.bytes.size() == whole) return 2;
			std::printf("room %u/%u error=%d\n", round, step, limited.Has_Error());
		}
	}
	std::fprintf(stderr, "calls %lu\n", calls);
	return 0;
}

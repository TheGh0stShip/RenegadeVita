// Protected values with and without other players: the staged data safe under a
// clock that the test moves.
#include "datasafe.h"
#include "gametype.h"
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <vector>

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "line %d: %s\n", __LINE__, #x); std::exit(1); } } while (0)

struct Safe : GenericDataSafeClass {
	static DWORD Key() { return SimpleKey; }
	static int Faults() { return CRCErrors; }
	static void Damage() { Checksum ^= 0x1234; }
};

static std::vector<std::unique_ptr<SafeDataClass<int>>> counts;
static std::vector<std::unique_ptr<SafeDataClass<float>>> levels;
static int moved = 0;

// Reads everything until `reads` are done and expects what was written.
static void Read(int reads, int offset)
{
	for (int done = 0; done < reads;) {
		for (size_t i = 0; i < counts.size(); ++i, done += 2) {
			CHECK((int)*counts[i] == int(i) * 7 + offset);
			CHECK((float)*levels[i] == float(i) * 0.5F - float(offset));
		}
		SystemTime.now += 20; // about 25 s for 100,000 reads
	}
}

static void Write(int offset)
{
	for (size_t i = 0; i < counts.size(); ++i) {
		*counts[i] = int(i) * 7 + offset;
		*levels[i] = float(i) * 0.5F - float(offset);
	}
}

int main()
{
	for (int i = 0; i < 40; ++i) {
		counts.emplace_back(new SafeDataClass<int>(i * 7));
		levels.emplace_back(new SafeDataClass<float>(float(i) * 0.5F));
	}
	for (GameTypeEnum solo : { GAMETYPE_NONE, GAMETYPE_MISSION, GAMETYPE_SKIRMISH }) {
		cGameType::Set_Game_Type(solo);
		const DWORD key = Safe::Key();
		Read(400000, moved);
		CHECK(Safe::Key() == key);
		Write(++moved);
		// A wrong checksum shows whether anything still walks the store.
		Safe::Damage();
		Read(400000, moved);
		CHECK(Safe::Faults() == 0);
		Safe::Damage(); // the same change again takes it back
		CHECK(Safe::Key() == key);
	}
	// A network game that follows: guarded as before, and nothing left over
	// from solo play looks like tampering.
	cGameType::Set_Game_Type(GAMETYPE_MULTIPLAY);
	DWORD key = Safe::Key();
	for (int i = 0; i < 4; ++i) {
		Read(400000, moved);
		CHECK(Safe::Key() != key);
		key = Safe::Key();
		Write(++moved);
	}
	CHECK(Safe::Faults() == 0);
	Safe::Damage();
	SystemTime.now += 20000;
	Read(110000, moved);
	CHECK(Safe::Faults() != 0);
	std::puts("datasafe solo PASS");
	return 0;
}

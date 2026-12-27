// Reads a small set of archives through the original archive classes, with and
// without the asset store, and compares every byte and position.
#include "renegade_asset_store.h"
#include "renegade_file_factory.h"
#include "mixfile.h"
#include "ffactorylist.h"
#include "wwfile.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>
#include <string>
#include <thread>
#include <vector>
#define CHECK(x) do { if (!(x)) { fprintf(stderr, "line %d: %s\n", __LINE__, #x); abort(); } } while (0)

static std::atomic<unsigned> opened{0U};
static void Count_Open(const char *, int, int) { ++opened; }

static std::string Whole(FileFactoryClass &list, const char *name)
{
	FileClass *file = list.Get_File(name);
	CHECK(file != nullptr && file->Is_Available() && file->Open(FileClass::READ));
	std::string bytes(static_cast<size_t>(file->Size()), 0);
	CHECK(file->Read(&bytes[0], file->Size()) == file->Size());
	file->Close();
	CHECK(!file->Is_Open());
	list.Return_File(file);
	return bytes;
}

// The same steps on both files must give the same bytes and positions.
static void Compare(FileClass &stored, FileClass &direct, unsigned seed)
{
	std::mt19937 random(seed);
	CHECK(stored.Open(FileClass::READ) && direct.Open(FileClass::READ));
	CHECK(stored.Is_Open() && stored.Size() == direct.Size());
	const int size = direct.Size();
	for (int step = 0; step < 200; ++step) {
		if (random() % 3U == 0U) {
			const int way = static_cast<int>(random() % 3U);
			const int base = way == SEEK_SET ? 0 : way == SEEK_CUR ? direct.Tell() : size;
			const int to = static_cast<int>(random() % static_cast<unsigned>(size + 1));
			CHECK(stored.Seek(to - base, way) == direct.Seek(to - base, way));
		} else {
			char a[4096] = {}, b[4096] = {};
			const int length = random() % 4U ? static_cast<int>(random() % 32U) : static_cast<int>(random() % 4096U);
			CHECK(stored.Read(a, length) == direct.Read(b, length));
			CHECK(memcmp(a, b, sizeof(a)) == 0);
		}
		CHECK(stored.Tell() == direct.Tell());
	}
	stored.Close();
	direct.Close();
}

int main(int argc, char **argv)
{
	CHECK(argc == 3);
	const std::string mode = argv[2];
	RenegadePathRoots roots = {argv[1], argv[1], argv[1], argv[1]};
	RenegadeRootedFileFactoryClass root(roots);
	RenegadePathRoots loose_roots = roots;
	const std::string loose_folder = std::string(argv[1]) + "/Data";
	loose_roots.retail = loose_folder.c_str();
	RenegadeRootedFileFactoryClass loose(loose_roots);
	MixFileFactoryClass always2("Data\\Always2.dat", &root), always("Data\\Always.dat", &root),
		level("Data\\M01.mix", &root);
	CHECK(always2.Is_Valid() && always.Is_Valid() && level.Is_Valid());
	FileFactoryListClass list;
	list.Add_FileFactory(&loose, "");
	list.Add_FileFactory(&always2, "Always2.dat");
	list.Add_FileFactory(&always, "Always.dat");
	list.Add_FileFactory(&level, "M01.mix");
	Renegade_File_Factory_Reset_Archive_Streams(true);
	Renegade_File_Factory_Set_Member_Open_Hook(Count_Open);

	const char *const shared[] = {
		"h_a_walk.w3d", "h_b_walk.w3d", "e_spark.w3d", "b_listed.w3d", "w_big.w3d", "x1_both.w3d",
		"spark.dds", "flash.tga", "scene.txt", "ag_empty_name.w3d",
	};
	const char *const others[] = { "c_soldier.w3d", "soldier.dds", "voice.wav", "e_level.w3d", "e_loose.w3d" };
	std::vector<std::string> before;
	for (const char *name : shared) before.push_back(Whole(list, name));
	for (const char *name : others) before.push_back(Whole(list, name));

	// The paths as the file class resolves them.
	const char *const logical[] = { "Data\\Always2.dat", "Data\\Always.dat" };
	std::string physical[2];
	const char *paths[2];
	for (int i = 0; i < 2; ++i) {
		const RenegadeResolvedPath path = Renegade_Resolve_Path(roots, logical[i], RENEGADE_PATH_READ);
		CHECK(path.success);
		physical[i] = path.physical;
		paths[i] = physical[i].c_str();
	}
	const size_t room = mode == "small" ? 40000U : 4U * 1024U * 1024U;
	std::vector<unsigned char> block(room + 16U);
	unsigned char *const memory = block.data() + (16U - reinterpret_cast<uintptr_t>(block.data()) % 16U) % 16U;
	static RenegadeAssetStore store;
	CHECK(!store.Start(paths, 0U, memory, room) && !store.Start(paths, 2U, nullptr, room));
	store.Hold(true);
	CHECK(store.Start(paths, 2U, memory, room) && store.Started());
	CHECK(!store.Start(paths, 2U, memory, room));
	Renegade_File_Factory_Set_Asset_Store(&store);
	// Held back, it leaves everything to the archives.
	std::this_thread::sleep_for(std::chrono::milliseconds(60));
	CHECK(!store.Finished() && store.Get_Statistics().reads == 0U);
	CHECK(Whole(list, shared[0]) == before[0]);
	store.Hold(false);
	// Reading goes on while it fills.
	for (unsigned round = 0U; !store.Finished(); ++round) {
		CHECK(round < 100000U);
		const unsigned i = round % 10U;
		CHECK(Whole(list, shared[i]) == before[i]);
	}
	const RenegadeAssetStore::Statistics stats = store.Get_Statistics();
	CHECK(stats.failed == 0U && stats.bytes <= room);
	if (mode == "small") {
		CHECK(stats.left_out != 0U);
		for (unsigned i = 0U; i < 10U; ++i) CHECK(Whole(list, shared[i]) == before[i]);
		puts("asset store small block PASS");
		return 0;
	}
	CHECK(stats.left_out == 0U && stats.models == 9U && stats.textures == 2U && stats.texts == 1U);
	std::vector<std::string> listed;
	store.For_Each_Listed([&listed](const char *name) { listed.push_back(name); return true; });
	// The weapon of the archives is on the list too: always.dep has only movements.
	CHECK(listed.size() == 5U && listed[0] == "h_a_walk.w3d" && listed[1] == "b_listed.w3d" &&
		listed[2] == "not_there.w3d" && listed[3] == "w_big.w3d" && listed[4] == "p_box.w3d");

	// The archive copy of the loose file is among them and is never asked for.
	// Now nothing of this needs the card any more, in whatever way it is read.
	opened = 0U;
	for (unsigned i = 0U; i < 10U; ++i) CHECK(Whole(list, shared[i]) == before[i]);
	CHECK(opened == 0U && store.Get_Statistics().served >= 10U);
	// What a level or a loose file brings itself is never answered from memory.
	for (unsigned i = 0U; i < 5U; ++i) CHECK(Whole(list, others[i]) == before[10U + i]);
	CHECK(opened == 4U);

	for (unsigned i = 0U; i < 10U; ++i) {
		for (unsigned seed = 0U; seed < 8U; ++seed) {
			FileClass *stored = list.Get_File(shared[i]);
			Renegade_File_Factory_Set_Asset_Store(nullptr);
			FileClass *direct = list.Get_File(shared[i]);
			CHECK(direct->Open(FileClass::READ));
			direct->Close();
			Renegade_File_Factory_Set_Asset_Store(&store);
			CHECK(stored->Open(FileClass::READ));
			CHECK(stored->Get_Date_Time() == direct->Get_Date_Time() && direct->Get_Date_Time() != 0U);
			stored->Close();
			// The store answers the first one only.
			std::string bytes = before[i];
			struct Memory final : public FileClass {
				std::string bytes; int at = 0; bool open = false;
				char const *File_Name(void) const override { return "memory"; }
				char const *Set_Name(char const *) override { return "memory"; }
				int Create(void) override { return 0; }
				int Delete(void) override { return 0; }
				bool Is_Available(int = false) override { return true; }
				bool Is_Open(void) const override { return open; }
				int Open(char const *, int = READ) override { return Open(); }
				int Open(int = READ) override { open = true; at = 0; return 1; }
				int Read(void *to, int size) override
				{
					const int left = int(bytes.size()) - at, n = size < left ? size : left;
					memcpy(to, bytes.data() + at, size_t(n));
					at += n;
					return n;
				}
				int Seek(int pos, int dir = SEEK_CUR) override
				{
					at = (dir == SEEK_SET ? 0 : dir == SEEK_CUR ? at : int(bytes.size())) + pos;
					return at;
				}
				int Size(void) override { return int(bytes.size()); }
				int Write(void const *, int) override { return 0; }
				void Close(void) override { open = false; }
				void Error(int, int = false, char const * = nullptr) override {}
				void Bias(int, int = -1) override {}
				void *Get_File_Handle(void) override { return nullptr; }
			} reference;
			reference.bytes = bytes;
			Compare(*stored, reference, seed * 100U + i);
			list.Return_File(stored);
			list.Return_File(direct);
		}
	}

	// A caller that wants the native file gets it at the same position, and
	// the logical file goes on from there.
	FileClass *file = list.Get_File("w_big.w3d");
	CHECK(file->Open(FileClass::READ));
	char head[100], rest[100];
	CHECK(file->Read(head, 100) == 100);
	opened = 0U;
	CHECK(file->Get_File_Handle() != nullptr && file->Is_Open());
	CHECK(file->Read(rest, 100) == 100 && memcmp(rest, before[4].data() + 100, 100) == 0);
	file->Close();
	list.Return_File(file);

	// Several threads at once, as the picture loader does.
	std::vector<std::thread> threads;
	for (unsigned t = 0U; t < 4U; ++t) threads.emplace_back([&] {
		RenegadeRootedFileFactoryClass own_root(roots);
		for (unsigned round = 0U; round < 50U; ++round)
			for (unsigned i = 0U; i < 10U; ++i) CHECK(Whole(list, shared[i]) == before[i]);
	});
	for (std::thread &thread : threads) thread.join();
	Renegade_File_Factory_Reset_Archive_Streams(false);
	puts("asset store PASS");
	return 0;
}

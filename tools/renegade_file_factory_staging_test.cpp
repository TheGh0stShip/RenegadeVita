// Host contract: write-only rooted files staged in memory produce exactly the
// bytes, return values and cursor positions of direct BufferedFileClass
// writes, including original ChunkSaveClass output, and reach the card in one
// write at Close (or at destruction).
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <sys/stat.h>
#include <unistd.h>
#include <vector>
#include <thread>
#include <fcntl.h>
#include <cerrno>

#include "bufffile.h"
#include "chunkio.h"
#include "renegade_file_factory.h"
#include "renegade_load_io.h"
#include "../port/platform/a35_opening_streams.h"

namespace {

#define CHECK(condition) do { if (!(condition)) { \
	std::fprintf(stderr, "check failed at line %d: %s\n", __LINE__, #condition); \
	std::abort(); } } while (0)

std::string Read_All(const std::string &path)
{
	std::string contents;
	FILE *file = std::fopen(path.c_str(), "rb");
	if (file == NULL) return contents;
	char buffer[4096];
	size_t count = 0;
	while ((count = std::fread(buffer, 1, sizeof(buffer), file)) != 0) contents.append(buffer, count);
	std::fclose(file);
	return contents;
}

struct Random {
	unsigned state;
	unsigned Next() { state = state * 1103515245U + 12345U; return state >> 8; }
};

void Random_Operations(FileClass &file, unsigned seed, std::vector<int> &results)
{
	Random random = {seed};
	unsigned char data[700];
	const unsigned operations = 1U + random.Next() % 400U;
	for (unsigned op = 0; op < operations; ++op) {
		const unsigned pick = random.Next() % 10U;
		if (pick < 5U) {
			const unsigned limit = random.Next() % 8U == 0U ? 700U : 40U;
			const int size = static_cast<int>(random.Next() % limit);
			for (int i = 0; i < size; ++i) data[i] = static_cast<unsigned char>(random.Next());
			results.push_back(file.Write(data, size));
		} else if (pick < 7U) {
			results.push_back(file.Seek(static_cast<int>(random.Next() % 300U) - 100, SEEK_CUR));
		} else if (pick < 8U) {
			results.push_back(file.Seek(static_cast<int>(random.Next() % 3000U), SEEK_SET));
		} else if (pick < 9U) {
			results.push_back(file.Seek(-static_cast<int>(random.Next() % 200U), SEEK_END));
		} else {
			results.push_back(file.Tell());
		}
	}
}

void Write_Chunks(FileClass &file, unsigned seed)
{
	Random random = {seed};
	ChunkSaveClass save(&file);
	for (unsigned chunk = 0; chunk < 40U; ++chunk) {
		save.Begin_Chunk(0x100U + chunk);
		for (unsigned inner = 0; inner < random.Next() % 6U; ++inner) {
			save.Begin_Chunk(0x200U + inner);
			for (unsigned micro = 0; micro < random.Next() % 9U; ++micro) {
				unsigned char payload[64];
				const unsigned size = random.Next() % sizeof(payload);
				for (unsigned i = 0; i < size; ++i) payload[i] = static_cast<unsigned char>(random.Next());
				save.Begin_Micro_Chunk(micro + 1U);
				save.Write(payload, size);
				save.End_Micro_Chunk();
			}
			save.End_Chunk();
		}
		const unsigned value = random.Next();
		save.Write(&value, sizeof(value));
		save.End_Chunk();
	}
}

} // namespace

int main()
{
	{
		struct Factory {
			char text[32] = "1\tcommand, 1\r\n; test\r\n";
			FileClass *Get_File(const char *name) {
				if (stricmp(name, "x1a_demo.txt")) return nullptr;
				return new RAMFileClass(text, strlen(text));
			}
			void Return_File(FileClass *file) { delete file; }
		} factory;
		A35FlyoverScripts scripts;
		for (auto name : {"X1A_demo.txt", "x1a_demo.TXT", "x1a_missing.txt",
			"X1A_../bad.txt", "X1A_bad.w3d", "x1h_other.txt", "X1A_"})
			scripts.Index(name);
		CHECK(scripts.Count()==2 && scripts.Prepare(factory,0));
		CHECK(!scripts.Prepare(factory,1) && !scripts.Prepare(factory,2));
		CHECK(!scripts.Get("x1a_missing.txt") && !scripts.Get("data/x1a_demo.txt"));
		auto *a = scripts.Get("x1a_demo.txt");
		auto *b = scripts.Get("X1A_DEMO.TXT");
		CHECK(a && b && a->Open() && a->Is_Available() && b->Open() && scripts.Hits()==2);
		scripts.Clear();
		CHECK(!scripts.Bytes() && !scripts.Hits() && !scripts.Get("x1a_demo.txt"));
		char c;
		for (unsigned i=0; i<strlen(factory.text); ++i)
			CHECK(a->Read(&c,1)==1 && c==factory.text[i]);
		CHECK(!a->Read(&c,1) && b->Read(&c,1)==1 && c=='1');
		delete a;
		delete b;
		factory.text[0]='2';
		CHECK(scripts.Prepare(factory,0));
		a = scripts.Get("x1a_demo.txt");
		CHECK(a && a->Open() && a->Read(&c,1)==1 && c=='2');
		delete a;
		scripts.Reset_Index();
		CHECK(!scripts.Count() && !scripts.Bytes());
	}
	{
		A35ExplosionWaves bank;
		const unsigned sizes[] = {185830, 168056, 190886, 154776};
		for (unsigned i = 0; i < 4; ++i) {
			auto *data = static_cast<unsigned char *>(calloc(sizes[i], 1));
			CHECK(data);
			memcpy(data, "RIFF1234WAVE", 12);
			data[sizes[i]-1] = i + 1;
			char name[32];
			snprintf(name, sizeof(name), "blast%u.wav", i);
			CHECK(bank.Remember(name, data, sizes[i]) && !data);
		}
		CHECK(bank.Bytes() == 699548 && !bank.Get("missing.wav"));
		auto *last = bank.Get("BLAST3.wav");
		CHECK(last && last->Open() && last->Size() == 154776);
		bank.Clear();
		unsigned char marker = 0;
		CHECK(last->Seek(154775, SEEK_SET) == 154775 && last->Read(&marker, 1) == 1 && marker == 4);
		delete last;
	}
	{
		struct Factory {
			char source[17] = "RIFF1234WAVEtest";
			int opens = 0, returns = 0;
			FileClass *Get_File(const char *) {
				++opens;
				return new RAMFileClass(source, 16);
			}
			void Return_File(FileClass *file) {
				CHECK(!file->Is_Open());
				++returns;
				delete file;
			}
		} factory;
		A35WaveBank<1> bank;
		CHECK(!bank.Prepare(factory, "../bad.wav", 16) && !factory.opens);
		CHECK(!bank.Prepare(factory, "blast.wav", 15) && !bank.Bytes());
		CHECK(bank.Prepare(factory, "blast.wav", 16) && bank.Bytes()==16);
		CHECK(!bank.Prepare(factory, "BLAST.WAV", 16) && factory.opens==2);
		CHECK(!bank.Prepare(factory, "other.wav", 16) && factory.returns==3);
		// M13 snow and M01 concrete reuse storage across level changes.
		A35WaveBank<9> steps;
		CHECK(steps.Prepare(factory, "stpsnowr1.wav", 16));
		auto *old = steps.Get("STPSNOWR1.WAV");
		steps.Clear();
		CHECK(!steps.Get("stpsnowr1.wav") && !steps.Hits());
		factory.source[12] = 'c';
		for (int i = 1; i <= 7; ++i) {
			char name[32];
			snprintf(name, sizeof(name), "stpccw%d.wav", i);
			CHECK(steps.Prepare(factory, name, 16));
		}
		auto *current = steps.Get("STPCCW7.WAV");
		CHECK(steps.Hits() == 1 && !steps.Get("stpccw8.wav"));
		char marker;
		CHECK(old && old->Open() && old->Seek(12, SEEK_SET)==12 && old->Read(&marker,1)==1 && marker=='t');
		CHECK(current && current->Open() && current->Seek(12, SEEK_SET)==12 &&
			current->Read(&marker,1)==1 && marker=='c');
		delete old;
		delete current;
		CHECK(factory.returns == 11);
		factory.source[0]='?';
		auto *sound = bank.Get("blast.wav");
		char bytes[4];
		CHECK(sound && sound->Open() && sound->Read(bytes, 4)==4 && !memcmp(bytes,"RIFF",4));
		delete sound;
		bank.Clear();
		CHECK(!bank.Prepare(factory, "blast.wav", 16) && factory.returns==12);
		A35OpeningMemberBank<1, false> model;
		CHECK(!model.Prepare(factory, "test.w3d", 15));
		CHECK(model.Prepare(factory, "test.w3d", 16));
		CHECK(!model.Get("../test.w3d") && !model.Get("other.w3d"));
		auto *one = model.Get("TEST.W3D");
		auto *two = model.Get("test.w3d");
		CHECK(one && two && model.Hits()==2);
		model.Clear();
		CHECK(!model.Get("test.w3d") && !model.Bytes());
		CHECK(one->Open() && two->Open());
		CHECK(one->Read(bytes, 4)==4 && !memcmp(bytes, "?IFF", 4));
		CHECK(two->Read(bytes, 4)==4 && !memcmp(bytes, "?IFF", 4));
		one->Close();
		two->Close();
		delete one;
		delete two;
	}
	// A reader detached from the cache must survive a mission change.
	{
		A35WaveBank<20> bank;
		for (int i = 0; i <= 20; ++i) {
			char name[32];
			snprintf(name, sizeof(name), "step%d.wav", i);
			auto *data = static_cast<unsigned char *>(malloc(16));
			CHECK(data);
			memcpy(data, "RIFF1234WAVEtest", 16);
			CHECK(bank.Remember(name, data, 16) == (i < 20));
			CHECK((data == nullptr) == (i < 20));
			free(data);
		}
		CHECK(bank.Bytes() == 320 && bank.Contains("STEP19.wav"));
		FileClass *a = bank.Get("Step19.wav"), *b = bank.Get("step19.wav");
		CHECK(a && b && a != b && !a->Open(FileClass::WRITE) && !b->Write("x", 1));
		CHECK(a->Open() && b->Open() && !a->Write("x", 1));
		CHECK(bank.Hits() == 2 && a->Seek(8, SEEK_SET) == 8);
		bank.Clear();
		CHECK(!bank.Get("step19.wav") && !bank.Bytes() && !bank.Hits());
		char bytes[4];
		CHECK(a->Read(bytes, 4) == 4 && !memcmp(bytes, "WAVE", 4));
		CHECK(b->Read(bytes, 4) == 4 && !memcmp(bytes, "RIFF", 4));
		delete a;
		delete b;
	}
	char base[] = "build/renegade-staging-XXXXXX";
	CHECK(mkdtemp(base) != NULL);
	const std::string root(base);
	const std::string retail = root + "/retail", user = root + "/user";
	const std::string cache = root + "/cache", mods = root + "/mods";
	mkdir(retail.c_str(), 0777);
	mkdir(user.c_str(), 0777);
	// Bare .sav names resolve into the writable save namespace, as in game.
	mkdir((user + "/save").c_str(), 0777);
	const RenegadePathRoots roots = {retail.c_str(), user.c_str(), cache.c_str(), mods.c_str()};
	const std::string reference_path = root + "/reference.bin";
	// Exercise the real RawFileClass and BufferedFileClass, including the
	// closed-file Bias probe and the second open of the same MIX.
	CHECK(mkdir((retail + "/Data").c_str(), 0777) == 0);
	std::vector<unsigned char> archive(131073);
	for (size_t i = 0; i < archive.size(); ++i) archive[i] = (i * 73 + i / 257) & 255;
	FILE *mix = fopen((retail + "/Data/M01.mix").c_str(), "wb");
	CHECK(mix && fwrite(archive.data(), 1, archive.size(), mix) == archive.size());
	CHECK(fclose(mix) == 0);
	const int length = 266278;
	{
		std::vector<unsigned char> sounds(length * 2 + 13, 1);
		for (int offset : {13, 13 + length}) {
			memcpy(sounds.data() + offset, "RIFF....WAVE", 12);
			sounds[offset + 12] = offset == 13 ? 12 : 34;
		}
		for (const char *name : {"a.mix", "b.mix"}) {
			FILE *out = fopen((retail + "/Data/" + name).c_str(), "wb");
			CHECK(out && fwrite(sounds.data(), 1, sounds.size(), out) == sounds.size());
			CHECK(fclose(out) == 0);
			sounds[13 + 12] = 56;
		}
	}
	const unsigned initial = Renegade_File_Factory_Get_Load_Io_Mode();
	CHECK(initial == RENEGADE_LOAD_IO_DEFAULT);
	// The archive can disappear after Bias measured its size. A refused
	// native open must leave this member closed and safe to reopen.
	{
		const std::string path = retail + "/Data/M01.mix";
		const std::string held = path + ".held";
		Renegade_File_Factory_Set_Load_Io_Mode(0);
		RenegadeRootedFileClass member(roots, "Data/M01.mix");
		member.Bias(29, 19);
		CHECK(!member.Is_Open() && rename(path.c_str(), held.c_str()) == 0);
		CHECK(!member.Open(FileClass::READ) && !member.Is_Open());
		CHECK(rename(held.c_str(), path.c_str()) == 0);
		CHECK(member.Open(FileClass::READ) && member.Tell() == 0);
		unsigned char bytes[20];
		CHECK(member.Read(bytes, sizeof(bytes)) == 19);
		CHECK(!memcmp(bytes, archive.data() + 29, 19));
		member.Close();
		Renegade_File_Factory_Set_Load_Io_Mode(initial);
	}
	CHECK(Renegade_Load_Io_Parse_Flag("RVIO1 0\n", 8) == 0);
	CHECK(Renegade_Load_Io_Parse_Flag("RVIO1 8\n", 8) == initial);
	for (unsigned mode : {0U, 3U}) {
		Renegade_File_Factory_Set_Load_Io_Mode(mode);
		Renegade_File_Factory_Reset_Statistics();
		for (int offset : {29, 20021, 65535}) {
			RenegadeRootedFileClass member(roots, "Data/M01.mix");
			member.Bias(offset, 49157);
			CHECK(member.Open(FileClass::READ) && member.Size() == 49157);
			FileClass &logical = member;
			CHECK(logical.Tell() == 0);
			std::vector<unsigned char> image(50000);
			CHECK(member.Read(image.data(), 4096) == 4096);
			CHECK(logical.Tell() == 4096 && logical.Tell() == 4096);
			CHECK(member.Read(image.data() + 4096, 45904) == 45061);
			CHECK(!memcmp(image.data(), archive.data() + offset, 49157));
			CHECK(member.Tell() == 49157 && member.Read(image.data(), 1) == 0);
			CHECK(member.Seek(23, SEEK_SET) == 23 && member.Read(image.data(), 4) == 4);
			CHECK(!memcmp(image.data(), archive.data() + offset + 23, 4));
			CHECK(logical.Tell() == 27);
			CHECK(member.Seek(-4, SEEK_CUR) == 23 && logical.Tell() == 23);
			CHECK(member.Seek(-9, SEEK_END) == 49148);
			CHECK(member.Read(image.data(), 20) == 9 && logical.Tell() == 49157);
			CHECK(!memcmp(image.data(), archive.data() + offset + 49148, 9));
			Random rng = {static_cast<unsigned>(offset)};
			int position = 49157;
			for (unsigned op = 0; op < 2000; ++op) {
				if (rng.Next() % 4U == 0) {
					position = static_cast<int>(rng.Next() % 49158U);
					CHECK(logical.Seek(position, SEEK_SET) == position);
				} else {
					const int request = static_cast<int>(rng.Next() % 22000U);
					const int expected = request < 49157 - position ? request : 49157 - position;
					CHECK(logical.Read(image.data(), request) == expected);
					CHECK(!memcmp(image.data(), archive.data() + offset + position, expected));
					position += expected;
				}
				CHECK(logical.Tell() == position);
			}
			// Walk a live refill with unaligned destinations, then straddle a
			// refill boundary and the end of the biased member. Exercise both
			// tracked and ordinary streams against the same reference bytes.
			CHECK(logical.Seek(0, SEEK_SET) == 0);
			int cursor = 0;
			for (int shift = 0; shift < 16; ++shift) {
				for (int size = 1; size <= 33; ++size) {
					const int skip = (size + shift) % 13;
					CHECK(logical.Seek(skip, SEEK_CUR) == cursor + skip);
					cursor += skip;
					unsigned char dst[52];
					memset(dst, 0xa5, sizeof(dst));
					CHECK(logical.Read(dst + shift + 1, size) == size);
					CHECK(dst[shift] == 0xa5 && dst[shift + 1 + size] == 0xa5);
					CHECK(!memcmp(dst + shift + 1, archive.data() + offset + cursor, size));
					cursor += size;
					CHECK(logical.Tell() == cursor);
				}
			}
			CHECK(logical.Seek(0, SEEK_SET) == 0);
			CHECK(logical.Read(image.data(), 4) == 4);
			CHECK(logical.Seek(16376, SEEK_CUR) == 16380);
			CHECK(logical.Read(image.data(), 12) == 12);
			CHECK(!memcmp(image.data(), archive.data() + offset + 16380, 12));
			CHECK(logical.Seek(16376, SEEK_CUR) == 32768);
			CHECK(logical.Read(image.data(), 8) == 8);
			CHECK(!memcmp(image.data(), archive.data() + offset + 32768, 8));
			CHECK(logical.Seek(16375, SEEK_CUR) == 49151);
			CHECK(logical.Read(image.data(), 32) == 6 && logical.Tell() == 49157);
			CHECK(!memcmp(image.data(), archive.data() + offset + 49151, 6));
			CHECK(logical.Read(image.data(), 1) == 0);
			CHECK(logical.Seek(-5, SEEK_CUR) == 49152);
			CHECK(logical.Read(image.data(), 1) == 1);
			CHECK(logical.Seek(4, SEEK_CUR) == 49157 && logical.Read(image.data(), 1) == 0);
			// A native handle may move again after the first subsequent Tell.
			CHECK(member.Seek(0, SEEK_SET) == 0 && logical.Tell() == 0);
			FILE *raw = static_cast<FILE *>(member.Get_File_Handle());
			for (int pos : {13, 47}) {
				CHECK(fseek(raw, offset + pos, SEEK_SET) == 0);
				CHECK(logical.Tell() == pos);
			}
			member.Close();
		}
		const auto io = Renegade_File_Factory_Get_Statistics();
		CHECK(io.archive_size_reuses == (mode ? 2U : 0U));
		CHECK(io.open_attempts == (mode ? 4U : 6U));
		CHECK(io.direct_read_streams == (mode ? 4U : 0U));
	}
	Renegade_File_Factory_Set_Load_Io_Mode(initial);
	Renegade_File_Factory_Reset_Statistics();

	// Reuse must operate on independent WWLib buffered cursors. The native
	// stream may be positioned thousands of bytes ahead of the logical one.
	{
		Renegade_File_Factory_Reset_Archive_Streams(true);
		RenegadeRootedFileClass a(roots, "Data/M01.mix"), b(roots, "Data/M01.mix");
		a.Bias(13, 5000);
		b.Bias(70000, 6000);
		unsigned char bytes[128];
		CHECK(a.Open(FileClass::READ) && a.Read(bytes, 7) == 7);
		CHECK(!memcmp(bytes, archive.data()+13, 7));
		a.Close();
		CHECK(b.Open(FileClass::READ) && b.Read(bytes, 127) == 127);
		CHECK(!memcmp(bytes, archive.data()+70000, 127) && b.Tell()==127);
		CHECK(a.Open(FileClass::READ) && a.Read(bytes, 23) == 23);
		CHECK(!memcmp(bytes, archive.data()+13, 23));
		CHECK(b.Read(bytes, 12) == 12 && !memcmp(bytes, archive.data()+70127, 12));
		CHECK(Renegade_File_Factory_Get_Statistics().positional_reads == 1);
		CHECK(b.Seek(-5, SEEK_CUR)==134 && b.Read(bytes, 7)==7);
		CHECK(!memcmp(bytes, archive.data()+70134, 7));
		CHECK(b.Seek(-4, SEEK_END)==5996 && b.Read(bytes, 9)==4);
		CHECK(!memcmp(bytes, archive.data()+75996, 4) && b.Read(bytes, 1)==0);
		CHECK(b.Seek(0, SEEK_SET)==0 && b.Read(bytes, 4)==4);
		CHECK(!memcmp(bytes, archive.data()+70000, 4));
		CHECK(a.Tell()==23 && a.Size()==5000);
		b.Close();
		a.Close();
		auto stats = Renegade_File_Factory_Get_Statistics();
		CHECK(stats.archive_stream_hits == 1 && stats.archive_stream_misses == 2);
		std::thread other([&] {
			RenegadeRootedFileClass reader(roots, "Data/M01.mix");
			reader.Bias(88, 512);
			CHECK(reader.Open(FileClass::READ) && reader.Read(bytes, 6)==6);
			CHECK(!memcmp(bytes, archive.data()+88, 6));
		});
		other.join();
		CHECK(Renegade_File_Factory_Get_Statistics().archive_stream_hits == 1);
		CHECK(a.Open(FileClass::READ) && a.Seek(-7, SEEK_END)==4993);
		CHECK(a.Read(bytes, sizeof(bytes))==7 && !memcmp(bytes,archive.data()+5006,7));
		Renegade_File_Factory_Reset_Archive_Streams(true);
		a.Close(); // outstanding reader from the pre-resume generation
		CHECK(b.Open(FileClass::READ) && b.Tell()==0);
		CHECK(b.Get_File_Handle()!=nullptr);
		b.Close(); // exposed native cursor cannot be reused
		CHECK(a.Open(FileClass::READ));
		a.Close();
		stats = Renegade_File_Factory_Get_Statistics();
		CHECK(stats.archive_stream_hits==2 && stats.archive_stream_misses==4);
		CHECK(!stats.archive_stream_rejects);
		Renegade_File_Factory_Reset_Archive_Streams(false);
		Renegade_File_Factory_Reset_Statistics();
	}

	// Exclusive loans may leave the native cursor untouched until exposure.
	{
		Renegade_File_Factory_Reset_Statistics();
		Renegade_File_Factory_Reset_Archive_Streams(true);
		RenegadeRootedFileClass first(roots, "Data/M01.mix");
		first.Bias(13, 512);
		CHECK(first.Open(FileClass::READ));
		first.Close();
		RenegadeRootedFileClass next(roots, "Data/M01.mix");
		next.Bias(70000, 49157);
		std::vector<unsigned char> bytes(49157);
		CHECK(next.Open(FileClass::READ) && next.Tell()==0 && next.Size()==49157);
		CHECK(next.Seek(0, SEEK_END)==49157 && next.Tell()==49157);
		CHECK(next.Seek(0, SEEK_SET)==0 && next.Tell()==0);
		CHECK(ftell(static_cast<FILE *>(next.BufferedFileClass::Get_File_Handle()))==13);
		CHECK(next.Read(bytes.data(), 49157)==49157 && next.Tell()==49157);
		CHECK(!memcmp(bytes.data(), archive.data()+70000, 49157));
		CHECK(ftell(static_cast<FILE *>(next.BufferedFileClass::Get_File_Handle()))==13);
		CHECK(next.Seek(-11, SEEK_CUR)==49146 && next.Read(bytes.data(), 20)==11);
		CHECK(!memcmp(bytes.data(), archive.data()+119146, 11));
		next.Close();
		RenegadeRootedFileClass tail(roots, "Data/M01.mix");
		tail.Bias(131070, 19);
		CHECK(tail.Open(FileClass::READ) && tail.Read(bytes.data(),19)==3);
		CHECK(!memcmp(bytes.data(),archive.data()+131070,3) && tail.Tell()==3);
		tail.Close();
		CHECK(first.Open(FileClass::READ) && first.Read(bytes.data(),512)==512);
		CHECK(ftell(static_cast<FILE *>(first.Get_File_Handle()))==525);
		first.Close();
		auto stats = Renegade_File_Factory_Get_Statistics();
		CHECK(stats.positional_reads==2 && stats.positional_bytes==49669);
		CHECK(stats.positional_fallbacks==1);
		// StreamSoundBufferClass probes a 4 KiB prefix, then normally closes.
		// A reader that continues must still see the next member byte.
		CHECK(first.Open(FileClass::READ));
		first.Close(); // Replace the loan discarded after native handle exposure.
		CHECK(next.Open(FileClass::READ));
		FILE *loan = static_cast<FILE *>(next.BufferedFileClass::Get_File_Handle());
		const long before = ftell(loan);
		CHECK(next.Read(bytes.data(),4096)==4096 && next.Tell()==4096);
		CHECK(ftell(loan)==before && !memcmp(bytes.data(),archive.data()+70000,4096));
		CHECK(next.Read(bytes.data(),37)==37 && next.Tell()==4133);
		CHECK(!memcmp(bytes.data(),archive.data()+74096,37));
		next.Close();
		CHECK(next.Open(FileClass::READ) && next.Read(bytes.data(),4096)==4096);
		CHECK(next.Seek(0,SEEK_SET)==0 && next.Read(bytes.data(),4096)==4096);
		CHECK(ftell(static_cast<FILE *>(next.Get_File_Handle()))==74096);
		next.Close();
		stats = Renegade_File_Factory_Get_Statistics();
		CHECK(stats.positional_reads==5 && stats.positional_bytes==49669+3*4096);
		CHECK(first.Open(FileClass::READ));
		first.Close();
		RenegadeRootedFileClass truncated(roots, "Data/M01.mix");
		truncated.Bias(131070, 20000);
		CHECK(truncated.Open(FileClass::READ) && truncated.Read(bytes.data(),4096)==3);
		CHECK(truncated.Tell()==3 && !memcmp(bytes.data(),archive.data()+131070,3));
		truncated.Close();
		CHECK(Renegade_File_Factory_Get_Statistics().positional_fallbacks==2);
		CHECK(tail.Open(FileClass::READ) && tail.Read(bytes.data(), 2)==2);
		CHECK(!memcmp(bytes.data(), archive.data()+131070, 2));
		CHECK(tail.Read(bytes.data(), 5)==1 && tail.Tell()==3);
		tail.Close();
		CHECK(first.Open(FileClass::READ) && first.Read(bytes.data(), 4)==4);
		CHECK(ftell(static_cast<FILE *>(first.Get_File_Handle()))==17);
		first.Close();
		Renegade_File_Factory_Reset_Archive_Streams(false);
	}

	// Whole WAVE members may repeat. Offset, path and current cursor all
	// matter, even when two members have the same length and header.
	{
		Renegade_File_Factory_Set_Load_Io_Mode(3);
		Renegade_File_Factory_Reset_Statistics();
		Renegade_File_Factory_Reset_Archive_Streams(true);
		int descriptors[2] = {-1, -1};
		// The immutable directory was populated before the first probe.
		auto read = [&](const char *name, int offset, int pos, int marker, unsigned hits) {
			RenegadeRootedFileClass file(roots, name);
			file.Bias(offset, length);
			CHECK(file.Open(FileClass::READ));
			// Inspect the base descriptor without requesting native access
			// through the game-facing override (which opts out of reuse).
			int &fd = descriptors[strstr(name, "b.mix") ? 1 : 0];
			const int current = fileno(static_cast<FILE *>(file.BufferedFileClass::Get_File_Handle()));
			if (fd >= 0) CHECK(current == fd);
			fd = current;
			CHECK(file.Seek(0, SEEK_END) == length && file.Seek(pos, SEEK_SET) == pos);
			std::vector<unsigned char> data(length, 0);
			CHECK(file.Read(data.data(), length) == length - pos);
			CHECK(data[12 - pos] == marker && file.Tell() == length);
			CHECK(file.Read(data.data(), length) == 0);
			CHECK(file.Seek(12, SEEK_SET) == 12 && file.Read(data.data(), 1) == 1);
			CHECK(data.front() == marker);
			const auto stats = Renegade_File_Factory_Get_Statistics();
			CHECK(stats.wave_member_hits == hits && stats.wave_member_bytes == hits * length);
			file.Close();
		};
		read("Data/a.mix", 13, 0, 12, 0);
		read("Data/a.mix", 13, 1, 12, 0);
		read("Data/a.mix", 13, 0, 12, 1);
		read("Data/b.mix", 13, 0, 56, 1);
		read("Data/b.mix", 13 + length, 0, 34, 1);
		read("Data/b.mix", 13 + length, 0, 34, 2);
		read("Data/a.mix", 13, 1, 12, 2);
		CHECK(Renegade_File_Factory_Get_Statistics().archive_stream_hits == 5);
		CHECK(descriptors[0] != descriptors[1]);
		for (int fd : descriptors) CHECK(fcntl(fd, F_GETFD) >= 0);
		Renegade_File_Factory_Set_Load_Io_Mode(0);
		for (int &fd : descriptors) {
			CHECK(fcntl(fd, F_GETFD) == -1 && errno == EBADF);
			fd = -1;
		}
		read("Data/b.mix", 13 + length, 0, 34, 2);
		Renegade_File_Factory_Set_Load_Io_Mode(initial);
		Renegade_File_Factory_Reset_Statistics();
		read("Data/b.mix", 13 + length, 0, 34, 0);
		Renegade_File_Factory_Reset_Statistics();
		// An effect and an ambient stream exactly fill the slab. Switching
		// their roles must preserve both images, even at the shared edge.
		auto whole = [&](int offset, int bytes, int marker, unsigned hits) {
			RenegadeRootedFileClass file(roots, "Data/a.mix");
			file.Bias(offset, bytes);
			CHECK(file.Open(FileClass::READ));
			std::vector<unsigned char> data(bytes);
			CHECK(file.Read(data.data(), bytes) == bytes && file.Tell() == bytes);
			CHECK(data[12] == marker && data.back() == 1);
			CHECK(memcmp(data.data(), "RIFF....WAVE", 12) == 0);
			CHECK(Renegade_File_Factory_Get_Statistics().wave_member_hits == hits);
			file.Close();
		};
		const int small = 512 * 1024 - length;
		whole(13, length, 12, 0);
		whole(13 + length, small, 34, 0);
		whole(13, length, 12, 1);
		whole(13 + length, small, 34, 2);
		whole(13, length, 12, 3);
		whole(13 + length, small + 1, 34, 3);
		whole(13, length, 12, 3);
		whole(13 + length, small + 1, 34, 3);
		Renegade_File_Factory_Reset_Statistics();
	}

	// Random write/seek/tell sequences: identical returns and bytes.
	for (unsigned seed = 1; seed <= 600U; ++seed) {
		std::vector<int> expected, actual;
		{
			BufferedFileClass reference(reference_path.c_str());
			CHECK(reference.Open(FileClass::WRITE));
			Random_Operations(reference, seed, expected);
			reference.Close();
		}
		{
			RenegadeRootedFileClass staged(roots, "staged.bin");
			CHECK(staged.Open(FileClass::WRITE));
			Random_Operations(staged, seed, actual);
			staged.Close();
		}
		if (expected != actual || Read_All(reference_path) != Read_All(user + "/staged.bin")) {
			std::fprintf(stderr, "staged write mismatch for seed %u\n", seed);
			return 1;
		}
	}

	// Original ChunkSaveClass output (header back-patching) is byte-identical.
	for (unsigned seed = 1; seed <= 40U; ++seed) {
		{
			BufferedFileClass reference(reference_path.c_str());
			CHECK(reference.Open(FileClass::WRITE));
			Write_Chunks(reference, seed);
			reference.Close();
		}
		{
			RenegadeRootedFileClass staged(roots, "save.sav");
			CHECK(staged.Open(FileClass::WRITE));
			Write_Chunks(staged, seed);
			staged.Close();
		}
		const std::string expected = Read_All(reference_path);
		CHECK(!expected.empty() && expected == Read_All(user + "/save/save.sav"));
		// Every overwrite replaces the slot and leaves no sibling behind.
		struct stat status;
		CHECK(stat((user + "/save/save.sav.pending").c_str(), &status) != 0);
		CHECK(stat((user + "/save/save.sav.previous").c_str(), &status) != 0);
	}

	// Nothing reaches the card before Close; Size and Tell use the staged view.
	{
		RenegadeRootedFileClass staged(roots, "pending.bin");
		CHECK(staged.Open(FileClass::WRITE));
		std::vector<unsigned char> big(3U * 1024U * 1024U + 17U);
		for (size_t i = 0; i < big.size(); ++i) big[i] = static_cast<unsigned char>(i * 31U);
		CHECK(staged.Write(big.data(), static_cast<int>(big.size())) == static_cast<int>(big.size()));
		CHECK(staged.Size() == static_cast<int>(big.size()));
		CHECK(Read_All(user + "/pending.bin").empty());
		CHECK(staged.Seek(10, SEEK_SET) == 10 && staged.Tell() == 10);
		// Destruction without Close still writes the file.
	}
	CHECK(Read_All(user + "/pending.bin").size() == 3U * 1024U * 1024U + 17U);

	// Reopening for writing writes out the previous staged contents first.
	{
		static int reports = 0;
		Renegade_File_Factory_Set_Atomic_Write_Report_Hook([](const char *, int bytes,
				unsigned long long elapsed, bool success, unsigned long long flush,
				unsigned long long replace, bool staged) {
			CHECK(success && staged && bytes == (reports == 0 ? 3 : 2));
			CHECK(flush <= elapsed && replace <= elapsed - flush);
			++reports;
		});
		const auto before = Renegade_File_Factory_Get_Statistics();
		RenegadeRootedFileClass staged(roots, "first.bin");
		CHECK(staged.Open(FileClass::WRITE));
		CHECK(staged.Write("abc", 3) == 3);
		CHECK(staged.Seek(0, SEEK_SET) == 0);
		CHECK(staged.Write("a", 1) == 1);
		CHECK(staged.Write("", 0) == 0);
		CHECK(staged.Open("second.bin", FileClass::WRITE));
		const auto first = Renegade_File_Factory_Get_Statistics();
		CHECK(first.write_calls - before.write_calls == 3U);
		CHECK(first.write_bytes - before.write_bytes == 4U);
		CHECK(Read_All(user + "/first.bin") == "abc");
		CHECK(staged.Write("de", 2) == 2);
		staged.Close();
		CHECK(Read_All(user + "/second.bin") == "de");
		const auto second = Renegade_File_Factory_Get_Statistics();
		CHECK(second.write_calls - first.write_calls == 1U);
		CHECK(second.write_bytes - first.write_bytes == 2U);
		CHECK(reports == 2);
		Renegade_File_Factory_Set_Atomic_Write_Report_Hook(NULL);
	}

	// A write session leaves the previous slot untouched until Close, then
	// replaces it whole, also over an existing file.
	{
		{
			RenegadeRootedFileClass first(roots, "slot.sav");
			CHECK(first.Open(FileClass::WRITE));
			CHECK(first.Write("old-save", 8) == 8);
			first.Close();
		}
		CHECK(Read_All(user + "/save/slot.sav") == "old-save");
		RenegadeRootedFileClass second(roots, "slot.sav");
		CHECK(second.Open(FileClass::WRITE));
		CHECK(second.Write("new", 3) == 3);
		CHECK(Read_All(user + "/save/slot.sav") == "old-save");
		second.Close();
		CHECK(Read_All(user + "/save/slot.sav") == "new");
		struct stat status;
		CHECK(stat((user + "/save/slot.sav.pending").c_str(), &status) != 0);
		CHECK(stat((user + "/save/slot.sav.previous").c_str(), &status) != 0);
	}

	// An interruption between the two renames leaves only "<slot>.previous";
	// the next access to the slot restores it. A menu probe of an occupied
	// slot cannot discard an unverified copy.
	{
		CHECK(rename((user + "/save/slot.sav").c_str(),
			(user + "/save/slot.sav.previous").c_str()) == 0);
		// A second failed install must not unlink the only good copy.
		CHECK(!Renegade_Replace_File((user + "/save/absent.pending").c_str(),
			(user + "/save/slot.sav").c_str()));
		CHECK(Read_All(user + "/save/slot.sav.previous") == "new");
		RenegadeRootedFileClass reader(roots, "slot.sav");
		CHECK(reader.Is_Available());
		CHECK(Read_All(user + "/save/slot.sav") == "new");
		struct stat status;
		CHECK(stat((user + "/save/slot.sav.previous").c_str(), &status) != 0);
		// With an occupied destination the refusing-rename path moves it
		// aside first, then rolls it back when the source is unavailable.
		CHECK(!Renegade_Replace_File((user + "/save/absent.pending").c_str(),
			(user + "/save/slot.sav").c_str()));
		CHECK(Read_All(user + "/save/slot.sav") == "new");
		CHECK(stat((user + "/save/slot.sav.previous").c_str(), &status) != 0);
		FILE *stale = std::fopen((user + "/save/slot.sav.previous").c_str(), "wb");
		CHECK(stale != NULL && std::fputs("stale", stale) >= 0 && std::fclose(stale) == 0);
		RenegadeRootedFileClass second_reader(roots, "slot.sav");
		CHECK(second_reader.Is_Available());
		CHECK(Read_All(user + "/save/slot.sav") == "new");
		CHECK(Read_All(user + "/save/slot.sav.previous") == "stale");
		CHECK(!Renegade_Replace_File((user + "/save/absent.pending").c_str(),
			(user + "/save/slot.sav").c_str()));
		CHECK(Read_All(user + "/save/slot.sav.previous") == "stale");
		CHECK(remove((user + "/save/slot.sav.previous").c_str()) == 0);

		// Neither a directory nor a dangling link is a committed replacement.
		const std::string blocked = user + "/save/blocked.sav";
		const std::string aside = blocked + ".previous";
		FILE *backup = std::fopen(aside.c_str(), "wb");
		CHECK(backup && std::fputs("keep", backup) >= 0 && std::fclose(backup) == 0);
		CHECK(mkdir(blocked.c_str(), 0700) == 0);
		CHECK(!Renegade_Recover_Interrupted_Replace(blocked.c_str()));
		CHECK(Read_All(aside) == "keep" && rmdir(blocked.c_str()) == 0);
		CHECK(symlink("unavailable", blocked.c_str()) == 0);
		CHECK(!Renegade_Recover_Interrupted_Replace(blocked.c_str()));
		CHECK(lstat(blocked.c_str(), &status) == 0 && S_ISLNK(status.st_mode));
		CHECK(Read_All(aside) == "keep");
		CHECK(unlink(blocked.c_str()) == 0 && unlink(aside.c_str()) == 0);
	}

	// A crash mid-write leaves a stale, longer "<slot>.pending"; the next
	// write-only session truncates and overwrites it, then replaces the slot.
	{
		FILE *stale = std::fopen((user + "/save/slot.sav.pending").c_str(), "wb");
		CHECK(stale != NULL && std::fputs("stale-partial-save", stale) >= 0 && std::fclose(stale) == 0);
		RenegadeRootedFileClass writer(roots, "slot.sav");
		CHECK(writer.Open(FileClass::WRITE));
		CHECK(writer.Write("ok", 2) == 2);
		writer.Close();
		CHECK(Read_All(user + "/save/slot.sav") == "ok");
		struct stat status;
		CHECK(stat((user + "/save/slot.sav.pending").c_str(), &status) != 0);
	}

	const RenegadeFileFactoryStatistics statistics = Renegade_File_Factory_Get_Statistics();
	CHECK(statistics.staged_write_files == 600U + 40U + 3U + 3U);
	CHECK(statistics.staged_write_fallbacks == 0U && statistics.staged_write_bytes != 0U);
	std::printf("rooted file factory write staging PASS files=%u bytes=%u\n",
		statistics.staged_write_files, statistics.staged_write_bytes);
	return 0;
}

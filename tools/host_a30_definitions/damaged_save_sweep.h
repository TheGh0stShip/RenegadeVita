#pragma once

// Loads one save many times, each time with other damage. The level is loaded
// once; where the saved state begins, the process forks for every case. The
// child goes on with the damaged bytes through the ordinary load, a few frames
// and the ordinary clearing of the level, and reports how it ended.
//
// A31_HOST_DAMAGED_SAVE=SECONDS[,SEED[,CASE[,FRAMES]]]
// CASE (-1: all) repeats one case alone, FRAMES of 16 ms are played after loading.
//
// The cases: every kind of record in the file (its own and its parent's number)
// once, with a changed text end, sign, first byte, length and number; then
// single random bits until the time is over. A negative SEED: random bits only.
// SEED 0: the pointers for which the loader knows the class. At every place that
// asks for one, the first, the middle and the last pointer lead to an object of
// another class, and then nowhere.
// A31_HOST_DAMAGED_RECORDS=NUMBER[.VALUE][,...] tests only the damages of these records.

#include <algorithm>
#include <csignal>
#include <map>
#include <pthread.h>
#include <random>
#include <set>
#include <string>
#include <sys/mman.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
#include <vector>
#include "ffactory.h"
#include "ramfile.h"
#include "saveload.h"
#include "savegame.h"

extern "C" int __real_pthread_create(pthread_t *, const pthread_attr_t *, void *(*)(void *), void *);
extern "C" void __sanitizer_symbolize_pc(void *, const char *, char *, size_t) __attribute__((weak));

class DamagedSaveSweep : public FileFactoryClass
{
	enum { BYTE = 0, OTHER_OBJECT, NOWHERE };
	struct Case { unsigned at; unsigned char flip; const char *kind; int pointer = BYTE; std::string record = ""; };
	struct Number { unsigned number, factory; };
	struct Requests { unsigned count; void *place[1U << 20]; };	// of the undamaged load
	static constexpr unsigned LEVEL_DATA = 1011991649U;
	static constexpr unsigned OBJECT_NUMBER = 0x00100100U;

	class SaveFile : public RAMFileClass
	{
	public:
		explicit SaveFile(DamagedSaveSweep &sweep) :
			RAMFileClass(&sweep.Bytes[0], static_cast<int>(sweep.Bytes.size())), Sweep(sweep) {}
		int Read(void *buffer, int size)
		{
			// The map name is looked up in the same file before the level is loaded.
			if (!Sweep.Forked && Tell() == static_cast<int>(Sweep.Data) &&
				!stricmp(SaveGameManager::Get_Current_Game_Filename(), Sweep.Name.c_str())) Sweep.Run();
			return RAMFileClass::Read(buffer, size);
		}
	private:
		DamagedSaveSweep &Sweep;
	};

public:
	// Reads the save through the ordinary files and takes their place.
	bool Begin(const char *name)
	{
		const char *option = getenv("A31_HOST_DAMAGED_SAVE");
		if (!option || Active) return false;
		int seed = 1;
		if (sscanf(option, "%d,%d,%d,%u", &Seconds, &seed, &Only, &Frames) < 1) return false;
		Random.seed(static_cast<unsigned>(seed));
		Seed = static_cast<unsigned>(seed);
		Files = _TheFileFactory;
		Name = name;
		FileClass *file = Files->Get_File(name);
		if (file && file->Open(FileClass::READ)) {
			Bytes.resize(static_cast<size_t>(file->Size()));
			if (file->Read(&Bytes[0], static_cast<int>(Bytes.size())) != static_cast<int>(Bytes.size())) Bytes.clear();
			file->Close();
		}
		if (file) Files->Return_File(file);
		Collect(0, static_cast<unsigned>(Bytes.size()), "");
		Records = getenv("A31_HOST_DAMAGED_RECORDS");
		if (Records) {
			const std::string wanted = std::string(",") + Records + ",";
			Cases.erase(std::remove_if(Cases.begin(), Cases.end(), [&wanted](const Case &item) {
				return wanted.find("," + item.record.substr(item.record.rfind('/') + 1U) + ",") == std::string::npos; }), Cases.end());
		} else if (seed <= 0) Cases.clear();
		std::shuffle(Cases.begin(), Cases.end(), Random);
		Cases.insert(Cases.begin(), Case{0U, 0U, "undamaged"});
		Active = Data != 0U;
		if (Active) _TheFileFactory = this;
		return Active;
	}
	unsigned Frames_To_Play(unsigned otherwise) const { return Forked ? Frames + 1U : otherwise; }
	bool Is_Case() const { return Forked; }
	bool Seen_Enough(unsigned frames) const { return Forked && frames >= Frames; }
	// Every pointer with a known class passes here while it is loaded.
	void Pointer_Asked(void **pointer, bool (*test)(unsigned), void *place)
	{
		if (!Forked || *pointer == NULL) return;
		const unsigned index = Asked++;
		if (Current.pointer == BYTE) {
			if (Seen && index < sizeof(Seen->place) / sizeof(Seen->place[0])) Seen->place[Seen->count = index] = place;
			return;
		}
		if (index != Current.at) return;
		uintptr_t number = 0x7ffffff3U;
		for (unsigned tries = 0U; Current.pointer == OTHER_OBJECT && tries < 1000U; ++tries) {
			const Number &other = Numbers[Random() % Numbers.size()];
			if (test(other.factory)) continue;
			number = other.number;
			break;
		}
		*pointer = reinterpret_cast<void *>(number);
	}
	// The console loads on its main thread. A forked process has no other.
	bool Take_Inline_Start() { const bool take = Active && !Started; Started = Started || take; return take; }

	void Finish()
	{
		if (!Forked) return;
		fflush(stdout);
		_exit(SaveLoadSystemClass::Has_Reported_Load_Failure() ? 11 : 10);
	}

	FileClass *Get_File(char const *name)
	{
		if (Active && !stricmp(name, Name.c_str())) {
			Own.push_back(new SaveFile(*this));
			return Own.back();
		}
		return Files->Get_File(name);
	}
	void Return_File(FileClass *file)
	{
		const auto own = std::find(Own.begin(), Own.end(), file);
		if (own == Own.end()) { Files->Return_File(file); return; }
		Own.erase(own);
		delete file;
	}

private:
	unsigned Word(unsigned at) const { unsigned value; memcpy(&value, &Bytes[at], 4); return value; }
	static double Now() { timespec now; clock_gettime(CLOCK_MONOTONIC, &now); return now.tv_sec + now.tv_nsec * 1e-9; }

	void Collect(unsigned at, unsigned end, const std::string &path)
	{
		while (at + 8U <= end) {
			const unsigned id = Word(at), size = Word(at + 4U) & 0x7fffffffU;
			if (size > end - at - 8U) return;
			if (path.empty() && id == LEVEL_DATA) Data = at;
			const std::string here = path.substr(path.rfind('/') + 1U) + "/" + std::to_string(id);
			if (Data != 0U) {
				if (id == OBJECT_NUMBER && size == 4U)
					Numbers.push_back({Word(at + 8U), static_cast<unsigned>(strtoul(path.c_str() + path.rfind('/') + 1U, NULL, 10))});
				if (++Kinds[here] == 1U) {
					Cases.push_back({at, 0x10, "record number", BYTE, here});
					Cases.push_back({at + 4U, 0x04, "record length", BYTE, here});
				}
				if (Word(at + 4U) & 0x80000000U) Collect(at + 8U, at + 8U + size, here);
				else if (size) Values(at + 8U, at + 8U + size, here);
			}
			at += 8U + size;
		}
	}
	void Values(unsigned at, unsigned end, const std::string &path)
	{
		unsigned next = at;
		while (next + 2U <= end && Bytes[next + 1U] <= end - next - 2U) next += 2U + Bytes[next + 1U];
		if (next != end) {
			if (++Kinds[path + "="] == 1U) {
				Cases.push_back({at, 0xff, "first byte", BYTE, path});
				Cases.push_back({end - 1U, 0x81, "last byte", BYTE, path});
			}
			return;
		}
		for (; at < end; at += 2U + Bytes[at + 1U]) {
			const unsigned size = Bytes[at + 1U];
			const std::string value = path + "." + std::to_string(Bytes[at]);
			if (++Kinds[value] != 1U) continue;
			Cases.push_back({at, 0x10, "value number", BYTE, value});
			Cases.push_back({at + 1U, 0x04, "value length", BYTE, value});
			if (size) {
				Cases.push_back({at + 2U, 0xff, "first byte", BYTE, value});
				Cases.push_back({at + 1U + size, 0x01, "text end", BYTE, value});
				Cases.push_back({at + 1U + size, 0x80, "sign", BYTE, value});
			}
		}
	}

	// The undamaged load told which places ask for a pointer, and in which order.
	void Collect_Pointers()
	{
		std::map<void *, std::vector<unsigned>> places;
		for (unsigned index = 0U; Seen->place[0] && index <= Seen->count; ++index) places[Seen->place[index]].push_back(index);
		for (const auto &place : places) {
			char name[256] = "";
			if (__sanitizer_symbolize_pc) __sanitizer_symbolize_pc(place.first, "%f %s:%l", name, sizeof(name));
			const std::vector<unsigned> &all = place.second;
			const std::set<unsigned> some = {all.front(), all[all.size() / 2U], all.back()};
			printf("damaged save pointers: %zu from case %zu %s\n", all.size(), Cases.size(), name);
			for (int pointer : {OTHER_OBJECT, NOWHERE}) for (unsigned at : some)
				Cases.push_back({at, 0U, pointer == OTHER_OBJECT ? "other object" : "nowhere", pointer});
		}
	}

	void Run()
	{
		const double started = Now();
		Seen = static_cast<Requests *>(mmap(NULL, sizeof(Requests), PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0));
		if (Seen == MAP_FAILED) Seen = NULL;
		unsigned tested = 0U, loaded = 0U, refused = 0U, failed = 0U;
		printf("damaged save: bytes=%zu kinds=%zu cases=%zu\n", Bytes.size(), Kinds.size(), Cases.size());
		for (unsigned index = Only >= 0 && Seed ? Only : 0U; Now() - started < Seconds; ++index) {
			if ((Seed == 0U || Records) && index >= Cases.size()) break;
			Random.seed(Seed * 1000003U + index);	// so that CASE repeats it
			Case item;
			if (index < Cases.size()) item = Cases[index];
			else {
				item.at = Data + Random() % (Bytes.size() - Data);
				item.flip = static_cast<unsigned char>(1U << (Random() % 8U));
				item.kind = "random bit";
			}
			fflush(stdout); fflush(stderr);
			const pid_t child = fork();
			if (child == 0) {
				alarm(60U + Frames);
				Forked = true;
				Current = item;
				if (Seed == 0U && index == 0U && Only > 0) Frames = 15U;	// it only counts the pointers
				if (item.pointer == BYTE) Bytes[item.at] ^= item.flip;
				return;
			}
			int status = 0;
			if (child < 0 || waitpid(child, &status, 0) != child) { ++failed; break; }
			const int code = WIFEXITED(status) ? WEXITSTATUS(status) : -WTERMSIG(status);
			++tested;
			if (code == 10) ++loaded; else if (code == 11) ++refused; else ++failed;
			printf("damaged save case=%u at=%u flip=%02x %s%s%s: %s %d\n", index, item.at, item.flip, item.kind,
				Records ? " " : "", Records ? item.record.c_str() : "",
				code == 10 ? "loaded" : code == 11 ? "refused" : "ENDED THE PROGRAM", code);
			if (Seed == 0U && index == 0U) {
				if (Seen && Numbers.size()) Collect_Pointers();
				if (Only > 0) index = Only - 1U;
			} else if (Only >= 0) break;
			if (Only == 0) break;
		}
		printf("damaged save: tested=%u of=%zu loaded=%u refused=%u ended_the_program=%u seconds=%.0f\n",
			tested, Cases.size(), loaded, refused, failed, Now() - started);
		fflush(stdout);
		_exit(failed ? 1 : 0);
	}

	bool Active = false, Started = false, Forked = false;
	int Seconds = 0, Only = -1;
	unsigned Data = 0U, Seed = 0U, Frames = 15U, Asked = 0U;
	Requests *Seen = nullptr;
	Case Current = {};
	std::vector<Number> Numbers;
	const char *Records = nullptr;
	std::string Name;
	std::vector<unsigned char> Bytes;
	std::vector<FileClass *> Own;
	std::vector<Case> Cases;
	std::map<std::string, unsigned> Kinds;
	std::mt19937 Random;
	FileFactoryClass *Files = nullptr;
};

static DamagedSaveSweep g_damaged_save;

// SaveLoadSystemClass::Expect_Pointer, through the linker's --wrap.
extern "C" void __real__ZN19SaveLoadSystemClass14Expect_PointerEPPvPFbjEb(void **, bool (*)(unsigned), bool);
extern "C" void __wrap__ZN19SaveLoadSystemClass14Expect_PointerEPPvPFbjEb(void **pointer, bool (*test)(unsigned), bool needed)
{
	g_damaged_save.Pointer_Asked(pointer, test, static_cast<char *>(__builtin_return_address(0)) - 1);
	__real__ZN19SaveLoadSystemClass14Expect_PointerEPPvPFbjEb(pointer, test, needed);
}

extern "C" int __wrap_pthread_create(pthread_t *thread, const pthread_attr_t *attributes,
	void *(*start)(void *), void *parameter)
{
	if (!g_damaged_save.Take_Inline_Start())
		return __real_pthread_create(thread, attributes, start, parameter);
	start(parameter);
	return __real_pthread_create(thread, attributes, [](void *) -> void * { return nullptr; }, nullptr);
}

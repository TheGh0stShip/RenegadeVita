// Reads sounds ahead through the original file classes and checks what the
// engine receives, which thread touches what, and every way a read can end.
#include <atomic>
#include <fcntl.h>
#include <pthread.h>
#include <sched.h>
#include <sys/types.h>
#include <unistd.h>
// The readers of archive members use pread, and only that.
static ssize_t Watched_Pread(int fd, void *to, size_t bytes, off_t at);
#define pread Watched_Pread
#include "../port/platform/a35_sound_readahead.h"
#undef pread
#include "../port/platform/a35_remark_index.h"
#include <chrono>
#include <cstdio>
#include <memory>
#include <thread>

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "line %d: %s\n", __LINE__, #x); std::exit(1); } } while (0)

static const pthread_t game_thread = pthread_self();
static std::atomic<bool> hold{false};
static std::atomic<int> reads{0};
// Only the file of a reader that was given up is closed by the reader.
static std::atomic<bool> reader_closes{false};
static std::atomic<int> closed_by_reader{0};

static std::atomic<int> archive_reads{0}, archive_begun{0};
static std::atomic<bool> refuse{false};
// Freeze one specific worker read after a valid prefix has been published.
static std::atomic<int> pcm_pause_at{-1};
static std::atomic<bool> pcm_paused{false}, pcm_exited{false};
static ssize_t Watched_Pread(int fd, void *to, size_t bytes, off_t at)
{
	CHECK(!pthread_equal(pthread_self(), game_thread));
	++archive_begun;
	if (at == pcm_pause_at) {
		struct Done { ~Done() { pcm_exited = true; } };
		static thread_local Done done;
		(void)done;
		pcm_paused = true;
		while (pcm_pause_at >= 0) sched_yield();
	}
	while (hold) sched_yield();
	++archive_reads;
	return refuse ? -1 : pread(fd, to, bytes, at);
}

static std::vector<unsigned char> Wave(const char *name, int size)
{
	std::vector<unsigned char> data(size);
	for (int i = 0; i < size; ++i) data[i] = static_cast<unsigned char>(i * 31 + name[0] + size);
	std::memcpy(data.data(), "RIFF", 4);
	std::memcpy(data.data() + 8, "WAVE", 4);
	return data;
}

// An archive member. Everything but Read must stay on the game thread.
class Member final : public RAMFileClass {
	std::vector<unsigned char> data;
	bool fail;
public:
	const char *archive = nullptr; // set if another thread can read it there
	int start = 0;
	bool Get_Place(char const **path, int *at, int *size) const override
	{
		if (archive == nullptr) return false;
		*path = archive;
		*at = start;
		*size = static_cast<int>(data.size());
		return true;
	}
	Member(std::vector<unsigned char> bytes, bool fails)
		: RAMFileClass(bytes.data(), static_cast<int>(bytes.size())), data(std::move(bytes)), fail(fails) {}
	int Open(int access = READ) override
	{
		CHECK(pthread_equal(pthread_self(), game_thread) && archive == nullptr);
		return RAMFileClass::Open(access);
	}
	void Close() override
	{
		CHECK(pthread_equal(pthread_self(), game_thread) || reader_closes);
		if (reader_closes) ++closed_by_reader;
		RAMFileClass::Close();
	}
	int Read(void *buffer, int size) override
	{
		while (hold) sched_yield();
		++reads;
		return fail ? 0 : RAMFileClass::Read(buffer, size);
	}
};

class Archive final : public FileFactoryClass {
public:
	std::unordered_map<std::string, std::vector<unsigned char>> members;
	std::string broken;
	std::string path; // of a real file with the members, if there is one
	std::unordered_map<std::string, int> places;
	int lent = 0, most_lent = 0, requests = 0;
	std::vector<FileClass *> all;
	FileClass *Get_File(char const *name) override
	{
		CHECK(pthread_equal(pthread_self(), game_thread));
		++requests;
		const auto found = members.find(name);
		if (found == members.end()) return nullptr;
		if (++lent > most_lent) most_lent = lent;
		Member *file = new Member(found->second, broken == name);
		const auto place = places.find(name);
		if (place != places.end()) {
			file->archive = path.c_str();
			file->start = place->second;
		}
		all.push_back(file);
		return file;
	}
	void Return_File(FileClass *file) override
	{
		CHECK(pthread_equal(pthread_self(), game_thread));
		--lent;
		for (FileClass *&known : all) if (known == file) known = nullptr;
		delete file;
	}
};

static void Drain(A35SoundReadahead &ahead, FileFactoryClass &archive, unsigned steps = 100000)
{
	while (steps-- > 0U && ahead.Pump(archive)) usleep(20);
}

static bool Matches(FileClass *file, const char *name, const std::vector<unsigned char> &expected)
{
	std::unique_ptr<FileClass> owned(file);
	if (!file || strcasecmp(file->File_Name(), name) || !file->Is_Available() || !file->Open() ||
		file->Size() != static_cast<int>(expected.size())) return false;
	std::vector<unsigned char> got(expected.size());
	const bool ok = file->Read(got.data(), static_cast<int>(got.size())) == static_cast<int>(got.size()) && got == expected;
	file->Close();
	return ok;
}

static void Check_Remark_Index()
{
	A35RemarkIndex index;
	std::vector<int> seen;
	auto visit = [&](int text) { seen.push_back(text); };
	CHECK(!index.Replay(7, visit));
	index.Collect(7, [](auto emit) { emit(13); emit(17); emit(13); }, visit);
	CHECK((seen == std::vector<int>{13, 17, 13}));
	seen.clear();
	CHECK(index.Replay(7, visit));
	CHECK((seen == std::vector<int>{13, 17, 13}));
	index.Collect(8, [](auto) {}, visit);
	seen.clear();
	CHECK(index.Replay(8, visit) && seen.empty());

	// One entry past capacity must keep planning, leave no saved prefix,
	// and give the next definition back the entire unused tail.
	const unsigned remaining = A35RemarkIndex::kMaxTexts - 3U;
	auto count = [](unsigned n) {
		return [n](auto emit) { for (unsigned i = 0; i < n; ++i) emit(int(i + 1)); };
	};
	index.Collect(9, count(remaining + 1U), visit);
	CHECK(seen.size() == remaining + 1U);
	seen.clear();
	CHECK(!index.Replay(9, visit) && seen.empty());
	index.Collect(10, count(remaining), visit);
	seen.clear();
	CHECK(index.Replay(10, visit) && seen.size() == remaining);
	CHECK(seen.front() == 1 && seen.back() == int(remaining));
	index.Collect(11, count(1), visit);
	CHECK(!index.Replay(11, visit));

	index = A35RemarkIndex();
	CHECK(!index.Replay(7, visit));
	for (unsigned i = 0; i <= A35RemarkIndex::kMaxDefinitions; ++i)
		index.Collect(int(i), count(1), visit);
	seen.clear();
	CHECK(index.Replay(7, visit) && seen.size() == 1 && seen.front() == 1);
	CHECK(!index.Replay(A35RemarkIndex::kMaxDefinitions, visit));
}

// No I/O is needed to observe priority order. An unavailable member fails
// once and consumes exactly one request, leaving every other entry queued.
static void Check_Dialogue_Queue()
{
	using Reader = A35SoundReadahead;
	struct Names final : FileFactoryClass {
		std::vector<std::string> requested;
		FileClass *Get_File(const char *name) override { requested.emplace_back(name); return nullptr; }
		void Return_File(FileClass *) override { CHECK(false); }
	} files;
	const auto name = [](int i) { return "LongConversationMember" + std::to_string(i) + ".WAV"; };
	Reader ahead(1U << 20);
	std::string scratch;
	const auto schedule = [&](int i, Reader::Rank rank) {
		std::string leaf = name(i);
		ahead.Plan_With_Key(leaf.c_str(), true, rank, false, scratch);
		// Both buffers can be reused immediately. Variants retain the
		// first spelling and cannot duplicate or demote the entry.
		leaf[0] = 'l';
		ahead.Plan_With_Key(leaf.c_str(), false, rank, true, scratch);
		scratch.assign(300, 'x');
	};
	for (auto bad : {"", "a/b", "a:b", "a\\b", "voice.Mp3"})
		ahead.Plan_With_Key(bad, false, Reader::Line, false, scratch);
	CHECK(ahead.Stats().planned == 0U);
	for (int i = 0; i < 512; ++i) schedule(i, Reader::Remark);
	for (int i = 0; i < 512; i += 4) schedule(i, Reader::Line);
	std::vector<std::string> expected;
	for (int i = 0; i < 512; i += 4) expected.push_back(name(i));
	for (int i = 0; i < 400; ++i) if (i % 4) expected.push_back(name(i));
	for (size_t i = 0; i < expected.size(); ++i) CHECK(ahead.Pump(files));
	CHECK(files.requested == expected);
	// Append while a long consumed prefix and stale promotions remain.
	for (int i = 512; i < 768; ++i) schedule(i, Reader::Remark);
	schedule(401, Reader::Line);
	schedule(101, Reader::Line); // already failed
	expected.push_back(name(401));
	for (int i = 402; i < 768; ++i) if (i >= 512 || i % 4) expected.push_back(name(i));
	Drain(ahead, files);
	CHECK(files.requested == expected && !ahead.Urgent());
	CHECK(ahead.Stats().planned == 768U && ahead.Stats().failed == 768U);
	for (int i = 800; i < 805; ++i) schedule(i, Reader::Line);
	CHECK(ahead.Pump(files) && ahead.Pump(files));
	ahead.Clear();
	CHECK(!ahead.Urgent());
	schedule(900, Reader::Planned);
	schedule(901, Reader::Line);
	Drain(ahead, files);
	CHECK(files.requested[files.requested.size() - 2U] == name(901));
	CHECK(files.requested.back() == name(900) && ahead.Stats().failed == 2U);
}

int main(int argc, char **argv)
{
	Check_Remark_Index();
	Check_Dialogue_Queue();
	Archive archive;
	const auto add = [&](const char *name, int size) { archive.members[name] = Wave(name, size); };
	add("shot.wav", 30000); add("taunt.wav", 6000); add("flat.wav", 30000);
	add("small.wav", 5000); add("broken.wav", 4000); add("huge.wav", 600000);
	archive.members["text.wav"] = std::vector<unsigned char>(4000, 'x');
	archive.broken = "broken.wav";
	// Match the length of the M08 plan. Once the next read is waiting for
	// space, pumping the same request must not open another file or evict
	// the first stream until it has been opened twice.
	{
		A35SoundReadahead ahead(30000U);
		ahead.Plan("flat.wav", false);
		ahead.Plan("shot.wav", true);
		for (int n = 2; n < 1128; ++n) ahead.Plan((std::to_string(n) + ".wav").c_str(), true);
		CHECK(ahead.Pump(archive) && ahead.Wait() && ahead.Pump(archive));
		CHECK(ahead.Stats().read == 1U && ahead.Stats().planned == 1128U);
		const int requests = archive.requests;
		const bool benchmark = std::getenv("RENEGADE_READAHEAD_BENCHMARK") != nullptr;
		for (int run = 0; run < (benchmark ? 101 : 1); ++run) {
			const auto begin = std::chrono::steady_clock::now();
			for (unsigned frame = 0; frame < 120U; ++frame) CHECK(ahead.Pump(archive));
			const auto elapsed = std::chrono::steady_clock::now() - begin;
			if (benchmark) std::printf("blocked_ns=%lld\n", static_cast<long long>(
				std::chrono::duration_cast<std::chrono::nanoseconds>(elapsed).count()));
		}
		CHECK(archive.requests == requests && !ahead.Stats().evicted);
		CHECK(Matches(ahead.Get("flat.wav"), "flat.wav", archive.members["flat.wav"]));
		CHECK(ahead.Pump(archive) && !ahead.Stats().evicted);
		CHECK(Matches(ahead.Get("flat.wav"), "flat.wav", archive.members["flat.wav"]));
		CHECK(ahead.Pump(archive) && ahead.Stats().evicted == 1U);
		ahead.Clear();
		archive.requests = 0;
		reads = 0;
	}
	{
		// PCM warming can supply an image before the level plan identifies
		// the effect as shared. A later ordinary request must not unmark it.
		A35SoundReadahead ahead(1U << 20);
		const auto &bytes = archive.members["shot.wav"];
		auto *data = static_cast<unsigned char *>(std::malloc(bytes.size()));
		CHECK(data);
		std::memcpy(data, bytes.data(), bytes.size());
		CHECK(ahead.Remember("shot.wav", true, data, static_cast<int>(bytes.size())) && !data);
		ahead.Plan("SHOT.wav", true, A35SoundReadahead::Planned, true);
		ahead.Plan("shot.wav", true);
		ahead.Set_Heap_Deficit(1U << 20);
		ahead.Trim_Planned();
		CHECK(!ahead.Stats().evicted && Matches(ahead.Get("shot.wav"), "shot.wav", bytes));
	}
	{
		// The pressure check should drop unrequested images last-in first-out,
		// one per frame. Opening, elevating or sharing an image protects it.
		constexpr size_t mib = 1U << 20;
		constexpr int size = A35SoundReadahead::kMaximumMember;
		A35SoundReadahead ahead(24U * mib);
		for (int i = 0; i < 48; ++i) {
			const std::string name = "member" + std::to_string(i) + ".wav";
			ahead.Plan(name.c_str(), false, A35SoundReadahead::Planned, i == 47);
			auto *data = static_cast<unsigned char *>(std::malloc(size));
			CHECK(data);
			const auto bytes = Wave(name.c_str(), size);
			std::memcpy(data, bytes.data(), size);
			CHECK(ahead.Remember(name.c_str(), false, data, size) && !data);
		}
		CHECK(ahead.Stats().bytes == 24U * mib);
		FileClass *live = ahead.Get("member46.wav");
		ahead.Plan("member45.wav", false, A35SoundReadahead::Line);
		ahead.Plan("member44.wav", false, A35SoundReadahead::Remark);
		ahead.Set_Heap_Deficit(12U * mib);
		for (unsigned frame = 1; frame <= 24; ++frame) {
			ahead.Trim_Planned();
			CHECK(ahead.Stats().evicted == frame && ahead.Stats().reclaimed_bytes == frame * size);
		}
		ahead.Trim_Planned();
		CHECK(ahead.Stats().bytes == 12U * mib && ahead.Stats().peak_bytes == 24U * mib);
		CHECK(Matches(live, "member46.wav", Wave("member46.wav", size)));
		for (const char *name : {"member47.wav", "member46.wav", "member45.wav", "member44.wav", "member19.wav"})
			CHECK(Matches(ahead.Get(name), name, Wave(name, size)));
		CHECK(!ahead.Get("member20.wav") && !ahead.Get("member43.wav"));
		ahead.Plan("small.wav", true);
		const int before = archive.requests;
		CHECK(!ahead.Pump(archive) && archive.requests == before);
		ahead.Plan("taunt.wav", true, A35SoundReadahead::Line);
		Drain(ahead, archive);
		CHECK(Matches(ahead.Get("taunt.wav"), "taunt.wav", archive.members["taunt.wav"]));
		ahead.Set_Heap_Deficit(0U);
		Drain(ahead, archive);
		CHECK(Matches(ahead.Get("small.wav"), "small.wav", archive.members["small.wav"]));
	}
	{
		A35SoundReadahead ahead(1U << 20);
		ahead.Plan("flat.wav", false);
		Drain(ahead, archive);
		for (int i = 0; i < 64; ++i) ahead.Plan(("later" + std::to_string(i)).c_str(), true);
		ahead.Set_Heap_Deficit(1);
		ahead.Trim_Planned();
		CHECK(ahead.Stats().bytes == 30000U);
		ahead.Trim_Planned();
		CHECK(!ahead.Stats().bytes && ahead.Stats().evicted == 1U);
		ahead.Plan("flat.wav", false, A35SoundReadahead::Line);
		Drain(ahead, archive);
		CHECK(Matches(ahead.Get("flat.wav"), "flat.wav", archive.members["flat.wav"]));
		ahead.Clear();
		ahead.Plan("small.wav", true);
		Drain(ahead, archive);
		CHECK(ahead.Stats().bytes == 5000U && !ahead.Stats().reclaimed_bytes);
	}
	{
		A35SoundReadahead ahead(1U << 20);
		CHECK(!ahead.Pump(archive) && !ahead.Get("shot.wav"));
		for (const char *name : { "shot.wav", "taunt.wav", "missing.wav", "broken.wav", "text.wav", "huge.wav" })
			ahead.Plan(name, true);
		ahead.Plan("flat.wav", false);
		ahead.Plan("small.wav", false);
		ahead.Plan("SHOT.WAV", true);   // the same archive member
		ahead.Plan("a\\b.wav", true);   // not a member name
		CHECK(ahead.Stats().planned == 8U);
		Drain(ahead, archive);
		CHECK(archive.lent == 0 && archive.most_lent == 1 && ahead.Stats().read == 4U && ahead.Stats().failed == 4U);
		CHECK(ahead.Stats().unavailable == 1U && !ahead.Get("missing.wav"));

		// Resident sounds are handed over once; WWAudio caches them itself.
		const size_t before = ahead.Stats().bytes;
		CHECK(Matches(ahead.Get("Shot.wav"), "shot.wav", archive.members["shot.wav"]));
		CHECK(ahead.Stats().bytes == before - 30000U && !ahead.Get("shot.wav"));
		CHECK(Matches(ahead.Get("small.wav"), "small.wav", archive.members["small.wav"]) && !ahead.Get("small.wav"));
		// A flat sound of that size streams: header, stream, replay.
		for (int i = 0; i < 3; ++i)
			CHECK(Matches(ahead.Get("flat.wav"), "flat.wav", archive.members["flat.wav"]));
		// These keep the original path.
		for (const char *name : { "missing.wav", "broken.wav", "text.wav", "huge.wav", "other.wav" })
			CHECK(!ahead.Get(name));

		// An image outlives the level that produced it.
		FileClass *kept = ahead.Get("taunt.wav");
		ahead.Clear();
		CHECK(ahead.Stats().bytes == 0U && !ahead.Get("flat.wav"));
		CHECK(Matches(kept, "taunt.wav", archive.members["taunt.wav"]));

		// Asked for while its read is running: the original path at once, and
		// nothing is kept that nobody will ask for again. Asked for before its
		// read starts: the original path, and no read.
		reads = 0;
		hold = true;
		ahead.Plan("shot.wav", true);
		ahead.Plan("taunt.wav", true);
		CHECK(ahead.Pump(archive) && ahead.Pump(archive) && archive.lent == 1);
		CHECK(!ahead.Get("taunt.wav") && ahead.Stats().late == 1U);
		CHECK(!ahead.Get("shot.wav") && archive.lent == 1 && ahead.Stats().overtaken == 1U);
		hold = false;
		Drain(ahead, archive);
		CHECK(reads == 1 && archive.lent == 0 && ahead.Stats().bytes == 0U && !ahead.Get("shot.wav"));
		// A streamed one is asked for again, so its image stays.
		ahead.Plan("flat.wav", false);
		hold = true;
		CHECK(ahead.Pump(archive) && !ahead.Get("flat.wav"));
		hold = false;
		Drain(ahead, archive);
		CHECK(Matches(ahead.Get("flat.wav"), "flat.wav", archive.members["flat.wav"]));
		pthread_t release;

		// An urgent name goes first even when it was already planned.
		ahead.Clear();
		for (const char *name : { "shot.wav", "flat.wav", "taunt.wav" }) ahead.Plan(name, true);
		ahead.Plan("taunt.wav", true, A35SoundReadahead::Line);
		ahead.Pump(archive);
		while (ahead.Stats().read == 0U) ahead.Pump(archive);
		CHECK(Matches(ahead.Get("taunt.wav"), "taunt.wav", archive.members["taunt.wav"]) && ahead.Stats().overtaken == 0U);

		// An image the loader has read anyway.
		ahead.Clear();
		const auto &shot = archive.members["shot.wav"];
		auto *data = static_cast<unsigned char *>(std::malloc(shot.size()));
		std::memcpy(data, shot.data(), shot.size());
		CHECK(ahead.Remember("shot.wav", true, data, static_cast<int>(shot.size())) && !data);
		reads = 0;
		Drain(ahead, archive);
		CHECK(reads == 0 && Matches(ahead.Get("shot.wav"), "shot.wav", shot));

		// Level end and shutdown in the middle of a read return the file.
		hold = true;
		ahead.Plan("flat.wav", true);
		ahead.Pump(archive);
		pthread_create(&release, nullptr, [](void *) -> void * { usleep(20000); hold = false; return nullptr; }, nullptr);
		ahead.Clear();
		pthread_join(release, nullptr);
		CHECK(archive.lent == 0);
		ahead.Plan("flat.wav", true);
		ahead.Pump(archive);
	}
	CHECK(archive.lent == 0);
	{
		// Two independent stream cursors survive eviction and name reuse.
		A35SoundReadahead ahead(30000U);
		ahead.Plan("flat.wav", false);
		Drain(ahead, archive);
		std::unique_ptr<FileClass> a(ahead.Get("flat.wav")), b(ahead.Get("FLAT.wav"));
		CHECK(a && b && a != b && ahead.Stats().bytes == 30000U);
		CHECK(!a->Create() && !a->Delete() && !a->Open(FileClass::WRITE) &&
			!a->Open("other", FileClass::READ | FileClass::WRITE) && !a->Write("x", 1));
		CHECK(a->Open() && b->Open() && !a->Write("x", 1) && a->Seek(8, SEEK_SET) == 8);
		ahead.Plan("small.wav", true, A35SoundReadahead::Line);
		Drain(ahead, archive);
		CHECK(ahead.Stats().evicted == 1 && ahead.Stats().bytes == 5000U);
		ahead.Clear();
		auto replacement = archive.members["flat.wav"];
		replacement.back() ^= 1U;
		auto *data = static_cast<unsigned char *>(std::malloc(replacement.size()));
		CHECK(data);
		std::memcpy(data, replacement.data(), replacement.size());
		CHECK(ahead.Remember("flat.wav", false, data, static_cast<int>(replacement.size())) && !data);
		CHECK(Matches(ahead.Get("flat.wav"), "flat.wav", replacement));
		char marker[4];
		CHECK(a->Read(marker, 4) == 4 && !std::memcmp(marker, "WAVE", 4));
		CHECK(b->Read(marker, 4) == 4 && !std::memcmp(marker, "RIFF", 4));
		a->Close();
		b->Close();
		std::thread other([&] { CHECK(Matches(a.release(), "flat.wav", archive.members.at("flat.wav"))); });
		CHECK(Matches(b.release(), "flat.wav", archive.members.at("flat.wav")));
		other.join();
	}
	{
		// The budget holds; a used image makes room for the next.
		A35SoundReadahead ahead(40000U);
		ahead.Plan("shot.wav", true);
		ahead.Plan("flat.wav", true);
		Drain(ahead, archive, 2000);
		CHECK(ahead.Stats().read == 1U && ahead.Stats().peak_bytes == 30000U && archive.lent == 0);
		// Full: a caller that waits for progress must learn there is none.
		CHECK(ahead.Pump(archive) && !ahead.Wait());
		CHECK(Matches(ahead.Get("shot.wav"), "shot.wav", archive.members["shot.wav"]));
		Drain(ahead, archive, 2000);
		CHECK(ahead.Stats().read == 2U && ahead.Stats().peak_bytes <= 40000U);
		// A remark takes the place of the image planned last, a line also that
		// of a remark. What was dropped is read again on request.
		ahead.Plan("taunt.wav", true);
		Drain(ahead, archive, 2000);
		ahead.Plan("small.wav", true, A35SoundReadahead::Remark);
		Drain(ahead, archive, 2000);
		CHECK(ahead.Stats().read == 4U && ahead.Stats().evicted == 1U && ahead.Stats().bytes == 35000U);
		ahead.Plan("taunt.wav", true, A35SoundReadahead::Line);
		Drain(ahead, archive, 2000);
		CHECK(ahead.Stats().evicted == 2U && ahead.Stats().bytes == 36000U && !ahead.Get("small.wav"));
		CHECK(Matches(ahead.Get("flat.wav"), "flat.wav", archive.members["flat.wav"]));
		CHECK(Matches(ahead.Get("taunt.wav"), "taunt.wav", archive.members["taunt.wav"]));
	}
	{
		// Shared sounds stay. A remark without room is left out and does not
		// keep the next line from being read.
		A35SoundReadahead ahead(40000U);
		ahead.Plan("shot.wav", true, A35SoundReadahead::Planned, true);
		Drain(ahead, archive, 2000);
		ahead.Plan("flat.wav", true, A35SoundReadahead::Remark);
		ahead.Plan("taunt.wav", true, A35SoundReadahead::Line);
		Drain(ahead, archive, 2000);
		CHECK(ahead.Stats().read == 2U && !ahead.Urgent() && archive.lent == 0);
		CHECK(!ahead.Get("flat.wav"));
		CHECK(Matches(ahead.Get("taunt.wav"), "taunt.wav", archive.members["taunt.wav"]));
		CHECK(Matches(ahead.Get("shot.wav"), "shot.wav", archive.members["shot.wav"]));
	}
	{
		// A conversation that was cut off leaves lines nobody will hear. The
		// next one still gets its lines, at last in the place of shared sounds
		// from the end of the plan. A remark does not get that place.
		A35SoundReadahead ahead(40000U);
		ahead.Plan("shot.wav", true, A35SoundReadahead::Planned, true);
		ahead.Plan("small.wav", true, A35SoundReadahead::Planned, true);
		Drain(ahead, archive, 2000);
		ahead.Plan("taunt.wav", true, A35SoundReadahead::Remark);
		Drain(ahead, archive, 2000);
		CHECK(ahead.Stats().read == 2U && ahead.Stats().bytes == 35000U);
		ahead.Plan("taunt.wav", true, A35SoundReadahead::Line);
		Drain(ahead, archive, 2000);
		CHECK(ahead.Stats().read == 3U && ahead.Stats().bytes == 36000U && !ahead.Get("small.wav"));
		ahead.Plan("flat.wav", true, A35SoundReadahead::Line);
		Drain(ahead, archive, 2000);
		CHECK(ahead.Stats().read == 4U && ahead.Stats().bytes == 36000U && !ahead.Get("shot.wav"));
		CHECK(Matches(ahead.Get("flat.wav"), "flat.wav", archive.members["flat.wav"]));
		CHECK(Matches(ahead.Get("taunt.wav"), "taunt.wav", archive.members["taunt.wav"]));
		CHECK(archive.lent == 0);
	}
	{
		// A streamed line that has been spoken makes room, also for planned ones.
		A35SoundReadahead ahead(40000U);
		ahead.Plan("flat.wav", false);
		ahead.Plan("shot.wav", true);
		Drain(ahead, archive, 2000);
		for (int i = 0; i < 2; ++i) {
			CHECK(ahead.Stats().read == 1U);
			CHECK(Matches(ahead.Get("flat.wav"), "flat.wav", archive.members["flat.wav"]));
			if (i == 0) Drain(ahead, archive, 2000);
		}
		Drain(ahead, archive, 2000);
		CHECK(ahead.Stats().read == 2U && ahead.Stats().bytes == 30000U && !ahead.Get("flat.wav"));
	}
	{
		// A reloaded stream retains its open count. A plain queued read
		// must be able to reclaim it even before another cursor is opened.
		A35SoundReadahead ahead(30000U);
		ahead.Plan("flat.wav", false);
		CHECK(ahead.Pump(archive) && ahead.Wait());
		for (int open = 0; open < 2; ++open)
			CHECK(Matches(ahead.Get("flat.wav"), "flat.wav", archive.members["flat.wav"]));
		ahead.Plan("shot.wav", true);
		CHECK(ahead.Pump(archive) && ahead.Wait() && ahead.Stats().evicted == 1U);
		ahead.Plan("flat.wav", false, A35SoundReadahead::Line);
		CHECK(ahead.Pump(archive) && ahead.Wait() && ahead.Stats().evicted == 2U);
		ahead.Plan("small.wav", true);
		CHECK(ahead.Pump(archive) && ahead.Wait() && ahead.Stats().evicted == 3U);
		CHECK(Matches(ahead.Get("small.wav"), "small.wav", archive.members["small.wav"]));
	}
	{
		// No budget: nothing is opened. Files that fail: one a call.
		A35SoundReadahead ahead;
		archive.requests = 0;
		for (const char *name : { "missing.wav", "missing2.wav", "shot.wav", "music.mp3" }) ahead.Plan(name, true);
		CHECK(ahead.Stats().planned == 3U && !ahead.Pump(archive) && archive.requests == 0);
		ahead.Set_Budget(1U << 20);
		CHECK(ahead.Pump(archive) && archive.requests == 1 && ahead.Stats().failed == 1U);
	}
	for (const bool while_loading : { true, false }) {
		// A read that never ends, while loading or when the level goes away. The
		// caller goes on in time, learns about it once, and nothing waits again.
		auto *ahead = new A35SoundReadahead(1U << 20);
		ahead->Set_Limit(60U);
		ahead->Plan("small.wav", true);
		Drain(*ahead, archive);
		ahead->Plan("shot.wav", true);
		ahead->Plan("taunt.wav", true);
		hold = true;
		closed_by_reader = 0;
		CHECK(ahead->Pump(archive) && archive.lent == 1);
		const auto elapsed_ms = [begin = std::chrono::steady_clock::now()] {
			return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - begin).count();
		};
		if (while_loading) CHECK(!ahead->Wait());
		else ahead->Clear();
		CHECK(elapsed_ms() >= 60 && elapsed_ms() < 2000);
		A35SoundReadahead::Stuck stuck;
		CHECK(ahead->Take_Stuck(stuck) && !ahead->Take_Stuck(stuck) && stuck.name == "shot.wav" && stuck.size == 30000 &&
			stuck.waited_ms == 60U && std::string(ahead->Stage_Name(stuck.stage)) == "reading");
		const int requests = archive.requests;
		CHECK(!ahead->Pump(archive) && !ahead->Wait() && !ahead->Get("shot.wav") && !ahead->Get("taunt.wav"));
		// What was ready before still serves.
		if (while_loading) CHECK(Matches(ahead->Get("small.wav"), "small.wav", archive.members["small.wav"]));
		// Not in the next level either.
		ahead->Clear();
		ahead->Plan("shot.wav", true);
		CHECK(!ahead->Pump(archive) && archive.requests == requests);
		delete ahead;
		CHECK(archive.lent == 1 && closed_by_reader == 0);
		// The read ends after all: its file and buffer are free, by themselves.
		reader_closes = true;
		hold = false;
		for (int i = 0; closed_by_reader == 0 && i < 5000; ++i) usleep(1000);
		CHECK(closed_by_reader == 1);
		usleep(20000);
		reader_closes = false;
		archive.lent = 0;
	}
	{
		// Members of an archive: the game thread opens nothing and lends
		// nothing, neither for the batch behind the loading screen nor later.
		CHECK(argc == 2);
		archive.path = argv[1];
		FILE *out = std::fopen(argv[1], "wb");
		CHECK(out && std::fputc(0, out) == 0);
		int at = 1;
		for (const char *name : { "taunt.wav", "flat.wav", "small.wav", "text.wav", "shot.wav" }) {
			const auto &data = archive.members[name];
			archive.places[name] = at;
			CHECK(std::fwrite(data.data(), 1U, data.size(), out) == data.size());
			at += static_cast<int>(data.size());
		}
		CHECK(std::fclose(out) == 0);
		reads = 0;
		{
			// Temporary PCM prefetch. Non-shared members launch a worker even
			// though Begin_Batch returns zero (its result counts shared items).
			FileClass *resident = nullptr, *stream = nullptr;
			pcm_pause_at = archive.places.at("small.wav");
			archive_reads = 0;
			{
				A35SoundReadahead pcm(2U << 20);
				pcm.Set_Limit(0U);
				for (const char *name : {"shot.wav", "flat.wav", "small.wav", "taunt.wav", "missing.wav"})
					pcm.Plan(name, false);
				CHECK(pcm.Begin_Batch(archive) == 0U && archive.lent == 0);
				for (unsigned i = 0; i < 20000 && !pcm_paused; ++i) usleep(100);
				CHECK(pcm_paused && !pcm.Batch_Ended() && pcm.Batch_Read() == 2U);
				pcm.End_Batch(); // must return while the third read is still held
				A35SoundReadahead::Stuck stopped;
				CHECK(pcm.Take_Stuck(stopped) && stopped.waited_ms == 0U &&
					stopped.name == "small.wav" && !pcm.Take_Stuck(stopped));
				CHECK(pcm.Stats().read == 2U && pcm.Stats().unavailable == 1U);
				CHECK(!pcm.Get("small.wav") && !pcm.Get("shot.wav") && !pcm.Get("missing.wav"));
				resident = pcm.Get("taunt.wav");
				stream = pcm.Get("flat.wav");
				CHECK(resident && stream && !pcm.Get("taunt.wav") && pcm.Stats().bytes == 30000U);
				pcm.Clear();
				CHECK(!pcm.Stats().bytes && !pcm.Stats().planned && archive.lent == 0);
			}
			// Both returned images outlive the scratch owner and its batch.
			CHECK(Matches(resident, "taunt.wav", archive.members.at("taunt.wav")));
			CHECK(Matches(stream, "flat.wav", archive.members.at("flat.wav")));
			CHECK(!pcm_exited && archive_reads == 2);
			pcm_pause_at = -1;
			for (unsigned i = 0; i < 20000 && !pcm_exited; ++i) usleep(100);
			CHECK(pcm_exited && archive_reads == 3); // the fourth never started
		}
		{
			// On a failed archive read or invalid header only the original
			// synchronous lookup may supply a file. Never reuse a failed image.
			for (bool io_failure : {false, true}) {
				A35SoundReadahead pcm(2U << 20);
				const char *name = io_failure ? "small.wav" : "text.wav";
				refuse = io_failure;
				pcm.Set_Limit(0U);
				pcm.Plan(name, false);
				CHECK(pcm.Begin_Batch(archive) == 0U);
				for (unsigned i = 0; i < 20000 && !pcm.Batch_Ended(); ++i) usleep(100);
				CHECK(pcm.Batch_Ended());
				pcm.End_Batch();
				refuse = false;
				A35SoundReadahead::Stuck stopped;
				CHECK(!pcm.Take_Stuck(stopped) && !pcm.Get(name) && pcm.Stats().failed == 1U);
				CHECK(!pcm.Stats().bytes && archive.lent == 0);
			}
		}
		const auto batch_end = [](A35SoundReadahead &ahead, size_t wanted) {
			for (int i = 0; i < 20000 && ahead.Batch_Read() < wanted && !ahead.Batch_Ended(); ++i) usleep(100);
			CHECK(ahead.Batch_Read() >= wanted);
			ahead.End_Batch();
		};
		for (const char *name : { "shot.wav", "small.wav", "text.wav" }) {
			A35SoundReadahead ahead(1U << 20);
			ahead.Plan(name, true);
			Drain(ahead, archive);
			CHECK(archive.lent == 0 && reads == 0);
			CHECK(!strcmp(name, "text.wav") ? !ahead.Get(name) && ahead.Stats().failed == 1U :
				Matches(ahead.Get(name), name, archive.members[name]));
		}
		{
			A35SoundReadahead ahead(1U << 20);
			for (const char *name : { "shot.wav", "missing.wav", "text.wav", "small.wav" })
				ahead.Plan(name, true, A35SoundReadahead::Planned, true);
			ahead.Plan("taunt.wav", true);
			ahead.Plan("flat.wav", false);
			hold = true;
			archive_reads = 0;
			// Shared ones: shot, text and small.
			CHECK(ahead.Begin_Batch(archive) == 3U && archive.lent == 0 && ahead.Stats().failed == 1U);
			unsigned visited = 0U;
			const auto inspect = [&](const unsigned char *data, size_t size) {
				const auto &bytes = archive.members.at("small.wav");
				CHECK(size == bytes.size() && !std::memcmp(data, bytes.data(), size));
				++visited;
			};
			CHECK(!ahead.Visit_Ready("small.wav", inspect) && !visited);
			CHECK(ahead.Begin_Batch(archive) == 0U && !ahead.Batch_Ended() && ahead.Batch_Read() == 0U);
			// Wanted while the batch runs: the original path at once.
			CHECK(!ahead.Get("shot.wav") && ahead.Stats().overtaken == 1U);
			hold = false;
			batch_end(ahead, 5U);
			CHECK(archive_reads == 5 && ahead.Stats().read == 4U && ahead.Stats().failed == 2U);
			CHECK(ahead.Stats().unavailable == 1U && !ahead.Get("missing.wav"));
			CHECK(!ahead.Get("shot.wav") && !ahead.Get("text.wav") && ahead.Stats().bytes == 41000U);
			CHECK(!ahead.Visit_Ready(nullptr, inspect) && !ahead.Visit_Ready("missing.wav", inspect));
			CHECK(!ahead.Visit_Ready("shot.wav", inspect) && !ahead.Visit_Ready("text.wav", inspect));
			CHECK(ahead.Visit_Ready("Small.WAV", inspect) && visited == 1U);
			CHECK(!ahead.Stats().used && ahead.Stats().bytes == 41000U && archive_reads == 5);
			for (const char *name : { "small.wav", "taunt.wav", "flat.wav" })
				CHECK(Matches(ahead.Get(name), name, archive.members[name]));
			CHECK(!ahead.Visit_Ready("small.wav", inspect) && !ahead.Visit_Ready("flat.wav", inspect));
			CHECK(visited == 1U);
			CHECK(ahead.Begin_Batch(archive) == 0U && ahead.Batch_Ended());
			ahead.End_Batch();
		}
		// A known member larger than the whole allowance must not block the
		// next read, even when promoted to the front of the dialogue queue.
		for (bool promoted : { false, true }) {
			A35SoundReadahead ahead(24000U);
			ahead.Plan("flat.wav", false);
			CHECK(ahead.Begin_Batch(archive) == 0U);
			ahead.End_Batch();
			if (promoted) ahead.Plan("flat.wav", false, A35SoundReadahead::Line);
			ahead.Plan("small.wav", true);
			CHECK(ahead.Pump(archive) && ahead.Wait() && !ahead.Pump(archive));
			CHECK(ahead.Stats().failed == 1U && !ahead.Urgent() && !ahead.Get("flat.wav"));
			CHECK(Matches(ahead.Get("small.wav"), "small.wav", archive.members["small.wav"]));
		}
		{
			// The budget holds for the batch, and what it did not reach before
			// the end of loading follows during play.
			A35SoundReadahead ahead(40000U);
			for (const char *name : { "shot.wav", "flat.wav", "taunt.wav" }) ahead.Plan(name, true, A35SoundReadahead::Planned, true);
			CHECK(ahead.Begin_Batch(archive) == 2U);
			batch_end(ahead, 2U);
			CHECK(ahead.Stats().read == 2U && ahead.Stats().bytes == 36000U && ahead.Stats().peak_bytes <= 40000U);
			CHECK(Matches(ahead.Get("shot.wav"), "shot.wav", archive.members["shot.wav"]));
			Drain(ahead, archive, 2000);
			CHECK(Matches(ahead.Get("flat.wav"), "flat.wav", archive.members["flat.wav"]));
			ahead.Clear();
			hold = true;
			archive_begun = 0;
			for (const char *name : { "shot.wav", "small.wav" }) ahead.Plan(name, true, A35SoundReadahead::Planned, true);
			CHECK(ahead.Begin_Batch(archive) == 2U);
			while (archive_begun == 0) usleep(100);
			pthread_t release;
			pthread_create(&release, nullptr, [](void *) -> void * { usleep(20000); hold = false; return nullptr; }, nullptr);
			ahead.End_Batch(); // after the first of them
			pthread_join(release, nullptr);
			CHECK(ahead.Stats().read >= 1U && ahead.Stats().read <= 2U);
			Drain(ahead, archive);
			CHECK(ahead.Stats().read == 2U);
			// The storage refuses: the file is read when it is played.
			ahead.Clear();
			refuse = true;
			ahead.Plan("small.wav", true, A35SoundReadahead::Planned, true);
			CHECK(ahead.Begin_Batch(archive) == 1U);
			ahead.Clear(); // the level ends during the batch
			CHECK(ahead.Batch_Ended() && ahead.Stats().bytes == 0U);
			refuse = false;
		}
		{
			// A read of the batch that never ends stops nothing else.
			auto *ahead = new A35SoundReadahead(1U << 20);
			ahead->Set_Limit(60U);
			ahead->Plan("small.wav", true, A35SoundReadahead::Planned, true);
			hold = true;
			archive_begun = 0;
			CHECK(ahead->Begin_Batch(archive) == 1U);
			while (archive_begun == 0) usleep(100);
			ahead->End_Batch();
			A35SoundReadahead::Stuck stuck;
			CHECK(ahead->Take_Stuck(stuck) && stuck.name == "small.wav" && stuck.waited_ms == 60U);
			CHECK(!ahead->Get("small.wav") && ahead->Begin_Batch(archive) == 0U);
			delete ahead;
			hold = false;
			usleep(20000);
		}
		CHECK(archive.lent == 0 && reads == 0);
	}
	std::puts("sound_readahead=passed");
	return 0;
}

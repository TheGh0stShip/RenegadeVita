#pragma once

// Reads the sounds a level is known to need before the engine asks for them.
//
// On the console each read of a sound waits 8 to 30 ms for storage, whatever its
// size. Here a low-priority thread reads archive members, through handles of its
// own: a whole batch behind the loading screen, then one at a time during play.
// The next request for that name receives the bytes from memory through the
// ordinary FileClass interface. A name that is not ready takes the original
// path. Nothing here creates a voice.
//
// Play never waits for the reader, loading at most two seconds for one file. A
// reader that has not answered by then keeps the file and the buffer, and the
// session goes on without reading ahead.
//
// Every public call belongs to the game thread. The reader touches nothing but
// its job and the destination. A file that is no archive member is opened and
// closed by the game thread, and only read by the reader.

#if defined(__vita__) && RENEGADE_VITA_DEVELOPMENT_CHECKPOINT && !RENEGADE_VITA_M00_DEMO
#include "../developer/frame_load.h"
#endif
#include "ffactory.h"
#include "a35_cached_member.h"
#include "renegade_archive_reader.h"
#include <pthread.h>
#include <time.h>
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <new>
#include <string>
#include <unordered_map>
#include <unistd.h>
#include <vector>
#if defined(__vita__)
#include <psp2/kernel/threadmgr.h>
#endif

class A35SoundReadahead {
public:
	struct Statistics {
		unsigned planned, read, failed, used, overtaken, late, evicted;
		unsigned unavailable; // subset of failed for which the factory had no file
		size_t bytes, peak_bytes, reclaimed_bytes;
	};

	// WWAudio streams larger files. A stream opens its file twice, and again
	// on every replay, so those images stay; resident ones are handed over.
	static constexpr int kResident2D = 20000;
	static constexpr int kResident3D = 200000;
	static constexpr int kMaximumMember = 512 * 1024;

	// Who gives way when the budget is full. A soldier's remark may take the
	// place of a planned sound, the next line of a conversation also that of a
	// remark. Lines that have been spoken go first. Shared sounds stay, unless
	// a line has no other place.
	enum Rank : unsigned char { Planned, Remark, Line };

	// What the reader was doing when loading gave it up.
	enum Stage : unsigned char { Asked, Reading_File, Read_Done };
	struct Stuck {
		std::string name;
		int size;
		Stage stage;
		unsigned stage_ms, waited_ms;
	};
	static constexpr unsigned kLimitMs = 2000U;

	explicit A35SoundReadahead(size_t budget_bytes = 0U) : budget(budget_bytes) {}
	A35SoundReadahead(const A35SoundReadahead &) = delete;
	A35SoundReadahead &operator=(const A35SoundReadahead &) = delete;
	~A35SoundReadahead()
	{
		Clear();
		if (reader == nullptr) return;
		pthread_mutex_lock(&reader->guard);
		reader->stop = true;
		pthread_cond_signal(&reader->work);
		const bool ended = Wait_For(reader->ended, kLimitMs);
		pthread_mutex_unlock(&reader->guard);
		if (!ended) { Keep_For_Good(reader); return; }
		pthread_join(reader->thread, nullptr);
		delete reader;
	}

	// Shorter for tests. Before the first read.
	void Set_Limit(unsigned milliseconds) { limit_ms = milliseconds; }

	// Once after a reader was given up: what to write into the log.
	bool Take_Stuck(Stuck &report)
	{
		if (!stuck_new) return false;
		stuck_new = false;
		report = stuck;
		return true;
	}
	static const char *Stage_Name(Stage stage)
	{
		return stage == Asked ? "not_started" : stage == Reading_File ? "reading" : "read_done";
	}

	void Set_Budget(size_t bytes) { budget = bytes; }
	size_t Budget() const { return budget; }

	// Only the game thread changes the plan. Under pressure suspend background
	// filling, but keep accepting live dialogue and nearby remarks.
	void Set_Heap_Deficit(size_t bytes)
	{
		pause_planned = bytes != 0U;
		trim_target = statistics.bytes > bytes ? statistics.bytes - bytes : 0U;
		trim_cursor = pause_planned ? entries.size() : 0U;
	}

	// One release per frame, from the back of the plan. Never wait for the
	// reader or reclaim a stream, a shared effect, or an elevated request.
	void Trim_Planned()
	{
		if (!trim_cursor || batch != nullptr) return;
		if (statistics.bytes <= trim_target) {
			trim_cursor = 0U;
			return;
		}
		for (unsigned inspected = 0; trim_cursor && inspected < 64U; ++inspected) {
			Entry &entry = entries[--trim_cursor];
			if (entry.state != Ready || entry.rank != Planned || entry.shared ||
					entry.uses || entry.shared_image || !entry.data) continue;
			statistics.reclaimed_bytes += static_cast<size_t>(entry.size);
			Drop(entry);
			break;
		}
	}

	// Adds a name behind those already planned. Lines are read next, then
	// remarks, each in the order given.
	void Plan(const char *name, bool positional, Rank rank = Planned, bool shared = false)
	{
		std::string key;
		Plan_With_Key(name, positional, rank, shared, key);
	}

	// Reuse one scratch key across a batch of lookups. The name must be
	// independent of the mutable key. Neither buffer is retained by reference.
	void Plan_With_Key(const char *name, bool positional, Rank rank, bool shared, std::string &key)
	{
		if (name == nullptr || *name == 0 || std::strpbrk(name, "/\\:") != nullptr) return;
		key.assign(name);
		Fold_Key(key);
		// The provider reads music in the background itself.
		if (key.size() > 4U && key.compare(key.size() - 4U, 4U, ".mp3") == 0) return;
		const auto found = index.find(key);
		if (found != index.end()) {
			Entry &known = entries[found->second];
			// PCM warming can remember the bytes before the level plan
			// identifies the effect as shared. Never demote it on reuse.
			known.shared = known.shared || shared;
			if (rank <= known.rank) return;
			known.rank = rank;
			if (known.state == Evicted) known.state = Queued;
			if (known.state == Queued) Enqueue(rank, found->second);
			return;
		}
		Entry entry;
		entry.name = name;
		entry.positional = positional;
		entry.rank = rank;
		entry.shared = shared;
		index[key] = entries.size();
		if (rank != Planned) Enqueue(rank, entries.size());
		entries.push_back(entry);
		++statistics.planned;
	}

	// Takes an image the caller has already read. On success data becomes null.
	bool Remember(const char *name, bool positional, unsigned char *&data, int size)
	{
		if (data == nullptr || size < 12 || size > kMaximumMember || !Room(size) || !Is_Wave(data)) return false;
		Plan(name, positional);
		const auto found = index.find(Key(name != nullptr ? name : ""));
		if (found == index.end() || entries[found->second].state != Queued) return false;
		Keep(entries[found->second], data, size);
		data = nullptr;
		return true;
	}

	// Once a frame: finishes the last read and starts the next. At most one
	// file is opened. True while anything is left to do.
	bool Pump(FileFactoryClass &factory)
	{
		if (!Collect(0U)) return true;
		if (budget == 0U || given_up) return false;
		size_t next;
		while (Next(next)) {
			Entry &entry = entries[next];
			if (pause_planned && entry.rank == Planned) return false;
			// Begin_Batch also records sizes it could never fit. Don't let one
			// block every later request when the level has a small allowance.
			if (entry.size > 0 && static_cast<size_t>(entry.size) > budget) {
				Fail(entry);
				continue;
			}
			// A known size that does not fit yet waits for used images to go.
			// A remark does not wait: it would keep the others from being read.
			if (entry.size > 0 && !Make_Room(entry)) {
				if (entry.rank != Remark) return true;
				Drop(entry);
				continue;
			}
			FileClass *file = factory.Get_File(entry.name.c_str());
			const bool available = file != nullptr && file->Is_Available();
			const char *archive = nullptr;
			int start = 0, size = 0;
			std::string path;
			if (available && file->Get_Place(&archive, &start, &size)) path = archive;
			const bool open = path.empty() && available && file->Open(FileClass::READ);
			if (path.empty()) size = open ? file->Size() : 0;
			unsigned char *data = nullptr;
			if (size >= 12 && size <= kMaximumMember) {
				entry.size = size;
				if (!Make_Room(entry)) {
					if (open) file->Close();
					factory.Return_File(file);
					if (static_cast<size_t>(size) > budget) Fail(entry);
					else if (entry.rank == Remark) Drop(entry);
					return true;
				}
				data = static_cast<unsigned char *>(std::malloc(static_cast<size_t>(size)));
			}
			if (data == nullptr || !Ensure_Reader()) {
				std::free(data);
				if (open) file->Close();
				if (file != nullptr) factory.Return_File(file);
				if (!available) ++statistics.unavailable;
				Fail(entry);
				return true;
			}
			if (!open) {
				factory.Return_File(file);
				file = nullptr;
			}
			entry.state = Reading;
			reading = next;
			running = true;
			source = &factory;
			pthread_mutex_lock(&reader->guard);
			reader->job.file = file;
			reader->job.path.swap(path);
			reader->job.start = static_cast<uint32_t>(start);
			reader->job.data = data;
			reader->job.size = size;
			reader->job.done = reader->job.ok = false;
			reader->Enter(Asked);
			pthread_cond_signal(&reader->work);
			pthread_mutex_unlock(&reader->guard);
			return true;
		}
		return false;
	}

	// For loading: until the running read has ended. False when none is running
	// or the reader does not answer.
	bool Wait()
	{
		if (!running) return false;
		if (Collect(limit_ms)) return true;
		Give_Up();
		return false;
	}

	// Behind the loading screen: one thread reads what is planned, as far as the
	// budget goes, while the game thread prepares the rest of the level. What the
	// engine shares comes first, and each part in the order of the archive.
	// Returns the number of shared sounds in the batch.
	size_t Begin_Batch(FileFactoryClass &factory)
	{
		if (batch != nullptr || running || budget == 0U || given_up) return 0U;
		batch = new (std::nothrow) Batch;
		if (batch == nullptr) return 0U;
		size_t bytes = statistics.bytes;
		for (size_t at = 0U; at < entries.size(); ++at) {
			Entry &entry = entries[at];
			if (entry.state != Queued) continue;
			FileClass *file = factory.Get_File(entry.name.c_str());
			if (file == nullptr || !file->Is_Available()) {
				if (file != nullptr) factory.Return_File(file);
				++statistics.unavailable;
				Fail(entry);
				continue;
			}
			const char *archive = nullptr;
			int start = 0, size = 0;
			if (file->Get_Place(&archive, &start, &size) && size >= 12 && size <= kMaximumMember) {
				entry.size = size;
				if (static_cast<size_t>(size) <= budget && bytes <= budget - static_cast<size_t>(size)) {
					bytes += static_cast<size_t>(size);
					entry.state = Batched;
					batch->items.push_back({ archive, static_cast<uint32_t>(start), size, at, nullptr });
					if (entry.shared) ++batch->shared;
				}
			}
			factory.Return_File(file);
			// The rest would only leave gaps for the smallest ones.
			if (budget - bytes < 4096U) break;
		}
		std::sort(batch->items.begin(), batch->items.end(), [this](const Batch::Item &a, const Batch::Item &b) {
			if (entries[a.entry].shared != entries[b.entry].shared) return entries[a.entry].shared;
			const int archives = a.path.compare(b.path);
			return archives != 0 ? archives < 0 : a.start < b.start;
		});
		batch->started = !batch->items.empty() && pthread_create(&batch->thread, nullptr, Run_Batch, batch) == 0;
		if (!batch->started) batch->ended.store(true, std::memory_order_relaxed);
		return batch->started ? batch->shared : 0U;
	}

	// How far the running batch is, and whether it is through.
	size_t Batch_Read() const { return batch != nullptr ? batch->done.load(std::memory_order_acquire) : 0U; }
	bool Batch_Ended() const { return batch == nullptr || batch->ended.load(std::memory_order_acquire); }

	// Ends the batch after the file it is reading. What it did not reach is read
	// during play.
	void End_Batch()
	{
		if (batch == nullptr) return;
		batch->stop.store(true, std::memory_order_relaxed);
		const uint64_t begin = Now_Ms();
		while (!Batch_Ended() && Now_Ms() - begin < limit_ms) usleep(1000);
		const bool ended = Batch_Ended();
		const size_t done = Batch_Read();
		for (size_t at = 0U; at < batch->items.size(); ++at) {
			Batch::Item &item = batch->items[at];
			Entry &entry = entries[item.entry];
			entry.state = Queued;
			if (at >= done) continue;
			unsigned char *data = item.data;
			item.data = nullptr;
			if (data == nullptr) Fail(entry);
			else if (entry.overtaken && Is_Resident(entry)) {
				std::free(data);
				entry.state = Used;
				++statistics.read;
			} else Keep(entry, data, item.size);
		}
		if (ended) {
			if (batch->started) pthread_join(batch->thread, nullptr);
			delete batch;
		} else {
			// It keeps its memory until its read ends.
			stuck.name = done < batch->items.size() ? entries[batch->items[done].entry].name : std::string();
			stuck.size = done < batch->items.size() ? batch->items[done].size : 0;
			stuck.stage = Reading_File;
			stuck.stage_ms = stuck.waited_ms = limit_ms;
			pthread_detach(batch->thread);
			if (batch->left.exchange(true)) delete batch;
			given_up = stuck_new = true;
		}
		batch = nullptr;
	}

	// Between End_Batch and the first update, let the loading screen
	// decode an already resident image. The callback must finish using
	// the bytes here. It cannot consume or reorder a gameplay request.
	template<class Visitor>
	bool Visit_Ready(const char *name, Visitor visit) const
	{
		if (!name || batch || running || given_up) return false;
		const auto found = index.find(Key(name));
		if (found == index.end()) return false;
		const Entry &entry = entries[found->second];
		if (entry.state != Ready || !entry.data || entry.uses) return false;
		visit(static_cast<const unsigned char *>(entry.data), static_cast<size_t>(entry.size));
		return true;
	}

	// The image of a finished read, or null for the original path. Never waits.
	FileClass *Get(const char *name)
	{
		if (name == nullptr || index.empty()) return nullptr;
		const auto found = index.find(Key(name));
		if (found == index.end()) return nullptr;
		Entry &entry = entries[found->second];
		if (entry.state == Batched || (entry.state == Reading && !Collect(0U))) {
			// The engine reads it as well and keeps it.
			entry.overtaken = true;
			++statistics.overtaken;
			return nullptr;
		}
		if (entry.state == Queued || entry.state == Evicted) {
			// The engine reads it now and keeps it.
			entry.state = Failed;
			++statistics.late;
		}
		if (entry.state != Ready) return nullptr;
		FileClass *image;
		if (Is_Resident(entry)) {
			image = new (std::nothrow) Image(entry.name, entry.data, entry.size);
			if (!image) return nullptr;
			statistics.bytes -= static_cast<size_t>(entry.size);
			entry.data = nullptr;
			entry.state = Used;
		} else {
			// Allocate shared ownership only on first use by a stream.
			if (!entry.shared_image)
				entry.shared_image = A35CachedMember::Take(entry.name.c_str(), entry.data, entry.size);
			if (!entry.shared_image) return nullptr;
			image = entry.shared_image->Open_Cursor();
			if (!image) return nullptr;
		}
		if (entry.uses < 255U) ++entry.uses;
		if (entry.uses == 2U && entry.state == Ready) Note_Spoken(entry);
		++statistics.used;
		return image;
	}

	// Before the level, its definitions or the archives go away.
	void Clear()
	{
		End_Batch();
		if (!Collect(limit_ms)) Give_Up();
		for (Entry &entry : entries) Release_Image(entry);
		entries.clear();
		index.clear();
		for (auto &queue : front) queue.clear();
		for (size_t &first : front_begin) first = 0U;
		cursor = 0U;
		spoken_end = 0U;
		trim_cursor = trim_target = 0U;
		pause_planned = false;
		statistics = {};
	}

	const Statistics &Stats() const { return statistics; }
	bool Urgent() const { return !front[Line].empty() || !front[Remark].empty(); }

private:
	enum State : unsigned char { Queued, Batched, Reading, Ready, Used, Failed, Evicted };
	struct Entry {
		std::string name;
		A35CachedMember *shared_image = nullptr;
		unsigned char *data = nullptr;
		int size = 0;
		bool positional = false;
		bool shared = false;
		Rank rank = Planned;
		unsigned char uses = 0U;
		bool overtaken = false;
		State state = Queued;
	};
	class Image final : public RAMFileClass {
		std::string name;
		unsigned char *data;
	public:
		Image(const std::string &key, unsigned char *bytes, int length)
			: RAMFileClass(bytes, length), name(key), data(bytes) {}
		~Image() override { std::free(data); }
		const char *File_Name() const override { return name.c_str(); }
	};
	struct Job {
		std::string path; // an archive member, unless there is a file
		uint32_t start = 0U;
		FileClass *file = nullptr;
		unsigned char *data = nullptr;
		int size = 0;
		bool done = false, ok = false;
	};
	// Everything the thread touches. It outlives this object if a read never
	// returns.
	struct Reader {
		pthread_t thread;
		pthread_mutex_t guard = PTHREAD_MUTEX_INITIALIZER;
		// One for each side. In the console's library a thread that waits on a
		// condition can take the wake-up of another one that waits there too;
		// then both wait for ever.
		pthread_cond_t work = PTHREAD_COND_INITIALIZER, answer = PTHREAD_COND_INITIALIZER;
		// All guarded.
		Job job;
		bool stop = false, ended = false, given_up = false;
		Stage stage = Asked;
		uint64_t stage_since = 0U;
		void Enter(Stage next) { stage = next; stage_since = Now_Ms(); }
		Reader *next = nullptr;
	};
	// Readers that did not answer, also for a debugger. Game thread only.
	inline static Reader *given_up_readers = nullptr;
	static void Keep_For_Good(Reader *reader)
	{
		pthread_detach(reader->thread);
		reader->next = given_up_readers;
		given_up_readers = reader;
	}

	// Belongs to its thread too; only the atomics are shared while it runs.
	struct Batch {
		struct Item {
			std::string path;
			uint32_t start;
			int size;
			size_t entry;
			unsigned char *data; // null after a failed read
		};
		std::vector<Item> items;
		size_t shared = 0U;
		pthread_t thread;
		bool started = false;
		std::atomic<size_t> done{0U};
		std::atomic<bool> stop{false}, ended{false};
		std::atomic<bool> left{false}; // by one side; the other one deletes it
		~Batch() { for (Item &item : items) std::free(item.data); }
	};
	Batch *batch = nullptr;

	static void *Run_Batch(void *self)
	{
		Enter_Background();
#if defined(__vita__) && RENEGADE_VITA_DEVELOPMENT_CHECKPOINT && !RENEGADE_VITA_M00_DEMO
		Frame_Load_Worker_Ready("sound_batch");
#endif
		Batch &batch = *static_cast<Batch *>(self);
		RenegadeArchiveReader archives;
		for (size_t at = 0U; at < batch.items.size() && !batch.stop.load(std::memory_order_relaxed); ++at) {
			Batch::Item &item = batch.items[at];
			item.data = static_cast<unsigned char *>(std::malloc(static_cast<size_t>(item.size)));
			if (item.data != nullptr && (!archives.Read(item.path.c_str(), item.start, item.data, static_cast<size_t>(item.size)) ||
				!Is_Wave(item.data))) {
				std::free(item.data);
				item.data = nullptr;
			}
			batch.done.store(at + 1U, std::memory_order_release);
		}
		archives.Close();
		batch.ended.store(true, std::memory_order_release);
		// Otherwise the game thread joins and deletes.
		if (batch.left.exchange(true)) delete &batch;
		return nullptr;
	}

	size_t budget;
	std::vector<Entry> entries;
	std::unordered_map<std::string, size_t> index;
	std::vector<size_t> front[3]; // by rank, planned ones follow the cursor
	size_t front_begin[3] = {};
	size_t cursor = 0U;
	// Exclusive upper bound on ready, non-shared streams opened at least
	// twice. Indices remain stable when the level appends more sounds.
	size_t spoken_end = 0U;
	size_t trim_cursor = 0U, trim_target = 0U;
	bool pause_planned = false;
	size_t reading = 0U;
	bool running = false; // a job is with the reader
	FileFactoryClass *source = nullptr;
	Statistics statistics = {};

	Reader *reader = nullptr;
	unsigned limit_ms = kLimitMs;
	bool given_up = false, stuck_new = false;
	Stuck stuck = {};

	static uint64_t Now_Ms()
	{
		return static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(
			std::chrono::steady_clock::now().time_since_epoch()).count());
	}

	static bool Is_Resident(const Entry &entry)
	{
		return entry.size <= (entry.positional ? kResident3D : kResident2D);
	}

	static std::string Key(const char *name)
	{
		std::string key(name);
		Fold_Key(key);
		return key;
	}

	static void Fold_Key(std::string &key)
	{
		for (char &c : key) if (c >= 'A' && c <= 'Z') c = static_cast<char>(c + 32);
	}

	static bool Is_Wave(const unsigned char *data)
	{
		return std::memcmp(data, "RIFF", 4U) == 0 && std::memcmp(data + 8, "WAVE", 4U) == 0;
	}

	bool Room(int size) const
	{
		return static_cast<size_t>(size) <= budget && statistics.bytes <= budget - static_cast<size_t>(size);
	}

	void Fail(Entry &entry)
	{
		entry.state = Failed;
		++statistics.failed;
	}

	static void Release_Image(Entry &entry)
	{
		if (entry.shared_image) entry.shared_image->Release();
		entry.shared_image = nullptr;
		std::free(entry.data);
		entry.data = nullptr;
	}

	void Drop(Entry &entry)
	{
		if (entry.state == Ready) {
			Release_Image(entry);
			statistics.bytes -= static_cast<size_t>(entry.size);
		}
		entry.state = Evicted;
		++statistics.evicted;
	}

	void Note_Spoken(const Entry &entry)
	{
		if (entry.shared) return;
		const size_t end = static_cast<size_t>(&entry - entries.data()) + 1U;
		if (end > spoken_end) spoken_end = end;
	}

	bool Make_Room(const Entry &wanted)
	{
		if (static_cast<size_t>(wanted.size) > budget) return false;
		// A stream opens its file twice, so a line used twice has been spoken.
		// Lines of a conversation that was cut off stay, and with many shared
		// sounds they would otherwise keep the next conversation out.
		enum { Spoken, Lower_Rank, Shared, Passes };
		const int passes = wanted.rank == Line ? Passes : wanted.rank == Remark ? Shared : Lower_Rank;
		for (int pass = Spoken; pass < passes; ++pass) {
			// A full cache can block the same speculative read every frame.
			// Revisit the drained range only when a stream becomes eligible.
			size_t at = pass == Spoken ? spoken_end : entries.size();
			while (at && !Room(wanted.size)) {
				Entry &victim = entries[--at];
				if (victim.state != Ready || victim.shared != (pass == Shared)) continue;
				if (pass == Shared || (pass == Spoken ? victim.uses >= 2U : victim.rank < wanted.rank))
					Drop(victim);
			}
			if (pass == Spoken) spoken_end = at;
		}
		return Room(wanted.size);
	}

	void Keep(Entry &entry, unsigned char *data, int size)
	{
		entry.data = data;
		entry.size = size;
		entry.state = Ready;
		// A priority promotion can reload a previously evicted stream.
		if (entry.uses >= 2U) Note_Spoken(entry);
		statistics.bytes += static_cast<size_t>(size);
		if (statistics.bytes > statistics.peak_bytes) statistics.peak_bytes = statistics.bytes;
		++statistics.read;
	}

	void Enqueue(Rank rank, size_t at)
	{
		auto &queue = front[rank];
		size_t &first = front_begin[rank];
		// Reclaim a consumed prefix before growing the vector. Move at most
		// one live index per discarded index, even with interleaved appends.
		if (first && queue.size() == queue.capacity() && first >= queue.size() - first) {
			queue.erase(queue.begin(), queue.begin() + first);
			first = 0U;
		}
		queue.push_back(at);
	}

	bool Next(size_t &next)
	{
		for (const Rank rank : {Line, Remark}) {
			auto &queue = front[rank];
			size_t &first = front_begin[rank];
			while (first < queue.size()) {
				next = queue[first];
				// A blocked read keeps its place until it changes state.
				if (entries[next].state == Queued && entries[next].rank == rank) return true;
				++first;
			}
			queue.clear();
			first = 0U;
		}
		while (cursor < entries.size() && entries[cursor].state != Queued) ++cursor;
		next = cursor;
		return cursor < entries.size();
	}

	// Caller holds the reader's lock. Looks again every 20 ms, so that a lost
	// wake-up costs no more than that.
	bool Wait_For(const bool &reached, unsigned milliseconds)
	{
		const uint64_t begin = Now_Ms();
		while (!reached) {
			if (Now_Ms() - begin >= milliseconds) return false;
			timespec until;
			clock_gettime(CLOCK_REALTIME, &until);
			until.tv_nsec += 20000000L;
			if (until.tv_nsec >= 1000000000L) {
				until.tv_nsec -= 1000000000L;
				++until.tv_sec;
			}
			pthread_cond_timedwait(&reader->answer, &reader->guard, &until);
		}
		return true;
	}

	// False if a read is still running after that time.
	bool Collect(unsigned milliseconds)
	{
		if (!running) return true;
		pthread_mutex_lock(&reader->guard);
		const bool done = milliseconds == 0U ? reader->job.done : Wait_For(reader->job.done, milliseconds);
		const Job finished = reader->job;
		if (done) reader->job = Job();
		pthread_mutex_unlock(&reader->guard);
		if (!done) return false;
		if (finished.file != nullptr) {
			finished.file->Close();
			source->Return_File(finished.file);
		}
		running = false;
		source = nullptr;
		Entry &entry = entries[reading];
		if (finished.ok && entry.overtaken && Is_Resident(entry)) {
			// WWAudio has it by now and will not ask again.
			std::free(finished.data);
			entry.state = Used;
			++statistics.read;
		} else if (finished.ok) {
			Keep(entry, finished.data, finished.size);
		} else {
			std::free(finished.data);
			Fail(entry);
		}
		return true;
	}

	void Give_Up()
	{
		pthread_mutex_lock(&reader->guard);
		reader->given_up = true;
		stuck.name = entries[reading].name;
		stuck.size = reader->job.size;
		stuck.stage = reader->stage;
		stuck.stage_ms = static_cast<unsigned>(Now_Ms() - reader->stage_since);
		pthread_cond_signal(&reader->work);
		pthread_mutex_unlock(&reader->guard);
		stuck.waited_ms = limit_ms;
		Keep_For_Good(reader);
		reader = nullptr;
		running = false;
		source = nullptr;
		given_up = stuck_new = true;
		Fail(entries[reading]);
	}

	bool Ensure_Reader()
	{
		if (reader != nullptr) return true;
		Reader *created = new (std::nothrow) Reader;
		if (created == nullptr) return false;
		if (pthread_create(&created->thread, nullptr, Run, created) != 0) {
			delete created;
			return false;
		}
		reader = created;
		return true;
	}

	static void Enter_Background()
	{
#if defined(__vita__)
		// Beside the game thread, behind the mixer when they share a core.
		(void)sceKernelChangeThreadCpuAffinityMask(SCE_KERNEL_THREAD_ID_SELF, SCE_KERNEL_CPU_MASK_USER_2);
		(void)sceKernelChangeThreadPriority(SCE_KERNEL_THREAD_ID_SELF, 176);
#endif
	}

	static void *Run(void *self)
	{
		Enter_Background();
#if defined(__vita__) && RENEGADE_VITA_DEVELOPMENT_CHECKPOINT && !RENEGADE_VITA_M00_DEMO
		Frame_Load_Worker_Ready("sound_reader");
#endif
		Read_Files(*static_cast<Reader *>(self));
		return nullptr;
	}

	static void Read_Files(Reader &reader)
	{
		RenegadeArchiveReader archives;
		pthread_mutex_lock(&reader.guard);
		while (!reader.stop && !reader.given_up) {
			if (reader.job.data == nullptr || reader.job.done) {
				pthread_cond_wait(&reader.work, &reader.guard);
				continue;
			}
			const Job work = reader.job;
			reader.Enter(Reading_File);
			pthread_mutex_unlock(&reader.guard);
			const bool ok = (work.file != nullptr ? work.file->Read(work.data, work.size) == work.size :
				archives.Read(work.path.c_str(), work.start, work.data, static_cast<size_t>(work.size))) && Is_Wave(work.data);
			pthread_mutex_lock(&reader.guard);
			reader.Enter(Read_Done);
			if (reader.given_up) break;
			reader.job.ok = ok;
			reader.job.done = true;
			pthread_cond_signal(&reader.answer);
		}
		reader.ended = true;
		const Job left = reader.given_up ? reader.job : Job();
		pthread_cond_signal(&reader.answer);
		pthread_mutex_unlock(&reader.guard);
		// Nobody waits for this one any more. Its archive may be gone, so the
		// file is closed but not returned.
		if (left.file != nullptr) left.file->Close();
		std::free(left.data);
	}
};

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita

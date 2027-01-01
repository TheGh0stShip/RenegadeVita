#pragma once

// The thread that reads and decodes sounds for the provider, and that makes the
// index of sound headers. Only renegade_miles_provider.cpp includes this.
//
// The thread takes neither provider mutex: it hands finished sounds to a list,
// and the provider picks them up at its next locked entry or mix. So the
// provider may wait for the thread's end while it holds its own locks.

#if defined(__vita__) && RENEGADE_VITA_DEVELOPMENT_CHECKPOINT && !RENEGADE_VITA_M00_DEMO
#include "../../developer/frame_load.h"
#endif
#include "renegade_sound_index.h"
#include "../../filesystem/renegade_archive_reader.h"

#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>
#include <new>
#include <pthread.h>
#include <string>
#include <time.h>
#include <utility>
#include <vector>
#if defined(__vita__)
#include <psp2/kernel/cpu.h>
#include <psp2/kernel/threadmgr.h>
#endif

struct RenegadeMilesPreparedSource;

struct RenegadeSoundLoad {
	enum State { Expected, Present, Failed }; // the image
	std::atomic<unsigned> references{1U};
	std::atomic<int> state{Expected};
	// Fixed before anybody else sees it.
	uint64_t key = 0U;
	const char *archive = nullptr; // null: it came with its image
	uint32_t start = 0U;
	size_t bytes = 0U;
	RenegadeVitaAudio::SoundFacts facts;
	bool mpeg = false;
	bool keep = false; // WWAudio plays from the image again
	std::unique_ptr<uint8_t[]> image;
	// The provider's, under its lock.
	uint64_t hash = 0U;
	bool hashed = false;
	uint64_t asked_us = 0U;
	// The loader's, under its lock.
	bool queued = false, wanted = false;
	bool answered = false; // the thread has made up its result
	RenegadeMilesPreparedSource *result = nullptr; // null then: failed
	RenegadeSoundLoad *next = nullptr;
	void Drop_Result();
	~RenegadeSoundLoad() { Drop_Result(); }
};

inline void Release_Sound_Load(RenegadeSoundLoad *load)
{
	if (load != nullptr && load->references.fetch_sub(1U, std::memory_order_acq_rel) == 1U) delete load;
}

// Reads the headers of one archive, one sound a step.
class RenegadeSoundScan {
public:
	// False if there is nothing to add.
	bool Begin(RenegadeArchiveReader &reader, const std::string &archive, const RenegadeVitaAudio::SoundIndex &known)
	{
		path = archive;
		members.clear();
		next = 0U;
		const size_t slash = path.find_last_of("/\\:");
		name = static_cast<uint32_t>(RenegadeVitaAudio::SoundIndex::Key(path.c_str() + (slash == std::string::npos ? 0U : slash + 1U)));
		size = reader.Size(path.c_str());
		return size != 0U && !known.Has_Archive(name, size) && Read_Directory(reader);
	}

	// False once the archive is complete.
	bool Step(RenegadeArchiveReader &reader, RenegadeVitaAudio::SoundIndex &index)
	{
		if (next == members.size()) {
			index.Finish_Archive(name, size);
			members = std::vector<Member>();
			return false;
		}
		const Member &member = members[next++];
		RenegadeVitaAudio::SoundFacts facts;
		if (member.mpeg ? Describe_Mpeg(reader, member, facts) : Describe_Wave(reader, member, facts))
			(void)index.Add(member.key, member.start, member.bytes, facts);
		return true;
	}

private:
	struct Member { uint64_t key; uint32_t start, bytes; bool mpeg; };
	std::string path;
	uint32_t name = 0U, size = 0U;
	std::vector<Member> members; // in the order of the archive
	size_t next = 0U;

	static constexpr uint32_t kProbe = 256U, kLongProbe = 4096U; // WWAudio looks at 4096 bytes

	static uint32_t U32(const uint8_t *data)
	{
		return data[0] | uint32_t(data[1]) << 8U | uint32_t(data[2]) << 16U | uint32_t(data[3]) << 24U;
	}

	// The archives' own directory key: CRC-32 of the upper-case name.
	static uint32_t Directory_Key(const char *text)
	{
		uint32_t crc = 0xffffffffU;
		for (; *text != 0; ++text) {
			const unsigned char c = static_cast<unsigned char>(*text);
			crc ^= c >= 'a' && c <= 'z' ? c - 32U : c;
			for (unsigned bit = 0U; bit < 8U; ++bit) crc = (crc >> 1U) ^ ((crc & 1U) != 0U ? 0xedb88320U : 0U);
		}
		return ~crc;
	}

	bool Read_Directory(RenegadeArchiveReader &reader)
	{
		uint8_t head[12], word[4];
		if (size < sizeof(head) || !reader.Read(path.c_str(), 0U, head, sizeof(head)) || std::memcmp(head, "MIX1", 4U) != 0) return false;
		const uint32_t directory = U32(head + 4), names = U32(head + 8);
		if (directory > size - 4U || names > size - 4U || !reader.Read(path.c_str(), directory, word, 4U)) return false;
		const uint32_t files = U32(word);
		if (files == 0U || files > (size - 4U - directory) / 12U) return false;
		struct Place { uint32_t key, start, bytes; };
		std::vector<Place> places(files);
		if (!reader.Read(path.c_str(), directory + 4U, places.data(), files * sizeof(Place))) return false;
		std::sort(places.begin(), places.end(), [](const Place &a, const Place &b) { return a.key < b.key; });
		std::vector<uint8_t> text(size - 4U - names);
		if (text.empty() || text.size() > 4U * 1024U * 1024U || !reader.Read(path.c_str(), names + 4U, text.data(), text.size())) return false;
		for (size_t at = 0U; at < text.size() && text[at] != 0U && at + 1U + text[at] <= text.size(); at += 1U + text[at]) {
			const std::string file(reinterpret_cast<const char *>(&text[at + 1U]), text[at] - 1U);
			const std::string end = file.size() > 4U ? file.substr(file.size() - 4U) : std::string();
			const bool mpeg = strcasecmp(end.c_str(), ".mp3") == 0;
			if (!mpeg && strcasecmp(end.c_str(), ".wav") != 0) continue;
			const uint32_t key = Directory_Key(file.c_str());
			const auto place = std::lower_bound(places.begin(), places.end(), key, [](const Place &a, uint32_t k) { return a.key < k; });
			if (place == places.end() || place->key != key || place->start > size || place->bytes > size - place->start ||
				place->bytes < 12U) continue;
			members.push_back({ RenegadeVitaAudio::SoundIndex::Key(file.c_str()), place->start, place->bytes, mpeg });
		}
		std::sort(members.begin(), members.end(), [](const Member &a, const Member &b) { return a.start < b.start; });
		return true;
	}

	bool Probe(RenegadeArchiveReader &reader, const Member &member, uint32_t bytes, RenegadeVitaAudio::WaveInfo &info) const
	{
		uint8_t head[kLongProbe];
		if (bytes > member.bytes) bytes = member.bytes;
		return reader.Read(path.c_str(), member.start, head, bytes) &&
			RenegadeVitaAudio::Inspect_Wave(head, bytes, &info, nullptr, true, true);
	}

	static void Take(const RenegadeVitaAudio::WaveInfo &info, RenegadeVitaAudio::SoundFacts &facts)
	{
		facts.encoding = info.encoding;
		facts.channels = info.channels;
		facts.bits_per_sample = info.bits_per_sample;
		facts.sample_rate = info.sample_rate;
		facts.data_bytes = info.data_bytes;
		facts.sample_frames = facts.frames = info.sample_frames;
	}

	bool Describe_Wave(RenegadeArchiveReader &reader, const Member &member, RenegadeVitaAudio::SoundFacts &facts) const
	{
		RenegadeVitaAudio::WaveInfo info;
		if (!Probe(reader, member, kProbe, info) && !Probe(reader, member, kLongProbe, info)) return false;
		if (info.encoding == RenegadeVitaAudio::WaveEncoding::MpegLayer3) return false;
		Take(info, facts);
		return true;
	}

	// The engine asks for a duration by the first 4096 bytes, the provider
	// later reports the length of the opened stream.
	bool Describe_Mpeg(RenegadeArchiveReader &reader, const Member &member, RenegadeVitaAudio::SoundFacts &facts) const
	{
		using namespace RenegadeVitaAudio;
		WaveInfo info;
		if (!Probe(reader, member, kLongProbe, info) || info.encoding != WaveEncoding::MpegLayer3) return false;
		Take(info, facts);
		std::unique_ptr<uint8_t[]> image(new (std::nothrow) uint8_t[member.bytes]);
		if (!image) return false;
		const bool large = member.bytes >= 2U * kMpegHeadBytes; // opened from its head and tail
		if (!reader.Read(path.c_str(), member.start, image.get(), large ? kMpegHeadBytes : member.bytes)) return false;
		std::unique_ptr<MpegPlayback> playback;
		if (large) {
			const uint32_t tail = member.bytes - static_cast<uint32_t>(kMpegTailBytes);
			std::shared_ptr<MpegLoad> load(new (std::nothrow) MpegLoad);
			if (!load || !reader.Read(path.c_str(), member.start + tail, image.get() + tail, kMpegTailBytes)) return false;
			load->data = std::move(image);
			load->bytes = member.bytes;
			load->resident.store(kMpegHeadBytes, std::memory_order_release);
			playback = Open_Mpeg_Playback(load);
		} else {
			playback = Open_Mpeg_Playback(std::move(image), member.bytes);
		}
		if (!playback) return false;
		facts.channels = playback->Channels();
		facts.sample_rate = playback->Sample_Rate();
		facts.frames = static_cast<uint32_t>(playback->Frame_Count());
		return true;
	}
};

class RenegadeSoundLoader {
public:
	// Reads what the load still needs and decodes it; null on failure.
	typedef RenegadeMilesPreparedSource *(*Prepare)(RenegadeSoundLoad &load, RenegadeArchiveReader &reader);

	explicit RenegadeSoundLoader(Prepare function) : prepare(function) {}

	// Provider calls only, one at a time.
	bool Start()
	{
		if (running) return true;
		pthread_attr_t attributes;
		if (pthread_attr_init(&attributes) != 0) return false;
		running = pthread_attr_setstacksize(&attributes, 128U * 1024U) == 0 &&
			pthread_create(&thread, &attributes, Run, this) == 0;
		pthread_attr_destroy(&attributes);
		return running;
	}

	void Stop()
	{
		if (running) {
			pthread_mutex_lock(&guard);
			stop = true;
			pthread_cond_signal(&work);
			pthread_mutex_unlock(&guard);
			pthread_join(thread, nullptr);
			running = stop = false;
		}
		for (RenegadeSoundLoad **list : { &first, &finished }) {
			while (RenegadeSoundLoad *load = *list) {
				*list = load->next;
				load->next = nullptr;
				load->queued = load->wanted = load->answered = false;
				load->Drop_Result(); // a voice may still hold the load and ask again
				Release_Sound_Load(load);
			}
		}
		last = nullptr;
		arrived.store(false, std::memory_order_relaxed);
		asked.clear(); // a scan that was cut off starts again when it is needed
	}

	// Queues the load to be read, and to be decoded when a voice needs it.
	void Queue(RenegadeSoundLoad *load, bool decode)
	{
		pthread_mutex_lock(&guard);
		if (!load->answered) {
			load->wanted |= decode;
			if (!load->queued) {
				load->queued = true;
				load->next = nullptr;
				load->references.fetch_add(1U, std::memory_order_relaxed);
				(last != nullptr ? last->next : first) = load;
				last = load;
				pthread_cond_signal(&work);
			}
		}
		pthread_mutex_unlock(&guard);
	}

	bool Arrived() const { return arrived.load(std::memory_order_acquire); }

	// The finished loads, oldest first, each with a reference. The caller takes
	// the result out and then calls Taken.
	RenegadeSoundLoad *Take_Arrived()
	{
		pthread_mutex_lock(&guard);
		RenegadeSoundLoad *list = finished, *ordered = nullptr;
		finished = nullptr;
		arrived.store(false, std::memory_order_relaxed);
		pthread_mutex_unlock(&guard);
		while (list != nullptr) {
			RenegadeSoundLoad *const following = list->next;
			list->next = ordered;
			ordered = list;
			list = following;
		}
		return ordered;
	}
	void Taken(RenegadeSoundLoad *load)
	{
		pthread_mutex_lock(&guard);
		load->answered = false;
		pthread_mutex_unlock(&guard);
	}

	void Open_Index(const char *file)
	{
		pthread_mutex_lock(&guard);
		index_file = file;
		index_unread = true;
		pthread_cond_signal(&work);
		pthread_mutex_unlock(&guard);
	}
	void Add_Archive(const char *path)
	{
		pthread_mutex_lock(&guard);
		bool known = false;
		for (const std::string &other : asked) known = known || other == path;
		if (!known) {
			asked.push_back(path);
			archives.push_back(path);
			pthread_cond_signal(&work);
		}
		pthread_mutex_unlock(&guard);
	}
	// A closed archive may have another content when it is mounted again.
	void Forget_Archives()
	{
		pthread_mutex_lock(&guard);
		asked.clear();
		pthread_mutex_unlock(&guard);
	}
	bool Find(uint64_t key, uint32_t start, size_t bytes, RenegadeVitaAudio::SoundFacts *facts)
	{
		pthread_mutex_lock(&index_guard);
		const bool found = bytes <= UINT32_MAX && index.Find(key, start, static_cast<uint32_t>(bytes), facts);
		pthread_mutex_unlock(&index_guard);
		return found;
	}

	// While the game plays, a scan leaves the storage to it most of the time.
	void Set_Gentle(bool value) { gentle.store(value, std::memory_order_relaxed); }

	void Count(uint32_t &entries, uint32_t &archives_known, uint32_t &bytes, uint32_t &scanning)
	{
		pthread_mutex_lock(&index_guard);
		entries = static_cast<uint32_t>(index.Count());
		archives_known = static_cast<uint32_t>(index.Archives());
		bytes = static_cast<uint32_t>(index.Bytes());
		pthread_mutex_unlock(&index_guard);
		pthread_mutex_lock(&guard);
		scanning = busy_with_index || index_unread || !archives.empty() ? 1U : 0U;
		pthread_mutex_unlock(&guard);
	}
	std::atomic<uint32_t> reads{0U}, failures{0U};
	std::atomic<uint64_t> bytes_read{0U};

private:
	const Prepare prepare;
	pthread_t thread;
	bool running = false; // provider calls only
	pthread_mutex_t guard = PTHREAD_MUTEX_INITIALIZER;
	pthread_cond_t work = PTHREAD_COND_INITIALIZER; // only the thread waits here
	// All guarded.
	bool stop = false;
	RenegadeSoundLoad *first = nullptr, *last = nullptr;
	RenegadeSoundLoad *finished = nullptr; // newest first
	std::string index_file;
	bool index_unread = false, busy_with_index = false;
	std::vector<std::string> archives, asked;

	std::atomic<bool> arrived{false}, gentle{false};
	pthread_mutex_t index_guard = PTHREAD_MUTEX_INITIALIZER;
	RenegadeVitaAudio::SoundIndex index;

	static void *Run(void *self)
	{
#if defined(__vita__)
		// Beside the game thread, and below the mixer when they share a core.
		(void)sceKernelChangeThreadCpuAffinityMask(SCE_KERNEL_THREAD_ID_SELF, SCE_KERNEL_CPU_MASK_USER_2);
		(void)sceKernelChangeThreadPriority(SCE_KERNEL_THREAD_ID_SELF, 176);
#if defined(__vita__) && RENEGADE_VITA_DEVELOPMENT_CHECKPOINT && !RENEGADE_VITA_M00_DEMO
		Frame_Load_Worker_Ready("sound_loader");
#endif
#endif
		static_cast<RenegadeSoundLoader *>(self)->Work();
		return nullptr;
	}

	void Work()
	{
		RenegadeArchiveReader reader;
		RenegadeSoundScan scan;
		RenegadeVitaAudio::SoundIndex building;
		bool scanning = false, added = false;
		pthread_mutex_lock(&guard);
		while (!stop) {
			if (first != nullptr) {
				Serve(reader);
				continue;
			}
			// Nobody waits for a sound: the index.
			const bool read_file = index_unread;
			const bool more = !read_file && !scanning && !archives.empty();
			if (!read_file && !more && !scanning && !added) {
				busy_with_index = false;
				pthread_cond_wait(&work, &guard);
				continue;
			}
			busy_with_index = true;
			std::string path;
			if (read_file) path = index_file;
			else if (more) {
				path = archives.front();
				archives.erase(archives.begin());
			} else if (!scanning) path = index_file;
			index_unread = false;
			pthread_mutex_unlock(&guard);
			if (read_file) {
				Read_Index(path);
			} else if (more) {
				building = index; // only this thread writes it
				scanning = scan.Begin(reader, path, building);
				if (!scanning) building = RenegadeVitaAudio::SoundIndex();
			} else if (scanning) {
				scanning = scan.Step(reader, building);
				if (!scanning) {
					pthread_mutex_lock(&index_guard);
					std::swap(index, building);
					pthread_mutex_unlock(&index_guard);
					building = RenegadeVitaAudio::SoundIndex();
					added = true;
				} else if (gentle.load(std::memory_order_relaxed)) {
					const timespec pause = { 0, 4000000L };
					nanosleep(&pause, nullptr);
				}
			} else {
				added = false;
				Write_Index(path);
			}
			pthread_mutex_lock(&guard);
		}
		pthread_mutex_unlock(&guard);
	}

	// Guard held, also on return.
	void Serve(RenegadeArchiveReader &reader)
	{
		RenegadeSoundLoad *const load = first;
		first = load->next;
		if (first == nullptr) last = nullptr;
		load->next = nullptr;
		pthread_mutex_unlock(&guard);
		// The last reference is the queue's: the sound was given up.
		const bool given_up = load->references.load(std::memory_order_acquire) == 1U;
		if (!given_up && load->state.load(std::memory_order_acquire) == RenegadeSoundLoad::Expected && load->image) {
			const bool ok = reader.Read(load->archive, load->start, load->image.get(), load->bytes);
			Count_Read(load->bytes, ok);
			load->state.store(ok ? RenegadeSoundLoad::Present : RenegadeSoundLoad::Failed, std::memory_order_release);
		}
		pthread_mutex_lock(&guard);
		load->queued = false;
		if (!load->wanted || given_up) {
			load->wanted = false;
			pthread_mutex_unlock(&guard);
			Release_Sound_Load(load);
			pthread_mutex_lock(&guard);
			return;
		}
		load->wanted = false;
		load->answered = true;
		pthread_mutex_unlock(&guard);
		load->result = load->state.load(std::memory_order_relaxed) == RenegadeSoundLoad::Failed ? nullptr : prepare(*load, reader);
		pthread_mutex_lock(&guard);
		load->next = finished;
		finished = load;
		arrived.store(true, std::memory_order_release);
	}

public:
	void Count_Read(size_t bytes, bool ok)
	{
		reads.fetch_add(1U, std::memory_order_relaxed);
		if (ok) bytes_read.fetch_add(bytes, std::memory_order_relaxed);
		else failures.fetch_add(1U, std::memory_order_relaxed);
	}

private:
	void Read_Index(const std::string &path)
	{
		std::vector<uint8_t> file;
		if (FILE *stream = std::fopen(path.c_str(), "rb")) {
			std::fseek(stream, 0, SEEK_END);
			const long bytes = std::ftell(stream);
			if (bytes > 0 && bytes <= 4L * 1024L * 1024L && std::fseek(stream, 0, SEEK_SET) == 0) {
				file.resize(static_cast<size_t>(bytes));
				if (std::fread(file.data(), 1U, file.size(), stream) != file.size()) file.clear();
			}
			std::fclose(stream);
		}
		RenegadeVitaAudio::SoundIndex read;
		if (file.empty() || !read.Load(file.data(), file.size())) return;
		pthread_mutex_lock(&index_guard);
		std::swap(index, read);
		pthread_mutex_unlock(&index_guard);
	}

	// An interrupted write fails its checksum, and the index is made again.
	void Write_Index(const std::string &path)
	{
		if (path.empty()) return;
		const std::vector<uint8_t> file = index.Save();
		if (FILE *stream = std::fopen(path.c_str(), "wb")) {
			const bool ok = std::fwrite(file.data(), 1U, file.size(), stream) == file.size();
			if (std::fclose(stream) != 0 || !ok) std::remove(path.c_str());
		}
	}
};

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita

#pragma once

// Keeps the small shared files of the game in memory from the start.
//
// The original read "always.dep" before every level: 1524 animations, emitters
// and effects that any mission may need at any moment. This port left them to
// their first use, and a first use waits 3 to 235 ms for the memory card in
// the very frame that needs the file, whatever its size.
//
// One low-priority thread reads these files once, in the order they have in
// their archives, into a block the caller provides. It picks them from the
// player's own archives: everything "always.dep" lists, the model families
// that weapons, pick-ups and effects are built from, the textures those models
// name, and the control texts of the scripted scenes.
//
// Files are known by archive, position and length, so a mission or a loose file
// that replaces one of them is never answered from here. What is not in memory
// takes the usual way to the card. Nothing is evicted.

#if defined(__vita__) && RENEGADE_VITA_DEVELOPMENT_CHECKPOINT && !RENEGADE_VITA_M00_DEMO
#include "../developer/frame_load.h"
#endif
#include <fcntl.h>
#include <pthread.h>
#include <sys/stat.h>
#include <unistd.h>
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>
#if defined(__vita__)
#include <psp2/kernel/threadmgr.h>
#endif

class RenegadeAssetStore {
public:
	static constexpr unsigned MaxArchives = 4U;
	static constexpr unsigned MaxFiles = 4096U;
	// Files this close together come with one read.
	static constexpr uint32_t Gap = 32U * 1024U;
	static constexpr uint32_t ReadBytes = 512U * 1024U;

	struct Statistics {
		unsigned models, textures, texts;
		unsigned left_out;	// no room in the block or in the table
		unsigned failed;	// not readable
		unsigned reads;
		uint32_t bytes;
		uint32_t read_us;	// waiting for the card
		uint32_t elapsed_us;	// from the start to the last file
		unsigned served;	// files handed out from memory
	};

	RenegadeAssetStore() = default;
	RenegadeAssetStore(const RenegadeAssetStore &) = delete;
	RenegadeAssetStore &operator=(const RenegadeAssetStore &) = delete;
	~RenegadeAssetStore()
	{
		stop.store(true);
		if (started) pthread_join(thread, nullptr);
	}

	// The archives in the order in which the game searches them. The block
	// belongs to the caller and has to outlive the store. It may be memory that
	// is slow to read in small pieces.
	bool Start(const char *const *archives, unsigned count, void *memory, size_t size)
	{
		if (started || archives == nullptr || count == 0U || count > MaxArchives ||
			memory == nullptr || size > 0x7fffffffU) return false;
		for (unsigned i = 0U; i < count; ++i) {
			if (archives[i] == nullptr || std::strlen(archives[i]) >= sizeof(paths[i])) return false;
			std::strcpy(paths[i], archives[i]);
		}
		archive_count = count;
		block = static_cast<unsigned char *>(memory);
		capacity = static_cast<uint32_t>(size);
		begin_us = Now_Us();
		if (pthread_create(&thread, nullptr, Run, this) != 0) {
			// The caller can return an unused block to vitaGL immediately.
			block = nullptr;
			capacity = 0;
			archive_count = 0;
			return false;
		}
		started = true;
		return true;
	}

	bool Started() const { return started; }
	// The thread is through, whatever it could read.
	bool Finished() const { return finished.load(std::memory_order_acquire); }
	// Leaves the card to somebody else, for a film.
	void Hold(bool wait) { hold.store(wait, std::memory_order_relaxed); }

	// Any thread, never waits.
	const unsigned char *Find(const char *path, int start, int length) const
	{
		if (path == nullptr || start <= 0 || length <= 0) return nullptr;
		for (unsigned at = Slot(static_cast<uint32_t>(start)); ; at = (at + 1U) % Slots) {
			const uint32_t index = table[at].load(std::memory_order_acquire);
			if (index == 0U) return nullptr;
			const File &file = files[index - 1U];
			if (file.start != static_cast<uint32_t>(start) ||
				file.length != static_cast<uint32_t>(length) ||
				std::strcmp(paths[file.archive], path) != 0) continue;
			served.fetch_add(1U, std::memory_order_relaxed);
			return block + file.offset;
		}
	}

	// What any level can need without notice: the names in "always.dep" and the
	// small families the original read in the middle of play. After Finished.
	template <typename Visitor> void For_Each_Listed(Visitor visit) const
	{
		if (!Finished()) return;
		for (size_t at = 0U; at < listed.size(); at += std::strlen(&listed[at]) + 1U)
			if (!visit(&listed[at])) return;
	}

	Statistics Get_Statistics() const
	{
		Statistics result = {};
		result.models = kinds[Model].load(std::memory_order_relaxed);
		result.textures = kinds[Texture].load(std::memory_order_relaxed);
		result.texts = kinds[Text].load(std::memory_order_relaxed);
		result.left_out = left_out.load(std::memory_order_relaxed);
		result.failed = failed.load(std::memory_order_relaxed);
		result.reads = reads.load(std::memory_order_relaxed);
		result.bytes = used.load(std::memory_order_relaxed);
		result.read_us = read_us.load(std::memory_order_relaxed);
		result.elapsed_us = elapsed_us.load(std::memory_order_relaxed);
		result.served = served.load(std::memory_order_relaxed);
		return result;
	}

	// The families of shared models that play can need without notice. Soldiers,
	// vehicles and buildings are missing on purpose: they are large, and the
	// level says which ones it uses.
	static bool Is_Shared_Model(const char *name)
	{
		static const char *const families[] = {
			"h_",			// movements of people
			"f_", "w_", "mz_",	// weapons in the hand, their hands, their flashes
			"p_",			// what can be picked up
			"e_", "ag_", "x",	// sparks, smoke, explosions, scripted effects
			"c_ag_", "v_ag", "vxag",	// what belongs to people and vehicles
			"s_",			// skeletons
			"exp", "gen", "c4", "emit", "tracer", "shell", "bulletshell", "grnshl",
			"rocket", "shatter", "stealth", "stl_", "obl_powerup",
			"c_visceroid",		// the one soldier that comes without notice
		};
		return Starts_With_Any(name, families, sizeof(families) / sizeof(families[0]));
	}

	// Weapons in the hand and on the back, their hands and flashes, pick-ups that
	// soldiers drop, what a called ion cannon shows, and the visceroid that a
	// victim of Tiberium turns into. "always.dep" has the movements of the
	// weapons, not the weapons: each was read, 45 to 120 KB, when first drawn.
	static bool Is_Met_Anywhere(const char *name)
	{
		static const char *const families[] = { "f_", "w_", "p_", "mz_", "xg_ionc", "xg_ag_ionc", "c_visceroid" };
		return Starts_With_Any(name, families, sizeof(families) / sizeof(families[0]));
	}

	// The scripted scenes, the curves of breaking glass, and the texts' style
	// that the pause menu asks for: read whole, once in a while, in play.
	static bool Is_Text(const char *name)
	{
		static const char *const style[] = { "stylemgr.ini" };
		return Ends_With(name, ".txt") || Ends_With(name, ".tbl") || Starts_With_Any(name, style, 1U);
	}

	// As the archives have it: CRC-32 over the name in capitals.
	static uint32_t Name_Crc(const char *name, size_t length)
	{
		uint32_t crc = 0xffffffffU;
		for (size_t i = 0U; i < length; ++i) crc = Add_Crc(crc, name[i]);
		return ~crc;
	}

private:
	enum Kind : unsigned char { Model, Texture, Text, Kinds };
	static constexpr unsigned Slots = 8192U;	// twice the files at least
	struct File { uint32_t start, length, offset; unsigned char archive; };
	struct Entry { uint32_t crc, start, length; };
	struct Wanted { uint32_t start, length; unsigned char archive; Kind kind; };
	struct Directory { std::vector<Entry> entries; std::vector<char> names; };	// only names of interest
	struct Picture { uint32_t dds, tga; };	// the two names it can have

	char paths[MaxArchives][1024] = {};
	unsigned archive_count = 0U;
	unsigned char *block = nullptr;
	uint32_t capacity = 0U;
	pthread_t thread = {};
	bool started = false;
	uint64_t begin_us = 0U;
	std::atomic<bool> stop{false}, hold{false}, finished{false};

	// Written by the thread. A place in the table is filled last.
	File files[MaxFiles] = {};
	std::atomic<uint32_t> table[Slots] = {};
	unsigned file_count = 0U;
	std::vector<char> listed;
	std::atomic<uint32_t> kinds[Kinds] = {};
	std::atomic<uint32_t> left_out{0U}, failed{0U}, reads{0U}, used{0U}, read_us{0U}, elapsed_us{0U};
	mutable std::atomic<uint32_t> served{0U};

	static uint64_t Now_Us()
	{
		return static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::microseconds>(
			std::chrono::steady_clock::now().time_since_epoch()).count());
	}
	static char Lower(char c) { return c >= 'A' && c <= 'Z' ? static_cast<char>(c + 32) : c; }
	static uint32_t Add_Crc(uint32_t crc, char c)
	{
		crc ^= static_cast<unsigned char>(c >= 'a' && c <= 'z' ? c - 32 : c);
		for (int bit = 0; bit < 8; ++bit) crc = (crc >> 1U) ^ (0xEDB88320U & (0U - (crc & 1U)));
		return crc;
	}
	static bool Starts_With_Any(const char *name, const char *const *beginnings, size_t count)
	{
		for (size_t i = 0U; i < count; ++i) {
			size_t at = 0U;
			while (beginnings[i][at] != 0 && Lower(name[at]) == beginnings[i][at]) ++at;
			if (beginnings[i][at] == 0) return true;
		}
		return false;
	}
	static unsigned Slot(uint32_t start) { return (start * 2654435761U) >> 19U; }
	static uint32_t Long(const unsigned char *at)
	{
		return at[0] | uint32_t(at[1]) << 8U | uint32_t(at[2]) << 16U | uint32_t(at[3]) << 24U;
	}
	static bool Ends_With(const char *name, const char *ending)
	{
		const size_t length = std::strlen(name), tail = std::strlen(ending);
		if (length <= tail) return false;
		for (size_t i = 0U; i < tail; ++i)
			if (Lower(name[length - tail + i]) != ending[i]) return false;
		return true;
	}

	// An open archive of this thread. The console invalidates open files when
	// it sleeps, so a failed read opens the archive once more.
	class Reader {
	public:
		explicit Reader(RenegadeAssetStore &owner) : store(owner) {}
		~Reader() { if (handle >= 0) close(handle); }
		bool Select(unsigned next)
		{
			if (handle >= 0 && archive == next) return true;
			if (handle >= 0) close(handle);
			archive = next;
			handle = open(store.paths[next], O_RDONLY);
			return handle >= 0;
		}
		uint32_t Size()
		{
			const off_t size = lseek(handle, 0, SEEK_END);
			return size > 0 && size <= 0x7fffffff ? static_cast<uint32_t>(size) : 0U;
		}
		bool Read(void *buffer, uint32_t length, uint32_t start)
		{
			const uint64_t before = Now_Us();
			bool ok = Fetch(buffer, length, start);
			if (!ok) {
				if (handle >= 0) close(handle);
				handle = open(store.paths[archive], O_RDONLY);
				ok = Fetch(buffer, length, start);
			}
			store.reads.fetch_add(1U, std::memory_order_relaxed);
			store.read_us.fetch_add(static_cast<uint32_t>(Now_Us() - before), std::memory_order_relaxed);
			return ok;
		}
	private:
		bool Fetch(void *buffer, uint32_t length, uint32_t start)
		{
			return handle >= 0 && pread(handle, buffer, length, static_cast<off_t>(start)) ==
				static_cast<ssize_t>(length);
		}
		RenegadeAssetStore &store;
		int handle = -1;
		unsigned archive = 0U;
	};

	static void *Run(void *self)
	{
#if defined(__vita__)
		// Beside the game thread, behind the mixer when they share a core.
		(void)sceKernelChangeThreadCpuAffinityMask(SCE_KERNEL_THREAD_ID_SELF, SCE_KERNEL_CPU_MASK_USER_2);
		(void)sceKernelChangeThreadPriority(SCE_KERNEL_THREAD_ID_SELF, 176);
#if defined(__vita__) && RENEGADE_VITA_DEVELOPMENT_CHECKPOINT && !RENEGADE_VITA_M00_DEMO
		Frame_Load_Worker_Ready("asset_reader");
#endif
#endif
		RenegadeAssetStore &store = *static_cast<RenegadeAssetStore *>(self);
		store.Fill();
		store.elapsed_us.store(static_cast<uint32_t>(Now_Us() - store.begin_us), std::memory_order_relaxed);
		store.finished.store(true, std::memory_order_release);
		return nullptr;
	}

	bool Go_On()
	{
		while (hold.load(std::memory_order_relaxed) && !stop.load(std::memory_order_relaxed)) usleep(20000);
		return !stop.load(std::memory_order_relaxed);
	}

	void Fill()
	{
		Reader reader(*this);
		std::vector<Directory> directories(archive_count);
		for (unsigned i = 0U; i < archive_count && Go_On(); ++i)
			if (reader.Select(i)) Read_Directory(reader, directories[i]);
		Read_List(reader, directories);
		std::vector<Wanted> wanted;
		for (size_t at = 0U; at < listed.size(); at += std::strlen(&listed[at]) + 1U)
			(void)Want(directories, Name_Crc(&listed[at], std::strlen(&listed[at])), Model, wanted);
		for (const Directory &directory : directories) {
			for (size_t at = 0U; at < directory.names.size(); at += std::strlen(&directory.names[at]) + 1U) {
				const char *name = &directory.names[at];
				const bool text = Is_Text(name);
				(void)Want(directories, Name_Crc(name, std::strlen(name)), text ? Text : Model, wanted);
				if (!text && Is_Met_Anywhere(name)) listed.insert(listed.end(), name, name + std::strlen(name) + 1U);
			}
		}
		std::vector<unsigned char> buffer(ReadBytes);
		std::vector<Picture> pictures;
		Load(reader, wanted, buffer, &pictures);
		wanted.clear();
		// The game looks for the compressed picture first.
		for (const Picture &picture : pictures)
			if (!Want(directories, picture.dds, Texture, wanted))
				(void)Want(directories, picture.tga, Texture, wanted);
		Load(reader, wanted, buffer, nullptr);
	}

	// Position, length and name of what an archive holds. An archive that does
	// not look right stays empty, and the game decides what to make of it.
	static void Read_Directory(Reader &reader, Directory &directory)
	{
		unsigned char head[12], count_bytes[4];
		const uint32_t size = reader.Size();
		if (size < sizeof(head) || !reader.Read(head, sizeof(head), 0U) ||
			std::memcmp(head, "MIX1", 4U) != 0) return;
		const uint32_t index = Long(head + 4), names = Long(head + 8);
		if (index > size - 4U || names > size - 4U || !reader.Read(count_bytes, 4U, index)) return;
		const uint32_t count = Long(count_bytes);
		if (count == 0U || count > (size - 4U - index) / 12U) return;
		std::vector<unsigned char> raw(count * 12U);
		if (!reader.Read(raw.data(), count * 12U, index + 4U)) return;
		directory.entries.reserve(count);
		for (uint32_t i = 0U; i < count; ++i) {
			const Entry entry = { Long(&raw[i * 12U]), Long(&raw[i * 12U + 4U]), Long(&raw[i * 12U + 8U]) };
			if (entry.length != 0U && entry.start < size && entry.length <= size - entry.start)
				directory.entries.push_back(entry);
		}
		std::sort(directory.entries.begin(), directory.entries.end(),
			[](const Entry &a, const Entry &b) { return a.crc < b.crc; });
		raw.assign(std::min<uint32_t>(size - names, 4U * 1024U * 1024U), 0U);
		if (!reader.Read(raw.data(), static_cast<uint32_t>(raw.size()), names)) return;
		size_t at = 4U;
		for (uint32_t i = Long(raw.data()); i != 0U && at < raw.size(); --i) {
			const size_t length = raw[at++];
			if (length > raw.size() - at) break;
			const std::string name(reinterpret_cast<const char *>(&raw[at]),
				strnlen(reinterpret_cast<const char *>(&raw[at]), length));
			at += length;
			if (Is_Text(name.c_str()) ||
				(Ends_With(name.c_str(), ".w3d") && Is_Shared_Model(name.c_str())))
				directory.names.insert(directory.names.end(), name.c_str(), name.c_str() + name.size() + 1U);
		}
	}

	// "always.dep": one chunk with a small chunk for each name.
	void Read_List(Reader &reader, const std::vector<Directory> &directories)
	{
		std::vector<Wanted> found;
		if (!Want(directories, Name_Crc("ALWAYS.DEP", 10U), Text, found) || found[0].length < 8U) return;
		std::vector<unsigned char> raw(found[0].length);
		if (!reader.Select(found[0].archive) ||
			!reader.Read(raw.data(), found[0].length, found[0].start) || Long(raw.data()) != 0x04020527U) return;
		const size_t end = std::min<size_t>(raw.size(), 8U + (Long(&raw[4]) & 0x7fffffffU));
		for (size_t at = 8U; at + 2U <= end;) {
			const unsigned id = raw[at], length = raw[at + 1U];
			at += 2U;
			if (length > end - at) break;
			const char *name = reinterpret_cast<const char *>(&raw[at]);
			const size_t letters = strnlen(name, length);
			if (id == 1U && letters != 0U) {
				listed.insert(listed.end(), name, name + letters);
				listed.push_back(0);
			}
			at += length;
		}
	}

	static bool Want(const std::vector<Directory> &directories, uint32_t crc, Kind kind,
		std::vector<Wanted> &wanted)
	{
		for (size_t i = 0U; i < directories.size(); ++i) {
			const std::vector<Entry> &entries = directories[i].entries;
			const auto entry = std::lower_bound(entries.begin(), entries.end(), crc,
				[](const Entry &a, uint32_t b) { return a.crc < b; });
			if (entry == entries.end() || entry->crc != crc) continue;
			wanted.push_back({ entry->start, entry->length, static_cast<unsigned char>(i), kind });
			return true;
		}
		return false;
	}

	void Load(Reader &reader, std::vector<Wanted> &wanted, std::vector<unsigned char> &buffer,
		std::vector<Picture> *pictures)
	{
		std::sort(wanted.begin(), wanted.end(), [](const Wanted &a, const Wanted &b) {
			return a.archive != b.archive ? a.archive < b.archive : a.start < b.start;
		});
		wanted.erase(std::unique(wanted.begin(), wanted.end(), [](const Wanted &a, const Wanted &b) {
			return a.archive == b.archive && a.start == b.start;
		}), wanted.end());
		for (size_t first = 0U; first < wanted.size() && Go_On();) {
			const Wanted &head = wanted[first];
			size_t last = first + 1U;
			uint32_t end = head.start + head.length;
			while (last < wanted.size() && wanted[last].archive == head.archive &&
				wanted[last].start <= end + Gap &&
				wanted[last].start + wanted[last].length - head.start <= buffer.size()) {
				end = std::max(end, wanted[last].start + wanted[last].length);
				++last;
			}
			if (!reader.Select(head.archive)) {
				failed.fetch_add(static_cast<uint32_t>(last - first), std::memory_order_relaxed);
			} else if (head.length > buffer.size()) {
				Load_Large(reader, head, buffer);
			} else {
				const bool ok = reader.Read(buffer.data(), end - head.start, head.start);
				for (size_t i = first; i < last; ++i) {
					const unsigned char *bytes = &buffer[wanted[i].start - head.start];
					// The end of the archive may be damaged. Try each by itself.
					if (!ok && !reader.Read(&buffer[wanted[i].start - head.start],
						wanted[i].length, wanted[i].start)) {
						failed.fetch_add(1U, std::memory_order_relaxed);
						continue;
					}
					unsigned char *const room = Room(wanted[i]);
					if (room == nullptr) continue;
					std::memcpy(room, bytes, wanted[i].length);
					Publish(wanted[i]);
					if (pictures != nullptr && wanted[i].kind == Model)
						Find_Pictures(bytes, wanted[i].length, *pictures);
				}
			}
			first = last;
		}
	}

	void Load_Large(Reader &reader, const Wanted &file, std::vector<unsigned char> &buffer)
	{
		unsigned char *const room = Room(file);
		if (room == nullptr) return;
		for (uint32_t done = 0U; done < file.length;) {
			const uint32_t part = std::min<uint32_t>(file.length - done, static_cast<uint32_t>(buffer.size()));
			if (!Go_On() || !reader.Read(buffer.data(), part, file.start + done)) {
				failed.fetch_add(1U, std::memory_order_relaxed);
				return;
			}
			std::memcpy(room + done, buffer.data(), part);
			done += part;
		}
		Publish(file);
	}

	unsigned char *Room(const Wanted &file)
	{
		const uint32_t offset = (used.load(std::memory_order_relaxed) + 15U) & ~15U;
		if (file_count == MaxFiles || offset > capacity || file.length > capacity - offset) {
			left_out.fetch_add(1U, std::memory_order_relaxed);
			return nullptr;
		}
		return block + offset;
	}

	void Publish(const Wanted &file)
	{
		const uint32_t offset = (used.load(std::memory_order_relaxed) + 15U) & ~15U;
		files[file_count] = { file.start, file.length, offset, file.archive };
		used.store(offset + file.length, std::memory_order_relaxed);
		kinds[file.kind].fetch_add(1U, std::memory_order_relaxed);
		unsigned at = Slot(file.start);
		while (table[at].load(std::memory_order_relaxed) != 0U) at = (at + 1U) % Slots;
		table[at].store(++file_count, std::memory_order_release);
	}

	// A model names its pictures in plain text and always as ".tga".
	static void Find_Pictures(const unsigned char *bytes, uint32_t length, std::vector<Picture> &pictures)
	{
		const char *const text = reinterpret_cast<const char *>(bytes);
		for (uint32_t dot = 1U; dot + 4U <= length; ++dot) {
			if (text[dot] != '.' || Lower(text[dot + 1U]) != 't' || Lower(text[dot + 2U]) != 'g' ||
				Lower(text[dot + 3U]) != 'a') continue;
			uint32_t first = dot;
			while (first > 0U && dot - first < 64U && text[first - 1U] >= ' ' && text[first - 1U] <= '~') --first;
			if (first == dot) continue;
			uint32_t crc = 0xffffffffU;
			for (uint32_t i = first; i <= dot; ++i) crc = Add_Crc(crc, text[i]);
			const auto ending = [crc](const char *letters) {
				uint32_t all = crc;
				while (*letters != 0) all = Add_Crc(all, *letters++);
				return ~all;
			};
			const Picture picture = { ending("DDS"), ending("TGA") };
			const auto same = [&picture](const Picture &known) { return known.dds == picture.dds; };
			if (std::find_if(pictures.begin(), pictures.end(), same) == pictures.end())
				pictures.push_back(picture);
		}
	}
};

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita

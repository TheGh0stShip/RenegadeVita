#pragma once

// Reads members of the retail archives for one background thread. The thread
// opens an archive itself, once, and keeps it open. It shares no handle and no
// file position with the game thread: a handle on loan to a thread made the
// game thread open Always.dat again, up to 200 ms while the storage was busy.

#include <cstddef>
#include <cstdint>
#include <cerrno>
#include <fcntl.h>
#include <string>
#include <sys/types.h>
#include <time.h>
#include <unistd.h>
#if defined(__vita__) && defined(RENEGADE_VITA_FRAME_PROFILE) && RENEGADE_VITA_DEVELOPMENT_CHECKPOINT
#include "renegade_io_activity.h"
#endif

class RenegadeArchiveReader {
public:
	RenegadeArchiveReader() = default;
	RenegadeArchiveReader(const RenegadeArchiveReader &) = delete;
	RenegadeArchiveReader &operator=(const RenegadeArchiveReader &) = delete;
	~RenegadeArchiveReader() { Close(); }

	// Every byte, or false. The storage can refuse a read for a moment, for
	// example around a suspend, and then the handle may be gone too.
	bool Read(const char *path, uint32_t start, void *to, size_t bytes)
	{
		for (unsigned attempt = 0U; attempt < kAttempts; ++attempt) {
			if (attempt != 0U) {
				Forget(path);
				const timespec pause = { 0, 20000000L };
				nanosleep(&pause, nullptr);
			}
			const int fd = Handle(path);
			if (fd >= 0 && Read_All(fd, start, static_cast<unsigned char *>(to), bytes)) return true;
		}
		return false;
	}

	// Size of the archive, or 0.
	uint32_t Size(const char *path)
	{
		const int fd = Handle(path);
		const off_t end = fd >= 0 ? lseek(fd, 0, SEEK_END) : -1;
		return end > 0 && static_cast<uint64_t>(end) <= UINT32_MAX ? static_cast<uint32_t>(end) : 0U;
	}

	void Close()
	{
		for (Slot &slot : slots) Free(slot);
	}

private:
	static constexpr unsigned kAttempts = 3U;
	struct Slot {
		int fd = -1;
		unsigned used = 0U;
		std::string path;
	};
	Slot slots[4]; // always.dat, always2.dat, always3.dat and the level
	unsigned clock = 0U;

	static void Free(Slot &slot)
	{
		if (slot.fd >= 0) close(slot.fd);
		slot.fd = -1;
	}

	void Forget(const char *path)
	{
		for (Slot &slot : slots) if (slot.fd >= 0 && slot.path == path) Free(slot);
	}

	int Handle(const char *path)
	{
		Slot *oldest = &slots[0];
		for (Slot &slot : slots) {
			if (slot.fd >= 0 && slot.path == path) {
				slot.used = ++clock;
				return slot.fd;
			}
			if (oldest->fd >= 0 && (slot.fd < 0 || slot.used < oldest->used)) oldest = &slot;
		}
		Free(*oldest);
		oldest->fd = open(path, O_RDONLY);
		oldest->path = path;
		oldest->used = ++clock;
		return oldest->fd;
	}

	static bool Read_All(int fd, uint32_t start, unsigned char *to, size_t bytes)
	{
#if defined(__vita__) && defined(RENEGADE_VITA_FRAME_PROFILE) && RENEGADE_VITA_DEVELOPMENT_CHECKPOINT
		RenegadeIOActivity activity(RenegadeIO::Worker, static_cast<uint32_t>(bytes));
#endif
		for (size_t done = 0U; done < bytes;) {
			const ssize_t got = pread(fd, to + done, bytes - done, static_cast<off_t>(start) + static_cast<off_t>(done));
			if (got > 0) done += static_cast<size_t>(got);
			else if (got == 0 || errno != EINTR) return false;
		}
		return true;
	}
};

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita

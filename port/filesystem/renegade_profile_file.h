#pragma once

#include <errno.h>
#include <stdio.h>
#include <sys/stat.h>

// The file factory owns Vita's non-replacing rename and rollback.
bool Renegade_Replace_File(const char *source, const char *destination);
bool Renegade_Recover_Interrupted_Replace(const char *destination);
#ifdef __vita__
#define RENEGADE_STORE_REPLACE(source, destination) Renegade_Replace_File(source, destination)
#define RENEGADE_STORE_RECOVER(destination) ((void)Renegade_Recover_Interrupted_Replace(destination))
#else
#define RENEGADE_STORE_REPLACE(source, destination) (rename(source, destination) == 0)
#define RENEGADE_STORE_RECOVER(destination) ((void)0)
#endif

namespace RenegadeProfileFile {
// Configuration runs on the lifecycle thread before the profile is writable.
// Success with no stream means both names were positively observed missing.
class Reader {
	char previous[1024 + sizeof(".previous")] = {};
public:
	bool Open(const char *path, FILE *&file)
	{
		file = nullptr;
		const int length = snprintf(previous, sizeof(previous), "%s.previous", path);
		if (length <= 0 || length >= static_cast<int>(sizeof(previous))) {
			errno = ENAMETOOLONG;
			return false;
		}
		struct stat info;
		if (lstat(path, &info) != 0) {
			if (errno != ENOENT) return false;
			if (lstat(previous, &info) != 0) return errno == ENOENT;
			if (!S_ISREG(info.st_mode)) { errno = EINVAL; return false; }
			errno = 0;
#ifdef __vita__
			const bool restored = Renegade_Recover_Interrupted_Replace(path);
#else
			const bool restored = rename(previous, path) == 0;
#endif
			if (!restored) {
				// Native sceIoRename can fail without supplying a POSIX errno.
				if (!errno || errno == ENOENT) errno = EIO;
				return false;
			}
		} else if (!S_ISREG(info.st_mode)) {
			errno = EINVAL;
			return false;
		}
		file = fopen(path, "rb");
		return file != nullptr;
	}

	// The primary reached its destination but cleanup was interrupted.
	// Preserve the backup until parsing and closing the primary both succeed.
	void Validated() const
	{
		struct stat info;
		if (!lstat(previous, &info) && S_ISREG(info.st_mode)) remove(previous);
	}
};
} // namespace RenegadeProfileFile

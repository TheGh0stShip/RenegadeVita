#pragma once

#include "ffactorylist.h"
#include "mixfile.h"
#include "chunkio.h"
#include "renegade_find_files.h"
#include <memory>
#include <stdio.h>
#include <string>
#include <strings.h>
#include <vector>

// The native session binds the writing factory to the same rooted factory
// used to open Data archives. Probe a private index without registering it
// or changing the lookup order of the suspended game.
inline bool Renegade_Retail_Archive_Available(const char *archive)
{
	if (!_TheWritingFileFactory || !archive || strpbrk(archive, "/\\:")) return false;
	const size_t length = strlen(archive);
	if (length <= 4 || strcasecmp(archive + length - 4, ".mix")) return false;
	char path[112];
	const int written = snprintf(path, sizeof(path), "Data\\%s", archive);
	if (written <= 0 || static_cast<size_t>(written) >= sizeof(path)) return false;
	MixFileFactoryClass probe(path, _TheWritingFileFactory);
	if (!probe.Is_Valid()) return false;
	// A valid MIX can still contain another mission. A player save
	// supplies the dynamic state, but Load_Level still needs this LSD.
	char level[sizeof(path)];
	memcpy(level, archive, length - 4);
	memcpy(level + length - 4, ".lsd", 5);
	FileClass *file = probe.Get_File(level);
	if (!file) return false;
	bool readable = false;
	if (file->Open(FileClass::READ)) {
		ChunkLoadClass chunks(file);
		readable = chunks.Peek_Next_Chunk(NULL, NULL);
	}
	probe.Return_File(file);
	return readable;
}

// Session-scoped counterpart of original Game_Init's data\\*.mix enumeration.
// Declare after the list: remove borrowed/owned entries before either dies.
// The original list remains the lookup/priority owner, including its temp
// factory and SaveGameManager's M09 search start. No payload cache is added.
class RenegadeRetailMixMounts
{
public:
	RenegadeRetailMixMounts(FileFactoryListClass &list, FileFactoryClass &root,
		MixFileFactoryClass &tutorial) : List(list), Root(root), Tutorial(tutorial) {}
	~RenegadeRetailMixMounts()
	{
		Unmount();
	}

	bool Mount()
	{
		if (!Mounted.empty()) return false;
		FailedArchive.clear();
		WIN32_FIND_DATA entry = {};
		HANDLE find = Renegade_Find_First("Data\\*.mix", &entry);
		if (find == INVALID_HANDLE_VALUE) {
			FailedArchive = "Data\\*.mix enumeration";
			return false;
		}
		bool ok = true, tutorial_seen = false;
		do {
			if (entry.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
			char logical[sizeof(entry.cFileName) + 6];
			snprintf(logical, sizeof(logical), "Data\\%s", entry.cFileName);
			MixFileFactoryClass *factory = NULL;
			if (strcasecmp(entry.cFileName, "M00_Tutorial.mix") == 0) {
				factory = &Tutorial;
				tutorial_seen = true;
			} else {
				Owned.emplace_back(new MixFileFactoryClass(logical, &Root));
				factory = Owned.back().get();
			}
			if (!factory->Is_Valid()) {
				FailedArchive = entry.cFileName;
				ok = false;
				break;
			}
			List.Add_FileFactory(factory, entry.cFileName);
			Mounted.push_back(factory);
		} while (Renegade_Find_Next(find, &entry));
		const bool closed = Renegade_Find_Close(find) != 0;
		if (ok && closed && tutorial_seen) return true;
		if (FailedArchive.empty()) FailedArchive = tutorial_seen
			? "Data\\*.mix close" : "M00_Tutorial.mix";
		// A failed startup must not leave a usable-looking partial archive set.
		Unmount();
		return false;
	}

	size_t Count() const { return Mounted.size(); }
	const char *Failed_Archive() const { return FailedArchive.c_str(); }

private:
	void Unmount()
	{
		for (size_t i = 0; i < Mounted.size(); ++i) List.Remove_FileFactory(Mounted[i]);
		Mounted.clear();
		Owned.clear();
	}
	RenegadeRetailMixMounts(const RenegadeRetailMixMounts &) = delete;
	RenegadeRetailMixMounts &operator=(const RenegadeRetailMixMounts &) = delete;
	FileFactoryListClass &List;
	FileFactoryClass &Root;
	MixFileFactoryClass &Tutorial;
	std::vector<std::unique_ptr<MixFileFactoryClass> > Owned;
	std::vector<MixFileFactoryClass *> Mounted;
	std::string FailedArchive;
};

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita

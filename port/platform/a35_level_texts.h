#pragma once
// The control files of a mission's own scripted scenes: at most 54 files and
// 176 KB. Each was read in the frame that starts its scene. The loading screen
// reads them all, and play opens independent read-only cursors. Game thread only.
#include "a35_opening_streams.h"
#include "ffactory.h"
#include "ffactorylist.h"
#include "mixfile.h"
#include "vector.h"
#include "wwstring.h"
#include <cstring>
#include <strings.h>

class A35LevelTexts {
	enum : unsigned { Limit = 24U * 1024U };
	A35OpeningMemberBank<96U, false, Limit, 256U * 1024U> bank;
	static bool Is_Text(const char *name)
	{
		const size_t length = name != NULL ? std::strlen(name) : 0U;
		return length > 4U && strcasecmp(name + length - 4U, ".txt") == 0;
	}
public:
	static A35LevelTexts &Get() { static A35LevelTexts texts; return texts; }
	void Clear() { bank.Clear(); }
	unsigned Bytes() const { return bank.Bytes(); }
	FileClass *Find(const char *name) { return bank.Bytes() != 0U && Is_Text(name) ? bank.Get(name) : NULL; }

	// Files are looked up the way play does it, so a loose file still wins.
	// Returns how many are kept.
	unsigned Prepare(FileFactoryClass &files, FileFactoryClass &root, const char *mission)
	{
		Clear();
		StringClass path;
		path.Format("Data\\%s", mission);
		MixFileFactoryClass archive(path, &root);
		DynamicVectorClass<StringClass> names;
		names.Set_Growth_Step(1000);
		if (!archive.Is_Valid() || !archive.Build_Filename_List(names)) return 0U;
		unsigned kept = 0U;
		for (int i = 0; i < names.Count(); ++i)
			if (Is_Text(names[i]) && bank.Prepare(files, names[i], Limit)) ++kept;
		return kept;
	}
};

// The game's list of file sources, with these texts in front.
class A35FileFactoryList : public FileFactoryListClass {
public:
	FileClass *Get_File(const char *name) override
	{
		if (FileClass *text = A35LevelTexts::Get().Find(name)) return text;
		return FileFactoryListClass::Get_File(name);
	}
};

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita

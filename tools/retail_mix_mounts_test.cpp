// Non-play fixture: real original MIX/list owners with rooted synthetic data.
#include "renegade_retail_mix_mounts.h"
#include "renegade_file_factory.h"
#include "renegade_parsed_lod_files.h"
#include "wwfile.h"
#include <stdlib.h>
#include <initializer_list>
#include <string.h>
#define CHECK(x) do { if (!(x)) { fprintf(stderr, "line %d: %s\n", __LINE__, #x); abort(); } } while (0)

static void Expect(FileFactoryListClass &list, const char *name, const char *expected)
{
	FileClass *file = list.Get_File(name);
	CHECK(file != NULL && file->Open(FileClass::READ));
	char bytes[64] = {};
	const int count = file->Read(bytes, sizeof(bytes) - 1);
	CHECK(count == static_cast<int>(strlen(expected)) && strcmp(bytes, expected) == 0);
	file->Close();
	list.Return_File(file);
}

int main(int argc, char **argv)
{
	CHECK(argc == 3);
	RenegadePathRoots roots = {argv[1], argv[1], argv[1], argv[1]};
	Renegade_Set_Find_Roots(roots);
	RenegadeRootedFileFactoryClass root(roots);
	MixFileFactoryClass tutorial("Data\\M00_Tutorial.mix", &root);
	MixFileFactoryClass global("Data\\Always.dat", &root);
	MixFileFactoryClass temp("Data\\network.dat", &root);
	if (strcmp(argv[2], "valid") == 0) {
		// The mixed archive remains usable, but a bad extent must never
		// turn into a biased view of the whole file or its tail.
		FileFactoryListClass only_temp;
		for (const char *name : {"Data\\header.dat", "Data\\past.dat",
			"Data\\length.dat", "Data\\wide.dat"}) {
			MixFileFactoryClass partial(name, &root);
			if (!partial.Is_Valid()) fprintf(stderr, "invalid fixture %s\n", name);
			CHECK(partial.Is_Valid());
			CHECK(partial.Get_File("broken.txt") == NULL);
			only_temp.Add_Temp_FileFactory(&partial);
			Expect(only_temp, "other.txt", "good");
			CHECK(only_temp.Remove_Temp_FileFactory() == &partial);
		}
		MixFileFactoryClass names("Data\\names.dat", &root);
		DynamicVectorClass<StringClass> values;
		values.Set_Growth_Step(1000);
		int count = -1;
		CHECK(names.Count_Filenames(count) && count == 2503);
		CHECK(names.Build_Filename_List(values) && values.Count() == count);
		CHECK(values.Length() == count);
		for (int i = 0; i < 2502; ++i) {
			char expected[40];
			snprintf(expected, sizeof(expected), "Item-%d.TXT", i % 100);
			CHECK(strcmp(values[i], expected) == 0);
		}
		CHECK(strlen(values[2502]) == 254);
		CHECK(global.Build_Filename_List(values) && values.Count() == count + 1);
		CHECK(strcmp(values[count], "shared.txt") == 0);

		for (const char *name : {"Data\\short.dat", "Data\\zero.dat", "Data\\unterminated.dat",
			"Data\\negative.dat", "Data\\excess.dat"}) {
			MixFileFactoryClass bad(name, &root);
			int stale = 7;
			CHECK(bad.Is_Valid() && !bad.Count_Filenames(stale) && stale == 0);
			CHECK(!bad.Build_Filename_List(values) && values.Count() == count + 1);
			CHECK(strcmp(values[count], "shared.txt") == 0);
		}
		DynamicVectorClass<StringClass> fixed;
		fixed.Set_Growth_Step(0);
		CHECK(!global.Build_Filename_List(fixed) && fixed.Count() == 0);
	}
	FileFactoryListClass list;
	list.Add_FileFactory(&root, "");
	list.Add_FileFactory(&global, "Always.dat");
	{
		RenegadeRetailMixMounts mounts(list, root, tutorial);
		if (strcmp(argv[2], "reference") == 0) {
			CHECK(mounts.Mount());
			CHECK(mounts.Count() > 4);
			FileClass *file = list.Get_File("lv8_hbag.dds");
			CHECK(file != NULL && file->Open(FileClass::READ));
			char magic[4] = {};
			CHECK(file->Read(magic, 4) == 4 && memcmp(magic, "DDS ", 4) == 0);
			file->Close();
			list.Return_File(file);
			printf("read-only reference: %u MIX archives; cross-mission DDS header PASS\n",
				static_cast<unsigned>(mounts.Count()));
			return 0;
		}
		if (strcmp(argv[2], "valid") != 0) {
			CHECK(!mounts.Mount());
			CHECK(mounts.Count() == 0);
			CHECK(mounts.Failed_Archive()[0] != '\0');
			if (strcmp(argv[2], "invalid") == 0)
				CHECK(strcmp(mounts.Failed_Archive(), "broken.mix") == 0);
			Expect(list, "shared.txt", "global");
			FileClass *absent = list.Get_File("cross_mission.txt");
			CHECK(absent != NULL && !absent->Is_Available());
			list.Return_File(absent);
			CHECK(!mounts.Mount()); // retry fails cleanly without a partial list
			CHECK(mounts.Count() == 0);
		} else {
			CHECK(mounts.Mount());
			CHECK(mounts.Count() == 4); // directory and nested MIX are excluded
			CHECK(!mounts.Mount());
			Expect(list, "tutorial.txt", "tutorial");
			Expect(list, "cross_mission.txt", "other mission");
			Expect(list, "shared.txt", "global");
			auto &files = RenegadeParsedLodFiles::Get();
			const auto remember = [&] {
				files.Remember(&root, &list, "RIG_L1.w3d");
				CHECK(files.Has(&root, &list, "RIG_L1.w3d"));
			};
			const auto invalidated = [&] { CHECK(!files.Has(&root, &list, "RIG_L1.w3d")); };
			remember();
			list.Set_Search_Start("m09.MIX");
			invalidated();
			Expect(list, "shared.txt", "m09");
			remember();
			list.Add_Temp_FileFactory(&temp);
			invalidated();
			Expect(list, "shared.txt", "network");
			remember();
			CHECK(list.Remove_Temp_FileFactory() == &temp);
			invalidated();
			Expect(list, "shared.txt", "m09");
			remember();
			list.Reset_Search_Start();
			invalidated();
			Expect(list, "shared.txt", "global");
			// Existing selected-map/round ownership is a separate original index.
			MixFileFactoryClass selected("Data\\M09.mix", &root);
			remember();
			list.Add_FileFactory(&selected, "M09.mix");
			invalidated();
			list.Set_Search_Start("M09.mix");
			Expect(list, "shared.txt", "m09");
			remember();
			list.Remove_FileFactory(&selected);
			invalidated();
			list.Set_Search_Start("M09.mix");
			Expect(list, "shared.txt", "m09");
		}
	}
	// Mounts must detach before their original factories are destroyed.
	Expect(list, "shared.txt", "global");
	FileClass *missing = list.Get_File("cross_mission.txt");
	CHECK(missing != NULL && !missing->Is_Available());
	list.Return_File(missing);
	puts("retail MIX mounts PASS");
}

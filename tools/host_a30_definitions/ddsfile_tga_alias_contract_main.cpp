#include "ddsfile.h"
#include "ffactory.h"
#include "formconv.h"
#include "wwfile.h"

#include <algorithm>
#include <cstring>
#include <new>
#include <stdio.h>
#include <string>
#include <utility>
#include <vector>

static unsigned g_opens = 0, g_reads = 0;
static int g_longest_read = 0x7fffffff;	// a storage that delivers less than asked

// Reject one allocation to exercise the whole-file fallback, or all of
// them to exercise exhaustion even when the smaller reads are attempted.
static bool g_refuse_memory = false;
static int g_refuse_after = -1;
void *operator new[](size_t size, const std::nothrow_t &) noexcept
{
	if (g_refuse_memory || (g_refuse_after >= 0 && g_refuse_after-- == 0)) return NULL;
	return ::operator new[](size);
}

class MemoryFileClass : public FileClass
{
public:
	MemoryFileClass(const char *filename, const std::vector<unsigned char> &bytes, bool available) :
		name_(filename != NULL ? filename : ""),
		bytes_(bytes),
		available_(available),
		open_(false),
		position_(0)
	{
	}

	char const *File_Name(void) const override { return name_.c_str(); }
	char const *Set_Name(char const *filename) override
	{
		name_ = filename != NULL ? filename : "";
		return name_.c_str();
	}
	int Create(void) override { return 0; }
	int Delete(void) override { return 0; }
	bool Is_Available(int forced = false) override
	{
		(void)forced;
		return available_;
	}
	bool Is_Open(void) const override { return open_; }
	int Open(char const *filename, int rights = READ) override
	{
		Set_Name(filename);
		return Open(rights);
	}
	int Open(int rights = READ) override
	{
		(void)rights;
		if (!available_) return 0;
		open_ = true;
		position_ = 0;
		++g_opens;
		return 1;
	}
	int Read(void *buffer, int size) override
	{
		if (!open_ || buffer == NULL || size <= 0) return 0;
		++g_reads;
		size = std::min(size, g_longest_read);
		const int remaining = static_cast<int>(bytes_.size() - std::min(position_, bytes_.size()));
		const int count = std::min(size, remaining);
		if (count > 0) {
			std::memcpy(buffer, bytes_.data() + position_, static_cast<size_t>(count));
			position_ += static_cast<size_t>(count);
		}
		return count;
	}
	int Seek(int pos, int dir = SEEK_CUR) override
	{
		long long base = 0;
		if (dir == SEEK_CUR) {
			base = static_cast<long long>(position_);
		} else if (dir == SEEK_END) {
			base = static_cast<long long>(bytes_.size());
		}
		long long next = base + static_cast<long long>(pos);
		if (next < 0) next = 0;
		if (next > static_cast<long long>(bytes_.size())) next = static_cast<long long>(bytes_.size());
		position_ = static_cast<size_t>(next);
		return static_cast<int>(position_);
	}
	int Size(void) override { return static_cast<int>(bytes_.size()); }
	int Write(void const *buffer, int size) override
	{
		(void)buffer;
		(void)size;
		return 0;
	}
	void Close(void) override { open_ = false; }
	unsigned long Get_Date_Time(void) override { return 0x4a350049UL; }
	void Error(int error, int canretry = false, char const *filename = NULL) override
	{
		(void)error;
		(void)canretry;
		(void)filename;
	}
	void Bias(int start, int length = -1) override
	{
		(void)start;
		(void)length;
	}

private:
	std::string name_;
	std::vector<unsigned char> bytes_;
	bool available_;
	bool open_;
	size_t position_;
};

class CapturingDDSFactory : public FileFactoryClass
{
public:
	explicit CapturingDDSFactory(std::vector<unsigned char> dds_bytes) :
		dds_bytes_(std::move(dds_bytes)),
		request_count_(0)
	{
	}

	FileClass *Get_File(char const *filename) override
	{
		last_request_ = filename != NULL ? filename : "";
		++request_count_;
		return new MemoryFileClass(filename, dds_bytes_, last_request_ == "l02_mnt02.dds");
	}

	void Return_File(FileClass *file) override
	{
		delete file;
	}

	const std::string &Last_Request(void) const { return last_request_; }
	unsigned Request_Count(void) const { return request_count_; }

private:
	std::vector<unsigned char> dds_bytes_;
	std::string last_request_;
	unsigned request_count_;
};

static std::vector<unsigned char> Make_DXT1_DDS()
{
	// Encode the on-disk format independently of the production structure.
	// A fixture using sizeof(desc) concealed its pointer-width ABI defect.
	std::vector<unsigned char> bytes(128, 0);
	auto word = [&bytes](size_t offset, unsigned value) {
		for (unsigned i = 0; i < 4; ++i) bytes[offset + i] = (value >> (i * 8)) & 255;
	};
	std::memcpy(bytes.data(), "DDS ", 4);
	word(4, 124);
	word(8, 0x00081007); // caps, dimensions, pixel format, linear size
	word(12, 4);
	word(16, 4);
	word(20, 8);
	word(28, 1);
	word(76, 32);
	word(80, 4); // DDPF_FOURCC
	std::memcpy(bytes.data() + 84, "DXT1", 4);
	word(108, 0x1000); // DDSCAPS_TEXTURE

	const unsigned char block[8] = {0x00, 0xf8, 0xe0, 0x07, 0x44, 0x44, 0x44, 0x44};
	bytes.insert(bytes.end(), block, block + sizeof(block));
	return bytes;
}

// 64x32, five levels, every byte of the data different from its neighbours.
static std::vector<unsigned char> Make_Mipmapped_DDS()
{
	std::vector<unsigned char> bytes = Make_DXT1_DDS();
	bytes.resize(128);
	bytes[12] = 32;
	bytes[16] = 64;
	bytes[28] = 5;
	unsigned size = (64 / 4) * (32 / 4) * 8;
	unsigned total = 0;
	for (unsigned level = 0; level < 5; ++level) {
		total += size;
		if (size > 16) size /= 4;
	}
	for (unsigned index = 0; index < total; ++index)
		bytes.push_back(static_cast<unsigned char>(index * 37U + (index >> 8)));
	return bytes;
}

struct Loaded {
	bool available, loaded;
	std::vector<std::vector<unsigned char> > levels;
	unsigned width, height, opens, reads;
	bool operator==(const Loaded &other) const
	{
		return available == other.available && loaded == other.loaded && levels == other.levels &&
			width == other.width && height == other.height;
	}
};

static Loaded Read_DDS(const std::vector<unsigned char> &bytes, unsigned reduction, bool whole_file)
{
	CapturingDDSFactory factory(bytes);
	_TheFileFactory = &factory;
	g_opens = g_reads = 0;
	Loaded result = {};
	{
		DDSFileClass dds("l02_mnt02.tga", reduction, whole_file);
		result.available = dds.Is_Available();
		result.loaded = result.available && dds.Load();
		if (result.available) {
			result.width = dds.Get_Full_Width();
			result.height = dds.Get_Full_Height();
		}
		// Only levels the file holds; a short one is judged by its size.
		size_t held = bytes.size() - std::min<size_t>(bytes.size(), 128);
		for (unsigned level = 0; result.loaded && level < dds.Get_Mip_Level_Count(); ++level) {
			const unsigned char *data = dds.Get_Memory_Pointer(level);
			const unsigned size = dds.Get_Level_Size(level);
			if (reduction != 0 || size > held) break;
			held -= size;
			result.levels.push_back(std::vector<unsigned char>(data, data + size));
		}
		if (reduction != 0 && result.loaded)
			result.levels.push_back(std::vector<unsigned char>(dds.Get_Memory_Pointer(0),
				dds.Get_Memory_Pointer(0) + dds.Get_Level_Size(0)));
	}
	result.opens = g_opens;
	result.reads = g_reads;
	return result;
}

static bool Check(bool value, const char *label, unsigned &checks)
{
	++checks;
	if (!value) fprintf(stderr, "FAIL: %s\n", label);
	return value;
}

int main()
{
	unsigned checks = 0;
	unsigned failures = 0;
	CapturingDDSFactory factory(Make_DXT1_DDS());
	FileFactoryClass *previous_factory = _TheFileFactory;
	_TheFileFactory = &factory;

	DDSFileClass dds("l02_mnt02.tga", 0);
	failures += !Check(factory.Last_Request() == "l02_mnt02.dds", "DDSFileClass maps tga request to dds factory lookup", checks);
	failures += !Check(factory.Request_Count() == 1, "constructor performs one factory lookup", checks);
	const bool available = dds.Is_Available();
	failures += !Check(available, "minimal DXT1 DDS header is accepted", checks);
	failures += !Check(dds.Get_Full_Width() == 4 && dds.Get_Full_Height() == 4, "DDS dimensions retained", checks);
	failures += !Check(dds.Get_Mip_Level_Count() == 1, "single mip level retained", checks);
	failures += !Check(dds.Get_Format() == WW3D_FORMAT_DXT1, "D3DFMT_DXT1 maps to WW3D_FORMAT_DXT1", checks);
	const D3DFORMAT dx8_format = WW3DFormat_To_D3DFormat(dds.Get_Format());
	failures += !Check(dx8_format == D3DFMT_DXT1, "DDS WW3D format maps back to D3DFMT_DXT1 metadata", checks);
	failures += !Check(D3DFormat_To_WW3DFormat(dx8_format) == dds.Get_Format(), "DDS DX8 metadata round-trips to WW3D format", checks);
	const bool loaded = available && dds.Load();
	failures += !Check(loaded, "DDS payload load succeeds through same dds filename", checks);
	failures += !Check(factory.Last_Request() == "l02_mnt02.dds" && factory.Request_Count() == 2, "Load reuses dds factory lookup", checks);
	failures += !Check(loaded && dds.Get_Memory_Pointer(0) != NULL && dds.Get_Level_Size(0) == 8, "DXT1 block payload is resident", checks);

	// A caller that loads the surfaces in any case reads the file once.
	const std::vector<unsigned char> chain = Make_Mipmapped_DDS();
	for (unsigned reduction = 0; reduction < 3; ++reduction) {
		const Loaded two = Read_DDS(chain, reduction, false), one = Read_DDS(chain, reduction, true);
		failures += !Check(two.loaded && !two.levels.empty(), "mipmapped DDS loads with two accesses", checks);
		failures += !Check(one == two, "one access gives the same levels", checks);
		failures += !Check(two.opens == 2 && two.reads == 3, "former way: two opens, three reads", checks);
		failures += !Check(one.opens == 1 && one.reads == 1, "whole file: one open, one read", checks);
	}
	// Files that end early, from no header at all to a missing last level.
	for (size_t size : {size_t(0), size_t(3), size_t(100), size_t(127), size_t(128), size_t(700), chain.size() - 1}) {
		const std::vector<unsigned char> cut(chain.begin(), chain.begin() + size);
		failures += !Check(Read_DDS(cut, 0, true) == Read_DDS(cut, 0, false),
			"a file that ends early is judged alike", checks);
	}
	// The one large read fails, the small ones of the former way work.
	g_longest_read = static_cast<int>(chain.size()) - 100;
	const Loaded again = Read_DDS(chain, 0, true);
	g_longest_read = 0x7fffffff;
	failures += !Check(again == Read_DDS(chain, 0, false) && again.opens == 2, "a short read goes the former way", checks);

	g_refuse_after = 0;
	const Loaded refused = Read_DDS(chain, 0, true);
	g_refuse_after = -1;
	failures += !Check(refused == Read_DDS(chain, 0, false) && refused.opens == 2,
		"refused whole-file allocation still loads by streaming", checks);

	for (bool whole : {false, true}) {
		for (int table = 0; table < 2; ++table) {
			g_refuse_after = (whole ? 1 : 0) + table;
			const Loaded no_table = Read_DDS(chain, 0, whole);
			g_refuse_after = -1;
			failures += !Check(!no_table.available && !no_table.loaded,
				"failure of either mip table leaves the DDS unavailable", checks);
		}
	}
	g_refuse_after = 2;
	const Loaded no_data = Read_DDS(chain, 0, false);
	g_refuse_after = -1;
	failures += !Check(no_data.available && !no_data.loaded && no_data.levels.empty(),
		"stream allocation failure exposes no levels", checks);

	g_refuse_memory = true;
	const Loaded exhausted = Read_DDS(chain, 0, true);
	g_refuse_memory = false;
	failures += !Check(!exhausted.available && !exhausted.loaded,
		"complete memory exhaustion leaves the DDS unavailable", checks);

	_TheFileFactory = previous_factory;
	printf("A3.5 DDSFileClass tga-alias contract: %u checks, %u failures\n", checks, failures);
	return failures == 0 ? 0 : 1;
}

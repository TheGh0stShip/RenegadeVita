// Exercise original DDSFileClass and the native readback boundary with an
// in-memory two-level BC2 archive member. No game files or GPU are required.
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <cstring>
#include <new>
#include "d3d8.h"

#define WWINLINE inline
#define WWASSERT assert
using GLenum = unsigned;
using WW3DFormat = unsigned;
enum : unsigned {
	WW3D_FORMAT_DXT1 = D3DFMT_DXT1, WW3D_FORMAT_DXT2 = D3DFMT_DXT2,
	WW3D_FORMAT_DXT3 = D3DFMT_DXT3, WW3D_FORMAT_DXT4 = D3DFMT_DXT4,
	WW3D_FORMAT_DXT5 = D3DFMT_DXT5, WW3D_FORMAT_A8R8G8B8 = D3DFMT_A8R8G8B8,
	GL_COMPRESSED_RGBA_S3TC_DXT1_EXT = 11, GL_COMPRESSED_RGBA_S3TC_DXT3_EXT = 13,
	GL_COMPRESSED_RGBA_S3TC_DXT5_EXT = 15
};
unsigned WW3DFormat_To_D3DFormat(unsigned f) { return f; }
unsigned Get_Bytes_Per_Pixel(unsigned f) { assert(f == D3DFMT_A8R8G8B8); return 4; }
namespace BitmapHandlerClass {
void Write_B8G8R8A8(unsigned char *dest, unsigned f, unsigned pixel) {
	assert(f == D3DFMT_A8R8G8B8);
	memcpy(dest, &pixel, 4);
}
}
static unsigned char bytes[81];
static unsigned mip_count = 2, format = D3DFMT_DXT3, file_size = 208, opens = 0;
static int fail_after = -1;
void *operator new(size_t n, const std::nothrow_t &) noexcept {
	if (fail_after >= 0 && fail_after-- == 0) return nullptr;
	return ::operator new(n);
}
struct DDSFileClass {
	unsigned MipLevels = mip_count, Format = format;
	DDSFileClass(const char *, unsigned, bool) { ++opens; }
	bool Is_Available() { return true; }
	bool Load() { return true; }
	unsigned Get_Format() const { return Format; }
	unsigned Get_File_Size() const { return file_size; }
	unsigned Get_Mip_Level_Count() const { return MipLevels; }
	unsigned Get_Level_Size(unsigned l) const { assert(l < MipLevels); return l ? 16 : 64; }
	unsigned Get_Width(unsigned l) const { assert(l < MipLevels); return 8 >> l; }
	unsigned Get_Height(unsigned l) const { return Get_Width(l); }
	const unsigned char *Get_Memory_Pointer(unsigned l) const {
		assert(l < MipLevels);
		return bytes + 1 + (l ? 64 : 0);
	}
	unsigned Get_Pixel(unsigned, unsigned, unsigned) const;
	bool Get_4x4_Block(unsigned char *, unsigned, WW3DFormat, unsigned, unsigned, unsigned) const;
};
static int _TheFileFactory;
struct file_auto_ptr {
	file_auto_ptr(int, const char *) { assert(false); }
	file_auto_ptr *operator->() { return this; }
	bool Is_Available() { return false; }
	int Size() { return 0; }
};
#include "readback.inc"

int main() {
	// The lower endpoint comes first. Index 3 is a color even in this order.
	const unsigned palette[] = {0x0000ff, 0xff0000, 0x5500aa, 0xaa0055};
	for (unsigned block = 0; block < 5; ++block) {
		unsigned char *p = bytes + 1 + block * 16;
		for (unsigned i = 0; i < 16; ++i)
			p[i / 2] |= ((i + block) & 15) << (i % 2 * 4);
		p[8] = 31; p[11] = 248;
		memset(p + 12, 0xe4, 4);
	}
	char name[] = "fixture.dds";
	IDirect3DTexture8 t{};
	t.LazyDDSSource = name;
	t.SourceFormat = D3DFMT_DXT3;
	t.MipLevels = 2;
	t.Width = t.Height = 8;
	t.NativeTexture = 47;
	t.Uploaded = t.NativeCompressed = true;
	for (unsigned i = 0; i < 6; ++i) {
		file_size = i == 0 ? 207 : i == 1 ? 127 : 208;
		mip_count = i == 2 ? 1 : 2;
		format = i == 3 ? D3DFMT_DXT5 : D3DFMT_DXT3;
		t.Width = i == 4 ? 16 : 8;
		if (i == 5) fail_after = 1; // fail allocating the second mip after decoding the first
		assert(!Materialize_Lazy_DDS_Surface_Levels(&t));
		assert(!t.SurfaceLevels && !t.SurfaceLocked && !t.SurfaceLockFlags);
		assert(t.NativeTexture == 47 && t.Uploaded && t.NativeCompressed);
	}
	assert(Materialize_Lazy_DDS_Surface_Levels(&t));
	assert(Materialize_Lazy_DDS_Surface_Levels(&t) && opens == 7);
	DDSFileClass dds(name, 0, true);
	for (unsigned l = 0; l < 2; ++l) {
		auto *s = t.SurfaceLevels[l];
		for (unsigned y = 0; y < (8u >> l); ++y) for (unsigned x = 0; x < (8u >> l); ++x) {
			unsigned block = l ? 4 : y / 4 * 2 + x / 4;
			unsigned alpha = ((y % 4 * 4 + x % 4 + block) & 15) * 17;
			unsigned expected = (alpha << 24) | palette[x % 4], actual;
			memcpy(&actual, s->Get_Data() + y * s->Get_Pitch() + x * 4, 4);
			assert(expected == actual && expected == dds.Get_Pixel(l, x, y));
		}
	}
	Destroy_Texture_Surface_Levels(&t);
	unsigned char padded[80];
	memset(padded, 0x5a, sizeof(padded));
	memset(bytes + 1, 255, 8);
	assert(!dds.Get_4x4_Block(padded, 20, D3DFMT_A8R8G8B8, 0, 0, 0));
	for (unsigned y = 0; y < 4; ++y)
		for (unsigned x = 16; x < 20; ++x) assert(padded[20 * y + x] == 0x5a);
}

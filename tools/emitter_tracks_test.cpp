// Feed the actual staged emitter track readers a bounded in-memory chunk
// cursor. The unrelated header, user data and physics properties are ready.
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <iterator>
#include <vector>

using uint32 = uint32_t;
using float32 = float;
enum WW3DErrorType { WW3D_ERROR_OK, WW3D_ERROR_LOAD_FAILED };
enum { W3D_CHUNK_EMITTER_LINE_PROPERTIES = 0x509, W3D_CHUNK_EMITTER_ROTATION_KEYFRAMES,
	W3D_CHUNK_EMITTER_FRAME_KEYFRAMES, W3D_CHUNK_EMITTER_BLUR_TIME_KEYFRAMES };
#define WWDEBUG_SAY(x) ((void)0)
namespace WWMath { bool Is_Valid_Float(float n) { return std::isfinite(n); } }

struct ChunkLoadClass {
	std::vector<char> data;
	size_t at = 0, next = 0;
	uint32 id = 0, length = 0;
	bool error = false, open = false;

	bool Open_Chunk() {
		assert(!open);
		if (at == data.size()) return false;
		if (data.size() - at < 8) { error = true; return false; }
		std::memcpy(&id, &data[at], 4);
		std::memcpy(&length, &data[at + 4], 4);
		at += 8;
		next = at + length;
		return open = true;
	}
	unsigned Cur_Chunk_ID() const { assert(open); return id; }
	unsigned Cur_Chunk_Length() const { assert(open); return length; }
	unsigned Read(void *out, unsigned bytes) {
		assert(open);
		if (at + bytes > next || at + bytes > data.size()) { error = true; return 0; }
		std::memcpy(out, &data[at], bytes);
		at += bytes;
		return bytes;
	}
	void Close_Chunk() {
		assert(open);
		if (next > data.size()) error = true;
		at = error ? data.size() : next;
		open = false;
	}
};

template<class T> struct ParticlePropertyStruct {
	unsigned NumKeyFrames = 0;
	T Start = 0, Rand = 0;
	T *KeyTimes = nullptr, *Values = nullptr;
	~ParticlePropertyStruct() { delete[] KeyTimes; delete[] Values; }
	void Emit() const {
		std::fwrite(&Start, sizeof(T), 1, stdout);
		std::fwrite(&Rand, sizeof(T), 1, stdout);
		for (unsigned i = 0; i < NumKeyFrames; ++i) {
			std::fwrite(KeyTimes + i, sizeof(T), 1, stdout);
			std::fwrite(Values + i, sizeof(T), 1, stdout);
		}
	}
};

struct ParticleEmitterDefClass {
	unsigned m_Version = 0;
	float m_InitialOrientationRandom = 0;
	ParticlePropertyStruct<float> m_RotationKeyframes, m_FrameKeyframes;
	void Initialize_To_Ver2() {}
	void Convert_To_Ver2() {}
	WW3DErrorType Read_Header(ChunkLoadClass &) { return WW3D_ERROR_OK; }
	WW3DErrorType Read_Info(ChunkLoadClass &) { return WW3D_ERROR_OK; }
	WW3DErrorType Read_InfoV2(ChunkLoadClass &) { return WW3D_ERROR_OK; }
	WW3DErrorType Read_Props(ChunkLoadClass &) { return WW3D_ERROR_OK; }
	WW3DErrorType Read_User_Data(ChunkLoadClass &) { return WW3D_ERROR_OK; }
	WW3DErrorType Read_Line_Properties(ChunkLoadClass &) { return WW3D_ERROR_OK; }
	WW3DErrorType Read_Blur_Time_Keyframes(ChunkLoadClass &) { return WW3D_ERROR_OK; }
	WW3DErrorType Read_Rotation_Keyframes(ChunkLoadClass &);
	WW3DErrorType Read_Frame_Keyframes(ChunkLoadClass &);
	WW3DErrorType Load_W3D(ChunkLoadClass &);
};

#include "emitter.inc"

int main(int argc, char **argv) {
	assert(argc == 2);
	ChunkLoadClass in;
	in.data.assign(std::istreambuf_iterator<char>(std::cin), {});
	ParticleEmitterDefClass particle;
	particle.m_Version = std::strtoul(argv[1], nullptr, 10);
	const bool ok = particle.Load_W3D(in) == WW3D_ERROR_OK;
	assert(!in.open);
	if (ok && !in.error) {
		std::puts("loaded");
		std::fwrite(&particle.m_InitialOrientationRandom, sizeof(float), 1, stdout);
		particle.m_RotationKeyframes.Emit();
		particle.m_FrameKeyframes.Emit();
	} else std::puts("rejected");
}

// A whole raw pose can be requested by several trees with different roots.
// Keep only unscaled local channel results. Every request still composes its
// own hierarchy, scale, visibility overrides and captured bones.
#pragma once

#include "renegade_frame_savings.h"
#include "quat.h"
#include "vector3.h"
#include <string.h>

namespace RenegadeRawPose {

// A reloaded clip must not match its old address. Reserve zero for motions
// without immutable channels, and fall back permanently on counter exhaustion.
inline unsigned Next_Identity()
{
	static unsigned issued = 0;
	unsigned last = __atomic_load_n(&issued, __ATOMIC_RELAXED);
	while (last != ~0U) {
		const unsigned next = last + 1U;
		if (__atomic_compare_exchange_n(&issued, &last, next, false,
			__ATOMIC_RELAXED, __ATOMIC_RELAXED)) return next;
	}
	return 0U;
}

struct Sample {
	Vector3 Translation;
	Quaternion Rotation;
	bool Visible;
};

struct Key {
	unsigned First, Second, Frame, OtherFrame, Blend, Count, Slerp;
};

inline unsigned Bits(float value)
{
	unsigned result;
	static_assert(sizeof(result) == sizeof(value), "binary32 frame");
	memcpy(&result, &value, sizeof(result));
	return result;
}

// Tiny hierarchies cost less to sample directly. Count includes the root,
// which is always composed from the instance and never saved here.
enum { Slots = 32, MinPivots = 6, MaxBones = 64 };
struct Entry {
	Key Source;
	Sample Bones[MaxBones];
};

struct Bank {
	unsigned Busy;
	Entry Rows[Slots];
};

static_assert(sizeof(Bank) <= 66U * 1024U, "raw pose storage budget");
inline Bank Storage = {};

// An occupied bank, recursive update or oversized skeleton uses the original
// sampler immediately. No clip, tree or world-space transform is retained.
class Lookup {
public:
	Lookup(int count, unsigned first, float frame, unsigned second = 0,
		float other = 0.f, float blend = 0.f) : Row(NULL), Reuse(false)
	{
		if (first == 0U || count < MinPivots || count > MaxBones + 1 ||
			!(frame >= 0.f && frame < 2147483648.f) ||
			!(other >= 0.f && other < 2147483648.f) ||
			!(blend >= 0.f && blend <= 1.f)) return;
		if (__atomic_exchange_n(&Storage.Busy, 1U, __ATOMIC_ACQUIRE)) return;
		Source = {first, second, Bits(frame), Bits(other), Bits(blend),
			static_cast<unsigned>(count), Renegade_Frame_Saving(RENEGADE_SAVE_SLERP) ? 1U : 0U};
		unsigned hash = (first * 257U) ^ Source.Frame;
		hash = (hash * 33U + second) * 257U ^ Source.OtherFrame ^ Source.Blend;
		hash ^= hash >> 16;
		Row = &Storage.Rows[hash & (Slots - 1U)];
		Reuse = memcmp(&Row->Source, &Source, sizeof(Source)) == 0;
		if (!Reuse) Row->Source.First = 0U;
	}
	Lookup(const Lookup &) = delete;
	Lookup &operator=(const Lookup &) = delete;
	~Lookup()
	{
		if (Row) __atomic_store_n(&Storage.Busy, 0U, __ATOMIC_RELEASE);
	}

	const Sample *Read(int pivot) const
	{
		return Reuse && static_cast<unsigned>(pivot - 1) < Source.Count - 1U ?
			&Row->Bones[pivot - 1] : NULL;
	}

	void Save(int pivot, const Vector3 &translation, const Quaternion &rotation, bool visible)
	{
		if (Row) Row->Bones[pivot - 1] = {translation, rotation, visible};
	}

	void Finish()
	{
		if (Row && !Reuse) Row->Source = Source;
	}

private:
	Entry *Row;
	Key Source;
	bool Reuse;
};

} // namespace RenegadeRawPose

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita

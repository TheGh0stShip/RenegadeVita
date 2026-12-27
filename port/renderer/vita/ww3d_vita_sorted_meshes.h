#pragma once

#include <algorithm>
#include <new>
#include <stdint.h>

namespace RenegadeVitaRenderer {

// WW3D does not draw a mesh carrying the SORT flag where the scene meets it.
// DX8TextureCategoryClass::Render hands its triangles to SortingRendererClass,
// which draws them after every solid mesh, decal, material pass and static
// sort list, farthest first. An immediate backend that draws them in scene
// order loses any surface without depth writes to the solid behind it.
//
// This list holds one reference per mesh until WW3D::Flush and orders whole
// meshes by the view depth of their bounding sphere centre, the key the
// original gives each sorting node. Equal depths keep scene order.
template<class Mesh>
class SortedMeshList {
public:
	struct Entry { Mesh *mesh; float depth; };

	~SortedMeshList() { Release(); }

	// False when storage cannot grow. The caller then draws immediately.
	bool Add(Mesh &mesh)
	{
		if (count_ == capacity_) {
			const uint32_t capacity = capacity_ != 0U ? capacity_ * 2U : 64U;
			Entry *entries = new (std::nothrow) Entry[capacity];
			if (entries == NULL) return false;
			std::copy(entries_, entries_ + count_, entries);
			delete[] entries_;
			entries_ = entries;
			capacity_ = capacity;
		}
		mesh.Add_Ref();
		entries_[count_].mesh = &mesh;
		entries_[count_].depth = 0.0f;
		++count_;
		return true;
	}

	// View space looks along -Z, so ascending depth is far to near. The list
	// is detached first: drawing cannot see or extend a half-drawn frame.
	template<class Depth, class Draw>
	void Flush(Depth depth, Draw draw)
	{
		Entry *entries = entries_;
		const uint32_t count = count_, capacity = capacity_;
		entries_ = NULL;
		count_ = capacity_ = 0U;
		for (uint32_t i = 0U; i < count; ++i) entries[i].depth = depth(*entries[i].mesh);
		std::stable_sort(entries, entries + count,
			[](const Entry &a, const Entry &b) { return a.depth < b.depth; });
		for (uint32_t i = 0U; i < count; ++i) {
			draw(*entries[i].mesh);
			entries[i].mesh->Release_Ref();
		}
		if (entries_ == NULL) {
			entries_ = entries;
			capacity_ = capacity;
		} else delete[] entries;
	}

	void Drain()
	{
		while (count_ != 0U) entries_[--count_].mesh->Release_Ref();
	}

	void Release()
	{
		Drain();
		delete[] entries_;
		entries_ = NULL;
		capacity_ = 0U;
	}

	uint32_t Count() const { return count_; }

private:
	Entry *entries_ = NULL;
	uint32_t count_ = 0U;
	uint32_t capacity_ = 0U;
};

} // namespace RenegadeVitaRenderer

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita

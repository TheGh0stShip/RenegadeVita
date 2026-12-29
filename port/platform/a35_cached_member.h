#pragma once

#include "ramfile.h"
#include <atomic>
#include <cstdlib>
#include <cstring>
#include <new>

// The bank and each open file own one reference. The bank serializes new
// opens with eviction. Detached readers may close on other threads.
class A35CachedMember final {
public:
	// On failure the caller still owns the original malloc allocation.
	static A35CachedMember *Take(const char *name, unsigned char *&data, int length)
	{
		const size_t size = std::strlen(name) + 1U;
		char *copy = static_cast<char *>(std::malloc(size));
		if (!copy) return nullptr;
		std::memcpy(copy, name, size);
		auto *member = new (std::nothrow) A35CachedMember(copy, data, length);
		if (!member) std::free(copy);
		else data = nullptr;
		return member;
	}

	const char *Name() const { return name; }
	FileClass *Open_Cursor() { return new (std::nothrow) Cursor(*this); }
	void Release()
	{
		if (references.fetch_sub(1U, std::memory_order_acq_rel) == 1U) delete this;
	}

private:
	std::atomic<unsigned> references{1U};
	char *const name;
	unsigned char *const data;
	const int length;

	A35CachedMember(char *key, unsigned char *bytes, int count)
		: name(key), data(bytes), length(count) {}
	~A35CachedMember() { std::free(data); std::free(name); }

	// RAMFileClass keeps the offset, bias and open state per cursor. Its
	// Write method can open a closed file implicitly, so deny it directly too.
	class Cursor final : public RAMFileClass {
		A35CachedMember &member;
	public:
		explicit Cursor(A35CachedMember &owner)
			: RAMFileClass(owner.data, owner.length), member(owner)
		{
			member.references.fetch_add(1U, std::memory_order_relaxed);
		}
		~Cursor() override { member.Release(); }
		const char *File_Name() const override { return member.Name(); }
		int Open(int access = READ) override { return access == READ && RAMFileClass::Open(READ); }
		int Open(const char *, int access = READ) override { return Open(access); }
		int Create() override { return 0; }
		int Delete() override { return 0; }
		int Write(const void *, int) override { return 0; }
	};
};

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita

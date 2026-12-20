#pragma once
#include "ramfile.h"
#include <atomic>
#include <mutex>
#include <cstdlib>
#include <cstring>
#include <new>

// Only populate from an already-resolved immutable campaign archive.
// The normal WWAudio header and Miles stream opens need independent cursors.
template<unsigned Capacity>
class A35WaveBank {
    struct Entry {
        unsigned char *data;
        unsigned size;
        char name[96];
    };
    class Image final : public RAMFileClass {
        unsigned char *data;
        char name[96];
    public:
        Image(const Entry &entry, unsigned char *owned)
            : RAMFileClass(owned, entry.size), data(owned) {
            std::strcpy(name, entry.name);
        }
        ~Image() override { std::free(data); }
        const char *File_Name() const override { return name; }
    };
    Entry entries[Capacity]{};
    mutable std::mutex guard;
    std::atomic<unsigned> bytes{0};
    unsigned count = 0, hits = 0;
public:
    A35WaveBank() = default;
    A35WaveBank(const A35WaveBank &) = delete;
    A35WaveBank &operator=(const A35WaveBank &) = delete;
    ~A35WaveBank() { Clear(); }
    void Clear() {
        std::lock_guard<std::mutex> lock(guard);
        bytes = 0;
        for (unsigned i = 0; i < count; ++i) {
            std::free(entries[i].data);
            entries[i] = {};
        }
        count = hits = 0;
    }
    unsigned Bytes() const { return bytes; }
    unsigned Hits() const {
        std::lock_guard<std::mutex> lock(guard);
        return hits;
    }
    // On success take the original malloc allocation from the PCM prewarm.
    bool Remember(const char *name, unsigned char *&data, unsigned size) {
        std::lock_guard<std::mutex> lock(guard);
        if (!name || !*name || !data || count >= Capacity || size < 12 ||
            size > 192U * 1024U || size > 384U * 1024U - bytes ||
            std::strlen(name) >= sizeof(entries[0].name) || std::strpbrk(name, "/\\:") ||
            std::memcmp(data, "RIFF", 4) || std::memcmp(data + 8, "WAVE", 4)) return false;
        for (unsigned i = 0; i < count; ++i)
            if (!stricmp(entries[i].name, name)) return false;
        auto &entry = entries[count++];
        std::strcpy(entry.name, name);
        entry.size = size;
        entry.data = data;
        bytes += size;
        data = nullptr;
        return true;
    }
    bool Contains(const char *name) const {
        std::lock_guard<std::mutex> lock(guard);
        for (unsigned i = 0; i < count; ++i)
            if (!stricmp(entries[i].name, name)) return true;
        return false;
    }
    // Detached files may outlive the level. Preserve ordinary Return_File ownership.
    FileClass *Get(const char *name) {
        if (!name || !Bytes()) return nullptr;
        std::lock_guard<std::mutex> lock(guard);
        for (unsigned i = 0; i < count; ++i) {
            const auto &entry = entries[i];
            if (stricmp(entry.name, name)) continue;
            auto *copy = static_cast<unsigned char *>(std::malloc(entry.size));
            if (!copy) return nullptr;
            std::memcpy(copy, entry.data, entry.size);
            auto *file = new (std::nothrow) Image(entry, copy);
            if (!file) std::free(copy);
            else ++hits;
            return file;
        }
        return nullptr;
    }
};

using A35OpeningStreams = A35WaveBank<6>;

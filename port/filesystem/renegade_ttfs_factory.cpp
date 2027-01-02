#include "renegade_ttfs_factory.h"
#include "bufffile.h"
#include "mixfile.h"
#include <limits.h>
#include <set>
#include <string.h>

namespace {
std::string Fold(const char *name) {
    std::string folded;
    if (!name) return folded;
    for (const unsigned char *p = reinterpret_cast<const unsigned char *>(name); *p; ++p) {
        if (*p < 32 || *p >= 127 || strchr("\\/:", *p) || folded.size() >= 240) return "";
        folded += (*p >= 'A' && *p <= 'Z') ? char(*p + 32) : char(*p);
    }
    return folded;
}
// Only a virtual MIX lookup can use a relative directory. No directory
// component is ever joined to a cache path.
bool Member_Name(const char *name) {
    if (!name || !*name) return false;
    const char *part = name;
    for (const char *p = name; ; ++p) {
        const unsigned char c = static_cast<unsigned char>(*p);
        if (p - name > 254) return false;
        if (c == '\\' || c == 0) {
            const auto n = p - part;
            if (!n || (n == 1 && *part == '.') ||
                (n == 2 && part[0] == '.' && part[1] == '.')) return false;
            if (!c) return true;
            part = p + 1;
        } else if (c < 32 || c >= 127 || c == ':' || c == '/') {
            return false;
        }
    }
}

class CachedFile : public BufferedFileClass {
public:
    CachedFile(const char *path, const char *name, uint32_t size)
        : BufferedFileClass(path), LogicalName(name), Bytes(size <= INT_MAX ? int(size) : 0) {}
    const char *File_Name() const override { return LogicalName.c_str(); }
    const char *Set_Name(const char *name) override {
        return Fold(name) == Fold(LogicalName.c_str()) ? LogicalName.c_str() : nullptr;
    }
    int Open(int rights = READ) override { return rights == READ ? RawFileClass::Open(READ) : 0; }
    int Open(const char *name, int rights = READ) override {
        return Set_Name(name) ? Open(rights) : 0;
    }
    bool Is_Available(int = false) override { return RawFileClass::Is_Available(false); }
    int Create() override { return 0; }
    int Delete() override { return 0; }
    int Write(const void *, int) override { return 0; }
    bool Set_Date_Time(unsigned long) override { return false; }
    // MIX has already checked this entire range within a validated cache
    // payload. Avoid an extra open/measure/close for each member. All other
    // operations, including nested and open-file biases, use the original path.
    void Bias(int start, int length = -1) override {
        if (start > 0 && start <= Bytes && length >= 0 && length <= Bytes - start &&
            BiasStart == 0 && BiasLength == -1 && !Is_Open()) {
            BiasStart = start;
            BiasLength = length;
            return;
        }
        BufferedFileClass::Bias(start, length);
    }
private:
    std::string LogicalName;
    const int Bytes;
};

uint32_t LE32(const unsigned char *p) {
    return uint32_t(p[0]) | (uint32_t(p[1]) << 8) | (uint32_t(p[2]) << 16) | (uint32_t(p[3]) << 24);
}

// Download CRCs do not make an archive trustworthy. Bound the original MIX
// index allocation and every biased read before handing it to the engine.
bool Validate_Archive(FileClass &file, uint32_t &remaining,
                      const RenegadeTTFS::Progress &progress) {
    unsigned char header[12], word[4], entry[12];
    if (!file.Open(FileClass::READ)) return false;
    const int size = file.Size();
    if (size < 16 || file.Read(header, 12) != 12 || memcmp(header, "MIX1", 4)) return false;
    const uint32_t index = LE32(header + 4), names = LE32(header + 8);
    if (index < 12 || index > uint32_t(size - 4) || names < 12 || names > uint32_t(size - 4) ||
        file.Seek(int(index), SEEK_SET) != int(index) || file.Read(word, 4) != 4) return false;
    const uint32_t count = LE32(word);
    if (remaining < count || count > (uint32_t(size) - index - 4) / 12) return false;
    for (uint32_t i = 0; i < count; ++i) {
        if ((i % 1024 == 0 && !progress.Continue()) || file.Read(entry, 12) != 12) return false;
        const uint32_t offset = LE32(entry + 4), bytes = LE32(entry + 8);
        if (offset < 12 || offset > uint32_t(size) ||
            bytes > uint32_t(size) - offset) return false;
    }
    remaining -= count;
    return progress.Continue();
}
}

// Archive reads must go directly to the validated payload, never recursively
// search their own member factories (including an identically named member).
class RenegadeTTFSFactory::PayloadFactory : public FileFactoryClass {
public:
    explicit PayloadFactory(RenegadeTTFSFactory &owner) : Owner(owner) {}
    FileClass *Get_File(const char *name) override { return Owner.Get_Payload(name); }
    void Return_File(FileClass *file) override { delete file; }
private:
    RenegadeTTFSFactory &Owner;
};
RenegadeTTFSFactory::RenegadeTTFSFactory() : Payload(new PayloadFactory(*this)) {}
RenegadeTTFSFactory::~RenegadeTTFSFactory() = default;
void RenegadeTTFSFactory::Unmount() {
    Archives.clear();
    Paths.clear();
}

bool RenegadeTTFSFactory::Mount(const std::string &cache, uint32_t id, std::string &error) {
    return Mount(std::vector<RenegadeTTFS::CachedPackage>{{id, cache}}, error);
}
struct RenegadeTTFSFactory::PendingIndex {
    std::map<std::string, Cached> paths;
    std::vector<std::string> archives;
    static void Add(void *context, const RenegadeTTFS::CachedPackage &package,
                    const RenegadeTTFS::Manifest &manifest) {
        auto &index = *static_cast<PendingIndex *>(context);
        for (const auto &file : manifest.files) {
            const auto name = Fold(file.name.c_str());
            index.paths[name] = {package.directory + "/" + file.Cache_Name(), file.size};
            const auto dot = name.rfind('.');
            if (dot != std::string::npos && (name.substr(dot) == ".mix" || name.substr(dot) == ".dat" ||
                                           name.substr(dot) == ".pkg"))
                index.archives.push_back(name);
        }
    }
};

bool RenegadeTTFSFactory::Prepare_And_Mount(const std::string &repository,
        const std::vector<uint32_t> &ids, const std::string &cache,
        std::vector<RenegadeTTFS::CachedPackage> &packages, std::string &error,
        const char *ca, const RenegadeTTFS::Progress &progress) {
    Unmount();
    PendingIndex index;
    if (!RenegadeTTFS::Prepare(repository, ids, cache, packages, error, RenegadeTTFS::Limits(),
                               600, ca, progress, {PendingIndex::Add, &index, !repository.empty()})) return false;
    if (Commit_Index(index, error, progress)) return true;
    packages.clear();
    return false;
}

bool RenegadeTTFSFactory::Mount(const std::vector<RenegadeTTFS::CachedPackage> &packages,
                              std::string &error, const RenegadeTTFS::Progress &progress) {
    // A failed replacement must not leave stale server resources selected.
    Unmount();
    error.clear();
    if (packages.size() > 4096) { error = "mount package count"; return false; }
    PendingIndex index;
    RenegadeTTFS::Limits remaining;
    for (const auto &package : packages) {
        RenegadeTTFS::Manifest manifest;
        if (!RenegadeTTFS::Validate_Cache(package.directory, package.id, manifest, error,
                                        remaining, progress)) return false;
        PendingIndex::Add(&index, package, manifest);
        for (const auto &file : manifest.files) remaining.total_bytes -= file.size;
        remaining.file_count -= uint32_t(manifest.files.size());
    }
    return Commit_Index(index, error, progress);
}

bool RenegadeTTFSFactory::Commit_Index(PendingIndex &index, std::string &error,
                                       const RenegadeTTFS::Progress &progress) {
    if (!progress.Continue()) { error = "mount cancelled"; return false; }
    // A name offered by several packages selects only the last payload. Mount
    // that archive once, at the position of its last offer.
    std::set<std::string> seen;
    std::vector<std::string> newest;
    for (auto name = index.archives.rbegin(); name != index.archives.rend(); ++name)
        if (seen.insert(*name).second) newest.push_back(*name);
    index.archives.assign(newest.rbegin(), newest.rend());
    progress.Report(RenegadeTTFS::Activity::Mount, 0, index.archives.size());
    Paths.swap(index.paths);
    uint32_t remaining_entries = 65536;
    for (const auto &name : index.archives) {
        std::unique_ptr<FileClass> file(Get_Payload(name.c_str()));
        if (!file || !Validate_Archive(*file, remaining_entries, progress)) {
            error = "invalid or oversized MIX index: " + name;
            Unmount();
            return false;
        }
        file.reset();
        std::unique_ptr<MixFileFactoryClass> archive(new MixFileFactoryClass(name.c_str(), Payload.get()));
        if (!archive->Is_Valid()) {
            error = "MIX index passed preflight but the archive factory rejected " + name;
            Unmount();
            return false;
        }
        Archives.push_back(std::move(archive));
    }
    return true;
}
FileClass *RenegadeTTFSFactory::Get_File(const char *name) {
    if (!Member_Name(name)) return nullptr;
    // Members are found by CRC and may have a folder in their name. Only loose
    // payloads are limited to the flat names of a package.
    // TT inserts each archive at the front of the original chain, before its
    // loose resource factory. Preserve that priority, not alphabetical order.
    for (auto archive = Archives.rbegin(); archive != Archives.rend(); ++archive)
        if (FileClass *file = (*archive)->Get_File(name)) return file;
    return Get_Payload(name);
}
FileClass *RenegadeTTFSFactory::Get_Payload(const char *name) {
    const auto folded = Fold(name);
    if (folded.empty()) return nullptr;
    auto item = Paths.find(folded);
    return item == Paths.end() ? nullptr : new CachedFile(item->second.path.c_str(), name, item->second.size);
}
void RenegadeTTFSFactory::Return_File(FileClass *file) { delete file; }

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita

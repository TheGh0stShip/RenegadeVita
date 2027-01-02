#pragma once
#include "renegade_ttfs_factory.h"
#include "ffactorylist.h"
#include "wwfile.h"
#include <stdio.h>
#include <string.h>

inline int Validate_TTFS_Fixture_Factory(const char *cache, bool archive = false) {
    RenegadeTTFSFactory factory;
    std::string error;
    const std::string path(cache);
    const std::string suffix("/2b1cb7bd");
    bool mounted = false;
    if (path.size() > suffix.size() && path.substr(path.size() - suffix.size()) == suffix) {
        const auto root = path.substr(0, path.size() - suffix.size());
        std::vector<RenegadeTTFS::CachedPackage> packages;
        struct Events { unsigned packages = 0; bool verified = false, mounting = false; } events;
        RenegadeTTFS::Progress progress{nullptr, nullptr,
            [](void *ctx, RenegadeTTFS::Activity stage, uint64_t done, uint64_t total) {
                auto &e = *static_cast<Events *>(ctx);
                if (stage == RenegadeTTFS::Activity::Package && done == 1 && total == 1) ++e.packages;
                if (stage == RenegadeTTFS::Activity::Verify && done && done == total) e.verified = true;
                if (stage == RenegadeTTFS::Activity::Mount) e.mounting = e.verified;
            }, &events};
        mounted = factory.Prepare_And_Mount("", {0x2b1cb7bdU, 0x2b1cb7bdU}, root,
                                             packages, error, nullptr, progress);
        if (mounted && (packages.size() != 1 || events.packages != 1 || !events.mounting)) return 2;
        if (!mounted && (!packages.empty() || factory.Get_File("vita_bytes.bin"))) return 2;
    } else {
        mounted = factory.Mount(cache, 0x2b1cb7bdU, error);
    }
    if (!mounted) {
        fprintf(stderr, "ttfs.mount=%s\n", error.c_str()); return 1;
    }
    FileFactoryListClass chain;
    chain.Add_FileFactory(&factory, "TTFS-fixture");
    FileClass *file = chain.Get_File("VITA_BYTES.BIN");
    bool ok = file && file->Is_Available() && file->Open(FileClass::READ) && file->Size() == 768;
    unsigned char bytes[768] = {};
    if (ok) {
        ok = file->Read(bytes, sizeof(bytes)) == 768;
        for (size_t i = 0; i < sizeof(bytes); ++i) ok = (bytes[i] == (i & 255)) && ok;
        ok = file->Seek(257, SEEK_SET) == 257 && file->Read(bytes, 3) == 3 &&
             bytes[0] == 1 && bytes[1] == 2 && bytes[2] == 3 && ok;
        ok = file->Write("x", 1) == 0 && file->Delete() == 0 && file->Create() == 0 && ok;
        ok = file->Open(FileClass::WRITE) == 0 && file->Set_Name("../escape") == nullptr && ok;
        file->Close();
    }
    if (file) chain.Return_File(file);
    // The original fixture is a loose payload. The nested MIX fixtures add
    // one valid subdirectory plus invalid names that must never resolve.
    for (const char *name : {"../vita_bytes.bin", "..\\ignore.test", "bad\\..\\ignore.test",
                             "C:\\Root.test", "bad/ignore.test"})
        if (FileClass *unexpected = factory.Get_File(name)) {
            factory.Return_File(unexpected);
            ok = false;
        }
    if (archive) {
        FileClass *nested = factory.Get_File("textures\\WALL.test");
        ok = nested && nested->Open(FileClass::READ) && nested->Size() == 6 &&
             nested->Read(bytes, sizeof(bytes)) == 6 && !memcmp(bytes, "folder", 6) &&
             nested->Read(bytes, 1) == 0 && ok;
        if (nested) factory.Return_File(nested);
    }
    ok = !factory.Mount(cache, 0x12345678U, error) && factory.Get_File("vita_bytes.bin") == nullptr && ok;
    ok = factory.Mount(cache, 0x2b1cb7bdU, error) && ok;
    if (archive) {
        std::vector<RenegadeTTFS::CachedPackage> repeated{{0x2b1cb7bdU, cache}, {0x2b1cb7bdU, cache}};
        ok = factory.Mount(repeated, error) && ok;
    }
    factory.Unmount();
    ok = factory.Get_File("vita_bytes.bin") == nullptr && ok;
    printf("ttfs.original_file_factory_read_seek_readonly_remount=%s\n", ok ? "PASS" : "FAIL");
    return ok ? 0 : 1;
}

#include "renegade_ttfs.h"
#include <curl/curl.h>
#include <dirent.h>
#include <unistd.h>
#include <errno.h>
#include <set>
#include <stdio.h>
#include <sys/stat.h>
#include <time.h>

namespace RenegadeTTFS {
namespace {
uint64_t Seconds() {
    timespec now{};
    clock_gettime(CLOCK_MONOTONIC, &now);
    return uint64_t(now.tv_sec);
}
struct Preparation {
    const Progress &parent;
    uint64_t deadline;
    static bool Pump(void *opaque) {
        const auto &self = *static_cast<Preparation *>(opaque);
        return Seconds() < self.deadline && self.parent.Continue();
    }
};
// A download interrupted by crash/power loss leaves payloads with no
// committed manifest.tpi. Remove only that uncommitted flat directory so it
// can be fetched again; committed caches are never deleted here.
bool Discard_Uncommitted(const std::string &directory) {
    DIR *dir = opendir(directory.c_str());
    if (!dir) return false;
    bool ok = true;
    while (dirent *entry = readdir(dir)) {
        std::string name = entry->d_name;
        if (name == "." || name == "..") continue;
        std::string path = directory + "/" + name;
        struct stat info{};
        if (lstat(path.c_str(), &info) != 0 || !S_ISREG(info.st_mode) ||
            unlink(path.c_str()) != 0) ok = false;
    }
    closedir(dir);
    return ok && rmdir(directory.c_str()) == 0;
}
struct CurlScope {
    CURLcode result = curl_global_init(CURL_GLOBAL_DEFAULT);
    ~CurlScope() { if (result == CURLE_OK) curl_global_cleanup(); }
};
}

bool Prepare(const std::string &repository, const std::vector<uint32_t> &ids,
             const std::string &root, std::vector<CachedPackage> &output,
             std::string &error, const Limits &limits, unsigned timeout_seconds,
             const char *ca_file, const Progress &progress, const PackageVisitor &visitor) {
    output.clear(); error.clear();
    if (ids.size() > 4096 || root.empty() || !timeout_seconds || timeout_seconds > 600) {
        error = "invalid package set/root/deadline"; return false;
    }
    Preparation preparation{progress, Seconds() + timeout_seconds};
    Progress bounded = progress.With_Pump(Preparation::Pump, &preparation);
    if (!bounded.Continue()) { error = "preparation cancelled"; return false; }
    CurlScope curl;
    if (curl.result != CURLE_OK) { error = "curl global initialization failed"; return false; }
    struct stat info{};
    if (mkdir(root.c_str(), 0700) != 0 && errno != EEXIST) {
        error = "package cache root creation failed"; return false;
    }
    if (lstat(root.c_str(), &info) != 0 || !S_ISDIR(info.st_mode)) {
        error = "package cache root is not a directory"; return false;
    }
    std::vector<CachedPackage> candidate;
    std::set<uint32_t> seen;
    const size_t package_count = std::set<uint32_t>(ids.begin(), ids.end()).size();
    Limits remaining = limits;
    for (uint32_t id : ids) {
        if (!seen.insert(id).second) continue;
        if (!bounded.Continue()) { error = "preparation cancelled/deadline"; return false; }
        bounded.Report(Activity::Package, seen.size(), package_count);
        char name[9];
        snprintf(name, sizeof(name), "%08x", unsigned(id));
        std::string directory = root + "/" + name;
        if (lstat(directory.c_str(), &info) == 0 && S_ISDIR(info.st_mode)) {
            struct stat committed{};
            const std::string manifest_path = directory + "/manifest.tpi";
            if (lstat(manifest_path.c_str(), &committed) != 0) {
                if (errno != ENOENT) { error = "package manifest stat failed"; return false; }
                if (!Discard_Uncommitted(directory)) {
                    error = "could not clear a package directory without manifest.tpi"; return false;
                }
            }
        }
        const bool missing = lstat(directory.c_str(), &info) != 0;
        if (missing) {
            if (errno != ENOENT) { error = "package cache stat failed"; return false; }
            uint64_t now = Seconds();
            if (now >= preparation.deadline) { error = "preparation deadline"; return false; }
            if (!Download(repository, id, directory, error, remaining,
                          unsigned(preparation.deadline - now), ca_file, bounded)) return false;
        } else if (!S_ISDIR(info.st_mode)) {
            error = "package cache is not a directory"; return false;
        }
        Manifest manifest;
        bool mismatch = false;
        if (!Validate_Cache(directory, id, manifest, error, remaining, bounded, &mismatch)) {
            // Recover only existing payload mismatches. Keep the original
            // committed package intact. Never retry cancellation, I/O errors,
            // invalid metadata or an unsuccessful first download.
            if (!visitor.recover_payload || missing || !mismatch || !bounded.Continue()) return false;
            directory += ".recovered";
            if (lstat(directory.c_str(), &info) != 0) {
                if (errno != ENOENT) { error = "recovery cache stat failed"; return false; }
                const uint64_t now = Seconds();
                if (preparation.deadline <= now) { error = "preparation deadline"; return false; }
                if (!Download(repository, id, directory, error, remaining,
                              unsigned(preparation.deadline - now), ca_file, bounded)) return false;
            } else if (!S_ISDIR(info.st_mode)) {
                error = "recovery cache is not a directory"; return false;
            }
            if (!Validate_Cache(directory, id, manifest, error, remaining, bounded)) return false;
        }
        for (const auto &file : manifest.files) remaining.total_bytes -= file.size;
        remaining.file_count -= uint32_t(manifest.files.size());
        candidate.push_back({id, directory});
        if (visitor.verified) visitor.verified(visitor.context, candidate.back(), manifest);
    }
    if (!bounded.Continue()) { error = "preparation cancelled/deadline"; return false; }
    output.swap(candidate);
    return true;
}
}

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita

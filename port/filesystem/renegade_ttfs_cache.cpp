#include "renegade_ttfs.h"
#include <errno.h>
#include <stdio.h>
#include <sys/stat.h>
#include <zlib.h>

namespace RenegadeTTFS {
bool Validate_Cache(const std::string &directory, uint32_t expected_id,
                    Manifest &output, std::string &error, const Limits &limits,
                    const Progress &progress, bool *payload_mismatch) {
    if (payload_mismatch) *payload_mismatch = false;
    output = Manifest(); error.clear();
    if (!progress.Continue()) { error = "cache validation cancelled"; return false; }
    std::string path = directory + "/manifest.tpi";
    struct stat info{};
    if (stat(path.c_str(), &info) || !S_ISREG(info.st_mode) || info.st_size < 0 ||
        uint64_t(info.st_size) > limits.manifest_bytes) {
        error = "cache manifest unavailable/oversized"; return false;
    }
    std::vector<unsigned char> bytes(size_t(info.st_size));
    FILE *input = fopen(path.c_str(), "rb");
    if (!input) { error = "cache manifest open failed"; return false; }
    bool ok = fread(bytes.data(), 1, bytes.size(), input) == bytes.size() && fgetc(input) == EOF && !ferror(input);
    if (fclose(input)) ok = false;
    if (!ok) { error = "could not read manifest.tpi as a complete cache record"; return false; }
    Manifest candidate;
    if (!Parse(bytes.data(), bytes.size(), expected_id, candidate, error, limits)) return false;
    unsigned char buffer[32768];
    for (const File &file : candidate.files) {
        path = directory + "/" + file.Cache_Name();
        const int status = stat(path.c_str(), &info);
        if (status || !S_ISREG(info.st_mode) || info.st_size < 0 || uint64_t(info.st_size) != file.size) {
            if (payload_mismatch)
                *payload_mismatch = status ? errno == ENOENT : S_ISREG(info.st_mode) && info.st_size >= 0;
            error = "cache payload size/type: " + file.name; return false;
        }
        input = fopen(path.c_str(), "rb");
        if (!input) { error = "cache payload open: " + file.name; return false; }
        uLong crc = crc32(0, Z_NULL, 0);
        uint64_t total = 0;
        size_t got;
        while ((got = fread(buffer, 1, sizeof(buffer), input)) != 0) {
            if (!progress.Continue()) {
                fclose(input); error = "cache validation cancelled"; return false;
            }
            total += got;
            if (total > file.size) break;
            crc = crc32(crc, buffer, static_cast<uInt>(got));
            progress.Report(Activity::Verify, total, file.size);
        }
        const bool read_error = ferror(input);
        if (fclose(input) || read_error) { error = "cache payload read: " + file.name; return false; }
        if (total != file.size || uint32_t(crc) != file.crc) {
            if (payload_mismatch) *payload_mismatch = true;
            error = "cache payload CRC/read: " + file.name; return false;
        }
    }
    if (!progress.Continue()) { error = "cache validation cancelled"; return false; }
    output = std::move(candidate);
    return true;
}
}

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita

#pragma once
#include <stddef.h>

namespace RenegadeNetworkProvider {
struct Listing {
    char address[32], name[48], map[32], remaining[12];
};
struct Directory {
    Listing rows[96];
    unsigned count;
};
enum class DirectoryState { Idle, Loading, Ready, MissingCA, Failed };
bool Parse_Directory(const char *data, size_t length, Directory &out);
void Refresh_Directory();
DirectoryState Read_Directory(Directory &out);
}

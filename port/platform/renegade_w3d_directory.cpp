#include "renegade_w3d_directory.h"
#include "renegade_network_provider.h"
#include <atomic>
#include <curl/curl.h>
#include <jsoncpp/json/json.h>
#include <memory>
#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

namespace RenegadeNetworkProvider {
namespace {
constexpr size_t Limit = 128 * 1024;
constexpr char CA[] = "ux0:data/renegade/user/config/cacert.pem";
constexpr char URL[] = "https://gsh.w3dhub.com/listings/getAll/v2?statusLevel=1";
// One bounded job shared across menu close/reopen. Only the UI starts a job
// or reads completed rows. The worker never owns a WWUI pointer.
std::atomic<DirectoryState> state{DirectoryState::Idle};
Directory result;
char body[Limit];

const char *String(const Json::Value &obj, const char *key)
{
    if (!obj.isObject()) return nullptr;
    const char *start, *end;
    if (!obj[key].getString(&start, &end) || memchr(start, 0, end - start)) return nullptr;
    return start;
}

template<size_t N>
void Label(char (&out)[N], const Json::Value &status, const char *key, const char *fallback)
{
    const char *text = String(status, key);
    if (!text || !*text) text = fallback;
    size_t n = 0;
    while (text[n] && n < N - 1) {
        unsigned char c = text[n];
        out[n++] = c >= 32 && c <= 126 ? char(c) : '?';
    }
    out[n] = 0;
}

size_t Receive(char *bytes, size_t size, size_t count, void *cookie)
{
    size_t &used = *static_cast<size_t *>(cookie);
    if (!size || count > (Limit - used) / size) return 0;
    memcpy(body + used, bytes, count * size);
    used += count * size;
    return count * size;
}

void *Fetch(void *)
{
    size_t used = 0;
    long code = 0;
    bool ok = false;
    if (curl_global_init(CURL_GLOBAL_DEFAULT) == CURLE_OK) {
        CURL *c = curl_easy_init();
        if (c) {
            ok = curl_easy_setopt(c, CURLOPT_URL, URL) == CURLE_OK &&
                curl_easy_setopt(c, CURLOPT_CAINFO, CA) == CURLE_OK &&
                curl_easy_setopt(c, CURLOPT_SSL_VERIFYHOST, 2L) == CURLE_OK &&
                curl_easy_setopt(c, CURLOPT_SSL_VERIFYPEER, 1L) == CURLE_OK &&
                curl_easy_setopt(c, CURLOPT_NOSIGNAL, 1L) == CURLE_OK &&
                curl_easy_setopt(c, CURLOPT_TIMEOUT, 12L) == CURLE_OK &&
                curl_easy_setopt(c, CURLOPT_WRITEFUNCTION, Receive) == CURLE_OK &&
                curl_easy_setopt(c, CURLOPT_WRITEDATA, &used) == CURLE_OK &&
                curl_easy_perform(c) == CURLE_OK &&
                curl_easy_getinfo(c, CURLINFO_RESPONSE_CODE, &code) == CURLE_OK &&
                code == 200 && Parse_Directory(body, used, result);
            curl_easy_cleanup(c);
        }
        curl_global_cleanup();
    }
    state.store(ok ? DirectoryState::Ready : DirectoryState::Failed);
    return nullptr;
}
}

bool Parse_Directory(const char *data, size_t length, Directory &out)
{
    out.count = 0;
    if (!data || !length || length > Limit) return false;
    // Avoid deep recursive JSON parsing on the small Vita thread stack.
    unsigned depth = 0;
    bool quoted = false;
    for (size_t i = 0; i < length; ++i) {
        char c = data[i];
        if (quoted && c == '\\') { ++i; continue; }
        if (c == '"') quoted = !quoted;
        if (quoted) continue;
        if ((c == '[' || c == '{') && ++depth > 12) return false;
        if ((c == ']' || c == '}') && depth-- == 0) return false;
    }
    if (depth || quoted || memchr(data, 0, length)) return false;
    Json::CharReaderBuilder config;
    Json::CharReaderBuilder::strictMode(&config.settings_);
    config["collectComments"] = false;
    std::unique_ptr<Json::CharReader> reader(config.newCharReader());
    Json::Value root;
    if (!reader || !reader->parse(data, data + length, &root, nullptr) || !root.isArray()) return false;
    for (const Json::Value &item : root) {
        if (out.count == 96) break;
        const char *game = String(item, "game");
        const char *ip = String(item, "address");
        if (!game || strcmp(game, "ren") || !ip || strchr(ip, ':') ||
            !item["port"].isIntegral() || !item["port"].isUInt()) continue;
        unsigned port = item["port"].asUInt();
        if (port < 1 || port > 65535) continue;
        Endpoint endpoint;
        if (!Parse_Direct_IP(ip, Port(port), endpoint)) continue;
        const uint32_t a = endpoint.Address;
        if ((a >> 24) == 0 || (a >> 24) == 10 || (a >> 24) == 127 ||
            (a >> 16) == 0xa9fe || (a >> 16) == 0xc0a8 || (a >> 20) == 0xac1 ||
            (a >> 22) == 0x191 || (a >> 24) >= 224) continue;
        auto &row = out.rows[out.count];
        snprintf(row.address, sizeof(row.address), "tt://%s:%u", ip, unsigned(port));
        unsigned j = 0;
        while (j < out.count && strcmp(out.rows[j].address, row.address)) ++j;
        if (j != out.count) continue;
        const Json::Value &status = item["status"];
        Label(row.name, status, "name", row.address + 5);
        Label(row.map, status, "map", "-");
        Label(row.remaining, status, "remaining", "-");
        ++out.count;
    }
    return true;
}

void Refresh_Directory()
{
    if (state.load() == DirectoryState::Loading) return;
    if (access(CA, R_OK)) { state.store(DirectoryState::MissingCA); return; }
    state.store(DirectoryState::Loading);
    pthread_attr_t attr;
    pthread_t thread;
    if (pthread_attr_init(&attr)) { state.store(DirectoryState::Failed); return; }
    if (pthread_attr_setstacksize(&attr, 256 * 1024) ||
        pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED) ||
        pthread_create(&thread, &attr, Fetch, nullptr)) state.store(DirectoryState::Failed);
    pthread_attr_destroy(&attr);
}

DirectoryState Read_Directory(Directory &out)
{
    const auto status = state.load();
    if (status == DirectoryState::Ready) out = result;
    return status;
}
}

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita

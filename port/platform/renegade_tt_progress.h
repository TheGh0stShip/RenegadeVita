#pragma once

#include "renegade_ttfs.h"
#include <cstdio>

// Only client-owned labels and numeric counters reach WWUI. Package names
// and server strings are neither format strings nor part of this display.
struct RenegadeTTProgress {
    using Activity = RenegadeTTFS::Activity;
    Activity stage = Activity::Package;
    unsigned package = 0, count = 0;
    uint64_t done = 0, total = 0;
    bool armed = false, cancelled = false;
    bool first = true;
    uint32_t last_poll = 0, last_draw = 0;

    static void Observe(void *context, Activity activity, uint64_t current, uint64_t size) {
        auto &self = *static_cast<RenegadeTTProgress *>(context);
        self.stage = activity;
        if (activity == Activity::Package) {
            self.package = unsigned(current);
            self.count = unsigned(size);
        }
        self.done = current;
        self.total = size;
    }
    bool Poll_Due(uint32_t now) {
        if (!first && now - last_poll < 20000U) return false;
        last_poll = now;
        return true;
    }
    bool Draw_Due(uint32_t now) {
        if (!first && now - last_draw < 250000U) return false;
        first = false;
        last_draw = now;
        return true;
    }
    bool Continue(bool circle) {
        if (!circle) armed = true;
        if (armed && circle) cancelled = true;
        return !cancelled;
    }
    const wchar_t *Title() const {
        switch (stage) {
            case Activity::Download: return L"Downloading";
            case Activity::Verify: return L"Checking files";
            case Activity::Mount: return L"Opening archives";
            default: return L"Server files";
        }
    }
    void Text(wchar_t (&out)[64]) const {
        char text[64] = {};
        if (stage == Activity::Mount) {
            std::snprintf(text, sizeof(text), "Mounting %u archives", unsigned(total));
        } else if (!count) {
            std::snprintf(text, sizeof(text), "Preparing packages...");
        } else if (stage == Activity::Package || !total) {
            std::snprintf(text, sizeof(text), "Package %u/%u", package, count);
        } else {
            // TTFS file sizes are bounded to 32 bits. This percentage is per file.
            std::snprintf(text, sizeof(text), "Package %u/%u  File %u%%", package, count,
                          unsigned(done >= total ? 100 : done * 100 / total));
        }
        size_t i = 0;
        while (text[i]) { out[i] = wchar_t(text[i]); ++i; }
        out[i] = 0;
    }
};

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita

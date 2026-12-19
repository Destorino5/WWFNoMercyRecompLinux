#pragma once

#include <atomic>
#include <cstdlib>
#include <cstring>

namespace nomercy {
    inline bool native60Enabled() {
        static const bool enabled = [] {
            const char* value = std::getenv("NM_NATIVE_60");
            return value && std::strcmp(value, "1") == 0;
        }();
        return enabled;
    }

    // Match rendering owns the cadence even on pauses, cuts and skipped draws.
    inline std::atomic<bool> matchActive{false};
    // Written by the match thread, sampled by the graphics scheduler and VI.
    inline std::atomic<bool> singleRetrace{false};
}

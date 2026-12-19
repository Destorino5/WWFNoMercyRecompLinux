#pragma once

#include <atomic>

namespace nomercy {
    // Written by the match thread, sampled by the graphics scheduler and VI.
    inline std::atomic<bool> singleRetrace{false};
}

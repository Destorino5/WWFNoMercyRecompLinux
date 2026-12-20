#pragma once
#include <atomic>

namespace megamix {
    // Selected before recomp::start_game and immutable for a running session.
    inline std::atomic_bool privateExhibition{false};
}

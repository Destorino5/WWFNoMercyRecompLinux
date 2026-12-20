#pragma once

#include <atomic>
#include <cstdint>

namespace nomercy {
    enum class Interpolation : uint32_t { Off, Double };

    struct FrameRate {
        bool smooth;
        Interpolation interpolation;

        constexpr unsigned base() const { return smooth ? 60 : 30; }
        constexpr unsigned target() const {
            return base() * (interpolation == Interpolation::Double ? 2 : 1);
        }
    };

    // Apply changes on a game tick boundary. The graphics thread must read
    // the cadence of the game draw, even during a pause, cut or skipped draw.
    inline std::atomic<bool> smoothRequested{false};
    inline std::atomic<bool> smoothScene{false};
    inline std::atomic<bool> matchActive{false};
    // The native VS card has a baked portrait light and a 2D background.
    // Its two models are not a subset of the next match's arena.
    inline std::atomic<bool> matchupScene{false};
    inline std::atomic<bool> storyScene{false};
    constexpr bool storyScreen(unsigned screen) {
        return screen == 0x17 || screen == 0x18 || screen == 0x1d;
    }
    // Written by the game thread, sampled by the graphics scheduler and VI.
    inline std::atomic<bool> singleRetrace{false};
}

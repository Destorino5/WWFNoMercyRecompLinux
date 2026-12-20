#pragma once

#include <chrono>
#include <cstdint>

namespace nomercy {
// No Mercy USA Rev 1 uses two alternating task descriptors per overlay.
inline constexpr uint32_t introTasks = 0x801059e0, matchTasks = 0x80158eb0;
// The unused word of G_RDPFULLSYNC. The command still completes this RSP
// list and signals the DP. Only the GPU submission waits for the last list.
inline constexpr uint32_t continueScene = 0x4e4d3630; // NM60

struct GraphicsInterval {
    unsigned retraces = 2;
    bool introWait = false;

    void latch(bool drawing, bool single) {
        // 800DA500 sends an empty task before the next entrance update.
        // Its retrace count is carried into the following draw at 80003288.
        // Two here plus one for the extra pose would take three VIs per tick.
        retraces = single && (drawing || introWait) ? 1 : 2;
        introWait = false;
    }

    uint32_t sync(uint32_t task, bool last, bool batch, bool walk = false) {
        const bool intro = task == introTasks || task == introTasks + 8;
        const bool match = task == matchTasks || task == matchTasks + 8;
        introWait = intro && last && retraces == 1;
        // The first arena pose after a cut has no previous joints. It
        // takes two retraces even on Smooth. Submit the arena, actor and
        // nameplate together there too, including on Original 30.
        const bool combine = (intro && walk) || (retraces == 1 && (intro || match));
        return batch && combine && !last ? continueScene : 0;
    }
};

struct SampleClock {
    using Clock = std::chrono::steady_clock;
    static constexpr auto tick = std::chrono::nanoseconds(1000000000 / 30);
    Clock::time_point next{};
    unsigned missed = 0;

    bool take(Clock::time_point now, bool restart) {
        if (restart || now + tick < next) {
            next = now;
            missed = 0;
        }
        const auto lag = now - next;
        const bool late = lag > std::chrono::milliseconds(21);
        if (late) {
            // The normal draw can itself consume both VIs. A 30 Hz
            // fallback would then never pay off the old deadline. Probe
            // again within four ticks and discard large stalls immediately.
            if (++missed >= 4 || lag > tick * 3) {
                next = now;
                missed = 0;
            }
            else if (lag > tick) next = now - tick;
        }
        else missed = 0;
        next += tick;
        return !late;
    }
};
}

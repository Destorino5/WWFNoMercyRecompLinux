#pragma once

#include <cstdint>

namespace RT64 {
    // The frontend and the renderer use the same check, including pipeline creation.
    bool vulkanRayTracingAvailable();

    enum class RtUpdates : uint8_t { Adaptive, Full, Reuse, Steady };

    struct RtSampling {
        RtUpdates mode;
        uint8_t divisor;

        constexpr bool everyPose() const {
            return mode != RtUpdates::Reuse;
        }

        constexpr uint32_t samples(uint32_t count) const {
            // Preserve disabled effects and keep at least one sample for active ones.
            return (count + divisor - 1) / divisor;
        }
    };

    constexpr RtSampling rtSamplingForRate(RtUpdates mode, int fps) {
        // The game normally updates at 30 Hz. Use the selected presentation rate so
        // transient slow frames can't feed back into the cost of the next frame.
        const bool adaptive = mode == RtUpdates::Adaptive || mode == RtUpdates::Steady;
        const int divisor = !adaptive ? 1 : fps >= 120 ? 4 : fps >= 60 ? 2 : 1;
        return {mode, uint8_t(divisor)};
    }

    void setVulkanSampling(RtUpdates mode, int fps);
    RtSampling vulkanSampling();
}

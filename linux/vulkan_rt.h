#pragma once

namespace RT64 {
    // The frontend and the renderer use the same check, including pipeline creation.
    bool vulkanRayTracingAvailable();
    bool vulkanTraceEveryPose();
}

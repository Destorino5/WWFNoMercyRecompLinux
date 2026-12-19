#pragma once

#include "json/json.hpp"

namespace nomercy {
    inline constexpr char interpolationKey[] = "rr_interpolation";

    // Split the old 120 FPS choice before either field is read. The old
    // command line switch only seeds profiles from before the two controls.
    inline void migrateFrameRate(nlohmann::json& profile, bool legacySwitch) {
        if (!profile.is_object()) return;
        auto& base = profile["rr_option"];
        const bool split = profile.contains(interpolationKey);
        const bool old120 = base == "Smooth2x";
        if (!split) {
            profile[interpolationKey] = old120 && !legacySwitch ? "2X" : "Off";
        }
        if (old120 || (!split && legacySwitch)) base = "Manual";
    }
}

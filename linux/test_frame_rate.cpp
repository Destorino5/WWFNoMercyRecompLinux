#include "frame_rate_config.h"
#include "native60_timing.h"
#include "framerate_rules.h"
#include "wcw_test.h"

using nomercy::FrameRate;
using nomercy::Interpolation;

TEST_CASE("No Mercy: the two 60 FPS choices have different base rates") {
    const FrameRate original{false, Interpolation::Off}, original2x{false, Interpolation::Double};
    const FrameRate smooth{true, Interpolation::Off}, smooth2x{true, Interpolation::Double};
    CHECK(original.target() == 30);
    CHECK(original2x.base() == 30 && original2x.target() == 60);
    CHECK(smooth.base() == 60 && smooth.target() == 60);
    CHECK(smooth2x.base() == 60 && smooth2x.target() == 120);
}

TEST_CASE("No Mercy: old profiles retain their output targets and RT preference") {
    for (const auto& key : {"Original", "Manual", "Smooth2x"}) {
        nlohmann::json profile = {{"rr_option", key}, {"rt_updates", "Steady"}};
        nomercy::migrateFrameRate(profile, false);
        const auto base = recompui::framerate::parse_saved_option(profile["rr_option"], 60);
        CHECK((base == ultramodern::renderer::RefreshRate::Original) == (std::string(key) == "Original"));
        CHECK(profile["rr_interpolation"] == (std::string(key) == "Smooth2x" ? "2X" : "Off"));
        CHECK(profile["rt_updates"] == "Steady");
    }
}

TEST_CASE("No Mercy: --native-60 seeds only older profiles") {
    nlohmann::json profile = {{"rr_option", "Smooth2x"}};
    nomercy::migrateFrameRate(profile, true);
    CHECK(profile["rr_option"] == "Manual");
    CHECK(profile["rr_interpolation"] == "Off");
    for (const auto& base : {"Original", "Manual"}) {
        for (const auto& multiplier : {"Off", "2X"}) {
            profile = {{"rr_option", base}, {"rr_interpolation", multiplier}};
            const auto before = profile;
            nomercy::migrateFrameRate(profile, true);
            nomercy::migrateFrameRate(profile, false);
            CHECK(profile == before);
        }
    }
}

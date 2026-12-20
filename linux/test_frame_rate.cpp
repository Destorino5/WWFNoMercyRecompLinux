#include "prop_motion.h"
#include "frame_rate_config.h"
#include "native60_timing.h"
#include "smooth_schedule.h"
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

TEST_CASE("Smooth entrance barrier shares the two retraces with the two poses") {
    nomercy::GraphicsInterval worker;
    for (uint32_t address : {nomercy::introTasks, nomercy::introTasks + 8}) {
        for (bool batch : {false, true}) {
            worker.latch(true, true);
            CHECK(worker.sync(address, false, batch) == (batch ? nomercy::continueScene : 0u));
            CHECK(worker.sync(address, true, batch) == 0);
            CHECK(worker.retraces == 1);
            worker.latch(false, true);
            CHECK(worker.retraces == 1);
            worker.latch(false, true);
            CHECK(worker.retraces == 2);
            worker.latch(true, false);
            CHECK(worker.sync(address, false, batch) == 0);
            CHECK(worker.sync(address, true, batch) == 0);
            CHECK(worker.sync(address, false, batch, true) == (batch ? nomercy::continueScene : 0u));
            CHECK(worker.sync(address, true, batch, true) == 0);
            worker.latch(false, false);
            CHECK(worker.retraces == 2);
        }
    }
}

TEST_CASE("Only earlier lists of known one-retrace draws can share a GPU submission") {
    nomercy::GraphicsInterval worker;
    for (uint32_t address : {nomercy::matchTasks, nomercy::matchTasks + 8}) {
        worker.latch(true, true);
        for (unsigned i = 0; i < 4; ++i) {
            CHECK(worker.sync(address, false, true) == nomercy::continueScene);
        }
        CHECK(worker.sync(address, true, true) == 0);
        worker.latch(false, true);
        CHECK(worker.retraces == 2);
        worker.latch(true, true);
        CHECK(worker.sync(address + 16, false, true) == 0);
        CHECK(worker.sync(address, false, false) == 0);
    }
}

TEST_CASE("Smooth recovers if the fallback itself takes 33 ms") {
    using namespace std::chrono_literals;
    nomercy::SampleClock clock;
    auto time = nomercy::SampleClock::Clock::time_point{};
    const auto tick = clock.tick;
    CHECK(clock.take(time, true));
    for (unsigned i = 0; i < 120; ++i) {
        time += tick;
        CHECK(clock.take(time, false));
    }
    time += tick + 31ms;
    CHECK(!clock.take(time, false));
    unsigned skipped = 1;
    for (unsigned i = 0; i < 60; ++i) {
        time += tick;
        if (!clock.take(time, false)) ++skipped;
    }
    CHECK(skipped <= 4);
    time += 1s;
    CHECK(!clock.take(time, false));
    CHECK(clock.take(time + tick, false));
    CHECK(clock.take(time + 2s, true));
}

TEST_CASE("Smooth drops one extra pose if a single retrace catches up") {
    using namespace std::chrono_literals;
    nomercy::SampleClock clock;
    auto time = nomercy::SampleClock::Clock::time_point{};
    CHECK(clock.take(time, true));
    time += clock.tick + 23ms;
    CHECK(!clock.take(time, false));
    CHECK(clock.take(time + clock.tick/2, false));
}

TEST_CASE("First load and subsequent loads agree for partial and numeric settings") {
    using json = nlohmann::json;
    for (auto base : {json{}, json(60), json("60"), json("Smooth"), json("Manual")}) {
        json j={{"rr_option",base}};
        nomercy::migrateFrameRate(j,false);
        CHECK(j["rr_option"]=="Manual" && j["rr_interpolation"]=="Off");
        const auto saved=j;
        nomercy::migrateFrameRate(j,false);
        CHECK(saved==j);
    }
    json original={{"graphics_preset","Authentic"}};
    nomercy::migrateFrameRate(original,false);
    CHECK(original["rr_option"]=="Original");
    json doubled={{"rr_option",120}};
    nomercy::migrateFrameRate(doubled,false);
    CHECK(doubled["rr_option"]=="Manual" && doubled["rr_interpolation"]=="2X");
}

TEST_CASE("No Mercy: weapon release preserves a rigid pose and skips replacements") {
    using namespace nomercy::prop;
    Sample hand{0x80092b5c, 11, 22, {1,0,0,0, 0,1,0,0, 0,0,1,0, 10,80,20,1}};
    Sample flight{0, 11, 22, {0,1,0,0, -1,0,0,0, 0,0,1,0, 30,40,10,1}};
    Matrix m{};
    CHECK(halfway(hand,flight,m));
    CHECK(m[12]==20 && m[13]==60 && m[14]==15);
    CHECK(std::abs(m[0]-.70710678f)<.0001f && std::abs(m[1]-m[0])<.0001f);
    CHECK(std::abs(m[4]+m[1])<.0001f && m[10]==1 && m[15]==1);
    auto changed=flight;
    changed.geometry++;
    CHECK(!halfway(hand,changed,m));
    changed=flight;
    changed.object++;
    CHECK(!halfway(hand,changed,m));
    changed=flight;
    changed.world[13]+=400;
    CHECK(!halfway(hand,changed,m));
    changed=hand;
    changed.world[0]=changed.world[5]=-1;
    CHECK(!halfway(hand,changed,m));
}

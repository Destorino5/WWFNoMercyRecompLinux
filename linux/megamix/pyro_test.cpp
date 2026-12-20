#include "pyro.h"
#include "wcw_test.h"
#include <limits>

using namespace megamix::pyro;

TEST_CASE("Pyro only accepts registered effects on RAW and supported rigs") {
    CHECK(kKane != kTazz);
    CHECK(lookup(0) == nullptr);
    for (const auto &effect : effects) {
        CHECK(lookup(effect.id) == &effect);
        setCue(effect.id, true, 0.0f);
        CHECK_EQ(readCue().id, effect.id);
        CHECK_EQ(readCue().rig(), effect.id == kKane ? 1u : 2u);
        setCue(effect.id, false, 0.3f);
        CHECK_EQ(readCue().id, 0u);
    }
    setCue(kKane, true, 0.658f, true);
    CHECK_EQ(readCue().rig(), 3u);
    CHECK_NEAR(readCue().seconds, 0.658, 0.000002);
    setCue(kTazz, true, 0.3f, true);
    CHECK_EQ(readCue().id, 0u);
    setCue(0x5059FFFFu, true, 0.1f);
    CHECK_EQ(readCue().id, 0u);
}

TEST_CASE("A cut or invalid clock clears fire, smoke and light together") {
    for (float time : {-0.2f, lifetime, std::numeric_limits<float>::infinity(),
                       std::numeric_limits<float>::quiet_NaN()}) {
        setCue(kKane, true, 0.3f, true);
        CHECK_EQ(readCue().rig(), 3u);
        setCue(kKane, true, time);
        CHECK_EQ(readCue().id, 0u);
        CHECK_EQ(readCue().rig(), 0u);
        CHECK_EQ(readCue().seconds, 0.0f);
    }
    setCue(kTazz, true, 1.0f);
    setCue(0, true, 0.0f);
    CHECK_EQ(readCue().rig(), 0u);
}

TEST_CASE("Only one projection emits per layer, with consistent subframe lighting") {
    Frame f;
    f.begin(23, 85, 1.0f, {kTazz, 0.30f});
    CHECK(f.choose());
    CHECK(!f.choose());
    f.begin(23, 86, 1.0f, {kKane, 0.70f});
    CHECK(!f.choose());
    CHECK_EQ(f.draw.rig(), 2u);
    f.begin(24, 88, 0.5f, {kTazz, 0.34f});
    CHECK(f.choose());
    CHECK_NEAR(f.draw.seconds, 0.32f, 0.000001);
    f.begin(24, 88, 1.0f, {});
    CHECK(f.choose());
    CHECK_NEAR(f.draw.seconds, 0.34f, 0.000001);
    f.begin(25, 90, 0.5f, {});
    CHECK(!f.choose());
}

TEST_CASE("Interpolation respects pauses, phase resets, long gaps and camera cuts") {
    Frame f;
    f.begin(1, 42, 1.0f, {kKane, 0.1f});
    f.begin(2, 47, 0.5f, {kKane, 0.1f});
    CHECK_EQ(f.draw.seconds, 0.1f);
    f.begin(3, 50, 0.5f, {kKane, 0.0f});
    CHECK_EQ(f.draw.seconds, 0.0f);
    f.begin(4, 54, 0.5f, {kKane, 0.5f});
    CHECK_EQ(f.draw.seconds, 0.5f);
    f.begin(5, 57, 0.5f, {kKane, 0.52f, true});
    CHECK_EQ(f.draw.seconds, 0.52f);
    f.begin(6, 61, 0.5f, {kTazz, 0.54f});
    CHECK_EQ(f.draw.seconds, 0.54f);
}

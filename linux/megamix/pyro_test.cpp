#include "pyro.h"
#include "wcw_test.h"
#include <limits>

using namespace megamix::pyro;

TEST_CASE("Pyro only accepts registered effects on supported rigs") {
    CHECK(kKane != kTazz);
    CHECK(kTazzExplosion != kTazz && kTazzExplosion != kKane);
    CHECK(lookup(0) == nullptr);
    for (const auto &effect : effects) {
        CHECK(lookup(effect.id) == &effect);
        setCue(effect.id, true, 0.0f);
        CHECK_EQ(readCue().id, effect.id);
        CHECK_EQ(readCue().rig(), effect.id==kKane ? 1u : effect.id==kDiamond ? 4u :
                 effect.id==kWater ? 5u : effect.id==kCanopy ? 7u :
                 (effect.id==kDudleys || effect.id==kDudleySky) ? 64u : effect.id==kJericho ? 65u :
                 effect.id==kOriginal2 ? 66u : effect.id==kOriginal7 ? 67u :
                 effect.id==kHaze ? 68u : effect.id==kBooker ? 69u :
                 effect.id==kGlacier ? 16384u : effect.id==kGoldberg ? 70u : effect.id==kGraves ? 71u : 2u);
        setCue(effect.id, false, 0.3f);
        CHECK_EQ(readCue().id, 0u);
    }
    setCue(kWater,true,6.2f,true);
    CHECK_EQ(readCue().rig(),6u);
    CHECK_NEAR(readCue().seconds,6.2,0.00001);
    setCue(kCanopy,true,8.f);
    CHECK_EQ(readCue().rig(),7u);
    setCue(kDiamond, true, 0.25f, false, -1.f, true);
    CHECK_EQ(readCue().id, kDiamond);
    CHECK_EQ(readCue().shaderRig() & 39u, 36u);
    setCue(kDiamond, true, 0.25f, true);
    CHECK_EQ(readCue().id, 0u);
    setCue(kKane, true, 0.658f, true);
    CHECK_EQ(readCue().rig(), 3u);
    CHECK_NEAR(readCue().seconds, 0.658, 0.000002);
    setCue(kTazz, true, 0.3f, true);
    CHECK_EQ(readCue().id, 0u);
    setCue(kTazzExplosion, true, 0.3f, true);
    CHECK_EQ(readCue().id, 0u);
    setCue(0x5059FFFFu, true, 0.1f);
    CHECK_EQ(readCue().id, 0u);
}

TEST_CASE("Tazz volleys, overlapping centre burst and its smoke tail use independent clocks") {
    for (unsigned shot = 0; shot <= 10; ++shot) {
        const float age = shot * 28.0f / 30.0f;
        setCue(kTazz, true, age);
        const Cue cue = readCue();
        CHECK_EQ(cue.id, kTazz);
        CHECK_EQ(cue.rig(), 2u);
        CHECK_NEAR(cue.seconds, age, 0.00013);
        CHECK_EQ(cue.explosionSeconds, -1.f);
    }
    setCue(kTazz, true, 10.f, false, 0.f);
    CHECK_EQ(readCue().id, kTazz);
    CHECK_EQ(readCue().seconds, 10.f);
    CHECK_EQ(readCue().explosionSeconds, 0.f);
    setCue(kTazz, true, 13.1f, false, 3.1f);
    CHECK_NEAR(readCue().seconds, 13.1f, 0.00013);
    CHECK_NEAR(readCue().explosionSeconds, 3.1f, 0.00013);
    setCue(kTazz, true, lastFountain + lifetime, false, 4.f);
    CHECK_EQ(readCue().id, kTazzExplosion);
    CHECK_EQ(readCue().seconds, -1.f);
    CHECK_EQ(readCue().explosionSeconds, 4.f);
    setCue(kTazz, true, -1.f, false, 0.2f);
    CHECK_EQ(readCue().id, kTazzExplosion);
    setCue(kTazz, true, -1.f, false, lifetime);
    CHECK_EQ(readCue().id, 0u);
    setCue(kTazz, false, 10.1f, false, 0.1f);
    CHECK_EQ(readCue().id, 0u);
    setCue(kKane, true, 0.30f, true, 0.25f);
    CHECK_EQ(readCue().explosionSeconds, -1.f);
    setCue(kTazz, true, 1.20f, false, std::numeric_limits<float>::quiet_NaN());
    CHECK_EQ(readCue().id, kTazz);
    CHECK_EQ(readCue().explosionSeconds, -1.f);
    setCue(0, false, 0);
}

TEST_CASE("The incoming flare can run alone and hand off at impact without resetting the battery") {
    Frame f;
    setCue(kDudleySky,true,-1.f,false,.90f,true);
    f.begin(1,42,1.f,readCue());
    setCue(kDudleySky,true,-1.f,false,.94f,true);
    f.begin(2,43,.5f,readCue());
    CHECK_EQ(f.draw.id,kDudleySky);
    CHECK_NEAR(f.draw.explosionSeconds,.92,.00013);
    CHECK_EQ(f.draw.seconds,-1.f);
    CHECK_EQ(f.draw.groups,0u);
    CHECK(f.draw.flat);
    setCue(kDudleySky,true,0.f,false,1.f,true,0,1);
    f.begin(3,44,1.f,readCue());
    CHECK_EQ(f.draw.seconds,0.f);
    CHECK_EQ(f.draw.explosionSeconds,1.f);
    CHECK_EQ(f.draw.groups,1u);
    setCue(kDudleySky,true,.26f,false,1.26f,true,0,1);
    f.begin(4,45,1.f,readCue());
    setCue(kDudleys,true,.30f,false,-1.f,true,0,1);
    f.begin(5,46,.5f,readCue());
    CHECK_NEAR(f.draw.seconds,.28,.00013);
    CHECK_EQ(f.draw.explosionSeconds,-1.f);
    CHECK_EQ(f.draw.shaderRig()>>11,1u);
    setCue(0,false,0);
}

TEST_CASE("A burst starting behind the last volley is interpolated only after ignition") {
    Frame f;
    f.begin(1, 42, 1.f, {kTazz, 9.96f});
    f.begin(2, 47, 0.5f, {kTazz, 10.f, false, 0.f});
    CHECK_NEAR(f.draw.seconds, 9.98, 0.00001);
    CHECK_EQ(f.draw.explosionSeconds, 0.f);
    f.begin(3, 50, 0.5f, {kTazz, 10.04f, false, 0.04f});
    CHECK_NEAR(f.draw.seconds, 10.02, 0.00001);
    CHECK_NEAR(f.draw.explosionSeconds, 0.02, 0.00001);
    f.begin(4, 55, 0.5f, {});
    CHECK_EQ(f.draw.explosionSeconds, -1.f);
    CHECK(!f.choose());
}

TEST_CASE("Walk light can bridge the aisle without activating a pyro draw") {
    setCue(0, false, 0);
    setWalkLight(true);
    Frame f;
    f.begin(1, 42, 1.f, readCue());
    CHECK_EQ(f.draw.id, 0u);
    CHECK(!f.choose());
    CHECK_EQ(f.draw.shaderRig(), 16u);
    setCue(kKane, true, 0.5f, true);
    CHECK_EQ(readCue().shaderRig(), (extended() ? 27u : 19u));
    setWalkLight(false);
    setCue(0, false, 0);
    CHECK_EQ(readCue().shaderRig(), 0u);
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

TEST_CASE("Kane posts follow the Nitro and No Mercy canvas passes only") {
    auto pass=[](std::initializer_list<unsigned> calls) {
        return canvasPass(calls.size(), [&](unsigned i){return calls.begin()[i];});
    };
    CHECK(pass({4,4,4,4,8}));
    CHECK(pass({4,2,4,4,4,16}));
    CHECK(!pass({4,2,4,4,4,8}));
    CHECK(pass({2,2,2,2,2,2,2,2,8}));
    CHECK(!pass({4,4,4,4}));
    CHECK(!pass({4,4,4,4,4}));
    CHECK(!pass({4,4,4,2,8}));
    CHECK(!pass({8,8,12,12}));
}

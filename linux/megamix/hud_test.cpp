#include "hud.h"
#include "wcw_test.h"

namespace {
    using namespace nomercy::hud;

    // Synthetic geometry, with no game image data or RDRAM required.
    void span(Pixels &p, int start, int y, int count, uint8_t gray) {
        for (int x = start; x < start + count; ++x) {
            auto *q = &p[4 * (y * 128 + x)];
            q[0] = q[1] = q[2] = gray;
            q[3] = 255;
        }
    }

    Pixels plateFixture() {
        Pixels p(128 * 16 * 4);
        for (int y = 2; y < 14; ++y) {
            span(p, 3, y, 100, y == 13 ? 115 : 33);
            span(p, 3, y, 2, 198);
            span(p, 101, y, 2, 198);
            span(p, 47, y, 2, 255);
        }
        return p;
    }

    Pixels meterFixture(int left) {
        Pixels p(128 * 16 * 4);
        for (int y = 0; y < 16; ++y)
            span(p, 0, y, 96, 20);
        span(p, left, 5, 62, 83);
        span(p, left, 13, 62, 240);
        return p;
    }
}

TEST_CASE("Megamix HUD: timer and tag call scale at each supported density") {
    CHECK_EQ(clockIndex(0), -1);
    CHECK_EQ(clockIndex(getIn), -1);
    CHECK_EQ(clockIndex(0x6de90af3d2573519ULL), 9);
    for (unsigned s : {4u, 8u, 12u}) {
        const auto clock = lettering(0, s);
        CHECK_EQ(clock.size(), 16u * 16 * 4 * s * s);
        CHECK_EQ(lettering(12, s).size(), 32u * 16 * 4 * s * s);
        CHECK_EQ(clock[3], 0);
        CHECK(clock[4 * (8*s * 16*s + 8*s)] < 60);
        CHECK(clock[4 * (8*s * 16*s + 5*s)] > 220);
    }
}

TEST_CASE("Megamix HUD: generate from the current name and preserve transparent margins") {
    auto pixels = plateFixture();
    CHECK(Strip{pixels}.plate());
    constexpr unsigned s = 4;
    const auto rendered = remaster(pixels, s);
    CHECK_EQ(rendered.size(), 128u * 16 * 4 * s * s);
    if (!rendered.empty()) {
        CHECK_EQ(rendered[3], 0);
        CHECK_EQ(rendered[4 * (8*s * 128*s + 3*s)], 198);
        CHECK_EQ(rendered[4 * (8*s * 128*s + 48*s)], 255);
    }
    span(pixels, 7, 2, 2, 255);
    CHECK(Strip{pixels}.plate());
    CHECK_EQ(Strip{pixels}.background(2), 33);
    span(pixels, 102, 6, 1, 50);
    CHECK(remaster(pixels, s).empty());
}

TEST_CASE("Megamix HUD: controller marker follows the texture on either side") {
    for (int x : {7, 27}) {
        auto pixels = meterFixture(x);
        const int badge = x == 27 ? 8 : 80;
        CHECK_EQ(Strip{pixels}.gauge(), x);
        CHECK(remaster(pixels, 8).empty());
        span(pixels, badge+3, 4, 3, 240);
        span(pixels, badge+3, 13, 2, 240);
        CHECK_EQ(Strip{pixels}.marker(x), 1);
        span(pixels, badge+1, 13, 6, 240);
        CHECK_EQ(Strip{pixels}.marker(x), 2);
        CHECK_EQ(remaster(pixels, 4).size(), 128u * 16 * 4 * 4 * 4);

        // A tag switch can put the third and fourth players, or a CPU,
        // at either end of the HUD with the same frame and player colour.
        span(pixels, badge+4, 13, 3, 20);
        span(pixels, badge+1, 3, 4, 240);
        span(pixels, badge+5, 8, 1, 240);
        CHECK_EQ(Strip{pixels}.marker(x), 3);
        span(pixels, badge+5, 8, 1, 20);
        span(pixels, badge+2, 8, 1, 240);
        CHECK_EQ(Strip{pixels}.marker(x), 11);
        span(pixels, badge+1, 10, 6, 240);
        CHECK_EQ(Strip{pixels}.marker(x), 4);

        span(pixels, x+18, 5, 1, 0);
        CHECK_EQ(Strip{pixels}.gauge(), -1);
    }
}

TEST_CASE("Megamix HUD: malformed inputs and unrelated tiles stay untouched") {
    CHECK(remaster({}, 8).empty());
    CHECK(remaster(Pixels(128 * 16 * 4, 255), 8).empty());
    CHECK(remaster(plateFixture(), 0).empty());
    CHECK(remaster(plateFixture(), 99).empty());
}

TEST_CASE("Megamix HUD: the classic option does not allocate an atlas") {
    Atlas classic(0);
    CHECK(classic.call.empty());
    CHECK(classic.clock[0].empty());
    CHECK(classic.face.empty());
    CHECK(classic.glow.empty());
    Atlas art(4);
    CHECK_EQ(art.call.size(), 32u * 16 * 4 * 4 * 4);
    for (const auto &glyph : art.clock)
        CHECK_EQ(glyph.size(), 16u * 16 * 4 * 4 * 4);
}

TEST_CASE("Megamix HUD: opening call keeps its face and halo registered") {
    constexpr unsigned s = 4;
    Atlas atlas(s);
    CHECK_EQ(atlas.face.size(), 128u * 32 * 4 * s * s);
    CHECK_EQ(atlas.glow.size(), atlas.face.size());
    auto alpha = [](unsigned x, unsigned y) {
        return 4 * (128 * s * y * s + x * s) + 3;
    };
    CHECK_EQ(atlas.face[alpha(30, 9)], 255);
    CHECK_EQ(atlas.glow[alpha(30, 9)], 255);
    CHECK_EQ(atlas.face[alpha(30, 6)], 0);
    CHECK(atlas.glow[alpha(30, 6)] > 0);
    CHECK_EQ(atlas.glow[alpha(30, 1)], 0);
}

#include "match_hud.h"
#include "wcw_test.h"

using RT64::WcwLogic::HudAnchor;
using nomercy::matchHudAnchor;

TEST_CASE("No Mercy tag HUD: nameplates, meters and fills keep the same side in separate passes") {
    CHECK(matchHudAnchor({45, 35, 166, 44}, 480) == HudAnchor::Left);
    CHECK(matchHudAnchor({48, 20, 176, 36}, 480) == HudAnchor::Left);
    CHECK(matchHudAnchor({77, 28, 107, 32}, 480) == HudAnchor::Left);
    CHECK(matchHudAnchor({331.9f, 35, 452.9f, 44}, 480) == HudAnchor::Right);
    CHECK(matchHudAnchor({334.9f, 20, 462.9f, 36}, 480) == HudAnchor::Right);
    CHECK(matchHudAnchor({45, 194, 166, 203}, 480) == HudAnchor::Left);
    CHECK(matchHudAnchor({48, 203, 176, 219}, 480) == HudAnchor::Left);
    CHECK(matchHudAnchor({332, 194, 453, 203}, 480) == HudAnchor::Right);
    CHECK(matchHudAnchor({335, 203, 463, 219}, 480) == HudAnchor::Right);
    CHECK(matchHudAnchor({364, 211, 399, 215}, 480) == HudAnchor::Right);
}

TEST_CASE("No Mercy tag HUD: flashing partner commands cannot pull the clock to either side") {
    CHECK(matchHudAnchor({144, 203, 208, 219}, 480) == HudAnchor::Left);
    CHECK(matchHudAnchor({278, 203, 342, 219}, 480) == HudAnchor::Right);
    for (float x : {204.f, 219.f, 232.f, 245.f, 260.f}) {
        CHECK(matchHudAnchor({x, 208, x + 16, 224}, 480) == HudAnchor::Centre);
    }
}

TEST_CASE("No Mercy tag HUD: leave other resolutions, wide overlays and central notices alone") {
    CHECK(!matchHudAnchor({48, 20, 176, 36}, 320));
    CHECK(!matchHudAnchor({0, 194, 480, 219}, 480));
    CHECK(!matchHudAnchor({144, 194, 336, 219}, 480));
    CHECK(!matchHudAnchor({150, 92, 240, 119}, 480));
}

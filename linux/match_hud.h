#pragma once

#include <optional>
#include "common/rt64_wcw_logic.h"

namespace nomercy {
    // Coordinates in No Mercy's 480 x 240 match buffer, before VI scaling.
    // A plate includes transparent padding. When a partner command flashes,
    // grouping touching boxes would merge both plates with the centre clock.
    inline std::optional<RT64::WcwLogic::HudAnchor> matchHudAnchor(
            const RT64::WcwLogic::HudBox& box, float width) {
        using RT64::WcwLogic::HudAnchor;
        if (width != 480.f || box.right - box.left > 129.f) return {};
        // The five digits/separator are 16 px tiles. Keep the clock separate
        // even when the caller submits only a fragment of the HUD.
        if (box.top >= 207.f && box.bottom <= 225.f &&
            box.left >= 203.f && box.right <= 277.f) return HudAnchor::Centre;

        const bool topRow = box.top >= 19.f && box.bottom <= 45.f;
        const bool bottomRow = box.top >= 193.f && box.bottom <= 220.f;
        if (!topRow && !bottomRow) return {};
        // Use the sprite origin. The left prompt's texture can extend well
        // past the last visible letter. Leave central notices to RT64.
        if (box.left >= 40.f && box.left < 200.f) return HudAnchor::Left;
        if (box.left >= 270.f && box.right <= 465.f) return HudAnchor::Right;
        return {};
    }
}

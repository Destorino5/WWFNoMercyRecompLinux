#pragma once

#include <cstdint>
#include <span>

namespace megamix {
    // Both views share the centre of the Nitro portal.
    constexpr int nitroStageOffset = 2490 - 190;
    // Install from a canonical, big-endian NW2E ROM before starting game threads.
    // All imported assets are local to this process and the user's cartridge.
    void initSurvivorScreen(std::span<const std::uint8_t> rom);
    bool initNitro(std::span<const std::uint8_t> rom);
    bool nitroReady();
    bool initNitroLocal(std::span<const std::uint8_t> noMercy);
}

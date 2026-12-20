#pragma once

#include <cstdint>
#include <span>

namespace megamix {
    // Install from a canonical, big-endian NW2E ROM before starting game threads.
    // All imported assets are local to this process and the user's cartridge.
    bool initNitro(std::span<const std::uint8_t> rom);
    bool nitroReady();
    bool initNitroMenu(std::span<const std::uint8_t> noMercy);
}

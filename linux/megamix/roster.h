#pragma once
#include "registry.h"
#include <cstdint>

namespace megamix::roster {
// Persistent catalogue keys, 16-bit exhibition IDs and dense menu indices
// have different ranges. Never narrow a persistent key into game RAM.
inline constexpr unsigned stockPages = 12, pageSize = 9, rowSize = 56;
inline constexpr unsigned firstId = 0x0d01, firstIndex = 0x66;
inline constexpr unsigned portraitFile = 0x7100;
inline constexpr unsigned count = 1; // one installed Revenge profile
inline constexpr unsigned pageCount = (count + pageSize - 1) / pageSize;
constexpr bool imported(unsigned id) { return id - firstId < count; }
constexpr Wrestler resolve(unsigned id) {
    return imported(id) ? Wrestler::Ddp : static_cast<Wrestler>(id);
}
constexpr unsigned participant(Wrestler w) {
    return w == Wrestler::Ddp ? firstId : unsigned(w);
}
void loadPortrait();
void begin();
void update(uint8_t* ram);
bool preview(unsigned actor);
struct Actor {
    unsigned id = 0, attire = 0;
};
Actor model(const uint8_t* ram, unsigned actor);
unsigned commandOwner(const uint8_t* ram, unsigned player);
}

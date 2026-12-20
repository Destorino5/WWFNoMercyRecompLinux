#pragma once
#include "registry.h"

namespace megamix::venue {
constexpr unsigned badge = 0x70c0, label = 0x70c1, preview = 0x70c2;
constexpr unsigned count = 20, numbered = 0x7120, brand = numbered+count, track = brand+2;
constexpr bool nitro(Venue v) { return unsigned(v)-unsigned(Venue::Nitro)<count; }
void reset();
Venue selected(unsigned stock);
unsigned open(uint8_t* ram, unsigned cursor, unsigned unlocked);
}

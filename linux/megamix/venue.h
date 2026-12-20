#pragma once
#include "registry.h"

namespace megamix::venue {
constexpr unsigned badge = 0x70c0, label = 0x70c1, preview = 0x70c2;
constexpr unsigned reserved = 20, numbered = 0x7120, brand = numbered+reserved, track = brand+2;
#ifdef NM_MEGAMIX_CAPACITY_TEST
constexpr unsigned count = reserved;
#else
constexpr unsigned count = 1;
#endif
constexpr bool nitro(Venue v) { return unsigned(v)-unsigned(Venue::Nitro)<count; }
void reset();
Venue selected(unsigned stock);
unsigned open(uint8_t* ram, unsigned cursor, unsigned unlocked);
}

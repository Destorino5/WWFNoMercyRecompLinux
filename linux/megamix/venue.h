#pragma once
#include "registry.h"

namespace megamix::venue {
constexpr unsigned badge = 0x70c0, label = 0x70c1, preview = 0x70c2;
void reset();
Venue selected(unsigned stock);
unsigned open(uint8_t* ram, unsigned cursor, unsigned unlocked);
}

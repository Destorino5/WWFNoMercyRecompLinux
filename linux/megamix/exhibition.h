#pragma once
#include "display.h"
#include <array>
#include <atomic>

namespace megamix::exhibition {
// The game thread publishes the current selection context. Read controller
// buttons after remapping, before they reach the N64 menu's edge detector.
inline std::atomic<unsigned> context{}, toggle{};
inline void filter(unsigned pad, uint16_t& buttons) {
    constexpr unsigned up=0x800, down=0x400, l=0x20, r=0x10, z=0x2000, b=0x4000;
    thread_local std::array<unsigned,4> previous{}, blocked{};
    if (pad>=4) return;
    unsigned pressed=buttons & ~previous[pad];
    previous[pad]=buttons;
    const auto state=context.load();
    blocked[pad]&=buttons;
    if (!state || (state>>16)!=pad+1) { blocked[pad]=0; return; }
    const bool arena=state&1, browse=state&2, first=state&4, last=state&8;
    const unsigned prev=arena?up:l, next=arena?down:r;
    // Add the guest page between the last and first stock pages. Z is
    // also a shortcut from any page. No page index escapes to the guest.
    const unsigned enter=z|(first?prev:0)|(last?next:0);
    if (pressed & (browse ? z|prev|next|b : enter)) {
        toggle.store(state);
        blocked[pad]|=pressed & (z|prev|next|b);
    }
    buttons &= ~blocked[pad];
    if (browse) buttons &= 0x8000; // only Confirm belongs to the native selection handler
}
}

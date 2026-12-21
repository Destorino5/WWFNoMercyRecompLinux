#pragma once
#include "registry.h"
#include <cstdint>
#include <string>

namespace megamix::roster {
// Persistent catalogue keys, 16-bit exhibition IDs and dense menu indices
// have different ranges. Never narrow a persistent key into game RAM.
inline constexpr unsigned stockPages = 12, pageSize = 9, rowSize = 56;
inline constexpr unsigned firstId = 0x0d01, firstIndex = 0x66;
inline constexpr unsigned portraitFile = 0x7100;
// Reserve the old IDs for saved 4.4 events. Only the standalone capacity
// tests expose numbered entries to the menu and Random.
inline constexpr unsigned reserved = 50;
#ifdef NM_MEGAMIX_CAPACITY_TEST
inline constexpr unsigned count = reserved;
#else
inline constexpr unsigned count = 1;
#endif
inline constexpr unsigned pageCount = (count + pageSize - 1) / pageSize;
constexpr bool imported(unsigned id) { return id - firstId < reserved; }
constexpr Wrestler resolve(unsigned id) {
    return imported(id) ? Wrestler::Ddp : static_cast<Wrestler>(id);
}
constexpr unsigned participant(Wrestler w) {
    return w == Wrestler::Ddp ? firstId : unsigned(w);
}
std::string displayName(unsigned id, bool abbreviated);
void loadPortrait();
void begin();
// Temporary exhibition participants use the factory CAW profile and
// command readers. They have no save slot, select page or random entry.
constexpr bool pyroGuest(unsigned id) { return id==0xe02 || id==0xe03 || id==0xe07; }
void pyroGuests(bool enabled);
void update(uint8_t* ram);
bool preview(unsigned actor);
struct Actor {
    unsigned id = 0, attire = 0;
};
Actor model(const uint8_t* ram, unsigned actor);
unsigned commandOwner(const uint8_t* ram, unsigned player);
}

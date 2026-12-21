#pragma once
#include "registry.h"
#include <cstdint>
#include <string>
#include <span>
#include <array>

namespace megamix::roster {
// Persistent catalogue keys, 16-bit exhibition IDs and dense menu indices
// have different ranges. Never narrow a persistent key into game RAM.
inline constexpr unsigned stockPages = 12, pageSize = 9, rowSize = 56;
inline constexpr unsigned firstId = 0x0d01, firstIndex = 0x66;
inline constexpr unsigned portraitFile = 0x7100;
// Reserve the old IDs for saved 4.4 events. Only the standalone capacity
// tests expose numbered entries to the menu and Random.
inline constexpr unsigned reserved = 50;
// Source ID4, moveset file, entrance and in-ring motions, measurements.
// Keep stable keys independent of the donor's group order and of WWF IDs.
struct Import {
    const char *name, *shortName, *slug;
    unsigned source, moves, stage, salute, inches, pounds;
};
inline constexpr Import imports[]{
    {"DIAMOND DALLAS PAGE","DDP",    "ddp",          0x004,0x151,0x1d11,0x1d36,77,235},
    {"RODDY PIPER",       "PIPER",  "roddy-piper",  0x007,0x1d2,0x1d13,0x1d6c,73,227},
    {"GOLDBERG",          "GOLDBERG","goldberg",    0x00a,0x16f,0x1d14,0x1d4d,75,285},
    {"BRET HART",         "HART",   "bret-hart",    0x008,0x145,0x1d13,0x1d4b,73,234},
    {"CHRIS BENOIT",      "BENOIT", "benoit", 0x009,0x139,0x1d13,0x1d37,70,220},
    {"RICK STEINER",      "STEINER","rick-steiner", 0x005,0x1de,0x1d12,0x1d4a,71,248},
    {"FIT FINLAY",        "FINLAY", "fit-finlay",   0x101,0x163,0x1d30,0x1d45,69,231},
    {"BOOKER T",          "BOOKER T","booker-t",    0x00b,0x142,0x1d15,0x1d4e,75,258},
    {"CHRIS JERICHO",     "JERICHO","jericho",      0x303,0x187,0x1d24,0x1d3f,71,225},
};
static_assert(std::size(imports)==unsigned(Wrestler::Jericho98)-unsigned(Wrestler::Ddp)+1);
#ifdef NM_MEGAMIX_CAPACITY_TEST
inline constexpr unsigned count = reserved;
#else
inline constexpr unsigned count = std::size(imports);
#endif
inline constexpr unsigned pageCount = (count + pageSize - 1) / pageSize;
constexpr bool imported(unsigned id) { return id - firstId < reserved + std::size(imports)-1; }
constexpr unsigned edition(unsigned id) {
    return imported(id) && id >= firstId+reserved ? id-firstId-reserved+1 : 0;
}
constexpr unsigned menuId(unsigned i) {
    if constexpr (count==reserved) return firstId+i;
    return i ? firstId+reserved+i-1 : firstId;
}
constexpr Wrestler resolve(unsigned id) {
    return imported(id) ? Wrestler(unsigned(Wrestler::Ddp)+edition(id)) : static_cast<Wrestler>(id);
}
constexpr unsigned participant(Wrestler w) {
    return w>=Wrestler::Ddp && w<=Wrestler::Jericho98 ? menuId(unsigned(w)-unsigned(Wrestler::Ddp)) : unsigned(w);
}
std::string displayName(unsigned id, bool abbreviated);
void loadPortrait(std::span<const uint8_t> rom={});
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

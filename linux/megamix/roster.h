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
    {"DISCO INFERNO","DISCO","disco-inferno", 0x00c,0x157,0x1d16,0x1d4f,73,240},
    {"MENG","MENG","meng", 0x105,0x1b1,0x1d17,0x1d50,76,310},
    {"BRITISH BULLDOG","BULLDOG","bulldog", 0x10b,0x14b,0x1d1d,0x1d52,71,253},
    {"JIM NEIDHART","NEIDHART","jim-neidhart", 0x10e,0x1c3,0x1d1d,0x1d54,74,273},
    {"GLACIER","GLACIER","glacier", 0x401,0x16c,0x1d29,0x1d65,74,245},
    {"KANYON","KANYON","kanyon", 0x404,0x1b7,0x1d2b,0x1d67,77,252},
    {"SATURN","SATURN","saturn", 0x502,0x1ea,0x1d13,0x1d74,70,235},
    {"VAN HAMMER","HAMMER","van-hammer", 0x505,0x178,0x1d1d,0x1d50,78,275},
    {"YUJI NAGATA","NAGATA","yuji-nagata", 0x10d,0x1bd,0x1d1a,0x1d53,71,230},
    {"LARRY ZBYSZKO","ZBYSZKO","larry-zbyszko", 0x107,0x20e,0x1d13,0x1d4c,73,241},
    {"THE BARBARIAN","BARB","barbarian", 0x106,0x136,0x1d17,0x1d50,76,300},
    {"WRATH","WRATH","wrath", 0x403,0x20b,0x1d2a,0x1d66,80,297},
    {"LA PARKA","LA PARKA","la-parka", 0x308,0x1a5,0x1d28,0x1d63,76,232},
    {"STEVIE RAY","RAY","stevie-ray", 0x108,0x1f6,0x1d19,0x1d51,77,292},
    {"EDDY GUERRERO","EDDY","eddy-guerrero", 0x302,0x15d,0x1d23,0x1d60,69,205},
    {"PSYCHOSIS","PSYCHOSIS","psychosis", 0x309,0x1d5,0x1d23,0x1d64,70,200},
    {"REY MYSTERIO JR.","REY","rey-mysterio", 0x304,0x1ba,0x1d25,0x1d61,66,155},
    {"DEAN MALENKO","MALENKO","dean-malenko-98", 0x306,0x1ae,0x1d27,0x1d40,69,216},
    {"JUVENTUD GUERRERA","JUVI","juventud-guerrera", 0x305,0x190,0x1d26,0x1d62,65,165},
    {"ULTIMO DRAGON","ULTIMO","ultimo-dragon", 0x301,0x15a,0x1d22,0x1d5f,67,175},
    {"CHAVO GUERRERO JR.","CHAVO","chavo-guerrero", 0x307,0x14e,0x1d32,0x1d6e,68,198},
    {"ALEX WRIGHT","WRIGHT","alex-wright", 0x10f,0x12d,0x1d31,0x1d6d,73,218},
};
static_assert(std::size(imports)==unsigned(Wrestler::Wright)-unsigned(Wrestler::Ddp)+1);
#ifdef NM_MEGAMIX_CAPACITY_TEST
inline constexpr unsigned count = reserved;
#else
inline constexpr unsigned count = std::size(imports);
#endif
// The source stables have different lengths. Positions are sparse, IDs and
// participant records are dense. The numbered stress roster fills every cell.
inline constexpr unsigned starts[]{0,9,17,23,count};
inline constexpr unsigned pageCount = count==reserved ? (count+pageSize-1)/pageSize : std::size(starts)-1;
constexpr unsigned pageStart(unsigned page) {
    if constexpr (count==reserved) return page==pageCount ? count : page*pageSize;
    return starts[page];
}
static_assert([] {
    for (unsigned p=0;p<pageCount;p++)
        if (pageStart(p+1)-pageStart(p)-1 >= pageSize) return false;
    return true;
}());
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
    return w>=Wrestler::Ddp && w<=Wrestler::Wright ? menuId(unsigned(w)-unsigned(Wrestler::Ddp)) : unsigned(w);
}
constexpr bool mortis(unsigned id,unsigned attire) {
    return resolve(id)==Wrestler::Kanyon && (attire&1);
}
std::string displayName(unsigned id, bool abbreviated, unsigned attire=0);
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

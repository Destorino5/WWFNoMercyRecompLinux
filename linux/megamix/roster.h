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
inline constexpr unsigned portraitFile = 0x7500; // portraits have their own file interval, outside the venue IDs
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
    {"HOLLYWOOD HOGAN","HOGAN","hollywood-hogan", 0x201,0x181,0x1d1b,0x1d55,79,275},
    {"THE GIANT","GIANT","the-giant", 0x002,0x169,0x1d0f,0x1d47,88,540},
    {"BRIAN ADAMS","ADAMS","brian-adams", 0x20c,0x148,0x1d1d,0x1d5e,78,322},
    {"SCOTT HALL","HALL","scott-hall", 0x204,0x175,0x1d1e,0x1d58,79,287},
    {"SCOTT NORTON","NORTON","scott-norton", 0x209,0x1c6,0x1d1d,0x1d5d,75,335},
    {"BUFF BAGWELL","BAGWELL","buff-bagwell", 0x205,0x130,0x1d1f,0x1d59,75,252},
    {"ERIC BISCHOFF","BISCHOFF","eric-bischoff", 0x20d,0x13c,0x1d2e,0x1d5d,72,185},
    {"SCOTT STEINER","STEINER","scott-steiner", 0x206,0x1f0,0x1d20,0x1d5a,73,235},
    {"CURT HENNIG","HENNIG","curt-hennig", 0x207,0x17e,0x1d1d,0x1d5b,75,262},
    {"KEVIN NASH","NASH","kevin-nash", 0x203,0x1c0,0x1d1d,0x1d57,85,367},
    {"STING","STING","sting", 0x001,0x1f9,0x1d0e,0x1d46,75,252},
    {"LEX LUGER","LUGER","lex-luger", 0x003,0x1ab,0x1d10,0x1d48,76,270},
    {"MACHO MAN","SAVAGE","macho-man", 0x202,0x1ed,0x1d1c,0x1d56,73,230},
    {"KONNAN","KONNAN","konnan", 0x208,0x1a2,0x1d21,0x1d5c,74,250},
    {"RAVEN","RAVEN","raven", 0x501,0x1d8,0x1d1d,0x1d5b,73,237},
    {"LODI","LODI","lodi", 0x507,0x1a8,0x1d1d,0x1d5b,70,220},
    {"RIGGS","RIGGS","riggs", 0x504,0x1e1,0x1d1d,0x1d5b,72,224},
    {"SICK BOY","SICK BOY","sick-boy", 0x506,0x1f3,0x1d1d,0x1d5b,75,250},
    {"REESE","REESE","reese", 0x508,0x1db,0x1d13,0x1d5e,86,360},
    {"KIDMAN","KIDMAN","kidman", 0x503,0x196,0x1d2c,0x1d68,70,185},
    {"AKI MAN","AKI MAN","aki-man", 0x601,0x1b4,0x1d18,0x1cd1,73,242},
    {"SHOGUN","SHOGUN","shogun", 0x602,0x193,0x1cca,0x1cdc,72,242},
    {"EXECUTIONER","EXECUTE","executioner", 0x603,0x19f,0x1cca,0x1cde,73,260},
    {"DR. FRANK","DR.FRANK","dr-frank", 0x604,0x18d,0x1cca,0x1cda,76,280},
    {"JEKEL","JEKEL","jekel", 0x605,0x205,0x1cca,0x1cd3,74,271},
    {"MAYA INCA BOY","MIB","maya-inca-boy", 0x606,0x1fc,0x1cca,0x1ce0,75,264},
    {"HAWK HANA","HANA","hawk-hana", 0x701,0x1ff,0x1cca,0x1cd4,74,264},
    {"KIM CHEE","KIM CHEE","kim-chee", 0x702,0x19c,0x1cca,0x1ce1,78,352},
    {"DAKE KEN","KEN","dake-ken", 0x703,0x1cc,0x1cca,0x1ce2,69,231},
    {"BRICKOWSKI","BRICK","brickowski", 0x704,0x166,0x1cca,0x1ce5,69,242},
    {"MING CHEE","MING","ming-chee", 0x705,0x172,0x1cca,0x1cd2,68,264},
    {"HAN ZO MON","HAN ZO","han-zo-mon", 0x706,0x17b,0x1d27,0x1cd0,72,209},
};
static_assert(std::size(imports)==unsigned(Wrestler::HanZoMon)-unsigned(Wrestler::Ddp)+1);
#ifdef NM_MEGAMIX_CAPACITY_TEST
inline constexpr unsigned count = reserved;
#else
inline constexpr unsigned count = std::size(imports);
#endif
// The source stables have different lengths. Positions are sparse, IDs and
// participant records are dense. The numbered stress roster fills every cell.
inline constexpr unsigned starts[]{0,9,17,23,31,40,45,51,57,count};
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
    return w>=Wrestler::Ddp && w<=Wrestler::HanZoMon ? menuId(unsigned(w)-unsigned(Wrestler::Ddp)) : unsigned(w);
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

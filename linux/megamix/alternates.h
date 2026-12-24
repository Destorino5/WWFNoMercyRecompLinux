#pragma once
#include <array>
#include <cstdint>

namespace megamix::alternates {
// Stable identities occupy their own ID block, outside all saved WCW
// ordinals, the factory CAWs and the temporary exhibition participants.
struct Person {
    uint16_t parent;
    uint8_t index, type, types;
    const char* slug;
    constexpr unsigned sourceType(unsigned n) const {
        return type + (types==2 ? 2*(n&1) : 0);
    }
};
inline constexpr Person people[]{
    {0x609,49,1,2,"funaki"}, {0x704,53,1,2,"debra"},
    {0x801,56,1,2,"jacqueline"}, {0x804,59,1,2,"fabulous-moolah"},
    {0x903,63,1,1,"howard-finkel"}, {0x903,63,2,1,"paul-bearer"},
    {0x903,63,3,1,"michael-cole"}, {0x904,64,1,1,"jerry-lawler"},
    {0x904,64,2,1,"pat-patterson"}, {0x904,64,3,1,"gerald-brisco"}
};
inline constexpr unsigned first=0xf01;
#ifdef NM_MEGAMIX_CAPACITY_TEST
inline constexpr unsigned count=0;
#else
inline constexpr unsigned count=std::size(people);
#endif
inline constexpr unsigned pages=count?1:0;
constexpr bool separate(unsigned id) { return id-first<count; }
// Only filter new selections. A saved ordinal plus its old Type remains a
// valid native record, including in Championship scripts and old PPV cards.
constexpr bool selectable(unsigned id,unsigned type) {
    if constexpr (!count) return true;
    if (separate(id)) return type<people[id-first].types;
    for (auto& p:people) if (p.parent==id && (type==p.type ||
        (p.types==2 && type==p.type+2))) return false;
    return true;
}
}

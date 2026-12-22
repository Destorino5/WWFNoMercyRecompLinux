#pragma once
#include "registry.h"

namespace megamix::venue {
constexpr unsigned badge = 0x70c0, label = 0x70c1, preview = 0x70c2;
constexpr unsigned reserved = 20, numbered = 0x7120, brand = numbered+reserved, track = brand+2;
constexpr unsigned havocLabel=0x7140, havocPreview=havocLabel+1, havocBadge=havocPreview+6;
constexpr unsigned souledLabel=0x7148, souledPreview=souledLabel+1, souledBadge=souledPreview+6;
constexpr unsigned bashLabel=0x7270, bashPreview=bashLabel+1, bashBadge=bashPreview+6;
constexpr unsigned starLabel=0x7300, starPreview=starLabel+1, starBadge=starPreview+6;
constexpr unsigned superLabel=0x7400, superPreview=superLabel+1, superBadge=superPreview+6;
// The selector, general image cache, event card and command line share
// this table. Only the twenty reserved Nitro records use numbered labels.
struct Event {
    Venue key;
    const char *slug, *name;
    unsigned label, preview, badge;
    constexpr bool hasImage(unsigned id) const {
        return id==label || id==badge || id-preview<6;
    }
};
inline constexpr Event events[] {
    {Venue::Nitro,"nitro","WCW MONDAY NITRO",label,preview,badge},
    {Venue::Havoc,"havoc","HALLOWEEN HAVOC",havocLabel,havocPreview,havocBadge},
    {Venue::SouledOut,"souled-out","SOULED OUT",souledLabel,souledPreview,souledBadge},
    {Venue::Bash,"bash-at-the-beach","BASH AT THE BEACH",bashLabel,bashPreview,bashBadge},
    {Venue::Starrcade,"starrcade","STARRCADE",starLabel,starPreview,starBadge},
    {Venue::SuperBrawl,"superbrawl","SUPERBRAWL VIII",superLabel,superPreview,superBadge}
};
constexpr unsigned eventCount=sizeof(events)/sizeof(Event);
#ifdef NM_MEGAMIX_CAPACITY_TEST
constexpr unsigned count = reserved;
#else
constexpr unsigned count = eventCount;
#endif
constexpr bool menuImage(unsigned id) {
    if (id>=numbered && id<=track+1) return true;
    for (const auto& event:events) if (event.hasImage(id)) return true;
    return false;
}
constexpr bool nitro(Venue v) {
    for (const auto& event:events) if (v==event.key) return true;
    return count==reserved && unsigned(v)-unsigned(Venue::Nitro)<reserved;
}
void reset();
Venue selected(unsigned stock);
unsigned open(uint8_t* ram, unsigned cursor, unsigned unlocked);
}

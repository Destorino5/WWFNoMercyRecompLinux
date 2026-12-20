// The ten native Arena rows are a window onto the unlocked venues.
// Keep the eleventh object (the preview) separate from the cursor list.
#include "venue.h"
#include <array>
#include <algorithm>
#include <cstring>

namespace megamix::venue {
namespace {
constexpr unsigned capacity = 10, itemSize = 0x88, page = 0x80158978;
constexpr unsigned nitroItem = 0x650b; // 650a is the preview object.
struct List {
    std::array<uint16_t,capacity+1> tags{};
    unsigned count = 0, first = 0;
    bool nitro = false;
} list;

template<class T> T read(const uint8_t* r,unsigned p) {
    T x;
    std::memcpy(&x,r+((p & 0x7fffffu)^(4-sizeof(T))),sizeof x);
    return x;
}
void put(uint8_t* r,unsigned p,uint16_t v) {
    std::memcpy(r+((p & 0x7fffffu)^2),&v,2);
}
unsigned rows(const uint8_t* r) {
    const auto p=read<uint32_t>(r,page+20);
    return p>=0x80000400u && p<=0x80400000u-itemSize*(capacity+1) && !(p&3) ? p : 0;
}
void fill(uint8_t* r,unsigned p) {
    for (unsigned i=0;i<capacity && i+list.first<list.count;++i,p+=itemSize) {
        put(r,p+0x60,list.tags[list.first+i]);
        put(r,p+0x4a,read<uint16_t>(r,p+0x4a)&~0xf);
    }
}
}
void reset() { list={}; }
Venue selected(unsigned stock) { return list.nitro ? Venue::Nitro : Venue(stock); }

unsigned open(uint8_t* ram,unsigned cursor,unsigned unlocked) {
    const unsigned p=rows(ram);
    if (!p || !unlocked || unlocked>capacity || read<uint16_t>(ram,p+capacity*itemSize+0x60)!=0x650a) {
        reset();
        return cursor;
    }
    // The game has already removed locked entries. Preserve the actual
    // IDs, including an unlocked Armageddon with Backlash still locked.
    for (unsigned i=0;i<unlocked;i++)
        list.tags[i]=read<uint16_t>(ram,p+i*itemSize+0x60);
    list.tags[unlocked]=nitroItem;
    list.count=unlocked+1;
    unsigned index=list.nitro ? unlocked : std::min(cursor,unlocked-1);
    list.first=index>=capacity ? index+1-capacity : 0;
    fill(ram,p);
    return index-list.first;
}
}

using namespace megamix::venue;
extern "C" unsigned nm_venue_scroll(uint8_t* r,unsigned address,unsigned next) {
    if (address!=page || list.count<=capacity) return next;
    unsigned p=rows(r);
    if (!p) return next;
    // Follow the normal up/down wrap links. Scroll by one item at a
    // viewport edge, and wrap only at the ends of the entire catalogue.
    const auto old=read<uint16_t>(r,page+4);
    if (next==0 && old==capacity-1) {
        if (list.first+capacity<list.count) { ++list.first; next=old; }
        else list.first=0;
    } else if (next==capacity-1 && old==0) {
        if (list.first) { --list.first; next=0; }
        else list.first=list.count-capacity;
    } else return next;
    fill(r,p);
    return next;
}
extern "C" unsigned nm_venue_confirm(unsigned id) {
    // Only the layout goes to the original cartridge's fixed tables.
    // The venue identity survives Rules, Select, VS and a rematch.
    list.nitro=list.count && id==(nitroItem & 15);
    return list.nitro ? 0 : id;
}

// Pay Per View stores a venue in each 54-byte event. Its editor used the
// visible row number (8, 9 or 10 for Nitro, depending on unlocks). Keep the
// identity in the event, resolving to RAW only for the native layout table.
extern "C" unsigned nm_event_venue(unsigned cursor) {
    return list.nitro ? nitroItem & 15 : cursor;
}
extern "C" unsigned nm_event_layout(unsigned id) {
    list.nitro = id == (nitroItem & 15);
    return list.nitro ? 0 : id;
}
extern "C" uint32_t nm_event_name(uint8_t* r) {
    constexpr uint32_t address=0x807a2040;
    constexpr char title[17]="WCW MONDAY NITRO";
    for (unsigned i=0;i<sizeof(title);++i)
        r[((address & 0x7fffff)+i)^3]=title[i];
    return address;
}

extern "C" uint32_t nm_venue_vs(uint8_t* r, uint32_t original) {
    // Reuse the native truss, translucent strip and event logo draw.
    if (!megamix::isNitro() || original!=0x80149658 ||
        read<uint16_t>(r,original+12)!=0x4671) return original;
    constexpr unsigned group=0x807a2000;
    std::memcpy(r+0x7a2000,r+0x149658,48);
    put(r,group+12,badge);
    put(r,group+18,56);
    put(r,group+20,56);
    return group;
}

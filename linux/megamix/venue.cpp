// US Rev 1 Arena page. The game owns the ten row objects, the preview,
// cursor animation and tab navigation. Only the data behind them changes.
#include "venue.h"
#include <algorithm>
#include <array>
#include <cstring>
#include <cstdio>

namespace megamix::venue {
namespace {
constexpr unsigned capacity = 10, itemSize = 0x88, page = 0x80158978;
constexpr unsigned nitroItem = 0x650b; // 650a is the preview object.
constexpr unsigned eventBase = nitroItem & 15;
struct List {
    std::array<uint16_t,capacity> tags{};
    unsigned stockCount = 0, stockRow = 0, first = 0, wcwRow = 0;
    unsigned confirmed = 0; // native PPV catalogue ID, zero on WWF
    bool wcw = false;
    enum Motion { None, Scroll, Brand } moved = None;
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
    for (unsigned i=0;i<capacity;++i,p+=itemSize) {
        const bool hidden=i>=(list.wcw ? count : list.stockCount);
        put(r,p+0x60,list.wcw ? nitroItem : list.tags[i]);
        put(r,p+0x4a,(read<uint16_t>(r,p+0x4a)&~0xf) | unsigned(hidden));
    }
}
constexpr unsigned havocEvent=eventBase+reserved;
static_assert([] {
    for (unsigned i=1;i<eventCount;i++)
        if (unsigned(events[i].key)!=unsigned(Venue::Nitro)+reserved+i-1) return false;
    return true;
}());
bool extra(unsigned id) {
    return id-eventBase<reserved || (count!=reserved && id-havocEvent<eventCount-1);
}
unsigned menuRow(unsigned id) {
    return count==reserved ? id-eventBase : id>=havocEvent ? 1+id-havocEvent : 0;
}
}
void reset() { list={}; }
Venue selected(unsigned stock) {
    return extra(list.confirmed) ? Venue(unsigned(Venue::Nitro)+list.confirmed-eventBase) : Venue(stock);
}

unsigned open(uint8_t* ram,unsigned cursor,unsigned unlocked) {
    const unsigned p=rows(ram);
    if (!p || !unlocked || unlocked>capacity || read<uint16_t>(ram,p+capacity*itemSize+0x60)!=0x650a) {
        reset();
        return cursor;
    }
    // The game has already compacted unlocked WWF rows. Even with only
    // Armageddon unlocked, going back must restore those exact tags.
    for (unsigned i=0;i<capacity;i++)
        list.tags[i]=i<unlocked ? read<uint16_t>(ram,p+i*itemSize+0x60) : 0x6500+i;
    list.stockCount=unlocked;
    list.moved=List::None;
    list.wcw=extra(list.confirmed);
    if (list.wcw) {
        const unsigned index=menuRow(list.confirmed);
        list.first=std::clamp(list.first,index>=capacity ? index+1-capacity : 0,index);
        list.wcwRow=index-list.first;
    } else list.stockRow=std::min(cursor,unlocked-1);
    fill(ram,p);
    return list.wcw ? list.wcwRow : list.stockRow;
}
}

using namespace megamix::venue;
extern "C" int nm_venue_image(unsigned id) { return menuImage(id); }
extern "C" int nm_venue_turn(uint8_t* r,unsigned address,unsigned buttons) {
    if (address!=page || !list.stockCount || ((buttons&3)!=1 && (buttons&3)!=2)) return -1;
    const unsigned p=rows(r);
    if (!p || read<uint16_t>(r,p+capacity*itemSize+0x60)!=0x650a) return -1;
    const unsigned row=read<uint16_t>(r,page+4);
    if (list.wcw) list.wcwRow=std::min(row,std::min(capacity,count)-1);
    else list.stockRow=std::min(row,list.stockCount-1);
    list.wcw=!list.wcw;
    list.moved=List::Brand;
    fill(r,p);
    return list.wcw ? list.wcwRow : list.stockRow;
}
extern "C" int nm_venue_moved(unsigned address) {
    if (address!=page || !list.moved) return 0;
    auto motion=list.moved;
    list.moved=List::None;
    return motion;
}
extern "C" unsigned nm_venue_scroll(uint8_t* r,unsigned address,unsigned next) {
    if (address!=page || !list.wcw || !list.stockCount) return next;
    if constexpr (count<=capacity) {
        // The native cursor can wrap to row nine even when the rest
        // of the WCW list is hidden.
        if (next>=count) return next==capacity-1 && !read<uint16_t>(r,page+4) ? count-1 : 0;
        return next;
    }
    const auto old=read<uint16_t>(r,page+4);
    if (next==0 && old==capacity-1) {
        if (list.first+capacity<count) { ++list.first; next=old; }
        else list.first=0;
    } else if (next==capacity-1 && old==0) {
        if (list.first) { --list.first; next=0; }
        else list.first=count-capacity;
    } else return next;
    list.moved=List::Scroll;
    return next;
}
extern "C" unsigned nm_venue_label(uint8_t* r,unsigned item) {
    if constexpr (count==1) return label;
    const unsigned offset=item-rows(r);
    if (!list.wcw || offset>=itemSize*capacity || offset%itemSize) return label;
    if constexpr (count!=reserved) {
        const unsigned row=offset/itemSize;
        return row<eventCount ? events[row].label : label;
    }
    return numbered+list.first+offset/itemSize;
}
extern "C" unsigned nm_venue_preview(uint8_t* r) {
    if (!list.wcw || count==reserved) return preview;
    const unsigned row=read<uint16_t>(r,page+4);
    return row<eventCount ? events[row].preview : preview;
}
extern "C" unsigned nm_venue_confirm(const uint8_t* r,unsigned id) {
    // The menu item type has only four bits. Resolve through the viewport
    // before writing a layout byte, keeping the full ID on the event.
    if (list.stockCount && list.wcw && id==eventBase) {
        list.wcwRow=std::min<unsigned>(read<uint16_t>(r,page+4),std::min(capacity,count)-1);
        list.confirmed=count!=reserved && list.wcwRow ? havocEvent+list.wcwRow-1 : eventBase+list.first+list.wcwRow;
        return 0;
    }
    list.confirmed=0;
    return id;
}
extern "C" unsigned nm_event_venue(unsigned cursor) {
    return list.confirmed ? list.confirmed : cursor;
}
extern "C" unsigned nm_event_layout(unsigned id) {
    // Older PPV cards may still refer to any of the 20 temporary Nitros.
    list.confirmed=extra(id) ? (count!=reserved && id<havocEvent ? eventBase : id) : 0;
    return list.confirmed ? 0 : id;
}
extern "C" int nm_event_extra(unsigned id) { return extra(id); }
extern "C" uint32_t nm_event_name(uint8_t* r,unsigned id) {
    if (!extra(id)) return 0;
    const uint32_t address=0x807a2040+24*(id-eventBase);
    char title[24]{};
    if constexpr (count!=reserved) std::snprintf(title,sizeof(title),"%s",events[menuRow(id)].name);
    else std::snprintf(title,sizeof(title),"WCW NITRO %02u",id-eventBase+1);
    for (unsigned i=0;i<sizeof(title);++i)
        r[((address & 0x7fffff)+i)^3]=title[i];
    return address;
}

// Native 8011C5D4 quads use signed screen offsets and texture dimensions.
// The two C buttons and brand follow the preview through tab transitions.
extern "C" unsigned nm_venue_decoration(uint8_t* r,unsigned index,unsigned* rect) {
    if (!list.stockCount || index>(list.wcw && count>capacity ? 2u : 0u)) return 0;
    *rect=0x807a2240 + index*16;
    auto quad=[&](int x,int y,int w,int h,unsigned tw,unsigned th) {
        const int corners[]={x,y,0,0,x+w,y+h,int(tw),int(th)};
        for (unsigned i=0;i<8;++i) put(r,*rect+i*2,corners[i]);
    };
    if (!index) {
        quad(-51,55,102,20,128,32);
        return brand+unsigned(list.wcw);
    }
    constexpr int top=-64, height=128;
    constexpr int handle=height*capacity/count;
    const int scroll=int(list.first)*(height-handle)/(std::max(1,int(count)-int(capacity)));
    if (index==1) quad(-86,top,4,height,16,32);
    else quad(-86,top+scroll,4,handle,16,32);
    return track+index-1;
}
extern "C" uint32_t nm_venue_vs(uint8_t* r, uint32_t original) {
    // Reuse the native truss, translucent strip and event logo draw.
    if (!megamix::isNitro() || original!=0x80149658 ||
        read<uint16_t>(r,original+12)!=0x4671) return original;
    constexpr unsigned group=0x807a2000;
    std::memcpy(r+0x7a2000,r+0x149658,48);
    put(r,group+12,megamix::isSuperBrawl() ? superBadge : megamix::isStarrcade() ? starBadge : megamix::isBash() ? bashBadge : megamix::isSouledOut() ? souledBadge : megamix::isHavoc() ? havocBadge : badge);
    put(r,group+18,56);
    put(r,group+20,56);
    return group;
}

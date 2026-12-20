// Standalone synthetic Arena page. No saves or unlocks are touched.
#include "venue.h"
#include <array>
#include <cassert>
#include <cstring>
#include <cstdio>

extern "C" unsigned nm_venue_scroll(uint8_t*, unsigned, unsigned);
extern "C" unsigned nm_venue_confirm(unsigned);
extern "C" unsigned nm_event_venue(unsigned);
extern "C" unsigned nm_event_layout(unsigned);
extern "C" uint32_t nm_event_name(uint8_t*);
extern "C" uint32_t nm_venue_vs(uint8_t*, uint32_t);

static bool active;
bool megamix::isNitro() { return active; }
static uint8_t ram[0x800000];
static constexpr unsigned page=0x80158978, rows=0x801c0000;
static void put(unsigned addr,uint16_t v) {
    std::memcpy(ram+((addr&0x7fffff)^2),&v,2);
}
static uint16_t get(unsigned addr) {
    uint16_t v;
    std::memcpy(&v,ram+((addr&0x7fffff)^2),2);
    return v;
}
static unsigned tag(unsigned i) { return rows+i*0x88+0x60; }

int main() {
    using namespace megamix;
    std::memcpy(ram+0x15898c,&rows,4);
    for (unsigned mask=0;mask<4;mask++) {
        venue::reset();
        unsigned n=8;
        for (unsigned i=0;i<n;i++) put(tag(i),0x6500+i);
        if (mask&1) put(tag(n++),0x6508);
        if (mask&2) put(tag(n++),0x6509);
        for (unsigned i=n;i<10;i++) put(tag(i)-22,1);
        put(tag(10),0x650a);
        const unsigned last=std::min(9u,n);
        unsigned row=venue::open(ram,0,n);
        assert(!row);
        for (int dir : {1,-1}) {
            for (unsigned k=0;k<=n;k++) {
                unsigned index=dir==1 ? k : (n+1-k)%(n+1);
                unsigned id=index==n ? 11 : (index==8 && mask==2 ? 9 : index);
                assert(get(tag(row))==0x6500+id && get(tag(10))==0x650a);
                assert(!(get(tag(row)-22)&15));
                assert(nm_venue_confirm(id)==(id==11?0:id));
                assert(venue::selected(0)==(id==11?Venue::Nitro:Venue::Raw));
                put(page+4,row);
                unsigned next=(row+last+1+dir)%(last+1);
                assert(nm_venue_scroll(ram,page+0x20,next)==next);
                row=nm_venue_scroll(ram,page,next);
            }
            assert(!row && get(tag(row))==0x6500);
        }
        nm_venue_confirm(11);
        assert(venue::open(ram,0,n)==last && get(tag(last))==0x650b);
        unsigned saved=nm_event_venue(last);
        assert(saved==11);
        venue::reset();
        assert(!nm_event_layout(saved) && venue::selected(0)==Venue::Nitro);
        assert(nm_event_layout(4)==4 && nm_event_venue(4)==4 && venue::selected(0)==Venue::Raw);
        auto p=nm_event_name(ram);
        assert(get(p)==0x5743 && get(p+14)==0x524f && !ram[((p+16)&0x7fffff)^3]);
    }
    venue::reset();
    assert(venue::selected(4)==Venue(4));
    constexpr unsigned group=0x80149658;
    put(group+12,0x4671);
    assert(nm_venue_vs(ram,group)==group);
    active=true;
    const unsigned copy=nm_venue_vs(ram,group);
    assert(copy!=group && get(copy+12)==venue::badge && get(group+12)==0x4671);
    assert(nm_venue_vs(ram,group+48)==group+48);
    std::puts("Arena unlock combinations, scrolling, layout, re-entry and VS isolation passed.");
}

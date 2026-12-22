// Standalone synthetic Arena page. No saves or unlocks are touched.
#include "venue.h"
#include <array>
#include <cassert>
#include <cstring>
#include <cstdio>

extern "C" unsigned nm_venue_scroll(uint8_t*, unsigned, unsigned);
extern "C" unsigned nm_venue_preview(uint8_t*);
extern "C" unsigned nm_venue_confirm(const uint8_t*,unsigned);
extern "C" int nm_venue_image(unsigned);
extern "C" int nm_venue_turn(uint8_t*,unsigned,unsigned);
extern "C" int nm_venue_moved(unsigned);
extern "C" unsigned nm_venue_label(uint8_t*,unsigned);
extern "C" unsigned nm_venue_decoration(uint8_t*,unsigned,unsigned*);
extern "C" int nm_event_extra(unsigned);
extern "C" unsigned nm_event_venue(unsigned);
extern "C" unsigned nm_event_layout(unsigned);
extern "C" uint32_t nm_event_name(uint8_t*,unsigned);
extern "C" uint32_t nm_venue_vs(uint8_t*, uint32_t);

static bool active, october;
static bool january=false;
static bool july=false, december=false;
static bool february=false;
bool megamix::isSuperBrawl(){return february;}
bool megamix::isStarrcade(){return december;}
bool megamix::isBash(){return july;}
bool megamix::isSouledOut(){return january;}
bool megamix::isHavoc(){return october;}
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
        unsigned rect;
        assert(venue::open(ram,0,n)==0);
        assert(nm_venue_decoration(ram,0,&rect)==venue::brand);
        assert(!nm_venue_decoration(ram,1,&rect));
        for (int pass=0;pass<2;pass++) {
            put(page+4,0);
            for (unsigned direction : {1u,2u}) {
                assert(nm_venue_turn(ram,page,direction)==0);
                assert(nm_venue_moved(page)==2 && !nm_venue_moved(page));
            }
            put(page+4,n-1);
            assert(nm_venue_turn(ram,page,1)==0 && nm_venue_moved(page)==2);
            put(page+4,0);
            assert(nm_venue_turn(ram,page,2)==int(n-1) && nm_venue_moved(page)==2);
        }
        put(page+4,n-1);
        assert(nm_venue_turn(ram,page+4,1)<0 && nm_venue_turn(ram,page,3)<0);
        assert(nm_venue_turn(ram,page,1)==0 && nm_venue_moved(page) && !nm_venue_moved(page));
        assert(nm_venue_decoration(ram,0,&rect)==venue::brand+1);
        if constexpr (venue::count==6) {
            assert(!nm_venue_decoration(ram,1,&rect));
            assert(nm_venue_label(ram,rows)==venue::label);
            assert(!(get(tag(0)-22)&15));
            assert(nm_venue_label(ram,rows+0x88)==venue::havocLabel);
            assert(!(get(tag(1)-22)&15));
            assert(nm_venue_label(ram,rows+2*0x88)==venue::souledLabel);
            assert(nm_venue_label(ram,rows+3*0x88)==venue::bashLabel);
            assert(nm_venue_label(ram,rows+4*0x88)==venue::starLabel);
            assert(nm_venue_label(ram,rows+5*0x88)==venue::superLabel);
            for (unsigned i=6;i<10;i++) assert(get(tag(i)-22)&15);
            put(page+4,0);
            assert(nm_venue_scroll(ram,page,1)==1 && nm_venue_scroll(ram,page,9)==5);
            put(page+4,5);
            assert(nm_venue_preview(ram)==venue::superPreview);
            assert(!nm_venue_confirm(ram,11) && nm_event_venue(0)==35);
            assert(venue::selected(0)==Venue::SuperBrawl);
            put(page+4,4);
            assert(nm_venue_preview(ram)==venue::starPreview);
            assert(!nm_venue_confirm(ram,11) && nm_event_venue(0)==34);
            assert(venue::selected(0)==Venue::Starrcade);
            put(page+4,3);
            assert(nm_venue_preview(ram)==venue::bashPreview);
            assert(!nm_venue_confirm(ram,11) && nm_event_venue(0)==33);
            assert(venue::selected(0)==Venue::Bash);
            put(page+4,2);
            assert(nm_venue_preview(ram)==venue::souledPreview);
            assert(!nm_venue_confirm(ram,11) && nm_event_venue(0)==32);
            assert(venue::selected(0)==Venue::SouledOut);
            put(page+4,1);
            assert(nm_venue_preview(ram)==venue::havocPreview);
            assert(!nm_venue_confirm(ram,11) && nm_event_venue(0)==31);
            assert(venue::selected(0)==Venue::Havoc);
            put(page+4,0);
            assert(nm_venue_preview(ram)==venue::preview);
            assert(!nm_venue_confirm(ram,11) && nm_event_venue(0)==11);
            assert(nm_venue_turn(ram,page,2)==int(n-1));
            for (unsigned i=0;i<10;i++) assert(bool(get(tag(i)-22)&15)==(i>=n));
            for (unsigned id=11;id<=30;id++) {
                assert(nm_event_layout(id)==0 && venue::selected(0)==Venue::Nitro);
                assert(get(nm_event_name(ram,id)+14)==0x524f);
            }
            assert(nm_event_layout(31)==0 && nm_event_extra(31) && venue::selected(0)==Venue::Havoc);
            assert(nm_event_layout(32)==0 && nm_event_extra(32) && venue::selected(0)==Venue::SouledOut);
            assert(nm_event_layout(33)==0 && venue::selected(0)==Venue::Bash);
            assert(nm_event_layout(34)==0 && venue::selected(0)==Venue::Starrcade);
            assert(nm_event_layout(35)==0 && venue::selected(0)==Venue::SuperBrawl);
            assert(nm_event_layout(36)==36 && !nm_event_extra(36));
            continue;
        }
        assert(nm_venue_decoration(ram,1,&rect)==venue::track);
        assert(nm_venue_decoration(ram,2,&rect)==venue::track+1);
        unsigned row=0;
        for (int dir : {1,-1}) {
            for (unsigned k=0;k<20;k++) {
                const unsigned index=(dir>0 ? k : (20-k)%20);
                assert(get(tag(row))==0x650b && get(tag(10))==0x650a);
                assert(!(get(tag(row)-22)&15));
                assert(nm_venue_label(ram,rows+row*0x88)==venue::numbered+index);
                put(page+4,row);
                assert(!nm_venue_confirm(ram,11));
                const unsigned id=nm_event_venue(row);
                assert(id==11+index && nm_event_extra(id));
                assert(venue::selected(0)==Venue(unsigned(Venue::Nitro)+index));
                const unsigned name=nm_event_name(ram,id);
                assert(get(name)==0x5743 && get(name+10)==0x3030+(index+1)/10*256+(index+1)%10);
                unsigned next=(row+10+dir)%10;
                assert(nm_venue_scroll(ram,page+0x20,next)==next);
                row=nm_venue_scroll(ram,page,next);
                nm_venue_moved(page);
            }
            assert(!row && nm_venue_label(ram,rows)==venue::numbered);
        }
        put(page+4,0);
        assert(nm_venue_scroll(ram,page,9)==9);
        put(page+4,9);
        assert(nm_venue_turn(ram,page,2)==int(n-1));
        for (unsigned i=0;i<10;i++) {
            if (i<n) assert(get(tag(i))==0x6500+(i==8 && mask==2 ? 9 : i));
            assert(bool(get(tag(i)-22)&15)==(i>=n));
        }
        assert(nm_venue_confirm(ram,4)==4 && nm_event_venue(4)==4);
        put(page+4,n-1);
        assert(nm_venue_turn(ram,page,1)==9);
        put(page+4,9);
        assert(!nm_venue_confirm(ram,11) && nm_event_venue(0)==30);
        venue::reset();
        for (unsigned i=0;i<n;i++) put(tag(i),0x6500+i);
        assert(!nm_event_layout(30) && venue::open(ram,0,n)==9);
        assert(nm_venue_label(ram,rows+9*0x88)==venue::numbered+19);
        assert(nm_event_layout(4)==4 && nm_event_venue(4)==4 && venue::selected(0)==Venue::Raw);
        assert(!nm_event_extra(10) && !nm_event_extra(31) && !nm_event_name(ram,31));
    }
    venue::reset();
    assert(venue::selected(4)==Venue(4));
    constexpr unsigned group=0x80149658;
    put(group+12,0x4671);
    assert(nm_venue_vs(ram,group)==group);
    active=true;
    const unsigned copy=nm_venue_vs(ram,group);
    assert(copy!=group && get(copy+12)==venue::badge && get(group+12)==0x4671);
    october=true;
    assert(nm_venue_vs(ram,group)==copy && get(copy+12)==venue::havocBadge && get(group+12)==0x4671);
    october=false;
    july=true;
    assert(nm_venue_vs(ram,group)==copy && get(copy+12)==venue::bashBadge && get(group+12)==0x4671);
    assert(nm_venue_vs(ram,group+48)==group+48);
    for (auto event:venue::events) {
        assert(nm_venue_image(event.label) && nm_venue_image(event.badge));
        for (unsigned j=0;j<6;j++) assert(nm_venue_image(event.preview+j));
    }
    assert(!nm_venue_image(0x7280) && !nm_venue_image(0x7150));
    std::puts("Arena unlock combinations, scrolling, layout, re-entry and VS isolation passed.");
}

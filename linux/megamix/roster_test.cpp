// Standalone synthetic RAM test. No ROM or artwork required.
#include "roster.h"
#include "display.h"
#include <algorithm>
#include <cassert>
#include <cstring>
#include <iostream>
#include <vector>

extern "C" {
int nm_roster_pages(uint8_t*);
uint32_t nm_roster_list(uint8_t*);
uint32_t nm_roster_base(uint8_t*, uint32_t);
uint32_t nm_roster_cell(uint8_t*, uint32_t, uint32_t);
uint32_t nm_roster_index(uint32_t);
uint32_t nm_roster_id(uint32_t);
uint32_t nm_roster_record(uint8_t*, uint32_t, int);
uint32_t nm_roster_position(uint32_t);
uint32_t nm_roster_random(uint8_t*, uint32_t);
uint32_t nm_roster_portrait(uint32_t,uint32_t);
int nm_roster_file(uint8_t*,uint32_t,uint32_t,uint32_t);
}

using namespace megamix;
using namespace megamix::roster;
namespace {
std::vector<uint8_t> memory(8u<<20);
template<class T> T read(unsigned address) {
    T v;
    std::memcpy(&v,memory.data()+((address&0x7fffff)^(4-sizeof(T))),sizeof(T));
    return v;
}
template<class T> void write(unsigned address, T v) {
    std::memcpy(memory.data()+(address^(4-sizeof(T))),&v,sizeof(T));
}
}
int main() {
    uint8_t* r=memory.data();
    write<uint32_t>(0xa957c,1);
    write<uint16_t>(0xa9582,2);
    assert(nm_roster_pages(r)==12 && !nm_roster_index(firstId));
    assert(nm_roster_random(r,65)==0);
    begin();
    assert(nm_roster_pages(r)==12); // profile tables have not been loaded
    write<uint32_t>(0x47e90,0x80100000);
    write<uint32_t>(0x47e94,0x80200000);
    std::fill_n(r+0x100000,78*8,0x9a);
    std::fill_n(r+0x200000,216*2,0x43);
    // Observed US Rev 1 rules and participant counts. The menu must
    // resolve the imported identity before and after changing the rules.
    struct Mode { uint32_t rules; uint16_t slots; };
    constexpr Mode modes[] = {
        {0,8}, {2,4}, {4,3}, {8,3}, {0x10,2}, {0x20,4}, {0x41,2},
        {0x81,3}, {0x101,2}, {0x40200,4}, {1,8}, {1,2}
    };
    for (const auto& mode : modes) {
        write<uint32_t>(0xa957c,mode.rules);
        write<uint16_t>(0xa9582,mode.slots);
        assert(nm_roster_pages(r)==13);
        assert(read<uint16_t>(nm_roster_cell(r,12,0))==firstId);
        assert(nm_roster_random(r,65)==firstIndex);
    }
    auto before=memory;
    assert(nm_roster_pages(r)==13);
    assert(nm_roster_list(r)!=0x8015b8a0);
    for (unsigned i=0;i<12;i++) {
        assert(nm_roster_base(r,56*i)==0x800a9990);
        assert(!nm_roster_cell(r,i,0));
    }
    const auto row=nm_roster_cell(r,12,0);
    assert(row==nm_roster_base(r,12*56)+12*56);
    assert(read<uint16_t>(row)==firstId && read<uint16_t>(row+2)==firstIndex);
    assert(read<uint16_t>(row+36)==1 && read<uint8_t>(row+38)=='W');
    assert(!nm_roster_cell(r,13,0));
    for (unsigned i=1;i<9;i++) assert(nm_roster_cell(r,12,i)==0x800459a0);
    assert(nm_roster_cell(r,12,~0u)==0x800459a0);
    for (unsigned i=0;i<0x66;i++) {
        assert(!nm_roster_id(i) && !nm_roster_record(r,i,0) && !nm_roster_record(r,i,1));
    }
    assert(nm_roster_position(firstId)==0xc00);
    assert(resolve(participant(Wrestler::Ddp))==Wrestler::Ddp);
    assert(resolve(participant(Wrestler::Rock))==Wrestler::Rock);
    assert(nm_roster_id(nm_roster_index(firstId))==firstId && !nm_roster_index(firstId+1));
    for (unsigned i=0;i<65;i++) assert(nm_roster_random(r,i)==i);
    assert(nm_roster_random(r,65)==firstIndex && nm_roster_random(r,66)==0);
    auto bio=nm_roster_record(r,firstIndex,0), moves=nm_roster_record(r,firstIndex,1);
    assert(bio>=0x807c0000 && moves>=bio+78 && moves+216<=0x807d0000);
    assert(read<uint8_t>(bio)=='D' && read<uint16_t>(bio+72)==135);
    assert(read<uint8_t>(bio+74)==17 && read<uint8_t>(moves+215)==0x43);
    assert(std::equal(memory.begin(),memory.begin()+0x7c0000,before.begin()));
    assert(std::equal(memory.begin()+0x7d0000,memory.end(),before.begin()+0x7d0000));
    write<uint16_t>(0x457a4,0x1b);
    write<uint32_t>(0x1064b0,firstId);
    update(r);
    assert(preview(0) && !preview(1) && !preview(4));
    write<uint16_t>(0x457a4,0x2a);
    update(r);
    assert(!preview(0));
    display::portrait={2,2,std::vector<char>(16,char(255))};
    loadPortrait();
    assert(nm_roster_portrait(1,0x45b3)==0x45b3);
    assert(nm_roster_portrait(firstId,0x45b3)==portraitFile);
    assert(!nm_roster_file(r,0x80001000,portraitFile,0x807ffff0));
    assert(!nm_roster_file(r,0x807ffff8,portraitFile,0));
    assert(!nm_roster_file(r,0x80001000,0x45b3,0x80002000));
    assert(nm_roster_file(r,0x80001000,portraitFile,0));
    assert(read<uint32_t>(0x1004)==2096 && !read<uint32_t>(0x2000));
    assert(nm_roster_file(r,0x80001000,portraitFile,0x80002000));
    assert(read<uint32_t>(0x2000)==0x54455800 && read<uint16_t>(0x200a)==16);
    assert(read<uint16_t>(0x202e)==0);
    std::cout<<"Roster, preview, bounds, identity and texture checks passed\n";
}

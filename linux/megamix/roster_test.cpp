// Standalone synthetic RAM test. No ROM or artwork required.
#include "roster.h"
#include "catalogue.h"
extern "C" void nm_roster_loaded(unsigned);
#include "display.h"
#include <algorithm>
#include <cassert>
#include <cstring>
#include <iostream>
#include <fstream>
#include <iterator>
#include <filesystem>
#include <vector>

extern "C" {
int nm_roster_type(unsigned,unsigned);
int nm_roster_pages(uint8_t*);
uint32_t nm_roster_list(uint8_t*);
uint32_t nm_roster_base(uint8_t*, uint32_t);
uint32_t nm_roster_cell(uint8_t*, uint32_t, uint32_t);
uint32_t nm_roster_index(uint32_t);
uint32_t nm_roster_id(uint32_t);
uint32_t nm_roster_bio(uint8_t*, uint32_t, uint32_t);
uint32_t nm_roster_record(uint8_t*, uint32_t, int);
uint32_t nm_roster_position(uint8_t*,uint32_t);
unsigned nm_roster_order(uint8_t*,unsigned,int);
unsigned nm_roster_step(uint8_t*,unsigned,int);
uint32_t nm_roster_random(uint8_t*, uint32_t);
uint32_t nm_roster_portrait(uint32_t,uint32_t,uint32_t);
int nm_opening_weapon(const uint8_t*,unsigned);
int nm_entrance_prop(const uint8_t*,unsigned,int);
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
int main(int argc,char** argv) {
    uint8_t* r=memory.data();
    write<uint32_t>(0xa957c,1);
    write<uint16_t>(0xa9582,2);
    assert(nm_roster_pages(r)==12 && !nm_roster_index(firstId));
    assert(nm_roster_random(r,65)==0);
    assert(nm_roster_step(r,4,1)==5 && nm_roster_step(r,0,-1)==11);
    pyroGuests(true);
    for (unsigned id:{0xe02u,0xe03u,0xe07u}) {
        unsigned index=nm_roster_index(id);
        assert(index>=firstIndex+reserved && nm_roster_id(index)==id);
        assert(nm_roster_record(r,index,0)>=0x807c0000);
        assert(nm_roster_record(r,index,1)+216<=0x807d0000);
        assert(!nm_roster_position(r,id));
    }
    assert(!nm_roster_index(0xa01) && !nm_roster_index(0xe04));
    begin();
    assert(!nm_roster_index(0xe02));
    assert(nm_roster_pages(r)==12); // profile tables have not been loaded
    write<uint32_t>(0x47e90,0x80100000);
    write<uint32_t>(0x47e94,0x80200000);
    std::fill_n(r+0x100000,78*8,0x9a);
    std::fill_n(r+0x200000,216*2,0x43);
    for(auto& a:alternates::people) {
        for(unsigned t=0;t<4;++t) write<uint8_t>(0x100000+(4*a.index+t)*78,t+32);
        write<uint32_t>(0x200000+216*a.index,a.index);
    }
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
        assert(nm_roster_pages(r)==int(stockPages+pageCount+alternates::pages));
        assert(read<uint16_t>(nm_roster_cell(r,12,0))==firstId);
        assert(nm_roster_random(r,65)==firstIndex);
    }
    auto before=memory;
    assert(nm_roster_pages(r)==int(stockPages+pageCount+alternates::pages));
    assert(nm_roster_list(r)!=0x8015b8a0);
    const unsigned total=nm_roster_pages(r);
    for (unsigned i=0;i<total;i++) {
        const unsigned physical=nm_roster_order(r,i,0);
        assert(nm_roster_order(r,physical,1)==i);
        assert(nm_roster_step(r,physical,1)==nm_roster_order(r,(i+1)%total,0));
        assert(nm_roster_step(r,physical,-1)==nm_roster_order(r,(i+total-1)%total,0));
    }
    if constexpr (alternates::count) {
        constexpr unsigned six=stockPages+pageCount;
        assert(nm_roster_step(r,4,1)==six && nm_roster_step(r,six,1)==5);
        assert(nm_roster_step(r,0,-1)==six-1);
        const auto sixRow=nm_roster_base(r,six*56)+six*56;
        assert(read<uint16_t>(sixRow+36)==7);
        for (unsigned k=0;k<12;k++) assert(read<uint8_t>(sixRow+38+k)=="SUPERSTARS 6"[k]);
        for (unsigned k=0;k<7;k++)
            assert(read<uint16_t>(nm_roster_cell(r,six,k))==alternates::first+(k ? k+3 : 0));
        for (unsigned p : {5u,6u}) {
            write<uint16_t>(0xa9990+56*p+36,7);
            for (unsigned k=0;k<7;k++) write<uint16_t>(0xa9990+56*p+k*4,0x700+10*p+k);
        }
        const auto snapshot=std::vector<uint8_t>(r+0xa9990,r+0xa9990+12*56);
        for (unsigned p : {5u,6u})
            for (unsigned k=0;k<7;k++) assert(read<uint16_t>(nm_roster_cell(r,p,k))==0x700+10*p+k);
        assert(read<uint16_t>(nm_roster_cell(r,5,7))==0xf03);
        assert(read<uint16_t>(nm_roster_cell(r,5,8))==0xf02);
        assert(read<uint16_t>(nm_roster_cell(r,6,7))==0xf04);
        assert(nm_roster_cell(r,6,8)==0x800459a0);
        assert(std::equal(snapshot.begin(),snapshot.end(),r+0xa9990));
        for (unsigned n=7;n<=9;++n) for(unsigned m=7;m<=9;++m) {
            write<uint16_t>(0xa9990+56*5+36,n);
            write<uint16_t>(0xa9990+56*6+36,m);
            for (unsigned id=0xf01;id<=0xf0a;id++) {
                unsigned slot=nm_roster_position(r,id);
                assert((slot&255)<9 && read<uint16_t>(nm_roster_cell(r,slot>>8,slot&255))==id);
            }
        }
        std::copy_n(before.data()+0xa9990,12*56,r+0xa9990);
    }
    for (unsigned i=0;i<12;i++) {
        if (alternates::count && (i==5 || i==6)) continue;
        assert(nm_roster_base(r,56*i)==0x800a9990);
        assert(!nm_roster_cell(r,i,0));
    }
    const auto row=nm_roster_cell(r,12,0);
    assert(row==nm_roster_base(r,12*56)+12*56);
    assert(read<uint16_t>(row)==firstId && read<uint16_t>(row+2)==firstIndex);
    assert(read<uint16_t>(row+36)==std::min(count,pageSize) && read<uint8_t>(row+38)=='W');
    assert(!nm_roster_cell(r,stockPages+pageCount+alternates::pages,0));
    for (unsigned p=0;p<pageCount;p++)
        for (unsigned i=pageStart(p+1)-pageStart(p);i<pageSize;i++)
            assert(nm_roster_cell(r,stockPages+p,i)==0x800459a0);
    if constexpr (count!=reserved) assert(nm_roster_position(r,menuId(17))==0xe00);
    assert(nm_roster_cell(r,12,~0u)==0x800459a0);
    for (unsigned i=0;i<0x66;i++) {
        assert(!nm_roster_id(i) && !nm_roster_record(r,i,0) && !nm_roster_record(r,i,1));
    }
    assert(nm_roster_position(r,firstId)==0xc00);
    assert(resolve(participant(Wrestler::Ddp))==Wrestler::Ddp);
    assert(resolve(participant(Wrestler::Rock))==Wrestler::Rock);
    assert(nm_roster_id(nm_roster_index(firstId))==firstId && !nm_roster_index(firstId+reserved+std::size(imports)-1));
    for (unsigned i=0;i<65;i++) assert(nm_roster_random(r,i)==i);
    assert(nm_roster_random(r,65)==firstIndex && nm_roster_random(r,65+count+alternates::count)==0);
    for (unsigned j=0;j<alternates::count;++j) {
        auto& a=alternates::people[j];
        const unsigned id=alternates::first+j, idx=firstIndex+count+j;
        const auto cell=nm_roster_position(r,id);
        assert(nm_roster_index(id)==idx && nm_roster_id(idx)==id);
        assert(nm_roster_random(r,65+count+j)==idx);
        assert(read<uint16_t>(nm_roster_cell(r,cell>>8,cell&255))==id);
        assert(read<uint32_t>(nm_roster_record(r,idx,1))==a.index);
        for(unsigned t=0;t<4;++t) {
            assert(bool(nm_roster_type(id,t))==(t<a.types));
            assert(!nm_roster_type(a.parent,a.sourceType(t)));
            assert(nm_roster_type(a.parent,0));
            assert(read<uint8_t>(nm_roster_bio(r,idx,t))==32+a.sourceType(t));
            auto w=catalogue::lookup(id,t);
            assert(w && std::string(w->slug)==a.slug && w==catalogue::lookup(a.parent,a.sourceType(t)));
            assert(nm_roster_type(0x305,t));
        }
    }
    unsigned end=0;
    for (unsigned i=0;i<count;i++) {
        unsigned page=12+(count==reserved ? i/9 : unsigned(i>=9)+unsigned(i>=17)+unsigned(i>=23)+unsigned(i>=31)+unsigned(i>=40)+unsigned(i>=45)+unsigned(i>=51)+unsigned(i>=57)), cell=i-pageStart(page-12), id=menuId(i), index=firstIndex+i;
        auto entry=nm_roster_cell(r,page,cell);
        assert(read<uint16_t>(entry)==id && read<uint16_t>(entry+2)==index);
        assert(nm_roster_index(id)==index && nm_roster_id(index)==id);
        assert(nm_roster_position(r,id)==page*256+cell && nm_roster_random(r,65+i)==index);
        auto record=nm_roster_record(r,index,0), moves=nm_roster_record(r,index,1);
        assert(record>=end && moves>=record+78 && moves+216<=0x807d0000);
        for (unsigned t=0;t<4;++t) {
            const auto bio=nm_roster_bio(r,index,t|0x3100);
            assert(bio==record+t*78 && bio+78<=moves);
            for (unsigned offset:{0u,21u}) {
                const auto label=displayName(id,offset!=0,t);
                for (unsigned j=0;j<=label.size();++j)
                    assert(read<uint8_t>(bio+offset+j)==label[j]);
            }
        }
        end=moves+216;
        auto shortName=displayName(id,true);
        assert(shortName==(count!=reserved ? imports[i].shortName : "DDP "+std::to_string(101+i).substr(1)));
        for (unsigned c=0;c<=shortName.size();++c)
            assert(read<uint8_t>(record+21+c)==shortName[c]);
    }
    assert(!nm_roster_id(firstIndex+count+alternates::count) && !nm_roster_record(r,firstIndex+count+alternates::count,0));
    if constexpr(count!=reserved) {
        for (unsigned i=1;i<reserved;++i) {
            assert(nm_roster_index(firstId+i)==firstIndex);
            assert(resolve(firstId+i)==Wrestler::Ddp);
        }
        for (unsigned i=0;i<count;++i) {
            auto id=menuId(i);
            assert(edition(id)==i && participant(resolve(id))==id);
        }
    }
    if constexpr (count!=reserved) {
        const auto shared=participant(Wrestler::Kanyon);
        for (unsigned i=0;i<4;++i) {
            assert(displayName(shared,false,i)==(i&1 ? "MORTIS" : "KANYON"));
            assert(resolve(shared)==Wrestler::Kanyon);
        }
    }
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

    // Confirming the card switches to the match screen before it fades.
    for (unsigned type=0;type<4;type++) {
        write<uint16_t>(0x457a4,0x19);
        for (unsigned i=0;i<4;i++) {
            write<uint32_t>(0x1064b0+i*4,firstId+i);
            write<uint32_t>(0x106660+i*4,(type+i)&3);
            write<uint16_t>(0x76264+i*2,firstId+i);
            write<uint8_t>(0x7626c+i,0);
        }
        update(r);
        write<uint16_t>(0x457a4,0x2a);
        for (unsigned i=0;i<4;i++) write<uint32_t>(0x1064b0+i*4,~0u);
        update(r);
        for (unsigned i=0;i<4;i++) {
            assert(model(r,i).attire==((type+i)&3));
            nm_roster_loaded(i);
            assert(model(r,i).attire==0);
        }
    }

    // The Rock starts in the first slot. The fifth and sixth entrants
    // both reuse it, with the command change preceding the model swap.
    constexpr unsigned rock=participant(Wrestler::Rock);
    write<uint32_t>(0xa4038,rock);
    write<uint16_t>(0x76264,rock);
    write<uint16_t>(0x76270,firstId);
    write<uint16_t>(0xbd4d0,rock);
    write<uint16_t>(0xbd4d2,firstId);
    write<uint16_t>(0xbd4d8,firstId);
    write<uint16_t>(0xbd4da,0x301);
    write<uint32_t>(0x97ec0,0x400f);
    write<uint8_t>(0x159a88+0x358,1);
    assert(commandOwner(r,0)==rock && commandOwner(r,1)==firstId);
    write<uint8_t>(0x159a88,4);
    assert(!commandOwner(r,0)); // queue length not yet published
    write<uint32_t>(0x159210,8);
    assert(commandOwner(r,0)==firstId && model(r,0).id==rock);
    write<uint16_t>(0x76264,firstId);
    write<uint8_t>(0x7626c,0x83);
    assert(model(r,0).id==firstId && model(r,0).attire==3);
    write<uint8_t>(0x159a88,5);
    assert(commandOwner(r,0)==0x301 && model(r,0).id==firstId);
    write<uint16_t>(0x76264,0x301);
    assert(model(r,0).id==0x301 && read<uint32_t>(0xa4038)==rock);
    write<uint8_t>(0x159a88,8);
    write<uint16_t>(0xbd4e0,firstId);
    assert(!commandOwner(r,0));
    write<uint32_t>(0x159210,255);
    write<uint8_t>(0x159a88,104);
    write<uint16_t>(0xbd5a0,firstId);
    assert(!commandOwner(r,0) && !commandOwner(r,4) && !commandOwner(nullptr,0));
    write<uint32_t>(0x97ec0,1);
#ifndef NM_MEGAMIX_CAPACITY_TEST
    const auto saved=memory;
    const unsigned parka=participant(Wrestler::LaParka);
    assert(nm_entrance_prop(r,parka,-1)==12 && nm_entrance_prop(r,firstId,-1)==-1);
    write<uint16_t>(0x457a4,0x2a);
    for (unsigned seat=0;seat<4;++seat) {
        unsigned actor=0x159990+seat*0x358;
        write<uint16_t>(actor+0x9e,seat);
        write<uint16_t>(actor+0xa0,parka);
        write<uint8_t>(actor+0xef,0);
        write<uint32_t>(0xa9950,0x2a32);
        assert(nm_opening_weapon(r,seat)==-1);
        write<uint32_t>(0xa9950,0xa32);
        assert(nm_opening_weapon(r,seat)==11);
        const auto sting=participant(Wrestler::Sting);
        write<uint16_t>(actor+0xa0,sting);
        write<uint32_t>(0x133b94,seat);
        for (unsigned type=0;type<4;type++) {
            write<uint32_t>(0xa8958+4*seat,type);
            assert(nm_entrance_prop(r,sting,0)==int(type&1));
            assert(nm_opening_weapon(r,seat)==(type&1?0:-1));
            write<uint32_t>(0xa9950,0x2a32);
            assert(nm_opening_weapon(r,seat)==-1);
            write<uint32_t>(0xa9950,0xa32);
        }
        write<uint16_t>(actor+0xa0,parka);
        write<uint8_t>(actor+0xef,3);
        assert(nm_opening_weapon(r,seat)==-1);
        write<uint8_t>(actor+0xef,0);
        write<uint16_t>(actor+0xa0,firstId);
        assert(nm_opening_weapon(r,seat)==-1);
    }
    std::copy(saved.begin(),saved.end(),memory.begin());
#endif
    assert(commandOwner(r,0)==rock);

    // Championship can cast The Rock in the player's old slot, then
    // load DDP in the next role in a different Type from the match.
    constexpr unsigned cast=0x294ce0;
    write<uint32_t>(0xa4038,firstId);
    write<uint32_t>(0xa403c,rock);
    write<uint32_t>(0x106128,0x80000000u+cast);
    write<uint16_t>(0x76264,rock);
    write<uint16_t>(0x76266,firstId);
    write<uint16_t>(cast+0x264,rock);
    write<uint16_t>(cast+0x318+0x264,firstId);
    write<uint16_t>(cast+0x318+0x26c,2);
    for (unsigned scene : {0x17,0x18,0x1d}) {
        write<uint16_t>(0x457a4,scene);
        update(r);
        assert(!preview(0) && model(r,0).id==rock && commandOwner(r,0)==firstId);
        assert(model(r,1).id==firstId && model(r,1).attire==2);
    }
    write<uint16_t>(cast+0x318+0x264,rock);
    assert(!model(r,1).id); // scene is still loading the next cast
    write<uint32_t>(0x106128,0x803ffff0);
    assert(!model(r,0).id && !model(r,4).id && !model(nullptr,0).id);
    write<uint16_t>(0x457a4,2);
    assert(!model(r,1).id);
    display::portrait={2,2,std::vector<char>(16,char(255))};
    loadPortrait();
    assert(nm_roster_portrait(1,0,0x45b3)==0x45b3);
    assert(nm_roster_portrait(firstId,0,0x45b3)==portraitFile);
    assert(!nm_roster_file(r,0x80001000,portraitFile,0x807ffff0));
    assert(!nm_roster_file(r,0x807ffff8,portraitFile,0));
    assert(!nm_roster_file(r,0x80001000,0x45b3,0x80002000));
    assert(nm_roster_file(r,0x80001000,portraitFile,0));
    assert(read<uint32_t>(0x1004)==2096 && !read<uint32_t>(0x2000));
    assert(nm_roster_file(r,0x80001000,portraitFile,0x80002000));
    assert(read<uint32_t>(0x2000)==0x54455800 && read<uint16_t>(0x200a)==16);
    assert(read<uint16_t>(0x202e)==0);
    if constexpr (count!=reserved) {
        for (unsigned n=1;n<reserved;n++) {
            assert(nm_roster_index(firstId+n)==firstIndex);
            assert(nm_roster_position(r,firstId+n)==0xc00);
            assert(resolve(firstId+n)==Wrestler::Ddp);
            assert(nm_roster_record(r,nm_roster_index(firstId+n),0)==bio);
            assert(nm_roster_record(r,nm_roster_index(firstId+n),1)==moves);
        }
    }
    if (argc>1 && count!=reserved) {
        std::ifstream donor(argv[1],std::ios::binary);
        std::vector<uint8_t> bytes{std::istreambuf_iterator<char>(donor),{}};
        assert(bytes.size()==0x1000000);
        loadPortrait(bytes);
        for (unsigned i=0;i<count;i++) {
            const auto id=menuId(i);
            for (unsigned type=0;type<4;type++) {
                const auto key=nm_roster_portrait(id,type,0);
                assert(key>=portraitFile && key<portraitFile+std::size(imports)+4);
                assert(nm_roster_file(r,0x80001000,key,0x80002000));
                assert(read<uint32_t>(0x2000)==0x54455800);
                if (resolve(id)>=Wrestler::AkiMan)
                    assert(key==portraitFile+i);
            }
        }
        if (std::filesystem::exists("assets/megamix/juventud-unmasked.png")) {
            auto pic=[](Wrestler w,unsigned n){return nm_roster_portrait(participant(w),n-1,0);};
            const auto j=Wrestler::Juvi,s=Wrestler::Sting;
            assert(pic(j,1)==pic(j,3) && pic(j,2)==pic(j,4) && pic(j,1)!=pic(j,2));
            assert(pic(s,1)!=pic(s,2) && pic(s,2)==pic(s,4) && pic(s,1)!=pic(s,3) && pic(s,2)!=pic(s,3));
        }
    }
    std::puts("Roster pages, names, actors, command owners and portrait passed.");
}

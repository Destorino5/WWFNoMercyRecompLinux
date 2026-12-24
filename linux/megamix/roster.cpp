// No Mercy USA Rev 1 roster. The original game owns cursors, page
// animations, selection, confirmation and the twelve-byte participant rows.
#include "roster.h"
#include "alternates.h"
#include "native60_timing.h"
#include "session.h"
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstring>
#include <string>
#include <string_view>

namespace megamix::roster {
namespace {
// Independent scratch space beyond the imported venue and vertex pages.
constexpr unsigned bank = 0x7c0000, profiles = bank + 0x800, stride = 0x240;
constexpr unsigned profileBytes = 78, commands = 0x160, commandBytes = 216;
constexpr unsigned original = 0xa9990;
constexpr unsigned pageList=bank+0x700;
static_assert(4*profileBytes <= commands && 300+38 <= commands);
static_assert(rowSize*pageCount <= pageList-bank && stride >= commands+commandBytes);
static_assert(stockPages+pageCount<=32 && pageList+2*(stockPages+pageCount)<=profiles);
static_assert(profiles+stride*count <= bank+0x10000);
bool enabled = false, ready = false, guests = false;
constexpr unsigned peopleCount=count+alternates::count, pages=pageCount+alternates::pages;
constexpr unsigned guestIndex=firstIndex+std::max(reserved,peopleCount);
// Physical page numbers (including all the stock edit slots) stay stable.
// Extra rows are views. Never write a virtual ID to a save-backed stable.
constexpr unsigned ladies=5, hidden=6, super6=stockPages+pageCount;
constexpr unsigned shadow=bank+(pageCount+2)*rowSize;
static_assert(shadow+2*rowSize<=pageList && super6+2<=32);
static_assert(profiles+stride*(guestIndex-firstIndex+8) <= bank+0x10000);
std::array<unsigned,4> previews{};
std::array<Actor,4> versus{};

template<class T> T read(const uint8_t* ram, unsigned off) {
    T x;
    std::memcpy(&x,ram+(off ^ (4-sizeof(T))),sizeof(T));
    return x;
}
template<class T> void put(uint8_t* ram, unsigned off, T x) {
    std::memcpy(ram+(off ^ (4-sizeof(T))),&x,sizeof(T));
}
void name(uint8_t* ram, unsigned a, unsigned n, std::string_view s) {
    for (unsigned i=0;i<n;i++) put<uint8_t>(ram,a+i,i<s.size()?s[i]:0);
}
bool source(unsigned address, unsigned bytes) {
    return address>=0x80000400u && address <= 0x80400000u-bytes;
}
bool prepare(uint8_t* ram) {
    if (ready) return true;
    const auto bios=read<uint32_t>(ram,0x47e90);
    const auto actions=read<uint32_t>(ram,0x47e94);
    if (!source(bios,65*4*profileBytes) || !source(actions,65*commandBytes)) return false;
    std::memset(ram+bank,0,pages*rowSize);
    for (unsigned p=0;p<pageCount;p++) {
        const auto row=bank+rowSize*p;
        const auto n=pageStart(p+1)-pageStart(p);
        for (unsigned i=0;i<n;i++) {
            const unsigned index=pageStart(p)+i, entry=profiles+stride*index;
            put<uint16_t>(ram,row+4*i,menuId(index));
            put<uint16_t>(ram,row+4*i+2,firstIndex+index);
            // Seed only the unsupported body parameters and command defaults.
            // The source records and every existing attire stay untouched.
            const auto seed=bios-0x80000000u+4*profileBytes;
            std::memcpy(ram+entry+commands,ram+(actions-0x80000000u)+commandBytes,commandBytes);
            // Match 8000B508. Separate records can be live at the same time,
            // including on opposite sides of the same match card.
            const unsigned id=menuId(index);
            const auto& who=imports[edition(id)];
            for (unsigned type=0;type<4;++type) {
                const unsigned bio=entry+type*profileBytes;
                for (unsigned j=0;j<profileBytes;++j)
                    put<uint8_t>(ram,bio+j,read<uint8_t>(ram,seed+j));
                name(ram,bio,21,displayName(id,false,type));
                name(ram,bio+21,11,displayName(id,true,type));
                name(ram,bio+32,17,"");
                put<uint16_t>(ram,bio+0x48,who.pounds-100);
                put<uint8_t>(ram,bio+0x4a,who.inches-60);
            }
        }
        put<uint16_t>(ram,row+36,n);
        constexpr const char* extra[]={"nWo Hollywood","nWo Wolfpac","Raven's Flock","EWF","DAR"};
        static_assert(count==reserved || pageCount==4+std::size(extra));
        name(ram,row+38,18,p<4 || count==reserved ? "WCW 1998 "+std::to_string(p+1) : extra[p-4]);
    }
    // Private 4-Type biography arrays and command banks. Copy the
    // decoded local records so edits to the original shared slot survive.
    for (unsigned i=0;i<alternates::count;++i) {
        const auto& person=alternates::people[i];
        const unsigned entry=profiles+(count+i)*stride;
        for (unsigned t=0;t<4;++t) {
            const auto src=bios-0x80000000u+(4*person.index+person.sourceType(t))*profileBytes;
            for (unsigned k=0;k<profileBytes;++k)
                put<uint8_t>(ram,entry+t*profileBytes+k,read<uint8_t>(ram,src+k));
        }
        std::memcpy(ram+entry+commands,ram+(actions-0x80000000u)+person.index*commandBytes,commandBytes);
    }
    return ready=true;
}

// Read live stock counts because users can reorganise their own stables.
// A completely full Ladies AND Hidden 1 needs a tenth spare slot. Expose
// the spill row only in that case, never evict someone's existing pick.
unsigned used(const uint8_t* r,unsigned page) {
    return std::min<unsigned>(pageSize,read<uint16_t>(r,original+page*rowSize+36));
}
unsigned position(const uint8_t* r,unsigned person) {
    const auto women=used(r,ladies), secret=used(r,hidden);
    if (person==2 && women<pageSize) return ladies*256+women; // Jacqueline
    if (person==1 && women+1<pageSize) return ladies*256+women+1; // Debra
    if (person==3 && secret<pageSize) return hidden*256+secret; // Moolah
    if (!person || person>=4) return super6*256+(person ? person-3 : 0);
    unsigned spare=7;
    if (person==1 && women==pageSize) ++spare;
    if (person==3) spare+=2-std::min(2u,pageSize-women);
    return (super6+spare/pageSize)*256+spare%pageSize;
}
unsigned view(uint8_t* r,unsigned page) {
    const bool stock=page==ladies || page==hidden;
    const unsigned row=stock ? shadow+(page-ladies)*rowSize : bank+(page-stockPages)*rowSize;
    unsigned size=0;
    if (stock) {
        size=used(r,page);
        std::memcpy(r+row,r+original+page*rowSize,rowSize);
    } else {
        std::memset(r+row,0,rowSize);
        name(r,row+38,18,page==super6?"SUPERSTARS 6":"SUPERSTARS 7");
    }
    for (unsigned i=0;i<alternates::count;++i) {
        const unsigned slot=position(r,i);
        if (slot/256!=page) continue;
        const unsigned cell=slot%256;
        put<uint16_t>(r,row+4*cell,alternates::first+i);
        put<uint16_t>(r,row+4*cell+2,firstIndex+count+i);
        size=std::max(size,cell+1);
    }
    put<uint16_t>(r,row+36,size);
    return row;
}
bool projected(unsigned page) {
    return alternates::count && (page==ladies || page==hidden || page>=super6);
}
}
std::string displayName(unsigned id, bool abbreviated, unsigned attire) {
    if (mortis(id,attire)) return "MORTIS";
    if (!imported(id)) return {};
    if constexpr (count!=reserved) {
        const auto& who=imports[edition(id)];
        return abbreviated ? who.shortName : who.name;
    }
    // Both the 11-byte short name and the nine-byte match field need
    // space for the terminator. Share the art, never the identity.
    const unsigned number = id - firstId + 1;
    std::string s = abbreviated ? "DDP " : "DIAMOND D. PAGE ";
    s += char('0' + number/10);
    s += char('0' + number%10);
    return s;
}
void pyroGuests(bool show) { guests=show; }
void begin() { guests=false; enabled=true; ready=false; previews={}; versus={}; }
void update(uint8_t* ram) {
    const unsigned sc=read<uint16_t>(ram,0x457a4);
    previews={};
    if (sc!=0x2a) versus={};
    if (sc==0x1a || sc==0x1b || sc==0x19) {
        if (!enabled) return;
        prepare(ram);
        for (unsigned i=0;i<4;i++) {
            previews[i]=read<uint32_t>(ram,0x1064b0+4*i);
            if (sc==0x19 && imported(previews[i]))
                versus[i]={previews[i],read<uint32_t>(ram,0x106660+4*i)&3u};
        }
    }
}
// The screen number changes before the VS models fade. The preview
// request can already be -1, and the match slot still holds Type 1.
// Retire each snapshot when the loader writes that actor's actual gear.
extern "C" void nm_roster_loaded(unsigned slot) {
    if (slot<versus.size()) versus[slot]={};
}
// Story actors and the four physical match slots are reusable. Read the
// identity committed by 80017148 (scene) or 80015C1C (substitution).
// The pending model at 80076270 may still be loading for the next entrant.
Actor model(const uint8_t* ram, unsigned actor) {
    if (!ram || actor >= 4) return {};
    const auto id = read<uint16_t>(ram,0x76264 + 2*actor);
    const auto screen = read<uint16_t>(ram,0x457a4);
    if (nomercy::storyScreen(screen)) {
        // 800E6D9C commits the role's ID. Its attire lives with the role,
        // since the match loader's costume byte is unused in dialogue
        // and on the post-match results screen.
        const unsigned ptr = read<uint32_t>(ram,0x106128);
        if (!source(ptr,4*0x318)) return {};
        const unsigned role = ptr-0x80000000u + actor*0x318;
        if (read<uint16_t>(ram,role+0x264) != id) return {};
        return {id,read<uint16_t>(ram,role+0x26c) & 3u};
    }
    if (screen == 0x2a) {
        if (id && versus[actor].id==id) return versus[actor];
        return {id,read<uint8_t>(ram,0x7626c + actor) & 3u};
    }
    return {};
}

unsigned commandOwner(const uint8_t* ram, unsigned player) {
    if (!ram || player >= 4) return 0;
    // 8011DBAC reads the participant ordinal at actor+F8.
    // Commands are expanded before the model changes, while the previous
    // wrestler can still own the render slot. Follow the same queue index.
    if (read<uint32_t>(ram,0x97ec0) & 0x4000) {
        const unsigned index = read<uint8_t>(ram,0x159a88 + player*0x358);
        // The first four command tables are built before the run-in
        // manager publishes its count. The starting order is already set.
        const unsigned count = read<uint32_t>(ram,0x159210);
        if (index >= (count ? count : 4u) || index >= (0xbd5a0-0xbd4d0)/2) return 0;
        return read<uint16_t>(ram,0xbd4d0 + 2*index);
    }
    return read<uint32_t>(ram,0xa4038 + 4*player);
}
// The native entrance record uses a one-based prop. Match weapons are
// zero-based, shared with the free-object allocator and the pickup logic.
constexpr int metalChair=11, baseballBat=0;
static int weapon(unsigned id,unsigned type) {
    if (resolve(id)==Wrestler::LaParka) return metalChair;
    if (resolve(id)==Wrestler::Sting && type<4 && (type&1)) return baseballBat;
    return -1;
}
extern "C" int nm_entrance_prop(const uint8_t* ram,unsigned id,int fallback) {
    if (!enabled) return fallback;
    const unsigned seat=read<uint32_t>(ram,0x133b94);
    const int item=weapon(id,seat<4?read<uint32_t>(ram,0xa8958+4*seat):0);
    return item<0 ? fallback : item+1;
}
extern "C" int nm_opening_weapon(const uint8_t* r,unsigned player) {
    // 80136450 folds Exhibition's DQ setting into 800A9950. Read the
    // active rule word used by 80122480, including non-menu matches.
    if (!enabled || player>=4 || read<uint16_t>(r,0x457a4)!=0x2a ||
        (read<uint32_t>(r,0xa9950)&0x2000)) return -1;
    const unsigned actor=0x159990+player*0x358;
    const auto id=read<uint16_t>(r,actor+0xa0);
    if (read<uint16_t>(r,actor+0x9e)!=player ||
        (read<uint8_t>(r,actor+0xef)&1)) return -1;
    return weapon(id,read<uint32_t>(r,0xa8958+player*4));
}
bool preview(unsigned actor) { return actor<previews.size() && imported(previews[actor]); }
}
using namespace megamix::roster;
namespace alternatives = megamix::alternates;
extern "C" int nm_roster_type(unsigned id,unsigned type) {
    return !enabled || !ready || alternatives::selectable(id,type);
}

extern "C" int nm_roster_pages(uint8_t* r) {
    if (!enabled || !prepare(r)) return stockPages;
    const bool spill=alternatives::count && used(r,ladies)==pageSize && used(r,hidden)==pageSize;
    return stockPages+pages+spill;
}
// The page strip, its arrows and the stable picker use the same permutation.
extern "C" unsigned nm_roster_order(uint8_t* r,unsigned value,int inverse) {
    const unsigned n=nm_roster_pages(r);
    if (n<=super6 || value<ladies || value>=n) return value;
    const unsigned added=n-super6;
    if (inverse) return value>=super6 ? ladies+(value-super6) : value+added;
    return value<ladies+added ? super6+(value-ladies) : value-added;
}
extern "C" unsigned nm_roster_step(uint8_t* r,unsigned page,int delta) {
    const int n=nm_roster_pages(r);
    const int pos=nm_roster_order(r,page,1);
    return nm_roster_order(r,(pos+n+delta)%n,0);
}
extern "C" uint32_t nm_roster_list(uint8_t* r) {
    return nm_roster_pages(r)>int(stockPages) ? 0x80000000u+pageList : 0x8015b8a0u;
}
extern "C" uint32_t nm_roster_base(uint8_t* r, uint32_t byteOffset) {
    const auto page=byteOffset/rowSize, n=unsigned(nm_roster_pages(r));
    if (n>stockPages && page<n && projected(page))
        return 0x80000000u+view(r,page)-page*rowSize;
    return 0x80000000u + (page>=stockPages && page<n ? bank-stockPages*rowSize : original);
}
extern "C" uint32_t nm_roster_cell(uint8_t* r, uint32_t page, uint32_t cell) {
    const unsigned n=nm_roster_pages(r);
    if (n<=stockPages || page>=n || (page<stockPages && !projected(page))) return 0;
    const auto row=projected(page) ? view(r,page) : bank+(page-stockPages)*rowSize;
    return cell < read<uint16_t>(r,row+36) ? 0x80000000u+row+cell*4 : 0x800459a0;
}
extern "C" uint32_t nm_roster_index(uint32_t id) {
    if (guests && pyroGuest(id)) return guestIndex+(id&15);
    if (enabled && alternatives::separate(id)) return firstIndex+count+id-alternatives::first;
    return enabled && imported(id) ? firstIndex+(count==reserved ? id-firstId : edition(id)) : 0;
}
extern "C" uint32_t nm_roster_id(uint32_t index) {
    if (guests && index-guestIndex<8 && pyroGuest(0xe00+index-guestIndex)) return 0xe00+index-guestIndex;
    if (enabled && index-firstIndex-count<alternatives::count) return alternatives::first+index-firstIndex-count;
    return enabled && index-firstIndex<count ? menuId(index-firstIndex) : 0;
}
extern "C" uint32_t nm_roster_record(uint8_t* r, uint32_t index, int moves) {
    if (guests && pyroGuest(nm_roster_id(index)))
        return 0x80000000u+profiles+(index-firstIndex)*stride+(moves?commands:0);
    if (!nm_roster_id(index) || !prepare(r)) return 0;
    return 0x80000000u + profiles + (index-firstIndex)*stride + (moves?commands:0);
}
extern "C" uint32_t nm_roster_bio(uint8_t* r, uint32_t index, uint32_t attire) {
    const auto base=nm_roster_record(r,index,0);
    if (!base || pyroGuest(nm_roster_id(index))) return base;
    return base + (attire & 3u)*profileBytes;
}
extern "C" uint32_t nm_roster_position(uint8_t* r,uint32_t id) {
    if (pyroGuest(id) || !nm_roster_index(id)) return 0;
    const auto i=nm_roster_index(id)-firstIndex;
    if (i>=count) return position(r,i-count);
    unsigned page=0;
    while (page+1<pageCount && pageStart(page+1)<=i) ++page;
    return ((stockPages+page)<<8) | (i-pageStart(page));
}
extern "C" uint32_t nm_roster_random(uint8_t* r, uint32_t roll) {
    if (!enabled || !prepare(r)) return roll%65;
    const unsigned pick=roll%(65+peopleCount);
    return pick<65 ? pick : pick-65+firstIndex;
}

// No Mercy USA Rev 1 roster. The original game owns cursors, page
// animations, selection, confirmation and the twelve-byte participant rows.
#include "roster.h"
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
constexpr unsigned bank = 0x7c0000, profiles = bank + 0x800, stride = 0x180;
constexpr unsigned profileBytes = 78, commands = 0x50, commandBytes = 216;
constexpr unsigned original = 0xa9990;
constexpr unsigned pageList=bank+0x700;
static_assert(rowSize*pageCount <= pageList-bank && stride >= commands+commandBytes);
static_assert(stockPages+pageCount<=32 && pageList+2*(stockPages+pageCount)<=profiles);
static_assert(profiles+stride*count <= bank+0x10000);
bool enabled = false, ready = false;
std::array<unsigned,4> previews{};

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
    if (!source(bios,8*profileBytes) || !source(actions,2*commandBytes)) return false;
    std::memset(ram+bank,0,pageCount*rowSize);
    for (unsigned p=0;p<pageCount;p++) {
        const auto row=bank+rowSize*p;
        const auto n=std::min(pageSize,count-p*pageSize);
        for (unsigned i=0;i<n;i++) {
            const unsigned index=p*pageSize+i, entry=profiles+stride*index;
            put<uint16_t>(ram,row+4*i,firstId+index);
            put<uint16_t>(ram,row+4*i+2,firstIndex+index);
            // Seed only the unsupported body parameters and command defaults.
            // The source records and every existing attire stay untouched.
            const auto seed=bios-0x80000000u+4*profileBytes;
            for (unsigned j=0;j<profileBytes;j++)
                put<uint8_t>(ram,entry+j,read<uint8_t>(ram,seed+j));
            std::memcpy(ram+entry+commands,ram+(actions-0x80000000u)+commandBytes,commandBytes);
            name(ram,entry,21,displayName(firstId+index,false));
            name(ram,entry+21,11,displayName(firstId+index,true));
            name(ram,entry+32,17,"");
            // NW2E 0x39B34 and 0x39B3C, 6'5" and 235 lb. No Mercy stores
            // pounds over 100 and inches over five feet.
            put<uint16_t>(ram,entry+0x48,135);
            put<uint8_t>(ram,entry+0x4a,17);
        }
        put<uint16_t>(ram,row+36,n);
        name(ram,row+38,18,"WCW 1998 "+std::to_string(p+1));
    }
    return ready=true;
}
}
std::string displayName(unsigned id, bool abbreviated) {
    if (!imported(id)) return {};
    // Both the 11-byte short name and the nine-byte match field need
    // space for the terminator. Share the art, never the identity.
    const unsigned number = id - firstId + 1;
    std::string s = abbreviated ? "DDP " : "DIAMOND D. PAGE ";
    s += char('0' + number/10);
    s += char('0' + number%10);
    return s;
}
void begin() { enabled=true; ready=false; previews={}; }
void update(uint8_t* ram) {
    const unsigned sc=read<uint16_t>(ram,0x457a4);
    previews={};
    if (sc==0x1a || sc==0x1b || sc==0x19) {
        if (!enabled) return;
        prepare(ram);
        for (unsigned i=0;i<4;i++) previews[i]=read<uint32_t>(ram,0x1064b0+4*i);
    }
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
    if (screen == 0x2a) return {id,read<uint8_t>(ram,0x7626c + actor) & 3u};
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
namespace {
constexpr unsigned participants = 40;
}

void prepareTestRumble(uint8_t* ram) {
    // Test 4.4, direct CPU Watch card. Use the stock ordered Rumble's
    // 40-row table, opening four and replacement queue. No stable edits.
    static_assert(participants <= count && 0x114*participants == 0x2b20);
    put<uint8_t>(ram,0xa9578,1);
    put<uint32_t>(ram,0xa957c,0x40200);
    put<uint16_t>(ram,0x457a4,0x2a);
    put<uint16_t>(ram,0x457a6,0x1b);
    put<uint32_t>(ram,0x457ac,participants);
    put<uint16_t>(ram,0xa9582,participants);
    put<uint16_t>(ram,0xa9584,2);
    put<uint16_t>(ram,0xa9586,0x10);
    put<uint16_t>(ram,0xa9588,1);
    put<uint16_t>(ram,0xa958a,8);
    put<uint16_t>(ram,0xa958c,participants);
    put<uint8_t>(ram,0xaa04e,0);
    put<uint8_t>(ram,0xaa04f,1);
    put<int32_t>(ram,0xaa084,-1);
    for (unsigned i=0;i<participants;++i) {
        const unsigned id = firstId+i, attire = i%4;
        const unsigned row=0xa95a0+12*i;
        put<uint16_t>(ram,row,id);
        put<uint8_t>(ram,row+2,attire);
        put<uint8_t>(ram,row+3,0);
        put<uint8_t>(ram,row+4,255);
        for (unsigned k=5;k<10;++k) put<uint8_t>(ram,row+k,50);
        put<uint16_t>(ram,row+10,0);
        put<uint16_t>(ram,0xbd4d0+2*i,id);
        put<uint8_t>(ram,0xa9358+i,attire);
        if (i<4) {
            put<uint32_t>(ram,0xa4038+4*i,id);
            put<uint32_t>(ram,0xa6028+4*i,0);
            put<uint32_t>(ram,0xa8958+4*i,attire);
        }
    }
}

bool testRumbleStrike(uint8_t* ram, uint32_t source, uint32_t target) {
    if (read<uint16_t>(ram,0x457a4)!=0x2a || read<uint32_t>(ram,0x159210)!=participants ||
        !(read<uint32_t>(ram,0x97ec0)&0x4000)) return false;
    constexpr unsigned base=0x80159990, stride=0x358;
    source-=base;
    target-=base;
    if (source>=4*stride || target>=4*stride || source==target ||
        source%stride || target%stride) return false;
    auto number=[&](unsigned offset) {
        return commandOwner(ram,offset/stride)-firstId+1;
    };
    const unsigned attacker=number(source), victim=number(target);
    if (attacker-1>=participants || victim-1>=participants || attacker==victim) return false;
    // Leave removal, scoring, the incoming wrestler and the winner to
    // the native Rumble manager. Repeated hit callbacks are idempotent.
    const unsigned status=base-0x80000000u+target+0x94;
    const auto flags=read<uint16_t>(ram,status);
    if (flags&0x20) return false;
    put<uint16_t>(ram,status,flags|0x20);
    std::fprintf(stderr,"[rumble] DDP %02u struck DDP %02u. Entrants drawn %u/%u\n",
                 attacker,victim,read<uint32_t>(ram,0x159214),participants);
    return true;
}

bool preview(unsigned actor) { return actor<previews.size() && imported(previews[actor]); }
}
using namespace megamix::roster;

extern "C" int nm_roster_pages(uint8_t* r) {
    return stockPages + (enabled && prepare(r) ? pageCount : 0);
}
extern "C" uint32_t nm_roster_list(uint8_t* r) {
    return nm_roster_pages(r)>int(stockPages) ? 0x80000000u+pageList : 0x8015b8a0u;
}
extern "C" uint32_t nm_roster_base(uint8_t* r, uint32_t byteOffset) {
    const bool extra=byteOffset>=stockPages*rowSize && byteOffset<unsigned(nm_roster_pages(r))*rowSize;
    return 0x80000000u + (extra ? bank-stockPages*rowSize : original);
}
extern "C" uint32_t nm_roster_cell(uint8_t* r, uint32_t page, uint32_t cell) {
    if (page<stockPages || page>=unsigned(nm_roster_pages(r))) return 0;
    const auto row=bank+(page-stockPages)*rowSize;
    return cell < read<uint16_t>(r,row+36) ? 0x80000000u+row+cell*4 : 0x800459a0;
}
extern "C" uint32_t nm_roster_index(uint32_t id) {
    return enabled && imported(id) ? firstIndex+id-firstId : 0;
}
extern "C" uint32_t nm_roster_id(uint32_t index) {
    return enabled && index-firstIndex<count ? firstId+index-firstIndex : 0;
}
extern "C" uint32_t nm_roster_record(uint8_t* r, uint32_t index, int moves) {
    if (!nm_roster_id(index) || !prepare(r)) return 0;
    return 0x80000000u + profiles + (index-firstIndex)*stride + (moves?commands:0);
}
extern "C" uint32_t nm_roster_position(uint32_t id) {
    if (!nm_roster_index(id)) return 0;
    const auto i=id-firstId;
    return ((stockPages+i/pageSize)<<8) | (i%pageSize);
}
extern "C" uint32_t nm_roster_random(uint8_t* r, uint32_t roll) {
    if (!enabled || !prepare(r)) return roll%65;
    const unsigned pick=roll%(65+count);
    return pick<65 ? pick : pick-65+firstIndex;
}

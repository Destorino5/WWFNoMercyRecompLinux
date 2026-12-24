#pragma once

#include "media.h"
#include "catalogue.h"
#include "revenge_files.h"
#include <atomic>
#include <cstring>
#include <map>

// Native TitanTron reels in USA Rev 1. The entrance script selects the
// reel for the current attire before the establishing shot. Its player
// (8010C998) reads a circular list of image IDs and durations, bit 15
// requesting a dissolve. Read that list without running a second scene.
namespace megamix::reels {
using Image = std::shared_ptr<const media::Frame>;
using Bytes = revenge::Bytes;
inline media::SharedSlot<const media::Frame> wall{}, viewer{};

inline std::vector<uint8_t> localFile(Bytes rom, unsigned id) {
    constexpr unsigned base=0x1bd150, table=0x16c31d8;
    if (!id || id>0x4c02) throw std::runtime_error("Unknown No Mercy file");
    const unsigned index=table+4*(id-1);
    const auto raw=revenge::u32(rom,index), start=raw&~1u, end=revenge::u32(rom,index+4)&~1u;
    if (start>=end || end>table-base || base+end>rom.size())
        throw std::runtime_error("Invalid No Mercy file offset");
    const auto data=rom.subspan(base+start,end-start);
    if (raw&1) return revenge::decompress(data);
    return {data.begin(),data.end()};
}

inline Image picture(Bytes tile, unsigned bits, Bytes colors) {
    if ((bits!=4 && bits!=8) || tile.size()!=512*bits || colors.size()!=2u<<bits) return {};
    auto out=std::make_shared<media::Frame>();
    out->width=out->height=64;
    out->rgba.resize(64*64*4);
    for (unsigned i=0;i<4096;++i) {
        unsigned n=bits==8 ? tile[i] : (tile[i/2]>>(i%2?0:4))&15;
        auto c=revenge::u16(colors,n*2);
        for (int j=0;j<3;++j) out->rgba[4*i+j]=((c>>(11-5*j))&31)*255/31;
        out->rgba[4*i+3]=255;
    }
    return out;
}

using Brand=catalogue::Affiliation;

// WCW uses the blue event badge from Revenge. The two nWo colours
// come from the badges on the Hollywood and Wolfpac shirt pages.
// Extract only the badge and preserve its aspect in a 4:3 reel.
inline Image emblem(Bytes rom,Brand brand) {
    const bool wcw=brand==Brand::Wcw;
    const unsigned id=wcw?0x118:brand==Brand::Nwo?0x5f4:0x5f6;
    const auto source=revenge::file(rom,id);
    const auto colors=wcw?std::vector<uint8_t>{}:revenge::file(rom,id-1);
    if (source.size()!=(wcw?5168:2056) || (!wcw && colors.size()!=32)) return {};
    const auto pal=wcw ? Bytes(source).subspan(16,32) : Bytes(colors);
    const auto data=Bytes(source).subspan(wcw?48:8);
    auto out=std::make_shared<media::Frame>();
    out->width=out->height=64;
    out->rgba.resize(64*64*4);
    const unsigned rows=wcw?34:46;
    for (unsigned y=0;y<64;++y) for (unsigned x=0;x<64;++x) {
        auto* pixel=out->rgba.data()+4*(y*64+x);
        pixel[3]=255;
        const unsigned row=y-(64-rows)/2;
        if (row>=rows) continue;
        const unsigned index=wcw ? (row*64/rows)*160+x*160/64 :
                                   (row*17/rows)*128+48+x/2;
        const auto c=revenge::u16(pal,2*((data[index/2]>>(index%2?0:4))&15));
        for (unsigned i=0;i<3;++i) pixel[i]=((c>>(11-i*5))&31)*255/31;
    }
    return out;
}
struct Player {
    struct Step { Image from; unsigned ticks; bool fade; };
    std::vector<Step> sequence;
    unsigned index=0, age=0;
    std::array<Image,3> brands{};
    bool fullscreen=false;

    void clear() {
        wall.store(nullptr);
        viewer.store(nullptr);
        sequence.clear();
        index=age=0;
        fullscreen=false;
    }
    void load(Bytes rom, const uint8_t* ram, unsigned script) {
        using namespace revenge;
        if (!ram || script<0x800f3eb8 || script>=0x800f50cc || (script&3)) return;
        std::map<unsigned,Image> cache;
        for (unsigned p=script-0x80000000; p+4<=0xf50cc && sequence.size()<128; p+=4) {
            uint32_t command;
            std::memcpy(&command,ram+p,4);
            unsigned id=command>>16, ticks=command&0xfff;
            if (id==0xffff) {
                unsigned loop=command&0xffff;
                if (loop<sequence.size()) loopStart=loop;
                return;
            }
            if (id<0x4859 || id>0x4991 || !ticks) break;
            auto& frame=cache[id];
            if (!frame) {
                const auto raw=localFile(rom,id);
                const Bytes data(raw);
                if (u32(data,0)!=0x54455800 || u32(data,4)!=0x00400040 || data.size()<16) break;
                const unsigned start=16+u16(data,10)*2;
                if (start>data.size()) break;
                frame=picture(data.subspan(start),data[8],data.subspan(16,start-16));
                if (!frame) break;
            }
            sequence.push_back({frame,ticks,(command&0x8000)!=0});
        }
        sequence.clear();
    }
    unsigned loopStart=0;
    void begin(Bytes rom,const uint8_t* ram,unsigned script,bool imported,Brand brand=Brand::Wcw) {
        clear();
        loopStart=0;
        if (imported) {
            auto mark=brands[unsigned(brand)];
            if (mark) sequence.push_back({mark,1,false});
        } else {
            try { load(rom,ram,script); }
            catch (const std::exception&) { sequence.clear(); }
        }
    }
    void tick(bool screen) {
        Image current;
        if (!sequence.empty()) {
            const auto& step=sequence[index];
            unsigned next=index+1==sequence.size()?loopStart:index+1;
            current=step.from;
            if (step.fade && age && current!=sequence[next].from && (screen || fullscreen)) {
                auto blend=std::make_shared<media::Frame>(*current);
                const auto& to=sequence[next].from->rgba;
                for (unsigned i=0;i<to.size();++i)
                    blend->rgba[i]=(blend->rgba[i]*(step.ticks-age)+to[i]*age)/step.ticks;
                current=blend;
            }
            if (++age>=step.ticks) { index=next; age=0; }
        }
        wall.store(screen?current:nullptr);
        viewer.store(fullscreen?current:nullptr);
    }
};
inline Player player;
}

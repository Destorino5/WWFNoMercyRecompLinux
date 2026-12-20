#pragma once
#include "revenge_files.h"
#include <array>


namespace megamix::music {
using Data=std::vector<uint8_t>;
using namespace revenge;
inline constexpr uint32_t bank=0x80750000, song=bank+0x3000, stride=0x3000;
inline constexpr unsigned instruments=54;
inline constexpr std::array<unsigned,2> entranceFiles{0x214,0x215};

// Stable pseudorandom choice by seeded roster identity. Different attires,
// opponents, stage skips and run-ins do not consume the guest's RNG.
constexpr unsigned choice(uint32_t identity) {
    identity^=identity>>16;
    identity*=0x7feb352du;
    identity^=identity>>15;
    identity*=0x846ca68bu;
    return (identity^(identity>>16))&1u;
}

inline void put(Data& data,unsigned at,uint32_t value) {
    for (unsigned i=0;i<4;i++) data.at(at+i)=uint8_t(value>>(24-8*i));
}

// NW2E's player at 8001381C consumes five relative pointers. The later
// sequencer at 80029A04 wants a 0x38-byte header, an instrument index and
// a master lane. The earlier song carries tempo events in its first lane.
inline Data sequence(Bytes src) {
    constexpr unsigned lanes=24, srcHeader=24, header=56;
    constexpr unsigned remap=header+3*lanes*4;
    constexpr unsigned conductor=remap+instruments*2;
    constexpr unsigned streams=conductor+4, delta=streams-(srcHeader+3*lanes*4);
    if (src.size()<312 || src.size()>stride-delta || u32(src,0)!=lanes)
        throw std::runtime_error("Bad Revenge song size");
    Data out(src.size()+delta);
    put(out,0,0x215);
    put(out,4,lanes);
    put(out,8,instruments);
    for (unsigned table=0; table<5; ++table) {
        const auto offset=u32(src,4+table*4);
        if (table<3) {
            if (offset!=srcHeader+4*lanes*table) throw std::runtime_error("Bad channel table");
            put(out,12+4*table,header+4*lanes*table);
            for (unsigned j=0;j<lanes;j++) {
                unsigned start=u32(src,offset+4*j);
                if (start && (start<312 || start>=src.size())) throw std::runtime_error("Bad channel");
                if (start) put(out,header+4*(lanes*table+j),start+delta);
            }
        } else {
            if (offset<312 || offset>=src.size()) throw std::runtime_error("Bad envelope");
            put(out,12+4*table,offset+delta);
        }
    }
    put(out,32,remap);
    put(out,36,conductor);
    for (unsigned i=0;i<instruments;++i) out[remap+2*i+1]=uint8_t(i);
    out[conductor]=0x80; // no separate controller track
    std::copy(src.begin()+312,src.end(),out.begin()+streams);
    return out;
}

// Offset bounds in the verified NW2E image. The audio driver reads
// through a read-only PI window populated from the user import at launch.
inline constexpr uint32_t waveBase=0x03000000;
inline constexpr unsigned waveStart=0xcec610, waveEnd=0xe35070;
inline Bytes waveData(Bytes rom) {
    if (rom.size()!=0x1000000 || u32(rom,waveStart)!=0x4e363420)
        throw std::runtime_error("Bad Revenge instrument data");
    return rom.subspan(waveStart,waveEnd-waveStart);
}

struct Score {
    Data pointers;
    std::array<Data,2> songs;
    void load(Bytes rom) {
        constexpr unsigned ptr=0xce9f00;
        if (rom.size()!=0x1000000 || u32(rom,ptr+32)!=instruments ||
            u32(rom,ptr)!=0x4e363420)
            throw std::runtime_error("Bad Revenge music bank");
        for (unsigned i=0;i<songs.size();++i) songs[i]=sequence(file(rom,entranceFiles[i]));
        pointers.assign(rom.begin()+ptr,rom.begin()+waveStart);
    }
};
}

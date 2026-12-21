#pragma once
#include "revenge_files.h"

// The expanded move number is live only on the actor. The original command
// category is still used when No Mercy prepares its 36-byte combat rules.
namespace megamix::cutter {
constexpr unsigned action=0x6e10, lead=0x156e, fall=0x156f;
constexpr unsigned category=0x884, events=0x7d0000;
constexpr bool track(unsigned id) { return uint16_t(id)-action<2; }
constexpr unsigned source(unsigned id) { return lead + (uint16_t(id)-action); }

struct Pair {
    std::array<std::array<uint8_t,16>,2> effects{};
    void load(revenge::Bytes rom, revenge::Bytes commands, revenge::Bytes attack, revenge::Bytes victim) {
        using namespace revenge;
        if (u16(commands,232)+0x110b!=lead || u16(commands,234)+0x110b!=fall ||
            u16(attack,2)!=112 || u16(victim,2)!=64 || attack.size()!=4+57*98 ||
            victim.size()!=4+33*98 || u16(victim,0)>>10!=25)
            throw std::runtime_error("Unexpected Revenge finisher pair");
        auto records=file(rom,0x20f);
        if (records.size()!=4017*36) throw std::runtime_error("Invalid Revenge action records");
        for (unsigned side=0;side<2;++side) {
            auto row=Bytes(records).subspan((lead+side-0xe39)*36,36);
            // Retain the original event frames. The strike and mat sounds
            // have different bank numbers in the two games. The BE event
            // has no mapped sound.
            auto& dst=effects[side];
            unsigned n=0;
            for (unsigned i=20;i<32;i+=2) {
                if (!row[i]) continue;
                unsigned code=row[i+1];
                if (code==0xbe) continue;
                if (code==0x2e) code=0x46;
                else if (code==0x2f) code=0x47;
                else if (code==0x1c) code=0x1b;
                else throw std::runtime_error("Unknown Revenge Cutter event");
                if (row[i]>=u16(side?victim:attack,2))
                    throw std::runtime_error("Cutter event after recovery");
                dst[n++]=row[i]; dst[n++]=uint8_t(code);
            }
            if (n!=(side?2:6)) throw std::runtime_error("Incomplete Cutter events");
            if (side) { dst[n++]=dst[0]; dst[n++]=0xd2; } // impact reaction
            dst[14]=1; dst[15]=0xb0; // neutral effect tail in Rev 1
        }
    }
};

// Revenge state 25 is Rev 1's prone exit 38. State 1 returns the attacker
// to standing. The low 10 bits describe the relative exit heading.
constexpr unsigned exitState(unsigned id) { return uint16_t(id)==action ? 1 : 38; }
constexpr unsigned status(unsigned id) { return uint16_t(id)==action ? 6 : 0; }
}

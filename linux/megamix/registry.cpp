#include "registry.h"
#include "native60.h"
#include "walk.h"
#include "cue.h"
#include "media.h"
#include "nitro.h"
#include "pyro.h"
#include "revenge.h"
#include "session.h"
#include "rom_input.h"
#include "xxHash/xxh3.h"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <optional>
#include <utility>
#include <unistd.h>

namespace fs = std::filesystem;
namespace megamix {
namespace {
constexpr size_t donorSize = 16u << 20;
constexpr uint64_t revengeUS = 0x55F2CF93CC859D57ull;
Card selected = raw;
bool active = false;
bool launched = false;
unsigned entrant = 4;
bool installed = false;
fs::path donorFile(const fs::path& profile) { return profile/"megamix"/"wcw.revenge.us.z64"; }

std::vector<uint8_t> donorBytes(const fs::path& file) {
    auto data = nomercy::read_rom(file, donorSize);
    if (data.size() != donorSize) return {};
    if (data[0] == 0x37 && data[1] == 0x80) {
        for (size_t i=0; i<data.size(); i+=2) std::swap(data[i], data[i+1]);
    } else if (data[0] == 0x40 && data[1] == 0x12) {
        for (size_t i=0; i<data.size(); i+=4) {
            std::swap(data[i],data[i+3]);
            std::swap(data[i+1],data[i+2]);
        }
    }
    if (XXH3_64bits(data.data(), data.size()) != revengeUS) return {};
    return data;
}

bool registerDonor(const std::vector<uint8_t>& donor) {
    if (donor.empty()) return false;
    // No exhibition can run with a partially installed import.
    installed = loadRevengeDdp(donor) && initNitro(donor);
    return installed;
}

template<class T> void put(uint8_t* ram, unsigned off, T value) {
    static_assert(sizeof(T)==1 || sizeof(T)==2 || sizeof(T)==4);
    std::memcpy(ram + (off ^ (4-sizeof(T))), &value, sizeof(T));
}
template<class T> T get(const uint8_t* ram, unsigned off) {
    T v;
    std::memcpy(&v,ram + (off ^ (4-sizeof(T))),sizeof(T));
    return v;
}

void name(uint8_t* ram, unsigned addr, std::string_view value, unsigned capacity) {
    for (unsigned i=0; i<capacity; ++i)
        put<uint8_t>(ram, addr+i, i<value.size() ? value[i] : 0);
}
} // namespace

bool importDonor(const fs::path& profile, const fs::path& path) {
    const auto data = donorBytes(path);
    if (data.empty()) return false;
    const auto dest = donorFile(profile);
    std::error_code ec;
    fs::create_directories(dest.parent_path(),ec);
    if (ec) return false;
    if (fs::exists(dest,ec)) return registerDonor(donorBytes(dest));
    // Write a complete validated image before publishing it. Never truncate
    // an existing file or the input archive, even if paths coincide.
    std::string temp = dest.string()+".XXXXXX";
    int fd = mkstemp(temp.data());
    if (fd<0) return false;
    auto f = fdopen(fd,"wb");
    if (!f) { close(fd); std::remove(temp.c_str()); return false; }
    const bool ok = std::fwrite(data.data(),1,data.size(),f)==data.size();
    const bool closed = std::fclose(f)==0;
    if (ok && closed) fs::create_hard_link(temp,dest,ec);
    std::remove(temp.c_str());
    return ok && closed && !ec && registerDonor(data);
}

bool parse(std::string_view arg, Card& out) {
    if (arg=="raw") { out=raw; return true; }
    if (arg=="nitro") { out=nitro; return true; }
    auto fighter=[](std::string_view v) -> std::optional<Wrestler> {
        if (v=="ddp") return Wrestler::Ddp;
        if (v=="kane") return Wrestler::Kane;
        if (v=="tazz") return Wrestler::Tazz;
        return {};
    };
    const auto i=arg.find(','), j=arg.rfind(',');
    if (i==j) return false;
    auto first=fighter(arg.substr(0,i)), second=fighter(arg.substr(i+1,j-i-1));
    auto arena=arg.substr(j+1);
    if (!first || !second || first==second || (arena!="raw" && arena!="nitro")) return false;
    out={*first,*second,arena=="raw" ? Venue::Raw : Venue::Nitro};
    return true;
}

bool choose(Card card, const fs::path& profile, const fs::path& path) {
    if (!path.empty() && !importDonor(profile,path)) return false;
    if (card.needsDonor() && !installed && !registerDonor(donorBytes(donorFile(profile)))) return false;
    selected=card;
    privateExhibition = true;
    std::fprintf(stderr,"[megamix] Exhibition %08x vs %08x, arena %08x\n",
                 unsigned(card.first),unsigned(card.second),unsigned(card.venue));
    return true;
}

bool isDdp(unsigned slot) {
    return active && ((slot==0 && selected.first==Wrestler::Ddp) ||
                      (slot==1 && selected.second==Wrestler::Ddp));
}
bool isNitro() { return active && selected.venue==Venue::Nitro; }
bool drawDdp(unsigned actor) { return entrant<4 ? actor==0 && isDdp(entrant) : isDdp(actor); }

void finishEntrance() {
    if (entrant!=4) {
        nm_entrance_phase(0);
        media::select("",false);
        pyro::setWalkLight(false);
        cue::clear();
    }
    entrant=4;
}
} // namespace megamix

extern "C" void nm_megamix_intro(uint8_t* ram) {
    using namespace megamix;
    if (privateExhibition && !launched && !get<int32_t>(ram,0x457a0) &&
        !get<int32_t>(ram,0xa872c) && get<int32_t>(ram,0x15c8e4))
        put<int32_t>(ram,0x457a0,1);
}

// Use Exhibition's own match setup on the game thread. Only temporary
// contestant records live in the guest. No new ID is narrowed to a CAW or
// used as an index into the ROM's wrestler or arena tables.
extern "C" int nm_megamix_card(uint8_t* ram) {
    using namespace megamix;
    if (!privateExhibition) return 0;
    if (launched) {
        // The menu has returned from the match. Clear host overrides before
        // the results menu can start a different match.
        if (active && get<uint16_t>(ram,0x457a4)!=0x2a) {
            finishEntrance();
            active=false;
        }
        return 0;
    }
    if (get<uint16_t>(ram,0x457a4)!=0 || get<int32_t>(ram,0x457a0)!=0) return 0;
    active=launched=true;
    put<uint32_t>(ram,0xa957c,1);   // singles
    put<uint16_t>(ram,0x457a4,0x2a); // launch match
    put<uint16_t>(ram,0x457a6,0x1b); // previous screen, player selection
    put<uint16_t>(ram,0xa9582,2);
    put<uint16_t>(ram,0xa9588,2);
    put<int32_t>(ram,0xaa084,-1); // non-title exhibition
    for (unsigned i=0;i<4;++i) {
        const auto who = i==0 ? selected.first : selected.second;
        // The engine requires a valid stock template to construct the rig.
        // Its match-local copy gets the imported data after construction.
        const int32_t rig = i>=2 ? -1 : who==Wrestler::Ddp ? 1 : int32_t(who);
        const int32_t pad = i==0 ? 1 : i==1 ? 0 : -1;
        put<int32_t>(ram,0xa4038+i*4,rig);
        put<int32_t>(ram,0xa6028+i*4,pad);
        put<int32_t>(ram,0xa8958+i*4,i<2 ? 0 : -1);
        put<int16_t>(ram,0xa95a0+i*12,rig);
        put<int8_t>(ram,0xa95a2+i*12,i<2 ? 0 : -1);
        put<int8_t>(ram,0xa95a3+i*12,i==0 ? 1 : 0);
    }
    return 1;
}

extern "C" void nm_megamix_customise(uint8_t* ram) {
    using namespace megamix;
    if (!active) return;
    for (unsigned i=0;i<2;++i) if (isDdp(i)) {
        const unsigned record=0x97fe0+i*0x114;
        name(ram,record+0xdc,"DIAMOND DALLAS PAGE",21);
        name(ram,record+0xf1,"DDP",9);
    }
}

extern "C" uint32_t nm_megamix_entrance_name(uint32_t original, int abbreviated) {
    using namespace megamix;
    if (!isDdp(entrant)) return original;
    return 0x80097fe0u + 0x114u * entrant + (abbreviated ? 0xf1 : 0xdc);
}

extern "C" void nm_megamix_entrance(uint8_t* ram, unsigned player, unsigned id, unsigned phase,
                                      unsigned tick, unsigned venue, const recomp_context* ctx) {
    using namespace megamix;
    if (!phase || player>=4) { finishEntrance(); return; }
    entrant=player;
    const Wrestler who = isDdp(player) ? Wrestler::Ddp : static_cast<Wrestler>(id);
    const bool kane=who==Wrestler::Kane, tazz=who==Wrestler::Tazz, ddp=who==Wrestler::Ddp;
    const bool rawArena = venue==0 && !isNitro();
    pyro::setWalkLight(rawArena && (phase==6 || phase==7));
    if (!tick) {
        // Only the solo overlay reuses the first match actor's joint layout.
        const bool solo = active && (rawArena || isNitro()) && !get<uint32_t>(ram,0x106370);
        nm_entrance_phase(solo ? phase : 0);
        const char* clip = kane ? "kane" : tazz ? "tazz" : ddp ? "ddp" : "";
        media::select(clip,!ddp && phase==4 && !isNitro(),rawArena && (kane || tazz));
        std::fprintf(stderr,"[megamix] Entrance P%u id=%08x phase=%u venue=%08x clip=%s\n",
                     player+1,unsigned(who),phase,isNitro()?unsigned(Venue::Nitro):venue,clip);
    }
    const uint32_t effect = kane ? pyro::kKane : tazz ? pyro::kTazz : 0;
    cue::update(ram,ctx,effect,rawArena,phase,tick);
}

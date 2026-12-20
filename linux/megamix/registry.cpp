#include "registry.h"
#include "catalogue.h"
#include "display.h"
#include "exhibition.h"
#include "revenge_files.h"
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
bool picker = false;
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

// Read the selectable artwork directly from the installed donor.
display::Picture decode(revenge::Bytes rom, unsigned palette, unsigned image) {
    const auto colors=revenge::file(rom,palette), tex=revenge::file(rom,image);
    const bool ci8=colors.size()==512;
    if (tex.size()<8 || (!ci8 && colors.size()!=32)) return {};
    display::Picture out{unsigned(tex[0])+1,unsigned(tex[1])+1,{}};
    if (tex.size()<8+(out.width*out.height+(ci8?0:1))/(ci8?1:2)) return {};
    for (unsigned i=0;i<out.width*out.height;i++) {
        auto value=tex[8+i/(ci8?1:2)];
        auto color=revenge::u16(colors,2*(ci8?value:(i%2?value&15:value>>4)));
        for (unsigned bit:{11,6,1}) out.rgba.push_back(char(((color>>bit)&31)*255/31));
        out.rgba.push_back(char(255));
    }
    return out;
}

bool registerDonor(const std::vector<uint8_t>& donor) {
    if (donor.empty()) return false;
    // No exhibition can run with a partially installed import.
    installed = loadRevengeDdp(donor) && initNitro(donor);
    if (installed) {
        display::portrait=decode(donor,0xa95,0xa97);
        display::arena=decode(donor,0x36b,0x36c);
    }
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
        if (v=="rock") return Wrestler::Rock;
        if (v=="ddp") return Wrestler::Ddp;
        if (v=="kane") return Wrestler::Kane;
        if (v=="tazz") return Wrestler::Tazz;
        for (auto& w:catalogue::entries)
            if (w.id && (w.attire & 1) && v==w.slug) return static_cast<Wrestler>(w.id);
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

void openExhibition() {
    launched=true;
    picker=true;
    selected=raw;
    std::fprintf(stderr,"[megamix] Exhibition menus enabled\n");
}

// An extra selectable page, independent for each player. The 12-byte
// participant record is a match-local selection. Never edit the stable table,
// costume data or the saved cursor to insert a guest ID.
struct Menu {
    unsigned previous=0, slot=0, mask=0;
    bool browsing=false, nitro=false;
} menu;

static void publish(uint8_t* ram, unsigned screen, unsigned slot, bool ready) {
    using namespace display;
    unsigned page=screen==5 ? Arenas : (screen==0x1a || screen==0x1b) ? Superstars : None;
    const bool choosing=page==Superstars && slot<2;
    if (!ready || (page==Superstars && !choosing)) page=None;
    // Keep the billing through the native confirmation fade. The next
    // dispatch loads the actual match records and removes the menu layer.
    const bool billing=screen==0x19 || (screen==0x2a && ready);
    if (page==None && (menu.mask || menu.nitro) && (billing || screen==0x15)) page=Versus;
    const bool arenaPage=page==Arenas;
    const bool canBrowse=arenaPage || (page==Superstars && !(menu.mask & ~(1u<<slot)));
    unsigned context=0;
    if (canBrowse) {
        const auto index=get<uint16_t>(ram,arenaPage ? 0x15897c : 0xa9586);
        unsigned pad=arenaPage ? 1 : get<uint8_t>(ram,0xa95a3+12*slot);
        // CPU opponents are selected by the first human.
        if (!pad || pad>4) pad=1;
        context=(pad<<16)|(arenaPage?1:0)|(menu.browsing?2:0)|
            (index==0?4:0)|(index==(arenaPage?7:11)?8:0)|(screen<<8);
        auto command=exhibition::toggle.exchange(0);
        if (command==context) {
            menu.browsing=!menu.browsing;
            context^=2;
            std::fprintf(stderr,"[megamix] %s page %s P%u\n",arenaPage?"Arena":"Superstar",
                         menu.browsing?"WCW":"WWF",slot+1);
        }
    } else {
        menu.browsing=false;
        exhibition::toggle=0;
    }
    exhibition::context=context;
    auto index = [&](unsigned player) -> unsigned {
        if (page!=Versus || !billing) return 0;
        const auto* profile = catalogue::lookup(get<uint32_t>(ram,0xa4038+4*player),
                                                get<uint32_t>(ram,0xa8958+4*player));
        return profile ? unsigned(profile-catalogue::entries)+1 : 0;
    };
    selection.store({page,slot&1,menu.nitro,menu.mask,menu.browsing,canBrowse,index(0),index(1)});
}

void menus(uint8_t* ram) {
    const unsigned screen=get<uint16_t>(ram,0x457a4);
    const bool singles=get<uint32_t>(ram,0xa957c)==1 && get<uint16_t>(ram,0xa9582)==2;
    const bool selecting=screen==0x1a || screen==0x1b;
    const bool wasSelecting=menu.previous==0x1a || menu.previous==0x1b;
    const unsigned slot=get<uint32_t>(ram,0xbd948);
    if (!singles || screen==0 || screen==2 || screen==7 || screen==6) {
        active=false;
        menu={};
        exhibition::context=0;
        exhibition::toggle=0;
        display::selection.store({});
        return;
    }
    if (menu.previous==5 && screen!=5) {
        menu.nitro=menu.browsing && screen==0x15;
        menu.browsing=false;
        if (menu.nitro) {
            // Confirm RAW's supported layout under Nitro, never venue 8.
            put<uint16_t>(ram,0x15897c,0);
        }
    }
    if (screen==5 && menu.previous!=5) menu.browsing=menu.nitro;
    if (selecting && !wasSelecting && slot==0) menu.mask=0;
    if (wasSelecting && menu.slot<2 && slot!=menu.slot) {
        if (slot==menu.slot+1 && slot<=2) {
            unsigned i=menu.slot;
            menu.mask&=~(1u<<i);
            if (menu.browsing) {
                menu.mask|=1u<<i;
                put<int16_t>(ram,0xa95a0+12*i,1);
                put<uint8_t>(ram,0xa95a2+12*i,0);
                if (slot==2) {
                    put<int32_t>(ram,0xa4038+4*i,1);
                    put<int32_t>(ram,0xa8958+4*i,0);
                }
            }
        }
        menu.browsing=false;
    }
    if (wasSelecting && slot<menu.slot && slot<2) menu.mask&=(1u<<slot)-1;
    if (wasSelecting && !selecting) menu.browsing=false;
    if (selecting && menu.nitro) {
        put<uint8_t>(ram,0xbd5a0,0);
        put<uint8_t>(ram,0xa10f1,0);
    }
    if ((screen==0x19 || screen==0x2a || (selecting && slot==2)) && (menu.mask || menu.nitro)) {
        auto who=[&](unsigned i) {
            if (menu.mask & (1u<<i)) {
                put<int32_t>(ram,0xa4038+4*i,1);
                put<int32_t>(ram,0xa8958+4*i,0);
                put<int16_t>(ram,0xa95a0+12*i,1);
                put<uint8_t>(ram,0xa95a2+12*i,0);
                return Wrestler::Ddp;
            }
            return static_cast<Wrestler>(get<uint32_t>(ram,0xa4038+4*i));
        };
        selected={who(0),who(1),menu.nitro ? Venue::Nitro : static_cast<Venue>(get<uint8_t>(ram,0xbd5a0))};
        if (!active) std::fprintf(stderr,"[megamix] Selected %08x vs %08x venue=%08x\n",
                                   unsigned(selected.first),unsigned(selected.second),unsigned(selected.venue));
        active=true;
    }
    if (active && (screen==5 || (selecting && slot<2))) active=false;
    menu.previous=screen;
    menu.slot=slot;
    publish(ram,screen,slot,get<uint32_t>(ram,0xa872c)==0);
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
    if (privateExhibition && (!launched || picker) && !get<int32_t>(ram,0x457a0) &&
        !get<int32_t>(ram,0xa872c) && get<int32_t>(ram,0x15c8e4))
        put<int32_t>(ram,0x457a0,1);
}

// Use Exhibition's own match setup on the game thread. Only temporary
// contestant records live in the guest. No new ID is narrowed to a CAW or
// used as an index into the ROM's wrestler or arena tables.
extern "C" int nm_megamix_card(uint8_t* ram) {
    using namespace megamix;
    if (!privateExhibition) return 0;
    if (picker) {
        menus(ram);
        if (!active) finishEntrance();
        return 0;
    }
    if (launched) {
        // Keep the card for a direct rematch. Disarm it on return to setup.
        if (active && get<uint16_t>(ram,0x457a4)<=7) {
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

extern "C" void nm_megamix_after_menu(uint8_t* ram) {
    if (megamix::picker) megamix::menus(ram);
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
    const bool kane=who==Wrestler::Kane, tazz=who==Wrestler::Tazz;
    const bool rawArena = venue==0 && !isNitro();
    pyro::setWalkLight(rawArena && (phase==6 || phase==7));
    if (!tick) {
        // Only the solo overlay reuses the first match actor's joint layout.
        const bool solo = (rawArena || isNitro()) && !get<uint32_t>(ram,0x106370);
        nm_entrance_phase(solo ? phase : 0);
        const auto* entry = catalogue::lookup(unsigned(who),get<uint32_t>(ram,0xa8958+4*player));
        const char* clip = entry ? entry->slug : "";
        const bool show = phase==4 && !isNitro() && get<uint32_t>(ram,0x9ed18)<210;
        media::select(clip,show,rawArena,isNitro());
        std::fprintf(stderr,"[megamix] Entrance P%u id=%08x phase=%u venue=%08x clip=%s\n",
                     player+1,unsigned(who),phase,isNitro()?unsigned(Venue::Nitro):venue,clip);
    }
    const uint32_t effect = kane ? pyro::kKane : tazz ? pyro::kTazz : 0;
    cue::update(ram,ctx,effect,rawArena,phase,tick);
}

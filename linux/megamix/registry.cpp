#include "registry.h"
#include "roster.h"
#include "catalogue.h"
#include "display.h"
#include "librecomp/game.hpp"
#include "venue.h"
#include "revenge_files.h"
#include "native60.h"
#include "native60_timing.h"
#include "walk.h"
#include "cue.h"
#include "media.h"
#include "stage_movie.h"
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
enum class Music { None, RunIn, Victory };
Music matchMusic = Music::None;
// The menu's four opening wrestlers are only valid for match setup and
// full entrances. Mid-match replacements and story actors have their own IDs.
const uint8_t* matchRam = nullptr;
void endMatchMusic() {
    if (matchMusic == Music::None) return;
    media::select("",false);
    matchMusic=Music::None;
}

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
        roster::loadPortrait();
        for (auto mark:{reels::Brand::Wcw,reels::Brand::Nwo,reels::Brand::Wolfpac})
            reels::player.brands[unsigned(mark)]=reels::emblem(donor,mark);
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
    if (installed) roster::begin();
    std::fprintf(stderr,"[megamix] Exhibition %08x vs %08x, arena %08x\n",
                 unsigned(card.first),unsigned(card.second),unsigned(card.venue));
    return true;
}

void openExhibition() {
    launched=true;
    picker=true;
    selected=raw;
    std::fprintf(stderr,"[megamix] AKI Megamix menus enabled\n");
}

void menus(uint8_t* ram) {
    roster::update(ram);
    const unsigned screen=get<uint16_t>(ram,0x457a4);
    if (screen!=0x2a) {
        endMatchMusic();
        finishEntrance();
    }
    if (screen==0 || screen==2 || screen==7 || screen==6) {
        active=false;
        venue::reset();
        return;
    }
    matchRam=ram;
    if (screen==5 || screen==0x1a || screen==0x1b) active=false;
    // The PPV opening pan (28) loads the arena before the VS screen.
    if (screen==0x19 || screen==0x28 || screen==0x2a) {
        const bool wasNitro=isNitro();
        selected.venue=venue::selected(get<uint8_t>(ram,0xbd5a0));
        active=true;
        // Restoring a PPV can skip the venue selector.
        if (!wasNitro && isNitro()) initNitroLocal(recomp::get_rom());
    }
}

extern "C" int nm_venue_enabled() {
    return picker && installed;
}

extern "C" unsigned nm_venue_open(uint8_t* ram, unsigned cursor, unsigned unlocked) {
    if (!nm_venue_enabled() || !initNitroLocal(recomp::get_rom())) return cursor;
    return venue::open(ram,cursor,unlocked);
}

bool isDdp(unsigned slot) {
    if (!installed || !matchRam || slot>=4) return false;
    // Championship fills this list for each scripted entrance. A saved
    // chapter can go straight there without passing a match setup screen.
    const auto screen=get<uint16_t>(matchRam,0x457a4);
    return (active || screen==0x17 || screen==0x18) &&
           roster::imported(get<uint32_t>(matchRam,0xa4038+4*slot));
}
bool usesDdpMoves(unsigned player) {
    return active && installed && roster::imported(roster::commandOwner(matchRam,player));
}
bool isNitro() { return active && venue::nitro(selected.venue); }
bool drawDdp(unsigned actor) {
    if (!installed || !matchRam || actor >= 4) return false;
    if (entrant<4) return actor==0 && isDdp(entrant);
    if (roster::preview(actor)) return true;
    return roster::imported(roster::model(matchRam,actor).id);
}
unsigned ddpAttire(const uint8_t* ram, unsigned actor) {
    if (entrant<4) return get<uint32_t>(ram,0xa8958+4*entrant) & 3;
    if (!roster::preview(actor)) return roster::model(ram,actor).attire;
    // The preview request pairs 1064B0 with flags at 106660 (8010B400).
    // Its low two bits belong to this actor, even while choosing CPU #3.
    return get<uint32_t>(ram,0x106660+4*actor) & 3;
}

void finishEntrance() {
    if (entrant!=4) {
        nm_entrance_phase(0);
        reels::player.clear();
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
    const unsigned screen=get<uint16_t>(ram,0x457a4);
    if (screen==0x19 || screen==0x2a) initSurvivorScreen(recomp::get_rom());
    nomercy::storyScene = nomercy::storyScreen(screen);
    nomercy::matchupScene = screen==0x19;
    if (!privateExhibition) return 0;
    if (picker) {
        menus(ram);
        return 0;
    }
    if (launched) {
        if (get<uint16_t>(ram,0x457a4)!=0x2a) endMatchMusic();
        // Keep the card for a direct rematch. Disarm it on return to setup.
        if (active && get<uint16_t>(ram,0x457a4)<=7) {
            finishEntrance();
            active=false;
        }
        return 0;
    }
    if (get<uint16_t>(ram,0x457a4)!=0 || get<int32_t>(ram,0x457a0)!=0) return 0;
    matchRam=ram;
    active=launched=true;
    if (isNitro()) initNitroLocal(recomp::get_rom());
    put<uint32_t>(ram,0xa957c,1);   // singles
    put<uint16_t>(ram,0x457a4,0x2a); // launch match
    put<uint16_t>(ram,0x457a6,0x1b); // previous screen, player selection
    put<uint16_t>(ram,0xa9582,2);
    put<uint16_t>(ram,0xa9588,2);
    put<int32_t>(ram,0xaa084,-1); // non-title exhibition
    for (unsigned i=0;i<4;++i) {
        const auto who = i==0 ? selected.first : selected.second;
        const int32_t rig = i>=2 ? -1 : int32_t(roster::participant(who));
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
    for (unsigned i=0;i<4;++i) if (isDdp(i)) {
        const unsigned record=0x97fe0+i*0x114;
        const unsigned id = get<uint32_t>(ram,0xa4038+4*i);
        name(ram,record+0xdc,roster::displayName(id,false),21);
        name(ram,record+0xf1,roster::displayName(id,true),9);
    }
}

extern "C" uint32_t nm_megamix_entrance_name(uint32_t original, int abbreviated) {
    using namespace megamix;
    if (!isDdp(entrant)) return original;
    return 0x80097fe0u + 0x114u * entrant + (abbreviated ? 0xf1 : 0xdc);
}

extern "C" void func_8000BBD0(uint8_t*,recomp_context*);
extern "C" void nm_megamix_entrance(uint8_t* ram, unsigned player, unsigned id, unsigned phase,
                                      unsigned tick, unsigned venue, const recomp_context* ctx) {
    using namespace megamix;
    if (!phase || player>=4) { finishEntrance(); return; }
    endMatchMusic();
    entrant=player;
    const Wrestler who = isDdp(player) ? Wrestler::Ddp : static_cast<Wrestler>(id);
    const auto* entry=catalogue::lookup(unsigned(who),get<uint32_t>(ram,0xa8958+4*player));
    const bool kane=who==Wrestler::Kane, tazz=who==Wrestler::Tazz;
    // Rev 1 reads the merged controller press edges here for A/B and Start.
    // Z changes only the viewer. Keep the same audio and picture queues,
    // including during the native movie state's one-tick exit.
    auto& reel=reels::player;
    if (phase==3 && !tick) {
        // 8010C998 follows the roll selected by the attire, including
        // alternate gimmicks which share an underlying wrestler ID.
        if (id==0x101) prepareEntranceActions(recomp::get_rom());
        unsigned roll=0;
        if (!entry || !entry->wcw) {
            auto args=*ctx;
            args.r4=id;
            args.r5=get<uint32_t>(ram,0xa8958+4*player);
            func_8000BBD0(ram,&args);
            roll=unsigned(args.r2);
        }
        const auto script=roll<58 ? get<uint32_t>(ram,0xf50cc+roll*12) : 0;
        reel.begin(recomp::get_rom(),ram,script,entry && entry->wcw,
                   entry ? entry->affiliation : reels::Brand::Wcw);
        std::fprintf(stderr,"[megamix] Native reel %u (%zu cues)\n",roll,reel.sequence.size());
    }
    bool& viewer=reel.fullscreen;
    if (phase > 5) viewer = false;
    const bool toggle = phase <= 5 && (get<uint16_t>(ram,0x10663e) & 0x2000);
    if (toggle) viewer = !viewer;
    const bool panel = !isNitro() && (venue <= 5 || venue == 7);
    reel.tick(panel);
    pyro::setWalkLight(phase==6 || phase==7);
    if (!tick || toggle) {
        // A manager follows in the adjacent match actor record.
        const bool solo = !get<uint32_t>(ram,0x106370);
        const auto primary=get<uint32_t>(ram,0x106128);
        const bool pair = id==0x101 && get<uint32_t>(ram,0x106370)==0xffffffff &&
            primary>=0x80001000 && primary<0x807ff000 &&
            get<uint16_t>(ram,primary-0x80000000+0x318+0x264)==0x702;
        nm_entrance_phase(solo || pair ? phase : 0);
        const char* clip = entry ? entry->slug : "";
        media::select(clip, viewer, panel);
        if (toggle) std::fprintf(stderr,"[megamix] Stage viewer %s at audio tick %d\n",
                                 viewer ? "on" : "off",media::clockTick());
        std::fprintf(stderr,"[megamix] Entrance P%u id=%08x phase=%u venue=%08x clip=%s\n",
                     player+1,unsigned(who),phase,isNitro()?unsigned(selected.venue):venue,clip);
    }
    const uint32_t effect = kane ? pyro::kKane : tazz ? pyro::kTazz :
                            who==Wrestler::Ddp ? pyro::kDiamond :
                            id==0x101 ? pyro::kWater : 0;
    cue::update(ram,ctx,effect,phase,tick,isNitro(),
                effect==pyro::kWater ? nm_walk_water_frame(ram) : nm_walk_diamond_frame(ram));
}

// Only 8011E128, the run-in floor probe, uses this predicate. Keep the
// slide, apron height and playable stage collision under game control.
extern "C" int nm_flat_aisle(const uint8_t* ram) {
    using namespace megamix;
    return isNitro() && get<uint16_t>(ram,0x7d798)==0 && get<uint32_t>(ram,0x159628)<10;
}

extern "C" void nm_runin_end() {
    megamix::endMatchMusic();
}

// 800E22D8 selects the theme before loading a new model. Its negative
// request releases the runner, but the music continues until 800DA148
// switches back to the match track. Unloading the match also ends it.
namespace {
void playMatchTheme(unsigned id, unsigned attire, megamix::Music event) {
    using namespace megamix;
    endMatchMusic();
    const auto* entry = catalogue::lookup(unsigned(roster::resolve(id)),attire);
    if (!entry) return;
    media::select(entry->slug,false,false,true);
    matchMusic=event;
    std::fprintf(stderr,"[megamix] %s id=%04x type=%u clip=%s\n",
                 event==Music::Victory ? "Victory" : "Run-in",id,(attire&3)+1,entry->slug);
}
}

extern "C" void nm_runin_theme(uint32_t id, uint32_t attire) {
    if (megamix::active) playMatchTheme(id,attire,megamix::Music::RunIn);
}

extern "C" int nm_victory_theme(uint32_t id, uint32_t attire) {
    using namespace megamix;
    if (!active) return 0;
    // 800DA0F4 polls this choice every tick through the entire replay.
    if (matchMusic!=Music::Victory) playMatchTheme(id,attire,Music::Victory);
    // An imported biography inherits the template's music byte. Use
    // the neutral result if no local track is playable. Stock wrestlers
    // retain their own fallback, including alternate gimmicks.
    return installed && roster::imported(id);
}
